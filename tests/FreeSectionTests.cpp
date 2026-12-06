// (0.283.0, the owner: "lets say i know i want to write a chorus and it is going to go 32 bars into the song...i need
// to be able to create a section and drag it wherever i want") The SECTIONS row's blocks anywhere, with gaps: placed
// at a bar, dragged to a bar with their music, dropped on others to push them later; the space left stays empty.

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include "TestHelpers.h"
#include "engine/Studio.h"
#include "ui/ArrangeView.h"
#include "ui/MainView.h"

using namespace pr7s;
using Catch::Matchers::WithinAbs;

namespace
{
    juce::MouseEvent mouseAt (juce::Component& target, juce::Point<float> at, juce::Point<float> downAt)
    {
        const auto now = juce::Time::getCurrentTime();
        return juce::MouseEvent (juce::Desktop::getInstance().getMainMouseSource(), at,
                                 juce::ModifierKeys().withFlags (juce::ModifierKeys::leftButtonModifier), 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
                                 &target, &target, now, downAt, now, 1, at != downAt);
    }

    // A one-note part over a block (its pitch tells it apart).
    void fill (Studio& studio, int track, int block, int pitch)
    {
        const auto place = *studio.getSongSectionPlace (block);
        Part part;
        part.start = place.start;
        part.length = place.end - place.start;
        part.notes = { { 0.0, 1.0, pitch, 0.8f } };
        studio.addPart (track, part);
    }

    int pitchAt (const Studio& studio, int track, double beat)
    {
        for (const auto& p : studio.getProject().findTrack (track)->parts)
            if (std::abs (p.start - beat) < 1.0e-6 && ! p.notes.empty())
                return p.notes.front().pitch;
        return -1;
    }

    std::vector<std::pair<juce::String, int>> layout (const Studio& studio)
    {
        std::vector<std::pair<juce::String, int>> out;
        for (const auto& b : studio.getSongSections().blocks)
            out.push_back ({ b.name, b.firstBar });
        return out;
    }
}

TEST_CASE ("0.283.0: a chorus placed 32 bars in, the bars before it left empty", "[freesections]")
{
    Studio studio (false);
    CHECK (studio.placeSongSection ("Chorus", 8, 32) == 0);
    REQUIRE (studio.getSongSections().blocks.size() == 1);
    CHECK (studio.getSongSections().blocks[0].firstBar == 32);
    CHECK (studio.getSongSections().totalBars() == 40);
    const auto place = studio.getSongSectionPlace (0);
    REQUIRE (place.has_value());
    CHECK_THAT (place->start, WithinAbs (128.0, 1.0e-9));

    // A verse before it in the gap: nothing moves.
    CHECK (studio.placeSongSection ("Verse", 8, 8) == 0);
    CHECK (layout (studio) == std::vector<std::pair<juce::String, int>> { { "Verse", 8 }, { "Chorus", 32 } });

    // An intro dropped where it'd run into the verse: the verse pushed just as far as needed, the chorus (far
    // enough away) left where it is.
    CHECK (studio.placeSongSection ("Intro", 12, 0) == 0);
    CHECK (layout (studio) == std::vector<std::pair<juce::String, int>> { { "Intro", 0 }, { "Verse", 12 }, { "Chorus", 32 } });

    // Undo puts it back.
    studio.undo();
    CHECK (layout (studio) == std::vector<std::pair<juce::String, int>> { { "Verse", 8 }, { "Chorus", 32 } });
}

