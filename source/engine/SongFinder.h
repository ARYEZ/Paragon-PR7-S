#pragma once

#include "engine/Project.h"

#include <juce_core/juce_core.h>

#include <vector>

// FIND THE SECTIONS (0.306.0, the owner: "I have a project from a year ago ... export it out of [the other DAW] as a
// Dawproject and open it in PR7-S ... select 'build blueprint' and have it assign sections to each part of the song
// ... I can then adjust them since it might make mistakes and then hit accept. Once that happens it will read the
// midi riffs and detect the chords for each part"). Ours, all of it:
//
//   - the drum tracks (instrument tracks that aren't pitched: KeyCheck's isPitchedTrack) go through LEARN MY BAND's
//     section finder (BandRecord's findBandSections: groove changes, crashes, fills, the cymbal, half time, helped by
//     where the riffs change), which also names the sections (intro, verse, pre-chorus, chorus, post-chorus,
//     bridge, breakdown, solo, outro);
//   - a song without drum MIDI: cut where the riffs change (BandRecord's riffChanges), on four-bar lines where one
//     is within a bar, at least four bars apart; named by what repeats (sections playing alike by their notes'
//     pitch classes and rhythm): the busiest repeated one the chorus, the commonest other the verse, a repeated one
//     always just before a chorus the pre-chorus, others the bridge; a short one alone at the start the intro, at
//     the end the outro;
//   - a block over 64 bars (the row's longest) cut in two.
// Lead tracks (named lead or solo) don't count towards the riffs: they find the solo.
namespace pr7s
{
    struct FoundSection
    {
        int firstBar = 0, bars = 1;
        juce::String name;   // one of songSectionNames() (plain: "Verse", not "Verse 2")
        bool operator== (const FoundSection&) const = default;
    };
    struct FoundSections
    {
        std::vector<FoundSection> sections;
        bool fromDrums = false;
        int songBars = 0;
    };
    FoundSections findSongSections (const Project&);

    // The song's notes for it, as song beats: the drums (any kit's notes), the pitched tracks' heard notes (lead
    // tracks apart). Muted parts and notes left out.
    struct SongNotes
    {
        std::vector<Note> drums, pitched, lead;
        double end = 0.0;   // the last note's end
    };
    SongNotes songNotesOf (const Project&);
    bool isLeadTrackName (const juce::String&);
}
