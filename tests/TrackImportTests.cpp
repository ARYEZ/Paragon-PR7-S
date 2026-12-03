// (0.271.0) Import Tracks from Project (the manual's Track Import from Projects and its Import Options dialog), and the
// SECTIONS row carrying automation without piling up points when its blocks move or change length.

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include "TestHelpers.h"
#include "engine/Studio.h"
#include "ui/TrackImportPage.h"

using namespace pr7s;
using Catch::Matchers::WithinAbs;

namespace
{
    Chord chordOf (int root, Chord::Type type)
    {
        Chord c;
        c.root = root;
        c.type = type;
        return c;
    }

    Track trackOf (int id, Track::Kind kind, const juce::String& name)
    {
        Track t;
        t.id = id;
        t.kind = kind;
        t.name = name;
        t.colour = FamilyColours::pink;
        return t;
    }

    Part partOf (double start, double length, std::vector<int> pitches)
    {
        Part p;
        p.start = start;
        p.length = length;
        auto at = 0.0;
        for (const auto pitch : pitches)
        {
            Note n;
            n.start = at;
            n.length = 0.5;
            n.pitch = pitch;
            p.notes.push_back (n);
            at += 1.0;
        }
        return p;
    }

    // The source song: Lead (an instrument track: a part, -6 dB, a volume curve, a send to Verb, routed to Bus,
    // muted, soloed and armed), Verb (an FX channel), Bus (a group), a folder Keys holding Pad and Piano.
    Studio::ImportSource sourceSong()
    {
        Studio::ImportSource s;
        auto& p = s.project;
        p.tracks.clear();
        auto lead = trackOf (1, Track::Kind::instrument, "Lead");
        lead.parts.push_back (partOf (0.0, 8.0, { 60, 62, 64 }));
        lead.parts.push_back (partOf (16.0, 8.0, { 67, 69 }));
        lead.volumeDb = -6.0f;
        lead.pan = 0.25f;
        lead.mute = true;
        lead.solo = true;
        lead.armed = true;
        lead.automationRead = true;
        lead.automationWrite = true;
        AutomationLane volume;
        volume.points = { { 0.0, 0.2f }, { 8.0, 0.8f }, { 24.0, 0.4f } };
        lead.automation.push_back (volume);
        lead.sends.push_back ({ 2, -3.0f, true, false });
        lead.output = 3;
        p.tracks.push_back (lead);
        p.tracks.push_back (trackOf (2, Track::Kind::fx, "Verb"));
        p.tracks.push_back (trackOf (3, Track::Kind::group, "Bus"));
        auto keys = trackOf (4, Track::Kind::folder, "Keys");
        p.tracks.push_back (keys);
        auto pad = trackOf (5, Track::Kind::instrument, "Pad");
        pad.folder = 4;
        pad.parts.push_back (partOf (0.0, 4.0, { 48 }));
        auto piano = trackOf (6, Track::Kind::instrument, "Piano");
        piano.folder = 4;
        p.tracks.push_back (pad);
        p.tracks.push_back (piano);
        p.nextTrackId = 7;
        p.markerTrack.markers.push_back ({ 1, false, 8.0, 8.0, "Hook" });
        p.chordTrack.events.push_back ({ 0.0, chordOf (0, Chord::Type::major), 4.0 });
        p.chordTrack.events.push_back ({ 4.0, chordOf (9, Chord::Type::minor), 4.0 });
        p.tempoTrackOn = true;
        p.tempoTrackShown = true;
        p.tempoEvents = { { 0.0, 100.0, false }, { 8.0, 140.0, false } };
        s.file = juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("Import Source.pr7s");
        s.audioFolder = s.file.getSiblingFile ("Import Source Audio");
        return s;
    }

    const Track* named (const Studio& studio, const juce::String& name)
    {
        for (const auto& t : studio.getProject().tracks)
            if (t.name == name)
                return &t;
        return nullptr;
    }

    int notesOn (const Track& t)
    {
        auto n = 0;
        for (const auto& p : std::as_const (t.parts))
            n += (int) p.notes.size();
        return n;
    }
}

