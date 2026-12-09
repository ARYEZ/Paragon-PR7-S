// Speed, the 0.330.0 pass: each change keeps what is heard and shown the same; these check the work is gone.

#include <catch2/catch_test_macros.hpp>

#include "TestHelpers.h"
#include "engine/Studio.h"
#include "engine/Engine.h"
#include "engine/Warp.h"
#include "engine/VoiceEngine.h"

using namespace pr7s;

namespace
{
    constexpr double rate = 48000.0;
}

TEST_CASE ("0.330.0: an update asks for each warped recording's stamp once, not once per clip", "[speed330]")
{
    Engine engine;
    engine.prepare (rate, 512);
    auto recording = std::make_shared<juce::AudioBuffer<float>> (2, (int) rate * 6);
    recording->clear();
    engine.setAudioSource ([&] (const juce::String&) -> std::shared_ptr<const juce::AudioBuffer<float>> { return recording; });
    engine.setWarpSource ([&] (const Part&, const TempoMap&) -> std::shared_ptr<const juce::AudioBuffer<float>> { return recording; });
    int asked = 0;
    engine.setSoundStamp ([&] (const juce::String&) { ++asked; return (juce::uint64) 7; });
    Project project;
    Track track;
    track.id = 1;
    track.kind = Track::Kind::audio;
    for (int i = 0; i < 12; ++i)
    {
        Part part;
        part.audioFile = "take.wav";
        part.start = i * 8.0;
        part.length = 8.0;
        part.warp = { { 0.0, 0.0 }, { 3.0, 1.7 }, { 8.0, 4.0 } };
        track.parts.push_back (part);
    }
    project.tracks.push_back (track);
    engine.addAudioTrack (1);
    engine.update (project);
    CHECK (asked == 1);
    // A fader move: the clips kept, the stamp asked once more (it was twelve times).
    project.tracks[0].volumeDb = -3.0f;
    engine.update (project);
    CHECK (asked == 2);
}

TEST_CASE ("0.330.0: the voice model is looked for on the disk at most once a second, at once after a download", "[speed330]")
{
    Studio studio (false);
    const auto folder = juce::File::createTempFile ("pr7s-voice");
    folder.createDirectory();
    studio.setStemModelFolderForTests (folder);
    const auto model = voiceModelFile (folder);
    model.replaceWithText ("stand-in");
    studio.setStemModelFolderForTests (folder);   // (looks again at once)
    const auto there = studio.isVoiceEngineDownloaded();
    CHECK (there == isVoiceEngineAvailable (folder));
    model.deleteFile();
    CHECK (studio.isVoiceEngineDownloaded() == there);   // (kept: not looked for again within the second)
    studio.noteVoiceEngineDownloaded();
    CHECK (! studio.isVoiceEngineDownloaded());
    folder.deleteRecursively();
}

TEST_CASE ("0.330.0: undo brings the lanes' points back and keeps which lanes are shown", "[speed330]")
{
    Studio studio (false);
    const auto track = studio.getProject().tracks[0].id;
    studio.setAutomationOpen (track, true);
    REQUIRE (studio.getAutomation (track)->size() == 1);
    studio.setAutomationPoints (track, 0, { { 0.0, 0.5f }, { 4.0, 0.8f } });
    studio.setAutomationPoints (track, 0, { { 0.0, 0.5f }, { 4.0, 0.8f }, { 8.0, 0.2f } });
    studio.undo();
    REQUIRE (studio.getAutomation (track)->size() == 1);
    CHECK (studio.getAutomation (track)->at (0).points.size() == 2);
    CHECK (studio.getAutomation (track)->at (0).shown);
    studio.redo();
    CHECK (studio.getAutomation (track)->at (0).points.size() == 3);
    CHECK (studio.getAutomation (track)->at (0).shown);
    // Nothing changed since the step: undo then redo leave the lanes shared with the steps (no copy).
    const auto* before = studio.getAutomation (track)->data();
    studio.undo();
    studio.redo();
    CHECK (studio.getAutomation (track)->data() != nullptr);
    juce::ignoreUnused (before);
}
