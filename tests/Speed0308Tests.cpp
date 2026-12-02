#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include "TestHelpers.h"
#include "engine/Studio.h"
#include "ui/LevelMeter.h"

// (0.308.0) The later round's speed items: what each keeps the same.

using Catch::Matchers::WithinAbs;
using namespace pr7s;

namespace
{
    constexpr double rate = 48000.0;

    juce::AudioBuffer<float> plucks (const std::vector<double>& times, double seconds)
    {
        juce::AudioBuffer<float> sound (2, (int) (seconds * rate));
        sound.clear();
        for (const auto t : times)
        {
            const auto start = (int) (t * rate);
            for (int i = 0; start + i < sound.getNumSamples() && i < (int) (0.3 * rate); ++i)
            {
                const auto value = 0.8f * (float) (std::sin (2.0 * juce::MathConstants<double>::pi * 440.0 * i / rate) * std::exp (-i / (0.15 * rate)));
                for (int c = 0; c < 2; ++c)
                    sound.setSample (c, start + i, value);
            }
        }
        return sound;
    }

    void writeWav (const juce::File& file, const juce::AudioBuffer<float>& sound)
    {
        file.getParentDirectory().createDirectory();
        file.deleteFile();
        std::unique_ptr<juce::OutputStream> stream (file.createOutputStream());
        auto writer = juce::WavAudioFormat().createWriterFor (stream, juce::AudioFormatWriterOptions{}.withSampleRate (rate).withNumChannels (2)
                                                                           .withBitsPerSample (32)
                                                                           .withSampleFormat (juce::AudioFormatWriterOptions::SampleFormat::floatingPoint));
        REQUIRE (writer != nullptr);
        writer->writeFromAudioSampleBuffer (sound, 0, sound.getNumSamples());
    }

    double firstSoundAfter (const std::vector<float>& sound, double from)
    {
        for (auto i = (size_t) (from * rate); i < sound.size(); ++i)
            if (std::abs (sound[i]) > 0.1f)
                return (double) i / rate;
        return -1.0;
    }

    int partAt (Studio& studio, int track, double beat)
    {
        const auto& parts = studio.getProject().findTrack (track)->parts;
        for (int i = 0; i < (int) parts.size(); ++i)
            if (std::abs (parts[(size_t) i].start - beat) < 1.0e-6)
                return i;
        return -1;
    }
}

TEST_CASE ("0.308.0: an edit on one track slices only that track of the linked blocks, and is still copied", "[speed308][links]")
{
    Studio studio (false);
    std::vector<int> tracks { studio.getProject().tracks[0].id };
    for (int i = 0; i < 5; ++i)
        tracks.push_back (studio.addTrack (Instrument {}));
    studio.appendSongSection ("Verse", 4);
    studio.appendSongSection ("Chorus", 4);
    for (const auto t : tracks)
    {
        studio.addPart (t, { 0.0, 16.0, "Verse", { { 0.0, 1.0, 57, 0.8f } } });
        studio.addPart (t, { 16.0, 16.0, "Chorus", { { 0.0, 1.0, 60, 0.8f } } });
    }
    studio.appendSongSection ("Chorus", 4);   // (a linked copy, at 32, its music carried from the first)
    REQUIRE (studio.isSongSectionLinked (2));
    REQUIRE (partAt (studio, tracks[3], 32.0) >= 0);
    studio.renameTrack (tracks[0], "Look");   // (an undo step: the first look after the copy was made, every track read)

    const auto index = partAt (studio, tracks[3], 16.0);
    REQUIRE (index >= 0);
    studio.setNotes (tracks[3], index, { { 0.0, 1.0, 64, 0.8f }, { 2.0, 1.0, 67, 0.8f } });
    CHECK (studio.getLinkTracksSliced() <= 4);   // (one track, each linked block, sliced to look and once more after the write)
    const auto copy = partAt (studio, tracks[3], 32.0);
    REQUIRE (copy >= 0);
    CHECK (studio.getProject().findTrack (tracks[3])->parts[(size_t) copy].notes.size() == 2);
    // The other tracks' copies untouched.
    CHECK (studio.getProject().findTrack (tracks[1])->parts[(size_t) partAt (studio, tracks[1], 32.0)].notes.size() == 1);

    // Another track, edited in the copy: the first follows.
    const auto other = partAt (studio, tracks[5], 32.0);
    studio.setNotes (tracks[5], other, { { 1.0, 1.0, 70, 0.8f } });
    CHECK (studio.getLinkTracksSliced() <= 4);
    CHECK (studio.getProject().findTrack (tracks[5])->parts[(size_t) partAt (studio, tracks[5], 16.0)].notes.front().pitch == 70);
    // And one undo puts both back.
    studio.undo();
    CHECK (studio.getProject().findTrack (tracks[5])->parts[(size_t) partAt (studio, tracks[5], 16.0)].notes.front().pitch == 60);
    CHECK (studio.getProject().findTrack (tracks[5])->parts[(size_t) partAt (studio, tracks[5], 32.0)].notes.front().pitch == 60);
}