TEST_CASE ("0.271.0: tracks imported as new tracks keep their events, settings, automation and relations", "[trackimport]")
{
    Studio studio (false);
    const auto before = studio.getProject().tracks.size();
    const auto source = sourceSong();
    juce::String report;
    REQUIRE (studio.importTracks (source, { { 1, 0 }, { 2, 0 }, { 3, 0 } }, {}, report));
    CHECK (studio.getProject().tracks.size() == before + 3);
    const auto* lead = named (studio, "Lead");
    const auto* verb = named (studio, "Verb");
    const auto* bus = named (studio, "Bus");
    REQUIRE (lead != nullptr);
    REQUIRE (verb != nullptr);
    REQUIRE (bus != nullptr);
    CHECK (verb->isFx());
    CHECK (bus->isGroup());
    // New ids here, not the source's.
    CHECK (lead->id != 1);
    // The events (2 parts, 5 notes), the settings, the automation.
    CHECK (lead->parts.size() == 2);
    CHECK (notesOn (*lead) == 5);
    CHECK_THAT (lead->volumeDb, WithinAbs (-6.0, 1.0e-6));
    CHECK_THAT (lead->pan, WithinAbs (0.25, 1.0e-6));
    REQUIRE (lead->automation.size() == 1);
    CHECK (lead->automation[0].points.size() == 3);
    // The relations between them kept: the send to the new Verb, the output to the new Bus.
    REQUIRE (lead->sends.size() == 1);
    CHECK (lead->sends[0].target == verb->id);
    CHECK (lead->output == bus->id);
    // Never imported (the manual): mute, solo, record enable, R / W (R on again here because the lane has points).
    CHECK_FALSE (lead->mute);
    CHECK_FALSE (lead->solo);
    CHECK_FALSE (lead->armed);
    CHECK_FALSE (lead->automationWrite);
    CHECK (lead->automationRead);
    CHECK (report.contains ("3 tracks imported"));
}

TEST_CASE ("0.271.0: a folder imported brings its tracks, inside it; collapsed and searched in the dialog", "[trackimport]")
{
    Studio studio (false);
    const auto source = sourceSong();
    juce::String report;
    REQUIRE (studio.importTracks (source, { { 4, 0 }, { 5, 0 }, { 6, 0 } }, {}, report));
    const auto* keys = named (studio, "Keys");
    REQUIRE (keys != nullptr);
    CHECK (keys->isFolder());
    CHECK (named (studio, "Pad")->folder == keys->id);
    CHECK (named (studio, "Piano")->folder == keys->id);
    CHECK (notesOn (*named (studio, "Pad")) == 1);
}

TEST_CASE ("0.271.0: onto existing tracks: replace or add the events, settings and automation as chosen", "[trackimport]")
{
    const auto source = sourceSong();
    using O = Studio::TrackImportOptions;
    SECTION ("replace")
    {
        Studio studio (false);
        const auto mine = studio.getProject().tracks[0].id;
        studio.renameTrack (mine, "Lead");
        studio.setVolume (mine, -12.0f);
        juce::String report;
        O options;
        options.settings = false;
        REQUIRE (studio.importTracks (source, { { 1, mine } }, options, report));
        const auto* lead = studio.getProject().findTrack (mine);
        CHECK (lead->name == "Lead");
        CHECK (notesOn (*lead) == 5);
        CHECK_THAT (lead->volumeDb, WithinAbs (-12.0, 1.0e-6));   // (settings off: this song's kept)
        CHECK (lead->automation.size() == 1);
    }
    SECTION ("add, with the settings")
    {
        Studio studio (false);
        const auto mine = studio.getProject().tracks[0].id;
        juce::String report;
        O options;
        REQUIRE (studio.importTracks (source, { { 1, mine } }, options, report));
        O add;
        add.onExisting = O::OnExisting::add;
        REQUIRE (studio.importTracks (source, { { 1, mine } }, add, report));
        const auto* lead = studio.getProject().findTrack (mine);
        CHECK (notesOn (*lead) == 10);
        CHECK_THAT (lead->volumeDb, WithinAbs (-6.0, 1.0e-6));
        // (the sends' FX channel isn't in this song: left out, said so)
        CHECK (lead->sends.empty());
        CHECK (report.contains ("send"));
    }
    SECTION ("automation off resets the track's own")
    {
        Studio studio (false);
        const auto mine = studio.getProject().tracks[0].id;
        studio.setAutomationOpen (mine, true);
        studio.setAutomationPoints (mine, 0, { { 0.0, 0.5f }, { 4.0, 0.7f } });
        REQUIRE_FALSE (studio.getProject().findTrack (mine)->automation.empty());
        juce::String report;
        O options;
        options.automation = false;
        REQUIRE (studio.importTracks (source, { { 1, mine } }, options, report));
        CHECK (studio.getProject().findTrack (mine)->automation.empty());
    }
}

