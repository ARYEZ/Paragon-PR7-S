#include <catch2/catch_test_macros.hpp>

#include <set>

#include "engine/Studio.h"
#include "engine/Composer.h"
#include "engine/SectionTypes.h"
#include "engine/GuitarTones.h"
#include "engine/KeyCheck.h"
#include <map>

// (0.317.0, the owner) SOLO GUITAR (the solos, moved off the lead) and LEAD GUITAR's octave layers over the guitar's riff.

using namespace pr7s;

namespace
{
    std::vector<ChordSpan> soloSpans()
    {
        Key aMinor;
        aMinor.letter = 5;
        aMinor.minor = true;
        const Chord chords[] { Chord { 9, Chord::Type::minor }, Chord { 5, Chord::Type::major }, Chord { 0, Chord::Type::major }, Chord { 7, Chord::Type::major } };
        std::vector<ChordSpan> spans;
        for (int b = 0; b < 8; ++b)
            spans.push_back ({ b * 4.0, b * 4.0 + 4.0, chords[b % 4], aMinor });
        return spans;
    }

    std::vector<LineNote> playedOf (const LineIdea& idea)
    {
        std::vector<LineNote> out;
        for (const auto& n : idea.notes)
            if (! n.keyswitch && ! n.harmony)
                out.push_back (n);
        std::stable_sort (out.begin(), out.end(), [] (const LineNote& a, const LineNote& b) { return a.beat < b.beat || (a.beat == b.beat && a.pitch < b.pitch); });
        return out;
    }

    // The riff's hits: start -> its lowest note (notes within 0.11 beat one hit).
    std::vector<std::pair<double, int>> hitsOf (const LineIdea& guitar)
    {
        std::vector<std::pair<double, int>> hits;
        for (const auto& n : playedOf (guitar))
            if (hits.empty() || n.beat - hits.back().first > HumanizeLimits::together)
                hits.push_back ({ n.beat, n.pitch });
            else
                hits.back().second = juce::jmin (hits.back().second, n.pitch);
        return hits;
    }

    // The state's text as it was before SOLO GUITAR: eight lanes, the lead on its seventh style (the solo).
    juce::String oldText (ComposerState s, bool leadOnSolo)
    {
        auto parts = juce::StringArray::fromTokens (s.toString(), "|", "");
        auto lanes = juce::StringArray::fromTokens (parts[7], ";", "");
        lanes.remove (lanes.size() - 1);
        auto lead = juce::StringArray::fromTokens (lanes[(int) ComposerLayer::lead], ",", "");
        lead.set (0, "1");
        lead.set (2, leadOnSolo ? "6" : "2");
        lanes.set ((int) ComposerLayer::lead, lead.joinIntoString (","));
        parts.set (7, lanes.joinIntoString (";"));
        return parts.joinIntoString ("|");
    }
}

TEST_CASE ("0.317.0: SOLO GUITAR is a lane after LEAD GUITAR, off to start with", "[composer][sololane]")
{
    const auto& layers = composerLayers();
    REQUIRE (layers.size() == 9);
    const auto lead = std::find (layers.begin(), layers.end(), ComposerLayer::lead);
    REQUIRE (lead != layers.end());
    CHECK (*(lead + 1) == ComposerLayer::solo);
    CHECK (composerLayerName (ComposerLayer::lead) == "LEAD GUITAR");
    CHECK (composerLayerName (ComposerLayer::solo) == "SOLO GUITAR");
    CHECK (composerPartOf (ComposerLayer::solo) == LineIdea::Part::solo);
    const ComposerState s;
    CHECK (! s.lane (ComposerLayer::solo).on);
    CHECK (! s.lane (ComposerLayer::lead).on);
    CHECK (s.lane (ComposerLayer::lead).style == leadLineCount + 2);   // (OCTAVES ON THE RINGING HITS when it's on)
    CHECK (composerStyleCount (ComposerLayer::lead) == leadLineCount + octaveLayerNames().size());
    CHECK (Studio::linePartName (LineIdea::Part::solo) == "Solo Guitar");
    CHECK (Studio::composerTrackLane (LineIdea::Part::solo) == 8);
    CHECK (Studio::composerTrackPart (8) == LineIdea::Part::solo);
    // Saved and read back with its own settings.
    auto t = s;
    t.lane (ComposerLayer::solo).on = true;
    t.lane (ComposerLayer::solo).variation = 77;
    const auto back = ComposerState::fromString (t.toString());
    CHECK (back == t);
    CHECK (! composerTextMovesLeadToSolo (t.toString()));
}