TEST_CASE ("0.308.0: automation lanes are shared with the undo history until one is changed", "[speed308][automation]")
{
    Studio studio (false);
    const auto track = studio.getProject().tracks[0].id;
    const auto other = studio.addTrack (Instrument {});
    studio.setAutomationOpen (track, true);
    studio.setAutomationOpen (other, true);
    studio.setAutomationPoints (track, 0, { { 0.0, 0.2f }, { 4.0, 0.8f } });
    studio.setAutomationPoints (other, 0, { { 0.0, 0.5f } });
    const auto kept = studio.getProject().findTrack (other)->automation;   // (a copy: shares the list)
    REQUIRE (kept.sharesWith (studio.getProject().findTrack (other)->automation));
    // A change to the first track's lane: the second's still shared (not copied by the undo step).
    studio.setAutomationPoints (track, 0, { { 0.0, 0.1f }, { 4.0, 0.9f } });
    CHECK (kept.sharesWith (studio.getProject().findTrack (other)->automation));
    // Undo and redo still give each step's points.
    studio.undo();
    CHECK_THAT (studio.getProject().findTrack (track)->automation[0].points[0].value, WithinAbs (0.2, 1.0e-6));
    studio.redo();
    CHECK_THAT (studio.getProject().findTrack (track)->automation[0].points[0].value, WithinAbs (0.1, 1.0e-6));
}

TEST_CASE ("0.308.0: the meters drawn from their pictures look as drawn segment by segment", "[speed308][meters]")
{
    for (const auto scale : { 1.0f, 2.0f })
        for (const auto vertical : { true, false })
            for (const auto lit : { 0.0f, 0.37f, 0.81f, 1.0f })
            {
                const auto area = vertical ? juce::Rectangle<float> (3.4f, 2.6f, 9.0f, 150.0f) : juce::Rectangle<float> (2.3f, 3.0f, 120.0f, 6.0f);
                const auto draw = [&] (bool pictures)
                {
                    juce::Image image (juce::Image::ARGB, (int) (160 * scale), (int) (160 * scale), true, juce::SoftwareImageType());
                    juce::Graphics g (image);
                    g.addTransform (juce::AffineTransform::scale (scale));
                    g.fillAll (juce::Colour (0xff201c22));
                    if (pictures)
                        LevelMeter::paintSegments (g, area, lit, 0.9f, vertical);
                    else
                        LevelMeter::paintSegmentsDirect (g, area, lit, 0.9f, vertical);
                    return image;
                };
                const auto a = draw (true), b = draw (false);
                auto worst = 0;
                for (int y = 0; y < a.getHeight(); ++y)
                    for (int x = 0; x < a.getWidth(); ++x)
                    {
                        const auto p = a.getPixelAt (x, y), q = b.getPixelAt (x, y);
                        worst = juce::jmax (worst, std::abs ((int) p.getRed() - (int) q.getRed()), std::abs ((int) p.getGreen() - (int) q.getGreen()),
                                            std::abs ((int) p.getBlue() - (int) q.getBlue()));
                    }
                INFO ("scale " << scale << (vertical ? " vertical" : " across") << " lit " << lit);
                CHECK (worst <= 32);   // (one row at the lit stretch's edge, part glow part unlit segment)
            }
    // Each size made once.
    const auto made = LevelMeter::getPicturesMade();
    juce::Image image (juce::Image::ARGB, 50, 200, true, juce::SoftwareImageType());
    juce::Graphics g (image);
    for (int i = 0; i < 10; ++i)
        LevelMeter::paintSegments (g, { 4.0f, 4.0f, 8.0f, 180.0f }, (float) i / 10.0f, -1.0f);
    CHECK (LevelMeter::getPicturesMade() <= made + 1);
}

TEST_CASE ("0.308.0: a warped clip is stretched on a thread of its own while playing, and heard when done", "[speed308][warp]")
{
    Studio studio (false);
    studio.setAsyncWarp (true);
    const auto trackId = studio.addAudioTrack (true);
    writeWav (studio.getAudioFolder().getChildFile ("take.wav"), plucks ({ 0.5, 1.0, 1.5 }, 2.5));
    Part clip;
    clip.length = 5.0;
    clip.audioFile = "take.wav";
    clip.name = "take";
    studio.addPart (trackId, clip);
    const auto id = studio.getProject().findTrack (trackId)->parts[0].id;
    REQUIRE (studio.createWarpFromHitpoints ({ id }));
    REQUIRE (studio.moveWarpMarker (id, 2, 2.4));
    // Not made in the update: on its thread, then given to the engine.
    REQUIRE (studio.waitForWarpsForTests());
    studio.setPosition (0.0);
    studio.play();
    const auto heard = renderSamples (studio.getEngine(), (int) (2.0 * rate), 512);
    studio.stop();
    CHECK_THAT (firstSoundAfter (heard, 1.1), WithinAbs (1.2, 0.01));

    // Moved again: the old stretch plays until the new one's made, then the new one.
    REQUIRE (studio.moveWarpMarker (id, 2, 2.8));
    CHECK (studio.getWarpsPending() <= 1);
    REQUIRE (studio.waitForWarpsForTests());
    studio.setPosition (0.0);
    studio.play();
    const auto again = renderSamples (studio.getEngine(), (int) (2.0 * rate), 512);
    studio.stop();
    CHECK_THAT (firstSoundAfter (again, 1.1), WithinAbs (1.4, 0.01));
}