TEST_CASE ("0.283.0: a block dragged anywhere takes its music, the space left stays empty", "[freesections]")
{
    Studio studio (false);
    const auto track = studio.getProject().tracks[0].id;
    studio.appendSongSection ("Intro", 4);
    studio.appendSongSection ("Verse", 8);
    studio.appendSongSection ("Chorus", 8);
    fill (studio, track, 0, 60);
    fill (studio, track, 1, 62);
    fill (studio, track, 2, 64);
    studio.addPositionMarker (12 * 4.0 + 4.0, "Hook");   // (inside the chorus)
    {
        Part loose;   // music in no block: after the row
        loose.start = 30 * 4.0;
        loose.length = 4.0;
        loose.notes = { { 0.0, 1.0, 70, 0.8f } };
        studio.addPart (track, loose);
    }

    // The chorus to bar 40: its music and marker go with it, bars 12-20 left empty, the rest where it was.
    REQUIRE (studio.moveSongSectionTo (2, 40));
    CHECK (layout (studio) == std::vector<std::pair<juce::String, int>> { { "Intro", 0 }, { "Verse", 4 }, { "Chorus", 40 } });
    CHECK (pitchAt (studio, track, 160.0) == 64);
    CHECK (pitchAt (studio, track, 48.0) == -1);
    CHECK (pitchAt (studio, track, 16.0) == 62);
    CHECK (pitchAt (studio, track, 120.0) == 70);   // (in a gap before where it landed: stays)
    const auto& markers = studio.getProject().markerTrack.markers;
    REQUIRE (markers.size() == 1);
    CHECK_THAT (markers[0].start, WithinAbs (164.0, 1.0e-9));

    // The intro dropped into the verse's first half: in front of it, the verse and what follows pushed 4 bars.
    REQUIRE (studio.moveSongSectionTo (0, 5));
    CHECK (layout (studio) == std::vector<std::pair<juce::String, int>> { { "Intro", 4 }, { "Verse", 8 }, { "Chorus", 40 } });
    CHECK (pitchAt (studio, track, 16.0) == 60);
    CHECK (pitchAt (studio, track, 32.0) == 62);
    CHECK (pitchAt (studio, track, 160.0) == 64);   // (far enough away: not pushed)
    CHECK (pitchAt (studio, track, 120.0) == 70);

    // Removed: its music goes, the gap stays.
    REQUIRE (studio.removeSongSection (1));
    CHECK (layout (studio) == std::vector<std::pair<juce::String, int>> { { "Intro", 4 }, { "Chorus", 40 } });
    CHECK (pitchAt (studio, track, 32.0) == -1);
}

TEST_CASE ("0.283.0: a block made longer pushes only what it runs into; shorter leaves a gap", "[freesections]")
{
    Studio studio (false);
    studio.placeSongSection ("Verse", 8, 0);
    studio.placeSongSection ("Chorus", 8, 12);
    REQUIRE (studio.setSongSectionBars (0, 10));   // (fits in the gap)
    CHECK (layout (studio) == std::vector<std::pair<juce::String, int>> { { "Verse", 0 }, { "Chorus", 12 } });
    REQUIRE (studio.setSongSectionBars (0, 16));
    CHECK (layout (studio) == std::vector<std::pair<juce::String, int>> { { "Verse", 0 }, { "Chorus", 16 } });
    REQUIRE (studio.setSongSectionBars (0, 4));
    CHECK (layout (studio) == std::vector<std::pair<juce::String, int>> { { "Verse", 0 }, { "Chorus", 16 } });
}

TEST_CASE ("0.283.0: places saved with the song; an older song's blocks end to end", "[freesections]")
{
    Studio studio (false);
    studio.placeSongSection ("Chorus", 8, 32);
    studio.placeSongSection ("Intro", 4, 2);
    const auto xml = studio.getProject().songSections.toXml();
    const auto back = SongSections::fromXml (*xml);
    REQUIRE (back.blocks.size() == 2);
    CHECK (back.blocks[0].firstBar == 2);
    CHECK (back.blocks[1].firstBar == 32);

    juce::XmlElement old ("SongSections");
    for (const auto& [name, bars] : { std::pair<const char*, int> { "Intro", 4 }, { "Verse", 8 } })
    {
        auto* e = old.createNewChildElement ("Section");
        e->setAttribute ("name", name);
        e->setAttribute ("bars", bars);
    }
    const auto older = SongSections::fromXml (old);
    REQUIRE (older.blocks.size() == 2);
    CHECK (older.blocks[0].firstBar == 0);
    CHECK (older.blocks[1].firstBar == 4);
}

