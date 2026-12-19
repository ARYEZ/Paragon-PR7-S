#include "AudioImport.h"

#include <cmath>

namespace pr7s
{
    juce::String AudioImportOptions::toString() const
    {
        return juce::StringArray { copyToFolder ? "1" : "0", convertRate ? "1" : "0", convertBits ? "1" : "0",
                                   splitChannels ? "1" : "0", juce::String (nameFormat), followTempo ? "1" : "0",
                                   guessTempo ? "1" : "0" }.joinIntoString ("|");
    }

    AudioImportOptions AudioImportOptions::fromString (const juce::String& text)
    {
        AudioImportOptions o;
        const auto parts = juce::StringArray::fromTokens (text, "|", {});
        const auto flag = [&parts] (int i, bool fallback) { return i < parts.size() ? parts[i] == "1" : fallback; };
        if (text.isEmpty())
            return o;
        o.copyToFolder = flag (0, o.copyToFolder);
        o.convertRate = flag (1, o.convertRate);
        o.convertBits = flag (2, o.convertBits);
        o.splitChannels = flag (3, o.splitChannels);
        if (parts.size() > 4)
            o.nameFormat = juce::jlimit (0, splitNameFormats().size() - 1, parts[4].getIntValue());
        o.followTempo = flag (5, o.followTempo);
        o.guessTempo = flag (6, o.guessTempo);
        return o;
    }

    const juce::StringArray& splitNameFormats()
    {
        static const juce::StringArray formats { "NAME-L / NAME-R", "NAME_L / NAME_R", "NAME L / NAME R", "NAME.L / NAME.R",
                                                 "NAME LEFT / NAME RIGHT" };
        return formats;
    }

    juce::String splitName (const juce::String& base, int format, bool right)
    {
        switch (format)
        {
            case 1: return base + (right ? "_R" : "_L");
            case 2: return base + (right ? " R" : " L");
            case 3: return base + (right ? ".R" : ".L");
            case 4: return base + (right ? " Right" : " Left");
            default: return base + (right ? "-R" : "-L");
        }
    }

    LoopInfo loopInfoOf (const juce::AudioFormatReader& reader)
    {
        LoopInfo info;
        const auto& m = reader.metadataValues;
        const auto number = [&m] (const char* k) { return m.getValue (k, {}).getDoubleValue(); };
        const auto seconds = reader.sampleRate > 0.0 ? (double) reader.lengthInSamples / reader.sampleRate : 0.0;
        double tempo = 0.0, beats = 0.0;
        auto oneShot = false;
        if (m.containsKey (juce::WavAudioFormat::acidTempo) || m.containsKey (juce::WavAudioFormat::acidBeats))
        {
            tempo = number (juce::WavAudioFormat::acidTempo);
            beats = number (juce::WavAudioFormat::acidBeats);
            oneShot = m.getValue (juce::WavAudioFormat::acidOneShot, "0") == "1";
        }
        if (m.containsKey (juce::AiffAudioFormat::appleBeats))
        {
            beats = number (juce::AiffAudioFormat::appleBeats);
            oneShot = m.getValue (juce::AiffAudioFormat::appleOneShot, "0") == "1";
        }
        if (oneShot || seconds <= 0.0)
            return info;
        if (beats <= 0.0 && tempo >= 20.0 && tempo <= 400.0)
        {
            beats = seconds * tempo / 60.0;
            if (std::abs (beats - std::round (beats)) < 0.05 * beats)
                beats = juce::jmax (1.0, std::round (beats));
        }
        if (beats <= 0.0)
            return info;
        info.beats = beats;
        info.bpm = beats * 60.0 / seconds;
        if (info.bpm < 20.0 || info.bpm > 400.0)
            return {};
        return info;
    }

    int bitsOf (const juce::AudioFormatReader& reader)
    {
        return reader.usesFloatingPointData ? 32 : (int) reader.bitsPerSample;
    }

    namespace
    {
        double besselI0 (double x)
        {
            double sum = 1.0, term = 1.0;
            for (int k = 1; k < 40; ++k)
            {
                term *= (x / (2.0 * k)) * (x / (2.0 * k));
                sum += term;
                if (term < 1.0e-12 * sum)
                    break;
            }
            return sum;
        }
    }

    juce::AudioBuffer<float> convertRate (const juce::AudioBuffer<float>& input, double from, double to)
    {
        if (from <= 0.0 || to <= 0.0 || juce::approximatelyEqual (from, to) || input.getNumSamples() == 0)
            return input;
        const auto inLength = input.getNumSamples();
        const auto outLength = juce::jmax (1, (int) std::llround ((double) inLength * to / from));
        juce::AudioBuffer<float> out (input.getNumChannels(), outLength);
        out.clear();

        // Taps every 1/`phases` of an input sample, read with a linear step between two
        // (a table, so each output sample is 2 x 32 x 2 multiplies, not as many sines).
        constexpr int zeroCrossings = 32, phases = 256;
        constexpr double beta = 9.0;
        const auto cutoff = 0.95 * juce::jmin (1.0, to / from);   // a fraction of the input's Nyquist
        const auto reach = (double) zeroCrossings / cutoff;       // input samples either side
        const auto half = (int) std::ceil (reach);
        const auto tableSize = half * phases + 2;
        std::vector<float> table ((size_t) tableSize);
        const auto i0Beta = besselI0 (beta);
        for (int i = 0; i < tableSize; ++i)
        {
            const auto x = (double) i / phases;   // input samples from the centre
            if (x >= reach)
            {
                table[(size_t) i] = 0.0f;
                continue;
            }
            const auto r = x / reach;
            const auto window = besselI0 (beta * std::sqrt (juce::jmax (0.0, 1.0 - r * r))) / i0Beta;
            const auto t = juce::MathConstants<double>::pi * cutoff * x;
            const auto sinc = x == 0.0 ? 1.0 : std::sin (t) / t;
            table[(size_t) i] = (float) (cutoff * sinc * window);
        }
        const auto tap = [&table] (double distance)
        {
            const auto position = std::abs (distance) * phases;
            const auto index = (int) position;
            if (index + 1 >= (int) table.size())
                return 0.0f;
            const auto frac = (float) (position - index);
            return table[(size_t) index] + frac * (table[(size_t) index + 1] - table[(size_t) index]);
        };

        const auto step = from / to;
        std::vector<float> weights ((size_t) (2 * half + 2));
        for (int n = 0; n < outLength; ++n)
        {
            const auto centre = (double) n * step;
            const auto first = (int) std::floor (centre) - half + 1;
            auto count = 0;
            for (int k = first; k <= (int) std::floor (centre) + half; ++k)
                weights[(size_t) count++] = tap (centre - k);
            for (int channel = 0; channel < input.getNumChannels(); ++channel)
            {
                const auto* in = input.getReadPointer (channel);
                double sum = 0.0;
                for (int j = 0; j < count; ++j)
                {
                    const auto k = first + j;
                    if (k >= 0 && k < inLength)
                        sum += (double) in[k] * weights[(size_t) j];
                }
                out.setSample (channel, n, (float) sum);
            }
        }
        return out;
    }
}
