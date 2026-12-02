#include <catch2/catch_test_macros.hpp>

#include "engine/Studio.h"
#include "engine/SongFinder.h"

// (0.306.0, the owner: an old song opened from a DAWproject, "select 'build blueprint' and have it assign sections
// to each part of the song ... I can then adjust them ... and then hit accept. Once that happens it will read the midi
// riffs and detect the chords for each part") FIND THE SECTIONS: a draft from the drum MIDI and the riffs, ACCEPT.

using namespace pr7s;

namespace
{
    // Two grooves told apart: the verse's (kick on one and three, snare on two and four, closed hat eighths) and the
    // chorus's (a crash on the bar's one, ride eighths, more kicks); each section's last bar ends on a tom fill.
    std::vector<Note> drumBars (int firstBar, int bars, bool chorus)
    {
        std::vector<Note> out;
        for (int b = 0; b < bars; ++b)
        {
            const auto o = (firstBar + b) * 4.0;
            const auto fill = b == bars - 1;
            if (chorus && b % 4 == 0)
                out.push_back ({ o, 0.25, 49, 0.9f });
            for (int e = 0; e < 8; ++e)
                if (! (fill && e >= 6))
                    out.push_back ({ o + e * 0.5, 0.25, chorus ? 51 : 42, 0.6f });
            for (const auto k : chorus ? std::vector<double> { 0.0, 1.5, 2.0, 3.5 } : std::vector<double> { 0.0, 2.0 })
                out.push_back ({ o + k, 0.25, 36, 0.9f });
            for (const auto s : { 1.0, 3.0 })
                out.push_back ({ o + s, 0.25, 38, 0.9f });
            if (fill)
                for (int t = 0; t < 4; ++t)
                    out.push_back ({ o + 3.0 + t * 0.25, 0.25, 48 - t * 3, 0.85f });
        }
        return out;
    }

    // Power chords in eighths, a chord a bar from `roots` (MIDI notes on the low strings), round again.
    std::vector<Note> riffBars (int firstBar, int bars, const std::vector<int>& roots, bool thirds)
    {
        std::vector<Note> out;
        for (int b = 0; b < bars; ++b)
        {
            const auto o = (firstBar + b) * 4.0;
            const auto root = roots[(size_t) b % roots.size()];
            for (int e = 0; e < 8; ++e)
            {
                out.push_back ({ o + e * 0.5, 0.45, root, 0.7f });
                out.push_back ({ o + e * 0.5, 0.45, root + 7, 0.7f });
            }
            if (thirds)
                out.push_back ({ o, 2.0, root + 15, 0.6f });   // (a minor third an octave up, held)
        }
        return out;
    }

    // Verse, chorus, verse, chorus: eight bars each. The verse on A, A, C, C (A minor's third held), the chorus on
    // F, G, C, A: a chord a bar, each four-bar phrase the same.
    struct Song
    {
        int guitar = 0, drums = 0;
    };

    Song makeSong (Studio& studio, bool withDrums)
    {
        Song song;
        song.guitar = studio.getProject().tracks[0].id;
        studio.renameTrack (song.guitar, "Guitar");
        std::vector<Note> guitar, drums;
        for (int s = 0; s < 4; ++s)
        {
            const auto chorus = s % 2 == 1;
            const auto g = riffBars (s * 8, 8, chorus ? std::vector<int> { 41, 43, 48, 45 } : std::vector<int> { 45, 45, 48, 48 }, ! chorus);
            guitar.insert (guitar.end(), g.begin(), g.end());
            const auto d = drumBars (s * 8, 8, chorus);
            drums.insert (drums.end(), d.begin(), d.end());
        }
        studio.addPart (song.guitar, { 0.0, 128.0, "Riffs", guitar });
        if (withDrums)
        {
            song.drums = studio.addTrack (Instrument {});
            studio.renameTrack (song.drums, "Drums");
            studio.setTrackDrumMap (song.drums, "GM Map");
            studio.addPart (song.drums, { 0.0, 128.0, "Beat", drums });
        }
        return song;
    }

    std::vector<int> startsOf (const Studio& studio)
    {
        std::vector<int> out;
        for (const auto& b : studio.getSongSections().blocks)
            out.push_back (b.firstBar);
        return out;
    }

