// (0.324.0) The speed pass: the sections' chords looked at only when they or the blocks changed, the side chain
// resting while the gate and compressor are off.

#include <catch2/catch_test_macros.hpp>

#include "engine/ChannelStrip.h"
#include "engine/ChannelStripDsp.h"
#include "engine/Studio.h"

#include <cmath>

using namespace pr7s;

TEST_CASE ("0.324.0: a change that leaves the chords and blocks alone doesn't compare the blocks' chords", "[speed324]")
{
    Studio studio { false };
    studio.appendSongSection ("Verse", 4);
    studio.appendSongSection ("Chorus", 4);
    studio.addChordTrack();
    studio.setChordEvents ({ { 0.0, Chord { 0, Chord::Type::major } }, { 16.0, Chord { 7, Chord::Type::major } } });
    const auto id = studio.getProject().tracks[0].id;

    const auto before = studio.getChordPasses();
    studio.setVolume (id, -3.0f, true);   // an undo step: the chords looked at, nothing changed
    studio.setVolume (id, -4.0f, true);
    CHECK (studio.getChordPasses() == before);

    // A chord changed: looked at again (and noted).
    studio.setChordEvents ({ { 0.0, Chord { 9, Chord::Type::minor } }, { 16.0, Chord { 7, Chord::Type::major } } });
    CHECK (studio.getChordPasses() > before);
    const auto after = studio.getChordPasses();
    studio.setVolume (id, -5.0f, true);
    CHECK (studio.getChordPasses() == after);

    // A block's length changed: looked at again.
    REQUIRE (studio.setSongSectionBars (1, 8));
    CHECK (studio.getChordPasses() > after);
}

TEST_CASE ("0.324.0: the strip's side chain rests while the gate and compressor are off, and wakes clean", "[speed324][strip]")
{
    StripProcessor strip;
    strip.prepare (48000.0, 512);
    ChannelStrip settings;
    settings.sat.on = true;
    juce::AudioBuffer<float> buffer (2, 512);
    const auto fill = [&buffer] (int block)
    {
        for (int c = 0; c < 2; ++c)
            for (int i = 0; i < 512; ++i)
                buffer.setSample (c, i, 0.5f * std::sin ((float) (block * 512 + i) * 0.05f));
    };
    for (int b = 0; b < 2; ++b)
    {
        fill (b);
        strip.processDynamics (buffer.getArrayOfWritePointers(), 2, 512, settings);
    }
    CHECK_FALSE (strip.isSideChainResting());   // (1024 samples: under 30 ms at 48 kHz)
    for (int b = 2; b < 6; ++b)
    {
        fill (b);
        strip.processDynamics (buffer.getArrayOfWritePointers(), 2, 512, settings);
        // Off and resting: the sound passes untouched.
        for (int i = 0; i < 512; ++i)
            REQUIRE (buffer.getSample (0, i) == 0.5f * std::sin ((float) (b * 512 + i) * 0.05f));
    }
    CHECK (strip.isSideChainResting());

    // The compressor on: it compresses again (after its fade in).
    settings.comp.on = true;
    settings.comp.thresholdDb = -30.0f;
    settings.comp.ratio = 8.0f;
    float loudest = 0.0f;
    for (int b = 6; b < 30; ++b)
    {
        fill (b);
        strip.processDynamics (buffer.getArrayOfWritePointers(), 2, 512, settings);
        if (b > 20)
            loudest = juce::jmax (loudest, buffer.getMagnitude (0, 0, 512));
    }
    CHECK_FALSE (strip.isSideChainResting());
    CHECK (loudest < 0.45f);
}
