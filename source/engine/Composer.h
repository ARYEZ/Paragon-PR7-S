#pragma once

#include <map>

#include "engine/Lines.h"
#include "engine/Progressions.h"
#include "engine/Melody.h"
#include "engine/Riffs.h"
#include "engine/RiffGenerator.h"
#include "engine/DrumGenerator.h"
#include "engine/DrumLearning.h"
#include "engine/Takes.h"
#include "engine/Instruments.h"
#include "engine/SoloEngine.h"
#include "engine/DrumIdeas.h"
#include "engine/Acoustic.h"

#include <array>
#include <optional>

// THE COMPOSER (0.58.0, the owner asked: "a combined page, all layers stacked, each with a lock and
// a re-roll, and one generate button", after another idea generator's way of working). Our own page
// and rules, built from IDEAS' own makers: nothing new is invented here about how a bass line or a
// beat goes, only how the layers are chosen together.
//
//   the chords   a progression from our library (in the KEY, filtered by GENRE and MOOD), repeated to
//                LENGTH bars; or the chord track's chords (FROM CHORD TRACK). Heard as a piano part
//                (one of IDEAS' six piano styles).
//   the layers   CHORDS, MELODY, BASS, GUITAR, LEAD, DRUMS: each one of IDEAS' ideas for those chords
//                (its `style`: which of them; its `variation`: IDEAS' MORE IDEAS count). The bass has a
//                seventh style, locked to the drums' kick; the drums' six styles are the generator's
//                six sections (intro to ending), by the guitar STYLE (or the learned DRUMMER).
//   ROLL         a new take of the layer's style (0.61.0; before: another style and progression).
//   BUSY         per lane, sparse to busy (0.61.0); LOW STRING on bass and guitar.
//   LOCK         a locked layer keeps its style and variation through GENERATE and ROLL. With the chords
//                locked too its notes stay exactly as they are; when the chords change, a locked layer
//                plays the same idea over the new chords (it can't keep notes that no longer fit).
//   GENERATE     every unlocked layer rolled at once.
// The same state always gives the same notes (what you hear is what USE writes).
namespace pr7s
{
    // (0.114.0, the owner: "a composer lane after lead guitar called clean guitar") CLEAN appended (saved settings
    // keep the others' numbers); composerLayers() lists it after LEAD.
    // (0.193.0) ACOUSTIC appended after it (composerLayers() lists it after CLEAN GUITAR).
    // (0.317.0, the owner: "the lead guitar track becomes solo guitar and lead guitar now gets things like this octave
    // double") SOLO appended: the solos (the studio's SOLO STYLE); LEAD keeps the section types' lead parts, the six
    // lead lines and the octave layers that follow the guitar's riff. composerLayers() lists SOLO after LEAD.
    enum class ComposerLayer { chords, melody, bass, guitar, lead, drums, clean, acoustic, solo };
    constexpr int composerLayerCount = 9;
    const std::array<ComposerLayer, composerLayerCount>& composerLayers();
    juce::String composerLayerName (ComposerLayer);
    const juce::StringArray& cleanGuitarStyles();      // (0.114.0) the CLEAN GUITAR lane's styles    // "CHORDS", "MELODY"...
    LineIdea::Part composerPartOf (ComposerLayer);      // the IDEAS part it's made as (melody: the MELODY tab's)

