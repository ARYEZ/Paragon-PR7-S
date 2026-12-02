#include "engine/SongFinder.h"

#include "engine/BandRecord.h"
#include "engine/KeyCheck.h"
#include "engine/Markers.h"

#include <algorithm>
#include <array>
#include <cmath>

namespace pr7s
{
    bool isLeadTrackName (const juce::String& name)
    {
        const auto lower = name.toLowerCase();
        juce::StringArray words;
        words.addTokens (lower.replaceCharacters ("-_()[]/.,:", "          "), " ", "");
        words.removeEmptyStrings();
        return words.contains ("lead") || words.contains ("leads") || words.contains ("solo") || words.contains ("solos");
    }

    SongNotes songNotesOf (const Project& project)
    {
        SongNotes out;
        for (const auto& track : project.tracks)
        {
            if (track.kind != Track::Kind::instrument || track.disabled)
                continue;
            const auto pitched = isPitchedTrack (track);
            const auto lead = pitched && isLeadTrackName (track.name);
            for (const auto& part : track.parts)
            {
                if (part.muted || part.isAudio())
                    continue;
                for (const auto& n : part.notes)
                {
                    if (n.muted || n.start >= part.length)
                        continue;
                    Note heard = n;
                    heard.start = part.start + n.start;
                    heard.length = juce::jmin (n.length, part.length - n.start);
                    if (pitched)
                        heard.pitch = juce::jlimit (0, 127, part.heardPitch (n.pitch));
                    out.end = juce::jmax (out.end, heard.start + heard.length);
                    (pitched ? (lead ? out.lead : out.pitched) : out.drums).push_back (heard);
                }
            }
        }
        const auto byStart = [] (const Note& a, const Note& b) { return a.start < b.start; };
        std::sort (out.drums.begin(), out.drums.end(), byStart);
        std::sort (out.pitched.begin(), out.pitched.end(), byStart);
        std::sort (out.lead.begin(), out.lead.end(), byStart);
        return out;
    }

    namespace
    {
        std::vector<LineNote> asLine (const std::vector<Note>& notes)
        {
            std::vector<LineNote> out;
            out.reserve (notes.size());
            for (const auto& n : notes)
            {
                LineNote l;
                l.beat = n.start;
                l.length = n.length;
                l.pitch = n.pitch;
                l.velocity = n.velocity;
                out.push_back (l);
            }
            return out;
        }

        // A section's feel: the pitch classes it plays (by length) and where in the bar its notes start.
        struct Feel
        {
            std::array<float, 12> pcs {};
            std::array<float, 16> onsets {};
            float notesPerBar = 0.0f;
        };

        Feel feelOf (const std::vector<Note>& notes, const SignatureMap& map, int firstBar, int bars)
        {
            Feel f;
            const auto from = map.beatOfBar (firstBar), to = map.beatOfBar (firstBar + bars);
            auto count = 0;
            for (const auto& n : notes)
            {
                if (n.start < from - 1.0e-6 || n.start >= to - 1.0e-6)
                    continue;
                const auto b = map.barAt (n.start);
                const auto start = map.beatOfBar (b), length = juce::jmax (1.0e-6, map.beatOfBar (b + 1) - start);
                f.pcs[(size_t) (((n.pitch % 12) + 12) % 12)] += (float) juce::jlimit (0.05, 2.0, n.length);
                f.onsets[(size_t) juce::jlimit (0, 15, (int) ((n.start - start) / length * 16.0))] += 1.0f;
                ++count;
            }
            const auto normalise = [] (auto& values)
            {
                auto sum = 0.0f;
                for (const auto v : values) sum += v;
                if (sum > 0.0f)
                    for (auto& v : values) v /= sum;
            };
            normalise (f.pcs);
            normalise (f.onsets);
            f.notesPerBar = (float) count / (float) juce::jmax (1, bars);
            return f;
        }

        float feelDistance (const Feel& a, const Feel& b)
        {
            auto d = 0.0f;
            for (size_t i = 0; i < 12; ++i) d += std::abs (a.pcs[i] - b.pcs[i]);
            for (size_t i = 0; i < 16; ++i) d += 0.5f * std::abs (a.onsets[i] - b.onsets[i]);
            const auto busier = juce::jmax (a.notesPerBar, b.notesPerBar);
            if (busier > 0.0f)
                d += 0.5f * std::abs (a.notesPerBar - b.notesPerBar) / busier;
            return d;
        }

