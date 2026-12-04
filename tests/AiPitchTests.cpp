// 0.314.0 (the owner chose it after comparing ORACLE with another vocal editor): ORACLE's pitch found by
// SwiftF0 (MIT, swift_f0.onnx beside the tests as beside the app) joined with YIN.

#include <catch2/catch_test_macros.hpp>

#include "engine/StemSeparator.h"
#include "engine/Studio.h"
#include "engine/VariAudio.h"

#include <cmath>
#include <random>

using namespace pr7s;

namespace
{
    constexpr double rate = 48000.0;

    void useTestRuntime() { StemRuntime::setLibraryForTests (juce::File (PR7S_ORT_LIBRARY)); }

    // A sung note: eight harmonics, 10 ms in and out, an optional vibrato; `noise`: breath under it.
    juce::AudioBuffer<float> note (double seconds, float midi, float vibrato = 0.0f, float noise = 0.0f, double gap = 0.3)
    {
        juce::AudioBuffer<float> sound (1, (int) ((seconds + gap * 2) * rate));
        sound.clear();
        std::mt19937 random (3);
        std::normal_distribution<float> hiss (0.0f, 1.0f);
        auto phase = 0.0;
        const auto start = (int) (gap * rate), length = (int) (seconds * rate);
        for (int i = 0; i < sound.getNumSamples(); ++i)
            sound.setSample (0, i, noise * hiss (random));
        for (int i = 0; i < length; ++i)
        {
            const auto t = i / rate;
            const auto m = midi + vibrato * (float) std::sin (2.0 * juce::MathConstants<double>::pi * 5.5 * t);
            phase += 2.0 * juce::MathConstants<double>::pi * 440.0 * std::pow (2.0, (m - 69.0) / 12.0) / rate;
            auto v = 0.0;
            for (int k = 1; k <= 8; ++k)
                v += std::sin (k * phase) / k;
            const auto envelope = juce::jmin (1.0, juce::jmin (t / 0.01, (seconds - t) / 0.01));
            sound.addSample (0, start + i, (float) (0.3 * v * envelope));
        }
        return sound;
    }

    float medianBetween (const PitchAnalysis& a, double from, double to)
    {
        std::vector<float> values;
        for (auto t = from; t < to; t += a.hopSeconds)
            if (const auto p = a.pitchAt (t); p > 0.0f)
                values.push_back (p);
        if (values.empty())
            return 0.0f;
        std::nth_element (values.begin(), values.begin() + (long) values.size() / 2, values.end());
        return values[values.size() / 2];
    }

    int voicedBetween (const PitchAnalysis& a, double from, double to)
    {
        auto count = 0;
        for (auto t = from; t < to; t += a.hopSeconds)
            count += a.pitchAt (t) > 0.0f ? 1 : 0;
        return count;
    }

    void writeWav (const juce::File& file, const juce::AudioBuffer<float>& sound)
    {
        file.getParentDirectory().createDirectory();
        file.deleteFile();
        std::unique_ptr<juce::OutputStream> stream (file.createOutputStream());
        auto writer = juce::WavAudioFormat().createWriterFor (stream, juce::AudioFormatWriterOptions{}.withSampleRate (rate).withNumChannels (1)
                                                                           .withBitsPerSample (32)
                                                                           .withSampleFormat (juce::AudioFormatWriterOptions::SampleFormat::floatingPoint));
        writer->writeFromAudioSampleBuffer (sound, 0, sound.getNumSamples());
    }
}

TEST_CASE ("0.314.0: SwiftF0 finds a sung note's pitch, and nothing in silence", "[aipitch]")
{
    useTestRuntime();
    REQUIRE (isAiPitchAvailable());
    const auto sound = note (1.0, 57.0f);   // A3, 220 Hz
    AiPitchFrames ai;
    juce::String error;
    REQUIRE (findAiPitch (sound, rate, 60.0f, 1100.0f, ai, error));
    INFO (error);
    // 1.6 s at 16 ms a frame
    CHECK (std::abs ((int) ai.hz.size() - (int) (1.6 / AiPitchFrames::frameSeconds)) <= 1);
    auto inNote = 0, voicedInNote = 0, voicedInSilence = 0;
    std::vector<float> midis;
    for (size_t i = 0; i < ai.hz.size(); ++i)
    {
        const auto t = (double) i * AiPitchFrames::frameSeconds;
        if (t > 0.35 && t < 1.25)
        {
            ++inNote;
            if (ai.hz[i] > 0.0f)
                ++voicedInNote, midis.push_back ((float) (69.0 + 12.0 * std::log2 (ai.hz[i] / 440.0)));
        }
        if (t < 0.25 || t > 1.35)
            voicedInSilence += ai.hz[i] > 0.0f ? 1 : 0;
    }
    CHECK (voicedInNote >= inNote * 9 / 10);
    CHECK (voicedInSilence == 0);
    std::nth_element (midis.begin(), midis.begin() + (long) midis.size() / 2, midis.end());
    CHECK (std::abs (midis[midis.size() / 2] - 57.0f) < 0.15f);
}

