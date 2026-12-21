// (0.348.0, the owner asked) FIND THEM: missing recordings looked for by file name in a chosen folder.
#include <catch2/catch_test_macros.hpp>

#include "TestHelpers.h"
#include "engine/Studio.h"

using namespace pr7s;

namespace
{
    void writeWav (const juce::File& file, double seconds = 0.5)
    {
        file.getParentDirectory().createDirectory();
        file.deleteFile();
        std::unique_ptr<juce::OutputStream> stream (file.createOutputStream());
        auto writer = juce::WavAudioFormat().createWriterFor (stream, juce::AudioFormatWriterOptions{}.withSampleRate (44100.0)
                                                                          .withNumChannels (1).withBitsPerSample (24));
        REQUIRE (writer != nullptr);
        juce::AudioBuffer<float> sound (1, (int) (44100 * seconds));
        for (int i = 0; i < sound.getNumSamples(); ++i)
            sound.setSample (0, i, 0.3f * (float) std::sin (i * 0.05));
        writer->writeFromAudioSampleBuffer (sound, 0, sound.getNumSamples());
    }

    juce::File songWith (const juce::File& folder, const std::vector<juce::String>& recordings)
    {
        const auto song = folder.getChildFile ("Moved.pr7s");
        Studio studio (false);
        const auto audio = studio.addAudioTrack (false);
        auto project = studio.getProject();
        auto beat = 0.0;
        for (const auto& name : recordings)
        {
            Part clip;
            clip.start = beat;
            clip.length = 1.0;
            clip.audioFile = name;
            project.findTrack (audio)->parts.push_back (clip);
            beat += 2.0;
        }
        REQUIRE (project.toXml()->writeTo (song));
        return song;
    }
}

TEST_CASE ("0.348.0: a recording the song kept in its audio folder is found and copied back", "[studio][findmissing]")
{
    const auto folder = juce::File::createTempFile ("pr7s-findmissing");
    folder.createDirectory();
    const auto song = songWith (folder, { "take 1.wav", "take 2.wav" });
    const auto elsewhere = folder.getChildFile ("Backup drive");
    writeWav (elsewhere.getChildFile ("old songs").getChildFile ("Moved Audio").getChildFile ("Take 1.WAV"));   // (any case)
    writeWav (elsewhere.getChildFile ("notes.wav"));
    Studio studio (false);
    juce::String problems;
    REQUIRE (studio.open (song, problems));
    REQUIRE (studio.getMissingRecordingNames().size() == 2);

    const auto result = studio.findMissingRecordings (elsewhere);
    CHECK (result.found == 1);
    CHECK (result.stillMissing == juce::StringArray { "take 2.wav" });
    CHECK (studio.getAudioFolder().getChildFile ("take 1.wav").existsAsFile());
    CHECK (studio.getAudio ("take 1.wav") != nullptr);
    CHECK (studio.getMissingRecordingNames() == juce::StringArray { "take 2.wav" });
    // The clip kept its name: the song is whole again where it always looked.
    CHECK (studio.getProject().tracks.back().parts[0].audioFile == "take 1.wav");

    // Nothing more in that folder: nothing changes.
    const auto again = studio.findMissingRecordings (elsewhere);
    CHECK (again.found == 0);
    CHECK (studio.getMissingRecordingNames().size() == 1);
    folder.deleteRecursively();
}

TEST_CASE ("0.348.0: a recording played from elsewhere is pointed at where it's found, its ORACLE edits with it", "[studio][findmissing]")
{
    const auto folder = juce::File::createTempFile ("pr7s-findmissing");
    folder.createDirectory();
    const auto old = folder.getChildFile ("gone").getChildFile ("Vox").getChildFile ("lead.wav").getFullPathName();
    const auto song = songWith (folder, { old });
    {
        auto xml = juce::XmlDocument::parse (song);
        REQUIRE (xml != nullptr);
        auto project = Project::fromXml (*xml);
        REQUIRE (project.has_value());
        Project::VariSegment segment;
        segment.start = 0.0;
        segment.end = 0.2;
        segment.pitch = 60.0;
        segment.shift = 2.0;
        project->variAudio[old].segments.push_back (segment);
        REQUIRE (project->toXml()->writeTo (song));
    }
    const auto drive = folder.getChildFile ("New drive");
    writeWav (drive.getChildFile ("a").getChildFile ("lead.wav"));                     // (shorter, but not its old folder)
    writeWav (drive.getChildFile ("Session").getChildFile ("Vox").getChildFile ("lead.wav"));
    Studio studio (false);
    juce::String problems;
    REQUIRE (studio.open (song, problems));
    REQUIRE (studio.getMissingRecordingNames() == juce::StringArray { old });

    const auto result = studio.findMissingRecordings (drive);
    CHECK (result.found == 1);
    CHECK (result.stillMissing.isEmpty());
    CHECK (studio.getMissing().empty());
    const auto now = drive.getChildFile ("Session").getChildFile ("Vox").getChildFile ("lead.wav").getFullPathName();
    CHECK (studio.getProject().tracks.back().parts[0].audioFile == now);
    CHECK (studio.getProject().variAudio.count (now) == 1);
    CHECK (studio.getProject().variAudio.count (old) == 0);
    CHECK (studio.getAudio (now) != nullptr);
    folder.deleteRecursively();
}