TEST_CASE ("0.271.0: a range and the cursor position: parts cut to the range, moved to the playhead", "[trackimport]")
{
    Studio studio (false);
    studio.setPosition (32.0);
    const auto source = sourceSong();
    juce::String report;
    Studio::TrackImportOptions options;
    options.useRange = true;
    options.rangeStart = 4.0;
    options.rangeEnd = 20.0;
    options.position = Studio::TrackImportOptions::Position::cursor;
    REQUIRE (studio.importTracks (source, { { 1, 0 } }, options, report));
    const auto* lead = named (studio, "Lead");
    REQUIRE (lead != nullptr);
    // The first part's 4-8 and the second part's 16-20, each at the source's beat + 32.
    REQUIRE (lead->parts.size() == 2);
    CHECK_THAT (lead->parts[0].start, WithinAbs (36.0, 1.0e-9));
    CHECK_THAT (lead->parts[0].end(), WithinAbs (40.0, 1.0e-9));
    CHECK_THAT (lead->parts[1].start, WithinAbs (48.0, 1.0e-9));
    CHECK_THAT (lead->parts[1].end(), WithinAbs (52.0, 1.0e-9));
    // The automation inside the range, moved the same way.
    for (const auto& p : lead->automation[0].points)
        CHECK ((p.beat >= 36.0 - 1.0e-6 && p.beat <= 52.0 + 1.0e-6));
}

TEST_CASE ("0.271.0: a target not imported is found by name in this song", "[trackimport]")
{
    Studio studio (false);
    const auto fx = studio.addFxChannel (nullptr);
    studio.renameTrack (fx, "Verb");
    const auto source = sourceSong();
    juce::String report;
    REQUIRE (studio.importTracks (source, { { 1, 0 } }, {}, report));
    const auto* lead = named (studio, "Lead");
    REQUIRE (lead->sends.size() == 1);
    CHECK (lead->sends[0].target == fx);
    CHECK (lead->output == 0);   // (no "Bus" here: the master)
}

TEST_CASE ("0.271.0: the global tracks: tempo, markers and chords", "[trackimport]")
{
    Studio studio (false);
    const auto source = sourceSong();
    juce::String report;
    REQUIRE (studio.importTracks (source, { { Studio::importTempoTrack, 0 }, { Studio::importMarkerTrack, 0 }, { Studio::importChordTrack, 0 } }, {}, report));
    const auto& p = studio.getProject();
    CHECK (p.tempoTrackOn);
    CHECK_THAT (p.tempoMap().bpmAt (10.0), WithinAbs (140.0, 1.0e-9));
    REQUIRE (p.markerTrack.markers.size() == 1);
    CHECK (p.markerTrack.markers[0].name == "Hook");
    REQUIRE (p.chordTrack.events.size() == 2);
    CHECK (p.chordTrack.events[1].chord == chordOf (9, Chord::Type::minor));
}

TEST_CASE ("0.271.0: recordings copied into this song's audio folder", "[trackimport]")
{
    const auto folder = juce::File::getSpecialLocation (juce::File::tempDirectory).getNonexistentChildFile ("PR7S-import", {}, false);
    auto source = sourceSong();
    source.file = folder.getChildFile ("Other.pr7s");
    source.audioFolder = folder.getChildFile ("Other Audio");
    source.audioFolder.createDirectory();
    {
        juce::WavAudioFormat wav;
        auto stream = std::unique_ptr<juce::OutputStream> (source.audioFolder.getChildFile ("take.wav").createOutputStream());
        REQUIRE (stream != nullptr);
        auto writer = std::unique_ptr<juce::AudioFormatWriter> (wav.createWriterFor (stream.get(), 48000.0, 1, 24, {}, 0));
        REQUIRE (writer != nullptr);
        stream.release();
        juce::AudioBuffer<float> sound (1, 4800);
        for (int i = 0; i < sound.getNumSamples(); ++i)
            sound.setSample (0, i, 0.25f * std::sin ((float) i * 0.05f));
        writer->writeFromAudioSampleBuffer (sound, 0, sound.getNumSamples());
    }
    auto audio = trackOf (9, Track::Kind::audio, "Gtr");
    Part clip;
    clip.start = 0.0;
    clip.length = 0.2;
    clip.audioFile = "take.wav";
    audio.parts.push_back (clip);
    source.project.tracks.push_back (audio);

    Studio studio (false);
    juce::String report;
    REQUIRE (studio.importTracks (source, { { 9, 0 } }, {}, report));
    const auto* gtr = named (studio, "Gtr");
    REQUIRE (gtr != nullptr);
    REQUIRE (gtr->parts.size() == 1);
    CHECK (studio.getAudioFolder().getChildFile (gtr->parts[0].audioFile).existsAsFile());
    CHECK (studio.getAudioFolder().getChildFile (gtr->parts[0].audioFile).getParentDirectory() == studio.getAudioFolder());

    // Not copied: used where it is.
    Studio other (false);
    Studio::TrackImportOptions options;
    options.copyMedia = false;
    REQUIRE (other.importTracks (source, { { 9, 0 } }, options, report));
    CHECK (named (other, "Gtr")->parts[0].audioFile == source.audioFolder.getChildFile ("take.wav").getFullPathName());
    folder.deleteRecursively();
}

