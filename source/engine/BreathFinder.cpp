#include "BreathFinder.h"

#include <juce_dsp/juce_dsp.h>

#include <algorithm>
#include <cmath>
#include <limits>

// Ported from PitchNet's BreathSibilanceDetector.cpp (AGPLv3; the Sonaria fork's version), its values and
// steps kept; the FFT is JUCE's, frames are ORACLE's.
namespace pr7s
{
    namespace
    {
        constexpr double pi = juce::MathConstants<double>::pi;
        constexpr int farAway = std::numeric_limits<int>::max() / 2;
        constexpr float digitalSilenceDb = -100.0f;

        // Its Config.
        constexpr int spectralWindow44 = 1024, periodicityWindow44 = 2048;
        constexpr float lowBandStart = 80.0f, midBandStart = 900.0f, highBandStart = 3500.0f, highBandEnd = 16000.0f;
        constexpr float floorPercentile = 10.0f, referencePercentile = 95.0f;
        constexpr float sibilanceHighShare = 0.35f, sibilanceAboveFloorDb = 9.0f, sibilanceBelowReferenceDb = 50.0f;
        constexpr float breathAboveFloorDb = 9.0f, breathBelowReferenceDb = 55.0f, breathCentroidMin = 1000.0f,
                        breathCentroidMax = 4500.0f, breathMaxLowShare = 0.55f, breathMaxPeriodicity = 0.80f;
        constexpr float voicedOverrideHighShare = 0.65f, voicedOverridePeriodicity = 0.40f;
        constexpr double bridgeSeconds = 0.046, minSibilanceSeconds = 0.035, minBreathSeconds = 0.070,
                         longRegionSeconds = 0.150, touchSeconds = 0.023, sibilanceMaxGapSeconds = 0.175,
                         breathMaxGapSeconds = 1.0;
        constexpr double periodicityMinHz = 60.0, periodicityMaxHz = 1100.0, periodicityLowPassHz = 4000.0;

        int orderFor (int n)
        {
            auto order = 1;
            while ((1 << order) < n)
                ++order;
            return order;
        }

        int scaledEvenLength (int at44k, double rate)
        {
            const auto scaled = (int) std::lround ((double) at44k * rate / 44100.0);
            return juce::jmax (16, scaled / 2 * 2);
        }

        std::vector<double> periodicHann (int length)
        {
            std::vector<double> w ((size_t) length);
            for (int i = 0; i < length; ++i)
                w[(size_t) i] = 0.5 - 0.5 * std::cos (2.0 * pi * i / length);
            return w;
        }

        float toDb (double energy) { return (float) (10.0 * std::log10 (energy + 1e-20)); }

        // numpy.percentile, linear.
        float percentile (std::vector<float> values, float pct)
        {
            if (values.empty())
                return 0.0f;
            const auto position = (double) pct / 100.0 * (double) (values.size() - 1);
            const auto lower = (size_t) std::floor (position);
            std::nth_element (values.begin(), values.begin() + (long) lower, values.end());
            const auto low = values[lower];
            if (lower + 1 >= values.size())
                return low;
            const auto high = *std::min_element (values.begin() + (long) lower + 1, values.end());
            return low + (float) (position - (double) lower) * (high - low);
        }

        void readWindow (const float* samples, int count, int centre, int length, float* out)
        {
            const auto start = centre - length / 2;
            for (int i = 0; i < length; ++i)
            {
                const auto k = start + i;
                out[i] = k >= 0 && k < count ? samples[k] : 0.0f;
            }
        }

        struct FrameSpectrum
        {
            double low = 0.0, mid = 0.0, high = 0.0;
            float centroid = 0.0f;
        };

