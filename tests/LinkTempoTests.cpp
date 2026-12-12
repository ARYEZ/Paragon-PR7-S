// 0.332.0 (the owner: "LINK TEMPO doesnt do anything" on a 120 BPM drum loop in a 100 BPM song): a loop the
// MediaBay has no tempo for gets one from a number in its name, else by ear, so LINK TEMPO stretches it.

#include <catch2/catch_test_macros.hpp>

#include "engine/Studio.h"

using namespace pr7s;

namespace
{
    // A drum-ish loop: a short burst on every beat at `bpm`, `beats` long, louder on each bar's first.
    Studio::AudioData loopAt (double bpm, int beats, double rate = 44100.0)
    {
        Studio::AudioData data;
        data.sampleRate = rate;
        const auto beatSamples = rate * 60.0 / bpm;
        const auto length = (int) std::llround (beatSamples * beats);
        data.sound.setSize (2, length);
        data.sound.clear();
        juce::Random random (7);
        for (int b = 0; b < beats; ++b)
        {
            const auto at = (int) std::llround (b * beatSamples);
            const auto level = b % 4 == 0 ? 0.9f : 0.5f;
            for (int i = 0; i < 2000 && at + i < length; ++i)
            {
                const auto v = level * (random.nextFloat() * 2.0f - 1.0f) * std::exp (-(float) i / 400.0f);
                data.sound.setSample (0, at + i, v);
                data.sound.setSample (1, at + i, v);
            }
        }
        return data;
    }

    juce::File writeLoop (const juce::File& folder, const juce::String& name, const Studio::AudioData& data)
    {
        const auto file = folder.getChildFile (name);
        file.deleteFile();
        juce::WavAudioFormat wav;
        std::unique_ptr<juce::AudioFormatWriter> writer (wav.createWriterFor (new juce::FileOutputStream (file), data.sampleRate, 2, 16, {}, 0));
        writer->writeFromAudioSampleBuffer (data.sound, 0, data.sound.getNumSamples());
        return file;
    }
}

TEST_CASE ("0.332.0: LINK TEMPO finds a loop's tempo from a number in its name, else by ear", "[mediabay][linktempo]")
{
    const auto folder = juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("PR7S-linktempo");
    folder.createDirectory();
    Studio studio (false);
    studio.setTempo (100.0);
    Studio::MediaPreviewOptions options;
    options.linkTempo = true;
    studio.setMediaPreviewOptions (options);

    // A number of its own in the name, which the length fits: two bars at 120 (4 s) to 100 (4.8 s).
    const auto named = loopAt (120.0, 8);
    const auto namedFile = writeLoop (folder, "Rock Beat 120.wav", named);
    CHECK (studio.loopTempo (namedFile, named) == 120.0);
    auto plan = studio.planMediaPreview (namedFile, named.seconds(), &named);
    CHECK (std::abs (plan.lengthFactor - 1.2) < 1e-6);
    CHECK (plan.lockBeats == 8.0);
    CHECK (studio.getMediaPreviewTempo().fileBpm == 120.0);
    CHECK (studio.getMediaPreviewTempo().guessed);

    // No number: heard. The same two bars at 120, named nothing useful.
    const auto heardFile = writeLoop (folder, "Groove_A.wav", named);
    CHECK (std::abs (studio.loopTempo (heardFile, named) - 120.0) < 0.01);
    plan = studio.planMediaPreview (heardFile, named.seconds(), &named);
    CHECK (std::abs (plan.lengthFactor - 1.2) < 1e-3);
    // And at 90 (a bar).
    const auto slower = loopAt (90.0, 4);
    const auto slowFile = writeLoop (folder, "Kit Loop Dry.wav", slower);
    CHECK (std::abs (studio.loopTempo (slowFile, slower) - 90.0) < 0.01);

    // A number the length doesn't fit isn't taken ("Take 85" of a 120 loop), and a one-shot gets none.
    const auto takeFile = writeLoop (folder, "Take 85.wav", named);
    CHECK (std::abs (studio.loopTempo (takeFile, named) - 120.0) < 0.01);
    const auto hit = loopAt (120.0, 1);
    Studio::AudioData shortHit;
    shortHit.sampleRate = hit.sampleRate;
    shortHit.sound.makeCopyOf (hit.sound);
    shortHit.sound.setSize (2, 8000, true);
    CHECK (studio.loopTempo (writeLoop (folder, "Snare 02.wav", shortHit), shortHit) == 0.0);

    // LINK TEMPO off: played as it is.
    options.linkTempo = false;
    studio.setMediaPreviewOptions (options);
    CHECK (studio.planMediaPreview (namedFile, named.seconds(), &named).lengthFactor == 1.0);
    folder.deleteRecursively();
}

TEST_CASE ("0.333.0: a loop placed from the MediaBay with LINK TEMPO is warped to the song's tempo", "[mediabay][linktempo]")
{
    const auto folder = juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("PR7S-linktempo-import");
    folder.createDirectory();
    Studio studio (false);
    studio.setTempo (100.0);
    const auto loop = loopAt (120.0, 8);   // two bars at 120: 4 seconds
    const auto file = writeLoop (folder, "Rock Beat 120.wav", loop);

    juce::String error;
    const auto plain = studio.importAudio ({ file }, 0, 0.0, error, true, false);
    const auto* plainTrack = studio.getProject().findTrack (plain);
    REQUIRE (plainTrack != nullptr);
    REQUIRE (plainTrack->parts.size() == 1);
    CHECK (std::abs (plainTrack->parts[0].length - 4.0 * 100.0 / 60.0) < 1e-6);   // as it is: 6.67 beats at 100
    CHECK_FALSE (plainTrack->parts[0].isWarped());

    const auto linked = studio.importAudio ({ file }, 0, 0.0, error, true, true);
    const auto* track = studio.getProject().findTrack (linked);
    REQUIRE (track != nullptr);
    REQUIRE (track->parts.size() == 1);
    const auto& clip = track->parts[0];
    CHECK (std::abs (clip.length - 8.0) < 1e-6);   // its eight beats, at the song's 100 (4.8 seconds)
    REQUIRE (clip.isWarped());
    CHECK (std::abs (clip.warp.back().seconds - 4.0) < 1e-3);
    CHECK (std::abs (clip.warp.back().beat - 8.0) < 1e-6);
    CHECK (std::abs (studio.importedLoopBeats (file, 4.0) - 8.0) < 1e-6);

    // A one-shot (no tempo found) is placed as it is either way.
    Studio::AudioData hit;
    hit.sampleRate = loop.sampleRate;
    hit.sound.makeCopyOf (loop.sound);
    hit.sound.setSize (2, 8000, true);
    const auto hitTrack = studio.importAudio ({ writeLoop (folder, "Snare 02.wav", hit) }, 0, 0.0, error, true, true);
    REQUIRE (studio.getProject().findTrack (hitTrack) != nullptr);
    CHECK_FALSE (studio.getProject().findTrack (hitTrack)->parts[0].isWarped());
    folder.deleteRecursively();
}