TEST_CASE ("0.283.0: dragging a block on the row lands it on the bar under the mouse", "[freesections]")
{
    Studio studio (false);
    studio.appendSongSection ("Intro", 4);
    studio.appendSongSection ("Chorus", 8);
    MainView view (studio);
    view.setSize (1600, 900);
    studio.dispatchPendingMessages();
    auto& arrange = view.getArrangeView();
    const auto chorus = arrange.getSectionBounds (1);
    REQUIRE_FALSE (chorus.isEmpty());
    // Grabbed at its first bar's middle, dropped 6 bars later.
    const auto barWidth = (arrange.getSectionBounds (0).getWidth() + 2.0f) / 4.0f;
    const auto from = juce::Point<float> (chorus.getX() + barWidth * 0.5f, chorus.getCentreY());
    const auto to = from.translated (barWidth * 6.0f, 0.0f);
    arrange.mouseDown (mouseAt (arrange, from, from));
    arrange.mouseDrag (mouseAt (arrange, to, from));
    CHECK (arrange.getSectionDragTarget() == 10);
    CHECK (arrange.getSectionBounds (1).getX() > chorus.getX() + barWidth * 5.0f);   // (drawn where it'd land)
    arrange.mouseUp (mouseAt (arrange, to, from));
    CHECK (layout (studio) == std::vector<std::pair<juce::String, int>> { { "Intro", 0 }, { "Chorus", 10 } });
    CHECK (arrange.getSelectedSection() == 1);
}

TEST_CASE ("0.284.0: a block's left edge moved: its window over the song, the music left where it is", "[freesections]")
{
    Studio studio (false);
    const auto track = studio.getProject().tracks[0].id;
    studio.placeSongSection ("Verse", 4, 0);
    studio.placeSongSection ("Chorus", 8, 12);
    fill (studio, track, 1, 64);

    // Earlier: it takes in the bars before it, ends where it did; its music doesn't move.
    REQUIRE (studio.setSongSectionStart (1, 8));
    CHECK (layout (studio) == std::vector<std::pair<juce::String, int>> { { "Verse", 0 }, { "Chorus", 8 } });
    CHECK (studio.getSongSections().blocks[1].bars == 12);
    CHECK (pitchAt (studio, track, 48.0) == 64);
    // Never past the block before.
    REQUIRE (studio.setSongSectionStart (1, 2));
    CHECK (studio.getSongSections().blocks[1].firstBar == 4);
    CHECK (studio.getSongSections().blocks[1].bars == 16);
    // Later: a gap in front of it, at least a bar left.
    REQUIRE (studio.setSongSectionStart (1, 30));
    CHECK (studio.getSongSections().blocks[1].firstBar == 19);
    CHECK (studio.getSongSections().blocks[1].bars == 1);
    CHECK (pitchAt (studio, track, 48.0) == 64);
    studio.undo();
    CHECK (studio.getSongSections().blocks[1].firstBar == 4);
}

