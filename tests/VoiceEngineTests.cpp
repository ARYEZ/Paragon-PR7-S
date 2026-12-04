// 0.316.0 (the third PitchNet idea the owner chose): ORACLE's AI voice engine (engine/VoiceEngine.h). The real
// network (PC-NSF-HiFiGAN, 56 MB, non-commercial) isn't in the repo: tests/data/voice holds a stand-in with its
// inputs and outputs (tools/stem-models/make_voice_stub.py: every frame's 512 samples = (f0 + the frame's mean
// mel) / 1000) and mel_ref.txt, DiffSinger's own mel (nvSTFT.get_mel) of a test tone, to check ours against.

#include <catch2/catch_test_macros.hpp>

#include "engine/StemSeparator.h"
#include "engine/Studio.h"
#include "engine/VariAudio.h"
#include "engine/VoiceEngine.h"

#include <cmath>

using namespace pr7s;

namespace
{
    juce::File stubFolder() { return juce::File (PR7S_TEST_DATA).getChildFile ("voice"); }
    void useTestRuntime() { StemRuntime::setLibraryForTests (juce::File (PR7S_ORT_LIBRARY)); }

    // make_voice_stub.py's tone (float32, as numpy made it).
    std::vector<float> referenceTone()
    {
        std::vector<float> y (22050);
        for (int i = 0; i < 22050; ++i)
        {
            const auto t = i / 44100.0;
            y[(size_t) i] = (float) (0.3 * std::sin (2 * juce::MathConstants<double>::pi * 220 * t)
                                   + 0.1 * std::sin (2 * juce::MathConstants<double>::pi * 660 * t)
                                   + 0.05 * std::sin (2 * juce::MathConstants<double>::pi * 3000 * t));
        }
        return y;
    }
}

TEST_CASE ("0.316.0: the voice engine's mel is DiffSinger's own (nvSTFT.get_mel)", "[voice]")
{
    int frames = 0;
    const auto mel = voiceMel (referenceTone(), frames);
    juce::StringArray lines;
    lines.addLines (stubFolder().getChildFile ("mel_ref.txt").loadFileAsString());
    REQUIRE (lines.size() > 1);
    const auto head = juce::StringArray::fromTokens (lines[0], " ", "");
    REQUIRE (frames == head[0].getIntValue());   // 43 for half a second
    REQUIRE (mel.size() == (size_t) frames * voiceMels);
    auto worst = 0.0f;
    for (int t = 0; t < frames; ++t)
    {
        const auto values = juce::StringArray::fromTokens (lines[t + 1], " ", "");
        REQUIRE (values.size() == voiceMels);
        for (int m = 0; m < voiceMels; ++m)
        {
            const auto want = values[m].getFloatValue();
            // (the quietest bands are floored at log 1e-5 = -11.5; where the reference is that low, float rounding
            // in the FFT decides: compare the audible ones)
            if (want > -9.0f)
                worst = juce::jmax (worst, std::abs (mel[(size_t) t * voiceMels + (size_t) m] - want));
        }
    }
    INFO ("largest difference " << worst);
    CHECK (worst < 2.0e-3f);
}

TEST_CASE ("0.316.0: voiceRegion feeds each frame its pitch and puts its sound back in place", "[voice]")
{
    useTestRuntime();
    REQUIRE (isVoiceEngineAvailable (stubFolder()));
    juce::AudioBuffer<float> input (2, 22050);
    const auto tone = referenceTone();
    for (int c = 0; c < 2; ++c)
        input.copyFrom (c, 0, tone.data(), 22050);
    juce::AudioBuffer<float> out;
    juce::String error;
    const auto target = [] (double seconds) { return seconds < 0.25 ? 200.0f : (seconds < 0.4 ? 0.0f : 330.0f); };
    REQUIRE (voiceRegion (input, voiceRate, target, voiceModelFile (stubFolder()), out, error, false));
    INFO (error);
    REQUIRE (out.getNumChannels() == 2);
    REQUIRE (out.getNumSamples() == 22050);
    int frames = 0;
    const auto mel = voiceMel (tone, frames);
    for (int t = 0; t < frames - 1; ++t)
    {
        auto mean = 0.0;
        for (int m = 0; m < voiceMels; ++m)
            mean += mel[(size_t) t * voiceMels + (size_t) m];
        mean /= voiceMels;
        const auto hz = target ((double) (t * voiceHop + voiceHop / 2) / voiceRate);
        const auto want = (float) ((hz + mean) / 1000.0);
        for (const auto k : { 0, 256, 511 })
        {
            CHECK (std::abs (out.getSample (0, t * voiceHop + k) - want) < 1.0e-4f);
            CHECK (out.getSample (1, t * voiceHop + k) == out.getSample (0, t * voiceHop + k));
        }
    }
}