        // No drums: cut where the riffs change, named by what repeats.
        std::vector<FoundSection> fromRiffs (const SongNotes& notes, const SignatureMap& map, int bars)
        {
            std::vector<FoundSection> out;
            if (bars <= 0)
                return out;
            // Four-bar phrases (songs move in them; the last may be shorter), and where the music turns: at each
            // phrase line, how unlike the two phrases before are to the two after, less how unlike each side is in
            // itself (a verse whose second half moves to another chord isn't two sections).
            const auto phrases = (bars + 3) / 4;
            std::vector<Feel> phraseFeel;
            for (int p = 0; p < phrases; ++p)
                phraseFeel.push_back (feelOf (notes.pitched, map, p * 4, juce::jmin (4, bars - p * 4)));
            const auto d = [&] (int a, int b) { return feelDistance (phraseFeel[(size_t) a], phraseFeel[(size_t) b]); };
            std::vector<float> novelty ((size_t) phrases, 0.0f);
            for (int k = 1; k < phrases; ++k)
            {
                auto cross = 0.0f, within = 0.0f;
                auto crossCount = 0, withinCount = 0;
                for (int a = juce::jmax (0, k - 2); a < k; ++a)
                    for (int b = k; b < juce::jmin (phrases, k + 2); ++b)
                    {
                        cross += d (a, b);
                        ++crossCount;
                    }
                if (k >= 2) { within += d (k - 2, k - 1); ++withinCount; }
                if (k + 1 < phrases) { within += d (k, k + 1); ++withinCount; }
                novelty[(size_t) k] = cross / (float) juce::jmax (1, crossCount) - within / (float) juce::jmax (1, withinCount);
            }
            std::vector<int> cuts;
            for (int k = 1; k < phrases; ++k)
                if (novelty[(size_t) k] >= 0.25f && novelty[(size_t) k] >= novelty[(size_t) k - 1]
                    && (k + 1 >= phrases || novelty[(size_t) k] >= novelty[(size_t) k + 1]))
                    cuts.push_back (k * 4);
            auto from = 0;
            for (const auto c : cuts)
            {
                out.push_back ({ from, c - from, {} });
                from = c;
            }
            out.push_back ({ from, bars - from, {} });

            // Groups of sections playing alike.
            const auto n = (int) out.size();
            std::vector<Feel> feels;
            for (const auto& s : out)
                feels.push_back (feelOf (notes.pitched, map, s.firstBar, s.bars));
            std::vector<int> group ((size_t) n, -1);
            auto groups = 0;
            for (int i = 0; i < n; ++i)
            {
                if (group[(size_t) i] >= 0)
                    continue;
                group[(size_t) i] = groups;
                for (int j = i + 1; j < n; ++j)
                    if (group[(size_t) j] < 0 && feelDistance (feels[(size_t) i], feels[(size_t) j]) < 0.35f)
                        group[(size_t) j] = groups;
                ++groups;
            }
            std::vector<int> members ((size_t) groups, 0);
            std::vector<float> busy ((size_t) groups, 0.0f);
            for (int i = 0; i < n; ++i)
            {
                ++members[(size_t) group[(size_t) i]];
                busy[(size_t) group[(size_t) i]] += feels[(size_t) i].notesPerBar;
            }
            auto chorus = -1, verse = -1;
            for (int g = 0; g < groups; ++g)
                if (members[(size_t) g] >= 2 && (chorus < 0 || busy[(size_t) g] / (float) members[(size_t) g] > busy[(size_t) chorus] / (float) members[(size_t) chorus]))
                    chorus = g;
            for (int g = 0; g < groups; ++g)
                if (g != chorus && members[(size_t) g] >= 2 && (verse < 0 || members[(size_t) g] > members[(size_t) verse]))
                    verse = g;
            for (int i = 0; i < n; ++i)
            {
                const auto g = group[(size_t) i];
                auto& name = out[(size_t) i].name;
                if (g == chorus)
                    name = "Chorus";
                else if (g == verse)
                    name = "Verse";
                else if (members[(size_t) g] >= 2)
                {
                    // Always just before a chorus: the pre-chorus.
                    auto before = true;
                    for (int j = 0; j < n; ++j)
                        if (group[(size_t) j] == g && (j + 1 >= n || group[(size_t) j + 1] != chorus))
                            before = false;
                    name = before && chorus >= 0 ? "Pre-Chorus" : "Bridge";
                }
                else if (i == 0 && out[(size_t) i].bars <= 8 && n > 1)
                    name = "Intro";
                else if (i == n - 1 && out[(size_t) i].bars <= 8 && n > 1)
                    name = "Outro";
                else if (chorus < 0 && verse < 0)
                    name = "Verse";
                else
                    name = "Bridge";
            }
            // Next to each other under one name: one section.
            for (size_t i = 1; i < out.size();)
                if (out[i].name == out[i - 1].name)
                {
                    out[i - 1].bars += out[i].bars;
                    out.erase (out.begin() + (long) i);
                }
                else
                    ++i;
            return out;
        }
    }