TEST_CASE ("0.317.0: the solo plays on SOLO GUITAR, and an old song's lead solo moves there", "[composer][sololane]")
{
    const auto spans = soloSpans();
    ComposerContext c;
    ComposerState s;
    s.lane (ComposerLayer::solo).on = true;
    const auto solo = composeLayer (ComposerLayer::solo, s, spans, c);
    CHECK (playedOf (solo).size() > 4);
    CHECK (solo.style.startsWith ("Solo"));

    // Old text: the lead on its seventh style (the whole solo).
    ComposerState before;
    before.lane (ComposerLayer::lead).variation = 41;
    before.lane (ComposerLayer::lead).busy = 0.3f;
    const auto text = oldText (before, true);
    CHECK (composerTextMovesLeadToSolo (text));
    const auto moved = ComposerState::fromString (text);
    CHECK (moved.lane (ComposerLayer::solo).on);
    CHECK (moved.lane (ComposerLayer::solo).variation == 41);
    CHECK (moved.lane (ComposerLayer::solo).busy == 0.3f);
    CHECK (! moved.lane (ComposerLayer::lead).on);
    // The solo it plays: the same notes a lead on the seventh style made (its take seeded as the lead's).
    const auto heard = composeLayer (ComposerLayer::solo, moved, spans, c);
    CHECK (playedOf (heard).size() > 4);
    // A lead on one of its lead lines stays the lead.
    const auto kept = ComposerState::fromString (oldText (before, false));
    CHECK (! composerTextMovesLeadToSolo (oldText (before, false)));
    CHECK (kept.lane (ComposerLayer::lead).on);
    CHECK (kept.lane (ComposerLayer::lead).style == 2);
    CHECK (! kept.lane (ComposerLayer::solo).on);
}

TEST_CASE ("0.317.0: no section type writes SOLO GUITAR", "[composer][sololane]")
{
    const char* sections[] { "Intro", "Verse", "Pre-Chorus", "Chorus", "Post-Chorus", "Bridge", "Breakdown", "Outro", "Solo" };
    const ComposerContext c;
    for (const auto* section : sections)
        for (const auto& t : sectionTypesFor (section))
        {
            ComposerState s;
            applySectionType (s, section, t.name);
            CHECK (sectionApproaches (s, ComposerLayer::solo).isEmpty());
            CHECK (! sectionTypeWritesLane (ComposerLayer::solo, s, c));
        }
}