    bool hasStart (const Studio& studio, int bar)
    {
        const auto s = startsOf (studio);
        return std::find (s.begin(), s.end(), bar) != s.end();
    }

    std::vector<Note> notesOf (const Studio& studio, int trackId)
    {
        std::vector<Note> out;
        for (const auto& p : studio.getProject().findTrack (trackId)->parts)
            out.insert (out.end(), p.notes.begin(), p.notes.end());
        return out;
    }
}

TEST_CASE ("0.306.0: FIND THE SECTIONS finds a draft from the drums and the riffs; nothing in the song moves", "[findsections]")
{
    Studio studio (false);
    const auto song = makeSong (studio, true);
    const auto before = notesOf (studio, song.guitar);
    juce::String report;
    REQUIRE (studio.findSongSectionsDraft (report) >= 4);
    CHECK (studio.isSectionsDraft());
    CHECK (report.contains ("drums"));
    const auto& blocks = studio.getSongSections().blocks;
    CHECK (blocks.front().firstBar == 0);
    CHECK (blocks.back().firstBar + blocks.back().bars == 32);
    for (const auto bar : { 8, 16, 24 })
        CHECK (hasStart (studio, bar));
    for (const auto& b : blocks)
        CHECK (songSectionNames().contains (b.name));

    // Corrections leave the music where it is: a block moved, grown, split, joined, deleted.
    const auto count = (int) blocks.size();
    CHECK (studio.splitDraftSection (0, 4));
    CHECK ((int) studio.getSongSections().blocks.size() == count + 1);
    CHECK (studio.getSongSections().blocks[1].firstBar == 4);
    CHECK (studio.joinDraftSection (0));
    CHECK ((int) studio.getSongSections().blocks.size() == count);
    CHECK (studio.getSongSections().blocks[0].bars == 8);
    CHECK (studio.setSongSectionEnd (0, 6));
    CHECK (studio.setSongSectionBars (0, 8));
    CHECK (studio.renameSongSection (0, "Intro"));
    CHECK (studio.getSongSections().blocks[0].name == "Intro");
    CHECK (studio.renameSongSection (0, "Verse"));
    CHECK (notesOf (studio, song.guitar) == before);
    CHECK (studio.getProject().tempoEvents.size() <= 1);
    CHECK (studio.getProject().signatureChanges.empty());
}

TEST_CASE ("0.306.0: CANCEL puts the row back as it was; FIND again replaces a draft", "[findsections]")
{
    Studio studio (false);
    makeSong (studio, true);
    studio.appendSongSection ("Intro", 4);
    const auto had = studio.getSongSections().blocks;
    juce::String report;
    REQUIRE (studio.findSongSectionsDraft (report) > 0);
    REQUIRE (studio.findSongSectionsDraft (report) > 0);   // (again: the row before the first FIND kept)
    studio.cancelSongSectionsDraft();
    CHECK_FALSE (studio.isSectionsDraft());
    CHECK (studio.getSongSections().blocks == had);
}

TEST_CASE ("0.306.0: without drum MIDI the sections are cut where the riffs change", "[findsections]")
{
    Studio studio (false);
    makeSong (studio, false);
    juce::String report;
    REQUIRE (studio.findSongSectionsDraft (report) >= 4);
    CHECK (report.contains ("riffs change"));
    for (const auto bar : { 8, 16, 24 })
        CHECK (hasStart (studio, bar));
    // The busier repeated riff (the chorus's moving chords) the chorus, the other the verse.
    const auto& blocks = studio.getSongSections().blocks;
    REQUIRE (blocks.size() == 4);
    CHECK (blocks[0].name == blocks[2].name);
    CHECK (blocks[1].name == blocks[3].name);
    CHECK (blocks[0].name != blocks[1].name);
}