    struct ComposerLane
    {
        bool on = true, locked = false;
        int style = 0;        // which of the layer's ideas
        int variation = 0;    // the take (0.61.0: ROLL draws another; engine/Takes.h)
        float busy = 0.5f;    // BUSY (0.61.0): 0 sparse .. 0.5 the approach as usual .. 1 busy
        bool lowString = false;   // LOW STRING (0.61.0: bass and guitar)
        int onlyString = 0;       // ONLY STRING n (0.62.0; 1 the lowest; 0: off): engine/Instruments.h's playOnString
        // (0.86.0) DOUBLE THE SYNC TRACK (the bass and the drums, with SYNC on): every hit of the sync lane, not only
        // its accents. The bass doubles the riff's notes (an octave under where it can), the drums' kick every hit.
        bool doubleSync = false;
        // (0.94.0) The section type's approach for this lane (engine/SectionTypes.h: sectionApproaches); -1 automatic
        // (the style and the take choose, as before).
        int approach = -1;
        // (0.120.0) OCTAVE: the lane's notes moved by whole octaves (-2..+2) after everything else, keyswitches left
        // where they are (not the drums). What follows it through SYNC follows it as written.
        int octave = 0;
        // (0.126.0, the owner: picking certain guitar chords made every other lane follow the guitar) OWN STYLES: the
        // section type's band doesn't write this lane; it plays its own styles as under STANDARD.
        bool ownStyles = false;
        // (0.126.0, the owner: "sync the bass and drums together ... but not the entire section") SYNC TO: this lane
        // follows that lane's rhythm (a layer number; -1 not synced), whatever the global SYNC says.
        int syncTo = -1;
        // (0.193.0) SECOND ACOUSTIC (the ACOUSTIC GUITAR lane): what its second track plays (secondAcousticParts(); 0
        // LOOSER COPY). Saved as the lane's 13th field.
        int second = 0;
        // (0.202.0, the owner: "lock bars 1-3 and 5-7, hit roll and get better fills for the end of each four bars") BAR
        // LOCKS: the bars kept (a bit a bar from the section's first, bar 1 = bit 0; 64 bars at most) and their notes as
        // they were when locked (beats from the section's start, keyswitches too: they can't be made again from a seed).
        // ROLL, GENERATE and every change rewrite only the other bars. `fill`: a fill chosen for the bars not locked
        // (composerFills' id; empty: the lane's own notes there). Saved as the lane's 14th-16th fields.
        juce::uint64 lockedBars = 0;
        std::vector<LineNote> keptNotes;
        juce::String fill;
        // (0.219.0, the owner: cyberpunk keys in a metal song) WORLD: where this lane's parts come from (engine/
        // LaneWorlds.h's LaneWorld; 0 the section's own, as always). Saved as the lane's 17th field.
        int world = 0;
        bool hasBarLocks() const noexcept { return lockedBars != 0; }
        bool operator== (const ComposerLane&) const = default;
    };