TEST_CASE ("0.317.0: the octave layers double the guitar's riff as octave shapes", "[composer][octavelayers]")
{
    const auto spans = soloSpans();
    ComposerContext c;
    ComposerState s;
    s.lane (ComposerLayer::lead).on = true;
    const auto guitar = composeLayer (ComposerLayer::guitar, s, spans, c);
    const auto hits = hitsOf (guitar);
    REQUIRE (hits.size() > 8);
    const auto lowString = *std::min_element (c.tuning.strings.begin(), c.tuning.strings.end());

    for (int kind = 0; kind < 4; ++kind)
    {
        INFO (octaveLayerNames()[kind]);
        s.lane (ComposerLayer::lead).style = leadLineCount + kind;
        const auto lead = composeLayer (ComposerLayer::lead, s, spans, c);
        CHECK (isOctaveLayerStyle (lead.style));
        const auto notes = playedOf (lead);
        REQUIRE (! notes.empty());
        REQUIRE (notes.size() % 2 == 0);
        std::set<double> starts;
        for (size_t i = 0; i + 1 < notes.size(); i += 2)
        {
            // An octave shape: two notes struck together, an octave apart, on the riff's hit and its lowest note.
            CHECK (notes[i].beat == notes[i + 1].beat);
            CHECK (notes[i + 1].pitch - notes[i].pitch == 12);
            CHECK (notes[i].length == notes[i + 1].length);
            const auto base = lowString + (kind == 1 || kind == 3 ? 24 : 12);
            CHECK (notes[i].pitch >= base);
            CHECK (notes[i].pitch <= base + 11);
            const auto hit = std::find_if (hits.begin(), hits.end(), [&] (const auto& h) { return std::abs (h.first - notes[i].beat) < 1.0e-9; });
            REQUIRE (hit != hits.end());
            CHECK ((hit->second - notes[i].pitch) % 12 == 0);
            starts.insert (notes[i].beat);
        }
        if (kind <= 1)
            CHECK (starts.size() == hits.size());   // (every hit)
        else
            CHECK (starts.size() <= hits.size());
        if (kind >= 2)
            for (size_t i = 0; i + 2 < notes.size(); i += 2)
                CHECK (notes[i].beat + notes[i].length <= notes[i + 2].beat + 1.0e-9);   // (rung up to the next, not over it)
    }
    // The ringing hits: only the open ones.
    s.lane (ComposerLayer::lead).style = leadLineCount + 2;
    const auto ringing = playedOf (composeLayer (ComposerLayer::lead, s, spans, c));
    for (size_t i = 0; i < ringing.size(); i += 2)
    {
        auto open = false;
        for (const auto& n : playedOf (guitar))
            if (std::abs (n.beat - ringing[i].beat) <= HumanizeLimits::together && GuitarVelocity::midiOf (n.velocity) >= 60)
                open = true;
        CHECK (open);
    }
}

TEST_CASE ("0.317.0: the octave layers follow every riff: a new take of the guitar changes them", "[composer][octavelayers]")
{
    const auto spans = soloSpans();
    ComposerContext c;
    ComposerState s;
    s.lane (ComposerLayer::lead).on = true;
    s.lane (ComposerLayer::lead).style = leadLineCount;
    const auto first = playedOf (composeLayer (ComposerLayer::lead, s, spans, c));
    s.lane (ComposerLayer::guitar).variation = 123;
    const auto second = playedOf (composeLayer (ComposerLayer::lead, s, spans, c));
    CHECK (first != second);
    // The lead's own take doesn't change the double (it's the riff's).
    s.lane (ComposerLayer::lead).variation = 999;
    CHECK (playedOf (composeLayer (ComposerLayer::lead, s, spans, c)) == second);
}

TEST_CASE ("0.317.0: the octave layers are offered after a section type's own lead options", "[composer][octavelayers]")
{
    const auto spans = soloSpans();
    const ComposerContext c;
    auto found = 0;
    for (const auto* section : { "Chorus", "Verse", "Bridge", "Intro" })
        for (const auto& t : sectionTypesFor (section))
        {
            ComposerState s;
            applySectionType (s, section, t.name);
            const auto own = baseSectionApproaches (s, ComposerLayer::lead);
            if (own.isEmpty())
                continue;
            const auto names = sectionApproaches (s, ComposerLayer::lead);
            REQUIRE (names.size() >= own.size() + 1);
            for (const auto& n : octaveLayerNames())
                CHECK ((names.contains (n)));
            if (found++ > 6)
                continue;
            s.lane (ComposerLayer::lead).on = true;
            s.lane (ComposerLayer::lead).approach = names.indexOf ("OCTAVE DOUBLE");
            const auto idea = composeLayer (ComposerLayer::lead, s, spans, c);
            const auto guitar = composeLayer (ComposerLayer::guitar, s, spans, c);
            INFO (t.name);
            if (! playedOf (guitar).empty())
            {
                CHECK (isOctaveLayerStyle (idea.style));
                CHECK (! playedOf (idea).empty());
            }
        }
    CHECK (found > 3);
}

