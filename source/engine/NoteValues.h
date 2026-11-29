#pragma once

#include "Project.h"

#include <vector>

// (0.274.0, the owner asked) The MIDI editor's CONVERT: the selected notes (or the whole part when none are
// selected, as QUANTIZE) turned into a note value, three ways:
//   chop:      each note cut into repeated notes of that value across its own length (a held two-beat chord
//              becomes four eighth-note hits of the same chord); a note no longer than the value is left as
//              it is; the last piece is cut at the note's end, and left out when it's under a quarter of the
//              value (a hair over a whole number of pieces mustn't leave a click of a note).
//   setLength: each note keeps its start and pitch, its length becomes the value.
//   snap:      starts snapped to the song's grid of that value (as QUANTIZE, from the song's beat 0) and
//              lengths rounded to a whole number of values (at least one).
// After setLength and snap, a converted note never runs into the next note of the same pitch (cut where it
// starts), and a converted note landing on the same pitch and start as another is dropped (the louder kept).
// Our rules; the other DAW's nearest is Functions > Fixed Lengths / Length Quantize.
namespace pr7s
{
    enum class NoteConvert { chop, setLength, snap };

    struct NoteValue
    {
        const char* name;   // "1/8", "1/8 DOTTED", "1/8 TRIPLET"
        double beats;       // quarter notes: 1/8 = 0.5
        int kind;           // 0 straight, 1 dotted, 2 triplet
    };

    // Whole to 32nd, then dotted half to sixteenth, then triplet half to 32nd.
    const std::vector<NoteValue>& noteValues();

    struct ConvertedNotes
    {
        std::vector<Note> notes;
        std::vector<int> selected;   // the converted notes' indices in `notes`
    };

    // `which`: indices into `notes` (empty: all). `partStart`: the part's start in song beats (for snap's grid).
    ConvertedNotes convertNotes (const std::vector<Note>& notes, const std::vector<int>& which,
                                 double partStart, double value, NoteConvert mode);

    const char* noteConvertName (NoteConvert);   // "CHOP INTO", "SET LENGTHS TO", "SNAP STARTS AND LENGTHS TO"
}
