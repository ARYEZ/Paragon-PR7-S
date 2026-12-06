// 0.315.0 (the owner chose it from PitchNet's ideas): breaths and "s" sounds found in a recording (engine/
// BreathFinder.h, ported from PitchNet's detector) and turned up or down in ORACLE.

#include <catch2/catch_test_macros.hpp>

#include "engine/BreathFinder.h"
#include "engine/Studio.h"
#include "engine/VariAudio.h"
#include "ui/Finish.h"
#include "ui/ParagonLookAndFeel.h"
#include "ui/VariAudioEditor.h"

#include <cmath>
#include <random>

using namespace pr7s;

namespace
{
    constexpr double rate = 48000.0;

    // Noise through a simple band: `low` / `high` Hz (one-pole filters).
    void addNoise (juce::AudioBuffer<float>& b, double from, double to, float level, double low, double high, unsigned seed)
    {
        std::mt19937 random (seed);
        std::normal_distribution<float> n (0.0f, 1.0f);
        const auto a = (int) (from * rate), z = juce::jmin (b.getNumSamples(), (int) (to * rate));
        const auto kHigh = (float) std::exp (-2.0 * juce::MathConstants<double>::pi * high / rate);
        const auto kLow = (float) std::exp (-2.0 * juce::MathConstants<double>::pi * low / rate);
        auto lp = 0.0f, lp2 = 0.0f;
        for (int i = a; i < z; ++i)
        {
            const auto x = n (random);
            lp = (1.0f - kHigh) * x + kHigh * lp;      // under `high`
            lp2 = (1.0f - kLow) * lp + kLow * lp2;      // what's under `low`, taken off
            const auto edge = (float) juce::jmin (1.0, juce::jmin ((i - a) / (0.01 * rate), (z - i) / (0.01 * rate)));
            b.addSample (0, i, level * (lp - lp2) * edge);
        }
    }

    void addNote (juce::AudioBuffer<float>& b, double from, double to, float midi)
    {
        auto phase = 0.0;
        const auto hz = 440.0 * std::pow (2.0, (midi - 69.0) / 12.0);
        for (int i = (int) (from * rate); i < (int) (to * rate); ++i)
        {
            const auto t = i / rate - from;
            phase += 2.0 * juce::MathConstants<double>::pi * hz / rate;
            auto v = 0.0;
            for (int k = 1; k <= 8; ++k)
                v += std::sin (k * phase) / k;
            const auto edge = juce::jmin (1.0, juce::jmin (t / 0.01, (to - from - t) / 0.01));
            b.addSample (0, i, (float) (0.3 * v * edge));
        }
    }

    // A take: a breath (0.1-0.45 s, 1-4 kHz noise), a note (0.5-1.0 s), an "s" (1.0-1.09 s, 5-12 kHz noise)
    // straight after it, a note (1.12-1.6 s), a quiet room under it all.
    juce::AudioBuffer<float> take()
    {
        juce::AudioBuffer<float> b (1, (int) (1.9 * rate));
        b.clear();
        addNoise (b, 0.0, 1.9, 0.0005f, 100.0, 8000.0, 1);
        addNoise (b, 0.1, 0.45, 0.25f, 1000.0, 4000.0, 2);
        addNote (b, 0.5, 1.0, 64.0f);
        addNoise (b, 1.0, 1.09, 0.5f, 5000.0, 12000.0, 3);
        addNote (b, 1.12, 1.6, 62.0f);
        return b;
    }

    int countBetween (const std::vector<NoiseKind>& kinds, double hop, double from, double to, NoiseKind kind)
    {
        auto n = 0;
        for (size_t f = 0; f < kinds.size(); ++f)
            if (const auto t = (double) f * hop; t >= from && t < to && kinds[f] == kind)
                ++n;
        return n;
    }
}