    struct ComposerState
    {
        Key key;                           // (C major)
        juce::String genre, mood;          // the library's filter (empty: any)
        int bars = 8;                      // LENGTH: 4, 8 or 16 (the progression repeated to fill it)
        juce::String progression;          // the library's name (empty or unknown: the first that passes)
        bool fromChordTrack = false;       // the chord track's chords instead of the library's
        bool toChordTrack = true;          // USE also writes the chords onto the chord track (library chords)
        std::array<ComposerLane, composerLayerCount> lanes;
        // (0.85.0) The guitar: riffs made by the riff generator (engine/RiffGenerator.h), every ROLL a new one,
        // leaning to FLAVOUR; or the written riffs of 0.53.0 (WRITTEN RIFFS in the guitar's style menu).
        int riffFlavour = 0;               // (riffFlavours()' index: 0 ANY)
        bool writtenRiffs = false;
        // (0.86.0, the owner) SYNC: the lane every other one follows (its rhythm); -1 off. It stays on until turned
        // off, so re-rolling the sync lane re-writes the others to its new rhythm. See syncRhythmOf below.
        int syncLane = -1;
        // (0.94.0) The block's TYPE (engine/SectionTypes.h; empty: STANDARD). It sets the guitar's flavour, and with it
        // the band's part (DRONING's band) and the approaches each lane offers.
        juce::String sectionType;
        // (0.104.0) How the section hands over to the next (engine/SectionTypes.h's sectionTransitions(); empty: NONE).
        // The block's own, put here when the composer builds into it, so its last bar is written that way.
        juce::String transition;
        // (0.106.0, the owner: "the composer reaches for my library grooves by default ... much better grooves") The
        // drums lane plays a groove from the MediaBay's drum MIDI, chosen by the section (and a library fill at the
        // phrase ends), whenever the library has grooves; off: the type's or the generator's drums. `libraryGroove`:
        // the groove chosen by hand (its file's path; empty: by the section and the take).
        bool libraryDrums = true;
        juce::String libraryGroove;
        // (0.137.0, the owner: "When I press roll it scrolls through all 100 ... in random order and I shouldn't see
        // the same riff pop up until I've seen all of the riffs") The groove ROLL last picked from the section's 100
        // (its file's path; empty: the take's place in the list), the grooves heard since the list went round
        // (each path's hash, hex, by commas), and whether the kick is moved a little to fit the guitar (0.177.0, the
        // owner: off by default, the grooves as the drummer played them).
        juce::String libraryPick;
        juce::String groovesHeard;
        bool fitKicks = false;
        // (0.114.0, the owner: "imported without being changed at all and I need to select what composer lane it
        // goes to") The lane your riff (+ MY RIFF, ComposerContext::myRiff) plays on, exactly as you played it
        // (repeated to the length): no humanize, transition, playable-note or keyswitch changes on it.
        int riffLane = (int) ComposerLayer::guitar;
        ComposerLayer riffLayer() const noexcept
        {
            return juce::isPositiveAndBelow (riffLane, composerLayerCount) ? (ComposerLayer) riffLane : ComposerLayer::guitar;
        }
        // (0.126.0) The lane `l` follows: its own SYNC TO, else the global SYNC (which can be `l` itself: the leader).
        std::optional<ComposerLayer> leaderOf (ComposerLayer l) const noexcept
        {
            const auto to = lanes[(size_t) l].syncTo;
            if (to >= 0 && to < composerLayerCount && to != (int) l)
                return (ComposerLayer) to;
            return syncLayer();
        }
        bool followsOwnLeader (ComposerLayer l) const noexcept
        {
            const auto to = lanes[(size_t) l].syncTo;
            return to >= 0 && to < composerLayerCount && to != (int) l;
        }
        std::optional<ComposerLayer> syncLayer() const noexcept
        {
            return syncLane >= 0 && syncLane < composerLayerCount ? std::optional<ComposerLayer> ((ComposerLayer) syncLane) : std::nullopt;
        }

        ComposerState();                   // (the lead off: the melody sings the top line)
        ComposerLane& lane (ComposerLayer l) noexcept { return lanes[(size_t) l]; }
        const ComposerLane& lane (ComposerLayer l) const noexcept { return lanes[(size_t) l]; }
        juce::String toString() const;     // (settings key "composer")
        static ComposerState fromString (const juce::String&);   // (unreadable parts: the defaults)
        bool operator== (const ComposerState&) const = default;
    };

    // What the layers are made with: IDEAS' settings, as the studio keeps them.
    struct ComposerContext
    {
        double beatsPerBar = 4.0;
        GuitarTuning tuning = GuitarTuning::all().front();
        GuitarTuning bassTuning = bassTunings().front();   // (0.61.0: LOW STRING and the bass's range)
        // (0.62.0) The Hub's INSTRUMENTS profiles used for these lanes (none: the tunings above).
        std::optional<InstrumentProfile> bassProfile, guitarProfile, leadProfile;
        GuitarVelocities velocities;
        GuitarStyle style {};
        SoloStyle solo {};   // (0.66.0: the lead lane's seventh style, the whole solo)
        RiffSettings riff;
        DrumSettings drums;
        MelodySettings melody;
        std::optional<DrumProfile> drummer;   // DRUMMER (none: the style's rules)
        float humanize = 0.0f;
        bool feel = true;
        double bpm = 120.0;
        // (0.75.0) Your own riff (engine/RiffPaste.h), already repeated over the section: the guitar plays it
        // (shaped by RIFF SETTINGS: as written at their middle values) and the drums lock their kick to it.
        std::optional<LineIdea> myRiff;
        // (0.104.0) For a transition: the chord after the section (none: its first chord, as if it went round) and
        // its last bar's length in beats (0: a whole bar of beatsPerBar; a SHORT BAR's is shorter).
        std::optional<Chord> nextChord;
        double lastBarBeats = 0.0;
        // (0.106.0) The MediaBay's drum grooves for the style and tempo (findLibraryGrooves; fills among them).
        GrooveList libraryGrooves;   // (0.112.1: shared, not copied)
        // (0.178.0, the owner) The groove folders marked as favourites (full paths; subfolders included): a quarter of
        // the section's grooves come from them, AUTOMATIC prefers them, fills too.
        juce::StringArray favouriteFolders;
    };