TEST_CASE ("0.317.0: tones: SOLO GUITAR takes the lead tones, LEAD GUITAR its own; old choices move", "[composer][sololane][tones204]")
{
    REQUIRE (! guitarTonesFor (LineIdea::Part::solo).empty());
    CHECK (guitarTonesFor (LineIdea::Part::solo).front()->name == "SOARING LEAD");
    REQUIRE (! guitarTonesFor (LineIdea::Part::lead).empty());
    CHECK (guitarTonesFor (LineIdea::Part::lead).front()->name == "OCTAVE LAYER");
    CHECK (hasGuitarTones (LineIdea::Part::solo));
    CHECK (suggestedTone (LineIdea::Part::solo, "Solo: Shred Runs").name == "SHRED LEAD");
    CHECK (suggestedTone (LineIdea::Part::lead, "Octave double").name == "OCTAVE LAYER");
    CHECK (suggestedTone (LineIdea::Part::lead, "Octaves on the ringing hits").name == "WIDE LAYER");
    CHECK (suggestedTone (LineIdea::Part::lead, "Pentatonic box").name == "LINE LAYER");

    const auto settingsFile = juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("pr7s-solo-tones.settings");
    settingsFile.deleteFile();
    Studio studio (false);
    studio.setSettingsForTests (std::make_unique<juce::PropertiesFile> (settingsFile, juce::PropertiesFile::Options {}));
    studio.getSettings()->setValue ("guitarTones", "lead|tone:SHRED LEAD\nclean|off\nacoustic|auto");
    CHECK (studio.getToneChoice (LineIdea::Part::solo).kind == Studio::ToneChoice::Kind::tone);
    CHECK (studio.getToneChoice (LineIdea::Part::solo).value == "SHRED LEAD");
    CHECK (studio.getToneChoice (LineIdea::Part::lead).kind == Studio::ToneChoice::Kind::automatic);
    CHECK (studio.getToneChoice (LineIdea::Part::clean).kind == Studio::ToneChoice::Kind::off);
    studio.setToneChoice (LineIdea::Part::lead, { Studio::ToneChoice::Kind::tone, "WIDE LAYER" });
    CHECK (studio.getToneChoice (LineIdea::Part::lead).value == "WIDE LAYER");
    CHECK (studio.getToneChoice (LineIdea::Part::solo).value == "SHRED LEAD");   // (written as its own line now)
    studio.setSettingsForTests (nullptr);
    settingsFile.deleteFile();
}

TEST_CASE ("0.317.0: LEAD GUITAR plays on every track with OCTAVE in its name, as the rhythm lane finds its tracks", "[composer][octavelayers][composertracks]")
{
    Studio studio (false);
    const auto named = [&studio] (const juce::String& name)
    {
        const auto id = studio.addTrack (Instrument {});
        studio.renameTrack (id, name);
        return id;
    };
    const auto rhythmL = named ("Rhythm Guitar L");
    const auto rhythmR = named ("Rhythm Guitar R");
    const auto octaveL = named ("Octave Guitar L");
    const auto octaveR = named ("Octave Guitar R");
    const auto solo = named ("Solo");
    CHECK (studio.getComposerTracks (LineIdea::Part::lead).every);
    CHECK (studio.findIdeaTracks (LineIdea::Part::lead) == std::vector<int> { octaveL, octaveR });
    CHECK (studio.findIdeaTracks (LineIdea::Part::solo) == std::vector<int> { solo });
    const auto rhythm = studio.findIdeaTracks (LineIdea::Part::rhythm);
    REQUIRE (! rhythm.empty());
    CHECK ((rhythm.front() == rhythmL || rhythm.front() == rhythmR));
    CHECK (std::find (rhythm.begin(), rhythm.end(), octaveL) == rhythm.end());
    CHECK (studio.newIdeaTrackName (LineIdea::Part::lead) == "Lead Guitar");
    CHECK (studio.newIdeaTrackName (LineIdea::Part::solo) == "Solo Guitar");
}