TEST_CASE ("0.314.0: joinAiPitch keeps YIN's detail where it agrees, moves its octave, follows the network elsewhere", "[aipitch]")
{
    PitchAnalysis yin;
    yin.hopSeconds = 0.005;
    yin.frames.resize (40);
    for (size_t f = 0; f < yin.frames.size(); ++f)
        yin.frames[f].midi = 60.3f;          // 30 cents sharp of the network's C4
    yin.frames[10].midi = 72.2f;             // an octave out
    yin.frames[20].midi = 0.0f;              // YIN heard nothing pitched
    yin.frames[30].midi = 66.0f;             // a tritone out: not YIN's to keep
    const auto c4 = (float) (440.0 * std::pow (2.0, (60.0 - 69.0) / 12.0));
    std::vector<float> hz (13, c4), confidence (13, 0.9f);
    hz[12] = 0.0f, confidence[12] = 0.1f;    // the network: nothing pitched from 192 ms (frame 38 on)
    const auto joined = joinAiPitch (yin, hz, confidence, 0.016);
    CHECK (joined.byAi);
    CHECK (std::abs (joined.frames[5].midi - 60.3f) < 1.0e-4f);
    CHECK (std::abs (joined.frames[10].midi - 60.2f) < 1.0e-4f);
    CHECK (std::abs (joined.frames[20].midi - 60.0f) < 1.0e-3f);
    CHECK (std::abs (joined.frames[30].midi - 60.0f) < 1.0e-3f);
    CHECK (joined.frames[39].midi == 0.0f);
    CHECK (std::abs (joined.frames[5].clarity - 0.9f) < 1.0e-4f);
}

TEST_CASE ("0.314.0: ORACLE uses it when on, not under 46.875 Hz, and finds breath unpitched", "[aipitch]")
{
    useTestRuntime();
    Studio studio (false);
    REQUIRE (juce::approximatelyEqual (studio.getEngine().getSampleRate(), rate));
    REQUIRE (studio.canUseAiPitch());
    CHECK_FALSE (studio.getAiPitch());   // (no settings file: YIN unless asked)
    writeWav (studio.getAudioFolder().getChildFile ("breathy.wav"), note (1.0, 64.0f, 0.4f, 0.02f));
    const auto yin = studio.getPitchAnalysis ("breathy.wav");
    REQUIRE (yin != nullptr);
    CHECK_FALSE (yin->byAi);
    studio.setAiPitch (true);
    const auto ai = studio.getPitchAnalysis ("breathy.wav");
    REQUIRE (ai != nullptr);
    CHECK (ai->byAi);
    CHECK (std::abs (medianBetween (*ai, 0.4, 1.2) - 64.0f) < 0.15f);
    CHECK (voicedBetween (*ai, 0.4, 1.2) > 140);
    // The breath before and after: nothing pitched (the network decides).
    CHECK (voicedBetween (*ai, 0.0, 0.25) == 0);
    CHECK (voicedBetween (*ai, 1.38, 1.6) == 0);
    INFO ("YIN pitched " << voicedBetween (*yin, 0.0, 0.25) + voicedBetween (*yin, 1.38, 1.6) << " frames of breath");
    // Segments from it: one note.
    REQUIRE (studio.editVariAudio ("breathy.wav"));
    REQUIRE (studio.getVariAudio ("breathy.wav") != nullptr);
    CHECK (studio.getVariAudio ("breathy.wav")->segments.size() == 1);
    // Lower than SwiftF0 reaches (a drop A bass): YIN alone.
    studio.setPitchRange ("breathy.wav", 25.0f, 450.0f);
    const auto low = studio.getPitchAnalysis ("breathy.wav");
    REQUIRE (low != nullptr);
    CHECK_FALSE (low->byAi);
    studio.setAiPitch (false);
    CHECK_FALSE (studio.getAiPitch());
}