        class Spectral
        {
        public:
            explicit Spectral (double rate)
                : length (scaledEvenLength (spectralWindow44, rate)), fft (orderFor (length)), window (periodicHann (length)),
                  data ((size_t) fft.getSize() * 2, 0.0f)
            {
                const auto bins = fft.getSize() / 2 + 1;
                const auto binHz = rate / fft.getSize();
                const auto top = juce::jmin ((double) highBandEnd, 0.475 * rate);
                band.assign ((size_t) bins, -1);
                frequency.assign ((size_t) bins, 0.0);
                for (int k = 0; k < bins; ++k)
                {
                    const auto f = k * binHz;
                    frequency[(size_t) k] = f;
                    if (f >= lowBandStart && f < midBandStart) band[(size_t) k] = 0;
                    else if (f >= midBandStart && f < highBandStart) band[(size_t) k] = 1;
                    else if (f >= highBandStart && f < top) band[(size_t) k] = 2;
                }
            }

            FrameSpectrum analyse (const float* samples, int count, int centre)
            {
                std::fill (data.begin(), data.end(), 0.0f);
                readWindow (samples, count, centre, length, data.data());
                for (int i = 0; i < length; ++i)
                    data[(size_t) i] = (float) (data[(size_t) i] * window[(size_t) i]);
                fft.performRealOnlyForwardTransform (data.data());
                FrameSpectrum r;
                auto weighted = 0.0;
                for (size_t k = 0; k < band.size(); ++k)
                {
                    const auto b = band[k];
                    if (b < 0)
                        continue;
                    const auto re = (double) data[2 * k], im = (double) data[2 * k + 1];
                    const auto power = re * re + im * im;
                    (b == 0 ? r.low : b == 1 ? r.mid : r.high) += power;
                    weighted += power * frequency[k];
                }
                r.centroid = (float) (weighted / (r.low + r.mid + r.high + 1e-20));
                return r;
            }

        private:
            int length;
            juce::dsp::FFT fft;
            std::vector<double> window;
            std::vector<int> band;
            std::vector<double> frequency;
            std::vector<float> data;
        };

        // The window-corrected autocorrelation peak over 60-1100 Hz of a low-passed frame (Boersma 1993).
        class Periodicity
        {
        public:
            explicit Periodicity (double rate)
                : length (scaledEvenLength (periodicityWindow44, rate)), fft (orderFor (2 * length)), window (periodicHann (length)),
                  data ((size_t) fft.getSize() * 2, 0.0f)
            {
                const auto binHz = rate / fft.getSize();
                lowPassBin = (int) std::floor (periodicityLowPassHz / binHz);
                minLag = (int) (rate / periodicityMaxHz);
                maxLag = juce::jmin ((int) (rate / periodicityMinHz), length / 2);
                std::fill (data.begin(), data.end(), 0.0f);
                for (int i = 0; i < length; ++i)
                    data[(size_t) i] = (float) window[(size_t) i];
                powerBack (fft.getSize() / 2 + 1);
                windowCorrelation.assign (data.begin(), data.begin() + length);
            }

            float analyse (const float* samples, int count, int centre)
            {
                if (maxLag <= minLag)
                    return 0.0f;
                std::fill (data.begin(), data.end(), 0.0f);
                readWindow (samples, count, centre, length, data.data());
                auto mean = 0.0;
                for (int i = 0; i < length; ++i)
                    mean += data[(size_t) i];
                mean /= length;
                for (int i = 0; i < length; ++i)
                    data[(size_t) i] = (float) ((data[(size_t) i] - mean) * window[(size_t) i]);
                powerBack (lowPassBin + 1);
                const auto zeroLag = (double) data[0] + 1e-12;
                const auto windowZeroLag = windowCorrelation[0];
                auto best = 0.0;
                for (int lag = minLag; lag < maxLag; ++lag)
                {
                    const auto ratio = windowCorrelation[(size_t) lag] / windowZeroLag;
                    if (ratio <= 0.0)
                        continue;
                    best = std::max (best, ((double) data[(size_t) lag] / zeroLag) / ratio);
                }
                return (float) juce::jlimit (0.0, 1.0, best);
            }

        private:
            // data's first `length` samples -> their power spectrum (bins under `keep`, the rest zero) -> back.
            void powerBack (int keep)
            {
                fft.performRealOnlyForwardTransform (data.data());
                const auto bins = fft.getSize() / 2 + 1;
                for (int k = 0; k < bins; ++k)
                {
                    const auto re = data[(size_t) (2 * k)], im = data[(size_t) (2 * k + 1)];
                    data[(size_t) (2 * k)] = k < keep ? re * re + im * im : 0.0f;
                    data[(size_t) (2 * k + 1)] = 0.0f;
                }
                fft.performRealOnlyInverseTransform (data.data());
            }