    // (0.86.0) SYNC: the rhythm a lane's idea gives the others. `all`: every hit (notes starting together are one
    // hit; the drums: every kick); `accents`: the hits that stand out (a pitched lane: open notes (velocity 60 and
    // over), anything held half a beat or more, and a bar's first hit; the drums: kicks on a beat). The followers:
    //   DRUMS    the kick on the accents (DOUBLE: every hit); the snare, cymbals and fills the section's own.
    //   BASS     the chords' roots on the accents (DOUBLE: the riff's own notes, each hit's lowest, an octave under
    //            where the bass reaches; a high stab over the chugs: the chord's root; the drums leading: every kick).
    //   CHORDS   a stab of the chord on each accent, held to the next (two beats at most).
    //   GUITAR   chugs on every hit: the root palm-muted, a power chord let ring on the accents.
    //   MELODY   its own line, a note within a sixteenth of an accent moved onto it (looser: the owner's choice).
    //   LEAD     the same as the melody.
    struct SyncRhythm { std::vector<double> all, accents; };
    SyncRhythm syncRhythmOf (ComposerLayer leader, const LineIdea&, double beatsPerBar, double originBeat);
    inline bool hasDoubleSync (ComposerLayer l) { return l == ComposerLayer::bass || l == ComposerLayer::drums; }

    // The library progressions that pass the state's filter in its key (the key's own mode first).
    std::vector<int> composerProgressions (const ComposerState&);
    // The state's progression (by name; else the first that passes; -1: none pass).
    int composerProgressionIndex (const ComposerState&);
    // Its chords repeated to fill LENGTH (whole repeats; at least once).
    std::vector<ProgressionStep> composerSteps (const ComposerState&);
    // Those as spans from `startBeat`.
    std::vector<ChordSpan> composerSpans (const ComposerState&, double startBeat, double beatsPerBar);

    // How many styles a layer has (the bass: 7, the last locked to the drums' kick).
    int composerStyleCount (ComposerLayer);
    // (0.317.0) LEAD GUITAR's octave layers: the guitar lane's riff as octave shapes (the root and its octave, the string
    // between muted), on the lead's own track(s). Its styles 6-9 (after the six lead lines), and offered after every
    // section type's own lead options.
    // "OCTAVE DOUBLE", "HIGH OCTAVE DOUBLE", "OCTAVES ON THE RINGING HITS", "OCTAVES ON THE ACCENTS, RUNG"; (0.318.0) "THIRD ABOVE
    // THE RIFF", "THIRD ABOVE, IN OCTAVES", "FIFTH ABOVE THE RIFF", "TWIN THIRDS" (the third a harmony note: the lane's second
    // track), "HIGH POWER CHORDS ON THE RINGING HITS". Only appended (they're the lead's styles by number).
    const juce::StringArray& octaveLayerNames();
    constexpr int leadLineCount = 6;               // the lead's own lead lines before them
    bool isOctaveLayerStyle (const juce::String& style);   // an idea's style one of them (any case)
    // Which octave layer the lead plays in this state (none: something else).
    std::optional<int> octaveLayerOf (const ComposerState&, const ComposerContext&);
    // The layer itself over the riff `guitar` (beats from the first span's start).
    LineIdea octaveLayer (int kind, const LineIdea& guitar, const std::vector<ChordSpan>&, const ComposerContext&);
    // (0.317.0) True when old text (no SOLO lane) had the lead playing the solo: fromString then moves it onto SOLO.
    bool composerTextMovesLeadToSolo (const juce::String&);
    // Every style of a layer for these chords, at the lane's variation (not humanized): the style menu.
    std::vector<LineIdea> composerChoices (ComposerLayer, const ComposerState&, const std::vector<ChordSpan>&, const ComposerContext&);
    // (0.263.0) The type's option `index` alone, as composerChoices' entry of that place when the type writes the lane.
    LineIdea composerApproachChoice (ComposerLayer, const ComposerState&, const std::vector<ChordSpan>&, const ComposerContext&, int index);
    // (0.97.1) True when the section type's band writes this lane (DRONING's bass, keys, lead and drums; STACCATO /
    // SPLIT CHUG's bass and drums; CLEAN VERSE's guitar, bass, drums and keys; SYNC off): the lane's styles don't
    // change it then, its approaches do, so composerChoices gives one idea per approach (in sectionApproaches' order).
    bool sectionTypeWritesLane (ComposerLayer, const ComposerState&, const ComposerContext&);
    // Every layer's idea, the lanes switched off too (shown dimmed), humanized as IDEAS' HUMANIZE.
    std::array<LineIdea, composerLayerCount> composeLayers (const ComposerState&, const std::vector<ChordSpan>&, const ComposerContext&);
    LineIdea composeLayer (ComposerLayer, const ComposerState&, const std::vector<ChordSpan>&, const ComposerContext&);   // (0.175.0: one of them)
    // (0.120.0) OCTAVE: every note but keyswitches moved by whole octaves (kept in 0-127; the drums never).
    void moveByOctaves (LineIdea&, ComposerLayer, int octaves);