TEST_CASE ("0.306.0: ACCEPT reads the key and each section's chords from the riffs, links the repeats, keeps a riff each", "[findsections]")
{
    Studio studio (false);
    const auto song = makeSong (studio, true);
    juce::String report;
    REQUIRE (studio.findSongSectionsDraft (report) > 0);
    // The draft put right as the owner would: verse, chorus, verse, chorus, eight bars each.
    {
        auto& s = const_cast<SongSections&> (studio.getSongSections());   // (the corrections' end state, set directly)
        s.blocks.clear();
        const char* names[] { "Verse", "Chorus", "Verse", "Chorus" };
        for (int i = 0; i < 4; ++i)
        {
            SongSection b;
            b.id = i + 1;
            b.name = names[i];
            b.bars = 8;
            b.firstBar = i * 8;
            s.blocks.push_back (b);
        }
    }
    REQUIRE (studio.acceptSongSections (true, report));
    CHECK_FALSE (studio.isSectionsDraft());
    const auto key = studio.getSongKey();
    CHECK (key.pitchClass() == 9);   // A
    CHECK (key.minor);
    const auto& blocks = studio.getSongSections().blocks;
    REQUIRE (blocks.size() == 4);
    // Every block STANDARD, the verses linked, the choruses linked.
    for (const auto& b : blocks)
        CHECK (b.type.isEmpty());
    CHECK (blocks[0].link > 0);
    CHECK (blocks[0].link == blocks[2].link);
    CHECK (blocks[1].link > 0);
    CHECK (blocks[1].link == blocks[3].link);
    CHECK (blocks[0].link != blocks[1].link);
    // The chords: the verse on A minor then C, the chorus on F, G, C, A (major chords as the key gives them; A minor).
    const auto verse = studio.getSectionChords (0);
    REQUIRE (verse.size() >= 2);
    CHECK (verse[0].chord.root == 9);
    CHECK (verse[0].chord.type == Chord::Type::minor);
    CHECK (verse[1].chord.root == 0);
    const auto chorus = studio.getSectionChords (1);
    REQUIRE (chorus.size() == 8);
    CHECK (chorus[0].chord.root == 5);
    CHECK (chorus[1].chord.root == 7);
    CHECK (chorus[2].chord.root == 0);
    CHECK (chorus[3].chord.root == 9);
    // A riff each (the linked ones share it), from the guitar.
    CHECK (blocks[0].riff > 0);
    CHECK (blocks[0].riff == blocks[2].riff);
    CHECK (blocks[1].riff > 0);
    CHECK (blocks[1].riff != blocks[0].riff);
    const auto riff = studio.getSongSectionRiff (1);
    REQUIRE (riff.has_value());
    CHECK (riff->bars == 8);
    CHECK (riff->notes.front().pitch == 41);
    CHECK (studio.getProject().findTrack (song.guitar)->keepsOwnNotes);
    CHECK_FALSE (studio.getProject().findTrack (song.drums)->keepsOwnNotes);
    CHECK (report.contains ("A minor") == (key.name() == "A minor"));

    // One undo step: back to the draft.
    studio.undo();
    CHECK (studio.isSectionsDraft());
}

TEST_CASE ("0.306.0: the choice: the song's own tracks keep their notes when a section's chords change, or follow", "[findsections]")
{
    for (const auto keep : { true, false })
    {
        Studio studio (false);
        const auto song = makeSong (studio, false);
        juce::String report;
        REQUIRE (studio.findSongSectionsDraft (report) > 0);
        REQUIRE (studio.acceptSongSections (keep, report));
        const auto before = notesOf (studio, song.guitar);
        auto chords = studio.getSectionChords (0);
        REQUIRE (! chords.empty());
        for (auto& c : chords)
            c.chord.root = (c.chord.root + 2) % 12;   // (every chord a step up)
        REQUIRE (studio.setSectionChords (0, chords));
        CHECK ((notesOf (studio, song.guitar) == before) == keep);
    }
}

TEST_CASE ("0.306.0: the track menu's choice is an undo step", "[findsections]")
{
    Studio studio (false);
    const auto id = studio.getProject().tracks[0].id;
    studio.setTracksKeepOwnNotes ({ id }, true);
    CHECK (studio.getProject().findTrack (id)->keepsOwnNotes);
    studio.undo();
    CHECK_FALSE (studio.getProject().findTrack (id)->keepsOwnNotes);
}

TEST_CASE ("0.306.0: a song with no MIDI finds nothing and says why", "[findsections]")
{
    Studio studio (false);
    juce::String report;
    CHECK (studio.findSongSectionsDraft (report) == 0);
    CHECK (report.contains ("No MIDI"));
    CHECK_FALSE (studio.isSectionsDraft());
}