            int length;
            juce::dsp::FFT fft;
            std::vector<double> window;
            std::vector<float> data;
            std::vector<double> windowCorrelation;
            int lowPassBin = 0, minLag = 0, maxLag = 0;
        };

        int framesOf (double seconds, double hopSeconds) { return juce::jmax (0, (int) std::lround (seconds / hopSeconds)); }

        template <typename In, typename Visit>
        void forEachRun (int count, In in, Visit visit)
        {
            auto f = 0;
            while (f < count)
            {
                if (! in (f)) { ++f; continue; }
                const auto start = f;
                while (f < count && in (f))
                    ++f;
                visit (start, f);
            }
        }
    }

    std::vector<NoiseKind> findNoises (const juce::AudioBuffer<float>& sound, double rate, double hopSeconds,
                                       const std::vector<bool>& pitched)
    {
        using K = NoiseKind;
        const auto frames = (int) pitched.size();
        std::vector<K> labels ((size_t) frames, K::none);
        const auto count = sound.getNumSamples();
        if (count <= 0 || frames <= 0 || rate <= 0.0 || hopSeconds <= 0.0 || sound.getNumChannels() == 0)
            return labels;
        std::vector<float> mono ((size_t) count, 0.0f);
        for (int c = 0; c < sound.getNumChannels(); ++c)
        {
            const auto* p = sound.getReadPointer (c);
            for (int i = 0; i < count; ++i)
                mono[(size_t) i] += p[i] / (float) sound.getNumChannels();
        }
        const auto* samples = mono.data();
        const auto centreOf = [&] (int f) { return (int) std::lround (f * hopSeconds * rate); };
        std::vector<std::uint8_t> voiced ((size_t) frames);
        for (int f = 0; f < frames; ++f)
            voiced[(size_t) f] = pitched[(size_t) f] ? 1 : 0;

        // 1) Each frame's bands.
        Spectral spectral (rate);
        std::vector<float> level ((size_t) frames), highDb ((size_t) frames), midHighDb ((size_t) frames),
                           highShare ((size_t) frames), lowShare ((size_t) frames), centroid ((size_t) frames);
        for (int f = 0; f < frames; ++f)
        {
            const auto s = spectral.analyse (samples, count, centreOf (f));
            const auto total = s.low + s.mid + s.high + 1e-20;
            const auto i = (size_t) f;
            level[i] = toDb (total);
            highDb[i] = toDb (s.high);
            midHighDb[i] = toDb (s.mid + s.high);
            highShare[i] = (float) (s.high / total);
            lowShare[i] = (float) (s.low / total);
            centroid[i] = s.centroid;
        }
        // 2) The take's background and its singing level.
        std::vector<float> audibleHigh, audibleMidHigh, audibleLevel, voicedLevel;
        for (size_t i = 0; i < (size_t) frames; ++i)
        {
            if (level[i] <= digitalSilenceDb)
                continue;
            audibleHigh.push_back (highDb[i]);
            audibleMidHigh.push_back (midHighDb[i]);
            audibleLevel.push_back (level[i]);
            if (voiced[i])
                voicedLevel.push_back (level[i]);
        }
        if (audibleLevel.size() < 10)
            return labels;
        const auto highFloor = percentile (audibleHigh, floorPercentile);
        const auto midHighFloor = percentile (audibleMidHigh, floorPercentile);
        const auto reference = percentile (voicedLevel.size() > 10 ? voicedLevel : audibleLevel, referencePercentile);

        // 3) Each frame's class (periodicity only where it decides).
        Periodicity periodicity (rate);
        std::vector<K> frameClass ((size_t) frames, K::none);
        for (int f = 0; f < frames; ++f)
        {
            const auto i = (size_t) f;
            const auto sibilantLoud = highShare[i] >= sibilanceHighShare && highDb[i] > highFloor + sibilanceAboveFloorDb
                                   && level[i] > reference - sibilanceBelowReferenceDb;
            if (sibilantLoud && (! voiced[i] || (highShare[i] >= voicedOverrideHighShare
                                                 && periodicity.analyse (samples, count, centreOf (f)) < voicedOverridePeriodicity)))
            {
                frameClass[i] = K::sibilant;
                continue;
            }
            if (voiced[i])
                continue;
            const auto breathLike = midHighDb[i] > midHighFloor + breathAboveFloorDb && level[i] > reference - breathBelowReferenceDb
                                 && centroid[i] >= breathCentroidMin && centroid[i] <= breathCentroidMax
                                 && lowShare[i] <= breathMaxLowShare;
            if (breathLike && periodicity.analyse (samples, count, centreOf (f)) < breathMaxPeriodicity)
                frameClass[i] = K::breath;
        }

        // 4) Noises: classed frames joined across short unpitched gaps.
        const auto bridge = framesOf (bridgeSeconds, hopSeconds);
        std::vector<std::uint8_t> inRegion ((size_t) frames, 0);
        auto previous = -1;
        for (int f = 0; f < frames; ++f)
        {
            if (frameClass[(size_t) f] == K::none)
                continue;
            inRegion[(size_t) f] = 1;
            const auto gap = f - previous;
            if (previous >= 0 && gap > 1 && gap <= bridge + 1
                && std::none_of (voiced.begin() + previous + 1, voiced.begin() + f, [] (std::uint8_t v) { return v != 0; }))
                std::fill (inRegion.begin() + previous + 1, inRegion.begin() + f, 1);
            previous = f;
        }
        std::vector<int> previousVoiced ((size_t) frames, -1), nextVoiced ((size_t) frames, -1);
        for (int f = 0, last = -1; f < frames; ++f)
        {
            if (voiced[(size_t) f])
                last = f;
            previousVoiced[(size_t) f] = last;
        }
        for (int f = frames - 1, next = -1; f >= 0; --f)
        {
            if (voiced[(size_t) f])
                next = f;
            nextVoiced[(size_t) f] = next;
        }
        const auto distanceToVoiced = [&] (int start, int end)
        {
            auto d = farAway;
            if (start > 0 && previousVoiced[(size_t) (start - 1)] >= 0)
                d = start - previousVoiced[(size_t) (start - 1)];
            if (end < frames && nextVoiced[(size_t) end] >= 0)
                d = juce::jmin (d, nextVoiced[(size_t) end] - (end - 1));
            return d;
        };
        const auto anyVoiced = [&] (int start, int end)
        {
            start = juce::jlimit (0, frames, start);
            end = juce::jlimit (start, frames, end);
            return std::any_of (voiced.begin() + start, voiced.begin() + end, [] (std::uint8_t v) { return v != 0; });
        };
        const auto touch = framesOf (touchSeconds, hopSeconds), minSibilance = framesOf (minSibilanceSeconds, hopSeconds),
                   minBreath = framesOf (minBreathSeconds, hopSeconds), longRegion = framesOf (longRegionSeconds, hopSeconds),
                   sibilanceMaxGap = framesOf (sibilanceMaxGapSeconds, hopSeconds),
                   breathMaxGap = framesOf (breathMaxGapSeconds, hopSeconds);

        // 5) Each noise decided by its surroundings.
        forEachRun (frames, [&] (int f) { return inRegion[(size_t) f] != 0; }, [&] (int start, int end)
        {
            const auto length = end - start;
            const auto touchesLeft = anyVoiced (start - touch, start), touchesRight = anyVoiced (end, end + touch);
            const auto isLong = length >= longRegion;
            std::vector<K> shape (frameClass.begin() + start, frameClass.begin() + end);
            for (int i = 0; i < length; ++i)
            {
                auto& v = shape[(size_t) i];
                if (v != K::none)
                    continue;
                if (i > 0)
                    v = shape[(size_t) i - 1];
                else
                {
                    const auto next = std::find_if (shape.begin(), shape.end(), [] (K k) { return k != K::none; });
                    v = next != shape.end() ? *next : K::breath;
                }
            }
            if (length >= 5)
            {
                std::vector<K> smoothed (shape.size());
                for (int i = 0; i < length; ++i)
                {
                    const auto lo = juce::jmax (0, i - 2), hi = juce::jmin (length, i + 3);
                    const auto sib = std::count (shape.begin() + lo, shape.begin() + hi, K::sibilant);
                    smoothed[(size_t) i] = sib * 2 > hi - lo ? K::sibilant : K::breath;
                }
                shape.swap (smoothed);
            }
            std::vector<K> out ((size_t) length, K::none);
            forEachRun (length, [&] (int i) { return shape[(size_t) i] == K::sibilant; }, [&] (int a, int b)
            {
                const auto edge = (a == 0 && touchesLeft) || (b == length && touchesRight);
                std::fill (out.begin() + a, out.begin() + b, ! isLong || edge ? K::sibilant : K::breath);
            });
            forEachRun (length, [&] (int i) { return shape[(size_t) i] == K::breath; }, [&] (int a, int b)
            {
                const auto consonant = ! isLong && (touchesLeft || touchesRight);
                std::fill (out.begin() + a, out.begin() + b, consonant ? K::sibilant : K::breath);
            });
            forEachRun (length, [&] (int i) { return out[(size_t) i] == K::sibilant; }, [&] (int a, int b)
            {
                const auto tooShort = b - a < minSibilance;
                if (! tooShort && distanceToVoiced (start + a, start + b) <= sibilanceMaxGap)
                    return;
                std::fill (out.begin() + a, out.begin() + b, tooShort || ! isLong ? K::none : K::breath);
            });
            forEachRun (length, [&] (int i) { return out[(size_t) i] == K::breath; }, [&] (int a, int b)
            {
                if (b - a < minBreath || distanceToVoiced (start + a, start + b) > breathMaxGap)
                    std::fill (out.begin() + a, out.begin() + b, K::none);
            });
            std::copy (out.begin(), out.end(), labels.begin() + start);
        });
        return labels;
    }