TEST_CASE ("0.284.0: a block's edges dragged on the row", "[freesections]")
{
    Studio studio (false);
    studio.placeSongSection ("Intro", 4, 0);
    studio.placeSongSection ("Chorus", 8, 8);
    MainView view (studio);
    view.setSize (1600, 900);
    studio.dispatchPendingMessages();
    auto& arrange = view.getArrangeView();
    const auto barWidth = (arrange.getSectionBounds (0).getWidth() + 2.0f) / 4.0f;
    REQUIRE (barWidth > 8.0f);

    // The intro's right edge 6 bars on: 10 bars long; (0.311.0) the chorus gives up its first bars, nothing pushed.
    auto intro = arrange.getSectionBounds (0);
    auto atStart = false;
    auto from = juce::Point<float> (intro.getRight(), intro.getCentreY());
    CHECK (arrange.sectionEdgeAt (from, atStart) == 0);
    CHECK_FALSE (atStart);
    auto to = from.translated (barWidth * 6.0f, 0.0f);
    arrange.mouseDown (mouseAt (arrange, from, from));
    arrange.mouseDrag (mouseAt (arrange, to, from));
    CHECK (arrange.getSectionBounds (0).getWidth() > intro.getWidth() + barWidth * 5.0f);   // (drawn as it'd be)
    CHECK (arrange.getSectionBounds (1).getX() > arrange.getSectionBounds (0).getRight() - 2.0f);
    arrange.mouseUp (mouseAt (arrange, to, from));
    CHECK (studio.getSongSections().blocks[0].bars == 10);
    CHECK (layout (studio) == std::vector<std::pair<juce::String, int>> { { "Intro", 0 }, { "Chorus", 10 } });
    CHECK (studio.getSongSections().blocks[1].bars == 6);

    // The chorus's left edge 3 bars on: it starts at bar 13, ends at 16 as before.
    const auto chorus = arrange.getSectionBounds (1);
    from = { chorus.getX(), chorus.getCentreY() };
    CHECK (arrange.sectionEdgeAt (from, atStart) == 1);
    CHECK (atStart);
    to = from.translated (barWidth * 3.0f, 0.0f);
    arrange.mouseDown (mouseAt (arrange, from, from));
    arrange.mouseDrag (mouseAt (arrange, to, from));
    arrange.mouseUp (mouseAt (arrange, to, from));
    CHECK (layout (studio) == std::vector<std::pair<juce::String, int>> { { "Intro", 0 }, { "Chorus", 13 } });
    CHECK (studio.getSongSections().blocks[1].bars == 3);
}

TEST_CASE ("0.311.0: a block's edge moves only its window, as the reference DAW's events", "[freesections][edges311]")
{
    Studio studio (false);
    const auto track = studio.getProject().tracks[0].id;
    studio.placeSongSection ("Verse", 8, 0);
    studio.placeSongSection ("Chorus", 8, 8);
    studio.placeSongSection ("Bridge", 4, 20);
    fill (studio, track, 1, 64);
    const auto& blocks = studio.getSongSections().blocks;

    // The verse's end 3 bars on: the chorus gives up its first 3 bars, ends where it did; its music stays put.
    REQUIRE (studio.moveSongSectionEdge (0, false, 3));
    CHECK (layout (studio) == std::vector<std::pair<juce::String, int>> { { "Verse", 0 }, { "Chorus", 11 }, { "Bridge", 20 } });
    CHECK (blocks[0].bars == 11);
    CHECK (blocks[1].bars == 5);
    CHECK (pitchAt (studio, track, 32.0) == 64);
    // Never past the chorus's last bar.
    REQUIRE (studio.moveSongSectionEdge (0, false, 40));
    CHECK (blocks[0].bars == 15);
    CHECK (blocks[1].firstBar == 15);
    CHECK (blocks[1].bars == 1);
    // The chorus's end into the gap: nothing pushed (the bridge stays at 20).
    REQUIRE (studio.moveSongSectionEdge (1, false, 3));
    CHECK (blocks[1].bars == 4);
    CHECK (blocks[2].firstBar == 20);
    // The bridge's start back into the chorus: the chorus's end gives way.
    REQUIRE (studio.moveSongSectionEdge (2, true, -3));
    CHECK (blocks[2].firstBar == 17);
    CHECK (blocks[2].bars == 7);
    CHECK (blocks[1].firstBar + blocks[1].bars == 17);
    CHECK (pitchAt (studio, track, 32.0) == 64);

    studio.undo();
    CHECK (blocks[2].firstBar == 20);
}