TEST_CASE ("0.317.0: a lead track list saved before gets the octave names once", "[composer][octavelayers][composertracks]")
{
    const auto settingsFile = juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("pr7s-octave-tracks.settings");
    settingsFile.deleteFile();
    Studio studio (false);
    studio.setSettingsForTests (std::make_unique<juce::PropertiesFile> (settingsFile, juce::PropertiesFile::Options {}));
    studio.getSettings()->setValue ("composerTracks", "0|Bass\n1|Rhythm\n0|Lead");
    auto lead = studio.getComposerTracks (LineIdea::Part::lead);
    CHECK (lead.names == juce::StringArray { "Lead", "Octave Guitar", "Octave" });
    CHECK (lead.every);
    CHECK (studio.getComposerTracks (LineIdea::Part::rhythm).names == juce::StringArray { "Rhythm" });
    // Taken out again by hand: it stays out.
    studio.setComposerTracks (LineIdea::Part::lead, { { "Lead" }, false });
    lead = studio.getComposerTracks (LineIdea::Part::lead);
    CHECK (lead.names == juce::StringArray { "Lead" });
    CHECK (! lead.every);
    studio.setSettingsForTests (nullptr);
    settingsFile.deleteFile();
}

TEST_CASE ("0.318.0: the harmony layers: a third and a fifth above the riff, twin thirds, high power chords", "[composer][octavelayers]")
{
    const auto spans = soloSpans();
    ComposerContext c;
    ComposerState s;
    s.lane (ComposerLayer::lead).on = true;
    const auto guitar = composeLayer (ComposerLayer::guitar, s, spans, c);
    const auto hits = hitsOf (guitar);
    REQUIRE (hits.size() > 8);
    const auto& key = spans.front().key;
    const auto lowString = *std::min_element (c.tuning.strings.begin(), c.tuning.strings.end());
    const auto layer = [&] (const juce::String& name)
    {
        auto t = s;
        t.lane (ComposerLayer::lead).style = leadLineCount + octaveLayerNames().indexOf (name);
        return composeLayer (ComposerLayer::lead, t, spans, c);
    };
    const auto starts = [] (const std::vector<LineNote>& notes)
    {
        std::map<double, std::vector<LineNote>> at;
        for (const auto& n : notes)
            at[n.beat].push_back (n);
        return at;
    };
    const auto doubled = starts (playedOf (layer ("OCTAVE DOUBLE")));
    // A third / a fifth above the octave double's low note, in the key, on every hit.
    for (const auto& [name, sizes] : std::vector<std::pair<juce::String, std::pair<int, int>>> { { "THIRD ABOVE THE RIFF", { 3, 4 } }, { "FIFTH ABOVE THE RIFF", { 6, 7 } } })
    {
        INFO (name);
        const auto idea = layer (name);
        CHECK (isOctaveLayerStyle (idea.style));
        const auto at = starts (playedOf (idea));
        CHECK (at.size() == hits.size());
        for (const auto& [beat, notes] : at)
        {
            REQUIRE (notes.size() == 1);
            REQUIRE (doubled.count (beat) == 1);
            const auto interval = notes[0].pitch - doubled.at (beat).front().pitch;
            CHECK ((interval == sizes.first || interval == sizes.second));
            CHECK (isPitchClassInKey (notes[0].pitch % 12, key) == isPitchClassInKey (doubled.at (beat).front().pitch % 12, key));
        }
    }
    // The third in octaves: two notes an octave apart, the lower a third over the double.
    for (const auto& [beat, notes] : starts (playedOf (layer ("THIRD ABOVE, IN OCTAVES"))))
    {
        REQUIRE (notes.size() == 2);
        CHECK (std::abs (notes[1].pitch - notes[0].pitch) == 12);
        const auto lower = juce::jmin (notes[0].pitch, notes[1].pitch) - doubled.at (beat).front().pitch;
        CHECK ((lower == 3 || lower == 4));
    }
    // Twin thirds: the riff's note on the first track, the third as the second track's harmony note.
    {
        const auto twin = layer ("TWIN THIRDS");
        auto harmony = 0, first = 0;
        for (const auto& n : twin.notes)
            (n.harmony ? harmony : first) += n.keyswitch ? 0 : 1;
        CHECK (harmony == (int) hits.size());
        CHECK (first == (int) hits.size());
        for (const auto& n : twin.notes)
            if (! n.harmony && ! n.keyswitch)
                CHECK (n.pitch >= lowString + 12);
    }
    // High power chords: root, fifth, octave on the ringing octaves' hits.
    {
        const auto ringing = starts (playedOf (layer ("OCTAVES ON THE RINGING HITS")));
        const auto power = starts (playedOf (layer ("HIGH POWER CHORDS ON THE RINGING HITS")));
        CHECK (power.size() == ringing.size());
        for (const auto& [beat, notes] : power)
        {
            REQUIRE (notes.size() == 3);
            CHECK (notes[1].pitch - notes[0].pitch == 7);
            CHECK (notes[2].pitch - notes[0].pitch == 12);
            CHECK (ringing.count (beat) == 1);
        }
    }
    CHECK (composerStyleCount (ComposerLayer::lead) >= leadLineCount + 9);
}