TEST_CASE ("0.315.0: a breath and an \"s\" are found where they are, nothing in the notes", "[breaths]")
{
    const auto sound = take();
    const auto analysis = analysePitch (sound, rate);
    std::vector<bool> pitched;
    for (const auto& f : analysis.frames)
        pitched.push_back (f.isVoiced());
    const auto kinds = findNoises (sound, rate, analysis.hopSeconds, pitched);
    REQUIRE (kinds.size() == analysis.frames.size());
    const auto hop = analysis.hopSeconds;
    CHECK (countBetween (kinds, hop, 0.15, 0.40, NoiseKind::breath) >= 40);     // of 50 frames
    CHECK (countBetween (kinds, hop, 1.01, 1.08, NoiseKind::sibilant) >= 10);   // of 14
    CHECK (countBetween (kinds, hop, 0.55, 0.95, NoiseKind::breath) + countBetween (kinds, hop, 0.55, 0.95, NoiseKind::sibilant) == 0);
    CHECK (countBetween (kinds, hop, 1.17, 1.55, NoiseKind::breath) + countBetween (kinds, hop, 1.17, 1.55, NoiseKind::sibilant) == 0);
    CHECK (countBetween (kinds, hop, 1.7, 1.9, NoiseKind::breath) + countBetween (kinds, hop, 1.7, 1.9, NoiseKind::sibilant) == 0);
}

TEST_CASE ("0.315.0: noiseGains: the level on each kind, eased over 5 ms, nothing when both are 0 dB", "[breaths]")
{
    std::vector<NoiseKind> kinds (100, NoiseKind::none);
    for (int f = 20; f < 40; ++f) kinds[(size_t) f] = NoiseKind::breath;
    for (int f = 60; f < 70; ++f) kinds[(size_t) f] = NoiseKind::sibilant;
    CHECK (noiseGains (kinds, 0.005, rate, 24000, 0.0f, 0.0f).empty());
    const auto g = noiseGains (kinds, 0.005, rate, 24000, -60.0f, -6.0f);
    REQUIRE (g.size() == 24000);
    CHECK (g[(size_t) (0.05 * rate)] == 1.0f);
    CHECK (g[(size_t) (0.15 * rate)] == 0.0f);                                              // a breath, silenced
    CHECK (std::abs (g[(size_t) (0.32 * rate)] - juce::Decibels::decibelsToGain (-6.0f)) < 1.0e-5f);   // an "s"
    // Eased: halfway at the edge (frame 20's start: 19.5 hops), all the way 2.5 ms either side.
    const auto edge = (int) std::lround (19.5 * 0.005 * rate);
    CHECK (std::abs (g[(size_t) edge] - 0.5f) < 0.03f);
    CHECK (g[(size_t) (edge - 125)] > 0.99f);
    CHECK (g[(size_t) (edge + 125)] < 0.01f);
}

namespace
{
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

    float peakBetween (const juce::AudioBuffer<float>& b, double from, double to)
    {
        return b.getMagnitude (0, (int) (from * rate), (int) ((to - from) * rate));
    }
}

TEST_CASE ("0.315.0: ORACLE's BREATHS and \"S\" SOUNDS levels: heard, the notes untouched, undone, saved", "[breaths]")
{
    Studio studio (false);
    REQUIRE (juce::approximatelyEqual (studio.getEngine().getSampleRate(), rate));
    writeWav (studio.getAudioFolder().getChildFile ("take.wav"), take());
    const auto track = studio.addAudioTrack (false);
    Part clip;
    clip.length = 4.0;
    clip.audioFile = "take.wav";
    studio.addPart (track, clip);
    REQUIRE (studio.editVariAudio ("take.wav"));
    const auto original = studio.getAudio ("take.wav");
    REQUIRE (original != nullptr);
    CHECK (studio.getHeardAudio ("take.wav") == original);   // nothing changed: the recording itself

    studio.setVariNoiseLevels ("take.wav", -60.0f, -12.0f);
    const auto heard = studio.getHeardAudio ("take.wav");
    REQUIRE (heard != nullptr);
    REQUIRE (heard != original);
    CHECK (peakBetween (heard->sound, 0.15, 0.40) < 0.01f * peakBetween (original->sound, 0.15, 0.40));   // the breath: gone
    const auto s = peakBetween (heard->sound, 1.02, 1.07) / peakBetween (original->sound, 1.02, 1.07);
    CHECK (s < 0.3f);   // the "s": 12 dB down (0.25)
    CHECK (s > 0.2f);
    // The notes: sample for sample.
    for (auto t : { 0.6, 0.8, 1.3, 1.5 })
        CHECK (heard->sound.getSample (0, (int) (t * rate)) == original->sound.getSample (0, (int) (t * rate)));

    studio.undo();
    CHECK_FALSE (studio.getVariAudio ("take.wav")->changesNoises());
    studio.redo();
    CHECK (juce::approximatelyEqual (studio.getVariAudio ("take.wav")->breathDb, -60.0f));

    const auto file = studio.getAudioFolder().getSiblingFile ("breaths.pr7s");
    REQUIRE (studio.save (file));
    Studio again (false);
    juce::String problems;
    REQUIRE (again.open (file, problems));
    REQUIRE (again.getVariAudio ("take.wav") != nullptr);
    CHECK (juce::approximatelyEqual (again.getVariAudio ("take.wav")->breathDb, -60.0f));
    CHECK (juce::approximatelyEqual (again.getVariAudio ("take.wav")->sibilantDb, -12.0f));
    file.deleteFile();
}

