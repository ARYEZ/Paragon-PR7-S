#include "NoteValues.h"

#include <algorithm>
#include <cmath>

namespace pr7s
{
    const std::vector<NoteValue>& noteValues()
    {
        static const std::vector<NoteValue> values {
            { "1/1", 4.0, 0 }, { "1/2", 2.0, 0 }, { "1/4", 1.0, 0 }, { "1/8", 0.5, 0 }, { "1/16", 0.25, 0 }, { "1/32", 0.125, 0 },
            { "1/2 DOTTED", 3.0, 1 }, { "1/4 DOTTED", 1.5, 1 }, { "1/8 DOTTED", 0.75, 1 }, { "1/16 DOTTED", 0.375, 1 },
            { "1/2 TRIPLET", 4.0 / 3.0, 2 }, { "1/4 TRIPLET", 2.0 / 3.0, 2 }, { "1/8 TRIPLET", 1.0 / 3.0, 2 },
            { "1/16 TRIPLET", 1.0 / 6.0, 2 }, { "1/32 TRIPLET", 1.0 / 12.0, 2 },
        };
        return values;
    }

    const char* noteConvertName (NoteConvert mode)
    {
        switch (mode)
        {
            case NoteConvert::chop:      return "CHOP INTO";
            case NoteConvert::setLength: return "SET LENGTHS TO";
            case NoteConvert::snap:      return "SNAP STARTS AND LENGTHS TO";
        }
        return "";
    }

    ConvertedNotes convertNotes (const std::vector<Note>& notes, const std::vector<int>& which,
                                 double partStart, double value, NoteConvert mode)
    {
        ConvertedNotes out;
        if (value <= 0.0)
        {
            out.notes = notes;
            return out;
        }
        constexpr double hair = 1.0e-6;
        std::vector<bool> chosen (notes.size(), which.empty());
        for (const auto i : which)
            if (i >= 0 && i < (int) notes.size())
                chosen[(size_t) i] = true;

        // Converted notes in place of the old ones, the others where they were.
        std::vector<bool> converted;
        for (size_t i = 0; i < notes.size(); ++i)
        {
            const auto& note = notes[i];
            if (! chosen[i])
            {
                out.notes.push_back (note);
                converted.push_back (false);
                continue;
            }
            if (mode == NoteConvert::chop)
            {
                const auto end = note.start + note.length;
                if (note.length <= value + hair)
                {
                    out.notes.push_back (note);
                    converted.push_back (true);
                    continue;
                }
                for (auto at = note.start; at < end - hair; at += value)
                {
                    const auto length = std::min (value, end - at);
                    if (at > note.start + hair && length < value * 0.25)
                        break;
                    auto piece = note;
                    piece.start = at;
                    piece.length = length;
                    out.notes.push_back (piece);
                    converted.push_back (true);
                }
                continue;
            }
            auto changed = note;
            if (mode == NoteConvert::setLength)
                changed.length = value;
            else
            {
                const auto songStart = partStart + note.start;
                changed.start = std::max (0.0, std::round (songStart / value) * value - partStart);
                changed.length = std::max (1.0, std::round (note.length / value)) * value;
            }
            out.notes.push_back (changed);
            converted.push_back (true);
        }

        if (mode != NoteConvert::chop)
        {
            // A converted note dropped where another of its pitch starts at the same place (the louder stays),
            // and cut where the next of its pitch starts.
            std::vector<bool> gone (out.notes.size(), false);
            for (size_t i = 0; i < out.notes.size(); ++i)
            {
                if (! converted[i] || gone[i])
                    continue;
                for (size_t j = 0; j < out.notes.size(); ++j)
                {
                    if (i == j || gone[j] || out.notes[j].pitch != out.notes[i].pitch
                        || std::abs (out.notes[j].start - out.notes[i].start) > hair)
                        continue;
                    // Two converted twins: the softer goes; a converted one meeting an untouched one: it goes.
                    const auto loserIsI = ! converted[j] || out.notes[j].velocity > out.notes[i].velocity
                                          || (out.notes[j].velocity == out.notes[i].velocity && j < i);
                    gone[loserIsI ? i : j] = true;
                    if (loserIsI)
                        break;
                }
            }
            for (size_t i = 0; i < out.notes.size(); ++i)
            {
                if (! converted[i] || gone[i])
                    continue;
                auto& note = out.notes[i];
                for (size_t j = 0; j < out.notes.size(); ++j)
                    if (j != i && ! gone[j] && out.notes[j].pitch == note.pitch
                        && out.notes[j].start > note.start + hair && out.notes[j].start < note.start + note.length)
                        note.length = out.notes[j].start - note.start;
            }
            std::vector<Note> kept;
            std::vector<bool> keptConverted;
            for (size_t i = 0; i < out.notes.size(); ++i)
                if (! gone[i])
                {
                    kept.push_back (out.notes[i]);
                    keptConverted.push_back (converted[i]);
                }
            out.notes = std::move (kept);
            converted = std::move (keptConverted);
        }

        for (size_t i = 0; i < out.notes.size(); ++i)
            if (converted[i])
                out.selected.push_back ((int) i);
        return out;
    }

    ConvertedNotes speedNotes (const std::vector<Note>& notes, const std::vector<int>& which, double factor)
    {
        ConvertedNotes out { notes, {} };
        for (const auto i : which)
            if (juce::isPositiveAndBelow (i, (int) notes.size()))
                out.selected.push_back (i);
        if (which.empty())
            for (int i = 0; i < (int) notes.size(); ++i)
                out.selected.push_back (i);
        std::sort (out.selected.begin(), out.selected.end());
        out.selected.erase (std::unique (out.selected.begin(), out.selected.end()), out.selected.end());
        if (out.selected.empty() || factor <= 0.0)
            return out;
        auto anchor = notes[(size_t) out.selected.front()].start;
        for (const auto i : out.selected)
            anchor = juce::jmin (anchor, notes[(size_t) i].start);
        for (const auto i : out.selected)
        {
            auto& n = out.notes[(size_t) i];
            n.start = anchor + (n.start - anchor) * factor;
            n.length *= factor;
        }
        return out;
    }
}