TEST_CASE ("0.319.0: a sixth, a fourth, a tenth, twin sixths, a third and a fifth above the riff", "[composer][octavelayers]")
{
    const auto spans = soloSpans();
    ComposerContext c;
    ComposerState s;
    s.lane (ComposerLayer::lead).on = true;
    const auto hits = hitsOf (composeLayer (ComposerLayer::guitar, s, spans, c));
    REQUIRE (hits.size() > 8);
    const auto& key = spans.front().key;
    const auto layer = [&] (const juce::String& name)
    {
        REQUIRE (octaveLayerNames().indexOf (name) >= 0);
        auto t = s;
        t.lane (ComposerLayer::lead).style = leadLineCount + octaveLayerNames().indexOf (name);
        return composeLayer (ComposerLayer::lead, t, spans, c);
    };
    const auto starts = [] (const std::vector<LineNote>& notes)
    {
        std::map<double, std::vector<LineNote>> at;
        for (const auto& n : notes)
            at[n.beat].push_back (n);
        return at;
    };
    const auto doubled = starts (playedOf (layer ("OCTAVE DOUBLE")));
    // One note a hit, a sixth / a fourth / a tenth over the double's low note, in the key wherever the riff is.
    for (const auto& [name, sizes] : std::vector<std::pair<juce::String, std::pair<int, int>>> {
             { "SIXTH ABOVE THE RIFF", { 8, 9 } }, { "FOURTH ABOVE THE RIFF", { 5, 6 } }, { "TENTH ABOVE THE RIFF", { 15, 16 } } })
    {
        INFO (name);
        const auto idea = layer (name);
        CHECK (isOctaveLayerStyle (idea.style));
        const auto at = starts (playedOf (idea));
        CHECK (at.size() == hits.size());
        for (const auto& [beat, notes] : at)
        {
            REQUIRE (notes.size() == 1);
            REQUIRE (doubled.count (beat) == 1);
            const auto low = doubled.at (beat).front().pitch;
            const auto interval = notes[0].pitch - low;
            CHECK ((interval == sizes.first || interval == sizes.second));
            if (isPitchClassInKey (low % 12, key))
                CHECK (isPitchClassInKey (notes[0].pitch % 12, key));
        }
    }
    // Twin sixths: the riff's note on the first track, the sixth as the second track's.
    {
        const auto twin = layer ("TWIN SIXTHS");
        std::map<double, int> first, second;
        for (const auto& n : twin.notes)
            if (! n.keyswitch)
                (n.harmony ? second : first)[n.beat] = n.pitch;
        CHECK (first.size() == hits.size());
        CHECK (second.size() == hits.size());
        for (const auto& [beat, pitch] : second)
        {
            REQUIRE (first.count (beat) == 1);
            const auto interval = pitch - first.at (beat);
            CHECK ((interval == 8 || interval == 9));
        }
    }
    // A third and a fifth together on every hit.
    for (const auto& [beat, notes] : starts (playedOf (layer ("THIRD AND FIFTH ABOVE THE RIFF"))))
    {
        REQUIRE (notes.size() == 2);
        REQUIRE (doubled.count (beat) == 1);
        const auto low = doubled.at (beat).front().pitch;
        const auto lower = juce::jmin (notes[0].pitch, notes[1].pitch) - low, upper = juce::jmax (notes[0].pitch, notes[1].pitch) - low;
        CHECK ((lower == 3 || lower == 4));
        CHECK ((upper == 6 || upper == 7));
    }
    CHECK (composerStyleCount (ComposerLayer::lead) == leadLineCount + 14);
}