TEST_CASE ("0.271.0: the Import Options dialog: ticks, folders, matching, reset, search, the cursor", "[trackimport][ui]")
{
    Studio studio (false);
    const auto mine = studio.getProject().tracks[0].id;
    studio.renameTrack (mine, "Lead");
    TrackImportPage page (studio, sourceSong());
    page.setSize (1180, 720);
    // The global tracks first, then the source's tracks.
    REQUIRE (page.findItem (Studio::importTempoTrack) != nullptr);
    REQUIRE (page.findItem (Studio::importMarkerTrack) != nullptr);
    REQUIRE (page.findItem (Studio::importSignatureTrack) == nullptr);   // (the source has none)
    CHECK (page.getChoices().empty());
    CHECK_FALSE (page.okKey.isEnabled());
    // A folder ticked takes its tracks with it.
    page.setTicked (4, true);
    CHECK (page.findItem (5)->ticked);
    CHECK (page.findItem (6)->ticked);
    // Collapsed: its tracks out of the list (still ticked).
    page.collapseAll();
    CHECK_FALSE (page.isShown (5));
    page.expandAll();
    CHECK (page.isShown (5));
    // SELECT MATCHING: Lead onto this song's Lead.
    page.setTicked (1, true);
    page.selectMatching();
    CHECK (page.findItem (1)->destination == mine);
    page.resetDestinations();
    CHECK (page.findItem (1)->destination == 0);
    // The search.
    page.setSearch ("pia");
    CHECK (page.isShown (6));
    CHECK_FALSE (page.isShown (1));
    page.setSearch ({});
    page.deselectAll();
    CHECK (page.getChoices().empty());
    page.selectAll();
    CHECK (page.getChoices().size() == page.getItems().size());
    CHECK (page.isCursorAllowed());

    // OK imports what's ticked.
    page.deselectAll();
    page.setTicked (1, true);
    page.setDestination (1, mine);
    juce::String report;
    REQUIRE (page.apply (report));
    CHECK (notesOn (*studio.getProject().findTrack (mine)) == 5);
}

TEST_CASE ("0.271.0: the signature track chosen: no cursor position", "[trackimport][ui]")
{
    Studio studio (false);
    auto source = sourceSong();
    source.project.signatureChanges.push_back ({ 2, 3, 4 });
    source.project.signatureTrackShown = true;
    TrackImportPage page (studio, source);
    REQUIRE (page.findItem (Studio::importSignatureTrack) != nullptr);
    page.cursor.setToggleState (true, juce::dontSendNotification);
    page.setTicked (Studio::importSignatureTrack, true);
    CHECK_FALSE (page.isCursorAllowed());
    CHECK (page.getOptions().position != Studio::TrackImportOptions::Position::cursor);
    juce::String report;
    REQUIRE (page.apply (report));
    CHECK (studio.getProject().signatureChanges.size() == 1);
    CHECK (studio.getProject().signatureChanges[0].numerator == 3);
}