    // (0.202.0) BAR LOCKS (ComposerLane::lockedBars). The bars a section has (whole bars of `beatsPerBar`, from the first
    // chord's start; 64 at most can be locked).
    int composerBarCount (const std::vector<ChordSpan>&, double beatsPerBar);
    // (0.206.0) Notes as text (no commas, semicolons or bars: "beat:length:pitch:velocity:keyswitch:effect:amount:technique:harmony"
    // by slashes; "-" none): the bar locks' kept notes and the riff saved in a song.
    juce::String lineNotesToText (const std::vector<LineNote>&);
    std::vector<LineNote> lineNotesFromText (const juce::String&);
    // Bars locked (the bits of `bars` added to the lane's): the lane's notes as `shown` has them in every locked bar
    // kept, each cut at the end of the run of locked bars it starts in (a keyswitch just before a run kept with it).
    void lockLaneBars (ComposerLane&, const LineIdea& shown, juce::uint64 bars, double beatsPerBar, int barCount);
    // Bars let go (their kept notes too); none left: the fill goes as well.
    void unlockLaneBars (ComposerLane&, juce::uint64 bars, double beatsPerBar);
    // The idea's notes in locked bars replaced by the kept ones; its notes in the other bars cut where a locked bar
    // starts (none rings into one). `fill` (one bar of notes from the fill's start, `fillLength` beats): written over
    // the end of every bar not locked, and a locked bar right after one starts on a crash and a kick if it has none.
    // Bars past `barCount` are ignored. Nothing done without locks.
    void applyBarLocks (LineIdea&, const ComposerLane&, double beatsPerBar, int barCount,
                        const std::vector<LineNote>* fill = nullptr, double fillLength = 0.0);
    // (0.203.0, the owner: "make each open bar get its own fill") Each bar's own fill (bar number -> notes and length):
    // a bar without one in the map gets none. The one-fill form above gives every open bar the same.
    struct BarFill { std::vector<LineNote> notes; double length = 0.0; };
    void applyBarLocks (LineIdea&, const ComposerLane&, double beatsPerBar, int barCount, const std::map<int, BarFill>& fills);
    // (0.203.0) ComposerLane::fill holds either one fill id (every open bar plays it, as 0.202.0 saved it) or a fill
    // for each bar ("bars:" then "n=id" lines). These read and write it: `barFills` gives every open bar of the
    // section its fill (none chosen: left out); `setBarFills` writes them back (all alike: the one id).
    std::map<int, juce::String> barFills (const ComposerLane&, int barCount);
    void setBarFills (ComposerLane&, const std::map<int, juce::String>&);
    // The open bars' fills set to `id`: only those in `bars` (a bit a bar) when any open bar is among them, else all.
    void setFillOnBars (ComposerLane&, const juce::String& id, juce::uint64 bars, int barCount);
    // A lane's locks gone (the bars no longer what they were: the chords changed under a pitched lane's).
    void dropBarLocks (ComposerLane&);
    void dropPitchedBarLocks (ComposerState&);   // every lane's but the drums'
    void trimBarLocks (ComposerState&, int barCount, double beatsPerBar);   // locks past the section's last bar dropped
    // (0.202.0) The drums lane's FILLS (offered while it has bar locks): one-bar fills from the library's fill files
    // (the section's, the favourite folders' first), the beat maker's own four kinds over one and two beats, and the
    // learned drummer's fills for the section. `id` is what ComposerLane::fill keeps.
    // (0.223.0, the owner: "make the FILLS list follow the groove too") With the chords given and the drums lane on a
    // library groove, the fills nearest that groove (composerLibraryFills: its own song's, then its pack's, Toontrack's
    // first) come first, in the group "FILLS FOR THIS GROOVE"; then the section's other library fills, the beat
    // maker's and the drummer's, in "FILLS". Without the chords: as 0.202.0.
    struct ComposerFill { juce::String id, name, group, description; };   // (group: "FILLS", "FILLS FOR THIS GROOVE")
    inline const juce::String grooveFillsGroup = "FILLS FOR THIS GROOVE";
    std::vector<ComposerFill> composerFills (const ComposerState&, const ComposerContext&, const std::vector<ChordSpan>* spans = nullptr);
    // A fill's notes (beats from its start) and its length in beats (empty: unknown, or the file can't be read).
    std::vector<LineNote> composerFillNotes (const juce::String& id, const ComposerState&, const ComposerContext&, double& length);
    // ROLL on a drums lane with bar locks: another fill in every open bar (0.203.0: each bar its own, random, never the
    // one that bar had and, with three fills or more, never the one the open bar before it now has). False: no fills.
    // `barCount`: the section's bars (0: as in 0.202.0, one fill for them all).
    // (0.223.0) With the chords given: drawn from the fills for the playing groove when there are two or more.
    bool rollFill (ComposerState&, const ComposerContext&, juce::Random&, int barCount = 0, const std::vector<ChordSpan>* spans = nullptr);

