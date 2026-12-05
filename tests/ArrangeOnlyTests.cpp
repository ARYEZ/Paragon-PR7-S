// (0.320.0, the owner: "add a section over a piece of music ... all it does is work like the arranger ... drag that
// chorus or verse to different parts of the song, duplicate it ... I don't have to have the chords affected" and
// "change the key of a song and say do not change the chords") ARRANGE ONLY: the SECTIONS row's blocks are labels
// over the music; the key changed without moving the chords or the notes.

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include "engine/Studio.h"
#include "engine/KeyCheck.h"
#include "ui/TrackList.h"

using namespace pr7s;
using Catch::Matchers::WithinAbs;

namespace
{
    Chord chord (int root, Chord::Type type = Chord::Type::major) { return { root, type, Chord::Tension::none, -1 }; }

    // 16 bars of music already written (a note a bar, pitch 60 + bar) and a chord a bar (C F G Am over and over),
    // then ARRANGE ONLY switched on.
    struct Song
    {
        Studio studio { false };
        int keys = 0;
        Song()
        {
            keys = studio.addTrack (Instrument {});
            studio.renameTrack (keys, "Keys");
            Part part;
            part.length = 64.0;
            for (int bar = 0; bar < 16; ++bar)
                part.notes.push_back ({ bar * 4.0, 1.0, 60 + bar, 0.8f });
            studio.addPart (keys, part);
            std::vector<ChordEvent> chords;
            const int roots[] = { 0, 5, 7, 9 };
            for (int bar = 0; bar < 16; ++bar)
                chords.push_back ({ bar * 4.0, chord (roots[bar % 4], bar % 4 == 3 ? Chord::Type::minor : Chord::Type::major) });
            studio.setChordEvents (chords);
            studio.setChordTrackKey (0.0, Key::fromPitchClass (0, false));
            studio.setArrangeOnly (true);
        }
        std::vector<std::pair<double, int>> notes() const
        {
            std::vector<std::pair<double, int>> out;
            for (const auto& p : studio.getProject().findTrack (keys)->parts)
                for (const auto& n : p.notes)
                    if (! n.muted)
                        out.push_back ({ p.start + n.start, n.pitch });
            std::sort (out.begin(), out.end());
            return out;
        }
        std::vector<std::pair<double, int>> chords() const
        {
            std::vector<std::pair<double, int>> out;
            for (const auto& e : studio.getChordTrack().events)
                out.push_back ({ e.beat, e.chord.root });
            return out;
        }
    };
}

TEST_CASE ("0.320.0: arrange only: a block put over music moves nothing", "[arrangeonly]")
{
    Song song;
    const auto notes = song.notes();
    const auto chords = song.chords();
    CHECK (song.studio.isArrangeOnly());
    CHECK (song.studio.placeSongSection ("Verse", 4, 0) == 0);
    CHECK (song.studio.placeSongSection ("Chorus", 4, 4) == 1);
    // Dropped on the chorus: after it, nothing pushed.
    CHECK (song.studio.placeSongSection ("Bridge", 8, 6) == 2);
    const auto& blocks = song.studio.getSongSections().blocks;
    REQUIRE (blocks.size() == 3);
    CHECK (blocks[2].firstBar == 8);
    CHECK (blocks[2].bars == 8);
    CHECK (song.notes() == notes);
    CHECK (song.chords() == chords);

    // Longer and shorter: only its end moves; the music stays.
    CHECK (song.studio.setSongSectionBars (0, 2));
    CHECK (song.studio.getSongSections().blocks[0].bars == 2);
    CHECK (song.studio.getSongSections().blocks[1].firstBar == 4);
    CHECK (song.notes() == notes);

    // Deleted: only the label goes.
    CHECK (song.studio.removeSongSection (0));
    CHECK (song.studio.getSongSections().blocks.size() == 2);
    CHECK (song.notes() == notes);
    CHECK (song.chords() == chords);
}

TEST_CASE ("0.320.0: arrange only: a block dragged or duplicated takes its music and chords with it", "[arrangeonly]")
{
    Song song;
    REQUIRE (song.studio.placeSongSection ("Chorus", 4, 4) == 0);   // bars 4-7: pitches 64-67, chords C F G Am
    REQUIRE (song.studio.duplicateSongSection (0, false));
    const auto& blocks = song.studio.getSongSections().blocks;
    REQUIRE (blocks.size() == 2);
    const auto copyAt = blocks[1].firstBar * 4.0;
    auto has = [&] (double beat, int pitch)
    {
        for (const auto& [b, p] : song.notes())
            if (std::abs (b - beat) < 1.0e-6 && p == pitch)
                return true;
        return false;
    };
    // The copy plays the chorus's notes.
    CHECK (has (copyAt, 64));
    CHECK (has (copyAt + 12.0, 67));
}

