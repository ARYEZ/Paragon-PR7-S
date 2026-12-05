// The SECTIONS row (0.90.0, the owner's song engine): the song as blocks end to end from bar 1, each a section's
// name and a length in bars; rearranging the blocks moves the music in them (the owner's: "moving blocks moves the
// music in that part with it").

#include <catch2/catch_test_macros.hpp>
#include <catch2/catch_approx.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include "TestHelpers.h"
#include <set>
#include <map>
#include <functional>
#include "engine/DrumGenerator.h"
#include "engine/DrumIdeas.h"
#include "engine/RiffGenerator.h"
#include <tuple>
#include "engine/SectionTypes.h"
#include "engine/Acoustic.h"
#include "engine/Studio.h"
#include "ui/ArrangeView.h"
#include "ui/ComposerPage.h"
#include "ui/Finish.h"
#include "ui/MainView.h"
#include "ui/SectionEditor.h"

using namespace pr7s;
using Catch::Matchers::WithinAbs;

namespace
{
    juce::MouseEvent mouseAt (juce::Component& target, juce::Point<float> at, juce::Point<float> downAt, int clicks = 1)
    {
        const auto now = juce::Time::getCurrentTime();
        return juce::MouseEvent (juce::Desktop::getInstance().getMainMouseSource(), at,
                                 juce::ModifierKeys().withFlags (juce::ModifierKeys::leftButtonModifier), 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
                                 &target, &target, now, downAt, now, clicks, at != downAt);
    }

    // A part over each of the first blocks, its one note's pitch telling them apart (Intro 60, Verse 62, Chorus 64),
    // a chord a block (C, F, G) and a marker on the chorus.
    struct Song
    {
        Studio studio { false };
        int track = 0;
        Song()
        {
            track = studio.getProject().tracks[0].id;
            studio.appendSongSection ("Intro", 4);
            studio.appendSongSection ("Verse", 8);
            studio.appendSongSection ("Chorus", 8);
            const auto places = studio.getSongSectionPlaces();
            const int pitches[] { 60, 62, 64 };
            const Chord chords[] { Chord { 0 }, Chord { 5 }, Chord { 7 } };
            std::vector<ChordEvent> events;
            for (int i = 0; i < 3; ++i)
            {
                Part part;
                part.start = places[(size_t) i].start;
                part.length = places[(size_t) i].end - places[(size_t) i].start;
                part.notes = { { 0.0, 1.0, pitches[i], 0.8f } };
                studio.addPart (track, part);
                events.push_back ({ places[(size_t) i].start, chords[i], 0.0 });
            }
            studio.setChordEvents (events);
            studio.addPositionMarker (places[2].start + 4.0, "Hook");
        }
        // The pitch of the part starting at `beat` (-1: none).
        int pitchAt (double beat) const
        {
            for (const auto& p : studio.getProject().findTrack (track)->parts)
                if (std::abs (p.start - beat) < 1.0e-6 && ! p.notes.empty())
                    return p.notes.front().pitch;
            return -1;
        }
        int chordRootAt (double beat) const
        {
            for (const auto& e : studio.getProject().chordTrack.events)
                if (std::abs (e.beat - beat) < 1.0e-6)
                    return e.chord.root;
            return -1;
        }
        juce::StringArray names() const
        {
            juce::StringArray out;
            for (const auto& b : studio.getSongSections().blocks)
                out.add (b.name);
            return out;
        }
    };
}

TEST_CASE ("0.90.0: blocks end to end in bars, numbered names, saved with the song", "[sections]")
{
    Studio studio (false);
    CHECK (studio.getSongSections().shown);   // (0.103.0: there by default)
    CHECK (studio.appendSongSection ("Intro", 4) == 0);
    CHECK (studio.getSongSections().shown);
    studio.appendSongSection ("Chorus", 8);
    studio.appendSongSection ("Verse 3", 8);   // (a numbered name is its section)
    studio.appendSongSection ("Chorus", 2, false);   // (0.91.0: its own, not a linked copy)
    const auto& blocks = studio.getSongSections().blocks;
    REQUIRE (blocks.size() == 4);
    CHECK (blocks[2].name == "Verse");
    CHECK (sectionLabel (blocks, 1) == "Chorus 1");
    CHECK (sectionLabel (blocks, 3) == "Chorus 2");
    CHECK (sectionLabel (blocks, 2) == "Verse");

    const auto places = studio.getSongSectionPlaces();
    CHECK (places[1].firstBar == 4);
    CHECK_THAT (places[1].start, WithinAbs (16.0, 1.0e-9));
    CHECK_THAT (places[3].end, WithinAbs (88.0, 1.0e-9));
    CHECK (sectionAt (places, 17.0) == 1);
    CHECK (sectionAt (places, 100.0) == -1);

    // Saved and opened again.
    const auto again = Project::fromXml (*studio.getProject().toXml());
    REQUIRE (again.has_value());
    CHECK (again->songSections == studio.getSongSections());

    // The composer's sections by name.
    CHECK (drumSections()[(size_t) composerSectionFor ("Pre-Chorus")] == DrumSection::verse);
    CHECK (drumSections()[(size_t) composerSectionFor ("Post-Chorus")] == DrumSection::chorus);
    CHECK (drumSections()[(size_t) composerSectionFor ("Outro")] == DrumSection::ending);
    CHECK (drumSections()[(size_t) composerSectionFor ("Solo")] == DrumSection::solo);
    CHECK (drumSections()[(size_t) composerSectionFor ("Middle 8")] == DrumSection::bridge);
    CHECK (sectionBaseOf ("Middle 8") == "Middle 8");
    CHECK (sectionBaseOf ("Middle 8 2") == "Middle 8");
    CHECK (sectionBaseOf ("Verse 3") == "Verse");
}

TEST_CASE ("0.90.0: moving a block moves its music, chords and markers; one undo step puts it back", "[sections]")
{
    Song song;
    auto& studio = song.studio;
    // Chorus to the front: Chorus 0-32, Intro 32-48, Verse 48-80.
    REQUIRE (studio.moveSongSection (2, 0));
    CHECK (song.names() == juce::StringArray { "Chorus", "Intro", "Verse" });
    CHECK (song.pitchAt (0.0) == 64);
    CHECK (song.pitchAt (32.0) == 60);
    CHECK (song.pitchAt (48.0) == 62);
    CHECK (song.chordRootAt (0.0) == 7);
    CHECK (song.chordRootAt (32.0) == 0);
    CHECK (song.chordRootAt (48.0) == 5);
    const auto& markers = studio.getMarkerTrack().markers;
    REQUIRE (markers.size() == 1);
    CHECK_THAT (markers[0].start, WithinAbs (4.0, 1.0e-9));
    CHECK (studio.getProject().findTrack (song.track)->parts.size() == 3);

    studio.undo();
    CHECK (song.names() == juce::StringArray { "Intro", "Verse", "Chorus" });
    CHECK (song.pitchAt (0.0) == 60);
    CHECK (song.pitchAt (48.0) == 64);
    CHECK_THAT (studio.getMarkerTrack().markers[0].start, WithinAbs (52.0, 1.0e-9));
}

TEST_CASE ("0.90.0: a part across a block's edge is cut there, each piece goes with its block", "[sections]")
{
    Studio studio (false);
    const auto track = studio.getProject().tracks[0].id;
    studio.appendSongSection ("Verse", 4);
    studio.appendSongSection ("Chorus", 4);
    Part part;
    part.start = 8.0;
    part.length = 16.0;   // (beats 8-24: across the edge at 16)
    part.notes = { { 0.0, 1.0, 60, 0.8f }, { 12.0, 1.0, 67, 0.8f } };
    studio.addPart (track, part);
    REQUIRE (studio.moveSongSection (1, 0));
    const auto& parts = studio.getProject().findTrack (track)->parts;
    REQUIRE (parts.size() == 2);
    for (const auto& p : parts)
    {
        REQUIRE (p.notes.size() == 1);
        if (p.notes.front().pitch == 67)
            CHECK_THAT (p.start + p.notes.front().start, WithinAbs (4.0, 1.0e-9));   // (was at 20: the chorus's 5th beat)
        else
            CHECK_THAT (p.start + p.notes.front().start, WithinAbs (24.0, 1.0e-9));  // (was at 8: the verse's 9th beat)
    }
}

TEST_CASE ("0.90.0: a block's length, inserting, copying and removing move what follows", "[sections]")
{
    {
        Song song;
        // The verse cut to 4 bars: (0.283.0) the chorus stays where it is, a gap before it; the verse's part ends at
        // its new end.
        REQUIRE (song.studio.setSongSectionBars (1, 4));
        CHECK (song.pitchAt (48.0) == 64);
        CHECK (song.pitchAt (16.0) == 62);
        for (const auto& p : song.studio.getProject().findTrack (song.track)->parts)
            if (p.notes.front().pitch == 62)
                CHECK_THAT (p.end(), WithinAbs (32.0, 1.0e-9));
        // Lengthened again: nothing comes back (it was cut), the chorus moves on.
        REQUIRE (song.studio.setSongSectionBars (1, 12));
        CHECK (song.pitchAt (64.0) == 64);
    }
    {
        Song song;
        // A new block before the verse: the verse and chorus move 2 bars later, the new block is empty.
        REQUIRE (song.studio.insertSongSection (1, "Pre-Chorus", 2));
        CHECK (song.names() == juce::StringArray { "Intro", "Pre-Chorus", "Verse", "Chorus" });
        CHECK (song.pitchAt (24.0) == 62);
        CHECK (song.pitchAt (56.0) == 64);
        CHECK (song.pitchAt (16.0) == -1);
        CHECK_THAT (song.studio.getMarkerTrack().markers[0].start, WithinAbs (60.0, 1.0e-9));
    }
    {
        Song song;
        // A copy of the chorus after it, its music copied.
        REQUIRE (song.studio.duplicateSongSection (2));
        CHECK (song.names() == juce::StringArray { "Intro", "Verse", "Chorus", "Chorus" });
        CHECK (song.pitchAt (48.0) == 64);
        CHECK (song.pitchAt (80.0) == 64);
        CHECK (song.chordRootAt (80.0) == 7);
        CHECK (song.studio.getMarkerTrack().markers.size() == 2);
        CHECK (sectionLabel (song.studio.getSongSections().blocks, 3) == "Chorus 2");
    }
    {
        Song song;
        // The verse removed with its music: (0.283.0) the chorus stays where it is, the gap left empty.
        REQUIRE (song.studio.removeSongSection (1));
        CHECK (song.names() == juce::StringArray { "Intro", "Chorus" });
        CHECK (song.pitchAt (48.0) == 64);
        CHECK (song.pitchAt (16.0) == -1);
        CHECK (song.studio.getProject().findTrack (song.track)->parts.size() == 2);
        CHECK (song.chordRootAt (48.0) == 7);
    }
}

TEST_CASE ("0.90.0: a block in 3/4 keeps its bars, tempo changes and automation where it lands", "[sections]")
{
    Studio studio (false);
    const auto track = studio.getProject().tracks[0].id;
    studio.appendSongSection ("Verse", 4);    // 4/4: 0-16
    studio.appendSongSection ("Bridge", 4);   // 3/4: 16-28
    studio.appendSongSection ("Chorus", 4);   // 4/4 again: 28-44
    REQUIRE (studio.setSignatureAt (4, 3, 4));
    REQUIRE (studio.setSignatureAt (8, 4, 4));
    auto places = studio.getSongSectionPlaces();
    REQUIRE_THAT (places[1].end, WithinAbs (28.0, 1.0e-9));
    // A tempo change inside the bridge and a volume curve.
    studio.addTempoTrack();
    studio.setTempoEvents ({ { 0.0, 120.0, false }, { 20.0, 90.0, false }, { 28.0, 120.0, false } });
    studio.setAutomationOpen (track, true);
    studio.setAutomationPoints (track, 0, { { 0.0, 0.2f }, { 22.0, 0.9f }, { 40.0, 0.2f } });

    // The bridge first: bars 0-3 in 3/4 (beats 0-12), then the verse and chorus in 4/4.
    REQUIRE (studio.moveSongSection (1, 0));
    places = studio.getSongSectionPlaces();
    CHECK_THAT (places[0].end, WithinAbs (12.0, 1.0e-9));
    CHECK_THAT (places[1].end, WithinAbs (28.0, 1.0e-9));
    CHECK (studio.getProject().signatures().segmentOfBar (0).event.numerator == 3);
    CHECK (studio.getProject().signatures().segmentOfBar (4).event.numerator == 4);
    CHECK (studio.getProject().signatures().segmentOfBar (11).event.numerator == 4);
    // The bridge's 90 BPM (4 beats in) came with it; the verse starts at the tempo it had.
    const auto tempo = studio.getProject().tempoMap();
    CHECK_THAT (tempo.bpmAt (5.0), WithinAbs (90.0, 1.0e-9));
    CHECK_THAT (tempo.bpmAt (13.0), WithinAbs (120.0, 1.0e-9));
    // The bridge's point (6 beats in) is now at 6.
    const auto& lane = studio.getProject().findTrack (track)->automation[0];
    CHECK (std::any_of (lane.points.begin(), lane.points.end(), [] (const AutomationPoint& p) { return std::abs (p.beat - 6.0) < 1.0e-6 && std::abs (p.value - 0.9f) < 1.0e-6f; }));
}

TEST_CASE ("0.90.0: renaming and the row's shown state; nothing else moves", "[sections]")
{
    Song song;
    auto& studio = song.studio;
    REQUIRE (studio.renameSongSection (1, "Pre-Chorus"));
    CHECK (song.names()[1] == "Pre-Chorus");
    CHECK_FALSE (studio.renameSongSection (1, "Not a section"));
    CHECK (song.pitchAt (16.0) == 62);
    studio.removeSongSectionTrack();
    CHECK_FALSE (studio.getSongSections().shown);
    CHECK (studio.getSongSections().blocks.size() == 3);
    studio.addSongSectionTrack();
    CHECK (studio.getSongSections().shown);
    CHECK_FALSE (studio.moveSongSection (5, 0));
}

TEST_CASE ("0.90.0: the SECTIONS row on screen: a block dragged to the front, a double-click opens the composer on it", "[sections][ui]")
{
    Finish::set (Finish::Type::pearlWhite, false);
    Song song;
    auto& studio = song.studio;
    MainView view (studio);
    view.setSize (1600, 900);
    studio.dispatchPendingMessages();
    auto& arrange = view.getArrangeView();
    REQUIRE_FALSE (arrange.getSectionArea().isEmpty());
    const auto chorus = arrange.getSectionBounds (2);
    REQUIRE_FALSE (chorus.isEmpty());
    CHECK (arrange.sectionBlockAt (chorus.getCentre()) == 2);

    // The chorus dragged left of the intro's middle: it goes first, its music with it.
    const auto from = chorus.getCentre();
    const auto to = juce::Point<float> (arrange.getSectionBounds (0).getX() + 4.0f, from.y);
    arrange.mouseDown (mouseAt (arrange, from, from));
    arrange.mouseDrag (mouseAt (arrange, to, from));
    CHECK (arrange.getSectionDragTarget() == 0);
    arrange.mouseUp (mouseAt (arrange, to, from));
    CHECK (song.names() == juce::StringArray { "Chorus", "Intro", "Verse" });
    CHECK (song.pitchAt (0.0) == 64);
    CHECK (arrange.getSelectedSection() == 0);

    // A double-click on the verse (now third) opens the composer working there.
    const auto verse = arrange.getSectionBounds (2).getCentre();
    arrange.mouseDoubleClick (mouseAt (arrange, verse, verse, 2));
    auto* window = view.getComposerWindow();
    REQUIRE (window != nullptr);
    auto& page = window->getPage();
    CHECK (page.getTargetSection() == studio.getSongSections().blocks[2].id);
    const auto place = page.getTargetPlace();
    REQUIRE (place.has_value());
    CHECK_THAT (place->start, WithinAbs (48.0, 1.0e-9));
    CHECK (page.buildStart() == place->start);
    CHECK (page.getSection() == DrumSection::verse);
    // Its chords end at the block's end (8 bars), wherever the progression would run on.
    const auto spans = page.spansAt (page.buildStart());
    REQUIRE_FALSE (spans.empty());
    CHECK_THAT (spans.front().start, WithinAbs (48.0, 1.0e-9));
    CHECK (spans.back().end <= place->end + 1.0e-9);
    CHECK (spans.back().end > place->end - 4.0);
    window->setVisible (false);
}

namespace
{
    int partIndexAt (const Studio& studio, int track, double beat)
    {
        const auto& parts = studio.getProject().findTrack (track)->parts;
        for (int i = 0; i < (int) parts.size(); ++i)
            if (std::abs (parts[(size_t) i].start - beat) < 1.0e-6)
                return i;
        return -1;
    }
}

TEST_CASE ("0.91.0: linked copies: an edit to one changes the others, in the same undo step", "[sections][links]")
{
    Song song;
    auto& studio = song.studio;
    REQUIRE (studio.duplicateSongSection (2));   // the chorus at 48, its linked copy at 80
    CHECK (studio.isSongSectionLinked (2));
    CHECK (studio.isSongSectionLinked (3));
    CHECK_FALSE (studio.isSongSectionLinked (1));
    REQUIRE (song.pitchAt (80.0) == 64);

    // Chorus 1's notes edited: chorus 2's follow.
    auto index = partIndexAt (studio, song.track, 48.0);
    REQUIRE (index >= 0);
    studio.setNotes (song.track, index, { { 0.0, 1.0, 64, 0.8f }, { 2.0, 1.0, 67, 0.8f } });
    auto copy = partIndexAt (studio, song.track, 80.0);
    REQUIRE (copy >= 0);
    REQUIRE (studio.getProject().findTrack (song.track)->parts[(size_t) copy].notes.size() == 2);
    CHECK (studio.getProject().findTrack (song.track)->parts[(size_t) copy].notes[1].pitch == 67);
    // One undo: both back.
    studio.undo();
    copy = partIndexAt (studio, song.track, 80.0);
    CHECK (studio.getProject().findTrack (song.track)->parts[(size_t) copy].notes.size() == 1);
    index = partIndexAt (studio, song.track, 48.0);
    CHECK (studio.getProject().findTrack (song.track)->parts[(size_t) index].notes.size() == 1);

    // Chorus 2 edited: chorus 1 follows.
    copy = partIndexAt (studio, song.track, 80.0);
    studio.setNotes (song.track, copy, { { 0.0, 1.0, 70, 0.8f } });
    CHECK (song.pitchAt (48.0) == 70);

    // A part added inside chorus 2 (on another track too) is in chorus 1.
    const auto other = studio.addTrack ({});
    Part part;
    part.start = 88.0;
    part.length = 4.0;
    part.notes = { { 0.0, 1.0, 72, 0.8f } };
    studio.addPart (other, part);
    REQUIRE (partIndexAt (studio, other, 56.0) >= 0);
    CHECK (studio.getProject().findTrack (other)->parts[(size_t) partIndexAt (studio, other, 56.0)].notes.front().pitch == 72);

    // Chorus 1's chord changed: chorus 2's too.
    auto events = studio.getProject().chordTrack.events;
    for (auto& e : events)
        if (std::abs (e.beat - 48.0) < 1.0e-6)
            e.chord = Chord { 9 };
    studio.setChordEvents (events);
    CHECK (song.chordRootAt (80.0) == 9);
    CHECK (song.chordRootAt (16.0) == 5);   // (the verse untouched)
    const auto kept = song.pitchAt (80.0);   // (0.92.0: the chord's change moved its notes too, in both)
    CHECK (song.pitchAt (48.0) == kept);

    // Unlinked: its own from then on, its music kept.
    REQUIRE (studio.unlinkSongSection (3));
    CHECK_FALSE (studio.isSongSectionLinked (2));
    CHECK_FALSE (studio.isSongSectionLinked (3));
    index = partIndexAt (studio, song.track, 48.0);
    studio.setNotes (song.track, index, { { 0.0, 1.0, 60, 0.8f } });
    CHECK (song.pitchAt (48.0) == 60);
    CHECK (song.pitchAt (80.0) == kept);
}

TEST_CASE ("0.181.1: a part across several linked blocks isn't cut at their edges or copied over them", "[sections][links]")
{
    // The owner's report: a Render in Place clip over the whole song came out cut at the linked choruses'
    // edges, the later chorus holding the first's slice. A change in more than one linked block (or on a
    // track new since the last look) is a whole-song edit: nothing is copied.
    Song song;
    auto& studio = song.studio;
    REQUIRE (studio.duplicateSongSection (2));   // the chorus at 48, its linked copy at 80 (to 112)
    const auto render = studio.addTrack ({});
    Part whole;
    whole.start = 0.0;
    whole.length = 112.0;
    whole.notes = { { 50.0, 1.0, 70, 0.8f }, { 85.0, 1.0, 72, 0.8f } };   // (different in each chorus)
    studio.addPart (render, whole);
    const auto& parts = studio.getProject().findTrack (render)->parts;
    REQUIRE (parts.size() == 1);
    CHECK (parts[0].start == 0.0);
    CHECK (parts[0].length == 112.0);
    REQUIRE (parts[0].notes.size() == 2);
    CHECK (parts[0].notes[1].pitch == 72);

    // A track added with its music in one step (as a render is) likewise.
    Song other;
    REQUIRE (other.studio.duplicateSongSection (2));
    other.studio.addPart (other.track, whole);   // (on the old track: changed in both choruses at once)
    auto count = 0;
    for (const auto& p : other.studio.getProject().findTrack (other.track)->parts)
        if (p.length == 112.0)
            ++count;
    CHECK (count == 1);

    // An edit inside one chorus still goes to its link.
    auto index = partIndexAt (studio, song.track, 48.0);
    REQUIRE (index >= 0);
    studio.setNotes (song.track, index, { { 0.0, 1.0, 67, 0.8f } });
    CHECK (song.pitchAt (80.0) == 67);
    CHECK (studio.getProject().findTrack (render)->parts.size() == 1);   // (the long part left whole)
}

TEST_CASE ("0.91.0: a name already in the song adds a linked copy; linked blocks share length and name; saved and opened", "[sections][links]")
{
    Song song;
    auto& studio = song.studio;
    // Another verse: a linked copy of the verse (its 8 bars and its music) after the chorus.
    const auto added = studio.appendSongSection ("Verse", 4);
    REQUIRE (added == 3);
    const auto& blocks = studio.getSongSections().blocks;
    CHECK (blocks[3].bars == 8);
    CHECK (blocks[3].link > 0);
    CHECK (blocks[3].link == blocks[1].link);
    CHECK (song.pitchAt (80.0) == 62);

    // One length and one name for both.
    REQUIRE (studio.setSongSectionBars (3, 4));
    CHECK (blocks[1].bars == 4);
    CHECK (blocks[3].bars == 4);
    REQUIRE (studio.renameSongSection (3, "Pre-Chorus"));
    CHECK (blocks[1].name == "Pre-Chorus");

    // Its own when asked: a new empty block, not linked.
    REQUIRE (studio.insertSongSection (0, "Chorus", 2, false));
    CHECK (studio.getSongSections().blocks[0].link == 0);
    CHECK (song.pitchAt (0.0) == -1);

    // Saved and opened again: still linked, edits still copied.
    const auto file = juce::File::getSpecialLocation (juce::File::tempDirectory).getNonexistentChildFile ("linked", ".pr7s");
    REQUIRE (studio.save (file));
    Studio opened (false);
    juce::String problems;
    REQUIRE (opened.open (file, problems));
    const auto& o = opened.getSongSections().blocks;
    REQUIRE (o.size() == 5);
    CHECK (o[2].link > 0);
    CHECK (o[2].link == o[4].link);
    const auto places = opened.getSongSectionPlaces();
    const auto track = opened.getProject().tracks[0].id;
    const auto i = partIndexAt (opened, track, places[2].start);
    REQUIRE (i >= 0);
    opened.setNotes (track, i, { { 0.0, 1.0, 65, 0.8f } });
    const auto j = partIndexAt (opened, track, places[4].start);
    REQUIRE (j >= 0);
    CHECK (opened.getProject().findTrack (track)->parts[(size_t) j].notes.front().pitch == 65);
    file.deleteFile();
}

namespace
{
    // The chorus's chord (index 2's) set to another one.
    void setChorusChord (Studio& studio, const Chord& chord)
    {
        const auto place = *studio.getSongSectionPlace (2);
        auto events = studio.getProject().chordTrack.events;
        for (auto& e : events)
            if (std::abs (e.beat - place.start) < 1.0e-6)
                e.chord = chord;
        studio.setChordEvents (events);
    }

    // The chorus's bass built by the composer (its default settings), noted on the block. Its track.
    int buildChorusBass (Studio& studio)
    {
        const auto place = *studio.getSongSectionPlace (2);
        std::vector<ChordSpan> spans { { place.start, place.end, Chord { 7 }, Key {} } };
        ComposerState state;
        const auto layers = composeLayers (state, spans, studio.getComposerContext (place.start));
        const auto& bass = layers[(size_t) ComposerLayer::bass];
        REQUIRE_FALSE (bass.notes.empty());
        const auto tracks = studio.buildSection ({ bass }, spans, "Chorus", {});
        REQUIRE (tracks.size() == 1);
        studio.noteSectionBuilt (studio.getSongSections().blocks[2].id, state.toString(), { { (int) ComposerLayer::bass, tracks[0] } });
        return tracks[0];
    }

    std::vector<int> pitchesIn (const Studio& studio, int track, const SectionPlace& place)
    {
        std::vector<int> out;
        for (const auto& p : studio.getProject().findTrack (track)->parts)
            for (const auto& n : p.notes)
                if (p.start + n.start >= place.start - 1.0e-9 && p.start + n.start < place.end - 1.0e-9)
                    out.push_back (n.pitch);
        return out;
    }
}

TEST_CASE ("0.92.0: a block's chord changed: the composer's lane built again, the rest follow the chord; one undo step", "[sections][rewrite]")
{
    Song song;
    auto& studio = song.studio;
    const auto bass = buildChorusBass (studio);
    const auto place = *studio.getSongSectionPlace (2);
    const auto before = pitchesIn (studio, bass, place);
    REQUIRE_FALSE (before.empty());
    for (const auto p : before)
        CHECK (((p % 12) + 12) % 12 == 7);   // (the bass on the kick: G's root)

    // G to A minor: the bass is built again on A; the lead's note follows the chord.
    setChorusChord (studio, Chord { 9, Chord::Type::minor });
    const auto after = pitchesIn (studio, bass, place);
    REQUIRE_FALSE (after.empty());
    for (const auto p : after)
        CHECK (((p % 12) + 12) % 12 == 9);
    // The lead's E (G's sixth, not a chord tone) moves along the scale with the root (G to A: a step up).
    const auto lead = song.pitchAt (place.start);
    CHECK (lead != 64);
    const auto scale = Key {}.scale();
    CHECK (std::find (scale.begin(), scale.end(), ((lead % 12) + 12) % 12) != scale.end());
    CHECK (song.pitchAt (0.0) == 60);    // (the intro untouched)
    CHECK (song.pitchAt (16.0) == 62);   // (the verse untouched)

    // One undo: the chord and the music back together.
    studio.undo();
    CHECK (song.chordRootAt (place.start) == 7);
    CHECK (pitchesIn (studio, bass, place) == before);
    CHECK (song.pitchAt (place.start) == 64);
}

TEST_CASE ("0.92.0: a lane edited by hand follows the chords instead of being built again; a move rewrites nothing", "[sections][rewrite]")
{
    Song song;
    auto& studio = song.studio;
    const auto bass = buildChorusBass (studio);
    const auto place = *studio.getSongSectionPlace (2);
    // The bass edited: two notes of its own (B and D over G: the chord's third and fifth).
    const auto& parts = studio.getProject().findTrack (bass)->parts;
    int index = -1;
    for (int i = 0; i < (int) parts.size(); ++i)
        if (parts[(size_t) i].start >= place.start - 1.0e-6)
            index = i;
    REQUIRE (index >= 0);
    studio.setNotes (bass, index, { { 0.0, 2.0, 35, 0.8f }, { 4.0, 2.0, 38, 0.8f } });
    // G to C: followed (two notes still, now C's third and fifth: E and G), not built again.
    setChorusChord (studio, Chord { 0 });
    const auto pitches = pitchesIn (studio, bass, place);
    REQUIRE (pitches.size() == 2);
    CHECK (((pitches[0] % 12) + 12) % 12 == 4);
    CHECK (((pitches[1] % 12) + 12) % 12 == 7);

    // Moving the chorus first changes no notes.
    const auto lead = song.pitchAt (place.start);
    REQUIRE (studio.moveSongSection (2, 0));
    CHECK (song.pitchAt (0.0) == lead);
    CHECK (pitchesIn (studio, bass, *studio.getSongSectionPlace (0)) == pitches);
}

TEST_CASE ("0.92.0: a linked chorus's chord changed: every copy rewritten", "[sections][rewrite][links]")
{
    Song song;
    auto& studio = song.studio;
    const auto bass = buildChorusBass (studio);
    REQUIRE (studio.duplicateSongSection (2));
    const auto copy = *studio.getSongSectionPlace (3);
    REQUIRE_FALSE (pitchesIn (studio, bass, copy).empty());
    setChorusChord (studio, Chord { 2 });   // G to D
    for (const auto p : pitchesIn (studio, bass, copy))
        CHECK (((p % 12) + 12) % 12 == 2);
    CHECK (song.chordRootAt (copy.start) == 2);
    // The recipe saved with the song.
    const auto again = Project::fromXml (*studio.getProject().toXml());
    REQUIRE (again.has_value());
    CHECK (again->songSections.blocks[2].recipe.isNotEmpty());
    CHECK (again->songSections.blocks[2].lanes.size() == 1);
}

TEST_CASE ("0.93.0: the composer block by block: aimed at the first block, BUILD moves on, + ADD adds and composes, chips compose", "[sections][ui]")
{
    Finish::set (Finish::Type::pearlWhite, false);
    Studio studio (false);
    studio.appendSongSection ("Intro", 4);
    studio.appendSongSection ("Verse", 8);
    studio.appendSongSection ("Chorus", 8);
    MainView view (studio);
    view.setSize (1600, 900);
    view.openComposer();
    auto* window = view.getComposerWindow();
    REQUIRE (window != nullptr);
    auto& page = window->getPage();
    page.setSize (1700, 940);
    const auto& blocks = studio.getSongSections().blocks;
    REQUIRE (page.usesSectionsRow());
    CHECK (page.getTargetSection() == blocks[0].id);

    // BUILD into the intro: it keeps its recipe, the composer moves on to the verse.
    REQUIRE_FALSE (page.buildSection().empty());
    CHECK (blocks[0].recipe.isNotEmpty());
    CHECK (page.getTargetSection() == blocks[1].id);
    CHECK (page.getSection() == DrumSection::verse);

    // A chip on the SONG strip composes its block.
    const auto chip = page.getSongChipBounds (2);
    REQUIRE_FALSE (chip.isEmpty());
    const auto at = chip.getCentre().toFloat();
    page.mouseDown (mouseAt (page, at, at));
    CHECK (page.getTargetSection() == blocks[2].id);

    // + ADD: the suggestion's block added at the end and composed.
    REQUIRE (page.getNumNextKeys() > 0);
    const auto before = blocks.size();
    page.getNextKey (0)->onClick();
    REQUIRE (studio.getSongSections().blocks.size() == before + 1);
    CHECK (page.getTargetSection() == studio.getSongSections().blocks.back().id);
    CHECK (page.getNextKey (0)->getButtonText().startsWith ("+ ADD"));
    window->setVisible (false);
}

//==============================================================================
// Section types (0.94.0, the owner's: a chorus DRIVING or DRONING, each instrument with its own approaches within it).

TEST_CASE ("0.94.0: the types a section can have; STANDARD is none; a type sets the guitar's flavour", "[sections][types]")
{
    const auto chorus = sectionTypesFor ("Chorus");
    REQUIRE (chorus.size() == 11 + 23 + 11 + 7 + 10 + 18 + 10 + 9 + 2 + 12 + 11 + 16 + 7 + 20 + 20 + 13);   // (0.195.0: eighteen more; 0.214.0: ten more; 0.235.0: nine more)   // (0.182.0: ten more)   // (0.169.0: seven more)   // (0.140.0: 23 more after them) (0.99.0: SYNCOPATED DRIVE between them; 0.115.0 and 0.116.0: four more each after them)
    CHECK (chorus[0].name == "DRIVING");
    CHECK (chorus[0].flavour == RiffFlavour::drivingEighths);
    CHECK (chorus[2].name == "DRONING");
    CHECK (chorus[2].flavour == RiffFlavour::droning);
    // A name plays as its kind: a Hook as a chorus, a Pre-Chorus as a verse (0.102.0: after its own types).
    CHECK (sectionTypesFor ("Hook").size() == sectionTypesFor ("Chorus").size());
    CHECK (sectionTypesFor ("Pre-Chorus").back().name == sectionTypesFor ("Verse").back().name);
    for (const auto& name : songSectionNames())
        CHECK_FALSE (sectionTypesFor (name).empty());   // (every section seeded with suggestions)
    CHECK (isSectionTypeOf ("Chorus", {}));
    CHECK (isSectionTypeOf ("Chorus", "STANDARD"));
    CHECK (isSectionTypeOf ("Chorus", "droning"));
    CHECK_FALSE (isSectionTypeOf ("Chorus", "STACCATO CHUG"));
    CHECK (sectionTypesFor ("Verse").front().name == "STACCATO CHUG");

    ComposerState s;
    s.lane (ComposerLayer::drums).approach = 1;
    s.writtenRiffs = true;
    applySectionType (s, "Chorus", "DRONING");
    CHECK (s.sectionType == "DRONING");
    CHECK (riffFlavours()[(size_t) s.riffFlavour] == RiffFlavour::droning);
    CHECK_FALSE (s.writtenRiffs);
    CHECK (s.lane (ComposerLayer::drums).approach == -1);
    // Saved and read back with each lane's approach.
    s.lane (ComposerLayer::chords).approach = 2;
    const auto again = ComposerState::fromString (s.toString());
    CHECK (again == s);
    applySectionType (s, "Chorus", "STANDARD");
    CHECK (s.sectionType.isEmpty());
    CHECK (riffFlavours()[(size_t) s.riffFlavour] == RiffFlavour::any);
    CHECK (sectionApproaches (s, ComposerLayer::drums).isEmpty());   // (STANDARD: the lanes' usual styles)
}

TEST_CASE ("0.94.0: DRONING's approaches: each lane plays the one chosen", "[sections][types]")
{
    // The guitar: only the chosen approach's shapes, over many takes.
    for (juce::uint32 seed = 1; seed < 40; ++seed)
    {
        RiffRecipe r;
        r.flavour = RiffFlavour::droning;
        r.section = DrumSection::chorus;
        r.bars = 4;
        r.seed = seed;
        const auto has = [] (const std::vector<std::string>& bars, char c)
        {
            for (const auto& b : bars)
                if (b.find (c) != std::string::npos)
                    return true;
            return false;
        };
        r.approach = 0;
        const auto rung = generateRiffBars (r);
        CHECK_FALSE (has (rung, '~'));
        CHECK_FALSE (has (rung, '@'));
        r.approach = 1;
        CHECK (has (generateRiffBars (r), '~'));   // (pushed a beat early)
        r.approach = 2;
        CHECK (has (generateRiffBars (r), '@'));   // (the power chord held, a top note moving)
        r.approach = 4;
        CHECK ((has (generateRiffBars (r), '1') || has (generateRiffBars (r), '2') || has (generateRiffBars (r), '3')));   // (sliding down)
    }
    // The band: the approach's part, whatever the style or the take.
    ComposerState s;
    applySectionType (s, "Chorus", "DRONING");
    std::vector<ChordSpan> spans;
    for (int i = 0; i < 4; ++i)
        spans.push_back ({ i * 8.0, i * 8.0 + 8.0, Chord { (i * 5) % 12 }, Key {} });
    ComposerContext c;
    const auto check = [&] (ComposerLayer l, int approach, const juce::String& word)
    {
        for (const auto variation : { 0, 1, 2, 5 })
            for (const auto style : { 0, 1, 2 })
            {
                auto t = s;
                t.lane (l).on = true;
                t.lane (l).approach = approach;
                t.lane (l).variation = variation;
                t.lane (l).style = juce::jmin (style, composerStyleCount (l) - 1);
                const auto layers = composeLayers (t, spans, c);
                const auto& idea = layers[(size_t) l];
                INFO (composerLayerName (l) << " " << approach << ": " << idea.description << " / " << idea.style);
                CHECK ((idea.description + " " + idea.style).containsIgnoreCase (word));
            }
    };
    check (ComposerLayer::drums, 0, "open hats");
    check (ComposerLayer::drums, 1, "half time");
    check (ComposerLayer::drums, 2, "pushes");
    check (ComposerLayer::chords, 0, "pulse");
    check (ComposerLayer::chords, 1, "motif");
    check (ComposerLayer::lead, 0, "thirds");
    check (ComposerLayer::lead, 1, "roots");
    check (ComposerLayer::lead, 2, "pedal");
    check (ComposerLayer::bass, 1, "pulsed");
    CHECK (baseSectionApproaches (s, ComposerLayer::guitar).size() == 6);   // (0.199.0: PUSHED WHOLE-BAR CHORDS)
    CHECK (approachName (s, ComposerLayer::drums) == "AUTOMATIC");
}

TEST_CASE ("0.94.0: a block's type: STANDARD to start, saved, linked copies share it; a built block is built again for it", "[sections][types]")
{
    Song song;
    auto& studio = song.studio;
    for (const auto& b : studio.getSongSections().blocks)
        CHECK (b.type.isEmpty());   // (every block starts STANDARD)
    CHECK_FALSE (studio.getAskBeforeTypeChange());   // (HUB SETTINGS' question off by default)

    // Not one of the block's: refused. The label shows it.
    CHECK_FALSE (studio.setSongSectionType (2, "STACCATO CHUG"));
    const auto bass = buildChorusBass (studio);
    const auto place = *studio.getSongSectionPlace (2);
    const auto partName = [&]
    {
        for (const auto& p : studio.getProject().findTrack (bass)->parts)
            if (p.start >= place.start - 1.0e-6 && p.start < place.end)
                return p.name;
        return juce::String();
    };
    const auto before = pitchesIn (studio, bass, place);
    CHECK_FALSE (partName().containsIgnoreCase ("droning"));

    // DRONING: the bass built again as the droning band's (doubling the ringing guitar).
    REQUIRE (studio.setSongSectionType (2, "droning"));
    CHECK (studio.getSongSections().blocks[2].type == "DRONING");
    CHECK (sectionLabelWithType (studio.getSongSections().blocks, 2) == "Chorus - DRONING");
    CHECK (partName().containsIgnoreCase ("droning"));
    CHECK (ComposerState::fromString (studio.getSongSections().blocks[2].recipe).sectionType == "DRONING");
    CHECK (pitchesIn (studio, bass, place) != before);
    CHECK (song.pitchAt (0.0) == 60);   // (the intro untouched)

    // One undo: STANDARD and the bass as it was.
    studio.undo();
    CHECK (studio.getSongSections().blocks[2].type.isEmpty());
    CHECK (pitchesIn (studio, bass, place) == before);

    // A bass edited by hand stays as it is through a type change.
    REQUIRE (studio.setSongSectionType (2, "DRIVING"));
    const auto& parts = studio.getProject().findTrack (bass)->parts;
    int index = -1;
    for (int i = 0; i < (int) parts.size(); ++i)
        if (parts[(size_t) i].start >= place.start - 1.0e-6)
            index = i;
    REQUIRE (index >= 0);
    studio.setNotes (bass, index, { { 0.0, 2.0, 31, 0.8f } });
    REQUIRE (studio.setSongSectionType (2, "DRONING"));
    CHECK (pitchesIn (studio, bass, place) == std::vector<int> { 31 });

    // A linked copy shares the type; saved and opened; a name that hasn't the type goes back to STANDARD.
    REQUIRE (studio.duplicateSongSection (2));
    CHECK (studio.getSongSections().blocks[3].type == "DRONING");
    const auto xml = studio.getSongSections().toXml();
    CHECK (SongSections::fromXml (*xml).blocks[3].type == "DRONING");
    REQUIRE (studio.renameSongSection (3, "Breakdown"));   // (no DRONING there)
    CHECK (studio.getSongSections().blocks[3].type.isEmpty());
    CHECK (studio.getSongSections().blocks[2].type.isEmpty());   // (linked: one name, so both)
}

TEST_CASE ("0.94.0: the composer's TYPE: the block's, the approaches in the lanes, the question when HUB SETTINGS asks", "[sections][types][ui]")
{
    Finish::set (Finish::Type::pearlWhite, false);
    Studio studio (false);
    studio.appendSongSection ("Intro", 4);
    studio.appendSongSection ("Chorus", 8);
    REQUIRE (studio.setSongSectionType (1, "DRONING"));
    MainView view (studio);
    view.setSize (1600, 900);
    view.openComposer();
    auto* window = view.getComposerWindow();
    REQUIRE (window != nullptr);
    auto& page = window->getPage();
    page.setSize (1700, 940);
    const auto chorusId = studio.getSongSections().blocks[1].id;
    page.targetSection (chorusId);
    CHECK (page.getSectionType() == "DRONING");
    page.setApproach (ComposerLayer::drums, 1);
    CHECK (page.getApproach (ComposerLayer::drums) == 1);

    // Built, then the type changed with HUB SETTINGS asking: nothing until the answer.
    REQUIRE_FALSE (page.buildSection().empty());
    page.targetSection (chorusId);
    CHECK (ComposerState::fromString (studio.getSongSections().blocks[1].recipe).lane (ComposerLayer::drums).approach == 1);
    studio.setAskBeforeTypeChange (true);
    std::function<void()> answer;
    page.askToRebuild = [&answer] (const juce::String&, std::function<void()> yes) { answer = std::move (yes); };
    page.setSectionType ("DRIVING");
    CHECK (studio.getSongSections().blocks[1].type == "DRONING");
    REQUIRE (answer != nullptr);
    answer();
    CHECK (studio.getSongSections().blocks[1].type == "DRIVING");
    CHECK (page.getSectionType() == "DRIVING");
    CHECK (page.getApproach (ComposerLayer::drums) == -1);   // (DRIVING has no band approaches yet)

    // The intro is STANDARD: the composer goes back to no type (the flavour ANY).
    page.targetSection (studio.getSongSections().blocks[0].id);
    CHECK (page.getSectionType().isEmpty());
    window->setVisible (false);
}

TEST_CASE ("0.94.0: STACCATO CHUG: one verse type, the rhythm guitar's approaches its chug kinds", "[sections][types]")
{
    ComposerState s;
    applySectionType (s, "Verse", "STACCATO CHUG");
    const auto names = baseSectionApproaches (s, ComposerLayer::guitar);
    REQUIRE (names.size() == 7);   // (0.96.0: BURST & SILENCE moved to SPLIT CHUG; 0.100.0: GALLOP & SQUEAL)
    CHECK (names[0] == "PEDAL & STABS");
    CHECK (names[2] == "TRITONE CHUG");
    CHECK (names[4] == "GALLOP");
    ComposerContext c;
    s.lane (ComposerLayer::guitar).approach = 4;
    CHECK (guitarRecipe (s, c).flavour == RiffFlavour::gallop);
    s.lane (ComposerLayer::guitar).approach = 1;
    CHECK (guitarRecipe (s, c).flavour == RiffFlavour::chugThrees);
    // AUTOMATIC: each take another of the type's kinds, never one outside it.
    s.lane (ComposerLayer::guitar).approach = -1;
    std::set<RiffFlavour> seen;
    for (int v = 0; v < 14; ++v)
    {
        s.lane (ComposerLayer::guitar).variation = v;
        seen.insert (guitarRecipe (s, c).flavour);
    }
    CHECK (seen == std::set<RiffFlavour> { RiffFlavour::pedalStabs, RiffFlavour::chugThrees,
                                           RiffFlavour::tritone, RiffFlavour::chugs, RiffFlavour::gallop, RiffFlavour::stopStart });
    // A Pre-Chorus has it too; a chorus doesn't.
    CHECK (isSectionTypeOf ("Pre-Chorus", "STACCATO CHUG"));
    CHECK (baseSectionApproaches (s, ComposerLayer::bass).size() == 3);   // (0.97.2: LOCKED WITH THE KICK)
    CHECK (sectionApproaches (s, ComposerLayer::chords).isEmpty());  // (the keys: their usual styles)
}

TEST_CASE ("0.95.0: STACCATO CHUG's riff kinds: Black's stabs in threes, Stricken's chugs in threes, Waffle's burst and silence", "[sections][types]")
{
    for (juce::uint32 seed = 1; seed <= 30; ++seed)
    {
        RiffRecipe r;
        r.seed = seed;
        r.bars = 4;
        r.section = DrumSection::verse;
        // PEDAL & STABS: chugs on the low string, a power chord (a digit) every third sixteenth.
        r.flavour = RiffFlavour::pedalStabs;
        const auto black = generateRiffBars (r);
        REQUIRE (black.size() == 4);
        for (int i = 0; i < 13; ++i)
        {
            const auto ch = black[0][(size_t) i];
            if (i > 0 && i % 3 == 0)
                CHECK ((ch >= '1' && ch <= '9'));
            else
                CHECK (ch == 'x');
        }
        // CHUGS IN THREES: a rest and two muted power chords over and over, a walk up at the bar's end; the fourth bar climbs.
        r.flavour = RiffFlavour::chugThrees;
        const auto stricken = generateRiffBars (r);
        REQUIRE (stricken.size() == 4);
        for (int i = 0; i < 13; ++i)
            CHECK (stricken[0][(size_t) i] == (i % 3 == 0 ? '-' : '*'));
        CHECK ((stricken[0][13] >= '1' && stricken[0][13] <= '9'));
        CHECK (stricken[0][15] == '*');
        CHECK ((stricken[3][1] >= '1' && stricken[3][1] <= '9'));
        // BURST & SILENCE: a hit on the bar line, the bar's last quarter silent (a stab there every other bar).
        r.flavour = RiffFlavour::burstSilence;
        const auto waffle = generateRiffBars (r);
        REQUIRE (waffle.size() == 4);
        CHECK (waffle[0][0] == 'x');
        CHECK (waffle[0].substr (13) == "---");
        CHECK (waffle[1][12] != '-');
        CHECK (waffle[1][12] != 'x');
    }
}

TEST_CASE ("0.95.0: STACCATO CHUG's band: the bass doubles the guitar's chugs and the kick plays every one (the accents when asked)", "[sections][types]")
{
    ComposerState s;
    applySectionType (s, "Verse", "STACCATO CHUG");
    s.lane (ComposerLayer::guitar).approach = 1;   // (Stricken's chugs in threes)
    std::vector<ChordSpan> spans;
    for (int i = 0; i < 4; ++i)
        spans.push_back ({ i * 4.0, i * 4.0 + 4.0, Chord { i % 2 == 0 ? 2 : 5, i % 2 == 0 ? Chord::Type::minor : Chord::Type::major }, Key {} });
    ComposerContext c;
    const auto layers = composeLayers (s, spans, c);
    const auto starts = [] (const LineIdea& idea, std::function<bool (const LineNote&)> keep)
    {
        std::set<int> at;
        for (const auto& n : idea.notes)
            if (! n.keyswitch && keep (n))
                at.insert (juce::roundToInt (n.beat * 4.0));
        return at;
    };
    const auto all = [] (const LineNote&) { return true; };
    const auto guitar = starts (layers[(size_t) ComposerLayer::guitar], all);
    REQUIRE (guitar.size() > 20);
    const auto bass = starts (layers[(size_t) ComposerLayer::bass], all);
    const auto kicks = starts (layers[(size_t) ComposerLayer::drums], [] (const LineNote& n) { return n.pitch == 35 || n.pitch == 36; });
    // Every chug has the bass and a kick on it (16ths: rounded to the sixteenth).
    auto bassOn = 0, kickOn = 0;
    for (const auto g : guitar)
    {
        bassOn += bass.count (g) > 0 ? 1 : 0;
        kickOn += kicks.count (g) > 0 ? 1 : 0;
    }
    CHECK (bassOn >= (int) guitar.size() * 9 / 10);
    CHECK (kickOn >= (int) guitar.size() * 8 / 10);
    // The accents only: fewer.
    auto loose = s;
    loose.lane (ComposerLayer::drums).approach = 1;
    loose.lane (ComposerLayer::bass).approach = 1;
    const auto looser = composeLayers (loose, spans, c);
    CHECK (starts (looser[(size_t) ComposerLayer::drums], [] (const LineNote& n) { return n.pitch == 35 || n.pitch == 36; }).size() < kicks.size());
    CHECK (starts (looser[(size_t) ComposerLayer::bass], all).size() < bass.size());
    // STANDARD: neither follows the guitar.
    ComposerState plain;
    plain.riffFlavour = s.riffFlavour;
    const auto standard = composeLayers (plain, spans, c);
    CHECK (starts (standard[(size_t) ComposerLayer::bass], all) != bass);
}

TEST_CASE ("0.96.0: SPLIT CHUG: a verse type of its own, its riff kinds the owner's three and Waffle's", "[sections][types]")
{
    REQUIRE (isSectionTypeOf ("Verse", "SPLIT CHUG"));
    CHECK (isSectionTypeOf ("Pre-Chorus", "SPLIT CHUG"));
    CHECK_FALSE (isSectionTypeOf ("Chorus", "SPLIT CHUG"));
    ComposerState s;
    applySectionType (s, "Verse", "SPLIT CHUG");
    const auto names = baseSectionApproaches (s, ComposerLayer::guitar);
    REQUIRE (names.size() == 4);
    CHECK (names[0] == "SECOND-HALF STABS");
    CHECK (names[1] == "FIRST-HALF BURST");
    CHECK (names[2] == "HIT & PUSH");
    CHECK (names[3] == "BURST & SILENCE");
    CHECK (sectionApproaches (s, ComposerLayer::bass)[1] == "HOLDS THROUGH THE GAPS");
    CHECK (sectionApproaches (s, ComposerLayer::drums)[1] == "PLAIN BACKBEAT");

    for (juce::uint32 seed = 1; seed <= 30; ++seed)
    {
        RiffRecipe r;
        r.seed = seed;
        r.bars = 4;
        r.section = DrumSection::verse;
        const auto quiet = [] (const std::string& bar, int from, int to)
        {
            for (int i = from; i < to; ++i)
                if (bar[(size_t) i] != '-')
                    return false;
            return true;
        };
        // Going Under: a chord on 1, the first half otherwise silent, stabs in the second half; the 4th bar a breath.
        r.flavour = RiffFlavour::secondHalfStabs;
        const auto stabs = generateRiffBars (r);
        REQUIRE (stabs.size() == 4);
        CHECK (stabs[0][0] == '#');
        CHECK (quiet (stabs[0], 1, 7));
        auto second = 0;
        for (int i = 8; i < 16; ++i)
            second += stabs[0][(size_t) i] == '#' ? 1 : 0;
        CHECK (second >= 3);
        CHECK (quiet (stabs[3], 1, 16));
        // Papercut: the burst in the first half, the second half silent (or the intro's held chord), a pickup in the 4th bar.
        r.flavour = RiffFlavour::firstHalfBurst;
        const auto burst = generateRiffBars (r);
        CHECK (burst[0][0] == '*');
        CHECK ((quiet (burst[0], 11, 16) || burst[0].substr (8) == "========"));
        CHECK (burst[3].substr (13) == "223");
        // Call Me: a chord on 1 (or three quick chugs), the bar open, the push on the last three sixteenths.
        r.flavour = RiffFlavour::hitPush;
        const auto push = generateRiffBars (r);
        for (const auto& bar : push)
        {
            CHECK ((bar[0] == '#' || bar[0] == '*'));
            CHECK (quiet (bar, 3, 13));
            CHECK (bar.substr (13) == "[==");
        }
    }
}

TEST_CASE ("0.96.0: SPLIT CHUG's band: the bass on the hits or held through the gaps, the kick with the hits or a plain backbeat", "[sections][types]")
{
    ComposerState s;
    applySectionType (s, "Verse", "SPLIT CHUG");
    s.lane (ComposerLayer::guitar).approach = 2;   // (Call Me's hit and push)
    std::vector<ChordSpan> spans;
    for (int i = 0; i < 4; ++i)
        spans.push_back ({ i * 4.0, i * 4.0 + 4.0, Chord { i % 2 == 0 ? 4 : 2, i % 2 == 0 ? Chord::Type::minor : Chord::Type::major }, Key {} });
    ComposerContext c;
    const auto starts = [] (const LineIdea& idea, std::function<bool (const LineNote&)> keep)
    {
        std::set<int> at;
        for (const auto& n : idea.notes)
            if (! n.keyswitch && keep (n))
                at.insert (juce::roundToInt (n.beat * 4.0));
        return at;
    };
    const auto all = [] (const LineNote&) { return true; };
    const auto kick = [] (const LineNote& n) { return n.pitch == 35 || n.pitch == 36; };
    const auto layers = composeLayers (s, spans, c);
    const auto guitar = starts (layers[(size_t) ComposerLayer::guitar], all);
    REQUIRE (guitar.size() >= 4);
    // Automatic: the bass doubles the hits, the kick catches them.
    const auto bass = starts (layers[(size_t) ComposerLayer::bass], all);
    const auto kicks = starts (layers[(size_t) ComposerLayer::drums], kick);
    auto bassOn = 0, kickOn = 0;
    for (const auto g : guitar)
    {
        bassOn += bass.count (g) > 0 ? 1 : 0;
        kickOn += kicks.count (g) > 0 ? 1 : 0;
    }
    CHECK (bassOn >= (int) guitar.size() * 9 / 10);
    CHECK (kickOn >= (int) guitar.size() * 8 / 10);
    // HOLDS THROUGH THE GAPS: the same starts, each note held to the next (a beat or more here).
    auto held = s;
    held.lane (ComposerLayer::bass).approach = 1;
    held.lane (ComposerLayer::drums).approach = 1;
    const auto heldLayers = composeLayers (held, spans, c);
    const auto& heldBass = heldLayers[(size_t) ComposerLayer::bass];
    REQUIRE_FALSE (heldBass.notes.empty());
    auto longest = 0.0;
    for (const auto& n : heldBass.notes)
        longest = juce::jmax (longest, n.length);
    CHECK (longest >= 2.0);
    // PLAIN BACKBEAT: kick on 1 and 3 of every bar, snare on 2 and 4, whatever the guitar does.
    const auto beatKicks = starts (heldLayers[(size_t) ComposerLayer::drums], kick);
    const auto snares = starts (heldLayers[(size_t) ComposerLayer::drums], [] (const LineNote& n) { return n.pitch == 38; });
    for (int bar = 0; bar < 4; ++bar)
    {
        CHECK (beatKicks.count (bar * 16) == 1);
        CHECK (beatKicks.count (bar * 16 + 8) == 1);
        CHECK (snares.count (bar * 16 + 4) == 1);
        CHECK (snares.count (bar * 16 + 12) == 1);
    }
    CHECK (beatKicks.size() == 8);
}

namespace
{
    // (0.97.0) Four bars of A minor, F, C, G (a chord a bar) in A minor, and a state typed CLEAN VERSE.
    std::vector<ChordSpan> cleanSpans (double start = 0.0)
    {
        Key aMinor;
        for (const auto& k : Key::all())
            if (k.minor && k.pitchClass() == 9)
                aMinor = k;
        const std::array<Chord, 4> chords { Chord { 9, Chord::Type::minor }, Chord { 5, Chord::Type::major },
                                            Chord { 0, Chord::Type::major }, Chord { 7, Chord::Type::major } };
        std::vector<ChordSpan> spans;
        for (int bar = 0; bar < 8; ++bar)
            spans.push_back ({ start + bar * 4.0, start + bar * 4.0 + 4.0, chords[(size_t) (bar % 4)], aMinor });
        return spans;
    }

    ComposerState cleanState (int guitarApproach)
    {
        ComposerState s;
        applySectionType (s, "Verse", "CLEAN VERSE");
        s.lane (ComposerLayer::guitar).approach = guitarApproach;
        return s;
    }

    bool inChord (const std::vector<ChordSpan>& spans, const LineNote& n)
    {
        const auto& span = spans[(size_t) juce::jlimit (0, (int) spans.size() - 1, (int) std::floor (n.beat / 4.0 + 1.0e-6))];
        const auto pcs = span.chord.pitchClasses();
        return std::find (pcs.begin(), pcs.end(), ((n.pitch % 12) + 12) % 12) != pcs.end();
    }
}

TEST_CASE ("0.97.0: CLEAN VERSE: a verse type with five clean guitar parts and the band's options", "[sections][types]")
{
    REQUIRE (isSectionTypeOf ("Verse", "CLEAN VERSE"));
    CHECK (sectionTypesFor ("Verse")[2].name == "CLEAN VERSE");
    CHECK_FALSE (isSectionTypeOf ("Chorus", "CLEAN VERSE"));
    const auto s = cleanState (-1);
    CHECK (sectionBand (s) == SectionType::Band::clean);
    const auto guitar = baseSectionApproaches (s, ComposerLayer::guitar);
    REQUIRE (guitar.size() == 10);   // (0.100.0: PEDAL HOOK, MUTED DYAD WALK; 0.101.0: the still shapes)
    CHECK (guitar[0] == "RINGING ARPEGGIO");
    CHECK (guitar[1] == "PICKED CHORD");
    CHECK (guitar[2] == "SPARSE CLEAN NOTES");
    CHECK (guitar[3] == "GUITARS OUT");
    CHECK (guitar[4] == "HELD CHORD & PULSE");
    CHECK (baseSectionApproaches (s, ComposerLayer::bass).size() == 6);   // (0.97.2: LOCKED WITH THE KICK; 0.100.0: OUT, THEN IN HALFWAY)
    CHECK (baseSectionApproaches (s, ComposerLayer::drums).size() == 6);   // (0.100.0: OUT, THEN IN HALFWAY; 0.101.0: HALF-TIME HATS, TOM GROOVE)
    CHECK (baseSectionApproaches (s, ComposerLayer::chords).size() == 5);   // (0.100.0: OCTAVE DRONE)
    CHECK (baseSectionApproaches (s, ComposerLayer::lead).size() == 2);   // (0.101.0: the swells; automatic: the lead's own style)
    CHECK (sectionApproaches (s, ComposerLayer::melody).isEmpty());
    CHECK_FALSE (typedGuitarFlavour (s).has_value());   // (clean parts, not riff kinds)
}

TEST_CASE ("0.97.0: CLEAN VERSE's guitar parts", "[sections][types]")
{
    const ComposerContext c;
    for (const auto start : { 0.0, 32.0 })   // (a section after the song's start: the chords looked up by the idea's beats)
    {
        const auto spans = cleanSpans (start);
        // RINGING ARPEGGIO (Masterpiece): the low note on each bar's root, the top two the key's B and C over every chord.
        {
            const auto idea = composeLayers (cleanState (0), spans, c)[(size_t) ComposerLayer::guitar];
            REQUIRE (idea.notes.size() >= 8 * 8);
            std::set<int> tops;
            for (const auto& n : idea.notes)
            {
                if (n.pitch >= 55)
                    tops.insert (n.pitch % 12);
                if (std::abs (n.beat - std::round (n.beat / 4.0) * 4.0) < 1.0e-6)   // (each bar's first note: the root)
                    CHECK (n.pitch % 12 == spans[(size_t) std::round (n.beat / 4.0)].chord.root);
            }
            CHECK (tops.count (11) == 1);   // B: A minor's 2nd
            CHECK (tops.count (0) == 1);    // C: its 3rd
        }
        // PICKED CHORD (Circle With Me): one note every eighth, each in the chord sounding.
        {
            const auto idea = composeLayers (cleanState (1), spans, c)[(size_t) ComposerLayer::guitar];
            REQUIRE (idea.notes.size() == 8 * 8);
            for (size_t i = 0; i < idea.notes.size(); ++i)
            {
                CHECK (idea.notes[i].beat == Catch::Approx (i * 0.5));
                CHECK (inChord (spans, idea.notes[i]));
            }
        }
        // SPARSE CLEAN NOTES: two strikes a bar of one high chord tone; the eighth bar picked in eighths.
        {
            const auto idea = composeLayers (cleanState (2), spans, c)[(size_t) ComposerLayer::guitar];
            std::array<int, 8> perBar {};
            for (const auto& n : idea.notes)
            {
                ++perBar[(size_t) std::floor (n.beat / 4.0 + 1.0e-6)];
                CHECK (inChord (spans, n));
                CHECK ((n.pitch >= 64 && n.pitch <= 79));
            }
            for (int bar = 0; bar < 7; ++bar)
                CHECK (perBar[(size_t) bar] == 2);
            CHECK (perBar[7] == 8);
        }
        // GUITARS OUT: nothing.
        CHECK (composeLayers (cleanState (3), spans, c)[(size_t) ComposerLayer::guitar].notes.empty());
        // HELD CHORD & PULSE: a power chord (root, fifth, octave) struck on each chord, held to the next.
        {
            const auto idea = composeLayers (cleanState (4), spans, c)[(size_t) ComposerLayer::guitar];
            REQUIRE (idea.notes.size() == 8 * 3);
            for (size_t i = 0; i < idea.notes.size(); i += 3)
            {
                CHECK (idea.notes[i].beat == Catch::Approx ((double) (i / 3) * 4.0));
                std::vector<int> chord { idea.notes[i].pitch, idea.notes[i + 1].pitch, idea.notes[i + 2].pitch };
                std::sort (chord.begin(), chord.end());
                CHECK (chord[1] - chord[0] == 7);
                CHECK (chord[2] - chord[0] == 12);
                CHECK (chord[0] % 12 == spans[i / 3].chord.root);
                CHECK (idea.notes[i].length >= 3.5);
            }
        }
    }
}

TEST_CASE ("0.97.0: CLEAN VERSE's band follows the guitar's part when left automatic", "[sections][types]")
{
    const ComposerContext c;
    const auto spans = cleanSpans();
    const auto layer = [] (const std::array<LineIdea, composerLayerCount>& all, ComposerLayer l) -> const LineIdea& { return all[(size_t) l]; };
    // Circle With Me: no drums, no keys, the bass in eighths changing an eighth after the chord.
    {
        const auto all = composeLayers (cleanState (1), spans, c);
        CHECK (layer (all, ComposerLayer::drums).notes.empty());
        CHECK (layer (all, ComposerLayer::chords).notes.empty());
        const auto& bass = layer (all, ComposerLayer::bass).notes;
        REQUIRE (bass.size() == 8 * 8);
        CHECK (bass[8].pitch % 12 == 9);    // (bar 2's first eighth: still A)
        CHECK (bass[9].pitch % 12 == 5);    // (then F)
    }
    // Crawling / In The End: the guitars out, the keys carrying it, half-time drums (kick on 1 and 3, the snare ghosted).
    {
        const auto all = composeLayers (cleanState (3), spans, c);
        CHECK (layer (all, ComposerLayer::guitar).notes.empty());
        CHECK_FALSE (layer (all, ComposerLayer::chords).notes.empty());
        std::set<int> kicks;
        for (const auto& n : layer (all, ComposerLayer::drums).notes)
        {
            if (n.pitch == 36 && n.beat < 4.0)
                kicks.insert (juce::roundToInt (n.beat * 4.0));
            if (n.pitch == 38)
                CHECK (n.velocity < 0.4f);
        }
        CHECK (kicks == std::set<int> { 0, 8 });
    }
    // Masterpiece: syncopated roots, the light groove, held pads.
    {
        const auto all = composeLayers (cleanState (0), spans, c);
        CHECK (layer (all, ComposerLayer::bass).style == "Clean: syncopated roots");
        CHECK (layer (all, ComposerLayer::drums).style == "Clean: light groove");
        CHECK (layer (all, ComposerLayer::chords).style == "Clean: held pads");
        for (const auto& n : layer (all, ComposerLayer::chords).notes)
            CHECK (inChord (spans, n));
    }
    // A choice wins over the automatic one; the melody plays as it does without the type.
    {
        auto s = cleanState (1);
        s.lane (ComposerLayer::drums).approach = 0;
        s.lane (ComposerLayer::chords).approach = 2;
        s.lane (ComposerLayer::bass).approach = 3;
        const auto all = composeLayers (s, spans, c);
        CHECK (layer (all, ComposerLayer::drums).style == "Clean: light groove");
        CHECK (layer (all, ComposerLayer::chords).style == "Clean: piano line");
        CHECK (layer (all, ComposerLayer::bass).style == "Clean: octave eighths");
        ComposerState plain;
        CHECK (layer (all, ComposerLayer::melody).notes == layer (composeLayers (plain, spans, c), ComposerLayer::melody).notes);
    }
}

TEST_CASE ("0.97.1: a lane the section type writes offers the type's options, each a different part", "[sections][types]")
{
    const ComposerContext c;
    const auto spans = cleanSpans();
    const auto distinct = [] (const std::vector<LineIdea>& ideas)
    {
        std::set<juce::String> seen;
        for (const auto& idea : ideas)
        {
            juce::String key;
            for (const auto& n : idea.notes)
                key << n.pitch << "@" << juce::roundToInt (n.beat * 96.0) << "/" << juce::roundToInt (n.length * 96.0) << ";";
            seen.insert (key);
        }
        return (int) seen.size();
    };
    // The owner's report: DRONING's bass listed one bassline seven times.
    ComposerState droning;
    applySectionType (droning, "Chorus", "DRONING");
    REQUIRE (sectionTypeWritesLane (ComposerLayer::bass, droning, c));
    CHECK_FALSE (sectionTypeWritesLane (ComposerLayer::guitar, droning, c));
    CHECK_FALSE (sectionTypeWritesLane (ComposerLayer::melody, droning, c));
    const auto bass = composerChoices (ComposerLayer::bass, droning, spans, c);
    REQUIRE (bass.size() == (size_t) sectionApproaches (droning, ComposerLayer::bass).size());   // (0.97.2: LOCKED WITH THE KICK last; 0.160.0: the shared bass versions)
    CHECK (distinct (bass) == (int) bass.size());
    for (const auto l : { ComposerLayer::chords, ComposerLayer::drums })   // (0.97.2: seven each)
    {
        const auto ideas = composerChoices (l, droning, spans, c);
        const auto n = (l == ComposerLayer::drums ? 8u : 7u) + (size_t) extraApproaches (l).size();   // (0.116.0: THE GROOVE CARRIES ON; 0.145.0: the extras)
        CHECK (ideas.size() == n);
        CHECK (distinct (ideas) == n);   // (the keys' SILENT is the one with no notes)
    }
    CHECK (distinct (composerChoices (ComposerLayer::lead, droning, spans, c)) == 3 + (size_t) octaveLayerNames().size());   // (0.317.0: the octave layers)
    // WALKING INTO THE CHANGES: the root held, then two eighths stepping into the next chord's root.
    {
        auto s = droning;
        s.lane (ComposerLayer::bass).approach = 4;
        const auto idea = composeLayers (s, spans, c)[(size_t) ComposerLayer::bass];
        CHECK (idea.style == "Droning: walking into the changes");
        auto walks = 0;
        for (size_t i = 0; i + 2 < idea.notes.size(); ++i)
            if (idea.notes[i + 1].length < 0.6 && idea.notes[i + 2].length < 0.6 && i + 3 < idea.notes.size())
            {
                const auto target = idea.notes[i + 3].pitch;
                CHECK (std::abs (idea.notes[i + 2].pitch - target) <= 2);   // (a scale step into it)
                CHECK (std::abs (idea.notes[i + 1].pitch - target) <= 4);
                ++walks;
            }
        CHECK (walks >= 2);
    }
    // The other types: SPLIT CHUG's and STACCATO CHUG's bass and drums, CLEAN VERSE's guitar.
    ComposerState split;
    applySectionType (split, "Verse", "SPLIT CHUG");
    const auto splitDrums = 2u + (size_t) extraApproaches (ComposerLayer::drums).size();   // (0.145.0: 2 + the extras)
    CHECK (composerChoices (ComposerLayer::drums, split, spans, c).size() == splitDrums);
    CHECK (distinct (composerChoices (ComposerLayer::drums, split, spans, c)) == (int) splitDrums);
    CHECK_FALSE (sectionTypeWritesLane (ComposerLayer::guitar, split, c));   // (its guitar has its riff kinds and styles)
    const auto clean = cleanState (-1);
    CHECK (distinct (composerChoices (ComposerLayer::guitar, clean, spans, c)) == 10 + extraApproaches (ComposerLayer::guitar).size());   // (0.100.0: seven; 0.101.0: ten; 0.158.0: the shared riff kinds)
    CHECK (distinct (composerChoices (ComposerLayer::bass, clean, spans, c)) == 6 + extraApproaches (ComposerLayer::bass).size());     // (0.100.0: six; 0.160.0: the shared bass versions)
    // SYNC on: the lanes follow the sync lane, the styles back.
    auto synced = droning;
    synced.syncLane = (int) ComposerLayer::guitar;
    CHECK_FALSE (sectionTypeWritesLane (ComposerLayer::bass, synced, c));
    // STANDARD: the styles, as before.
    ComposerState plain;
    CHECK (composerChoices (ComposerLayer::bass, plain, spans, c).size() == (size_t) composerStyleCount (ComposerLayer::bass));
}


TEST_CASE ("0.97.2: LOCKED WITH THE KICK on the bass under every type that writes it", "[sections][types]")
{
    const ComposerContext c;
    const auto spans = cleanSpans();
    const auto starts = [] (const LineIdea& idea, bool kicksOnly)
    {
        std::set<int> at;
        for (const auto& n : idea.notes)
            if (! n.keyswitch && (! kicksOnly || n.pitch == 35 || n.pitch == 36))
                at.insert (juce::roundToInt (n.beat * 8.0));
        return at;
    };
    for (const auto& [name, type] : { std::pair<const char*, const char*> { "Chorus", "DRONING" }, { "Verse", "STACCATO CHUG" },
                                      { "Verse", "SPLIT CHUG" }, { "Verse", "CLEAN VERSE" }, { "Breakdown", "HEAVY CHUG" },
                                      { "Chorus", "DRIVING" }, { "Chorus", "SYNCOPATED DRIVE" }, { "Verse", "MUTED DRIVE" } })   // (0.98.0, 0.99.0, 0.100.0)
    {
        INFO (type);
        ComposerState s;
        applySectionType (s, name, type);
        const auto names = sectionApproaches (s, ComposerLayer::bass);
        REQUIRE_FALSE (names.isEmpty());
        CHECK (names[names.size() - 1] == "LOCKED WITH THE KICK");
        s.lane (ComposerLayer::bass).approach = names.size() - 1;
        if (juce::String (type) == "CLEAN VERSE")
            s.lane (ComposerLayer::drums).approach = 0;   // (the light groove: kicks to lock to)
        const auto all = composeLayers (s, spans, c);
        const auto& bass = all[(size_t) ComposerLayer::bass];
        CHECK (bass.style == "Locked with the kick");
        const auto kicks = starts (all[(size_t) ComposerLayer::drums], true);
        REQUIRE_FALSE (kicks.empty());
        CHECK (starts (bass, false) == kicks);
    }
    // No drums in the part (CLEAN VERSE's NO DRUMS): the roots on every beat.
    ComposerState quiet;
    applySectionType (quiet, "Verse", "CLEAN VERSE");
    quiet.lane (ComposerLayer::drums).approach = 2;
    quiet.lane (ComposerLayer::bass).approach = sectionApproaches (quiet, ComposerLayer::bass).size() - 1;   // (0.100.0: LOCKED WITH THE KICK moved to 6th; 0.160.0: still the last)
    CHECK (composeLayers (quiet, spans, c)[(size_t) ComposerLayer::bass].notes.size() == 8 * 4);
}

TEST_CASE ("0.98.0: the DRIVING chorus's options for every lane", "[sections][types]")
{
    ComposerState s;
    applySectionType (s, "Chorus", "DRIVING");
    const ComposerContext c;
    CHECK (sectionTypeWritesLane (ComposerLayer::bass, s, c));
    CHECK (sectionTypeWritesLane (ComposerLayer::drums, s, c));
    CHECK (sectionTypeWritesLane (ComposerLayer::chords, s, c));
    CHECK (sectionTypeWritesLane (ComposerLayer::lead, s, c));
    CHECK_FALSE (sectionTypeWritesLane (ComposerLayer::melody, s, c));
    CHECK (baseSectionApproaches (s, ComposerLayer::guitar).size() == 8);   // (0.117.0: the turnaround; 0.195.0: FULL CHORDS ON 1, 4 AND 7)
    CHECK (baseSectionApproaches (s, ComposerLayer::bass).size() == 6);   // (0.117.0: the dominant pedal)
    CHECK (baseSectionApproaches (s, ComposerLayer::drums).size() == 7);   // (0.116.0: two more)
    CHECK (baseSectionApproaches (s, ComposerLayer::chords).size() == 4);
    CHECK (baseSectionApproaches (s, ComposerLayer::lead).size() == 4);   // (0.117.0: the falling octaves)
    // Every option of every lane a different part.
    s.lane (ComposerLayer::lead).on = true;
    const auto spans = cleanSpans();
    for (const auto l : { ComposerLayer::guitar, ComposerLayer::bass, ComposerLayer::drums, ComposerLayer::chords, ComposerLayer::lead })
    {
        INFO (composerLayerName (l));
        const auto names = sectionApproaches (s, l);
        std::set<std::vector<std::tuple<int, int, int>>> parts;
        for (int i = 0; i < names.size(); ++i)
        {
            auto each = s;
            each.lane (l).approach = i;
            std::vector<std::tuple<int, int, int>> notes;
            const auto all = composeLayers (each, spans, c);   // (kept: a loop over a temporary's member dangles; MSVC read it empty)
            for (const auto& n : all[(size_t) l].notes)
                notes.emplace_back (juce::roundToInt (n.beat * 96.0), n.pitch, juce::roundToInt (n.length * 96.0));
            parts.insert (notes);
        }
        CHECK ((int) parts.size() == names.size());
    }
}

TEST_CASE ("0.98.0: the DRIVING chorus's guitar shapes", "[sections][types]")
{
    for (juce::uint32 seed = 1; seed < 30; ++seed)
    {
        RiffRecipe r;
        r.flavour = RiffFlavour::drivingEighths;
        r.section = DrumSection::chorus;
        r.bars = 4;
        r.seed = seed;
        const auto barsOf = [&r] (int approach) { r.approach = approach; return generateRiffBars (r, 16); };
        const auto struck = [] (const std::string& bar) { int n = 0; for (int i = 0; i < 16; i += 2) n += bar[(size_t) i] != '=' && bar[(size_t) i] != '-'; return n; };
        // STRAIGHT EIGHTHS: every eighth struck.
        for (const auto& bar : barsOf (0))
            CHECK (struck (bar) == 8);
        // SYNCOPATED THIRD BAR: the third bar rung across the beats (fewer hits), the others in eighths.
        {
            const auto bars = barsOf (1);
            REQUIRE (bars.size() == 4);
            CHECK (struck (bars[0]) == 8);
            CHECK (struck (bars[2]) <= 4);
            CHECK (bars[2].find ('=') != std::string::npos);
        }
        // OPEN AND MUTED IN TURN: open bars, muted bars.
        {
            const auto bars = barsOf (2);
            CHECK (std::string ("#o").find (bars[0][0]) != std::string::npos);
            CHECK (std::string ("*x").find (bars[1][0]) != std::string::npos);
            CHECK (std::string ("#o").find (bars[2][0]) != std::string::npos);
            CHECK (std::string ("*x").find (bars[3][0]) != std::string::npos);
        }
        // SLIDES INTO THE CHANGES: the second and fourth bars end in two chords stepping up into the next.
        {
            const auto bars = barsOf (3);
            CHECK (bars[1].substr (14) == "[]");
            CHECK (bars[3].substr (14) == "[]");
        }
        // STRUMMED FULL CHORDS, MOVING POWER CHORDS.
        for (const auto& bar : barsOf (4))
            CHECK (bar.find ('%') != std::string::npos);
        auto moved = false;
        for (const auto& bar : barsOf (5))
            moved = moved || bar.find_first_of ("123456789") != std::string::npos;
        CHECK (moved);
    }
}

TEST_CASE ("0.98.0: the DRIVING chorus's band", "[sections][types]")
{
    const ComposerContext c;
    const auto spans = cleanSpans();
    ComposerState s;
    applySectionType (s, "Chorus", "DRIVING");
    s.lane (ComposerLayer::lead).on = true;
    const auto with = [&s] (ComposerLayer l, int approach) { auto each = s; each.lane (l).approach = approach; return each; };
    const auto at = [] (const LineIdea& idea, double beat, int pitch)
    {
        return std::any_of (idea.notes.begin(), idea.notes.end(), [&] (const LineNote& n) { return n.pitch == pitch && std::abs (n.beat - beat) < 1.0e-6; });
    };
    // ROOT EIGHTHS: eight a bar, each the bar's root.
    {
        const auto bass = composeLayers (with (ComposerLayer::bass, 0), spans, c)[(size_t) ComposerLayer::bass];
        REQUIRE (bass.notes.size() == 8 * 8);
        for (const auto& n : bass.notes)
            CHECK (n.pitch % 12 == spans[(size_t) std::floor (n.beat / 4.0 + 1.0e-6)].chord.root);
    }
    // WALKING INTO THE CHANGES: the last eighth before each change a scale step under the next root.
    {
        const auto bass = composeLayers (with (ComposerLayer::bass, 2), spans, c)[(size_t) ComposerLayer::bass];
        REQUIRE (bass.notes.size() == 8 * 8);
        auto walked = 0;
        for (const auto& n : bass.notes)
            if (std::abs (n.beat - (std::floor (n.beat / 4.0) * 4.0 + 3.5)) < 1.0e-6)
            {
                const auto next = spans[(size_t) ((int) std::floor (n.beat / 4.0) + 1) % spans.size()].chord.root;
                const auto gap = ((next - n.pitch % 12) + 12) % 12;
                CHECK ((gap == 1 || gap == 2));
                ++walked;
            }
        CHECK (walked == 8);
    }
    // HALF TIME, KICK ON THE EIGHTHS: a kick on every eighth of the first bar, the snare on 3.
    {
        const auto drums = composeLayers (with (ComposerLayer::drums, 1), spans, c)[(size_t) ComposerLayer::drums];
        for (int e = 0; e < 8; ++e)
            CHECK (at (drums, e * 0.5, GmDrum::kick));
        CHECK (at (drums, 2.0, GmDrum::snare));
        CHECK_FALSE (at (drums, 1.0, GmDrum::snare));
    }
    // CYMBALS ON THE BEATS, KICKS BETWEEN.
    {
        const auto drums = composeLayers (with (ComposerLayer::drums, 2), spans, c)[(size_t) ComposerLayer::drums];
        for (const auto beat : { 4.0, 5.0, 6.0, 7.0 })
            CHECK (at (drums, beat, GmDrum::crash2));
        for (const auto beat : { 4.5, 5.5, 6.5, 7.5 })
            CHECK (at (drums, beat, GmDrum::kick));
        CHECK_FALSE (at (drums, 5.0, GmDrum::kick));
    }
    // A fill on the last beat of every four bars.
    {
        const auto drums = composeLayers (with (ComposerLayer::drums, 0), spans, c)[(size_t) ComposerLayer::drums];
        CHECK (at (drums, 15.5, GmDrum::tomHigh));
        CHECK (at (drums, 31.75, GmDrum::tomFloor));
        CHECK (at (drums, 16.0, GmDrum::crash));
    }
    // The keys: answering in bars 3 and 4 only; silent.
    {
        const auto keys = composeLayers (with (ComposerLayer::chords, 1), spans, c)[(size_t) ComposerLayer::chords];
        REQUIRE_FALSE (keys.notes.empty());
        for (const auto& n : keys.notes)
            CHECK ((int) std::floor (n.beat / 4.0 + 1.0e-6) % 4 >= 2);
        CHECK (composeLayers (with (ComposerLayer::chords, 3), spans, c)[(size_t) ComposerLayer::chords].notes.empty());
    }
    // The lead's squeal: a pinch harmonic on the last beat of every four bars, bent.
    {
        const auto lead = composeLayers (with (ComposerLayer::lead, 1), spans, c)[(size_t) ComposerLayer::lead];
        auto squeals = 0;
        for (const auto& n : lead.notes)
            if (GuitarVelocity::midiOf (n.velocity) >= 127)
            {
                CHECK (std::fmod (n.beat, 16.0) == Catch::Approx (15.0));
                CHECK (n.effect == LineNote::Effect::bend);
                ++squeals;
            }
        CHECK (squeals == 2);
    }
    // AUTOMATIC: the band still writes its part (not the lanes' usual styles).
    {
        const auto all = composeLayers (s, spans, c);
        CHECK (all[(size_t) ComposerLayer::bass].style.startsWith ("Driving"));
        CHECK (all[(size_t) ComposerLayer::drums].style.startsWith ("Driving"));
    }
}

TEST_CASE ("0.99.0: SYNCOPATED DRIVE: a chorus type with its options", "[sections][types]")
{
    REQUIRE (isSectionTypeOf ("Chorus", "SYNCOPATED DRIVE"));
    CHECK (sectionTypesFor ("Chorus")[1].name == "SYNCOPATED DRIVE");
    CHECK_FALSE (isSectionTypeOf ("Verse", "SYNCOPATED DRIVE"));
    ComposerState s;
    applySectionType (s, "Chorus", "SYNCOPATED DRIVE");
    const ComposerContext c;
    for (const auto l : { ComposerLayer::bass, ComposerLayer::drums, ComposerLayer::chords, ComposerLayer::lead })
        CHECK (sectionTypeWritesLane (l, s, c));
    CHECK_FALSE (sectionTypeWritesLane (ComposerLayer::melody, s, c));
    CHECK (baseSectionApproaches (s, ComposerLayer::guitar).size() == 5);   // (0.117.0: the turnaround)
    CHECK (baseSectionApproaches (s, ComposerLayer::bass).size() == 5);   // (0.117.0: the dominant pedal)
    CHECK (baseSectionApproaches (s, ComposerLayer::drums).size() == 4);
    CHECK (baseSectionApproaches (s, ComposerLayer::chords).size() == 3);
    CHECK (baseSectionApproaches (s, ComposerLayer::lead).size() == 3);
    s.lane (ComposerLayer::lead).on = true;
    const auto spans = cleanSpans();
    for (const auto l : { ComposerLayer::guitar, ComposerLayer::bass, ComposerLayer::drums, ComposerLayer::chords, ComposerLayer::lead })
    {
        INFO (composerLayerName (l));
        const auto names = sectionApproaches (s, l);
        std::set<std::vector<std::tuple<int, int, int>>> parts;
        for (int i = 0; i < names.size(); ++i)
        {
            auto each = s;
            each.lane (l).approach = i;
            std::vector<std::tuple<int, int, int>> notes;
            const auto all = composeLayers (each, spans, c);   // (kept: a loop over a temporary's member dangles; MSVC read it empty)
            for (const auto& n : all[(size_t) l].notes)
                notes.emplace_back (juce::roundToInt (n.beat * 96.0), n.pitch, juce::roundToInt (n.length * 96.0));
            parts.insert (notes);
        }
        CHECK ((int) parts.size() == names.size());
    }
}

TEST_CASE ("0.99.0: SYNCOPATED DRIVE's guitar shapes", "[sections][types]")
{
    const auto struck = [] (const std::string& bar) { int n = 0; for (int i = 0; i < 16; i += 2) n += bar[(size_t) i] != '=' && bar[(size_t) i] != '-'; return n; };
    std::set<std::string> automatic;
    for (juce::uint32 seed = 1; seed < 40; ++seed)
    {
        RiffRecipe r;
        r.flavour = RiffFlavour::syncopatedDrive;
        r.section = DrumSection::chorus;
        r.bars = 4;
        r.seed = seed;
        {
            const auto bars = generateRiffBars (r, 16);
            REQUIRE (bars.size() == 4);
            automatic.insert (bars[0].substr (0, 1) + (bars[0].find ('-') != std::string::npos ? "K" : "") + bars[3].substr (14));
        }
        const auto barsOf = [&r] (int approach) { r.approach = approach; return generateRiffBars (r, 16); };
        // STABS, THEN EIGHTHS: two bars of stabs with silence, then eighths.
        {
            const auto bars = barsOf (0);
            for (int b = 0; b < 2; ++b)
            {
                CHECK (bars[(size_t) b].find ('-') != std::string::npos);
                CHECK (struck (bars[(size_t) b]) <= 3);
            }
            CHECK (struck (bars[2]) == 8);
            CHECK (struck (bars[3]) == 8);
        }
        // SYNCOPATED THIRD BAR.
        CHECK (struck (barsOf (1)[2]) <= 4);
        // PUSHED CHANGES: every bar's last eighth the next chord.
        for (const auto& bar : barsOf (2))
            CHECK (bar[14] == '_');
        // STABS, THEN PUSHES.
        {
            const auto bars = barsOf (3);
            CHECK (bars[0].find ('-') != std::string::npos);
            CHECK (bars[3][14] == '_');
        }
    }
    CHECK (automatic.size() >= 3);   // (AUTOMATIC draws the shapes in turn)
    // The push plays the next chord's power chord on the bar's last eighth.
    {
        RiffRecipe r;
        r.flavour = RiffFlavour::syncopatedDrive;
        r.section = DrumSection::chorus;
        r.bars = 4;
        r.approach = 2;
        const auto spans = cleanSpans();
        const auto idea = generateRiff (r, spans, 4.0, GuitarTuning::all().front(), GuitarVelocities {});
        std::set<int> at35;
        for (const auto& n : idea.notes)
            if (! n.keyswitch && std::abs (n.beat - 3.5) < 1.0e-6)
                at35.insert (n.pitch % 12);
        CHECK (at35.count (5) == 1);   // F, the second bar's chord
        CHECK (at35.count (0) == 1);   // its fifth
        CHECK (at35.count (9) == 0);   // not A, the first bar's
    }
}

TEST_CASE ("0.99.0: SYNCOPATED DRIVE's band locks the bass and kick in the figure", "[sections][types]")
{
    const ComposerContext c;
    const auto spans = cleanSpans();
    ComposerState s;
    applySectionType (s, "Chorus", "SYNCOPATED DRIVE");
    s.lane (ComposerLayer::lead).on = true;
    const auto with = [&s] (ComposerLayer l, int approach) { auto each = s; each.lane (l).approach = approach; return each; };
    const std::vector<double> figure { 0.0, 1.5, 3.0, 4.5, 5.5, 6.5, 7.5 };
    // The bass: 1, the and of 2, 4 held over the bar line, then the off-beats; each the chord's root there.
    const auto bass = composeLayers (with (ComposerLayer::bass, 0), spans, c)[(size_t) ComposerLayer::bass];
    REQUIRE (bass.notes.size() == 7 * 4);
    for (size_t i = 0; i < figure.size(); ++i)
    {
        CHECK (bass.notes[i].beat == Catch::Approx (figure[i]));
        CHECK (bass.notes[i].pitch % 12 == spans[(size_t) std::floor (figure[i] / 4.0)].chord.root);
    }
    CHECK (bass.notes[2].beat + bass.notes[2].length > 4.0);   // (tied over the bar line)
    // The drums: the kick on the same figure (the fill's last beat aside), the snare on 3 (half time) or 2 and 4.
    for (int approach = 0; approach < 2; ++approach)
    {
        const auto drums = composeLayers (with (ComposerLayer::drums, approach), spans, c)[(size_t) ComposerLayer::drums];
        std::set<int> kicks, snares;
        for (const auto& n : drums.notes)
            if (n.beat < 8.0 - 1.0e-6)
            {
                if (n.pitch == GmDrum::kick)
                    kicks.insert (juce::roundToInt (n.beat * 8.0));
                if (n.pitch == GmDrum::snare)
                    snares.insert (juce::roundToInt (n.beat * 8.0));
            }
        std::set<int> expected;
        for (const auto f : figure)
            expected.insert (juce::roundToInt (f * 8.0));
        CHECK (kicks == expected);
        if (approach == 0)
            CHECK (snares == std::set<int> { 16, 48 });
        else
            CHECK (snares == std::set<int> { 8, 24, 40, 56 });
    }
    // The keys' stabs on the figure.
    {
        const auto keys = composeLayers (with (ComposerLayer::chords, 1), spans, c)[(size_t) ComposerLayer::chords];
        std::set<int> starts;
        for (const auto& n : keys.notes)
            if (n.beat < 8.0 - 1.0e-6)
                starts.insert (juce::roundToInt (n.beat * 8.0));
        std::set<int> expected;
        for (const auto f : figure)
            expected.insert (juce::roundToInt (f * 8.0));
        CHECK (starts == expected);
    }
    // The lead: three notes going round in eighths (the fourth repeats the first) within a chord.
    {
        const auto lead = composeLayers (with (ComposerLayer::lead, 0), spans, c)[(size_t) ComposerLayer::lead];
        REQUIRE (lead.notes.size() >= 8);
        CHECK (lead.notes[0].pitch == lead.notes[3].pitch);
        CHECK (lead.notes[1].pitch == lead.notes[4].pitch);
        CHECK (lead.notes[0].pitch != lead.notes[1].pitch);
        CHECK (lead.notes[1].pitch != lead.notes[2].pitch);
    }
    // AUTOMATIC writes the band's own parts.
    const auto all = composeLayers (s, spans, c);
    CHECK ((all[(size_t) ComposerLayer::bass].style.startsWith ("Syncopated") || all[(size_t) ComposerLayer::bass].style.startsWith ("Driving")));
    CHECK (all[(size_t) ComposerLayer::drums].style.startsWith ("Syncopated"));
}

TEST_CASE ("0.100.0: MUTED DRIVE: a verse type of palm-muted eighths with its band", "[sections][types]")
{
    REQUIRE (isSectionTypeOf ("Verse", "MUTED DRIVE"));
    CHECK (sectionTypesFor ("Verse")[3].name == "MUTED DRIVE");
    ComposerState s;
    applySectionType (s, "Verse", "MUTED DRIVE");
    const ComposerContext c;
    for (const auto l : { ComposerLayer::bass, ComposerLayer::drums, ComposerLayer::chords, ComposerLayer::lead })
        CHECK (sectionTypeWritesLane (l, s, c));
    CHECK (baseSectionApproaches (s, ComposerLayer::guitar).size() == 3);
    CHECK (baseSectionApproaches (s, ComposerLayer::bass).size() == 4);
    CHECK (baseSectionApproaches (s, ComposerLayer::drums).size() == 4);   // (0.118.0: FOUR ON THE FLOOR)
    const auto struck = [] (const std::string& bar) { int n = 0; for (int i = 0; i < 16; i += 2) n += bar[(size_t) i] != '=' && bar[(size_t) i] != '-'; return n; };
    for (juce::uint32 seed = 1; seed < 30; ++seed)
    {
        RiffRecipe r;
        r.flavour = RiffFlavour::mutedDrive;
        r.section = DrumSection::verse;
        r.bars = 4;
        r.seed = seed;
        // AUTOMATIC: every bar in eighths, never an open power chord (the verse holds back; the walk aside).
        for (const auto& bar : generateRiffBars (r, 16))
        {
            CHECK (struck (bar) == 8);
            CHECK (bar.find ('#') == std::string::npos);
        }
        // SINGLE NOTES, THEN CHORDS: two bars of muted root notes, then muted power chords, the last rocking.
        r.approach = 0;
        const auto bars = generateRiffBars (r, 16);
        CHECK (bars[0].substr (0, 8) == "x=x=x=x=");
        CHECK (bars[2][0] == '*');   // (muted power chords, never the single notes again)
        CHECK (bars[3].find_first_of ("123456789") != std::string::npos);
    }
    // The band: closed hats in eighths and a plain backbeat; the bass on the roots in eighths.
    const auto spans = cleanSpans();
    auto plain = s;
    plain.lane (ComposerLayer::drums).approach = 0;
    plain.lane (ComposerLayer::bass).approach = 0;
    const auto all = composeLayers (plain, spans, c);
    std::set<int> snares;
    auto hats = 0;
    for (const auto& n : all[(size_t) ComposerLayer::drums].notes)
    {
        if (n.beat < 4.0 - 1.0e-6 && n.pitch == GmDrum::snare)
            snares.insert (juce::roundToInt (n.beat * 2.0));
        hats += n.beat < 4.0 - 1.0e-6 && n.pitch == GmDrum::closedHat;
    }
    CHECK (snares == std::set<int> { 2, 6 });
    CHECK (hats == 8);
    CHECK (all[(size_t) ComposerLayer::bass].notes.size() == 8 * 8);
    CHECK (all[(size_t) ComposerLayer::chords].notes.empty());   // (the keys out)
}

TEST_CASE ("0.100.0: STACCATO CHUG's GALLOP & SQUEAL and the double-kick carpet", "[sections][types]")
{
    ComposerState s;
    applySectionType (s, "Verse", "STACCATO CHUG");
    const auto guitar = baseSectionApproaches (s, ComposerLayer::guitar);
    REQUIRE (guitar.size() == 7);
    CHECK (guitar[6] == "GALLOP & SQUEAL");
    const auto drums = baseSectionApproaches (s, ComposerLayer::drums);
    REQUIRE (drums.size() == 3);
    CHECK (drums[2] == "DOUBLE-KICK CARPET");
    RiffRecipe r;
    r.flavour = RiffFlavour::gallopSqueal;
    r.section = DrumSection::verse;
    r.bars = 4;
    for (juce::uint32 seed = 1; seed < 20; ++seed)
    {
        r.seed = seed;
        const auto bars = generateRiffBars (r, 16);
        REQUIRE (bars.size() == 4);
        CHECK (bars[0] == bars[2]);
        CHECK (bars[0].substr (0, 4) == "x-xx");   // (the gallop)
        CHECK (bars[1].find ('p') != std::string::npos);   // (the squeal)
        CHECK (bars[3].find ('K') != std::string::npos);   // (the turn on the seventh)
    }
    // The carpet: sixteenth kicks and a snare on every beat, the fourth bar's kicks with the guitar.
    const ComposerContext c;
    const auto spans = cleanSpans();
    s.lane (ComposerLayer::guitar).approach = 6;
    s.lane (ComposerLayer::drums).approach = 2;
    const auto all = composeLayers (s, spans, c);
    const auto& beat = all[(size_t) ComposerLayer::drums];
    std::set<int> kicks0, snares0, kicks3;
    for (const auto& n : beat.notes)
    {
        const auto bar = (int) std::floor (n.beat / 4.0 + 1.0e-6);
        if (bar == 0 && n.pitch == GmDrum::kick) kicks0.insert (juce::roundToInt (n.beat * 4.0));
        if (bar == 0 && n.pitch == GmDrum::snare) snares0.insert (juce::roundToInt (n.beat));
        if (bar == 3 && n.pitch == GmDrum::kick) kicks3.insert (juce::roundToInt (n.beat * 4.0));
    }
    CHECK (kicks0.size() == 16);
    CHECK (snares0 == std::set<int> { 0, 1, 2, 3 });
    CHECK (kicks3.size() < 16);
    CHECK_FALSE (kicks3.empty());
}

TEST_CASE ("0.100.0: CLEAN VERSE's PEDAL HOOK, MUTED DYAD WALK, OCTAVE DRONE and the band in halfway", "[sections][types]")
{
    const ComposerContext c;
    const auto spans = cleanSpans();   // (A minor: Am F C G, a bar each, 8 bars)
    // PEDAL HOOK: the key's A in eighths under every chord; the hook on E, F and D the same over every chord.
    {
        auto s = cleanState (5);
        const auto all = composeLayers (s, spans, c);
        const auto& idea = all[(size_t) ComposerLayer::guitar];
        std::set<int> low, high;
        for (const auto& n : idea.notes)
            (n.pitch < 60 ? low : high).insert (n.pitch % 12);
        CHECK (low == std::set<int> { 9 });
        CHECK (high == std::set<int> { 2, 4, 5 });
    }
    // MUTED DYAD WALK: two muted notes every eighth, the lower the chord's root.
    {
        auto s = cleanState (6);
        const auto all = composeLayers (s, spans, c);
        const auto& idea = all[(size_t) ComposerLayer::guitar];
        REQUIRE (idea.notes.size() == 8 * 8 * 2);
        for (size_t i = 0; i < idea.notes.size(); i += 2)
        {
            const auto lowNote = juce::jmin (idea.notes[i].pitch, idea.notes[i + 1].pitch);
            CHECK (lowNote % 12 == spans[(size_t) std::floor (idea.notes[i].beat / 4.0 + 1.0e-6)].chord.root);
            CHECK (GuitarVelocity::midiOf (idea.notes[i].velocity) < 60);
        }
    }
    // OCTAVE DRONE: A and its octave held two bars at a time.
    {
        auto s = cleanState (0);
        s.lane (ComposerLayer::chords).approach = 4;
        const auto all = composeLayers (s, spans, c);
        const auto& keys = all[(size_t) ComposerLayer::chords];
        REQUIRE (keys.notes.size() == 4 * 2);
        for (const auto& n : keys.notes)
        {
            CHECK (n.pitch % 12 == 9);
            CHECK (n.length > 7.5);
        }
    }
    // OUT, THEN IN HALFWAY: nothing in the first four bars, the parts from bar 5.
    {
        auto s = cleanState (0);
        s.lane (ComposerLayer::bass).approach = 4;
        s.lane (ComposerLayer::drums).approach = 3;
        const auto all = composeLayers (s, spans, c);
        for (const auto l : { ComposerLayer::bass, ComposerLayer::drums })
        {
            const auto& idea = all[(size_t) l];
            REQUIRE_FALSE (idea.notes.empty());
            for (const auto& n : idea.notes)
                CHECK (n.beat >= 16.0 - 1.0e-6);
        }
    }
}


TEST_CASE ("0.101.0: CLEAN VERSE's still shape, swell melody and drums (Circle With Me)", "[sections][types]")
{
    const ComposerContext c;
    const auto spans = cleanSpans();   // (A minor: Am F C G, a bar each, 8 bars)
    // STILL SHAPE IN THREES: A, C, E picked in threes over every eighth, whatever the chord; D (the step under E)
    // only on the seventh eighth of every fourth bar.
    {
        auto s = cleanState (7);
        const auto all = composeLayers (s, spans, c);
        const auto& idea = all[(size_t) ComposerLayer::guitar];
        REQUIRE (idea.notes.size() == 8 * 8);
        std::set<int> pitches;
        for (size_t i = 0; i < idea.notes.size(); ++i)
        {
            const auto& n = idea.notes[i];
            CHECK (n.beat == Catch::Approx (0.5 * (double) i));
            CHECK (GuitarVelocity::midiOf (n.velocity) < 60);
            pitches.insert (n.pitch);
            const auto bar = (int) i / 8, inBar = (int) i % 8;
            if (bar % 4 == 3 && inBar == 6)
                CHECK (n.pitch == 62);
            else
                CHECK (n.pitch == std::array<int, 3> { 57, 60, 64 }[(i % 16) % 3]);
        }
        CHECK (pitches == std::set<int> { 57, 60, 62, 64 });
    }
    // SIXTEENTHS: the same notes, twice as many, starting again every bar.
    {
        auto s = cleanState (8);
        const auto all = composeLayers (s, spans, c);
        const auto& idea = all[(size_t) ComposerLayer::guitar];
        REQUIRE (idea.notes.size() == 8 * 16);
        for (int bar = 0; bar < 8; ++bar)
            CHECK (idea.notes[(size_t) bar * 16].pitch == 57);
    }
    // STILL CLUSTER: E, F, C (A minor's fifth, sixth, third) picked middle, top, low; the cycle's last eighth A under.
    {
        auto s = cleanState (9);
        const auto all = composeLayers (s, spans, c);
        const auto& idea = all[(size_t) ComposerLayer::guitar];
        REQUIRE (idea.notes.size() == 8 * 8);
        for (size_t i = 0; i < idea.notes.size(); ++i)
        {
            if (i % 16 == 15)
                CHECK (idea.notes[i].pitch == 57);
            else
                CHECK (idea.notes[i].pitch == std::array<int, 3> { 64, 65, 60 }[(i % 16) % 3]);
        }
    }
    // Left on AUTOMATIC under a still shape, the bass changes late in eighths, the drums take the half-time hats,
    // the keys stay out (as the song).
    {
        auto s = cleanState (7);
        const auto all = composeLayers (s, spans, c);
        CHECK (all[(size_t) ComposerLayer::drums].style == "Clean: half-time hats");
        CHECK (all[(size_t) ComposerLayer::bass].style == "Clean: eighths, changing late");
        CHECK (all[(size_t) ComposerLayer::chords].notes.empty());
    }
    // HALF-TIME HATS: the snare on beat 3 of every bar; TOM GROOVE: the hat's foot on every beat, toms, the snare on 4.
    {
        auto s = cleanState (0);
        s.lane (ComposerLayer::drums).approach = 4;
        auto all = composeLayers (s, spans, c);
        int snares = 0;
        for (const auto& n : all[(size_t) ComposerLayer::drums].notes)
            if (n.pitch == 38)
            {
                ++snares;
                CHECK (std::fmod (n.beat, 4.0) == Catch::Approx (2.0));
            }
        CHECK (snares == 8);
        s.lane (ComposerLayer::drums).approach = 5;
        all = composeLayers (s, spans, c);
        int feet = 0, toms = 0, loud = 0;
        for (const auto& n : all[(size_t) ComposerLayer::drums].notes)
        {
            feet += n.pitch == 44 ? 1 : 0;
            toms += n.pitch == 43 || n.pitch == 45 ? 1 : 0;
            if (n.pitch == 38 && n.velocity > 0.8f)
            {
                ++loud;
                CHECK (std::fmod (n.beat, 4.0) == Catch::Approx (3.0));
            }
        }
        CHECK (feet == 8 * 4);
        CHECK (toms >= 8 * 3);
        CHECK (loud == 8);
    }
    // The lead: AUTOMATIC plays its own style as before; SWELL MELODY steps down the scale from the third, every
    // note a swell, longer at first; SWELL, THEN WARBLE picks the long ones again with quarter-tone bends.
    {
        auto plainState = cleanState (7);
        const auto automatic = composeLayers (plainState, spans, c)[(size_t) ComposerLayer::lead];
        CHECK_FALSE (automatic.style.startsWith ("Clean"));
        auto s = cleanState (7);
        s.lane (ComposerLayer::lead).approach = 0;
        const auto all = composeLayers (s, spans, c);
        const auto& lead = all[(size_t) ComposerLayer::lead];
        REQUIRE (lead.notes.size() == 9);
        CHECK (lead.notes.front().pitch % 12 == 0);   // (C, A minor's third)
        CHECK (lead.notes.front().length > lead.notes.back().length * 1.5);
        for (size_t i = 1; i < lead.notes.size(); ++i)
            if (i != 3)   // (the second time round starts on the third again)
                CHECK (lead.notes[i].pitch < lead.notes[i - 1].pitch);
        for (const auto& n : lead.notes)
        {
            CHECK (n.effect == LineNote::Effect::swell);
            const auto pc = n.pitch % 12;
            CHECK ((pc == 9 || pc == 11 || pc == 0 || pc == 2 || pc == 4 || pc == 5 || pc == 7));
        }
        // The swells become expression ramps from nothing.
        const auto controllers = Studio::effectControllers (lead.notes, 2);
        int fromNothing = 0;
        for (const auto& k : controllers)
            if (k.type == Controller::Type::cc && k.number == 11 && k.value == 0)
                ++fromNothing;
        CHECK (fromNothing == 9);
        s.lane (ComposerLayer::lead).approach = 1;
        const auto warbled = composeLayers (s, spans, c);
        int bends = 0;
        for (const auto& n : warbled[(size_t) ComposerLayer::lead].notes)
            if (n.effect == LineNote::Effect::bend)
            {
                ++bends;
                CHECK (n.amount == Catch::Approx (0.5f));
            }
        CHECK (bends >= 4);
    }
}


TEST_CASE ("0.102.0: a pre-chorus's own types, every lane's options a different part", "[sections][types]")
{
    const ComposerContext c;
    const auto spans = cleanSpans();   // (A minor: Am F C G, a bar each, 8 bars)
    const std::vector<juce::String> names { "BUILD & STOP", "GUITARS OUT, BASS CLIMBS", "CYCLE IN QUARTERS",
                                            "CHUGS UNDER THE SHAPE", "STABS & GAPS", "RISING BASS" };
    // A pre-chorus lists them first, then the verse's types (a block typed as a verse keeps its type); a verse hasn't them.
    const auto pre = sectionTypesFor ("Pre-Chorus 2");
    REQUIRE (pre.size() == names.size() + 3 + 6 + 7 + 6 + 6 + 5 + 1 + 4 + 13 + 2 + 9 + 5 + sectionTypesFor ("Verse").size());   // (0.196.0: five more)   // (0.183.0: six more)   // (0.123.0: six more after them)
    for (size_t i = 0; i < names.size(); ++i)
        CHECK (pre[i].name == names[i]);
    CHECK (sectionTypeNamed ("Pre-Chorus", "STACCATO CHUG").has_value());
    CHECK_FALSE (sectionTypeNamed ("Verse", "BUILD & STOP").has_value());

    const auto key = [] (const LineIdea& idea)
    {
        juce::String k;
        for (const auto& n : idea.notes)
            k << n.pitch << "@" << juce::roundToInt (n.beat * 96.0) << "/" << juce::roundToInt (n.length * 96.0) << ";";
        return k;
    };
    for (const auto& name : names)
    {
        ComposerState s;
        applySectionType (s, "Pre-Chorus", name);
        CHECK (s.sectionType == name);
        CHECK (sectionBand (s) == SectionType::Band::preChorus);
        for (const auto l : composerLayers())
        {
            const auto options = sectionApproaches (s, l);
            CHECK (sectionTypeWritesLane (l, s, c) == (l != ComposerLayer::melody && l != ComposerLayer::solo && ! options.isEmpty()));
            if (options.isEmpty())
                continue;
            if (l == ComposerLayer::bass)
                CHECK (options[options.size() - 1] == "LOCKED WITH THE KICK");
            const auto choices = composerChoices (l, s, spans, c);
            REQUIRE (choices.size() == (size_t) options.size());
            std::set<juce::String> seen;
            for (const auto& idea : choices)
                seen.insert (key (idea));
            INFO (name << " " << composerLayerName (l));
            CHECK (seen.size() == choices.size());
        }
    }
}

TEST_CASE ("0.102.0: the pre-chorus types' shapes", "[sections][types]")
{
    const ComposerContext c;
    const auto spans = cleanSpans();   // (8 bars of 4/4: 32 beats)
    const auto typed = [] (const juce::String& name)
    {
        ComposerState s;
        applySectionType (s, "Pre-Chorus", name);
        return s;
    };
    // BUILD & STOP: the guitar, bass and keys silent on the last beat; the drums' roll carries on through it.
    {
        auto s = typed ("BUILD & STOP");
        auto all = composeLayers (s, spans, c);
        for (const auto l : { ComposerLayer::guitar, ComposerLayer::bass, ComposerLayer::chords, ComposerLayer::drums })
        {
            const auto& idea = all[(size_t) l];
            REQUIRE_FALSE (idea.notes.empty());
            for (const auto& n : idea.notes)
                CHECK (n.beat + n.length <= 31.0 + 1.0e-6);
        }
        // the keys hold the key's fifth (E) over every chord
        for (const auto& n : all[(size_t) ComposerLayer::chords].notes)
            CHECK (n.pitch % 12 == 4);
        s.lane (ComposerLayer::drums).approach = 1;
        all = composeLayers (s, spans, c);
        auto late = 0;
        for (const auto& n : all[(size_t) ComposerLayer::drums].notes)
            late += n.beat > 31.0 ? 1 : 0;
        CHECK (late >= 3);
        // ROOTS, DYADS, CHORDS: single notes in the first half, two at once after, then three; half a bar of silence.
        s.lane (ComposerLayer::guitar).approach = 1;
        all = composeLayers (s, spans, c);
        std::map<int, int> together;
        for (const auto& n : all[(size_t) ComposerLayer::guitar].notes)
        {
            ++together[juce::roundToInt (n.beat * 96.0)];
            CHECK (n.beat < 30.0);
        }
        CHECK (together[0] == 1);
        CHECK (together[juce::roundToInt (20.0 * 96.0)] == 2);
        CHECK (together[juce::roundToInt (28.0 * 96.0)] == 3);
    }
    // CYCLE IN QUARTERS: the lead cycles C, E, F (A minor's third, fifth, sixth) in quarters; the last two bars a stop:
    // one hit from the band at beat 24, the lead's one held note, nothing else.
    {
        auto s = typed ("CYCLE IN QUARTERS");
        s.lane (ComposerLayer::lead).on = true;
        const auto all = composeLayers (s, spans, c);
        const auto& lead = all[(size_t) ComposerLayer::lead];
        REQUIRE (lead.notes.size() >= 3);
        CHECK (lead.notes[0].pitch % 12 == 0);
        CHECK (lead.notes[1].pitch % 12 == 4);
        CHECK (lead.notes[2].pitch % 12 == 5);
        CHECK (lead.notes[1].beat == Catch::Approx (1.0));
        int heldInStop = 0;
        for (const auto& n : lead.notes)
            if (n.beat >= 24.0 - 1.0e-6)
            {
                ++heldInStop;
                CHECK (n.beat == Catch::Approx (24.0));
                CHECK (n.length > 7.0);
            }
        CHECK (heldInStop == 1);
        for (const auto l : { ComposerLayer::guitar, ComposerLayer::bass, ComposerLayer::drums })
        {
            bool hitAtStop = false;
            for (const auto& n : all[(size_t) l].notes)
            {
                if (n.beat >= 24.0 - 1.0e-6)
                    CHECK (n.beat == Catch::Approx (24.0));
                else
                    CHECK (n.beat + n.length <= 24.0 + 1.0e-6);
                hitAtStop = hitAtStop || std::abs (n.beat - 24.0) < 1.0e-6;
            }
            CHECK (hitAtStop);
        }
        // the guitar's still shape: A, C, E over every chord before the stop
        std::set<int> pcs;
        for (const auto& n : all[(size_t) ComposerLayer::guitar].notes)
            if (n.beat < 24.0 - 1.0e-6)
                pcs.insert (n.pitch % 12);
        CHECK (pcs == std::set<int> { 9, 0, 4, 2 });
    }
    // RISING BASS: the bass climbs A, B, C, D... a scale step a bar, in sixteenths, whatever the chords.
    {
        const auto s = typed ("RISING BASS");
        const auto all = composeLayers (s, spans, c);
        const auto& bass = all[(size_t) ComposerLayer::bass];
        REQUIRE (bass.notes.size() == 8 * 16);
        const std::array<int, 8> climb { 9, 11, 0, 2, 4, 5, 7, 9 };
        for (int bar = 0; bar < 8; ++bar)
            CHECK (bass.notes[(size_t) bar * 16].pitch % 12 == climb[(size_t) bar]);
    }
    // STABS & GAPS: the guitar's hits on sixteenths 0-3 and 14-15 of the first bar (6-11 too in the second); the
    // toms on every hit; the bass doubles them.
    {
        const auto s = typed ("STABS & GAPS");
        const auto all = composeLayers (s, spans, c);
        std::set<int> places;
        for (const auto& n : all[(size_t) ComposerLayer::guitar].notes)
            if (n.beat < 8.0 - 1.0e-6)
                places.insert (juce::roundToInt (n.beat * 4.0));
        CHECK (places == std::set<int> { 0, 1, 2, 3, 14, 15, 16, 17, 18, 19, 22, 23, 24, 25, 26, 27, 30, 31 });
        int toms = 0;
        for (const auto& n : all[(size_t) ComposerLayer::drums].notes)
            toms += n.pitch == 45 || n.pitch == 43 ? 1 : 0;
        CHECK (toms == 8 * 6 + 4 * 6);
        std::set<int> bassPlaces;
        for (const auto& n : all[(size_t) ComposerLayer::bass].notes)
            if (n.beat < 8.0 - 1.0e-6)
                bassPlaces.insert (juce::roundToInt (n.beat * 4.0));
        CHECK (bassPlaces == places);
    }
    // CHUGS UNDER THE SHAPE: the kick on every chug; the lead the verse's still cluster an octave up.
    {
        auto s = typed ("CHUGS UNDER THE SHAPE");
        const auto all = composeLayers (s, spans, c);
        std::set<int> chugs, kicks;
        for (const auto& n : all[(size_t) ComposerLayer::guitar].notes)
            chugs.insert (juce::roundToInt (n.beat * 4.0));
        for (const auto& n : all[(size_t) ComposerLayer::drums].notes)
            if (n.pitch == 36)
                kicks.insert (juce::roundToInt (n.beat * 4.0));
        CHECK (kicks == chugs);
        std::set<int> lead;
        for (const auto& n : all[(size_t) ComposerLayer::lead].notes)
            lead.insert (n.pitch);
        CHECK (lead == std::set<int> { 69, 72, 76, 77 });   // (C, E, F and the A under them, an octave up)
    }
}


TEST_CASE ("0.103.0: the SECTIONS row there by default; hidden stays hidden in its song", "[sections]")
{
    Studio studio (false);
    CHECK (studio.getSongSections().shown);
    // A song from before (no row saved) opens with it.
    auto xml = studio.getProject().toXml();
    if (auto* old = xml->getChildByName ("SongSections"))
        xml->removeChildElement (old, true);
    CHECK (Project::fromXml (*xml)->songSections.shown);
    // Hidden: saved so, opens hidden.
    studio.removeSongSectionTrack();
    CHECK_FALSE (Project::fromXml (*studio.getProject().toXml())->songSections.shown);
}

TEST_CASE ("0.103.0: a block's chords read and written; the chords either side kept", "[sections]")
{
    Studio studio (false);
    studio.appendSongSection ("Verse", 4);    // beats 0-16
    studio.appendSongSection ("Chorus", 4);   // beats 16-32
    const Chord am { 9, Chord::Type::minor }, f { 5, Chord::Type::major }, c { 0, Chord::Type::major }, g { 7, Chord::Type::major };
    // A chord over the verse's last bar running into the chorus, one after it.
    studio.setChordEvents ({ { 12.0, am, 8.0 }, { 24.0, g, 8.0 } });
    auto chorus = studio.getSectionChords (1);
    REQUIRE (chorus.size() == 2);
    CHECK (chorus[0].chord == am);
    CHECK (chorus[0].beats == Catch::Approx (4.0));
    CHECK (chorus[1].beats == Catch::Approx (8.0));
    // The chorus: F C F G, a bar each... and a fifth that doesn't fit, left out.
    REQUIRE (studio.setSectionChords (1, { { f, 4.0 }, { c, 4.0 }, { f, 4.0 }, { g, 4.0 }, { am, 4.0 } }));
    chorus = studio.getSectionChords (1);
    REQUIRE (chorus.size() == 4);
    CHECK (chorus[1].chord == c);
    CHECK (chorus[3].chord == g);
    // The verse keeps its Am, now ending at the chorus.
    const auto verse = studio.getSectionChords (0);
    REQUIRE (verse.size() == 1);
    CHECK (verse[0].chord == am);
    CHECK (verse[0].beats == Catch::Approx (4.0));
    CHECK (studio.getProject().chordTrack.shown);
    // One undo step back.
    studio.undo();
    CHECK (studio.getSectionChords (1).size() == 2);
}

TEST_CASE ("0.103.0: the block editor: name, length, the song's key, its chords added, changed, moved, removed", "[sections][ui]")
{
    Studio studio (false);
    studio.appendSongSection ("Verse", 4);
    studio.appendSongSection ("Chorus", 4);
    Key aMinor;
    for (const auto& k : Key::all())
        if (k.minor && k.pitchClass() == 9)
            aMinor = k;
    SectionEditor editor (studio, studio.getSongSections().blocks[1].id);
    editor.setSongKey (aMinor);
    CHECK (editor.getKey() == aMinor);
    CHECK (studio.chordTrackKeyAt (0.0) == aMinor);
    // + CHORD: the key's own first, then what the one before suggests; each a bar, end to end.
    for (int i = 0; i < 4; ++i)
        editor.addChord();
    auto chords = editor.getChords();
    REQUIRE (chords.size() == 4);
    CHECK (chords[0].chord == keyChords (aMinor).front());
    for (const auto& ch : chords)
    {
        CHECK (ch.beats == Catch::Approx (4.0));
        CHECK (ch.chord.isInKey (aMinor));
    }
    // Full: another takes nothing (every chord a bar long).
    editor.addChord();
    CHECK (editor.getChords().size() == 4);
    // Changed, made two bars (what no longer fits drops), moved, removed: the studio's chords follow.
    const Chord f { 5, Chord::Type::major }, g { 7, Chord::Type::major };
    editor.changeChord (1, f);
    editor.changeChord (2, g);
    editor.moveChord (2, 0);
    chords = studio.getSectionChords (1);
    REQUIRE (chords.size() == 4);
    CHECK (chords[0].chord == g);
    CHECK (chords[2].chord == f);
    editor.setChordBars (0, 2.0);
    chords = studio.getSectionChords (1);
    REQUIRE (chords.size() == 3);
    CHECK (chords[0].beats == Catch::Approx (8.0));
    editor.removeChord (0);
    CHECK (studio.getSectionChords (1).size() == 2);
    // The verse untouched.
    CHECK (studio.getSectionChords (0).empty());
    // Name and length.
    editor.setName ("Pre-Chorus");
    CHECK (studio.getSongSections().blocks[1].name == "Pre-Chorus");
    editor.setBars (8);
    CHECK (studio.getSongSections().blocks[1].bars == 8);
    CHECK (editor.getIndex() == 1);
    // The strip's cells: one per chord, left to right.
    editor.setSize (SectionEditor::width, SectionEditor::height);
    CHECK (editor.getChordBounds (0).getX() < editor.getChordBounds (1).getX());
    editor.clearChords();
    CHECK (studio.getSectionChords (1).empty());
}

TEST_CASE ("0.103.0: the block editor drawn", "[snapshot-sectioneditor]")
{
    const auto path = juce::SystemStats::getEnvironmentVariable ("PARAGON_SNAPSHOT", {});
    if (path.isEmpty())
        return;
    const auto finish = juce::SystemStats::getEnvironmentVariable ("PARAGON_SNAPSHOT_FINISH", {});
    Finish::set (finish == "black" ? Finish::Type::pearlBlack : finish == "neon" ? Finish::Type::pearlWhiteNeon : Finish::Type::pearlWhite, false);
    Studio studio (false);
    studio.appendSongSection ("Verse", 8);
    studio.appendSongSection ("Chorus", 8);
    studio.setSongSectionType (1, "DRIVING");
    Key aMinor;
    for (const auto& k : Key::all())
        if (k.minor && k.pitchClass() == 9)
            aMinor = k;
    studio.setChordTrackKey (0.0, aMinor);
    studio.setSectionChords (1, { { { 5, Chord::Type::major }, 8.0 }, { { 0, Chord::Type::major }, 8.0 },
                                  { { 7, Chord::Type::major }, 8.0 }, { { 9, Chord::Type::minor }, 8.0 } });
    studio.setSongSectionTransition (1, "WALK DOWN");   // (0.104.0)
    ParagonLookAndFeel lookAndFeel;
    juce::LookAndFeel::setDefaultLookAndFeel (&lookAndFeel);
    juce::Image image;
    {
        SectionEditor editor (studio, studio.getSongSections().blocks[1].id);
        editor.setSize (SectionEditor::width, SectionEditor::height);
        image = editor.createComponentSnapshot (editor.getLocalBounds(), true, 2.0f);
    }
    juce::LookAndFeel::setDefaultLookAndFeel (nullptr);
    juce::File file (path);
    file.deleteFile();
    juce::FileOutputStream out (file);
    juce::PNGImageFormat().writeImageToStream (image, out);
}

namespace
{
    // (0.104.0) Every lane composed over cleanSpans (A minor, 8 bars) with a transition.
    std::array<LineIdea, composerLayerCount> withTransition (const juce::String& name, ComposerContext c = {})
    {
        ComposerState s;
        s.transition = name;
        return composeLayers (s, cleanSpans(), c);
    }

    bool sameNotes (const LineIdea& a, const LineIdea& b)
    {
        if (a.notes.size() != b.notes.size())
            return false;
        for (size_t i = 0; i < a.notes.size(); ++i)
            if (a.notes[i].beat != b.notes[i].beat || a.notes[i].pitch != b.notes[i].pitch || a.notes[i].length != b.notes[i].length)
                return false;
        return true;
    }

    // Nothing in the lane starts at or after `from` but at `allowedAt` (-1: none), and nothing rings past `ringTo`.
    void checkQuietFrom (const LineIdea& idea, double from, double allowedAt, double ringTo)
    {
        for (const auto& n : idea.notes)
        {
            if (n.keyswitch)
                continue;
            if (n.beat >= from - 1.0e-6)
                CHECK (std::abs (n.beat - allowedAt) < 1.0e-6);
            CHECK (n.beat + n.length <= ringTo + 1.0e-6);
        }
    }

    const std::array<ComposerLayer, 4> bandLanes { ComposerLayer::chords, ComposerLayer::bass, ComposerLayer::guitar, ComposerLayer::drums };

    // (0.199.0) Round seven's types' own options shared under every type as they are (the same notes, their own names).
    const juce::StringArray& sharedAsTheyAre199()
    {
        static const juce::StringArray names { "KICK BURST, CRASH QUARTERS, CHINA ON FOUR", "KICK, SNARE AND OPEN HAT TOGETHER ON TWO AND FOUR",
                                               "KICK AND OPEN HATS ON EVERY EIGHTH, NO SNARE", "SNARE PICKUP INTO TWO AND FOUR, PEDAL KICK",
                                               "KICK AND TOM, SNARE AND CLAP ON THREE", "PLUCKED OSTINATO IN OCTAVES" };
        return names;
    }
}

TEST_CASE ("0.104.0: transitions: the last bar written for each, the melody untouched", "[sections][transitions]")
{
    const auto& list = sectionTransitions();
    REQUIRE (list.size() == 14 + 21 + 27 + 6 + 15 + 10 + 15 + 7 + 16 + 38 + 12 + 24 + 14);   // (0.199.0: ten more; 0.186.0: fifteen more; 0.172.0: six more)   // (0.144.0: 21 more; 0.154.0: 27 more)
    CHECK (list.front().name == noTransition);
    CHECK_FALSE (sectionTransitionNamed ("NONE").has_value());
    CHECK_FALSE (sectionTransitionNamed ("").has_value());
    CHECK (sectionTransitionNamed ("stop")->name == "STOP");
    CHECK (sectionTransitionNamed ("SHORT BAR: 2 BEATS")->shortBeats == 2);
    {   // The composer's settings keep it.
        ComposerState s;
        s.transition = "WALK DOWN";
        CHECK (ComposerState::fromString (s.toString()).transition == "WALK DOWN");
        CHECK (ComposerState::fromString (s.toString()) == s);
    }
    const auto none = withTransition ({});
    for (const auto l : bandLanes)
        REQUIRE_FALSE (none[(size_t) l].notes.empty());
    // Every transition changes the band's last bar and never the melody.
    for (size_t t = 1; t < list.size(); ++t)
    {
        INFO (list[t].name);
        const auto all = withTransition (list[t].name);
        CHECK (sameNotes (all[(size_t) ComposerLayer::melody], none[(size_t) ComposerLayer::melody]));
        auto changed = false;
        for (const auto l : bandLanes)
            changed = changed || ! sameNotes (all[(size_t) l], none[(size_t) l]);
        CHECK (changed);
        for (const auto l : bandLanes)   // (nothing written before the last two bars)
            for (const auto& n : all[(size_t) l].notes)
                if (n.beat < 24.0 - 1.0e-6)
                    CHECK (std::find_if (none[(size_t) l].notes.begin(), none[(size_t) l].notes.end(),
                                         [&n] (const LineNote& o) { return o.beat == n.beat && o.pitch == n.pitch; })
                           != none[(size_t) l].notes.end());
    }
    // STOP: one hit together on the last bar's first beat, held a beat, then nothing.
    {
        const auto all = withTransition ("STOP");
        for (const auto l : bandLanes)
            checkQuietFrom (all[(size_t) l], 28.0, 28.0, 32.0);
        for (const auto& n : all[(size_t) ComposerLayer::bass].notes)
            if (n.beat >= 28.0 - 1.0e-6)
                CHECK (n.pitch % 12 == 7);   // (G, the last chord's root)
    }
    // BREATH: the last beat empty.
    for (const auto l : bandLanes)
        checkQuietFrom (withTransition ("BREATH")[(size_t) l], 31.0, -1.0, 31.0);
    // SILENT BAR / BASS ALONE: the last bar empty (but the bass, as it was).
    {
        const auto silent = withTransition ("SILENT BAR"), alone = withTransition ("BASS ALONE");
        for (const auto l : bandLanes)
        {
            checkQuietFrom (silent[(size_t) l], 28.0, -1.0, 28.0);
            if (l == ComposerLayer::bass)
                CHECK (sameNotes (alone[(size_t) l], none[(size_t) l]));
            else
                checkQuietFrom (alone[(size_t) l], 28.0, -1.0, 28.0);
        }
    }
    // SNARE ROLL: sixteenth snares from the and of three, louder each time; only the drums changed.
    {
        const auto all = withTransition ("SNARE ROLL");
        std::vector<const LineNote*> snares;
        for (const auto& n : all[(size_t) ComposerLayer::drums].notes)
            if (n.beat >= 30.5 - 1.0e-6)
            {
                CHECK ((n.pitch == 38 || n.pitch == 36));
                if (n.pitch == 38)
                    snares.push_back (&n);
            }
        REQUIRE (snares.size() == 6);
        for (size_t i = 0; i < snares.size(); ++i)
        {
            CHECK (snares[i]->beat == Catch::Approx (30.5 + 0.25 * (double) i));
            if (i > 0)
                CHECK (snares[i]->velocity > snares[i - 1]->velocity);
        }
        for (const auto l : { ComposerLayer::chords, ComposerLayer::bass, ComposerLayer::guitar })
            CHECK (sameNotes (all[(size_t) l], none[(size_t) l]));
    }
    // DRUMS BUILD: the drums alone in the last bar, eighths then sixteenths.
    {
        const auto all = withTransition ("DRUMS BUILD");
        for (const auto l : { ComposerLayer::chords, ComposerLayer::bass, ComposerLayer::guitar })
            checkQuietFrom (all[(size_t) l], 28.0, -1.0, 28.0);
        auto snares = 0;
        for (const auto& n : all[(size_t) ComposerLayer::drums].notes)
            if (n.beat >= 28.0 - 1.0e-6 && n.pitch == 38)
                ++snares;
        CHECK (snares == 4 + 8);
    }
    // WALK DOWN / UP: four eighths a half step apart into the next chord (C here), bass and guitar together.
    {
        ComposerContext c;
        c.nextChord = Chord { 0 };
        for (const auto up : { false, true })
        {
            const auto all = withTransition (up ? "WALK UP" : "WALK DOWN", c);
            std::vector<int> bass, guitar;
            for (const auto& n : all[(size_t) ComposerLayer::bass].notes)
                if (n.beat >= 30.0 - 1.0e-6)
                    bass.push_back (n.pitch);
            for (const auto& n : all[(size_t) ComposerLayer::guitar].notes)
                if (n.beat >= 30.0 - 1.0e-6 && ! n.keyswitch)
                    guitar.push_back (n.pitch);
            REQUIRE (bass.size() == 4);
            REQUIRE (guitar.size() == 8);
            for (int k = 0; k < 4; ++k)
            {
                CHECK (((bass[(size_t) k] % 12) + 12) % 12 == (up ? 8 + k : 4 - k));
                CHECK (guitar[(size_t) k * 2 + 1] - guitar[(size_t) k * 2] == 7);
                if (k > 0)
                    CHECK (bass[(size_t) k] - bass[(size_t) k - 1] == (up ? 1 : -1));
            }
        }
    }
    // PINCH SLIDE: the guitar's last two beats one pinch harmonic dived down.
    {
        const auto all = withTransition ("PINCH SLIDE");
        const auto& last = all[(size_t) ComposerLayer::guitar].notes.back();
        CHECK (last.beat == Catch::Approx (30.0));
        CHECK (last.effect == LineNote::Effect::dive);
        CHECK (GuitarVelocity::midiOf (last.velocity) == 127);
    }
    // MUTED LINK: the last two bars palm-muted eighths on the guitar, the keys out.
    {
        const auto all = withTransition ("MUTED LINK");
        auto count = 0;
        for (const auto& n : all[(size_t) ComposerLayer::guitar].notes)
            if (n.beat >= 24.0 - 1.0e-6 && ! n.keyswitch)
            {
                CHECK (GuitarVelocity::midiOf (n.velocity) < 60);
                ++count;
            }
        CHECK (count == 16);
        checkQuietFrom (all[(size_t) ComposerLayer::chords], 24.0, -1.0, 24.0);
    }
    // SHORT BAR: a last bar of two beats (the studio's signature), the band hitting each beat.
    {
        ComposerContext c;
        c.lastBarBeats = 2.0;
        auto spans = cleanSpans();
        spans.back().end = 30.0;
        ComposerState s;
        s.transition = "SHORT BAR: 2 BEATS";
        const auto all = composeLayers (s, spans, c);
        std::set<double> starts;
        for (const auto& n : all[(size_t) ComposerLayer::guitar].notes)
            if (n.beat >= 28.0 - 1.0e-6)
                starts.insert (n.beat);
        CHECK (starts == std::set<double> { 28.0, 29.0 });
        auto crash = 0;
        for (const auto& n : all[(size_t) ComposerLayer::drums].notes)
            if (n.beat >= 28.0 - 1.0e-6 && n.pitch == 49)
                ++crash;
        CHECK (crash == 1);
    }
}

TEST_CASE ("0.104.0: a block's transition: saved, shared by linked copies; a SHORT BAR moves what follows; one undo step", "[sections][transitions]")
{
    Song song;
    auto& studio = song.studio;
    CHECK_FALSE (studio.setSongSectionTransition (1, "NO SUCH THING"));
    REQUIRE (studio.setSongSectionTransition (1, "STOP"));
    CHECK (studio.getSongSections().blocks[1].transition == "STOP");
    CHECK (studio.getProject().signatureChanges.empty());
    {
        const auto again = Project::fromXml (*studio.getProject().toXml());
        REQUIRE (again.has_value());
        CHECK (again->songSections.blocks[1].transition == "STOP");
    }
    // The verse's last bar two beats: the chorus (and its part, its chord, its marker) two beats earlier.
    REQUIRE (studio.setSongSectionTransition (1, "SHORT BAR: 2 BEATS"));
    const auto& changes = studio.getProject().signatureChanges;
    REQUIRE (changes.size() == 2);
    CHECK (changes[0].bar == 11);
    CHECK (changes[0].numerator == 2);
    CHECK (changes[0].denominator == 4);
    CHECK (changes[1].bar == 12);
    CHECK (changes[1].numerator == 4);
    const auto chorus = *studio.getSongSectionPlace (2);
    CHECK_THAT (chorus.start, WithinAbs (46.0, 1.0e-9));
    CHECK (song.pitchAt (46.0) == 64);
    CHECK (song.chordRootAt (46.0) == 7);
    CHECK (song.pitchAt (16.0) == 62);   // (the verse where it was)
    CHECK_THAT (studio.getSongSectionPlace (1)->end - studio.getSongSectionPlace (1)->start, WithinAbs (30.0, 1.0e-9));
    {   // The composer gets the short last bar and the next chord for the verse.
        const auto c = studio.getComposerContext (16.0);
        CHECK_THAT (c.lastBarBeats, WithinAbs (2.0, 1.0e-9));
        REQUIRE (c.nextChord.has_value());
        CHECK (c.nextChord->root == 7);
    }
    // Undo: the stop back, the chorus at 48.
    studio.undo();
    CHECK (studio.getSongSections().blocks[1].transition == "STOP");
    CHECK (studio.getProject().signatureChanges.empty());
    CHECK (song.pitchAt (48.0) == 64);
    // Back to a short bar, then none: the bar whole again.
    REQUIRE (studio.setSongSectionTransition (1, "SHORT BAR: 3 BEATS"));
    CHECK_THAT (studio.getSongSectionPlace (2)->start, WithinAbs (47.0, 1.0e-9));
    REQUIRE (studio.setSongSectionTransition (1, noTransition));
    CHECK (studio.getSongSections().blocks[1].transition.isEmpty());
    CHECK (studio.getProject().signatureChanges.empty());
    CHECK (song.pitchAt (48.0) == 64);
    // A linked copy shares it.
    REQUIRE (studio.duplicateSongSection (2));
    REQUIRE (studio.setSongSectionTransition (3, "SNARE ROLL"));
    CHECK (studio.getSongSections().blocks[2].transition == "SNARE ROLL");
}

TEST_CASE ("0.104.0: a built block's transition writes its last bar again", "[sections][transitions][rewrite]")
{
    Song song;
    auto& studio = song.studio;
    {   // (the chorus's chord through the whole block: the song's last chord otherwise lasts a bar)
        auto events = studio.getProject().chordTrack.events;
        events.back().length = studio.getSongSectionPlace (2)->end - events.back().beat;
        studio.setChordEvents (events);
    }
    const auto bass = buildChorusBass (studio);
    const auto place = *studio.getSongSectionPlace (2);
    const auto lastBar = place.end - 4.0;
    const auto startsInLastBar = [&]
    {
        std::vector<double> out;
        for (const auto& p : studio.getProject().findTrack (bass)->parts)
            for (const auto& n : p.notes)
                if (p.start + n.start >= lastBar - 1.0e-9 && p.start + n.start < place.end - 1.0e-9)
                    out.push_back (p.start + n.start - lastBar);
        return out;
    };
    const auto before = startsInLastBar();
    REQUIRE (before.size() > 1);
    REQUIRE (studio.setSongSectionTransition (2, "STOP"));
    const auto stopped = startsInLastBar();
    REQUIRE (stopped.size() == 1);
    CHECK (stopped.front() == Catch::Approx (0.0));
    studio.undo();
    CHECK (startsInLastBar() == before);
    // A short bar: still the composer's lane (built again in the shorter bar, not left as "edited by hand").
    REQUIRE (studio.setSongSectionTransition (2, "SHORT BAR: 1 BEAT"));
    const auto shortPlace = *studio.getSongSectionPlace (2);
    CHECK_THAT (shortPlace.end - shortPlace.start, WithinAbs (29.0, 1.0e-9));
    auto inShortBar = 0;
    for (const auto& p : studio.getProject().findTrack (bass)->parts)
        for (const auto& n : p.notes)
            if (p.start + n.start >= shortPlace.end - 1.0 - 1.0e-9 && p.start + n.start < shortPlace.end)
            {
                CHECK (p.start + n.start == Catch::Approx (shortPlace.end - 1.0));
                ++inShortBar;
            }
    CHECK (inShortBar == 1);
}

TEST_CASE ("0.105.0: a bridge's own types, every lane's options a different part", "[sections][types][bridge]")
{
    const ComposerContext c;
    const auto spans = cleanSpans();   // (A minor: Am F C G, a bar each, 8 bars)
    const std::vector<juce::String> names { "HALF-TIME MELODIC", "HEAVY BUILD", "LATE-CHANGE CLIMB", "CLEAN BRIDGE",
                                            "SLIDING CHORDS", "GUITARS OUT, THEN BACK", "SLIDE OVER A HELD ROOT" };
    const auto bridge = sectionTypesFor ("Bridge");
    REQUIRE (bridge.size() == names.size() + 1 + 9 + 11 + 14 + 1 + 6 + 8 + 9 + 12 + 3 + 6 + 22 + 3 + 25 + 12);   // (0.197.0: nine more)   // (0.184.0: eight more)   // (0.171.0: six more)   // (0.161.0: RISING BASS before the old three)   // (0.142.0: eleven more)   // (0.122.0: nine more after them)
    for (size_t i = 0; i < names.size(); ++i)
        CHECK (bridge[i].name == names[i]);
    CHECK (bridge[names.size() + 1 + 20 + 14 + 1 + 6 + 8 + 9 + 12 + 6 + 22 + 3 + 25 + 12].name == "CREEP");   // (the old three kept after them; 0.171.0: six more before it)
    CHECK (sectionTypeNamed ("Middle 8", "CLEAN BRIDGE").has_value());
    CHECK_FALSE (sectionTypeNamed ("Verse", "HEAVY BUILD").has_value());
    CHECK (sectionTypeCalled ("SLIDING CHORDS")->band == SectionType::Band::bridge);

    const auto key = [] (const LineIdea& idea)
    {
        juce::String k;
        for (const auto& n : idea.notes)
            k << n.pitch << "@" << juce::roundToInt (n.beat * 96.0) << "/" << juce::roundToInt (n.length * 96.0) << ";";
        return k;
    };
    for (const auto& name : names)
    {
        ComposerState s;
        applySectionType (s, "Bridge", name);
        CHECK (sectionBand (s) == SectionType::Band::bridge);
        for (const auto l : composerLayers())
        {
            const auto options = sectionApproaches (s, l);
            CHECK (sectionTypeWritesLane (l, s, c) == (l != ComposerLayer::melody && l != ComposerLayer::solo && ! options.isEmpty()));
            if (options.isEmpty())
                continue;
            if (l == ComposerLayer::bass)
                CHECK (options[options.size() - 1] == "LOCKED WITH THE KICK");
            const auto choices = composerChoices (l, s, spans, c);
            REQUIRE (choices.size() == (size_t) options.size());
            std::set<juce::String> seen;
            for (const auto& idea : choices)
                seen.insert (key (idea));
            INFO (name << " " << composerLayerName (l));
            CHECK (seen.size() == choices.size());
        }
        // The composed band stays inside the section.
        const auto all = composeLayers (s, spans, c);
        for (const auto& idea : all)
            for (const auto& n : idea.notes)
                CHECK (n.beat + n.length <= 32.0 + 1.0e-6);
    }
}

TEST_CASE ("0.105.0: the bridge types' shapes", "[sections][types][bridge]")
{
    const ComposerContext c;
    const auto spans = cleanSpans();   // (Am F C G a bar each, 8 bars: 32 beats)
    const auto typed = [] (const juce::String& name, int guitar = -1, int drums = -1)
    {
        ComposerState s;
        applySectionType (s, "Bridge", name);
        s.lane (ComposerLayer::guitar).approach = guitar;
        s.lane (ComposerLayer::drums).approach = drums;
        return s;
    };
    const auto pc = [] (int p) { return ((p % 12) + 12) % 12; };
    // LATE-CHANGE CLIMB: the chord changes a sixteenth late (Am to F at beat 4: A still on 4, F from 4.25).
    {
        const auto all = composeLayers (typed ("LATE-CHANGE CLIMB", 0), spans, c);
        const auto& g = all[(size_t) ComposerLayer::guitar];
        std::map<int, int> lowest;   // (sixteenth -> lowest pitch)
        for (const auto& n : g.notes)
        {
            const auto k = juce::roundToInt (n.beat * 4.0);
            lowest[k] = lowest.count (k) > 0 ? juce::jmin (lowest[k], n.pitch) : n.pitch;
        }
        CHECK (lowest.size() == 128);
        CHECK (pc (lowest[15]) == 9);
        CHECK (pc (lowest[16]) == 9);
        CHECK (pc (lowest[17]) == 5);
        auto kicks = 0;
        for (const auto& n : all[(size_t) ComposerLayer::drums].notes)
            kicks += n.pitch == 36 ? 1 : 0;
        CHECK (kicks == 128);
    }
    // GUITARS OUT, THEN BACK: no guitar before halfway, then eighths; the last bar an octave up; the drums crash there.
    {
        const auto all = composeLayers (typed ("GUITARS OUT, THEN BACK", 0), spans, c);
        const auto& g = all[(size_t) ComposerLayer::guitar];
        REQUIRE_FALSE (g.notes.empty());
        for (const auto& n : g.notes)
            CHECK (n.beat >= 16.0 - 1.0e-6);
        int lowBefore = 128, lowLast = 128;
        for (const auto& n : g.notes)
        {
            if (n.beat >= 28.0 - 1.0e-6)
                lowLast = juce::jmin (lowLast, n.pitch);
            else if (n.beat >= 24.0 - 1.0e-6)
                lowBefore = juce::jmin (lowBefore, n.pitch);
        }
        CHECK (lowLast > lowBefore);
        auto crashAtBack = false;
        for (const auto& n : all[(size_t) ComposerLayer::drums].notes)
            crashAtBack = crashAtBack || (n.pitch == 49 && std::abs (n.beat - 16.0) < 1.0e-6);
        CHECK (crashAtBack);
        const auto quarter = composeLayers (typed ("GUITARS OUT, THEN BACK", 1), spans, c);
        for (const auto& n : quarter[(size_t) ComposerLayer::guitar].notes)
            CHECK (n.beat >= 24.0 - 1.0e-6);
    }
    // CLEAN BRIDGE's pair: the tonic below, the top a scale step lower every two bars, struck in 3+3+2.
    {
        const auto all = composeLayers (typed ("CLEAN BRIDGE", 0), spans, c);
        std::map<int, int> top;   // bar -> highest
        std::set<int> places;
        for (const auto& n : all[(size_t) ComposerLayer::guitar].notes)
        {
            const auto bar = (int) std::floor (n.beat / 4.0 + 1.0e-6);
            top[bar] = juce::jmax (top.count (bar) > 0 ? top[bar] : 0, n.pitch);
            places.insert (juce::roundToInt (std::fmod (n.beat, 4.0) * 2.0));
        }
        CHECK (places == std::set<int> { 0, 3, 6 });
        CHECK (top[0] == top[1]);
        CHECK (top[2] < top[1]);
        CHECK (top[4] < top[2]);
        // The bass and the snare march come in halfway.
        for (const auto& n : all[(size_t) ComposerLayer::bass].notes)
            CHECK (n.beat >= 16.0 - 1.0e-6);
        for (const auto& n : all[(size_t) ComposerLayer::drums].notes)
            CHECK (n.beat >= 16.0 - 1.0e-6);
    }
    // HEAVY BUILD's falling eighths: octave, 5th, b3, b3, 2, 2 over the bar's root, then a harmonic.
    {
        const auto all = composeLayers (typed ("HEAVY BUILD", 3), spans, c);
        std::vector<const LineNote*> bar0;
        for (const auto& n : all[(size_t) ComposerLayer::guitar].notes)
            if (n.beat < 4.0 - 1.0e-6)
                bar0.push_back (&n);
        REQUIRE (bar0.size() == 7);
        const int steps[] { 12, 7, 3, 3, 2, 2 };
        const auto root = bar0[0]->pitch - 12;
        for (int i = 0; i < 6; ++i)
            CHECK (bar0[(size_t) i]->pitch - root == steps[i]);
        CHECK (bar0[6]->technique == LineNote::Technique::harmonic);
        // The lead bends whole steps on 2 and 4.
        const auto& lead = all[(size_t) ComposerLayer::lead].notes;
        REQUIRE (lead.size() == 16);
        for (const auto& n : lead)
        {
            CHECK (n.effect == LineNote::Effect::bend);
            CHECK ((std::abs (std::fmod (n.beat, 4.0) - 1.0) < 1.0e-6 || std::abs (std::fmod (n.beat, 4.0) - 3.0) < 1.0e-6));
        }
    }
    // HALF-TIME MELODIC's drums: the last two bars a triplet fill.
    {
        const auto all = composeLayers (typed ("HALF-TIME MELODIC", 0, 0), spans, c);
        auto triplets = 0;
        for (const auto& n : all[(size_t) ComposerLayer::drums].notes)
            if (n.beat >= 24.0 - 1.0e-6 && n.pitch != 36)
            {
                CHECK (std::abs (n.beat * 3.0 - std::round (n.beat * 3.0)) < 1.0e-6);
                ++triplets;
            }
        CHECK (triplets == 24);
    }
    // SLIDING CHORDS: the fourth bar's chord slides down a half step halfway.
    {
        const auto all = composeLayers (typed ("SLIDING CHORDS", 0), spans, c);
        int first = 128, second = 128;
        for (const auto& n : all[(size_t) ComposerLayer::guitar].notes)
            if (n.beat >= 12.0 - 1.0e-6 && n.beat < 16.0 - 1.0e-6)
            {
                if (n.beat < 14.0)
                    first = juce::jmin (first, n.pitch);
                else
                    second = juce::jmin (second, n.pitch);
            }
        CHECK (second == first - 1);
    }
}

TEST_CASE ("0.109.0: a breakdown's own types, every lane's options a different part", "[sections][types][breakdown]")
{
    const ComposerContext c;
    const auto spans = cleanSpans();   // (A minor: Am F C G, a bar each, 8 bars)
    const std::vector<juce::String> names { "CHROMATIC CRAWL", "HIT & HOLD, THEN CARPET", "CHUG & SQUEAL", "DOTTED TRITONE PUSH", "TRIPLET CLUSTER",
                                            "GAPPED SIXTEENTHS", "THREES & TWOS", "CALL & CHUG", "HALF-TIME OPEN CHORDS", "OFF-BEAT GALLOPS" };
    const auto breakdown = sectionTypesFor ("Breakdown");
    REQUIRE (breakdown.size() == names.size() + 6 + 4 + 5 + 4 + 3 + 5 + 2 + 2 + 3 + 12 + 2 + 12 + 4);   // (0.197.0: five more)   // (0.184.0: three more)   // (0.142.0: five more)   // (0.122.0: four more after them)
    for (size_t i = 0; i < names.size(); ++i)
        CHECK (breakdown[i].name == names[i]);
    CHECK (breakdown[names.size() + 6 + 9 + 4 + 3 + 5 + 2 + 3 + 12 + 2 + 12 + 4].name == "HEAVY CHUG");   // (the old two kept after them)
    CHECK (breakdown[names.size() + 6 + 10 + 4 + 3 + 5 + 2 + 3 + 12 + 2 + 12 + 4].name == "STACCATO CHUG");
    CHECK_FALSE (sectionTypeNamed ("Verse", "CALL & CHUG").has_value());
    for (const auto& name : names)
        CHECK (sectionTypeCalled (name)->band == SectionType::Band::breakdown);

    const auto key = [] (const LineIdea& idea)
    {
        juce::String k;
        for (const auto& n : idea.notes)
            k << n.pitch << "@" << juce::roundToInt (n.beat * 96.0) << "/" << juce::roundToInt (n.length * 96.0) << ";";
        return k;
    };
    for (const auto& name : names)
    {
        ComposerState s;
        applySectionType (s, "Breakdown", name);
        REQUIRE (sectionBand (s) == SectionType::Band::breakdown);
        for (const auto l : composerLayers())
        {
            const auto options = sectionApproaches (s, l);
            CHECK (sectionTypeWritesLane (l, s, c) == (l != ComposerLayer::melody && l != ComposerLayer::solo && ! options.isEmpty()));
            if (options.isEmpty())
                continue;
            if (l == ComposerLayer::bass)
                CHECK (options[options.size() - 1] == "LOCKED WITH THE KICK");
            const auto choices = composerChoices (l, s, spans, c);
            REQUIRE (choices.size() == (size_t) options.size());
            std::set<juce::String> seen;
            for (const auto& idea : choices)
            {
                INFO (name << " " << composerLayerName (l) << " " << idea.style);
                CHECK (idea.notes.size() + (idea.style.containsIgnoreCase ("out") ? 1 : 0) > 0);
                seen.insert (key (idea));
            }
            INFO (name << " " << composerLayerName (l));
            CHECK (seen.size() == choices.size());
        }
        const auto all = composeLayers (s, spans, c);
        for (const auto& idea : all)
            for (const auto& n : idea.notes)
                CHECK (n.beat + n.length <= 32.0 + 1.0e-6);
    }
}

TEST_CASE ("0.109.0: the breakdown types' shapes", "[sections][types][breakdown]")
{
    const ComposerContext c;
    const auto spans = cleanSpans();   // (Am F C G a bar each, 8 bars: 32 beats; the low string A0 = 33)
    const auto typed = [] (const juce::String& name, int guitar = -1, int drums = -1)
    {
        ComposerState s;
        applySectionType (s, "Breakdown", name);
        s.lane (ComposerLayer::guitar).approach = guitar;
        s.lane (ComposerLayer::drums).approach = drums;
        return s;
    };
    const auto onsets = [] (const LineIdea& idea, double from, double to)
    {
        std::set<int> out;   // (in 48ths of a beat)
        for (const auto& n : idea.notes)
            if (n.beat >= from - 1.0e-6 && n.beat < to - 1.0e-6)
                out.insert (juce::roundToInt ((n.beat - from) * 48.0));
        return out;
    };
    const auto lowestAt = [] (const LineIdea& idea, double at)
    {
        auto low = 999;
        for (const auto& n : idea.notes)
            if (std::abs (n.beat - at) < 1.0e-6)
                low = juce::jmin (low, n.pitch);
        return low;
    };
    // CHROMATIC CRAWL: quarters a minor third and a whole step up, harmonics on 3, the root on 4; the snare once in two bars.
    {
        const auto all = composeLayers (typed ("CHROMATIC CRAWL", 0, 0), spans, c);
        const auto& g = all[(size_t) ComposerLayer::guitar];
        CHECK (lowestAt (g, 0.0) == 33 + 3);
        CHECK (lowestAt (g, 1.0) == 33 + 2);
        CHECK (lowestAt (g, 3.0) == 33);
        auto harmonics = 0;
        for (const auto& n : g.notes)
            harmonics += n.technique == LineNote::Technique::harmonic && n.beat >= 2.0 - 1.0e-6 && n.beat < 3.0 - 1.0e-6 ? 1 : 0;
        CHECK (harmonics > 0);
        auto snares = 0;
        for (const auto& n : all[(size_t) ComposerLayer::drums].notes)
            snares += n.pitch == GmDrum::snare ? 1 : 0;
        CHECK (snares == 4);
        // The bass doubles the low notes, not the harmonics: nothing on beat 3 of the first bar.
        for (const auto& n : all[(size_t) ComposerLayer::bass].notes)
            CHECK_FALSE (std::abs (n.beat - 2.0) < 1.0e-6);
    }
    // HIT & HOLD, THEN CARPET: the second half's drums a sixteenth carpet, the first half's not.
    {
        const auto all = composeLayers (typed ("HIT & HOLD, THEN CARPET", 0, 0), spans, c);
        std::set<int> kicks;
        for (const auto& n : all[(size_t) ComposerLayer::drums].notes)
            if (n.pitch == GmDrum::kick)
                kicks.insert (juce::roundToInt (n.beat * 4.0));
        auto firstHalf = 0, secondHalf = 0;
        for (const auto k : kicks)
            (k < 64 ? firstHalf : secondHalf)++;
        CHECK (secondHalf == 64);
        CHECK (firstHalf < 32);
        // The first half's bar: a stab, then the held chord on the and of 1.
        CHECK (onsets (all[(size_t) ComposerLayer::guitar], 0.0, 4.0) == std::set<int> { 0, 24, 96, 120, 144, 168 });
    }
    // CHUG & SQUEAL: chugs, the squeal a minor ninth over the root on beat 2 and the and of 3.
    {
        const auto g = composeLayers (typed ("CHUG & SQUEAL", 0), spans, c)[(size_t) ComposerLayer::guitar];
        auto high = 0;
        for (const auto& n : g.notes)
            if (std::abs (n.beat - 1.0) < 1.0e-6)
                high = juce::jmax (high, n.pitch);
        CHECK (high == 33 + 25);
        CHECK (lowestAt (g, 1.0) == 33 + 13);
    }
    // DOTTED TRITONE PUSH (the push only): 1, the and of 2, 4: a whole step, a minor third, the tritone.
    {
        const auto g = composeLayers (typed ("DOTTED TRITONE PUSH", 1), spans, c)[(size_t) ComposerLayer::guitar];
        CHECK (onsets (g, 0.0, 4.0) == std::set<int> { 0, 72, 144 });
        CHECK (lowestAt (g, 0.0) == 35);
        CHECK (lowestAt (g, 1.5) == 36);
        CHECK (lowestAt (g, 3.0) == 39);
    }
    // TRIPLET CLUSTER: triplets, the last four bars in quarter-note triplets.
    {
        const auto g = composeLayers (typed ("TRIPLET CLUSTER", 0), spans, c)[(size_t) ComposerLayer::guitar];
        for (const auto& n : g.notes)
        {
            const auto grid = n.beat >= 16.0 - 1.0e-6 ? 2.0 / 3.0 : 1.0 / 3.0;
            CHECK (std::abs (n.beat / grid - std::round (n.beat / grid)) < 1.0e-6);
        }
        CHECK (onsets (g, 16.0, 20.0).size() == 6);
        CHECK (lowestAt (g, 0.0) == 34);   // (a half step over the root)
    }
    // GAPPED SIXTEENTHS: the first bar's gaps after three, three, four.
    {
        const auto g = composeLayers (typed ("GAPPED SIXTEENTHS", 0), spans, c)[(size_t) ComposerLayer::guitar];
        std::set<int> steps;
        for (const auto k : onsets (g, 0.0, 4.0))
            steps.insert (k / 12);
        CHECK (steps == std::set<int> { 0, 1, 2, 4, 5, 6, 8, 9, 10, 11, 13, 14, 15 });
    }
    // OFF-BEAT GALLOPS: nothing on the first beat; gallops from beat 2; the kick on every gallop note.
    {
        const auto all = composeLayers (typed ("OFF-BEAT GALLOPS", 0, 0), spans, c);
        const auto& g = all[(size_t) ComposerLayer::guitar];
        for (const auto& n : g.notes)
            CHECK_FALSE ((n.beat < 1.0 - 1.0e-6));
        CHECK (onsets (g, 0.0, 4.0) == std::set<int> { 48, 60, 72, 96, 108, 120, 144, 156, 168 });
        std::set<int> kicks;
        for (const auto& n : all[(size_t) ComposerLayer::drums].notes)
            if (n.pitch == GmDrum::kick && n.beat < 4.0 - 1.0e-6)
                kicks.insert (juce::roundToInt (n.beat * 48.0));
        CHECK (kicks == onsets (g, 0.0, 4.0));
        // The squeal: a pinch harmonic in the fourth bar.
        auto pinch = false;
        for (const auto& n : g.notes)
            pinch = pinch || (n.beat >= 12.0 && n.beat < 16.0 && n.velocity >= GuitarVelocity::of (GuitarVelocity::pinch) - 1.0e-6);
        CHECK (pinch);
    }
    // HALF-TIME OPEN CHORDS with the build: the last bars whole notes, then quarters, then eighths; the lead on top.
    {
        auto s = typed ("HALF-TIME OPEN CHORDS", 1, 1);
        s.lane (ComposerLayer::lead).on = true;
        s.lane (ComposerLayer::lead).approach = 0;
        const auto all = composeLayers (s, spans, c);
        const auto& g = all[(size_t) ComposerLayer::guitar];
        CHECK (onsets (g, 16.0, 20.0).size() == 1);
        CHECK (onsets (g, 20.0, 24.0).size() == 4);
        CHECK (onsets (g, 24.0, 28.0).size() == 8);
        const auto& lead = all[(size_t) ComposerLayer::lead];
        REQUIRE (lead.notes.size() == 16);
        for (const auto& n : lead.notes)
            CHECK (n.pitch >= 64);
    }
}

TEST_CASE ("0.110.0: interlude and post-chorus types, every lane's options a different part", "[sections][types][interlude]")
{
    const ComposerContext c;
    const auto spans = cleanSpans();   // (A minor: Am F C G, a bar each, 8 bars)
    const std::vector<juce::String> names { "HOOK RIFF", "CHORUS CARRIES ON", "PEDAL IN THREES", "HIGH TRILL HOOK", "PEDAL & HIGH MELODY", "BURST & ANSWER",
                                            "STAB & ANSWER", "TREMOLO OVER CHUGS", "CLEAN BREATH", "TRITONE AIR & BUILD", "CHROMATIC WOBBLE" };
    // A post-chorus: these, then the chorus's; an interlude or instrumental: these, then the bridge's.
    const auto post = sectionTypesFor ("Post-Chorus");
    REQUIRE (post.size() == names.size() + 6 + 3 + 3 + 7 + 1 + 1 + 9 + 3 + 3 + 3 + sectionTypesFor ("Chorus").size());   // (0.196.0: seven more)
    for (size_t i = 0; i < names.size(); ++i)
        CHECK (post[i].name == names[i]);
    CHECK (post[names.size() + 6 + 3 + 3 + 7 + 1 + 1 + 9 + 3 + 3 + 3].name == "DRIVING");   // (0.141.0: six more first)
    const auto interlude = sectionTypesFor ("Interlude 2");
    REQUIRE (interlude.size() == names.size() + 6 + 3 + 3 + 7 + 1 + 1 + 9 + 3 + 3 + 3 + sectionTypesFor ("Bridge").size());   // (0.196.0: seven more)
    CHECK (interlude[names.size() + 6 + 3 + 3 + 7 + 1 + 1 + 9 + 3 + 3 + 3].name == "HALF-TIME MELODIC");
    CHECK (sectionTypeNamed ("Instrumental", "HOOK RIFF").has_value());
    CHECK_FALSE (sectionTypeNamed ("Chorus", "HOOK RIFF").has_value());
    CHECK_FALSE (sectionTypeNamed ("Hook", "HOOK RIFF").has_value());
    for (const auto& name : names)
        CHECK (sectionTypeCalled (name)->band == SectionType::Band::interlude);

    const auto key = [] (const LineIdea& idea)
    {
        juce::String k;
        for (const auto& n : idea.notes)
            k << n.pitch << "@" << juce::roundToInt (n.beat * 96.0) << "/" << juce::roundToInt (n.length * 96.0) << ";";
        return k;
    };
    for (const auto& name : names)
    {
        ComposerState s;
        applySectionType (s, "Post-Chorus", name);
        REQUIRE (sectionBand (s) == SectionType::Band::interlude);
        for (const auto l : composerLayers())
        {
            const auto options = sectionApproaches (s, l);
            CHECK (sectionTypeWritesLane (l, s, c) == (l != ComposerLayer::melody && l != ComposerLayer::solo && ! options.isEmpty()));
            if (options.isEmpty())
                continue;
            if (l == ComposerLayer::bass)
                CHECK (options[options.size() - 1] == "LOCKED WITH THE KICK");
            const auto choices = composerChoices (l, s, spans, c);
            REQUIRE (choices.size() == (size_t) options.size());
            std::set<juce::String> seen;
            for (const auto& idea : choices)
            {
                INFO (name << " " << composerLayerName (l) << " " << idea.style);
                CHECK (idea.notes.size() + (idea.style.containsIgnoreCase ("out") ? 1 : 0) > 0);
                seen.insert (key (idea));
            }
            INFO (name << " " << composerLayerName (l));
            CHECK (seen.size() == choices.size());
        }
        const auto all = composeLayers (s, spans, c);
        for (const auto& idea : all)
            for (const auto& n : idea.notes)
                CHECK (n.beat + n.length <= 32.0 + 1.0e-6);
    }
}

TEST_CASE ("0.110.0: the interlude types' shapes", "[sections][types][interlude]")
{
    const ComposerContext c;
    const auto spans = cleanSpans();   // (Am F C G a bar each, 8 bars; the low string A0 = 33: Am 33, F 41, C 36, G 43)
    const auto typed = [] (const juce::String& name, int guitar = -1, int drums = -1)
    {
        ComposerState s;
        applySectionType (s, "Interlude", name);
        s.lane (ComposerLayer::guitar).approach = guitar;
        s.lane (ComposerLayer::drums).approach = drums;
        s.lane (ComposerLayer::lead).on = true;
        return s;
    };
    const auto lowestAt = [] (const LineIdea& idea, double at)
    {
        auto low = 999;
        for (const auto& n : idea.notes)
            if (std::abs (n.beat - at) < 1.0e-6)
                low = juce::jmin (low, n.pitch);
        return low;
    };
    // HOOK RIFF: the bar's chord on its eighths, the next chord struck on the last eighth (F at 3.5, C at 7.5).
    {
        const auto all = composeLayers (typed ("HOOK RIFF", 0, 0), spans, c);
        const auto& g = all[(size_t) ComposerLayer::guitar];
        CHECK (lowestAt (g, 0.0) == 33);
        CHECK (lowestAt (g, 3.0) == 33);
        CHECK (lowestAt (g, 3.5) == 41);
        CHECK (lowestAt (g, 4.0) == 999);   // (held over the bar line, not struck again)
        CHECK (lowestAt (g, 4.5) == 41);
        CHECK (lowestAt (g, 7.5) == 36);
        // The hook: eighths, the fourth bar resolving onto the high root with vibrato.
        const auto& lead = all[(size_t) ComposerLayer::lead].notes;
        REQUIRE_FALSE (lead.empty());
        for (const auto& n : lead)
            CHECK (std::abs (n.beat * 2.0 - std::round (n.beat * 2.0)) < 1.0e-6);
        auto resolved = false;
        for (const auto& n : lead)
            resolved = resolved || (std::abs (n.beat - 15.5) < 1.0e-6 && n.pitch % 12 == 9 && n.effect == LineNote::Effect::vibrato);
        CHECK (resolved);
        // The kick pushes on the and of 4.
        auto push = false;
        for (const auto& n : all[(size_t) ComposerLayer::drums].notes)
            push = push || (n.pitch == GmDrum::kick && std::abs (n.beat - 3.5) < 1.0e-6);
        CHECK (push);
    }
    // CHORUS CARRIES ON: the last two bars stabs on 1 and 2 only.
    {
        const auto all = composeLayers (typed ("CHORUS CARRIES ON", 0), spans, c);
        std::set<int> starts;
        for (const auto& n : all[(size_t) ComposerLayer::guitar].notes)
            if (n.beat >= 24.0 - 1.0e-6)
                starts.insert (juce::roundToInt ((n.beat - 24.0) * 4.0));
        CHECK (starts == std::set<int> { 0, 4, 16, 20 });
        // Frozen: every bar on the tonic.
        const auto frozen = composeLayers (typed ("CHORUS CARRIES ON", 1), spans, c)[(size_t) ComposerLayer::guitar];
        CHECK (lowestAt (frozen, 4.0) == 33);
        CHECK (lowestAt (frozen, 12.0) == 33);
    }
    // PEDAL IN THREES: the low root on every third sixteenth.
    {
        const auto g = composeLayers (typed ("PEDAL IN THREES", 0), spans, c)[(size_t) ComposerLayer::guitar];
        for (int i = 0; i < 16; i += 3)
            CHECK (lowestAt (g, i * 0.25) == 33);
        CHECK (lowestAt (g, 0.25) > 33);
    }
    // CLEAN BREATH: the bass out until halfway (its first option).
    {
        const auto all = composeLayers (typed ("CLEAN BREATH", 0), spans, c);
        const auto& b = all[(size_t) ComposerLayer::bass].notes;
        REQUIRE_FALSE (b.empty());
        for (const auto& n : b)
            CHECK (n.beat >= 16.0 - 1.0e-6);
    }
    // TRITONE AIR & BUILD: the guitar out in the third quarter, scratches in the last.
    {
        const auto g = composeLayers (typed ("TRITONE AIR & BUILD", 0), spans, c)[(size_t) ComposerLayer::guitar];
        auto inGap = 0, scratches = 0;
        for (const auto& n : g.notes)
        {
            inGap += n.beat >= 16.0 - 1.0e-6 && n.beat < 24.0 - 1.0e-6 ? 1 : 0;
            scratches += n.beat >= 24.0 - 1.0e-6 ? 1 : 0;
        }
        CHECK (inGap == 0);
        CHECK (scratches > 0);
    }
}

TEST_CASE ("0.111.0: intro and outro types, every lane's options a different part", "[sections][types][bookend]")
{
    const ComposerContext c;
    const auto spans = cleanSpans();   // (A minor: Am F C G, a bar each, 8 bars)
    const std::vector<juce::String> intros { "RIFF ALONE, THEN THE BAND", "FULL BAND FROM THE DOWNBEAT", "ARPEGGIO BUILD", "KEYS HOOK OVER A LOOP", "SWELL AND DRONE",
                                             "STAB CALLS", "TREMOLO SWELL", "HOLD AND ANSWER", "DOWNBEAT HITS UNDER A LEAD", "RIFF WITH DRUMS BUILDING",
                                             // (0.124.0)
                                             "BASS RIFF WITH TOMS", "PEDAL SEESAW, DOUBLE KICK", "TWO CELLS IN THREES", "KIT HITS IN PAIRS",
                                             "GAPPED PEDAL, BUILD INTO THE VERSE" };
    const std::vector<juce::String> outros { "INTRO RETURNS, LAST CHORD RINGS", "WINDING DOWN", "DEAD STOP", "STABS, THEN RING", "FILL AND FINAL HIT",
                                             "HOOK ALONE TO THE END", "SPEEDING HITS", "SPACED STABS", "TRIPLE STAB STOP",
                                             "FALLING OCTAVE PEDAL",   // (0.117.0)
                                             "EVERY OTHER BAR EMPTY", "SINGLE-NOTE BAR, CHORD BAR" };   // (0.124.0)
    const auto intro = sectionTypesFor ("Intro");
    REQUIRE (intro.size() == intros.size() + 3 + 8 + 8 + 6 + 7 + 2 + 2 + 6 + 13 + 7 + 18 + 5);   // (0.143.0: eight more; 0.151.0: eight; 0.185.0: six; 0.198.0: seven)
    for (size_t i = 0; i < intros.size(); ++i)
        CHECK (intro[i].name == intros[i]);
    CHECK (intro[intros.size() + 3 + 8 + 8 + 6 + 7 + 2 + 6 + 13 + 7 + 18 + 5].name == "DRONING");
    for (const auto* name : { "Outro", "Ending", "Coda", "Tag" })
    {
        const auto outro = sectionTypesFor (name);
        REQUIRE (outro.size() == outros.size() + 2 + 8 + 4 + 2 + 5 + 2 + 11 + 6 + 2 + 8 + 3);   // (0.143.0: eight more; 0.151.0: four; 0.185.0: two; 0.198.0: five)
        for (size_t i = 0; i < outros.size(); ++i)
            CHECK (outro[i].name == outros[i]);
    }
    CHECK_FALSE (sectionTypeNamed ("Intro", "DEAD STOP").has_value());
    CHECK_FALSE (sectionTypeNamed ("Outro", "STAB CALLS").has_value());

    const auto key = [] (const LineIdea& idea)
    {
        juce::String k;
        for (const auto& n : idea.notes)
            k << n.pitch << "@" << juce::roundToInt (n.beat * 96.0) << "/" << juce::roundToInt (n.length * 96.0) << ";";
        return k;
    };
    std::vector<std::pair<juce::String, juce::String>> all;
    for (const auto& n : intros)
        all.emplace_back ("Intro", n);
    for (const auto& n : outros)
        all.emplace_back ("Outro", n);
    for (const auto& [section, name] : all)
    {
        ComposerState s;
        applySectionType (s, section, name);
        REQUIRE (sectionBand (s) == SectionType::Band::bookend);
        for (const auto l : composerLayers())
        {
            const auto options = sectionApproaches (s, l);
            CHECK (sectionTypeWritesLane (l, s, c) == (l != ComposerLayer::melody && l != ComposerLayer::solo && ! options.isEmpty()));
            if (options.isEmpty())
                continue;
            if (l == ComposerLayer::bass)
                CHECK (options[options.size() - 1] == "LOCKED WITH THE KICK");
            const auto choices = composerChoices (l, s, spans, c);
            REQUIRE (choices.size() == (size_t) options.size());
            std::set<juce::String> seen;
            for (const auto& idea : choices)
            {
                INFO (name << " " << composerLayerName (l) << " " << idea.style);
                CHECK (idea.notes.size() + (idea.style.containsIgnoreCase ("out") ? 1 : 0) > 0);
                seen.insert (key (idea));
            }
            INFO (name << " " << composerLayerName (l));
            CHECK (seen.size() == choices.size());
        }
        const auto composed = composeLayers (s, spans, c);
        for (const auto& idea : composed)
            for (const auto& n : idea.notes)
                CHECK (n.beat + n.length <= 32.0 + 1.0e-6);
    }
}

TEST_CASE ("0.111.0: the intro and outro types' shapes", "[sections][types][bookend]")
{
    const ComposerContext c;
    const auto spans = cleanSpans();   // (Am F C G a bar each, 8 bars: 32 beats; the low string A0 = 33)
    const auto typed = [] (const juce::String& section, const juce::String& name, int guitar = -1, int drums = -1)
    {
        ComposerState s;
        applySectionType (s, section, name);
        s.lane (ComposerLayer::guitar).approach = guitar;
        s.lane (ComposerLayer::drums).approach = drums;
        return s;
    };
    // RIFF ALONE, THEN THE BAND: no drums or bass before halfway; the guitar muted until then.
    {
        const auto all = composeLayers (typed ("Intro", "RIFF ALONE, THEN THE BAND", 0, 0), spans, c);
        for (const auto& n : all[(size_t) ComposerLayer::bass].notes)
            CHECK (n.beat >= 16.0 - 1.0e-6);
        for (const auto& n : all[(size_t) ComposerLayer::drums].notes)
            CHECK ((n.beat >= 16.0 - 1.0e-6 || n.beat >= 15.0 - 1.0e-6));   // (a fill on the last beat before)
        for (const auto& n : all[(size_t) ComposerLayer::guitar].notes)
            if (n.beat < 16.0 - 1.0e-6)
                CHECK (n.velocity < GuitarVelocity::of (60));
    }
    // DEAD STOP: nothing at or after beat 3 of the last bar, and the last notes short.
    {
        const auto all = composeLayers (typed ("Outro", "DEAD STOP", 0, 0), spans, c);
        for (const auto l : { ComposerLayer::guitar, ComposerLayer::bass, ComposerLayer::chords, ComposerLayer::drums })   // (the type's lanes; the melody is its own)
            for (const auto& n : all[(size_t) l].notes)
            {
                CHECK (n.beat < 30.0 + 1.0e-6);
                CHECK (n.beat + n.length <= 30.25 + 1.0e-6);
            }
    }
    // TRIPLE STAB STOP: the last bar is three sixteenths and silence.
    {
        const auto g = composeLayers (typed ("Outro", "TRIPLE STAB STOP", 0), spans, c)[(size_t) ComposerLayer::guitar];
        std::set<int> last;
        for (const auto& n : g.notes)
            if (n.beat >= 28.0 - 1.0e-6)
                last.insert (juce::roundToInt ((n.beat - 28.0) * 4.0));
        CHECK (last == std::set<int> { 0, 1, 2 });
    }
    // SPEEDING HITS: halves, then quarters, then eighths.
    {
        const auto g = composeLayers (typed ("Outro", "SPEEDING HITS", 0), spans, c)[(size_t) ComposerLayer::guitar];
        auto starts = [&] (double from, double to)
        {
            std::set<int> s;
            for (const auto& n : g.notes)
                if (n.beat >= from - 1.0e-6 && n.beat < to - 1.0e-6)
                    s.insert (juce::roundToInt (n.beat * 8.0));
            return (int) s.size();
        };
        CHECK (starts (0.0, 4.0) == 2);
        CHECK (starts (12.0, 16.0) == 4);
        CHECK (starts (28.0, 32.0) == 8);
    }
    // FILL AND FINAL HIT: the last bar one chord, the drums one kick and crash on it.
    {
        const auto all = composeLayers (typed ("Outro", "FILL AND FINAL HIT", 0, 0), spans, c);
        std::set<int> lastDrums;
        for (const auto& n : all[(size_t) ComposerLayer::drums].notes)
            if (n.beat >= 28.0 - 1.0e-6)
                lastDrums.insert (n.pitch * 1000 + juce::roundToInt ((n.beat - 28.0) * 4.0));
        CHECK (lastDrums == std::set<int> { GmDrum::kick * 1000, GmDrum::crash * 1000 });
        for (const auto& n : all[(size_t) ComposerLayer::guitar].notes)
            if (n.beat >= 28.0 - 1.0e-6)
                CHECK (n.beat == Catch::Approx (28.0));
    }
    // ARPEGGIO BUILD: the drums silent until the wall (the last quarter), but for soft crashes.
    {
        const auto all = composeLayers (typed ("Intro", "ARPEGGIO BUILD", 0, 0), spans, c);
        for (const auto& n : all[(size_t) ComposerLayer::drums].notes)
            if (n.beat < 24.0 - 1.0e-6)
                CHECK (n.pitch == GmDrum::crash);
    }
}

TEST_CASE ("0.116.0: the other four chorus types, every lane's options a different part", "[sections][types][chorus116]")
{
    const ComposerContext c;
    const auto spans = cleanSpans();   // (A minor: Am F C G, a bar each, 8 bars)
    const std::vector<juce::String> names { "TOM GROOVE RIFF", "RING, THEN ANSWER", "HALF-TIME CHORDS WITH AN OCTAVE PEDAL", "CHUG BAR, CHORD BAR" };
    const auto chorus = sectionTypesFor ("Chorus");
    REQUIRE (chorus.size() == 7 + names.size() + 23 + 11 + 7 + 10 + 18 + 10 + 9 + 2 + 12 + 11 + 16 + 7 + 20 + 20 + 13);   // (0.195.0: eighteen more; 0.214.0: ten more; 0.235.0: nine more)   // (0.182.0: ten more)   // (0.169.0: seven more)   // (0.140.0: 23 more after them)
    CHECK (chorus[3].name == "PUSHED CHORDS UNDER A FIXED HOOK");   // (0.115.0's kept in their places)
    for (size_t i = 0; i < names.size(); ++i)
    {
        CHECK (chorus[7 + i].name == names[i]);
        CHECK (sectionTypeCalled (names[i])->band == SectionType::Band::chorus);
    }
    const auto key = [] (const LineIdea& idea)
    {
        juce::String k;
        for (const auto& n : idea.notes)
            k << n.pitch << "@" << juce::roundToInt (n.beat * 96.0) << "/" << juce::roundToInt (n.length * 96.0) << ";";
        return k;
    };
    for (const auto& name : names)
    {
        ComposerState s;
        applySectionType (s, "Chorus", name);
        REQUIRE (sectionBand (s) == SectionType::Band::chorus);
        for (const auto l : composerLayers())
        {
            const auto options = sectionApproaches (s, l);
            CHECK (sectionTypeWritesLane (l, s, c) == (l != ComposerLayer::melody && l != ComposerLayer::solo && ! options.isEmpty()));
            if (options.isEmpty())
                continue;
            if (l == ComposerLayer::bass)
                CHECK (options[options.size() - 1] == "LOCKED WITH THE KICK");
            const auto choices = composerChoices (l, s, spans, c);
            REQUIRE (choices.size() == (size_t) options.size());
            std::set<juce::String> seen;
            for (const auto& idea : choices)
            {
                INFO (name << " " << composerLayerName (l) << " " << idea.style);
                CHECK (idea.notes.size() + (idea.style.containsIgnoreCase ("out") ? 1 : 0) > 0);
                seen.insert (key (idea));
            }
            INFO (name << " " << composerLayerName (l));
            CHECK (seen.size() == choices.size());
        }
        const auto all = composeLayers (s, spans, c);
        for (const auto& idea : all)
            for (const auto& n : idea.notes)
                CHECK (n.beat + n.length <= 32.0 + 1.0e-6);
    }
}

TEST_CASE ("0.115.0: the four chorus types from the owner's songs, every lane's options a different part", "[sections][types][chorus115]")
{
    const ComposerContext c;
    const auto spans = cleanSpans();   // (A minor: Am F C G, a bar each, 8 bars)
    const std::vector<juce::String> names { "PUSHED CHORDS UNDER A FIXED HOOK", "TWIN HARMONY, HALF TIME", "SIXTEENTH WALL, HALF-TIME KIT", "GROUPED STREAM" };
    const auto chorus = sectionTypesFor ("Chorus");
    REQUIRE (chorus.size() == 3 + names.size() + 4 + 23 + 11 + 7 + 10 + 18 + 10 + 9 + 2 + 12 + 11 + 16 + 7 + 20 + 20 + 13);   // (0.195.0: eighteen more; 0.214.0: ten more; 0.235.0: nine more)   // (0.182.0: ten more)   // (0.169.0: seven more)   // (0.116.0: four more after them; 0.140.0: 23 more)
    CHECK (chorus[0].name == "DRIVING");   // (the first three kept in their places)
    for (size_t i = 0; i < names.size(); ++i)
    {
        CHECK (chorus[3 + i].name == names[i]);
        CHECK (sectionTypeCalled (names[i])->band == SectionType::Band::chorus);
    }
    const auto key = [] (const LineIdea& idea)
    {
        juce::String k;
        for (const auto& n : idea.notes)
            k << n.pitch << "@" << juce::roundToInt (n.beat * 96.0) << "/" << juce::roundToInt (n.length * 96.0) << ";";
        return k;
    };
    for (const auto& name : names)
    {
        ComposerState s;
        applySectionType (s, "Chorus", name);
        REQUIRE (sectionBand (s) == SectionType::Band::chorus);
        for (const auto l : composerLayers())
        {
            const auto options = sectionApproaches (s, l);
            CHECK (sectionTypeWritesLane (l, s, c) == (l != ComposerLayer::melody && l != ComposerLayer::solo && ! options.isEmpty()));
            if (options.isEmpty())
                continue;
            if (l == ComposerLayer::bass)
                CHECK (options[options.size() - 1] == "LOCKED WITH THE KICK");
            const auto choices = composerChoices (l, s, spans, c);
            REQUIRE (choices.size() == (size_t) options.size());
            std::set<juce::String> seen;
            for (const auto& idea : choices)
            {
                INFO (name << " " << composerLayerName (l) << " " << idea.style);
                CHECK (idea.notes.size() + (idea.style.containsIgnoreCase ("out") ? 1 : 0) > 0);
                seen.insert (key (idea));
            }
            INFO (name << " " << composerLayerName (l));
            CHECK (seen.size() == choices.size());
        }
        const auto all = composeLayers (s, spans, c);
        for (const auto& idea : all)
            for (const auto& n : idea.notes)
                CHECK (n.beat + n.length <= 32.0 + 1.0e-6);
    }
}

TEST_CASE ("0.116.0: the new chorus types' shapes; DRIVING's and DRONING's new drums", "[sections][types][chorus116]")
{
    const ComposerContext c;
    const auto spans = cleanSpans();   // (Am F C G a bar each, 8 bars)
    const auto typed = [] (const juce::String& name, int guitar = -1, int bass = -1, int drums = -1, int lead = -1)
    {
        ComposerState s;
        applySectionType (s, "Chorus", name);
        s.lane (ComposerLayer::guitar).approach = guitar;
        s.lane (ComposerLayer::bass).approach = bass;
        s.lane (ComposerLayer::drums).approach = drums;
        s.lane (ComposerLayer::lead).approach = lead;
        s.lane (ComposerLayer::lead).on = true;
        return s;
    };
    const auto has = [] (const LineIdea& idea, double beat, int pitch)
    {
        for (const auto& n : idea.notes)
            if (std::abs (n.beat - beat) < 1.0e-6 && n.pitch == pitch)
                return true;
        return false;
    };
    // TOM GROOVE RIFF: toms where the hats would be; the march kick and floor tom on every sixteenth.
    {
        const auto all = composeLayers (typed ("TOM GROOVE RIFF", 0, 0, 0, 0), spans, c);
        const auto& d = all[(size_t) ComposerLayer::drums];
        CHECK (has (d, 0.25, 41));
        CHECK (has (d, 1.0, 38));
        for (const auto& n : d.notes)
            CHECK ((n.pitch != 42 && n.pitch != 46));
        const auto march = composeLayers (typed ("TOM GROOVE RIFF", 0, 0, 1, 0), spans, c)[(size_t) ComposerLayer::drums];
        for (int k = 0; k < 16; ++k)
        {
            CHECK (has (march, k * 0.25, 36));
            CHECK (has (march, k * 0.25, 41));
        }
        const auto toms = composeLayers (typed ("TOM GROOVE RIFF", 0, 0, 2, 0), spans, c)[(size_t) ComposerLayer::drums];
        for (const auto& n : toms.notes)
            CHECK ((n.pitch == 41 || n.pitch == 48));
    }
    // HALF-TIME CHORDS WITH AN OCTAVE PEDAL: the lead's eighths in octave pairs, one note for four bars.
    {
        const auto all = composeLayers (typed ("HALF-TIME CHORDS WITH AN OCTAVE PEDAL", 0, 0, 0, 0), spans, c);
        const auto& lead = all[(size_t) ComposerLayer::lead];
        REQUIRE (! lead.notes.empty());
        int first = -1;
        for (const auto& n : lead.notes)
            if (n.beat < 16.0 - 1.0e-6)
            {
                if (first < 0) first = n.pitch % 12;
                CHECK (n.pitch % 12 == first);
            }
        for (int k = 0; k < 32; ++k)
        {
            int count = 0;
            for (const auto& n : lead.notes)
                if (std::abs (n.beat - k * 0.5) < 1.0e-6) ++count;
            CHECK (count == 2);
        }
    }
    // DRIVING's two new drums and DRONING's new one: their own parts.
    {
        ComposerState s;
        applySectionType (s, "Chorus", "DRIVING");
        CHECK (baseSectionApproaches (s, ComposerLayer::drums).size() == 7);
        ComposerState d;
        applySectionType (d, "Chorus", "DRONING");
        CHECK (baseSectionApproaches (d, ComposerLayer::drums).size() == 8);
    }
}

TEST_CASE ("0.115.0: the chorus types' shapes", "[sections][types][chorus115]")
{
    const ComposerContext c;
    const auto spans = cleanSpans();   // (Am F C G a bar each; the low string A0 = 33: Am 33, F 41, C 36, G 43)
    const auto typed = [] (const juce::String& name, int guitar = -1, int bass = -1, int drums = -1, int lead = -1)
    {
        ComposerState s;
        applySectionType (s, "Chorus", name);
        s.lane (ComposerLayer::guitar).approach = guitar;
        s.lane (ComposerLayer::bass).approach = bass;
        s.lane (ComposerLayer::drums).approach = drums;
        s.lane (ComposerLayer::lead).approach = lead;
        s.lane (ComposerLayer::lead).on = true;
        return s;
    };
    const auto at = [] (const LineIdea& idea, double beat)
    {
        std::vector<int> pitches;
        for (const auto& n : idea.notes)
            if (std::abs (n.beat - beat) < 1.0e-6)
                pitches.push_back (n.pitch);
        std::sort (pitches.begin(), pitches.end());
        return pitches;
    };
    // PUSHED CHORDS: each change struck a beat early and held over the bar line.
    {
        const auto all = composeLayers (typed ("PUSHED CHORDS UNDER A FIXED HOOK", 0, 0, 0, 0), spans, c);
        const auto& g = all[(size_t) ComposerLayer::guitar];
        REQUIRE (! at (g, 0.0).empty());
        CHECK (at (g, 0.0).front() == 33);
        CHECK (at (g, 3.0).front() == 41);   // (F pushed onto bar 1's fourth beat)
        CHECK (at (g, 4.0).empty());
        CHECK (at (g, 7.0).front() == 36);
        // The bass doubles the pushes.
        const auto& b = all[(size_t) ComposerLayer::bass];
        CHECK (! at (b, 3.0).empty());
        CHECK (at (b, 4.0).empty());
        // The hook: only the key's 1, 2, 3 and 5 (A minor: A B C E), the same two bars every time.
        const auto& lead = all[(size_t) ComposerLayer::lead];
        REQUIRE (! lead.notes.empty());
        for (const auto& n : lead.notes)
        {
            const auto pc = n.pitch % 12;
            CHECK ((pc == 9 || pc == 11 || pc == 0 || pc == 4));
        }
        for (const auto& n : lead.notes)
            if (n.beat < 8.0 - 1.0e-6)
                CHECK (at (lead, n.beat + 8.0) == std::vector<int> { n.pitch });
    }
    // TWIN HARMONY: two voices a third apart, the snare on 3 (half time).
    {
        const auto all = composeLayers (typed ("TWIN HARMONY, HALF TIME", 0, 0, 0, 0), spans, c);
        const auto& lead = all[(size_t) ComposerLayer::lead];
        for (const auto beat : { 0.0, 0.75, 1.5, 2.0 })
        {
            const auto p = at (lead, beat);
            REQUIRE (p.size() == 2);
            CHECK ((p[1] - p[0] == 3 || p[1] - p[0] == 4));
        }
        CHECK (at (lead, 12.0).size() == 2);   // (the fourth bar one held pair)
        CHECK (at (lead, 12.75).empty());
        const auto& d = all[(size_t) ComposerLayer::drums];
        const auto snareAt = [&] (double beat) { const auto p = at (d, beat); return std::find (p.begin(), p.end(), 38) != p.end(); };
        CHECK (snareAt (2.0));
        CHECK_FALSE (snareAt (1.0));
        CHECK_FALSE (snareAt (3.0));
        const auto& g = all[(size_t) ComposerLayer::guitar];
        CHECK (at (g, 0.0).size() == 3);
        CHECK (at (g, 0.75).empty());   // (rung on the one)
        const auto locked = composeLayers (typed ("TWIN HARMONY, HALF TIME", 2), spans, c)[(size_t) ComposerLayer::guitar];
        CHECK (at (locked, 0.75).size() == 3);   // (on the line's 3+3+2)
    }
    // SIXTEENTH WALL: every sixteenth, the turnaround's three chords in bar 4 (G, G a step under A, then A).
    {
        const auto all = composeLayers (typed ("SIXTEENTH WALL, HALF-TIME KIT", 0, 0, 0), spans, c);
        const auto& g = all[(size_t) ComposerLayer::guitar];
        for (int k = 0; k < 16; ++k)
            CHECK (at (g, k * 0.25).size() == 3);
        CHECK (at (g, 12.0).front() == 43);
        CHECK (at (g, 15.0).front() == 33);
        const auto& b = all[(size_t) ComposerLayer::bass];
        CHECK (at (b, 15.0).front() % 12 == 9);
        CHECK (at (b, 0.25).size() == 1);
    }
    // GROUPED STREAM: grouped fives leave the sixth and the twelfth eighth of every two bars empty.
    {
        const auto all = composeLayers (typed ("GROUPED STREAM", 1, 0, 0), spans, c);
        const auto& g = all[(size_t) ComposerLayer::guitar];
        CHECK (! at (g, 2.0).empty());
        CHECK (at (g, 2.5).empty());
        CHECK (at (g, 5.5).empty());
        CHECK (! at (g, 6.0).empty());
        const auto unbroken = composeLayers (typed ("GROUPED STREAM", 0), spans, c)[(size_t) ComposerLayer::guitar];
        for (int k = 0; k < 64; ++k)
            CHECK (! at (unbroken, k * 0.5).empty());
        const auto& b = all[(size_t) ComposerLayer::bass];
        CHECK (! at (b, 0.0).empty());
        CHECK (at (b, 2.5).empty());
    }
}

TEST_CASE ("0.117.0: the pushed turnaround, the dominant pedal ending and the falling octave pedal", "[sections][types][chorus117]")
{
    const ComposerContext c;
    const auto spans = cleanSpans();   // (A minor: Am F C G a bar each, 8 bars; the low string A0 = 33)
    const auto at = [] (const LineIdea& idea, double beat)
    {
        std::vector<int> pitches;
        for (const auto& n : idea.notes)
            if (std::abs (n.beat - beat) < 1.0e-6)
                pitches.push_back (n.pitch);
        std::sort (pitches.begin(), pitches.end());
        return pitches;
    };
    const auto startsIn = [] (const LineIdea& idea, double from, double to)
    {
        int count = 0;
        for (const auto& n : idea.notes)
            if (n.beat >= from - 1.0e-6 && n.beat < to - 1.0e-6)
                ++count;
        return count;
    };
    for (const auto* type : { "DRIVING", "SYNCOPATED DRIVE" })
    {
        INFO (type);
        ComposerState s;
        applySectionType (s, "Chorus", type);
        const auto names = sectionApproaches (s, ComposerLayer::guitar);
        s.lane (ComposerLayer::guitar).approach = names.indexOf ("PUSHED FOUR-CHORD TURNAROUND");
        REQUIRE (s.lane (ComposerLayer::guitar).approach >= 0);
        const auto all = composeLayers (s, spans, c);
        const auto& g = all[(size_t) ComposerLayer::guitar];
        // The fourth bar (beats 12-16): G A C D (bVII i III iv) as power chords on the pushes: mmx-x-mmx---mmx-.
        const double hits[] { 12.5, 13.0, 14.0, 15.5 };
        const int roots[] { 43, 33, 36, 38 };
        for (int i = 0; i < 4; ++i)
        {
            const auto p = at (g, hits[i]);
            REQUIRE (p.size() == 3);
            CHECK (p == std::vector<int> { roots[i], roots[i] + 7, roots[i] + 12 });
        }
        CHECK (at (g, 12.0) == std::vector<int> { 43 });   // (the muted grace into the first)
        CHECK (at (g, 13.25).empty());
        // The bass on the pushes, the keys out of the bar, the drums' toms on the pushes and a crash on the last.
        const auto& b = all[(size_t) ComposerLayer::bass];
        for (int i = 0; i < 4; ++i)
            CHECK (! at (b, hits[i]).empty());
        CHECK (startsIn (all[(size_t) ComposerLayer::chords], 12.0, 16.0) == 0);
        const auto& d = all[(size_t) ComposerLayer::drums];
        const auto has = [&] (double beat, int note) { const auto p = at (d, beat); return std::find (p.begin(), p.end(), note) != p.end(); };
        CHECK (has (12.5, GmDrum::tomHigh));
        CHECK (has (15.5, GmDrum::tomFloor));
        CHECK (has (15.5, GmDrum::crash));
        // The other bars as before: the same first shape without the turnaround.
        auto plain = s;
        plain.lane (ComposerLayer::guitar).approach = 0;
        const auto before = composeLayers (plain, spans, c)[(size_t) ComposerLayer::guitar];
        CHECK (at (before, 4.0) == at (g, 4.0));
        CHECK (at (before, 13.0) != at (g, 13.0));

        // DOMINANT PEDAL ENDING: the last four bars on E (the key's fifth) on every eighth.
        auto pedal = s;
        pedal.lane (ComposerLayer::guitar).approach = 0;
        pedal.lane (ComposerLayer::bass).approach = sectionApproaches (s, ComposerLayer::bass).indexOf ("DOMINANT PEDAL ENDING");
        REQUIRE (pedal.lane (ComposerLayer::bass).approach >= 0);
        const auto bass = composeLayers (pedal, spans, c)[(size_t) ComposerLayer::bass];
        for (int k = 0; k < 32; ++k)
        {
            const auto p = at (bass, 16.0 + k * 0.5);
            REQUIRE (p.size() == 1);
            CHECK (p.front() % 12 == 4);
        }
        CHECK (startsIn (bass, 0.0, 16.0) > 0);   // (the line as it was before the pedal)
        if (juce::String (type) == "DRIVING")
        {
            const auto f = at (bass, 4.0);
            REQUIRE (f.size() == 1);
            CHECK (f.front() % 12 == 5);   // (F's root before the pedal)
        }
    }
    // FALLING OCTAVE PEDAL under DRIVING: A and its octave on every eighth for four bars, then G.
    {
        ComposerState s;
        applySectionType (s, "Chorus", "DRIVING");
        s.lane (ComposerLayer::lead).on = true;
        s.lane (ComposerLayer::lead).approach = sectionApproaches (s, ComposerLayer::lead).indexOf ("FALLING OCTAVE PEDAL");
        REQUIRE (s.lane (ComposerLayer::lead).approach >= 0);
        const auto lead = composeLayers (s, spans, c)[(size_t) ComposerLayer::lead];
        for (int k = 0; k < 64; ++k)
        {
            const auto p = at (lead, k * 0.5);
            REQUIRE (p.size() == 2);
            CHECK (p[1] - p[0] == 12);
            CHECK (p[0] % 12 == (k < 32 ? 9 : 7));
        }
    }
    // The outro: the falling octaves, the riff under them, the last bar three stabs with the drums.
    {
        ComposerState s;
        applySectionType (s, "Outro", "FALLING OCTAVE PEDAL");
        REQUIRE (sectionBand (s) == SectionType::Band::bookend);
        s.lane (ComposerLayer::lead).on = true;
        const auto all = composeLayers (s, spans, c);
        const auto& lead = all[(size_t) ComposerLayer::lead];
        CHECK (at (lead, 0.5).size() == 2);
        CHECK (at (lead, 16.0).front() % 12 == 7);
        const auto& g = all[(size_t) ComposerLayer::guitar];
        for (const auto beat : { 28.0, 29.5, 31.0 })
            CHECK (at (g, beat).size() == 3);
        CHECK (startsIn (g, 28.01, 29.49) == 0);
        const auto& d = all[(size_t) ComposerLayer::drums];
        for (int k = 0; k < 8; ++k)
        {
            const auto p = at (d, k * 0.5);
            CHECK (std::find (p.begin(), p.end(), GmDrum::kick) != p.end());
        }
        const auto last = at (d, 31.0);
        CHECK (std::find (last.begin(), last.end(), GmDrum::crash) != last.end());
    }
}

TEST_CASE ("0.118.0: the verse types, every lane's options a different part", "[sections][types][verse118]")
{
    const ComposerContext c;
    const auto spans = cleanSpans();   // (A minor: Am F C G, a bar each, 8 bars)
    const std::vector<juce::String> names { "PICKED LINE, KICK IN THREES", "PICKED OSTINATO", "SKANK LINE", "LINE OVER HITS", "THREE BARS AND A STOP",
                                            "SIDESTICK PULSE", "OFF-BEAT SNARE", "CHUGS, THEN DOTTED HITS", "PEDAL RIFF IN SIXTEENTHS", "TRESILLO RIFF" };
    const auto verse = sectionTypesFor ("Verse");
    REQUIRE (verse.size() == 4 + names.size() + 12 + 5 + 11 + 6 + 14 + 18 + 15 + 10 + 2 + 2 + 13 + 17 + 22 + 9 + 27 + 26 + 12);   // (0.168.0: six more; 0.181.0: fourteen more; 0.194.0: eighteen more; 0.213.0: fifteen more)   // (0.139.0: twelve more after them; 0.146.0: five more)
    CHECK (verse[3].name == "MUTED DRIVE");
    for (size_t i = 0; i < names.size(); ++i)
    {
        CHECK (verse[4 + i].name == names[i]);
        CHECK (sectionTypeCalled (names[i])->band == SectionType::Band::verse);
        CHECK (isSectionTypeOf ("Pre-Chorus", names[i]));   // (a pre-chorus lists the verse's types after its own)
    }
    CHECK (verse.back().name == "SPARSE");
    CHECK (verse[4 + names.size()].name == "BASS RIFF, HIGH NOTES RUNG");
    const auto key = [] (const LineIdea& idea)
    {
        juce::String k;
        for (const auto& n : idea.notes)
            k << n.pitch << "@" << juce::roundToInt (n.beat * 96.0) << "/" << juce::roundToInt (n.length * 96.0) << ";";
        return k;
    };
    for (const auto& name : names)
    {
        ComposerState s;
        applySectionType (s, "Verse", name);
        REQUIRE (sectionBand (s) == SectionType::Band::verse);
        for (const auto l : composerLayers())
        {
            const auto options = sectionApproaches (s, l);
            CHECK (sectionTypeWritesLane (l, s, c) == (l != ComposerLayer::melody && l != ComposerLayer::solo && ! options.isEmpty()));
            if (options.isEmpty())
                continue;
            if (l == ComposerLayer::bass)
                CHECK (options[options.size() - 1] == "LOCKED WITH THE KICK");
            const auto choices = composerChoices (l, s, spans, c);
            REQUIRE (choices.size() == (size_t) options.size());
            std::set<juce::String> seen;
            for (const auto& idea : choices)
            {
                INFO (name << " " << composerLayerName (l) << " " << idea.style);
                CHECK (idea.notes.size() + (idea.style.containsIgnoreCase ("out") ? 1 : 0) > 0);
                seen.insert (key (idea));
            }
            INFO (name << " " << composerLayerName (l));
            CHECK (seen.size() == choices.size());
        }
        const auto all = composeLayers (s, spans, c);
        for (const auto& idea : all)
            for (const auto& n : idea.notes)
                CHECK (n.beat + n.length <= 32.0 + 1.0e-6);
    }
}

TEST_CASE ("0.118.0: the verse types' shapes", "[sections][types][verse118]")
{
    const ComposerContext c;
    const auto spans = cleanSpans();
    const auto typed = [] (const juce::String& name, int guitar = -1, int drums = -1)
    {
        ComposerState s;
        applySectionType (s, "Verse", name);
        s.lane (ComposerLayer::guitar).approach = guitar;
        s.lane (ComposerLayer::drums).approach = drums;
        return s;
    };
    const auto has = [] (const LineIdea& idea, double beat, int pitch)
    {
        return std::any_of (idea.notes.begin(), idea.notes.end(), [&] (const LineNote& n) { return std::abs (n.beat - beat) < 1.0e-6 && n.pitch == pitch; });
    };
    // PICKED LINE, KICK IN THREES: the kick on 1, the and of 2 and 4 (3+3+2), the snare between; one note an eighth.
    {
        const auto all = composeLayers (typed ("PICKED LINE, KICK IN THREES", 0, 0), spans, c);
        const auto& d = all[(size_t) ComposerLayer::drums];
        for (int k = 0; k < 8; ++k)
        {
            const auto kick = k == 0 || k == 3 || k == 6;
            CHECK (has (d, k * 0.5, GmDrum::kick) == kick);
            CHECK (has (d, k * 0.5, GmDrum::snare) == ! kick);
        }
        const auto& g = all[(size_t) ComposerLayer::guitar];
        CHECK (g.notes.size() == 64u);   // (eight bars of eighths, single notes)
        const auto running = composeLayers (typed ("PICKED LINE, KICK IN THREES", 0, 1), spans, c)[(size_t) ComposerLayer::drums];
        CHECK (has (running, 4.5, GmDrum::kick));   // (the ninth eighth, the third kick of the run, past the bar line)
        CHECK_FALSE (has (running, 4.0, GmDrum::kick));
    }
    // THREE BARS AND A STOP: the fourth bar of every four one hit on its one, then silence in every lane.
    {
        const auto all = composeLayers (typed ("THREE BARS AND A STOP", 0, 0), spans, c);
        for (const auto l : { ComposerLayer::guitar, ComposerLayer::bass, ComposerLayer::drums })
        {
            const auto& idea = all[(size_t) l];
            INFO (composerLayerName (l));
            CHECK (std::any_of (idea.notes.begin(), idea.notes.end(), [] (const LineNote& n) { return std::abs (n.beat - 12.0) < 1.0e-6; }));
            for (const auto& n : idea.notes)
                for (const auto stop : { 12.0, 28.0 })
                    if (n.beat >= stop - 1.0e-6 && n.beat < stop + 4.0 - 1.0e-6)
                        CHECK (n.beat < stop + 0.25);
        }
        const auto& d = all[(size_t) ComposerLayer::drums];
        for (int b = 0; b < 4; ++b)
            CHECK (has (d, b, GmDrum::kick));   // (four on the floor)
    }
    // SKANK LINE: the snare on every beat, the kick on every off-beat eighth; the guitar's pedal every other eighth.
    {
        const auto all = composeLayers (typed ("SKANK LINE", 0, 0), spans, c);
        const auto& d = all[(size_t) ComposerLayer::drums];
        for (int b = 0; b < 4; ++b)
        {
            CHECK (has (d, b, GmDrum::snare));
            CHECK (has (d, b + 0.5, GmDrum::kick));
            CHECK_FALSE (has (d, b, GmDrum::kick));
        }
        const auto& g = all[(size_t) ComposerLayer::guitar];
        for (int k = 0; k < 8; k += 2)
            CHECK (has (g, k * 0.5, 33));   // (A on the low string)
    }
    // MUTED DRIVE's new FOUR ON THE FLOOR.
    {
        ComposerState s;
        applySectionType (s, "Verse", "MUTED DRIVE");
        s.lane (ComposerLayer::drums).approach = 3;
        const auto d = composeLayers (s, spans, c)[(size_t) ComposerLayer::drums];
        for (int b = 0; b < 4; ++b)
            CHECK (has (d, b, GmDrum::kick));
        CHECK (has (d, 0.5, GmDrum::snare));
    }
}

TEST_CASE ("0.122.0: the rock songs' bridges and breakdowns, every lane's options a different part", "[sections][types][rock]")
{
    const ComposerContext c;
    const auto spans = cleanSpans();   // (A minor: Am F C G, a bar each, 8 bars)
    const std::vector<juce::String> bridges { "ONE GUITAR RUNS, THE BAND HITS", "TWIN TREMOLO RUSH", "RING & CHUG SPLIT", "DRUM BURSTS & PULSE",
                                              "LAYERED FLOOR BUILD", "UPPER-FIFTH CHORDS OVER A MOVING BASS", "CHROMATIC CREEP, NO BACKBEAT",
                                              "CLIMB UNDER A TRILL", "KEYS CARRY THE CHORUS ALONE" };
    const std::vector<juce::String> breakdowns { "ONE BAR OF CHUGS, THREE OF AIR", "CHUGS UNDER SPARSE HITS", "DOUBLE-HIT UNISON RIFF",
                                                 "ARPEGGIO, THEN THE RIFF UNDER IT" };
    const auto bridge = sectionTypesFor ("Bridge");
    const auto breakdown = sectionTypesFor ("Breakdown");
    for (size_t i = 0; i < bridges.size(); ++i)
        CHECK (bridge[7 + i].name == bridges[i]);   // (after 0.105.0's seven)
    for (size_t i = 0; i < breakdowns.size(); ++i)
        CHECK (breakdown[10 + i].name == breakdowns[i]);   // (after 0.109.0's ten)

    const auto key = [] (const LineIdea& idea)
    {
        juce::String k;
        for (const auto& n : idea.notes)
            k << n.pitch << "@" << juce::roundToInt (n.beat * 96.0) << "/" << juce::roundToInt (n.length * 96.0) << ";";
        return k;
    };
    const auto check = [&] (const juce::String& section, const juce::String& name, SectionType::Band band)
    {
        ComposerState s;
        applySectionType (s, section, name);
        REQUIRE (sectionBand (s) == band);
        CHECK (sectionTypeCalled (name)->band == band);
        for (const auto l : composerLayers())
        {
            const auto options = sectionApproaches (s, l);
            CHECK (sectionTypeWritesLane (l, s, c) == (l != ComposerLayer::melody && l != ComposerLayer::solo && l != ComposerLayer::clean && ! options.isEmpty()));
            if (options.isEmpty())
                continue;
            if (l == ComposerLayer::bass)
                CHECK (options[options.size() - 1] == "LOCKED WITH THE KICK");
            const auto choices = composerChoices (l, s, spans, c);
            REQUIRE (choices.size() == (size_t) options.size());
            std::set<juce::String> seen;
            for (const auto& idea : choices)
            {
                INFO (name << " " << composerLayerName (l) << " " << idea.style);
                CHECK (idea.notes.size() + (idea.style.containsIgnoreCase ("out") ? 1 : 0) > 0);
                seen.insert (key (idea));
            }
            INFO (name << " " << composerLayerName (l));
            CHECK (seen.size() == choices.size());
        }
        const auto all = composeLayers (s, spans, c);
        for (const auto& idea : all)
            for (const auto& n : idea.notes)
                CHECK (n.beat + n.length <= 32.0 + 1.0e-6);
    };
    for (const auto& name : bridges)
        check ("Bridge", name, SectionType::Band::bridge);
    for (const auto& name : breakdowns)
        check ("Breakdown", name, SectionType::Band::breakdown);
}

TEST_CASE ("0.122.0: the rock songs' bridges and breakdowns, their shapes", "[sections][types][rock]")
{
    const ComposerContext c;
    const auto spans = cleanSpans();   // (Am F C G a bar each, 8 bars: 32 beats; the low string A0 = 33)
    const auto typed = [] (const juce::String& section, const juce::String& name, int guitar = -1, int drums = -1)
    {
        ComposerState s;
        applySectionType (s, section, name);
        s.lane (ComposerLayer::guitar).approach = guitar;
        s.lane (ComposerLayer::drums).approach = drums;
        return s;
    };
    const auto starts = [] (const LineIdea& idea, int pitch, double from, double to)
    {
        std::set<int> out;   // (sixteenths from `from`)
        for (const auto& n : idea.notes)
            if (n.pitch == pitch && n.beat >= from - 1.0e-6 && n.beat < to - 1.0e-6)
                out.insert (juce::roundToInt ((n.beat - from) * 4.0));
        return out;
    };
    // ONE GUITAR RUNS, THE BAND HITS: the dyads never stop; the kick only on the hits, an empty bar in every four.
    {
        const auto all = composeLayers (typed ("Bridge", "ONE GUITAR RUNS, THE BAND HITS", 0, 0), spans, c);
        const auto& g = all[(size_t) ComposerLayer::guitar];
        CHECK (starts (g, 33, 0.0, 4.0) == std::set<int> { 0, 2, 4, 6, 8, 10, 12, 14 });   // (every eighth on the low A)
        const auto& d = all[(size_t) ComposerLayer::drums];
        CHECK (starts (d, GmDrum::kick, 0.0, 4.0) == std::set<int> { 0, 2 });
        CHECK (starts (d, GmDrum::kick, 4.0, 8.0) == std::set<int> { 14 });
        CHECK (starts (d, GmDrum::kick, 12.0, 16.0).empty());
        CHECK (starts (d, GmDrum::kick, 28.0, 32.0) == std::set<int> { 0, 10, 12, 14 });
        CHECK (starts (d, GmDrum::ride, 0.0, 32.0).empty());
    }
    // TWIN TREMOLO RUSH: two voices a third apart in sixteenths; the kick and snare together on the gapped grid; the
    // last bar cut at its half.
    {
        const auto all = composeLayers (typed ("Bridge", "TWIN TREMOLO RUSH", 0, 0), spans, c);
        const auto& d = all[(size_t) ComposerLayer::drums];
        CHECK (starts (d, GmDrum::kick, 0.0, 4.0) == std::set<int> { 0, 1, 3, 4, 5, 7, 8, 9, 11, 12, 13, 15 });
        CHECK (starts (d, GmDrum::snare, 0.0, 4.0) == starts (d, GmDrum::kick, 0.0, 4.0));
        auto last = 0.0;
        for (const auto& n : all[(size_t) ComposerLayer::guitar].notes)
            last = juce::jmax (last, n.beat + n.length);
        CHECK (last <= 30.0 + 1.0e-6);
    }
    // UPPER-FIFTH CHORDS: over Am the power chord sits on C (the third), held across the F bar: the bass moves under it.
    {
        const auto all = composeLayers (typed ("Bridge", "UPPER-FIFTH CHORDS OVER A MOVING BASS", 1), spans, c);
        int lowest = 128;
        for (const auto& n : all[(size_t) ComposerLayer::guitar].notes)
            if (n.beat < 1.0e-6)
                lowest = juce::jmin (lowest, n.pitch);
        CHECK (lowest % 12 == 0);   // C
        std::set<int> bassClasses;
        for (const auto& n : all[(size_t) ComposerLayer::bass].notes)
            if (n.beat < 8.0 - 1.0e-6)
                bassClasses.insert (n.pitch % 12);
        CHECK (bassClasses == std::set<int> { 9, 5 });   // A, then F under the same held chord
    }
    // CHROMATIC CREEP: the root then its two half steps above; no snare on 2 and 4, one every two bars.
    {
        const auto all = composeLayers (typed ("Bridge", "CHROMATIC CREEP, NO BACKBEAT", 1, 0), spans, c);
        std::set<int> bar0;
        for (const auto& n : all[(size_t) ComposerLayer::guitar].notes)
            if (n.beat < 4.0 - 1.0e-6)
                bar0.insert (n.pitch - 33);
        CHECK (bar0 == std::set<int> { 0, 1, 2 });
        const auto& d = all[(size_t) ComposerLayer::drums];
        CHECK (starts (d, GmDrum::snare, 0.0, 32.0).size() == 4);
    }
    // KEYS CARRY THE CHORUS ALONE: guitars, bass and drums out; the keys' changes pushed an eighth early.
    {
        const auto all = composeLayers (typed ("Bridge", "KEYS CARRY THE CHORUS ALONE"), spans, c);
        CHECK (all[(size_t) ComposerLayer::guitar].notes.empty());
        CHECK (all[(size_t) ComposerLayer::drums].notes.empty());
        CHECK (all[(size_t) ComposerLayer::bass].notes.empty());
        auto pushed = false;
        for (const auto& n : all[(size_t) ComposerLayer::chords].notes)
            pushed = pushed || std::abs (n.beat - 3.5) < 1.0e-6;
        CHECK (pushed);
    }
    // ONE BAR OF CHUGS, THREE OF AIR: sixteen chugs, two hits, two silent bars where only the ride plays.
    {
        const auto all = composeLayers (typed ("Breakdown", "ONE BAR OF CHUGS, THREE OF AIR", 0, 1), spans, c);
        const auto& g = all[(size_t) ComposerLayer::guitar];
        CHECK (starts (g, 33, 0.0, 4.0).size() == 16);
        auto air = 0;
        for (const auto& n : g.notes)
            if (n.beat >= 8.0 - 1.0e-6 && n.beat < 16.0 - 1.0e-6)
                ++air;
        CHECK (air == 0);
        const auto& d = all[(size_t) ComposerLayer::drums];
        CHECK (starts (d, GmDrum::ride, 8.0, 16.0).size() == 8);
        CHECK (starts (d, GmDrum::kick, 0.0, 4.0).size() == 16);
        CHECK (starts (d, GmDrum::kick, 8.0, 16.0).empty());
    }
    // DOUBLE-HIT UNISON RIFF: the kick on every hit of the guitar, in pairs.
    {
        const auto all = composeLayers (typed ("Breakdown", "DOUBLE-HIT UNISON RIFF", 1, 0), spans, c);
        const auto& d = all[(size_t) ComposerLayer::drums];
        CHECK (starts (d, GmDrum::kick, 4.0, 8.0) == std::set<int> { 0, 1, 8, 9, 12, 13 });
    }
    // ARPEGGIO, THEN THE RIFF UNDER IT: guitars and drums (but one crash) out for the first half; the last bar stops on 1-and.
    {
        const auto all = composeLayers (typed ("Breakdown", "ARPEGGIO, THEN THE RIFF UNDER IT", 0, 0), spans, c);
        for (const auto& n : all[(size_t) ComposerLayer::guitar].notes)
            CHECK (n.beat >= 16.0 - 1.0e-6);
        auto drumsEarly = 0;
        for (const auto& n : all[(size_t) ComposerLayer::drums].notes)
            if (n.beat < 16.0 - 1.0e-6)
                ++drumsEarly;
        CHECK (drumsEarly == 1);
        for (const auto& n : all[(size_t) ComposerLayer::guitar].notes)
            if (n.beat >= 28.0 - 1.0e-6)
                CHECK (n.beat <= 28.5 + 1.0e-6);
        CHECK (! all[(size_t) ComposerLayer::chords].notes.empty());
    }
}

TEST_CASE ("0.123.0: the rock songs' pre-choruses, every lane's options a different part", "[sections][types][rock]")
{
    const ComposerContext c;
    const auto spans = cleanSpans();   // (A minor: Am F C G, a bar each, 8 bars)
    const std::vector<juce::String> names { "SHIFTING BURSTS, KICK JOINS", "SNARE CARPET BUILD", "PEDAL WITH OPEN-HAT BEATS",
                                            "CHROMATIC CHUG, TREMOLO TRIAD", "OFF-BEAT SNARE, LOW BURSTS", "THREES ACROSS THE BAR" };
    const auto pre = sectionTypesFor ("Pre-Chorus");
    for (size_t i = 0; i < names.size(); ++i)
        CHECK (pre[6 + i].name == names[i]);   // (after 0.102.0's six)
    const auto key = [] (const LineIdea& idea)
    {
        juce::String k;
        for (const auto& n : idea.notes)
            k << n.pitch << "@" << juce::roundToInt (n.beat * 96.0) << "/" << juce::roundToInt (n.length * 96.0) << ";";
        return k;
    };
    for (const auto& name : names)
    {
        ComposerState s;
        applySectionType (s, "Pre-Chorus", name);
        REQUIRE (sectionBand (s) == SectionType::Band::preChorus);
        for (const auto l : composerLayers())
        {
            const auto options = sectionApproaches (s, l);
            CHECK (sectionTypeWritesLane (l, s, c) == (l != ComposerLayer::melody && l != ComposerLayer::solo && l != ComposerLayer::clean && ! options.isEmpty()));
            if (options.isEmpty())
                continue;
            if (l == ComposerLayer::bass)
                CHECK (options[options.size() - 1] == "LOCKED WITH THE KICK");
            const auto choices = composerChoices (l, s, spans, c);
            REQUIRE (choices.size() == (size_t) options.size());
            std::set<juce::String> seen;
            for (const auto& idea : choices)
            {
                INFO (name << " " << composerLayerName (l) << " " << idea.style);
                CHECK (idea.notes.size() + (idea.style.containsIgnoreCase ("out") ? 1 : 0) > 0);
                seen.insert (key (idea));
            }
            INFO (name << " " << composerLayerName (l));
            CHECK (seen.size() == choices.size());
        }
        for (const auto& idea : composeLayers (s, spans, c))
            for (const auto& n : idea.notes)
                CHECK (n.beat + n.length <= 32.0 + 1.0e-6);
    }
}

TEST_CASE ("0.123.0: the rock songs' pre-choruses, their shapes", "[sections][types][rock]")
{
    const ComposerContext c;
    const auto spans = cleanSpans();   // (Am F C G a bar each, 8 bars: 32 beats; the low string A0 = 33)
    const auto typed = [] (const juce::String& name, int guitar = -1, int drums = -1)
    {
        ComposerState s;
        applySectionType (s, "Pre-Chorus", name);
        s.lane (ComposerLayer::guitar).approach = guitar;
        s.lane (ComposerLayer::drums).approach = drums;
        return s;
    };
    const auto starts = [] (const LineIdea& idea, int pitch, double from, double to)
    {
        std::set<int> out;   // (sixteenths from `from`)
        for (const auto& n : idea.notes)
            if (n.pitch == pitch && n.beat >= from - 1.0e-6 && n.beat < to - 1.0e-6)
                out.insert (juce::roundToInt ((n.beat - from) * 4.0));
        return out;
    };
    // SHIFTING BURSTS: bursts of four, the next bar a beat later; half time first, then the kick on every burst.
    {
        const auto all = composeLayers (typed ("SHIFTING BURSTS, KICK JOINS", 0, 0), spans, c);
        const auto& g = all[(size_t) ComposerLayer::guitar];
        CHECK (starts (g, 33, 0.0, 4.0) == std::set<int> { 0, 1, 2, 3, 8, 9, 10, 11 });
        CHECK (starts (g, 41, 4.0, 8.0) == std::set<int> { 4, 5, 6, 7, 12, 13, 14, 15 });   // (F's low root a beat later)
        const auto& d = all[(size_t) ComposerLayer::drums];
        CHECK (starts (d, GmDrum::kick, 0.0, 4.0) == std::set<int> { 0 });
        CHECK (starts (d, GmDrum::snare, 0.0, 4.0) == std::set<int> { 8 });
        CHECK (starts (d, GmDrum::kick, 16.0, 20.0) == std::set<int> { 0, 1, 2, 3, 8, 9, 10, 11 });   // (halfway: with the bursts)
    }
    // SNARE CARPET: no kick for the first four bars, the snare on every sixteenth but one; then the groove with a shaker.
    {
        const auto all = composeLayers (typed ("SNARE CARPET BUILD", 0, 0), spans, c);
        const auto& d = all[(size_t) ComposerLayer::drums];
        CHECK (starts (d, GmDrum::kick, 0.0, 16.0).empty());
        CHECK (starts (d, GmDrum::snare, 0.0, 4.0).size() == 15);
        CHECK (starts (d, 82, 16.0, 20.0).size() == 8);
        CHECK_FALSE (starts (d, GmDrum::kick, 16.0, 20.0).empty());
    }
    // PEDAL WITH OPEN-HAT BEATS: every sixteenth but the downbeat; the second bar climbs at its end; open hats on the beats.
    {
        const auto all = composeLayers (typed ("PEDAL WITH OPEN-HAT BEATS", 0, 0), spans, c);
        const auto& g = all[(size_t) ComposerLayer::guitar];
        CHECK (starts (g, 33, 0.0, 4.0).size() == 15);
        CHECK (starts (g, 33, 0.0, 4.0).count (0) == 0);
        CHECK (starts (g, 43, 4.0, 8.0) == std::set<int> { 14 });   // (the low F + 2 near the end of bar 2)
        const auto& d = all[(size_t) ComposerLayer::drums];
        CHECK (starts (d, GmDrum::openHat, 0.0, 4.0) == std::set<int> { 0, 4, 8, 12 });
        CHECK (starts (d, GmDrum::snare, 0.0, 4.0) == std::set<int> { 1, 4, 12 });
    }
    // CHROMATIC CHUG: x-xxx-xxxxx-xxx- with the half step on the late ones; the high triad over it; a roll at the end.
    {
        auto s = typed ("CHROMATIC CHUG, TREMOLO TRIAD", 0, 0);
        s.lane (ComposerLayer::lead).on = true;
        s.lane (ComposerLayer::lead).approach = 0;
        const auto all = composeLayers (s, spans, c);
        const auto& g = all[(size_t) ComposerLayer::guitar];
        CHECK (starts (g, 34, 0.0, 4.0) == std::set<int> { 4, 10, 14 });
        CHECK (starts (g, 33, 0.0, 4.0) == std::set<int> { 0, 2, 3, 6, 7, 8, 9, 12, 13 });
        std::set<int> triad;
        for (const auto& n : all[(size_t) ComposerLayer::lead].notes)
            triad.insert (n.pitch % 12);
        CHECK (triad == std::set<int> { 0, 4, 7 });   // (A minor: the relative major's, C E G)
        CHECK (starts (all[(size_t) ComposerLayer::drums], GmDrum::snare, 28.0, 32.0).size() == 16);
    }
    // OFF-BEAT SNARE: the snare only on the off eighths, never 2 and 4.
    {
        const auto all = composeLayers (typed ("OFF-BEAT SNARE, LOW BURSTS", 0, 0), spans, c);
        const auto& d = all[(size_t) ComposerLayer::drums];
        CHECK (starts (d, GmDrum::snare, 0.0, 4.0) == std::set<int> { 2, 6, 10, 14 });
        CHECK (starts (d, GmDrum::kick, 0.0, 4.0) == std::set<int> { 0, 1, 3, 7, 9, 12, 13 });
    }
    // THREES ACROSS THE BAR: power chords every three beats across the bar lines in the first half (the 4/4 kept).
    {
        const auto all = composeLayers (typed ("THREES ACROSS THE BAR", 0, 0), spans, c);
        std::set<int> strikes;   // (beats of the power chords' fifths in the first half)
        for (const auto& n : all[(size_t) ComposerLayer::guitar].notes)
            if (n.beat < 16.0 - 1.0e-6 && n.length > 0.8)
                strikes.insert (juce::roundToInt (n.beat));
        CHECK (strikes == std::set<int> { 0, 3, 6, 9, 12, 15 });
        CHECK (starts (all[(size_t) ComposerLayer::drums], GmDrum::crash, 0.0, 32.0).count (0) == 1);
    }
}

TEST_CASE ("0.124.0: the rock songs' intros and outros, their shapes", "[sections][types][rock]")
{
    const ComposerContext c;
    const auto spans = cleanSpans();   // (Am F C G a bar each, 8 bars: 32 beats; the low string A0 = 33)
    const auto typed = [] (const juce::String& section, const juce::String& name, int guitar = -1, int drums = -1)
    {
        ComposerState s;
        applySectionType (s, section, name);
        s.lane (ComposerLayer::guitar).approach = guitar;
        s.lane (ComposerLayer::drums).approach = drums;
        return s;
    };
    const auto starts = [] (const LineIdea& idea, int pitch, double from, double to)
    {
        std::set<int> out;   // (sixteenths from `from`)
        for (const auto& n : idea.notes)
            if (n.pitch == pitch && n.beat >= from - 1.0e-6 && n.beat < to - 1.0e-6)
                out.insert (juce::roundToInt ((n.beat - from) * 4.0));
        return out;
    };
    // The style says intro or outro.
    CHECK (composeLayers (typed ("Intro", "KIT HITS IN PAIRS", 0, 0), spans, c)[(size_t) ComposerLayer::drums].style.startsWith ("Intro: "));
    CHECK (composeLayers (typed ("Outro", "EVERY OTHER BAR EMPTY", 0, 0), spans, c)[(size_t) ComposerLayer::drums].style.startsWith ("Outro: "));
    // BASS RIFF WITH TOMS: the floor tom on the bass's riff; no kick until the last quarter.
    {
        const auto all = composeLayers (typed ("Intro", "BASS RIFF WITH TOMS", 0, 0), spans, c);
        const auto& d = all[(size_t) ComposerLayer::drums];
        CHECK (starts (d, GmDrum::tomFloor, 0.0, 4.0) == std::set<int> { 0, 1, 3, 4, 7, 9 });
        CHECK (starts (d, GmDrum::kick, 0.0, 24.0).empty());
        CHECK (starts (d, GmDrum::kick, 24.0, 28.0) == std::set<int> { 0, 1, 3, 4, 7, 9 });
        CHECK (starts (d, GmDrum::snare, 24.0, 28.0) == std::set<int> { 4, 12 });
    }
    // PEDAL SEESAW: eighths from the low tonic A, every other one above it; the fourth bar a burst a step under (G).
    {
        const auto all = composeLayers (typed ("Intro", "PEDAL SEESAW, DOUBLE KICK", 0, 0), spans, c);
        const auto& g = all[(size_t) ComposerLayer::guitar];
        CHECK (starts (g, 33, 0.0, 4.0) == std::set<int> { 0, 4, 8, 12 });
        CHECK (starts (g, 43, 12.0, 16.0).size() == 16);
        CHECK (starts (all[(size_t) ComposerLayer::drums], GmDrum::kick, 0.0, 4.0).size() == 16);
    }
    // GAPPED PEDAL: the low root in sixteenths but on 2 and 4, the octave on 3; the last two bars the build.
    {
        const auto all = composeLayers (typed ("Intro", "GAPPED PEDAL, BUILD INTO THE VERSE", 0, 0), spans, c);
        const auto& g = all[(size_t) ComposerLayer::guitar];
        CHECK (starts (g, 33, 0.0, 4.0) == std::set<int> { 0, 1, 2, 3, 5, 6, 7, 9, 10, 11, 13, 14, 15 });
        CHECK (starts (g, 45, 0.0, 4.0) == std::set<int> { 8 });
        const auto& d = all[(size_t) ComposerLayer::drums];
        CHECK (starts (d, GmDrum::snare, 0.0, 4.0) == std::set<int> { 8 });
        CHECK (starts (d, GmDrum::kick, 24.0, 28.0).size() == 16);
    }
    // KIT HITS IN PAIRS: the pairs on the dotted grid, then a bar of one crash.
    {
        const auto all = composeLayers (typed ("Intro", "KIT HITS IN PAIRS", 0, 0), spans, c);
        const auto& d = all[(size_t) ComposerLayer::drums];
        CHECK (starts (d, GmDrum::snare, 0.0, 4.0) == std::set<int> { 0, 1, 6, 7, 12, 13 });
        CHECK (starts (d, GmDrum::snare, 4.0, 8.0).empty());
        CHECK (starts (d, GmDrum::crash, 4.0, 8.0) == std::set<int> { 0 });
    }
    // TWO CELLS IN THREES: the keys' cell of three notes never follows the chords (the same three classes over F as over Am).
    {
        const auto all = composeLayers (typed ("Intro", "TWO CELLS IN THREES", 0, 0), spans, c);
        std::set<int> overAm, overF;
        for (const auto& n : all[(size_t) ComposerLayer::chords].notes)
            (n.beat < 4.0 ? overAm : n.beat < 8.0 ? overF : overAm).insert (n.pitch % 12);
        CHECK (overAm.size() == 3);
        CHECK (overAm == overF);
    }
    // EVERY OTHER BAR EMPTY: bar 2 silent; the last chord held a whole bar.
    {
        const auto all = composeLayers (typed ("Outro", "EVERY OTHER BAR EMPTY", 0, 0), spans, c);
        auto inBar2 = 0;
        double lastLength = 0.0;
        for (const auto& n : all[(size_t) ComposerLayer::guitar].notes)
        {
            if (n.beat >= 4.0 - 1.0e-6 && n.beat < 8.0 - 1.0e-6)
                ++inBar2;
            if (n.beat >= 28.0 - 1.0e-6)
                lastLength = juce::jmax (lastLength, n.length);
        }
        CHECK (inBar2 == 0);
        CHECK (lastLength > 3.5);
    }
    // SINGLE-NOTE BAR, CHORD BAR: the first bar single notes with the 1 empty; the second power chords from the 1.
    {
        const auto all = composeLayers (typed ("Outro", "SINGLE-NOTE BAR, CHORD BAR", 0, 0), spans, c);
        const auto& g = all[(size_t) ComposerLayer::guitar];
        CHECK (starts (g, 33, 0.0, 4.0) == std::set<int> { 2, 4, 6, 8, 10, 12, 14 });
        CHECK (starts (g, 48, 4.0, 8.0).count (0) == 1);   // (F's fifth over the low F: C3)
        const auto& d = all[(size_t) ComposerLayer::drums];
        CHECK (starts (d, GmDrum::snare, 0.0, 4.0) == std::set<int> { 8 });
        CHECK (starts (d, GmDrum::crash, 0.0, 4.0) == std::set<int> { 0, 4, 8, 12 });
    }
}

TEST_CASE ("0.139.0: the twelve verse types from the 61 songs, every lane's options a different part", "[sections][types][verse139]")
{
    const ComposerContext c;
    const auto spans = cleanSpans();   // (A minor: Am F C G, a bar each, 8 bars)
    const std::vector<juce::String> names { "BASS RIFF, HIGH NOTES RUNG", "RIFF BAR, HOOK BAR", "DRUMS, BASS, GUITAR IN TURN", "TOMS AND OCTAVE BASS",
                                            "TOM FIGURE VERSE", "SIX-SIXTEENTH CELLS", "HOLED SIXTEENTH PEDAL", "GUITAR CALLS, BASS ANSWERS",
                                            "THREE-BAR CYCLE", "THREE-BAR RIFF, KICK AND BASS ON THE BEATS", "KICK AND BASS IN UNISON", "BASS GROOVE, GUITAR SQUEALS" };
    const auto verse = sectionTypesFor ("Verse");
    REQUIRE (verse.size() == 235u);   // (0.146.0: five more after them; 0.168.0: six more; 0.181.0: fourteen more; 0.194.0: eighteen more; 0.213.0: fifteen more)
    for (size_t i = 0; i < names.size(); ++i)
    {
        CHECK (verse[14 + i].name == names[i]);
        CHECK (sectionTypeCalled (names[i])->band == SectionType::Band::verse);
        CHECK (isSectionTypeOf ("Pre-Chorus", names[i]));
    }
    const auto key = [] (const LineIdea& idea)
    {
        juce::String k;
        for (const auto& n : idea.notes)
            k << n.pitch << "@" << juce::roundToInt (n.beat * 96.0) << "/" << juce::roundToInt (n.length * 96.0) << ";";
        return k;
    };
    for (const auto& name : names)
    {
        ComposerState s;
        applySectionType (s, "Verse", name);
        REQUIRE (sectionBand (s) == SectionType::Band::verse);
        for (const auto l : composerLayers())
        {
            const auto options = sectionApproaches (s, l);
            CHECK (sectionTypeWritesLane (l, s, c) == (l != ComposerLayer::melody && l != ComposerLayer::solo && ! options.isEmpty()));
            if (options.isEmpty())
                continue;
            if (l == ComposerLayer::bass)
                CHECK (options[options.size() - 1] == "LOCKED WITH THE KICK");
            const auto choices = composerChoices (l, s, spans, c);
            REQUIRE (choices.size() == (size_t) options.size());
            std::set<juce::String> seen;
            for (const auto& idea : choices)
            {
                INFO (name << " " << composerLayerName (l) << " " << idea.style);
                CHECK (idea.notes.size() + (idea.style.containsIgnoreCase ("out") ? 1 : 0) > 0);
                seen.insert (key (idea));
            }
            INFO (name << " " << composerLayerName (l));
            CHECK (seen.size() == choices.size());
        }
        const auto all = composeLayers (s, spans, c);
        for (const auto& idea : all)
            for (const auto& n : idea.notes)
                CHECK (n.beat + n.length <= 32.0 + 1.0e-6);
    }
}

TEST_CASE ("0.139.0: the verse types' shapes", "[sections][types][verse139]")
{
    const ComposerContext c;
    const auto spans = cleanSpans();
    const auto typed = [] (const juce::String& name, int guitar = 0, int bass = 0, int keys = 0, int drums = 0)
    {
        ComposerState s;
        applySectionType (s, "Verse", name);
        s.lane (ComposerLayer::guitar).approach = guitar;
        s.lane (ComposerLayer::bass).approach = bass;
        s.lane (ComposerLayer::chords).on = true;
        s.lane (ComposerLayer::chords).approach = keys;
        s.lane (ComposerLayer::drums).approach = drums;
        return s;
    };
    const auto has = [] (const LineIdea& idea, double beat, int pitch)
    {
        return std::any_of (idea.notes.begin(), idea.notes.end(), [&] (const LineNote& n) { return std::abs (n.beat - beat) < 1.0e-6 && n.pitch == pitch; });
    };
    const auto starts = [] (const LineIdea& idea, double from, double to)
    {
        return std::count_if (idea.notes.begin(), idea.notes.end(), [&] (const LineNote& n) { return n.beat >= from - 1.0e-6 && n.beat < to - 1.0e-6; });
    };
    // BASS RIFF, HIGH NOTES RUNG: the bass in sixteenths, the guitar only up high; the kick on the bass's hits.
    {
        const auto all = composeLayers (typed ("BASS RIFF, HIGH NOTES RUNG"), spans, c);
        const auto& g = all[(size_t) ComposerLayer::guitar];
        REQUIRE_FALSE (g.notes.empty());
        for (const auto& n : g.notes)
            CHECK (n.pitch >= 55);
        const auto& b = all[(size_t) ComposerLayer::bass];
        CHECK (starts (b, 0.0, 4.0) == 12);   // (x-xxx-xxx-xx-xxx)
        const auto& d = all[(size_t) ComposerLayer::drums];
        for (const auto& n : b.notes)
            CHECK (has (d, n.beat, GmDrum::kick));
    }
    // RIFF BAR, HOOK BAR: the bass and the kick in the even bars only, the keys' hook only in the odd ones.
    {
        const auto all = composeLayers (typed ("RIFF BAR, HOOK BAR"), spans, c);
        const auto& b = all[(size_t) ComposerLayer::bass];
        const auto& k = all[(size_t) ComposerLayer::chords];
        for (int bar = 0; bar < 8; ++bar)
        {
            INFO ("bar " << bar);
            CHECK ((starts (b, bar * 4.0, bar * 4.0 + 4.0) > 0) == (bar % 2 == 0));
            CHECK ((starts (k, bar * 4.0, bar * 4.0 + 4.0) > 0) == (bar % 2 == 1));
        }
        CHECK (all[(size_t) ComposerLayer::guitar].notes.empty());   // (OUT)
    }
    // DRUMS, BASS, GUITAR IN TURN: the drums alone for two bars, the bass from the third, the guitar from the fifth.
    {
        const auto all = composeLayers (typed ("DRUMS, BASS, GUITAR IN TURN"), spans, c);
        CHECK (starts (all[(size_t) ComposerLayer::drums], 0.0, 8.0) > 0);
        CHECK (starts (all[(size_t) ComposerLayer::bass], 0.0, 8.0) == 0);
        CHECK (starts (all[(size_t) ComposerLayer::bass], 8.0, 12.0) > 0);
        CHECK (starts (all[(size_t) ComposerLayer::guitar], 0.0, 16.0) == 0);
        CHECK (starts (all[(size_t) ComposerLayer::guitar], 16.0, 20.0) > 0);
        const auto& d = all[(size_t) ComposerLayer::drums];
        CHECK_FALSE (has (d, 1.0, GmDrum::snare));
        CHECK (has (d, 25.0, GmDrum::snare));   // (the last quarter's backbeat)
    }
    // TOMS AND OCTAVE BASS: no snare before the last bar; the bass jumps the octave every other eighth.
    {
        const auto all = composeLayers (typed ("TOMS AND OCTAVE BASS"), spans, c);
        for (const auto& n : all[(size_t) ComposerLayer::drums].notes)
            if (n.pitch == GmDrum::snare)
                CHECK (n.beat >= 28.0 - 1.0e-6);
        const auto& b = all[(size_t) ComposerLayer::bass];
        REQUIRE (b.notes.size() > 2);
        CHECK (b.notes[1].pitch == b.notes[0].pitch + 12);
        CHECK (b.notes[2].pitch == b.notes[0].pitch);
    }
    // THREE-BAR CYCLE: the guitar's cell of nine and three comes round every twelve sixteenths across the bar lines; the snare
    // every six sixteenths, never on beat 2.
    {
        const auto all = composeLayers (typed ("THREE-BAR CYCLE"), spans, c);
        const auto& g = all[(size_t) ComposerLayer::guitar];
        for (int i = 0; i < 48; ++i)
        {
            const auto hit = std::any_of (g.notes.begin(), g.notes.end(), [&] (const LineNote& n) { return std::abs (n.beat - i * 0.25) < 1.0e-6; });
            CHECK (hit == (i % 12 < 9));
        }
        const auto& d = all[(size_t) ComposerLayer::drums];
        CHECK (has (d, 0.75, GmDrum::snare));
        CHECK (has (d, 2.25, GmDrum::snare));
        CHECK_FALSE (has (d, 1.0, GmDrum::snare));
    }
    // KICK AND BASS IN UNISON: the kick hit for hit with the bass, no snare for three bars; the guitar out for the first half.
    {
        const auto all = composeLayers (typed ("KICK AND BASS IN UNISON"), spans, c);
        const auto& b = all[(size_t) ComposerLayer::bass];
        const auto& d = all[(size_t) ComposerLayer::drums];
        REQUIRE_FALSE (b.notes.empty());
        for (const auto& n : b.notes)
            CHECK (has (d, n.beat, GmDrum::kick));
        for (const auto& n : d.notes)
            if (n.pitch == GmDrum::kick)
                CHECK (std::any_of (b.notes.begin(), b.notes.end(), [&] (const LineNote& x) { return std::abs (x.beat - n.beat) < 1.0e-6; }));
        CHECK (starts (d, 0.0, 12.0) == starts (b, 0.0, 12.0));   // (the kick alone)
        CHECK (starts (all[(size_t) ComposerLayer::guitar], 0.0, 16.0) == 0);
        CHECK (starts (all[(size_t) ComposerLayer::guitar], 16.0, 20.0) > 0);
    }
    // GUITAR CALLS, BASS ANSWERS: the guitar only in each bar's first three beats, the bass only in the fourth.
    {
        const auto all = composeLayers (typed ("GUITAR CALLS, BASS ANSWERS"), spans, c);
        for (const auto& n : all[(size_t) ComposerLayer::guitar].notes)
            CHECK (std::fmod (n.beat, 4.0) < 3.0 - 1.0e-6);
        for (const auto& n : all[(size_t) ComposerLayer::bass].notes)
            CHECK (std::fmod (n.beat, 4.0) >= 3.0 - 1.0e-6);
    }
    // HOLED SIXTEENTH PEDAL: the stream's two holes (the sixth and twelfth sixteenths) in the guitar and the kick.
    {
        const auto all = composeLayers (typed ("HOLED SIXTEENTH PEDAL"), spans, c);
        const auto& g = all[(size_t) ComposerLayer::guitar];
        const auto& d = all[(size_t) ComposerLayer::drums];
        for (int k = 0; k < 16; ++k)
        {
            const auto hole = k == 5 || k == 11;
            CHECK (has (g, k * 0.25, 33) != hole);
            CHECK (has (d, k * 0.25, GmDrum::kick) != hole);
        }
    }
    // SIX-SIXTEENTH CELLS: root-and-tritone dyads on the cells' third and fifth sixteenths.
    {
        const auto g = composeLayers (typed ("SIX-SIXTEENTH CELLS"), spans, c)[(size_t) ComposerLayer::guitar];
        CHECK (has (g, 0.5, 33 + 6));
        CHECK (has (g, 2.0, 33 + 6));   // (the second cell's third sixteenth: 6 + 2)
        CHECK (has (g, 1.5, 33));
    }
    // BASS GROOVE, GUITAR SQUEALS: a high held note with vibrato in the even bars, a burst at the odd bars' end.
    {
        const auto g = composeLayers (typed ("BASS GROOVE, GUITAR SQUEALS"), spans, c)[(size_t) ComposerLayer::guitar];
        CHECK (std::any_of (g.notes.begin(), g.notes.end(), [] (const LineNote& n) { return n.beat < 1.0e-6 && n.pitch >= 79 && n.effect == LineNote::Effect::vibrato; }));
        CHECK (starts (g, 6.5, 8.0) == 6);
    }
}

TEST_CASE ("0.140.0: the 23 chorus types from the 61 songs, every lane's options a different part", "[sections][types][chorus140]")
{
    const ComposerContext c;
    const auto spans = cleanSpans();   // (A minor: Am F C G, a bar each, 8 bars)
    const std::vector<juce::String> names { "DOTTED STREAM", "NEIGHBOUR TRILL WALL", "TWO RUNG CHORDS A BAR", "THREE DOTTED PUSHES", "FOUR ON THE FLOOR, DYAD RIFF",
                                            "SPLIT ON THE AND OF THREE", "TREMOLO DYADS OVER RUNG CHORDS", "DOTTED CHORDS, HIGH TREMOLO NOTE", "THE RIFF IS THE CHORUS",
                                            "HIGH TREMOLO DYAD OVER THE RIFF", "HELD CHORDS IN 3+3+2", "DOTTED PEDAL CELL", "FIXED SHAPE, CREEPING ROOT",
                                            "CHROMATIC CHORDS UNDER A FIXED TREMOLO", "HALF-NOTE CHORDS, OFF-BEAT OPEN HATS", "HIT, HOLD, BURST INTO THE NEXT",
                                            "PUSH BAR, CELL BAR", "SYNCOPATED CHORDS WITH A PUSH BAR", "THREE-SIXTEENTH CELLS AFTER A HELD ONE", "SHRINKING GROUPS",
                                            "HELD ROOTS CLIMBING, PUSHED LATE", "FALLING CELLS IN SIXES", "FOUR EIGHTHS, THEN A PUSH" };
    const auto chorus = sectionTypesFor ("Chorus");
    REQUIRE (chorus.size() == 11 + names.size() + 11 + 7 + 10 + 18 + 10 + 9 + 2 + 12 + 11 + 16 + 7 + 20 + 20 + 13);   // (0.195.0: eighteen more; 0.214.0: ten more; 0.235.0: nine more)   // (0.182.0: ten more)   // (0.169.0: seven more)   // (0.148.0: eleven more)
    for (size_t i = 0; i < names.size(); ++i)
    {
        CHECK (chorus[11 + i].name == names[i]);
        CHECK (sectionTypeCalled (names[i])->band == SectionType::Band::chorus);
        CHECK (isSectionTypeOf ("Post-Chorus", names[i]));   // (a post-chorus lists the chorus's types after its own)
    }
    const auto key = [] (const LineIdea& idea)
    {
        juce::String k;
        for (const auto& n : idea.notes)
            k << n.pitch << "@" << juce::roundToInt (n.beat * 96.0) << "/" << juce::roundToInt (n.length * 96.0) << ";";
        return k;
    };
    for (const auto& name : names)
    {
        ComposerState s;
        applySectionType (s, "Chorus", name);
        REQUIRE (sectionBand (s) == SectionType::Band::chorus);
        for (const auto l : composerLayers())
        {
            const auto options = sectionApproaches (s, l);
            if (options.isEmpty())
                continue;
            if (l == ComposerLayer::bass)
                CHECK (options[options.size() - 1] == "LOCKED WITH THE KICK");
            const auto choices = composerChoices (l, s, spans, c);
            REQUIRE (choices.size() == (size_t) options.size());
            std::set<juce::String> seen;
            for (const auto& idea : choices)
            {
                INFO (name << " " << composerLayerName (l) << " " << idea.style);
                CHECK (idea.notes.size() + (idea.style.containsIgnoreCase ("out") ? 1 : 0) > 0);
                seen.insert (key (idea));
            }
            INFO (name << " " << composerLayerName (l));
            CHECK (seen.size() == choices.size());
        }
        const auto all = composeLayers (s, spans, c);
        for (const auto& idea : all)
            for (const auto& n : idea.notes)
                CHECK (n.beat + n.length <= 32.0 + 1.0e-6);
    }
}

TEST_CASE ("0.140.0: the chorus types' shapes", "[sections][types][chorus140]")
{
    const ComposerContext c;
    const auto spans = cleanSpans();
    const auto typed = [] (const juce::String& name, int guitar = 0, int bass = 0, int drums = 0, int lead = 0)
    {
        ComposerState s;
        applySectionType (s, "Chorus", name);
        s.lane (ComposerLayer::guitar).approach = guitar;
        s.lane (ComposerLayer::bass).approach = bass;
        s.lane (ComposerLayer::drums).approach = drums;
        s.lane (ComposerLayer::lead).on = true;
        s.lane (ComposerLayer::lead).approach = lead;
        return s;
    };
    const auto starts = [] (const LineIdea& idea)
    {
        std::set<int> at;
        for (const auto& n : idea.notes)
            at.insert (juce::roundToInt (n.beat * 4.0));   // (sixteenths from the start)
        return at;
    };
    const auto has = [] (const LineIdea& idea, double beat, int pitch)
    {
        return std::any_of (idea.notes.begin(), idea.notes.end(), [&] (const LineNote& n) { return std::abs (n.beat - beat) < 1.0e-6 && n.pitch == pitch; });
    };
    // DOTTED STREAM: the guitar on 3+3+3+3+2+2; the bass on the same hits; the kick on the dotted ones.
    {
        const auto all = composeLayers (typed ("DOTTED STREAM"), spans, c);
        const auto g = starts (all[(size_t) ComposerLayer::guitar]);
        for (int k = 0; k < 16; ++k)
            CHECK ((g.count (k) > 0) == (std::string ("x--x--x--x--x-xx")[(size_t) k] == 'x'));
        CHECK (starts (all[(size_t) ComposerLayer::bass]) == g);
        const auto& d = all[(size_t) ComposerLayer::drums];
        for (const auto k : { 0, 3, 6, 10 })
            CHECK (has (d, k * 0.25, GmDrum::kick));
    }
    // NEIGHBOUR TRILL WALL: a chord on every sixteenth, the bass alternating two notes.
    {
        const auto all = composeLayers (typed ("NEIGHBOUR TRILL WALL"), spans, c);
        CHECK (starts (all[(size_t) ComposerLayer::guitar]).size() == 128u);
        const auto& b = all[(size_t) ComposerLayer::bass];
        REQUIRE (b.notes.size() > 3);
        CHECK (b.notes[0].pitch != b.notes[1].pitch);
        CHECK (b.notes[0].pitch == b.notes[2].pitch);
    }
    // SPLIT ON THE AND OF THREE: the next bar's chord pushed in on the and of 3 (Am bar 0, F next: F's root at 2.5).
    {
        const auto g = composeLayers (typed ("SPLIT ON THE AND OF THREE"), spans, c)[(size_t) ComposerLayer::guitar];
        CHECK (has (g, 0.0, 33));      // (A)
        CHECK (has (g, 2.5, 41));      // (F, pushed)
    }
    // FOUR ON THE FLOOR, DYAD RIFF: the kick on every beat, an open hat on every off-beat eighth.
    {
        const auto d = composeLayers (typed ("FOUR ON THE FLOOR, DYAD RIFF"), spans, c)[(size_t) ComposerLayer::drums];
        for (int b = 0; b < 32; ++b)
        {
            CHECK (has (d, b, GmDrum::kick));
            CHECK (has (d, b + 0.5, GmDrum::openHat));
            CHECK_FALSE (has (d, b, GmDrum::openHat));
        }
    }
    // SHRINKING GROUPS: a crash on each group's start: eighths 0, 9, 17 and 24 of every four bars.
    {
        const auto d = composeLayers (typed ("SHRINKING GROUPS"), spans, c)[(size_t) ComposerLayer::drums];
        for (const auto eighth : { 0, 9, 17, 24, 32, 41 })
            CHECK (has (d, eighth * 0.5, GmDrum::crash));
        CHECK_FALSE (has (d, 4.0, GmDrum::crash));   // (bar 2's one is inside the first group)
    }
    // HIGH TREMOLO DYAD OVER THE RIFF: the lead the same two notes the whole chorus, over every chord.
    {
        const auto l = composeLayers (typed ("HIGH TREMOLO DYAD OVER THE RIFF"), spans, c)[(size_t) ComposerLayer::lead];
        std::set<int> pitches;
        for (const auto& n : l.notes)
            pitches.insert (n.pitch);
        CHECK (pitches.size() == 2u);
        CHECK (l.notes.size() == 256u);   // (two notes on every sixteenth of eight bars)
    }
    // HIT, HOLD, BURST INTO THE NEXT: the next chord's root on the bar's last three sixteenths but one.
    {
        const auto g = composeLayers (typed ("HIT, HOLD, BURST INTO THE NEXT"), spans, c)[(size_t) ComposerLayer::guitar];
        for (const auto k : { 12, 13, 15 })
            CHECK (has (g, k * 0.25, 41));   // (F after Am)
        CHECK_FALSE (has (g, 14 * 0.25, 41));
    }
    // FIXED SHAPE, CREEPING ROOT: the arpeggio's top notes the same in every bar; only its root moves.
    {
        const auto g = composeLayers (typed ("FIXED SHAPE, CREEPING ROOT"), spans, c)[(size_t) ComposerLayer::guitar];
        std::set<int> tops;
        std::set<int> roots;
        for (const auto& n : g.notes)
        {
            const auto inBar = std::fmod (n.beat, 4.0);
            (inBar < 1.0e-6 ? roots : tops).insert (n.pitch);
        }
        CHECK (tops.size() == 3u);
        CHECK (roots.size() == 4u);   // (Am F C G)
    }
}

TEST_CASE ("0.141.0: the pre-chorus and post-chorus types from the 61 songs, every lane's options a different part", "[sections][types][round141]")
{
    const ComposerContext c;
    const auto spans = cleanSpans();   // (A minor: Am F C G, a bar each, 8 bars)
    const std::vector<juce::String> pres { "KICK OUT, LOW TREMOLO", "UNISON ROCKING RIFF", "RING & STAB UNDER CYMBAL EIGHTHS", "UNISON EIGHTHS BUILD",
                                           "TREMOLO PEDAL, THEN OCTAVE PUMP", "PAIRS IN 3+3+2, RING BAR", "OCTAVES ROCKING TO THE TRITONE" };
    const std::vector<juce::String> posts { "DOWN TO THE LOOP", "HATS AND ROOTS", "HITS ON FOUR", "UNISON CHROMATIC RUNS", "DOTTED NOTE OVER THE RIFF",
                                            "SNARE ONLY ON FOUR AND FOUR-AND" };
    const auto pre = sectionTypesFor ("Pre-Chorus");
    const auto post = sectionTypesFor ("Post-Chorus");
    for (size_t i = 0; i < pres.size(); ++i)
    {
        CHECK (pre[12 + i].name == pres[i]);
        CHECK (sectionTypeCalled (pres[i])->band == SectionType::Band::preChorus);
        CHECK_FALSE (isSectionTypeOf ("Verse", pres[i]));
    }
    for (size_t i = 0; i < posts.size(); ++i)
    {
        CHECK (post[11 + i].name == posts[i]);
        CHECK (sectionTypeCalled (posts[i])->band == SectionType::Band::interlude);
        CHECK (isSectionTypeOf ("Interlude", posts[i]));
    }
    const auto key = [] (const LineIdea& idea)
    {
        juce::String k;
        for (const auto& n : idea.notes)
            k << n.pitch << "@" << juce::roundToInt (n.beat * 96.0) << "/" << juce::roundToInt (n.length * 96.0) << ";";
        return k;
    };
    auto all = pres;
    all.insert (all.end(), posts.begin(), posts.end());
    for (const auto& name : all)
    {
        ComposerState s;
        applySectionType (s, std::find (pres.begin(), pres.end(), name) != pres.end() ? "Pre-Chorus" : "Post-Chorus", name);
        REQUIRE (s.sectionType == name);
        for (const auto l : composerLayers())
        {
            const auto options = sectionApproaches (s, l);
            CHECK (sectionTypeWritesLane (l, s, c) == (l != ComposerLayer::melody && l != ComposerLayer::solo && ! options.isEmpty()));
            if (options.isEmpty())
                continue;
            if (l == ComposerLayer::bass)
                CHECK (options[options.size() - 1] == "LOCKED WITH THE KICK");
            const auto choices = composerChoices (l, s, spans, c);
            REQUIRE (choices.size() == (size_t) options.size());
            std::set<juce::String> seen;
            for (const auto& idea : choices)
            {
                INFO (name << " " << composerLayerName (l) << " " << idea.style);
                CHECK (idea.notes.size() + (idea.style.containsIgnoreCase ("out") ? 1 : 0) > 0);
                seen.insert (key (idea));
            }
            INFO (name << " " << composerLayerName (l));
            CHECK (seen.size() == choices.size());
        }
        for (const auto& idea : composeLayers (s, spans, c))
            for (const auto& n : idea.notes)
                CHECK (n.beat + n.length <= 32.0 + 1.0e-6);
    }
}

TEST_CASE ("0.141.0: the pre-chorus and post-chorus types' shapes", "[sections][types][round141]")
{
    const ComposerContext c;
    const auto spans = cleanSpans();
    const auto typed = [] (const juce::String& section, const juce::String& name)
    {
        ComposerState s;
        applySectionType (s, section, name);
        for (const auto l : composerLayers())
            s.lane (l).approach = 0;
        return s;
    };
    const auto has = [] (const LineIdea& idea, double beat, int pitch)
    {
        return std::any_of (idea.notes.begin(), idea.notes.end(), [&] (const LineNote& n) { return std::abs (n.beat - beat) < 1.0e-6 && n.pitch == pitch; });
    };
    const auto count = [] (const LineIdea& idea, int pitch)
    {
        return std::count_if (idea.notes.begin(), idea.notes.end(), [&] (const LineNote& n) { return n.pitch == pitch; });
    };
    // KICK OUT, LOW TREMOLO: no kick at all; the guitar on every sixteenth.
    {
        const auto all = composeLayers (typed ("Pre-Chorus", "KICK OUT, LOW TREMOLO"), spans, c);
        CHECK (count (all[(size_t) ComposerLayer::drums], GmDrum::kick) == 0);
        CHECK (has (all[(size_t) ComposerLayer::guitar], 0.25, 33));
        CHECK (has (all[(size_t) ComposerLayer::guitar], 1.25, 34));   // (beat 2: a half step up)
    }
    // UNISON EIGHTHS BUILD: the kick, the snare and the floor tom on every eighth but in the last bar.
    {
        const auto d = composeLayers (typed ("Pre-Chorus", "UNISON EIGHTHS BUILD"), spans, c)[(size_t) ComposerLayer::drums];
        for (int k = 0; k < 8; ++k)
            for (const auto note : { GmDrum::kick, GmDrum::snare, GmDrum::tomFloor })
                CHECK (has (d, k * 0.5, note));
        CHECK_FALSE (has (d, 29.0, GmDrum::kick));   // (the last bar only on 1, 1-and, 4 and 4-and)
        CHECK (has (d, 30.0, GmDrum::kick) == false);
        CHECK (has (d, 31.0, GmDrum::kick));
    }
    // HITS ON FOUR: the guitar only on beat 4, the next chord (F after Am).
    {
        const auto g = composeLayers (typed ("Post-Chorus", "HITS ON FOUR"), spans, c)[(size_t) ComposerLayer::guitar];
        for (const auto& n : g.notes)
            CHECK (std::fmod (n.beat, 4.0) == Catch::Approx (3.0));
        CHECK (has (g, 3.0, 41));
    }
    // SNARE ONLY ON FOUR AND FOUR-AND: no snare but on beat 4 and its and.
    {
        const auto d = composeLayers (typed ("Post-Chorus", "SNARE ONLY ON FOUR AND FOUR-AND"), spans, c)[(size_t) ComposerLayer::drums];
        for (const auto& n : d.notes)
            if (n.pitch == GmDrum::snare)
            {
                const auto inBar = std::fmod (n.beat, 4.0);
                CHECK ((std::abs (inBar - 3.0) < 1.0e-6 || std::abs (inBar - 3.5) < 1.0e-6));
            }
        CHECK (count (d, GmDrum::snare) == 16);
    }
    // DOTTED NOTE OVER THE RIFF: the guitar every three sixteenths.
    {
        const auto g = composeLayers (typed ("Post-Chorus", "DOTTED NOTE OVER THE RIFF"), spans, c)[(size_t) ComposerLayer::guitar];
        REQUIRE (g.notes.size() > 4);
        for (size_t i = 0; i < g.notes.size(); ++i)
            CHECK (g.notes[i].beat == Catch::Approx (0.75 * (double) i));
    }
    // DOWN TO THE LOOP: the keys' one note on twelve sixteenths, then three rising.
    {
        const auto k = composeLayers (typed ("Post-Chorus", "DOWN TO THE LOOP"), spans, c)[(size_t) ComposerLayer::chords];
        REQUIRE (k.notes.size() >= 15);
        for (int i = 0; i < 12; ++i)
            CHECK (k.notes[(size_t) i].pitch == k.notes[0].pitch);
        CHECK (k.notes[12].pitch > k.notes[0].pitch);
    }
}

TEST_CASE ("0.142.0: the bridge and breakdown types from the 61 songs, every lane's options a different part", "[sections][types][round142]")
{
    const ComposerContext c;
    const auto spans = cleanSpans();   // (A minor: Am F C G, a bar each, 8 bars)
    const std::vector<juce::String> bridges { "CLEAN FIGURE, THEN DISTORTED", "TOM OSTINATO, BAND THIN", "TOMS DOUBLE THE PEDAL", "DOMINANT PEDAL BUILD",
                                              "TREMOLO CLUSTER OVER OPEN CHORDS", "PIANO AND CHOIR ALONE", "TRESILLO BOTH HALVES", "BASS ALONE, DOTTED",
                                              "RIFF ON THE FOUR, NO BACKBEAT, THEN HOME", "BASS HOLDS THE GRID, THE BAND CARVES IT", "DRUMS DROP OUT, THE BAND CARRIES" };
    const std::vector<juce::String> breakdowns { "FOUR ON THE FLOOR, NO SNARE", "OCTAVE PUMP WALL", "BASS RIFF ALONE, GHOST GROOVE JOINS",
                                                 "SEVEN-BEAT RIFF ACROSS THE BAR", "KEYS ALONE, THEN RINGING HITS" };
    const auto bridge = sectionTypesFor ("Bridge");
    const auto breakdown = sectionTypesFor ("Breakdown");
    for (size_t i = 0; i < bridges.size(); ++i)
    {
        CHECK (bridge[16 + i].name == bridges[i]);
        CHECK (sectionTypeCalled (bridges[i])->band == SectionType::Band::bridge);
    }
    for (size_t i = 0; i < breakdowns.size(); ++i)
    {
        CHECK (breakdown[14 + i].name == breakdowns[i]);
        CHECK (sectionTypeCalled (breakdowns[i])->band == SectionType::Band::breakdown);
    }
    const auto key = [] (const LineIdea& idea)
    {
        juce::String k;
        for (const auto& n : idea.notes)
            k << n.pitch << "@" << juce::roundToInt (n.beat * 96.0) << "/" << juce::roundToInt (n.length * 96.0) << ";";
        return k;
    };
    auto all = bridges;
    all.insert (all.end(), breakdowns.begin(), breakdowns.end());
    for (const auto& name : all)
    {
        ComposerState s;
        applySectionType (s, std::find (bridges.begin(), bridges.end(), name) != bridges.end() ? "Bridge" : "Breakdown", name);
        REQUIRE (s.sectionType == name);
        for (const auto l : composerLayers())
        {
            const auto options = sectionApproaches (s, l);
            CHECK (sectionTypeWritesLane (l, s, c) == (l != ComposerLayer::melody && l != ComposerLayer::solo && ! options.isEmpty()));
            if (options.isEmpty())
                continue;
            if (l == ComposerLayer::bass)
                CHECK (options[options.size() - 1] == "LOCKED WITH THE KICK");
            const auto choices = composerChoices (l, s, spans, c);
            REQUIRE (choices.size() == (size_t) options.size());
            std::set<juce::String> seen;
            for (const auto& idea : choices)
            {
                INFO (name << " " << composerLayerName (l) << " " << idea.style);
                CHECK (idea.notes.size() + (idea.style.containsIgnoreCase ("out") ? 1 : 0) > 0);
                seen.insert (key (idea));
            }
            INFO (name << " " << composerLayerName (l));
            CHECK (seen.size() == choices.size());
        }
        for (const auto& idea : composeLayers (s, spans, c))
            for (const auto& n : idea.notes)
                CHECK (n.beat + n.length <= 32.0 + 1.0e-6);
    }
}

TEST_CASE ("0.142.0: the bridge and breakdown types' shapes", "[sections][types][round142]")
{
    const ComposerContext c;
    const auto spans = cleanSpans();
    const auto typed = [] (const juce::String& section, const juce::String& name)
    {
        ComposerState s;
        applySectionType (s, section, name);
        for (const auto l : composerLayers())
            s.lane (l).approach = 0;
        return s;
    };
    const auto count = [] (const LineIdea& idea, int pitch, double from = 0.0, double to = 1.0e9)
    {
        return std::count_if (idea.notes.begin(), idea.notes.end(), [&] (const LineNote& n) { return n.pitch == pitch && n.beat >= from - 1.0e-6 && n.beat < to - 1.0e-6; });
    };
    // TOM OSTINATO, BAND THIN: no cymbals at all; the bass's three stages.
    {
        const auto all = composeLayers (typed ("Bridge", "TOM OSTINATO, BAND THIN"), spans, c);
        const auto& d = all[(size_t) ComposerLayer::drums];
        for (const auto cymbal : { GmDrum::crash, GmDrum::ride, GmDrum::closedHat, GmDrum::openHat })
            CHECK (count (d, cymbal) == 0);
        const auto& b = all[(size_t) ComposerLayer::bass];
        CHECK (std::count_if (b.notes.begin(), b.notes.end(), [] (const LineNote& n) { return n.beat < 8.0; }) == 1);   // (one root in the first two bars)
        CHECK (std::count_if (b.notes.begin(), b.notes.end(), [] (const LineNote& n) { return n.beat >= 24.0; }) == 16);   // (eighths at the end)
    }
    // CLEAN FIGURE, THEN DISTORTED: only the kick in the first half, hats from halfway.
    {
        const auto d = composeLayers (typed ("Bridge", "CLEAN FIGURE, THEN DISTORTED"), spans, c)[(size_t) ComposerLayer::drums];
        CHECK (count (d, GmDrum::kick, 0.0, 16.0) == 16);
        CHECK (count (d, GmDrum::closedHat, 0.0, 16.0) == 0);
        CHECK (count (d, GmDrum::closedHat, 16.0, 32.0) == 32);
    }
    // DOMINANT PEDAL BUILD: every guitar note on the key's fifth (E) or its neighbours in the first third.
    {
        const auto g = composeLayers (typed ("Bridge", "DOMINANT PEDAL BUILD"), spans, c)[(size_t) ComposerLayer::guitar];
        for (const auto& n : g.notes)
            if (n.beat >= 12.0)
                CHECK ((n.pitch % 12 == 4 || n.pitch % 12 == 11));   // (E, or the fifth over it in the power chords)
    }
    // OCTAVE PUMP WALL: the kick on every eighth, a crash on every beat.
    {
        const auto d = composeLayers (typed ("Breakdown", "OCTAVE PUMP WALL"), spans, c)[(size_t) ComposerLayer::drums];
        CHECK (count (d, GmDrum::kick) == 64);
        CHECK (count (d, GmDrum::crash) == 32);
    }
    // FOUR ON THE FLOOR, NO SNARE: the kick on every beat, no snare before the last bar.
    {
        const auto d = composeLayers (typed ("Breakdown", "FOUR ON THE FLOOR, NO SNARE"), spans, c)[(size_t) ComposerLayer::drums];
        CHECK (count (d, GmDrum::kick) == 32);
        CHECK (count (d, GmDrum::snare, 0.0, 28.0) == 0);
        CHECK (count (d, GmDrum::snare, 28.0) > 0);
    }
    // SEVEN-BEAT RIFF ACROSS THE BAR: the riff comes round every seven beats.
    {
        const auto g = composeLayers (typed ("Breakdown", "SEVEN-BEAT RIFF ACROSS THE BAR"), spans, c)[(size_t) ComposerLayer::guitar];
        std::set<int> at;
        for (const auto& n : g.notes)
            at.insert (juce::roundToInt (n.beat * 4.0));
        for (int i = 0; i < 28; ++i)
            CHECK (at.count (i) == at.count (i + 28));
    }
    // PIANO AND CHOIR ALONE: nothing but the keys (and a roll to end).
    {
        const auto all = composeLayers (typed ("Bridge", "PIANO AND CHOIR ALONE"), spans, c);
        CHECK (all[(size_t) ComposerLayer::guitar].notes.empty());
        CHECK (all[(size_t) ComposerLayer::bass].notes.empty());
        CHECK_FALSE (all[(size_t) ComposerLayer::chords].notes.empty());
        for (const auto& n : all[(size_t) ComposerLayer::drums].notes)
            CHECK (n.beat >= 31.0 - 1.0e-6);
    }
}

TEST_CASE ("0.143.0: the intro and outro types from the 61 songs, every lane's options a different part", "[sections][types][round143]")
{
    const ComposerContext c;
    const auto spans = cleanSpans();   // (A minor: Am F C G, a bar each, 8 bars)
    const std::vector<juce::String> intros { "HOOK KEPT, BAND BUILT UNDER IT", "RIFF GROWS FROM THE RIDE", "TOM GROOVE ALONE, THEN THE RIFF", "TOMS ON THE CELL",
                                             "PADS, THEN THE MACHINE LOOP", "HEARTBEAT KICK", "DRONE, DRUMS, THEN THE RIFF", "KEYS ALONE, THEN THE RIFF" };
    const std::vector<juce::String> outros { "UNISON LINE TO THE END", "DOTTED-EIGHTH HIT CHAIN", "UNISON CLIMB TO THE END", "THREE DOTTED PUSHES, THEN RING",
                                             "HITS AT BOTH ENDS", "CHANT OVER A PEDAL BURST", "BAND DROPS TO PADS AND PIANO", "TOM WALL UNDER THE LAST CHORD" };
    const auto intro = sectionTypesFor ("Intro");
    const auto outro = sectionTypesFor ("Outro");
    for (size_t i = 0; i < intros.size(); ++i)
    {
        CHECK (intro[15 + i].name == intros[i]);
        CHECK (sectionTypeCalled (intros[i])->band == SectionType::Band::bookend);
    }
    for (size_t i = 0; i < outros.size(); ++i)
    {
        CHECK (outro[12 + i].name == outros[i]);
        CHECK (sectionTypeCalled (outros[i])->band == SectionType::Band::bookend);
    }
    const auto key = [] (const LineIdea& idea)
    {
        juce::String k;
        for (const auto& n : idea.notes)
            k << n.pitch << "@" << juce::roundToInt (n.beat * 96.0) << "/" << juce::roundToInt (n.length * 96.0) << ";";
        return k;
    };
    auto all = intros;
    all.insert (all.end(), outros.begin(), outros.end());
    for (const auto& name : all)
    {
        ComposerState s;
        applySectionType (s, std::find (intros.begin(), intros.end(), name) != intros.end() ? "Intro" : "Outro", name);
        REQUIRE (s.sectionType == name);
        for (const auto l : composerLayers())
        {
            const auto options = sectionApproaches (s, l);
            CHECK (sectionTypeWritesLane (l, s, c) == (l != ComposerLayer::melody && l != ComposerLayer::solo && ! options.isEmpty()));
            if (options.isEmpty())
                continue;
            if (l == ComposerLayer::bass)
                CHECK (options[options.size() - 1] == "LOCKED WITH THE KICK");
            const auto choices = composerChoices (l, s, spans, c);
            REQUIRE (choices.size() == (size_t) options.size());
            std::set<juce::String> seen;
            for (const auto& idea : choices)
            {
                INFO (name << " " << composerLayerName (l) << " " << idea.style);
                CHECK (idea.notes.size() + (idea.style.containsIgnoreCase ("out") ? 1 : 0) > 0);
                seen.insert (key (idea));
            }
            INFO (name << " " << composerLayerName (l));
            CHECK (seen.size() == choices.size());
        }
        for (const auto& idea : composeLayers (s, spans, c))
            for (const auto& n : idea.notes)
                CHECK (n.beat + n.length <= 32.0 + 1.0e-6);
    }
}

TEST_CASE ("0.143.0: the intro and outro types' shapes", "[sections][types][round143]")
{
    const ComposerContext c;
    const auto spans = cleanSpans();
    const auto typed = [] (const juce::String& section, const juce::String& name)
    {
        ComposerState s;
        applySectionType (s, section, name);
        for (const auto l : composerLayers())
            s.lane (l).approach = 0;
        return s;
    };
    const auto count = [] (const LineIdea& idea, int pitch, double from = 0.0, double to = 1.0e9)
    {
        return std::count_if (idea.notes.begin(), idea.notes.end(), [&] (const LineNote& n) { return n.pitch == pitch && n.beat >= from - 1.0e-6 && n.beat < to - 1.0e-6; });
    };
    const auto notesIn = [] (const LineIdea& idea, double from, double to)
    {
        return std::count_if (idea.notes.begin(), idea.notes.end(), [&] (const LineNote& n) { return n.beat >= from - 1.0e-6 && n.beat < to - 1.0e-6; });
    };
    // HOOK KEPT, BAND BUILT UNDER IT: the keys from the start, the drums from a quarter in, the guitar only at the landing (bar 7).
    {
        const auto all = composeLayers (typed ("Intro", "HOOK KEPT, BAND BUILT UNDER IT"), spans, c);
        CHECK (notesIn (all[(size_t) ComposerLayer::chords], 0.0, 4.0) > 0);
        CHECK (notesIn (all[(size_t) ComposerLayer::drums], 0.0, 8.0) == 0);
        CHECK (notesIn (all[(size_t) ComposerLayer::drums], 8.0, 12.0) > 0);
        CHECK (notesIn (all[(size_t) ComposerLayer::guitar], 0.0, 24.0) == 0);
        CHECK (notesIn (all[(size_t) ComposerLayer::guitar], 24.0, 28.0) > 0);
    }
    // HEARTBEAT KICK: the kick on 1, the a of 1 and 3 (and its a), nothing else in the first half.
    {
        const auto d = composeLayers (typed ("Intro", "HEARTBEAT KICK"), spans, c)[(size_t) ComposerLayer::drums];
        CHECK (count (d, GmDrum::kick, 0.0, 4.0) == 4);
        CHECK (notesIn (d, 0.0, 16.0) == 16);
    }
    // PADS, THEN THE MACHINE LOOP: no drums before the last third, the pedal hat on every sixteenth after.
    {
        const auto d = composeLayers (typed ("Intro", "PADS, THEN THE MACHINE LOOP"), spans, c)[(size_t) ComposerLayer::drums];
        CHECK (notesIn (d, 0.0, 20.0) == 0);
        CHECK (count (d, GmDrum::pedalHat, 20.0, 24.0) == 16);
        CHECK (count (d, GmDrum::snare) == 0);
    }
    // DOTTED-EIGHTH HIT CHAIN: hits on the one, then every three sixteenths (4, 7, 10, 13, 16...) across the bar lines.
    {
        const auto g = composeLayers (typed ("Outro", "DOTTED-EIGHTH HIT CHAIN"), spans, c)[(size_t) ComposerLayer::guitar];
        std::set<int> at;
        for (const auto& n : g.notes)
            at.insert (juce::roundToInt (n.beat * 4.0));
        for (const auto k : { 0, 4, 7, 10, 13, 16, 19, 22 })
            CHECK (at.count (k) == 1);
        CHECK (at.count (1) == 0);
        CHECK (at.count (28) == 1);   // (the last bar's held chord)
    }
    // HITS AT BOTH ENDS: the guitar only on 1, 1-and, 4 and 4-and.
    {
        const auto g = composeLayers (typed ("Outro", "HITS AT BOTH ENDS"), spans, c)[(size_t) ComposerLayer::guitar];
        for (const auto& n : g.notes)
        {
            const auto k = juce::roundToInt (std::fmod (n.beat, 4.0) * 4.0);
            CHECK ((k == 0 || k == 2 || k == 12 || k == 14));
        }
    }
    // TOM WALL UNDER THE LAST CHORD: the kick and the floor tom on every sixteenth of the second half.
    {
        const auto d = composeLayers (typed ("Outro", "TOM WALL UNDER THE LAST CHORD"), spans, c)[(size_t) ComposerLayer::drums];
        CHECK (count (d, GmDrum::kick, 16.0, 32.0) == 64);
        CHECK (count (d, GmDrum::tomFloor, 16.0, 32.0) == 64);
    }
    // BAND DROPS TO PADS AND PIANO: the guitar and bass only in the first two bars.
    {
        const auto all = composeLayers (typed ("Outro", "BAND DROPS TO PADS AND PIANO"), spans, c);
        CHECK (notesIn (all[(size_t) ComposerLayer::guitar], 8.0, 32.0) == 0);
        CHECK (notesIn (all[(size_t) ComposerLayer::bass], 8.0, 32.0) == 0);
        CHECK (notesIn (all[(size_t) ComposerLayer::chords], 28.0, 32.0) > 0);
    }
}

TEST_CASE ("0.144.0: the 21 transitions from the 61 songs", "[sections][transitions][trans144]")
{
    const std::vector<juce::String> names { "3+3+2 PICKUP, CUT ON THREE", "DOTTED-EIGHTH FILL", "RIFF ALONE BAR", "BURST PICKUP", "SCALE RUN UP",
                                            "BAND EIGHTH RAMP", "HALF-STEP PICKUP STABS", "HELD BAR", "TREMOLO HOLD", "RIFF CUT SHORT", "TWO SILENT BARS",
                                            "DROP TO BASS AND KICK", "TOM CASCADE", "STRINGS RUN, THEN HOLD", "HIT, TWO PUSHES, SILENCE",
                                            "SNARE BURST, HIT AND HOLD", "LONG STOP, BELL COUNT-IN", "UNISON EIGHTHS BAR", "CYMBAL ROLL BAR",
                                            "GROWING CHORD", "KICK & SNARE ROLL" };
    const auto& list = sectionTransitions();
    for (size_t i = 0; i < names.size(); ++i)
        CHECK (list[14 + i].name == names[i]);
    const auto plain = withTransition (noTransition);
    for (const auto& name : names)
    {
        INFO (name);
        const auto all = withTransition (name);
        // The melody untouched, the bars before the last two as they were, nothing past the end.
        CHECK (sameNotes (all[(size_t) ComposerLayer::melody], plain[(size_t) ComposerLayer::melody]));
        bool changed = false;
        for (const auto l : bandLanes)
        {
            const auto& a = all[(size_t) l];
            const auto& b = plain[(size_t) l];
            changed = changed || ! sameNotes (a, b);
            for (const auto& n : a.notes)
                CHECK (n.beat + n.length <= 32.0 + 1.0e-6);
            std::vector<LineNote> early, earlyPlain;
            for (const auto& n : a.notes)
                if (n.beat + n.length <= 20.0 + 1.0e-6)
                    early.push_back (n);
            for (const auto& n : b.notes)
                if (n.beat + n.length <= 20.0 + 1.0e-6)
                    earlyPlain.push_back (n);
            CHECK (early.size() == earlyPlain.size());
        }
        CHECK (changed);
    }
    // TWO SILENT BARS: nothing starts in the last two bars.
    for (const auto l : bandLanes)
        checkQuietFrom (withTransition ("TWO SILENT BARS")[(size_t) l], 24.0, -1.0, 24.0);
    // RIFF CUT SHORT: nothing after the last bar's twelfth sixteenth.
    for (const auto l : bandLanes)
        checkQuietFrom (withTransition ("RIFF CUT SHORT")[(size_t) l], 31.0, -1.0, 31.0);
    // DROP TO BASS AND KICK: only kicks in the drums' last bar, the guitar and keys silent there.
    {
        const auto all = withTransition ("DROP TO BASS AND KICK");
        for (const auto& n : all[(size_t) ComposerLayer::drums].notes)
            if (n.beat >= 28.0 - 1.0e-6)
                CHECK (n.pitch == 36);
        checkQuietFrom (all[(size_t) ComposerLayer::guitar], 28.0, -1.0, 28.0);
    }
    // DOTTED-EIGHTH FILL: the snare and toms on sixteenths 4, 7, 10 and 13 of the last bar.
    {
        const auto d = withTransition ("DOTTED-EIGHTH FILL")[(size_t) ComposerLayer::drums];
        std::set<int> at;
        for (const auto& n : d.notes)
            if (n.beat >= 28.0 - 1.0e-6 && (n.pitch == 38 || n.pitch == 45))
                at.insert (juce::roundToInt ((n.beat - 28.0) * 4.0));
        CHECK (at == std::set<int> { 4, 7, 10, 13 });
    }
    // TOM CASCADE: sixteen tom hits falling high to floor.
    {
        const auto d = withTransition ("TOM CASCADE")[(size_t) ComposerLayer::drums];
        std::vector<int> toms;
        for (const auto& n : d.notes)
            if (n.beat >= 28.0 - 1.0e-6)
                toms.push_back (n.pitch);
        REQUIRE (toms.size() == 16u);
        CHECK (toms.front() == 48);
        CHECK (toms.back() == 41);
    }
    // SCALE RUN UP: the bass's last note a step under the next chord's root (A, the first chord, after G).
    {
        const auto b = withTransition ("SCALE RUN UP")[(size_t) ComposerLayer::bass];
        REQUIRE_FALSE (b.notes.empty());
        CHECK ((b.notes.back().pitch % 12 == 7));   // (G, a step under A)
        CHECK (b.notes.back().beat == Catch::Approx (31.75));
    }
}

TEST_CASE ("0.154.0: round four's 27 transitions", "[sections][transitions][trans154]")
{
    const std::vector<juce::String> names { "RISER INTO THE NEXT", "UNISON SYNCOPATED BAR", "CLAP BREAK", "DOTTED HITS, THEN A SILENT BAR",
                                            "THREE STABS AND A HOLD, TWICE", "TIMPANI ROLL", "HIT ON ONE, BASS FIGURE", "THREE BEATS OF SILENCE",
                                            "TRITONE HIT, RUNG BAR", "CHORD ON ONE, SNARE PICKUP", "GALLOP BAR, SNARE ON THE ANDS", "TWO HITS AND TOMS",
                                            "PUSHED STOP", "HELD BAR, DRUMS PICK UP", "STRINGS CLIMB, TOM ROLL", "HIT, THEN MUTED EIGHTHS IN",
                                            "DROP TO CLEAN, SNARE BUILD", "STOP, THREE-SNARE PICKUP", "HITS ON TWO AND THREE, TOMS UNDER",
                                            "TOM RUMBLE BARS", "HALF-STEP BURST BAR", "RIFF ALONE, TWO BARS", "UNISON SIXTEENTHS BAR",
                                            "SIXTEENTH SWELL, CUT SHORT", "SIX-SIXTEENTH TURNAROUND", "DROP TO KEYS AND LEAD", "CUT AT THE HALF BAR" };
    const auto& list = sectionTransitions();
    REQUIRE (list.size() == 35 + names.size() + 6 + 15 + 10 + 15 + 7 + 16 + 38 + 12 + 24 + 14);   // (0.172.0: six more; 0.186.0: fifteen more; 0.199.0: ten more)
    for (size_t i = 0; i < names.size(); ++i)
        CHECK (list[35 + i].name == names[i]);
    const auto plain = withTransition (noTransition);
    for (const auto& name : names)
    {
        INFO (name);
        const auto all = withTransition (name);
        CHECK (sameNotes (all[(size_t) ComposerLayer::melody], plain[(size_t) ComposerLayer::melody]));
        bool changed = false;
        for (const auto l : bandLanes)
        {
            const auto& a = all[(size_t) l];
            const auto& b = plain[(size_t) l];
            changed = changed || ! sameNotes (a, b);
            for (const auto& n : a.notes)
            {
                CHECK (n.beat + n.length <= 32.0 + 1.0e-6);
                CHECK (n.beat >= 0.0);
                CHECK (n.length > 0.0);
            }
            std::vector<LineNote> early, earlyPlain;
            for (const auto& n : a.notes)
                if (n.beat + n.length <= 20.0 + 1.0e-6)
                    early.push_back (n);
            for (const auto& n : b.notes)
                if (n.beat + n.length <= 20.0 + 1.0e-6)
                    earlyPlain.push_back (n);
            CHECK (early.size() == earlyPlain.size());
        }
        CHECK (changed);
    }
    const auto lastBarOf = [] (const LineIdea& idea, int pitch)
    {
        std::set<int> at;
        for (const auto& n : idea.notes)
            if (! n.keyswitch && n.beat >= 28.0 - 1.0e-6 && (pitch < 0 || n.pitch == pitch))
                at.insert (juce::roundToInt ((n.beat - 28.0) * 4.0));
        return at;
    };
    // THREE BEATS OF SILENCE / CUT AT THE HALF BAR: nothing starts in the cut.
    for (const auto l : bandLanes)
    {
        checkQuietFrom (withTransition ("THREE BEATS OF SILENCE")[(size_t) l], 29.0, -1.0, 29.0);
        checkQuietFrom (withTransition ("CUT AT THE HALF BAR")[(size_t) l], 30.0, -1.0, 30.0);
    }
    // CLAP BREAK: only claps on the beats in the last bar, the band out.
    {
        const auto all = withTransition ("CLAP BREAK");
        CHECK (lastBarOf (all[(size_t) ComposerLayer::drums], -1) == std::set<int> { 0, 4, 8, 12 });
        CHECK (lastBarOf (all[(size_t) ComposerLayer::drums], 39) == std::set<int> { 0, 4, 8, 12 });
        checkQuietFrom (all[(size_t) ComposerLayer::guitar], 28.0, -1.0, 28.0);
    }
    // UNISON SYNCOPATED BAR: the guitar on 0, 3, 6, 10 and 13.
    CHECK (lastBarOf (withTransition ("UNISON SYNCOPATED BAR")[(size_t) ComposerLayer::guitar], -1) == std::set<int> { 0, 3, 6, 10, 13 });
    // GALLOP BAR: the snare on every and.
    CHECK (lastBarOf (withTransition ("GALLOP BAR, SNARE ON THE ANDS")[(size_t) ComposerLayer::drums], 38) == std::set<int> { 2, 6, 10, 14 });
    // STOP, THREE-SNARE PICKUP: the snares on the last three sixteenths.
    CHECK (lastBarOf (withTransition ("STOP, THREE-SNARE PICKUP")[(size_t) ComposerLayer::drums], 38) == std::set<int> { 13, 14, 15 });
    // TRITONE HIT: the guitar's chord holds the tritone over its root.
    {
        const auto g = withTransition ("TRITONE HIT, RUNG BAR")[(size_t) ComposerLayer::guitar];
        std::set<int> intervals;
        int low = 127;
        for (const auto& n : g.notes)
            if (! n.keyswitch && n.beat >= 28.0 - 1.0e-6)
                low = juce::jmin (low, n.pitch);
        for (const auto& n : g.notes)
            if (! n.keyswitch && n.beat >= 28.0 - 1.0e-6)
                intervals.insert (n.pitch - low);
        CHECK (intervals == std::set<int> { 0, 6, 12 });
    }
    // PUSHED STOP: everyone's hit on the and of 4 of the bar before, nothing starting after it.
    {
        const auto g = withTransition ("PUSHED STOP")[(size_t) ComposerLayer::guitar];
        REQUIRE_FALSE (g.notes.empty());
        CHECK (g.notes.back().beat == Catch::Approx (27.5));
    }
    // HIT ON ONE, BASS FIGURE: the bass's last note a step under the next chord's root (A after G).
    {
        const auto b = withTransition ("HIT ON ONE, BASS FIGURE")[(size_t) ComposerLayer::bass];
        REQUIRE_FALSE (b.notes.empty());
        CHECK (b.notes.back().pitch % 12 == 7);
    }
    // DROP TO KEYS AND LEAD: the keys as they were, the guitar, bass and drums out in the last bar.
    {
        const auto all = withTransition ("DROP TO KEYS AND LEAD");
        const auto sorted = [] (LineIdea idea)   // (every transition sorts its lanes by time: the order can differ)
        {
            std::stable_sort (idea.notes.begin(), idea.notes.end(), [] (const LineNote& a, const LineNote& b)
                              { return std::tie (a.beat, a.pitch) < std::tie (b.beat, b.pitch); });
            return idea;
        };
        CHECK (sameNotes (sorted (all[(size_t) ComposerLayer::chords]), sorted (plain[(size_t) ComposerLayer::chords])));
        for (const auto l : { ComposerLayer::guitar, ComposerLayer::bass, ComposerLayer::drums })
            checkQuietFrom (all[(size_t) l], 28.0, -1.0, 28.0);
    }
    // RIFF ALONE, TWO BARS: the guitar as it was, the rest quiet for two bars.
    {
        const auto all = withTransition ("RIFF ALONE, TWO BARS");
        auto a = all[(size_t) ComposerLayer::guitar], b = plain[(size_t) ComposerLayer::guitar];
        for (auto* idea : { &a, &b })
            std::stable_sort (idea->notes.begin(), idea->notes.end(), [] (const LineNote& x, const LineNote& y)
                              { return std::tie (x.beat, x.pitch) < std::tie (y.beat, y.pitch); });
        CHECK (sameNotes (a, b));
        checkQuietFrom (all[(size_t) ComposerLayer::bass], 24.0, -1.0, 24.0);
    }
}

TEST_CASE ("0.145.0: the drums and keys options from the 61 songs under every named section type", "[sections][types][extras145]")
{
    const ComposerContext c;
    const auto spans = cleanSpans();   // (A minor: Am F C G, a bar each, 8 bars)
    const auto drums = extraApproaches (ComposerLayer::drums);
    const auto keys = extraApproaches (ComposerLayer::chords);
    CHECK (drums.size() == 9 + 11 + 12 + 7 + 7 + 11 + 1 + 10 + 20 + 11 + 16 + 25 + 8 + 20 + 10);   // (0.298.0: 20 more)   // (0.259.0: 25 more)   // (0.218.0: twenty more)   // (0.199.0: ten more)   // (0.195.0: one more)   // (0.193.0: eleven more)   // (0.186.0: seven more)   // (0.172.0: seven more)   // (0.155.0: eleven more drums, fifteen more keys)
    CHECK (keys.size() == 5 + 15 + 12 + 2 + 6 + 5 + 1 + 8 + 9 + 9 + 13 + 3 + 1 + 6);   // (0.298.0: one more)   // (0.259.0: 13 more)   // (0.218.0: eight more)   // (0.199.0: one more)   // (0.193.0: five more)   // (0.186.0: six more)
    CHECK (extraApproaches (ComposerLayer::guitar).size() == 27 + 12 + 3 + 2 + 46 + 7 + 7 + 11 + 5 + 2 + 4);   // (0.298.0: two more)   // (0.259.0: 11 more)   // (0.217.0: 46 more)   // (0.193.0: two more)   // (0.186.0: three more)   // (0.172.0: twelve more)   // (0.158.0: round four's riff kinds; 0.159.0: 21 more)
    CHECK (extraApproaches (ComposerLayer::bass).size() == 8 + 2 + 4 + 6 + 2 + 3 + 11 + 2 + 4 + 3);   // (0.298.0: four more)   // (0.259.0: 11 more)   // (0.218.0: six more)   // (0.193.0: four more)   // (0.160.0: in front of LOCKED WITH THE KICK; 0.186.0: two more)

    // Under STANDARD (no named type) nothing is added.
    {
        ComposerState s;
        CHECK (sectionApproaches (s, ComposerLayer::drums) == baseSectionApproaches (s, ComposerLayer::drums));
    }

    const auto key = [] (const LineIdea& idea)
    {
        juce::String k;
        for (const auto& n : idea.notes)
            k << n.pitch << "@" << juce::roundToInt (n.beat * 96.0) << ";";
        return k;
    };
    for (const auto& [section, type] : std::vector<std::pair<juce::String, juce::String>> { { "Chorus", "DRIVING" }, { "Verse", "CLEAN VERSE" },
                                                                                            { "Bridge", "HALF-TIME MELODIC" } })
    {
        ComposerState s;
        applySectionType (s, section, type);
        REQUIRE (s.sectionType == type);
        for (const auto l : { ComposerLayer::drums, ComposerLayer::chords })
        {
            const auto base = baseSectionApproaches (s, l);
            const auto all = sectionApproaches (s, l);
            REQUIRE (! base.isEmpty());
            const auto& extras = l == ComposerLayer::drums ? drums : keys;
            int added = 0;
            for (const auto& x : extras)
                added += base.contains (x) ? 0 : 1;   // (one the type already has stays its own)
            CHECK (all.size() == base.size() + added);
            for (int i = 0; i < base.size(); ++i)
                CHECK (all[i] == base[i]);   // (the type's own first: songs keep their choices)
            std::set<juce::String> seen;
            for (int i = base.size(); i < all.size(); ++i)
            {
                auto t = s;
                t.lane (l).approach = i;
                const auto idea = composeLayers (t, spans, c)[(size_t) l];
                INFO (type << " " << all[i]);
                CHECK (extras.contains (all[i]));
                CHECK (idea.style == all[i].toLowerCase());
                CHECK (! idea.notes.empty());
                CHECK (seen.insert (key (idea)).second);
                for (const auto& n : idea.notes)
                    CHECK (n.beat < 32.0 - 1.0e-6);
            }
        }
    }

    // The punk beat: the snare on every off-beat eighth; the bass LOCKED WITH THE KICK follows the new drums.
    ComposerState s;
    applySectionType (s, "Chorus", "DRIVING");
    const auto base = baseSectionApproaches (s, ComposerLayer::drums);
    s.lane (ComposerLayer::drums).approach = base.size();   // DOUBLE-TIME PUNK BEAT
    s.lane (ComposerLayer::bass).approach = sectionApproaches (s, ComposerLayer::bass).size() - 1;
    const auto layers = composeLayers (s, spans, c);
    const auto& beat = layers[(size_t) ComposerLayer::drums];
    std::set<int> snares, kicks;
    for (const auto& n : beat.notes)
    {
        const auto step = juce::roundToInt (std::fmod (n.beat, 4.0) * 4.0);
        if (n.pitch == GmDrum::snare)
            snares.insert (step);
        if (n.pitch == GmDrum::kick)
            kicks.insert (juce::roundToInt (n.beat * 4.0));
    }
    CHECK (snares == std::set<int> { 2, 6, 10, 14 });
    const auto& bass = layers[(size_t) ComposerLayer::bass];
    REQUIRE (! bass.notes.empty());
    for (const auto& n : bass.notes)
        CHECK (kicks.count (juce::roundToInt (n.beat * 4.0)) == 1);
}

TEST_CASE ("0.155.0: round four's drums and keys options", "[sections][types][extras155]")
{
    const ComposerContext c;
    const auto spans = cleanSpans();   // (A minor: Am F C G, a bar each, 8 bars)
    ComposerState s;
    applySectionType (s, "Chorus", "DRIVING");
    const auto play = [&] (ComposerLayer l, const juce::String& name)
    {
        auto t = s;
        const auto all = sectionApproaches (t, l);
        REQUIRE (all.contains (name));
        t.lane (l).approach = all.indexOf (name);
        return composeLayers (t, spans, c)[(size_t) l];
    };
    const auto stepsOf = [] (const LineIdea& idea, int pitch, int bar)
    {
        std::set<int> at;
        for (const auto& n : idea.notes)
            if (n.pitch == pitch && n.beat >= bar * 4.0 - 1.0e-6 && n.beat < bar * 4.0 + 4.0 - 1.0e-6)
                at.insert (juce::roundToInt ((n.beat - bar * 4.0) * 4.0));
        return at;
    };
    // FOUR ON THE FLOOR, CRASH ON TWO THREE FOUR.
    {
        const auto d = play (ComposerLayer::drums, "FOUR ON THE FLOOR, CRASH ON TWO THREE FOUR");
        CHECK (stepsOf (d, GmDrum::kick, 1) == std::set<int> { 0, 4, 8, 12 });
        CHECK (stepsOf (d, GmDrum::crash, 1) == std::set<int> { 4, 8, 12 });
    }
    // OFF-SIXTEENTH SNARE: the snare on 3, 11 and 14.
    CHECK (stepsOf (play (ComposerLayer::drums, "OFF-SIXTEENTH SNARE"), GmDrum::snare, 2) == std::set<int> { 3, 11, 14 });
    // CRASH QUARTERS BUILD: every fourth bar the snare on every eighth.
    {
        const auto d = play (ComposerLayer::drums, "CRASH QUARTERS BUILD");
        CHECK (stepsOf (d, GmDrum::snare, 3) == std::set<int> { 0, 2, 4, 6, 8, 10, 12, 14 });
        CHECK (stepsOf (d, GmDrum::snare, 2) == std::set<int> { 4, 12 });
    }
    // SOFT SNARE QUARTERS: no cymbals.
    for (const auto& n : play (ComposerLayer::drums, "SOFT SNARE QUARTERS").notes)
        CHECK ((n.pitch == GmDrum::kick || n.pitch == GmDrum::snare));
    // FIXED HIGH DYAD / TRIAD ARPEGGIO: the same notes over every chord.
    for (const auto* name : { "FIXED HIGH DYAD IN SIXTEENTHS", "TRIAD ARPEGGIO IN SIXTEENTHS", "ONE-NOTE SIXTEENTH LOOP" })
    {
        INFO (name);
        std::set<int> pitches;
        for (const auto& n : play (ComposerLayer::chords, name).notes)
            pitches.insert (n.pitch);
        CHECK (pitches.size() <= 3u);
        for (const auto p : pitches)
            CHECK ((p % 12 == 9 || p % 12 == 0 || p % 12 == 4));   // (A minor's triad)
    }
    // HIGH STAB ON TWO AND FOUR: only on 2 and 4.
    for (const auto& n : play (ComposerLayer::chords, "HIGH STAB ON TWO AND FOUR").notes)
    {
        const auto step = juce::roundToInt (std::fmod (n.beat, 4.0) * 4.0);
        CHECK ((step == 4 || step == 12));
    }
    // CHOIR STABS ON THE DOTTED GRID: every three sixteenths.
    for (const auto& n : play (ComposerLayer::chords, "CHOIR STABS ON THE DOTTED GRID").notes)
        CHECK (juce::roundToInt (std::fmod (n.beat, 4.0) * 4.0) % 3 == 0);
}

TEST_CASE ("0.146.0: the guitar ideas as verse types, every lane's options a different part", "[sections][types][guitar146]")
{
    const ComposerContext c;
    const auto spans = cleanSpans();   // (A minor: Am F C G, a bar each, 8 bars; the guitar's low A 33)
    const std::vector<juce::String> names { "OCTAVE-JUMP PEDAL", "PEDAL 7+3+3+3", "DRIVEN ARPEGGIO", "CHUG PAIRS, HIGH PINGS", "MUTED PEDAL, ACCENTS IN THREES" };
    const auto verse = sectionTypesFor ("Verse");
    REQUIRE (verse.size() == 235u);   // (0.168.0: six more; 0.181.0: fourteen more; 0.194.0: eighteen more; 0.213.0: fifteen more)
    const auto key = [] (const LineIdea& idea)
    {
        juce::String k;
        for (const auto& n : idea.notes)
            k << n.pitch << "@" << juce::roundToInt (n.beat * 96.0) << "/" << juce::roundToInt (n.length * 96.0) << ";";
        return k;
    };
    for (size_t i = 0; i < names.size(); ++i)
    {
        INFO (names[i]);
        CHECK (verse[26 + i].name == names[i]);
        CHECK (sectionTypeCalled (names[i])->band == SectionType::Band::verse);
        ComposerState s;
        applySectionType (s, "Verse", names[i]);
        REQUIRE (s.sectionType == names[i]);
        for (const auto l : composerLayers())
        {
            const auto options = baseSectionApproaches (s, l);
            CHECK (sectionTypeWritesLane (l, s, c) == (l != ComposerLayer::melody && l != ComposerLayer::solo && l != ComposerLayer::lead && l != ComposerLayer::clean && l != ComposerLayer::acoustic));
            if (options.isEmpty())
                continue;
            if (l == ComposerLayer::bass)
                CHECK (options[options.size() - 1] == "LOCKED WITH THE KICK");
            const auto choices = composerChoices (l, s, spans, c);
            REQUIRE (choices.size() == (size_t) sectionApproaches (s, l).size());
            std::set<juce::String> seen;
            for (size_t o = 0; o < choices.size(); ++o)
            {
                INFO (composerLayerName (l) << " " << o);
                CHECK (seen.insert (key (choices[o])).second);
                if (! (l == ComposerLayer::chords && o == 0))
                    CHECK (! choices[o].notes.empty());
            }
        }
    }

    const auto layersOf = [&] (const juce::String& type, int guitar, int bass, int drums)
    {
        ComposerState s;
        applySectionType (s, "Verse", type);
        s.lane (ComposerLayer::guitar).approach = guitar;
        s.lane (ComposerLayer::bass).approach = bass;
        s.lane (ComposerLayer::drums).approach = drums;
        return composeLayers (s, spans, c);
    };
    const auto at = [] (const LineIdea& idea, double beat)
    {
        std::vector<int> pitches;
        for (const auto& n : idea.notes)
            if (std::abs (n.beat - beat) < 1.0e-6 && ! n.keyswitch)
                pitches.push_back (n.pitch);
        std::sort (pitches.begin(), pitches.end());
        return pitches;
    };
    // OCTAVE-JUMP PEDAL: the root, its octave on the 4th and 11th sixteenths, the half step over it on the 6th; nothing on the 7th.
    {
        const auto layers = layersOf ("OCTAVE-JUMP PEDAL", 0, 0, 0);
        const auto& g = layers[(size_t) ComposerLayer::guitar];
        CHECK (at (g, 0.0) == std::vector<int> { 33 });
        CHECK (at (g, 0.75) == std::vector<int> { 45 });
        CHECK (at (g, 1.25) == std::vector<int> { 46 });
        CHECK (at (g, 1.5).empty());
        CHECK (at (g, 2.5) == std::vector<int> { 45 });
    }
    // PEDAL 7+3+3+3: a power chord opening each group, moving a scale step each time; the muted root between.
    {
        const auto layers = layersOf ("PEDAL 7+3+3+3", 0, 0, 0);
        const auto& g = layers[(size_t) ComposerLayer::guitar];
        CHECK (at (g, 0.0) == std::vector<int> { 33, 40 });
        CHECK (at (g, 0.25) == std::vector<int> { 33 });
        CHECK (at (g, 2.0) == std::vector<int> { 35, 42 });   // (B: A minor's next scale step)
        CHECK (at (g, 2.75) == std::vector<int> { 36, 43 });
        CHECK (at (g, 3.5) == std::vector<int> { 38, 45 });
        CHECK (at (g, 1.75).empty());
        const auto one = layersOf ("PEDAL 7+3+3+3", 1, 0, 0);
        CHECK (at (one[(size_t) ComposerLayer::guitar], 2.0) == std::vector<int> { 33, 40 });
    }
    // DRIVEN ARPEGGIO: one note an eighth, root fifth octave tenth twelfth tenth octave fifth (minor: b3); the bass on 3+3+2.
    {
        const auto layers = layersOf ("DRIVEN ARPEGGIO", 0, 0, 0);
        const auto& g = layers[(size_t) ComposerLayer::guitar];
        const int order[] { 0, 7, 12, 15, 19, 15, 12, 7 };
        for (int k = 0; k < 8; ++k)
            CHECK (at (g, k * 0.5) == std::vector<int> { 33 + order[k] });
        const auto& b = layers[(size_t) ComposerLayer::bass];
        std::set<int> starts;
        for (const auto& n : b.notes)
            if (n.beat < 4.0)
                starts.insert (juce::roundToInt (n.beat * 4.0));
        CHECK (starts == std::set<int> { 0, 6, 12 });
    }
    // CHUG PAIRS, HIGH PINGS: the pairs low, the pings three octaves up; CHUG PAIRS ONLY without them.
    {
        const auto layers = layersOf ("CHUG PAIRS, HIGH PINGS", 0, 0, 0);
        const auto& g = layers[(size_t) ComposerLayer::guitar];
        CHECK (at (g, 0.0) == std::vector<int> { 33 });
        CHECK (at (g, 0.25) == std::vector<int> { 33 });
        CHECK (at (g, 0.5).empty());
        CHECK (at (g, 2.5) == std::vector<int> { 69 });
        CHECK (at (g, 3.5) == std::vector<int> { 76 });
        const auto only = layersOf ("CHUG PAIRS, HIGH PINGS", 1, 0, 0);
        for (const auto& n : only[(size_t) ComposerLayer::guitar].notes)
            CHECK (n.pitch < 60);
    }
    // MUTED PEDAL, ACCENTS IN THREES: six dyads a bar on 3+3+2+3+3+2, the muted pedal between.
    {
        const auto layers = layersOf ("MUTED PEDAL, ACCENTS IN THREES", 0, 0, 0);
        const auto& g = layers[(size_t) ComposerLayer::guitar];
        for (const auto k : { 0, 3, 6, 8, 11, 14 })
            CHECK (at (g, k * 0.25) == std::vector<int> { 33, 40 });
        for (const auto k : { 1, 2, 4, 5, 7, 9 })
            CHECK (at (g, k * 0.25) == std::vector<int> { 33 });
        // over the key's root: in the F bar the pedal stays on A, the accents on F
        const auto onKey = layersOf ("MUTED PEDAL, ACCENTS IN THREES", 1, 0, 0);
        CHECK (at (onKey[(size_t) ComposerLayer::guitar], 4.25) == std::vector<int> { 33 });
        CHECK (at (onKey[(size_t) ComposerLayer::guitar], 4.0) == std::vector<int> { 41, 48 });
    }
    // The bass LOCKED WITH THE KICK follows KICK WITH THE CHUG PAIRS.
    {
        ComposerState s;
        applySectionType (s, "Verse", "CHUG PAIRS, HIGH PINGS");
        s.lane (ComposerLayer::drums).approach = 0;
        s.lane (ComposerLayer::bass).approach = sectionApproaches (s, ComposerLayer::bass).size() - 1;
        const auto layers = composeLayers (s, spans, c);
        std::set<int> kicks;
        for (const auto& n : layers[(size_t) ComposerLayer::drums].notes)
            if (n.pitch == GmDrum::kick)
                kicks.insert (juce::roundToInt (n.beat * 4.0));
        CHECK (kicks.count (1) == 1);   // (the pair's second chug)
        const auto& bass = layers[(size_t) ComposerLayer::bass];
        REQUIRE (! bass.notes.empty());
        for (const auto& n : bass.notes)
            CHECK (kicks.count (juce::roundToInt (n.beat * 4.0)) == 1);
    }
}

TEST_CASE ("0.147.0: round four's verse types, every lane's options a different part", "[sections][types][verse147]")
{
    const ComposerContext c;
    const auto spans = cleanSpans();   // (A minor: Am F C G, a bar each, 8 bars; the guitar's low A 33)
    const std::vector<juce::String> names { "HOOK OVER THE BEAT, GUITARS OUT", "SEQUENCER VERSE, NO KIT", "HALF-STEP DROP PAIRS",
                                            "TOM BURST WITH THE CELL, THEN SILENCE", "TWO-NOTE SEESAW IN EIGHTHS", "OFF-BEAT STABS WITH THE SNARE",
                                            "TRILL HOOK OVER HATS", "HELD CHORD A BAR, TWO HITS EVERY FOURTH", "STRINGS ALONE VERSE",
                                            "TREMOLO LINE IN GROUPS", "RIFF BARS AND THIN BARS IN TURN" };
    const auto verse = sectionTypesFor ("Verse");
    REQUIRE (verse.size() == 235u);   // (0.168.0: six more; 0.181.0: fourteen more; 0.194.0: eighteen more; 0.213.0: fifteen more)
    const auto key = [] (const LineIdea& idea)
    {
        juce::String k;
        for (const auto& n : idea.notes)
            k << n.pitch << "@" << juce::roundToInt (n.beat * 96.0) << "/" << juce::roundToInt (n.length * 96.0) << ";";
        return k;
    };
    for (size_t i = 0; i < names.size(); ++i)
    {
        INFO (names[i]);
        CHECK (verse[31 + i].name == names[i]);
        CHECK (sectionTypeCalled (names[i])->band == SectionType::Band::verse);
        CHECK (isSectionTypeOf ("Pre-Chorus", names[i]));
        ComposerState s;
        applySectionType (s, "Verse", names[i]);
        REQUIRE (s.sectionType == names[i]);
        for (const auto l : composerLayers())
        {
            const auto options = baseSectionApproaches (s, l);
            CHECK (sectionTypeWritesLane (l, s, c) == (l != ComposerLayer::melody && l != ComposerLayer::solo && l != ComposerLayer::lead && l != ComposerLayer::clean && l != ComposerLayer::acoustic));
            if (options.isEmpty())
                continue;
            if (l == ComposerLayer::bass)
                CHECK (options[options.size() - 1] == "LOCKED WITH THE KICK");
            const auto choices = composerChoices (l, s, spans, c);
            REQUIRE (choices.size() == (size_t) sectionApproaches (s, l).size());
            std::set<juce::String> seen;
            for (size_t o = 0; o < choices.size(); ++o)
            {
                INFO (composerLayerName (l) << " " << o << " " << sectionApproaches (s, l)[(int) o]);
                CHECK (seen.insert (key (choices[o])).second);
                const auto name = sectionApproaches (s, l)[(int) o];
                if (name != "OUT" && name != "SILENT")
                    CHECK (! choices[o].notes.empty());
                for (const auto& n : choices[o].notes)
                    CHECK (n.beat < 32.0 - 1.0e-6);
            }
        }
    }

    const auto layersOf = [&] (const juce::String& type, int guitar, int bass, int drums, int keys = 0)
    {
        ComposerState s;
        applySectionType (s, "Verse", type);
        s.lane (ComposerLayer::guitar).approach = guitar;
        s.lane (ComposerLayer::bass).approach = bass;
        s.lane (ComposerLayer::drums).approach = drums;
        s.lane (ComposerLayer::chords).approach = keys;
        return composeLayers (s, spans, c);
    };
    const auto at = [] (const LineIdea& idea, double beat)
    {
        std::vector<int> pitches;
        for (const auto& n : idea.notes)
            if (std::abs (n.beat - beat) < 1.0e-6 && ! n.keyswitch)
                pitches.push_back (n.pitch);
        std::sort (pitches.begin(), pitches.end());
        return pitches;
    };
    // HALF-STEP DROP PAIRS: the chord a half step above, then the root, on 1, the a of 2 and 4.
    {
        const auto layers = layersOf ("HALF-STEP DROP PAIRS", 0, 0, 0);
        const auto& g = layers[(size_t) ComposerLayer::guitar];
        CHECK (at (g, 0.0) == std::vector<int> { 34, 41 });
        CHECK (at (g, 0.25) == std::vector<int> { 33, 40 });
        CHECK (at (g, 1.5) == std::vector<int> { 34, 41 });
        CHECK (at (g, 3.0) == std::vector<int> { 34, 41 });
        CHECK (at (g, 0.5).empty());
    }
    // HOOK OVER THE BEAT: the guitar out, the keys' root and fifth in eighths over every chord.
    {
        const auto layers = layersOf ("HOOK OVER THE BEAT, GUITARS OUT", 0, 0, 0, 0);
        CHECK (layers[(size_t) ComposerLayer::guitar].notes.empty());
        const auto& k = layers[(size_t) ComposerLayer::chords];
        CHECK (at (k, 0.0) == std::vector<int> { 69 });
        CHECK (at (k, 0.5) == std::vector<int> { 76 });
        CHECK (at (k, 4.0) == std::vector<int> { 69 });   // (over F too)
    }
    // TREMOLO LINE IN GROUPS: 4, 3, 3, 6 sixteenths on the root, the third, the fifth, the third.
    {
        const auto layers = layersOf ("TREMOLO LINE IN GROUPS", 0, 0, 0);
        const auto& g = layers[(size_t) ComposerLayer::guitar];
        CHECK (at (g, 0.75) == std::vector<int> { 45 });
        CHECK (at (g, 1.0) == std::vector<int> { 48 });
        CHECK (at (g, 1.75) == std::vector<int> { 52 });
        CHECK (at (g, 2.5) == std::vector<int> { 48 });
    }
    // TOM BURST WITH THE CELL: the toms under the cell's bar, nothing in the next; no kick, snare or cymbal.
    {
        const auto layers = layersOf ("TOM BURST WITH THE CELL, THEN SILENCE", 0, 0, 0);
        for (const auto& n : layers[(size_t) ComposerLayer::drums].notes)
        {
            CHECK (n.pitch != GmDrum::kick);
            CHECK (n.pitch != GmDrum::snare);
            CHECK (std::fmod (n.beat, 8.0) < 4.0);
        }
        for (const auto& n : layers[(size_t) ComposerLayer::guitar].notes)
            CHECK (std::fmod (n.beat, 8.0) < 4.0);
    }
}

TEST_CASE ("0.148.0: round four's chorus types, every lane's options a different part", "[sections][types][chorus148]")
{
    const ComposerContext c;
    const auto spans = cleanSpans();   // (A minor: Am F C G, a bar each, 8 bars; the guitar's low A 33)
    const std::vector<juce::String> names { "ACOUSTIC STRUM CHORUS", "BURST & HOLD, THEN A CARPET IN 3+2+3", "BREAKBEAT UNDER HELD CHORDS", "STOMP IN 3+3+2",
                                            "FALLING PUSHED CHORDS", "HITS, THEN A WALL THE BASS LEAVES", "RING THE ONE, RUN THE REST",
                                            "BASS SIXTEENTHS, GUITARS OUT", "THREE CHORDS, THEN A HELD BAR", "HELD CHORD WITH A RINGING TOP, BUSY KICK",
                                            "CHANGES ON THREE" };
    const auto chorus = sectionTypesFor ("Chorus");
    REQUIRE (chorus.size() == 200u);   // (0.182.0: ten more; 0.214.0: ten more)   // (0.169.0: seven more; 0.195.0: eighteen more)
    const auto key = [] (const LineIdea& idea)
    {
        juce::String k;
        for (const auto& n : idea.notes)
            k << n.pitch << "@" << juce::roundToInt (n.beat * 96.0) << "/" << juce::roundToInt (n.length * 96.0) << ";";
        return k;
    };
    for (size_t i = 0; i < names.size(); ++i)
    {
        INFO (names[i]);
        CHECK (chorus[34 + i].name == names[i]);
        CHECK (sectionTypeCalled (names[i])->band == SectionType::Band::chorus);
        ComposerState s;
        applySectionType (s, "Chorus", names[i]);
        REQUIRE (s.sectionType == names[i]);
        for (const auto l : composerLayers())
        {
            const auto options = baseSectionApproaches (s, l);
            CHECK (sectionTypeWritesLane (l, s, c) == (l != ComposerLayer::melody && l != ComposerLayer::solo && l != ComposerLayer::lead && l != ComposerLayer::clean && l != ComposerLayer::acoustic));
            if (options.isEmpty())
                continue;
            if (l == ComposerLayer::bass)
                CHECK (options[options.size() - 1] == "LOCKED WITH THE KICK");
            const auto choices = composerChoices (l, s, spans, c);
            REQUIRE (choices.size() == (size_t) sectionApproaches (s, l).size());
            std::set<juce::String> seen;
            for (size_t o = 0; o < choices.size(); ++o)
            {
                const auto name = sectionApproaches (s, l)[(int) o];
                INFO (composerLayerName (l) << " " << name);
                CHECK (seen.insert (key (choices[o])).second);
                if (name != "OUT" && name != "SILENT" && name != "NO DRUMS")
                    CHECK (! choices[o].notes.empty());
                for (const auto& n : choices[o].notes)
                    CHECK (n.beat < 32.0 - 1.0e-6);
            }
        }
    }
    const auto layersOf = [&] (const juce::String& type, int guitar, int drums)
    {
        ComposerState s;
        applySectionType (s, "Chorus", type);
        s.lane (ComposerLayer::guitar).approach = guitar;
        s.lane (ComposerLayer::drums).approach = drums;
        return composeLayers (s, spans, c);
    };
    const auto at = [] (const LineIdea& idea, double beat)
    {
        std::vector<int> pitches;
        for (const auto& n : idea.notes)
            if (std::abs (n.beat - beat) < 1.0e-6 && ! n.keyswitch)
                pitches.push_back (n.pitch);
        std::sort (pitches.begin(), pitches.end());
        return pitches;
    };
    // FALLING PUSHED CHORDS: two root chugs, then G, F, E on the ands of 2, 3 and 4 (A minor's steps down).
    {
        const auto layers = layersOf ("FALLING PUSHED CHORDS", 0, 0);
        const auto& g = layers[(size_t) ComposerLayer::guitar];
        CHECK (at (g, 0.0) == std::vector<int> { 33 });
        CHECK (at (g, 0.5) == std::vector<int> { 33 });
        CHECK (at (g, 1.5) == std::vector<int> { 43, 50 });
        CHECK (at (g, 2.5) == std::vector<int> { 41, 48 });
        CHECK (at (g, 3.5) == std::vector<int> { 40, 47 });
    }
    // STOMP IN 3+3+2: the kick and floor tom together on 1, the a of 1, 3 and the a of 3.
    {
        const auto layers = layersOf ("STOMP IN 3+3+2", 0, 0);
        std::set<int> kicks, toms;
        for (const auto& n : layers[(size_t) ComposerLayer::drums].notes)
            if (n.beat < 4.0)
            {
                if (n.pitch == GmDrum::kick) kicks.insert (juce::roundToInt (n.beat * 4.0));
                if (n.pitch == GmDrum::tomFloor) toms.insert (juce::roundToInt (n.beat * 4.0));
            }
        CHECK (kicks == std::set<int> { 0, 3, 8, 11 });
        CHECK (toms == kicks);
    }
    // CHANGES ON THREE: the second bar's first half still the first bar's chord, its second half F.
    {
        const auto layers = layersOf ("CHANGES ON THREE", 0, 0);
        const auto& g = layers[(size_t) ComposerLayer::guitar];
        CHECK (at (g, 4.0) == std::vector<int> { 33, 40 });
        CHECK (at (g, 6.0) == std::vector<int> { 41, 48 });
    }
    // ACOUSTIC STRUM CHORUS with NO DRUMS: no drum notes at all.
    CHECK (layersOf ("ACOUSTIC STRUM CHORUS", 0, 0)[(size_t) ComposerLayer::drums].notes.empty());
}

TEST_CASE ("0.149.0: round four's pre-chorus and post-chorus types, every lane's options a different part", "[sections][types][pre149]")
{
    const ComposerContext c;
    const auto spans = cleanSpans();   // (A minor: Am F C G, a bar each, 8 bars; the guitar's low A 33)
    const std::vector<juce::String> pres { "STOP BARS IN TURN WITH THE RIFF", "MARCHING SNARE OVER HELD CHORDS", "DRUMS OUT, KEYS PULSE AND PUSHES",
                                           "SIXTEENTH ROOTS STEPPING DOWN", "SIDESTICK DROP", "HIGH PEDAL IN 3+3+2 OVER A MOVING BASS" };
    const std::vector<juce::String> posts { "OFF-BEAT LOW DYADS UNDER A HIGH DRONE", "CLAPS AND ONE GUITAR", "BASS RIFF ALONE UNDER A HELD HIGH NOTE" };
    const auto pre = sectionTypesFor ("Pre-Chorus");
    const auto post = sectionTypesFor ("Post-Chorus");
    for (size_t i = 0; i < pres.size(); ++i)
    {
        CHECK (pre[19 + i].name == pres[i]);
        CHECK (sectionTypeCalled (pres[i])->band == SectionType::Band::preChorus);
    }
    for (size_t i = 0; i < posts.size(); ++i)
    {
        CHECK (post[17 + i].name == posts[i]);
        CHECK (sectionTypeCalled (posts[i])->band == SectionType::Band::interlude);
        CHECK (isSectionTypeOf ("Interlude", posts[i]));
    }
    const auto key = [] (const LineIdea& idea)
    {
        juce::String k;
        for (const auto& n : idea.notes)
            k << n.pitch << "@" << juce::roundToInt (n.beat * 96.0) << "/" << juce::roundToInt (n.length * 96.0) << ";";
        return k;
    };
    auto all = pres;
    all.insert (all.end(), posts.begin(), posts.end());
    for (const auto& name : all)
    {
        INFO (name);
        ComposerState s;
        applySectionType (s, std::find (pres.begin(), pres.end(), name) != pres.end() ? "Pre-Chorus" : "Post-Chorus", name);
        REQUIRE (s.sectionType == name);
        for (const auto l : composerLayers())
        {
            const auto options = baseSectionApproaches (s, l);
            CHECK (sectionTypeWritesLane (l, s, c) == (l != ComposerLayer::melody && l != ComposerLayer::solo && ! options.isEmpty()));
            if (options.isEmpty())
                continue;
            if (l == ComposerLayer::bass)
                CHECK (options[options.size() - 1] == "LOCKED WITH THE KICK");
            const auto choices = composerChoices (l, s, spans, c);
            REQUIRE (choices.size() == (size_t) sectionApproaches (s, l).size());
            std::set<juce::String> seen;
            for (size_t o = 0; o < choices.size(); ++o)
            {
                const auto option = sectionApproaches (s, l)[(int) o];
                INFO (composerLayerName (l) << " " << option);
                CHECK (seen.insert (key (choices[o])).second);
                if (option != "OUT" && option != "SILENT")
                    CHECK (! choices[o].notes.empty());
                for (const auto& n : choices[o].notes)
                    CHECK (n.beat < 32.0 - 1.0e-6);
            }
        }
    }
    const auto layersOf = [&] (const juce::String& section, const juce::String& type, int guitar, int drums)
    {
        ComposerState s;
        applySectionType (s, section, type);
        s.lane (ComposerLayer::guitar).approach = guitar;
        s.lane (ComposerLayer::drums).approach = drums;
        return composeLayers (s, spans, c);
    };
    // MARCHING SNARE: no kick or cymbals, and nothing after beat 2 of the last bar.
    const auto marching = layersOf ("Pre-Chorus", "MARCHING SNARE OVER HELD CHORDS", 0, 0);   // (kept: never loop over a temporary's [] member)
    for (const auto& n : marching[(size_t) ComposerLayer::drums].notes)
    {
        CHECK (n.pitch == GmDrum::snare);
        CHECK (n.beat < 7 * 4.0 + 2.0);
    }
    // SIXTEENTH ROOTS STEPPING DOWN: one root a bar, falling (A, then F, then E...), never under the low string.
    {
        const auto layers = layersOf ("Pre-Chorus", "SIXTEENTH ROOTS STEPPING DOWN", 1, 0);
        std::vector<int> firsts;
        for (int bar = 0; bar < 4; ++bar)
            for (const auto& n : layers[(size_t) ComposerLayer::guitar].notes)
                if (std::abs (n.beat - bar * 4.0) < 1.0e-6)
                {
                    firsts.push_back (n.pitch);
                    break;
                }
        CHECK (firsts == std::vector<int> { 45, 41, 40, 39 });
    }
    // CLAPS AND ONE GUITAR: no kick in the first drum option; claps on every beat.
    {
        int claps = 0;
        const auto clapping = layersOf ("Post-Chorus", "CLAPS AND ONE GUITAR", 0, 0);
        for (const auto& n : clapping[(size_t) ComposerLayer::drums].notes)
        {
            CHECK (n.pitch != GmDrum::kick);
            claps += n.pitch == 39 ? 1 : 0;
        }
        CHECK (claps == 32);
    }
}

TEST_CASE ("0.150.0: round four's bridge and breakdown types, every lane's options a different part", "[sections][types][bridge150]")
{
    const ComposerContext c;
    const auto spans = cleanSpans();   // (A minor: Am F C G, a bar each, 8 bars; the guitar's low A 33)
    const std::vector<juce::String> bridges { "PARALLEL CLASH OVER THE BASS", "ORCHESTRA ALONE, THEN THE WALL", "SNARE CARPET OVER THE FLOOR", "LONG PULSE BUILD",
                                              "PAIRS EVERY THREE UNDER A HELD CHORD", "THE HOOK'S RHYTHM ON LOW CHORDS", "DOUBLED HITS ON ONE AND TWO, THEN HOLD",
                                              "BURSTS OF FIVE, LAYERED", "BELL GROOVE UNDER A TWO-CHORD DRONE", "HIGH CHROMATIC FALL OVER THE CHUG CELL",
                                              "TRIBAL TOMS, DOTTED OCTAVES", "UNISON STABS OVER HATS ONLY", "EIGHTHS WITH AIR AT BOTH ENDS",
                                              "ARPEGGIO UP AN OCTAVE, BASS STEPPING DOWN" };
    const std::vector<juce::String> breakdowns { "HALF-BAR CHUGS, HALF STEP EVERY FOURTH", "PAIR STABS, THEN THE THREES",
                                                 "QUIET FALLING CELL OVER A LAMENT BASS", "HIGH NOTE TREMOLO OVER A HALF-TIME CHUG" };
    const auto bridge = sectionTypesFor ("Bridge");
    const auto breakdown = sectionTypesFor ("Breakdown");
    for (size_t i = 0; i < bridges.size(); ++i)
    {
        CHECK (bridge[27 + i].name == bridges[i]);   // (after 0.142.0's)
        CHECK (sectionTypeCalled (bridges[i])->band == SectionType::Band::bridge);
    }
    for (size_t i = 0; i < breakdowns.size(); ++i)
    {
        CHECK (breakdown[19 + i].name == breakdowns[i]);
        CHECK (sectionTypeCalled (breakdowns[i])->band == SectionType::Band::breakdown);
    }
    const auto key = [] (const LineIdea& idea)
    {
        juce::String k;
        for (const auto& n : idea.notes)
            k << n.pitch << "@" << juce::roundToInt (n.beat * 96.0) << "/" << juce::roundToInt (n.length * 96.0) << ";";
        return k;
    };
    auto all = bridges;
    all.insert (all.end(), breakdowns.begin(), breakdowns.end());
    for (const auto& name : all)
    {
        INFO (name);
        ComposerState s;
        applySectionType (s, std::find (bridges.begin(), bridges.end(), name) != bridges.end() ? "Bridge" : "Breakdown", name);
        REQUIRE (s.sectionType == name);
        for (const auto l : composerLayers())
        {
            const auto options = baseSectionApproaches (s, l);
            CHECK (sectionTypeWritesLane (l, s, c) == (l != ComposerLayer::melody && l != ComposerLayer::solo && ! options.isEmpty()));
            if (options.isEmpty())
                continue;
            if (l == ComposerLayer::bass)
                CHECK (options[options.size() - 1] == "LOCKED WITH THE KICK");
            const auto choices = composerChoices (l, s, spans, c);
            REQUIRE (choices.size() == (size_t) sectionApproaches (s, l).size());
            std::set<juce::String> seen;
            for (size_t o = 0; o < choices.size(); ++o)
            {
                const auto option = sectionApproaches (s, l)[(int) o];
                INFO (composerLayerName (l) << " " << option);
                CHECK (seen.insert (key (choices[o])).second);
                if (option != "OUT" && option != "SILENT")
                    CHECK (! choices[o].notes.empty());
                for (const auto& n : choices[o].notes)
                {
                    CHECK (n.beat < 32.0 - 1.0e-6);
                    if (l == ComposerLayer::guitar && ! n.keyswitch)
                        CHECK (n.pitch >= 33);   // (never under the 7-string's low A)
                }
            }
        }
    }
    const auto layersOf = [&] (const juce::String& section, const juce::String& type, int guitar, int drums)
    {
        ComposerState s;
        applySectionType (s, section, type);
        s.lane (ComposerLayer::guitar).approach = guitar;
        s.lane (ComposerLayer::drums).approach = drums;
        return composeLayers (s, spans, c);
    };
    // TRIBAL TOMS ONLY: no kick, snare or cymbals.
    {
        const auto tribal = layersOf ("Bridge", "TRIBAL TOMS, DOTTED OCTAVES", 0, 1);   // (kept: never loop over a temporary's [] member)
        REQUIRE (! tribal[(size_t) ComposerLayer::drums].notes.empty());
        for (const auto& n : tribal[(size_t) ComposerLayer::drums].notes)
            CHECK ((n.pitch == GmDrum::tomFloor || n.pitch == GmDrum::tomLow));
    }
    // HALF-BAR CHUGS: every fourth bar a half step over the others.
    {
        const auto chugs = layersOf ("Breakdown", "HALF-BAR CHUGS, HALF STEP EVERY FOURTH", 0, 0);
        int bar0 = -1, bar3 = -1;
        for (const auto& n : chugs[(size_t) ComposerLayer::guitar].notes)
        {
            if (n.keyswitch)
                continue;
            if (std::abs (n.beat) < 1.0e-6 && bar0 < 0) bar0 = n.pitch;
            if (std::abs (n.beat - 12.0) < 1.0e-6 && bar3 < 0) bar3 = n.pitch;
        }
        CHECK (bar0 == 33);   // (bar 1 is Am: the low A)
        CHECK (bar3 == 43 + 1);   // (bar 4 is G: the low G 43, a half step up)
    }
    // QUIET FALLING CELL: the drums out in the first option.
    CHECK (layersOf ("Breakdown", "QUIET FALLING CELL OVER A LAMENT BASS", 0, 0)[(size_t) ComposerLayer::drums].notes.empty());
}

TEST_CASE ("0.151.0: round four's intro and outro types, every lane's options a different part", "[sections][types][bookend151]")
{
    const ComposerContext c;
    const auto spans = cleanSpans();   // (A minor: Am F C G, a bar each, 8 bars; the guitar's low A 33)
    const std::vector<juce::String> intros { "SNARE-ROLL GROOVE, THE BAND JOINS", "HYMN, THEN DOUBLE KICK UNDER IT", "QUARTER STRUMS OVER AN OFF-SIXTEENTH SNARE",
                                             "SIDE STICK AND HATS ON THE RIFF", "HAND PERCUSSION ALONE, THEN THE RIFF", "ONE CHORD STRUMMED 3+3+3+3+4, RIFF JOINS",
                                             "RIFF ALONE, SIXTEENTH ROOT PEDAL JOINS", "SWELLS, THEN A FIXED HIGH FIGURE, THE KIT LAST" };
    const std::vector<juce::String> outros { "BURSTS OFF THE BEAT TO THE END", "BASS RIFF ALONE TO THE END", "CALL BAR, ANSWER BAR, CUT", "OSTINATO AND BEAT TO THE END" };
    const auto intro = sectionTypesFor ("Intro");
    const auto outro = sectionTypesFor ("Outro");
    for (size_t i = 0; i < intros.size(); ++i)
    {
        CHECK (intro[23 + i].name == intros[i]);   // (after 0.143.0's)
        CHECK (sectionTypeCalled (intros[i])->band == SectionType::Band::bookend);
    }
    for (size_t i = 0; i < outros.size(); ++i)
    {
        CHECK (outro[20 + i].name == outros[i]);
        CHECK (sectionTypeCalled (outros[i])->band == SectionType::Band::bookend);
    }
    const auto key = [] (const LineIdea& idea)
    {
        juce::String k;
        for (const auto& n : idea.notes)
            k << n.pitch << "@" << juce::roundToInt (n.beat * 96.0) << "/" << juce::roundToInt (n.length * 96.0) << ";";
        return k;
    };
    auto all = intros;
    all.insert (all.end(), outros.begin(), outros.end());
    for (const auto& name : all)
    {
        INFO (name);
        ComposerState s;
        applySectionType (s, std::find (intros.begin(), intros.end(), name) != intros.end() ? "Intro" : "Outro", name);
        REQUIRE (s.sectionType == name);
        for (const auto l : composerLayers())
        {
            const auto options = baseSectionApproaches (s, l);
            CHECK (sectionTypeWritesLane (l, s, c) == (l != ComposerLayer::melody && l != ComposerLayer::solo && ! options.isEmpty()));
            if (options.isEmpty())
                continue;
            if (l == ComposerLayer::bass)
                CHECK (options[options.size() - 1] == "LOCKED WITH THE KICK");
            const auto choices = composerChoices (l, s, spans, c);
            REQUIRE (choices.size() == (size_t) sectionApproaches (s, l).size());
            std::set<juce::String> seen;
            for (size_t o = 0; o < choices.size(); ++o)
            {
                const auto option = sectionApproaches (s, l)[(int) o];
                INFO (composerLayerName (l) << " " << option);
                CHECK (seen.insert (key (choices[o])).second);
                if (option != "OUT" && option != "SILENT")
                    CHECK (! choices[o].notes.empty());
                for (const auto& n : choices[o].notes)
                {
                    CHECK (n.beat < 32.0 - 1.0e-6);
                    if (l == ComposerLayer::guitar && ! n.keyswitch)
                        CHECK (n.pitch >= 33);
                }
            }
        }
    }
    const auto layersOf = [&] (const juce::String& section, const juce::String& type, int guitar, int drums)
    {
        ComposerState s;
        applySectionType (s, section, type);
        s.lane (ComposerLayer::guitar).approach = guitar;
        s.lane (ComposerLayer::drums).approach = drums;
        return composeLayers (s, spans, c);
    };
    // SIDE STICK AND HATS: no kick or snare.
    {
        const auto side = layersOf ("Intro", "SIDE STICK AND HATS ON THE RIFF", 0, 0);   // (kept: never loop over a temporary's [] member)
        REQUIRE (! side[(size_t) ComposerLayer::drums].notes.empty());
        for (const auto& n : side[(size_t) ComposerLayer::drums].notes)
            CHECK ((n.pitch != GmDrum::kick && n.pitch != GmDrum::snare));
    }
    // BASS RIFF ALONE TO THE END: the guitar and drums out in their first options, the bass playing.
    {
        const auto alone = layersOf ("Outro", "BASS RIFF ALONE TO THE END", 0, 0);
        CHECK (alone[(size_t) ComposerLayer::guitar].notes.empty());
        CHECK (alone[(size_t) ComposerLayer::drums].notes.empty());
        CHECK (! alone[(size_t) ComposerLayer::bass].notes.empty());
    }
    // CALL BAR, ANSWER BAR, CUT: nothing after beat 2 of the last bar.
    {
        const auto cut = layersOf ("Outro", "CALL BAR, ANSWER BAR, CUT", 0, 0);
        for (const auto& n : cut[(size_t) ComposerLayer::guitar].notes)
            CHECK (n.beat < 7 * 4.0 + 2.0);
    }
}

TEST_CASE ("0.185.0: round six's intro and outro types, every lane's options a different part", "[sections][types][bookend185]")
{
    const ComposerContext c;
    const auto spans = cleanSpans();   // (A minor: Am F C G, a bar each, 8 bars; the guitar's low A 33)
    const std::vector<juce::String> intros { "THE SAME CELL IN CANON", "TOM BURSTS UNDER THE HALF-STEP RIFF", "OSTINATO WITH GUITAR-AND-KICK HITS",
                                             "CLAP CLAVE OVER SIXTEENTH HATS", "HORN LINE ALONE, CRASH ON ONE", "TWO ROOTS AND A RUNG CHORD" };
    const std::vector<juce::String> outros { "HORN LINE ALONE, CRASH ON ONE", "TWO ROOTS AND A RUNG CHORD" };
    const auto intro = sectionTypesFor ("Intro");
    const auto outro = sectionTypesFor ("Outro");
    REQUIRE (intro.size() == 31 + 3 + 6 + 7 + 2 + 2 + 6 + 13 + 7 + 18 + 5);   // (0.198.0: seven more)
    REQUIRE (outro.size() == 24 + 2 + 2 + 5 + 2 + 11 + 6 + 2 + 8 + 3);   // (0.198.0: five more)
    for (size_t i = 0; i < intros.size(); ++i)
    {
        CHECK (intro[31 + i].name == intros[i]);   // (after 0.151.0's)
        CHECK (sectionTypeCalled (intros[i])->band == SectionType::Band::bookend);
    }
    for (size_t i = 0; i < outros.size(); ++i)
    {
        CHECK (outro[24 + i].name == outros[i]);
        CHECK (sectionTypeNamed ("Outro", outros[i])->band == SectionType::Band::bookend);
    }
    const auto key = [] (const LineIdea& idea)
    {
        juce::String k;
        for (const auto& n : idea.notes)
            k << n.pitch << "@" << juce::roundToInt (n.beat * 96.0) << "/" << juce::roundToInt (n.length * 96.0) << ";";
        return k;
    };
    std::vector<std::pair<juce::String, juce::String>> all;
    for (const auto& n : intros)
        all.emplace_back ("Intro", n);
    for (const auto& n : outros)
        all.emplace_back ("Outro", n);
    for (const auto& [section, name] : all)
    {
        INFO (section << " " << name);
        ComposerState s;
        applySectionType (s, section, name);
        REQUIRE (s.sectionType == name);
        for (const auto l : composerLayers())
        {
            const auto options = baseSectionApproaches (s, l);
            CHECK (sectionTypeWritesLane (l, s, c) == (l != ComposerLayer::melody && l != ComposerLayer::solo && ! options.isEmpty()));
            if (options.isEmpty())
                continue;
            if (l == ComposerLayer::bass)
                CHECK (options[options.size() - 1] == "LOCKED WITH THE KICK");
            const auto choices = composerChoices (l, s, spans, c);
            REQUIRE (choices.size() == (size_t) sectionApproaches (s, l).size());
            std::set<juce::String> seen;
            for (size_t o = 0; o < choices.size(); ++o)
            {
                const auto option = sectionApproaches (s, l)[(int) o];
                INFO (composerLayerName (l) << " " << option);
                CHECK (seen.insert (key (choices[o])).second);
                if (option != "OUT" && option != "SILENT")
                    CHECK (! choices[o].notes.empty());
                for (const auto& n : choices[o].notes)
                {
                    CHECK (n.beat < 32.0 - 1.0e-6);
                    if (l == ComposerLayer::guitar && ! n.keyswitch)
                        CHECK (n.pitch >= 33);
                }
            }
        }
    }
    const auto layersOf = [&] (const juce::String& section, const juce::String& type, int guitar, int drums)
    {
        ComposerState s;
        applySectionType (s, section, type);
        s.lane (ComposerLayer::guitar).approach = guitar;
        s.lane (ComposerLayer::drums).approach = drums;
        return composeLayers (s, spans, c);
    };
    // THE SAME CELL IN CANON: the later voices are harmony notes (the lane's second track), three and six sixteenths behind.
    {
        const auto canon = layersOf ("Intro", "THE SAME CELL IN CANON", 0, 0);   // (kept: never loop over a temporary's [] member)
        const auto& g = canon[(size_t) ComposerLayer::guitar];
        std::set<int> lead, second;
        for (const auto& n : g.notes)
            if (! n.keyswitch && n.beat < 4.0 - 1.0e-6)
                (n.harmony ? second : lead).insert (juce::roundToInt (n.beat * 4.0));
        CHECK (lead.count (0) == 1);
        CHECK (second.count (3) == 1);
        CHECK (second.count (6) == 1);
        CHECK (lead.count (3) == 0);
    }
    // TOM BURSTS: no kick or snare in the first option.
    {
        const auto toms = layersOf ("Intro", "TOM BURSTS UNDER THE HALF-STEP RIFF", 0, 0);
        REQUIRE (! toms[(size_t) ComposerLayer::drums].notes.empty());
        for (const auto& n : toms[(size_t) ComposerLayer::drums].notes)
            CHECK ((n.pitch != GmDrum::kick && n.pitch != GmDrum::snare));
    }
    // CLAP CLAVE: the drums alone (guitar and bass out), claps on the clave.
    {
        const auto clave = layersOf ("Intro", "CLAP CLAVE OVER SIXTEENTH HATS", 0, 0);
        CHECK (clave[(size_t) ComposerLayer::guitar].notes.empty());
        CHECK (clave[(size_t) ComposerLayer::bass].notes.empty());
        std::set<int> claps;
        for (const auto& n : clave[(size_t) ComposerLayer::drums].notes)
            if (n.pitch == 39 && n.beat < 4.0 - 1.0e-6)
                claps.insert (juce::roundToInt (n.beat * 4.0));
        CHECK (claps == std::set<int> { 0, 3, 6, 7, 8, 11, 12, 15 });
    }
    // HORN LINE ALONE: the guitar out and one crash, the line in the keys lane.
    {
        const auto horn = layersOf ("Outro", "HORN LINE ALONE, CRASH ON ONE", 0, 0);
        CHECK (horn[(size_t) ComposerLayer::guitar].notes.empty());
        CHECK (horn[(size_t) ComposerLayer::drums].notes.size() == 1);
        CHECK (horn[(size_t) ComposerLayer::chords].notes.size() == 4 * (5 + 4) * 2);   // (eight bars in pairs, octaves)
    }
    // TWO ROOTS AND A RUNG CHORD: the fixed shape the same over every chord.
    {
        const auto roots = layersOf ("Intro", "TWO ROOTS AND A RUNG CHORD", 0, 0);
        std::map<int, std::set<int>> chordAt;
        for (const auto& n : roots[(size_t) ComposerLayer::guitar].notes)
        {
            const auto step = juce::roundToInt (n.beat * 4.0);
            if (step % 4 == 2)
                chordAt[step / 16].insert (n.pitch);
        }
        CHECK (chordAt[0] == chordAt[1]);
        CHECK (chordAt[0] == chordAt[2]);
        CHECK (chordAt[0].size() == 3);
    }
}

TEST_CASE ("0.158.0: round four's riff kinds as the guitar's options", "[sections][types][riffs158]")
{
    const ComposerContext c;
    const auto spans = cleanSpans();   // (A minor: Am F C G, a bar each, 8 bars)
    ComposerState s;
    applySectionType (s, "Chorus", "DRIVING");
    const char* riffs[] = { "CHUGS, THEN THREE CHORDS", "HIT, THEN BURSTS ON TWO AND FOUR", "PUSHED POWER CHORDS WITH A FLAT-TWO STAB",
                            "ROOT TWICE, TRITONE PUSHED IN", "SUS2 SPLIT BETWEEN TWO GUITARS", "TONIC WALL UNDER MOVING CHORDS" };
    const auto play = [&] (ComposerState t, const juce::String& name)
    {
        const auto all = sectionApproaches (t, ComposerLayer::guitar);
        REQUIRE (all.contains (name));
        t.lane (ComposerLayer::guitar).approach = all.indexOf (name);
        const auto layers = composeLayers (t, spans, c);
        return layers;
    };
    const auto startsIn = [] (const LineIdea& idea, int bar)
    {
        std::set<int> at;
        for (const auto& n : idea.notes)
            if (! n.keyswitch && n.beat >= bar * 4.0 - 1.0e-6 && n.beat < bar * 4.0 + 4.0 - 1.0e-6)
                at.insert (juce::roundToInt ((n.beat - bar * 4.0) * 4.0));
        return at;
    };
    std::set<std::vector<int>> seen;
    for (const auto* name : riffs)
    {
        INFO (name);
        const auto layers = play (s, name);
        const auto& g = layers[(size_t) ComposerLayer::guitar];
        REQUIRE_FALSE (g.notes.empty());
        std::vector<int> shape;
        for (const auto& n : g.notes)
            shape.push_back (juce::roundToInt (n.beat * 16.0) * 128 + n.pitch);
        CHECK (seen.insert (shape).second);   // each its own part
    }
    // The shapes.
    CHECK (startsIn (play (s, riffs[0])[(size_t) ComposerLayer::guitar], 1) == std::set<int> { 0, 1, 2, 3, 4, 5, 6, 7, 8, 11, 14 });
    CHECK (startsIn (play (s, riffs[1])[(size_t) ComposerLayer::guitar], 2) == std::set<int> { 0, 4, 5, 6, 7, 12, 13, 14, 15 });
    CHECK (startsIn (play (s, riffs[2])[(size_t) ComposerLayer::guitar], 2) == std::set<int> { 6, 11, 14 });
    CHECK (startsIn (play (s, riffs[3])[(size_t) ComposerLayer::guitar], 1) == std::set<int> { 0, 3, 6, 8, 11, 14 });
    {
        // A tritone in ROOT TWICE: a pair of notes six semitones apart.
        const auto g = play (s, riffs[3])[(size_t) ComposerLayer::guitar];
        auto tritone = false;
        for (const auto& a : g.notes)
            for (const auto& b : g.notes)
                tritone = tritone || (std::abs (a.beat - b.beat) < 1.0e-6 && b.pitch - a.pitch == 6);
        CHECK (tritone);
    }
    {
        // SUS2: the second voice on the harmony track, a second over the root.
        const auto g = play (s, riffs[4])[(size_t) ComposerLayer::guitar];
        auto harmony = 0, plain = 0;
        for (const auto& n : g.notes)
            (n.harmony ? harmony : plain) += 1;
        CHECK (harmony > 0);
        CHECK (plain > 0);
    }
    {
        // TONIC WALL: the low note never moves while the chords do.
        const auto g = play (s, riffs[5])[(size_t) ComposerLayer::guitar];
        std::set<int> lows;
        for (int bar = 0; bar < 8; ++bar)
        {
            auto low = 999;
            for (const auto& n : g.notes)
                if (n.beat >= bar * 4.0 - 1.0e-6 && n.beat < bar * 4.0 + 4.0 - 1.0e-6)
                    low = juce::jmin (low, n.pitch);
            lows.insert (low);
        }
        CHECK (lows.size() == 1);
        CHECK (*lows.begin() % 12 == 9);   // (A)
    }
    // Under a type that writes its own guitar, the bass that doubles the guitar doubles the chosen riff.
    auto doubled = false;
    for (const auto& t : sectionTypesFor ("Chorus"))
    {
        ComposerState u;
        applySectionType (u, "Chorus", t.name);
        const auto bassNames = sectionApproaches (u, ComposerLayer::bass);
        const auto guitarBase = baseSectionApproaches (u, ComposerLayer::guitar);
        if (! bassNames.contains ("DOUBLES THE GUITAR") || guitarBase.isEmpty() || ! sectionTypeWritesLane (ComposerLayer::guitar, u, c))
            continue;
        INFO (t.name);
        u.lane (ComposerLayer::bass).approach = bassNames.indexOf ("DOUBLES THE GUITAR");
        const auto layers = play (u, riffs[1]);
        std::set<int> guitarHits;
        for (const auto& n : layers[(size_t) ComposerLayer::guitar].notes)
            guitarHits.insert (juce::roundToInt (n.beat * 4.0));
        REQUIRE_FALSE (layers[(size_t) ComposerLayer::bass].notes.empty());
        for (const auto& n : layers[(size_t) ComposerLayer::bass].notes)
            CHECK (guitarHits.count (juce::roundToInt (n.beat * 4.0)) == 1);
        doubled = true;
        break;
    }
    CHECK (doubled);
}

TEST_CASE ("0.159.0: round four's new versions of styles we have", "[sections][types][versions159]")
{
    const ComposerContext c;
    const auto spans = cleanSpans();   // (A minor: Am F C G, a bar each, 8 bars)
    ComposerState s;
    applySectionType (s, "Chorus", "DRIVING");
    const auto play = [&] (ComposerLayer l, const juce::String& name)
    {
        auto t = s;
        const auto all = sectionApproaches (t, l);
        REQUIRE (all.contains (name));
        t.lane (l).approach = all.indexOf (name);
        return composeLayers (t, spans, c)[(size_t) l];
    };
    const auto stepsOf = [] (const LineIdea& idea, int pitch, int bar)
    {
        std::set<int> at;
        for (const auto& n : idea.notes)
            if (! n.keyswitch && (pitch < 0 || n.pitch == pitch) && n.beat >= bar * 4.0 - 1.0e-6 && n.beat < bar * 4.0 + 4.0 - 1.0e-6)
                at.insert (juce::roundToInt ((n.beat - bar * 4.0) * 4.0));
        return at;
    };
    // Every new one: listed under every named type, a part of its own, said what it does.
    const std::pair<ComposerLayer, std::vector<const char*>> lists[] {
        { ComposerLayer::guitar, { "CHORDS IN SIXTEENTHS UNDER A FIXED HIGH NOTE", "TRESILLO FOURTH DYADS", "FIXED LOW CLUSTER IN SIXTEENTHS",
                                   "HIGH TRITONE EIGHTHS OVER RUNG CHORDS", "FOURTH DYADS ROCKING A HALF STEP", "CHUGS WITH A SIXTH", "ROOT TO FIFTH IN THE BAR",
                                   "RIFF CELL TWICE A BAR", "DYAD STREAM, ROOT STEPPING EACH BAR", "SIXTEENTH PEDAL OVER LATE HITS",
                                   "RUNG SYNCOPATION, TONIC AND HALF STEP", "DOTTED CHORDS, HIGH OCTAVE FIGURE", "PEDAL WALL, CHORDS MOVING ON TOP",
                                   "ONE-NOTE SCRATCH RHYTHM", "PEDAL-TOP FINGERPICKING", "FIXED FIGURE OVER HALF TIME", "TWO GUITARS IN TWO RHYTHMS",
                                   "ROCKING UP A STEP IN THREES", "UNISON CELL ACROSS THE BAR", "DOUBLE HITS WITH SCRATCHES", "PEDAL IN THREES, CLIMBING" } },
        { ComposerLayer::drums, { "DOTTED KICK CHAIN, CRASH QUARTERS", "PULSE, SNARE CREEPS IN", "SPLASH QUARTERS, SNARE ON THREE", "LOOP AND SIDESTICK SIXTEENTHS",
                                  "DISPLACED SNARE, RIDE BELL", "BROKEN BEAT, CRASH EIGHTHS", "LAYERED DOUBLE KICK", "THE STOMP JOINS",
                                  "CARVED KICK, CHINA SIXTEENTHS", "QUARTER HATS, BUSY KICK", "TOM GROOVE, SNARE ON THREE", "SNARE ON THE A OF TWO, CRASH EIGHTHS" } },
        { ComposerLayer::chords, { "FIXED TOP, ROOT UNDER IT", "FALLING FOUR-NOTE CELL", "CHOIR STABS ON THE ACCENTS", "STRINGS QUARTER, EIGHTH, EIGHTH",
                                   "STRINGS DOTTED-QUARTER LINE", "HIGH STAB HOOK, FIXED", "FIVE-NOTE CHORDS ON ONE AND THREE", "HIGH STRINGS MOTIF",
                                   "TONIC AND STEP SIXTEENTH LOOP", "PIANO TRIADS ON THE QUARTERS", "TONIC EIGHTH PULSE", "PAD CHORDS IN HALF NOTES" } } };
    auto count = 0;
    for (const auto& [layer, names] : lists)
    {
        std::set<std::vector<int>> seen;
        for (const auto* name : names)
        {
            INFO (name);
            ++count;
            CHECK (extraApproaches (layer).contains (name));
            const auto idea = play (layer, name);
            REQUIRE_FALSE (idea.notes.empty());
            CHECK (idea.description.isNotEmpty());
            std::vector<int> shape;
            for (const auto& n : idea.notes)
                if (! n.keyswitch)
                    shape.push_back (juce::roundToInt (n.beat * 16.0) * 128 + n.pitch);
            CHECK (seen.insert (shape).second);
            for (const auto& n : idea.notes)
                CHECK (n.beat + n.length <= 32.0 + 1.0e-6);   // nothing past the section's end
        }
    }
    CHECK (count == 45);
    // Under another kind of section too.
    {
        ComposerState v;
        applySectionType (v, "Verse", "CLEAN VERSE");
        CHECK (sectionApproaches (v, ComposerLayer::drums).contains ("LAYERED DOUBLE KICK"));
        CHECK (sectionApproaches (v, ComposerLayer::chords).contains ("TONIC EIGHTH PULSE"));
    }
    // The shapes.
    // (0.261.0: rewritten as pairs with a gap, the floor tom on 1 and 3: it was a copy of DOUBLE KICK)
    CHECK (stepsOf (play (ComposerLayer::drums, "LAYERED DOUBLE KICK"), GmDrum::kick, 2) == std::set<int> { 0, 1, 3, 4, 6, 7, 9, 10, 12, 13, 15 });
    CHECK (stepsOf (play (ComposerLayer::drums, "LAYERED DOUBLE KICK"), GmDrum::tomFloor, 2) == std::set<int> { 0, 8 });
    CHECK (stepsOf (play (ComposerLayer::drums, "DISPLACED SNARE, RIDE BELL"), GmDrum::snare, 1) == std::set<int> { 3, 9, 15 });
    {
        // The snare creeps in: none in the first quarter, a backbeat by the last.
        const auto d = play (ComposerLayer::drums, "PULSE, SNARE CREEPS IN");
        CHECK (stepsOf (d, GmDrum::snare, 0).empty());
        CHECK (stepsOf (d, GmDrum::snare, 1).empty());
        CHECK (stepsOf (d, GmDrum::snare, 4) == std::set<int> { 4, 12 });
        CHECK (stepsOf (d, GmDrum::kick, 0) == std::set<int> { 0, 4, 8, 12 });
    }
    CHECK (stepsOf (play (ComposerLayer::guitar, "TRESILLO FOURTH DYADS"), -1, 1) == std::set<int> { 0, 3, 6, 8, 11, 14 });
    {
        // TWO GUITARS: the second guitar's notes go to the second track.
        auto harmony = 0, plain = 0;
        for (const auto& n : play (ComposerLayer::guitar, "TWO GUITARS IN TWO RHYTHMS").notes)
            (n.harmony ? harmony : plain) += 1;
        CHECK (harmony > 0);
        CHECK (plain > 0);
    }
    for (const auto* name : { "DYAD STREAM, ROOT STEPPING EACH BAR", "ONE-NOTE SCRATCH RHYTHM", "TONIC EIGHTH PULSE" })
    {
        // These never follow the chords: the lowest note only the key's (and a whole step under it).
        INFO (name);
        const auto l = juce::String (name) == "TONIC EIGHTH PULSE" ? ComposerLayer::chords : ComposerLayer::guitar;
        std::set<int> lows;
        for (int bar = 0; bar < 8; ++bar)
        {
            auto low = 999;
            for (const auto& n : play (l, name).notes)
                if (! n.keyswitch && n.beat >= bar * 4.0 - 1.0e-6 && n.beat < bar * 4.0 + 4.0 - 1.0e-6)
                    low = juce::jmin (low, n.pitch);
            lows.insert (low % 12);
        }
        CHECK (lows.size() <= 2);
        CHECK (lows.count (9) == 1);   // (A)
    }
    {
        // ONE-NOTE SCRATCH RHYTHM: ten to twelve hits a bar, no two bars the same.
        const auto g = play (ComposerLayer::guitar, "ONE-NOTE SCRATCH RHYTHM");
        std::set<std::set<int>> bars;
        for (int bar = 0; bar < 8; ++bar)
        {
            const auto at = stepsOf (g, -1, bar);
            CHECK ((at.size() >= 10 && at.size() <= 12));
            bars.insert (at);
        }
        CHECK (bars.size() >= 6);
    }
}

TEST_CASE ("0.160.0: round four's bass versions, in front of LOCKED WITH THE KICK", "[sections][types][bass160]")
{
    const ComposerContext c;
    const auto spans = cleanSpans();   // (A minor: Am F C G, a bar each, 8 bars)
    const char* names[] = { "DOUBLES THE GUITAR'S HIGH NOTES, OCTAVES DOWN", "PLAYS ONLY THE HEAD", "KEEPS THE CHORUS RHYTHM", "CARVED SIXTEENTH LINE",
                            "EIGHTHS, PICKUP INTO EACH BAR", "A NOTE A BAR, FALLING FROM THE KEY'S NOTE", "CHROMATIC EIGHTHS AROUND THE ROOT",
                            "DOTTED FIGURE WITH THE KICK" };
    CHECK (extraApproaches (ComposerLayer::bass).size() == 8 + 2 + 4 + 6 + 2 + 3 + 11 + 2 + 4 + 3);   // (0.298.0: four more)   // (0.259.0: 11 more)   // (0.218.0: six more)   // (0.186.0: two more; 0.193.0: four more)
    // Under every named type whose bass ends with LOCKED WITH THE KICK: there, just in front of it; else not at all.
    auto typed = 0;
    for (const auto* section : { "Verse", "Chorus", "Bridge", "Breakdown", "Intro", "Outro", "Pre-Chorus" })
        for (const auto& t : sectionTypesFor (section))
        {
            ComposerState s;
            applySectionType (s, section, t.name);
            const auto base = baseSectionApproaches (s, ComposerLayer::bass);
            const auto all = sectionApproaches (s, ComposerLayer::bass);
            if (base.isEmpty())
                continue;
            INFO (section << " " << t.name);
            if (base[base.size() - 1] != "LOCKED WITH THE KICK")
            {
                CHECK (all == base);
                continue;
            }
            ++typed;
            CHECK (all[all.size() - 1] == "LOCKED WITH THE KICK");
            for (int i = 0; i < base.size() - 1; ++i)
                CHECK (all[i] == base[i]);   // the type's own keep their places
            for (const auto* n : names)
                CHECK (all.contains (n));
        }
    CHECK (typed > 50);
    ComposerState s;
    applySectionType (s, "Chorus", "DRIVING");
    const auto all = sectionApproaches (s, ComposerLayer::bass);
    const auto play = [&] (const juce::String& name)
    {
        auto t = s;
        REQUIRE (all.contains (name));
        t.lane (ComposerLayer::bass).approach = all.indexOf (name);
        return composeLayers (t, spans, c);
    };
    std::set<std::vector<int>> seen;
    for (const auto* name : names)
    {
        INFO (name);
        const auto layers = play (name);
        const auto& b = layers[(size_t) ComposerLayer::bass];
        REQUIRE_FALSE (b.notes.empty());
        CHECK (b.description.isNotEmpty());
        std::vector<int> shape;
        for (const auto& n : b.notes)
        {
            shape.push_back (juce::roundToInt (n.beat * 16.0) * 128 + n.pitch);
            CHECK (n.pitch <= 60);
            CHECK (n.beat + n.length <= 32.0 + 1.0e-6);
        }
        CHECK (seen.insert (shape).second);
    }
    // LOCKED WITH THE KICK is still the last and still locked.
    {
        auto t = s;
        t.lane (ComposerLayer::bass).approach = all.size() - 1;
        const auto layers = composeLayers (t, spans, c);
        CHECK (layers[(size_t) ComposerLayer::bass].style.toLowerCase().contains ("locked"));
    }
    // PLAYS ONLY THE HEAD: nothing after the bar's seventh sixteenth.
    // (Kept in a local first: a member reached through [] of a temporary is gone before the loop; MSVC read it empty.)
    const auto head = play ("PLAYS ONLY THE HEAD")[(size_t) ComposerLayer::bass];
    for (const auto& n : head.notes)
        CHECK (std::fmod (n.beat, 4.0) < 1.75 - 1.0e-6);
    // KEEPS THE CHORUS RHYTHM: its figure in every bar.
    {
        std::set<int> at;
        const auto rhythm = play ("KEEPS THE CHORUS RHYTHM")[(size_t) ComposerLayer::bass];
        for (const auto& n : rhythm.notes)
            if (n.beat >= 8.0 - 1.0e-6 && n.beat < 12.0 - 1.0e-6)
                at.insert (juce::roundToInt ((n.beat - 8.0) * 4.0));
        CHECK (at == std::set<int> { 0, 2, 4, 5, 6, 7, 8, 9, 10, 12, 13, 14 });
    }
    // A NOTE A BAR: from the key's note, a step lower each bar.
    {
        const auto b = play ("A NOTE A BAR, FALLING FROM THE KEY'S NOTE")[(size_t) ComposerLayer::bass];
        REQUIRE (b.notes.size() == 8);
        CHECK (b.notes[0].pitch % 12 == 9);
        CHECK (b.notes[1].pitch % 12 == 7);
        CHECK (b.notes[4].pitch == b.notes[0].pitch);
    }
}

TEST_CASE ("0.161.0: round four's versions added to their own types", "[sections][types][versions161]")
{
    const ComposerContext c;
    const auto spans = cleanSpans();   // (A minor: Am F C G, a bar each, 8 bars)
    const std::tuple<const char*, ComposerLayer, const char*> versions[] {
        { "INTRO RETURNS, LAST CHORD RINGS", ComposerLayer::guitar, "THEME, THEN ONE LAST HIT" },
        { "INTRO RETURNS, LAST CHORD RINGS", ComposerLayer::chords, "THE HYMN ALONE AT THE END" },
        { "DEAD STOP", ComposerLayer::guitar, "FOUR EIGHTHS, THEN SILENCE" },
        { "HOOK ALONE TO THE END", ComposerLayer::chords, "HOOK WITH A ONE-BAR BREAK" },
        { "RIFF ALONE, THEN THE BAND", ComposerLayer::drums, "GHOST NOTES UNDER THE RIFF" },
        { "RING, THEN ANSWER", ComposerLayer::guitar, "ANSWER THROUGH THREE CHANGES" },
        { "DOTTED STREAM", ComposerLayer::guitar, "DOTTED, ENDING 3+3+3+3+4" },
        { "HELD CHORDS IN 3+3+2", ComposerLayer::guitar, "THREE CHORDS, THEN A HELD BAR" },
        { "CHROMATIC CHORDS UNDER A FIXED TREMOLO", ComposerLayer::drums, "DOTTED KICKS, CRASH QUARTERS" },
        { "HOOK KEPT, BAND BUILT UNDER IT", ComposerLayer::guitar, "THE BAND IN AT ONCE" },
        { "HOOK KEPT, BAND BUILT UNDER IT", ComposerLayer::guitar, "CHUG CELL OPENING ON A CLIMB" },
        { "KEYS ALONE, THEN RINGING HITS", ComposerLayer::bass, "IN AFTER THE DRUMS" },
        { "OCTAVE-JUMP PEDAL", ComposerLayer::guitar, "OCTAVE-JUMP PEDAL, FLAT-SEVEN FLIPS" },
        { "HOLED SIXTEENTH PEDAL", ComposerLayer::drums, "KICK ON EVERY NOTE, TOMS IN THE HOLES" },
        { "SNARE CARPET BUILD", ComposerLayer::drums, "SNARE CARPET, NO CRASH" },
        { "UNISON ROCKING RIFF", ComposerLayer::guitar, "UP A HALF STEP IN 2+1+3" } };
    const auto sectionOf = [] (const juce::String& type)
    {
        for (const auto* section : { "Intro", "Verse", "Pre-Chorus", "Chorus", "Bridge", "Breakdown", "Interlude", "Outro" })
            for (const auto& t : sectionTypesFor (section))
                if (t.name == type)
                    return juce::String (section);
        return juce::String();
    };
    for (const auto& [type, layer, name] : versions)
    {
        INFO (type << " / " << name);
        const auto section = sectionOf (type);
        REQUIRE (section.isNotEmpty());
        ComposerState s;
        applySectionType (s, section, type);
        REQUIRE (s.sectionType == juce::String (type));
        CHECK (typeVersionsOf (type, layer).contains (name));
        const auto own = baseSectionApproaches (s, layer);
        const auto all = sectionApproaches (s, layer);
        REQUIRE (own.contains (name));   // in the type's own list
        if (layer == ComposerLayer::bass)
            CHECK (all[all.size() - 1] == "LOCKED WITH THE KICK");
        // Not under another type.
        ComposerState other;
        applySectionType (other, "Chorus", "DRIVING");
        CHECK_FALSE (sectionApproaches (other, layer).contains (name));
        // It plays, a part of its own (not one of the type's other options).
        const auto choices = composerChoices (layer, s, spans, c);
        REQUIRE (choices.size() == (size_t) all.size());
        const auto index = (size_t) all.indexOf (name);
        REQUIRE_FALSE (choices[index].notes.empty());
        CHECK (choices[index].description.isNotEmpty());
        const auto key = [] (const LineIdea& idea)
        {
            std::vector<int> k;
            for (const auto& n : idea.notes)
                if (! n.keyswitch)
                    k.push_back (juce::roundToInt (n.beat * 16.0) * 128 + n.pitch);
            return k;
        };
        for (size_t i = 0; i < choices.size(); ++i)
            if (i != index)
                CHECK (key (choices[i]) != key (choices[index]));
        for (const auto& n : choices[index].notes)
            CHECK (n.beat + n.length <= 32.0 + 1.0e-6);
    }
    // RISING BASS as a bridge too.
    auto bridge = false;
    for (const auto& t : sectionTypesFor ("Bridge"))
        bridge = bridge || t.name == "RISING BASS";
    CHECK (bridge);
    // The shapes.
    const auto play = [&] (const char* type, ComposerLayer l, const char* name)
    {
        ComposerState s;
        applySectionType (s, sectionOf (type), type);
        REQUIRE (s.sectionType == juce::String (type));
        s.lane (l).approach = sectionApproaches (s, l).indexOf (name);
        return composeLayers (s, spans, c)[(size_t) l];
    };
    {
        // FOUR EIGHTHS, THEN SILENCE: the last bar's notes stop on beat 3.
        for (const auto& n : play ("DEAD STOP", ComposerLayer::guitar, "FOUR EIGHTHS, THEN SILENCE").notes)
            if (! n.keyswitch && n.beat >= 28.0 - 1.0e-6)
                CHECK (n.beat < 30.0 - 1.0e-6);
    }
    {
        // IN AFTER THE DRUMS: nothing before the last quarter.
        for (const auto& n : play ("KEYS ALONE, THEN RINGING HITS", ComposerLayer::bass, "IN AFTER THE DRUMS").notes)
            CHECK (n.beat >= 24.0 - 1.0e-6);
    }
    {
        // SNARE CARPET, NO CRASH: no crash anywhere.
        for (const auto& n : play ("SNARE CARPET BUILD", ComposerLayer::drums, "SNARE CARPET, NO CRASH").notes)
            CHECK ((n.pitch != GmDrum::crash && n.pitch != GmDrum::crash2));
    }
}

TEST_CASE ("0.168.0: round five's verse types, every lane's options a different part", "[sections][types][verse168]")
{
    const ComposerContext c;
    const auto spans = cleanSpans();   // (A minor: Am F C G, a bar each, 8 bars; the guitar's low A 33)
    const std::vector<juce::String> names { "PEDAL STUTTER UNDER OCTAVE THIRDS", "CHOKED EIGHTHS, HIGH COLOUR TONE HELD", "BASS RUNS UNDER HELD CHORDS",
                                            "ONE RIFF, THE KIT CHANGES", "OPEN OCTAVE BAR, FALLING TRITONE ANSWER", "PEDAL CELL WITH A HIGH ANSWER" };
    const auto verse = sectionTypesFor ("Verse");
    REQUIRE (verse.size() == 235u);   // (0.181.0: fourteen more; 0.194.0: eighteen more; 0.213.0: fifteen more)
    const auto key = [] (const LineIdea& idea)
    {
        juce::String k;
        for (const auto& n : idea.notes)
            k << n.pitch << "@" << juce::roundToInt (n.beat * 96.0) << "/" << juce::roundToInt (n.length * 96.0) << ";";
        return k;
    };
    for (size_t i = 0; i < names.size(); ++i)
    {
        INFO (names[i]);
        CHECK (verse[42 + i].name == names[i]);
        CHECK (sectionTypeCalled (names[i])->band == SectionType::Band::verse);
        ComposerState s;
        applySectionType (s, "Verse", names[i]);
        REQUIRE (s.sectionType == names[i]);
        for (const auto l : composerLayers())
        {
            const auto options = baseSectionApproaches (s, l);
            CHECK (sectionTypeWritesLane (l, s, c) == (l != ComposerLayer::melody && l != ComposerLayer::solo && l != ComposerLayer::lead && l != ComposerLayer::clean && l != ComposerLayer::acoustic));
            if (options.isEmpty())
                continue;
            if (l == ComposerLayer::bass)
                CHECK (options[options.size() - 1] == "LOCKED WITH THE KICK");
            const auto choices = composerChoices (l, s, spans, c);
            REQUIRE (choices.size() == (size_t) sectionApproaches (s, l).size());
            std::set<juce::String> seen;
            for (size_t o = 0; o < choices.size(); ++o)
            {
                INFO (composerLayerName (l) << " " << o << " " << sectionApproaches (s, l)[(int) o]);
                CHECK (seen.insert (key (choices[o])).second);
                const auto name = sectionApproaches (s, l)[(int) o];
                if (name != "OUT" && name != "SILENT")
                    CHECK (! choices[o].notes.empty());
                for (const auto& n : choices[o].notes)
                    CHECK (n.beat < 32.0 - 1.0e-6);
            }
        }
    }

    const auto layersOf = [&] (const juce::String& type, int guitar, int bass, int drums, int keys = 0)
    {
        ComposerState s;
        applySectionType (s, "Verse", type);
        s.lane (ComposerLayer::guitar).approach = guitar;
        s.lane (ComposerLayer::bass).approach = bass;
        s.lane (ComposerLayer::drums).approach = drums;
        s.lane (ComposerLayer::chords).approach = keys;
        return composeLayers (s, spans, c);
    };
    const auto at = [] (const LineIdea& idea, double beat)
    {
        std::vector<int> pitches;
        for (const auto& n : idea.notes)
            if (std::abs (n.beat - beat) < 1.0e-6 && ! n.keyswitch)
                pitches.push_back (n.pitch);
        std::sort (pitches.begin(), pitches.end());
        return pitches;
    };
    // PEDAL STUTTER: the low root on 1, a dyad of A minor's third (C) two octaves apart on the e-and of 1.
    {
        const auto layers = layersOf ("PEDAL STUTTER UNDER OCTAVE THIRDS", 0, 0, 0);
        const auto& g = layers[(size_t) ComposerLayer::guitar];
        CHECK (at (g, 0.0) == std::vector<int> { 33 });
        CHECK (at (g, 0.5) == std::vector<int> { 48, 60 });
        CHECK (at (g, 0.25).empty());
    }
    // The second option's rung chords are a second guitar's (harmony notes), the stutter isn't.
    {
        const auto layers = layersOf ("PEDAL STUTTER UNDER OCTAVE THIRDS", 1, 0, 0);
        auto harmony = 0, plain = 0;
        for (const auto& n : layers[(size_t) ComposerLayer::guitar].notes)
            (n.harmony ? harmony : plain)++;
        CHECK (harmony > 0);
        CHECK (plain > 0);
    }
    // ONE RIFF, THE KIT CHANGES: the same notes in every bar, whatever the chord.
    {
        const auto layers = layersOf ("ONE RIFF, THE KIT CHANGES", 0, 0, 0);
        const auto& g = layers[(size_t) ComposerLayer::guitar];
        for (double b = 0.0; b < 4.0; b += 0.25)
            CHECK (at (g, b) == at (g, b + 4.0));
        CHECK (at (g, 0.0) == at (g, 0.25));   // (each note picked twice)
    }
    // CHOKED EIGHTHS: short notes on every eighth over A minor (A, its octave, C).
    {
        const auto layers = layersOf ("CHOKED EIGHTHS, HIGH COLOUR TONE HELD", 0, 0, 0);
        const auto& g = layers[(size_t) ComposerLayer::guitar];
        CHECK (at (g, 0.5) == std::vector<int> { 33, 45, 48 });
        for (const auto& n : g.notes)
            if (n.beat < 8.0)
                CHECK (n.length < 0.25);
    }
    // HALF TIME drums: the snare's backbeat only on 3.
    {
        const auto layers = layersOf ("CHOKED EIGHTHS, HIGH COLOUR TONE HELD", 0, 0, 0);
        for (const auto& n : layers[(size_t) ComposerLayer::drums].notes)
            if (n.pitch == GmDrum::snare && n.velocity > 0.5f && std::fmod (n.beat, 4.0) < 3.0)
                CHECK (std::abs (std::fmod (n.beat, 4.0) - 2.0) < 1.0e-6);
    }
}

TEST_CASE ("0.169.0: round five's chorus types, every lane's options a different part", "[sections][types][chorus169]")
{
    const ComposerContext c;
    const auto spans = cleanSpans();   // (A minor: Am F C G, a bar each, 8 bars; the guitar's low A 33)
    const std::vector<juce::String> names { "HALF-STEP GRIND IN THREES, HIGH TONIC TREMOLO", "FIXED DISSONANT CHORD, BASS ROCKS UNDER IT", "LOW CHORD, HIGH CLASH, WALK BAR",
                                            "RINGING, THEN DRIVING", "TONIC BAR, CHROMATIC FALL BAR", "CALL, AIR, DRIVE", "RING THE OCTAVE OVER A MOVING BASS" };
    const auto chorus = sectionTypesFor ("Chorus");
    REQUIRE (chorus.size() == 200u);   // (0.182.0: ten more; 0.195.0: eighteen more; 0.214.0: ten more)
    const auto key = [] (const LineIdea& idea)
    {
        juce::String k;
        for (const auto& n : idea.notes)
            k << n.pitch << "@" << juce::roundToInt (n.beat * 96.0) << "/" << juce::roundToInt (n.length * 96.0) << ";";
        return k;
    };
    for (size_t i = 0; i < names.size(); ++i)
    {
        INFO (names[i]);
        CHECK (chorus[45 + i].name == names[i]);
        CHECK (sectionTypeCalled (names[i])->band == SectionType::Band::chorus);
        ComposerState s;
        applySectionType (s, "Chorus", names[i]);
        REQUIRE (s.sectionType == names[i]);
        for (const auto l : composerLayers())
        {
            const auto options = baseSectionApproaches (s, l);
            if (options.isEmpty())
                continue;
            if (l == ComposerLayer::bass)
                CHECK (options[options.size() - 1] == "LOCKED WITH THE KICK");
            const auto choices = composerChoices (l, s, spans, c);
            REQUIRE (choices.size() == (size_t) sectionApproaches (s, l).size());
            std::set<juce::String> seen;
            for (size_t o = 0; o < choices.size(); ++o)
            {
                INFO (composerLayerName (l) << " " << o << " " << sectionApproaches (s, l)[(int) o]);
                CHECK (seen.insert (key (choices[o])).second);
                const auto name = sectionApproaches (s, l)[(int) o];
                if (name != "OUT" && name != "SILENT")
                    CHECK (! choices[o].notes.empty());
                for (const auto& n : choices[o].notes)
                    CHECK (n.beat < 32.0 - 1.0e-6);
            }
        }
    }

    const auto layersOf = [&] (const juce::String& type, int guitar, int bass, int drums, int keys = 0)
    {
        ComposerState s;
        applySectionType (s, "Chorus", type);
        s.lane (ComposerLayer::guitar).approach = guitar;
        s.lane (ComposerLayer::bass).approach = bass;
        s.lane (ComposerLayer::drums).approach = drums;
        s.lane (ComposerLayer::chords).approach = keys;
        return composeLayers (s, spans, c);
    };
    const auto at = [] (const LineIdea& idea, double beat)
    {
        std::vector<int> pitches;
        for (const auto& n : idea.notes)
            if (std::abs (n.beat - beat) < 1.0e-6 && ! n.keyswitch)
                pitches.push_back (n.pitch);
        std::sort (pitches.begin(), pitches.end());
        return pitches;
    };
    // THE GRIND: the half step over the root first, then the root, then a rest.
    {
        const auto layers = layersOf ("HALF-STEP GRIND IN THREES, HIGH TONIC TREMOLO", 1, 0, 0);
        const auto& g = layers[(size_t) ComposerLayer::guitar];
        CHECK (at (g, 0.0) == std::vector<int> { 34, 41 });
        CHECK (at (g, 0.25) == std::vector<int> { 33, 40 });
        CHECK (at (g, 0.5).empty());
    }
    // THE FIXED CLUSTER: the same notes on every beat, whatever the chord (bar 2 is F).
    {
        const auto layers = layersOf ("FIXED DISSONANT CHORD, BASS ROCKS UNDER IT", 0, 0, 0);
        const auto& g = layers[(size_t) ComposerLayer::guitar];
        CHECK (at (g, 0.0) == std::vector<int> { 33, 40, 42, 51 });
        CHECK (at (g, 8.0) == at (g, 0.0));
        CHECK (at (g, 9.0) == at (g, 0.0));
    }
    // THE CLASH: the high triad a half step over the root (B-flat minor over A) on beat 2.
    {
        const auto layers = layersOf ("LOW CHORD, HIGH CLASH, WALK BAR", 0, 0, 0);
        const auto& g = layers[(size_t) ComposerLayer::guitar];
        CHECK (at (g, 1.0) == std::vector<int> { 58, 61, 65 });
    }
    // CRASH ON THE KICKS: a crash on every eighth that has a kick, the ride on the others.
    {
        const auto layers = layersOf ("LOW CHORD, HIGH CLASH, WALK BAR", 0, 0, 0);
        const auto& d = layers[(size_t) ComposerLayer::drums];
        CHECK (at (d, 0.5) == std::vector<int> { GmDrum::kick, GmDrum::crash });
        CHECK (at (d, 1.5) == std::vector<int> { GmDrum::ride });
    }
    // CALL, AIR, DRIVE: the second bar of each four is air but for one soft chord on beat 3.
    {
        const auto layers = layersOf ("CALL, AIR, DRIVE", 0, 0, 0);
        for (const auto& n : layers[(size_t) ComposerLayer::guitar].notes)
            if (n.beat >= 4.0 && n.beat < 8.0)
                CHECK (std::abs (n.beat - 6.0) < 1.0e-6);
    }
}

TEST_CASE ("0.170.0: round five's post-chorus and interlude types, every lane's options a different part", "[sections][types][post170]")
{
    const ComposerContext c;
    const auto spans = cleanSpans();   // (A minor: Am F C G, a bar each, 8 bars; the guitar's low A 33)
    const std::vector<juce::String> names { "NINTH CLASH IN EIGHTHS", "ONE CHORD RUNG OVER THE INTRO BEAT", "HELD SECOND CLUSTER, SIXTEENTH PICKUP" };
    const auto post = sectionTypesFor ("Post-Chorus");
    const auto key = [] (const LineIdea& idea)
    {
        juce::String k;
        for (const auto& n : idea.notes)
            k << n.pitch << "@" << juce::roundToInt (n.beat * 96.0) << "/" << juce::roundToInt (n.length * 96.0) << ";";
        return k;
    };
    for (size_t i = 0; i < names.size(); ++i)
    {
        INFO (names[i]);
        CHECK (post[11 + 6 + 3 + i].name == names[i]);
        CHECK (sectionTypesFor ("Interlude")[11 + 6 + 3 + i].name == names[i]);
        CHECK (sectionTypeCalled (names[i])->band == SectionType::Band::interlude);
        ComposerState s;
        applySectionType (s, "Post-Chorus", names[i]);
        REQUIRE (s.sectionType == names[i]);
        for (const auto l : composerLayers())
        {
            const auto options = baseSectionApproaches (s, l);
            if (options.isEmpty())
                continue;
            if (l == ComposerLayer::bass)
                CHECK (options[options.size() - 1] == "LOCKED WITH THE KICK");
            const auto choices = composerChoices (l, s, spans, c);
            REQUIRE (choices.size() == (size_t) sectionApproaches (s, l).size());
            std::set<juce::String> seen;
            for (size_t o = 0; o < choices.size(); ++o)
            {
                INFO (composerLayerName (l) << " " << o << " " << sectionApproaches (s, l)[(int) o]);
                CHECK (seen.insert (key (choices[o])).second);
                const auto name = sectionApproaches (s, l)[(int) o];
                if (name != "OUT" && name != "SILENT")
                    CHECK (! choices[o].notes.empty());
                for (const auto& n : choices[o].notes)
                    CHECK (n.beat < 32.0 - 1.0e-6);
            }
        }
    }

    const auto layersOf = [&] (const juce::String& type, int guitar, int bass, int drums)
    {
        ComposerState s;
        applySectionType (s, "Post-Chorus", type);
        s.lane (ComposerLayer::guitar).approach = guitar;
        s.lane (ComposerLayer::bass).approach = bass;
        s.lane (ComposerLayer::drums).approach = drums;
        return composeLayers (s, spans, c);
    };
    const auto at = [] (const LineIdea& idea, double beat)
    {
        std::vector<int> pitches;
        for (const auto& n : idea.notes)
            if (std::abs (n.beat - beat) < 1.0e-6 && ! n.keyswitch)
                pitches.push_back (n.pitch);
        std::sort (pitches.begin(), pitches.end());
        return pitches;
    };
    // NINTH CLASH: the root, its ninth and the ninth an octave up; the bass a whole step above the root.
    {
        const auto layers = layersOf ("NINTH CLASH IN EIGHTHS", 1, 0, 0);
        CHECK (at (layers[(size_t) ComposerLayer::guitar], 0.5) == std::vector<int> { 33, 47, 59 });
        const auto& b = layers[(size_t) ComposerLayer::bass];
        REQUIRE (! b.notes.empty());
        CHECK ((b.notes.front().pitch - 33) % 12 == 2);
    }
    // ONE CHORD RUNG: struck once, held eight bars.
    {
        const auto layers = layersOf ("ONE CHORD RUNG OVER THE INTRO BEAT", 0, 0, 0);
        const auto& g = layers[(size_t) ComposerLayer::guitar];
        REQUIRE (g.notes.size() == 4u);
        CHECK (g.notes.front().length > 30.0);
    }
    // HELD SECOND CLUSTER: the next chord's pickup in sixteenths on beat 4 (F after A minor).
    {
        const auto layers = layersOf ("HELD SECOND CLUSTER, SIXTEENTH PICKUP", 0, 0, 0);
        CHECK (at (layers[(size_t) ComposerLayer::guitar], 3.0) == std::vector<int> { 41, 48 });
    }
}

TEST_CASE ("0.171.0: round five's bridge types, every lane's options a different part", "[sections][types][bridge171]")
{
    const ComposerContext c;
    const auto spans = cleanSpans();   // (A minor: Am F C G, a bar each, 8 bars; the guitar's low A 33)
    const std::vector<juce::String> names { "PEDAL CELL, FALLING TOP, CHORDS IN THE GAP", "BASS AND RIDE ALONE, THE GUITAR DRIFTS IN", "LOW HIT, HIGH MAJOR-7TH DYAD, CHROMATIC CLIMB",
                                            "FLAT-SEVEN OCTAVES, SUS TO MAJOR TOP", "FLAT-TWO DRIVE TO THE SEVEN", "GUITAR ALONE: A BAR OF LINE, A BAR RUNG" };
    const auto bridge = sectionTypesFor ("Bridge");
    const auto key = [] (const LineIdea& idea)
    {
        juce::String k;
        for (const auto& n : idea.notes)
            k << n.pitch << "@" << juce::roundToInt (n.beat * 96.0) << "/" << juce::roundToInt (n.length * 96.0) << ";";
        return k;
    };
    for (size_t i = 0; i < names.size(); ++i)
    {
        INFO (names[i]);
        CHECK (bridge[bridge.size() - 3 - 12 - 25 - 22 - 6 - 1 - 12 - 9 - 8 - 9 + i].name == names[i]);   // (0.184.0: eight more after them; 0.197.0: nine more)
        CHECK (sectionTypeCalled (names[i])->band == SectionType::Band::bridge);
        ComposerState s;
        applySectionType (s, "Bridge", names[i]);
        REQUIRE (s.sectionType == names[i]);
        for (const auto l : composerLayers())
        {
            const auto options = baseSectionApproaches (s, l);
            if (options.isEmpty())
                continue;
            if (l == ComposerLayer::bass)
                CHECK (options[options.size() - 1] == "LOCKED WITH THE KICK");
            const auto choices = composerChoices (l, s, spans, c);
            REQUIRE (choices.size() == (size_t) sectionApproaches (s, l).size());
            std::set<juce::String> seen;
            for (size_t o = 0; o < choices.size(); ++o)
            {
                INFO (composerLayerName (l) << " " << o << " " << sectionApproaches (s, l)[(int) o]);
                CHECK (seen.insert (key (choices[o])).second);
                const auto name = sectionApproaches (s, l)[(int) o];
                if (name != "OUT" && name != "SILENT")
                    CHECK (! choices[o].notes.empty());
                for (const auto& n : choices[o].notes)
                    CHECK (n.beat < 32.0 - 1.0e-6);
            }
        }
    }

    const auto layersOf = [&] (const juce::String& type, int guitar, int bass, int drums)
    {
        ComposerState s;
        applySectionType (s, "Bridge", type);
        s.lane (ComposerLayer::guitar).approach = guitar;
        s.lane (ComposerLayer::bass).approach = bass;
        s.lane (ComposerLayer::drums).approach = drums;
        return composeLayers (s, spans, c);
    };
    const auto at = [] (const LineIdea& idea, double beat)
    {
        std::vector<int> pitches;
        for (const auto& n : idea.notes)
            if (std::abs (n.beat - beat) < 1.0e-6 && ! n.keyswitch)
                pitches.push_back (n.pitch);
        std::sort (pitches.begin(), pitches.end());
        return pitches;
    };
    // FLAT-TWO DRIVE: the half step over the key's root on every eighth, the flat seven held for the last bar.
    {
        const auto layers = layersOf ("FLAT-TWO DRIVE TO THE SEVEN", 0, 0, 0);
        const auto& g = layers[(size_t) ComposerLayer::guitar];
        CHECK (at (g, 0.5) == std::vector<int> { 34, 41 });
        CHECK (at (g, 4.5) == std::vector<int> { 34, 41 });   // (whatever the chord)
        CHECK (at (g, 28.0) == std::vector<int> { 43, 50, 55 });
    }
    // BASS AND RIDE ALONE: the guitar out for the first half; the bass's two empty bars in every four.
    {
        const auto layers = layersOf ("BASS AND RIDE ALONE, THE GUITAR DRIFTS IN", 0, 0, 0);
        for (const auto& n : layers[(size_t) ComposerLayer::guitar].notes)
            CHECK (n.beat >= 16.0);
        for (const auto& n : layers[(size_t) ComposerLayer::bass].notes)
            CHECK (std::fmod (n.beat, 16.0) < 8.0);
    }
    // THE FALLING TOP: the fifth over the root in the first bar, the root's octave in the fourth.
    {
        const auto layers = layersOf ("PEDAL CELL, FALLING TOP, CHORDS IN THE GAP", 1, 0, 0);
        const auto& g = layers[(size_t) ComposerLayer::guitar];
        CHECK (at (g, 0.0) == std::vector<int> { 33, 40, 52 });
    }
}

TEST_CASE ("0.172.0: round five's shared options and transitions", "[sections][types][shared172]")
{
    const ComposerContext c;
    const auto spans = cleanSpans();   // (A minor: Am F C G, a bar each, 8 bars; the guitar's low A 33)
    ComposerState s;
    applySectionType (s, "Chorus", "DRIVING");
    const auto play = [&] (ComposerLayer l, const juce::String& name)
    {
        auto t = s;
        const auto all = sectionApproaches (t, l);
        REQUIRE (all.contains (name));
        t.lane (l).approach = all.indexOf (name);
        return composeLayers (t, spans, c)[(size_t) l];
    };
    const auto at = [] (const LineIdea& idea, double beat)
    {
        std::vector<int> pitches;
        for (const auto& n : idea.notes)
            if (std::abs (n.beat - beat) < 1.0e-6 && ! n.keyswitch)
                pitches.push_back (n.pitch);
        std::sort (pitches.begin(), pitches.end());
        return pitches;
    };
    // Every new shared option under a type that isn't one of round five's plays, each its own part.
    {
        std::set<juce::String> seen;
        const juce::StringArray guitar { "HALF-STEP DROP IN THREES", "SIXTEENTH NEIGHBOURS, CLASH AT THE END", "PEDAL RIFF WITH A CHROMATIC PICKUP",
                                         "FLAT-FIVE CHORD HAMMERED", "CHROMATIC QUARTET INTO THE TONIC", "OCTAVE POWER CHORDS IN 3+3+2",
                                         "CLEAN HELD CHORD, PUSHED INTO FOUR", "FLAT-THREE OCTAVE BURST EVERY FOURTH BAR", "RING THE FLAT TWO",
                                         "HIGH NOTE SEESAW, TWO BARS EACH", "FOUR-NOTE CHROMATIC CELL, OCTAVE DYADS", "OUT, THEN THE BASS'S ROCKING LINE" };
        const juce::StringArray drums { "CRASH ON THE KICKS, RIDE BETWEEN", "HAND ON THE BEATS, FOOT ON THE ANDS", "SNARE ON THE DOTTED CHAIN, KICKS BETWEEN",
                                        "SNARE DOUBLES THE UNISON CELL", "BACKBEAT, HAT RUFF EVERY SECOND BAR", "CRASH AND CHINA EIGHTHS, SNARE THICKENS",
                                        "RIDE ON THE DOTTED LINE" };
        for (const auto& [l, names] : { std::pair<ComposerLayer, juce::StringArray> { ComposerLayer::guitar, guitar }, { ComposerLayer::drums, drums },
                                        { ComposerLayer::chords, juce::StringArray { "HIGH COLOUR TONE", "HIGH TONIC PEDAL" } } })
            for (const auto& name : names)
            {
                INFO (name);
                const auto idea = play (l, name);
                CHECK (! idea.notes.empty());
                juce::String k;
                for (const auto& n : idea.notes)
                    k << n.pitch << "@" << juce::roundToInt (n.beat * 96.0) << ";";
                CHECK (seen.insert (k).second);
            }
    }
    // HALF-STEP DROP IN THREES: the half step over the root first, then the root.
    {
        const auto g = play (ComposerLayer::guitar, "HALF-STEP DROP IN THREES");
        CHECK (at (g, 0.0) == std::vector<int> { 34, 41 });
        CHECK (at (g, 0.5) == std::vector<int> { 33, 40 });
    }
    // SNARE ON THE DOTTED CHAIN: no backbeat, the snare every three sixteenths.
    {
        const auto d = play (ComposerLayer::drums, "SNARE ON THE DOTTED CHAIN, KICKS BETWEEN");
        CHECK (at (d, 0.75) == std::vector<int> { GmDrum::snare });
        CHECK (at (d, 1.0).empty());
    }

    // The transitions: each written, and only at the section's end.
    const auto withTransition = [&] (const juce::String& name)
    {
        auto t = s;
        t.transition = name;
        return composeLayers (t, spans, c);
    };
    const auto plain = composeLayers (s, spans, c);
    for (const auto* name : { "UNISON HIT BAR A HALF STEP UNDER", "A HIT, TWO SILENT BARS, KICK PICKUP", "TWO STABS AND A SILENT BAR",
                              "HALF-BAR TOM FILL", "MUTED BREATH BAR", "HIGH SOFT NOTES, BAND OUT" })
    {
        INFO (name);
        REQUIRE (sectionTransitionNamed (name).has_value());
        const auto layers = withTransition (name);
        const auto& g = layers[(size_t) ComposerLayer::guitar];
        const auto& p = plain[(size_t) ComposerLayer::guitar];
        std::vector<LineNote> before, plainBefore;
        for (const auto& n : g.notes) if (n.beat < 16.0 - 1.0e-6) before.push_back (n);
        for (const auto& n : p.notes) if (n.beat < 16.0 - 1.0e-6) plainBefore.push_back (n);
        CHECK (before.size() == plainBefore.size());
        bool differs = g.notes.size() != p.notes.size();
        for (size_t i = 0; ! differs && i < g.notes.size(); ++i)
            differs = g.notes[i].pitch != p.notes[i].pitch || std::abs (g.notes[i].beat - p.notes[i].beat) > 1.0e-6;
        CHECK (differs);
    }
    // UNISON HIT BAR: the chord a half step under (G-sharp under the last bar's G... the A minor key's last chord G: F-sharp).
    {
        const auto layers = withTransition ("UNISON HIT BAR A HALF STEP UNDER");
        const auto& b = layers[(size_t) ComposerLayer::bass];
        bool found = false;
        for (const auto& n : b.notes)
            if (std::abs (n.beat - 28.0) < 1.0e-6)
                found = (n.pitch % 12) == 6;
        CHECK (found);
    }
}

TEST_CASE ("0.181.0: round six's verse types, every lane's options a different part", "[sections][types][verse181]")
{
    const ComposerContext c;
    const auto spans = cleanSpans();   // (A minor: Am F C G, a bar each, 8 bars; the guitar's low A 33)
    const std::vector<juce::String> names { "POWER CHORD PAIRS, MUTED OCTAVES IN THE GAPS", "OCTAVE LINE THROUGH DEAD STRUMS", "BASS HOLDS, LEAD EIGHTHS, SNARE ON THE ONE",
                                            "ONE-STAB CALL OVER A SINGLE-NOTE RIFF", "HIGH STACCATO CHORD EIGHTHS, KICK ON ONE AND THREE", "LOW ROOT EVERY THIRD EIGHTH, HALF TIME",
                                            "CLEAN RIFF, HELD BASS, GHOSTED HIP-HOP BEAT", "TWO CHORDS, TWO OPEN PEDALS", "DOTTED CHORDS, SNARE ON TWO, THREE-E AND FOUR-A",
                                            "CLEAN TWO-NOTE SIXTEENTHS OVER A BASS RIFF", "HIGH OPEN-PEDAL RIFF OVER A SIXTEENTH ROOT", "KICK AND HAT EIGHTHS, BASS ALONE",
                                            "CLIPPED EIGHTH CHORDS UNDER A SINGLE-NOTE LINE", "FIVE PICKS AND A GAP" };
    const auto verse = sectionTypesFor ("Verse");
    REQUIRE (verse.size() == 235u);   // (0.194.0: eighteen more; 0.213.0: fifteen more)
    const auto key = [] (const LineIdea& idea)
    {
        juce::String k;
        for (const auto& n : idea.notes)
            k << n.pitch << "@" << juce::roundToInt (n.beat * 96.0) << "/" << juce::roundToInt (n.length * 96.0) << ";";
        return k;
    };
    for (size_t i = 0; i < names.size(); ++i)
    {
        INFO (names[i]);
        CHECK (verse[48 + i].name == names[i]);
        CHECK (sectionTypeCalled (names[i])->band == SectionType::Band::verse);
        ComposerState s;
        applySectionType (s, "Verse", names[i]);
        REQUIRE (s.sectionType == names[i]);
        for (const auto l : composerLayers())
        {
            const auto options = baseSectionApproaches (s, l);
            CHECK (sectionTypeWritesLane (l, s, c) == (l != ComposerLayer::melody && l != ComposerLayer::solo && l != ComposerLayer::lead && l != ComposerLayer::clean && l != ComposerLayer::acoustic));
            if (options.isEmpty())
                continue;
            if (l == ComposerLayer::bass)
                CHECK (options[options.size() - 1] == "LOCKED WITH THE KICK");
            const auto choices = composerChoices (l, s, spans, c);
            REQUIRE (choices.size() == (size_t) sectionApproaches (s, l).size());
            std::set<juce::String> seen;
            for (size_t o = 0; o < choices.size(); ++o)
            {
                INFO (composerLayerName (l) << " " << o << " " << sectionApproaches (s, l)[(int) o]);
                CHECK (seen.insert (key (choices[o])).second);
                const auto name = sectionApproaches (s, l)[(int) o];
                if (name != "OUT" && name != "SILENT")
                    CHECK (! choices[o].notes.empty());
                for (const auto& n : choices[o].notes)
                    CHECK (n.beat < 32.0 - 1.0e-6);
            }
        }
    }

    const auto layersOf = [&] (const juce::String& type, int guitar, int bass, int drums, int keys = 0)
    {
        ComposerState s;
        applySectionType (s, "Verse", type);
        s.lane (ComposerLayer::guitar).approach = guitar;
        s.lane (ComposerLayer::bass).approach = bass;
        s.lane (ComposerLayer::drums).approach = drums;
        s.lane (ComposerLayer::chords).approach = keys;
        return composeLayers (s, spans, c);
    };
    const auto at = [] (const LineIdea& idea, double beat)
    {
        std::vector<int> pitches;
        for (const auto& n : idea.notes)
            if (std::abs (n.beat - beat) < 1.0e-6 && ! n.keyswitch)
                pitches.push_back (n.pitch);
        std::sort (pitches.begin(), pitches.end());
        return pitches;
    };
    // POWER CHORD PAIRS: a half step over A, then A, struck as a pair; a muted octave in the gap.
    {
        const auto layers = layersOf ("POWER CHORD PAIRS, MUTED OCTAVES IN THE GAPS", 0, 0, 0);
        const auto& g = layers[(size_t) ComposerLayer::guitar];
        CHECK (at (g, 0.0) == std::vector<int> { 34, 41 });
        CHECK (at (g, 0.25) == std::vector<int> { 33, 40 });
        CHECK (at (g, 0.75) == std::vector<int> { 45 });
        CHECK (at (g, 0.5).empty());
    }
    // FIVE PICKS AND A GAP: every sixth sixteenth left out, across the bar line.
    {
        const auto layers = layersOf ("FIVE PICKS AND A GAP", 0, 0, 0);
        const auto& g = layers[(size_t) ComposerLayer::guitar];
        for (const auto gap : { 5, 11, 17, 23, 29 })
            CHECK (at (g, gap * 0.25).empty());
        CHECK (at (g, 0.0) == std::vector<int> { 33 });
        CHECK (at (g, 1.5) == std::vector<int> { 33 });
        CHECK (! at (g, 4.0).empty());
    }
    // TWO CHORDS, TWO OPEN PEDALS: the F chord twice, then the open low A twice.
    {
        const auto layers = layersOf ("TWO CHORDS, TWO OPEN PEDALS", 0, 0, 0);
        const auto& g = layers[(size_t) ComposerLayer::guitar];
        CHECK (at (g, 4.0) == std::vector<int> { 41, 48 });
        CHECK (at (g, 4.25) == std::vector<int> { 41, 48 });
        CHECK (at (g, 4.5) == std::vector<int> { 33 });
        CHECK (at (g, 4.75) == std::vector<int> { 33 });
    }
    // HIGH OPEN-PEDAL RIFF: a second guitar's low root on every sixteenth (harmony notes), the riff's high notes plain.
    {
        const auto layers = layersOf ("HIGH OPEN-PEDAL RIFF OVER A SIXTEENTH ROOT", 0, 0, 0);
        auto harmony = 0;
        for (const auto& n : layers[(size_t) ComposerLayer::guitar].notes)
            if (n.harmony)
            {
                ++harmony;
                CHECK (n.pitch <= 44);
            }
        CHECK (harmony == 8 * 16);
    }
    // BASS HOLDS, SNARE ON THE ONE: the guitars out, the snare's loud hits only on each bar's 1 in the first half.
    {
        const auto layers = layersOf ("BASS HOLDS, LEAD EIGHTHS, SNARE ON THE ONE", 0, 0, 0);
        CHECK (layers[(size_t) ComposerLayer::guitar].notes.empty());
        auto snares = 0;
        for (const auto& n : layers[(size_t) ComposerLayer::drums].notes)
            if (n.pitch == GmDrum::snare && n.beat < 16.0 - 1.0e-6)
            {
                ++snares;
                CHECK (std::abs (std::fmod (n.beat, 4.0)) < 1.0e-6);
            }
        CHECK (snares == 4);
    }
    // DOTTED CHORDS: the bass with the chords on 1, the a of 1, the and of 2 and on 4.
    {
        const auto layers = layersOf ("DOTTED CHORDS, SNARE ON TWO, THREE-E AND FOUR-A", 0, 0, 0);
        std::vector<double> starts;
        for (const auto& n : layers[(size_t) ComposerLayer::bass].notes)
            if (n.beat < 4.0 - 1.0e-6)
                starts.push_back (n.beat);
        CHECK (starts == std::vector<double> { 0.0, 0.75, 1.5, 3.0 });
    }
}

TEST_CASE ("0.182.0: round six's chorus types, every lane's options a different part", "[sections][types][chorus182]")
{
    const ComposerContext c;
    const auto spans = cleanSpans();   // (A minor: Am F C G, a bar each, 8 bars; the guitar's low A 33)
    const std::vector<juce::String> names { "KICK AND TOMS 3+3+2 UP FRONT, BELL QUARTERS", "BAND IN QUARTERS", "KICK ON ONE AND TWO, SNARE ON THREE",
                                            "POWER CHORDS IN THE THIRD-EIGHTH CYCLE", "CHORDS ON ONE AND THE AND OF TWO, HIP-HOP KICK",
                                            "HELD CHORDS IN 6+6+4 OVER A CLEAN ARPEGGIO", "KICK ON THE BEATS, SNARE ON THE ANDS UNDER 3+3+3+3+2+2",
                                            "POWER CHORD AND MAJOR CHORD IN FOURS", "UNISON HITS ON ONE, TWO AND THE LAST TRIPLET, HALF TIME",
                                            "KICK TRIPLE-SIXTEENTHS, SNARE AND CHINA ON THE ANDS" };
    const auto chorus = sectionTypesFor ("Chorus");
    REQUIRE (chorus.size() == 200u);   // (0.195.0: eighteen more; 0.214.0: ten more)
    const auto key = [] (const LineIdea& idea)
    {
        juce::String k;
        for (const auto& n : idea.notes)
            k << n.pitch << "@" << juce::roundToInt (n.beat * 96.0) << "/" << juce::roundToInt (n.length * 96.0) << ";";
        return k;
    };
    for (size_t i = 0; i < names.size(); ++i)
    {
        INFO (names[i]);
        CHECK (chorus[52 + i].name == names[i]);
        CHECK (sectionTypeCalled (names[i])->band == SectionType::Band::chorus);
        ComposerState s;
        applySectionType (s, "Chorus", names[i]);
        REQUIRE (s.sectionType == names[i]);
        for (const auto l : composerLayers())
        {
            const auto options = baseSectionApproaches (s, l);
            if (options.isEmpty())
                continue;
            if (l == ComposerLayer::bass)
                CHECK (options[options.size() - 1] == "LOCKED WITH THE KICK");
            const auto choices = composerChoices (l, s, spans, c);
            REQUIRE (choices.size() == (size_t) sectionApproaches (s, l).size());
            std::set<juce::String> seen;
            for (size_t o = 0; o < choices.size(); ++o)
            {
                INFO (composerLayerName (l) << " " << o << " " << sectionApproaches (s, l)[(int) o]);
                CHECK (seen.insert (key (choices[o])).second);
                const auto name = sectionApproaches (s, l)[(int) o];
                if (name != "OUT" && name != "SILENT")
                    CHECK (! choices[o].notes.empty());
                for (const auto& n : choices[o].notes)
                    CHECK (n.beat < 32.0 - 1.0e-6);
            }
        }
    }

    const auto layersOf = [&] (const juce::String& type, int guitar, int bass, int drums, int keys = 0)
    {
        ComposerState s;
        applySectionType (s, "Chorus", type);
        s.lane (ComposerLayer::guitar).approach = guitar;
        s.lane (ComposerLayer::bass).approach = bass;
        s.lane (ComposerLayer::drums).approach = drums;
        s.lane (ComposerLayer::chords).approach = keys;
        return composeLayers (s, spans, c);
    };
    const auto at = [] (const LineIdea& idea, double beat)
    {
        std::vector<int> pitches;
        for (const auto& n : idea.notes)
            if (std::abs (n.beat - beat) < 1.0e-6 && ! n.keyswitch)
                pitches.push_back (n.pitch);
        std::sort (pitches.begin(), pitches.end());
        return pitches;
    };
    // BAND IN QUARTERS: the full A minor chord on every beat, nothing between.
    {
        const auto layers = layersOf ("BAND IN QUARTERS", 0, 0, 0);
        const auto& g = layers[(size_t) ComposerLayer::guitar];
        CHECK (at (g, 0.0) == std::vector<int> { 33, 40, 45, 48, 52 });
        CHECK (at (g, 1.0) == at (g, 0.0));
        CHECK (at (g, 0.5).empty());
    }
    // 3+3+3+3+2+2: the first group on the root, the second a whole step under it (G over the low A: up a seventh).
    {
        const auto layers = layersOf ("KICK ON THE BEATS, SNARE ON THE ANDS UNDER 3+3+3+3+2+2", 0, 0, 0);
        const auto& g = layers[(size_t) ComposerLayer::guitar];
        CHECK (at (g, 0.0) == std::vector<int> { 33, 40 });
        CHECK (at (g, 0.75) == std::vector<int> { 43, 50 });
        CHECK (at (g, 1.5) == std::vector<int> { 33, 40 });
    }
    // THE UNISON HITS: on 1, 2 and the a of 2, then a whole step up from 3; nothing on the and of 1.
    {
        const auto layers = layersOf ("UNISON HITS ON ONE, TWO AND THE LAST TRIPLET, HALF TIME", 0, 0, 0);
        const auto& g = layers[(size_t) ComposerLayer::guitar];
        CHECK (at (g, 0.0) == std::vector<int> { 33, 40, 45 });
        CHECK (at (g, 1.75) == std::vector<int> { 33, 40, 45 });
        CHECK (at (g, 2.0) == std::vector<int> { 35, 42, 47 });
        CHECK (at (g, 0.5).empty());
        const auto& b = layers[(size_t) ComposerLayer::bass];
        CHECK (at (b, 2.0).size() == 1u);
        CHECK (at (b, 0.5).empty());
    }
    // POWER CHORD AND MAJOR CHORD: the power chord on 1, its major third added on the second four.
    {
        const auto layers = layersOf ("POWER CHORD AND MAJOR CHORD IN FOURS", 0, 0, 0);
        const auto& g = layers[(size_t) ComposerLayer::guitar];
        CHECK (at (g, 0.0) == std::vector<int> { 33, 40, 45 });
        CHECK (at (g, 1.0) == std::vector<int> { 33, 40, 45, 49 });
    }
    // KICK TRIPLE-SIXTEENTHS: the snare and the china on every and, the kick round them.
    {
        const auto layers = layersOf ("KICK TRIPLE-SIXTEENTHS, SNARE AND CHINA ON THE ANDS", 0, 0, 0);
        const auto& d = layers[(size_t) ComposerLayer::drums];
        CHECK (at (d, 0.5) == std::vector<int> { GmDrum::snare, GmDrum::china });
        CHECK (at (d, 0.25) == std::vector<int> { GmDrum::kick });
        CHECK (at (d, 0.75) == std::vector<int> { GmDrum::kick });
    }
}

TEST_CASE ("0.183.0: round six's pre-chorus types, every lane's options a different part", "[sections][types][pre183]")
{
    const ComposerContext c;
    const auto spans = cleanSpans();   // (A minor: Am F C G, a bar each, 8 bars; the guitar's low A 33)
    const std::vector<juce::String> names { "PIANO EIGHTHS, CLAPS ON THE BEATS, GUITARS RING", "QUARTER CHORDS OVER KICK EIGHTHS",
                                            "KICK EIGHTHS, THEN SNARE EIGHTHS", "TRITONE CHORDS BETWEEN ROOT SINGLES, SNARE CLIMB",
                                            "DOTTED KICK, SNARE PAIRS, MUTED ROOT STABS", "SIXTEENTHS UP A HALF STEP AFTER SIX" };
    const auto pre = sectionTypesFor ("Pre-Chorus");
    REQUIRE (pre.size() == 73 + sectionTypesFor ("Verse").size());   // (0.196.0: five more)
    const auto key = [] (const LineIdea& idea)
    {
        juce::String k;
        for (const auto& n : idea.notes)
            k << n.pitch << "@" << juce::roundToInt (n.beat * 96.0) << "/" << juce::roundToInt (n.length * 96.0) << ";";
        return k;
    };
    for (size_t i = 0; i < names.size(); ++i)
    {
        INFO (names[i]);
        CHECK (pre[25 + i].name == names[i]);
        CHECK (sectionTypeCalled (names[i])->band == SectionType::Band::preChorus);
        ComposerState s;
        applySectionType (s, "Pre-Chorus", names[i]);
        REQUIRE (s.sectionType == names[i]);
        for (const auto l : composerLayers())
        {
            const auto options = baseSectionApproaches (s, l);
            CHECK (sectionTypeWritesLane (l, s, c) == (l != ComposerLayer::melody && l != ComposerLayer::solo && ! options.isEmpty()));
            if (options.isEmpty())
                continue;
            if (l == ComposerLayer::bass)
                CHECK (options[options.size() - 1] == "LOCKED WITH THE KICK");
            const auto choices = composerChoices (l, s, spans, c);
            REQUIRE (choices.size() == (size_t) sectionApproaches (s, l).size());
            std::set<juce::String> seen;
            for (size_t o = 0; o < choices.size(); ++o)
            {
                const auto option = sectionApproaches (s, l)[(int) o];
                INFO (composerLayerName (l) << " " << o << " " << option);
                CHECK (seen.insert (key (choices[o])).second);
                if (option != "OUT" && option != "SILENT")
                    CHECK (! choices[o].notes.empty());
                for (const auto& n : choices[o].notes)
                    CHECK (n.beat < 32.0 - 1.0e-6);
            }
        }
    }

    const auto layersOf = [&] (const juce::String& type, int guitar, int bass, int drums)
    {
        ComposerState s;
        applySectionType (s, "Pre-Chorus", type);
        s.lane (ComposerLayer::guitar).approach = guitar;
        s.lane (ComposerLayer::bass).approach = bass;
        s.lane (ComposerLayer::drums).approach = drums;
        return composeLayers (s, spans, c);
    };
    const auto at = [] (const LineIdea& idea, double beat)
    {
        std::vector<int> pitches;
        for (const auto& n : idea.notes)
            if (std::abs (n.beat - beat) < 1.0e-6 && ! n.keyswitch)
                pitches.push_back (n.pitch);
        std::sort (pitches.begin(), pitches.end());
        return pitches;
    };
    // PIANO EIGHTHS, CLAPS ON THE BEATS: the A minor chord rung, a pickup pair at the bar's end; claps only, no kick or snare.
    {
        const auto layers = layersOf ("PIANO EIGHTHS, CLAPS ON THE BEATS, GUITARS RING", 0, 0, 0);
        const auto& g = layers[(size_t) ComposerLayer::guitar];
        CHECK (at (g, 0.0) == std::vector<int> { 33, 40, 45, 48 });
        CHECK (at (g, 3.5) == std::vector<int> { 33, 40 });
        CHECK (at (g, 1.0).empty());
        for (const auto& n : layers[(size_t) ComposerLayer::drums].notes)
            CHECK ((n.pitch != GmDrum::kick && n.pitch != GmDrum::snare));
    }
    // QUARTER CHORDS: power chords on the quarters, the next bar's F pushed in on the last sixteenth.
    {
        const auto layers = layersOf ("QUARTER CHORDS OVER KICK EIGHTHS", 1, 0, 0);
        const auto& g = layers[(size_t) ComposerLayer::guitar];
        CHECK (at (g, 0.0) == std::vector<int> { 33, 40, 45 });
        CHECK (at (g, 2.0) == std::vector<int> { 33, 40, 45 });
        CHECK (at (g, 3.75) == std::vector<int> { 41, 48, 53 });
        CHECK (at (g, 0.5).empty());
    }
    // KICK EIGHTHS, THEN SNARE EIGHTHS: the kick in the front half, the snare in the back, every second bar only on 3.
    {
        const auto layers = layersOf ("KICK EIGHTHS, THEN SNARE EIGHTHS", 0, 0, 0);
        const auto& d = layers[(size_t) ComposerLayer::drums];
        const auto has = [&] (double beat, int note) { const auto p = at (d, beat); return std::find (p.begin(), p.end(), note) != p.end(); };
        for (const auto beat : { 0.0, 0.5, 1.0, 1.5 })
            CHECK (has (beat, GmDrum::kick));
        for (const auto beat : { 2.0, 2.5, 3.0, 3.5 })
            CHECK (has (beat, GmDrum::snare));
        CHECK (has (6.0, GmDrum::snare));
        CHECK_FALSE (has (6.5, GmDrum::snare));
        CHECK_FALSE (has (2.0, GmDrum::kick));
    }
    // TRITONE CHORDS BETWEEN ROOT SINGLES: the tritone chord on 1, the low root on the a of 1, the half step over the tritone on 2-and.
    {
        const auto layers = layersOf ("TRITONE CHORDS BETWEEN ROOT SINGLES, SNARE CLIMB", 0, 0, 0);
        const auto& g = layers[(size_t) ComposerLayer::guitar];
        CHECK (at (g, 0.0) == std::vector<int> { 39, 46 });
        CHECK (at (g, 0.75) == std::vector<int> { 33 });
        CHECK (at (g, 1.5) == std::vector<int> { 40, 47 });
    }
    // DOTTED KICK, SNARE PAIRS, MUTED ROOT STABS: the stabs off the beat, nothing on 1.
    {
        const auto layers = layersOf ("DOTTED KICK, SNARE PAIRS, MUTED ROOT STABS", 0, 0, 0);
        const auto& g = layers[(size_t) ComposerLayer::guitar];
        CHECK (at (g, 0.5) == std::vector<int> { 33 });
        CHECK (at (g, 0.0).empty());
        const auto& d = layers[(size_t) ComposerLayer::drums];
        CHECK (at (d, 0.75) == std::vector<int> { GmDrum::kick, GmDrum::closedHat });
    }
    // SIXTEENTHS UP A HALF STEP AFTER SIX: six on A, then ten on B-flat; the bass doubles it.
    {
        const auto layers = layersOf ("SIXTEENTHS UP A HALF STEP AFTER SIX", 0, 0, 0);
        const auto& g = layers[(size_t) ComposerLayer::guitar];
        CHECK (at (g, 1.25) == std::vector<int> { 33, 40 });
        CHECK (at (g, 1.5) == std::vector<int> { 34, 41 });
        const auto& b = layers[(size_t) ComposerLayer::bass];
        const auto bass = at (b, 1.5);
        REQUIRE (bass.size() == 1u);
        CHECK ((bass[0] - 34) % 12 == 0);
    }
}

TEST_CASE ("0.184.0: round six's bridge and breakdown types, every lane's options a different part", "[sections][types][bridge184]")
{
    const ComposerContext c;
    const auto spans = cleanSpans();   // (A minor: Am F C G, a bar each, 8 bars; the guitar's low A 33)
    const std::vector<juce::String> bridges { "BASS ARPEGGIO IN THREES, THE KIT CREEPS IN", "ONE HIT, PICKED SINGLE LINE, HATS ONLY",
                                              "STICKS IN CLUSTERS, KICK QUARTERS, NO SNARE", "KICK AND SIDESTICK ON ONE AND THREE, GUITARS OUT",
                                              "BASS A STEP UNDER, CLUSTER TREMOLO JOINS", "HELD CHORDS OVER A SIXTEENTH BASS PEDAL, NO SNARE",
                                              "OCTAVES IN 2+1 CELLS OVER SIXTEENTH ROOTS", "RIDE AND BASS SIXTEENTHS UNDER A CLEAN ARPEGGIO" };
    const std::vector<juce::String> breakdowns { "EIGHTH CHORDS WALKING THE HALF STEPS", "FIVE-SIXTEENTH BURSTS UNDER A PICKED ARPEGGIO",
                                                 "HALF-STEP FALL OVER THE OPEN ROOT" };
    const auto bridge = sectionTypesFor ("Bridge");
    const auto breakdown = sectionTypesFor ("Breakdown");
    const auto key = [] (const LineIdea& idea)
    {
        juce::String k;
        for (const auto& n : idea.notes)
            k << n.pitch << "@" << juce::roundToInt (n.beat * 96.0) << "/" << juce::roundToInt (n.length * 96.0) << ";";
        return k;
    };
    const auto checkType = [&] (const juce::String& section, const juce::String& name, SectionType::Band band)
    {
        INFO (name);
        CHECK (sectionTypeCalled (name)->band == band);
        ComposerState s;
        applySectionType (s, section, name);
        REQUIRE (s.sectionType == name);
        for (const auto l : composerLayers())
        {
            const auto options = baseSectionApproaches (s, l);
            CHECK (sectionTypeWritesLane (l, s, c) == (l != ComposerLayer::melody && l != ComposerLayer::solo && ! options.isEmpty()));
            if (options.isEmpty())
                continue;
            if (l == ComposerLayer::bass)
                CHECK (options[options.size() - 1] == "LOCKED WITH THE KICK");
            const auto choices = composerChoices (l, s, spans, c);
            REQUIRE (choices.size() == (size_t) sectionApproaches (s, l).size());
            std::set<juce::String> seen;
            for (size_t o = 0; o < choices.size(); ++o)
            {
                const auto option = sectionApproaches (s, l)[(int) o];
                INFO (composerLayerName (l) << " " << o << " " << option);
                CHECK (seen.insert (key (choices[o])).second);
                if (option != "OUT" && option != "SILENT")
                    CHECK (! choices[o].notes.empty());
                for (const auto& n : choices[o].notes)
                    CHECK (n.beat < 32.0 - 1.0e-6);
            }
        }
    };
    for (size_t i = 0; i < bridges.size(); ++i)
    {
        CHECK (bridge[bridge.size() - 3 - 12 - 25 - 22 - 6 - 1 - 3 - 12 - 9 - bridges.size() + i].name == bridges[i]);   // (before 0.197.0's nine, then CREEP, OPEN CHORDS, DRONING)
        checkType ("Bridge", bridges[i], SectionType::Band::bridge);
    }
    for (size_t i = 0; i < breakdowns.size(); ++i)
    {
        CHECK (breakdown[breakdown.size() - 2 - 4 - 12 - 12 - 3 - 6 - 2 - 2 - 5 - breakdowns.size() + i].name == breakdowns[i]);   // (before 0.197.0's five, then HEAVY CHUG, STACCATO CHUG)
        checkType ("Breakdown", breakdowns[i], SectionType::Band::breakdown);
    }

    const auto layersOf = [&] (const juce::String& section, const juce::String& type, int guitar, int bass, int drums)
    {
        ComposerState s;
        applySectionType (s, section, type);
        s.lane (ComposerLayer::guitar).approach = guitar;
        s.lane (ComposerLayer::bass).approach = bass;
        s.lane (ComposerLayer::drums).approach = drums;
        return composeLayers (s, spans, c);
    };
    const auto at = [] (const LineIdea& idea, double beat)
    {
        std::vector<int> pitches;
        for (const auto& n : idea.notes)
            if (std::abs (n.beat - beat) < 1.0e-6 && ! n.keyswitch)
                pitches.push_back (n.pitch);
        std::sort (pitches.begin(), pitches.end());
        return pitches;
    };
    // EIGHTH CHORDS WALKING THE HALF STEPS: the root, its minor third and the flat fifth as power chords on the eighths.
    {
        const auto layers = layersOf ("Breakdown", "EIGHTH CHORDS WALKING THE HALF STEPS", 0, 0, 0);
        const auto& g = layers[(size_t) ComposerLayer::guitar];
        CHECK (at (g, 0.0) == std::vector<int> { 33, 40 });
        CHECK (at (g, 1.0) == std::vector<int> { 36, 43 });
        CHECK (at (g, 3.0) == std::vector<int> { 39, 46 });
        CHECK (at (g, 3.75) == std::vector<int> { 33, 40 });
        CHECK (at (g, 0.5) == std::vector<int> { 33, 40 });
    }
    // HALF-STEP FALL: a chord a half step over the root, the root's, then the open root; the second bar's chord a half step under the octave.
    {
        const auto layers = layersOf ("Breakdown", "HALF-STEP FALL OVER THE OPEN ROOT", 1, 0, 0);
        const auto& g = layers[(size_t) ComposerLayer::guitar];
        CHECK (at (g, 0.0) == std::vector<int> { 34, 41 });
        CHECK (at (g, 0.25) == std::vector<int> { 33, 40 });
        CHECK (at (g, 0.5) == std::vector<int> { 33 });
        CHECK (at (g, 5.0) == std::vector<int> { 52, 59 });
    }
    // KICK AND SIDESTICK, GUITARS OUT: no guitar; only the kick and the side stick, on 1 and 3.
    {
        const auto layers = layersOf ("Bridge", "KICK AND SIDESTICK ON ONE AND THREE, GUITARS OUT", 0, 0, 0);
        CHECK (layers[(size_t) ComposerLayer::guitar].notes.empty());
        for (const auto& n : layers[(size_t) ComposerLayer::drums].notes)
        {
            CHECK ((n.pitch == GmDrum::kick || n.pitch == GmDrum::sideStick));
            CHECK (std::fmod (n.beat, 2.0) < 1.0e-6);
        }
    }
    // BASS A STEP UNDER: every note a whole step under A, nothing after beat 3 of the last bar.
    {
        const auto layers = layersOf ("Bridge", "BASS A STEP UNDER, CLUSTER TREMOLO JOINS", 0, 0, 0);
        const auto& b = layers[(size_t) ComposerLayer::bass];
        REQUIRE (! b.notes.empty());
        for (const auto& n : b.notes)
        {
            CHECK (n.pitch % 12 == 7);
            CHECK (n.beat < 31.0);
        }
        for (const auto& n : layers[(size_t) ComposerLayer::guitar].notes)
            CHECK ((n.beat >= 16.0 && n.beat < 31.0));
    }
    // HELD CHORDS OVER A SIXTEENTH BASS PEDAL: the fourth bar's pedal on the key's fourth, then the half step over the key's note.
    {
        const auto layers = layersOf ("Bridge", "HELD CHORDS OVER A SIXTEENTH BASS PEDAL, NO SNARE", 0, 0, 0);
        const auto& b = layers[(size_t) ComposerLayer::bass];
        const auto b13 = at (b, 13.0), b15 = at (b, 15.0);
        REQUIRE (b13.size() == 1u);
        REQUIRE (b15.size() == 1u);
        CHECK (b13[0] % 12 == 2);
        CHECK (b15[0] % 12 == 10);
        for (const auto& n : layers[(size_t) ComposerLayer::drums].notes)
            CHECK (n.pitch != GmDrum::snare);
    }
    // RIDE AND BASS SIXTEENTHS: no kick or snare in the first half.
    {
        const auto layers = layersOf ("Bridge", "RIDE AND BASS SIXTEENTHS UNDER A CLEAN ARPEGGIO", 0, 0, 0);
        bool groove = false;
        for (const auto& n : layers[(size_t) ComposerLayer::drums].notes)
        {
            if (n.beat < 16.0)
                CHECK ((n.pitch != GmDrum::kick && n.pitch != GmDrum::snare));
            else if (n.pitch == GmDrum::kick)
                groove = true;
        }
        CHECK (groove);
    }
}

TEST_CASE ("0.186.0: round six's transitions", "[sections][trans186]")
{
    const char* names[] = { "BAND HITS ON THE SNARE BUILD", "MARCHING SNARE STOP, 2 BARS", "STOP FOR ONE BEAT", "ONE GUITAR'S SIXTEENTHS, TWO BARS",
                            "STUTTERED STOP ON FOUR", "BAND IN ON BEAT THREE", "SNARE PICKUP ON THE AND OF THREE", "SNARE EIGHTHS TO THE BAR'S END",
                            "TOM SIXTEENTHS ON BEAT FOUR", "ONE BAR OF THE RIFF ALONE, HATS HELD", "KICK HELD A BAR, THEN THE RIFF ALONE",
                            "CHORD RUNG A BAR, LAST-16TH KICK PICKUP", "UNISON HITS, THEN HELD SILENCE", "BAND HIT HELD TWO AND A HALF BEATS, RIDE PICKUP",
                            "SNARE SIXTEENTHS ON THREE INTO THE CHANGE" };
    const auto& list = sectionTransitions();
    REQUIRE (list.size() == 68 + std::size (names) + 10 + 15 + 7 + 16 + 38 + 12 + 24 + 14);   // (0.199.0: ten more)
    for (size_t i = 0; i < std::size (names); ++i)
        CHECK (list[68 + i].name == names[i]);
    const auto none = withTransition ({});
    std::set<juce::String> seen;
    for (const auto* name : names)
    {
        INFO (name);
        REQUIRE (sectionTransitionNamed (name).has_value());
        const auto all = withTransition (name);
        auto changed = false;
        juce::String k;
        for (const auto l : bandLanes)
        {
            changed = changed || ! sameNotes (all[(size_t) l], none[(size_t) l]);
            for (const auto& n : all[(size_t) l].notes)
            {
                k << (int) l << ":" << n.pitch << "@" << juce::roundToInt (n.beat * 96.0) << ";";
                if (n.beat < 24.0 - 1.0e-6)   // (only the last two bars written: before them, only notes that were there)
                    CHECK (std::find_if (none[(size_t) l].notes.begin(), none[(size_t) l].notes.end(),
                                         [&n] (const LineNote& o) { return o.beat == n.beat && o.pitch == n.pitch; })
                           != none[(size_t) l].notes.end());
            }
        }
        CHECK (changed);
        CHECK (seen.insert (k).second);
        CHECK (sameNotes (all[(size_t) ComposerLayer::melody], none[(size_t) ComposerLayer::melody]));
    }
    // STOP FOR ONE BEAT: the last beat silent in every lane.
    {
        const auto all = withTransition ("STOP FOR ONE BEAT");
        for (const auto l : bandLanes)
            checkQuietFrom (all[(size_t) l], 29.0, 28.0, 31.0);
    }
    // BAND IN ON BEAT THREE: nothing in the last bar before beat 3.
    {
        const auto all = withTransition ("BAND IN ON BEAT THREE");
        for (const auto l : bandLanes)
            for (const auto& n : all[(size_t) l].notes)
                if (! n.keyswitch)
                    CHECK ((n.beat < 28.0 - 1.0e-6 || n.beat >= 30.0 - 1.0e-6));
    }
    // ONE GUITAR'S SIXTEENTHS: the guitar on every sixteenth of the last two bars, the others silent there.
    {
        const auto all = withTransition ("ONE GUITAR'S SIXTEENTHS, TWO BARS");
        auto count = 0;
        for (const auto& n : all[(size_t) ComposerLayer::guitar].notes)
            if (n.beat >= 24.0 - 1.0e-6)
                ++count;
        CHECK (count == 32);
        for (const auto l : { ComposerLayer::chords, ComposerLayer::bass, ComposerLayer::drums })
            checkQuietFrom (all[(size_t) l], 24.0, -1.0, 24.0);
    }
    // TOM SIXTEENTHS ON BEAT FOUR: only the drums changed, toms on 31, 31.25, 31.5, 31.75.
    {
        const auto all = withTransition ("TOM SIXTEENTHS ON BEAT FOUR");
        for (const auto l : { ComposerLayer::chords, ComposerLayer::bass, ComposerLayer::guitar })
            CHECK (sameNotes (all[(size_t) l], none[(size_t) l]));
        auto toms = 0;
        for (const auto& n : all[(size_t) ComposerLayer::drums].notes)
            if (n.beat >= 31.0 - 1.0e-6 && (n.pitch == 48 || n.pitch == 45 || n.pitch == 43 || n.pitch == 41))
                ++toms;
        CHECK (toms == 4);
    }
    // ONE BAR OF THE RIFF ALONE: the guitar as it was, the drums only hats in the last bar.
    {
        const auto all = withTransition ("ONE BAR OF THE RIFF ALONE, HATS HELD");
        CHECK (sameNotes (all[(size_t) ComposerLayer::guitar], none[(size_t) ComposerLayer::guitar]));
        for (const auto& n : all[(size_t) ComposerLayer::drums].notes)
            if (n.beat >= 28.0 - 1.0e-6)
                CHECK (n.pitch == 42);
    }
    // UNISON HITS, THEN HELD SILENCE: the last bar silent.
    {
        const auto all = withTransition ("UNISON HITS, THEN HELD SILENCE");
        for (const auto l : bandLanes)
            checkQuietFrom (all[(size_t) l], 28.0, -1.0, 28.0);
    }
}

TEST_CASE ("0.186.0: round six's shared options", "[sections][types][shared186]")
{
    const ComposerContext c;
    const auto spans = cleanSpans();   // (A minor: Am F C G, a bar each, 8 bars)
    const std::vector<std::pair<ComposerLayer, juce::StringArray>> added {
        { ComposerLayer::drums, { "FOUR ON THE FLOOR, CRASH ON BEAT FOUR", "KICK AND TOM QUARTERS, EIGHTHS ON THREE", "SHAKER THREE-EIGHTH PAIRS",
                                  "BACKBEAT DOUBLED ON THE E", "KICK BURSTS, BACKBEAT", "SNARE ON TWO, THREE-E, FOUR, FOUR-A",
                                  "HALF-TIME HATS WITH A FOUR-BAR KICK CYCLE" } },
        { ComposerLayer::chords, { "SIXTEENTH PIANO PULSE", "STEPPING EIGHTHS INTO A HELD NOTE, OCTAVES", "DOTTED CALL, PUSHED ANSWER",
                                   "STACCATO ONE-NOTE EIGHTHS OVER OCTAVE ROOTS", "PUMP BETWEEN TWO CHORDS", "OCTAVE ROOT AND TOP, CHORDS ON THE ANDS" } },
        { ComposerLayer::bass, { "DOTTED HALF AND TWO EIGHTHS", "STABS AT EACH GROUP'S START" } },
        { ComposerLayer::guitar, { "ROOT TREMOLO EVERY OTHER BAR", "TRADED SINGLES BETWEEN TWO GUITARS", "HIGH DYAD TREMOLO OVER STAGGERED PAIRS" } } };
    for (const auto& [section, type] : std::vector<std::pair<juce::String, juce::String>> { { "Chorus", "DRIVING" }, { "Verse", "CLEAN VERSE" } })
    {
        ComposerState s;
        applySectionType (s, section, type);
        for (const auto& [l, names] : added)
        {
            const auto extras = extraApproaches (l);
            const auto all = sectionApproaches (s, l);
            if (l == ComposerLayer::bass)
                CHECK (all[all.size() - 1] == "LOCKED WITH THE KICK");
            std::set<juce::String> seen;
            for (int i = 0; i < all.size(); ++i)
            {
                auto t = s;
                t.lane (l).approach = i;
                const auto idea = composeLayers (t, spans, c)[(size_t) l];
                juce::String k;
                for (const auto& n : idea.notes)
                    k << n.pitch << "@" << juce::roundToInt (n.beat * 96.0) << (n.harmony ? "h" : "") << ";";
                if (names.contains (all[i]))
                {
                    INFO (type << " " << all[i]);
                    CHECK (extras.contains (all[i]));
                    CHECK (! idea.notes.empty());
                    CHECK (idea.description.isNotEmpty());
                    for (const auto& n : idea.notes)
                        CHECK (n.beat + n.length <= 32.0 + 1.0e-6);
                    CHECK (seen.count (k) == 0);   // (different from every option before it)
                }
                seen.insert (k);
            }
            for (const auto& name : names)
                CHECK (all.contains (name));
        }
    }
    ComposerState s;
    applySectionType (s, "Chorus", "DRIVING");
    const auto play = [&] (ComposerLayer l, const juce::String& name)
    {
        auto t = s;
        const auto all = sectionApproaches (t, l);
        t.lane (l).approach = all.indexOf (name);
        const auto layers = composeLayers (t, spans, c);
        return layers[(size_t) l];
    };
    const auto at = [] (const LineIdea& idea, double beat, int pitch)
    {
        return std::any_of (idea.notes.begin(), idea.notes.end(), [&] (const LineNote& n) { return std::abs (n.beat - beat) < 1.0e-6 && n.pitch == pitch; });
    };
    // BACKBEAT DOUBLED ON THE E: the snare on 2 and its e, not on 3.
    {
        const auto d = play (ComposerLayer::drums, "BACKBEAT DOUBLED ON THE E");
        CHECK (at (d, 1.0, GmDrum::snare));
        CHECK (at (d, 1.25, GmDrum::snare));
        CHECK_FALSE (at (d, 2.0, GmDrum::snare));
    }
    // SHAKER THREE-EIGHTH PAIRS: the shaker on 1, 1-and and 2, not on 2-and.
    {
        const auto d = play (ComposerLayer::drums, "SHAKER THREE-EIGHTH PAIRS");
        CHECK (at (d, 0.5, 82));
        CHECK (at (d, 1.0, 82));
        CHECK_FALSE (at (d, 1.5, 82));
    }
    // HALF-TIME HATS WITH A FOUR-BAR KICK CYCLE: one kick in the first bar, more in the fourth.
    {
        const auto d = play (ComposerLayer::drums, "HALF-TIME HATS WITH A FOUR-BAR KICK CYCLE");
        const auto kicks = [&] (double from) { return std::count_if (d.notes.begin(), d.notes.end(), [&] (const LineNote& n) { return n.pitch == GmDrum::kick && n.beat >= from - 1.0e-6 && n.beat < from + 4.0 - 1.0e-6; }); };
        CHECK (kicks (0.0) == 1);
        CHECK (kicks (12.0) == 5);
        CHECK (at (d, 2.0, GmDrum::snare));
        CHECK_FALSE (at (d, 1.0, GmDrum::snare));
    }
    // THREE-SIXTEENTH STABS: the root (A) on 0, 0.25, 0.5, then 1.5.
    {
        const auto b = play (ComposerLayer::bass, "STABS AT EACH GROUP'S START");
        std::vector<double> starts;
        for (const auto& n : b.notes)
            if (n.beat < 4.0 - 1.0e-6)
            {
                starts.push_back (n.beat);
                CHECK (n.pitch % 12 == 9);
            }
        CHECK (starts == std::vector<double> { 0.0, 0.25, 0.5, 1.5, 1.75, 2.0, 3.0, 3.25 });
    }
    // TRADED SINGLES and the HIGH DYAD TREMOLO: a second guitar's notes for the lane's second track.
    for (const auto* name : { "TRADED SINGLES BETWEEN TWO GUITARS", "HIGH DYAD TREMOLO OVER STAGGERED PAIRS" })
    {
        INFO (name);
        const auto g = play (ComposerLayer::guitar, name);
        CHECK (std::any_of (g.notes.begin(), g.notes.end(), [] (const LineNote& n) { return n.harmony; }));
        CHECK (std::any_of (g.notes.begin(), g.notes.end(), [] (const LineNote& n) { return ! n.harmony && ! n.keyswitch; }));
    }
}

TEST_CASE ("0.194.0: round seven's verse types, every lane's options a different part", "[sections][types][verse194]")
{
    const ComposerContext c;
    const auto spans = cleanSpans();   // (A minor: Am F C G, a bar each, 8 bars; the guitar's low A 33)
    const std::vector<juce::String> acousticLed { "CHORD TO OPEN PEDAL, TAMBOURINE ONLY", "OFFBEAT STRUMS OVER A TOM TRESILLO", "LOW CHORD AND HIGH CLUSTER, BAR BY BAR",
                                                  "ACOUSTIC JOINS HALFWAY ON THE RIFF", "TWIN ACOUSTIC ARPEGGIOS", "FINGERPICKING, SHAKER AND HATS",
                                                  "HIGH ROLLED TRIADS OVER A UNISON LINE", "STAB CELL ON THE WEAK SIXTEENTHS", "DRONE PAIR AND HAMMER-ONS",
                                                  "CLEAN STRUM WITH FLICKS" };
    const std::vector<juce::String> electric { "HIGH OSTINATO, LOW RIFF EVERY OTHER BAR", "RIFF AFTER THE ONE, FOUR ON THE FLOOR", "STRINGS PULSE, GUITARS OUT",
                                               "SIX CHUGS, TWO HITS, A BAR OF RING", "PEDAL EIGHTHS, SUS4-TO-3 DYAD", "GAPPED CHUGS, TREMOLO IN THE GAPS",
                                               "GALLOP THEN TREMOLO NOTE", "CALL BAR, BASS ANSWER BAR" };
    std::vector<juce::String> names (acousticLed);
    names.insert (names.end(), electric.begin(), electric.end());
    const auto verse = sectionTypesFor ("Verse");
    REQUIRE (verse.size() == 235u);   // (0.213.0: fifteen more after them)
    CHECK (verse[verse.size() - 2].name == "DRONING");
    const auto key = [] (const LineIdea& idea)
    {
        juce::String k;
        for (const auto& n : idea.notes)
            k << n.pitch << "@" << juce::roundToInt (n.beat * 96.0) << "/" << juce::roundToInt (n.length * 96.0) << (n.harmony ? "h" : "") << ";";
        return k;
    };
    for (size_t i = 0; i < names.size(); ++i)
    {
        INFO (names[i]);
        CHECK (verse[62 + i].name == names[i]);
        REQUIRE (sectionTypeCalled (names[i]).has_value());
        CHECK (sectionTypeCalled (names[i])->band == SectionType::Band::verse);
        const auto led = i < acousticLed.size();
        ComposerState s;
        REQUIRE_FALSE (s.lane (ComposerLayer::acoustic).on);
        applySectionType (s, "Verse", names[i]);
        REQUIRE (s.sectionType == names[i]);
        // The acoustic-led types switch the ACOUSTIC lane on and write it; the electric ones leave it to its own styles.
        CHECK (s.lane (ComposerLayer::acoustic).on == led);
        CHECK (sectionTypeWritesLane (ComposerLayer::acoustic, s, c) == led);
        // (OUT first on the guitar where the song had no electric guitar)
        if (led && names[i] != "HIGH ROLLED TRIADS OVER A UNISON LINE" && names[i] != "STAB CELL ON THE WEAK SIXTEENTHS")
            CHECK (sectionApproaches (s, ComposerLayer::guitar)[0] == "OUT");
        for (const auto l : composerLayers())
        {
            const auto options = baseSectionApproaches (s, l);
            CHECK (sectionTypeWritesLane (l, s, c) == (l != ComposerLayer::melody && l != ComposerLayer::solo && l != ComposerLayer::lead && l != ComposerLayer::clean
                                                       && (l != ComposerLayer::acoustic || led)));
            if (options.isEmpty())
                continue;
            if (l == ComposerLayer::bass)
                CHECK (options[options.size() - 1] == "LOCKED WITH THE KICK");
            const auto choices = composerChoices (l, s, spans, c);
            REQUIRE (choices.size() == (size_t) sectionApproaches (s, l).size());
            std::set<juce::String> seen;
            for (size_t o = 0; o < choices.size(); ++o)
            {
                INFO (composerLayerName (l) << " " << o << " " << sectionApproaches (s, l)[(int) o]);
                CHECK (seen.insert (key (choices[o])).second);
                const auto name = sectionApproaches (s, l)[(int) o];
                if (name != "OUT" && name != "SILENT")
                    CHECK (! choices[o].notes.empty());
                if (l == ComposerLayer::acoustic)
                    CHECK (choices[o].part == LineIdea::Part::acoustic);
                for (const auto& n : choices[o].notes)
                    CHECK (n.beat < 32.0 - 1.0e-6);
            }
        }
    }

    const auto layersOf = [&] (const juce::String& type, int guitar, int bass, int drums, int acoustic = 0, int keys = 0)
    {
        ComposerState s;
        applySectionType (s, "Verse", type);
        s.lane (ComposerLayer::guitar).approach = guitar;
        s.lane (ComposerLayer::bass).approach = bass;
        s.lane (ComposerLayer::drums).approach = drums;
        s.lane (ComposerLayer::acoustic).approach = acoustic;
        s.lane (ComposerLayer::chords).approach = keys;
        return composeLayers (s, spans, c);
    };
    const auto starts = [] (const LineIdea& idea, double from, double to, bool harmony = false)
    {
        std::vector<double> out;
        for (const auto& n : idea.notes)
            if (n.beat >= from - 1.0e-6 && n.beat < to - 1.0e-6 && n.harmony == harmony && ! n.keyswitch
                && (out.empty() || std::abs (out.back() - n.beat) > 0.02))
                out.push_back (std::round (n.beat * 4.0) / 4.0);
        return out;
    };
    const auto pitches = [] (const LineIdea& idea)
    {
        std::set<int> out;
        for (const auto& n : idea.notes)
            out.insert (n.pitch);
        return out;
    };
    // CHORD TO OPEN PEDAL: no kit, only the tambourine (and the crashes); the acoustic plays.
    {
        const auto layers = layersOf ("CHORD TO OPEN PEDAL, TAMBOURINE ONLY", 0, 0, 0);
        CHECK (pitches (layers[(size_t) ComposerLayer::drums]) == std::set<int> { GmDrum::crash, 54 });
        CHECK (starts (layers[(size_t) ComposerLayer::drums], 0.0, 4.0) == std::vector<double> { 0.0, 1.0, 3.0 });
        CHECK (layers[(size_t) ComposerLayer::guitar].notes.empty());
        CHECK (! layers[(size_t) ComposerLayer::acoustic].notes.empty());
    }
    // OFFBEAT STRUMS OVER A TOM TRESILLO: the bass and the floor tom on x-----x---x-x-x-, no kick.
    {
        const auto layers = layersOf ("OFFBEAT STRUMS OVER A TOM TRESILLO", 0, 0, 0);
        const std::vector<double> tresillo { 0.0, 1.5, 2.5, 3.0, 3.5 };
        CHECK (starts (layers[(size_t) ComposerLayer::bass], 0.0, 4.0) == tresillo);
        LineIdea toms;
        for (const auto& n : layers[(size_t) ComposerLayer::drums].notes)
        {
            CHECK (n.pitch != GmDrum::kick);
            if (n.pitch == GmDrum::tomFloor)
                toms.notes.push_back (n);
        }
        CHECK (starts (toms, 0.0, 4.0) == tresillo);
    }
    // ACOUSTIC JOINS HALFWAY: the guitars out, the acoustic only from bar 5, the bass's riff from the start.
    {
        const auto layers = layersOf ("ACOUSTIC JOINS HALFWAY ON THE RIFF", 0, 0, 0);
        CHECK (layers[(size_t) ComposerLayer::guitar].notes.empty());
        const auto& a = layers[(size_t) ComposerLayer::acoustic];
        REQUIRE (! a.notes.empty());
        for (const auto& n : a.notes)
            CHECK (n.beat >= 16.0 - 1.0e-6);
        CHECK (starts (a, 16.0, 20.0) == std::vector<double> { 16.0, 16.25, 16.5, 16.75, 17.0, 17.5, 17.75, 18.0, 18.25, 18.5, 19.0, 19.25, 19.5, 19.75 });
        CHECK (starts (layers[(size_t) ComposerLayer::bass], 0.0, 4.0).size() == 14);
    }
    // TWIN ACOUSTIC ARPEGGIOS: the second acoustic (harmony notes) on the first's rhythm, from the second chord.
    {
        const auto layers = layersOf ("TWIN ACOUSTIC ARPEGGIOS", 0, 0, 0);
        const auto& a = layers[(size_t) ComposerLayer::acoustic];
        const std::vector<double> rhythm { 4.0, 4.5, 5.0, 5.5, 6.5, 7.0, 7.5 };
        CHECK (starts (a, 0.0, 4.0, true).empty());
        CHECK (starts (a, 4.0, 8.0) == rhythm);
        CHECK (starts (a, 4.0, 8.0, true) == rhythm);
        CHECK (layers[(size_t) ComposerLayer::bass].notes.front().beat >= 4.0 - 1.0e-6);
    }
    // RIFF AFTER THE ONE: the downbeat always empty, the kick on every beat, no snare in the first half.
    {
        const auto layers = layersOf ("RIFF AFTER THE ONE, FOUR ON THE FLOOR", 0, 0, 0);
        const auto& g = layers[(size_t) ComposerLayer::guitar];
        REQUIRE (! g.notes.empty());
        for (const auto& n : g.notes)
            CHECK (std::abs (std::fmod (n.beat, 4.0)) > 1.0e-6);
        auto kicks = 0;
        for (const auto& n : layers[(size_t) ComposerLayer::drums].notes)
        {
            if (n.pitch == GmDrum::kick)
            {
                ++kicks;
                CHECK (std::abs (n.beat - std::round (n.beat)) < 1.0e-6);
            }
            if (n.pitch == GmDrum::snare)
                CHECK (n.beat >= 16.0 - 1.0e-6);
        }
        CHECK (kicks == 32);
    }
    // SIX CHUGS: six sixteenths, two hits, then nothing struck in the next bar.
    {
        const auto layers = layersOf ("SIX CHUGS, TWO HITS, A BAR OF RING", 0, 0, 0);
        const auto& g = layers[(size_t) ComposerLayer::guitar];
        CHECK (starts (g, 0.0, 4.0) == std::vector<double> { 0.0, 0.25, 0.5, 0.75, 1.0, 1.25, 1.5, 2.0 });
        CHECK (starts (g, 4.0, 8.0).empty());
    }
    // STRINGS PULSE, GUITARS OUT: no bass, the guitar only from halfway, strings on every sixteenth.
    {
        const auto layers = layersOf ("STRINGS PULSE, GUITARS OUT", 0, 0, 0);
        CHECK (layers[(size_t) ComposerLayer::bass].notes.empty());
        for (const auto& n : layers[(size_t) ComposerLayer::guitar].notes)
            CHECK (n.beat >= 16.0 - 1.0e-6);
        CHECK (layers[(size_t) ComposerLayer::chords].notes.size() == 8 * 16 * 2);
    }
    // CALL BAR, BASS ANSWER BAR: the guitar silent every other bar, the bass's eight eighths there.
    {
        const auto layers = layersOf ("CALL BAR, BASS ANSWER BAR", 0, 0, 0);
        CHECK (starts (layers[(size_t) ComposerLayer::guitar], 0.0, 4.0) == std::vector<double> { 0.0, 2.5, 3.0, 3.5 });
        CHECK (starts (layers[(size_t) ComposerLayer::guitar], 4.0, 8.0).empty());
        CHECK (starts (layers[(size_t) ComposerLayer::bass], 4.0, 8.0).size() == 8);
    }
    // HIGH OSTINATO: the low riff only in every other bar; the second guitar's ostinato (harmony notes) all through.
    {
        const auto layers = layersOf ("HIGH OSTINATO, LOW RIFF EVERY OTHER BAR", 0, 0, 0);
        const auto& g = layers[(size_t) ComposerLayer::guitar];
        CHECK (starts (g, 0.0, 4.0) == std::vector<double> { 0.0, 0.5, 1.5, 3.0, 3.5 });
        CHECK (starts (g, 4.0, 8.0).empty());
        CHECK (starts (g, 4.0, 8.0, true).size() == 8);
    }
    // GAPPED CHUGS: the second guitar's tremolo only in the three bars after each chug bar.
    {
        const auto layers = layersOf ("GAPPED CHUGS, TREMOLO IN THE GAPS", 0, 0, 0);
        const auto& g = layers[(size_t) ComposerLayer::guitar];
        CHECK (starts (g, 0.0, 4.0, true).empty());
        CHECK (starts (g, 4.0, 8.0, true).size() == 12);
    }
}

TEST_CASE ("0.195.0: round seven's chorus types, every lane's options a different part", "[sections][types][chorus195]")
{
    const ComposerContext c;
    const auto spans = cleanSpans();   // (A minor: Am F C G, a bar each, 8 bars; the guitar's low A 33)
    const std::vector<juce::String> acousticLed { "BIG STRUMS UNDER POWER-CHORD QUARTERS", "FIFTH STACKS GROWING IN THE BAR", "STRUM, EACH CHANGE AN EIGHTH EARLY",
                                                  "SIXTEENTH STRUM, CHANGE ON THE E OF THREE", "BASS NOTE AND STRUM UNDER THE BAND", "TWO ACOUSTICS, TWO STRUMS",
                                                  "LILT IN THREES, POWER CHORDS ON TWO AND THREE", "BASS-STRING STRUM UNDER THE CHUGS", "THE VERSE'S RHYTHM AS POWER CHORDS" };
    const std::vector<juce::String> electric { "OPEN-STRING CHORD HITS", "SYNCOPATED OPEN STRUM OVER THE EIGHTHS", "WALTZ GROOVE ACROSS THREE BARS",
                                               "DOTTED CHORDS, THEN A BAR OF ROOT EIGHTHS", "HELD CHORD, PUSHED PAIRS", "HIT, THEN EIGHTHS OFF TWO-AND",
                                               "IN ON TWO, ANSWERS ON THE ANDS", "ONE, TWO, THEN TWO PUSHES", "HALF TIME, KICK ON TWO, HELD PAIRS" };
    const std::set<juce::String> noElectric { "FIFTH STACKS GROWING IN THE BAR", "STRUM, EACH CHANGE AN EIGHTH EARLY", "SIXTEENTH STRUM, CHANGE ON THE E OF THREE",
                                              "BASS NOTE AND STRUM UNDER THE BAND", "TWO ACOUSTICS, TWO STRUMS" };
    std::vector<juce::String> names (acousticLed);
    names.insert (names.end(), electric.begin(), electric.end());
    const auto chorus = sectionTypesFor ("Chorus");
    REQUIRE (chorus.size() == 200u);   // (0.214.0: ten more)
    CHECK (chorus[61].name == "KICK TRIPLE-SIXTEENTHS, SNARE AND CHINA ON THE ANDS");
    const auto key = [] (const LineIdea& idea)
    {
        juce::String k;
        for (const auto& n : idea.notes)
            k << n.pitch << "@" << juce::roundToInt (n.beat * 96.0) << "/" << juce::roundToInt (n.length * 96.0) << (n.harmony ? "h" : "") << ";";
        return k;
    };
    for (size_t i = 0; i < names.size(); ++i)
    {
        INFO (names[i]);
        CHECK (chorus[62 + i].name == names[i]);
        REQUIRE (sectionTypeCalled (names[i]).has_value());
        CHECK (sectionTypeCalled (names[i])->band == SectionType::Band::chorus);
        const auto led = i < acousticLed.size();
        ComposerState s;
        REQUIRE_FALSE (s.lane (ComposerLayer::acoustic).on);
        applySectionType (s, "Chorus", names[i]);
        REQUIRE (s.sectionType == names[i]);
        // The acoustic-led types switch the ACOUSTIC lane on and write it; the electric ones leave it to its own styles.
        CHECK (s.lane (ComposerLayer::acoustic).on == led);
        CHECK (sectionTypeWritesLane (ComposerLayer::acoustic, s, c) == led);
        CHECK ((sectionApproaches (s, ComposerLayer::guitar)[0] == "OUT") == (noElectric.count (names[i]) > 0));
        // The shared KICK ON THE STRUM under every type, never one of a type's own.
        CHECK (sectionApproaches (s, ComposerLayer::drums).contains ("KICK ON THE STRUM"));
        CHECK_FALSE (baseSectionApproaches (s, ComposerLayer::drums).contains ("KICK ON THE STRUM"));
        for (const auto l : composerLayers())
        {
            const auto options = baseSectionApproaches (s, l);
            CHECK (sectionTypeWritesLane (l, s, c) == (l != ComposerLayer::melody && l != ComposerLayer::solo && l != ComposerLayer::lead && l != ComposerLayer::clean
                                                       && (l != ComposerLayer::acoustic || led)));
            if (options.isEmpty())
                continue;
            if (l == ComposerLayer::bass)
                CHECK (options[options.size() - 1] == "LOCKED WITH THE KICK");
            for (const auto& shared : extraApproaches (l))   // (the types' own options differ from the shared ones)
                if (! sharedAsTheyAre199().contains (shared))   // (0.199.0: but the six shared under their own names)
                    CHECK_FALSE (options.contains (shared));
            const auto choices = composerChoices (l, s, spans, c);
            REQUIRE (choices.size() == (size_t) sectionApproaches (s, l).size());
            std::set<juce::String> seen;
            for (size_t o = 0; o < choices.size(); ++o)
            {
                INFO (composerLayerName (l) << " " << o << " " << sectionApproaches (s, l)[(int) o]);
                CHECK (seen.insert (key (choices[o])).second);
                const auto name = sectionApproaches (s, l)[(int) o];
                if (name != "OUT" && name != "SILENT")
                    CHECK (! choices[o].notes.empty());
                if (l == ComposerLayer::acoustic)
                    CHECK (choices[o].part == LineIdea::Part::acoustic);
                for (const auto& n : choices[o].notes)
                    CHECK (n.beat < 32.0 - 1.0e-6);
            }
        }
    }

    const auto layersOf = [&] (const juce::String& type, int guitar, int bass, int drums, int acoustic = 0, int keys = 0)
    {
        ComposerState s;
        applySectionType (s, "Chorus", type);
        s.lane (ComposerLayer::guitar).approach = guitar;
        s.lane (ComposerLayer::bass).approach = bass;
        s.lane (ComposerLayer::drums).approach = drums;
        s.lane (ComposerLayer::acoustic).approach = acoustic;
        s.lane (ComposerLayer::chords).approach = keys;
        return composeLayers (s, spans, c);
    };
    const auto starts = [] (const LineIdea& idea, double from, double to, bool harmony = false)
    {
        std::vector<double> out;
        for (const auto& n : idea.notes)
            if (n.beat >= from - 1.0e-6 && n.beat < to - 1.0e-6 && n.harmony == harmony && ! n.keyswitch
                && (out.empty() || std::abs (out.back() - n.beat) > 0.02))
                out.push_back (std::round (n.beat * 4.0) / 4.0);
        return out;
    };
    const auto hitsOf = [] (const LineIdea& idea, int pitch, double from, double to)
    {
        std::vector<double> out;
        for (const auto& n : idea.notes)
            if (n.pitch == pitch && n.beat >= from - 1.0e-6 && n.beat < to - 1.0e-6)
                out.push_back (std::round (n.beat * 4.0) / 4.0);
        return out;
    };
    using V = std::vector<double>;
    const auto g = (size_t) ComposerLayer::guitar, b = (size_t) ComposerLayer::bass, d = (size_t) ComposerLayer::drums, a = (size_t) ComposerLayer::acoustic;
    // BIG STRUMS: the distorted guitar on 2 and 3, never the downbeat; the kick on 1 and the a of 4, the snare on 3.
    {
        const auto layers = layersOf ("BIG STRUMS UNDER POWER-CHORD QUARTERS", 0, 0, 0);
        CHECK (starts (layers[g], 0.0, 4.0) == V { 1.0, 2.0 });
        CHECK (hitsOf (layers[d], GmDrum::kick, 0.0, 4.0) == V { 0.0, 3.75 });
        CHECK (hitsOf (layers[d], GmDrum::snare, 0.0, 4.0) == V { 2.0 });
        CHECK (! layers[a].notes.empty());
    }
    // STRUM, EACH CHANGE AN EIGHTH EARLY: the electric and the bass with every push (the bar's last eighth).
    {
        const auto layers = layersOf ("STRUM, EACH CHANGE AN EIGHTH EARLY", 1, 0, 0);
        CHECK (starts (layers[g], 0.0, 4.0) == V { 0.0, 3.5 });
        CHECK (starts (layers[g], 4.0, 8.0) == V { 6.0, 7.5 });
        CHECK (starts (layers[b], 0.0, 4.0) == V { 0.0, 3.5 });
        CHECK (hitsOf (layers[d], GmDrum::crash, 0.0, 8.0) == V { 3.5, 7.5 });
    }
    // BASS NOTE AND STRUM UNDER THE BAND: the kick on 1, 2-and, 3, 4-and, a crash every bar; the guitar out.
    {
        const auto layers = layersOf ("BASS NOTE AND STRUM UNDER THE BAND", 0, 0, 0);
        CHECK (layers[g].notes.empty());
        CHECK (hitsOf (layers[d], GmDrum::kick, 0.0, 4.0) == V { 0.0, 1.5, 2.0, 3.5 });
        CHECK (hitsOf (layers[d], GmDrum::crash, 0.0, 32.0).size() == 8);
    }
    // TWO ACOUSTICS: the second acoustic's syncopated strums (harmony notes) over the first's bass note and strum.
    {
        const auto both = layersOf ("TWO ACOUSTICS, TWO STRUMS", 0, 0, 0, 0)[a];
        const auto alone = layersOf ("TWO ACOUSTICS, TWO STRUMS", 0, 0, 0, 1)[a];
        CHECK (starts (both, 0.0, 4.0, true) == V { 0.0, 1.0, 2.5, 3.5 });
        CHECK (starts (both, 4.0, 8.0, true) == V { 4.0, 4.5, 5.0, 5.75, 6.0, 6.5, 7.0 });
        CHECK (! starts (both, 0.0, 4.0).empty());
        CHECK (starts (alone, 0.0, 4.0) == V { 0.0, 1.0, 2.5, 3.5 });
        CHECK (starts (alone, 0.0, 32.0, true).empty());
    }
    // LILT IN THREES: power chords on 2 and 3, the kick on 3 only, the bass on each three's start.
    {
        const auto layers = layersOf ("LILT IN THREES, POWER CHORDS ON TWO AND THREE", 0, 0, 0);
        CHECK (starts (layers[g], 0.0, 4.0) == V { 1.0, 2.0 });
        CHECK (hitsOf (layers[d], GmDrum::kick, 0.0, 4.0) == V { 2.0 });
        CHECK (starts (layers[b], 0.0, 4.0) == V { 0.0, 0.75, 1.5, 2.25, 3.0 });
    }
    // BASS-STRING STRUM UNDER THE CHUGS: the burst on 1, then eighths; the bass doubles it.
    {
        const auto layers = layersOf ("BASS-STRING STRUM UNDER THE CHUGS", 0, 0, 0);
        const V burst { 0.0, 0.25, 0.5, 1.0, 1.5, 2.0, 2.5, 3.0, 3.5 };
        CHECK (starts (layers[g], 0.0, 4.0) == burst);
        CHECK (starts (layers[b], 0.0, 4.0) == burst);
    }
    // THE VERSE'S RHYTHM AS POWER CHORDS: the flick strum's onsets.
    CHECK (starts (layersOf ("THE VERSE'S RHYTHM AS POWER CHORDS", 0, 0, 0)[g], 0.0, 4.0) == V { 0.0, 0.5, 1.0, 1.5, 1.75, 2.0, 2.5, 3.0, 3.5, 3.75 });
    // OPEN-STRING CHORD HITS: every open string on 3, its and and 4; the fourth bar rung from 3.
    {
        const auto layers = layersOf ("OPEN-STRING CHORD HITS", 0, 0, 0);
        CHECK (starts (layers[g], 0.0, 4.0) == V { 0.0, 2.0, 2.5, 3.0 });
        CHECK (starts (layers[g], 12.0, 16.0) == V { 12.0, 14.0 });
        std::set<int> at2;
        for (const auto& n : layers[g].notes)
            if (std::abs (n.beat - 2.0) < 1.0e-6)
                at2.insert (n.pitch);
        CHECK (at2 == std::set<int> (c.tuning.strings.begin(), c.tuning.strings.end()));
        CHECK (hitsOf (layers[d], GmDrum::kick, 0.0, 4.0) == V { 0.0, 2.0, 2.5, 3.0 });
    }
    // SYNCOPATED OPEN STRUM: the second guitar's strum on 1, 2, 2-a, 3-e, 3-and, 4 over straight eighths.
    {
        const auto layers = layersOf ("SYNCOPATED OPEN STRUM OVER THE EIGHTHS", 0, 0, 0);
        CHECK (starts (layers[g], 0.0, 4.0, true) == V { 0.0, 1.0, 1.75, 2.25, 2.5, 3.0 });
        CHECK (starts (layers[g], 0.0, 4.0).size() == 8);
    }
    // WALTZ GROOVE: chords every dotted quarter across the bar lines; the snare every twelve sixteenths.
    {
        const auto layers = layersOf ("WALTZ GROOVE ACROSS THREE BARS", 1, 0, 0);
        CHECK (starts (layers[g], 0.0, 12.0) == V { 0.0, 1.5, 3.0, 4.5, 6.0, 7.5, 9.0, 10.5 });
        CHECK (hitsOf (layers[d], GmDrum::snare, 0.0, 10.5) == V { 1.5, 4.5, 7.5 });
        CHECK (hitsOf (layers[d], GmDrum::snare, 10.5, 12.0).size() == 6);
    }
    // DOTTED CHORDS, THEN A BAR OF ROOT EIGHTHS: the last bar lifted a half step.
    {
        const auto layers = layersOf ("DOTTED CHORDS, THEN A BAR OF ROOT EIGHTHS", 0, 0, 0);
        CHECK (starts (layers[g], 0.0, 4.0) == V { 0.0, 1.5, 3.0 });
        CHECK (starts (layers[g], 4.0, 8.0) == V { 4.0, 4.5, 5.0, 5.5, 6.0, 6.5, 7.0, 7.25, 7.5 });
        int last = 0, before = 0;
        for (const auto& n : layers[g].notes)
        {
            if (std::abs (n.beat - 28.0) < 1.0e-6) last = last == 0 ? n.pitch : juce::jmin (last, n.pitch);
            if (std::abs (n.beat - 12.0) < 1.0e-6) before = before == 0 ? n.pitch : juce::jmin (before, n.pitch);
        }
        CHECK (last == before + 1);   // (bars 4 and 8 are both G: the eighth a half step up)
    }
    // HELD CHORD, PUSHED PAIRS: the pairs later each bar.
    {
        const auto layers = layersOf ("HELD CHORD, PUSHED PAIRS", 0, 0, 0);
        CHECK (starts (layers[g], 0.0, 4.0) == V { 0.0, 2.75, 3.25 });
        CHECK (starts (layers[g], 4.0, 8.0) == V { 7.0, 7.5 });
        CHECK (starts (layers[g], 8.0, 12.0) == V { 10.25, 10.75 });
        CHECK (starts (layers[b], 4.0, 8.0) == V { 7.0, 7.5 });
    }
    // HIT, THEN EIGHTHS OFF TWO-AND; IN ON TWO; ONE, TWO, THEN TWO PUSHES; HALF TIME, KICK ON TWO.
    CHECK (starts (layersOf ("HIT, THEN EIGHTHS OFF TWO-AND", 0, 0, 0)[g], 0.0, 4.0) == V { 0.0, 1.5, 2.0, 2.5, 3.0, 3.5 });
    {
        const auto layers = layersOf ("IN ON TWO, ANSWERS ON THE ANDS", 1, 0, 0);
        CHECK (starts (layers[g], 0.0, 4.0) == V { 1.0, 1.5, 2.0, 2.5, 3.0, 3.5 });
        CHECK (starts (layers[g], 0.0, 4.0, true) == V { 2.5, 3.5 });
        CHECK (starts (layers[b], 0.0, 4.0) == V { 2.5, 3.5 });
    }
    {
        const auto plain = layersOf ("ONE, TWO, THEN TWO PUSHES", 0, 0, 0)[g];
        const auto down = layersOf ("ONE, TWO, THEN TWO PUSHES", 1, 0, 0)[g];
        CHECK (starts (plain, 0.0, 4.0) == V { 0.0, 1.0, 2.75, 3.5 });
        CHECK (plain.notes.front().pitch == down.notes.front().pitch);
        int p16 = 0, d16 = 0;
        for (const auto& n : plain.notes)
            if (std::abs (n.beat - 16.0) < 1.0e-6) p16 = p16 == 0 ? n.pitch : juce::jmin (p16, n.pitch);
        for (const auto& n : down.notes)
            if (std::abs (n.beat - 16.0) < 1.0e-6) d16 = d16 == 0 ? n.pitch : juce::jmin (d16, n.pitch);
        CHECK ((d16 == p16 - 1 || d16 == p16 + 11));
    }
    {
        const auto layers = layersOf ("HALF TIME, KICK ON TWO, HELD PAIRS", 0, 0, 0);
        CHECK (starts (layers[g], 0.0, 4.0) == V { 0.0, 1.0, 1.5, 2.5, 3.0 });
        CHECK (hitsOf (layers[d], GmDrum::kick, 4.0, 8.0) == V { 5.0, 7.75 });
        CHECK (hitsOf (layers[d], GmDrum::snare, 4.0, 8.0) == V { 6.0 });
    }
    // KICK ON THE STRUM (shared): the kick on 1, 2, 2-and, 3-and and 4.
    {
        ComposerState s;
        applySectionType (s, "Chorus", "BIG STRUMS UNDER POWER-CHORD QUARTERS");
        s.lane (ComposerLayer::drums).approach = sectionApproaches (s, ComposerLayer::drums).indexOf ("KICK ON THE STRUM");
        const auto drums = composeLayers (s, spans, c)[d];
        CHECK (hitsOf (drums, GmDrum::kick, 0.0, 4.0) == V { 0.0, 1.0, 1.5, 2.5, 3.0 });
    }
    // FULL CHORDS ON 1, 4 AND 7 (DRIVING's guitar version): full chords on eighths 1, 4 and 7, a sixteenth run every
    // second bar down to the root, the bass doubling it.
    {
        ComposerState s;
        applySectionType (s, "Chorus", "DRIVING");
        const auto own = baseSectionApproaches (s, ComposerLayer::guitar);
        REQUIRE (own.contains ("FULL CHORDS ON 1, 4 AND 7"));
        CHECK (own.indexOf ("FULL CHORDS ON 1, 4 AND 7") == own.indexOf ("PUSHED FOUR-CHORD TURNAROUND") + 1);
        s.lane (ComposerLayer::guitar).approach = own.indexOf ("FULL CHORDS ON 1, 4 AND 7");
        s.lane (ComposerLayer::bass).approach = sectionApproaches (s, ComposerLayer::bass).indexOf ("DOUBLES THE GUITAR");
        const auto layers = composeLayers (s, spans, c);
        const auto& guitar = layers[g];
        std::map<int, int> perEighth;
        for (const auto& n : guitar.notes)
            if (n.beat < 4.0 - 1.0e-6)
                ++perEighth[juce::roundToInt (n.beat * 2.0)];
        CHECK (perEighth.size() == 8);
        for (const auto& [eighth, count] : perEighth)
            CHECK (count == (eighth == 0 || eighth == 3 || eighth == 6 ? 3 : 2));
        CHECK (starts (guitar, 4.0, 8.0) == V { 4.0, 4.5, 5.0, 5.5, 6.0, 6.25, 6.5, 6.75, 7.0, 7.25, 7.5, 7.75 });
        CHECK (starts (layers[b], 4.0, 8.0) == starts (guitar, 4.0, 8.0));
    }
}

TEST_CASE ("0.195.0: a built block given an acoustic-led type has the acoustic lane written onto its track, one undo step", "[sections][types][chorus195]")
{
    Song song;
    auto& studio = song.studio;
    buildChorusBass (studio);
    const auto place = *studio.getSongSectionPlace (2);
    const auto acousticTracks = [&]
    {
        std::vector<int> ids;
        for (const auto& t : studio.getProject().tracks)
            if (t.name == "Acoustic Guitar")
                ids.push_back (t.id);
        return ids;
    };
    const auto hasAcousticLane = [&]
    {
        const auto& lanes = studio.getSongSections().blocks[2].lanes;
        return std::any_of (lanes.begin(), lanes.end(), [] (const SongSection::Lane& l) { return l.layer == (int) ComposerLayer::acoustic; });
    };
    REQUIRE (acousticTracks().empty());

    // An electric type: no acoustic.
    REQUIRE (studio.setSongSectionType (2, "HELD CHORD, PUSHED PAIRS"));
    CHECK (acousticTracks().empty());
    CHECK_FALSE (hasAcousticLane());

    // An acoustic-led one: a track for the lane made as BUILD would, the lane written into the block.
    REQUIRE (studio.setSongSectionType (2, "BIG STRUMS UNDER POWER-CHORD QUARTERS"));
    CHECK (ComposerState::fromString (studio.getSongSections().blocks[2].recipe).lane (ComposerLayer::acoustic).on);
    const auto ids = acousticTracks();
    REQUIRE (ids.size() == 1);
    CHECK_FALSE (pitchesIn (studio, ids[0], place).empty());
    CHECK (hasAcousticLane());
    const auto strummed = pitchesIn (studio, ids[0], place);

    // One undo: the type before, and nothing on the acoustic track in the block.
    studio.undo();
    CHECK (studio.getSongSections().blocks[2].type == "HELD CHORD, PUSHED PAIRS");
    CHECK (pitchesIn (studio, ids[0], place).empty());
    studio.redo();
    CHECK (studio.getSongSections().blocks[2].type == "BIG STRUMS UNDER POWER-CHORD QUARTERS");
    CHECK (pitchesIn (studio, ids[0], place) == strummed);

    // Another acoustic-led type: the lane (now the block's) built again, on the same track.
    REQUIRE (studio.setSongSectionType (2, "FIFTH STACKS GROWING IN THE BAR"));
    CHECK (acousticTracks() == ids);
    CHECK_FALSE (pitchesIn (studio, ids[0], place).empty());
    CHECK (pitchesIn (studio, ids[0], place) != strummed);
}

TEST_CASE ("0.196.0: round seven's pre-chorus and post-chorus / interlude types, every lane's options a different part", "[sections][types][pre196]")
{
    const ComposerContext c;
    const auto spans = cleanSpans();   // (A minor: Am F C G, a bar each, 8 bars; the guitar's low A 33)
    const std::vector<juce::String> pres { "STRUMS AND STRINGS, DRUMS OUT", "ACOUSTIC EIGHTHS, THEN A STUTTER", "FULL ACOUSTIC EIGHTHS, 3+3+2 HIT, STOP",
                                           "OFF-THE-ONE EIGHTHS, BASS ON THE EDGES", "FOUR-STAGE BUILD" };
    const std::vector<juce::String> posts { "ACOUSTIC UNDER THE RIFF", "STRUM, THEN THE LOW-STRING WALK", "HIGH THIRDS OVER THE ARPEGGIO",
                                            "BURST ON ONE UNDER HELD TRIADS", "BELL ON THE DOTTED QUARTERS, GUITAR ALONE", "BASS BREAK, KICK ON THE QUARTERS",
                                            "ALTERNATING BLAST UNDER TREMOLO CHORDS" };
    const std::set<juce::String> led { "STRUMS AND STRINGS, DRUMS OUT", "ACOUSTIC EIGHTHS, THEN A STUTTER", "FULL ACOUSTIC EIGHTHS, 3+3+2 HIT, STOP",
                                       "ACOUSTIC UNDER THE RIFF", "STRUM, THEN THE LOW-STRING WALK", "HIGH THIRDS OVER THE ARPEGGIO" };
    const std::set<juce::String> noElectric { "STRUMS AND STRINGS, DRUMS OUT", "ACOUSTIC EIGHTHS, THEN A STUTTER", "FULL ACOUSTIC EIGHTHS, 3+3+2 HIT, STOP",
                                              "STRUM, THEN THE LOW-STRING WALK", "HIGH THIRDS OVER THE ARPEGGIO" };
    const auto pre = sectionTypesFor ("Pre-Chorus");
    const auto post = sectionTypesFor ("Post-Chorus");
    const auto interlude = sectionTypesFor ("Interlude");
    REQUIRE (pre.size() == 73 + sectionTypesFor ("Verse").size());
    CHECK (pre[30].name == "SIXTEENTHS UP A HALF STEP AFTER SIX");
    CHECK (post[22].name == "HELD SECOND CLUSTER, SIXTEENTH PICKUP");
    CHECK (post[50].name == "DRIVING");   // (0.292.0: three more)
    const auto key = [] (const LineIdea& idea)
    {
        juce::String k;
        for (const auto& n : idea.notes)
            k << n.pitch << "@" << juce::roundToInt (n.beat * 96.0) << "/" << juce::roundToInt (n.length * 96.0) << (n.harmony ? "h" : "") << ";";
        return k;
    };
    std::vector<std::pair<juce::String, juce::String>> all;   // (section, type)
    for (size_t i = 0; i < pres.size(); ++i)
    {
        CHECK (pre[31 + i].name == pres[i]);
        all.push_back ({ "Pre-Chorus", pres[i] });
    }
    for (size_t i = 0; i < posts.size(); ++i)
    {
        CHECK (post[23 + i].name == posts[i]);
        CHECK (interlude[23 + i].name == posts[i]);
        all.push_back ({ "Post-Chorus", posts[i] });
    }
    for (const auto& [section, type] : all)
    {
        INFO (type);
        REQUIRE (sectionTypeCalled (type).has_value());
        CHECK (sectionTypeCalled (type)->band == (section == "Pre-Chorus" ? SectionType::Band::preChorus : SectionType::Band::interlude));
        const auto isLed = led.count (type) > 0;
        ComposerState s;
        REQUIRE_FALSE (s.lane (ComposerLayer::acoustic).on);
        applySectionType (s, section, type);
        REQUIRE (s.sectionType == type);
        // The acoustic-led types switch the ACOUSTIC lane on and write it; the electric ones leave it to its own styles.
        CHECK (s.lane (ComposerLayer::acoustic).on == isLed);
        CHECK (sectionTypeWritesLane (ComposerLayer::acoustic, s, c) == isLed);
        CHECK ((sectionApproaches (s, ComposerLayer::guitar)[0] == "OUT") == (noElectric.count (type) > 0));
        CHECK (sectionApproaches (s, ComposerLayer::lead).isEmpty());   // (the lead plays its own styles)
        for (const auto l : composerLayers())
        {
            const auto options = baseSectionApproaches (s, l);
            CHECK (sectionTypeWritesLane (l, s, c) == (l != ComposerLayer::melody && l != ComposerLayer::solo && l != ComposerLayer::lead && l != ComposerLayer::clean
                                                       && (l != ComposerLayer::acoustic || isLed)));
            if (options.isEmpty())
                continue;
            if (l == ComposerLayer::bass)
                CHECK (options[options.size() - 1] == "LOCKED WITH THE KICK");
            if (l == ComposerLayer::drums)
                CHECK (options[0] != "OUT");
            for (const auto& shared : extraApproaches (l))   // (the types' own options differ from the shared ones)
                if (! sharedAsTheyAre199().contains (shared))   // (0.199.0: but the six shared under their own names)
                    CHECK_FALSE (options.contains (shared));
            const auto choices = composerChoices (l, s, spans, c);
            REQUIRE (choices.size() == (size_t) sectionApproaches (s, l).size());
            std::set<juce::String> seen;
            for (size_t o = 0; o < choices.size(); ++o)
            {
                INFO (composerLayerName (l) << " " << o << " " << sectionApproaches (s, l)[(int) o]);
                CHECK (seen.insert (key (choices[o])).second);
                const auto name = sectionApproaches (s, l)[(int) o];
                if (name != "OUT" && name != "SILENT")
                    CHECK (! choices[o].notes.empty());
                if (l == ComposerLayer::acoustic)
                    CHECK (choices[o].part == LineIdea::Part::acoustic);
                for (const auto& n : choices[o].notes)
                    CHECK (n.beat < 32.0 - 1.0e-6);
            }
        }
    }

    const auto layersOf = [&] (const juce::String& type, int guitar, int bass, int drums, int acoustic = 0, int keys = 0)
    {
        ComposerState s;
        applySectionType (s, std::find (pres.begin(), pres.end(), type) != pres.end() ? "Pre-Chorus" : "Post-Chorus", type);
        s.lane (ComposerLayer::guitar).approach = guitar;
        s.lane (ComposerLayer::bass).approach = bass;
        s.lane (ComposerLayer::drums).approach = drums;
        s.lane (ComposerLayer::acoustic).approach = acoustic;
        s.lane (ComposerLayer::chords).approach = keys;
        return composeLayers (s, spans, c);
    };
    const auto starts = [] (const LineIdea& idea, double from, double to, bool harmony = false)
    {
        std::vector<double> out;
        for (const auto& n : idea.notes)
            if (n.beat >= from - 1.0e-6 && n.beat < to - 1.0e-6 && n.harmony == harmony && ! n.keyswitch
                && (out.empty() || std::abs (out.back() - n.beat) > 0.02))
                out.push_back (std::round (n.beat * 4.0) / 4.0);
        return out;
    };
    const auto hitsOf = [] (const LineIdea& idea, int pitch, double from, double to)
    {
        std::vector<double> out;
        for (const auto& n : idea.notes)
            if (n.pitch == pitch && n.beat >= from - 1.0e-6 && n.beat < to - 1.0e-6)
                out.push_back (std::round (n.beat * 4.0) / 4.0);
        return out;
    };
    using V = std::vector<double>;
    const auto g = (size_t) ComposerLayer::guitar, b = (size_t) ComposerLayer::bass, d = (size_t) ComposerLayer::drums,
               a = (size_t) ComposerLayer::acoustic, k = (size_t) ComposerLayer::chords;
    // STRUMS AND STRINGS, DRUMS OUT: no kit but a ride swell on the last bar; the guitar and bass out; the acoustic plays.
    {
        const auto layers = layersOf ("STRUMS AND STRINGS, DRUMS OUT", 0, 0, 0);
        CHECK (layers[g].notes.empty());
        CHECK (layers[b].notes.empty());
        CHECK (hitsOf (layers[d], GmDrum::kick, 0.0, 32.0).empty());
        CHECK (hitsOf (layers[d], GmDrum::ride, 0.0, 28.0).empty());
        CHECK (hitsOf (layers[d], GmDrum::ride, 28.0, 32.0).size() == 16);
        CHECK (! layers[a].notes.empty());
        CHECK (layersOf ("STRUMS AND STRINGS, DRUMS OUT", 0, 0, 0, 1)[a].notes.size() > layers[a].notes.size());   // (a second's high thirds)
    }
    // ACOUSTIC EIGHTHS, THEN A STUTTER: eighths, then the fourth bar's stutter; the kick on every eighth, no snare.
    {
        const auto layers = layersOf ("ACOUSTIC EIGHTHS, THEN A STUTTER", 1, 0, 0);
        CHECK (starts (layers[a], 0.0, 4.0) == V { 0.0, 0.5, 1.0, 1.5, 2.0, 2.5, 3.0, 3.5 });
        const V stutter { 12.0, 12.25, 13.0, 13.5, 14.0, 14.5, 15.0, 15.25, 15.5, 15.75 };
        CHECK (starts (layers[a], 12.0, 16.0) == stutter);
        CHECK (starts (layers[g], 12.0, 16.0) == stutter);
        CHECK (starts (layers[b], 12.0, 16.0) == stutter);
        CHECK (hitsOf (layers[d], GmDrum::snare, 0.0, 32.0).empty());
        CHECK (hitsOf (layers[d], GmDrum::kick, 0.0, 4.0).size() == 8);
        CHECK (hitsOf (layers[d], GmDrum::openHat, 0.0, 4.0).size() == 8);
    }
    // FULL ACOUSTIC EIGHTHS, 3+3+2 HIT, STOP: the third bar's three hits, the last chord held; the drums with them.
    {
        const auto layers = layersOf ("FULL ACOUSTIC EIGHTHS, 3+3+2 HIT, STOP", 1, 0, 0);
        CHECK (starts (layers[a], 8.0, 12.0) == V { 8.0, 9.5, 11.0 });
        CHECK (starts (layers[a], 28.0, 32.0) == V { 28.0 });
        CHECK (starts (layers[g], 8.0, 12.0) == V { 8.0, 9.5, 11.0 });
        CHECK (starts (layers[b], 8.0, 12.0) == V { 8.0, 9.5, 11.0 });
        CHECK (hitsOf (layers[d], GmDrum::crash, 8.0, 12.0) == V { 8.0, 9.5, 11.0 });
        CHECK (hitsOf (layers[d], GmDrum::snare, 24.0, 28.0).size() == 8);   // (the roll into the stop)
        CHECK (hitsOf (layers[d], GmDrum::kick, 28.0, 32.0) == V { 28.0 });
    }
    // OFF-THE-ONE EIGHTHS: a bar of quarters, a bar coming in after the one; the bass on the entry and the pickup.
    {
        const auto layers = layersOf ("OFF-THE-ONE EIGHTHS, BASS ON THE EDGES", 0, 0, 0);
        CHECK (starts (layers[g], 0.0, 4.0) == V { 0.0, 1.0, 2.0, 3.0 });
        CHECK (starts (layers[g], 4.0, 8.0) == V { 4.5, 5.0, 5.5, 6.0, 7.5 });
        CHECK (starts (layers[b], 4.0, 8.0) == V { 4.5, 7.5 });
        CHECK (hitsOf (layers[d], GmDrum::kick, 0.0, 4.0) == V { 0.75, 1.75, 2.75, 3.75 });
        CHECK (hitsOf (layers[d], GmDrum::snare, 0.0, 4.0) == V { 1.0, 2.0, 3.0 });
        CHECK (hitsOf (layers[d], GmDrum::kick, 4.0, 8.0) == V { 4.5, 6.0, 6.5 });
    }
    // FOUR-STAGE BUILD: the second guitar's hit, then its cell; the kick on the quarters with no snare, then no kick.
    {
        const auto layers = layersOf ("FOUR-STAGE BUILD", 0, 0, 0);
        CHECK (starts (layers[g], 0.0, 8.0, true) == V { 0.0 });
        CHECK (starts (layers[g], 8.0, 16.0, true) == V { 8.0, 8.5, 11.0, 11.5, 14.0, 14.5 });
        CHECK (starts (layers[g], 0.0, 4.0).size() == 8);
        CHECK (hitsOf (layers[d], GmDrum::snare, 0.0, 16.0).empty());
        CHECK (hitsOf (layers[d], GmDrum::kick, 0.0, 4.0) == V { 0.0, 1.0, 2.0, 3.0 });
        CHECK (hitsOf (layers[d], GmDrum::snare, 16.0, 20.0) == V { 17.0, 19.0 });
        CHECK (hitsOf (layers[d], GmDrum::kick, 24.0, 32.0).empty());
        CHECK (hitsOf (layers[d], GmDrum::snare, 24.0, 28.0) == V { 24.0, 25.0, 26.0, 27.0 });
        CHECK (starts (layers[b], 0.0, 8.0) == V { 0.0 });   // (held two bars)
    }
    // ACOUSTIC UNDER THE RIFF: the guitar's riff, out every fourth bar while the bass plays it alone.
    {
        const auto layers = layersOf ("ACOUSTIC UNDER THE RIFF", 0, 0, 0);
        const V riff { 0.0, 0.5, 1.0, 1.25, 1.75, 2.25, 3.0, 3.5 };
        CHECK (starts (layers[g], 0.0, 4.0) == riff);
        CHECK (starts (layers[g], 12.0, 16.0).empty());
        CHECK (starts (layers[b], 12.0, 16.0).size() == riff.size());
        CHECK (hitsOf (layers[d], GmDrum::kick, 12.0, 16.0).empty());
        CHECK (! layers[a].notes.empty());
    }
    // STRUM, THEN THE LOW-STRING WALK: the chord and the bass line, then the climb and the pickup strums.
    {
        const auto layers = layersOf ("STRUM, THEN THE LOW-STRING WALK", 0, 0, 0);
        CHECK (layers[g].notes.empty());
        CHECK (layers[b].notes.empty());
        CHECK (starts (layers[a], 0.0, 4.0) == V { 0.0, 1.0, 1.5, 2.5, 3.0 });
        CHECK (starts (layers[a], 4.0, 8.0) == V { 4.5, 5.0, 5.5, 6.0, 6.5, 7.0, 7.5, 7.75 });
        CHECK (hitsOf (layers[d], GmDrum::kick, 4.0, 8.0) == V { 4.0 });
        CHECK (starts (layersOf ("STRUM, THEN THE LOW-STRING WALK", 0, 0, 0, 1)[a], 0.0, 32.0, true).size() > 0);
    }
    // HIGH THIRDS OVER THE ARPEGGIO: the second acoustic's thirds (harmony notes); the ride bell on the quarters only.
    {
        const auto layers = layersOf ("HIGH THIRDS OVER THE ARPEGGIO", 0, 0, 0);
        CHECK (! starts (layers[a], 0.0, 32.0, true).empty());
        CHECK (! starts (layers[a], 0.0, 32.0).empty());
        CHECK (hitsOf (layers[d], GmDrum::rideBell, 0.0, 4.0) == V { 0.0, 1.0, 2.0, 3.0 });
        CHECK (hitsOf (layers[d], GmDrum::kick, 0.0, 32.0).empty());
    }
    // BURST ON ONE: five sixteenths on 1; kick and snare together on 2 and 4; the keys' triad and octave held.
    {
        const auto layers = layersOf ("BURST ON ONE UNDER HELD TRIADS", 0, 0, 0);
        CHECK (starts (layers[g], 0.0, 4.0) == V { 0.0, 0.25, 0.5, 0.75, 1.0 });
        CHECK (hitsOf (layers[d], GmDrum::kick, 0.0, 4.0) == V { 1.0, 3.0 });
        CHECK (hitsOf (layers[d], GmDrum::snare, 0.0, 4.0) == V { 1.0, 3.0 });
        CHECK (starts (layers[k], 0.0, 4.0) == V { 0.0 });
        CHECK (starts (layersOf ("BURST ON ONE UNDER HELD TRIADS", 1, 0, 0)[g], 0.0, 4.0, true).size() == 5);
    }
    // BELL ON THE DOTTED QUARTERS: the bell on 1, 2-and and 4; the bass and the kick in from halfway.
    {
        const auto layers = layersOf ("BELL ON THE DOTTED QUARTERS, GUITAR ALONE", 0, 0, 0);
        CHECK (hitsOf (layers[d], GmDrum::rideBell, 0.0, 4.0) == V { 0.0, 1.5, 3.0 });
        CHECK (hitsOf (layers[d], GmDrum::kick, 0.0, 16.0).empty());
        CHECK (! hitsOf (layers[d], GmDrum::kick, 16.0, 20.0).empty());
        CHECK (starts (layers[b], 0.0, 16.0).empty());
        CHECK (starts (layers[b], 16.0, 20.0) == V { 16.0 });
        CHECK (starts (layers[g], 0.0, 4.0).size() == 8);
    }
    // BASS BREAK: the bass alone; the guitar only on the last bar's unison fill; no snare until it.
    {
        const auto layers = layersOf ("BASS BREAK, KICK ON THE QUARTERS", 0, 0, 0);
        CHECK (starts (layers[g], 0.0, 28.0).empty());
        const V fill { 28.0, 28.5, 28.75, 29.25, 29.5, 30.0, 30.5, 31.0, 31.25, 31.5, 31.75 };
        CHECK (starts (layers[g], 28.0, 32.0) == fill);
        CHECK (starts (layers[b], 28.0, 32.0) == fill);
        CHECK (starts (layers[b], 0.0, 1.0) == V { 0.0, 0.25 });
        CHECK (hitsOf (layers[d], GmDrum::snare, 0.0, 28.0).empty());
        CHECK (hitsOf (layers[d], GmDrum::kick, 0.0, 4.0) == V { 0.0, 1.0, 2.0, 3.0 });
    }
    // ALTERNATING BLAST: the snare on the beats, the kick between; kick sixteenths from the fifth bar; the eighth bar's stabs.
    {
        const auto layers = layersOf ("ALTERNATING BLAST UNDER TREMOLO CHORDS", 0, 0, 0);
        CHECK (hitsOf (layers[d], GmDrum::snare, 0.0, 4.0) == V { 0.0, 1.0, 2.0, 3.0 });
        CHECK (hitsOf (layers[d], GmDrum::kick, 0.0, 4.0) == V { 0.5, 1.5, 2.5, 3.5 });
        CHECK (hitsOf (layers[d], GmDrum::kick, 16.0, 20.0).size() == 16);
        CHECK (starts (layers[g], 0.0, 4.0).size() == 16);
        CHECK (starts (layers[g], 0.0, 4.0, true).size() == 16);
        CHECK (starts (layers[g], 28.0, 32.0) == V { 28.0, 28.25, 28.5, 28.75, 29.0, 29.25, 29.5, 29.75, 31.0, 31.5 });
        CHECK (hitsOf (layers[d], GmDrum::crash, 28.0, 32.0) == V { 31.0, 31.5 });
    }
}

TEST_CASE ("0.197.0: round seven's bridge and breakdown types, every lane's options a different part", "[sections][types][bridge197]")
{
    const ComposerContext c;
    const auto spans = cleanSpans();   // (A minor: Am F C G, a bar each, 8 bars; the guitar's low A 33)
    const std::vector<juce::String> bridges { "DOWN TO THE ACOUSTIC", "HIGH ARPEGGIO OVER A HELD STRUM", "PICKED UNISON ARPEGGIO, DRUMS OUT",
                                              "KIT-LED BRIDGE, TWO-NOTE STABS", "FIXED HIGH NOTE OVER A WALKING LOW NOTE",
                                              "DISPLACED HALF-TIME BACKBEAT, CHROMATIC CLIMB", "TOM CARPET, SNARE ON THE OFF-BEATS",
                                              "REPEATED-NOTE LINE IN 3+3+2", "CHORDS UNDER A HELD HIGH THIRD" };
    const std::vector<juce::String> breakdowns { "ONE ACOUSTIC ALONE", "HELD HIT, UNISON SIXTEENTH PICKUP", "THE BAND ANSWERS ON THE LAST EIGHTH",
                                                 "TOMS, SIDESTICK AND CLAPS", "WIDE CHORD RUNG OVER THE CHUG" };
    const std::set<juce::String> led { "DOWN TO THE ACOUSTIC", "HIGH ARPEGGIO OVER A HELD STRUM", "PICKED UNISON ARPEGGIO, DRUMS OUT", "ONE ACOUSTIC ALONE" };
    const std::set<juce::String> noElectric { "DOWN TO THE ACOUSTIC", "PICKED UNISON ARPEGGIO, DRUMS OUT", "ONE ACOUSTIC ALONE" };
    const std::set<juce::String> withLead { "REPEATED-NOTE LINE IN 3+3+2", "CHORDS UNDER A HELD HIGH THIRD" };
    const auto bridge = sectionTypesFor ("Bridge");
    const auto breakdown = sectionTypesFor ("Breakdown");
    CHECK (bridge[bridge.size() - 3 - 12 - 25 - 22 - 6 - 1 - 3 - 12 - bridges.size() - 1].name == "RIDE AND BASS SIXTEENTHS UNDER A CLEAN ARPEGGIO");
    CHECK (bridge[bridge.size() - 3].name == "CREEP");
    CHECK (breakdown[breakdown.size() - 2 - 4 - 12 - 12 - 3 - 6 - 2 - 2 - breakdowns.size() - 1].name == "HALF-STEP FALL OVER THE OPEN ROOT");
    CHECK (breakdown[breakdown.size() - 2].name == "HEAVY CHUG");
    const auto key = [] (const LineIdea& idea)
    {
        juce::String k;
        for (const auto& n : idea.notes)
            k << n.pitch << "@" << juce::roundToInt (n.beat * 96.0) << "/" << juce::roundToInt (n.length * 96.0) << (n.harmony ? "h" : "") << ";";
        return k;
    };
    std::vector<std::pair<juce::String, juce::String>> all;   // (section, type)
    for (size_t i = 0; i < bridges.size(); ++i)
    {
        CHECK (bridge[bridge.size() - 3 - 12 - 25 - 22 - 6 - 1 - 3 - 12 - bridges.size() + i].name == bridges[i]);   // (before CREEP, OPEN CHORDS, DRONING)
        all.push_back ({ "Bridge", bridges[i] });
    }
    for (size_t i = 0; i < breakdowns.size(); ++i)
    {
        CHECK (breakdown[breakdown.size() - 2 - 4 - 12 - 12 - 3 - 6 - 2 - 2 - breakdowns.size() + i].name == breakdowns[i]);   // (before HEAVY CHUG, STACCATO CHUG)
        all.push_back ({ "Breakdown", breakdowns[i] });
    }
    CHECK (sectionTypeNamed ("Middle 8", "TOM CARPET, SNARE ON THE OFF-BEATS").has_value());
    CHECK (sectionTypeNamed ("Interlude", "DOWN TO THE ACOUSTIC").has_value());   // (an interlude takes the bridge's types)
    CHECK_FALSE (sectionTypeNamed ("Verse", "ONE ACOUSTIC ALONE").has_value());
    for (const auto& [section, type] : all)
    {
        INFO (type);
        REQUIRE (sectionTypeCalled (type).has_value());
        CHECK (sectionTypeCalled (type)->band == (section == "Bridge" ? SectionType::Band::bridge : SectionType::Band::breakdown));
        const auto isLed = led.count (type) > 0;
        ComposerState s;
        REQUIRE_FALSE (s.lane (ComposerLayer::acoustic).on);
        applySectionType (s, section, type);
        REQUIRE (s.sectionType == type);
        // The acoustic-led types switch the ACOUSTIC lane on and write it; the electric ones leave it to its own styles.
        CHECK (s.lane (ComposerLayer::acoustic).on == isLed);
        CHECK (sectionTypeWritesLane (ComposerLayer::acoustic, s, c) == isLed);
        CHECK ((sectionApproaches (s, ComposerLayer::guitar)[0] == "OUT") == (noElectric.count (type) > 0));
        CHECK (sectionApproaches (s, ComposerLayer::lead).isEmpty() == (withLead.count (type) == 0));
        for (const auto l : composerLayers())
        {
            const auto options = baseSectionApproaches (s, l);
            CHECK (sectionTypeWritesLane (l, s, c) == (l != ComposerLayer::melody && l != ComposerLayer::solo && l != ComposerLayer::clean
                                                       && (l != ComposerLayer::lead || withLead.count (type) > 0)
                                                       && (l != ComposerLayer::acoustic || isLed)));
            if (options.isEmpty())
                continue;
            if (l == ComposerLayer::bass)
                CHECK (options[options.size() - 1] == "LOCKED WITH THE KICK");
            if (l == ComposerLayer::drums)
                CHECK (options[0] != "OUT");
            for (const auto& shared : extraApproaches (l))   // (the types' own options differ from the shared ones)
                if (! sharedAsTheyAre199().contains (shared))   // (0.199.0: but the six shared under their own names)
                    CHECK_FALSE (options.contains (shared));
            const auto choices = composerChoices (l, s, spans, c);
            REQUIRE (choices.size() == (size_t) sectionApproaches (s, l).size());
            std::set<juce::String> seen;
            for (size_t o = 0; o < choices.size(); ++o)
            {
                INFO (composerLayerName (l) << " " << o << " " << sectionApproaches (s, l)[(int) o]);
                CHECK (seen.insert (key (choices[o])).second);
                const auto name = sectionApproaches (s, l)[(int) o];
                if (name != "OUT" && name != "SILENT")
                    CHECK (! choices[o].notes.empty());
                if (l == ComposerLayer::acoustic)
                    CHECK (choices[o].part == LineIdea::Part::acoustic);
                for (const auto& n : choices[o].notes)
                    CHECK (n.beat < 32.0 - 1.0e-6);
            }
        }
    }

    const auto layersOf = [&] (const juce::String& type, int guitar, int bass, int drums, int acoustic = 0, int keys = 0, int lead = 0)
    {
        ComposerState s;
        applySectionType (s, std::find (bridges.begin(), bridges.end(), type) != bridges.end() ? "Bridge" : "Breakdown", type);
        s.lane (ComposerLayer::guitar).approach = guitar;
        s.lane (ComposerLayer::bass).approach = bass;
        s.lane (ComposerLayer::drums).approach = drums;
        s.lane (ComposerLayer::acoustic).approach = acoustic;
        s.lane (ComposerLayer::chords).approach = keys;
        s.lane (ComposerLayer::lead).approach = lead;
        s.lane (ComposerLayer::lead).on = true;
        return composeLayers (s, spans, c);
    };
    const auto starts = [] (const LineIdea& idea, double from, double to, bool harmony = false)
    {
        std::vector<double> out;
        for (const auto& n : idea.notes)
            if (n.beat >= from - 1.0e-6 && n.beat < to - 1.0e-6 && n.harmony == harmony && ! n.keyswitch
                && (out.empty() || std::abs (out.back() - n.beat) > 0.02))
                out.push_back (std::round (n.beat * 4.0) / 4.0);
        return out;
    };
    const auto hitsOf = [] (const LineIdea& idea, int pitch, double from, double to)
    {
        std::vector<double> out;
        for (const auto& n : idea.notes)
            if (n.pitch == pitch && n.beat >= from - 1.0e-6 && n.beat < to - 1.0e-6)
                out.push_back (std::round (n.beat * 4.0) / 4.0);
        return out;
    };
    using V = std::vector<double>;
    const auto g = (size_t) ComposerLayer::guitar, b = (size_t) ComposerLayer::bass, d = (size_t) ComposerLayer::drums,
               a = (size_t) ComposerLayer::acoustic, k = (size_t) ComposerLayer::chords, ld = (size_t) ComposerLayer::lead;
    constexpr int clap = 39, shaker = 82;
    // DOWN TO THE ACOUSTIC: the acoustic alone at first, the shaker and hats from halfway, the last bar one strum rung.
    {
        const auto layers = layersOf ("DOWN TO THE ACOUSTIC", 0, 0, 0);
        CHECK (layers[g].notes.empty());
        CHECK (starts (layers[b], 0.0, 16.0).empty());
        CHECK (layers[d].notes.size() > 0);
        CHECK (hitsOf (layers[d], shaker, 0.0, 16.0).empty());
        CHECK (hitsOf (layers[d], shaker, 16.0, 20.0).size() == 8);
        CHECK (hitsOf (layers[d], GmDrum::kick, 16.0, 20.0) == V { 16.0 });
        CHECK (starts (layers[a], 28.0, 32.0) == V { 28.0 });
        CHECK (! starts (layers[a], 0.0, 4.0).empty());
        CHECK (starts (layers[k], 0.0, 24.0).empty());
    }
    // HIGH ARPEGGIO OVER A HELD STRUM: the tonic strum once every four bars, a second acoustic's picking over it, then the tied strum.
    {
        const auto layers = layersOf ("HIGH ARPEGGIO OVER A HELD STRUM", 0, 0, 0);
        CHECK (starts (layers[a], 0.0, 16.0) == V { 0.0 });
        CHECK (starts (layers[a], 0.0, 4.0, true) == V { 0.0, 0.5, 1.0, 1.5, 2.0, 3.0, 3.5 });
        CHECK (starts (layers[a], 4.0, 8.0, true) == V { 4.0, 4.5, 5.0, 5.5, 6.5, 7.0, 7.5 });
        CHECK (starts (layers[a], 16.0, 32.0, true).empty());
        CHECK (starts (layers[a], 16.0, 32.0).size() > 4);
        CHECK (hitsOf (layers[d], GmDrum::crash, 0.0, 32.0) == V { 0.0, 16.0 });
        CHECK (starts (layers[g], 0.0, 4.0) == V { 0.0, 0.5, 1.0, 1.5, 2.0, 3.0, 3.5 });
    }
    // PICKED UNISON ARPEGGIO: the bass note on 1, five picks from the and of 2, the second in unison; no kit but the swell.
    {
        const auto layers = layersOf ("PICKED UNISON ARPEGGIO, DRUMS OUT", 0, 0, 0);
        CHECK (starts (layers[a], 0.0, 4.0) == V { 0.0, 1.5, 2.0, 2.5, 3.0, 3.5 });
        CHECK (starts (layers[a], 0.0, 4.0, true) == V { 0.0, 1.5, 2.0, 2.5, 3.0, 3.5 });
        CHECK (hitsOf (layers[d], GmDrum::kick, 0.0, 32.0).empty());
        CHECK (hitsOf (layers[d], GmDrum::crash2, 28.0, 32.0).size() == 8);
        CHECK (layers[g].notes.empty());
        CHECK (layers[b].notes.empty());
        CHECK (layersOf ("PICKED UNISON ARPEGGIO, DRUMS OUT", 0, 0, 0, 1)[a].notes.size() < layers[a].notes.size());
    }
    // KIT-LED BRIDGE: four on the floor, no snare until near the end; the stabs from the third bar, every other bar.
    {
        const auto layers = layersOf ("KIT-LED BRIDGE, TWO-NOTE STABS", 0, 0, 0);
        CHECK (hitsOf (layers[d], GmDrum::kick, 0.0, 4.0) == V { 0.0, 1.0, 2.0, 3.0 });
        CHECK (hitsOf (layers[d], GmDrum::snare, 0.0, 20.0).empty());
        CHECK (hitsOf (layers[d], GmDrum::snare, 20.0, 24.0) == V { 21.0, 23.0 });
        CHECK (hitsOf (layers[d], GmDrum::snare, 24.0, 32.0).size() == 32);
        CHECK (hitsOf (layers[d], GmDrum::tomFloor, 0.0, 16.0).empty());
        CHECK (hitsOf (layers[d], GmDrum::tomFloor, 16.0, 20.0) == V { 18.0 });
        CHECK (starts (layers[g], 0.0, 8.0).empty());
        CHECK (starts (layers[g], 8.0, 12.0) == V { 8.0, 8.5, 11.5 });
        CHECK (starts (layers[g], 12.0, 16.0).empty());
        CHECK (starts (layers[b], 8.0, 12.0) == V { 8.0, 8.5, 11.5 });
    }
    // FIXED HIGH NOTE: the key's note high on every eighth over a low note held a bar; the drums in thirds.
    {
        const auto layers = layersOf ("FIXED HIGH NOTE OVER A WALKING LOW NOTE", 0, 0, 0);
        CHECK (starts (layers[g], 0.0, 4.0) == V { 0.0, 0.5, 1.0, 1.5, 2.0, 2.5, 3.0, 3.5 });
        std::set<int> high;
        for (const auto& n : layers[g].notes)
            if (n.pitch > 50)
                high.insert (n.pitch);
        CHECK (high.size() == 1);
        CHECK (layers[d].notes.empty() == false);
        CHECK (hitsOf (layers[d], GmDrum::ride, 0.0, 8.0).empty());
        CHECK (hitsOf (layers[d], GmDrum::snare, 24.0, 28.0).size() == 8);
        CHECK (starts (layersOf ("FIXED HIGH NOTE OVER A WALKING LOW NOTE", 1, 0, 0)[g], 0.0, 32.0, true).size() == 8);
    }
    // DISPLACED HALF-TIME BACKBEAT: the snare on 2-and and 4-and; the climb's figure a half step a bar.
    {
        const auto layers = layersOf ("DISPLACED HALF-TIME BACKBEAT, CHROMATIC CLIMB", 0, 0, 0);
        CHECK (hitsOf (layers[d], GmDrum::snare, 0.0, 4.0) == V { 1.5, 3.5 });
        CHECK (hitsOf (layers[d], GmDrum::kick, 0.0, 8.0) == V { 0.5, 3.0, 4.0, 5.0, 6.5, 7.0 });
        CHECK (starts (layers[g], 0.0, 4.0) == V { 0.0 });
        const V figure { 20.0, 21.0, 21.5, 23.0, 23.5 };
        CHECK (starts (layers[g], 20.0, 24.0) == figure);
        CHECK (starts (layers[b], 20.0, 24.0) == figure);
        int lowA = 0, lowB = 0;
        for (const auto& n : layers[g].notes)
        {
            if (std::abs (n.beat - 20.0) < 0.01) lowA = lowA == 0 ? n.pitch : juce::jmin (lowA, n.pitch);
            if (std::abs (n.beat - 24.0) < 0.01) lowB = lowB == 0 ? n.pitch : juce::jmin (lowB, n.pitch);
        }
        CHECK (lowB - lowA == 1);
    }
    // TOM CARPET: no kick, the floor toms in threes, the snare and a crash off the beat.
    {
        const auto layers = layersOf ("TOM CARPET, SNARE ON THE OFF-BEATS", 0, 0, 0);
        CHECK (hitsOf (layers[d], GmDrum::kick, 0.0, 32.0).empty());
        CHECK (hitsOf (layers[d], GmDrum::snare, 0.0, 4.0) == V { 1.0, 2.5, 3.5 });
        CHECK (hitsOf (layers[d], GmDrum::tomFloor, 0.0, 4.0) == V { 0.0, 1.5, 3.0 });
        CHECK (starts (layers[g], 0.0, 4.0).size() == 16);
        CHECK (starts (layers[b], 0.0, 4.0).size() == 16);
        CHECK (starts (layersOf ("TOM CARPET, SNARE ON THE OFF-BEATS", 1, 0, 0)[g], 0.0, 4.0, true).size() == 16);
    }
    // REPEATED-NOTE LINE: the lead's 3+3+2 groups on three pitches, then the answer; power eighths under it.
    {
        const auto layers = layersOf ("REPEATED-NOTE LINE IN 3+3+2", 1, 0, 0);
        CHECK (starts (layers[ld], 0.0, 4.0) == V { 0.0, 0.5, 1.0, 1.5, 2.0, 2.5, 3.0, 3.5 });
        std::vector<int> pitches;
        for (const auto& n : layers[ld].notes)
            if (n.beat < 4.0 - 1.0e-6)
                pitches.push_back (n.pitch);
        REQUIRE (pitches.size() == 8);
        CHECK ((pitches[0] == pitches[1] && pitches[1] == pitches[2] && pitches[3] == pitches[4] && pitches[4] == pitches[5] && pitches[6] == pitches[7]));
        CHECK ((pitches[2] != pitches[3] && pitches[5] != pitches[6]));
        CHECK (starts (layers[ld], 4.0, 8.0) == V { 4.0, 4.75, 5.25, 6.0, 6.75, 7.25 });
        CHECK (starts (layers[g], 0.0, 4.0).size() == 8);
        CHECK (hitsOf (layers[d], GmDrum::kick, 0.0, 4.0).size() == 8);
        CHECK (hitsOf (layers[d], GmDrum::snare, 0.0, 4.0) == V { 2.0 });
        CHECK (starts (layersOf ("REPEATED-NOTE LINE IN 3+3+2", 0, 0, 0)[g], 0.0, 8.0, true) == V { 0.0, 0.5, 1.0, 1.5, 2.0, 2.5, 3.0, 3.5, 4.0, 4.75, 5.25, 6.0, 6.75, 7.25 });
    }
    // CHORDS UNDER A HELD HIGH THIRD: 1, 3, the a of 4, then 2, 3, 4; the third held a bar; the kick on 1 or 2 and the a of 4.
    {
        const auto layers = layersOf ("CHORDS UNDER A HELD HIGH THIRD", 0, 0, 0);
        CHECK (starts (layers[g], 0.0, 8.0) == V { 0.0, 2.0, 3.75, 5.0, 6.0, 7.0 });
        CHECK (starts (layers[b], 0.0, 8.0) == V { 0.0, 2.0, 3.75, 5.0, 6.0, 7.0 });
        CHECK (starts (layers[ld], 0.0, 8.0) == V { 0.0, 4.0 });
        REQUIRE (! layers[ld].notes.empty());
        CHECK (layers[ld].notes[0].pitch % 12 == 0);   // (A minor's third: C)
        CHECK (hitsOf (layers[d], GmDrum::kick, 0.0, 8.0) == V { 0.0, 3.75, 5.0, 7.75 });
        CHECK (hitsOf (layers[d], GmDrum::snare, 0.0, 8.0) == V { 2.0, 6.0 });
        CHECK (hitsOf (layers[d], GmDrum::ride, 0.0, 4.0) == V { 0.0, 1.0, 2.0, 3.0 });
    }
    // ONE ACOUSTIC ALONE: the acoustic's tied strum; the kick and tom on 1 then on 2, the snare and clap on 3.
    {
        const auto layers = layersOf ("ONE ACOUSTIC ALONE", 0, 0, 0);
        CHECK (layers[g].notes.empty());
        CHECK (layers[b].notes.empty());
        CHECK (! layers[a].notes.empty());
        CHECK (hitsOf (layers[d], GmDrum::kick, 0.0, 8.0) == V { 0.0, 5.0 });
        CHECK (hitsOf (layers[d], clap, 0.0, 8.0) == V { 2.0, 6.0 });
        CHECK (hitsOf (layers[d], clap, 28.0, 32.0) == V { 30.0, 31.0 });
        CHECK (hitsOf (layers[d], GmDrum::snare, 0.0, 4.0) == V { 2.0 });
    }
    // HELD HIT: the hit held three beats and four sixteenths on 4, four times; then the stream; then one hit.
    {
        const auto layers = layersOf ("HELD HIT, UNISON SIXTEENTH PICKUP", 0, 0, 0);
        const V held { 0.0, 3.0, 3.25, 3.5, 3.75 };
        CHECK (starts (layers[g], 0.0, 4.0) == held);
        CHECK (starts (layers[b], 0.0, 4.0) == held);
        CHECK (starts (layers[g], 16.0, 20.0).size() == 16);
        CHECK (starts (layers[g], 28.0, 32.0) == V { 28.0 });
        CHECK (hitsOf (layers[d], GmDrum::snare, 0.0, 4.0).size() == 12);
        CHECK (hitsOf (layers[d], GmDrum::kick, 0.0, 4.0) == held);
        CHECK (hitsOf (layers[d], GmDrum::kick, 28.0, 32.0) == V { 28.0 });
    }
    // THE BAND ANSWERS: the riff alone; every other bar the answer (the second guitar's, the bass's, the kick and crash).
    {
        const auto layers = layersOf ("THE BAND ANSWERS ON THE LAST EIGHTH", 0, 0, 0);
        CHECK (starts (layers[g], 0.0, 4.0) == V { 0.0, 0.5, 1.0, 1.25, 1.75, 2.25, 3.0, 3.5 });
        CHECK (starts (layers[g], 0.0, 8.0, true) == V { 7.5 });
        CHECK (starts (layers[g], 8.0, 16.0, true) == V { 14.5, 15.5 });
        CHECK (starts (layers[b], 0.0, 16.0) == V { 7.5, 14.5, 15.5 });
        CHECK (hitsOf (layers[d], GmDrum::kick, 0.0, 16.0) == V { 7.5, 14.5, 15.5 });
        CHECK (hitsOf (layers[d], GmDrum::crash, 0.0, 16.0) == V { 7.5, 14.5, 15.5 });
    }
    // TOMS, SIDESTICK AND CLAPS: the guitar and bass out until halfway; the kit's figure.
    {
        const auto layers = layersOf ("TOMS, SIDESTICK AND CLAPS", 0, 0, 0);
        CHECK (starts (layers[g], 0.0, 16.0).empty());
        CHECK (! starts (layers[g], 16.0, 20.0).empty());
        CHECK (starts (layers[b], 0.0, 16.0).empty());
        CHECK (starts (layers[b], 16.0, 20.0).size() == 8);
        CHECK (hitsOf (layers[d], GmDrum::kick, 0.0, 4.0) == V { 0.0, 0.5, 1.5 });
        CHECK (hitsOf (layers[d], GmDrum::sideStick, 0.0, 4.0) == V { 1.5, 2.5, 3.5 });
        CHECK (hitsOf (layers[d], clap, 0.0, 4.0) == V { 1.0, 3.0 });
        CHECK (hitsOf (layers[d], GmDrum::snare, 0.0, 4.0) == V { 0.25, 0.75 });
    }
    // WIDE CHORD RUNG OVER THE CHUG: the chug on 3+3+3+3+2+2; the second guitar's wide chord on bar 1 of every four.
    {
        const auto layers = layersOf ("WIDE CHORD RUNG OVER THE CHUG", 0, 0, 0);
        const V chug { 0.0, 0.75, 1.5, 2.25, 3.0, 3.5 };
        CHECK (starts (layers[g], 0.0, 4.0) == chug);
        CHECK (starts (layers[g], 0.0, 4.0, true) == V { 0.0 });
        CHECK (starts (layers[g], 4.0, 8.0, true) == V { 6.25, 7.0, 7.5 });
        CHECK (starts (layers[g], 8.0, 12.0, true) == V { 8.0, 8.75, 9.5, 10.25, 11.0, 11.5 });
        CHECK (starts (layers[g], 16.0, 20.0, true) == V { 16.0 });
        CHECK (starts (layers[b], 0.0, 4.0) == chug);
        CHECK (hitsOf (layers[d], GmDrum::kick, 0.0, 4.0) == chug);
        CHECK (starts (layersOf ("WIDE CHORD RUNG OVER THE CHUG", 1, 0, 0)[g], 0.0, 4.0) == V { 0.0 });
    }
}

TEST_CASE ("0.198.0: round seven's intro and outro types, every lane's options a different part", "[sections][types][bookend198]")
{
    const ComposerContext c;
    const auto spans = cleanSpans();   // (A minor: Am F C G, a bar each, 8 bars; the guitar's low A 33)
    const std::vector<juce::String> intros { "ACOUSTIC ALONE, SHAKER AND HATS JOIN", "CHORUS CHORDS STRUMMED, THEN A TONIC LINK", "STRUMMED TRIADS IN SIXES, ALONE",
                                             "NYLON DOUBLES THE INTRO, THEN LEAVES", "EMBELLISHED STRUM ALONE", "HIGH ONE-NOTE PULSE OVER A TRITONE BASS",
                                             "HELD TRIADS STEPPING DOWN, TAMBOURINE" };
    const std::vector<juce::String> outros { "ROLLED LAST CHORD, FALLING TOP", "STRUM OFF THE ONE TO THE END", "INTRO PICKING RETURNS, ONE CHORD HELD",
                                             "DOTTED COUNTER-LINES OVER THE ARPEGGIO", "CHORD TO PEDAL, LAST CHORD HELD" };
    const std::set<juce::String> electric { "HIGH ONE-NOTE PULSE OVER A TRITONE BASS", "HELD TRIADS STEPPING DOWN, TAMBOURINE" };
    const std::set<juce::String> withElectric { "NYLON DOUBLES THE INTRO, THEN LEAVES", "DOTTED COUNTER-LINES OVER THE ARPEGGIO" };
    const std::set<juce::String> withLead { "NYLON DOUBLES THE INTRO, THEN LEAVES" };
    const auto intro = sectionTypesFor ("Intro");
    const auto outro = sectionTypesFor ("Outro");
    CHECK (intro[intro.size() - 5 - 18 - 7 - 13 - 6 - 3 - 2 - 2 - intros.size() - 1].name == "TWO ROOTS AND A RUNG CHORD");
    CHECK (intro[intro.size() - 2].name == "DRONING");
    CHECK (outro[outro.size() - 3 - 8 - 2 - 6 - 11 - 2 - 2 - outros.size() - 1].name == "TWO ROOTS AND A RUNG CHORD");
    CHECK (outro[outro.size() - 2].name == "DRONING");
    const auto key = [] (const LineIdea& idea)
    {
        juce::String k;
        for (const auto& n : idea.notes)
            k << n.pitch << "@" << juce::roundToInt (n.beat * 96.0) << "/" << juce::roundToInt (n.length * 96.0) << (n.harmony ? "h" : "") << ";";
        return k;
    };
    std::vector<std::pair<juce::String, juce::String>> all;   // (section, type)
    for (size_t i = 0; i < intros.size(); ++i)
    {
        CHECK (intro[intro.size() - 5 - 18 - 7 - 13 - 6 - 3 - 2 - 2 - intros.size() + i].name == intros[i]);   // (before 0.216.0's two, DRONING, OPEN CHORDS)
        all.push_back ({ "Intro", intros[i] });
    }
    for (size_t i = 0; i < outros.size(); ++i)
    {
        CHECK (outro[outro.size() - 3 - 8 - 2 - 6 - 11 - 2 - 2 - outros.size() + i].name == outros[i]);   // (before DRONING, STABS)
        all.push_back ({ "Outro", outros[i] });
    }
    CHECK (sectionTypeNamed ("Ending", "STRUM OFF THE ONE TO THE END").has_value());
    CHECK (sectionTypeNamed ("Coda", "CHORD TO PEDAL, LAST CHORD HELD").has_value());
    CHECK_FALSE (sectionTypeNamed ("Outro", "EMBELLISHED STRUM ALONE").has_value());
    CHECK_FALSE (sectionTypeNamed ("Intro", "ROLLED LAST CHORD, FALLING TOP").has_value());
    for (const auto& [section, type] : all)
    {
        INFO (type);
        REQUIRE (sectionTypeCalled (type).has_value());
        CHECK (sectionTypeCalled (type)->band == SectionType::Band::bookend);
        const auto isLed = electric.count (type) == 0;
        ComposerState s;
        REQUIRE_FALSE (s.lane (ComposerLayer::acoustic).on);
        applySectionType (s, section, type);
        REQUIRE (s.sectionType == type);
        // The acoustic-led types switch the ACOUSTIC lane on and write it; the electric ones leave it to its own styles.
        CHECK (s.lane (ComposerLayer::acoustic).on == isLed);
        CHECK (sectionTypeWritesLane (ComposerLayer::acoustic, s, c) == isLed);
        CHECK ((sectionApproaches (s, ComposerLayer::guitar)[0] == "OUT") == (isLed && withElectric.count (type) == 0));
        CHECK (sectionApproaches (s, ComposerLayer::lead).isEmpty() == (withLead.count (type) == 0));
        for (const auto l : composerLayers())
        {
            const auto options = baseSectionApproaches (s, l);
            CHECK (sectionTypeWritesLane (l, s, c) == (l != ComposerLayer::melody && l != ComposerLayer::solo && l != ComposerLayer::clean
                                                       && (l != ComposerLayer::lead || withLead.count (type) > 0)
                                                       && (l != ComposerLayer::acoustic || isLed)));
            if (options.isEmpty())
                continue;
            if (l == ComposerLayer::bass)
                CHECK (options[options.size() - 1] == "LOCKED WITH THE KICK");
            if (l == ComposerLayer::drums)
                CHECK (options[0] != "OUT");
            for (const auto& shared : extraApproaches (l))   // (the types' own options differ from the shared ones)
                if (! sharedAsTheyAre199().contains (shared))   // (0.199.0: but the six shared under their own names)
                    CHECK_FALSE (options.contains (shared));
            const auto choices = composerChoices (l, s, spans, c);
            REQUIRE (choices.size() == (size_t) sectionApproaches (s, l).size());
            std::set<juce::String> seen;
            for (size_t o = 0; o < choices.size(); ++o)
            {
                INFO (composerLayerName (l) << " " << o << " " << sectionApproaches (s, l)[(int) o]);
                CHECK (seen.insert (key (choices[o])).second);
                const auto name = sectionApproaches (s, l)[(int) o];
                if (name != "OUT" && name != "SILENT")
                    CHECK (! choices[o].notes.empty());
                if (l == ComposerLayer::acoustic)
                    CHECK (choices[o].part == LineIdea::Part::acoustic);
                for (const auto& n : choices[o].notes)
                    CHECK (n.beat < 32.0 - 1.0e-6);
            }
        }
    }

    const auto layersOf = [&] (const juce::String& type, int guitar, int bass, int drums, int acoustic = 0, int keys = 0, int lead = 0)
    {
        ComposerState s;
        applySectionType (s, std::find (intros.begin(), intros.end(), type) != intros.end() ? "Intro" : "Outro", type);
        s.lane (ComposerLayer::guitar).approach = guitar;
        s.lane (ComposerLayer::bass).approach = bass;
        s.lane (ComposerLayer::drums).approach = drums;
        s.lane (ComposerLayer::acoustic).approach = acoustic;
        s.lane (ComposerLayer::chords).approach = keys;
        s.lane (ComposerLayer::lead).approach = lead;
        s.lane (ComposerLayer::lead).on = true;
        return composeLayers (s, spans, c);
    };
    const auto starts = [] (const LineIdea& idea, double from, double to, bool harmony = false)
    {
        std::vector<double> out;
        for (const auto& n : idea.notes)
            if (n.beat >= from - 1.0e-6 && n.beat < to - 1.0e-6 && n.harmony == harmony && ! n.keyswitch
                && (out.empty() || std::abs (out.back() - n.beat) > 0.02))
                out.push_back (std::round (n.beat * 4.0) / 4.0);
        return out;
    };
    const auto hitsOf = [] (const LineIdea& idea, int pitch, double from, double to)
    {
        std::vector<double> out;
        for (const auto& n : idea.notes)
            if (n.pitch == pitch && n.beat >= from - 1.0e-6 && n.beat < to - 1.0e-6)
                out.push_back (std::round (n.beat * 4.0) / 4.0);
        return out;
    };
    using V = std::vector<double>;
    const auto g = (size_t) ComposerLayer::guitar, b = (size_t) ComposerLayer::bass, d = (size_t) ComposerLayer::drums,
               a = (size_t) ComposerLayer::acoustic, k = (size_t) ComposerLayer::chords, ld = (size_t) ComposerLayer::lead;
    constexpr int shaker = 82, tambourine = 54;
    // ACOUSTIC ALONE: the acoustic alone, the hats and shaker from halfway, a kick every four bars, a soft snare on 3 at the end.
    {
        const auto layers = layersOf ("ACOUSTIC ALONE, SHAKER AND HATS JOIN", 0, 0, 0);
        CHECK (layers[g].notes.empty());
        CHECK (starts (layers[b], 0.0, 16.0).empty());
        CHECK (starts (layers[b], 16.0, 20.0) == V { 16.0 });
        CHECK (hitsOf (layers[d], shaker, 0.0, 16.0).empty());
        CHECK (hitsOf (layers[d], shaker, 16.0, 20.0).size() == 8);
        CHECK (hitsOf (layers[d], GmDrum::closedHat, 16.0, 20.0).size() == 8);
        CHECK (hitsOf (layers[d], GmDrum::kick, 0.0, 32.0) == V { 16.0 });
        CHECK (hitsOf (layers[d], GmDrum::snare, 0.0, 32.0) == V { 26.0, 30.0 });
        CHECK (starts (layers[k], 0.0, 24.0).empty());
        CHECK (! starts (layers[k], 24.0, 32.0).empty());
        CHECK (! starts (layers[a], 0.0, 4.0).empty());
    }
    // CHORUS CHORDS STRUMMED, THEN A TONIC LINK: the fifth stacks, then the root and fifth in eighths alone for two bars.
    {
        const auto layers = layersOf ("CHORUS CHORDS STRUMMED, THEN A TONIC LINK", 1, 0, 0);
        CHECK (starts (layers[a], 24.0, 28.0) == V { 24.0, 24.5, 25.0, 25.5, 26.0, 26.5, 27.0, 27.5 });
        std::set<int> link;
        for (const auto& n : layers[a].notes)
            if (n.beat >= 24.0 - 1.0e-6)
                link.insert (n.pitch % 12);
        CHECK (link == std::set<int> { 9, 4 });   // (A and E)
        CHECK (hitsOf (layers[d], shaker, 0.0, 4.0).size() == 8);
        CHECK (hitsOf (layers[d], shaker, 24.0, 32.0).empty());
        CHECK (starts (layers[g], 0.0, 24.0).empty());
        CHECK (starts (layers[g], 24.0, 28.0).size() == 8);
    }
    // STRUMMED TRIADS IN SIXES: the 6+6+4 cells; the root on each cell; no kit but the ride's swell over the last bar.
    {
        const auto layers = layersOf ("STRUMMED TRIADS IN SIXES, ALONE", 0, 1, 0);
        CHECK (starts (layers[a], 0.0, 4.0) == V { 0.0, 0.5, 0.75, 1.0, 1.25, 1.5, 2.0, 2.25, 2.5, 2.75, 3.0, 3.5, 3.75 });
        CHECK (starts (layers[b], 0.0, 4.0) == V { 0.0, 1.5, 3.0 });
        CHECK (starts (layers[d], 0.0, 28.0).empty());
        CHECK (hitsOf (layers[d], GmDrum::ride, 28.0, 32.0).size() == 16);
        CHECK (layers[g].notes.empty());
    }
    // NYLON DOUBLES THE INTRO: the nylon gone from halfway, the electric all through; the bell then; a swell every other bar.
    {
        const auto layers = layersOf ("NYLON DOUBLES THE INTRO, THEN LEAVES", 0, 0, 0);
        CHECK (! starts (layers[a], 0.0, 16.0).empty());
        CHECK (starts (layers[a], 16.0, 32.0).empty());
        CHECK (! starts (layers[g], 0.0, 4.0).empty());
        CHECK (starts (layers[g], 0.0, 4.0) == starts (layers[a], 0.0, 4.0));
        CHECK (starts (layersOf ("NYLON DOUBLES THE INTRO, THEN LEAVES", 1, 0, 0)[g], 0.0, 16.0).empty());
        CHECK (hitsOf (layers[d], GmDrum::rideBell, 0.0, 16.0).empty());
        CHECK (hitsOf (layers[d], GmDrum::rideBell, 16.0, 20.0) == V { 16.0, 17.0, 18.0, 19.0 });
        CHECK (starts (layers[ld], 0.0, 32.0) == V { 0.0, 8.0, 16.0, 24.0 });
        REQUIRE (! layers[ld].notes.empty());
        CHECK (layers[ld].notes[0].effect == LineNote::Effect::swell);
    }
    // EMBELLISHED STRUM ALONE: the side stick on the beats from halfway; the second acoustic's climbing line.
    {
        const auto layers = layersOf ("EMBELLISHED STRUM ALONE", 0, 0, 0, 1);
        CHECK (layers[g].notes.empty());
        CHECK (layers[b].notes.empty());
        CHECK (hitsOf (layers[d], GmDrum::sideStick, 0.0, 16.0).empty());
        CHECK (hitsOf (layers[d], GmDrum::sideStick, 16.0, 20.0) == V { 16.0, 17.0, 18.0, 19.0 });
        CHECK (starts (layers[a], 0.0, 8.0, true) == V { 0.0, 1.5, 3.0, 4.0, 5.5, 7.0 });
        CHECK (! starts (layers[a], 0.0, 8.0).empty());
    }
    // HIGH ONE-NOTE PULSE: one high note in eighths, the bass's flat five and the root on 4-and, no snare; toms at the end.
    {
        const auto layers = layersOf ("HIGH ONE-NOTE PULSE OVER A TRITONE BASS", 0, 0, 0);
        CHECK (starts (layers[g], 0.0, 4.0) == V { 0.0, 0.5, 1.0, 1.5, 2.0, 2.5, 3.0, 3.5 });
        std::set<int> pitches;
        for (const auto& n : layers[g].notes)
            if (n.beat < 28.0 - 1.0e-6)
                pitches.insert (n.pitch);
        CHECK (pitches.size() == 1);
        CHECK (*pitches.begin() % 12 == 9);
        CHECK (starts (layers[b], 0.0, 4.0) == V { 0.0, 3.5 });
        CHECK (hitsOf (layers[d], GmDrum::kick, 0.0, 4.0) == V { 0.0, 3.5 });
        CHECK (hitsOf (layers[d], GmDrum::rideBell, 0.0, 4.0) == V { 1.75, 3.75 });
        CHECK (hitsOf (layers[d], GmDrum::snare, 0.0, 32.0).empty());
        CHECK (! hitsOf (layers[d], GmDrum::tomFloor, 30.0, 32.0).empty());
    }
    // HELD TRIADS STEPPING DOWN: a triad a bar; the kick on 1 and 3, the tambourine off the beat, no snare; the low pickup.
    {
        const auto layers = layersOf ("HELD TRIADS STEPPING DOWN, TAMBOURINE", 0, 0, 0);
        CHECK (starts (layers[g], 0.0, 8.0) == V { 0.0, 4.0 });
        CHECK (starts (layers[g], 0.0, 32.0, true) == V { 30.0 });
        CHECK (hitsOf (layers[d], GmDrum::kick, 0.0, 4.0) == V { 0.0, 2.0 });
        CHECK (hitsOf (layers[d], tambourine, 0.0, 4.0) == V { 0.5, 1.5, 2.5, 3.5 });
        CHECK (hitsOf (layers[d], GmDrum::snare, 0.0, 32.0).empty());
        CHECK (layers[b].notes.empty());
        int first = 999, second = 999;
        for (const auto& n : layers[g].notes)
        {
            if (n.beat < 0.01) first = juce::jmin (first, n.pitch);
            if (std::abs (n.beat - 4.0) < 0.01) second = juce::jmin (second, n.pitch);
        }
        CHECK (first - second == 2);   // (A, then G: the step under)
        CHECK (! layers[k].notes.empty());
    }
    // ROLLED LAST CHORD: the last bar rolled (low, middle, top), three notes falling on 2-and, 3-and, 4-and, the fifth stack held.
    {
        const auto layers = layersOf ("ROLLED LAST CHORD, FALLING TOP", 0, 0, 0);
        CHECK (starts (layers[a], 28.0, 32.0) == V { 28.0, 28.25, 28.5, 29.5, 30.5, 31.5 });
        CHECK (starts (layers[a], 28.0, 32.0, true) == V { 28.0 });
        CHECK (hitsOf (layers[d], shaker, 28.0, 32.0).empty());
        CHECK (hitsOf (layers[d], shaker, 0.0, 4.0).size() == 8);
        CHECK (layers[g].notes.empty());
    }
    // STRUM OFF THE ONE: nothing on the downbeat, the last chord held; a crash every four bars, a tom fill, the bass's change on 3.
    {
        const auto layers = layersOf ("STRUM OFF THE ONE TO THE END", 0, 0, 0);
        CHECK (starts (layers[a], 28.0, 32.0) == V { 28.0 });
        REQUIRE (! starts (layers[a], 0.0, 4.0).empty());
        CHECK (starts (layers[a], 0.0, 4.0).front() > 0.1);
        CHECK (hitsOf (layers[d], GmDrum::crash, 0.0, 32.0) == V { 0.0, 16.0, 28.0 });
        CHECK (! hitsOf (layers[d], GmDrum::tomFloor, 15.0, 16.0).empty());
        CHECK (starts (layers[b], 0.0, 4.0) == V { 0.0, 2.0 });
    }
    // INTRO PICKING RETURNS: the picking, the last chord held; the side stick on 2 and 4, a crash on the last chord.
    {
        const auto layers = layersOf ("INTRO PICKING RETURNS, ONE CHORD HELD", 0, 0, 0);
        CHECK (starts (layers[a], 28.0, 32.0) == V { 28.0 });
        CHECK (starts (layers[a], 0.0, 4.0).size() > 3);
        CHECK (hitsOf (layers[d], GmDrum::sideStick, 0.0, 4.0) == V { 1.0, 3.0 });
        CHECK (hitsOf (layers[d], GmDrum::crash, 0.0, 32.0) == V { 28.0 });
        CHECK (layers[g].notes.empty());
    }
    // DOTTED COUNTER-LINES: the line on sixteenths 4 and 10, then 0, 6, 12, 14; the second a third under from halfway.
    {
        const auto layers = layersOf ("DOTTED COUNTER-LINES OVER THE ARPEGGIO", 0, 0, 0);
        CHECK (starts (layers[g], 0.0, 8.0) == V { 1.0, 2.5, 4.0, 5.5, 7.0, 7.5 });
        CHECK (starts (layers[g], 0.0, 16.0, true).empty());
        CHECK (starts (layers[g], 16.0, 24.0, true) == V { 17.0, 18.5, 20.0, 21.5, 23.0, 23.5 });
        CHECK (starts (layers[a], 0.0, 4.0) == V { 0.0, 0.5, 1.0, 1.5, 2.5, 3.0, 3.5 });
        CHECK (starts (layers[a], 0.0, 4.0, true) == V { 0.0, 0.5, 1.0, 1.5, 2.5, 3.0, 3.5 });
        CHECK (starts (layers[a], 28.0, 32.0) == V { 28.0 });
        std::vector<int> line;
        for (const auto& n : layers[g].notes)
            if (! n.harmony && n.beat < 8.0 - 1.0e-6)
                line.push_back (n.pitch);
        REQUIRE (line.size() == 6);
        for (size_t i = 1; i < line.size(); ++i)
            CHECK ((line[i] < line[i - 1] || line[i] - line[i - 1] > 6));   // (a step lower every note, back up an octave)
    }
    // CHORD TO PEDAL: the bass's root, passing note and pedal, a walk-up every other bar; the tambourine on 2 and 4, crashes at the ends.
    {
        const auto layers = layersOf ("CHORD TO PEDAL, LAST CHORD HELD", 0, 0, 0);
        CHECK (starts (layers[a], 28.0, 32.0) == V { 28.0 });
        CHECK (starts (layers[b], 0.0, 4.0) == V { 0.0, 0.5, 1.5 });
        CHECK (starts (layers[b], 4.0, 8.0) == V { 4.0, 4.5, 5.5, 6.5, 7.0, 7.5 });
        CHECK (starts (layers[b], 28.0, 32.0) == V { 28.0 });
        CHECK (hitsOf (layers[d], tambourine, 0.0, 4.0) == V { 1.0, 3.0 });
        CHECK (hitsOf (layers[d], GmDrum::crash, 0.0, 32.0) == V { 0.0, 28.0 });
        CHECK (layers[g].notes.empty());
    }
}

TEST_CASE ("0.199.0: round seven's transitions", "[sections][transitions][trans199]")
{
    const char* names[] = { "CHORD TIED OVER THE BAR LINE", "RING THE BAR, THEN SILENCE", "BAND HIT, EMPTY BAR", "SILENT BAR, HALF-BAR STRUM PICKUP",
                            "STOP AFTER TWO BEATS", "HATS ALONE BREAK", "DRUMS ALONE, BLAST, THEN THREE CHORDS", "CHROMATIC POWER-CHORD FALL",
                            "PUSHED STRUM STUTTER", "OFF-EIGHTH KICKS INTO A STOP" };
    const auto& list = sectionTransitions();
    REQUIRE (list.size() == 83 + std::size (names) + 15 + 7 + 16 + 38 + 12 + 24 + 14);   // (0.216.0: fifteen more)
    for (size_t i = 0; i < std::size (names); ++i)
        CHECK (list[83 + i].name == names[i]);
    // Every lane with the acoustic on (it strums with the band where the shape is a strum).
    const auto with = [] (const juce::String& name)
    {
        ComposerState s;
        s.transition = name;
        s.lane (ComposerLayer::acoustic).on = true;
        return composeLayers (s, cleanSpans(), ComposerContext {});
    };
    const std::array<ComposerLayer, 5> lanes { ComposerLayer::chords, ComposerLayer::bass, ComposerLayer::guitar, ComposerLayer::drums, ComposerLayer::acoustic };
    const auto none = with ({});
    REQUIRE_FALSE (none[(size_t) ComposerLayer::acoustic].notes.empty());
    std::set<juce::String> seen;
    for (const auto* name : names)
    {
        INFO (name);
        REQUIRE (sectionTransitionNamed (name).has_value());
        CHECK (transitionGroupOrder().contains (transitionGroupOf (name)));
        const auto all = with (name);
        auto changed = false;
        juce::String k;
        for (const auto l : lanes)
        {
            changed = changed || ! sameNotes (all[(size_t) l], none[(size_t) l]);
            for (const auto& n : all[(size_t) l].notes)
            {
                k << (int) l << ":" << n.pitch << "@" << juce::roundToInt (n.beat * 96.0) << ";";
                CHECK (n.beat + n.length <= 32.0 + 1.0e-6);
                CHECK (n.length > 0.0);
                if (n.beat < 24.0 - 1.0e-6)   // (only the last two bars written: before them, only notes that were there)
                    CHECK (std::find_if (none[(size_t) l].notes.begin(), none[(size_t) l].notes.end(),
                                         [&n] (const LineNote& o) { return o.beat == n.beat && o.pitch == n.pitch; })
                           != none[(size_t) l].notes.end());
            }
        }
        CHECK (changed);
        CHECK (seen.insert (k).second);
        CHECK (sameNotes (all[(size_t) ComposerLayer::melody], none[(size_t) ComposerLayer::melody]));
    }
    CHECK (transitionGroupOf ("CHORD TIED OVER THE BAR LINE") == "HELD CHORDS");
    CHECK (transitionGroupOf ("BAND HIT, EMPTY BAR") == "STOPS & SILENCES");
    CHECK (transitionGroupOf ("CHROMATIC POWER-CHORD FALL") == "WALKS & SLIDES");
    const auto startsIn = [] (const LineIdea& idea, double from, double to, int pitch = -1)
    {
        std::set<int> at;
        for (const auto& n : idea.notes)
            if (! n.keyswitch && n.beat >= from - 1.0e-6 && n.beat < to - 1.0e-6 && (pitch < 0 || n.pitch == pitch))
                at.insert (juce::roundToInt ((n.beat - from) * 4.0));
        return at;
    };
    // CHORD TIED OVER THE BAR LINE: the next section's chord (A minor, the first again) struck on the last eighth, every lane.
    {
        const auto all = with ("CHORD TIED OVER THE BAR LINE");
        for (const auto l : { ComposerLayer::chords, ComposerLayer::bass, ComposerLayer::guitar, ComposerLayer::drums })
            checkQuietFrom (all[(size_t) l], 31.5, 31.5, 32.0);
        for (const auto& n : all[(size_t) ComposerLayer::bass].notes)
            if (n.beat >= 31.5 - 1.0e-6)
                CHECK (n.pitch % 12 == 9);
        for (const auto& n : all[(size_t) ComposerLayer::acoustic].notes)
            if (n.beat >= 31.5 - 1.0e-6)
                CHECK ((n.pitch % 12 == 9 || n.pitch % 12 == 0 || n.pitch % 12 == 4 || n.pitch % 12 == 11));   // (A minor's open shape, its ninth)
        CHECK_FALSE (startsIn (all[(size_t) ComposerLayer::acoustic], 31.5, 32.0).empty());
    }
    // RING THE BAR, THEN SILENCE: one chord struck at bar 7 and rung through it, the last bar silent; BAND HIT: a short hit.
    {
        const auto ring = with ("RING THE BAR, THEN SILENCE"), hit = with ("BAND HIT, EMPTY BAR");
        for (const auto l : { ComposerLayer::chords, ComposerLayer::bass, ComposerLayer::guitar, ComposerLayer::drums })
        {
            checkQuietFrom (ring[(size_t) l], 24.0, 24.0, 28.0);
            checkQuietFrom (hit[(size_t) l], 24.0, 24.0, 25.0);
        }
        CHECK (startsIn (ring[(size_t) ComposerLayer::drums], 24.0, 32.0, 49) == std::set<int> { 0 });
        CHECK (startsIn (hit[(size_t) ComposerLayer::drums], 24.0, 32.0, 49).empty());
        CHECK (startsIn (hit[(size_t) ComposerLayer::drums], 24.0, 32.0, 38) == std::set<int> { 0 });
    }
    // SILENT BAR, HALF-BAR STRUM PICKUP: nothing from bar 7 to beat 3 of the last bar, then the acoustic on its eighths.
    {
        const auto all = with ("SILENT BAR, HALF-BAR STRUM PICKUP");
        for (const auto l : lanes)
            for (const auto& n : all[(size_t) l].notes)
                if (! n.keyswitch && n.beat >= 24.0 - 1.0e-6)
                    CHECK (n.beat >= 30.0 - 1.0e-6);
        std::set<int> eighths;
        for (const auto& n : all[(size_t) ComposerLayer::acoustic].notes)
            if (n.beat >= 30.0 - 1.0e-6)
                eighths.insert ((int) std::floor ((n.beat - 30.0) * 2.0 + 1.0e-6));
        CHECK (eighths == std::set<int> { 0, 1, 2, 3 });
    }
    // STOP AFTER TWO BEATS: a hit on beat 2, nothing from 3.
    {
        const auto all = with ("STOP AFTER TWO BEATS");
        for (const auto l : { ComposerLayer::chords, ComposerLayer::bass, ComposerLayer::guitar, ComposerLayer::drums })
            checkQuietFrom (all[(size_t) l], 29.0, 29.0, 30.0);
    }
    // HATS ALONE BREAK: the last two bars only the hats (a china, two splashes, the snare pickup on the last beat).
    {
        const auto all = with ("HATS ALONE BREAK");
        for (const auto l : { ComposerLayer::chords, ComposerLayer::bass, ComposerLayer::guitar, ComposerLayer::acoustic })
            checkQuietFrom (all[(size_t) l], 24.0, -1.0, 24.0);
        for (const auto& n : all[(size_t) ComposerLayer::drums].notes)
            if (n.beat >= 24.0 - 1.0e-6)
                CHECK ((n.pitch == 42 || n.pitch == 52 || n.pitch == 55 || (n.pitch == 38 && n.beat >= 31.0 - 1.0e-6)));
        CHECK (startsIn (all[(size_t) ComposerLayer::drums], 31.0, 32.0, 38) == std::set<int> { 0, 1, 2, 3 });
    }
    // DRUMS ALONE, BLAST, THEN THREE CHORDS: bar 7 the drums alone, kick and snare in turn; then the band on 1, 3 and 4.
    {
        const auto all = with ("DRUMS ALONE, BLAST, THEN THREE CHORDS");
        for (const auto l : { ComposerLayer::chords, ComposerLayer::bass, ComposerLayer::guitar, ComposerLayer::acoustic })
            for (const auto& n : all[(size_t) l].notes)
                CHECK ((n.beat < 24.0 - 1.0e-6 || n.beat >= 28.0 - 1.0e-6));
        CHECK (startsIn (all[(size_t) ComposerLayer::drums], 24.0, 28.0, GmDrum::kick).size() == 8);
        CHECK (startsIn (all[(size_t) ComposerLayer::drums], 24.0, 28.0, GmDrum::snare).size() == 8);
        CHECK (startsIn (all[(size_t) ComposerLayer::bass], 28.0, 32.0) == std::set<int> { 0, 8, 12 });
    }
    // CHROMATIC POWER-CHORD FALL: the guitar's roots falling a half step a sixteenth to the next chord's root (A).
    {
        const auto all = with ("CHROMATIC POWER-CHORD FALL");
        std::map<int, int> lowest;
        for (const auto& n : all[(size_t) ComposerLayer::guitar].notes)
            if (n.beat >= 28.0 - 1.0e-6)
            {
                const auto k = juce::roundToInt ((n.beat - 28.0) * 4.0);
                lowest[k] = lowest.count (k) > 0 ? juce::jmin (lowest[k], n.pitch) : n.pitch;
            }
        REQUIRE (lowest.size() == 13u);
        for (int k = 1; k < 13; ++k)
            CHECK (lowest[k] == lowest[k - 1] - 1);
        CHECK (lowest[12] % 12 == 9);
        CHECK (lowest[0] == lowest[12] + 12);
        checkQuietFrom (all[(size_t) ComposerLayer::chords], 28.0, -1.0, 28.0);
    }
    // PUSHED STRUM STUTTER: x--xxx---xx-xxxx in every lane, the acoustic strumming with it.
    {
        const auto all = with ("PUSHED STRUM STUTTER");
        const std::set<int> stutter { 0, 3, 4, 5, 9, 10, 12, 13, 14, 15 };
        CHECK (startsIn (all[(size_t) ComposerLayer::bass], 28.0, 32.0) == stutter);
        CHECK (startsIn (all[(size_t) ComposerLayer::drums], 28.0, 32.0, GmDrum::kick) == stutter);
        std::set<int> strums;
        for (const auto& n : all[(size_t) ComposerLayer::acoustic].notes)
            if (n.beat >= 28.0 - 1.0e-6)
                strums.insert ((int) std::floor ((n.beat - 28.0) * 4.0 + 1.0e-6));
        CHECK (strums == stutter);
    }
    // OFF-EIGHTH KICKS INTO A STOP: the kick on 1-and, 2-and, 3-and and 4, nothing after.
    {
        const auto all = with ("OFF-EIGHTH KICKS INTO A STOP");
        CHECK (startsIn (all[(size_t) ComposerLayer::drums], 28.0, 32.0, GmDrum::kick) == std::set<int> { 2, 6, 10, 12 });
        for (const auto l : { ComposerLayer::chords, ComposerLayer::bass, ComposerLayer::guitar, ComposerLayer::drums })
            checkQuietFrom (all[(size_t) l], 31.0 + 1.0e-3, -1.0, 31.5 + 1.0e-6);
    }
}

TEST_CASE ("0.199.0: round seven's shared options and DRONING's pushed chords", "[sections][types][shared199]")
{
    const ComposerContext c;
    const auto spans = cleanSpans();   // (A minor: Am F C G, a bar each, 8 bars)
    const std::vector<std::pair<ComposerLayer, juce::StringArray>> added {
        { ComposerLayer::drums, { "KICK BURST, CRASH QUARTERS, CHINA ON FOUR", "KICK, SNARE AND OPEN HAT TOGETHER ON TWO AND FOUR",
                                  "KICK AND HATS, BACKBEAT MOSTLY GONE", "SNARE QUARTERS, KICK ON THE LAST TWO ANDS", "KICK A SIXTEENTH BEFORE EACH SNARE",
                                  "CYMBAL STABS WITH THE HIGH STABS", "KICK AND OPEN HATS ON EVERY EIGHTH, NO SNARE", "DANCE-PUNK BEAT",
                                  "SNARE PICKUP INTO TWO AND FOUR, PEDAL KICK", "KICK AND TOM, SNARE AND CLAP ON THREE" } },
        { ComposerLayer::chords, { "PLUCKED OSTINATO IN OCTAVES" } } };
    for (const auto& [section, type] : std::vector<std::pair<juce::String, juce::String>> { { "Chorus", "DRIVING" }, { "Verse", "CLEAN VERSE" } })
    {
        ComposerState s;
        applySectionType (s, section, type);
        for (const auto& [l, names] : added)
        {
            const auto extras = extraApproaches (l);
            const auto all = sectionApproaches (s, l);
            std::set<juce::String> seen;
            for (int i = 0; i < all.size(); ++i)
            {
                auto t = s;
                t.lane (l).approach = i;
                const auto idea = composeLayers (t, spans, c)[(size_t) l];
                juce::String k;
                for (const auto& n : idea.notes)
                    k << n.pitch << "@" << juce::roundToInt (n.beat * 96.0) << (n.harmony ? "h" : "") << ";";
                if (names.contains (all[i]))
                {
                    INFO (type << " " << all[i]);
                    CHECK (extras.contains (all[i]));
                    CHECK_FALSE (baseSectionApproaches (s, l).contains (all[i]));
                    CHECK (! idea.notes.empty());
                    CHECK (idea.description.isNotEmpty());
                    for (const auto& n : idea.notes)
                        CHECK (n.beat + n.length <= 32.0 + 1.0e-6);
                    CHECK (seen.count (k) == 0);   // (different from every option before it)
                }
                seen.insert (k);
            }
            for (const auto& name : names)
                CHECK (all.contains (name));
        }
    }
    ComposerState s;
    applySectionType (s, "Chorus", "DRIVING");
    const auto play = [&] (ComposerLayer l, const juce::String& name)
    {
        auto t = s;
        t.lane (l).approach = sectionApproaches (t, l).indexOf (name);
        return composeLayers (t, spans, c)[(size_t) l];
    };
    const auto at = [] (const LineIdea& idea, double beat, int pitch)
    {
        return std::any_of (idea.notes.begin(), idea.notes.end(), [&] (const LineNote& n) { return std::abs (n.beat - beat) < 1.0e-6 && n.pitch == pitch; });
    };
    const auto count = [] (const LineIdea& idea, int pitch, double from, double to)
    {
        return std::count_if (idea.notes.begin(), idea.notes.end(), [&] (const LineNote& n) { return n.pitch == pitch && n.beat >= from - 1.0e-6 && n.beat < to - 1.0e-6; });
    };
    // A type's own option shared under another type plays the same notes as under its own.
    {
        ComposerState own;
        applySectionType (own, "Verse", "HIGH OSTINATO, LOW RIFF EVERY OTHER BAR");
        own.lane (ComposerLayer::chords).approach = sectionApproaches (own, ComposerLayer::chords).indexOf ("PLUCKED OSTINATO IN OCTAVES");
        CHECK (sameNotes (composeLayers (own, spans, c)[(size_t) ComposerLayer::chords], play (ComposerLayer::chords, "PLUCKED OSTINATO IN OCTAVES")));
    }
    // SNARE QUARTERS, KICK ON THE LAST TWO ANDS.
    {
        const auto d = play (ComposerLayer::drums, "SNARE QUARTERS, KICK ON THE LAST TWO ANDS");
        for (const auto b : { 0.0, 1.0, 2.0, 3.0 })
            CHECK (at (d, b, GmDrum::snare));
        CHECK (count (d, GmDrum::kick, 0.0, 4.0) == 2);
        CHECK (at (d, 2.5, GmDrum::kick));
        CHECK (at (d, 3.5, GmDrum::kick));
    }
    // KICK A SIXTEENTH BEFORE EACH SNARE.
    {
        const auto d = play (ComposerLayer::drums, "KICK A SIXTEENTH BEFORE EACH SNARE");
        for (const auto b : { 0.75, 1.75, 2.75, 3.75 })
            CHECK (at (d, b, GmDrum::kick));
        CHECK_FALSE (at (d, 0.0, GmDrum::snare));
        CHECK (at (d, 4.0, GmDrum::snare));
        CHECK (at (d, 1.0, GmDrum::snare));
    }
    // CYMBAL STABS WITH THE HIGH STABS: a crash on 2-and, a china on 4-and, no hat there.
    {
        const auto d = play (ComposerLayer::drums, "CYMBAL STABS WITH THE HIGH STABS");
        CHECK (at (d, 1.5, GmDrum::crash));
        CHECK (at (d, 3.5, GmDrum::china));
        CHECK_FALSE (at (d, 1.5, GmDrum::closedHat));
        CHECK (at (d, 1.0, GmDrum::closedHat));
    }
    // DANCE-PUNK BEAT: the kick on the beats, the snare on the ands, the last bar snare sixteenths alone.
    {
        const auto d = play (ComposerLayer::drums, "DANCE-PUNK BEAT");
        CHECK (count (d, GmDrum::kick, 0.0, 4.0) == 4);
        CHECK (at (d, 0.5, GmDrum::snare));
        CHECK_FALSE (at (d, 1.0, GmDrum::snare));
        CHECK (count (d, GmDrum::snare, 28.0, 32.0) == 16);
        CHECK (count (d, GmDrum::kick, 28.0, 32.0) == 0);
    }
    // KICK AND HATS, BACKBEAT MOSTLY GONE: the snare only on 3 of the second bar, all four beats of the fourth.
    {
        const auto d = play (ComposerLayer::drums, "KICK AND HATS, BACKBEAT MOSTLY GONE");
        CHECK (count (d, GmDrum::snare, 0.0, 4.0) == 0);
        CHECK (count (d, GmDrum::snare, 4.0, 8.0) == 1);
        CHECK (at (d, 6.0, GmDrum::snare));
        CHECK (count (d, GmDrum::snare, 12.0, 16.0) == 4);
        CHECK (count (d, GmDrum::openHat, 0.0, 4.0) == 4);
        CHECK (count (d, GmDrum::kick, 0.0, 32.0) > 0);
    }
    // PUSHED WHOLE-BAR CHORDS (DRONING's guitar version): each chord struck on the and of four before its bar and rung
    // across it; the droning bass doubling it.
    {
        ComposerState d;
        applySectionType (d, "Chorus", "DRONING");
        const auto own = baseSectionApproaches (d, ComposerLayer::guitar);
        REQUIRE (own.contains ("PUSHED WHOLE-BAR CHORDS"));
        CHECK (own[own.size() - 1] == "PUSHED WHOLE-BAR CHORDS");
        CHECK_FALSE (typeVersionsOf ("DRIVING", ComposerLayer::guitar).contains ("PUSHED WHOLE-BAR CHORDS"));
        d.lane (ComposerLayer::guitar).approach = own.indexOf ("PUSHED WHOLE-BAR CHORDS");
        const auto layers = composeLayers (d, spans, c);
        const auto& guitar = layers[(size_t) ComposerLayer::guitar];
        std::set<int> strikes;
        for (const auto& n : guitar.notes)
            if (! n.keyswitch)
                strikes.insert (juce::roundToInt (n.beat * 2.0));
        CHECK (strikes == std::set<int> { 0, 7, 15, 23, 31, 39, 47, 55 });
        for (const auto& n : guitar.notes)
            if (! n.keyswitch && n.beat > 0.0)
                CHECK (n.length > 3.5);   // (rung across the bar)
        // F's strike on the and of four before bar 2, the first bar's A minor before it.
        CHECK (std::any_of (guitar.notes.begin(), guitar.notes.end(), [] (const LineNote& n) { return std::abs (n.beat - 3.5) < 1.0e-6 && n.pitch % 12 == 5; }));
        // Every other guitar option a different part.
        std::set<juce::String> parts;
        for (int i = 0; i < own.size(); ++i)
        {
            auto t = d;
            t.lane (ComposerLayer::guitar).approach = i;
            juce::String k;
            const auto made = composeLayers (t, spans, c);   // (kept: [] of a temporary is gone before the loop)
            for (const auto& n : made[(size_t) ComposerLayer::guitar].notes)
                k << n.pitch << "@" << juce::roundToInt (n.beat * 96.0) << ";";
            CHECK (parts.insert (k).second);
        }
        // The droning bass follows the guitar's strikes.
        std::set<int> bass;
        for (const auto& n : layers[(size_t) ComposerLayer::bass].notes)
            bass.insert (juce::roundToInt (n.beat * 2.0));
        CHECK (bass.count (7) == 1);
        CHECK (bass.count (8) == 0);
    }
}

TEST_CASE ("0.212.0: a block outside the cycle still finds its chords on the chord track", "[sections][cyclechords]")
{
    Finish::set (Finish::Type::pearlWhite, false);
    Studio studio (false);
    studio.appendSongSection ("Chorus", 4);
    studio.appendSongSection ("Verse", 4);
    studio.addChordTrack();
    for (int bar = 0; bar < 8; ++bar)
        studio.addChordEvent (bar * 4.0, Chord { bar % 2 == 0 ? 9 : 5, bar % 2 == 0 ? Chord::Type::minor : Chord::Type::major });
    studio.setCycle (0.0, 16.0);   // (the chorus's bars)
    studio.setCycleOn (true);
    REQUIRE (studio.getProject().loopOn);

    ComposerPage page (studio);
    page.setSize (1700, 940);
    page.setFromChordTrack (true);
    page.targetSection (studio.getSongSections().blocks[1].id);   // (the verse: bars 5-8, outside the cycle)
    REQUIRE (page.getSpans().size() == 4);
    CHECK (page.getSpans().front().start == Catch::Approx (16.0));
    CHECK (page.getSpans().back().end == Catch::Approx (32.0));

    // Outside the SECTIONS row the cycle still chooses the chords, as before.
    page.clearTargetSection();
    CHECK (page.getSpans().size() == 4);
    CHECK (page.getSpans().back().end == Catch::Approx (16.0));
}

TEST_CASE ("0.213.0: round eight's verse types, every lane's options a different part", "[sections][types][verse213]")
{
    const ComposerContext c;
    const auto spans = cleanSpans();   // (A minor: Am F C G, a bar each, 8 bars)
    const std::vector<juce::String> names { "ROOT PAIRS IN THREES, TOP NOTE TURNS", "ROOT AND FLAT-SEVEN DYAD GROOVE", "TWO POWER CHORDS TRADED ACROSS THE BAR",
                                            "OFF-BEAT DYADS, SCRATCHES IN THE HOLES", "THE DOWNBEAT LEFT OUT, BAR BY BAR", "TWO EIGHTHS AND A REST, A LINE IN THE GAPS",
                                            "CHORD, THEN A SIXTEENTH RUN TO THE BAR LINE", "SIX ON, TWO OFF", "SEVEN-EIGHTH CYCLE OVER FOUR-FOUR",
                                            "OCTAVE GUITAR DOUBLES THE WALKING BASS RIFF", "SHORT, SHORT, LONG UNISON, EIGHTHS TO END", "LINE BAR, CHORDS FROM ONE-AND",
                                            "BASS ALONE, A HALF-STEP TOUCH, QUARTER HATS", "PEDAL TRIAD WITH CLIMBING INNER VOICES", "UNISON LOW SIXTEENTHS OVER A TOM GROOVE" };
    const auto verse = sectionTypesFor ("Verse");
    REQUIRE (verse.size() == 235u);
    CHECK (verse[verse.size() - 2].name == "DRONING");
    const auto key = [] (const LineIdea& idea)
    {
        juce::String k;
        for (const auto& n : idea.notes)
            k << n.pitch << "@" << juce::roundToInt (n.beat * 96.0) << "/" << juce::roundToInt (n.length * 96.0) << (n.harmony ? "h" : "") << ";";
        return k;
    };
    for (size_t i = 0; i < names.size(); ++i)
    {
        INFO (names[i]);
        CHECK (verse[80 + i].name == names[i]);
        REQUIRE (sectionTypeCalled (names[i]).has_value());
        ComposerState s;
        applySectionType (s, "Verse", names[i]);
        REQUIRE (s.sectionType == names[i]);
        CHECK_FALSE (s.lane (ComposerLayer::acoustic).on);
        for (const auto l : composerLayers())
        {
            const auto options = baseSectionApproaches (s, l);
            if (options.isEmpty())
                continue;
            if (l == ComposerLayer::bass)
                CHECK (options[options.size() - 1] == "LOCKED WITH THE KICK");
            const auto choices = composerChoices (l, s, spans, c);
            REQUIRE (choices.size() == (size_t) sectionApproaches (s, l).size());
            std::set<juce::String> seen;
            for (size_t o = 0; o < choices.size(); ++o)
            {
                const auto name = sectionApproaches (s, l)[(int) o];
                INFO (composerLayerName (l) << " " << o << " " << name);
                CHECK (seen.insert (key (choices[o])).second);
                if (name != "OUT" && name != "SILENT")
                    CHECK (! choices[o].notes.empty());
                for (const auto& n : choices[o].notes)
                    CHECK (n.beat < 32.0 - 1.0e-6);
            }
        }
    }

    const auto layersOf = [&] (const juce::String& type, int guitar = 0, int bass = 0, int drums = 0, int keys = 0)
    {
        ComposerState s;
        applySectionType (s, "Verse", type);
        s.lane (ComposerLayer::guitar).approach = guitar;
        s.lane (ComposerLayer::bass).approach = bass;
        s.lane (ComposerLayer::drums).approach = drums;
        s.lane (ComposerLayer::chords).approach = keys;
        return composeLayers (s, spans, c);
    };
    const auto pitchStarts = [] (const LineIdea& idea, int pitch)
    {
        std::vector<double> out;
        for (const auto& n : idea.notes)
            if (n.pitch == pitch)
                out.push_back (std::round (n.beat * 4.0) / 4.0);
        return out;
    };
    // SIX ON, TWO OFF: nothing on the guitar in bars 7 and 8, the drums go on.
    {
        const auto layers = layersOf ("SIX ON, TWO OFF");
        const auto& g = layers[(size_t) ComposerLayer::guitar];
        REQUIRE (! g.notes.empty());
        for (const auto& n : g.notes)
            CHECK (n.beat < 24.0 - 1.0e-6);
        CHECK (std::any_of (layers[(size_t) ComposerLayer::drums].notes.begin(), layers[(size_t) ComposerLayer::drums].notes.end(),
                            [] (const LineNote& n) { return n.beat >= 24.0; }));
    }
    // THE DOWNBEAT LEFT OUT: no guitar on any bar's 1; bar 1 starts on 2, bar 2 on the and of 1.
    {
        const auto layers = layersOf ("THE DOWNBEAT LEFT OUT, BAR BY BAR");
        const auto& g = layers[(size_t) ComposerLayer::guitar];
        for (const auto& n : g.notes)
            CHECK (std::abs (std::fmod (n.beat, 4.0)) > 1.0e-6);
        CHECK (g.notes.front().beat == Catch::Approx (1.0));
    }
    // SEVEN-EIGHTH GROOVE: the kick on the cycle's first, second and fourth eighths, across the bar lines.
    {
        const auto layers = layersOf ("SEVEN-EIGHTH CYCLE OVER FOUR-FOUR");
        const auto kicks = pitchStarts (layers[(size_t) ComposerLayer::drums], GmDrum::kick);
        CHECK (std::vector<double> (kicks.begin(), kicks.begin() + 6) == std::vector<double> { 0.0, 0.5, 1.5, 3.5, 4.0, 5.0 });
    }
    // PEDAL TRIAD: the kick on exactly the bass's notes; the keys' pedal the key's root (A4) every bar.
    {
        const auto layers = layersOf ("PEDAL TRIAD WITH CLIMBING INNER VOICES");
        std::vector<double> bass;
        for (const auto& n : layers[(size_t) ComposerLayer::bass].notes)
            bass.push_back (std::round (n.beat * 4.0) / 4.0);
        CHECK (pitchStarts (layers[(size_t) ComposerLayer::drums], GmDrum::kick) == bass);
        CHECK (pitchStarts (layers[(size_t) ComposerLayer::chords], 69).size() == 8);
        // OUT, THEN ROOT EIGHTHS: the guitar only from halfway (bar 5) in an eight-bar section.
        for (const auto& n : layers[(size_t) ComposerLayer::guitar].notes)
            CHECK (n.beat >= 16.0 - 1.0e-6);
    }
    // OFF-BEAT DYADS: the second guitar's scratches only where the dyads rest.
    {
        const auto layers = layersOf ("OFF-BEAT DYADS, SCRATCHES IN THE HOLES");
        const auto& g = layers[(size_t) ComposerLayer::guitar];
        for (const auto& s : g.notes)
            if (s.harmony)
                for (const auto& d : g.notes)
                    if (! d.harmony)
                        CHECK_FALSE ((s.beat > d.beat - 1.0e-6 && s.beat < d.beat + d.length - 1.0e-6));
    }
    // SHORT, SHORT, LONG: the guitar on 1, the and of 2, the and of 3 and 4; the eighth bar on every eighth.
    {
        const auto layers = layersOf ("SHORT, SHORT, LONG UNISON, EIGHTHS TO END");
        const auto low = pitchStarts (layers[(size_t) ComposerLayer::guitar], 33);
        CHECK (std::vector<double> (low.begin(), low.begin() + 4) == std::vector<double> { 0.0, 1.5, 2.5, 3.0 });
        CHECK (std::count_if (layers[(size_t) ComposerLayer::guitar].notes.begin(), layers[(size_t) ComposerLayer::guitar].notes.end(),
                              [] (const LineNote& n) { return n.beat >= 28.0 && n.pitch < 45; }) == 8);
    }
}

TEST_CASE ("0.214.0: round eight's chorus types, every lane's options a different part", "[sections][types][chorus214]")
{
    const ComposerContext c;
    const auto spans = cleanSpans();   // (A minor: Am F C G, a bar each, 8 bars)
    const std::vector<juce::String> names { "SIX-HIT CHORD BAR OVER THE ROOTS", "SIXTEENTH OCTAVES ON THE FLAT SEVEN OVER A ROOT RIFF", "OCTAVES CLIMB A STEP A BAR",
                                            "HALF-STEP SHOVE ON FOUR-AND", "CHORDS ON ONE, THREE, FOUR, FOUR-AND", "AND-OF-ONE UNISON PUSHES",
                                            "UNISON PUSH RIFF, PAIRED-SNARE BAR EVERY FOURTH", "TWO HITS, THEN AIR",
                                            "HALF-STEP POWER CHORDS EACH HALF BAR, BASS ROOT-FIFTH-OCTAVE-FIFTH", "UNISON HITS, THE KICK ITS OWN WAY" };
    const auto chorus = sectionTypesFor ("Chorus");
    REQUIRE (chorus.size() == 200u);
    const auto key = [] (const LineIdea& idea)
    {
        juce::String k;
        for (const auto& n : idea.notes)
            k << n.pitch << "@" << juce::roundToInt (n.beat * 96.0) << "/" << juce::roundToInt (n.length * 96.0) << (n.harmony ? "h" : "") << ";";
        return k;
    };
    for (size_t i = 0; i < names.size(); ++i)
    {
        INFO (names[i]);
        CHECK (chorus[80 + i].name == names[i]);
        REQUIRE (sectionTypeCalled (names[i]).has_value());
        ComposerState s;
        applySectionType (s, "Chorus", names[i]);
        REQUIRE (s.sectionType == names[i]);
        for (const auto l : composerLayers())
        {
            const auto options = baseSectionApproaches (s, l);
            if (options.isEmpty())
                continue;
            if (l == ComposerLayer::bass)
                CHECK (options[options.size() - 1] == "LOCKED WITH THE KICK");
            const auto choices = composerChoices (l, s, spans, c);
            REQUIRE (choices.size() == (size_t) sectionApproaches (s, l).size());
            std::set<juce::String> seen;
            for (size_t o = 0; o < choices.size(); ++o)
            {
                const auto name = sectionApproaches (s, l)[(int) o];
                INFO (composerLayerName (l) << " " << o << " " << name);
                CHECK (seen.insert (key (choices[o])).second);
                if (name != "OUT" && name != "SILENT")
                    CHECK (! choices[o].notes.empty());
                for (const auto& n : choices[o].notes)
                    CHECK (n.beat < 32.0 - 1.0e-6);
            }
        }
    }

    const auto layersOf = [&] (const juce::String& type, int guitar = 0, int bass = 0, int drums = 0)
    {
        ComposerState s;
        applySectionType (s, "Chorus", type);
        s.lane (ComposerLayer::guitar).approach = guitar;
        s.lane (ComposerLayer::bass).approach = bass;
        s.lane (ComposerLayer::drums).approach = drums;
        return composeLayers (s, spans, c);
    };
    const auto startsOf = [] (const LineIdea& idea, double from, double to, int pitch = -1)
    {
        std::vector<double> out;
        for (const auto& n : idea.notes)
            if (n.beat >= from - 1.0e-6 && n.beat < to - 1.0e-6 && (pitch < 0 || n.pitch == pitch) && ! n.harmony
                && (out.empty() || std::abs (out.back() - n.beat) > 0.02))
                out.push_back (std::round (n.beat * 4.0) / 4.0);
        return out;
    };
    // AND-OF-ONE UNISON PUSHES: the guitar and the kick on the and of 1, the and of 2, 3, its and and the and of 4.
    {
        const auto layers = layersOf ("AND-OF-ONE UNISON PUSHES");
        const std::vector<double> pushes { 0.5, 1.5, 2.0, 2.5, 3.5 };
        CHECK (startsOf (layers[(size_t) ComposerLayer::guitar], 0.0, 4.0) == pushes);
        CHECK (startsOf (layers[(size_t) ComposerLayer::drums], 0.0, 4.0, GmDrum::kick) == pushes);
    }
    // TWO HITS, THEN AIR: nothing on the guitar or the bass in the back half of any bar.
    {
        const auto layers = layersOf ("TWO HITS, THEN AIR");
        for (const auto l : { ComposerLayer::guitar, ComposerLayer::bass })
            for (const auto& n : layers[(size_t) l].notes)
                if (! n.harmony)
                    CHECK (std::fmod (n.beat, 4.0) < 2.0 - 1.0e-6);
        CHECK (startsOf (layers[(size_t) ComposerLayer::drums], 0.0, 4.0, GmDrum::kick) == std::vector<double> { 0.0, 1.0, 3.0 });
    }
    // HALF-STEP SHOVE: every second bar's last eighth a half step up (bar 2 is F: the F power chord's root 41, then 42).
    {
        const auto layers = layersOf ("HALF-STEP SHOVE ON FOUR-AND");
        CHECK (startsOf (layers[(size_t) ComposerLayer::guitar], 7.5, 8.0, 42) == std::vector<double> { 7.5 });
        CHECK (startsOf (layers[(size_t) ComposerLayer::guitar], 3.5, 4.0, 34).empty());
    }
    // OCTAVES CLIMB: the bass one scale step a bar from the key's root (A, B, C, D).
    {
        const auto layers = layersOf ("OCTAVES CLIMB A STEP A BAR");
        const auto& b = layers[(size_t) ComposerLayer::bass].notes;
        REQUIRE (b.size() >= 32);
        CHECK ((b[0].pitch % 12) == 9);
        CHECK ((b[8].pitch % 12) == 11);
        CHECK ((b[16].pitch % 12) == 0);
        CHECK ((b[24].pitch % 12) == 2);
    }
}

TEST_CASE ("0.215.0: round eight's pre-chorus, interlude, bridge and breakdown types", "[sections][types][bridge215]")
{
    const ComposerContext c;
    const auto spans = cleanSpans();   // (A minor: Am F C G, a bar each, 8 bars)
    struct Kind { const char* section; std::vector<juce::String> names; };
    const std::vector<Kind> kinds {
        { "Pre-Chorus", { "WHOLE-NOTE LINE FALLING, FOUR ON THE FLOOR" } },
        { "Interlude", { "LOW PEDAL EVERY THIRD SIXTEENTH, CHROMATIC PAIRS ABOVE" } },
        { "Bridge", { "THREE-BAR DOTTED CYCLE UNDER A HIGH PEDAL", "HELD THIRDS CLUSTER, KICK AND HATS BUILD", "SNARE ON TWO AND THREE, BASS ON ONE AND FOUR",
                      "DOTTED CRASHES, CRASHES ON THE ANDS, A SNARE ROLL BAR", "HATS ALONE, BASS PUSHES ON FOUR, TOM BUILD",
                      "BASS, HATS AND TOMS, THEN THE GUITAR AND FLOOR TOM", "HIGH DYAD EIGHTHS OVER SOFT TOM-AND-SNARE EIGHTHS",
                      "BROKEN FOUR-BAR BEAT UNDER STEADY EIGHTHS", "WHOLE-BAR CHORDS IN THE FLAT KEY, CHROMATIC SLIDE BACK",
                      "BASS NEIGHBOUR SIXTEENTHS UNDER LATE DYADS", "QUARTER STABS OVER A HELD BASS, KICK 1, 2-A, 3, 3-AND",
                      "RISING FIFTHS ON 1, 1-A, 2-AND, BAND OUT" } },
        { "Breakdown", { "UNISON CHROMATIC LINE, A BAR OF ROOT TREMOLO", "ONE HIT ON ONE-AND, EVERY OTHER BAR" } } };
    const auto key = [] (const LineIdea& idea)
    {
        juce::String k;
        for (const auto& n : idea.notes)
            k << n.pitch << "@" << juce::roundToInt (n.beat * 96.0) << "/" << juce::roundToInt (n.length * 96.0) << (n.harmony ? "h" : "") << ";";
        return k;
    };
    for (const auto& kind : kinds)
    {
        const auto types = sectionTypesFor (kind.section);
        // Each sits right after the round-seven types of its kind, before the older ones taken over.
        for (const auto& name : kind.names)
        {
            INFO (kind.section << ": " << name);
            REQUIRE (std::any_of (types.begin(), types.end(), [&] (const SectionType& t) { return t.name == name; }));
            ComposerState s;
            applySectionType (s, kind.section, name);
            REQUIRE (s.sectionType == name);
            for (const auto l : composerLayers())
            {
                const auto options = baseSectionApproaches (s, l);
                if (options.isEmpty())
                    continue;
                if (l == ComposerLayer::bass)
                    CHECK (options[options.size() - 1] == "LOCKED WITH THE KICK");
                const auto choices = composerChoices (l, s, spans, c);
                REQUIRE (choices.size() == (size_t) sectionApproaches (s, l).size());
                std::set<juce::String> seen;
                for (size_t o = 0; o < choices.size(); ++o)
                {
                    const auto option = sectionApproaches (s, l)[(int) o];
                    INFO (composerLayerName (l) << " " << o << " " << option);
                    CHECK (seen.insert (key (choices[o])).second);
                    if (option != "OUT" && option != "SILENT")
                        CHECK (! choices[o].notes.empty());
                    for (const auto& n : choices[o].notes)
                        CHECK (n.beat < 32.0 - 1.0e-6);
                }
            }
        }
    }
    CHECK (sectionTypesFor ("Bridge")[sectionTypesFor ("Bridge").size() - 3].name == "CREEP");
    CHECK (sectionTypesFor ("Breakdown")[sectionTypesFor ("Breakdown").size() - 2].name == "HEAVY CHUG");

    const auto layersOf = [&] (const char* section, const juce::String& type, int guitar = 0, int bass = 0, int drums = 0, int keys = 0)
    {
        ComposerState s;
        applySectionType (s, section, type);
        s.lane (ComposerLayer::guitar).approach = guitar;
        s.lane (ComposerLayer::bass).approach = bass;
        s.lane (ComposerLayer::drums).approach = drums;
        s.lane (ComposerLayer::chords).approach = keys;
        return composeLayers (s, spans, c);
    };
    // WHOLE-NOTE LINE FALLING: the bass falls a half step at a time under A (A, F#, F, E); the kick on every quarter, no snare.
    {
        const auto layers = layersOf ("Pre-Chorus", "WHOLE-NOTE LINE FALLING, FOUR ON THE FLOOR");
        const auto& b = layers[(size_t) ComposerLayer::bass].notes;
        REQUIRE (b.size() == 8);
        CHECK (b[1].pitch == b[0].pitch - 3);
        CHECK (b[2].pitch == b[0].pitch - 4);
        CHECK (b[3].pitch == b[0].pitch - 5);
        auto kicks = 0;
        for (const auto& n : layers[(size_t) ComposerLayer::drums].notes)
        {
            CHECK ((n.pitch != GmDrum::snare || n.beat >= 28.0));
            kicks += n.pitch == GmDrum::kick ? 1 : 0;
        }
        CHECK (kicks == 32);
    }
    // THREE-BAR DOTTED CYCLE: the kick every six sixteenths across three bars (0, 1.5, 3, 4.5, 6 ...).
    {
        const auto layers = layersOf ("Bridge", "THREE-BAR DOTTED CYCLE UNDER A HIGH PEDAL");
        std::vector<double> kicks;
        for (const auto& n : layers[(size_t) ComposerLayer::drums].notes)
            if (n.pitch == GmDrum::kick && n.beat < 12.0)
                kicks.push_back (n.beat);
        CHECK (kicks == std::vector<double> { 0.0, 1.5, 3.0, 4.5, 6.0, 7.5, 9.0, 10.5 });
    }
    // RISING FIFTHS: the guitars and the bass out; the keys' fifths on 1, the a of 1 and the and of 2.
    {
        const auto layers = layersOf ("Bridge", "RISING FIFTHS ON 1, 1-A, 2-AND, BAND OUT");
        CHECK (layers[(size_t) ComposerLayer::guitar].notes.empty());
        CHECK (layers[(size_t) ComposerLayer::bass].notes.empty());
        std::vector<double> starts;
        for (const auto& n : layers[(size_t) ComposerLayer::chords].notes)
            if (n.beat < 4.0 && (starts.empty() || starts.back() != n.beat))
                starts.push_back (n.beat);
        CHECK (starts == std::vector<double> { 0.0, 0.75, 1.5, 3.0 });
    }
    // ONE HIT ON ONE-AND: the guitar only on the and of 1 of every other bar, until the last bar's walk.
    {
        const auto layers = layersOf ("Breakdown", "ONE HIT ON ONE-AND, EVERY OTHER BAR");
        for (const auto& n : layers[(size_t) ComposerLayer::guitar].notes)
            if (n.beat < 28.0)
                CHECK ((std::abs (std::fmod (n.beat, 8.0) - 0.5) < 1.0e-6));
        // The kick with every hit, nothing else.
        for (const auto& n : layers[(size_t) ComposerLayer::drums].notes)
            CHECK ((n.pitch == GmDrum::kick || n.pitch == GmDrum::crash));
    }
}

TEST_CASE ("0.216.0: round eight's intros and transitions", "[sections][transitions][trans216]")
{
    const char* names[] = { "ROOT HELD, HALF-STEP NEIGHBOURS ON FOUR", "SNARE AND TOMS TRADING SIXTEENTHS", "BLUES WALK DOWN IN THREES", "TWO QUARTER HITS AND AIR",
                            "FOURTH DYADS CLIMBING ON THE DOTTED GRID", "TWO CHORDS IN THREE EIGHTHS, BASS ON THE ANDS", "HELD CHORD, THREE STEPS UP ON TOP",
                            "CHROMATIC BASS FALL INTO THE NEXT", "A BAR OF HITS, HALF A BAR OF AIR, EIGHTHS", "OFF-BEAT STABS BAR, KICK AND CRASH WITH THEM",
                            "SIXTEENTH PAIRS ON EVERY BEAT", "A BAR OF DYAD TREMOLO, THEN THE CHORD HELD", "ALL-LANE SIXTEENTH CELL, KICK AND OPEN HAT QUARTERS",
                            "EIGHTHS TO BEAT THREE, THEN SILENCE", "THREE EVEN STRUMS FALLING" };
    const auto& list = sectionTransitions();
    REQUIRE (list.size() == 93 + std::size (names) + 7 + 16 + 38 + 12 + 24 + 14);
    for (size_t i = 0; i < std::size (names); ++i)
        CHECK (list[93 + i].name == names[i]);
    const auto with = [] (const juce::String& name)
    {
        ComposerState s;
        s.transition = name;
        s.lane (ComposerLayer::acoustic).on = true;
        return composeLayers (s, cleanSpans(), ComposerContext {});
    };
    const std::array<ComposerLayer, 5> lanes { ComposerLayer::chords, ComposerLayer::bass, ComposerLayer::guitar, ComposerLayer::drums, ComposerLayer::acoustic };
    const auto none = with ({});
    std::set<juce::String> seen;
    for (const auto* name : names)
    {
        INFO (name);
        REQUIRE (sectionTransitionNamed (name).has_value());
        CHECK (transitionGroupOrder().contains (transitionGroupOf (name)));
        const auto all = with (name);
        auto changed = false;
        juce::String k;
        for (const auto l : lanes)
        {
            changed = changed || ! sameNotes (all[(size_t) l], none[(size_t) l]);
            for (const auto& n : all[(size_t) l].notes)
            {
                k << (int) l << ":" << n.pitch << "@" << juce::roundToInt (n.beat * 96.0) << ";";
                CHECK (n.beat + n.length <= 32.0 + 1.0e-6);
                CHECK (n.length > 0.0);
                if (n.beat < 24.0 - 1.0e-6)
                    CHECK (std::find_if (none[(size_t) l].notes.begin(), none[(size_t) l].notes.end(),
                                         [&n] (const LineNote& o) { return o.beat == n.beat && o.pitch == n.pitch; })
                           != none[(size_t) l].notes.end());
            }
        }
        CHECK (changed);
        CHECK (seen.insert (k).second);
        CHECK (sameNotes (all[(size_t) ComposerLayer::melody], none[(size_t) ComposerLayer::melody]));
    }
    const auto startsIn = [] (const LineIdea& idea, double from, double to, int pitch = -1)
    {
        std::set<int> at;
        for (const auto& n : idea.notes)
            if (! n.keyswitch && n.beat >= from - 1.0e-6 && n.beat < to - 1.0e-6 && (pitch < 0 || n.pitch == pitch))
                at.insert (juce::roundToInt ((n.beat - from) * 4.0));
        return at;
    };
    // OFF-BEAT STABS: the guitar, the bass and the kick only on the off eighths of the last bar.
    {
        const auto all = with ("OFF-BEAT STABS BAR, KICK AND CRASH WITH THEM");
        const std::set<int> offBeats { 2, 6, 10, 14 };
        CHECK (startsIn (all[(size_t) ComposerLayer::guitar], 28.0, 32.0) == offBeats);
        CHECK (startsIn (all[(size_t) ComposerLayer::bass], 28.0, 32.0) == offBeats);
        CHECK (startsIn (all[(size_t) ComposerLayer::drums], 28.0, 32.0, GmDrum::kick) == offBeats);
    }
    // CHROMATIC BASS FALL: twelve sixteenths falling a half step each, the last a half step over the next root (A: 34 over 33).
    {
        const auto all = with ("CHROMATIC BASS FALL INTO THE NEXT");
        std::vector<int> fall;
        for (const auto& n : all[(size_t) ComposerLayer::bass].notes)
            if (n.beat >= 29.0 - 1.0e-6)
                fall.push_back (n.pitch);
        REQUIRE (fall.size() == 12);
        for (size_t i = 1; i < fall.size(); ++i)
            CHECK (fall[i] == fall[i - 1] - 1);
        CHECK (fall.back() % 12 == 10);
    }
    // EIGHTHS TO BEAT THREE: nothing pitched after beat 3 of the last bar.
    {
        const auto all = with ("EIGHTHS TO BEAT THREE, THEN SILENCE");
        for (const auto l : { ComposerLayer::guitar, ComposerLayer::bass, ComposerLayer::chords })
            CHECK (startsIn (all[(size_t) l], 28.0, 32.0) == std::set<int> { 0, 2, 4, 6, 8 });
    }

    // The two intros: every lane's options a different part.
    const auto spans = cleanSpans();
    const ComposerContext c;
    for (const auto* type : { "ROOT-AND-THIRD EIGHTHS ALONE, THE KIT IN STAGES", "BASS FLICKS UNDER A KEYS RUN" })
    {
        INFO (type);
        const auto intro = sectionTypesFor ("Intro");
        REQUIRE (std::any_of (intro.begin(), intro.end(), [&] (const SectionType& t) { return t.name == type; }));
        ComposerState s;
        applySectionType (s, "Intro", type);
        REQUIRE (s.sectionType == type);
        for (const auto l : composerLayers())
        {
            if (baseSectionApproaches (s, l).isEmpty())
                continue;
            const auto choices = composerChoices (l, s, spans, c);
            std::set<juce::String> keys;
            for (size_t o = 0; o < choices.size(); ++o)
            {
                const auto option = sectionApproaches (s, l)[(int) o];
                INFO (composerLayerName (l) << " " << option);
                juce::String kk;
                for (const auto& n : choices[o].notes)
                    kk << n.pitch << "@" << juce::roundToInt (n.beat * 96.0) << "/" << juce::roundToInt (n.length * 96.0) << (n.harmony ? "h" : "") << ";";
                CHECK (keys.insert (kk).second);
                if (option != "OUT" && option != "SILENT")
                    CHECK (! choices[o].notes.empty());
            }
        }
    }
    // THE KIT IN STAGES: no drums in the first three bars, the open hat on 2 and 4 in bars 4 and 5.
    {
        ComposerState s;
        applySectionType (s, "Intro", "ROOT-AND-THIRD EIGHTHS ALONE, THE KIT IN STAGES");
        const auto layers = composeLayers (s, spans, c);
        for (const auto& n : layers[(size_t) ComposerLayer::drums].notes)
            CHECK (n.beat >= 12.0 - 1.0e-6);
        CHECK (startsIn (layers[(size_t) ComposerLayer::drums], 12.0, 16.0) == std::set<int> { 4, 12 });
    }
}

TEST_CASE ("0.217.0: round eight's shared guitar options and acoustic styles", "[sections][types][shared217]")
{
    const ComposerContext c;
    const auto spans = cleanSpans();   // (A minor: Am F C G, a bar each, 8 bars)
    const auto extras = extraApproaches (ComposerLayer::guitar);
    REQUIRE (extras.size() >= 46);
    juce::StringArray added;
    for (int i = extras.size() - 46; i < extras.size(); ++i)
        added.add (extras[i]);
    for (const auto& [section, type] : std::vector<std::pair<juce::String, juce::String>> { { "Chorus", "DRIVING" }, { "Verse", "CLEAN VERSE" } })
    {
        ComposerState s;
        applySectionType (s, section, type);
        const auto all = sectionApproaches (s, ComposerLayer::guitar);
        std::set<juce::String> seen;
        for (int i = 0; i < all.size(); ++i)
        {
            auto t = s;
            t.lane (ComposerLayer::guitar).approach = i;
            const auto layers = composeLayers (t, spans, c);
            const auto& idea = layers[(size_t) ComposerLayer::guitar];
            juce::String k;
            for (const auto& n : idea.notes)
                k << n.pitch << "@" << juce::roundToInt (n.beat * 96.0) << (n.harmony ? "h" : "") << ";";
            if (added.contains (all[i]))
            {
                INFO (type << " " << all[i]);
                CHECK_FALSE (baseSectionApproaches (s, ComposerLayer::guitar).contains (all[i]));
                CHECK (! idea.notes.empty());
                for (const auto& n : idea.notes)
                {
                    CHECK (n.length > 0.0);
                    CHECK (n.beat + n.length <= 32.0 + 1.0e-6);
                }
                CHECK (seen.count (k) == 0);   // (different from every option before it)
            }
            seen.insert (k);
        }
        for (const auto& name : added)
            CHECK (all.contains (name));
    }
    // The ten new acoustic styles: each plays, each different from the others.
    const auto& styles = acousticGuitarStyles();
    REQUIRE (styles.size() == 45 + 4);
    std::set<juce::String> seen;
    for (int i = 0; i < styles.size(); ++i)
    {
        ComposerState s;
        s.lane (ComposerLayer::acoustic).on = true;
        s.lane (ComposerLayer::acoustic).style = i;
        const auto layers = composeLayers (s, spans, c);
        const auto& idea = layers[(size_t) ComposerLayer::acoustic];
        juce::String k;
        for (const auto& n : idea.notes)
            k << n.pitch << "@" << juce::roundToInt (n.beat * 96.0) << (n.harmony ? "h" : "") << ";";
        if (i >= 35)
        {
            INFO (styles[i]);
            CHECK (! idea.notes.empty());
            for (const auto& n : idea.notes)
                CHECK (n.beat + n.length <= 32.0 + 1.0e-6);
            CHECK (seen.count (k) == 0);
        }
        seen.insert (k);
    }
}

TEST_CASE ("0.218.0: round eight's shared drum, bass and keys options", "[sections][types][shared218]")
{
    const ComposerContext c;
    const auto spans = cleanSpans();   // (A minor: Am F C G, a bar each, 8 bars)
    for (const auto& [l, count] : std::vector<std::pair<ComposerLayer, int>> { { ComposerLayer::drums, 20 }, { ComposerLayer::bass, 6 }, { ComposerLayer::chords, 8 } })
    {
        const auto extras = extraApproaches (l);
        REQUIRE (extras.size() >= count);
        juce::StringArray added;
        for (int i = extras.size() - count; i < extras.size(); ++i)
            added.add (extras[i]);
        for (const auto& [section, type] : std::vector<std::pair<juce::String, juce::String>> { { "Chorus", "DRIVING" }, { "Verse", "CLEAN VERSE" } })
        {
            ComposerState s;
            applySectionType (s, section, type);
            const auto all = sectionApproaches (s, l);
            if (l == ComposerLayer::bass)
                CHECK (all[all.size() - 1] == "LOCKED WITH THE KICK");   // (still last)
            std::set<juce::String> seen;
            for (int i = 0; i < all.size(); ++i)
            {
                auto t = s;
                t.lane (l).approach = i;
                const auto layers = composeLayers (t, spans, c);
                const auto& idea = layers[(size_t) l];
                juce::String k;
                for (const auto& n : idea.notes)
                    k << n.pitch << "@" << juce::roundToInt (n.beat * 96.0) << (n.harmony ? "h" : "") << ";";
                if (added.contains (all[i]))
                {
                    INFO (type << " " << all[i]);
                    CHECK_FALSE (baseSectionApproaches (s, l).contains (all[i]));
                    CHECK (! idea.notes.empty());
                    CHECK (idea.description.isNotEmpty());
                    for (const auto& n : idea.notes)
                    {
                        CHECK (n.length > 0.0);
                        CHECK (n.beat + n.length <= 32.0 + 1.0e-6);
                    }
                    CHECK (seen.count (k) == 0);   // (different from every option before it)
                }
                seen.insert (k);
            }
            for (const auto& name : added)
                CHECK (all.contains (name));
        }
    }
}

TEST_CASE ("0.221.0: a block's chords changed on the chord track are what ARCHITECT composes over", "[sections][blockchords]")
{
    Finish::set (Finish::Type::pearlWhite, false);
    Studio studio (false);
    studio.appendSongSection ("Verse", 4);
    studio.appendSongSection ("Solo", 4);

    ComposerPage page (studio);
    page.setSize (1700, 940);
    page.targetSection (studio.getSongSections().blocks[1].id);
    // No chords on the chord track yet: the library's progression, as before.
    CHECK_FALSE (page.getState().fromChordTrack);
    REQUIRE_FALSE (page.getSpans().empty());

    // The solo's chords set in the block editor (the owner's report): ARCHITECT reads them.
    const std::vector<Studio::SectionChord> solo { { Chord { 2, Chord::Type::minor }, 8.0 }, { Chord { 10, Chord::Type::major }, 8.0 } };
    REQUIRE (studio.setSectionChords (1, solo));
    page.refreshForTests();
    CHECK (page.getState().fromChordTrack);
    REQUIRE (page.getSpans().size() == 2);
    CHECK (page.getSpans()[0].chord == solo[0].chord);
    CHECK (page.getSpans()[1].chord == solo[1].chord);
    CHECK (page.getSpans()[0].start == Catch::Approx (16.0));

    // LIBRARY chosen afterwards stays chosen while those chords don't change...
    page.setFromChordTrack (false);
    page.refreshForTests();
    CHECK_FALSE (page.getState().fromChordTrack);

    // ...and changing them again reads them again.
    auto changed = solo;
    changed[1].chord = Chord { 7, Chord::Type::major };
    REQUIRE (studio.setSectionChords (1, changed));
    page.refreshForTests();
    CHECK (page.getState().fromChordTrack);
    REQUIRE (page.getSpans().size() == 2);
    CHECK (page.getSpans()[1].chord == changed[1].chord);

    // Aiming at a block that has chords reads them too.
    const std::vector<Studio::SectionChord> verse { { Chord { 9, Chord::Type::minor }, 16.0 } };
    REQUIRE (studio.setSectionChords (0, verse));
    page.setFromChordTrack (false);
    page.targetSection (studio.getSongSections().blocks[0].id);
    CHECK (page.getState().fromChordTrack);
    REQUIRE (page.getSpans().size() == 1);
    CHECK (page.getSpans()[0].chord == verse[0].chord);
}

TEST_CASE ("0.229.0: a block's number typed moves it there, its music with it", "[sections][ui][numbers]")
{
    Finish::set (Finish::Type::pearlWhite, false);
    Song song;
    auto& studio = song.studio;
    MainView view (studio);
    view.setSize (1600, 900);
    studio.dispatchPendingMessages();
    auto& arrange = view.getArrangeView();
    // Numbered 1, 2, 3 from the left, a box at each block's top left.
    for (int i = 0; i < 3; ++i)
    {
        CHECK (arrange.sectionNumberOf (i) == i + 1);
        const auto box = arrange.getSectionNumberBox (i);
        REQUIRE_FALSE (box.isEmpty());
        CHECK (arrange.getSectionBounds (i).contains (box));
        CHECK (arrange.sectionBlockAt (box.getCentre()) == i);
    }
    // A double-click on the chorus's number opens the box with its number in it.
    const auto box = arrange.getSectionNumberBox (2).getCentre();
    arrange.mouseDown (mouseAt (arrange, box, box));
    arrange.mouseUp (mouseAt (arrange, box, box));
    arrange.mouseDoubleClick (mouseAt (arrange, box, box, 2));
    auto* entry = arrange.getSectionNumberEditor();
    REQUIRE (entry != nullptr);
    CHECK (entry->getText() == "3");
    CHECK (view.getComposerWindow() == nullptr);   // (the number, not the block: the composer isn't opened)
    // 1 typed: the chorus goes first, its note with it; one undo step.
    entry->setText ("1", false);
    arrange.commitSectionNumber();
    studio.dispatchPendingMessages();
    CHECK (arrange.getSectionNumberEditor() == nullptr);
    CHECK (song.names() == juce::StringArray { "Chorus", "Intro", "Verse" });
    CHECK (song.pitchAt (0.0) == 64);
    studio.undo();
    CHECK (song.names() == juce::StringArray { "Intro", "Verse", "Chorus" });
    // Past the end: last. Its own number or nonsense: nothing.
    CHECK (arrange.moveSectionToNumber (0, 9));
    CHECK (song.names() == juce::StringArray { "Verse", "Chorus", "Intro" });
    CHECK_FALSE (arrange.moveSectionToNumber (2, 3));
    CHECK_FALSE (arrange.moveSectionToNumber (0, 0));
    // The block editor's POSITION.
    SectionEditor editor (studio, studio.getSongSections().blocks[2].id);
    CHECK (editor.getPositionBox().getNumItems() == 3);
    CHECK (editor.getPositionBox().getSelectedId() == 3);
    editor.setPosition (2);
    CHECK (song.names() == juce::StringArray { "Verse", "Intro", "Chorus" });
    CHECK (editor.getIndex() == 1);
    CHECK (editor.getPositionBox().getSelectedId() == 2);
}

TEST_CASE ("0.234.0: round nine's verse types, every lane's options a different part", "[sections][types][verse234]")
{
    const ComposerContext c;
    const auto spans = cleanSpans();   // (A minor: Am F C G, a bar each, 8 bars)
    const std::vector<juce::String> names { "MACHINE LOOP, BASS RIFF, GUITARS OUT", "BASS ON THE CHORUS RIFF, FOUR ON THE FLOOR", "HIT ON ONE, PICKUP CHORDS ON FOUR",
                                            "SYNTH OCTAVE BURSTS, GUITARS AND HATS OUT", "RIDE ONLY, BOOMS AND NOISE", "BASS AND ORGAN QUARTER RIFF, TWO STABS",
                                            "HIGH GUITARS CARRY IT, BASS OUT", "SYNTH-BASS LOOP UNDER HALF TIME", "BASS AND ONE MUTED CHUG, DRUMS OUT",
                                            "SOFT CHORD BAR, DOTTED OCTAVE PINGS" };
    const auto verse = sectionTypesFor ("Verse");
    REQUIRE (verse.size() == 235u);
    CHECK (verse[verse.size() - 2].name == "DRONING");
    const auto key = [] (const LineIdea& idea)
    {
        juce::String k;
        for (const auto& n : idea.notes)
            k << n.pitch << "@" << juce::roundToInt (n.beat * 96.0) << "/" << juce::roundToInt (n.length * 96.0) << (n.harmony ? "h" : "") << ";";
        return k;
    };
    for (size_t i = 0; i < names.size(); ++i)
    {
        INFO (names[i]);
        CHECK (verse[95 + i].name == names[i]);
        REQUIRE (sectionTypeCalled (names[i]).has_value());
        ComposerState s;
        applySectionType (s, "Verse", names[i]);
        REQUIRE (s.sectionType == names[i]);
        for (const auto l : composerLayers())
        {
            const auto options = baseSectionApproaches (s, l);
            if (options.isEmpty())
                continue;
            if (l == ComposerLayer::bass)
                CHECK (options[options.size() - 1] == "LOCKED WITH THE KICK");
            const auto choices = composerChoices (l, s, spans, c);
            REQUIRE (choices.size() == (size_t) sectionApproaches (s, l).size());
            std::set<juce::String> seen;
            for (size_t o = 0; o < choices.size(); ++o)
            {
                const auto name = sectionApproaches (s, l)[(int) o];
                INFO (composerLayerName (l) << " " << o << " " << name);
                CHECK (seen.insert (key (choices[o])).second);
                if (name != "OUT" && name != "SILENT")
                    CHECK (! choices[o].notes.empty());
                for (const auto& n : choices[o].notes)
                    CHECK (n.beat < 32.0 - 1.0e-6);
            }
        }
    }

    const auto layersOf = [&] (const juce::String& type, int guitar = 0, int bass = 0, int drums = 0, int keys = 0)
    {
        ComposerState s;
        applySectionType (s, "Verse", type);
        s.lane (ComposerLayer::guitar).approach = guitar;
        s.lane (ComposerLayer::bass).approach = bass;
        s.lane (ComposerLayer::drums).approach = drums;
        s.lane (ComposerLayer::chords).approach = keys;
        return composeLayers (s, spans, c);
    };
    const auto hitsOf = [] (const LineIdea& idea, int note)
    {
        int count = 0;
        for (const auto& n : idea.notes)
            count += n.pitch == note ? 1 : 0;
        return count;
    };
    // The guitars out: nothing on the guitar lane; the machine loop's kick on every eighth and never a fill.
    {
        const auto layers = layersOf ("MACHINE LOOP, BASS RIFF, GUITARS OUT");
        CHECK (layers[(size_t) ComposerLayer::guitar].notes.empty());
        CHECK (hitsOf (layers[(size_t) ComposerLayer::drums], GmDrum::kick) == 8 * 8);
        CHECK (hitsOf (layers[(size_t) ComposerLayer::drums], GmDrum::tomHigh) == 0);
    }
    // HIT ON ONE: every bar a power chord on 1, nothing between 2 and 4, two chords from 4.
    {
        const auto layers = layersOf ("HIT ON ONE, PICKUP CHORDS ON FOUR");
        const auto& g = layers[(size_t) ComposerLayer::guitar];
        REQUIRE (! g.notes.empty());
        for (const auto& n : g.notes)
        {
            const auto inBar = std::fmod (n.beat, 4.0);
            CHECK ((inBar < 0.05 || inBar > 2.95));
        }
    }
    // Ride only: no kick, no snare.
    {
        const auto layers = layersOf ("RIDE ONLY, BOOMS AND NOISE");
        const auto& d = layers[(size_t) ComposerLayer::drums];
        CHECK (hitsOf (d, GmDrum::kick) == 0);
        CHECK (hitsOf (d, GmDrum::snare) == 0);
        CHECK (hitsOf (d, GmDrum::ride) == 8 * 8);
    }
    // Drums out under the muted chug; the chug doesn't follow the chords.
    {
        const auto layers = layersOf ("BASS AND ONE MUTED CHUG, DRUMS OUT");
        CHECK (layers[(size_t) ComposerLayer::drums].notes.empty());
        std::set<int> pitches;
        for (const auto& n : layers[(size_t) ComposerLayer::guitar].notes)
            pitches.insert (n.pitch);
        CHECK (pitches.size() == 2u);
    }
    // Two high guitars: half the notes on the second track.
    {
        const auto layers = layersOf ("HIGH GUITARS CARRY IT, BASS OUT");
        const auto& g = layers[(size_t) ComposerLayer::guitar];
        const auto second = std::count_if (g.notes.begin(), g.notes.end(), [] (const LineNote& n) { return n.harmony; });
        CHECK (second * 2 == (long) g.notes.size());
        CHECK (layers[(size_t) ComposerLayer::bass].notes.empty());
    }
}

TEST_CASE ("0.235.0: round nine's chorus types, every lane's options a different part", "[sections][types][chorus235]")
{
    const ComposerContext c;
    const auto spans = cleanSpans();   // (A minor: Am F C G, a bar each, 8 bars)
    const std::vector<juce::String> names { "RING BAR, SIXTEENTH CHORD STREAM", "HOLD BAR, CHUG BAR, HALF-TIME SNARE", "WHOLE-BAR CHORDS FALLING BY HALF STEPS, CHOIR PEDAL",
                                            "HELD POWER CHORDS OVER THE LOOP", "TWO CHORDS HELD OVER STACCATO ROOT QUARTERS", "PAIRS STEPPING DOWN A STEP A BAR",
                                            "RIFF BAR, HALF-STEP SLIDE BAR", "PUNK EIGHTHS IN 3+3+2, SNARE ON THE DOTS", "CHANT STOP: GUITAR ALONE" };
    const auto chorus = sectionTypesFor ("Chorus");
    REQUIRE (chorus.size() == 200u);
    const auto key = [] (const LineIdea& idea)
    {
        juce::String k;
        for (const auto& n : idea.notes)
            k << n.pitch << "@" << juce::roundToInt (n.beat * 96.0) << "/" << juce::roundToInt (n.length * 96.0) << (n.harmony ? "h" : "") << ";";
        return k;
    };
    for (size_t i = 0; i < names.size(); ++i)
    {
        INFO (names[i]);
        CHECK (chorus[90 + i].name == names[i]);
        REQUIRE (sectionTypeCalled (names[i]).has_value());
        ComposerState s;
        applySectionType (s, "Chorus", names[i]);
        REQUIRE (s.sectionType == names[i]);
        for (const auto l : composerLayers())
        {
            const auto options = baseSectionApproaches (s, l);
            if (options.isEmpty())
                continue;
            if (l == ComposerLayer::bass)
                CHECK (options[options.size() - 1] == "LOCKED WITH THE KICK");
            const auto choices = composerChoices (l, s, spans, c);
            REQUIRE (choices.size() == (size_t) sectionApproaches (s, l).size());
            std::set<juce::String> seen;
            for (size_t o = 0; o < choices.size(); ++o)
            {
                const auto name = sectionApproaches (s, l)[(int) o];
                INFO (composerLayerName (l) << " " << o << " " << name);
                CHECK (seen.insert (key (choices[o])).second);
                if (name != "OUT" && name != "SILENT")
                    CHECK (! choices[o].notes.empty());
                for (const auto& n : choices[o].notes)
                    CHECK (n.beat < 32.0 - 1.0e-6);
            }
        }
    }

    const auto layersOf = [&] (const juce::String& type, int guitar = 0, int bass = 0, int drums = 0, int keys = 0)
    {
        ComposerState s;
        applySectionType (s, "Chorus", type);
        s.lane (ComposerLayer::guitar).approach = guitar;
        s.lane (ComposerLayer::bass).approach = bass;
        s.lane (ComposerLayer::drums).approach = drums;
        s.lane (ComposerLayer::chords).approach = keys;
        return composeLayers (s, spans, c);
    };
    // The stream bar: a chord on every sixteenth of bar 2.
    {
        const auto layers = layersOf ("RING BAR, SIXTEENTH CHORD STREAM");
        std::set<int> starts;
        for (const auto& n : layers[(size_t) ComposerLayer::guitar].notes)
            if (n.beat >= 4.0 && n.beat < 8.0)
                starts.insert (juce::roundToInt (n.beat * 4.0));
        CHECK (starts.size() == 16u);
    }
    // Falling: the guitar's lowest note a half step lower each bar for four bars.
    {
        const auto layers = layersOf ("WHOLE-BAR CHORDS FALLING BY HALF STEPS, CHOIR PEDAL");
        std::vector<int> lows (8, 999);
        for (const auto& n : layers[(size_t) ComposerLayer::guitar].notes)
            lows[(size_t) juce::jlimit (0, 7, (int) (n.beat / 4.0))] = std::min (lows[(size_t) juce::jlimit (0, 7, (int) (n.beat / 4.0))], n.pitch);
        for (int b = 1; b < 4; ++b)
            CHECK ((lows[(size_t) b - 1] - lows[(size_t) b] == 1 || lows[(size_t) b] - lows[(size_t) b - 1] == 11));
    }
    // The chant stop: no drums and no bass, the guitar alone.
    {
        const auto layers = layersOf ("CHANT STOP: GUITAR ALONE");
        CHECK (layers[(size_t) ComposerLayer::drums].notes.empty());
        CHECK (layers[(size_t) ComposerLayer::bass].notes.empty());
        CHECK (! layers[(size_t) ComposerLayer::guitar].notes.empty());
    }
    // The dotted snare: snares on 1, the and of 2 and 4 of a plain bar.
    {
        const auto layers = layersOf ("PUNK EIGHTHS IN 3+3+2, SNARE ON THE DOTS");
        std::set<int> snares;
        for (const auto& n : layers[(size_t) ComposerLayer::drums].notes)
            if (n.pitch == GmDrum::snare && n.beat < 4.0)
                snares.insert (juce::roundToInt (n.beat * 4.0));
        CHECK (snares == std::set<int> { 0, 6, 12 });
    }
}

TEST_CASE ("0.236.0: round nine's other sections, every lane's options a different part", "[sections][types][other236]")
{
    const ComposerContext c;
    const auto spans = cleanSpans();   // (A minor: Am F C G, a bar each, 8 bars)
    const std::vector<std::pair<juce::String, juce::String>> types {
        { "Pre-Chorus", "RING ONCE, THE BASS MOVES THE CHANGES" }, { "Pre-Chorus", "GAPPED QUARTERS OVER THE DISCO HAT" }, { "Pre-Chorus", "HELD HORN LINE OVER THE RIDE GALLOP" },
        { "Intro", "MUSIC-BOX OSTINATO, THE KIT BUILDS UNDER" }, { "Intro", "TRIBAL KICK EIGHTHS, FALLING BASS CELL" }, { "Intro", "SPARSE BASS AND A HIGH RUB OVER KICK QUARTERS" },
        { "Bridge", "LOOP ALONE, THEN THE KEYS, THEN THE BASS" },
        { "Breakdown", "DRONE AND HALF-STEP CALL OVER THE MACHINE" }, { "Breakdown", "HALF-STEP TICK OVER A LONE KICK" }, { "Breakdown", "KEYS OVER THE MACHINE PULSE" },
        { "Breakdown", "STABS EVERY OTHER BAR OVER A CLICK" }, { "Breakdown", "BASS PULSE UNDER HELD CHORDS, DRUMS OUT" }, { "Breakdown", "STOMP ALONE, THEN THE PULSE" },
        { "Outro", "MACHINE STOMP OUTRO" }, { "Outro", "HALF-TIME CHORDS OVER A MARCH" } };
    const auto key = [] (const LineIdea& idea)
    {
        juce::String k;
        for (const auto& n : idea.notes)
            k << n.pitch << "@" << juce::roundToInt (n.beat * 96.0) << "/" << juce::roundToInt (n.length * 96.0) << (n.harmony ? "h" : "") << ";";
        return k;
    };
    for (const auto& [section, name] : types)
    {
        INFO (section << ": " << name);
        const auto list = sectionTypesFor (section);
        CHECK (std::any_of (list.begin(), list.end(), [&] (const SectionType& t) { return t.name == name; }));
        REQUIRE (sectionTypeCalled (name).has_value());
        ComposerState s;
        applySectionType (s, section, name);
        REQUIRE (s.sectionType == name);
        for (const auto l : composerLayers())
        {
            const auto options = baseSectionApproaches (s, l);
            if (options.isEmpty())
                continue;
            if (l == ComposerLayer::bass)
                CHECK (options[options.size() - 1] == "LOCKED WITH THE KICK");
            const auto choices = composerChoices (l, s, spans, c);
            REQUIRE (choices.size() == (size_t) sectionApproaches (s, l).size());
            std::set<juce::String> seen;
            for (size_t o = 0; o < choices.size(); ++o)
            {
                const auto option = sectionApproaches (s, l)[(int) o];
                INFO (composerLayerName (l) << " " << o << " " << option);
                CHECK (seen.insert (key (choices[o])).second);
                if (option != "OUT" && option != "SILENT")
                    CHECK (! choices[o].notes.empty());
                for (const auto& n : choices[o].notes)
                    CHECK (n.beat < 32.0 - 1.0e-6);
            }
        }
    }

    const auto layersOf = [&] (const juce::String& section, const juce::String& type, int drums = 0)
    {
        ComposerState s;
        applySectionType (s, section, type);
        s.lane (ComposerLayer::drums).approach = drums;
        return composeLayers (s, spans, c);
    };
    // The tribal intro: the kick on every eighth, no snare.
    {
        const auto layers = layersOf ("Intro", "TRIBAL KICK EIGHTHS, FALLING BASS CELL");
        std::set<int> kicks;
        for (const auto& n : layers[(size_t) ComposerLayer::drums].notes)
        {
            CHECK (n.pitch != GmDrum::snare);
            if (n.pitch == GmDrum::kick && n.beat < 4.0)
                kicks.insert (juce::roundToInt (n.beat * 2.0));
        }
        CHECK (kicks.size() == 8u);
    }
    // The drums-out breakdown: no drums at all, the bass pulsing.
    {
        const auto layers = layersOf ("Breakdown", "BASS PULSE UNDER HELD CHORDS, DRUMS OUT");
        CHECK (layers[(size_t) ComposerLayer::drums].notes.empty());
        CHECK (! layers[(size_t) ComposerLayer::bass].notes.empty());
    }
    // The march: snares and no kick.
    {
        const auto layers = layersOf ("Outro", "HALF-TIME CHORDS OVER A MARCH");
        const auto& drums = layers[(size_t) ComposerLayer::drums].notes;
        CHECK (std::none_of (drums.begin(), drums.end(), [] (const LineNote& n) { return n.pitch == GmDrum::kick; }));
        CHECK (std::any_of (drums.begin(), drums.end(), [] (const LineNote& n) { return n.pitch == GmDrum::snare; }));
    }
    // The machine stomp outro: the last bar one hit.
    {
        const auto layers = layersOf ("Outro", "MACHINE STOMP OUTRO");
        int last = 0;
        for (const auto& n : layers[(size_t) ComposerLayer::drums].notes)
            if (n.beat >= 28.0)
                ++last;
        CHECK (last == 2);
    }
}

TEST_CASE ("0.237.0: round nine's transitions", "[sections][transitions][trans237]")
{
    const char* names[] = { "QUARTER-NOTE TRIPLET HITS INTO THE NEXT", "KICK AND OPEN HAT ON THE LAST EIGHTH", "KICK SIXTEENTHS FOR THE LAST HALF BAR",
                            "TWO BARS CLIMBING A HALF STEP", "FEEDBACK RING IN", "KICK THREE, SNARE BURSTS", "SNARE ON EVERY BEAT INTO THE STOP" };
    const auto& list = sectionTransitions();
    REQUIRE (list.size() == 108 + std::size (names) + 16 + 38 + 12 + 24 + 14);
    for (size_t i = 0; i < std::size (names); ++i)
        CHECK (list[108 + i].name == names[i]);
    const auto with = [] (const juce::String& name)
    {
        ComposerState s;
        s.transition = name;
        s.lane (ComposerLayer::acoustic).on = true;
        return composeLayers (s, cleanSpans(), ComposerContext {});
    };
    const std::array<ComposerLayer, 5> lanes { ComposerLayer::chords, ComposerLayer::bass, ComposerLayer::guitar, ComposerLayer::drums, ComposerLayer::acoustic };
    const auto none = with ({});
    std::set<juce::String> seen;
    for (const auto* name : names)
    {
        INFO (name);
        REQUIRE (sectionTransitionNamed (name).has_value());
        CHECK (transitionGroupOrder().contains (transitionGroupOf (name)));
        const auto all = with (name);
        auto changed = false;
        juce::String k;
        for (const auto l : lanes)
        {
            changed = changed || ! sameNotes (all[(size_t) l], none[(size_t) l]);
            for (const auto& n : all[(size_t) l].notes)
            {
                k << (int) l << ":" << n.pitch << "@" << juce::roundToInt (n.beat * 96.0) << ";";
                CHECK (n.beat + n.length <= 32.0 + 1.0e-6);
                CHECK (n.length > 0.0);
                if (n.beat < 24.0 - 1.0e-6)
                    CHECK (std::find_if (none[(size_t) l].notes.begin(), none[(size_t) l].notes.end(),
                                         [&n] (const LineNote& o) { return o.beat == n.beat && o.pitch == n.pitch; })
                           != none[(size_t) l].notes.end());
            }
        }
        CHECK (changed);
        CHECK (seen.insert (k).second);
        CHECK (sameNotes (all[(size_t) ComposerLayer::melody], none[(size_t) ComposerLayer::melody]));
    }
    // The triplet hits: three kicks in the last half bar, two beats over three.
    {
        const auto all = with ("QUARTER-NOTE TRIPLET HITS INTO THE NEXT");
        std::vector<double> kicks;
        for (const auto& n : all[(size_t) ComposerLayer::drums].notes)
            if (n.pitch == GmDrum::kick && n.beat >= 30.0 - 1.0e-6)
                kicks.push_back (n.beat);
        REQUIRE (kicks.size() == 3);
        CHECK (kicks[0] == Catch::Approx (30.0));
        CHECK (kicks[1] == Catch::Approx (30.0 + 2.0 / 3.0));
        CHECK (kicks[2] == Catch::Approx (30.0 + 4.0 / 3.0));
    }
    // The climb: the second of the last two bars a half step over the first.
    {
        const auto all = with ("TWO BARS CLIMBING A HALF STEP");
        int first = 999, second = 999;
        for (const auto& n : all[(size_t) ComposerLayer::bass].notes)
        {
            if (n.beat >= 24.0 && n.beat < 28.0)
                first = std::min (first, n.pitch);
            if (n.beat >= 28.0)
                second = std::min (second, n.pitch);
        }
        CHECK ((second - first == 1 || second - first == -11));
    }
    // The stop: nothing starts on the last beat.
    {
        const auto all = with ("SNARE ON EVERY BEAT INTO THE STOP");
        for (const auto l : lanes)
            for (const auto& n : all[(size_t) l].notes)
                CHECK (n.beat < 31.0 - 1.0e-6);
    }
}

TEST_CASE ("0.237.0: round nine's shared options", "[sections][types][shared237]")
{
    const ComposerContext c;
    const auto spans = cleanSpans();   // (A minor: Am F C G, a bar each, 8 bars)
    for (const auto& [l, count] : std::vector<std::pair<ComposerLayer, int>> { { ComposerLayer::guitar, 7 }, { ComposerLayer::drums, 11 },
                                                                               { ComposerLayer::bass, 2 }, { ComposerLayer::chords, 9 } })
    {
        const auto extras = extraApproaches (l);
        REQUIRE (extras.size() >= count);
        juce::StringArray added;
        for (int i = extras.size() - count; i < extras.size(); ++i)
            added.add (extras[i]);
        for (const auto& [section, type] : std::vector<std::pair<juce::String, juce::String>> { { "Chorus", "DRIVING" }, { "Verse", "CLEAN VERSE" } })
        {
            ComposerState s;
            applySectionType (s, section, type);
            const auto all = sectionApproaches (s, l);
            if (all.isEmpty())
                continue;
            if (l == ComposerLayer::bass)
                CHECK (all[all.size() - 1] == "LOCKED WITH THE KICK");
            std::set<juce::String> seen;
            for (int i = 0; i < all.size(); ++i)
            {
                auto t = s;
                t.lane (l).approach = i;
                const auto layers = composeLayers (t, spans, c);
                const auto& idea = layers[(size_t) l];
                juce::String k;
                for (const auto& n : idea.notes)
                    k << n.pitch << "@" << juce::roundToInt (n.beat * 96.0) << (n.harmony ? "h" : "") << ";";
                if (added.contains (all[i]))
                {
                    INFO (type << " " << all[i]);
                    CHECK_FALSE (baseSectionApproaches (s, l).contains (all[i]));
                    CHECK (! idea.notes.empty());
                    CHECK (idea.description.isNotEmpty());
                    for (const auto& n : idea.notes)
                    {
                        CHECK (n.length > 0.0);
                        CHECK (n.beat + n.length <= 32.0 + 1.0e-6);
                    }
                    CHECK (seen.count (k) == 0);
                }
                seen.insert (k);
            }
            for (const auto& name : added)
                CHECK (all.contains (name));
        }
    }
}

TEST_CASE ("0.239.0: round nine's swung types, on a triplet grid in 4/4", "[sections][types][swing238]")
{
    const ComposerContext c;
    const auto spans = cleanSpans();   // (A minor: Am F C G, a bar each, 8 bars)
    const std::vector<juce::String> names { "TRIPLET STOMP, TRITONE CHUG", "SHUFFLE STOMP" };
    const auto verse = sectionTypesFor ("Verse");
    const auto chorus = sectionTypesFor ("Chorus");
    REQUIRE (verse.size() == 235u);
    REQUIRE (chorus.size() == 200u);
    CHECK (verse[105].name == names[0]);
    CHECK (verse[106].name == names[1]);
    CHECK (chorus[99].name == names[0]);
    CHECK (chorus[100].name == names[1]);
    const auto key = [] (const LineIdea& idea)
    {
        juce::String k;
        for (const auto& n : idea.notes)
            k << n.pitch << "@" << juce::roundToInt (n.beat * 96.0) << "/" << juce::roundToInt (n.length * 96.0) << ";";
        return k;
    };
    // Off the triplet grid by more than a hair (humanizing moves notes a little).
    const auto offTriplets = [] (const LineIdea& idea)
    {
        int off = 0;
        for (const auto& n : idea.notes)
            if (! n.keyswitch && std::abs (n.beat * 3.0 - std::round (n.beat * 3.0)) > 0.1)
                ++off;
        return off;
    };
    for (const auto* section : { "Verse", "Chorus" })
        for (const auto& name : names)
        {
            INFO (section << " " << name);
            ComposerState s;
            applySectionType (s, section, name);
            REQUIRE (s.sectionType == name);
            for (const auto l : composerLayers())
            {
                const auto options = baseSectionApproaches (s, l);
                if (options.isEmpty())
                    continue;
                if (l == ComposerLayer::bass)
                    CHECK (options[options.size() - 1] == "LOCKED WITH THE KICK");
                const auto choices = composerChoices (l, s, spans, c);
                REQUIRE (choices.size() == (size_t) sectionApproaches (s, l).size());
                std::set<juce::String> seen;
                for (size_t o = 0; o < choices.size(); ++o)
                {
                    const auto option = sectionApproaches (s, l)[(int) o];
                    INFO (composerLayerName (l) << " " << o << " " << option);
                    CHECK (seen.insert (key (choices[o])).second);
                    if (option != "OUT" && option != "SILENT")
                        CHECK (! choices[o].notes.empty());
                    for (const auto& n : choices[o].notes)
                        CHECK (n.beat < 32.0 - 1.0e-6);
                    // The type's own options sit on the triplets (not the shared ones after them).
                    if ((int) o < options.size() && option != "ROOTS HELD" && option != "LOCKED WITH THE KICK" && option != "HELD PADS" && option != "DOUBLES THE GUITAR")
                        CHECK (offTriplets (choices[o]) == 0);
                }
            }
        }

    const auto layersOf = [&] (const juce::String& type, int guitar = 0, int bass = 0, int drums = 0, int keys = 0)
    {
        ComposerState s;
        applySectionType (s, "Verse", type);
        s.lane (ComposerLayer::guitar).approach = guitar;
        s.lane (ComposerLayer::bass).approach = bass;
        s.lane (ComposerLayer::drums).approach = drums;
        s.lane (ComposerLayer::chords).approach = keys;
        return composeLayers (s, spans, c);
    };
    // The triplet riff: the flat five (6 over the root) in every bar, the fourth bar's back half on the flat third.
    {
        const auto layers = layersOf ("TRIPLET STOMP, TRITONE CHUG");
        const auto& g = layers[(size_t) ComposerLayer::guitar].notes;
        int lowest = 999;
        for (const auto& n : g)
            lowest = std::min (lowest, n.pitch);
        std::set<int> intervalsInBarFour;
        for (const auto& n : g)
            if (n.beat >= 14.0 && n.beat < 16.0)
                intervalsInBarFour.insert (n.pitch);
        CHECK (! intervalsInBarFour.empty());
        // The stomp: the kick on three triplets in a row after each half bar's snare.
        int kicks = 0;
        for (const auto& n : layers[(size_t) ComposerLayer::drums].notes)
            if (n.pitch == 36 && n.beat < 2.0)
                ++kicks;
        CHECK (kicks == 3);
        CHECK (offTriplets (layers[(size_t) ComposerLayer::drums]) == 0);
    }
    // The shuffle: the guitar on 1 and the a (two thirds) of each beat, nothing on the straight and.
    {
        const auto layers = layersOf ("SHUFFLE STOMP");
        int onThird = 0, onTwoThirds = 0, straightAnd = 0;
        for (const auto& n : layers[(size_t) ComposerLayer::guitar].notes)
        {
            const auto in = n.beat - std::floor (n.beat + 1.0e-6);
            if (std::abs (in - 2.0 / 3.0) < 0.05) ++onTwoThirds;
            if (std::abs (in - 1.0 / 3.0) < 0.05) ++onThird;
            if (std::abs (in - 0.5) < 0.05) ++straightAnd;
        }
        CHECK (onTwoThirds >= 24);
        CHECK (onThird == 0);
        CHECK (straightAnd == 0);
        // No hats in the stomp.
        for (const auto& n : layers[(size_t) ComposerLayer::drums].notes)
            CHECK ((n.pitch != 42 && n.pitch != 46 && n.pitch != 44));
    }
}

TEST_CASE ("0.240.0: round ten's verse types, every lane's options a different part", "[sections][types][verse240]")
{
    const ComposerContext c;
    const auto spans = cleanSpans();   // (A minor: Am F C G, a bar each, 8 bars)
    const std::vector<juce::String> names { "PIANO BALLAD VERSE", "POWER-BALLAD VERSE, GUITAR ANSWERS", "BAND HIT EVERY FOUR BARS UNDER THE PIANO",
                                            "LOOP VERSE, BASS CLIMB EVERY BAR", "CHORD ON ONE, MUTED EIGHTH PEDAL", "RIFF BAR, HITS BAR",
                                            "QUIET VERSE: MUTED DYADS, NO SNARE", "BASS AND STRINGS STABS IN TURN UNDER PIANO EIGHTHS",
                                            "PIANO HALF NOTES, BASS STEPPING BY INVERSIONS", "TOM-GROOVE VERSE, BROKEN POWER CHORDS",
                                            "CHUNK BAR, SINGLE-NOTE ANSWER BAR", "PEDAL EIGHTHS, A TRIAD PULSE IN THE SECOND HALF",
                                            "FOUR ON THE FLOOR, ONE CHIMING NOTE" };
    const auto verse = sectionTypesFor ("Verse");
    REQUIRE (verse.size() == 235u);
    CHECK (verse[verse.size() - 2].name == "DRONING");
    const auto key = [] (const LineIdea& idea)
    {
        juce::String k;
        for (const auto& n : idea.notes)
            k << n.pitch << "@" << juce::roundToInt (n.beat * 96.0) << "/" << juce::roundToInt (n.length * 96.0) << (n.harmony ? "h" : "") << ";";
        return k;
    };
    for (size_t i = 0; i < names.size(); ++i)
    {
        INFO (names[i]);
        CHECK (verse[107 + i].name == names[i]);
        REQUIRE (sectionTypeCalled (names[i]).has_value());
        ComposerState s;
        applySectionType (s, "Verse", names[i]);
        REQUIRE (s.sectionType == names[i]);
        for (const auto l : composerLayers())
        {
            const auto options = baseSectionApproaches (s, l);
            if (options.isEmpty())
                continue;
            if (l == ComposerLayer::bass)
                CHECK (options[options.size() - 1] == "LOCKED WITH THE KICK");
            const auto choices = composerChoices (l, s, spans, c);
            REQUIRE (choices.size() == (size_t) sectionApproaches (s, l).size());
            std::set<juce::String> seen;
            for (size_t o = 0; o < choices.size(); ++o)
            {
                const auto name = sectionApproaches (s, l)[(int) o];
                INFO (composerLayerName (l) << " " << o << " " << name);
                CHECK (seen.insert (key (choices[o])).second);
                if (name != "OUT" && name != "SILENT")
                    CHECK (! choices[o].notes.empty());
                for (const auto& n : choices[o].notes)
                    CHECK (n.beat < 32.0 - 1.0e-6);
            }
        }
    }

    const auto layersOf = [&] (const juce::String& type, int guitar = 0, int bass = 0, int drums = 0, int keys = 0)
    {
        ComposerState s;
        applySectionType (s, "Verse", type);
        s.lane (ComposerLayer::guitar).approach = guitar;
        s.lane (ComposerLayer::bass).approach = bass;
        s.lane (ComposerLayer::drums).approach = drums;
        s.lane (ComposerLayer::chords).approach = keys;
        return composeLayers (s, spans, c);
    };
    const auto hitsOf = [] (const LineIdea& idea, int note)
    {
        int count = 0;
        for (const auto& n : idea.notes)
            count += n.pitch == note ? 1 : 0;
        return count;
    };
    // The piano ballad: no drums or bass in the first half.
    {
        const auto layers = layersOf ("PIANO BALLAD VERSE");
        for (const auto l : { ComposerLayer::drums, ComposerLayer::bass })
            for (const auto& n : layers[(size_t) l].notes)
                CHECK (n.beat >= 16.0 - 1.0e-6);
        CHECK (! layers[(size_t) ComposerLayer::chords].notes.empty());
    }
    // The band hit every four bars: the kick only on bars 1 and 5, twice each.
    {
        const auto layers = layersOf ("BAND HIT EVERY FOUR BARS UNDER THE PIANO");
        const auto& d = layers[(size_t) ComposerLayer::drums];
        CHECK (hitsOf (d, GmDrum::kick) == 4);
        for (const auto& n : d.notes)
            CHECK (std::fmod (n.beat, 16.0) < 1.0);
    }
    // The quiet verse: no snare at all.
    {
        const auto layers = layersOf ("QUIET VERSE: MUTED DYADS, NO SNARE");
        CHECK (hitsOf (layers[(size_t) ComposerLayer::drums], GmDrum::snare) == 0);
        CHECK (hitsOf (layers[(size_t) ComposerLayer::drums], GmDrum::pedalHat) > 0);
    }
    // The tom groove: the floor tom on every bar, no snare or hats.
    {
        const auto layers = layersOf ("TOM-GROOVE VERSE, BROKEN POWER CHORDS");
        const auto& d = layers[(size_t) ComposerLayer::drums];
        CHECK (hitsOf (d, GmDrum::tomFloor) == 5 * 8);
        CHECK (hitsOf (d, GmDrum::snare) == 0);
        CHECK (hitsOf (d, GmDrum::closedHat) == 0);
    }
    // Bass by inversions: every move between half notes is a small step (at most a fourth).
    {
        const auto layers = layersOf ("PIANO HALF NOTES, BASS STEPPING BY INVERSIONS");
        const auto& b = layers[(size_t) ComposerLayer::bass].notes;
        REQUIRE (b.size() == 16u);
        for (size_t i = 1; i < b.size(); ++i)
            CHECK (std::abs (b[i].pitch - b[i - 1].pitch) <= 5);
    }
    // The chiming note: one pitch class through all but the five chord.
    {
        const auto layers = layersOf ("FOUR ON THE FLOOR, ONE CHIMING NOTE");
        std::set<int> pitches;
        for (const auto& n : layers[(size_t) ComposerLayer::guitar].notes)
            pitches.insert (n.pitch);
        CHECK (pitches.size() <= 2u);
        CHECK (hitsOf (layers[(size_t) ComposerLayer::drums], GmDrum::snare) == 0);
    }
}

TEST_CASE ("0.241.0: round ten's chorus types, every lane's options a different part", "[sections][types][chorus241]")
{
    const ComposerContext c;
    const auto spans = cleanSpans();   // (A minor: Am F C G, a bar each, 8 bars)
    const std::vector<juce::String> names { "POWER BALLAD CHORUS", "THE FOURTH BAR HIT ON TWO, THREE, FOUR", "ANTHEM PUSH CHORUS", "FIRST CHORUS UNPLUGGED",
                                            "HALF-TIME BALLAD CHORUS, PUSH ON FOUR", "HOOK HALF, THEN FOUR ON THE FLOOR", "CHANT BARS", "BASS DROPS OUT FOR THE CHORUS",
                                            "ORCHESTRAL PULSE, NO SNARE", "TWO-BAR STAB CHORUS", "BALLAD CHORUS, MUTED SIXTEENTHS THROUGH THE CHORD",
                                            "HELD CHORDS UNDER PIANO TRIADS" };
    const auto chorus = sectionTypesFor ("Chorus");
    REQUIRE (chorus.size() == 200u);
    const auto key = [] (const LineIdea& idea)
    {
        juce::String k;
        for (const auto& n : idea.notes)
            k << n.pitch << "@" << juce::roundToInt (n.beat * 96.0) << "/" << juce::roundToInt (n.length * 96.0) << (n.harmony ? "h" : "") << ";";
        return k;
    };
    for (size_t i = 0; i < names.size(); ++i)
    {
        INFO (names[i]);
        CHECK (chorus[101 + i].name == names[i]);
        REQUIRE (sectionTypeCalled (names[i]).has_value());
        ComposerState s;
        applySectionType (s, "Chorus", names[i]);
        REQUIRE (s.sectionType == names[i]);
        for (const auto l : composerLayers())
        {
            const auto options = baseSectionApproaches (s, l);
            if (options.isEmpty())
                continue;
            if (l == ComposerLayer::bass)
                CHECK (options[options.size() - 1] == "LOCKED WITH THE KICK");
            const auto choices = composerChoices (l, s, spans, c);
            REQUIRE (choices.size() == (size_t) sectionApproaches (s, l).size());
            std::set<juce::String> seen;
            for (size_t o = 0; o < choices.size(); ++o)
            {
                const auto name = sectionApproaches (s, l)[(int) o];
                INFO (composerLayerName (l) << " " << o << " " << name);
                CHECK (seen.insert (key (choices[o])).second);
                if (name != "OUT" && name != "SILENT")
                    CHECK (! choices[o].notes.empty());
                for (const auto& n : choices[o].notes)
                    CHECK (n.beat < 32.0 - 1.0e-6);
            }
        }
    }

    const auto layersOf = [&] (const juce::String& type)
    {
        ComposerState s;
        applySectionType (s, "Chorus", type);
        return composeLayers (s, spans, c);
    };
    const auto hitsOf = [] (const LineIdea& idea, int note)
    {
        int count = 0;
        for (const auto& n : idea.notes)
            count += n.pitch == note ? 1 : 0;
        return count;
    };
    // The unplugged chorus: the acoustic lane on, no bass or kit.
    {
        ComposerState s;
        applySectionType (s, "Chorus", "FIRST CHORUS UNPLUGGED");
        CHECK (s.lane (ComposerLayer::acoustic).on);
        const auto layers = composeLayers (s, spans, c);
        CHECK (layers[(size_t) ComposerLayer::bass].notes.empty());
        CHECK (layers[(size_t) ComposerLayer::drums].notes.empty());
        CHECK (! layers[(size_t) ComposerLayer::acoustic].notes.empty());
    }
    // The fourth bar's hits: the kick on the four quarters of bars 4 and 8.
    {
        const auto layers = layersOf ("THE FOURTH BAR HIT ON TWO, THREE, FOUR");
        int inFourth = 0;
        for (const auto& n : layers[(size_t) ComposerLayer::drums].notes)
            if (n.pitch == GmDrum::kick && std::fmod (n.beat, 16.0) >= 12.0 - 0.1)
                ++inFourth;
        CHECK (inFourth == 8);
    }
    // The orchestral pulse: no snare at all.
    CHECK (hitsOf (layersOf ("ORCHESTRAL PULSE, NO SNARE")[(size_t) ComposerLayer::drums], GmDrum::snare) == 0);
    // The bass drops out.
    CHECK (layersOf ("BASS DROPS OUT FOR THE CHORUS")[(size_t) ComposerLayer::bass].notes.empty());
    // Beat 3 empty on the bass under the held chords.
    {
        const auto layers = layersOf ("HELD CHORDS UNDER PIANO TRIADS");   // (kept: never loop over a member of a temporary's [])
        for (const auto& n : layers[(size_t) ComposerLayer::bass].notes)
            CHECK (std::abs (std::fmod (n.beat, 4.0) - 2.0) > 0.1);
    }
}

TEST_CASE ("0.242.0: round ten's pre-choruses, post-chorus, bridges and breakdowns", "[sections][types][other242]")
{
    const ComposerContext c;
    const auto spans = cleanSpans();   // (A minor: Am F C G, a bar each, 8 bars)
    const std::vector<juce::String> pres { "HALF-BAR CHANGES INTO A 3+2+3 STOP", "STOP-TIME HITS AND FILLS", "TRIADS CLIMBING BY STEP", "VERSE RIFF, THE HATS DO THE BUILD" };
    const std::vector<juce::String> bridges { "QUIET BRIDGE, THEN A SNARE-ON-FOUR REBUILD", "UNISON PICKUPS INTO EACH DOWNBEAT", "TWO-CHORD VAMP, OCTAVE BASS",
                                              "BOLERO CRESCENDO", "TONIC PEDAL, ONE CHORD HELD", "HITS BAR, EIGHTHS BAR OVER A PEDAL" };
    const std::vector<juce::String> breakdowns { "DRUMS AND VOICES BREAKDOWN", "SUNG CHORUS OVER TOMS", "HIT, THEN THE HOOK ALONE" };
    const auto pre = sectionTypesFor ("Pre-Chorus");
    const auto post = sectionTypesFor ("Post-Chorus");
    const auto bridge = sectionTypesFor ("Bridge");
    const auto breakdown = sectionTypesFor ("Breakdown");
    for (size_t i = 0; i < pres.size(); ++i)
        CHECK (pre[40 + i].name == pres[i]);
    CHECK (post[31].name == "ANTHEM HITS ON TWO, THREE-AND, FOUR-AND");
    CHECK (sectionTypesFor ("Interlude")[31].name == "ANTHEM HITS ON TWO, THREE-AND, FOUR-AND");
    for (size_t i = 0; i < bridges.size(); ++i)
        CHECK (bridge[bridge.size() - 3 - 12 - 25 - 3 - 22 - bridges.size() + i].name == bridges[i]);
    for (size_t i = 0; i < breakdowns.size(); ++i)
        CHECK (breakdown[breakdown.size() - 2 - 4 - 12 - 2 - 12 - breakdowns.size() + i].name == breakdowns[i]);

    const auto key = [] (const LineIdea& idea)
    {
        juce::String k;
        for (const auto& n : idea.notes)
            k << n.pitch << "@" << juce::roundToInt (n.beat * 96.0) << "/" << juce::roundToInt (n.length * 96.0) << (n.harmony ? "h" : "") << ";";
        return k;
    };
    std::vector<std::pair<juce::String, juce::String>> all;   // (section, type)
    for (const auto& t : pres) all.push_back ({ "Pre-Chorus", t });
    all.push_back ({ "Post-Chorus", "ANTHEM HITS ON TWO, THREE-AND, FOUR-AND" });
    for (const auto& t : bridges) all.push_back ({ "Bridge", t });
    for (const auto& t : breakdowns) all.push_back ({ "Breakdown", t });
    for (const auto& [section, type] : all)
    {
        INFO (section << ": " << type);
        ComposerState s;
        applySectionType (s, section, type);
        REQUIRE (s.sectionType == type);
        for (const auto l : composerLayers())
        {
            const auto options = baseSectionApproaches (s, l);
            if (options.isEmpty())
                continue;
            if (l == ComposerLayer::bass)
                CHECK (options[options.size() - 1] == "LOCKED WITH THE KICK");
            const auto choices = composerChoices (l, s, spans, c);
            REQUIRE (choices.size() == (size_t) sectionApproaches (s, l).size());
            std::set<juce::String> seen;
            for (size_t o = 0; o < choices.size(); ++o)
            {
                const auto name = sectionApproaches (s, l)[(int) o];
                INFO (composerLayerName (l) << " " << o << " " << name);
                CHECK (seen.insert (key (choices[o])).second);
                if (name != "OUT" && name != "SILENT")
                    CHECK (! choices[o].notes.empty());
                for (const auto& n : choices[o].notes)
                    CHECK (n.beat < 32.0 - 1.0e-6);
            }
        }
    }

    const auto layersOf = [&] (const juce::String& section, const juce::String& type)
    {
        ComposerState s;
        applySectionType (s, section, type);
        return composeLayers (s, spans, c);
    };
    const auto hitsOf = [] (const LineIdea& idea, int note)
    {
        int count = 0;
        for (const auto& n : idea.notes)
            count += n.pitch == note ? 1 : 0;
        return count;
    };
    // The 3+2+3 stop: the last bar's crashes on 1, the and of 2 and 4 only.
    {
        const auto layers = layersOf ("Pre-Chorus", "HALF-BAR CHANGES INTO A 3+2+3 STOP");
        std::set<int> crashes;
        for (const auto& n : layers[(size_t) ComposerLayer::drums].notes)
            if (n.pitch == GmDrum::crash)
                crashes.insert (juce::roundToInt ((n.beat - 28.0) * 4.0));
        CHECK (crashes == std::set<int> { 0, 6, 10 });
    }
    // The bolero: no snare backbeat, and the ostinato gets louder.
    {
        const auto layers = layersOf ("Bridge", "BOLERO CRESCENDO");
        CHECK (hitsOf (layers[(size_t) ComposerLayer::drums], GmDrum::snare) == 0);
        const auto& g = layers[(size_t) ComposerLayer::guitar].notes;
        REQUIRE (g.size() > 4);
        CHECK (g.back().velocity > g.front().velocity + 0.1f);
    }
    // The tonic pedal: the bass on the key's root alone.
    {
        std::set<int> classes;
        const auto layers = layersOf ("Bridge", "TONIC PEDAL, ONE CHORD HELD");   // (kept: never loop over a member of a temporary's [])
        for (const auto& n : layers[(size_t) ComposerLayer::bass].notes)
            classes.insert (n.pitch % 12);
        CHECK (classes == std::set<int> { 9 });
    }
    // The quiet bridge: no drums or bass in the first half.
    {
        const auto layers = layersOf ("Bridge", "QUIET BRIDGE, THEN A SNARE-ON-FOUR REBUILD");
        for (const auto l : { ComposerLayer::drums, ComposerLayer::bass })
            for (const auto& n : layers[(size_t) l].notes)
                CHECK (n.beat >= 16.0 - 1.0e-6);
    }
    // Drums and voices: no bass, the guitar out.
    {
        const auto layers = layersOf ("Breakdown", "DRUMS AND VOICES BREAKDOWN");
        CHECK (layers[(size_t) ComposerLayer::bass].notes.empty());
        CHECK (layers[(size_t) ComposerLayer::guitar].notes.empty());
        CHECK (! layers[(size_t) ComposerLayer::drums].notes.empty());
    }
}

TEST_CASE ("0.243.0: round ten's intros and outros", "[sections][types][bookend243]")
{
    const ComposerContext c;
    const auto spans = cleanSpans();   // (A minor: Am F C G, a bar each, 8 bars)
    const std::vector<juce::String> intros { "TWO GUITARS INTERLOCK, NO DRUMS", "A CAPPELLA HOOK, THEN THE BAND", "PAD ALONE, THEN THE BASS PEDAL, THEN THE BAND",
                                             "PIANO ONE-NOTE PEDAL INTRO", "INSTRUMENTAL VERSE ON A BROKEN TRIAD", "A KIT HIT ON THE AND OF FOUR" };
    const std::vector<juce::String> outros { "VAMP TO A FADE", "RIFF VAMP ON THE RELATIVE MINOR", "SOLO OVER SNARE QUARTERS, BASS CLIMBING", "ONE HIT A BAR TO THE END",
                                             "EVERY BEAT HIT, THEN THE GUITAR ALONE", "STRINGS SIXTEENTHS, ENDING ON THE FOUR", "ENDS ON FLAT-SIX TO FLAT-SEVEN",
                                             "TOM BUILD INTO A DOUBLE-TIME CODA", "MAJOR TONIC TO END", "HAND PERCUSSION, BAND OUT", "THE KIT THINS, THE LAST CHORD RINGS" };
    const auto intro = sectionTypesFor ("Intro");
    const auto outro = sectionTypesFor ("Outro");
    for (size_t i = 0; i < intros.size(); ++i)
        CHECK (intro[intro.size() - 2 - 5 - 18 - 7 - 13 - intros.size() + i].name == intros[i]);
    for (size_t i = 0; i < outros.size(); ++i)
        CHECK (outro[outro.size() - 2 - 3 - 8 - 2 - 6 - outros.size() + i].name == outros[i]);

    const auto key = [] (const LineIdea& idea)
    {
        juce::String k;
        for (const auto& n : idea.notes)
            k << n.pitch << "@" << juce::roundToInt (n.beat * 96.0) << "/" << juce::roundToInt (n.length * 96.0) << (n.harmony ? "h" : "") << ";";
        return k;
    };
    std::vector<std::pair<juce::String, juce::String>> all;
    for (const auto& t : intros) all.push_back ({ "Intro", t });
    for (const auto& t : outros) all.push_back ({ "Outro", t });
    for (const auto& [section, type] : all)
    {
        INFO (section << ": " << type);
        ComposerState s;
        applySectionType (s, section, type);
        REQUIRE (s.sectionType == type);
        for (const auto l : composerLayers())
        {
            const auto options = baseSectionApproaches (s, l);
            if (options.isEmpty())
                continue;
            if (l == ComposerLayer::bass)
                CHECK (options[options.size() - 1] == "LOCKED WITH THE KICK");
            const auto choices = composerChoices (l, s, spans, c);
            REQUIRE (choices.size() == (size_t) sectionApproaches (s, l).size());
            std::set<juce::String> seen;
            for (size_t o = 0; o < choices.size(); ++o)
            {
                const auto name = sectionApproaches (s, l)[(int) o];
                INFO (composerLayerName (l) << " " << o << " " << name);
                CHECK (seen.insert (key (choices[o])).second);
                if (name != "OUT" && name != "SILENT")
                    CHECK (! choices[o].notes.empty());
                for (const auto& n : choices[o].notes)
                    CHECK (n.beat < 32.0 - 1.0e-6);
            }
        }
    }

    const auto layersOf = [&] (const juce::String& section, const juce::String& type)
    {
        ComposerState s;
        applySectionType (s, section, type);
        return composeLayers (s, spans, c);
    };
    // A cappella: nothing before the last bar's pickup.
    {
        const auto layers = layersOf ("Intro", "A CAPPELLA HOOK, THEN THE BAND");
        for (const auto l : { ComposerLayer::guitar, ComposerLayer::bass, ComposerLayer::drums })
        {
            REQUIRE (! layers[(size_t) l].notes.empty());
            for (const auto& n : layers[(size_t) l].notes)
                CHECK (n.beat >= 28.0 - 0.1);
        }
    }
    // The flat six to flat seven: the last two bars' bass on F and G (A minor's flat six and seven).
    {
        const auto layers = layersOf ("Outro", "ENDS ON FLAT-SIX TO FLAT-SEVEN");
        const auto& b = layers[(size_t) ComposerLayer::bass].notes;
        REQUIRE (b.size() == 8u);
        CHECK (b[6].pitch % 12 == 5);
        CHECK (b[7].pitch % 12 == 7);
    }
    // The major tonic: the last chord has A, C sharp and E.
    {
        const auto layers = layersOf ("Outro", "MAJOR TONIC TO END");
        std::set<int> last;
        for (const auto& n : layers[(size_t) ComposerLayer::guitar].notes)
            if (n.beat >= 28.0 - 0.1)
                last.insert (n.pitch % 12);
        CHECK (last.count (1) == 1);
        CHECK (last.count (0) == 0);
    }
    // The fade: the guitar's last notes quieter than its first.
    {
        const auto layers = layersOf ("Outro", "VAMP TO A FADE");
        const auto& g = layers[(size_t) ComposerLayer::guitar].notes;
        REQUIRE (g.size() > 2);
        CHECK (g.back().velocity < g.front().velocity * 0.7f);
    }
    // Hand percussion: the bass and guitar out.
    {
        const auto layers = layersOf ("Outro", "HAND PERCUSSION, BAND OUT");
        CHECK (layers[(size_t) ComposerLayer::bass].notes.empty());
        CHECK (layers[(size_t) ComposerLayer::guitar].notes.empty());
    }
}

TEST_CASE ("0.244.0: round ten's transitions", "[sections][transitions][trans244]")
{
    const char* names[] = { "STOP BAR BEFORE THE NEXT", "DRUM-DROP BAR", "FLAT-SIX LAUNCH, TWO BARS", "THINNING ROLL BUILD", "UNISON 3+3+3+3+4 BAR",
                            "TWO-BEAT PICKUP BAR", "TOM EIGHTHS UNDER A RINGING CHORD", "KICK QUARTERS, THEN KICK AND SNARE QUARTERS", "PAIRED-SIXTEENTH BUILD BAR",
                            "BAND HITS FROM TWO-AND", "KEYS GLISSANDO INTO THE DOWNBEAT", "EVERYTHING ON ONE, HELD", "BALLAD TOM FILL BAR",
                            "ROOT SIXTEENTHS BUILD", "STOP, TWO HITS ON FOUR", "TWO BARS OF KIT ALONE" };
    const auto& list = sectionTransitions();
    REQUIRE (list.size() == 115 + std::size (names) + 38 + 12 + 24 + 14);
    for (size_t i = 0; i < std::size (names); ++i)
        CHECK (list[115 + i].name == names[i]);
    const auto with = [] (const juce::String& name)
    {
        ComposerState s;
        s.transition = name;
        s.lane (ComposerLayer::acoustic).on = true;
        return composeLayers (s, cleanSpans(), ComposerContext {});
    };
    const std::array<ComposerLayer, 5> lanes { ComposerLayer::chords, ComposerLayer::bass, ComposerLayer::guitar, ComposerLayer::drums, ComposerLayer::acoustic };
    const auto none = with ({});
    std::set<juce::String> seen;
    for (const auto* name : names)
    {
        INFO (name);
        REQUIRE (sectionTransitionNamed (name).has_value());
        CHECK (transitionGroupOrder().contains (transitionGroupOf (name)));
        const auto all = with (name);
        auto changed = false;
        juce::String k;
        for (const auto l : lanes)
        {
            changed = changed || ! sameNotes (all[(size_t) l], none[(size_t) l]);
            for (const auto& n : all[(size_t) l].notes)
            {
                k << (int) l << ":" << n.pitch << "@" << juce::roundToInt (n.beat * 96.0) << ";";
                CHECK (n.beat + n.length <= 32.0 + 1.0e-6);
                CHECK (n.length > 0.0);
                if (n.beat < 24.0 - 1.0e-6)
                    CHECK (std::find_if (none[(size_t) l].notes.begin(), none[(size_t) l].notes.end(),
                                         [&n] (const LineNote& o) { return o.beat == n.beat && o.pitch == n.pitch; })
                           != none[(size_t) l].notes.end());
            }
        }
        CHECK (changed);
        CHECK (seen.insert (k).second);
        CHECK (sameNotes (all[(size_t) ComposerLayer::melody], none[(size_t) ComposerLayer::melody]));
    }
    // The drum drop: no drums in the last bar, the bass unchanged.
    {
        const auto all = with ("DRUM-DROP BAR");
        for (const auto& n : all[(size_t) ComposerLayer::drums].notes)
            CHECK (n.beat < 28.0 - 1.0e-6);
        CHECK (sameNotes (all[(size_t) ComposerLayer::bass], none[(size_t) ComposerLayer::bass]));
    }
    // The flat-six launch: the bass's last two bars on F (A minor's flat six).
    {
        const auto all = with ("FLAT-SIX LAUNCH, TWO BARS");
        std::set<int> classes;
        for (const auto& n : all[(size_t) ComposerLayer::bass].notes)
            if (n.beat >= 24.0 - 1.0e-6)
                classes.insert (n.pitch % 12);
        CHECK (classes.count (5) == 1);
        CHECK (classes.count (9) == 0);
    }
    // The unison bar: the guitar's last-bar attacks on 0, 3, 6, 9, 12, 13, 14 and 15 sixteenths.
    {
        const auto all = with ("UNISON 3+3+3+3+4 BAR");
        std::set<int> at;
        for (const auto& n : all[(size_t) ComposerLayer::guitar].notes)
            if (n.beat >= 28.0 - 1.0e-6)
                at.insert (juce::roundToInt ((n.beat - 28.0) * 4.0));
        CHECK (at == std::set<int> { 0, 3, 6, 9, 12, 13, 14, 15 });
    }
}

TEST_CASE ("0.245.0: round ten's shared options, under every type", "[sections][types][shared245]")
{
    const ComposerContext c;
    const auto spans = cleanSpans();   // (A minor: Am F C G, a bar each, 8 bars)
    const std::vector<std::pair<ComposerLayer, std::vector<juce::String>>> names {
        { ComposerLayer::guitar, { "CHORDS ON TWO AND FOUR OVER THE BASS", "FULL CHORDS: EIGHTHS, THEN THE ANDS", "RING, THEN EIGHTHS, TWO-BAR CELL",
                                   "RING ON ONE, MUTED CHUGS OFF THE BEAT", "HITS ON ONE, THREE, FOUR AND FOUR-AND", "CHUNKS, THEN A SINGLE-NOTE ANSWER",
                                   "MUTED SIXTEENTH RUNS THROUGH THE CHORD" } },
        { ComposerLayer::drums, { "MACHINE BALLAD GROOVE", "SIXTEENTH HATS ACCENTED ON THE ANDS, CONGAS AND SHAKER", "SNARE AND THREE GHOSTS AFTER EACH BACKBEAT",
                                  "KICK QUARTERS, SNARE ONLY ON THREE", "KICK AND BELL IN TWOS", "WOODBLOCK SIXTEENTHS", "SNARE AND CLAPS ON TWO, THREE AND FOUR",
                                  "COWBELL BACKBEAT", "PEDAL HAT ON THE BEATS, CLOSED PAIRS", "KICK ON ONE AND ITS AND, SNARE ON THREE",
                                  "FLOOR-TOM DRIVE UNDER OPEN-HAT EIGHTHS", "SIDESTICK ON TWO, CABASA SIXTEENTHS", "BALLAD HAT ON TWO AND FOUR ONLY",
                                  "BALLAD GROOVE, KICK ON ONE AND THE A OF FOUR", "OPEN HAT ON TWO, THREE AND FOUR", "BALLAD RIDE ON THE ANDS" } },
        { ComposerLayer::bass, { "ONE, TWO-AND, THREE, FOUR", "LOCKED TO ONE, ONE-AND, THREE", "EIGHTHS WITH BEAT THREE EMPTY" } },
        { ComposerLayer::chords, { "BALLAD CHORUS PIANO PUSHES", "TALK-BOX HOOK", "REVERSE SWELLS INTO EVERY OTHER BAR", "ORGAN CHORD EIGHTHS",
                                   "ORGAN SIXTEENTH STAB PULSE", "BALLAD PIANO 3+3+2 WITH TOP-LINE FILLS", "SYNTH BRASS STABS", "BALLAD PIANO ROCKING COMP",
                                   "KEYS ON TWO, TWO-AND, THREE" } } };
    // Under a round-two type with no tie to these (the verse's MACHINE LOOP), each is offered and plays.
    ComposerState s;
    applySectionType (s, "Verse", "MACHINE LOOP, BASS RIFF, GUITARS OUT");
    for (const auto& [l, list] : names)
    {
        const auto options = sectionApproaches (s, l);
        const auto choices = composerChoices (l, s, spans, c);
        REQUIRE (choices.size() == (size_t) options.size());
        std::set<juce::String> seen;
        for (const auto& name : list)
        {
            INFO (composerLayerName (l) << ": " << name);
            const auto at = options.indexOf (name);
            REQUIRE (at >= 0);
            const auto& idea = choices[(size_t) at];
            CHECK (! idea.notes.empty());
            juce::String k;
            for (const auto& n : idea.notes)
            {
                k << n.pitch << "@" << juce::roundToInt (n.beat * 96.0) << ";";
                CHECK (n.beat < 32.0 - 1.0e-6);
            }
            CHECK (seen.insert (k).second);
        }
    }
    // The bass options stay in front of LOCKED WITH THE KICK.
    CHECK (sectionApproaches (s, ComposerLayer::bass)[sectionApproaches (s, ComposerLayer::bass).size() - 1] == "LOCKED WITH THE KICK");
    // The four new acoustic styles play.
    const auto& styles = acousticGuitarStyles();
    REQUIRE (styles.size() == 49);
    for (int i = 45; i < 49; ++i)
    {
        INFO (styles[i]);
        ComposerState a;
        a.lane (ComposerLayer::acoustic).on = true;
        a.lane (ComposerLayer::acoustic).style = i;
        const auto layers = composeLayers (a, spans, c);
        CHECK (! layers[(size_t) ComposerLayer::acoustic].notes.empty());
    }
}

TEST_CASE ("0.250.0: round eleven's verse types, part one, every lane's options a different part", "[sections][types][verse250]")
{
    const ComposerContext c;
    const auto spans = cleanSpans();   // (A minor: Am F C G, a bar each, 8 bars)
    const std::vector<juce::String> names { "THREE SNARES AFTER A LONE KICK", "PICKED SEVENTHS OVER A FALLING LINE", "ONE KEY NOTE IN 3+3+2, A STEP LOWER EACH BAR",
                                            "LOW OCTAVE EIGHTHS UNDER A SHAKER", "SIX-BEAT RIFF ACROSS THE BAR", "FIFTH AND FOURTH ROCKING OVER THE PEDAL",
                                            "FOUR ON, TWO OFF, UNISON SIXTEENTHS", "MUTED EIGHTHS, STRUMS WITH AN OPEN-STRING TAIL", "CHROMATIC BASS CLIMB, KICK EVERY OTHER BAR",
                                            "STABS, THEN A PICKED RUN IN THE SAME BAR", "TWO TOMS FOR THE BACKBEAT, ROCKING TOP", "TWO KICKS UNDER RINGING DYADS AND SHAKER",
                                            "3+3 GROUPS, BEAT FOUR LEFT OPEN", "STICK LOOP, BASS ROOT PAIRS", "CHORD ON ONE, THE NEXT PUSHED ON FOUR, DOTTED LINE OVER",
                                            "BASS GROOVE, GUITAR ONLY ON THE PICKUPS", "PIANO EIGHTHS AND PIZZICATO OCTAVES, NO BACKBEAT" };
    const auto verse = sectionTypesFor ("Verse");
    REQUIRE (verse.size() == 235u);
    CHECK (verse[verse.size() - 2].name == "DRONING");
    const auto key = [] (const LineIdea& idea)
    {
        juce::String k;
        for (const auto& n : idea.notes)
            k << n.pitch << "@" << juce::roundToInt (n.beat * 96.0) << "/" << juce::roundToInt (n.length * 96.0) << (n.harmony ? "h" : "") << ";";
        return k;
    };
    for (size_t i = 0; i < names.size(); ++i)
    {
        INFO (names[i]);
        CHECK (verse[120 + i].name == names[i]);
        REQUIRE (sectionTypeCalled (names[i]).has_value());
        ComposerState s;
        applySectionType (s, "Verse", names[i]);
        REQUIRE (s.sectionType == names[i]);
        for (const auto l : composerLayers())
        {
            const auto options = baseSectionApproaches (s, l);
            if (options.isEmpty())
                continue;
            if (l == ComposerLayer::bass)
                CHECK (options[options.size() - 1] == "LOCKED WITH THE KICK");
            const auto choices = composerChoices (l, s, spans, c);
            REQUIRE (choices.size() == (size_t) sectionApproaches (s, l).size());
            std::set<juce::String> seen;
            for (size_t o = 0; o < choices.size(); ++o)
            {
                const auto name = sectionApproaches (s, l)[(int) o];
                INFO (composerLayerName (l) << " " << o << " " << name);
                CHECK (seen.insert (key (choices[o])).second);
                if (name != "OUT" && name != "SILENT")
                    CHECK (! choices[o].notes.empty());
                for (const auto& n : choices[o].notes)
                    CHECK (n.beat < 32.0 - 1.0e-6);
            }
        }
    }

    const auto layersOf = [&] (const juce::String& type, int guitar = 0, int bass = 0, int drums = 0, int keys = 0)
    {
        ComposerState s;
        applySectionType (s, "Verse", type);
        s.lane (ComposerLayer::guitar).approach = guitar;
        s.lane (ComposerLayer::bass).approach = bass;
        s.lane (ComposerLayer::drums).approach = drums;
        s.lane (ComposerLayer::chords).approach = keys;
        return composeLayers (s, spans, c);
    };
    const auto hitsOf = [] (const LineIdea& idea, int note)
    {
        int count = 0;
        for (const auto& n : idea.notes)
            count += n.pitch == note ? 1 : 0;
        return count;
    };
    // Three snares after a lone kick: the snare on 2, 3 and 4 of every bar, no hats.
    {
        const auto layers = layersOf ("THREE SNARES AFTER A LONE KICK");
        const auto& d = layers[(size_t) ComposerLayer::drums];
        CHECK (hitsOf (d, GmDrum::snare) == 3 * 8);
        CHECK (hitsOf (d, GmDrum::closedHat) == 0);
        CHECK (layers[(size_t) ComposerLayer::guitar].notes.empty());
    }
    // The six-beat riff: it comes back to the bar line every three bars (its first, hardest chord on bars 1, 4 and 7).
    {
        const auto layers = layersOf ("SIX-BEAT RIFF ACROSS THE BAR");
        std::set<int> starts;
        for (const auto& n : layers[(size_t) ComposerLayer::guitar].notes)
            if (std::fmod (n.beat, 6.0) < 1.0e-6)
                starts.insert (juce::roundToInt (n.beat));
        CHECK (starts == std::set<int> { 0, 6, 12, 18, 24, 30 });
    }
    // Two toms for the backbeat: no snare and no cymbals at all.
    {
        const auto layers = layersOf ("TWO TOMS FOR THE BACKBEAT, ROCKING TOP");
        const auto& d = layers[(size_t) ComposerLayer::drums];
        CHECK (hitsOf (d, GmDrum::snare) == 0);
        CHECK (hitsOf (d, GmDrum::crash) == 0);
        CHECK (hitsOf (d, GmDrum::tomFloor) == 2 * 8);
    }
    // The chromatic climb: sixteenths all through, the bass rising by half steps (b3, 4, b5) over two bars.
    {
        const auto layers = layersOf ("CHROMATIC BASS CLIMB, KICK EVERY OTHER BAR");
        const auto& b = layers[(size_t) ComposerLayer::bass].notes;
        CHECK (b.size() == 16u * 8u);
        CHECK (hitsOf (layers[(size_t) ComposerLayer::drums], GmDrum::kick) == 8);
    }
    // The pushed chord: every chord after the first struck on beat 4 of the bar before.
    {
        const auto layers = layersOf ("CHORD ON ONE, THE NEXT PUSHED ON FOUR, DOTTED LINE OVER");
        for (const auto& n : layers[(size_t) ComposerLayer::guitar].notes)
            CHECK ((n.beat < 1.0e-6 || std::abs (std::fmod (n.beat, 4.0) - 3.0) < 1.0e-6));
    }
    // The stick loop: no kick or snare in the first drums option.
    {
        const auto layers = layersOf ("STICK LOOP, BASS ROOT PAIRS");
        const auto& d = layers[(size_t) ComposerLayer::drums];
        CHECK (hitsOf (d, GmDrum::kick) == 0);
        CHECK (hitsOf (d, GmDrum::snare) == 0);
    }
}

TEST_CASE ("0.251.0: round eleven's verse types, part two, every lane's options a different part", "[sections][types][verse251]")
{
    const ComposerContext c;
    const auto spans = cleanSpans();   // (A minor: Am F C G, a bar each, 8 bars)
    const std::vector<juce::String> names { "TWO BARS OF RIFF, TWO OF KICK UNDER THE VOICE",
                                            "SIX-BAR RIFF, FOUR THE SAME AND TWO TO ANSWER",
                                            "CHORD RUNG, THREE EIGHTHS INTO THE NEXT",
                                            "DOTTED SYNTH BASS UNDER SIXTEENTH CHUGS",
                                            "SIDESTICK BURSTS OVER FOUR ON THE FLOOR",
                                            "SHUFFLED HALF-BAR CHORDS WITH A MUTED SCRATCH",
                                            "NYLON DYAD FLICKS OVER A BALLAD KICK",
                                            "TONIC HELD, THEN EIGHTHS ON THE OTHER THREE",
                                            "TWO GALLOP BARS, TWO BARS OF RING",
                                            "SHORT CHORD STABS ON TWO, TWO-AND AND FOUR",
                                            "SLAP OCTAVE BASS UNDER A SIXTEENTH ARPEGGIO",
                                            "SIXTEENTH BASS RIFF, A RUN TO THE BAR LINE",
                                            "THE CHANGE PUSHED, THE NEXT DOWNBEAT EMPTY",
                                            "CANON LINES OVER A LAID-BACK SIXTEENTH KIT",
                                            "ONE GUITAR'S EIGHTHS, A PEDAL HAT, THEN A DOUBLE",
                                            "TWO HELD EIGHTHS, FOUR SIXTEENTHS",
                                            "OCTAVE STABS OVER DOUBLE-KICK PAIRS",
                                            "TWO-SHAPE SIXTEENTH SEESAW, BASS ROCKING UNDER",
                                            "SIXTEENTH CALL, DOTTED ANSWER",
                                            "KICK PICKUPS INTO EVERY BEAT, OCTAVE PICKUPS",
                                            "SHAKER SIXTEENTHS, CHORDS UNDER ONE TOP NOTE",
                                            "HALF-NOTE CHORDS, KICK ON ONE AND TWO-AND" };
    const auto verse = sectionTypesFor ("Verse");
    REQUIRE (verse.size() == 235u);
    CHECK (verse[verse.size() - 2].name == "DRONING");
    const auto key = [] (const LineIdea& idea)
    {
        juce::String k;
        for (const auto& n : idea.notes)
            k << n.pitch << "@" << juce::roundToInt (n.beat * 96.0) << "/" << juce::roundToInt (n.length * 96.0) << (n.harmony ? "h" : "") << ";";
        return k;
    };
    for (size_t i = 0; i < names.size(); ++i)
    {
        INFO (names[i]);
        CHECK (verse[137 + i].name == names[i]);
        REQUIRE (sectionTypeCalled (names[i]).has_value());
        ComposerState s;
        applySectionType (s, "Verse", names[i]);
        REQUIRE (s.sectionType == names[i]);
        for (const auto l : composerLayers())
        {
            const auto options = baseSectionApproaches (s, l);
            if (options.isEmpty())
                continue;
            if (l == ComposerLayer::bass)
                CHECK (options[options.size() - 1] == "LOCKED WITH THE KICK");
            const auto choices = composerChoices (l, s, spans, c);
            REQUIRE (choices.size() == (size_t) sectionApproaches (s, l).size());
            std::set<juce::String> seen;
            for (size_t o = 0; o < choices.size(); ++o)
            {
                const auto name = sectionApproaches (s, l)[(int) o];
                INFO (composerLayerName (l) << " " << o << " " << name);
                CHECK (seen.insert (key (choices[o])).second);
                if (name != "OUT" && name != "SILENT")
                    CHECK (! choices[o].notes.empty());
                for (const auto& n : choices[o].notes)
                    CHECK (n.beat < 32.0 - 1.0e-6);
            }
        }
    }

    const auto layersOf = [&] (const juce::String& type, int guitar = 0, int bass = 0, int drums = 0, int keys = 0)
    {
        ComposerState s;
        applySectionType (s, "Verse", type);
        s.lane (ComposerLayer::guitar).approach = guitar;
        s.lane (ComposerLayer::bass).approach = bass;
        s.lane (ComposerLayer::drums).approach = drums;
        s.lane (ComposerLayer::chords).approach = keys;
        return composeLayers (s, spans, c);
    };
    const auto hitsOf = [] (const LineIdea& idea, int note)
    {
        int count = 0;
        for (const auto& n : idea.notes)
            count += n.pitch == note ? 1 : 0;
        return count;
    };
    // Two bars of riff, two of kick: no snare in the third bar of every four.
    {
        const auto layers = layersOf ("TWO BARS OF RIFF, TWO OF KICK UNDER THE VOICE");
        for (const auto& n : layers[(size_t) ComposerLayer::drums].notes)
            if (n.pitch == GmDrum::snare)
                CHECK ((std::fmod (n.beat, 16.0) < 8.0 || std::fmod (n.beat, 16.0) >= 12.0));
        for (const auto& n : layers[(size_t) ComposerLayer::guitar].notes)
            CHECK ((std::fmod (n.beat, 16.0) < 8.0 || std::fmod (n.beat, 16.0) >= 15.0 - 1.0e-6));
    }
    // The shuffle: every drum hit on the triplet grid.
    {
        const auto layers = layersOf ("SHUFFLED HALF-BAR CHORDS WITH A MUTED SCRATCH");
        for (const auto& n : layers[(size_t) ComposerLayer::drums].notes)
        {
            const auto t = n.beat * 3.0;
            CHECK (std::abs (t - std::round (t)) < 1.0e-6);
        }
    }
    // The staged verse: no bass and no drums in the first half.
    {
        const auto layers = layersOf ("ONE GUITAR'S EIGHTHS, A PEDAL HAT, THEN A DOUBLE");
        CHECK (layers[(size_t) ComposerLayer::bass].notes.empty());
        for (const auto& n : layers[(size_t) ComposerLayer::drums].notes)
        {
            CHECK (n.beat >= 16.0 - 1.0e-6);
            CHECK (n.pitch == GmDrum::pedalHat);
        }
        int doubled = 0;
        for (const auto& n : layers[(size_t) ComposerLayer::guitar].notes)
            doubled += n.harmony ? 1 : 0;
        CHECK (doubled == 2 * 8 * 2);
    }
    // No kick or snare under the chords with one top note; the keys' top note the same in every bar.
    {
        const auto layers = layersOf ("SHAKER SIXTEENTHS, CHORDS UNDER ONE TOP NOTE");
        CHECK (hitsOf (layers[(size_t) ComposerLayer::drums], GmDrum::kick) == 0);
        CHECK (hitsOf (layers[(size_t) ComposerLayer::drums], GmDrum::snare) == 0);
        std::set<int> tops;
        for (int bar = 0; bar < 8; ++bar)
        {
            int top = 0;
            for (const auto& n : layers[(size_t) ComposerLayer::chords].notes)
                if (std::abs (n.beat - bar * 4.0) < 1.0e-6)
                    top = std::max (top, n.pitch);
            tops.insert (top);
        }
        CHECK (tops.size() == 1u);
    }
    // (0.251.0) The acoustic-led verses of both parts: their acoustic options on the acoustic lane (0.250.0 put them on the lead's), the acoustic switched on.
    for (const auto* type : { "PICKED SEVENTHS OVER A FALLING LINE", "MUTED EIGHTHS, STRUMS WITH AN OPEN-STRING TAIL", "3+3 GROUPS, BEAT FOUR LEFT OPEN",
                              "CHORD RUNG, THREE EIGHTHS INTO THE NEXT", "SIDESTICK BURSTS OVER FOUR ON THE FLOOR", "NYLON DYAD FLICKS OVER A BALLAD KICK" })
    {
        INFO (type);
        ComposerState s;
        applySectionType (s, "Verse", type);
        CHECK (baseSectionApproaches (s, ComposerLayer::lead).isEmpty());
        CHECK (! baseSectionApproaches (s, ComposerLayer::acoustic).isEmpty());
        CHECK (s.lane (ComposerLayer::acoustic).on);
        const auto layers = composeLayers (s, spans, c);
        CHECK (! layers[(size_t) ComposerLayer::acoustic].notes.empty());
    }
}

TEST_CASE ("0.252.0: round eleven's chorus types, part one, every lane's options a different part", "[sections][types][chorus252]")
{
    const ComposerContext c;
    const auto spans = cleanSpans();   // (A minor: Am F C G, a bar each, 8 bars)
    const std::vector<juce::String> names { "HELD CHORDS OVER THE STOMP, STABS AROUND THE BEATS",
                                            "RING ON ONE, PUSHES ON TWO-A AND THREE-AND",
                                            "FOUR CHORDS IN THE FIRST HALF, PEDAL BAR ANSWERS",
                                            "QUARTER CHORDS, PUSH ON FOUR-AND, CRASH QUARTERS",
                                            "EIGHTH CHORDS MOVING BY THIRDS AND HALF STEPS",
                                            "PHRYGIAN STABS OVER A DOUBLE-KICK PEDAL",
                                            "ROLLING SNARE BAR, BACKBEAT BAR, STRUMMED EIGHTHS",
                                            "CHORDS AND KICKS ON THE ANDS",
                                            "UNISON SIXTEENTH RIFF, KICK ON THE A'S",
                                            "CRASH WASH OVER TRITONE STABS",
                                            "HOOK IN BLOCK CHORDS OVER ROOT EIGHTHS" };
    const auto chorus = sectionTypesFor ("Chorus");
    REQUIRE (chorus.size() == 200u);
    const auto key = [] (const LineIdea& idea)
    {
        juce::String k;
        for (const auto& n : idea.notes)
            k << n.pitch << "@" << juce::roundToInt (n.beat * 96.0) << "/" << juce::roundToInt (n.length * 96.0) << (n.harmony ? "h" : "") << ";";
        return k;
    };
    for (size_t i = 0; i < names.size(); ++i)
    {
        INFO (names[i]);
        CHECK (chorus[113 + i].name == names[i]);
        REQUIRE (sectionTypeCalled (names[i]).has_value());
        ComposerState s;
        applySectionType (s, "Chorus", names[i]);
        REQUIRE (s.sectionType == names[i]);
        for (const auto l : composerLayers())
        {
            const auto options = baseSectionApproaches (s, l);
            if (options.isEmpty())
                continue;
            if (l == ComposerLayer::bass)
                CHECK (options[options.size() - 1] == "LOCKED WITH THE KICK");
            const auto choices = composerChoices (l, s, spans, c);
            REQUIRE (choices.size() == (size_t) sectionApproaches (s, l).size());
            std::set<juce::String> seen;
            for (size_t o = 0; o < choices.size(); ++o)
            {
                const auto name = sectionApproaches (s, l)[(int) o];
                INFO (composerLayerName (l) << " " << o << " " << name);
                CHECK (seen.insert (key (choices[o])).second);
                if (name != "OUT" && name != "SILENT")
                    CHECK (! choices[o].notes.empty());
                for (const auto& n : choices[o].notes)
                    CHECK (n.beat < 32.0 - 1.0e-6);
            }
        }
    }
    const auto layersOf = [&] (const juce::String& type)
    {
        ComposerState s;
        applySectionType (s, "Chorus", type);
        return composeLayers (s, spans, c);
    };
    const auto hitsOf = [] (const LineIdea& idea, int note)
    {
        int count = 0;
        for (const auto& n : idea.notes)
            count += n.pitch == note ? 1 : 0;
        return count;
    };
    // The stomp: the first bar only the hit on 3.
    {
        const auto layers = layersOf ("HELD CHORDS OVER THE STOMP, STABS AROUND THE BEATS");
        for (const auto& n : layers[(size_t) ComposerLayer::drums].notes)
            if (n.beat < 4.0)
                CHECK (std::abs (n.beat - 2.0) < 1.0e-6);
    }
    // Four chords in the first half: the back half of every chord bar silent on the guitar.
    {
        const auto layers = layersOf ("FOUR CHORDS IN THE FIRST HALF, PEDAL BAR ANSWERS");
        for (const auto& n : layers[(size_t) ComposerLayer::guitar].notes)
            if (std::fmod (n.beat, 8.0) < 4.0)
                CHECK (std::fmod (n.beat, 8.0) < 2.0);
    }
    // The double-kick pedal: a kick on every sixteenth.
    {
        const auto layers = layersOf ("PHRYGIAN STABS OVER A DOUBLE-KICK PEDAL");
        CHECK (hitsOf (layers[(size_t) ComposerLayer::drums], GmDrum::kick) == 16 * 8);
    }
    // Chords and kicks on the ands: every kick off the beat.
    {
        const auto layers = layersOf ("CHORDS AND KICKS ON THE ANDS");
        for (const auto& n : layers[(size_t) ComposerLayer::drums].notes)
            if (n.pitch == GmDrum::kick)
                CHECK (std::abs (std::fmod (n.beat, 1.0) - 0.5) < 1.0e-6);
    }
}

TEST_CASE ("0.253.0: round eleven's chorus types, part two, every lane's options a different part", "[sections][types][chorus253]")
{
    const ComposerContext c;
    const auto spans = cleanSpans();   // (A minor: Am F C G, a bar each, 8 bars)
    const std::vector<juce::String> names { "ONE CHORD A BAR, TIED OVER EVERY OTHER",
                                            "OCTAVE LEAP, CLIMB TO THE FLAT SEVEN",
                                            "TRIPLE STABS UNDER A HORN LINE",
                                            "TWO-BAR BROKEN BACKBEAT UNDER HELD PUSHES",
                                            "SUS CHORD PICKED OVER THE BALLAD KICK",
                                            "HALF TIME, KICK BURSTS WITH THE CHUGS",
                                            "RIFF PAIR, A TOM RUN CLOSING EVERY SECOND BAR",
                                            "LOW-HIGH OCTAVE CHUGS IN THREES",
                                            "TWICE-STRUCK OCTAVE ARPEGGIO BALLAD",
                                            "PUSHED CHORD BAR THRICE, OCTAVE RUN BAR",
                                            "FOUR ON THE FLOOR, HORN ANSWER EVERY OTHER BAR",
                                            "ROOT BURST, THEN TWO CHORDS SWAPPING",
                                            "GALLOP OVER A 3+3+2 KICK",
                                            "HALF TIME, THE ONE LEFT OUT EVERY OTHER BAR",
                                            "KICK ON ONE, TWO-AND AND THREE-AND, ARPEGGIO ABOVE",
                                            "ROLLING PIANO OCTAVES UNDER CHOPPED STABS" };
    const auto chorus = sectionTypesFor ("Chorus");
    REQUIRE (chorus.size() == 200u);
    const auto key = [] (const LineIdea& idea)
    {
        juce::String k;
        for (const auto& n : idea.notes)
            k << n.pitch << "@" << juce::roundToInt (n.beat * 96.0) << "/" << juce::roundToInt (n.length * 96.0) << (n.harmony ? "h" : "") << ";";
        return k;
    };
    for (size_t i = 0; i < names.size(); ++i)
    {
        INFO (names[i]);
        CHECK (chorus[124 + i].name == names[i]);
        REQUIRE (sectionTypeCalled (names[i]).has_value());
        ComposerState s;
        applySectionType (s, "Chorus", names[i]);
        REQUIRE (s.sectionType == names[i]);
        for (const auto l : composerLayers())
        {
            const auto options = baseSectionApproaches (s, l);
            if (options.isEmpty())
                continue;
            if (l == ComposerLayer::bass)
                CHECK (options[options.size() - 1] == "LOCKED WITH THE KICK");
            const auto choices = composerChoices (l, s, spans, c);
            REQUIRE (choices.size() == (size_t) sectionApproaches (s, l).size());
            std::set<juce::String> seen;
            for (size_t o = 0; o < choices.size(); ++o)
            {
                const auto name = sectionApproaches (s, l)[(int) o];
                INFO (composerLayerName (l) << " " << o << " " << name);
                CHECK (seen.insert (key (choices[o])).second);
                if (name != "OUT" && name != "SILENT")
                    CHECK (! choices[o].notes.empty());
                for (const auto& n : choices[o].notes)
                    CHECK (n.beat < 32.0 - 1.0e-6);
            }
        }
    }
    const auto layersOf = [&] (const juce::String& type)
    {
        ComposerState s;
        applySectionType (s, "Chorus", type);
        return composeLayers (s, spans, c);
    };
    // The one left out: no kick on 1 of the odd-numbered bars (1, 3, 5, 7).
    {
        const auto layers = layersOf ("HALF TIME, THE ONE LEFT OUT EVERY OTHER BAR");
        for (const auto& n : layers[(size_t) ComposerLayer::drums].notes)
            if (n.pitch == GmDrum::kick)
                CHECK (! (std::fmod (n.beat, 8.0) < 1.0e-6));
        for (const auto& n : layers[(size_t) ComposerLayer::guitar].notes)
            CHECK (! (std::fmod (n.beat, 8.0) < 1.0e-6));
    }
    // The 3+3+2 kick: five kicks a bar, on 0, 0.75, 1.5, 2, 2.75 and 3.5 beats.
    {
        const auto layers = layersOf ("GALLOP OVER A 3+3+2 KICK");
        std::set<int> at;
        for (const auto& n : layers[(size_t) ComposerLayer::drums].notes)
            if (n.pitch == GmDrum::kick && n.beat < 4.0)
                at.insert (juce::roundToInt (n.beat * 4.0));
        CHECK (at == std::set<int> { 0, 3, 6, 8, 11, 14 });
    }
    // The run bar: every fourth bar the guitar plays single notes, no power chords.
    {
        const auto layers = layersOf ("PUSHED CHORD BAR THRICE, OCTAVE RUN BAR");
        std::map<int, int> perStart;
        for (const auto& n : layers[(size_t) ComposerLayer::guitar].notes)
            if (n.beat >= 12.0 && n.beat < 16.0)
                ++perStart[juce::roundToInt (n.beat * 4.0)];
        CHECK (! perStart.empty());
        for (const auto& [start, count] : perStart)
            CHECK (count == 1);
    }
}

TEST_CASE ("0.254.0: round eleven's pre-chorus and post-chorus / interlude types, every lane's options a different part", "[sections][types][other254]")
{
    const ComposerContext c;
    const auto spans = cleanSpans();   // (A minor: Am F C G, a bar each, 8 bars)
    const std::vector<juce::String> pres { "BASS AND GUITAR TRADE BEATS IN SIXTEENTHS",
                                            "UNISON HITS ON ONE, ONE-AND, TWO, THREE, THREE-AND, FOUR-AND",
                                            "HELD HIGH NOTE OVER THE BASS CLIMB",
                                            "MUTED CHORD EIGHTHS, THE CHANGE ON FOUR",
                                            "ADD-NINE CHORDS HELD, SOFT CRASH QUARTERS",
                                            "SNARE ON EVERY BEAT, KICK ON THE ANDS, HELD CHORDS",
                                            "SNARE QUARTERS ALONE UNDER A RISING HALF-STEP PAD",
                                            "THE BURSTS STAY, KICK ON ONE, THREE, THREE-AND",
                                            "POWER-CHORD SIXTEENTHS UP TO THE FLAT FIVE AND BACK",
                                            "FLAT-TWO HITS, A TOM RUN UNDER THE SIXTEENTHS",
                                            "HALF-BAR CHANGES, THEN TWO BARS HELD OVER THE GALLOP",
                                            "TWO BARS OF OCTAVE TREMOLO ON THE FLAT SIX",
                                            "HITS ON ONE, TWO, TWO-AND, FOUR, FOUR-AND, CRASH QUARTERS" };
    const std::vector<juce::String> posts { "LOW AND HIGH IN 3+3+2, UP A HALF STEP",
                                            "PICKED MELODY FALLING BY HALF STEPS",
                                            "KEYS CHORD EIGHTHS OVER A FALLING BASS, BAND OUT",
                                            "HALF-NOTE DYADS, AN ORGAN ANSWER",
                                            "CHORD ON ONE, PUSHES ON THE A OF ONE AND THREE",
                                            "UNISON STAB FIGURE ON ONE, SHAKER AFTER",
                                            "UNISON LINE, KICK AND CRASH ON EVERY NOTE",
                                            "SNARE OUT, TWIN TRILL OVER SIXTEENTH HATS",
                                            "THREE CHORD PAIRS, THEN A LEAD BAR" };
    const auto pre = sectionTypesFor ("Pre-Chorus");
    const auto post = sectionTypesFor ("Post-Chorus");
    const auto interlude = sectionTypesFor ("Interlude");
    for (size_t i = 0; i < pres.size(); ++i)
        CHECK (pre[44 + i].name == pres[i]);
    for (size_t i = 0; i < posts.size(); ++i)
    {
        CHECK (post[32 + i].name == posts[i]);
        CHECK (interlude[32 + i].name == posts[i]);
    }
    const auto key = [] (const LineIdea& idea)
    {
        juce::String k;
        for (const auto& n : idea.notes)
            k << n.pitch << "@" << juce::roundToInt (n.beat * 96.0) << "/" << juce::roundToInt (n.length * 96.0) << (n.harmony ? "h" : "") << ";";
        return k;
    };
    std::vector<std::pair<juce::String, juce::String>> all;
    for (const auto& n : pres) all.push_back ({ "Pre-Chorus", n });
    for (const auto& n : posts) all.push_back ({ "Interlude", n });
    for (const auto& [section, type] : all)
    {
        INFO (type);
        REQUIRE (sectionTypeCalled (type).has_value());
        ComposerState s;
        applySectionType (s, section, type);
        REQUIRE (s.sectionType == type);
        for (const auto l : composerLayers())
        {
            const auto options = baseSectionApproaches (s, l);
            if (options.isEmpty())
                continue;
            if (l == ComposerLayer::bass)
                CHECK (options[options.size() - 1] == "LOCKED WITH THE KICK");
            const auto choices = composerChoices (l, s, spans, c);
            REQUIRE (choices.size() == (size_t) sectionApproaches (s, l).size());
            std::set<juce::String> seen;
            for (size_t o = 0; o < choices.size(); ++o)
            {
                const auto name = sectionApproaches (s, l)[(int) o];
                INFO (composerLayerName (l) << " " << o << " " << name);
                CHECK (seen.insert (key (choices[o])).second);
                if (name != "OUT" && name != "SILENT")
                    CHECK (! choices[o].notes.empty());
                for (const auto& n : choices[o].notes)
                    CHECK (n.beat < 32.0 - 1.0e-6);
            }
        }
    }
    const auto layersOf = [&] (const juce::String& section, const juce::String& type)
    {
        ComposerState s;
        applySectionType (s, section, type);
        return composeLayers (s, spans, c);
    };
    // Snare quarters alone: a stretch with no kick at all.
    {
        const auto layers = layersOf ("Pre-Chorus", "SNARE QUARTERS ALONE UNDER A RISING HALF-STEP PAD");
        for (const auto& n : layers[(size_t) ComposerLayer::drums].notes)
            if (n.beat >= 8.0 && n.beat < 24.0)
                CHECK (n.pitch == GmDrum::snare);
    }
    // The band out: only the keys and a last-beat snare pickup.
    {
        const auto layers = layersOf ("Interlude", "KEYS CHORD EIGHTHS OVER A FALLING BASS, BAND OUT");
        CHECK (layers[(size_t) ComposerLayer::guitar].notes.empty());
        CHECK (layers[(size_t) ComposerLayer::bass].notes.empty());
        CHECK (! layers[(size_t) ComposerLayer::chords].notes.empty());
        for (const auto& n : layers[(size_t) ComposerLayer::drums].notes)
            CHECK (n.beat >= 31.0 - 1.0e-6);
    }
    // The acoustic-led interlude: the acoustic lane on.
    {
        ComposerState s;
        applySectionType (s, "Interlude", "PICKED MELODY FALLING BY HALF STEPS");
        CHECK (s.lane (ComposerLayer::acoustic).on);
        CHECK (! composeLayers (s, spans, c)[(size_t) ComposerLayer::acoustic].notes.empty());
    }
}


TEST_CASE ("0.255.0: round eleven's bridges, every lane's options a different part", "[sections][types][bridge255]")
{
    const ComposerContext c;
    const auto spans = cleanSpans();   // (A minor: Am F C G, a bar each, 8 bars)
    const std::vector<juce::String> bridges {
                                               "HELD CLUSTERS, RIDE ROLLS ONLY",
                                               "RUNG SEVENTHS, SNARE ON ONE ONLY",
                                               "DOTTED SINGLE NOTES OVER THE ARPEGGIO",
                                               "HIGH AND LOW TRIADS IN SIXTEENTHS",
                                               "QUARTER CHORDS ROCKING BY HALF STEPS",
                                               "ROOT, FIFTH, FOURTH EIGHTH CELL, HALF TIME",
                                               "3+3+2 CHUG UNDER A FALLING OCTAVE LINE",
                                               "OPEN ADD-NINE ARPEGGIO, DOTTED CRASHES",
                                               "NO DOWNBEAT, SNARE RUN INTO FOUR",
                                               "BASS WALK, THEN TOMS, THE KIT, A TREMOLO WALL",
                                               "CLEAN RIFF, KICK EVERY THREE BEATS",
                                               "PIANO ROCKING, A UNISON CLIMB IN EACH BAR'S SECOND HALF",
                                               "BASS RIFF OVER KICK QUARTERS, THEN TOMS, THEN THE ROLL",
                                               "RIDE GALLOP ALONE OVER QUARTER CHORDS",
                                               "THREE PUSHED HITS, A BAR OF RIDE",
                                               "CLEAN EIGHTH ARPEGGIO, SNARE ON TWO, THREE-AND, FOUR, FOUR-AND",
                                               "SHARP-FOUR ARPEGGIO, A HELD CHORD BAR",
                                               "HELD POWER CHORD, OCTAVE PICKUP INTO EACH BAR",
                                               "KIT IN EIGHTHS, THEN CRASH HITS AND TOM BARS",
                                               "SNARE ON TWO ONLY, TOM PAIR ON THREE-AND AND FOUR",
                                               "EVERYTHING ON THREE-AND AND FOUR-AND",
                                               "A NOTE CLIMBING A STEP A BEAT OVER A HELD OCTAVE" };
    const auto bridge = sectionTypesFor ("Bridge");
    for (size_t i = 0; i < bridges.size(); ++i)
        CHECK (bridge[bridge.size() - 3 - 12 - 25 - 3 - bridges.size() + i].name == bridges[i]);
    CHECK (bridge[bridge.size() - 3].name == "CREEP");
    const auto key = [] (const LineIdea& idea)
    {
        juce::String k;
        for (const auto& n : idea.notes)
            k << n.pitch << "@" << juce::roundToInt (n.beat * 96.0) << "/" << juce::roundToInt (n.length * 96.0) << (n.harmony ? "h" : "") << ";";
        return k;
    };
    for (const auto& type : bridges)
    {
        INFO (type);
        REQUIRE (sectionTypeCalled (type).has_value());
        ComposerState s;
        applySectionType (s, "Bridge", type);
        REQUIRE (s.sectionType == type);
        for (const auto l : composerLayers())
        {
            const auto options = baseSectionApproaches (s, l);
            if (options.isEmpty())
                continue;
            if (l == ComposerLayer::bass)
                CHECK (options[options.size() - 1] == "LOCKED WITH THE KICK");
            const auto choices = composerChoices (l, s, spans, c);
            REQUIRE (choices.size() == (size_t) sectionApproaches (s, l).size());
            std::set<juce::String> seen;
            for (size_t o = 0; o < choices.size(); ++o)
            {
                const auto name = sectionApproaches (s, l)[(int) o];
                INFO (composerLayerName (l) << " " << o << " " << name);
                CHECK (seen.insert (key (choices[o])).second);
                if (name != "OUT" && name != "SILENT")
                    CHECK (! choices[o].notes.empty());
                for (const auto& n : choices[o].notes)
                    CHECK (n.beat < 32.0 - 1.0e-6);
            }
        }
    }
    const auto layersOf = [&] (const juce::String& type)
    {
        ComposerState s;
        applySectionType (s, "Bridge", type);
        return composeLayers (s, spans, c);
    };
    // Ride rolls only: no kick or snare.
    {
        const auto layers = layersOf ("HELD CLUSTERS, RIDE ROLLS ONLY");
        for (const auto& n : layers[(size_t) ComposerLayer::drums].notes)
            CHECK (n.pitch == GmDrum::ride);
    }
    // Everything on 3-and and 4-and: the kick nowhere else.
    {
        const auto layers = layersOf ("EVERYTHING ON THREE-AND AND FOUR-AND");
        for (const auto& n : layers[(size_t) ComposerLayer::drums].notes)
            if (n.pitch == GmDrum::kick)
            {
                const auto inBar = std::fmod (n.beat, 4.0);
                CHECK ((std::abs (inBar - 2.5) < 1.0e-6 || std::abs (inBar - 3.5) < 1.0e-6));
            }
    }
    // The acoustic arpeggio: the acoustic lane on and playing.
    {
        ComposerState s;
        applySectionType (s, "Bridge", "DOTTED SINGLE NOTES OVER THE ARPEGGIO");
        CHECK (s.lane (ComposerLayer::acoustic).on);
        CHECK (! composeLayers (s, spans, c)[(size_t) ComposerLayer::acoustic].notes.empty());
    }
}


TEST_CASE ("0.256.0: round eleven's breakdowns, every lane's options a different part", "[sections][types][breakdown256]")
{
    const ComposerContext c;
    const auto spans = cleanSpans();   // (A minor: Am F C G, a bar each, 8 bars)
    const std::vector<juce::String> breakdowns {
        "SNARE PAIRS ON THE HALF-STEP CELL",
        "UNISON STAB BAR, BLAST BAR, IN TURN",
        "ONE CHORD RUNG FOUR BARS, SYNCOPATED HALF TIME",
        "KICK ONE BAR, SNARE THE NEXT, CRASH QUARTERS",
        "DOTTED SNARE OVER SIXTEENTH KICKS",
        "FOUR CHUGS, THEN SIX BEATS RUNG",
        "TOMS AND KICK ON THE HITS, NO CYMBALS",
        "BAND HITS ON SNARE AND CRASH, NO KICK",
        "DRUMS OUT, DOTTED SYNTH BASS AND A HIGH THIRD",
        "SYNCOPATED CHUG, GHOST SNARES",
        "FOUR-SIXTEENTH BURST ON ONE, THEN SILENCE",
        "HOOK OVER HELD ROOTS, KICK ON ONE AND FOUR-AND" };
    const auto breakdown = sectionTypesFor ("Breakdown");
    for (size_t i = 0; i < breakdowns.size(); ++i)
        CHECK (breakdown[breakdown.size() - 2 - 4 - 12 - 2 - breakdowns.size() + i].name == breakdowns[i]);
    CHECK (breakdown[breakdown.size() - 2].name == "HEAVY CHUG");
    const auto key = [] (const LineIdea& idea)
    {
        juce::String k;
        for (const auto& n : idea.notes)
            k << n.pitch << "@" << juce::roundToInt (n.beat * 96.0) << "/" << juce::roundToInt (n.length * 96.0) << (n.harmony ? "h" : "") << ";";
        return k;
    };
    for (const auto& type : breakdowns)
    {
        INFO (type);
        REQUIRE (sectionTypeCalled (type).has_value());
        ComposerState s;
        applySectionType (s, "Breakdown", type);
        REQUIRE (s.sectionType == type);
        for (const auto l : composerLayers())
        {
            const auto options = baseSectionApproaches (s, l);
            if (options.isEmpty())
                continue;
            if (l == ComposerLayer::bass)
                CHECK (options[options.size() - 1] == "LOCKED WITH THE KICK");
            const auto choices = composerChoices (l, s, spans, c);
            REQUIRE (choices.size() == (size_t) sectionApproaches (s, l).size());
            std::set<juce::String> seen;
            for (size_t o = 0; o < choices.size(); ++o)
            {
                const auto name = sectionApproaches (s, l)[(int) o];
                INFO (composerLayerName (l) << " " << o << " " << name);
                CHECK (seen.insert (key (choices[o])).second);
                if (name != "OUT" && name != "SILENT")
                    CHECK (! choices[o].notes.empty());
                for (const auto& n : choices[o].notes)
                    CHECK (n.beat < 32.0 - 1.0e-6);
            }
        }
    }
    const auto layersOf = [&] (const juce::String& type)
    {
        ComposerState s;
        applySectionType (s, "Breakdown", type);
        return composeLayers (s, spans, c);
    };
    // No kick: the drums only snare and crash (and toms).
    {
        const auto layers = layersOf ("BAND HITS ON SNARE AND CRASH, NO KICK");
        CHECK (! layers[(size_t) ComposerLayer::drums].notes.empty());
        for (const auto& n : layers[(size_t) ComposerLayer::drums].notes)
            CHECK (n.pitch != GmDrum::kick);
    }
    // No cymbals or snare: only kick and toms.
    {
        const auto layers = layersOf ("TOMS AND KICK ON THE HITS, NO CYMBALS");
        for (const auto& n : layers[(size_t) ComposerLayer::drums].notes)
            CHECK ((n.pitch == GmDrum::kick || n.pitch == GmDrum::tomFloor || n.pitch == GmDrum::tomMid));
    }
    // The drums out for the first half.
    {
        const auto layers = layersOf ("DRUMS OUT, DOTTED SYNTH BASS AND A HIGH THIRD");
        for (const auto& n : layers[(size_t) ComposerLayer::drums].notes)
            CHECK (n.beat >= 16.0 - 1.0e-6);
    }
}


TEST_CASE ("0.257.0: round eleven's intros and outros, every lane's options a different part", "[sections][types][bookend257]")
{
    const ComposerContext c;
    const auto spans = cleanSpans();   // (A minor: Am F C G, a bar each, 8 bars)
    const std::vector<juce::String> intros {
        "THE RIFF, A KICK ON ONE, THEN EVERYONE",
        "ONE BAND HIT, THEN THE ARPEGGIO ALONE",
        "SLOW CHROMATIC DESCENT, HIGH DYAD PEDAL OVER",
        "PICKED SIXTEENTH FIGURE UNDER A HIGH DYAD STAB",
        "KEYS CHORD EIGHTHS ALONE, THEN THE PICKUP",
        "SNARE ON EVERY CHUG, THEN THE KICK",
        "THE RIFF ALONE, QUARTER HITS, A TOM FILL",
        "TWO-SIXTEENTH STAB OVER HAND PERCUSSION",
        "HELD CHORD OVER HAT SIXTEENTHS, THEN THE RIFF ALONE",
        "HIGH NOTE IN THREES AND A FOUR",
        "INNER LINE OVER A HELD ROOT, FOUR ON THE FLOOR",
        "PAD BAR, PIANO OCTAVE ANSWER BAR",
        "BRASS HOOK OVER HELD STRINGS, NO DRUMS" };
    const std::vector<juce::String> outros {
        "WHOLE-BAR CHORDS OVER A BASS ON ONE, THREE AND FOUR",
        "EIGHTHS ON ONE AND FIVE IN TURN",
        "THE RIFF, THREE HITS AND OUT",
        "GUITAR ALONE, THEN THREE HITS RUNG TWICE",
        "OCTAVE TREMOLO CREEPING UP",
        "SNARE QUARTERS, KICK ON THREE-AND AND FOUR-AND" };
    const auto intro = sectionTypesFor ("Intro");
    const auto outro = sectionTypesFor ("Outro");
    for (size_t i = 0; i < intros.size(); ++i)
        CHECK (intro[intro.size() - 2 - 5 - 18 - 7 - intros.size() + i].name == intros[i]);
    for (size_t i = 0; i < outros.size(); ++i)
        CHECK (outro[outro.size() - 2 - 3 - 8 - 2 - outros.size() + i].name == outros[i]);
    CHECK (intro[intro.size() - 2].name == "DRONING");
    CHECK (outro[outro.size() - 2].name == "DRONING");
    const auto key = [] (const LineIdea& idea)
    {
        juce::String k;
        for (const auto& n : idea.notes)
            k << n.pitch << "@" << juce::roundToInt (n.beat * 96.0) << "/" << juce::roundToInt (n.length * 96.0) << (n.harmony ? "h" : "") << ";";
        return k;
    };
    std::vector<std::pair<juce::String, juce::String>> all;
    for (const auto& n : intros) all.push_back ({ "Intro", n });
    for (const auto& n : outros) all.push_back ({ "Outro", n });
    for (const auto& [section, type] : all)
    {
        INFO (type);
        REQUIRE (sectionTypeCalled (type).has_value());
        ComposerState s;
        applySectionType (s, section, type);
        REQUIRE (s.sectionType == type);
        for (const auto l : composerLayers())
        {
            const auto options = baseSectionApproaches (s, l);
            if (options.isEmpty())
                continue;
            if (l == ComposerLayer::bass)
                CHECK (options[options.size() - 1] == "LOCKED WITH THE KICK");
            const auto choices = composerChoices (l, s, spans, c);
            REQUIRE (choices.size() == (size_t) sectionApproaches (s, l).size());
            std::set<juce::String> seen;
            for (size_t o = 0; o < choices.size(); ++o)
            {
                const auto name = sectionApproaches (s, l)[(int) o];
                INFO (composerLayerName (l) << " " << o << " " << name);
                CHECK (seen.insert (key (choices[o])).second);
                if (name != "OUT" && name != "SILENT")
                    CHECK (! choices[o].notes.empty());
                for (const auto& n : choices[o].notes)
                    CHECK (n.beat < 32.0 - 1.0e-6);
            }
        }
    }
    // The three hits and out: nothing after beat 3 of the last bar.
    {
        ComposerState s;
        applySectionType (s, "Outro", "THE RIFF, THREE HITS AND OUT");
        const auto layers = composeLayers (s, spans, c);
        for (const auto l : { ComposerLayer::guitar, ComposerLayer::drums })
            for (const auto& n : layers[(size_t) l].notes)
                CHECK (n.beat < 31.0 + 1.0e-6);
    }
    // The keys alone: no guitar, the drums only in the last bar.
    {
        ComposerState s;
        applySectionType (s, "Intro", "KEYS CHORD EIGHTHS ALONE, THEN THE PICKUP");
        const auto layers = composeLayers (s, spans, c);
        CHECK (layers[(size_t) ComposerLayer::guitar].notes.empty());
        CHECK (! layers[(size_t) ComposerLayer::chords].notes.empty());
        for (const auto& n : layers[(size_t) ComposerLayer::drums].notes)
            CHECK (n.beat >= 28.0 - 1.0e-6);
    }
}


TEST_CASE ("0.258.0: round eleven's transitions", "[sections][transitions][trans258]")
{
    const char* names[] = {
                            "BAND OUT FROM THREE-AND, THE BASS RINGS ACROSS",
                            "FLOOR TOMS, THEN A CRASH SIXTEENTH RUSH",
                            "KICK AND CRASH SIXTEENTHS, NO SNARE",
                            "KICK AND CRASH EIGHTHS, NO SNARE",
                            "SNARE AND CRASH ON ONE-AND AND TWO-AND",
                            "DOTTED KICKS INTO TWO SNARE SIXTEENTHS",
                            "DRUMS OUT, THEN SNARE SIXTEENTHS FROM TWO-A",
                            "KICK AND TOM PAIRS, THEN THREE DOTTED HITS",
                            "QUARTER HITS, THEN A TOM PICKUP",
                            "CHORD RUNG, THE CYMBALS KEEP TIME",
                            "FLAT-TWO SIXTEENTHS IN UNISON",
                            "SNARE AND TOM EIGHTHS SWELLING, TWO BARS",
                            "KICK AND SNARE IN UNISON SIXTEENTHS",
                            "KICK QUARTERS ALONE, A BAND HIT ON FOUR",
                            "TWO HELD CHORDS A HALF STEP APART, DRUMS OUT",
                            "A SIXTEENTH ARPEGGIO BAR, THEN THE CHORD RUNG",
                            "ONE HIT, THEN A LONE SNARE ON FOUR",
                            "SNARE AND TOM SIXTEENTHS, TWO KICKS UNDER",
                            "SNARE IN THREES, THEN A SIXTEENTH ROLL",
                            "SNARE, THEN TOMS, THEN KICK SIXTEENTHS",
                            "THREE BAND HITS ON TWO, THREE AND FOUR",
                            "A BASS-ALONE BAR AFTER A TOM PICKUP",
                            "SNARE AND OPEN HAT QUARTERS, A HIT AND STOP",
                            "SNARE GALLOP ALONE, BAND OUT",
                            "KIT IN EIGHTHS, A TOM ROLL TO THE CHANGE",
                            "KICK AND TOMS IN THREES, A SNARE TAG",
                            "THE BASS SLIDES DOWN ALONE, A SNARE BREAK BAR",
                            "THREE DOTTED HITS, THEN SILENCE",
                            "KICK PAIRS UNDER A SIXTEENTH CHORD BURST",
                            "FOUR CRASH QUARTERS, THEN A HELD CHORD",
                            "SYNCOPATED HIT BAR, A LONE SNARE AND TOM ON FOUR",
                            "BAND EIGHTHS FROM ONE-AND, TOMS WITH THEM",
                            "TWO-BAR ROLL IN THREES",
                            "THREE DOTTED-QUARTER TOM HITS",
                            "TOM SIXTEENTHS, KICK PAIRS IN THE GAPS",
                            "CHORD PAIRS WITH THE SNARE, A SIXTEENTH RUN IN",
                            "A BAR AND A HALF OF SNARE SIXTEENTHS",
                            "ONE HELD HIT, THEN A HALF-BAR SNARE FILL" };
    const auto& list = sectionTransitions();
    REQUIRE (list.size() == 131 + std::size (names) + 12 + 24 + 14);
    for (size_t i = 0; i < std::size (names); ++i)
        CHECK (list[131 + i].name == names[i]);
    const auto with = [] (const juce::String& name)
    {
        ComposerState s;
        s.transition = name;
        s.lane (ComposerLayer::acoustic).on = true;
        return composeLayers (s, cleanSpans(), ComposerContext {});
    };
    const std::array<ComposerLayer, 5> lanes { ComposerLayer::chords, ComposerLayer::bass, ComposerLayer::guitar, ComposerLayer::drums, ComposerLayer::acoustic };
    const auto none = with ({});
    std::set<juce::String> seen;
    for (const auto* name : names)
    {
        INFO (name);
        REQUIRE (sectionTransitionNamed (name).has_value());
        CHECK (transitionGroupOrder().contains (transitionGroupOf (name)));
        const auto all = with (name);
        auto changed = false;
        juce::String k;
        for (const auto l : lanes)
        {
            changed = changed || ! sameNotes (all[(size_t) l], none[(size_t) l]);
            for (const auto& n : all[(size_t) l].notes)
            {
                k << (int) l << ":" << n.pitch << "@" << juce::roundToInt (n.beat * 96.0) << ";";
                CHECK (n.beat + n.length <= 32.0 + 1.0e-6);
                CHECK (n.length > 0.0);
                CHECK (n.pitch > 0);
                if (n.beat < 24.0 - 1.0e-6)
                    CHECK (std::find_if (none[(size_t) l].notes.begin(), none[(size_t) l].notes.end(),
                                         [&n] (const LineNote& o) { return o.beat == n.beat && o.pitch == n.pitch; })
                           != none[(size_t) l].notes.end());
            }
        }
        CHECK (changed);
        CHECK (seen.insert (k).second);
        CHECK (sameNotes (all[(size_t) ComposerLayer::melody], none[(size_t) ComposerLayer::melody]));
    }
    // Two held chords a half step apart: the guitar's last two bars on E then F (A minor's five and flat six), no drums there.
    {
        const auto all = with ("TWO HELD CHORDS A HALF STEP APART, DRUMS OUT");
        for (const auto& n : all[(size_t) ComposerLayer::drums].notes)
            CHECK (n.beat < 24.0 - 1.0e-6);
        std::set<int> classes;
        for (const auto& n : all[(size_t) ComposerLayer::guitar].notes)
            if (n.beat >= 24.0 - 1.0e-6)
                classes.insert (n.pitch % 12);
        CHECK (classes.count (4) == 1);
        CHECK (classes.count (5) == 1);
    }
    // One hit and a lone snare on four: the last bar's drums only on 1 and 4.
    {
        const auto all = with ("ONE HIT, THEN A LONE SNARE ON FOUR");
        for (const auto& n : all[(size_t) ComposerLayer::drums].notes)
            if (n.beat >= 28.0 - 1.0e-6)
                CHECK ((std::abs (n.beat - 28.0) < 1.0e-6 || std::abs (n.beat - 31.0) < 1.0e-6));
    }
}


TEST_CASE ("0.259.0: round eleven's shared options, under every type", "[sections][types][shared259]")
{
    const ComposerContext c;
    const auto spans = cleanSpans();   // (A minor: Am F C G, a bar each, 8 bars)
    const std::vector<std::pair<ComposerLayer, std::vector<juce::String>>> names {
        { ComposerLayer::guitar, { "HIGH DYADS AROUND THE BEATS", "LOW OCTAVES ON THE EIGHTHS, A TWO-NOTE CLIMB", "ROOT, FIFTH, HELD OCTAVE, IN FOURS", "OCTAVE FLIPS IN FOURS", "QUIET MUTED CHUG RUNS ON THE ROOT", "PUSHED EIGHTH CHORDS, A REST ON THREE", "SIXTEENTH CHUG WITH ACCENTED PAIRS", "STABS ON ONE, TWO, TWO-AND, THREE, FOUR, FOUR-AND", "OCTAVE PICKUPS INTO EVERY BEAT", "CHORD PUSHED ON TWO-AND, RUNG TO THE BAR LINE", "MUTED FULL-CHORD STABS ON TWO, TWO-AND AND FOUR" } },
        { ComposerLayer::drums, { "HATS ON THE EIGHTHS, RIDE ON TWO-AND AND FOUR-AND", "LAID-BACK LOOP, OPEN HAT ON THREE-AND AND FOUR-AND", "SNARE A SIXTEENTH BEFORE TWO AND FOUR", "TWO TOMS TOGETHER ON TWO AND FOUR", "ONE KICK EVERY TWO BARS, BACKBEAT, QUARTER HATS", "OPEN HAT AND CRASH EIGHTHS, CHINA ON TWO AND FOUR", "SYNCOPATED KICK, SNARE PAIRS AROUND THE BACKBEAT", "HAT KNOCKS ON ONE-A, TWO AND FOUR", "CONGA AND WOODBLOCK ON TWO AND FOUR", "FLOOR TOM WITH THE SNARE ON FOUR", "KICK BURST BAR, THEN KICKS ON THE ANDS", "KICK ON ONE AND THE A'S, RIDE", "CRASH WASH IN BROKEN SIXTEENTHS", "TOMS ON TWO, TWO-AND AND FOUR, NO SNARE", "SIDESTICK BURSTS OF FIVE ON ONE AND THREE", "BALLAD KICK, A PICKUP INTO THREE, SIXTEENTH HATS", "NO KICK, OPEN HATS SKIPPING TWO AND FOUR", "KICK PICKUPS INTO EVERY BEAT, SNARE ECHO", "DOUBLE-KICK PAIRS ON ONE AND THREE", "BACKBEAT, A TOM RUN EVERY SECOND BAR", "KICK ON ONE ONLY, BACKBEAT, SIXTEENTH HATS", "OPEN HAT ON THE A-AND-ONE PAIRS", "LAID-BACK KIT, SNARE ON TWO, ITS AND, AND FOUR", "DOUBLE KICK ON ONE, A TOM ON THREE-A", "CRASH ON NEARLY EVERY EIGHTH" } },
        { ComposerLayer::bass, { "ROOT HELD, THREE-NOTE WALK DOWN ON FOUR", "ROOT AND TENTH SIXTEENTHS", "ROOT PAIR ON ONE, THREE NOTES INTO THE NEXT", "ON ONE AND TWO-AND, HELD", "TWO-BAR GROOVE, CHROMATIC LANDING ON THE ROOT", "TWO-CHORD WALKING PAIRS", "CHROMATIC SLIDE DOWN TO THE FIFTH AT THE END", "LOW ROOT AND HIGH OCTAVE IN THREES", "GALLOP ON ONE AND THREE, EIGHTHS BETWEEN", "ROOT HELD A BEAT, THEN EIGHTHS", "SIXTEENTH PEDAL, A RUN TO THE BAR LINE" } },
        { ComposerLayer::chords, { "TWO-NOTE ROCK ON EACH BEAT AND ITS A", "ONE-NOTE STAB LINE, A NEW NOTE EACH BAR", "BROKEN CHORD FROM BEAT TWO", "QUARTER OCTAVES AND FIFTHS, A MELODY FROM TWO-A", "POUNDED QUARTER CHORDS OVER A BROKEN LEFT HAND", "PIZZICATO OCTAVE BOUNCE", "HIGH FLOURISH EVERY OTHER BAR", "LEADING-TONE GRACE ON TWO-A AND FOUR-A", "ONE HIGH SYNTH HIT ON EVERY FOUR", "BRASS LINE AROUND THE FIFTH", "OCTAVE ARPEGGIO, EVERY NOTE STRUCK TWICE", "TWO SIXTEENTH STABS ON ONE", "PIANO OCTAVES BROKEN ON THE SIXTEENTHS" } } };
    // Under a round-two type with no tie to these (the verse's MACHINE LOOP), each is offered and plays.
    ComposerState s;
    applySectionType (s, "Verse", "MACHINE LOOP, BASS RIFF, GUITARS OUT");
    for (const auto& [l, list] : names)
    {
        const auto options = sectionApproaches (s, l);
        const auto choices = composerChoices (l, s, spans, c);
        REQUIRE (choices.size() == (size_t) options.size());
        std::set<juce::String> seen;
        for (const auto& name : list)
        {
            INFO (composerLayerName (l) << ": " << name);
            const auto at = options.indexOf (name);
            REQUIRE (at >= 0);
            const auto& idea = choices[(size_t) at];
            CHECK (! idea.notes.empty());
            juce::String k;
            for (const auto& n : idea.notes)
            {
                k << n.pitch << "@" << juce::roundToInt (n.beat * 96.0) << ";";
                CHECK (n.beat < 32.0 - 1.0e-6);
                CHECK (n.pitch > 0);
            }
            CHECK (seen.insert (k).second);
        }
    }
    // The bass options stay in front of LOCKED WITH THE KICK.
    CHECK (sectionApproaches (s, ComposerLayer::bass)[sectionApproaches (s, ComposerLayer::bass).size() - 1] == "LOCKED WITH THE KICK");
}

TEST_CASE ("0.264.0: round twelve's verse types, every lane's options a different part", "[sections][types][verse264]")
{
    const ComposerContext c;
    const auto spans = cleanSpans();   // (A minor: Am F C G, a bar each, 8 bars)
    const std::vector<juce::String> names { "TREMOLO ROOT, THEN THE TRITONE, HALF A BAR EACH",
                                            "CHORDS CLIMB ON THE BEATS, A FOUR-NOTE CELL OVER",
                                            "TRAIN BEAT UNDER A PICKED ACOUSTIC WITH RUNS",
                                            "STAB, PUSH, SIXTEENTH CHUGS, A FLURRY BAR",
                                            "FALLING QUARTER LINE OVER DYAD EIGHTHS",
                                            "LOW ROOTS WITH CHORD GRABS",
                                            "TWIN THIRDS OVER TIED EIGHTH CHORDS",
                                            "CHORD, CHUGS, THEN A FALLING LINE IN THIRDS",
                                            "FIVE-HIT CLUSTER, THEN A PEDAL LEAD" };
    const auto verse = sectionTypesFor ("Verse");
    REQUIRE (verse.size() == 235u);
    CHECK (verse[verse.size() - 2].name == "DRONING");
    const auto key = [] (const LineIdea& idea)
    {
        juce::String k;
        for (const auto& n : idea.notes)
            k << n.pitch << "@" << juce::roundToInt (n.beat * 96.0) << "/" << juce::roundToInt (n.length * 96.0) << (n.harmony ? "h" : "") << ";";
        return k;
    };
    for (size_t i = 0; i < names.size(); ++i)
    {
        INFO (names[i]);
        CHECK (verse[159 + i].name == names[i]);
        REQUIRE (sectionTypeCalled (names[i]).has_value());
        ComposerState s;
        applySectionType (s, "Verse", names[i]);
        REQUIRE (s.sectionType == names[i]);
        for (const auto l : composerLayers())
        {
            const auto options = baseSectionApproaches (s, l);
            if (options.isEmpty())
                continue;
            if (l == ComposerLayer::bass)
                CHECK (options[options.size() - 1] == "LOCKED WITH THE KICK");
            const auto choices = composerChoices (l, s, spans, c);
            REQUIRE (choices.size() == (size_t) sectionApproaches (s, l).size());
            std::set<juce::String> seen;
            for (size_t o = 0; o < choices.size(); ++o)
            {
                const auto name = sectionApproaches (s, l)[(int) o];
                INFO (composerLayerName (l) << " " << o << " " << name);
                CHECK (seen.insert (key (choices[o])).second);
                if (name != "OUT" && name != "SILENT")
                    CHECK (! choices[o].notes.empty());
                for (const auto& n : choices[o].notes)
                    CHECK (n.beat < 32.0 - 1.0e-6);
            }
        }
    }

    const auto layersOf = [&] (const juce::String& type)
    {
        ComposerState s;
        applySectionType (s, "Verse", type);
        s.lane (ComposerLayer::lead).on = true;
        for (const auto l : composerLayers())
            s.lane (l).approach = 0;
        return composeLayers (s, spans, c);
    };
    const auto at = [] (const LineIdea& idea, int note, double from, double to)
    {
        int count = 0;
        for (const auto& n : idea.notes)
            count += n.pitch == note && n.beat >= from - 1.0e-6 && n.beat < to - 1.0e-6 ? 1 : 0;
        return count;
    };
    // The tremolo: the second half of the first bar six semitones over the first half.
    {
        const auto l = layersOf (names[0]);
        const auto& g = l[(size_t) ComposerLayer::guitar].notes;
        REQUIRE (g.size() >= 16);
        CHECK (g[8].pitch == g[0].pitch + 6);
        CHECK (g[8].beat == Catch::Approx (2.0));
    }
    // The five-hit cluster: five kicks in every bar.
    {
        const auto l = layersOf (names[8]);
        CHECK (at (l[(size_t) ComposerLayer::drums], 36, 0.0, 4.0) == 5);
        CHECK (at (l[(size_t) ComposerLayer::drums], 36, 4.0, 8.0) == 5);
    }
    // The twin thirds: the lead has a second voice for the lane's second track.
    {
        const auto l = layersOf (names[6]);
        int harmony = 0;
        for (const auto& n : l[(size_t) ComposerLayer::lead].notes)
            harmony += n.harmony ? 1 : 0;
        CHECK (harmony >= 8 * 4);
    }
    // The train beat: an acoustic part, the electric guitar out.
    {
        const auto l = layersOf (names[2]);
        CHECK (! l[(size_t) ComposerLayer::acoustic].notes.empty());
        CHECK (l[(size_t) ComposerLayer::guitar].notes.empty());
    }
}

TEST_CASE ("0.288.0: round thirteen's verse types, part one, every lane's options a different part", "[sections][types][verse288]")
{
    const ComposerContext c;
    const auto spans = cleanSpans();   // (A minor: Am F C G, a bar each, 8 bars)
    const std::vector<juce::String> names { "THREE LATE CHORDS, A RUNG NOTE ANSWERS",
                                            "SIDESTICK ON THREE AND THREE-A, FIFTH-UNDER DYADS",
                                            "BASS AND KICK COME IN ON THE AND OF ONE",
                                            "TRITONE STABS OVER A SIXTEENTH ROOT",
                                            "OCTAVES ON THE BACKBEAT, KICK ON THE ANDS",
                                            "ROOT AND A STEP ON EVERY BEAT",
                                            "OCTAVE PULSE, DOTTED PICKING ABOVE",
                                            "BASS GROOVE, GUITAR PINGS IN TURN",
                                            "BELL BURSTS AFTER ONE, A HIGH TRITONE SEESAW",
                                            "LOW CHORD HELD, SOFT HIGH SHAPE WITH A MOVING TOP",
                                            "CHORDS A SIXTEENTH AHEAD OF THREE AND ONE",
                                            "RUNG TRIADS OVER A NEIGHBOUR-NOTE BASS GROOVE",
                                            "WAH STABS OVER MUTED SCRATCHES",
                                            "UNISON OFF-BEATS OVER A FRONT-LOADED KICK",
                                            "A CHORD BAR, THEN THE LOW STRING ANSWERS",
                                            "THE CRASH WALKS TO THREE AND FOUR",
                                            "HIGH STABS OVER A SECOND-HALF CHUG",
                                            "3+3 RIFF WITH CRASHES ON ONE AND TWO-AND",
                                            "OPEN-STRING EIGHTHS, A SECOND GUITAR IN THREES AND A GAP",
                                            "SHELL CHORDS ROCKING A HALF STEP, BASS LATE AND ON THE ANDS",
                                            "GALLOP CHORDS, HOME BAR BETWEEN",
                                            "THREE HITS, A HOLD, THREE ANSWER",
                                            "STEEL SIXTEENTHS WITH A BREATH AFTER ONE AND THREE",
                                            "EIGHTHS THAT LEAVE OUT ONE AND THREE",
                                            "PAIRS ON THE DOTTED GRID, FOOT ON THE EIGHTHS",
                                            "A PAIR ON ONE, A DIFFERENT TAIL EACH BAR",
                                            "FIVE AND A BREATH, IN TRIPLETS" };
    const auto verse = sectionTypesFor ("Verse");
    REQUIRE (verse.size() == 235u);
    CHECK (verse[verse.size() - 2].name == "DRONING");
    const auto key = [] (const LineIdea& idea)
    {
        juce::String k;
        for (const auto& n : idea.notes)
            k << n.pitch << "@" << juce::roundToInt (n.beat * 96.0) << "/" << juce::roundToInt (n.length * 96.0) << (n.harmony ? "h" : "") << ";";
        return k;
    };
    for (size_t i = 0; i < names.size(); ++i)
    {
        INFO (names[i]);
        CHECK (verse[168 + i].name == names[i]);
        REQUIRE (sectionTypeCalled (names[i]).has_value());
        ComposerState s;
        applySectionType (s, "Verse", names[i]);
        REQUIRE (s.sectionType == names[i]);
        for (const auto l : composerLayers())
        {
            const auto options = baseSectionApproaches (s, l);
            if (options.isEmpty())
                continue;
            if (l == ComposerLayer::bass)
                CHECK (options[options.size() - 1] == "LOCKED WITH THE KICK");
            const auto choices = composerChoices (l, s, spans, c);
            REQUIRE (choices.size() == (size_t) sectionApproaches (s, l).size());
            std::set<juce::String> seen;
            for (size_t o = 0; o < choices.size(); ++o)
            {
                const auto name = sectionApproaches (s, l)[(int) o];
                INFO (composerLayerName (l) << " " << o << " " << name);
                CHECK (seen.insert (key (choices[o])).second);
                if (name != "OUT" && name != "SILENT")
                    CHECK (! choices[o].notes.empty());
                for (const auto& n : choices[o].notes)
                {
                    CHECK (n.beat < 32.0 - 1.0e-6);
                    CHECK (n.pitch > 0);
                }
            }
        }
    }

    const auto layersOf = [&] (const juce::String& type)
    {
        ComposerState s;
        applySectionType (s, "Verse", type);
        s.lane (ComposerLayer::lead).on = true;
        for (const auto l : composerLayers())
            s.lane (l).approach = 0;
        return composeLayers (s, spans, c);
    };
    const auto count = [] (const LineIdea& idea, int note, double from, double to)
    {
        int n = 0;
        for (const auto& x : idea.notes)
            n += (note < 0 || x.pitch == note) && x.beat >= from - 1.0e-6 && x.beat < to - 1.0e-6 ? 1 : 0;
        return n;
    };
    // The late call: nothing in the first half of the first bar, three chords after it.
    {
        const auto l = layersOf (names[0]);
        const auto& g = l[(size_t) ComposerLayer::guitar];
        CHECK (count (g, -1, 0.0, 2.0) == 0);
        CHECK (count (g, -1, 2.0, 4.0) == 7);
        CHECK (count (l[(size_t) ComposerLayer::drums], 38, 0.0, 32.0) == 0);   // (no snare)
    }
    // The bass and kick never on 1.
    {
        const auto l = layersOf (names[2]);
        for (int bar = 0; bar < 8; ++bar)
        {
            CHECK (count (l[(size_t) ComposerLayer::bass], -1, bar * 4.0, bar * 4.0 + 0.25) == 0);
            CHECK (count (l[(size_t) ComposerLayer::drums], 36, bar * 4.0, bar * 4.0 + 0.25) == 0);
        }
    }
    // The cell on every beat: the root, then the note a whole step over it twice.
    {
        const auto l = layersOf (names[5]);
        const auto& g = l[(size_t) ComposerLayer::guitar].notes;
        REQUIRE (g.size() >= 3);
        CHECK (g[1].pitch == g[0].pitch + 2);
        CHECK (g[2].pitch == g[0].pitch + 2);
        CHECK (g[1].beat == Catch::Approx (0.25));
    }
    // Gallops over four on the floor.
    {
        const auto l = layersOf (names[20]);
        CHECK (count (l[(size_t) ComposerLayer::drums], 36, 0.0, 4.0) == 4);
        CHECK (count (l[(size_t) ComposerLayer::drums], 46, 0.0, 4.0) == 12);
    }
    // The steel strum: an acoustic part, no stroke just after 1.
    {
        const auto l = layersOf (names[22]);
        const auto& a = l[(size_t) ComposerLayer::acoustic];
        REQUIRE (! a.notes.empty());
        CHECK (count (a, -1, 0.2, 0.45) == 0);
        CHECK (count (a, -1, 0.45, 0.55) > 0);
    }
    // Five and a breath: the kick on the middle triplet of each beat.
    {
        const auto l = layersOf (names[26]);
        const auto& d = l[(size_t) ComposerLayer::drums];
        CHECK (count (d, 36, 0.0, 4.0) == 4);
        CHECK (count (d, 36, 1.0 / 3.0 - 0.01, 1.0 / 3.0 + 0.01) == 1);
        CHECK (count (l[(size_t) ComposerLayer::guitar], -1, 5.0 / 3.0 - 0.01, 2.0 - 0.01) == 0);   // (the breath)
    }
}

TEST_CASE ("0.289.0: round thirteen's verse types, part two, every lane's options a different part", "[sections][types][verse289]")
{
    const ComposerContext c;
    const auto spans = cleanSpans();   // (A minor: Am F C G, a bar each, 8 bars)
    const std::vector<juce::String> names {
                                            "A BUSY BAR, THEN TWO CHORDS AND A HIGH ANSWER",
                                            "LOW CHORD, A STEP UNDER, HIGH TRIAD PAIRS",
                                            "OFF-BEAT HAMMER FIGURE, ONE SHAPE ALL THROUGH",
                                            "STABS ON ONE, TWO-AND, THREE-AND AND FOUR",
                                            "BASS RUN FROM ONE-E, KICK OFF THE ONE",
                                            "CHORD ON ONE, ANSWERS IN THE GAPS",
                                            "BASS ALONE: A ROOT, THEN CLIMBING PAIRS",
                                            "TRIPLET STRUM, A BARE HALF BAR EVERY OTHER BAR",
                                            "BASS BURST ON ONE, THEN DOTTED HITS",
                                            "RIFF BAR, THEN ROOT SIXTEENTHS",
                                            "PAIRED HITS ON EACH BEAT, OPEN HAT ON TWO",
                                            "TWO NOTES, A CLIMB EVERY FOURTH BAR",
                                            "PAIRED RIFF, A HAT RUN WITH A HOLE",
                                            "TWO HITS, A BAR OF SPACE, CLAPS AND SHAKER",
                                            "PICKED CHORD IN PUSHES, THE BASS IN ITS RHYTHM",
                                            "TOMS AND BASS IN ONE FIGURE, A LOOSE STRUM",
                                            "TWO HITS AND A PICKUP OVER A DOUBLE-TIME BREAKBEAT",
                                            "RIFF PAIR, CHROMATIC SLIDE-DOWN ANSWERS",
                                            "GRACE INTO THE ROOT, THE BACK HALF EMPTY",
                                            "ROOT, ROOT, TWO, FLAT THREE, KICK ON TWO-A",
                                            "OCTAVES ON ONE AND TWO, A LATE PAIR NEXT BAR",
                                            "BASS ON TWO AND FOUR, PIANO TOP NOTES MOVING",
                                            "AND-A STRUM OVER FOUR ON THE FLOOR, ORGAN SMEARS",
                                            "EIGHTH PAIRS, A HOLE ON THREE, PUSHED OVER",
                                            "SYNCOPATED RIFF, BELL SIXTEENTHS, HALF-BAR FILL EVERY SECOND BAR",
                                            "PICKED SIXTEENTHS, A SOFT PASSING BASS NOTE INTO EACH CHANGE" };
    const auto verse = sectionTypesFor ("Verse");
    REQUIRE (verse.size() == 235u);
    CHECK (verse[verse.size() - 2].name == "DRONING");
    const auto key = [] (const LineIdea& idea)
    {
        juce::String k;
        for (const auto& n : idea.notes)
            k << n.pitch << "@" << juce::roundToInt (n.beat * 96.0) << "/" << juce::roundToInt (n.length * 96.0) << (n.harmony ? "h" : "") << ";";
        return k;
    };
    for (size_t i = 0; i < names.size(); ++i)
    {
        INFO (names[i]);
        CHECK (verse[195 + i].name == names[i]);
        REQUIRE (sectionTypeCalled (names[i]).has_value());
        ComposerState s;
        applySectionType (s, "Verse", names[i]);
        REQUIRE (s.sectionType == names[i]);
        for (const auto l : composerLayers())
        {
            const auto options = baseSectionApproaches (s, l);
            if (options.isEmpty())
                continue;
            if (l == ComposerLayer::bass)
                CHECK (options[options.size() - 1] == "LOCKED WITH THE KICK");
            const auto choices = composerChoices (l, s, spans, c);
            REQUIRE (choices.size() == (size_t) sectionApproaches (s, l).size());
            std::set<juce::String> seen;
            for (size_t o = 0; o < choices.size(); ++o)
            {
                const auto name = sectionApproaches (s, l)[(int) o];
                INFO (composerLayerName (l) << " " << o << " " << name);
                CHECK (seen.insert (key (choices[o])).second);
                if (name != "OUT" && name != "SILENT")
                    CHECK (! choices[o].notes.empty());
                for (const auto& n : choices[o].notes)
                {
                    CHECK (n.beat < 32.0 - 1.0e-6);
                    CHECK (n.pitch > 0);
                }
            }
        }
    }

    const auto layersOf = [&] (const juce::String& type)
    {
        ComposerState s;
        applySectionType (s, "Verse", type);
        s.lane (ComposerLayer::lead).on = true;
        for (const auto l : composerLayers())
            s.lane (l).approach = 0;
        return composeLayers (s, spans, c);
    };
    const auto count = [] (const LineIdea& idea, int note, double from, double to)
    {
        int n = 0;
        for (const auto& x : idea.notes)
            n += (note < 0 || x.pitch == note) && x.beat >= from - 1.0e-6 && x.beat < to - 1.0e-6 ? 1 : 0;
        return n;
    };
    // The low-high split: three low power chords, one a step under, then two pairs of triads.
    {
        const auto l = layersOf (names[1]);
        CHECK (count (l[(size_t) ComposerLayer::guitar], -1, 0.0, 4.0) == 24);
        CHECK (count (l[(size_t) ComposerLayer::guitar], -1, 0.25, 0.75) == 0);
    }
    // The bass alone: no guitar, one held root, then three pairs.
    {
        const auto l = layersOf (names[6]);
        CHECK (l[(size_t) ComposerLayer::guitar].notes.empty());
        CHECK (count (l[(size_t) ComposerLayer::bass], -1, 0.0, 4.0) == 1);
        CHECK (count (l[(size_t) ComposerLayer::bass], -1, 4.0, 8.0) == 6);
    }
    // The rolling triplet feel: the kick on 1 and 3, the sidestick on 2 and 4.
    {
        const auto l = layersOf (names[7]);
        const auto& d = l[(size_t) ComposerLayer::drums];
        CHECK (count (d, 36, 0.0, 4.0) == 2);
        CHECK (count (d, 37, 0.99, 1.01) == 1);
    }
    // Pairs on the beats: two power chords on 1 and 1-e, none on 1-and.
    {
        const auto l = layersOf (names[10]);
        CHECK (count (l[(size_t) ComposerLayer::guitar], -1, 0.0, 0.5) == 6);
        CHECK (count (l[(size_t) ComposerLayer::guitar], -1, 0.5, 1.0) == 0);
    }
    // The slide bars: the kick stops early.
    {
        const auto l = layersOf (names[17]);
        CHECK (count (l[(size_t) ComposerLayer::drums], 36, 0.0, 4.0) == 8);
        CHECK (count (l[(size_t) ComposerLayer::drums], 36, 8.0, 12.0) == 6);
    }
    // The grace figure: an acoustic part, nothing new struck after 3 in the first bar.
    {
        const auto l = layersOf (names[18]);
        const auto& a = l[(size_t) ComposerLayer::acoustic];
        REQUIRE (! a.notes.empty());
        CHECK (count (a, -1, 2.1, 4.0) == 0);
    }
    // The bass on 2 and 4 only, the second a half step under the first.
    {
        const auto l = layersOf (names[21]);
        const auto& b = l[(size_t) ComposerLayer::bass].notes;
        REQUIRE (b.size() >= 2);
        CHECK (b[0].beat == Catch::Approx (1.0));
        CHECK (b[1].beat == Catch::Approx (3.0));
        CHECK (b[1].pitch == b[0].pitch - 1);
    }
}

TEST_CASE ("0.265.0: round twelve's chorus types, every lane's options a different part", "[sections][types][chorus265]")
{
    const ComposerContext c;
    const auto spans = cleanSpans();   // (A minor: Am F C G, a bar each, 8 bars)
    const std::vector<juce::String> names { "SNARE BURSTS IN THE CHUG GAPS",
                                            "PICKED ARPEGGIO, TOM EIGHTHS BEFORE THE SNARE",
                                            "TWIN HOOK IN THIRDS AFTER THE ONE, A WALK-DOWN BAR",
                                            "WHOLE CHORDS, 3+3+2 BASS, DOUBLE KICK",
                                            "HALF-STEP CHORDS ON A DOTTED PUSH",
                                            "BALLAD CHORUS, THE BACKBEAT LATE ON TWO",
                                            "TWO-BAR PUSH, THE SNARE LATE IN BAR ONE" };
    const auto chorus = sectionTypesFor ("Chorus");
    REQUIRE (chorus.size() == 200u);
    const auto key = [] (const LineIdea& idea)
    {
        juce::String k;
        for (const auto& n : idea.notes)
            k << n.pitch << "@" << juce::roundToInt (n.beat * 96.0) << "/" << juce::roundToInt (n.length * 96.0) << (n.harmony ? "h" : "") << ";";
        return k;
    };
    for (size_t i = 0; i < names.size(); ++i)
    {
        INFO (names[i]);
        CHECK (chorus[140 + i].name == names[i]);
        REQUIRE (sectionTypeCalled (names[i]).has_value());
        ComposerState s;
        applySectionType (s, "Chorus", names[i]);
        REQUIRE (s.sectionType == names[i]);
        for (const auto l : composerLayers())
        {
            const auto options = baseSectionApproaches (s, l);
            if (options.isEmpty())
                continue;
            if (l == ComposerLayer::bass)
                CHECK (options[options.size() - 1] == "LOCKED WITH THE KICK");
            const auto choices = composerChoices (l, s, spans, c);
            REQUIRE (choices.size() == (size_t) sectionApproaches (s, l).size());
            std::set<juce::String> seen;
            for (size_t o = 0; o < choices.size(); ++o)
            {
                const auto name = sectionApproaches (s, l)[(int) o];
                INFO (composerLayerName (l) << " " << o << " " << name);
                CHECK (seen.insert (key (choices[o])).second);
                if (name != "OUT" && name != "SILENT")
                    CHECK (! choices[o].notes.empty());
                for (const auto& n : choices[o].notes)
                    CHECK (n.beat < 32.0 - 1.0e-6);
            }
        }
    }

    const auto layersOf = [&] (const juce::String& type)
    {
        ComposerState s;
        applySectionType (s, "Chorus", type);
        s.lane (ComposerLayer::lead).on = true;
        for (const auto l : composerLayers())
            s.lane (l).approach = 0;
        return composeLayers (s, spans, c);
    };
    const auto count = [] (const LineIdea& idea, int note, double from, double to)
    {
        int n = 0;
        for (const auto& x : idea.notes)
            n += x.pitch == note && x.beat >= from - 1.0e-6 && x.beat < to - 1.0e-6 ? 1 : 0;
        return n;
    };
    // The snare bursts: eight snares in the gaps of the first bar, none on the chords.
    {
        const auto l = layersOf (names[0]);
        const auto& d = l[(size_t) ComposerLayer::drums];
        CHECK (count (d, 38, 0.0, 4.0) == 8);
        CHECK (count (d, 38, 0.0, 0.5) == 0);
    }
    // The double kick: sixteen kicks a bar.
    {
        const auto l = layersOf (names[3]);
        CHECK (count (l[(size_t) ComposerLayer::drums], 36, 0.0, 4.0) == 16);
    }
    // The ballad chorus: the snare late on 2-and, not on 2.
    {
        const auto l = layersOf (names[5]);
        const auto& d = l[(size_t) ComposerLayer::drums];
        CHECK (count (d, 38, 1.5, 1.6) == 1);
        CHECK (count (d, 38, 1.0, 1.1) == 0);
    }
    // The twin hook: a second voice for the lead lane's second track.
    {
        const auto l = layersOf (names[2]);
        int harmony = 0;
        for (const auto& n : l[(size_t) ComposerLayer::lead].notes)
            harmony += n.harmony ? 1 : 0;
        CHECK (harmony >= 16);
    }
}

TEST_CASE ("0.266.0: round twelve's pre-chorus, interlude, bridge and breakdown types, every lane's options a different part", "[sections][types][other266]")
{
    const ComposerContext c;
    const auto spans = cleanSpans();   // (A minor: Am F C G, a bar each, 8 bars)
    const std::vector<std::pair<juce::String, juce::String>> names {
        { "Pre-Chorus", "BASS FILLS THE GAP BARS, CHORDS WALK UP ON THE DOTS" },
        { "Pre-Chorus", "HALF-NOTE CHORDS A FIFTH APART, A SIXTEENTH LINE" },
        { "Interlude", "TWIN LEADS IN SIXES OVER A DOUBLE-TIME BEAT" },
        { "Interlude", "GALLOP KICK, OCTAVE BURSTS, A PEDAL IN FIVES" },
        { "Interlude", "CLEAN PENDULUM ARPEGGIO, STRINGS AND BRASS JOIN" },
        { "Bridge", "ROOT IN THREES AND A REST UNDER A STRING LINE" },
        { "Bridge", "TWIN MELODY, THE BASS DOUBLING, A CHORD HELD" },
        { "Bridge", "HALF TIME, TWO CHORDS, PIANO ROCKING OVER" },
        { "Breakdown", "DOUBLE KICK UNDER A SLIDING PEDAL RIFF" },
        { "Breakdown", "RING, RIDE, BURST IN THREE-BAR TURNS" } };
    const auto key = [] (const LineIdea& idea)
    {
        juce::String k;
        for (const auto& n : idea.notes)
            k << n.pitch << "@" << juce::roundToInt (n.beat * 96.0) << "/" << juce::roundToInt (n.length * 96.0) << (n.harmony ? "h" : "") << ";";
        return k;
    };
    for (const auto& [section, name] : names)
    {
        INFO (section << ": " << name);
        bool listed = false;
        for (const auto& t : sectionTypesFor (section))
            listed = listed || t.name == name;
        CHECK (listed);
        REQUIRE (sectionTypeCalled (name).has_value());
        ComposerState s;
        applySectionType (s, section, name);
        REQUIRE (s.sectionType == name);
        int lanes = 0;
        for (const auto l : composerLayers())
        {
            const auto options = baseSectionApproaches (s, l);
            if (options.isEmpty())
                continue;
            ++lanes;
            if (l == ComposerLayer::bass)
                CHECK (options[options.size() - 1] == "LOCKED WITH THE KICK");
            const auto choices = composerChoices (l, s, spans, c);
            REQUIRE (choices.size() == (size_t) sectionApproaches (s, l).size());
            std::set<juce::String> seen;
            for (size_t o = 0; o < choices.size(); ++o)
            {
                const auto option = sectionApproaches (s, l)[(int) o];
                INFO (composerLayerName (l) << " " << o << " " << option);
                CHECK (seen.insert (key (choices[o])).second);
                if (option != "OUT" && option != "SILENT")
                    CHECK (! choices[o].notes.empty());
                for (const auto& n : choices[o].notes)
                    CHECK (n.beat < 32.0 - 1.0e-6);
            }
        }
        CHECK (lanes >= 4);
    }
}

TEST_CASE ("0.267.0: round twelve's intro and outro types, every lane's options a different part", "[sections][types][bookend267]")
{
    const ComposerContext c;
    const auto spans = cleanSpans();   // (A minor: Am F C G, a bar each, 8 bars)
    const std::vector<std::pair<juce::String, juce::String>> names {
        { "Intro", "DISSONANT DYAD SIXTEENTHS ALONE, THEN THE BAND" },
        { "Intro", "CRASHING CHORD, FIVE CHROMATIC EIGHTHS, TOM ROLLS" },
        { "Outro", "CRASHING CHORD, FIVE CHROMATIC EIGHTHS, TOM ROLLS" },
        { "Intro", "DOTTED MUSIC BOX OVER A CREEPING BASS" },
        { "Intro", "BASS FIGURE ALONE, THEN TWIN GUITARS" },
        { "Intro", "PEDAL RIFF, HITS, THEN KICK AND SNARE TRADING" },
        { "Intro", "SIXTEENTH BURSTS UNDER A CHROMATIC RIFF" },
        { "Intro", "BEATS IN 3+3+2 ACROSS TWO BARS, UNISON HITS" },
        { "Outro", "CLUSTER CHUGS, A PEDAL LEAD, DOUBLE KICK TO END" } };
    const auto key = [] (const LineIdea& idea)
    {
        juce::String k;
        for (const auto& n : idea.notes)
            k << n.pitch << "@" << juce::roundToInt (n.beat * 96.0) << "/" << juce::roundToInt (n.length * 96.0) << (n.harmony ? "h" : "") << ";";
        return k;
    };
    for (const auto& [section, name] : names)
    {
        INFO (section << ": " << name);
        bool listed = false;
        for (const auto& t : sectionTypesFor (section))
            listed = listed || t.name == name;
        CHECK (listed);
        REQUIRE (sectionTypeCalled (name).has_value());
        ComposerState s;
        applySectionType (s, section, name);
        REQUIRE (s.sectionType == name);
        int lanes = 0;
        for (const auto l : composerLayers())
        {
            const auto options = baseSectionApproaches (s, l);
            if (options.isEmpty())
                continue;
            ++lanes;
            if (l == ComposerLayer::bass)
                CHECK (options[options.size() - 1] == "LOCKED WITH THE KICK");
            const auto choices = composerChoices (l, s, spans, c);
            REQUIRE (choices.size() == (size_t) sectionApproaches (s, l).size());
            std::set<juce::String> seen;
            for (size_t o = 0; o < choices.size(); ++o)
            {
                const auto option = sectionApproaches (s, l)[(int) o];
                INFO (composerLayerName (l) << " " << o << " " << option);
                CHECK (seen.insert (key (choices[o])).second);
                if (option != "OUT" && option != "SILENT")
                    CHECK (! choices[o].notes.empty());
                for (const auto& n : choices[o].notes)
                    CHECK (n.beat < 32.0 - 1.0e-6);
            }
        }
        CHECK (lanes >= 4);
    }
}

TEST_CASE ("0.268.0: round twelve's transitions", "[sections][transitions][trans268]")
{
    const char* names[] = { "THREE FALLING DOTTED HITS, HALF A BAR SILENT",
                            "QUARTER-NOTE CHORD CLIMB, SNARE SIXTEENTHS ON THREE",
                            "KICK SIXTEENTHS, SNARE IN THREES, CHORDS CLIMB HALF STEPS",
                            "KICK AND TOM EIGHTHS IN UNISON, SNARE ON FOUR",
                            "CRASH EIGHTHS, KICK AND SNARE ANSWERING",
                            "SNARE AND CRASH ON EVERY BEAT, KICK PAIRS BETWEEN",
                            "BAND OUT, HATS IN THREES UNDER AN ARPEGGIO",
                            "DOTTED-HALF CLIMB BY HALF STEPS",
                            "UNISON SCALE RUN INTO A DIMINISHED ARPEGGIO",
                            "SILENCE, THEN ONE CHINA",
                            "DOMINANT EIGHTHS, ONE HIT, SILENCE",
                            "HELD HIT, A KICK PAIR ON THREE" };
    const auto& list = sectionTransitions();
    REQUIRE (list.size() == 169 + std::size (names) + 24 + 14);
    for (size_t i = 0; i < std::size (names); ++i)
        CHECK (list[169 + i].name == names[i]);
    const auto with = [] (const juce::String& name)
    {
        ComposerState s;
        s.transition = name;
        s.lane (ComposerLayer::acoustic).on = true;
        return composeLayers (s, cleanSpans(), ComposerContext {});
    };
    const std::array<ComposerLayer, 5> lanes { ComposerLayer::chords, ComposerLayer::bass, ComposerLayer::guitar, ComposerLayer::drums, ComposerLayer::acoustic };
    const auto none = with ({});
    std::set<juce::String> seen;
    for (const auto* name : names)
    {
        INFO (name);
        REQUIRE (sectionTransitionNamed (name).has_value());
        CHECK (transitionGroupOrder().contains (transitionGroupOf (name)));
        const auto all = with (name);
        auto changed = false;
        juce::String k;
        for (const auto l : lanes)
        {
            changed = changed || ! sameNotes (all[(size_t) l], none[(size_t) l]);
            for (const auto& n : all[(size_t) l].notes)
            {
                k << (int) l << ":" << n.pitch << "@" << juce::roundToInt (n.beat * 96.0) << ";";
                CHECK (n.beat + n.length <= 32.0 + 1.0e-6);
                CHECK (n.length > 0.0);
                CHECK (n.pitch > 0);
                if (n.beat < 24.0 - 1.0e-6)
                    CHECK (std::find_if (none[(size_t) l].notes.begin(), none[(size_t) l].notes.end(),
                                         [&n] (const LineNote& o) { return o.beat == n.beat && o.pitch == n.pitch; })
                           != none[(size_t) l].notes.end());
            }
        }
        CHECK (changed);
        CHECK (seen.insert (k).second);
        CHECK (sameNotes (all[(size_t) ComposerLayer::melody], none[(size_t) ComposerLayer::melody]));
    }
    // The silence and one china: the last bar's drums only the china on 4.
    {
        const auto all = with ("SILENCE, THEN ONE CHINA");
        for (const auto& n : all[(size_t) ComposerLayer::drums].notes)
            if (n.beat >= 28.0 - 1.0e-6)
                CHECK ((std::abs (n.beat - 31.0) < 1.0e-6 && n.pitch == 52));
    }
}

TEST_CASE ("0.269.0: round twelve's shared options, under every type", "[sections][types][shared269]")
{
    const ComposerContext c;
    const auto spans = cleanSpans();   // (A minor: Am F C G, a bar each, 8 bars)
    const std::vector<std::pair<ComposerLayer, std::vector<juce::String>>> names {
        { ComposerLayer::guitar, { "A LOW PEDAL UNDER THE FIFTH AND SIXTH, IN FIVES", "ROOT AND FLAT FIVE TREMOLO, HALF A BAR EACH", "THE LOW ROOT IN THREES AND A REST", "ROOT AND CHORD GRABS", "EIGHTH CHORDS, EVERY CHANGE TIED IN FROM FOUR-AND" } },
        { ComposerLayer::drums, { "KICK AND RIDE ON TWO AND FOUR ONLY", "KICK AND CRASH ON THE CHORDS, SNARE BURSTS IN THE GAPS", "HALF TIME, TOMS ON ONE AND TWO BEFORE THE SNARE", "TRAIN BEAT, A THREE-TOM PICKUP EVERY EIGHT", "KICK ONE AND THREE, OPEN QUARTERS, A DOUBLE-KICK FOURTH BAR", "SNARE ON TWO-AND AND FOUR, OPEN QUARTERS", "DOUBLE KICK, RIDE BELL PAIRS", "KICK AND SNARE TRADING SIXTEENTHS, RIDE SIXTEENTHS" } },
        { ComposerLayer::bass, { "A SIXTEENTH FILL IN THE GAP BARS", "ROOT EIGHTHS, OCTAVE POPS" } },
        { ComposerLayer::chords, { "FOUR-NOTE CELL FOLLOWING THE CHORDS", "PIANO EIGHTHS, ROOT UNDER A MOVING TOP", "ROOT AND FLAT SEVEN ROCKING, A THIRD UP ON THREE-AND" } } };
    // Under a round-two type with no tie to these (the verse's MACHINE LOOP), each is offered and plays.
    ComposerState s;
    applySectionType (s, "Verse", "MACHINE LOOP, BASS RIFF, GUITARS OUT");
    for (const auto& [l, list] : names)
    {
        const auto options = sectionApproaches (s, l);
        const auto choices = composerChoices (l, s, spans, c);
        REQUIRE (choices.size() == (size_t) options.size());
        std::set<juce::String> seen;
        for (const auto& name : list)
        {
            INFO (composerLayerName (l) << ": " << name);
            const auto at = options.indexOf (name);
            REQUIRE (at >= 0);
            const auto& idea = choices[(size_t) at];
            CHECK (! idea.notes.empty());
            juce::String k;
            for (const auto& n : idea.notes)
            {
                k << n.pitch << "@" << juce::roundToInt (n.beat * 96.0) << ";";
                CHECK (n.beat < 32.0 - 1.0e-6);
                CHECK (n.pitch > 0);
            }
            CHECK (seen.insert (k).second);
        }
    }
    // The bass options stay in front of LOCKED WITH THE KICK.
    CHECK (sectionApproaches (s, ComposerLayer::bass)[sectionApproaches (s, ComposerLayer::bass).size() - 1] == "LOCKED WITH THE KICK");
}

TEST_CASE ("0.290.0: round thirteen's chorus types, part one, every lane's options a different part", "[sections][types][chorus290]")
{
    const ComposerContext c;
    const auto spans = cleanSpans();   // (A minor: Am F C G, a bar each, 8 bars)
    const std::vector<juce::String> names { "TWO STRIKES, A HIGH NOTE STABBED IN THE BACK HALF",
                                            "HALF-TIME BAR, THEN A BACKBEAT BAR WITHOUT ITS ONE",
                                            "SYNCOPATED LOW UNISON, KICK WITH IT, CRASH EIGHTHS",
                                            "HELD CHORDS, THE BASS BURSTS ON THREE",
                                            "KICK AND TOM RUSH OVER ONE, SNARE ON FOUR",
                                            "FOUR-NOTE ROLL UP, TWICE, THEN AIR",
                                            "THREE DOTTED HITS, ANSWERED IN THE BACK HALF",
                                            "THREE HITS, THEN FIVE, LOW AND WIDE",
                                            "TWO-BAR RIFF WITH A HOLE IN THE MIDDLE",
                                            "RUNG CHORDS ON ONE AND FOUR, DOUBLE STOPS ABOVE",
                                            "SEVEN-SIXTEENTH SURGE, THEN RING",
                                            "FOUR EIGHTH HITS, THEN A BAR RUNG",
                                            "STRINGS ON ONE, TWO-AND AND THREE, LOW DYADS ANSWER",
                                            "ONE STRIKE ON THREE, A BAR OF THREE QUARTERS, TREMOLO ABOVE",
                                            "GUITARS OFF THE BEAT, BASS FILLS THE HOLES",
                                            "HALF-BAR STRING EIGHTHS, A PUSHED-ANDS BAR EVERY FOURTH",
                                            "BROKEN SIXTEENTH CHUG, SNARE ON TWO, TWO-A, FOUR, FOUR-A",
                                            "EIGHTHS FROM ONE-AND, A BAR OF ONE HIT ANSWERED ON FOUR",
                                            "CHORD ON THREE EVERY OTHER BAR, RIDE AND A ONE-SNARE BAR",
                                            "SIXTEENTH STRUMS OVER HAT PAIRS" };
    const auto chorus = sectionTypesFor ("Chorus");
    REQUIRE (chorus.size() == 200u);
    const auto key = [] (const LineIdea& idea)
    {
        juce::String k;
        for (const auto& n : idea.notes)
            k << n.pitch << "@" << juce::roundToInt (n.beat * 96.0) << "/" << juce::roundToInt (n.length * 96.0) << (n.harmony ? "h" : "") << ";";
        return k;
    };
    for (size_t i = 0; i < names.size(); ++i)
    {
        INFO (names[i]);
        CHECK (chorus[147 + i].name == names[i]);
        REQUIRE (sectionTypeCalled (names[i]).has_value());
        ComposerState s;
        applySectionType (s, "Chorus", names[i]);
        REQUIRE (s.sectionType == names[i]);
        for (const auto l : composerLayers())
        {
            const auto options = baseSectionApproaches (s, l);
            if (options.isEmpty())
                continue;
            if (l == ComposerLayer::bass)
                CHECK (options[options.size() - 1] == "LOCKED WITH THE KICK");
            const auto choices = composerChoices (l, s, spans, c);
            REQUIRE (choices.size() == (size_t) sectionApproaches (s, l).size());
            std::set<juce::String> seen;
            for (size_t o = 0; o < choices.size(); ++o)
            {
                const auto name = sectionApproaches (s, l)[(int) o];
                INFO (composerLayerName (l) << " " << o << " " << name);
                CHECK (seen.insert (key (choices[o])).second);
                if (name != "OUT" && name != "SILENT")
                    CHECK (! choices[o].notes.empty());
                for (const auto& n : choices[o].notes)
                {
                    CHECK (n.beat < 32.0 - 1.0e-6);
                    CHECK (n.pitch > 0);
                    CHECK (n.pitch < 128);
                }
            }
        }
    }

    const auto layersOf = [&] (const juce::String& type)
    {
        ComposerState s;
        applySectionType (s, "Chorus", type);
        s.lane (ComposerLayer::lead).on = true;
        for (const auto l : composerLayers())
            s.lane (l).approach = 0;
        return composeLayers (s, spans, c);
    };
    const auto count = [] (const LineIdea& idea, int note, double from, double to)
    {
        int n = 0;
        for (const auto& x : idea.notes)
            n += x.pitch == note && x.beat >= from - 1.0e-6 && x.beat < to - 1.0e-6 ? 1 : 0;
        return n;
    };
    const auto starts = [] (const LineIdea& idea, double from, double to)
    {
        std::set<int> at;
        for (const auto& x : idea.notes)
            if (x.beat >= from - 1.0e-6 && x.beat < to - 1.0e-6)
                at.insert (juce::roundToInt (x.beat * 4.0));
        return at.size();
    };
    // Two strikes: the kick on 1, 2, 3-and and 4; the lead's six stabs all in the back half.
    {
        const auto l = layersOf (names[0]);
        CHECK (count (l[(size_t) ComposerLayer::drums], 36, 0.0, 4.0) == 4);
        CHECK (starts (l[(size_t) ComposerLayer::lead], 0.0, 4.0) == 6);
        CHECK (starts (l[(size_t) ComposerLayer::lead], 0.0, 2.0) == 0);
    }
    // The rush: seven kicks and six floor toms in a bar.
    {
        const auto l = layersOf (names[4]);
        CHECK (count (l[(size_t) ComposerLayer::drums], 36, 0.0, 4.0) == 7);
        CHECK (count (l[(size_t) ComposerLayer::drums], 41, 0.0, 4.0) == 6);
    }
    // The dotted hits: three a dotted eighth apart from 1, the next bar's from 3.
    {
        const auto l = layersOf (names[6]);
        const auto& g = l[(size_t) ComposerLayer::guitar];
        CHECK (starts (g, 0.0, 4.0) == 3);
        CHECK (starts (g, 4.0, 6.0) == 0);
        CHECK (starts (g, 6.0, 8.0) == 3);
    }
    // The broken chug's snare: 2, 2-a, 4 and 4-a in the second bar.
    {
        const auto l = layersOf (names[16]);
        const auto& d = l[(size_t) ComposerLayer::drums];
        CHECK (count (d, 38, 4.0, 8.0) == 4);
        CHECK (count (d, 38, 5.75, 5.8) == 1);
    }
    // The strum: fourteen strums a bar on the acoustic lane.
    {
        const auto l = layersOf (names[19]);
        CHECK (starts (l[(size_t) ComposerLayer::acoustic], 0.0, 4.0) >= 14);
    }
    // The double stops: a second voice for the lead lane's second track.
    {
        const auto l = layersOf (names[9]);
        int harmony = 0;
        for (const auto& n : l[(size_t) ComposerLayer::lead].notes)
            harmony += n.harmony ? 1 : 0;
        CHECK (harmony >= 16);
    }
}

TEST_CASE ("0.291.0: round thirteen's chorus types, part two, every lane's options a different part", "[sections][types][chorus291]")
{
    const ComposerContext c;
    const auto spans = cleanSpans();   // (A minor: Am F C G, a bar each, 8 bars)
    const std::vector<juce::String> names { "CRASHES ON THE CHORD HITS EVERY OTHER BAR",
                                            "THREE EIGHTHS FROM EACH OFF-BEAT HALF",
                                            "A HELD HIT, THEN PUSHES, A BAR OF EIGHTHS ANSWERS",
                                            "SIXTEENTH-PAIR HITS, A CLIMB INTO EACH",
                                            "A BAR RUNG, THEN TWO PUSHES A STEP UNDER",
                                            "SIXTEENTH WALL WITH ONE HOLE ON TWO-E",
                                            "TRIPLET PIANO, SKIPPING BASS",
                                            "KICK AND RIDE EIGHTHS, NO SNARE, PUSHED CHORDS",
                                            "HALF-NOTE CHORDS, A SIXTEENTH PICKUP INTO THREE",
                                            "SNARE ON ONE, TWO AND THREE, FOUR LEFT EMPTY",
                                            "SIXTEENTH SCALE RIFF, SNARE ON TWO, THREE-E AND FOUR",
                                            "LOW BURSTS, A SIXTEENTH NEIGHBOUR LINE OVER",
                                            "HALF-TIME RIFF, THE SECOND BAR PUSHED",
                                            "A CHORD RUN, THEN ONE HIT AND SPACE",
                                            "SNARE EVERY SIX SIXTEENTHS, A RUNNING KICK",
                                            "KICK SIXTEENTHS STOPPING FOR THE SNARE",
                                            "BALLAD, THE KICK OFF THE ONE",
                                            "UNISON BURST RIFF, SNARE ON TWO, TWO-A, FOUR, FOUR-A",
                                            "LOW-HIGH-LOW IN 6+4+6 OVER KICK EIGHTHS",
                                            "BASS NOTE, OFF-BEAT PAIR, SIXTEENTH RUSH" };
    const auto chorus = sectionTypesFor ("Chorus");
    REQUIRE (chorus.size() == 200u);
    const auto key = [] (const LineIdea& idea)
    {
        juce::String k;
        for (const auto& n : idea.notes)
            k << n.pitch << "@" << juce::roundToInt (n.beat * 96.0) << "/" << juce::roundToInt (n.length * 96.0) << (n.harmony ? "h" : "") << ";";
        return k;
    };
    for (size_t i = 0; i < names.size(); ++i)
    {
        INFO (names[i]);
        CHECK (chorus[167 + i].name == names[i]);
        REQUIRE (sectionTypeCalled (names[i]).has_value());
        ComposerState s;
        applySectionType (s, "Chorus", names[i]);
        REQUIRE (s.sectionType == names[i]);
        for (const auto l : composerLayers())
        {
            const auto options = baseSectionApproaches (s, l);
            if (options.isEmpty())
                continue;
            if (l == ComposerLayer::bass)
                CHECK (options[options.size() - 1] == "LOCKED WITH THE KICK");
            const auto choices = composerChoices (l, s, spans, c);
            REQUIRE (choices.size() == (size_t) sectionApproaches (s, l).size());
            std::set<juce::String> seen;
            for (size_t o = 0; o < choices.size(); ++o)
            {
                const auto name = sectionApproaches (s, l)[(int) o];
                INFO (composerLayerName (l) << " " << o << " " << name);
                CHECK (seen.insert (key (choices[o])).second);
                if (name != "OUT" && name != "SILENT")
                    CHECK (! choices[o].notes.empty());
                for (const auto& n : choices[o].notes)
                {
                    CHECK (n.beat < 32.0 - 1.0e-6);
                    CHECK (n.pitch > 0);
                    CHECK (n.pitch < 128);
                }
            }
        }
    }

    const auto layersOf = [&] (const juce::String& type)
    {
        ComposerState s;
        applySectionType (s, "Chorus", type);
        s.lane (ComposerLayer::lead).on = true;
        for (const auto l : composerLayers())
            s.lane (l).approach = 0;
        return composeLayers (s, spans, c);
    };
    const auto count = [] (const LineIdea& idea, int note, double from, double to)
    {
        int n = 0;
        for (const auto& x : idea.notes)
            n += x.pitch == note && x.beat >= from - 1.0e-6 && x.beat < to - 1.0e-6 ? 1 : 0;
        return n;
    };
    const auto startsAt = [] (const LineIdea& idea, double beat)
    {
        for (const auto& x : idea.notes)
            if (std::abs (x.beat - beat) < 1.0e-3)
                return true;
        return false;
    };
    const auto any = [] (const LineIdea& idea, double from, double to)
    {
        for (const auto& x : idea.notes)
            if (x.beat >= from - 1.0e-6 && x.beat < to - 1.0e-6)
                return true;
        return false;
    };
    // Three eighths from each off-beat half: after the first bar the bass never starts on 1 or 3.
    {
        const auto l = layersOf (names[1]);
        const auto& b = l[(size_t) ComposerLayer::bass];
        CHECK (startsAt (b, 0.0));
        CHECK (! startsAt (b, 4.0));
        CHECK (! startsAt (b, 6.0));
        CHECK (startsAt (b, 4.5));
    }
    // The wall: the hole after beat 2 in every bar.
    {
        const auto l = layersOf (names[5]);
        const auto& g = l[(size_t) ComposerLayer::guitar];
        CHECK (startsAt (g, 5.0));
        CHECK (! startsAt (g, 5.25));
    }
    // The triplet feel: the skipping kick, seven hits in a bar, one on the second beat's last triplets.
    {
        const auto l = layersOf (names[6]);
        const auto& d = l[(size_t) ComposerLayer::drums];
        CHECK (count (d, 36, 0.0, 4.0) == 7);
        CHECK (count (d, 36, 4.0, 8.0) == 7);
        CHECK (count (d, 36, 1.3, 1.4) == 1);
        CHECK (count (d, 54, 0.0, 4.0) == 2);
    }
    // Four left empty: nothing from the guitar or the snare on beat 4.
    {
        const auto l = layersOf (names[9]);
        CHECK (! any (l[(size_t) ComposerLayer::guitar], 3.0, 4.0));
        CHECK (count (l[(size_t) ComposerLayer::drums], 38, 3.0, 4.0) == 0);
        CHECK (count (l[(size_t) ComposerLayer::drums], 38, 0.0, 3.0) == 3);
    }
    // The running kick stops for the snare: fourteen kicks, none on 2 or 4.
    {
        const auto l = layersOf (names[15]);
        const auto& d = l[(size_t) ComposerLayer::drums];
        CHECK (count (d, 36, 0.0, 4.0) == 14);
        CHECK (count (d, 36, 1.0, 1.1) == 0);
        CHECK (count (d, 36, 3.0, 3.1) == 0);
    }
    // The ballad's kick never on 1 in the first bar.
    {
        const auto l = layersOf (names[16]);
        CHECK (count (l[(size_t) ComposerLayer::drums], 36, 0.0, 0.1) == 0);
        CHECK (count (l[(size_t) ComposerLayer::drums], 36, 0.5, 0.6) == 1);
    }
    // The 6+4+6 figure: a second voice for the guitar lane's second track.
    {
        const auto l = layersOf (names[18]);
        int harmony = 0;
        for (const auto& n : l[(size_t) ComposerLayer::guitar].notes)
            harmony += n.harmony ? 1 : 0;
        CHECK (harmony >= 16);
    }
    // The rush: the acoustic strums six sixteenths before the bar line, and a second part's off-beat pair.
    {
        const auto l = layersOf (names[19]);
        const auto& a = l[(size_t) ComposerLayer::acoustic];
        for (const auto beat : { 2.5, 2.75, 3.0, 3.25, 3.5, 3.75 })
            CHECK (startsAt (a, beat));
        CHECK (any (a, 1.25, 1.6));
        int harmony = 0;
        for (const auto& n : a.notes)
            harmony += n.harmony ? 1 : 0;
        CHECK (harmony >= 4);
    }
}

TEST_CASE ("0.292.0: round thirteen's pre-chorus and interlude types, every lane's options a different part", "[sections][types][pre292]")
{
    const ComposerContext c;
    const auto spans = cleanSpans();   // (A minor: Am F C G, a bar each, 8 bars)
    const std::vector<std::pair<juce::String, juce::String>> names {
        { "Pre-Chorus", "PUSHED STABS, A ROOT PEDAL, THEN THE KICK ALONE" },
        { "Pre-Chorus", "THREE-SIXTEENTH GROUPS FROM THE ANDS" },
        { "Pre-Chorus", "THREE STABS FROM ONE-AND, THEN A HALF BAR EMPTY" },
        { "Pre-Chorus", "NO BACKBEAT, A SNARE BURST EVERY SECOND BAR" },
        { "Pre-Chorus", "KICK EIGHTHS UNDER A CABASA, NO SNARE" },
        { "Pre-Chorus", "CLAPS JUST AFTER TWO AND FOUR" },
        { "Pre-Chorus", "GALLOP INTO EIGHTHS OVER SIXTEENTH BASS" },
        { "Pre-Chorus", "A BAR RUNG, THEN THREE PICKUP CHORDS" },
        { "Pre-Chorus", "EVERY BAR PUSHED, CRASHES ON TWO, THREE, FOUR" },
        { "Interlude", "KICK EIGHTHS, CRASH ON ONE AND FOUR, TOM ANSWERS" },
        { "Post-Chorus", "TWO LOW BURSTS A BAR, THE KIT ON THE BURSTS" },
        { "Interlude", "SIXTEENTH CALL, CUT SHORT ANSWER" } };
    const auto key = [] (const LineIdea& idea)
    {
        juce::String k;
        for (const auto& n : idea.notes)
            k << n.pitch << "@" << juce::roundToInt (n.beat * 96.0) << "/" << juce::roundToInt (n.length * 96.0) << (n.harmony ? "h" : "") << ";";
        return k;
    };
    for (const auto& [section, name] : names)
    {
        INFO (section << ": " << name);
        bool listed = false;
        for (const auto& t : sectionTypesFor (section))
            listed = listed || t.name == name;
        CHECK (listed);
        REQUIRE (sectionTypeCalled (name).has_value());
        ComposerState s;
        applySectionType (s, section, name);
        REQUIRE (s.sectionType == name);
        int lanes = 0;
        for (const auto l : composerLayers())
        {
            const auto options = baseSectionApproaches (s, l);
            if (options.isEmpty())
                continue;
            ++lanes;
            if (l == ComposerLayer::bass)
                CHECK (options[options.size() - 1] == "LOCKED WITH THE KICK");
            const auto choices = composerChoices (l, s, spans, c);
            REQUIRE (choices.size() == (size_t) sectionApproaches (s, l).size());
            std::set<juce::String> seen;
            for (size_t o = 0; o < choices.size(); ++o)
            {
                const auto option = sectionApproaches (s, l)[(int) o];
                INFO (composerLayerName (l) << " " << o << " " << option);
                CHECK (seen.insert (key (choices[o])).second);
                if (option != "OUT" && option != "SILENT")
                    CHECK (! choices[o].notes.empty());
                for (const auto& n : choices[o].notes)
                    CHECK (n.beat < 32.0 - 1.0e-6);
            }
        }
        CHECK (lanes >= 4);
    }
    // The pre-chorus's own count: nine more before the verse's types.
    REQUIRE (sectionTypesFor ("Pre-Chorus").size() == 73 + sectionTypesFor ("Verse").size());

    const auto laneOf = [&] (const juce::String& section, const juce::String& type, ComposerLayer l, int option)
    {
        ComposerState s;
        applySectionType (s, section, type);
        s.lane (l).approach = option;
        return composeLayer (l, s, spans, c);
    };
    const auto starts = [] (const LineIdea& idea, double from, double to, int note = -1)
    {
        std::set<int> steps;
        for (const auto& n : idea.notes)
            if (n.beat >= from - 1.0e-6 && n.beat < to - 1.0e-6 && (note < 0 || n.pitch == note))
                steps.insert (juce::roundToInt ((n.beat - from) * 4.0));
        return steps;
    };
    // The groups of three from the ands: 1-and, 1-e... the first bar's hits where the recipe has them.
    CHECK (starts (laneOf ("Pre-Chorus", "THREE-SIXTEENTH GROUPS FROM THE ANDS", ComposerLayer::guitar, 0), 0.0, 4.0) == std::set<int> { 2, 3, 4, 7, 10, 11, 12, 15 });
    // No backbeat: no snare on 2 anywhere, only the burst from 3-and every second bar.
    {
        const auto drums = laneOf ("Pre-Chorus", "NO BACKBEAT, A SNARE BURST EVERY SECOND BAR", ComposerLayer::drums, 0);
        for (int bar = 0; bar < 8; ++bar)
        {
            const auto snares = starts (drums, bar * 4.0, bar * 4.0 + 4.0, GmDrum::snare);
            CHECK (snares.count (4) == 0);   // (the burst runs from 3-and through 4: no backbeat on 2)
            CHECK (snares.empty() == (bar % 2 == 0));
            if (bar % 2 == 1)
                CHECK (*snares.begin() == 10);
        }
    }
    // The cabasa build: no snare, no crash, the kick on every eighth of the first bar.
    {
        const auto drums = laneOf ("Pre-Chorus", "KICK EIGHTHS UNDER A CABASA, NO SNARE", ComposerLayer::drums, 0);
        for (const auto& n : drums.notes)
        {
            CHECK (n.pitch != GmDrum::snare);
            CHECK (n.pitch != GmDrum::crash);
        }
        CHECK (starts (drums, 0.0, 4.0, GmDrum::kick) == std::set<int> { 0, 2, 4, 6, 8, 10, 12, 14 });
    }
    // The late claps: a sixteenth after 2 and 4.
    CHECK (starts (laneOf ("Pre-Chorus", "CLAPS JUST AFTER TWO AND FOUR", ComposerLayer::drums, 0), 0.0, 4.0, 39) == std::set<int> { 5, 13 });
    // Every bar pushed: the second bar's chord (F) struck on the first bar's 4-and.
    {
        const auto guitar = laneOf ("Pre-Chorus", "EVERY BAR PUSHED, CRASHES ON TWO, THREE, FOUR", ComposerLayer::guitar, 0);
        bool pushed = false;
        for (const auto& n : guitar.notes)
            pushed = pushed || (std::abs (n.beat - 3.5) < 1.0e-6 && n.pitch % 12 == 5 && n.length > 3.0);
        CHECK (pushed);
    }
    // The cut-short answer: the second bar stops after beat 2 (nothing from step 7 on).
    {
        const auto guitar = laneOf ("Interlude", "SIXTEENTH CALL, CUT SHORT ANSWER", ComposerLayer::guitar, 0);
        const auto bar2 = starts (guitar, 4.0, 8.0);
        CHECK (! bar2.empty());
        CHECK (*bar2.rbegin() <= 6);
    }
}

TEST_CASE ("0.293.0: round thirteen's bridge types, every lane's options a different part", "[sections][types][bridge293]")
{
    const ComposerContext c;
    const auto spans = cleanSpans();   // (A minor: Am F C G, a bar each, 8 bars)
    const std::vector<juce::String> bridges {
        "LATE HITS GROW A HALF-STEP PICKUP",
        "FIFTEEN-EIGHTH CELL ROLLING OVER THE BAR LINES",
        "ROOT ON ONE, A FALLING HALF STEP ABOVE, RIDE ONLY",
        "ROOT ON ONE, A FOURTH STAB ON THREE-AND, BONGOS UNDER",
        "LOW PEDAL QUARTERS, KICK AND TOMS RUN FROM TWO-A",
        "KICK EIGHTHS, SNARE PAIR ON THREE, TOM PAIR NEXT BAR",
        "ONE AND TWO-AND, A RUN-IN EACH BAR",
        "THREE ON, THREE OFF BURSTS",
        "HALF-NOTE CHORDS OVER A PICKED EIGHTH LINE",
        "BASS TO ONE NOTE EVERY TWO BARS, TOMS ON THREE",
        "BASS DRONE UNDER A FLAT-TWO CHUG, SNARE ON THREE",
        "CRASHED 3+3 BAR, SINGLE-NOTE ANSWER BAR",
        "HATS ALONE ON THE DOTTED QUARTERS, THEN THE KICK STORM",
        "RIDE FIGURE OVER ONE NOTE, NO BACKBEAT",
        "TWO OFF-BEAT STABS, A BAR OF AIR, THEN THE BASS",
        "TWO STABS AND A GAP, SIXTEENTHS FILL THE GAP LATER",
        "BACK-HALF SURGE, THEN THE WHOLE BAR",
        "BAND OUT, A SNARE BUILD, HIGH DYADS IN HALF NOTES",
        "BURSTS OF SIX, TOMS IN THE GAPS",
        "DOTTED BAR, OFF-BEAT BAR",
        "SHUFFLE, NO KICK, CYMBALS ON THE SHUFFLE",
        "KICK ON ONE, STRINGS ON THE OFF-BEATS",
        "BAND HOLDS, BASS STABS UP HIGH, SIXTEENTH HATS",
        "NINE-BEAT RIFF OVER FOUR-FOUR",
        "SWAY TO THE FLAT SIX OVER A SIXTEENTH DRONE" };
    // Before CREEP, OPEN CHORDS and DRONING.
    const auto bridge = sectionTypesFor ("Bridge");
    for (size_t i = 0; i < bridges.size(); ++i)
        CHECK (bridge[bridge.size() - 3 - 12 - bridges.size() + i].name == bridges[i]);
    CHECK (bridge[bridge.size() - 3].name == "CREEP");
    const auto key = [] (const LineIdea& idea)
    {
        juce::String k;
        for (const auto& n : idea.notes)
            k << n.pitch << "@" << juce::roundToInt (n.beat * 96.0) << "/" << juce::roundToInt (n.length * 96.0) << (n.harmony ? "h" : "") << ";";
        return k;
    };
    for (const auto& name : bridges)
    {
        INFO (name);
        REQUIRE (sectionTypeCalled (name).has_value());
        CHECK (sectionTypeCalled (name)->band == SectionType::Band::bridge);
        ComposerState s;
        applySectionType (s, "Bridge", name);
        REQUIRE (s.sectionType == name);
        int lanes = 0;
        for (const auto l : composerLayers())
        {
            const auto options = baseSectionApproaches (s, l);
            if (options.isEmpty())
                continue;
            ++lanes;
            if (l == ComposerLayer::bass)
                CHECK (options[options.size() - 1] == "LOCKED WITH THE KICK");
            const auto choices = composerChoices (l, s, spans, c);
            REQUIRE (choices.size() == (size_t) sectionApproaches (s, l).size());
            std::set<juce::String> seen;
            for (size_t o = 0; o < choices.size(); ++o)
            {
                const auto option = sectionApproaches (s, l)[(int) o];
                INFO (composerLayerName (l) << " " << o << " " << option);
                CHECK (seen.insert (key (choices[o])).second);
                if (option != "OUT" && option != "SILENT")
                    CHECK (! choices[o].notes.empty());
                for (const auto& n : choices[o].notes)
                {
                    CHECK (n.beat < 32.0 - 1.0e-6);
                    CHECK (n.pitch > 0);
                }
            }
        }
        CHECK (lanes >= 4);
    }

    const auto laneOf = [&] (const juce::String& type, ComposerLayer l, int option)
    {
        ComposerState s;
        applySectionType (s, "Bridge", type);
        s.lane (l).approach = option;
        return composeLayer (l, s, spans, c);
    };
    const auto starts = [] (const LineIdea& idea, double from, double to, int note = -1)
    {
        std::set<int> steps;
        for (const auto& n : idea.notes)
            if (n.beat >= from - 1.0e-6 && n.beat < to - 1.0e-6 && (note < 0 || n.pitch == note))
                steps.insert (juce::roundToInt ((n.beat - from) * 4.0));
        return steps;
    };
    // The late hits: only 3, 3-a, 4-e and 4-and in the first bar; the pickup from the e of 1 in the second half.
    {
        const auto guitar = laneOf ("LATE HITS GROW A HALF-STEP PICKUP", ComposerLayer::guitar, 0);
        CHECK (starts (guitar, 0.0, 4.0) == std::set<int> { 8, 11, 13, 14 });
        CHECK (starts (guitar, 16.0, 20.0) == std::set<int> { 1, 2, 3, 4, 8, 11, 13, 14 });
    }
    // The fifteen-eighth cell: the fifth on 1, the flat five on 3, and the second pass starting on the and of 4 (7.5 beats).
    {
        const auto guitar = laneOf ("FIFTEEN-EIGHTH CELL ROLLING OVER THE BAR LINES", ComposerLayer::guitar, 0);
        std::set<int> halves;
        for (const auto& n : guitar.notes)
            if (n.beat < 16.0)
                halves.insert (juce::roundToInt (n.beat * 2.0));
        CHECK (halves.count (0) == 1);
        CHECK (halves.count (4) == 1);
        CHECK (halves.count (15) == 1);   // (the second pass)
        CHECK (halves.count (30) == 1);   // (the third)
        CHECK (halves.count (8) == 0);
    }
    // The bongos weave under the funk kit; the other option has none.
    {
        int bongos = 0;
        for (const auto& n : laneOf ("ROOT ON ONE, A FOURTH STAB ON THREE-AND, BONGOS UNDER", ComposerLayer::drums, 0).notes)
            bongos += n.pitch == 60 || n.pitch == 61 ? 1 : 0;
        CHECK (bongos > 0);
        for (const auto& n : laneOf ("ROOT ON ONE, A FOURTH STAB ON THREE-AND, BONGOS UNDER", ComposerLayer::drums, 1).notes)
            CHECK ((n.pitch != 60 && n.pitch != 61));
    }
    // The shuffle: every guitar strum on the triplet grid; no kick until the last bar.
    {
        for (const auto& n : laneOf ("SHUFFLE, NO KICK, CYMBALS ON THE SHUFFLE", ComposerLayer::guitar, 0).notes)
        {
            const auto third = n.beat * 3.0;
            CHECK (std::abs (third - std::round (third)) < 0.08);   // (a strum spreads its notes a little)
        }
        for (const auto& n : laneOf ("SHUFFLE, NO KICK, CYMBALS ON THE SHUFFLE", ComposerLayer::drums, 0).notes)
            if (n.pitch == GmDrum::kick)
                CHECK (n.beat >= 28.0 - 1.0e-6);
    }
    // The nine-beat riff comes round on beats 9 and 18, crossing the bar lines.
    {
        const auto guitar = laneOf ("NINE-BEAT RIFF OVER FOUR-FOUR", ComposerLayer::guitar, 0);
        std::set<int> beats;
        for (const auto& n : guitar.notes)
            beats.insert (juce::roundToInt (n.beat * 2.0));
        CHECK (beats.count (18) == 1);
        CHECK (beats.count (36) == 1);
        CHECK (beats.count (16) == 0);
    }
    // The sway: the second bar's chord (F) with its fifth raised (C sharp).
    {
        bool raised = false;
        for (const auto& n : laneOf ("SWAY TO THE FLAT SIX OVER A SIXTEENTH DRONE", ComposerLayer::guitar, 0).notes)
            raised = raised || (n.beat >= 4.0 - 1.0e-6 && n.beat < 8.0 && n.pitch % 12 == 1);
        CHECK (raised);
    }
    // No backbeat under the kick and tom run: kicks from 2-a through 4.
    CHECK (starts (laneOf ("LOW PEDAL QUARTERS, KICK AND TOMS RUN FROM TWO-A", ComposerLayer::drums, 0), 4.0, 8.0, GmDrum::kick) == std::set<int> { 1, 7, 8, 9, 10, 11, 12, 14 });
    // The ride-only bridge has no snare until its build.
    for (const auto& n : laneOf ("RIDE FIGURE OVER ONE NOTE, NO BACKBEAT", ComposerLayer::drums, 0).notes)
        if (n.pitch == GmDrum::snare)
            CHECK (n.beat >= 24.0 - 1.0e-6);
}

TEST_CASE ("0.294.0: round thirteen's breakdown types, every lane's options a different part", "[sections][types][breakdown294]")
{
    const ComposerContext c;
    const auto spans = cleanSpans();   // (A minor: Am F C G, a bar each, 8 bars)
    const std::vector<juce::String> breakdowns {
        "BONGOS AND TOMS, NO SNARE, UNDER A LOW PEDAL",
        "RUNG BARS, TWO LATE STRUMS, SIDESTICK ON TWO",
        "EMPTY FRONT HALF, UNISON STUTTER IN THE BACK",
        "BASS RIFF, HIGH NOTES ON TWO, THREE AND FOUR",
        "TWO ON ONE, ONE ON TWO, THEN SILENCE",
        "FOUR FROM ONE-A, THREE FROM FOUR, BELL SIXTEENTHS",
        "PEDAL HAT EIGHTHS ALONE, A LONE KICK EVERY OTHER BAR",
        "BASS RIFF UNDER HAT SIXTEENTHS, CHINA ANSWERS",
        "A CHORD EVERY TWO BARS OVER THE FLOOR",
        "BASS ON TWO AND FOUR UNDER HIGH QUARTERS",
        "TWO-BAR CLUSTER RIFF, CRASH ON ONE AND THREE",
        "THREE DOTTED STABS, THEN SPACE" };
    // Before HEAVY CHUG and STACCATO CHUG.
    const auto breakdown = sectionTypesFor ("Breakdown");
    for (size_t i = 0; i < breakdowns.size(); ++i)
        CHECK (breakdown[breakdown.size() - 2 - 4 - breakdowns.size() + i].name == breakdowns[i]);
    CHECK (breakdown[breakdown.size() - 2].name == "HEAVY CHUG");
    const auto key = [] (const LineIdea& idea)
    {
        juce::String k;
        for (const auto& n : idea.notes)
            k << n.pitch << "@" << juce::roundToInt (n.beat * 96.0) << "/" << juce::roundToInt (n.length * 96.0) << (n.harmony ? "h" : "") << ";";
        return k;
    };
    for (const auto& name : breakdowns)
    {
        INFO (name);
        REQUIRE (sectionTypeCalled (name).has_value());
        CHECK (sectionTypeCalled (name)->band == SectionType::Band::breakdown);
        ComposerState s;
        applySectionType (s, "Breakdown", name);
        REQUIRE (s.sectionType == name);
        int lanes = 0;
        for (const auto l : composerLayers())
        {
            const auto options = baseSectionApproaches (s, l);
            if (options.isEmpty())
                continue;
            ++lanes;
            if (l == ComposerLayer::bass)
                CHECK (options[options.size() - 1] == "LOCKED WITH THE KICK");
            const auto choices = composerChoices (l, s, spans, c);
            REQUIRE (choices.size() == (size_t) sectionApproaches (s, l).size());
            std::set<juce::String> seen;
            for (size_t o = 0; o < choices.size(); ++o)
            {
                const auto option = sectionApproaches (s, l)[(int) o];
                INFO (composerLayerName (l) << " " << o << " " << option);
                CHECK (seen.insert (key (choices[o])).second);
                if (option != "OUT" && option != "SILENT")
                    CHECK (! choices[o].notes.empty());
                for (const auto& n : choices[o].notes)
                {
                    CHECK (n.beat < 32.0 - 1.0e-6);
                    CHECK (n.pitch > 0);
                }
            }
        }
        CHECK (lanes >= 4);
    }

    const auto laneOf = [&] (const juce::String& type, ComposerLayer l, int option)
    {
        ComposerState s;
        applySectionType (s, "Breakdown", type);
        s.lane (l).approach = option;
        return composeLayer (l, s, spans, c);
    };
    const auto starts = [] (const LineIdea& idea, double from, double to, int note = -1)
    {
        std::set<int> steps;
        for (const auto& n : idea.notes)
            if (n.beat >= from - 1.0e-6 && n.beat < to - 1.0e-6 && (note < 0 || n.pitch == note))
                steps.insert (juce::roundToInt ((n.beat - from) * 4.0));
        return steps;
    };
    // The stutter: six sixteenths over 3 and 4; the fourth bar two hits on 3 and 4.
    {
        const auto guitar = laneOf ("EMPTY FRONT HALF, UNISON STUTTER IN THE BACK", ComposerLayer::guitar, 0);
        CHECK (starts (guitar, 0.0, 4.0) == std::set<int> { 8, 9, 10, 12, 13, 14 });
        CHECK (starts (guitar, 12.0, 16.0) == std::set<int> { 8, 12 });
    }
    // The three shots alone at first, then the chugs filling the silence.
    {
        const auto guitar = laneOf ("TWO ON ONE, ONE ON TWO, THEN SILENCE", ComposerLayer::guitar, 0);
        CHECK (starts (guitar, 0.0, 4.0) == std::set<int> { 0, 1, 4 });
        CHECK (starts (guitar, 16.0, 20.0) == std::set<int> { 0, 1, 3, 4, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15 });
        CHECK (starts (guitar, 28.0, 32.0).size() == 16);
    }
    // The two bursts: the first bar of four only the second.
    {
        const auto guitar = laneOf ("FOUR FROM ONE-A, THREE FROM FOUR, BELL SIXTEENTHS", ComposerLayer::guitar, 0);
        CHECK (starts (guitar, 0.0, 4.0) == std::set<int> { 12, 13, 14 });
        CHECK (starts (guitar, 4.0, 8.0) == std::set<int> { 3, 4, 5, 6, 12, 13, 14 });
    }
    // The tribal kit has no snare; the bongos only in the first option.
    {
        for (int o = 0; o < 2; ++o)
        {
            int bongos = 0;
            for (const auto& n : laneOf ("BONGOS AND TOMS, NO SNARE, UNDER A LOW PEDAL", ComposerLayer::drums, o).notes)
            {
                CHECK (n.pitch != GmDrum::snare);
                bongos += n.pitch == 60 || n.pitch == 61 ? 1 : 0;
            }
            CHECK ((o == 0 ? bongos > 0 : bongos == 0));
        }
    }
    // The bass only on 2 and 4.
    CHECK (starts (laneOf ("BASS ON TWO AND FOUR UNDER HIGH QUARTERS", ComposerLayer::bass, 0), 0.0, 4.0) == std::set<int> { 4, 12 });
    // Hat sixteenths: no kick or snare.
    for (const auto& n : laneOf ("BASS RIFF UNDER HAT SIXTEENTHS, CHINA ANSWERS", ComposerLayer::drums, 0).notes)
        CHECK ((n.pitch != GmDrum::kick && n.pitch != GmDrum::snare));
    // The acoustic: a chord rung, then strums on 4-e and 4-a.
    CHECK (starts (laneOf ("RUNG BARS, TWO LATE STRUMS, SIDESTICK ON TWO", ComposerLayer::acoustic, 0), 0.0, 4.0) == std::set<int> { 0, 13, 15 });
    // The broken answer bar.
    CHECK (starts (laneOf ("THREE DOTTED STABS, THEN SPACE", ComposerLayer::guitar, 0), 4.0, 8.0) == std::set<int> { 0, 3, 5, 11, 14 });
}

TEST_CASE ("0.295.0: round thirteen's intro and outro types, every lane's options a different part", "[sections][types][bookend295]")
{
    const ComposerContext c;
    const auto spans = cleanSpans();   // (A minor: Am F C G, a bar each, 8 bars)
    const std::vector<juce::String> intros {
        "ROLLED CHORD BEFORE THE BAR, A PICKED CLIMB",
        "OCTAVE RIFF WITH A STOP, SNARE ON THREE",
        "RING ONE, THEN THREE CRASHING CHORD HITS",
        "TRITONE HITS, THEN A FALL UNDER THE HELD TOP",
        "SNARE SIXTEENTHS UNDER THE OPENING RIFF",
        "SHIMMER BAR ANSWERS A LOW RIFF BAR",
        "ONE GUITAR'S SIXTEENTH STREAM OVER A SYNCOPATED KIT",
        "RIFF ALONE, KICK AND CRASH ON THE LAST TWO SIXTEENTHS",
        "RIFF ON THE E OF EACH BEAT, TREMOLO CLUSTERS OVER",
        "ONE-NOTE SYNTH IN PAIRS, THEN A WALL OF SIXTEENTHS",
        "TOM GALLOPS ACROSS THE BAR LINE",
        "BASS RIFF OVER KICK AND HATS, A FALLING NOTE EVERY TWO BARS",
        "UNISON EIGHTHS OVER A SNARE-EIGHTH BUILD",
        "PEDAL HAT ALONE, THEN A SNARE ON TWO-AND",
        "LAYERS OVER A DOTTED-EIGHTH PULSE",
        "ROOT, TWO AND FLAT THREE CHURNING",
        "FIVE-EIGHTH CELL OVER FOUR-FOUR",
        "MELODY ON THE BEATS, INNER STRINGS ALTERNATING" };
    const std::vector<juce::String> outros {
        "HALF-STEP PAIRS ON THE DOTTED EIGHTHS, TOMS ONLY",
        "CHROMATIC QUARTER CLIMB, THE BAND ADDS ITSELF",
        "KICK IN EVERY GAP, SNARE ON THE ANDS",
        "DOTTED CHORDS OVER A BASS GALLOP, A BURST BAR EVERY FOURTH",
        "KICK AND SNARE BURST, HALF BAR EMPTY, TO THE END",
        "SIX EIGHTHS, THEN A TWO-HIT PICKUP",
        "UNISON STREAM WITH HOLES, OPEN HAT SIXTEENTHS",
        "KICK PAIRS, A PUSH BAR EVERY FOURTH" };
    // Intros before DRONING and OPEN CHORDS, outros before DRONING and STABS.
    const auto intro = sectionTypesFor ("Intro");
    const auto outro = sectionTypesFor ("Outro");
    for (size_t i = 0; i < intros.size(); ++i)
        CHECK (intro[intro.size() - 2 - 5 - intros.size() + i].name == intros[i]);
    for (size_t i = 0; i < outros.size(); ++i)
        CHECK (outro[outro.size() - 2 - 3 - outros.size() + i].name == outros[i]);
    CHECK (intro[intro.size() - 2].name == "DRONING");
    CHECK (outro[outro.size() - 2].name == "DRONING");
    CHECK (outro[outro.size() - 1].name == "STABS");

    const auto key = [] (const LineIdea& idea)
    {
        juce::String k;
        for (const auto& n : idea.notes)
            k << n.pitch << "@" << juce::roundToInt (n.beat * 96.0) << "/" << juce::roundToInt (n.length * 96.0) << (n.harmony ? "h" : "") << ";";
        return k;
    };
    std::vector<std::pair<juce::String, juce::String>> all;
    for (const auto& n : intros)
        all.push_back ({ "Intro", n });
    for (const auto& n : outros)
        all.push_back ({ "Outro", n });
    for (const auto& [section, name] : all)
    {
        INFO (section << ": " << name);
        REQUIRE (sectionTypeCalled (name).has_value());
        CHECK (sectionTypeCalled (name)->band == SectionType::Band::bookend);
        ComposerState s;
        applySectionType (s, section, name);
        REQUIRE (s.sectionType == name);
        int lanes = 0;
        for (const auto l : composerLayers())
        {
            const auto options = baseSectionApproaches (s, l);
            if (options.isEmpty())
                continue;
            ++lanes;
            if (l == ComposerLayer::bass)
                CHECK (options[options.size() - 1] == "LOCKED WITH THE KICK");
            const auto choices = composerChoices (l, s, spans, c);
            REQUIRE (choices.size() == (size_t) sectionApproaches (s, l).size());
            std::set<juce::String> seen;
            for (size_t o = 0; o < choices.size(); ++o)
            {
                const auto option = sectionApproaches (s, l)[(int) o];
                INFO (composerLayerName (l) << " " << o << " " << option);
                CHECK (seen.insert (key (choices[o])).second);
                if (option != "OUT" && option != "SILENT")
                    CHECK (! choices[o].notes.empty());
                for (const auto& n : choices[o].notes)
                {
                    CHECK (n.beat < 32.0 - 1.0e-6);
                    CHECK (n.pitch > 0);
                }
            }
        }
        CHECK (lanes >= 4);
    }

    const auto laneOf = [&] (const juce::String& section, const juce::String& type, ComposerLayer l, int option)
    {
        ComposerState s;
        applySectionType (s, section, type);
        s.lane (l).approach = option;
        return composeLayer (l, s, spans, c);
    };
    const auto starts = [] (const LineIdea& idea, double from, double to, int note = -1)
    {
        std::set<int> steps;
        for (const auto& n : idea.notes)
            if (n.beat >= from - 1.0e-6 && n.beat < to - 1.0e-6 && (note < 0 || n.pitch == note))
                steps.insert (juce::roundToInt ((n.beat - from) * 4.0));
        return steps;
    };
    // The octave riff: bar A's seven eighths (one held), the fourth bar stopping after 2.
    {
        const auto guitar = laneOf ("Intro", "OCTAVE RIFF WITH A STOP, SNARE ON THREE", ComposerLayer::guitar, 0);
        CHECK (starts (guitar, 0.0, 4.0) == std::set<int> { 0, 2, 4, 6, 8, 12, 14 });
        CHECK (starts (guitar, 4.0, 8.0) == std::set<int> { 0, 2, 4, 8, 12, 14 });
        CHECK (starts (guitar, 12.0, 16.0) == std::set<int> { 0, 2, 4 });
        CHECK (starts (laneOf ("Intro", "OCTAVE RIFF WITH A STOP, SNARE ON THREE", ComposerLayer::drums, 0), 0.0, 4.0, GmDrum::snare) == std::set<int> { 8 });
    }
    // The tritone: the hits bar, then the fall bar's sixteenths.
    {
        const auto guitar = laneOf ("Intro", "TRITONE HITS, THEN A FALL UNDER THE HELD TOP", ComposerLayer::guitar, 0);
        CHECK (starts (guitar, 0.0, 4.0) == std::set<int> { 0, 4, 7, 10, 14 });
        CHECK (starts (guitar, 4.0, 8.0).size() == 16);
    }
    // The half-step riff in sixteenths with its gap before 4.
    CHECK (starts (laneOf ("Intro", "SNARE SIXTEENTHS UNDER THE OPENING RIFF", ComposerLayer::guitar, 0), 0.0, 4.0)
           == std::set<int> { 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 13, 14 });
    // The five-eighth cell runs across the bar line.
    {
        const auto guitar = laneOf ("Intro", "FIVE-EIGHTH CELL OVER FOUR-FOUR", ComposerLayer::guitar, 0);
        CHECK (starts (guitar, 0.0, 4.0) == std::set<int> { 0, 2, 4, 6, 10, 12, 14 });
        CHECK (starts (guitar, 4.0, 8.0) == std::set<int> { 0, 4, 6, 8, 10, 14 });
    }
    // The churn: a quarter then eighths.
    CHECK (starts (laneOf ("Intro", "ROOT, TWO AND FLAT THREE CHURNING", ComposerLayer::bass, 0), 0.0, 4.0) == std::set<int> { 0, 4, 6, 8, 10, 12, 14 });
    // The pulse every three sixteenths across the bars.
    {
        const auto guitar = laneOf ("Intro", "LAYERS OVER A DOTTED-EIGHTH PULSE", ComposerLayer::guitar, 0);
        CHECK (starts (guitar, 0.0, 4.0) == std::set<int> { 0, 3, 6, 9, 12, 15 });
        CHECK (starts (guitar, 4.0, 8.0) == std::set<int> { 2, 5, 8, 11, 14 });
    }
    // The tom gallops: the high toms on 3, the low on 4 and over the bar line.
    {
        const auto drums = laneOf ("Intro", "TOM GALLOPS ACROSS THE BAR LINE", ComposerLayer::drums, 0);
        CHECK (starts (drums, 0.0, 4.0, GmDrum::tomHigh) == std::set<int> { 8, 10, 11 });
        CHECK (starts (drums, 0.0, 4.0, GmDrum::tomLow) == std::set<int> { 12, 14, 15 });
        CHECK (starts (drums, 4.0, 8.0, GmDrum::tomLow) == std::set<int> { 0, 2, 3 });
    }
    // The acoustic: a chord rolled before every second bar; picked notes on every sixteenth under the melody.
    CHECK (starts (laneOf ("Intro", "ROLLED CHORD BEFORE THE BAR, A PICKED CLIMB", ComposerLayer::acoustic, 0), 4.0, 8.0).count (15) == 1);
    CHECK (starts (laneOf ("Intro", "MELODY ON THE BEATS, INNER STRINGS ALTERNATING", ComposerLayer::acoustic, 0), 0.0, 4.0).size() == 16);
    // The stream with holes.
    CHECK (starts (laneOf ("Outro", "UNISON STREAM WITH HOLES, OPEN HAT SIXTEENTHS", ComposerLayer::guitar, 0), 0.0, 4.0)
           == std::set<int> { 0, 1, 2, 3, 4, 5, 6, 8, 10, 11, 12, 14, 15 });
    // The burst: nothing from 3-e to the end of any bar.
    for (const auto& n : laneOf ("Outro", "KICK AND SNARE BURST, HALF BAR EMPTY, TO THE END", ComposerLayer::drums, 0).notes)
        CHECK (std::fmod (n.beat, 4.0) < 2.75 - 1.0e-6);
    // Six eighths, then the two-hit pickup.
    {
        const auto guitar = laneOf ("Outro", "SIX EIGHTHS, THEN A TWO-HIT PICKUP", ComposerLayer::guitar, 0);
        CHECK (starts (guitar, 0.0, 4.0) == std::set<int> { 0, 2, 4, 6, 8, 10 });
        CHECK (starts (guitar, 4.0, 8.0) == std::set<int> { 12, 14 });
    }
    // The dotted chords' burst bar.
    CHECK (starts (laneOf ("Outro", "DOTTED CHORDS OVER A BASS GALLOP, A BURST BAR EVERY FOURTH", ComposerLayer::guitar, 0), 12.0, 16.0)
           == std::set<int> { 0, 1, 2, 3, 6, 7, 8, 9, 12, 13, 14, 15 });
    // The last bar one hit.
    CHECK (starts (laneOf ("Outro", "KICK PAIRS, A PUSH BAR EVERY FOURTH", ComposerLayer::drums, 0), 28.0, 32.0) == std::set<int> { 0 });
}

TEST_CASE ("0.297.0: round thirteen's transitions", "[sections][transitions][trans297]")
{
    const char* names[] = { "TOM RUN, HAT SIXTEENTHS, A HALF BAR OF SNARE SIXTEENTHS",
                            "HITS EVERY THREE BEATS ACROSS THE BAR LINES",
                            "UNISON BURSTS, THEN DOTTED SNARES",
                            "HELD BAR, THEN THE ARPEGGIO ALONE UNDER TWO SHOTS",
                            "UNISON SIXTEENTH SLAM IN THE BACK HALF",
                            "SNARE ON ONE AND THREE, KICK AND CRASH ON THE ANDS",
                            "ONE HIT, THEN A BAR OF SNARE SIXTEENTHS",
                            "TWO PUSHED HITS, A SILENT BAR, A TOM ON FOUR",
                            "THE WHOLE KIT IN EIGHTHS, A CUT ON TWO",
                            "TWO-BAR UNISON BREAK ON THE LOW ROOT",
                            "ONE HIT, TWO QUIET BARS, A SWELLING SIXTEENTH BAR",
                            "CRASH PAIRS, THEN A TOM RUN UP",
                            "FOUR PAIRS ON THE DOTTED EIGHTHS, THEN A GAP",
                            "SNARE ROLL ACROSS THE BAR LINE, THE RIFF ON THREE",
                            "ONE HIT, TWO SIDESTICK CLICKS, THEN IN",
                            "TWO-BAR SNARE TURN INTO A STOP",
                            "BURST, THEN THE BASS ALONE",
                            "THREES OF SIXTEENTHS TO THE LAST HIT",
                            "QUARTERS, A STOP ON THREE, BELL HITS, IN AT THE HALF BAR",
                            "OFF-BEAT KICKS UNDER SNARE QUARTERS",
                            "KICK AND TOM EIGHTHS, CUT AT THREE-AND",
                            "CRASH HITS, THEN THE BAND OFF THE ONE",
                            "SNARE ON ONE, TWO, THREE, TOMS, CRASH ON THE PUSH",
                            "HELD CHORD, THE KICK DOUBLING EVERY TWO BARS" };
    const auto& list = sectionTransitions();
    REQUIRE (list.size() == 181 + std::size (names) + 14);
    for (size_t i = 0; i < std::size (names); ++i)
        CHECK (list[181 + i].name == names[i]);
    const auto with = [] (const juce::String& name)
    {
        ComposerState s;
        s.transition = name;
        s.lane (ComposerLayer::acoustic).on = true;
        return composeLayers (s, cleanSpans(), ComposerContext {});
    };
    const std::array<ComposerLayer, 5> lanes { ComposerLayer::chords, ComposerLayer::bass, ComposerLayer::guitar, ComposerLayer::drums, ComposerLayer::acoustic };
    const auto none = with ({});
    std::set<juce::String> seen;
    for (const auto* name : names)
    {
        INFO (name);
        REQUIRE (sectionTransitionNamed (name).has_value());
        CHECK (transitionGroupOrder().contains (transitionGroupOf (name)));
        const auto all = with (name);
        auto changed = false;
        juce::String k;
        for (const auto l : lanes)
        {
            changed = changed || ! sameNotes (all[(size_t) l], none[(size_t) l]);
            for (const auto& n : all[(size_t) l].notes)
            {
                k << (int) l << ":" << n.pitch << "@" << juce::roundToInt (n.beat * 96.0) << ";";
                CHECK (n.beat + n.length <= 32.0 + 1.0e-6);
                CHECK (n.length > 0.0);
                CHECK (n.pitch > 0);
                if (n.beat < 24.0 - 1.0e-6)
                    CHECK (std::find_if (none[(size_t) l].notes.begin(), none[(size_t) l].notes.end(),
                                         [&n] (const LineNote& o) { return o.beat == n.beat && o.pitch == n.pitch; })
                           != none[(size_t) l].notes.end());
            }
        }
        CHECK (changed);
        CHECK (seen.insert (k).second);
        CHECK (sameNotes (all[(size_t) ComposerLayer::melody], none[(size_t) ComposerLayer::melody]));
    }
    // The unison break: the bass and keys out over the last two bars, the kick on every guitar hit.
    {
        const auto all = with ("TWO-BAR UNISON BREAK ON THE LOW ROOT");
        for (const auto l : { ComposerLayer::bass, ComposerLayer::chords })
            for (const auto& n : all[(size_t) l].notes)
                CHECK (n.beat < 24.0 - 1.0e-6);
        std::set<int> guitarSteps, kickSteps;
        for (const auto& n : all[(size_t) ComposerLayer::guitar].notes)
            if (n.beat >= 24.0 - 1.0e-6)
                guitarSteps.insert (juce::roundToInt ((n.beat - 24.0) * 4.0));
        for (const auto& n : all[(size_t) ComposerLayer::drums].notes)
            if (n.beat >= 24.0 - 1.0e-6 && n.pitch == 36)
                kickSteps.insert (juce::roundToInt ((n.beat - 24.0) * 4.0));
        CHECK (guitarSteps.size() == 11 + 8);
        CHECK (guitarSteps == kickSteps);
    }
    // The threes: the kick only in the gaps (the fourth sixteenth of each beat) in the last bar.
    {
        const auto all = with ("THREES OF SIXTEENTHS TO THE LAST HIT");
        int kicks = 0;
        for (const auto& n : all[(size_t) ComposerLayer::drums].notes)
            if (n.beat >= 28.0 - 1.0e-6 && n.pitch == 36)
            {
                ++kicks;
                CHECK (juce::roundToInt ((n.beat - 28.0) * 4.0) % 4 == 3);
            }
        CHECK (kicks == 4);
    }
    // The kick doubling: 3 kicks in the first bar, 12 in the last.
    {
        const auto all = with ("HELD CHORD, THE KICK DOUBLING EVERY TWO BARS");
        int first = 0, last = 0;
        for (const auto& n : all[(size_t) ComposerLayer::drums].notes)
            if (n.pitch == 36)
                (n.beat >= 28.0 - 1.0e-6 ? last : n.beat >= 24.0 - 1.0e-6 ? first : last) += n.beat >= 24.0 - 1.0e-6 ? 1 : 0;
        CHECK (first == 3);
        CHECK (last == 12);
    }
}

TEST_CASE ("0.298.0: round thirteen's shared options, under every type", "[sections][types][shared298]")
{
    const ComposerContext c;
    const auto spans = cleanSpans();   // (A minor: Am F C G, a bar each, 8 bars)
    const std::vector<std::pair<ComposerLayer, std::vector<juce::String>>> names {
        { ComposerLayer::guitar, { "THE LINE ECHOED TWICE, A SIXTEENTH APART", "CHORDS RUNG TWO BARS, EACH PUSHED A SIXTEENTH EARLY" } },
        { ComposerLayer::drums, { "BREAKBEAT, SNARE AND CLAP PILED ON THE LAST BEAT", "CLOSED PAIR, OPEN PAIR, FOUR ON THE FLOOR", "TOM PAIRS AROUND THE BACKBEAT", "SNARE ON ONE-AND AND THREE-AND", "SNARE BUZZ CARPET, KICK ON ONE-AND, THREE, FOUR-AND", "FLOOR TOM BACKBEAT, KICK ONE, THREE, THREE-AND", "TOM EIGHTHS UNDER A SNARE-AND-KICK CALL", "SHAKER SIXTEENTHS BREATHING ON THE BACKBEAT", "SNARE ON TWO AND THREE-AND", "SIDESTICK BACKBEAT, A CRASH ON EVERY OTHER ONE", "A CRASH EVERY FIVE QUARTERS OVER THE BACKBEAT", "SNARE ON ONE, KICK IN THREES FROM TWO-AND", "KICK PAIRS, CRASHES IN THREES OF EIGHTHS", "OPEN HAT EVERY THIRD SIXTEENTH, PEDAL BETWEEN", "A THIRTEEN-EIGHTH FIGURE OVER STRAIGHT HATS", "THE KIT IN SIX-SIXTEENTH CELLS", "CRASH AND CHINA ON ONE, TWO-AND AND THREE, BELL OFF-BEATS", "KICK DOUBLED ON ONE AND THREE, CRASH QUARTERS", "PEDAL-HAT SIXTEENTHS, CONGAS AND COWBELL, NO BACKBEAT", "KICK EIGHTHS ALL THROUGH, CRASHING BACKBEAT" } },
        { ComposerLayer::bass, { "DOTTED CALL, OFF-BEAT ANSWER", "PENTATONIC FLICK, OCTAVE DROP, THIRD HAMMERED", "TWO ROOTS, THEN A SEVEN-NOTE CLIMB", "ROOT EIGHTHS, A HALF-STEP SIXTEENTH KNOT" } },
        { ComposerLayer::chords, { "STACCATO STRING CELLS ENDING HELD" } } };
    // Under a round-two type with no tie to these (the verse's MACHINE LOOP), each is offered and plays.
    ComposerState s;
    applySectionType (s, "Verse", "MACHINE LOOP, BASS RIFF, GUITARS OUT");
    std::map<juce::String, LineIdea> played;
    for (const auto& [l, list] : names)
    {
        const auto options = sectionApproaches (s, l);
        const auto choices = composerChoices (l, s, spans, c);
        REQUIRE (choices.size() == (size_t) options.size());
        std::set<juce::String> seen;
        for (const auto& name : list)
        {
            INFO (composerLayerName (l) << ": " << name);
            const auto at = options.indexOf (name);
            REQUIRE (at >= 0);
            const auto& idea = choices[(size_t) at];
            played[name] = idea;
            CHECK (! idea.notes.empty());
            juce::String k;
            for (const auto& n : idea.notes)
            {
                k << n.pitch << "@" << juce::roundToInt (n.beat * 96.0) << ";";
                CHECK (n.beat < 32.0 - 1.0e-6);
                CHECK (n.pitch > 0);
                CHECK (n.pitch < 128);
            }
            CHECK (seen.insert (k).second);
        }
    }
    CHECK (sectionApproaches (s, ComposerLayer::bass)[sectionApproaches (s, ComposerLayer::bass).size() - 1] == "LOCKED WITH THE KICK");

    auto at = [] (const LineIdea& idea, double beat, int pitch)
    {
        return std::any_of (idea.notes.begin(), idea.notes.end(), [&] (const LineNote& n) { return std::abs (n.beat - beat) < 1.0e-6 && n.pitch == pitch; });
    };
    // The echo: each hook note again a sixteenth and two later, the echoes the lane's second voice.
    {
        const auto& g = played["THE LINE ECHOED TWICE, A SIXTEENTH APART"];
        for (const auto& n : g.notes)
            if (! n.harmony && n.beat + 0.5 < 32.0 - 1.0e-6)
            {
                CHECK (at (g, n.beat + 0.25, n.pitch));
                CHECK (at (g, n.beat + 0.5, n.pitch));
            }
    }
    // Each chord pushed a sixteenth early: struck at 7.75, 15.75...
    {
        const auto& g = played["CHORDS RUNG TWO BARS, EACH PUSHED A SIXTEENTH EARLY"];
        std::set<int> starts;
        for (const auto& n : g.notes)
            starts.insert (juce::roundToInt (n.beat * 4.0));
        CHECK (starts == std::set<int> { 0, 31, 63, 95 });
    }
    // The thirteen-eighth figure: a kick on eighth 0, 7, 13, 20...
    {
        const auto& d = played["A THIRTEEN-EIGHTH FIGURE OVER STRAIGHT HATS"];
        CHECK (at (d, 0.0, 36));
        CHECK (at (d, 3.5, 36));
        CHECK (at (d, 6.5, 36));
        CHECK (at (d, 1.5, 38));
        CHECK (! at (d, 4.0, 38));
    }
    // The six-sixteenth kit: the snare every six sixteenths from the fourth.
    {
        const auto& d = played["THE KIT IN SIX-SIXTEENTH CELLS"];
        CHECK (at (d, 0.75, 38));
        CHECK (at (d, 2.25, 38));
        CHECK (at (d, 3.75, 38));
        CHECK (! at (d, 1.0, 38));
    }
    // A crash every five quarters.
    {
        const auto& d = played["A CRASH EVERY FIVE QUARTERS OVER THE BACKBEAT"];
        for (const auto beat : { 0.0, 5.0, 10.0, 15.0, 20.0, 25.0, 30.0 })
            CHECK (at (d, beat, 49));
        CHECK (! at (d, 4.0, 49));
    }
    // The knot: the flat two (B flat over A) on 2-a, 3 and 3-e.
    {
        const auto& b = played["ROOT EIGHTHS, A HALF-STEP SIXTEENTH KNOT"];
        const auto root = std::min_element (b.notes.begin(), b.notes.end(), [] (const LineNote& x, const LineNote& y) { return x.beat < y.beat; })->pitch;
        CHECK (at (b, 1.75, root + 1));
        CHECK (at (b, 2.0, root + 1));
        CHECK (at (b, 2.25, root + 1));
        CHECK (at (b, 2.5, root));
    }
}

TEST_CASE ("0.301.0: round fourteen's verse types, every lane's options a different part", "[sections][types][verse301]")
{
    const ComposerContext c;
    const auto spans = cleanSpans();   // (A minor: Am F C G, a bar each, 8 bars)
    const std::vector<juce::String> names {
                                            "ROOT ON THE BEAT, THE CHORD A HALF STEP UP ON THE E",
                                            "TWO CHORDS A HALF STEP APART IN DOTTED HALVES",
                                            "FIVE-AND-FOUR BURSTS, A HALF-STEP TAIL",
                                            "CHROMATIC CREEP IN A STOP-START CELL",
                                            "STACCATO RIFF OVER A KICK-AND-FLOOR-TOM STOMP",
                                            "TWO HITS AND HALF A BAR OF AIR, A HIGH LINE FALLING OVER A PEDAL",
                                            "FALLING THREE-CHORD CELL IN EIGHTHS, THE BASS WITH HOLES",
                                            "CHROMATIC CLIMB TO THE FIFTH, A SWELLING HIGH TRIAD",
                                            "KICK AND SNARE ONLY, MUTED PENDULUM UNDER A HELD KEYS CHORD",
                                            "ARPEGGIO WITH THE CHANGE PUSHED ON TWO-AND, SIDESTICK BACKBEAT",
                                            "KICK FOLLOWS THE PUSH EVERY OTHER BAR",
                                            "LOUD-SOFT POWER EIGHTHS IN 3+3+2, A MOVING TOP DYAD" };
    const auto verse = sectionTypesFor ("Verse");
    REQUIRE (verse.size() == 235u);
    CHECK (verse[verse.size() - 2].name == "DRONING");
    const auto key = [] (const LineIdea& idea)
    {
        juce::String k;
        for (const auto& n : idea.notes)
            k << n.pitch << "@" << juce::roundToInt (n.beat * 96.0) << "/" << juce::roundToInt (n.length * 96.0) << (n.harmony ? "h" : "") << ";";
        return k;
    };
    for (size_t i = 0; i < names.size(); ++i)
    {
        INFO (names[i]);
        CHECK (verse[221 + i].name == names[i]);
        REQUIRE (sectionTypeCalled (names[i]).has_value());
        ComposerState s;
        applySectionType (s, "Verse", names[i]);
        REQUIRE (s.sectionType == names[i]);
        for (const auto l : composerLayers())
        {
            const auto options = baseSectionApproaches (s, l);
            if (options.isEmpty())
                continue;
            if (l == ComposerLayer::bass)
                CHECK (options[options.size() - 1] == "LOCKED WITH THE KICK");
            const auto choices = composerChoices (l, s, spans, c);
            REQUIRE (choices.size() == (size_t) sectionApproaches (s, l).size());
            std::set<juce::String> seen;
            for (size_t o = 0; o < choices.size(); ++o)
            {
                const auto name = sectionApproaches (s, l)[(int) o];
                INFO (composerLayerName (l) << " " << o << " " << name);
                CHECK (seen.insert (key (choices[o])).second);
                if (name != "OUT" && name != "SILENT")
                    CHECK (! choices[o].notes.empty());
                for (const auto& n : choices[o].notes)
                {
                    CHECK (n.beat < 32.0 - 1.0e-6);
                    CHECK (n.pitch > 0);
                }
            }
        }
    }

        const auto layersOf = [&] (const juce::String& type)
    {
        ComposerState s;
        applySectionType (s, "Verse", type);
        for (const auto l : composerLayers())
            s.lane (l).approach = 0;
        return composeLayers (s, spans, c);
    };
    const auto count = [] (const LineIdea& idea, int note, double from, double to)
    {
        int n = 0;
        for (const auto& x : idea.notes)
            n += (note < 0 || x.pitch == note) && x.beat >= from - 1.0e-6 && x.beat < to - 1.0e-6 ? 1 : 0;
        return n;
    };
    // The bursts: five and four sixteenths, nothing between them.
    {
        const auto l = layersOf (names[2]);
        CHECK (count (l[(size_t) ComposerLayer::guitar], -1, 1.25, 2.25) == 0);
        CHECK (count (l[(size_t) ComposerLayer::drums], 36, 0.0, 1.0) == 4);
    }
    // The stomp: kick and floor tom on every quarter, no snare.
    {
        const auto l = layersOf (names[4]);
        CHECK (count (l[(size_t) ComposerLayer::drums], 36, 0.0, 4.0) == 4);
        CHECK (count (l[(size_t) ComposerLayer::drums], 41, 0.0, 4.0) == 4);
        CHECK (count (l[(size_t) ComposerLayer::drums], 38, 0.0, 32.0) == 0);
    }
    // The falling cell: eight power chords a bar, the root on the first, fourth and seventh eighths.
    {
        const auto l = layersOf (names[6]);
        CHECK (count (l[(size_t) ComposerLayer::guitar], -1, 0.0, 4.0) == 16);
    }
    // Loud-soft: the first eighth louder than the second.
    {
        const auto l = layersOf (names[11]);
        float first = 0.0f, second = 0.0f;
        for (const auto& n : l[(size_t) ComposerLayer::guitar].notes)
        {
            if (std::abs (n.beat) < 1.0e-6) first = n.velocity;
            if (std::abs (n.beat - 0.5) < 1.0e-6) second = n.velocity;
        }
        CHECK (first > second * 1.5f);
    }
}


TEST_CASE ("0.302.0: round fourteen's chorus types, every lane's options a different part", "[sections][types][chorus302]")
{
    const ComposerContext c;
    const auto spans = cleanSpans();   // (A minor: Am F C G, a bar each, 8 bars)
    const std::vector<juce::String> names {
                                            "THREE ROOT HITS, THE FOURTH RUNG HIGH, TWO OFF-BEAT TRIPLES ANSWER",
                                            "CHUG CELLS, A HIGH TREMOLO FOURTH ON FOUR",
                                            "EIGHTH CHORDS, A SOFT SECOND GUITAR ON THE DOTTED GRID",
                                            "SNARE AND CRASH ON EVERY EIGHTH, KICK BURSTS BETWEEN",
                                            "THREE-SIXTEENTH STABS, THEN A CLIMBING EIGHTH TAIL",
                                            "THE BAND IN ON TWO EVERY OTHER BAR, CRASH EIGHTHS ACROSS THE BAR LINE",
                                            "STACCATO EIGHTHS ROUND THE TRITONE OVER KICK AND TOM TOGETHER",
                                            "ROOT EIGHTHS, THEN A FLICKED ARPEGGIO HELD",
                                            "POWER-CHORD PAIRS ON ONE AND THREE, SIDESTICK ON THE E'S AND A'S",
                                            "CRASH EIGHTHS OVER EVERY-EIGHTH KICKS, POWER CHORDS TWO A BAR",
                                            "RUNG ON ONE AND TWO-AND OVER BUSY STRUMS",
                                            "PUSHED CHANGES ON THREE AND FOUR-AND, OPEN-HAT EIGHTHS",
                                            "TWELVE-EIGHT BALLAD, A SECOND GUITAR ROLLING UP" };
    const auto verse = sectionTypesFor ("Chorus");
    REQUIRE (verse.size() == 200u);
    const auto key = [] (const LineIdea& idea)
    {
        juce::String k;
        for (const auto& n : idea.notes)
            k << n.pitch << "@" << juce::roundToInt (n.beat * 96.0) << "/" << juce::roundToInt (n.length * 96.0) << (n.harmony ? "h" : "") << ";";
        return k;
    };
    for (size_t i = 0; i < names.size(); ++i)
    {
        INFO (names[i]);
        CHECK (verse[187 + i].name == names[i]);
        REQUIRE (sectionTypeCalled (names[i]).has_value());
        ComposerState s;
        applySectionType (s, "Chorus", names[i]);
        REQUIRE (s.sectionType == names[i]);
        for (const auto l : composerLayers())
        {
            const auto options = baseSectionApproaches (s, l);
            if (options.isEmpty())
                continue;
            if (l == ComposerLayer::bass)
                CHECK (options[options.size() - 1] == "LOCKED WITH THE KICK");
            const auto choices = composerChoices (l, s, spans, c);
            REQUIRE (choices.size() == (size_t) sectionApproaches (s, l).size());
            std::set<juce::String> seen;
            for (size_t o = 0; o < choices.size(); ++o)
            {
                const auto name = sectionApproaches (s, l)[(int) o];
                INFO (composerLayerName (l) << " " << o << " " << name);
                CHECK (seen.insert (key (choices[o])).second);
                if (name != "OUT" && name != "SILENT")
                    CHECK (! choices[o].notes.empty());
                for (const auto& n : choices[o].notes)
                {
                    CHECK (n.beat < 32.0 - 1.0e-6);
                    CHECK (n.pitch > 0);
                }
            }
        }
    }

            const auto layersOf = [&] (const juce::String& type)
    {
        ComposerState s;
        applySectionType (s, "Chorus", type);
        for (const auto l : composerLayers())
            s.lane (l).approach = 0;
        return composeLayers (s, spans, c);
    };
    const auto count = [] (const LineIdea& idea, int note, double from, double to)
    {
        int n = 0;
        for (const auto& x : idea.notes)
            n += (note < 0 || x.pitch == note) && x.beat >= from - 1.0e-6 && x.beat < to - 1.0e-6 ? 1 : 0;
        return n;
    };
    // The kick never on a beat under the chug cells.
    {
        const auto l = layersOf (names[1]);
        for (int beat = 0; beat < 12; ++beat)
            if (beat % 16 < 12)
                CHECK (count (l[(size_t) ComposerLayer::drums], 36, beat, beat + 0.01) == 0);
    }
    // Kick on every eighth.
    {
        const auto l = layersOf (names[9]);
        CHECK (count (l[(size_t) ComposerLayer::drums], 36, 0.0, 4.0) == 8);
    }
    // The ballad: no kick at all, the acoustic playing.
    {
        const auto l = layersOf (names[7]);
        CHECK (count (l[(size_t) ComposerLayer::drums], 36, 0.0, 32.0) == 0);
        CHECK (! l[(size_t) ComposerLayer::acoustic].notes.empty());
    }
    // Twelve-eight: snares on the triplet grid's fourth place (beat 1 of a 4/4 bar).
    {
        const auto l = layersOf (names[12]);
        CHECK (count (l[(size_t) ComposerLayer::drums], 38, 1.0, 1.01) == 1);
        CHECK (count (l[(size_t) ComposerLayer::drums], 38, 3.0, 3.01) == 1);
    }
}


TEST_CASE ("0.303.0: round fourteen's pre-chorus, post-chorus, bridge and breakdown types, every lane's options a different part", "[sections][types][other303]")
{
    const ComposerContext c;
    const auto spans = cleanSpans();   // (A minor: Am F C G, a bar each, 8 bars)
    const std::vector<std::pair<juce::String, juce::String>> types {
        { "Pre-Chorus", "KICK AND SNARE TAKING SIX SIXTEENTHS IN TURN, CRASH EIGHTHS" },
        { "Pre-Chorus", "SIXTEENTHS CLIMBING A HALF STEP EACH BEAT" },
        { "Pre-Chorus", "DOTTED, QUARTER, EIGHTH, ROUND EVERY THREE BEATS" },
        { "Pre-Chorus", "RUNG CHORDS ON THE THREE-THREE-FOUR-THREE, A HIGH BENT PAIR ON FOUR" },
        { "Pre-Chorus", "VERSE BEAT, MARACA SIXTEENTHS AND HATS JOIN, OFF-BEAT SAW" },
        { "Post-Chorus", "STACCATO EIGHTHS PUSHED INTO EACH BAR, NO KICK ON ONE OR THREE" },
        { "Post-Chorus", "SPARSE TRITONE SINGLE NOTES, BASS OUT" },
        { "Post-Chorus", "FOUR ON THE FLOOR, SNARE AND CLAP, A NEIGHBOUR BASS ON THE ANDS" },
        { "Bridge", "THREE CHORDS ACROSS THE BAR, A RUNG BAR, TWO TREMOLO BARS" },
        { "Bridge", "OCTAVE QUARTERS, THEN SIXTEENTHS CLIMBING BY HALF STEPS" },
        { "Bridge", "LEAPING EIGHTH LINE UNDER A ONE-NOTE TREMOLO" },
        { "Bridge", "TREMOLO SWITCHING BETWEEN TWO NOTES IN SIXES AND FOURS" },
        { "Bridge", "GUITARS OUT: CLEAN HIGH EIGHTHS, BASS PUSHED IN EACH BAR, TOM GROOVE" },
        { "Bridge", "OCTAVE GALLOP WITH A HALF-STEP RUB, THE INTERVAL WIDENING" },
        { "Bridge", "THE BAND CRASHES IN: UNISON CHORDS WITH A PICKUP UNDER, KEYS FALLING BY QUARTERS" },
        { "Bridge", "TWO HITS, A FOUR-AND PUSH, THEN EIGHTHS" },
        { "Bridge", "HIGH ROOT, FIFTH, LOW ROOT CASCADE OVER SWELLING DYAD EIGHTHS" },
        { "Bridge", "FOUR ON THE FLOOR, OPEN HAT ON THE BEAT, CLOSED HATS BETWEEN" },
        { "Bridge", "OCTAVE STRINGS ROCKING ROOT AND FIFTH, A LOW DIP EVERY THIRD" },
        { "Bridge", "HAT PAIRS, OPEN HATS ON THE ANDS, NO KICK OR SNARE, RISING ARPEGGIO" },
        { "Breakdown", "KIT AND PERCUSSION ALONE, THEN THE GUITARS ANSWER" },
        { "Breakdown", "BASS ALONE, A THREE-BAR ROOT-AND-FOURTH CYCLE" },
        { "Breakdown", "THE BAND DROPS TO THE STRING SEESAW" },
        { "Breakdown", "CLEAN ARPEGGIO OVER BASS EIGHTHS, DRUMS OUT" } };
    const auto key = [] (const LineIdea& idea)
    {
        juce::String k;
        for (const auto& n : idea.notes)
            k << n.pitch << "@" << juce::roundToInt (n.beat * 96.0) << "/" << juce::roundToInt (n.length * 96.0) << (n.harmony ? "h" : "") << ";";
        return k;
    };
    for (const auto& [section, name] : types)
    {
        INFO (section << ": " << name);
        bool listed = false;
        for (const auto& t : sectionTypesFor (section))
            listed = listed || t.name == name;
        CHECK (listed);
        REQUIRE (sectionTypeCalled (name).has_value());
        ComposerState s;
        applySectionType (s, section, name);
        REQUIRE (s.sectionType == name);
        for (const auto l : composerLayers())
        {
            const auto options = baseSectionApproaches (s, l);
            if (options.isEmpty())
                continue;
            if (l == ComposerLayer::bass)
                CHECK (options[options.size() - 1] == "LOCKED WITH THE KICK");
            const auto choices = composerChoices (l, s, spans, c);
            REQUIRE (choices.size() == (size_t) sectionApproaches (s, l).size());
            std::set<juce::String> seen;
            for (size_t o = 0; o < choices.size(); ++o)
            {
                const auto option = sectionApproaches (s, l)[(int) o];
                INFO (composerLayerName (l) << " " << o << " " << option);
                CHECK (seen.insert (key (choices[o])).second);
                if (option != "OUT" && option != "SILENT")
                    CHECK (! choices[o].notes.empty());
                for (const auto& n : choices[o].notes)
                {
                    CHECK (n.beat < 32.0 - 1.0e-6);
                    CHECK (n.pitch > 0);
                }
            }
        }
    }
    const auto layersOf = [&] (const juce::String& section, const juce::String& type)
    {
        ComposerState s;
        applySectionType (s, section, type);
        for (const auto l : composerLayers())
            s.lane (l).approach = 0;
        return composeLayers (s, spans, c);
    };
    const auto count = [] (const LineIdea& idea, int note, double from, double to)
    {
        int n = 0;
        for (const auto& x : idea.notes)
            n += (note < 0 || x.pitch == note) && x.beat >= from - 1.0e-6 && x.beat < to - 1.0e-6 ? 1 : 0;
        return n;
    };
    // No kick on 1 or 3 in the pushed staccato post-chorus.
    {
        const auto l = layersOf ("Post-Chorus", "STACCATO EIGHTHS PUSHED INTO EACH BAR, NO KICK ON ONE OR THREE");
        CHECK (count (l[(size_t) ComposerLayer::drums], 36, 0.0, 0.01) == 0);
        CHECK (count (l[(size_t) ComposerLayer::drums], 36, 2.0, 2.01) == 0);
        CHECK (count (l[(size_t) ComposerLayer::drums], 36, 0.0, 4.0) == 6);
    }
    // The bass alone: nothing else plays.
    {
        const auto l = layersOf ("Breakdown", "BASS ALONE, A THREE-BAR ROOT-AND-FOURTH CYCLE");
        CHECK (l[(size_t) ComposerLayer::guitar].notes.empty());
        CHECK (! l[(size_t) ComposerLayer::bass].notes.empty());
    }
    // Hat pairs: no kick after the first bar but the last two.
    {
        const auto l = layersOf ("Bridge", "HAT PAIRS, OPEN HATS ON THE ANDS, NO KICK OR SNARE, RISING ARPEGGIO");
        CHECK (count (l[(size_t) ComposerLayer::drums], 36, 4.0, 24.0) == 0);
        CHECK (count (l[(size_t) ComposerLayer::drums], 38, 0.0, 32.0) == 0);
    }
}

TEST_CASE ("0.304.0: round fourteen's intro and outro types, every lane's options a different part", "[sections][types][bookend304]")
{
    const ComposerContext c;
    const auto spans = cleanSpans();   // (A minor: Am F C G, a bar each, 8 bars)
    const std::vector<std::pair<juce::String, juce::String>> types {
        { "Intro", "HATS ALONE, A BASS FIGURE EVERY TWO BARS, FOURTHS STABS JOIN" },
        { "Intro", "UNISON GROUPS OF TWO, THREE, THREE, FOUR" },
        { "Intro", "HIGH HALF-STEP EIGHTHS ALONE" },
        { "Intro", "DOTTED CRASHES TWO BARS, KICK AND SNARE EIGHTHS TWO BARS" },
        { "Intro", "MUTED DYAD EIGHTHS ALONE, THEN THE KIT AND OFF-BEAT SYNTH" },
        { "Outro", "HATS ALONE, A BASS FIGURE EVERY TWO BARS, FOURTHS STABS JOIN" },
        { "Outro", "THE CALL-AND-ANSWER RIFF STRETCHED TO DOTTED EIGHTHS" },
        { "Outro", "THE KIT IN UNISON WITH A SPARSE RIFF" } };
    const auto key = [] (const LineIdea& idea)
    {
        juce::String k;
        for (const auto& n : idea.notes)
            k << n.pitch << "@" << juce::roundToInt (n.beat * 96.0) << "/" << juce::roundToInt (n.length * 96.0) << (n.harmony ? "h" : "") << ";";
        return k;
    };
    for (const auto& [section, name] : types)
    {
        INFO (section << ": " << name);
        bool listed = false;
        for (const auto& t : sectionTypesFor (section))
            listed = listed || t.name == name;
        CHECK (listed);
        REQUIRE (sectionTypeCalled (name).has_value());
        ComposerState s;
        applySectionType (s, section, name);
        REQUIRE (s.sectionType == name);
        for (const auto l : composerLayers())
        {
            const auto options = baseSectionApproaches (s, l);
            if (options.isEmpty())
                continue;
            if (l == ComposerLayer::bass)
                CHECK (options[options.size() - 1] == "LOCKED WITH THE KICK");
            const auto choices = composerChoices (l, s, spans, c);
            REQUIRE (choices.size() == (size_t) sectionApproaches (s, l).size());
            std::set<juce::String> seen;
            for (size_t o = 0; o < choices.size(); ++o)
            {
                const auto option = sectionApproaches (s, l)[(int) o];
                INFO (composerLayerName (l) << " " << o << " " << option);
                CHECK (seen.insert (key (choices[o])).second);
                if (option != "OUT" && option != "SILENT")
                    CHECK (! choices[o].notes.empty());
                for (const auto& n : choices[o].notes)
                {
                    CHECK (n.beat < 32.0 - 1.0e-6);
                    CHECK (n.pitch > 0);
                }
            }
        }
    }
    // The stretched riff runs across the bar lines: a crash every six sixteenths.
    {
        ComposerState st;
        applySectionType (st, "Outro", "THE CALL-AND-ANSWER RIFF STRETCHED TO DOTTED EIGHTHS");
        for (const auto l : composerLayers())
            st.lane (l).approach = 0;
        const auto l = composeLayers (st, spans, c);
        int crashes = 0;
        for (const auto& n : l[(size_t) ComposerLayer::drums].notes)
            crashes += n.pitch == 49 && n.beat < 6.0 - 1.0e-6 ? 1 : 0;
        CHECK (crashes == 4);
    }
}

TEST_CASE ("0.305.0: round fourteen's transitions", "[sections][transitions][trans305]")
{
    const char* names[] = { "A SIXTEENTH-TRIPLET CHROMATIC FALL ON THREE AND FOUR",
                            "FOUR DOTTED-EIGHTH UNISON HITS",
                            "THE BAND SWELLS ON ONE CHORD IN SIXTEENTHS",
                            "A BAR OF TOM SIXTEENTHS, THE BAND RINGS",
                            "TWO BARS OF SIXTEENTH WALL, A CHORD A BAR",
                            "ONE HIT, THEN A BROKEN SNARE-AND-TOM BAR",
                            "KICK AND SNARE ON EVERY BEAT, THEN SNARE EIGHTHS INTO SIXTEENTHS",
                            "ONE KICK, THEN SNARE AND CLAP ON FOUR",
                            "TWO BARS OUT, THEN A SNARE AND FLOOR-TOM BURST",
                            "HELD CHORD, KICK QUARTERS, A SNARE PICKUP",
                            "TOMS AND KICKS FROM TWO-A OUT OF SILENCE",
                            "A HIT, A BAR AND A HALF OF AIR, SNARE AND TOM ON FOUR",
                            "HAT PICKUP OUT OF SILENCE",
                            "FLOOR-TOM QUARTERS BUILD, STOPPING ON TWO-AND" };
    const auto& list = sectionTransitions();
    REQUIRE (list.size() == 205 + std::size (names));
    for (size_t i = 0; i < std::size (names); ++i)
        CHECK (list[205 + i].name == names[i]);
    const auto with = [] (const juce::String& name)
    {
        ComposerState s;
        s.transition = name;
        s.lane (ComposerLayer::acoustic).on = true;
        return composeLayers (s, cleanSpans(), ComposerContext {});
    };
    const std::array<ComposerLayer, 5> lanes { ComposerLayer::chords, ComposerLayer::bass, ComposerLayer::guitar, ComposerLayer::drums, ComposerLayer::acoustic };
    const auto none = with ({});
    std::set<juce::String> seen;
    for (const auto* name : names)
    {
        INFO (name);
        REQUIRE (sectionTransitionNamed (name).has_value());
        CHECK (transitionGroupOrder().contains (transitionGroupOf (name)));
        const auto all = with (name);
        auto changed = false;
        juce::String k;
        for (const auto l : lanes)
        {
            changed = changed || ! sameNotes (all[(size_t) l], none[(size_t) l]);
            for (const auto& n : all[(size_t) l].notes)
            {
                k << (int) l << ":" << n.pitch << "@" << juce::roundToInt (n.beat * 96.0) << ";";
                CHECK (n.beat + n.length <= 32.0 + 1.0e-6);
                CHECK (n.length > 0.0);
                CHECK (n.pitch > 0);
                if (n.beat < 24.0 - 1.0e-6)
                    CHECK (std::find_if (none[(size_t) l].notes.begin(), none[(size_t) l].notes.end(),
                                         [&n] (const LineNote& o) { return o.beat == n.beat && o.pitch == n.pitch; })
                           != none[(size_t) l].notes.end());
            }
        }
        CHECK (changed);
        CHECK (seen.insert (k).second);
        CHECK (sameNotes (all[(size_t) ComposerLayer::melody], none[(size_t) ComposerLayer::melody]));
    }
}

TEST_CASE ("0.306.0: round fourteen's shared options, under every type", "[sections][types][shared306]")
{
    const ComposerContext c;
    const auto spans = cleanSpans();   // (A minor: Am F C G, a bar each, 8 bars)
    const std::vector<std::pair<ComposerLayer, std::vector<juce::String>>> names {
        { ComposerLayer::guitar, { "EACH NOTE STRUCK TWICE, A SIXTEENTH LINE", "THREE ROOTS AND THE HALF STEP, EVERY BEAT", "ROOT AND OCTAVE, THE OCTAVE SOFT",
                                   "CHROMATIC CLIMB TO THE FIFTH ONLY" } },
        { ComposerLayer::drums, { "FOUR ON THE FLOOR, A TOM ON THREE-AND", "KICK ONE, TWO-A, THREE-E, THREE-AND, TAMBOURINE SIXTEENTHS", "BALLAD BEAT, PEDAL HAT ON ONE-E AND THREE-E",
                                  "KICK ON E-AND-A, CRASH ON EVERY BEAT", "DOTTED CRASHES, THEN KICK AND SNARE TOGETHER IN EIGHTHS", "SNARE AND CRASH EIGHTHS, KICK BURSTS IN THE GAPS",
                                  "KICK ON EVERY EIGHTH BUT ONE AND THREE", "SNARE ON TWO, TWO-A AND THREE-AND, NO FOUR", "KICK ONE, TWO-AND, THREE, CABASA EIGHTHS",
                                  "KICK ON THE PUSH EVERY OTHER BAR, CLOSED HATS" } },
        { ComposerLayer::bass, { "DOTTED ROOT, A SHORT PUSH ON TWO-AND AND FOUR-AND", "ONE NOTE A BAR, PUSHED IN ON FOUR-AND", "NEIGHBOUR BOUNCE ON THE ANDS" } },
        { ComposerLayer::chords, { "PIANO: OCTAVE ROOT ON ONE, THEN DYADS AND OCTAVES IN TURN", "BROKEN CHORD EIGHTHS, THE TOP CLIMBING AT THE END",
                                   "CHORD ROLLED IN OVER THREE SIXTEENTHS, HELD THE BAR", "STACKED FOURTHS STABS IN A TWO-BAR RHYTHM", "FOURTH DYAD HELD ON EVERY QUARTER",
                                   "TOP NOTE HELD ON ONE AND THREE, FIFTH ON THE ANDS" } } };
    ComposerState s;
    applySectionType (s, "Verse", "MACHINE LOOP, BASS RIFF, GUITARS OUT");
    for (const auto& [l, list] : names)
    {
        const auto options = sectionApproaches (s, l);
        const auto choices = composerChoices (l, s, spans, c);
        REQUIRE (choices.size() == (size_t) options.size());
        std::set<juce::String> seen;
        for (const auto& name : list)
        {
            INFO (composerLayerName (l) << ": " << name);
            const auto at = options.indexOf (name);
            REQUIRE (at >= 0);
            const auto& idea = choices[(size_t) at];
            CHECK (! idea.notes.empty());
            juce::String k;
            for (const auto& n : idea.notes)
            {
                k << n.pitch << "@" << juce::roundToInt (n.beat * 96.0) << ";";
                CHECK (n.beat < 32.0 - 1.0e-6);
                CHECK (n.pitch > 0);
                CHECK (n.pitch < 128);
            }
            CHECK (seen.insert (k).second);
        }
    }
    CHECK (sectionApproaches (s, ComposerLayer::bass)[sectionApproaches (s, ComposerLayer::bass).size() - 1] == "LOCKED WITH THE KICK");
}