    // (0.85.0) The guitar's riff generator recipe for the state (its section, flavour, BUSY, the take's seed), and
    // that riff's fingerprint (empty with written riffs or your riff): the composer tells repeats apart by it.
    RiffRecipe guitarRecipe (const ComposerState&, const ComposerContext&);
    juce::String guitarRiffFingerprint (const ComposerState&, const ComposerContext&);

    // ROLL (0.61.0, the owner's rule: the approach is chosen only in the style menu): a new take of the
    // same style (another variation); the chords keep their progression. Locked or not: the caller decides.
    void rollLane (ComposerState&, ComposerLayer, juce::Random&);
    // The strings, frets and the profile (if any) a lane plays on (0.62.0; the bass and the guitar).
    struct LaneStrings { std::vector<int> strings; int frets = 24; const InstrumentProfile* profile = nullptr; };
    LaneStrings composerStrings (ComposerLayer, const ComposerContext&);
    // Whether a layer has LOW STRING (the bass and the guitar).
    inline bool hasLowString (ComposerLayer l) { return l == ComposerLayer::bass || l == ComposerLayer::guitar; }
    // GENERATE: every unlocked lane rolled (new takes, the same styles). Returns how many were.
    int generateComposer (ComposerState&, juce::Random&);
    // (0.104.0) The state's transition written onto one lane's idea (composeLayers does it for every lane).
    void applyTransition (ComposerLayer, LineIdea&, const ComposerState&, const std::vector<ChordSpan>&, const ComposerContext&);
    // (0.106.0) The library grooves the drums lane would choose from for the state's section (best first), and the
    // one it plays (none: the library has none, or it's off). (0.137.0: the pool below; the one it plays: chosen by
    // hand, else ROLL's pick, else the take's place in the pool.)
    // (0.137.0, the owner's rules) The section's pool, best first:
    //   - never a fill, never one in a left-out folder (excludedGrooveWords), only 4 to 16 bars;
    //   - only grooves naming the section (in their name, folders or labels; none at all: the nearest kind's:
    //     an intro or a bridge takes the verse's, a verse the chorus's, a chorus the verse's, an ending or a solo the
    //     chorus's, a breakdown the verse's);
    //   - scored by how the kick and snare fit the guitar (composerDrumRiff; composerGrooveFit), the style's words and
    //     the tempo a little;
    //   - (0.178.0, the owner) `size` (200) of them: a quarter from the favourite folders (ComposerContext::
    //     favouriteFolders), half from the Toontrack folder not marked, a quarter from the other packs. A group
    //     short passes its places on: favourites to Toontrack then the others; Toontrack (after its own grooves
    //     not naming the section, nearest in tempo and fit) to the others then the favourites; the others to
    //     Toontrack then the favourites. Each groove's `favourite` set.
    // The chords are what the guitar is written over (none: the fit isn't counted). Worked out once per library,
    // section and riff (kept).
    std::vector<LibraryGroove> composerGroovePool (const ComposerState&, const std::vector<ChordSpan>&, const ComposerContext&, size_t size = 200);
    std::optional<LibraryGroove> composerLibraryGroove (const ComposerState&, const std::vector<ChordSpan>&, const ComposerContext&);
    // (0.222.0, the owner: "it looks like there's about 10 different fills for those 200 drum riffs") The fills for a
    // groove, best first: the fill files nearest it on disk (its own song's folder, then its pack's), Toontrack's
    // before the others (a groove outside Toontrack keeps only the fills in its own folder ahead of Toontrack's), the
    // section's words and the library's score after that; none from a left-out folder. At most `count`.
    // (0.232.0, the owner's order) Now: 1) the groove's song folder's fills (walking up from the groove's folder, the
    // first holding a FILLS or TRANSITIONS folder, or fills of its own), 2) the favourite folders', 3) other packs'
    // (not Toontrack's); other Toontrack songs' never. Within each, FILLS before TRANSITIONS; topped up to `count`;
    // two bars at most. `groups` (given): each one's group, higher nearer (fills played in turn by group).
    std::vector<LibraryGroove> composerLibraryFills (const LibraryGroove& groove, int section, const ComposerContext&, size_t count = 16,
                                                     std::vector<int>* groups = nullptr);
    // The guitar's rhythm the drums fit to: your riff's lane when you pasted one, else the guitar lane (off: nothing).
    SyncRhythm composerDrumRiff (const ComposerState&, const std::vector<ChordSpan>&, const ComposerContext&);
    // (0.190.0) composeLayer(s) remember the lanes made while they run (the guitar was made again by every writer that
    // follows it): off for tests that compare the two ways.
    void setComposeMemoForTests (bool on);
    // How a groove's kick and snare fit a riff, 0 to 1 (no riff or no rhythm: 0.5): kicks on the riff's hits and the
    // riff's accents met by a kick (weighed as PR7-D's riff match: recall 1.5 times precision), snares on a hit or a
    // backbeat. Over the groove's first bars (32 beats at most), the riff from its start. Our measure.
    double composerGrooveFit (const GrooveRhythm&, const SyncRhythm& riff, double beatsPerBar, double riffLength);
    // ROLL on the drums lane with library grooves: the next of the pool in a random order, none heard again until
    // all of them have been. False: no pool (the caller rolls the take as before).
    bool rollLibraryGroove (ComposerState&, const std::vector<ChordSpan>&, const ComposerContext&, juce::Random&);
    // A groove's kicks moved a little toward the riff (FIT KICKS): a riff accent with no kick within a 32nd note gets
    // one (the groove's own kick note, its usual velocity); a kick away from every riff hit and within a 16th of one
    // that has none moves onto it; two changes a bar at most. Returns how many.
    int fitKicksToRiff (LineIdea& drums, const SyncRhythm& riff, double beatsPerBar);
}