    FoundSections findSongSections (const Project& project)
    {
        FoundSections found;
        const auto notes = songNotesOf (project);
        if (notes.end <= 0.0)
            return found;
        const auto map = project.signatures();
        // Whole bars to the last note's end (a note ending on a bar line doesn't start another bar).
        found.songBars = juce::jmax (1, map.barAt (notes.end - 0.05) + 1);   // (barAt counts a hair before a bar line as on it)
        std::vector<FoundSection> sections;
        if (! notes.drums.empty())
        {
            for (const auto& s : findBandSections (notes.drums, map, asLine (notes.pitched), asLine (notes.lead)))
                sections.push_back ({ s.firstBar, s.bars, sectionBaseOf (s.name).isNotEmpty() ? sectionBaseOf (s.name) : juce::String ("Verse") });
            found.fromDrums = ! sections.empty();
        }
        if (sections.empty())
        {
            auto riffNotes = notes;
            if (riffNotes.pitched.empty())
                riffNotes.pitched = notes.lead;
            sections = fromRiffs (riffNotes, map, found.songBars);
        }
        std::sort (sections.begin(), sections.end(), [] (const FoundSection& a, const FoundSection& b) { return a.firstBar < b.firstBar; });

        // The whole song covered: a gap under four bars joins the section before it (the first: the one after); a
        // longer one is a section of its own (at the start an intro, at the end an outro, else a break).
        std::vector<FoundSection> covered;
        auto at = 0;
        const auto fill = [&] (int to, bool atEnd)
        {
            const auto gap = to - at;
            if (gap <= 0)
                return;
            if (gap < 4 && ! covered.empty())
                covered.back().bars += gap;
            else if (gap < 4)
                covered.push_back ({ at, gap, "__join" });
            else
                covered.push_back ({ at, gap, at == 0 ? "Intro" : atEnd ? "Outro" : "Break" });
            at = to;
        };
        for (auto s : sections)
        {
            if (s.firstBar < at)
            {
                s.bars -= at - s.firstBar;
                s.firstBar = at;
            }
            if (s.bars <= 0)
                continue;
            fill (s.firstBar, false);
            if (! covered.empty() && covered.back().name == "__join")
            {
                s.bars += covered.back().bars;
                s.firstBar = covered.back().firstBar;
                covered.pop_back();
            }
            covered.push_back (s);
            at = s.firstBar + s.bars;
        }
        fill (found.songBars, true);
        // Nothing past the song's last bar (the drum reader can count one more).
        while (! covered.empty() && covered.back().firstBar >= found.songBars)
            covered.pop_back();
        if (! covered.empty() && covered.back().firstBar + covered.back().bars > found.songBars)
            covered.back().bars = found.songBars - covered.back().firstBar;
        // The row's longest block: 64 bars (longer ones cut in two, as evenly as four-bar lines allow).
        for (size_t i = 0; i < covered.size(); ++i)
            if (covered[i].bars > mostSectionBars)
            {
                auto first = juce::jmin (mostSectionBars, juce::roundToInt (covered[i].bars / 8.0) * 4);
                first = juce::jlimit (1, mostSectionBars, first);
                auto rest = covered[i];
                rest.firstBar += first;
                rest.bars -= first;
                covered[i].bars = first;
                covered.insert (covered.begin() + (long) i + 1, rest);
            }
        for (auto& s : covered)
            if (! songSectionNames().contains (s.name))
                s.name = "Verse";
        found.sections = std::move (covered);
        return found;
    }
}