TEST_CASE ("0.311.0: linked copies' edges move together; a block run into leaves its link", "[freesections][edges311]")
{
    Studio studio (false);
    studio.appendSongSection ("Verse", 4);
    studio.appendSongSection ("Chorus", 4);
    studio.appendSongSection ("Verse", 4);   // (a linked copy)
    studio.appendSongSection ("Chorus", 4);
    const auto& blocks = studio.getSongSections().blocks;
    REQUIRE (blocks[0].link > 0);
    REQUIRE (blocks[0].link == blocks[2].link);
    REQUIRE (blocks[1].link == blocks[3].link);

    // Both verses' ends a bar on: both choruses give up a bar and leave their link (one left alone leaves it too).
    REQUIRE (studio.moveSongSectionEdge (0, false, 1));
    CHECK (blocks[0].bars == 5);
    CHECK (blocks[2].bars == 5);
    CHECK (blocks[1].firstBar == 5);
    CHECK (blocks[3].firstBar == 13);
    CHECK (blocks[1].link == 0);
    CHECK (blocks[3].link == 0);
    CHECK (blocks[0].link == blocks[2].link);
}

TEST_CASE ("0.311.0: an edge grabbed from just outside its block, in a gap", "[freesections][edges311]")
{
    Studio studio (false);
    studio.placeSongSection ("Verse", 4, 0);
    studio.placeSongSection ("Chorus", 4, 8);
    MainView view (studio);
    view.setSize (1600, 900);
    studio.dispatchPendingMessages();
    auto& arrange = view.getArrangeView();
    const auto barWidth = (arrange.getSectionBounds (0).getWidth() + 2.0f) / 4.0f;
    const auto verse = arrange.getSectionBounds (0);
    const auto from = juce::Point<float> (verse.getRight() + 5.0f, verse.getCentreY());
    auto atStart = true;
    CHECK (arrange.sectionEdgeAt (from, atStart) == 0);
    CHECK_FALSE (atStart);
    const auto to = from.translated (barWidth * 2.0f, 0.0f);
    arrange.mouseDown (mouseAt (arrange, from, from));
    arrange.mouseDrag (mouseAt (arrange, to, from));
    arrange.mouseUp (mouseAt (arrange, to, from));
    CHECK (studio.getSongSections().blocks[0].bars == 6);
    CHECK (studio.getSongSections().blocks[1].firstBar == 8);
}

TEST_CASE ("0.285.0: a block's right edge moved in keeps its music in the song", "[freesections]")
{
    Studio studio (false);
    const auto track = studio.getProject().tracks[0].id;
    studio.placeSongSection ("Verse", 8, 0);
    studio.placeSongSection ("Chorus", 8, 12);
    {
        Part late;   // in the verse's last bars
        late.start = 6 * 4.0;
        late.length = 4.0;
        late.notes = { { 0.0, 1.0, 66, 0.8f } };
        studio.addPart (track, late);
    }
    fill (studio, track, 1, 64);

    // Shorter: the block ends at bar 4, its music past there stays where it was; the chorus doesn't move.
    REQUIRE (studio.setSongSectionEnd (0, 4));
    CHECK (studio.getSongSections().blocks[0].bars == 4);
    CHECK (layout (studio) == std::vector<std::pair<juce::String, int>> { { "Verse", 0 }, { "Chorus", 12 } });
    CHECK (pitchAt (studio, track, 24.0) == 66);
    CHECK (pitchAt (studio, track, 48.0) == 64);

    // Longer again: it takes the bars back in, music and all.
    REQUIRE (studio.setSongSectionEnd (0, 8));
    CHECK (studio.getSongSections().blocks[0].bars == 8);
    CHECK (pitchAt (studio, track, 24.0) == 66);
    CHECK (layout (studio) == std::vector<std::pair<juce::String, int>> { { "Verse", 0 }, { "Chorus", 12 } });

    // Past the chorus: it pushes it, as the length always did.
    REQUIRE (studio.setSongSectionEnd (0, 16));
    CHECK (layout (studio) == std::vector<std::pair<juce::String, int>> { { "Verse", 0 }, { "Chorus", 16 } });
    CHECK (pitchAt (studio, track, 64.0) == 64);
    CHECK (pitchAt (studio, track, 24.0) == 66);

    studio.undo();
    CHECK (layout (studio) == std::vector<std::pair<juce::String, int>> { { "Verse", 0 }, { "Chorus", 12 } });
}