TEST_CASE ("0.320.0: arrange only: changed chords don't rewrite the music, types and builds are refused", "[arrangeonly]")
{
    Song song;
    REQUIRE (song.studio.placeSongSection ("Verse", 4, 0) == 0);
    const auto notes = song.notes();
    auto events = song.studio.getChordTrack().events;
    events[0].chord = chord (2, Chord::Type::minor);
    song.studio.setChordEvents (events);
    CHECK (song.notes() == notes);
    CHECK_FALSE (song.studio.setSongSectionType (0, "DRONING"));
    CHECK (song.studio.getSongSections().blocks[0].type.isEmpty());
    CHECK_FALSE (song.studio.setSongSectionTransition (0, "STOP"));
    CHECK_FALSE (song.studio.rollSongSection (0, 7));
    CHECK (song.notes() == notes);
}

TEST_CASE ("0.320.0: the key changed without moving the chords or the notes", "[arrangeonly][songkey]")
{
    Song song;
    REQUIRE (song.studio.placeSongSection ("Verse", 8, 0) == 0);
    const auto notes = song.notes();
    const auto chords = song.chords();
    const auto d = Key::fromPitchClass (2, false);
    song.studio.setSongKey (d, false);
    CHECK (song.studio.getSongKey().pitchClass() == 2);
    CHECK (song.studio.chordTrackKeyAt (0.0).pitchClass() == 2);
    CHECK (song.notes() == notes);
    CHECK (song.chords() == chords);
    // Undo puts the key back.
    song.studio.undo();
    CHECK (song.studio.getSongKey().pitchClass() == 0);

    // And the usual way still moves them.
    song.studio.setSongKey (d, true);
    CHECK (song.notes() != notes);
    CHECK (song.chords() != chords);
}

TEST_CASE ("0.320.0: arrange only is saved with the song, off for new songs", "[arrangeonly]")
{
    {
        Studio fresh (false);
        CHECK_FALSE (fresh.isArrangeOnly());
    }
    Song song;
    REQUIRE (song.studio.placeSongSection ("Verse", 4, 0) == 0);
    const auto xml = song.studio.getProject().toXml();
    REQUIRE (xml != nullptr);
    const auto back = Project::fromXml (*xml);
    REQUIRE (back.has_value());
    CHECK (back->songSections.arrangeOnly);
    song.studio.setArrangeOnly (false);
    const auto off = Project::fromXml (*song.studio.getProject().toXml());
    REQUIRE (off.has_value());
    CHECK_FALSE (off->songSections.arrangeOnly);
}

TEST_CASE ("0.320.0: tracks imported from another song turn arrange only on", "[arrangeonly][trackimport]")
{
    Studio studio (false);
    CHECK_FALSE (studio.isArrangeOnly());
    Studio::ImportSource source;
    Track lead;
    lead.id = 1;
    lead.kind = Track::Kind::instrument;
    lead.name = "Lead";
    Part part;
    part.length = 8.0;
    part.notes.push_back ({ 0.0, 1.0, 60, 0.8f });
    lead.parts.push_back (part);
    source.project.tracks.clear();
    source.project.tracks.push_back (lead);
    juce::String report;
    REQUIRE (studio.importTracks (source, { { 1, 0 } }, {}, report));
    CHECK (studio.isArrangeOnly());
}

TEST_CASE ("0.320.0: the ARRANGE ONLY key shows at the track list's usual width and switches it", "[arrangeonly][ui]")
{
    Song song;
    song.studio.setArrangeOnly (false);
    REQUIRE (song.studio.placeSongSection ("Verse", 4, 0) == 0);
    Timeline timeline;
    TrackList list (song.studio, timeline);
    list.setSize (300, 800);
    song.studio.dispatchPendingMessages();
    auto* arrange = list.getArrangeOnlyButton();
    REQUIRE (arrange != nullptr);
    CHECK (arrange->isVisible());
    CHECK (arrange->getButtonText() == "ARRANGE");
    REQUIRE (arrange->onClick != nullptr);
    arrange->onClick();
    CHECK (song.studio.isArrangeOnly());
    list.setSize (600, 800);
    CHECK (arrange->getButtonText() == "ARRANGE ONLY");
}
