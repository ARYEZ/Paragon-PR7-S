#include "VoiceEngine.h"

#include <juce_dsp/juce_dsp.h>

#include "StemSeparator.h"

#include <cmath>

namespace pr7s
{
    namespace
    {
        constexpr int nfft = 2048;
        constexpr double fmin = 40.0, fmax = 16000.0;

        // librosa's Slaney mel scale (htk false).
        double hzToMel (double hz)
        {
            constexpr double fsp = 200.0 / 3.0, minLogHz = 1000.0, minLogMel = minLogHz / fsp;
            const auto logstep = std::log (6.4) / 27.0;
            return hz < minLogHz ? hz / fsp : minLogMel + std::log (hz / minLogHz) / logstep;
        }

        double melToHz (double mel)
        {
            constexpr double fsp = 200.0 / 3.0, minLogHz = 1000.0, minLogMel = minLogHz / fsp;
            const auto logstep = std::log (6.4) / 27.0;
            return mel < minLogMel ? fsp * mel : minLogHz * std::exp (logstep * (mel - minLogMel));
        }

        // librosa.filters.mel (sr 44100, n_fft 2048, 128 bands, 40-16000 Hz, Slaney normalised): bands x bins.
        const std::vector<float>& melBasis()
        {
            static const std::vector<float> basis = []
            {
                constexpr int bins = nfft / 2 + 1;
                std::vector<double> edges (voiceMels + 2);
                const auto low = hzToMel (fmin), high = hzToMel (fmax);
                for (int i = 0; i < voiceMels + 2; ++i)
                    edges[(size_t) i] = melToHz (low + (high - low) * i / (voiceMels + 1));
                std::vector<float> w ((size_t) voiceMels * bins, 0.0f);
                for (int m = 0; m < voiceMels; ++m)
                {
                    const auto f0 = edges[(size_t) m], f1 = edges[(size_t) m + 1], f2 = edges[(size_t) m + 2];
                    const auto norm = 2.0 / (f2 - f0);
                    for (int k = 0; k < bins; ++k)
                    {
                        const auto f = (double) k * voiceRate / nfft;
                        const auto lower = (f - f0) / (f1 - f0), upper = (f2 - f) / (f2 - f1);
                        w[(size_t) m * bins + (size_t) k] = (float) (juce::jmax (0.0, juce::jmin (lower, upper)) * norm);
                    }
                }
                return w;
            }();
            return basis;
        }
    }

    juce::File voiceModelFile (const juce::File& folder) { return folder.getChildFile ("pc_nsf_hifigan.onnx"); }

    bool isVoiceEngineAvailable (const juce::File& folder) { return voiceModelFile (folder).existsAsFile() && StemRuntime::isAvailable(); }

    std::vector<float> voiceMel (const std::vector<float>& x, int& frames)
    {
        constexpr int pad = (nfft - voiceHop) / 2;   // 768 (and 768 after: (2048 - 512 + 1) / 2)
        frames = 0;
        const auto n = (int) x.size();
        if (n <= pad)
            return {};
        // Reflected edges (torch's 'reflect': the edge sample itself not repeated).
        std::vector<float> padded ((size_t) (n + 2 * pad));
        for (int i = 0; i < n + 2 * pad; ++i)
        {
            auto k = i - pad;
            if (k < 0) k = -k;
            if (k >= n) k = 2 * (n - 1) - k;
            padded[(size_t) i] = x[(size_t) juce::jlimit (0, n - 1, k)];
        }
        frames = ((int) padded.size() - nfft) / voiceHop + 1;
        if (frames <= 0)
        {
            frames = 0;
            return {};
        }
        std::vector<float> window (nfft);
        for (int i = 0; i < nfft; ++i)
            window[(size_t) i] = (float) (0.5 - 0.5 * std::cos (2.0 * juce::MathConstants<double>::pi * i / nfft));
        juce::dsp::FFT fft (11);
        std::vector<float> data ((size_t) nfft * 2), magnitude ((size_t) nfft / 2 + 1);
        const auto& basis = melBasis();
        constexpr int bins = nfft / 2 + 1;
        std::vector<float> mel ((size_t) frames * voiceMels);
        for (int t = 0; t < frames; ++t)
        {
            std::fill (data.begin(), data.end(), 0.0f);
            for (int i = 0; i < nfft; ++i)
                data[(size_t) i] = padded[(size_t) (t * voiceHop + i)] * window[(size_t) i];
            fft.performRealOnlyForwardTransform (data.data());
            for (int k = 0; k < bins; ++k)
                magnitude[(size_t) k] = std::sqrt (data[(size_t) (2 * k)] * data[(size_t) (2 * k)] + data[(size_t) (2 * k + 1)] * data[(size_t) (2 * k + 1)]);
            for (int m = 0; m < voiceMels; ++m)
            {
                const auto* w = basis.data() + (size_t) m * bins;
                auto sum = 0.0;
                for (int k = 0; k < bins; ++k)
                    sum += (double) w[k] * magnitude[(size_t) k];
                mel[(size_t) t * voiceMels + (size_t) m] = (float) std::log (juce::jmax (1.0e-5, sum));
            }
        }
        return mel;
    }

    bool voiceRegion (const juce::AudioBuffer<float>& input, double rate, const std::function<float (double)>& targetHz,
                      const juce::File& model, juce::AudioBuffer<float>& out, juce::String& error, bool matchLevel)
    {
        const auto n = input.getNumSamples(), channels = input.getNumChannels();
        if (n <= 0 || channels <= 0 || rate <= 0.0)
        {
            error = "there's no sound.";
            return false;
        }
        juce::AudioBuffer<float> mono (1, n);
        mono.clear();
        for (int c = 0; c < channels; ++c)
            mono.addFrom (0, 0, input, c, 0, n, 1.0f / (float) channels);
        const auto at44 = resampleSound (mono, rate, voiceRate);
        std::vector<float> x (at44.getReadPointer (0), at44.getReadPointer (0) + at44.getNumSamples());
        int frames = 0;
        const auto mel = voiceMel (x, frames);
        if (frames <= 0)
        {
            error = "the stretch is too short for the voice engine.";
            return false;
        }
        std::vector<float> f0 ((size_t) frames);
        for (int t = 0; t < frames; ++t)
            f0[(size_t) t] = juce::jmax (0.0f, targetHz ((double) (t * voiceHop + voiceHop / 2) / voiceRate));
        std::vector<float> wave;
        if (! runVoiceModel (mel, f0, frames, model, wave, error))
            return false;
        juce::AudioBuffer<float> made (1, (int) juce::jmax ((size_t) 1, wave.size()));
        made.clear();
        if (! wave.empty())
            juce::FloatVectorOperations::copy (made.getWritePointer (0), wave.data(), (int) wave.size());
        const auto back = resampleSound (made, voiceRate, rate);
        out.setSize (channels, n, false, true, true);
        out.clear();
        const auto count = juce::jmin (n, back.getNumSamples());
        auto gain = 1.0f;
        if (matchLevel && count > 0)
        {
            const auto had = mono.getRMSLevel (0, 0, count), made = back.getRMSLevel (0, 0, count);
            if (had > 1.0e-6f && made > 1.0e-6f)
                gain = juce::jlimit (0.5f, 2.0f, had / made);
        }
        for (int c = 0; c < channels; ++c)
            out.copyFrom (c, 0, back.getReadPointer (0), count, gain);
        return true;
    }
}