namespace
{
    // A one-bar part a bar over a block, pitch first + bar.
    void barByBar (Studio& studio, int track, int block, int first)
    {
        const auto place = *studio.getSongSectionPlace (block);
        for (int bar = 0; bar * 4.0 < place.end - place.start - 1.0e-6; ++bar)
        {
            Part part;
            part.start = place.start + bar * 4.0;
            part.length = 4.0;
            part.notes = { { 0.0, 1.0, first + bar, 0.8f } };
            studio.addPart (track, part);
        }
    }
}

TEST_CASE ("0.286.0: a block made shorter keeps the bars chosen, moved to its start", "[freesections][keepbars]")
{
    Studio studio (false);
    const auto track = studio.getProject().tracks[0].id;
    studio.placeSongSection ("Verse", 8, 0);
    studio.placeSongSection ("Chorus", 8, 8);
    barByBar (studio, track, 0, 60);   // 60..67, a bar each
    fill (studio, track, 1, 80);

    // 8 bars down to 4, keeping bars 4-7 (three bars in): they're the block now, the rest of its music gone.
    REQUIRE (studio.setSongSectionBars (0, 4, 3));
    CHECK (studio.getSongSections().blocks[0].bars == 4);
    CHECK (layout (studio) == std::vector<std::pair<juce::String, int>> { { "Verse", 0 }, { "Chorus", 8 } });   // (a gap left, as shorter always did)
    for (int bar = 0; bar < 4; ++bar)
        CHECK (pitchAt (studio, track, bar * 4.0) == 63 + bar);
    for (int bar = 4; bar < 8; ++bar)
        CHECK (pitchAt (studio, track, bar * 4.0) == -1);
    CHECK (pitchAt (studio, track, 32.0) == 80);
    auto notes = 0;
    for (const auto& p : studio.getProject().findTrack (track)->parts)
        notes += (int) p.notes.size();
    CHECK (notes == 5);

    studio.undo();
    CHECK (studio.getSongSections().blocks[0].bars == 8);
    for (int bar = 0; bar < 8; ++bar)
        CHECK (pitchAt (studio, track, bar * 4.0) == 60 + bar);

    // Past the end, it keeps the last bars it can.
    REQUIRE (studio.setSongSectionBars (0, 4, 99));
    CHECK (pitchAt (studio, track, 0.0) == 64);
    CHECK (pitchAt (studio, track, 12.0) == 67);
}