TEST_CASE ("0.271.0: moving SECTIONS blocks doesn't pile up automation points", "[trackimport][sections]")
{
    Studio studio (false);
    const auto track = studio.getProject().tracks[0].id;
    studio.appendSongSection ("Verse", 4);    // 0-16
    studio.appendSongSection ("Chorus", 4);   // 16-32
    studio.appendSongSection ("Bridge", 4);   // 32-48
    studio.setAutomationOpen (track, true);
    studio.setAutomationPoints (track, 0, { { 0.0, 0.2f }, { 24.0, 0.8f }, { 48.0, 0.2f } });
    const auto& lane = [&]() -> const AutomationLane& { return studio.getProject().findTrack (track)->automation[0]; };

    // The last block shortened: the two before it didn't move, so not a point changes before beat 32.
    const auto before = lane().points;
    REQUIRE (studio.setSongSectionBars (2, 2));
    for (const auto& p : before)
        if (p.beat < 32.0)
            CHECK (std::any_of (lane().points.begin(), lane().points.end(), [&p] (const AutomationPoint& q) { return std::abs (q.beat - p.beat) < 1.0e-9 && q.value == p.value; }));
    CHECK (std::count_if (lane().points.begin(), lane().points.end(), [] (const AutomationPoint& p) { return p.beat < 32.0 - 1.0e-6; })
           == std::count_if (before.begin(), before.end(), [] (const AutomationPoint& p) { return p.beat < 32.0 - 1.0e-6; }));

    // Back and forth five times: the lane settles, it doesn't grow with every move.
    REQUIRE (studio.moveSongSection (2, 0));
    REQUIRE (studio.moveSongSection (0, 2));
    const auto settled = lane().points.size();
    for (int i = 0; i < 5; ++i)
    {
        REQUIRE (studio.moveSongSection (2, 0));
        REQUIRE (studio.moveSongSection (0, 2));
    }
    CHECK (lane().points.size() == settled);
    CHECK (settled <= before.size() + 4);
    // The chorus's own point still where it was in its block (8 beats in).
    CHECK (std::any_of (lane().points.begin(), lane().points.end(), [] (const AutomationPoint& p) { return std::abs (p.beat - 24.0) < 1.0e-6 && std::abs (p.value - 0.8f) < 1.0e-6f; }));
}

#include "ui/ParagonLookAndFeel.h"

TEST_CASE ("Snapshot: Import Tracks from Project's Import Options dialog (0.271.0)", "[.][snapshot-trackimport]")
{
    const auto path = juce::SystemStats::getEnvironmentVariable ("PARAGON_SNAPSHOT", "trackimport.png");
    ParagonLookAndFeel lookAndFeel;
    juce::LookAndFeel::setDefaultLookAndFeel (&lookAndFeel);
    {
        Studio studio (false);
        studio.renameTrack (studio.getProject().tracks[0].id, "Lead");
        TrackImportPage page (studio, sourceSong());
        page.setSize (1180, 720);
        page.setTicked (1, true);
        page.setTicked (2, true);
        page.setTicked (4, true);
        page.setTicked (Studio::importTempoTrack, true);
        page.selectMatching();
        juce::File (path).deleteFile();
        juce::FileOutputStream out { juce::File (path) };
        juce::PNGImageFormat().writeImageToStream (page.createComponentSnapshot (page.getLocalBounds(), true, 1.0f), out);
    }
    juce::LookAndFeel::setDefaultLookAndFeel (nullptr);
}

TEST_CASE ("0.312.0: automation the source wasn't reading isn't read here either", "[trackimport][mutehold]")
{
    Studio studio (false);
    auto source = sourceSong();
    // Pad: a mute lane the source song wasn't reading (R off), and the track muted by its M.
    auto& pad = source.project.tracks[4];
    REQUIRE (pad.name == "Pad");
    pad.automationRead = false;
    pad.mute = true;
    AutomationLane mute;
    mute.target = AutomationLane::Target::mute;
    mute.points = { { 0.0, 0.0f }, { 8.0, 1.0f } };
    pad.automation = { mute };
    juce::String report;
    REQUIRE (studio.importTracks (source, { { 1, 0 }, { 5, 0 } }, {}, report));
    const auto* imported = named (studio, "Pad");
    REQUIRE (imported != nullptr);
    CHECK (imported->automation.size() == 1);
    CHECK_FALSE (imported->automationRead);   // (0.311.0 turned it on: the lane then decided mute over the M)
    const auto* lead = named (studio, "Lead");
    REQUIRE (lead != nullptr);
    CHECK (lead->automationRead);             // the source read Lead's lanes: read here too
}