TEST_CASE ("0.316.0: renderVariAudio sings edited regions with the voice, a formant change with the stretcher", "[voice]")
{
    constexpr double rate = 48000.0;
    juce::AudioBuffer<float> recording (1, (int) (2.0 * rate));
    for (int i = 0; i < recording.getNumSamples(); ++i)
        recording.setSample (0, i, 0.2f * (float) std::sin (2 * juce::MathConstants<double>::pi * 220 * i / rate));
    PitchAnalysis analysis;
    analysis.frames.resize ((size_t) (2.0 / analysis.hopSeconds) + 1);
    for (auto& f : analysis.frames)
        f.midi = 57.0f;
    std::vector<VariSegment> segments (2);
    segments[0].start = 0.2; segments[0].end = 0.6; segments[0].pitch = 57.0f; segments[0].shift = 2.0f;
    segments[1].start = 1.2; segments[1].end = 1.6; segments[1].pitch = 57.0f; segments[1].formant = 40.0f;
    auto calls = 0;
    std::vector<float> asked;
    const RegionVoice voice = [&] (const juce::AudioBuffer<float>& input, double r, const std::function<float (double)>& targetHz,
                                   juce::AudioBuffer<float>& out)
    {
        ++calls;
        asked.push_back (targetHz (0.25 + 0.2));   // (0.25 s of lead-in, then 0.2 s into the region: inside the segment)
        out.setSize (input.getNumChannels(), input.getNumSamples());
        for (int i = 0; i < out.getNumSamples(); ++i)
            out.setSample (0, i, 0.123f);
        juce::ignoreUnused (r);
        return true;
    };
    const auto made = renderVariAudio (recording, rate, analysis, segments, voice);
    CHECK (calls == 1);   // only the first region: the second has a formant change
    REQUIRE (asked.size() == 1);
    CHECK (std::abs (asked[0] - 246.94f) < 0.1f);   // B3: A3 moved up 2
    CHECK (made.getSample (0, (int) (0.4 * rate)) == 0.123f);
    CHECK (made.getSample (0, (int) (1.4 * rate)) != 0.123f);
    CHECK (made.getSample (0, (int) (1.0 * rate)) == recording.getSample (0, (int) (1.0 * rate)));   // between: untouched
}