    std::vector<float> noiseGains (const std::vector<NoiseKind>& kinds, double hopSeconds, double rate, int length,
                                   float breathDb, float sibilantDb)
    {
        if ((std::abs (breathDb) < 1.0e-3f && std::abs (sibilantDb) < 1.0e-3f) || length <= 0 || hopSeconds <= 0.0)
            return {};
        const auto gainOf = [] (float db) { return db <= -60.0f ? 0.0f : juce::Decibels::decibelsToGain (db); };
        const auto breath = gainOf (breathDb), sibilant = gainOf (sibilantDb);
        std::vector<float> target ((size_t) length, 1.0f);
        const auto hop = hopSeconds * rate;
        for (size_t f = 0; f < kinds.size(); ++f)
        {
            if (kinds[f] == NoiseKind::none)
                continue;
            // A frame stands for the hop around its centre.
            const auto from = juce::jlimit (0, length, (int) std::lround (((double) f - 0.5) * hop));
            const auto to = juce::jlimit (0, length, (int) std::lround (((double) f + 0.5) * hop));
            std::fill (target.begin() + from, target.begin() + to, kinds[f] == NoiseKind::breath ? breath : sibilant);
        }
        // Eased: a straight 5 ms ramp from each change, both ways (a moving average of the steps).
        const auto ease = juce::jmax (1, (int) std::lround (0.005 * rate));
        std::vector<double> sums ((size_t) length + 1, 0.0);
        for (int i = 0; i < length; ++i)
            sums[(size_t) i + 1] = sums[(size_t) i] + target[(size_t) i];
        std::vector<float> gains ((size_t) length);
        for (int i = 0; i < length; ++i)
        {
            const auto a = juce::jmax (0, i - ease / 2), b = juce::jmin (length, i + ease / 2 + 1);
            gains[(size_t) i] = (float) ((sums[(size_t) b] - sums[(size_t) a]) / (b - a));
        }
        return gains;
    }
}