TEST_CASE ("0.324.0: a breath level's drag multiplies the kept pitch-edited sound, no new render", "[breaths][speed324]")
{
    auto make = [] (Studio& studio)
    {
        writeWav (studio.getAudioFolder().getChildFile ("take.wav"), take());
        const auto track = studio.addAudioTrack (false);
        Part clip;
        clip.length = 4.0;
        clip.audioFile = "take.wav";
        studio.addPart (track, clip);
        REQUIRE (studio.editVariAudio ("take.wav"));
        studio.editVariSegments ("take.wav", { 0 }, [] (VariSegment& s) { s.shift = 1.0f; });
    };
    Studio studio (false);
    make (studio);
    REQUIRE (studio.getHeardAudio ("take.wav") != nullptr);
    const auto renders = studio.getVariRenders();
    CHECK (renders >= 1);

    // A drag: many steps, none undoable; the pitch edit isn't rendered again.
    for (int step = 0; step <= 12; ++step)
    {
        studio.setVariNoiseLevels ("take.wav", -5.0f * (float) step, -1.0f * (float) step, false);
        REQUIRE (studio.getHeardAudio ("take.wav") != nullptr);
    }
    studio.setVariNoiseLevels ("take.wav", -60.0f, -12.0f, true);
    const auto heard = studio.getHeardAudio ("take.wav");
    CHECK (studio.getVariRenders() == renders);

    // The same as a studio rendering it once with those levels.
    Studio fresh (false);
    make (fresh);
    fresh.setVariNoiseLevels ("take.wav", -60.0f, -12.0f, true);
    const auto expected = fresh.getHeardAudio ("take.wav");
    REQUIRE (heard != nullptr);
    REQUIRE (expected != nullptr);
    REQUIRE (heard->sound.getNumSamples() == expected->sound.getNumSamples());
    bool same = true;
    for (int c = 0; c < heard->sound.getNumChannels(); ++c)
        for (int i = 0; i < heard->sound.getNumSamples(); ++i)
            same = same && heard->sound.getSample (c, i) == expected->sound.getSample (c, i);
    CHECK (same);

    // A pitch edit does render again.
    studio.editVariSegments ("take.wav", { 0 }, [] (VariSegment& s) { s.shift = 2.0f; });
    REQUIRE (studio.getHeardAudio ("take.wav") != nullptr);
    CHECK (studio.getVariRenders() == renders + 1);
}

TEST_CASE ("Snapshot: ORACLE with breaths and \"s\" sounds shaded", "[.][snapshot-breaths]")
{
    const auto path = juce::SystemStats::getEnvironmentVariable ("PARAGON_SNAPSHOT", "breaths.png");
    const auto finish = juce::SystemStats::getEnvironmentVariable ("PARAGON_SNAPSHOT_FINISH", {});
    Finish::set (finish == "black" ? Finish::Type::pearlBlack : finish == "neon" ? Finish::Type::pearlWhiteNeon : Finish::Type::pearlWhite, false);
    ParagonLookAndFeel lookAndFeel;
    juce::LookAndFeel::setDefaultLookAndFeel (&lookAndFeel);
    {
        Studio studio (false);
        writeWav (studio.getAudioFolder().getChildFile ("take.wav"), take());
        const auto track = studio.addAudioTrack (false);
        Part clip;
        clip.length = 4.0;
        clip.audioFile = "take.wav";
        studio.addPart (track, clip);
        const auto partId = studio.getProject().findTrack (track)->parts.front().id;
        VariAudioEditor editor (studio, partId);
        editor.setSize (1400, 720);
        editor.analyse();
        studio.setVariNoiseLevels ("take.wav", -12.0f, -6.0f);
        editor.fitView();
        const auto image = editor.createComponentSnapshot (editor.getLocalBounds(), true, 1.0f);
        juce::File (path).deleteFile();
        juce::FileOutputStream out { juce::File (path) };
        juce::PNGImageFormat().writeImageToStream (image, out);
    }
    juce::LookAndFeel::setDefaultLookAndFeel (nullptr);
}