TEST_CASE ("0.316.0: the studio uses it once downloaded and on; an edit sings only the region it changed", "[voice]")
{
    useTestRuntime();
    Studio studio (false);
    studio.setStemModelFolderForTests (stubFolder());
    REQUIRE (studio.isVoiceEngineDownloaded());
    CHECK_FALSE (studio.getVoiceEngine());   // (no settings file: off unless asked)
    constexpr double rate = 48000.0;
    juce::AudioBuffer<float> sound (1, (int) (2.0 * rate));
    sound.clear();
    for (auto [from, to, hz] : { std::tuple { 0.1, 0.7, 220.0 }, std::tuple { 1.0, 1.6, 262.0 } })
        for (int i = (int) (from * rate); i < (int) (to * rate); ++i)
        {
            auto v = 0.0;
            for (int k = 1; k <= 6; ++k)
                v += std::sin (2 * juce::MathConstants<double>::pi * hz * k * i / rate) / k;
            sound.setSample (0, i, (float) (0.25 * v));
        }
    const auto file = studio.getAudioFolder().getChildFile ("sung.wav");
    file.getParentDirectory().createDirectory();
    {
        std::unique_ptr<juce::OutputStream> stream (file.createOutputStream());
        auto writer = juce::WavAudioFormat().createWriterFor (stream, juce::AudioFormatWriterOptions{}.withSampleRate (rate).withNumChannels (1)
                                                                           .withBitsPerSample (32)
                                                                           .withSampleFormat (juce::AudioFormatWriterOptions::SampleFormat::floatingPoint));
        writer->writeFromAudioSampleBuffer (sound, 0, sound.getNumSamples());
    }
    const auto track = studio.addAudioTrack (false);
    Part clip;
    clip.length = 4.0;
    clip.audioFile = "sung.wav";
    studio.addPart (track, clip);
    REQUIRE (studio.editVariAudio ("sung.wav"));
    REQUIRE (studio.getVariAudio ("sung.wav")->segments.size() == 2);
    studio.setVoiceEngine (true);
    CHECK (studio.usesVoiceEngine());
    studio.editVariSegments ("sung.wav", { 0 }, [] (VariSegment& s) { s.shift = 2.0f; });
    REQUIRE (studio.getHeardAudio ("sung.wav") != nullptr);
    CHECK (studio.getVoiceRegionsSung() == 1);
    studio.editVariSegments ("sung.wav", { 1 }, [] (VariSegment& s) { s.shift = -1.0f; });
    REQUIRE (studio.getHeardAudio ("sung.wav") != nullptr);
    CHECK (studio.getVoiceRegionsSung() == 2);   // the first region from what was kept: only the second sung
    studio.setVoiceEngine (false);
    CHECK_FALSE (studio.usesVoiceEngine());
    REQUIRE (studio.getHeardAudio ("sung.wav") != nullptr);
    CHECK (studio.getVoiceRegionsSung() == 2);   // the stretcher now
}

TEST_CASE ("0.316.0: the real voice engine sings where it's asked (PARAGON_VOICE_MODELS: the folder with pc_nsf_hifigan.onnx)", "[.voicereal]")
{
    useTestRuntime();
    const juce::File folder (juce::SystemStats::getEnvironmentVariable ("PARAGON_VOICE_MODELS", {}));
    REQUIRE (isVoiceEngineAvailable (folder));
    constexpr double rate = 48000.0;
    juce::AudioBuffer<float> input (1, (int) (2.0 * rate));
    auto phase = 0.0;
    for (int i = 0; i < input.getNumSamples(); ++i)
    {
        phase += 2 * juce::MathConstants<double>::pi * 220.0 * (1.0 + 0.01 * std::sin (2 * juce::MathConstants<double>::pi * 5.5 * i / rate)) / rate;
        auto v = 0.0;
        for (int k = 1; k < 40; ++k)
            v += std::sin (k * phase) / k * std::exp (-0.5 * std::pow ((k * 220.0 - 700.0) / 500.0, 2.0));
        input.setSample (0, i, (float) (0.25 * v));
    }
    for (const auto shift : { 0.0f, 2.0f, -5.0f })
    {
        const auto hz = 220.0f * std::pow (2.0f, shift / 12.0f);
        juce::AudioBuffer<float> out;
        juce::String error;
        const auto started = juce::Time::getMillisecondCounterHiRes();
        REQUIRE (voiceRegion (input, rate, [hz] (double) { return hz; }, voiceModelFile (folder), out, error));
        const auto ms = juce::Time::getMillisecondCounterHiRes() - started;
        AiPitchFrames heard;
        REQUIRE (findAiPitch (out, rate, 60.0f, 1100.0f, heard, error));
        std::vector<float> pitched;
        for (const auto h : heard.hz)
            if (h > 0.0f)
                pitched.push_back (h);
        REQUIRE_FALSE (pitched.empty());
        std::nth_element (pitched.begin(), pitched.begin() + (long) pitched.size() / 2, pitched.end());
        const auto got = pitched[pitched.size() / 2];
        std::cout << "shift " << shift << ": asked " << hz << " Hz, sounds " << got << " Hz, peak " << out.getMagnitude (0, 0, out.getNumSamples())
                  << " (input " << input.getMagnitude (0, 0, input.getNumSamples()) << "), 2 s sung in " << ms << " ms\n";
        CHECK (std::abs (12.0f * std::log2 (got / hz)) < 0.15f);
    }
}