TEST_CASE ("0.286.0: the bars to keep chosen on the row, like a cycle range", "[freesections][keepbars]")
{
    Studio studio (false);
    const auto track = studio.getProject().tracks[0].id;
    studio.placeSongSection ("Verse", 8, 0);
    studio.placeSongSection ("Chorus", 8, 8);
    barByBar (studio, track, 0, 60);
    MainView view (studio);
    view.setSize (1600, 900);
    studio.dispatchPendingMessages();
    auto& arrange = view.getArrangeView();
    const auto barWidth = (arrange.getSectionBounds (0).getWidth() + 2.0f) / 8.0f;
    REQUIRE (barWidth > 8.0f);

    // Longer: at once, nothing to choose.
    arrange.chooseSectionBars (1, 12);
    CHECK_FALSE (arrange.isChoosingKeep());
    CHECK (studio.getSongSections().blocks[1].bars == 12);

    // Shorter: the window over its first 4 bars, the keys shown, nothing changed yet.
    arrange.chooseSectionBars (0, 4);
    REQUIRE (arrange.isChoosingKeep());
    CHECK (arrange.getKeepFrom() == 0);
    CHECK (arrange.getKeepKey().isVisible());
    CHECK (studio.getSongSections().blocks[0].bars == 8);
    const auto window = arrange.getKeepWindow();
    CHECK_THAT (window.getWidth(), WithinAbs (barWidth * 4.0f, 3.0f));

    // Dragged 2 bars on: bars 3-6 kept.
    const auto from = juce::Point<float> (window.getX() + barWidth * 0.5f, window.getCentreY());
    const auto to = from.translated (barWidth * 2.0f, 0.0f);
    arrange.mouseDown (mouseAt (arrange, from, from));
    arrange.mouseDrag (mouseAt (arrange, to, from));
    arrange.mouseUp (mouseAt (arrange, to, from));
    CHECK (arrange.getKeepFrom() == 2);
    CHECK (studio.getSongSections().blocks[0].bars == 8);
    arrange.setKeepFrom (9);   // (never past the block's end)
    CHECK (arrange.getKeepFrom() == 4);
    arrange.setKeepFrom (2);
    arrange.getKeepKey().onClick();
    CHECK_FALSE (arrange.isChoosingKeep());
    CHECK_FALSE (arrange.getKeepKey().isVisible());
    CHECK (studio.getSongSections().blocks[0].bars == 4);
    for (int bar = 0; bar < 4; ++bar)
        CHECK (pitchAt (studio, track, bar * 4.0) == 62 + bar);

    // CANCEL leaves it as it was.
    studio.undo();
    arrange.chooseSectionBars (0, 2);
    REQUIRE (arrange.isChoosingKeep());
    arrange.getKeepCancelKey().onClick();
    CHECK_FALSE (arrange.isChoosingKeep());
    CHECK (studio.getSongSections().blocks[0].bars == 8);

    // A double-click in the window keeps it too.
    arrange.chooseSectionBars (0, 2);
    arrange.setKeepFrom (6);
    const auto last = arrange.getKeepWindow().getCentre();
    arrange.mouseDown (mouseAt (arrange, last, last));
    arrange.mouseUp (mouseAt (arrange, last, last));
    arrange.mouseDoubleClick (mouseAt (arrange, last, last));
    CHECK (studio.getSongSections().blocks[0].bars == 2);
    CHECK (pitchAt (studio, track, 0.0) == 66);
    CHECK (pitchAt (studio, track, 4.0) == 67);
}

TEST_CASE ("0.321.0: a block dragged onto music no block covers replaces it, never lies over it", "[freesections][nostack]")
{
    for (const auto arrangeOnly : { false, true })
    {
        Studio studio (false);
        const auto track = studio.getProject().tracks[0].id;
        studio.appendSongSection ("Verse", 4);
        fill (studio, track, 0, 62);
        {
            Part loose;   // music in no block: bars 8-16, a note every bar
            loose.start = 8 * 4.0;
            loose.length = 8 * 4.0;
            for (int b = 0; b < 8; ++b)
                loose.notes.push_back ({ b * 4.0, 1.0, 70, 0.8f });
            studio.addPart (track, loose);
        }
        if (arrangeOnly)
            studio.setArrangeOnly (true);

        // The verse dragged to bar 10: bars 10-14 are the verse's alone, the loose music either side stays.
        REQUIRE (studio.moveSongSectionTo (0, 10));
        CHECK (layout (studio) == std::vector<std::pair<juce::String, int>> { { "Verse", 10 } });
        std::vector<std::pair<double, int>> heard;   // every note in the song: its beat and pitch
        for (const auto& p : studio.getProject().findTrack (track)->parts)
            for (const auto& n : p.notes)
                heard.push_back ({ p.start + n.start, n.pitch });
        std::sort (heard.begin(), heard.end());
        CHECK (heard == std::vector<std::pair<double, int>> { { 32.0, 70 }, { 36.0, 70 }, { 40.0, 62 }, { 56.0, 70 }, { 60.0, 70 } });

        // Nothing on top of anything: no two parts on the track cover the same beat.
        auto parts = studio.getProject().findTrack (track)->parts;
        std::sort (parts.begin(), parts.end(), [] (const Part& a, const Part& b) { return a.start < b.start; });
        for (size_t i = 1; i < parts.size(); ++i)
            CHECK (parts[i].start >= parts[i - 1].end() - 1.0e-6);
    }
}
