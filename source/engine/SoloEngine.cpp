#include "engine/SoloEngine.h"

#include <set>

namespace pr7s
{
    namespace
    {
        int pcOf (int n) { return ((n % 12) + 12) % 12; }

        // A style's rules (from docs/solo-styles: what the lessons say each player does; the numbers are
        // starting points to tune by ear).
        enum class Burst { run, cell, tapping, displaced, chromaticShift, repeatLick, sixes, sequence, fourSequence, risingFlurry, sweep, noise,
                           turning, flurry,     // (0.116.0: turning cells, the rhythm kept; sextuplet flurries falling)
                           repeatedBend, chordArpeggio, pedalHook,
                           lowPedal, tremoloRun,
                           // (0.133.0, the owner's Van Halen solos) a cell moved with each chord onto its third; one note
                           // held, then struck faster and faster; a staircase of repeated notes; legato cells in the key's
                           // box; three-note cells cycled in sextuplets; a bent note and two fourths cycled in threes
                           chordCell, accelerate, stairs, boxCells, cycledCells, fourthCycle,
                           // (round two) bends struck every dotted quarter, then a chromatic fall in triplets; major
                           // thirds with the chord's third on top; a bent note and fourths in eighths; one note
                           // tremolo-picked through the changes; repeated double stops answered by bends
                           dottedBends, thirdDyads, bentRiff, tremoloPedal, dyadBurst,
                           // (0.134.0, the owner's Pantera solos) diminished cells climbing by fourths, then a top note
                           // struck four times and dropped; three-note cells climbing a scale step a beat; a one-beat
                           // pull-off cell and a bend looped; a pedal under a line climbing on; fiery thirds (cells
                           // cycled, the climb, then cells a half step lower each beat); bent cells for slow songs
                           // (pre-bends let down, a note shaken between two bends); one bend struck again and again
                           dimCells, cellClimb, cellLoop, pedalClimb, fire, bentCells, sameBend,
                           // (the rest of the Pantera ideas) cells of a half step and a major third moved up a fourth
                           // each beat; diminished triplets climbing a minor third each beat; the minor and major
                           // third trilled under a top note, harmonised a minor third under; two-beat cells (a note,
                           // a half-step bend into the next, held) climbing a scale step each time
                           tritoneCells, dimTriplets, thirdTrill, risingBentCells,
                           // (0.135.0, the owner's Oasis, Motley Crue and Dream Theater solos) repeated notes climbing
                           // the scale, sixteenths then thirty-seconds; a high note dived, then a fall, played twice; a
                           // low root, an inner note walking down and the high root in sextuplets; one rising six-note
                           // cell looped unchanged; an eighth and a neighbour turn a scale step lower each beat;
                           // six-note cells of one contour (up three, back two), mirrored, moved on each beat; a
                           // four-note cell looped across the sextuplets, then a six-note one looped, then another; a
                           // high pair over a low note falling a step a beat, then a run up; legato thirty-seconds
                           // leaping an octave and running down; cells played twice, then moved a fourth (sixteenths
                           // into sextuplets; one cell looped at the peak); the chord's triad up and down in sextuplets
                           // with a half-step trill between; six-note stepwise cells moved up a fourth
                           tremoloClimb, diveCells, sandwich, sextupletLoop, turns, contourCells, cellDisplacement,
                           pedalDescent, legatoRuns, progCells, triadCells, fourthCells,
                           // (and) sixteenths up the scale from the bottom, two octaves; a three-note cell looped in
                           // straight sixteenths (three against four)
                           climbRun, threeOverFour,
                           // (0.136.0, the owner's Stone Temple Pilots solos) a four-note sprint up two octaves into a
                           // bend struck again and again, then sixteenth runs back down; a chord-tone arpeggio launched
                           // from the bottom to the top, then one high note struck six times, bent wider each time
                           sprint, launch };   // (0.129.0: the low tonic picked under a climbing line; tremolo moving along the scale)   // (0.128.0: the same bend struck again and again, climbing;
                                                                       // arpeggios chasing the chords; a pedal note under a moving line)
        // (0.128.0) How a solo ends: held with vibrato (as before), bent up into the root or fifth and held, a fall-off,
        // a whammy dive, dropped to the low root back into the riff, the top note repeated, a triplet climb out.
        enum class Ending { held, bendUp, fallOff, dive, dropLow, repeatedTop, tripletClimb, trillFall,
                            harmonicDives, divedDyad,
                            steppingDown,
                            bendThenDive, squealOut, tremoloDyads,
                            // (0.135.0) the high root bent into again and again in eighths and held; the high root
                            // pre-bent and let down slowly; three quarters walking up into the root; the root in
                            // octaves with the bar pulsing; the low root dived; a climb into a long top root; held notes
                            // falling a scale step a bar, each pre-bent and let down
                            unisonChant, slowRelease, walkUp, octaveDip, lowDive, climbToHold, fallingReleases,
                            // (0.136.0) two short muted chord stabs back into the riff; the key's fifth struck on the
                            // and of four each bar over the last bars, bent up into from a half step; the low flat
                            // seven bent slowly up into the root
                            stabs, fifthPedal, slowBendRoot,
                            // (0.207.0) power chords in sixteenths over the last two beats; power chords falling a half
                            // step each sixteenth into the low tonic over the last bar or so
                            powerChordStabs, chromaticFifthsFall };
        // (0.135.0) A style that writes (part of) its solo its own way: the phrase plan then carries on from where it
        // stops, or (whole) nothing is left for it.
        enum class Writer { none, fixedHead, callOpening, pickedHymn, oneTrick, steppingCalls, preBendOpening, gearStream, barOstinato,
                            vampFlow,
                            // (0.162.0, the round-four songs' solos) each writes the whole solo
                            threesBlocks, riffTalk, riffDoubleStop, tremoloTalk, stutterBreak, twinThirds, swayingThirds, stillCell,
                            // (0.207.0, the round-six songs' solos) each writes the whole solo and its own last note
                            holdPedalTwin, panelsChug, sequenceTwinArps, trillHold, wahWaves, majorRub, octaveCries, lateCalls, cellsUp, stopTime,
                            chordStabs, bluesCurls, pickupQuarter, unpluggedStream, tripletHammer, tuneDown, warpedRiff, sungTwice, seesaw, fourBends,
                            // (0.246.0, round ten's solos)
                            slideCalls, twinOctaves, scoopBallad, hookChanges, tremoloFlurry, bendsBursts,
                            // (0.260.0, round eleven's solos)
                            fifthSeesaw, chromaticSighs, tuneInQuarters, unisonTwinRuns, stutterTrill, repeatedDown, dottedRepeats, triadCells,
                            cellsTurnsSweeps, twinPickupsTurns, cleanStopsTwinThirds, runsThenSweeps, chromaticClimbsTwinTremolo, heldFlutterDimCells,
                            sparseCries, stutterThrees, pickupsToPeaks, heldPeaksFalls, bentDyadsCell, stopStartThrees, pickupPushes, rollingCells };   // (0.136.0: sixteenth runs landing on held tension notes bent into the chord)   // (0.134.0: bent into the root and dived; a low dyad squealed up; tremolo dyads over a pedal)   // (0.133.0 round two: held notes stepping down the chord, each in a beat early)   // (0.133.0: harmonics dived stepping down; thirds climbing into a dived double stop)   // (0.129.0: trilled, then fallen off)
        struct Profile
        {
            bool sixth = false, ninth = false, flatFive = false, majorOnMajor = false, curls = false;
            bool majorThird = false, aeolian = false;                   // (0.67.0) the major 3rd over minor; natural minor's 2 and b6
            bool pinchSqueals = false, scream = false, upbeatEntry = false, endHigh = false;   // (0.67.0)
            // (0.68.0) thirds for double stops (else 6ths); one whammy dip; melody behind the beat; the blue b3 and b7
            // over major chords; bends bigger as the solo goes; the last burst outside the key.
            bool thirdDoubleStops = false, dip = false, blueOnMajor = false, escalate = false, outburst = false;
            double lateBeats = 0.0;
            // (0.69.0) gypsy colour (natural minor's 2 and b6, harmonic minor's 7); phrase ends on the chord's 3rd;
            // the higher statement harmonised a 3rd above; a tense half step above each phrase's last note; bends left
            // a little short (a rub against the chord); the motif restated (an octave up in the second half); a
            // chromatic passing note now and then; vibrato only on the last note; no legato.
            bool gypsy = false, thirdTargets = false, harmonyThirds = false, tension = false, shortBends = false,
                 restate = false, chromaticPassing = false, vibratoLastOnly = false;
            float startDensity = 4.0f, peakDensity = 10.0f;   // notes a bar
            double restBeats = 1.0;                            // between phrases
            int phraseBars = 2;
            Burst burst = Burst::run;
            float burstFrom = 0.5f;                            // along the solo
            bool burstEveryOther = true;                       // else only the phrase before the last
            float bendChance = 0.5f;
            std::vector<std::pair<float, float>> bends;        // semitones, weight (over a whole step: only late)
            float bigFrom = 0.6f;
            float vibrato = 1.0f, vibratoSkip = 0.0f;
            float swing = 0.5f;                                // 0.5 straight; 16ths unless swing8
            bool swing8 = false;
            int climb = 12;                                    // semitones up over the solo
            bool doubleStops = false, tremolo = false, harmonics = false, dive = false, legato = true;
            // (0.116.0, the owner's Pink Floyd and Guns N' Roses solos) The phrase plan: the pickups' notes a beat
            // (0: from the old start and peak densities), the held landing note's length, how long a pickup runs,
            // how often a phrase lands on beat 1 (else beat 3 or the last eighth, tied over), a real rest's chance,
            // the register's peak along the solo, the waves (-1: from the burst settings), bends and vibrato on held
            // notes, pre-bends released, and the habits of the new styles.
            float notesPerBeat = 0.0f;
            double holdMin = 1.5, holdMax = 3.0, pickupMax = 2.0;
            float landBeat1 = 0.4f, restChance = 0.25f, peakAt = 0.7f;
            int waves = -1;
            float releaseShare = 0.1f, vibratoHeld = 0.75f;
            bool falling = false, octaveDownLate = false, twoSpeed = false, lickTwice = false, rakes = false, graceNotes = false,
                 walkDown = false, openHeld = false, noSixteenths = false, repeatPair = false, cycleTheme = false,
                 landThirdFifth = false, fourthDoubleStops = false;
            float seqShare = 0.0f;
            // (0.128.0, the owner's Metallica and Def Leppard solos) Bends aimed at the notes that sing over the chord
            // (root, fifth, the minor key's fourth; over a major chord the third and the sixth too); a slide into a
            // phrase's first note and a fall-off out of a held one now and then; the first and last notes held long;
            // a busy start that cools down; the climax written as repeated bends; the endings (empty: held, as before).
            bool aimedBends = true, longEnds = true, hotStart = false, climaxRepeatedBends = false;
            float slideShare = 0.2f, fallShare = 0.06f;
            std::vector<std::pair<Ending, float>> endings;
            // (0.129.0, round two) A twin lead's harmony (thirds, fourths or octaves by the take), every note doubled
            // an octave, the eastern colour (phrygian dominant: b2, 3, b6), anthem bends (the note struck, then bent
            // slowly up into it again), and the shares of whammy dives at phrase ends, whammy wobbles and trills on
            // held notes.
            bool twin = false, octaveDouble = false, phrygianDominant = false, unisonBends = false;
            float diveShare = 0.0f, wobbleShare = 0.0f, trillShare = 0.0f;
            // (0.133.0, the owner's Van Halen solos) In on the downbeat with a high harmonic scooped up into with the
            // whammy; a two-note pickup thrown two octaves under the phrase now and then; the whammy scooping into
            // phrases' first notes and held notes (from 2, 3 or 12 under, in 0.06 s).
            bool screamEntry = false, throws = false;
            float scoopShare = 0.0f;
            // (round two) the rock vamp's scale (the key's 1 2 4 5 b7: no third at all); one long busy passage a
            // third of the solo long in its middle (the ABA solo's B part).
            bool noThird = false, middlePart = false;
            // (0.134.0, the owner's Pantera solos) whammy squeals at phrase ends (pull-ups of 6 to 8 on a low note, so
            // many in 16 bars); the busy passages as blocks starting on four-bar lines; where the waves go (empty: the
            // usual places) and how many bars each lasts (0: the usual).
            // (the rest of the Pantera ideas) four bars of held notes on the key's root and flat five rising a tritone a
            // bar; the first half one held note a chord, each in an eighth early with a rake; the last quarter an
            // octave lower; a long silence after the first
            // phrase; one over-bend past halfway; a twin an octave and a third over; a scoop always this size.
            bool tritoneOpening = false, heldChordOpening = false, lowLastQuarter = false,
                 longFirstRest = false, oneOverbend = false, twinTenth = false;
            float scoopAmount = 0.0f;
            int squeals = 0, waveBars = 0;
            bool blocks = false;
            std::vector<float> waveAts;
            // (0.135.0, the owner's Oasis, Motley Crue and Dream Theater solos) The waves' passages in turn (empty: the
            // one `burst`); the second phrase the first again an octave up (with its octave doubled where asked);
            // bends aimed at the key's root and fifth (and the major key's third) whatever the chord; the eastern
            // scale on each chord's own root; no bends at all; phrases landing on the chord's
            // ninth; the first third of the solo calm; landings tied over the bar line; the opening call answered,
            // each answer two scale steps higher; held notes on a note the next chord shares; two guitars trading
            // turns of these bars (cycled; the second's turns on the lane's second track); the minor pentatonic on
            // the key's own tonic in a major key too; the style's own writer.
            std::vector<Burst> burstList;
            bool octaveRestate = false, restateInOctaves = false, keyAims = false, chordRootPhrygian = false, noBends = false,
                 ninthTargets = false, calmFirst = false, tiedLandings = false, climbingCalls = false,
                 commonTones = false, minorOnTonic = false, halfStepShortBends = false;
            std::vector<int> turnBars;
            // (0.136.0, the owner's Stone Temple Pilots solos) The bend's size by the note it starts on (the 4th and b7 a
            // whole step, the 5th a minor third, the 6th, b3 and b5 a half step, the root now and then a major third);
            // double stops an octave under; a small whammy dip on held notes now and then; the sour scale (the key's
            // 1 2 4 5 b6 6); landings on the chord's 2nd, 4th or 6th now and then; low chord stabs between phrases (the
            // soloist keeps playing rhythm); the dip to the bottom before the launch (along the solo); mixolydian on
            // the key's tonic; down in the riff's register.
            bool bendByDegree = false, octaveDoubleStops = false, sourScale = false, colourLandings = false, lowStabs = false,
                 mixolydian = false, lowRegister = false;
            float dipShare = 0.0f, valleyAt = 0.0f, graceShare = 0.5f;   // (graceShare: the grace notes' chance)
            int turnsLow = 0;          // (1: the second turn an octave down; 2: all the second guitar's)
            float fallAmount = 5.0f;   // (the fall-off out of a held note)
            Writer writer = Writer::none;
            // (0.162.0) The last note: the last chord's root (0, as before), the key's tonic (1), the last chord's third
            // (2), the key's minor third (3) (the round-four songs' solos end on the key's note over a moving chord).
            int endTone = 0;
            // (0.207.0) The last note as the writer left it (no other pitch, no landing struck again on the last chord,
            // its effect kept); power chords falling into the tonic for the odd takes.
            bool lastAsWritten = false, fifthsFallOnOdd = false;
            const char* description = "";
        };

        Profile profileOf (SoloStyle s)
        {
            Profile p;
            switch (s)
            {
                case SoloStyle::soaringBends:
                    p.sixth = p.ninth = p.majorOnMajor = true;
                    p.startDensity = 3.0f; p.peakDensity = 9.0f; p.restBeats = 1.5; p.phraseBars = 2;
                    p.notesPerBeat = 1.0f;   // (0.116.0: slow and spacious)
                    p.burst = Burst::run; p.burstFrom = 0.7f; p.burstEveryOther = false;
                    p.bendChance = 0.65f; p.bends = { { 2.0f, 1.0f }, { 1.0f, 0.4f }, { 3.0f, 0.3f }, { 4.0f, 0.15f } }; p.bigFrom = 0.55f;
                    p.vibrato = 0.6f; p.vibratoSkip = 0.3f; p.climb = 12;
                    p.description = "Slow and spacious: a singing motif that keeps coming back, long notes bent slowly into their pitch, "
                                    "restrained vibrato, climbing to big bends and one short fast run near the end";
                    break;
                case SoloStyle::rockSwagger:
                    p.sixth = p.ninth = p.flatFive = p.majorOnMajor = true;
                    p.startDensity = 5.0f; p.peakDensity = 12.0f; p.restBeats = 1.0; p.phraseBars = 1;
                    p.burst = Burst::cell; p.burstFrom = 0.45f;
                    p.bendChance = 0.55f; p.bends = { { 2.0f, 1.0f }, { 1.0f, 0.6f }, { 3.0f, 0.2f } };
                    p.vibrato = 1.0f; p.swing = 0.62f; p.climb = 7; p.doubleStops = true; p.tremolo = true;
                    p.description = "Loose, swung bluesy rock: short call-and-response phrases, the major 6th and both thirds, "
                                    "6th double stops, slides and pull-offs, wide vibrato, repeated licks midway";
                    break;
                case SoloStyle::tapAndDive:
                    p.sixth = p.flatFive = p.majorOnMajor = true;
                    p.startDensity = 4.0f; p.peakDensity = 14.0f; p.restBeats = 1.0; p.phraseBars = 1;
                    p.burst = Burst::tapping; p.burstFrom = 0.25f;
                    p.bendChance = 0.45f; p.bends = { { 2.0f, 1.0f }, { 1.0f, 0.3f }, { 3.0f, 0.3f }, { 4.0f, 0.3f } }; p.bigFrom = 0.4f;
                    p.vibrato = 1.0f; p.swing = 0.56f; p.swing8 = true; p.climb = 12; p.tremolo = p.harmonics = p.dive = true;
                    p.description = "Melodic phrases traded with tapped arpeggios that follow the chords, legato runs, harmonics, "
                                    "wide vibrato and big bends, ending on a pinch harmonic and a whammy dive";
                    break;
                case SoloStyle::bluesHammer:
                    p.sixth = p.ninth = p.flatFive = p.majorOnMajor = p.curls = true;
                    p.startDensity = 5.0f; p.peakDensity = 14.0f; p.restBeats = 0.75; p.phraseBars = 1;
                    p.burst = Burst::displaced; p.burstFrom = 0.35f;
                    p.bendChance = 0.55f; p.bends = { { 2.0f, 1.0f }, { 1.0f, 0.4f }, { 3.0f, 0.3f }, { 4.0f, 0.2f }, { 5.0f, 0.1f } };
                    p.vibrato = 0.9f; p.climb = 12; p.climaxRepeatedBends = true;   // (0.128.0: the climax its description promised)
                    p.description = "Bluesy and loose: major and minor mixed, flat thirds curled sharp, licks repeated so they "
                                    "shift against the bar, crammed bursts, big over-bends and a climax of repeated bends";
                    break;
                case SoloStyle::screamAndDive:
                    // (0.134.0: put right from the owner's Pantera files: whole steps, no major third over the minor, no
                    // rests to speak of, diminished cells climbing by fourths instead of a fret at a time, squeals.)
                    p.flatFive = true;
                    p.startDensity = 4.0f; p.peakDensity = 14.0f; p.restBeats = 0.5; p.restChance = 0.03f; p.phraseBars = 1;
                    p.burst = Burst::dimCells; p.burstFrom = 0.3f; p.blocks = true;
                    p.bendChance = 0.6f; p.bends = { { 2.0f, 1.0f }, { 3.0f, 0.25f }, { 1.0f, 0.15f }, { 4.0f, 0.1f } }; p.bigFrom = 0.5f;
                    p.vibrato = 1.3f; p.climb = 14; p.dive = p.scream = true; p.squeals = 3; p.slideShare = 0.0f; p.fallShare = 0.0f;
                    p.description = "Aggressive groove-metal lead: the blues scale with the flat five, whole-step bends, diminished "
                                    "cells climbing by fourths in blocks, whammy squeals at phrase ends, a harmonic screamed up "
                                    "with the bar and a dive bomb to end";
                    break;
                case SoloStyle::thrashFire:
                    p.flatFive = true;
                    p.startDensity = 5.0f; p.peakDensity = 14.0f; p.restBeats = 0.75; p.phraseBars = 2;
                    p.burst = Burst::repeatLick; p.burstFrom = 0.3f;
                    p.bendChance = 0.45f; p.bends = { { 2.0f, 1.0f }, { 1.0f, 0.5f }, { 3.0f, 0.2f } };
                    p.vibrato = 1.2f; p.climb = 14; p.upbeatEntry = p.endHigh = true;
                    p.description = "Thrash pentatonic fire: in on an upbeat with a vocal-like melody, then a picked triplet lick "
                                    "repeated so it drifts across the bar, wide vibrato, ending high";
                    break;
                case SoloStyle::pinchSqueal:
                    p.flatFive = p.majorOnMajor = true;
                    p.startDensity = 4.0f; p.peakDensity = 16.0f; p.restBeats = 1.0; p.phraseBars = 1;
                    p.burst = Burst::sixes; p.burstFrom = 0.45f;
                    p.bendChance = 0.5f; p.bends = { { 2.0f, 1.0f }, { 3.0f, 0.3f }, { 1.0f, 0.3f } };
                    p.vibrato = 1.6f; p.climb = 12; p.pinchSqueals = true;
                    p.description = "Heavy pentatonic: a melody first, then picked six-note runs down the boxes near the end, "
                                    "pinch-harmonic squeals in the gaps, very wide vibrato on every phrase end";
                    break;
                case SoloStyle::progPrecision:
                    // (0.135.0: put right from the owner's Dream Theater files: the pentatonic and the 2 (the minor sixth
                    // rare), hardly a rest, long streams of cells played twice and moved a fourth or an octave, sixteenths
                    // shifting into sextuplets at the bar line, one cell looped at the peak, few bends and none in streams.)
                    p.ninth = p.endHigh = true;
                    p.notesPerBeat = 1.5f; p.holdMin = 1.0; p.holdMax = 1.5; p.landBeat1 = 0.2f; p.phraseBars = 1;
                    p.restChance = 0.03f; p.restBeats = 0.5; p.waves = 2; p.waveBars = 3; p.waveAts = { 0.4f, 0.8f };
                    p.burst = Burst::progCells;
                    p.bendChance = 0.2f; p.bends = { { 2.0f, 1.0f }, { 1.0f, 0.4f } };
                    p.vibrato = 0.9f; p.climb = 14; p.slideShare = 0.0f;
                    p.endings = { { Ending::bendUp, 0.5f }, { Ending::held, 0.5f } };
                    p.description = "Precise and composed: held melody notes chained without rests, then long streams of cells "
                                    "played twice and moved up a fourth or an octave, shifting from sixteenths into sextuplets, "
                                    "one cell looped at the peak, and the top note held to end";
                    break;
                case SoloStyle::glamFlash:
                    // (0.135.0: put right from the owner's Motley Crue files: a slow, held start, the first phrase again
                    // an octave up, whole-step bends, no rests, no double stops in thirds, the fast part a tremolo-picked
                    // climb late, and a whole bar on the top root let down from a bend.)
                    p.octaveRestate = true;
                    p.notesPerBeat = 1.1f; p.holdMin = 1.5; p.holdMax = 3.0; p.phraseBars = 2;
                    p.restChance = 0.03f; p.restBeats = 0.5; p.waves = 2; p.waveBars = 2; p.waveAts = { 0.6f, 0.84f };
                    p.burst = Burst::tremoloClimb;
                    p.bendChance = 0.6f; p.bends = { { 2.0f, 1.0f }, { 3.0f, 0.15f } }; p.bigFrom = 0.5f;
                    p.vibrato = 1.3f; p.climb = 12; p.slideShare = 0.05f;
                    p.endings = { { Ending::slowRelease, 1.0f } };
                    p.description = "Glam hard rock: held notes and whole-step bends shaken wide, the first phrase again an "
                                    "octave up, hardly a rest, a tremolo-picked climb late in the solo and a whole bar on the "
                                    "top root let down from a bend";
                    break;
                case SoloStyle::sleazeBlues:
                    // (0.135.0: put right from the owner's Motley Crue files: a triplet shuffle, no flat five, no whammy
                    // dip, no quick run; lines falling, the minor third leaned on, whole-step bends.)
                    p.curls = p.noSixteenths = p.swing8 = true; p.swing = 0.67f;
                    p.notesPerBeat = 1.35f; p.holdMin = 1.5; p.holdMax = 3.0; p.phraseBars = 2;
                    p.restChance = 0.05f; p.restBeats = 0.5; p.waves = 0;
                    p.bendChance = 0.55f; p.bends = { { 2.0f, 1.0f } };
                    p.vibrato = 1.1f; p.climb = 7; p.slideShare = 0.05f;
                    p.endings = { { Ending::bendUp, 1.0f } };
                    p.description = "A bluesman's melody you could hum, in a triplet shuffle: phrases and their answers falling "
                                    "more than rising, the minor third leaned on, a whole-step bend held on most bars, and a "
                                    "bend into the root to finish";
                    break;
                case SoloStyle::topHatMelody:
                    p.flatFive = p.majorOnMajor = true;
                    p.startDensity = 3.5f; p.peakDensity = 12.0f; p.restBeats = 1.0; p.phraseBars = 1;
                    p.burst = Burst::fourSequence; p.burstFrom = 0.5f;
                    p.bendChance = 0.6f; p.bends = { { 2.0f, 1.0f }, { 1.0f, 0.4f }, { 3.0f, 0.3f } }; p.bigFrom = 0.5f;
                    p.vibrato = 1.2f; p.climb = 12; p.lateBeats = 0.03;
                    p.description = "Melody first: slow, loose bends and held notes laid back behind the beat, a motif played again "
                                    "higher, then a wilder second half of four-note sequences climbing the scale";
                    break;
                case SoloStyle::purpleScream:
                    p.majorOnMajor = p.blueOnMajor = true;
                    p.startDensity = 2.5f; p.peakDensity = 12.0f; p.restBeats = 1.5; p.phraseBars = 2;
                    p.burst = Burst::risingFlurry; p.burstFrom = 0.4f;
                    p.bendChance = 0.7f; p.bends = { { 2.0f, 1.0f } };
                    p.vibrato = 1.4f; p.climb = 14; p.escalate = p.outburst = p.endHigh = true;
                    p.description = "Restrained, then soaring: a motif brought back higher each time, bends bigger every time, "
                                    "rising flurries, one outburst outside the key at the peak and a screaming held high note";
                    break;
                case SoloStyle::gypsyShred:
                    p.gypsy = p.thirdTargets = p.harmonyThirds = p.dip = true;
                    p.startDensity = 4.0f; p.peakDensity = 14.0f; p.restBeats = 1.0; p.phraseBars = 1;
                    p.burst = Burst::sweep; p.burstFrom = 0.3f;
                    p.bendChance = 0.5f; p.bends = { { 2.0f, 1.0f }, { 1.0f, 0.3f }, { 12.0f, 0.15f } }; p.bigFrom = 0.6f;
                    p.vibrato = 1.2f; p.climb = 12; p.legato = false;
                    p.description = "Melody first, landing on the chords' thirds, with gypsy-jazz minor colour; the higher phrases "
                                    "harmonised a third above; picked sweeps of the chords' arpeggios, octave bends and a whammy dip";
                    break;
                case SoloStyle::tensionRelease:
                    p.flatFive = p.tension = true;
                    p.startDensity = 4.0f; p.peakDensity = 12.0f; p.restBeats = 1.0; p.phraseBars = 1;
                    p.burst = Burst::run; p.burstFrom = 0.45f;
                    p.bendChance = 0.55f; p.bends = { { 2.0f, 1.0f }, { 1.0f, 0.4f }, { 3.0f, 0.2f } };
                    p.vibrato = 1.2f; p.climb = 14;
                    p.description = "Note choice over speed: high, clean legato phrases, each ending on a dissonant note a half step "
                                    "above its target before it resolves, clean picked runs held back for later";
                    break;
                case SoloStyle::torturedBends:
                    p.sixth = p.majorThird = p.shortBends = p.harmonyThirds = true;
                    p.startDensity = 3.0f; p.peakDensity = 8.0f; p.restBeats = 1.5; p.phraseBars = 2;
                    p.burst = Burst::run; p.burstFrom = 0.5f; p.burstEveryOther = false;
                    p.bendChance = 0.75f; p.bends = { { 2.0f, 1.0f }, { 1.0f, 0.4f } };
                    p.vibrato = 1.5f; p.climb = 7;
                    p.description = "Short and singable, a scene change in the song: slow bends held so they rub against the chord, "
                                    "wide dark vibrato, a phrase harmonised a third above, one quick legato burst";
                    break;
                case SoloStyle::grungeMelody:
                    // (0.136.0: put right from the owner's Stone Temple Pilots files: busier, hardly a rest, vibrato on every
                    // held note, half-step bends as common as whole steps, notes slid off an octave, landings now and then
                    // on the chord's 2nd, 4th or 6th; no tune restated, no noise bursts, no random chromatic notes.)
                    p.tiedLandings = p.colourLandings = p.halfStepShortBends = true;
                    p.notesPerBeat = 1.8f; p.holdMin = 1.0; p.holdMax = 2.5; p.landBeat1 = 0.3f; p.phraseBars = 1;
                    p.restChance = 0.05f; p.restBeats = 0.5; p.waves = 1; p.waveBars = 1; p.waveAts = { 0.8f };
                    p.burst = Burst::run; p.peakAt = 0.6f; p.climb = 12;
                    p.bendChance = 0.45f; p.bends = { { 2.0f, 0.55f }, { 1.0f, 0.45f }, { 3.0f, 0.1f } }; p.releaseShare = 0.2f;
                    p.vibrato = 0.5f; p.vibratoHeld = 0.9f; p.fallShare = 0.08f; p.fallAmount = 12.0f; p.slideShare = 0.1f;
                    p.description = "Loose and singing: phrases in off the beat and tied over the bar line, half-step bends as "
                                    "common as whole steps, vibrato on every held note, a note slid off an octave now and then, "
                                    "one falling run near the end";
                    break;
                // (0.116.0) From the owner's Pink Floyd and Guns N' Roses solos (shapes only; our names).
                case SoloStyle::singingBends:
                    p.sixth = p.ninth = true;
                    p.notesPerBeat = 0.9f; p.holdMin = 2.0; p.holdMax = 4.5; p.pickupMax = 1.5; p.landBeat1 = 0.35f;
                    p.waves = 0; p.peakAt = 0.6f; p.climb = 12; p.restChance = 0.2f; p.restBeats = 2.0;
                    p.bendChance = 0.65f; p.bends = { { 2.0f, 1.0f }, { 1.0f, 0.2f }, { 3.0f, 0.12f } }; p.bigFrom = 0.4f;
                    p.releaseShare = 0.3f; p.vibrato = 0.8f;
                    p.description = "Few notes: each phrase a short pickup into one long note bent into its pitch with vibrato, "
                                    "some bent before they're struck and let down; it peaks past halfway and comes back down";
                    break;
                case SoloStyle::shuffleConversation:
                    p.ninth = p.curls = p.majorOnMajor = true;
                    p.swing = 0.667f; p.swing8 = true; p.noSixteenths = true;
                    p.notesPerBeat = 1.2f; p.holdMin = 1.5; p.holdMax = 3.0; p.pickupMax = 2.0; p.landBeat1 = 0.2f;
                    p.waves = 0; p.peakAt = 0.78f; p.climb = 12; p.repeatPair = true; p.restChance = 0.3f;
                    p.bendChance = 0.55f; p.bends = { { 2.0f, 1.0f }, { 1.0f, 0.25f } };
                    p.releaseShare = 0.05f; p.vibrato = 1.0f;
                    p.description = "A blues shuffle in triplets, about a note a beat: phrases in off the beat, a call and its "
                                    "answer played twice, held bends to the fifth and the root, the last third higher";
                    break;
                case SoloStyle::slowBuildRakes:
                    p.ninth = true;
                    p.notesPerBeat = 1.4f; p.holdMin = 1.5; p.holdMax = 3.0; p.landBeat1 = 0.3f;
                    p.waves = 2; p.burst = Burst::flurry; p.peakAt = 0.7f; p.climb = 10; p.rakes = true;
                    p.bendChance = 0.45f; p.bends = { { 1.0f, 1.0f }, { 2.0f, 0.9f }, { 3.0f, 0.3f } }; p.bigFrom = 0.5f;
                    p.releaseShare = 0.15f; p.vibrato = 0.9f;
                    p.description = "A slow build for a ballad: sparse at first, then waves of fast falling flurries with chord "
                                    "rakes between them, the biggest wave past halfway, ending on a held root";
                    break;
                case SoloStyle::fallingMajorMelody:
                    p.majorOnMajor = p.falling = p.graceNotes = p.landThirdFifth = true;
                    p.notesPerBeat = 1.2f; p.holdMin = 2.0; p.holdMax = 4.0; p.pickupMax = 1.5; p.landBeat1 = 0.8f;
                    p.waves = 0; p.climb = 14; p.restChance = 0.0f;
                    p.longEnds = false;   // (0.128.0: a tune sung from the top down, phrase by phrase: no long first note)
                    p.bendChance = 0.4f; p.bends = { { 2.0f, 1.0f }, { 1.0f, 0.5f } };
                    p.releaseShare = 0.3f; p.vibrato = 0.8f;
                    p.description = "A major-key melody sung from the top down: phrases from the and of three into a held third "
                                    "or fifth, each lower than the last, quick grace notes into the held notes";
                    break;
                case SoloStyle::sungInTheGaps:
                    p.majorOnMajor = p.graceNotes = p.cycleTheme = p.octaveDownLate = p.noSixteenths = true;
                    p.notesPerBeat = 1.3f; p.holdMin = 2.0; p.holdMax = 3.0; p.pickupMax = 2.0; p.landBeat1 = 0.3f;
                    p.waves = 0; p.climb = 7; p.restChance = 0.15f;
                    p.longEnds = false;   // (0.128.0: a singable tune that comes round with the chords)
                    p.bendChance = 0.3f; p.bends = { { 2.0f, 1.0f }, { 1.0f, 0.7f } };
                    p.releaseShare = 0.35f; p.vibrato = 0.8f;
                    p.description = "A singable eighth-note melody starting mid-bar, played again when the chords come round, "
                                    "the second half an octave lower, grace notes from a whole step under";
                    break;
                case SoloStyle::rollingSequences:
                    p.sixth = p.ninth = p.majorThird = p.openHeld = true;
                    p.notesPerBeat = 1.8f; p.holdMin = 1.5; p.holdMax = 2.5; p.landBeat1 = 0.5f;
                    p.waves = 3; p.burst = Burst::turning; p.peakAt = 0.75f; p.climb = 14; p.seqShare = 0.3f; p.restChance = 0.1f;
                    p.bendChance = 0.35f; p.bends = { { 2.0f, 1.0f } };
                    p.vibrato = 1.0f;
                    p.description = "Opens on one held low note, then builds in waves of turning cells (the rhythm kept, the notes "
                                    "moving), sequences of the last phrase, the top past halfway and a quiet end";
                    break;
                case SoloStyle::laidBackBends:
                    p.majorOnMajor = p.noSixteenths = p.walkDown = true;
                    p.lateBeats = 0.08;
                    p.notesPerBeat = 0.8f; p.holdMin = 2.0; p.holdMax = 4.0; p.pickupMax = 1.5; p.landBeat1 = 0.4f;
                    p.waves = 0; p.peakAt = 0.75f; p.climb = 12; p.restChance = 0.15f;
                    p.bendChance = 0.7f; p.bends = { { 2.0f, 1.0f }, { 1.0f, 0.15f } };
                    p.releaseShare = 0.1f; p.vibrato = 0.9f;
                    p.description = "Sweet and behind the beat, no fast notes: slow bends up into the held notes, late vibrato, "
                                    "walking down to a long low root at the end";
                    break;
                case SoloStyle::cycleTheme:
                    p.ninth = p.cycleTheme = true;
                    p.notesPerBeat = 1.6f; p.holdMin = 1.5; p.holdMax = 3.0; p.landBeat1 = 0.4f;
                    p.waves = 2; p.burst = Burst::cell; p.peakAt = 0.85f; p.climb = 12; p.restChance = 0.1f;
                    p.bendChance = 0.55f; p.bends = { { 2.0f, 1.0f }, { 1.0f, 0.25f } };
                    p.vibrato = 1.0f;
                    p.description = "A theme that comes back every time the chords come round, with new endings, and fast repeated "
                                    "figures near the end of the later rounds";
                    break;
                case SoloStyle::twoSpeeds:
                    p.ninth = true;
                    p.notesPerBeat = 0.8f; p.holdMin = 2.0; p.holdMax = 4.0; p.landBeat1 = 0.35f;
                    p.twoSpeed = true; p.burst = Burst::cell; p.climb = 12; p.peakAt = 0.8f;
                    p.bendChance = 0.65f; p.bends = { { 2.0f, 1.0f }, { 1.0f, 0.2f } };
                    p.releaseShare = 0.2f; p.vibrato = 1.0f;
                    p.description = "Two halves: slow and bendy, then one fast pentatonic passage right through to the last bar";
                    break;
                case SoloStyle::lickTwice:
                    p.flatFive = p.fourthDoubleStops = p.doubleStops = p.lickTwice = true;
                    p.notesPerBeat = 2.0f; p.holdMin = 1.0; p.holdMax = 2.0; p.landBeat1 = 0.4f; p.restChance = 0.0f;
                    p.waves = 1; p.burst = Burst::cell; p.climb = 7;
                    p.bendChance = 0.45f; p.bends = { { 2.0f, 1.0f } };
                    p.vibrato = 1.0f;
                    p.description = "Blues scale over a vamp, phrases running into each other, fourth double stops, and a "
                                    "two-bar lick played twice to finish";
                    break;
                // (0.128.0, from the owner's Metallica and Def Leppard solos, shapes only; our names)
                case SoloStyle::repeatedBendClimb:
                    p.flatFive = true;
                    p.notesPerBeat = 1.5f; p.holdMin = 1.5; p.holdMax = 4.0; p.landBeat1 = 0.45f; p.phraseBars = 2;
                    p.waves = 2; p.burst = Burst::repeatedBend; p.climb = 12; p.peakAt = 0.75f;
                    p.bendChance = 0.7f; p.bends = { { 2.0f, 1.0f }, { 1.0f, 0.4f }, { 3.0f, 0.2f } };
                    p.releaseShare = 0.15f; p.vibrato = 1.1f;
                    p.endings = { { Ending::bendUp, 1.0f }, { Ending::repeatedTop, 0.6f } };
                    p.description = "Bends that aim for the root and the fifth, then the same bend struck over and over, "
                                    "each group a step higher, ending bent up into the root or on the top note hammered out";
                    break;
                case SoloStyle::chordChasingArpeggios:
                    p.aeolian = p.landThirdFifth = true;
                    p.notesPerBeat = 2.0f; p.holdMin = 1.5; p.holdMax = 3.0; p.landBeat1 = 0.5f; p.phraseBars = 2;
                    p.waves = 3; p.burst = Burst::chordArpeggio; p.climb = 12; p.peakAt = 0.7f;
                    p.bendChance = 0.45f; p.bends = { { 2.0f, 1.0f }, { 1.0f, 0.3f } };
                    p.vibrato = 1.0f;
                    p.endings = { { Ending::tripletClimb, 1.0f }, { Ending::held, 0.5f } };
                    p.description = "Melodic phrases landing on the chord's third or fifth, and fast arpeggios that follow "
                                    "every chord change, ending with a triplet climb to the top root";
                    break;
                case SoloStyle::pedalDyadHook:
                    p.sixth = p.majorOnMajor = p.doubleStops = p.fourthDoubleStops = p.repeatPair = true;
                    p.notesPerBeat = 1.5f; p.holdMin = 1.5; p.holdMax = 3.0; p.landBeat1 = 0.5f; p.phraseBars = 1;
                    p.waves = 2; p.burst = Burst::pedalHook; p.climb = 9; p.peakAt = 0.7f;
                    p.bendChance = 0.5f; p.bends = { { 2.0f, 1.0f }, { 1.0f, 0.3f } };
                    p.vibrato = 0.9f;
                    p.endings = { { Ending::repeatedTop, 1.0f }, { Ending::bendUp, 0.6f } };
                    p.description = "Hooky and melodic: short calls played twice, fourth double stops, a high pedal note picked "
                                    "between a line walking down under it, ending on the top note repeated";
                    break;
                case SoloStyle::hotStartCoolDown:
                    p.flatFive = p.hotStart = true;
                    p.notesPerBeat = 1.0f; p.holdMin = 2.0; p.holdMax = 4.5; p.landBeat1 = 0.4f; p.phraseBars = 2;
                    p.burst = Burst::run; p.climb = 12;
                    p.bendChance = 0.6f; p.bends = { { 2.0f, 1.0f }, { 1.0f, 0.3f }, { 3.0f, 0.2f } };
                    p.releaseShare = 0.2f; p.vibrato = 1.0f; p.vibratoHeld = 0.9f; p.fallShare = 0.12f;
                    p.endings = { { Ending::fallOff, 1.0f }, { Ending::held, 0.6f }, { Ending::dropLow, 0.4f } };
                    p.description = "In at full speed with a fast run high up, then calming down: longer notes, lower and "
                                    "slower, bent and shaken, ending in a fall-off, a held note or a drop back into the riff";
                    break;
                // (0.129.0, round two from the owner's Metallica and Def Leppard solos, shapes only; our names)
                case SoloStyle::unisonBendAnthem:
                    p.sixth = p.majorOnMajor = p.unisonBends = true;
                    p.notesPerBeat = 0.9f; p.holdMin = 2.0; p.holdMax = 5.0; p.landBeat1 = 0.5f; p.phraseBars = 2;
                    p.waves = 1; p.burst = Burst::run; p.climb = 9; p.peakAt = 0.75f;
                    p.bendChance = 0.5f; p.bends = { { 2.0f, 1.0f }, { 1.0f, 0.2f } };
                    p.vibrato = 0.9f; p.vibratoHeld = 0.9f;
                    p.endings = { { Ending::bendUp, 1.0f }, { Ending::held, 0.5f } };
                    p.description = "Slow and singing: long notes struck and then bent slowly up into themselves, "
                                    "wide and anthemic, one short run near the end";
                    break;
                case SoloStyle::octaveMelodyBuild:
                    p.majorOnMajor = p.sixth = p.octaveDouble = true;
                    p.notesPerBeat = 1.1f; p.holdMin = 2.0; p.holdMax = 4.0; p.landBeat1 = 0.5f; p.phraseBars = 2;
                    p.waves = 1; p.burst = Burst::run; p.climb = 9; p.peakAt = 0.85f;
                    p.bendChance = 0.15f; p.bends = { { 2.0f, 1.0f } }; p.releaseShare = 0.0f;
                    p.vibrato = 0.8f;
                    p.endings = { { Ending::held, 1.0f }, { Ending::repeatedTop, 0.5f } };
                    p.description = "A melody played in octaves, every note doubled, building from held notes to a busy end";
                    break;
                case SoloStyle::openStringPedalFire:
                    p.flatFive = true;
                    p.notesPerBeat = 2.0f; p.holdMin = 1.0; p.holdMax = 2.5; p.landBeat1 = 0.4f; p.phraseBars = 1;
                    p.waves = 3; p.burst = Burst::lowPedal; p.climb = 12; p.peakAt = 0.7f;
                    p.bendChance = 0.5f; p.bends = { { 2.0f, 1.0f }, { 1.0f, 0.4f } };
                    p.vibrato = 1.1f;
                    p.endings = { { Ending::dropLow, 1.0f }, { Ending::held, 0.5f } };
                    p.description = "Fast picking against the low tonic: the open note struck between a line climbing "
                                    "over it, aggressive bends, ending back down on the low root";
                    break;
                case SoloStyle::twinLeadHarmony:
                    p.aeolian = p.twin = true;
                    p.notesPerBeat = 1.5f; p.holdMin = 1.5; p.holdMax = 3.0; p.landBeat1 = 0.5f; p.phraseBars = 2;
                    p.waves = 2; p.burst = Burst::run; p.climb = 9; p.peakAt = 0.7f;
                    p.bendChance = 0.45f; p.bends = { { 2.0f, 1.0f }, { 1.0f, 0.3f } };
                    p.vibrato = 1.0f;
                    p.endings = { { Ending::held, 1.0f }, { Ending::bendUp, 0.4f } };
                    p.description = "One guitar alone, then two in harmony (thirds, fourths or octaves by the take): on a "
                                    "LEAD lane with two tracks the second plays the harmony";
                    break;
                case SoloStyle::easternTremoloStorm:
                    p.phrygianDominant = true;
                    p.notesPerBeat = 1.5f; p.holdMin = 1.5; p.holdMax = 3.0; p.landBeat1 = 0.4f; p.phraseBars = 2;
                    p.waves = 2; p.burst = Burst::tremoloRun; p.climb = 12; p.peakAt = 0.7f;
                    p.bendChance = 0.4f; p.bends = { { 1.0f, 1.0f }, { 2.0f, 0.8f } };
                    p.vibrato = 1.2f; p.diveShare = 0.1f;
                    p.endings = { { Ending::dive, 1.0f }, { Ending::held, 0.5f } };
                    p.description = "An eastern colour (the flat second and the major third over the minor): tremolo-picked "
                                    "notes moving along the scale, half-step bends, a dive to end";
                    break;
                case SoloStyle::whammyWail:
                    p.flatFive = true;
                    p.notesPerBeat = 1.3f; p.holdMin = 1.5; p.holdMax = 3.5; p.landBeat1 = 0.4f; p.phraseBars = 2;
                    p.waves = 2; p.burst = Burst::run; p.climb = 12; p.peakAt = 0.7f;
                    p.bendChance = 0.45f; p.bends = { { 2.0f, 1.0f }, { 1.0f, 0.3f } };
                    p.vibrato = 1.1f; p.diveShare = 0.25f; p.wobbleShare = 0.3f;
                    p.endings = { { Ending::dive, 1.0f }, { Ending::fallOff, 1.0f } };
                    p.description = "The whammy bar everywhere: held notes shaken, phrase ends dived away, a dive or a "
                                    "fall-off to finish";
                    break;
                case SoloStyle::trillFallTag:
                    p.majorOnMajor = p.sixth = true;
                    p.notesPerBeat = 1.4f; p.holdMin = 2.0; p.holdMax = 3.5; p.landBeat1 = 0.5f; p.phraseBars = 2;
                    p.waves = 1; p.burst = Burst::cell; p.climb = 9; p.peakAt = 0.75f;
                    p.bendChance = 0.4f; p.bends = { { 2.0f, 1.0f }, { 1.0f, 0.3f } };
                    p.vibrato = 0.9f; p.trillShare = 0.3f; p.fallShare = 0.2f;
                    p.endings = { { Ending::trillFall, 1.0f } };
                    p.description = "Held notes trilled with the note above, phrases falling away at their ends, and a tag "
                                    "that trills and falls off to finish";
                    break;
                // (0.133.0, the owner's Van Halen solos, shapes only. Every one: phrases running into each other
                // (rests of half a beat at most, the held notes the breath), the busiest passage in the first half,
                // whole-step bends, vibrato on every held note.)
                case SoloStyle::cellWithTheChanges:
                    p.majorOnMajor = p.landThirdFifth = true;
                    p.notesPerBeat = 2.2f; p.holdMin = 1.0; p.holdMax = 2.0; p.landBeat1 = 0.5f; p.phraseBars = 2;
                    p.restChance = 0.05f; p.restBeats = 0.5;
                    p.waves = 2; p.burst = Burst::chordCell; p.climb = 10; p.peakAt = 0.5f;
                    p.bendChance = 0.35f; p.bends = { { 2.0f, 1.0f } }; p.releaseShare = 0.05f;
                    p.vibrato = 1.0f; p.vibratoHeld = 1.0f; p.slideShare = 0.3f; p.scoopShare = 0.1f; p.diveShare = 0.1f;
                    p.endings = { { Ending::divedDyad, 1.0f } };
                    p.description = "A one-bar cell of sixteenths moved with each chord so it lands on that chord's third, "
                                    "a held bend shaken with the whammy, then thirds climbing a half step at a time into a "
                                    "double stop dived away";
                    break;
                case SoloStyle::holdAndAccelerate:
                    p.flatFive = p.screamEntry = p.doubleStops = p.fourthDoubleStops = true;
                    p.notesPerBeat = 2.4f; p.holdMin = 1.0; p.holdMax = 2.5; p.landBeat1 = 0.4f; p.phraseBars = 1;
                    p.restChance = 0.05f; p.restBeats = 0.5;
                    p.waves = 2; p.burst = Burst::accelerate; p.climb = 12; p.peakAt = 0.45f;
                    p.bendChance = 0.5f; p.bends = { { 2.0f, 1.0f }, { 1.0f, 0.15f } };
                    p.vibrato = 1.1f; p.vibratoHeld = 1.0f; p.wobbleShare = 0.3f; p.scoopShare = 0.2f;
                    p.endings = { { Ending::harmonicDives, 1.0f } };
                    p.description = "In on a screaming harmonic, short bursts answered by bends, then one note held and "
                                    "shaken before it's struck faster and faster; harmonics dived away stepping down to end";
                    break;
                case SoloStyle::whammyFire:
                    p.majorOnMajor = p.hotStart = true;
                    p.notesPerBeat = 2.2f; p.holdMin = 1.0; p.holdMax = 2.0; p.landBeat1 = 0.5f; p.phraseBars = 2;
                    p.restChance = 0.05f; p.restBeats = 0.5;
                    p.waves = 2; p.burst = Burst::stairs; p.climb = 12; p.peakAt = 0.75f;
                    p.bendChance = 0.12f; p.bends = { { 2.0f, 1.0f } };
                    p.vibrato = 1.0f; p.vibratoHeld = 1.0f; p.diveShare = 0.45f; p.scoopShare = 0.4f; p.slideShare = 0.0f;
                    p.endings = { { Ending::dive, 1.0f } };
                    p.description = "In at full speed, then staircases of repeated notes, the whammy scooping into the "
                                    "held notes and diving phrase ends away, a slow climb to the top and a dive to end";
                    break;
                case SoloStyle::legatoThrows:
                    p.throws = true;
                    p.notesPerBeat = 2.4f; p.holdMin = 1.0; p.holdMax = 1.5; p.landBeat1 = 0.3f; p.phraseBars = 2;
                    p.restChance = 0.1f; p.restBeats = 0.5;
                    p.waves = 2; p.burst = Burst::boxCells; p.climb = 12; p.peakAt = 0.55f;
                    p.bendChance = 0.3f; p.bends = { { 2.0f, 1.0f }, { 1.0f, 0.15f } };
                    p.vibrato = 1.0f; p.vibratoHeld = 1.0f; p.scoopShare = 0.25f;
                    p.endings = { { Ending::tripletClimb, 1.0f } };
                    p.description = "High notes thrown against fast legato runs down to low landings, pickups two octaves "
                                    "under, cells played in place then stepped down the box, a run up into a long note to end";
                    break;
                case SoloStyle::squealsAndSextuplets:
                    p.screamEntry = p.harmonics = true;
                    p.notesPerBeat = 2.0f; p.holdMin = 1.25; p.holdMax = 2.2; p.landBeat1 = 0.5f; p.phraseBars = 1;
                    p.restChance = 0.05f; p.restBeats = 0.5;
                    p.waves = 2; p.burst = Burst::cycledCells; p.climb = 12; p.peakAt = 0.4f;
                    p.bendChance = 0.06f; p.bends = { { 2.0f, 1.0f } }; p.releaseShare = 0.0f;
                    p.vibrato = 1.0f; p.vibratoHeld = 1.0f; p.seqShare = 0.25f;
                    p.endings = { { Ending::held, 1.0f } };
                    p.description = "Harmonic squeals up high, then down into three-note cells cycled in sextuplets, a "
                                    "melody of pentatonic leaps between, every held note shaken, hardly a bend";
                    break;
                case SoloStyle::chimingFourths:
                    p.majorOnMajor = p.sixth = p.doubleStops = p.fourthDoubleStops = true;
                    p.notesPerBeat = 2.2f; p.holdMin = 1.0; p.holdMax = 2.0; p.landBeat1 = 0.5f; p.phraseBars = 1;
                    p.restChance = 0.1f; p.restBeats = 0.5;
                    p.waves = 2; p.burst = Burst::fourthCycle; p.climb = 12; p.peakAt = 0.75f;
                    p.bendChance = 0.55f; p.bends = { { 2.0f, 1.0f }, { 1.0f, 0.1f } }; p.releaseShare = 0.45f;
                    p.vibrato = 1.3f; p.vibratoHeld = 1.0f;
                    p.endings = { { Ending::bendUp, 1.0f } };
                    p.description = "Bright and major: bends struck and let down, fourths chiming as double stops, a bent "
                                    "note and two fourths cycled three against four, a high bend held to end";
                    break;
                case SoloStyle::dottedBendChain:
                    p.majorOnMajor = p.lickTwice = true;
                    p.notesPerBeat = 1.4f; p.holdMin = 1.5; p.holdMax = 3.0; p.landBeat1 = 0.5f; p.phraseBars = 2;
                    p.restChance = 0.05f; p.restBeats = 0.5;
                    p.waves = 2; p.burst = Burst::dottedBends; p.climb = 9; p.peakAt = 0.5f;
                    p.bendChance = 0.5f; p.bends = { { 2.0f, 1.0f }, { 1.0f, 0.1f } }; p.releaseShare = 0.0f;
                    p.vibrato = 1.0f; p.vibratoHeld = 1.0f;
                    p.endings = { { Ending::held, 1.0f } };
                    p.description = "Chains of whole-step bends struck every dotted quarter, three against four, each held "
                                    "and shaken; between them a chromatic fall in triplets; a lick played twice to end";
                    break;
                case SoloStyle::hookThirdsHook:
                    p.majorOnMajor = p.restate = p.middlePart = true;
                    p.notesPerBeat = 2.6f; p.holdMin = 1.5; p.holdMax = 2.0; p.landBeat1 = 0.5f; p.phraseBars = 1;
                    p.restChance = 0.2f; p.restBeats = 0.25; p.pickupMax = 1.5;
                    p.waves = 1; p.burst = Burst::thirdDyads; p.climb = 7; p.peakAt = 0.5f;
                    p.bendChance = 0.15f; p.bends = { { 2.0f, 1.0f } }; p.releaseShare = 0.0f;
                    p.vibrato = 0.8f; p.vibratoHeld = 1.0f; p.noSixteenths = false;
                    p.endings = { { Ending::held, 1.0f } };
                    p.description = "A short hook played again and again, a middle part of major thirds moving with the "
                                    "chords (each chord's third on top), then the hook back; nothing faster than sixteenths";
                    break;
                case SoloStyle::bentRiffSolo:
                    p.noThird = p.unisonBends = true;
                    p.notesPerBeat = 1.5f; p.holdMin = 1.0; p.holdMax = 2.25; p.landBeat1 = 0.5f; p.phraseBars = 1;
                    p.restChance = 0.05f; p.restBeats = 0.25;
                    p.waves = 2; p.burst = Burst::bentRiff; p.climb = 9; p.peakAt = 0.4f;
                    p.bendChance = 0.6f; p.bends = { { 2.0f, 1.0f } }; p.releaseShare = 0.2f;
                    p.vibrato = 0.6f; p.vibratoHeld = 0.5f;
                    p.endings = { { Ending::dropLow, 1.0f }, { Ending::held, 0.5f } };
                    p.description = "A riff more than a run: whole-step bends traded with fourths in eighths, the rock "
                                    "scale with no third at all, one fast roll, falling an octave at the end";
                    break;
                case SoloStyle::tremoloPedalOutro:
                    p.majorOnMajor = true;
                    p.notesPerBeat = 1.0f; p.holdMin = 1.5; p.holdMax = 3.0; p.landBeat1 = 0.4f; p.phraseBars = 2;
                    p.restChance = 0.05f; p.restBeats = 0.5;
                    p.waves = 2; p.burst = Burst::tremoloPedal; p.climb = 12; p.peakAt = 0.6f;
                    p.bendChance = 0.3f; p.bends = { { 2.0f, 1.0f } };
                    p.vibrato = 1.0f; p.vibratoHeld = 1.0f; p.diveShare = 0.2f;
                    p.endings = { { Ending::steppingDown, 1.0f } };
                    p.description = "One note tremolo-picked through the moving chords, slow climbs in held notes, and to "
                                    "end held notes stepping down the chord, each coming in a beat early";
                    break;
                case SoloStyle::burstAndBend:
                    p.screamEntry = true;
                    p.notesPerBeat = 2.4f; p.holdMin = 1.0; p.holdMax = 2.0; p.landBeat1 = 0.5f; p.phraseBars = 1;
                    p.restChance = 0.05f; p.restBeats = 0.5;
                    p.waves = 2; p.burst = Burst::dyadBurst; p.climb = 12; p.peakAt = 0.35f;
                    p.bendChance = 0.5f; p.bends = { { 2.0f, 1.0f }, { 1.0f, 0.15f } };
                    p.vibrato = 1.1f; p.vibratoHeld = 1.0f; p.wobbleShare = 0.3f; p.diveShare = 0.25f;
                    p.endings = { { Ending::dive, 1.0f } };
                    p.description = "In on a scream, then repeated double stops answered by single bent notes, a flurry "
                                    "of triplet cells under a fixed top note, held notes shaken with the whammy, a dive to end";
                    break;
                // (0.134.0, the owner's Pantera solos, shapes only. Every one: straight, almost no rests, whole-step
                // bends with one big over-bend, the key's notes over the riff, the whammy bar at phrase ends.)
                case SoloStyle::burstBlocksSqueals:
                    p.flatFive = p.aeolian = p.blocks = true;
                    p.notesPerBeat = 1.6f; p.holdMin = 1.0; p.holdMax = 3.0; p.landBeat1 = 0.5f; p.phraseBars = 2;
                    p.restChance = 0.03f; p.restBeats = 0.5;
                    p.waves = 2; p.waveBars = 4; p.burst = Burst::dimCells; p.climb = 14; p.peakAt = 0.8f;
                    p.bendChance = 0.5f; p.bends = { { 2.0f, 1.0f }, { 3.0f, 0.2f } }; p.releaseShare = 0.05f;
                    p.vibrato = 1.2f; p.vibratoHeld = 0.8f; p.squeals = 4; p.slideShare = 0.0f; p.fallShare = 0.0f;
                    p.endings = { { Ending::squealOut, 1.0f }, { Ending::bendThenDive, 1.0f } };
                    p.description = "Calm bars of held bends and whole blocks of fire: diminished cells climbing by fourths, a "
                                    "top note struck four times and dropped, whammy squeals at the phrase ends, a squeal to end";
                    break;
                case SoloStyle::bendsThenClimb:
                    p.notesPerBeat = 0.8f; p.holdMin = 2.0; p.holdMax = 4.0; p.landBeat1 = 0.5f; p.phraseBars = 2;
                    p.restChance = 0.03f; p.restBeats = 0.5;
                    p.waves = 1; p.waveAts = { 0.8f }; p.burst = Burst::cellClimb; p.climb = 12; p.peakAt = 0.9f;
                    p.bendChance = 0.85f; p.bends = { { 2.0f, 1.0f }, { 3.0f, 0.15f } }; p.releaseShare = 0.1f;
                    p.vibrato = 1.0f; p.vibratoHeld = 0.6f; p.slideShare = 0.0f; p.fallShare = 0.0f;
                    p.endings = { { Ending::bendThenDive, 1.0f } };
                    p.description = "Three quarters held bends, nearly every note bent; then one burst of cells climbing a "
                                    "step a beat for two octaves, bent into the last note and dived away";
                    break;
                case SoloStyle::bottomToTopClimb:
                    p.endHigh = true;
                    p.notesPerBeat = 2.2f; p.holdMin = 1.0; p.holdMax = 3.0; p.landBeat1 = 0.5f; p.phraseBars = 2;
                    p.restChance = 0.08f; p.restBeats = 0.5;
                    p.waves = 2; p.waveAts = { 0.1f, 0.6f }; p.burst = Burst::cellLoop; p.climb = 30;
                    p.bendChance = 0.5f; p.bends = { { 2.0f, 1.0f }, { 1.0f, 0.25f }, { 3.0f, 0.25f } }; p.releaseShare = 0.1f;
                    p.vibrato = 1.0f; p.vibratoHeld = 0.5f; p.squeals = 2; p.diveShare = 0.15f; p.scoopShare = 0.1f;
                    p.slideShare = 0.0f; p.fallShare = 0.0f;
                    p.endings = { { Ending::bendThenDive, 1.0f } };
                    p.description = "From the bottom of the neck to the top: lines climbing three octaves, a pull-off cell and "
                                    "a bend looped eight times, squeals and dives, the top note bent into the root and dived";
                    break;
                case SoloStyle::burstBarBurst:
                    p.flatFive = true;
                    p.notesPerBeat = 1.4f; p.holdMin = 1.0; p.holdMax = 2.5; p.landBeat1 = 0.5f; p.phraseBars = 2;
                    p.restChance = 0.0f; p.restBeats = 0.5;
                    p.waves = 2; p.waveAts = { 0.25f, 0.88f }; p.burst = Burst::cellClimb; p.climb = 14; p.peakAt = 0.9f;
                    p.bendChance = 0.4f; p.bends = { { 2.0f, 1.0f }, { 3.0f, 0.3f } };
                    p.vibrato = 1.2f; p.vibratoHeld = 0.8f; p.wobbleShare = 0.5f; p.scoopShare = 0.25f; p.squeals = 4;
                    p.doubleStops = p.fourthDoubleStops = true; p.slideShare = 0.0f; p.fallShare = 0.0f;
                    p.endings = { { Ending::bendUp, 1.0f } };
                    p.description = "A storm of fast cells, then a wild middle on the whammy bar (notes shaken, scooped, "
                                    "squealed, fourths rocked), then a climb to the top note bent into the root and held";
                    break;
                case SoloStyle::balladIntoFire:
                    p.aeolian = p.twoSpeed = true;
                    p.notesPerBeat = 1.0f; p.holdMin = 2.0; p.holdMax = 5.0; p.landBeat1 = 0.4f; p.landThirdFifth = true;
                    p.restChance = 0.03f; p.restBeats = 0.5; p.phraseBars = 2;
                    p.burst = Burst::fire; p.climb = 14;
                    p.bendChance = 0.5f; p.bends = { { 2.0f, 1.0f }, { 1.0f, 0.3f }, { 5.0f, 0.1f } }; p.bigFrom = 0.45f;
                    p.vibrato = 1.0f; p.vibratoHeld = 0.6f; p.slideShare = 0.0f; p.fallShare = 0.0f;
                    p.endings = { { Ending::dive, 1.0f } };
                    p.description = "Half a ballad (long held notes on the chord's third and root), then fire when the band "
                                    "lifts: cells cycled, a climb, cells falling a half step each beat, and the top note dived";
                    break;
                case SoloStyle::halfSpeedBentCells:
                    p.aeolian = true;
                    p.notesPerBeat = 2.4f; p.holdMin = 1.0; p.holdMax = 2.0; p.landBeat1 = 0.5f; p.phraseBars = 1;
                    p.restChance = 0.0f; p.restBeats = 0.5;
                    p.waves = 2; p.burst = Burst::bentCells; p.climb = 20; p.peakAt = 0.7f;
                    p.bendChance = 0.6f; p.bends = { { 2.0f, 1.0f }, { 1.0f, 0.5f }, { 3.0f, 0.4f } }; p.releaseShare = 0.3f;
                    p.vibrato = 1.0f; p.vibratoHeld = 0.9f; p.slideShare = 0.0f; p.fallShare = 0.0f;
                    p.endings = { { Ending::held, 1.0f } };
                    p.description = "For slow songs: thirty-seconds of bent cells, pre-bends let down again and again, a note "
                                    "shaken between a whole-step and a minor-third bend, climbing to the end";
                    break;
                case SoloStyle::pedalClimbTremolo:
                    p.notesPerBeat = 1.8f; p.holdMin = 1.0; p.holdMax = 3.0; p.landBeat1 = 0.5f; p.phraseBars = 2;
                    p.restChance = 0.03f; p.restBeats = 0.5;
                    p.waves = 2; p.burst = Burst::pedalClimb; p.climb = 14; p.peakAt = 0.67f;
                    p.bendChance = 0.55f; p.bends = { { 2.0f, 1.0f }, { 3.0f, 0.5f }, { 1.0f, 0.3f } }; p.releaseShare = 0.2f;
                    p.vibrato = 1.0f; p.vibratoHeld = 0.6f; p.slideShare = 0.0f; p.fallShare = 0.0f;
                    p.endings = { { Ending::tremoloDyads, 1.0f } };
                    p.description = "A pedal note under a line climbing on, minor-third bends on the held notes, and to end "
                                    "a tremolo-picked double stop over the pedal climbing into a held fifth";
                    break;
                case SoloStyle::slowStaircaseBends:
                    p.endHigh = true;
                    p.notesPerBeat = 0.6f; p.holdMin = 2.0; p.holdMax = 5.0; p.landBeat1 = 0.5f; p.phraseBars = 2;
                    p.restChance = 0.0f; p.restBeats = 0.5;
                    p.waves = 1; p.waveAts = { 0.75f }; p.burst = Burst::sameBend; p.climb = 19;
                    p.bendChance = 0.6f; p.bends = { { 2.0f, 1.0f }, { 3.0f, 0.5f } }; p.releaseShare = 0.3f;
                    p.vibrato = 1.0f; p.vibratoHeld = 0.9f; p.slideShare = 0.0f; p.fallShare = 0.0f;
                    p.endings = { { Ending::held, 1.0f } };
                    p.description = "Slow and climbing: long notes struck again, each phrase a step higher, then one "
                                    "minor-third bend struck again and again at the top, and the root held long";
                    break;
                case SoloStyle::loopedPullOffs:
                    p.flatFive = true;
                    p.notesPerBeat = 1.8f; p.holdMin = 1.0; p.holdMax = 2.5; p.landBeat1 = 0.5f; p.phraseBars = 1;
                    p.restChance = 0.05f; p.restBeats = 0.5;
                    p.waves = 3; p.burst = Burst::cellLoop; p.climb = 14; p.peakAt = 0.6f;
                    p.bendChance = 0.5f; p.bends = { { 2.0f, 1.0f }, { 3.0f, 0.2f } }; p.releaseShare = 0.1f;
                    p.vibrato = 1.2f; p.vibratoHeld = 0.5f; p.squeals = 2; p.slideShare = 0.0f; p.fallShare = 0.0f;
                    p.endings = { { Ending::bendThenDive, 1.0f }, { Ending::bendUp, 0.5f } };
                    p.description = "Built from one-beat cells: three notes pulled off, then a bend, looped and moved up, "
                                    "held bends between them, squeals, the last note bent and dived";
                    break;
                case SoloStyle::tritoneStaircase:
                    p.flatFive = p.tritoneOpening = p.blocks = true;
                    p.notesPerBeat = 1.6f; p.holdMin = 1.5; p.holdMax = 3.0; p.landBeat1 = 0.5f; p.phraseBars = 2;
                    p.restChance = 0.03f; p.restBeats = 0.5;
                    p.waves = 2; p.waveBars = 4; p.burst = Burst::tritoneCells; p.climb = 14; p.peakAt = 0.85f;
                    p.bendChance = 0.5f; p.bends = { { 2.0f, 1.0f }, { 3.0f, 0.15f } };
                    p.vibrato = 1.2f; p.vibratoHeld = 0.9f; p.squeals = 3; p.slideShare = 0.0f; p.fallShare = 0.0f;
                    p.endings = { { Ending::bendUp, 1.0f } };
                    p.description = "Four bars of held notes on the key's root and flat five, each a tritone higher, then "
                                    "blocks of cells moved up a fourth each beat, squeals, a bend into the root to end";
                    break;
                case SoloStyle::shuffleSnarl:
                    p.flatFive = p.majorThird = p.curls = true;
                    p.notesPerBeat = 1.8f; p.holdMin = 1.0; p.holdMax = 2.5; p.landBeat1 = 0.4f; p.phraseBars = 2;
                    p.restChance = 0.03f; p.restBeats = 0.5; p.swing = 0.67f; p.swing8 = true;
                    p.waves = 2; p.burst = Burst::dimTriplets; p.climb = 12; p.peakAt = 0.4f;
                    p.bendChance = 0.55f; p.bends = { { 2.0f, 1.0f }, { 3.0f, 0.4f }, { 4.0f, 0.15f } }; p.bigFrom = 0.3f;
                    p.vibrato = 1.1f; p.vibratoHeld = 0.7f; p.squeals = 2; p.slideShare = 0.1f; p.fallShare = 0.0f;
                    p.endings = { { Ending::bendThenDive, 1.0f } };
                    p.description = "A snarling shuffle blues: both thirds, the flat five, triplet runs, diminished triplets "
                                    "climbing a minor third a beat, big bends, the bar fluttering, a bend into a dive to end";
                    break;
                case SoloStyle::breakdownTrill:
                    p.aeolian = p.middlePart = true;
                    p.notesPerBeat = 1.2f; p.holdMin = 1.5; p.holdMax = 3.0; p.landBeat1 = 0.5f; p.phraseBars = 2;
                    p.restChance = 0.03f; p.restBeats = 0.5;
                    p.waves = 1; p.burst = Burst::thirdTrill; p.climb = 9; p.peakAt = 0.5f;
                    p.bendChance = 0.4f; p.bends = { { 2.0f, 1.0f } };
                    p.vibrato = 1.0f; p.vibratoHeld = 0.8f; p.slideShare = 0.0f; p.fallShare = 0.0f;
                    p.endings = { { Ending::dive, 1.0f } };
                    p.description = "For a breakdown: the minor and major third trilled in thirty-seconds under a top note "
                                    "that swaps between the fifth and the flat sixth each bar, harmonised a minor third under";
                    break;
                case SoloStyle::slowEasternTwins:
                    p.phrygianDominant = p.twin = p.twinTenth = true;
                    p.notesPerBeat = 0.5f; p.holdMin = 4.0; p.holdMax = 7.0; p.landBeat1 = 0.5f; p.phraseBars = 2;
                    p.restChance = 0.0f; p.restBeats = 0.5;
                    p.waves = 0; p.climb = 5; p.peakAt = 0.7f;
                    p.bendChance = 0.2f; p.bends = { { 2.0f, 1.0f }, { 1.0f, 0.5f } };
                    p.vibrato = 0.8f; p.vibratoHeld = 0.6f; p.scoopShare = 0.45f; p.scoopAmount = 3.0f; p.wobbleShare = 0.1f;
                    p.slideShare = 0.0f; p.fallShare = 0.0f;
                    p.endings = { { Ending::tripletClimb, 1.0f } };
                    p.description = "Slow and eastern (the flat second and the major third over the minor): long notes "
                                    "scooped up from a minor third under, a second guitar an octave and a third above, a climb out to end";
                    break;
                case SoloStyle::heldLineRisingCells:
                    p.aeolian = p.heldChordOpening = true;
                    p.notesPerBeat = 0.8f; p.holdMin = 1.5; p.holdMax = 3.0; p.landBeat1 = 0.4f; p.phraseBars = 2;
                    p.restChance = 0.0f; p.restBeats = 0.5;
                    p.waves = 1; p.waveAts = { 0.62f }; p.waveBars = 4; p.burst = Burst::risingBentCells; p.climb = 10; p.peakAt = 0.8f;
                    p.bendChance = 0.3f; p.bends = { { 2.0f, 1.0f } };
                    p.vibrato = 0.9f; p.vibratoHeld = 0.9f; p.diveShare = 0.05f; p.slideShare = 0.0f; p.fallShare = 0.0f;
                    p.endings = { { Ending::held, 1.0f } };
                    p.description = "One long note on each chord, each coming in an eighth early with a rake into it, then a "
                                    "three-note cell bent a half step climbing a scale step each time into a long last note";
                    break;
                case SoloStyle::statedRaisedDropped:
                    p.repeatPair = p.lowLastQuarter = p.longFirstRest = p.oneOverbend = p.rakes = true;
                    p.notesPerBeat = 1.4f; p.holdMin = 1.5; p.holdMax = 3.0; p.landBeat1 = 0.5f; p.phraseBars = 2;
                    p.restChance = 0.03f; p.restBeats = 0.5;
                    p.waves = 0; p.climb = 12; p.peakAt = 0.25f;
                    p.bendChance = 0.6f; p.bends = { { 2.0f, 1.0f } };
                    p.vibrato = 1.0f; p.vibratoHeld = 0.6f; p.diveShare = 0.2f; p.slideShare = 0.0f; p.fallShare = 0.0f;
                    p.endings = { { Ending::dive, 1.0f } };
                    p.description = "A raked phrase held and bent, then a long silence; up an octave early, calls played "
                                    "again, one big over-bend past halfway; the last quarter down low, dived an octave to end";
                    break;
                // (0.135.0, from the owner's Oasis, Motley Crue and Dream Theater solos, read for their shapes only)
                case SoloStyle::tradedTurns:
                    p.keyAims = p.noSixteenths = p.walkDown = p.minorOnTonic = true;
                    p.notesPerBeat = 1.4f; p.holdMin = 1.0; p.holdMax = 2.5; p.landBeat1 = 0.35f; p.phraseBars = 2;
                    p.restChance = 0.03f; p.restBeats = 0.5; p.waves = 0; p.climb = 7;
                    p.bendChance = 0.45f; p.bends = { { 1.0f, 0.3f }, { 1.5f, 0.35f }, { 2.0f, 0.25f } }; p.releaseShare = 0.35f;
                    p.vibrato = 0.9f; p.slideShare = 0.1f; p.fallShare = 0.0f;
                    p.turnBars = { 8 }; p.turnsLow = 1;
                    p.description = "Two guitars trading eight-bar turns (on a lane with two tracks, each its own), each turn in as a "
                                    "pickup over the end of the last, the second an octave down; the minor pentatonic in eighths "
                                    "and quarters, slow bends often short of a whole step and let down, aimed at the key's root "
                                    "and fifth whatever the chord; a falling line into a long low root to end";
                    break;
                case SoloStyle::callAndChant:
                    p.writer = Writer::callOpening; p.endHigh = true;
                    p.notesPerBeat = 1.8f; p.holdMin = 1.0; p.holdMax = 2.0; p.landBeat1 = 0.5f; p.phraseBars = 1;
                    p.restChance = 0.0f; p.waves = 2; p.waveAts = { 0.45f, 0.72f }; p.burstList = { Burst::climbRun, Burst::threeOverFour };
                    p.bendChance = 0.4f; p.bends = { { 2.0f, 1.0f } }; p.climb = 14;
                    p.vibrato = 1.0f; p.slideShare = 0.05f; p.fallShare = 0.0f;
                    p.endings = { { Ending::unisonChant, 1.0f } };
                    p.description = "A call of three quarter-note bends answered in sixteenths, then the call again exactly; a "
                                    "two-octave run up from the bottom string, a three-note cell looped across the beat, and the "
                                    "top root bent into again and again in eighths, held into the next section";
                    break;
                case SoloStyle::fixedHead:
                    p.writer = Writer::fixedHead; p.waves = 0; p.climb = 0;
                    p.bendChance = 0.35f; p.bends = { { 2.0f, 1.0f } }; p.restChance = 0.0f;
                    p.vibrato = 1.0f; p.slideShare = 0.0f; p.fallShare = 0.0f;
                    p.endings = { { Ending::held, 1.0f } };
                    p.description = "In one box of the minor pentatonic: every other bar the same head (a bend into the root, "
                                    "a fall through the box, the root shaken), the bar after it a new answer each time (a line, "
                                    "double stops, a chromatic climb into a bend)";
                    break;
                case SoloStyle::shuffleTrade:
                    p.noSixteenths = p.swing8 = p.curls = true; p.swing = 0.67f;
                    p.notesPerBeat = 1.35f; p.holdMin = 1.0; p.holdMax = 2.0; p.landBeat1 = 0.35f; p.phraseBars = 1;
                    p.restChance = 0.03f; p.restBeats = 0.5; p.waves = 0; p.climb = 7;
                    p.bendChance = 0.55f; p.bends = { { 2.0f, 1.0f } }; p.releaseShare = 0.05f;
                    p.vibrato = 1.0f; p.slideShare = 0.05f; p.fallShare = 0.0f;
                    p.turnBars = { 2, 2, 4, 4, 2, 2 }; p.turnsLow = 2;
                    p.endings = { { Ending::bendUp, 1.0f } };
                    p.description = "Two guitars trading short turns in a triplet shuffle (on a lane with two tracks, each its "
                                    "own), one in the middle, the other lower; lines falling more than rising, a whole-step bend "
                                    "on a quarter of the notes, no flat five";
                    break;
                case SoloStyle::sextupletLoopsDives:
                    p.writer = Writer::preBendOpening;
                    p.notesPerBeat = 1.4f; p.holdMin = 1.0; p.holdMax = 2.5; p.phraseBars = 1;
                    p.restChance = 0.0f; p.waves = 3; p.waveBars = 2;
                    p.burstList = { Burst::sextupletLoop, Burst::diveCells, Burst::stairs, Burst::sandwich };
                    p.bendChance = 0.55f; p.bends = { { 2.0f, 0.35f }, { 3.0f, 0.2f }, { 1.0f, 0.15f }, { 4.0f, 0.1f }, { 5.0f, 0.05f } };
                    p.bigFrom = 0.3f; p.vibrato = 1.3f; p.wobbleShare = 0.1f; p.climb = 12; p.slideShare = 0.0f;
                    p.endings = { { Ending::lowDive, 1.0f } };
                    p.description = "Held minor-third pre-bends shaken wide to start, then a different trick each busy wave: "
                                    "one six-note cell looped, a high note dived and fallen from twice, repeated-note stairs, the "
                                    "low root and high root round a note walking down; no rests; the low root dived to end";
                    break;
                case SoloStyle::pickedHymn:
                    p.writer = Writer::pickedHymn; p.waves = 0;
                    p.bendChance = 0.3f; p.bends = { { 2.0f, 1.0f } }; p.vibrato = 1.0f; p.slideShare = 0.0f; p.fallShare = 0.0f;
                    p.endings = { { Ending::octaveDip, 1.0f } };
                    p.description = "A singable theme a note a beat, each note picked four times, stated three times (the last "
                                    "in octaves); between, octaves bent together and struck on the beat, then triplets, and one "
                                    "looped thirty-second cell; the root in octaves with the bar pulsing to end";
                    break;
                case SoloStyle::oneTrickABlock:
                    p.writer = Writer::oneTrick; p.waves = 0;
                    p.bendChance = 0.5f; p.bends = { { 2.0f, 1.0f } }; p.vibrato = 0.9f; p.slideShare = 0.0f; p.fallShare = 0.0f;
                    p.endings = { { Ending::slowRelease, 1.0f } };
                    p.description = "A slow first half of held, bent notes (its first phrase again an octave up), then one trick "
                                    "a block: a shaken trill, a sixteenth run to the bottom, a tremolo-picked climb peaking near "
                                    "the end, and a whole bar on the top root let down from a bend";
                    break;
                case SoloStyle::turnsDownTheScale:
                    p.noSixteenths = p.landThirdFifth = true;
                    p.notesPerBeat = 1.2f; p.holdMin = 1.5; p.holdMax = 3.0; p.phraseBars = 2;
                    p.restChance = 0.05f; p.restBeats = 0.5; p.waves = 2; p.waveBars = 2; p.burst = Burst::turns;
                    p.bendChance = 0.45f; p.bends = { { 2.0f, 1.0f }, { 4.0f, 0.05f } }; p.vibrato = 1.0f; p.climb = 10;
                    p.description = "A chord-tone melody in eighths and held notes, and busy waves of turns: an eighth then a "
                                    "quick neighbour turn, a scale step lower each beat, then again an octave up";
                    break;
                case SoloStyle::octaveBallad:
                    p.noBends = p.octaveRestate = p.restateInOctaves = true;
                    p.notesPerBeat = 2.0f; p.holdMin = 1.5; p.holdMax = 2.5; p.landBeat1 = 0.3f; p.phraseBars = 2;
                    p.restChance = 0.03f; p.restBeats = 0.5; p.waves = 0; p.peakAt = 0.88f; p.climb = 12;
                    p.bendChance = 0.0f; p.releaseShare = 0.0f; p.vibrato = 0.8f; p.slideShare = 0.0f; p.fallShare = 0.0f;
                    p.endings = { { Ending::walkUp, 1.0f } };
                    p.description = "A ballad's major pentatonic in straight sixteenths, half of them off the beat, no bends; "
                                    "the first phrase again an octave higher in octaves, the peak late, and four quarters "
                                    "walking up into the next section";
                    break;
                case SoloStyle::steppingBendCalls:
                    p.writer = Writer::steppingCalls; p.waves = 0;
                    p.bendChance = 0.3f; p.bends = { { 2.0f, 1.0f } }; p.vibrato = 1.0f; p.slideShare = 0.0f; p.fallShare = 0.0f;
                    p.endings = { { Ending::held, 1.0f } };
                    p.description = "Bent calls on beats two and four, each a scale step lower; a trill on a minor third getting "
                                    "faster; the calls again an octave lower: the register falling through the solo";
                    break;
                case SoloStyle::contourCells:
                    p.ninth = p.endHigh = true;
                    p.notesPerBeat = 1.3f; p.holdMin = 1.0; p.holdMax = 1.5; p.landBeat1 = 0.2f; p.phraseBars = 1;
                    p.restChance = 0.03f; p.restBeats = 0.5; p.waves = 2; p.waveBars = 3; p.waveAts = { 0.35f, 0.74f };
                    p.burst = Burst::contourCells;
                    p.bendChance = 0.1f; p.bends = { { 2.0f, 1.0f } }; p.vibrato = 0.8f; p.climb = 14; p.slideShare = 0.0f;
                    p.endings = { { Ending::climbToHold, 1.0f } };
                    p.description = "Long sextuplet streams of one contour (up three, back two) and its mirror, each beat moved "
                                    "a step or an octave; held notes between, hardly a rest or a bend; a climb into a long top root";
                    break;
                case SoloStyle::loopedCellsAcross:
                    p.ninth = p.endHigh = true;
                    p.notesPerBeat = 1.3f; p.holdMin = 1.0; p.holdMax = 1.5; p.landBeat1 = 0.2f; p.phraseBars = 1;
                    p.restChance = 0.03f; p.restBeats = 0.5; p.waves = 2; p.waveBars = 3; p.waveAts = { 0.38f, 0.74f };
                    p.burst = Burst::cellDisplacement;
                    p.bendChance = 0.1f; p.bends = { { 2.0f, 1.0f } }; p.vibrato = 0.8f; p.climb = 12; p.slideShare = 0.0f;
                    p.endings = { { Ending::climbToHold, 1.0f } };
                    p.description = "A four-note cell looped across the sextuplets so it lands somewhere new each beat, then a "
                                    "six-note cell looped exactly, then another; joined by held notes, a climb into a long top root";
                    break;
                case SoloStyle::fallingPedalSextuplets:
                    p.ninth = p.endHigh = true;
                    p.notesPerBeat = 1.3f; p.holdMin = 1.0; p.holdMax = 1.5; p.landBeat1 = 0.2f; p.phraseBars = 1;
                    p.restChance = 0.03f; p.restBeats = 0.5; p.waves = 2; p.waveBars = 3; p.waveAts = { 0.36f, 0.74f };
                    p.burst = Burst::pedalDescent;
                    p.bendChance = 0.12f; p.bends = { { 2.0f, 1.0f } }; p.vibrato = 0.8f; p.climb = 12; p.slideShare = 0.0f;
                    p.endings = { { Ending::climbToHold, 1.0f } };
                    p.description = "A high pair over a low note in sextuplets, the figure falling a scale step a beat, then a "
                                    "run straight up two octaves; held notes between, a long top root to end";
                    break;
                case SoloStyle::easternLegatoRuns:
                    p.chordRootPhrygian = true;
                    p.notesPerBeat = 1.6f; p.holdMin = 1.0; p.holdMax = 3.0; p.landBeat1 = 0.2f; p.phraseBars = 1;
                    p.restChance = 0.0f; p.waves = 2; p.waveBars = 2; p.waveAts = { 0.45f, 0.75f }; p.burst = Burst::legatoRuns;
                    p.bendChance = 0.15f; p.bends = { { 2.0f, 1.0f }, { 1.0f, 0.4f } }; p.vibrato = 1.0f; p.diveShare = 0.08f;
                    p.climb = 14; p.slideShare = 0.0f;
                    p.description = "The eastern scale moved onto each chord's root: held notes first, then thirty-second legato "
                                    "runs that leap an octave and run down, each beat higher; a whammy dive now and then";
                    break;
                case SoloStyle::cryingHalfSteps:
                    p.ninth = p.climbingCalls = p.halfStepShortBends = true;
                    p.notesPerBeat = 1.0f; p.holdMin = 1.5; p.holdMax = 4.0; p.landBeat1 = 0.2f; p.phraseBars = 2;
                    p.restChance = 0.1f; p.restBeats = 1.0; p.waves = 2; p.waveBars = 2; p.waveAts = { 0.42f, 0.7f };
                    p.burstList = { Burst::run, Burst::flurry };
                    p.bendChance = 0.75f; p.bends = { { 1.0f, 1.0f }, { 2.0f, 0.5f }, { 3.0f, 0.03f } }; p.releaseShare = 0.2f;
                    p.fallShare = 0.16f; p.fallAmount = 7.0f; p.scoopShare = 0.1f; p.scoopAmount = 2.0f;
                    p.vibrato = 1.0f; p.vibratoHeld = 0.6f; p.climb = 14; p.slideShare = 0.0f;
                    p.endings = { { Ending::climbToHold, 1.0f } };
                    p.description = "Slow and crying over half-time drums: a note a beat, half-step bends twice as often as whole "
                                    "steps, held notes falling away with the bar or scooped into, a call raised each time it comes "
                                    "back, short runs every few bars, and a climb into a long root two octaves up";
                    break;
                case SoloStyle::floatingLine:
                    p.tiedLandings = true;
                    p.notesPerBeat = 1.8f; p.holdMin = 1.5; p.holdMax = 3.0; p.landBeat1 = 0.15f; p.phraseBars = 2;
                    p.restChance = 0.03f; p.restBeats = 0.5; p.waves = 2; p.waveBars = 1; p.waveAts = { 0.55f, 0.75f };
                    p.burstList = { Burst::flurry, Burst::pedalHook };
                    p.bendChance = 0.25f; p.bends = { { 2.0f, 1.0f }, { 1.0f, 0.5f } }; p.vibrato = 0.9f; p.climb = 12;
                    p.description = "A line floating over the bar lines: held notes tied across them, phrases in off the beat, "
                                    "quick flurries at a half and three quarters of the way, a pedal figure near the end";
                    break;
                case SoloStyle::addNineMelody:
                    p.ninth = p.ninthTargets = p.calmFirst = true;
                    p.notesPerBeat = 1.6f; p.holdMin = 2.0; p.holdMax = 4.0; p.phraseBars = 2;
                    p.restChance = 0.05f; p.restBeats = 0.5; p.waves = 2; p.waveBars = 1; p.waveAts = { 0.66f, 0.84f };
                    p.burstList = { Burst::run, Burst::climbRun };
                    p.bendChance = 0.4f; p.bends = { { 1.0f, 1.0f }, { 2.0f, 1.0f } }; p.trillShare = 0.2f;
                    p.vibrato = 0.9f; p.climb = 10; p.slideShare = 0.05f;
                    p.description = "A slow melody of held notes landing on the chord's ninth, the major seventh as common as the "
                                    "root, then held notes broken by quick fills, busier to the end; trills on held notes";
                    break;
                case SoloStyle::gearShiftStream:
                    p.writer = Writer::gearStream; p.waves = 0; p.endHigh = true; p.ninth = true;
                    p.bendChance = 0.2f; p.bends = { { 2.0f, 1.0f } }; p.vibrato = 0.9f; p.slideShare = 0.0f; p.fallShare = 0.0f;
                    p.endings = { { Ending::held, 1.0f } };
                    p.description = "A melody, then one unbroken stream of turning cells shifting gear at the bar lines: "
                                    "sixteenths, sextuplets, thirty-seconds, and one cell looped at the top before the held end";
                    break;
                case SoloStyle::barOstinato:
                    p.writer = Writer::barOstinato; p.endHigh = true; p.ninth = true;
                    p.notesPerBeat = 1.4f; p.holdMin = 1.5; p.holdMax = 3.0; p.phraseBars = 2;
                    p.restChance = 0.03f; p.restBeats = 0.5; p.waves = 1; p.waveBars = 2; p.waveAts = { 0.55f };
                    p.burst = Burst::contourCells;
                    p.bendChance = 0.45f; p.bends = { { 2.0f, 1.0f }, { 1.0f, 0.3f } }; p.vibrato = 1.0f; p.climb = 12;
                    p.description = "A bar-long figure of fourths and fifths in steady sixteenths played over and over (accents in "
                                    "threes and twos), then sextuplet cells, then a bent melody up to the top note held long";
                    break;
                case SoloStyle::triadCellSweeps:
                    p.ninth = true;
                    p.notesPerBeat = 1.3f; p.holdMin = 1.0; p.holdMax = 2.0; p.landBeat1 = 0.25f; p.phraseBars = 1;
                    p.restChance = 0.03f; p.restBeats = 0.5; p.waves = 2; p.waveBars = 2; p.waveAts = { 0.4f, 0.75f };
                    p.burst = Burst::triadCells;
                    p.bendChance = 0.2f; p.bends = { { 2.0f, 1.0f } }; p.vibrato = 0.9f; p.climb = 12; p.slideShare = 0.0f;
                    p.description = "The chord's triad up and down in sextuplets, each cell played two to four times, with a "
                                    "half-step trill between, the cells moving with the chords";
                    break;
                case SoloStyle::heldOverFallingBass:
                    p.commonTones = true;
                    p.notesPerBeat = 1.0f; p.holdMin = 2.0; p.holdMax = 4.0; p.landBeat1 = 0.3f; p.phraseBars = 2;
                    p.restChance = 0.05f; p.restBeats = 0.5; p.waves = 1; p.waveBars = 2; p.waveAts = { 0.6f };
                    p.burst = Burst::fourthCells;
                    p.bendChance = 0.35f; p.bends = { { 2.0f, 1.0f }, { 1.0f, 0.4f } }; p.releaseShare = 0.25f; p.fallShare = 0.1f;
                    p.vibrato = 1.0f; p.climb = 10;
                    p.endings = { { Ending::fallingReleases, 1.0f } };
                    p.description = "A ballad line holding the notes the chords share as the bass moves under them, a run of "
                                    "six-note cells each a fourth higher, and held notes falling a step a bar, each let down "
                                    "from a bend, to end";
                    break;
                // (0.136.0, from the owner's Stone Temple Pilots solos, read for their shapes only)
                case SoloStyle::heldBendTalker:
                    p.sixth = p.majorThird = p.flatFive = p.bendByDegree = p.octaveDoubleStops = p.doubleStops = true;
                    p.notesPerBeat = 1.8f; p.holdMin = 1.0; p.holdMax = 3.0; p.landBeat1 = 0.3f; p.phraseBars = 1;
                    p.restChance = 0.03f; p.restBeats = 0.5; p.waves = 3; p.waveBars = 1; p.waveAts = { 0.3f, 0.55f, 0.76f };
                    p.burstList = { Burst::repeatedBend, Burst::run, Burst::flurry };
                    p.aimedBends = false; p.bendChance = 0.75f; p.releaseShare = 0.15f;
                    p.bends = { { 2.0f, 1.0f }, { 1.0f, 0.5f }, { 3.0f, 0.35f }, { 4.0f, 0.2f } }; p.bigFrom = 0.0f;
                    p.vibrato = 0.8f; p.vibratoHeld = 0.1f; p.climb = 12; p.slideShare = 0.05f; p.fallShare = 0.0f;
                    p.description = "Talking with held bends over a one-chord riff: phrases end on a bend held to its end, each "
                                    "bend sized by the note it starts on (the fifth a minor third, the sixth a half step, the "
                                    "fourth a whole step), one busy bar every few bars, each busier than the last, octave double "
                                    "stops, hardly a rest";
                    break;
                case SoloStyle::sprintBendRunDown:
                    p.notesPerBeat = 2.0f; p.holdMin = 1.0; p.holdMax = 2.5; p.phraseBars = 1;
                    p.restChance = 0.02f; p.restBeats = 0.5; p.waves = 2; p.waveBars = 1; p.waveAts = { 0.3f, 0.66f };
                    p.burst = Burst::sprint; p.oneOverbend = true;
                    p.bendChance = 0.7f; p.bends = { { 2.0f, 1.0f } }; p.releaseShare = 0.05f;
                    p.vibrato = 0.6f; p.vibratoHeld = 0.0f; p.climb = 12; p.peakAt = 0.66f; p.slideShare = 0.0f; p.fallShare = 0.0f;
                    p.endings = { { Ending::stabs, 1.0f } };
                    p.description = "A short solo over a power-chord riff: held bends, then a sprint of four notes up two octaves "
                                    "into a bend struck again and again, then sixteenth runs back down; one big over-bend, no "
                                    "vibrato, and two short chord stabs back into the riff";
                    break;
                case SoloStyle::slideInOutro:
                    p.cycleTheme = p.graceNotes = true;
                    p.graceShare = 1.0f;
                    p.notesPerBeat = 1.3f; p.holdMin = 2.0; p.holdMax = 3.0; p.landBeat1 = 0.8f; p.phraseBars = 2;
                    p.restChance = 0.05f; p.restBeats = 0.5; p.waves = 0; p.climb = 7;
                    p.bendChance = 0.2f; p.bends = { { 2.0f, 1.0f } }; p.releaseShare = 0.15f;
                    p.vibrato = 0.7f; p.vibratoHeld = 1.0f; p.dipShare = 0.45f; p.slideShare = 0.0f; p.fallShare = 0.0f;
                    p.endings = { { Ending::held, 1.0f } };
                    p.description = "An outro melody in the top octave: a grace note sliding into each long note held with slow "
                                    "vibrato, a short falling figure with a small whammy dip, the tune coming round again "
                                    "with the chords";
                    break;
                case SoloStyle::sourBendsStabs:
                    p.sourScale = p.tiedLandings = p.colourLandings = p.lowStabs = p.halfStepShortBends = true;
                    p.notesPerBeat = 1.8f; p.holdMin = 1.0; p.holdMax = 2.5; p.landBeat1 = 0.25f; p.phraseBars = 1;
                    p.restChance = 0.15f; p.restBeats = 0.75; p.waves = 1; p.waveBars = 1; p.waveAts = { 0.85f };
                    p.burst = Burst::run; p.peakAt = 0.45f; p.climb = 14;
                    p.bendChance = 0.55f; p.bends = { { 2.0f, 0.55f }, { 1.0f, 0.45f } }; p.releaseShare = 0.2f;
                    p.vibrato = 0.4f; p.vibratoHeld = 0.9f; p.fallShare = 0.1f; p.fallAmount = 12.0f; p.slideShare = 0.0f;
                    p.endings = { { Ending::fifthPedal, 1.0f } };
                    p.description = "Sour and loose: the key's 2nd, 4th and both sixths, half-step bends as common as whole "
                                    "steps, shallow vibrato, notes slid off an octave, low chord stabs between the phrases, one "
                                    "falling bar near the end, and the fifth held over the last chords";
                    break;
                case SoloStyle::valleyLaunch:
                    p.notesPerBeat = 2.2f; p.holdMin = 1.0; p.holdMax = 1.75; p.landBeat1 = 0.25f; p.phraseBars = 1;
                    p.restChance = 0.03f; p.restBeats = 0.5; p.waves = 1; p.waveBars = 2; p.valleyAt = 0.58f;
                    p.waveAts = { 0.64f }; p.burst = Burst::launch; p.climb = 14;
                    p.bendChance = 0.4f; p.bends = { { 2.0f, 1.0f } }; p.vibrato = 1.0f; p.vibratoHeld = 0.9f;
                    p.endings = { { Ending::dropLow, 1.0f } };
                    p.description = "A bent-note seesaw, then a dip to the very bottom of the neck, a slide and a chord arpeggio "
                                    "launched to the top, and the climax: one high note struck six times, bent wider each time "
                                    "(a whole step up to two), then one low note to finish";
                    break;
                case SoloStyle::chromaticVampFlow:
                    p.writer = Writer::vampFlow; p.waves = 0;
                    p.bendChance = 0.0f; p.vibrato = 1.0f; p.slideShare = 0.0f; p.fallShare = 0.0f;
                    p.endings = { { Ending::held, 1.0f } };
                    p.description = "For a one-chord vamp: two bars of sixteenth runs by step, half steps passing between, then "
                                    "a bar on a note that rubs (the major seventh, the minor third) bent a half step into the "
                                    "chord, again and again, no rests";
                    break;
                case SoloStyle::riffRegisterBreak:
                    p.mixolydian = p.lowRegister = p.halfStepShortBends = true;
                    p.notesPerBeat = 2.0f; p.holdMin = 1.0; p.holdMax = 2.0; p.phraseBars = 1;
                    p.restChance = 0.03f; p.restBeats = 0.5; p.waves = 2; p.waveBars = 1; p.waveAts = { 0.3f, 0.65f };
                    p.burst = Burst::threeOverFour; p.climb = 0;
                    p.bendChance = 0.5f; p.bends = { { 1.0f, 1.0f }, { 2.0f, 0.5f } }; p.vibrato = 0.8f;
                    p.endings = { { Ending::slowBendRoot, 1.0f } };
                    p.description = "A short break down in the rhythm guitar's register: mixolydian, a three-note cell looped "
                                    "across the beat, quick half-step bends, and the low flat seven bent slowly up into the root";
                    break;
                case SoloStyle::threesAcrossBlocks:
                    p.writer = Writer::threesBlocks; p.endTone = 1; p.ninth = true; p.legato = false;
                    p.description = "One device a two-bar chord block, repeated exactly and changed at the block line: dotted "
                                    "quarters, dotted-eighth double stops, a single note picked in sixteenths, a three-note cell "
                                    "looped across the beat; minor pentatonic and the ninth, no bends, the key's tonic held at the end";
                    break;
                case SoloStyle::riffTalkCallStab:
                    p.writer = Writer::riffTalk; p.endTone = 1; p.legato = false;
                    p.description = "A one-bar call answered by fourth dyads with muted ghost hits in the riff's rhythm (the call "
                                    "again, its top a step higher), then held whole-step bends and a two-note sixteenth shake, and "
                                    "a two-bar theme on the off-beats played to the end";
                    break;
                case SoloStyle::riffDoubleStopUnison:
                    p.writer = Writer::riffDoubleStop; p.endTone = 3; p.legato = false; p.vibrato = 0.6f;
                    p.description = "Minor-third double stops in the riff's rhythm, a bend and release, a unison bend held three "
                                    "beats, the bent note struck twice, a fall in three-note cells, and the key's minor third held a "
                                    "whole bar over the last chord";
                    break;
                case SoloStyle::tremoloThenTalk:
                    p.writer = Writer::tremoloTalk; p.endTone = 1;
                    p.description = "Two halves: tremolo picking on the key's tonic moving on a four-bar cycle (a held top note "
                                    "every fourth bar), then a bluesy talking line entering on the band's push, its opening call "
                                    "said twice, late whole-step bends, the peak a bar before the end and a long held tonic";
                    break;
                case SoloStyle::riffStutterBreak:
                    p.writer = Writer::stutterBreak; p.endTone = 1;
                    p.description = "A short hot break, one idea a bar: a bend into the tonic and a blues run down, one note "
                                    "stuttered in the riff's rhythm with ghost hits, an octave dive and swoop, a three-note cell "
                                    "looped, a bar of leaps; no rests, bent up into the high tonic at the end";
                    break;
                case SoloStyle::twinThirdsSingalong:
                    p.writer = Writer::twinThirds; p.endTone = 2; p.legato = false;
                    p.description = "Two guitars a third apart from the first note: the key's fifth bent a whole step three times "
                                    "and a fall, said twice with only its tail changed, an answer of turns leaping to the bent tonic, "
                                    "and the one fast run, triplets home onto the chord's third held";
                    break;
                case SoloStyle::swayingThirdsTheme:
                    p.writer = Writer::swayingThirds; p.endTone = 1;
                    p.description = "A small theme in about an octave: pairs a third apart in eighths rising into a note held on each "
                                    "chord's root, the second round the first again, its last bar walking down to the tonic held";
                    break;
                case SoloStyle::stillCellMovingChords:
                    p.writer = Writer::stillCell;
                    p.description = "One falling cell of six notes kept at the same pitches while the chords change under it (it "
                                    "rubs and colours each), stopped on the dominant bar for a gallop on one note, the second round "
                                    "rising, no rests, ending on the last chord's root into the next section";
                    break;
                case SoloStyle::holdPedalTwinStorm:
                    p.writer = Writer::holdPedalTwin; p.lastAsWritten = true; p.fifthsFallOnOdd = true;
                    p.description = "Four-bar blocks, one idea each: two long notes then a pedal picked in sixteenths with a neighbour above, "
                                    "the same long notes then the chords' triads in triplets, a slow falling melody with a second guitar a "
                                    "third above, and a storm of three-note cells and a scale climb to a held note; natural minor";
                    break;
                case SoloStyle::panelsOverTheChug:
                    p.writer = Writer::panelsChug; p.lastAsWritten = true; p.fifthsFallOnOdd = true;
                    p.description = "Short panels in turn over a low chug: a chug figure and a leap two octaves up, a minor triad looped fast, "
                                    "two held notes, a line two octaves down, a pedal-and-neighbour cell played twice, a half-step trill, then "
                                    "one high stab on the flat seven; the dark flat second allowed";
                    break;
                case SoloStyle::sequenceThenTwinArpeggios:
                    p.writer = Writer::sequenceTwinArps; p.lastAsWritten = true; p.legato = false;
                    p.description = "Two short calls, four-note scale sequences climbing a note at a time with a hold on beat three each bar, "
                                    "a minor-third trill, a falling run and a high minor sixth held; then two guitars a third apart picking "
                                    "each chord's triad up and down";
                    break;
                case SoloStyle::trillThenHold:
                    p.writer = Writer::trillHold; p.lastAsWritten = true;
                    p.description = "In on a fast trill, then one phrase a bar: a few pickup notes from beat three into a note held for beats, "
                                    "whole-step bends from the fourth and minor third, an octave lower before the last phrase and back up for "
                                    "the last note";
                    break;
                case SoloStyle::wahWaves:
                    p.writer = Writer::wahWaves; p.lastAsWritten = true;
                    p.description = "Three bursts of falling zigzag cells, each landing on a held note, with lighter triplet lines between; "
                                    "pure minor pentatonic high up, a trill to start and end, falling to the low root over the last bars, "
                                    "almost no bends";
                    break;
                case SoloStyle::majorRubOverMinorRiff:
                    p.writer = Writer::majorRub; p.lastAsWritten = true;
                    p.description = "The key's major pentatonic over a minor riff: a calm first half of long phrases, a long note and a rest, "
                                    "then one build (a pedal cell climbing, sixteenths round the top, a major-third double stop) and two long "
                                    "notes bent up slowly";
                    break;
                case SoloStyle::octaveLeapsAndCries:
                    p.writer = Writer::octaveCries; p.lastAsWritten = true;
                    p.description = "Big leaps of register: a burst of minor-third double stops, a phrase two octaves down, then the top; a "
                                    "note bent into the root again and again, wide slow bends from the fourth, falling octave pairs each "
                                    "dipped with the bar, a held fifth double stop and the last note bent up a fourth and back";
                    break;
                case SoloStyle::lateCallsBentHome:
                    p.writer = Writer::lateCalls; p.lastAsWritten = true;
                    p.description = "Three short calls coming in late in the bar, each landing on the fourth bent up into from a whole step, "
                                    "then one long phrase building to the end; most held notes start a slow bend into a chord tone, "
                                    "major-third double stops now and then";
                    break;
                case SoloStyle::cellsUpShakeTheTop:
                    p.writer = Writer::cellsUp; p.lastAsWritten = true;
                    p.description = "A stream of four-note cells, each played three or four times and moved a scale step up, climbing two "
                                    "octaves; a held note shaken very wide, a long low note, then two short climbs to the top held and shaken; "
                                    "the blues scale and the ninth";
                    break;
                case SoloStyle::stopTimeDoubleStops:
                    p.writer = Writer::stopTime; p.lastAsWritten = true; p.legato = false;
                    p.description = "A screaming octave tremolo near the top, then held double stops (fourths, octaves, a unison bend) one "
                                    "every other bar where the band stops, one short run down and a minor-third shake between, a last double "
                                    "stop held";
                    break;
                case SoloStyle::pickupIntoChordStabs:
                    p.writer = Writer::chordStabs; p.lastAsWritten = true; p.legato = false;
                    p.description = "A two-beat sixteenth pickup into a held four-note seventh chord of the chord there, three times, the last "
                                    "answered by the root; a short line into the root; then scale runs each landing on a held note a step "
                                    "higher, ending on the second";
                    break;
                case SoloStyle::bluesCurlsUnderTheTonic:
                    p.writer = Writer::bluesCurls; p.lastAsWritten = true;
                    p.description = "Minor pentatonic over major chords low down, in the octave under the tonic: eighths and sixteenths, many "
                                    "off the beat, the fourth curled a half step, sixth and tenth double stops, busiest two-thirds through, "
                                    "the root held at the end";
                    break;
                case SoloStyle::pickupQuarterBreak:
                    p.writer = Writer::pickupQuarter; p.lastAsWritten = true;
                    p.description = "One cell said again and again with new notes: three sixteenths into a quarter on the beat, shaken; a run "
                                    "down and a long note halfway, one held bend near the end, then a top note rung with vibrato for the last "
                                    "quarter of the solo";
                    break;
                case SoloStyle::unpluggedPentatonicStream:
                    p.writer = Writer::unpluggedStream; p.lastAsWritten = true;
                    p.description = "A quiet continuous line with no real rests: eighths and sixteenths, many on the and, each bar entered "
                                    "late, the register rising and falling every four bars and ending lower than it began, small bends on the "
                                    "fourth only";
                    break;
                case SoloStyle::tripletHammerFallingTune:
                    p.writer = Writer::tripletHammer; p.lastAsWritten = true;
                    p.description = "One note hammered in quarter-note triplets across the bar lines, then in eighth triplets; then a falling "
                                    "major pentatonic tune in eighths and triplets with one long hold, ending on the sixth (the minor third in "
                                    "a minor key)";
                    break;
                case SoloStyle::tuneAnOctaveDown:
                    p.writer = Writer::tuneDown; p.lastAsWritten = true;
                    p.description = "A low singable tune of two-bar phrases played as exact copies, then a two-note phrase rocking four times; "
                                    "about a note a beat, a long note tied over each bar line, ornaments only on the long notes (a fall, a "
                                    "bend and back, a wide shake)";
                    break;
                case SoloStyle::riffOnAWarpedBar:
                    p.writer = Writer::warpedRiff; p.lastAsWritten = true;
                    p.description = "Three notes (the tonic, fifth and flat seven) high up in one-bar cells, each opening and ending on a long "
                                    "note, a four-bar cycle played the same to the end; the whammy bar shimmering most notes, a pre-bend let "
                                    "down, dips that stay down";
                    break;
                case SoloStyle::sungTwiceTurned:
                    p.writer = Writer::sungTwice; p.lastAsWritten = true; p.legato = false;
                    p.description = "A small tune of short phrases, most coming in as pickups, notes struck again and steps, half-step turns "
                                    "on held notes and two chromatic climbs into the top; played twice, only its last bars changed to land on "
                                    "the tonic, doubled an octave down";
                    break;
                case SoloStyle::seesawAndRing:
                    p.writer = Writer::seesaw; p.lastAsWritten = true; p.legato = false;
                    p.description = "Quarter notes on the beat seesawing between the chord's low root and a note an octave, fifth or seventh "
                                    "above, the high ones bent and shaken, busiest first and dying away, a four-note chord rung over the last "
                                    "bars";
                    break;
                case SoloStyle::fourBendsAndOut:
                    p.writer = Writer::fourBends; p.lastAsWritten = true; p.endings = { { Ending::powerChordStabs, 1.0f } };
                    p.description = "Few phrases, each ending on a long note: one note held, bent and let down, a pickup into the minor third, "
                                    "two quicker phrases slid into from below, the peak climbing to the octave, and out on power chords in "
                                    "sixteenths";
                    break;
                // (0.246.0) Round ten's songs' solos (shapes only; our names).
                case SoloStyle::slideBluesCalls:
                    p.writer = Writer::slideCalls; p.lastAsWritten = true; p.legato = false;
                    p.description = "Two-bar calls: a note slid into, a few eighths around the blues scale (more as the solo goes), then a bent landing on the chord's root or fifth";
                    break;
                case SoloStyle::twinMelodyInOctaves:
                    p.writer = Writer::twinOctaves; p.lastAsWritten = true; p.legato = false;
                    p.description = "A sung melody stepping through the key, quarters first and eighths later, every note doubled an octave by a second guitar (the lane's second track), landings bent or held";
                    break;
                case SoloStyle::cleanScoopedBallad:
                    p.writer = Writer::scoopBallad; p.lastAsWritten = true; p.legato = false;
                    p.description = "A slow ballad melody: each phrase scooped into from below, steps through the key, a bent or held landing on the chord";
                    break;
                case SoloStyle::eighthHookOnTheChanges:
                    p.writer = Writer::hookChanges; p.lastAsWritten = true; p.legato = false;
                    p.description = "One six-eighth hook moved onto every bar's chord, every fourth bar a bent root held instead";
                    break;
                case SoloStyle::tremoloThenFlurry:
                    p.writer = Writer::tremoloFlurry; p.lastAsWritten = true; p.legato = false;
                    p.description = "One high note picked over and over for the first three eighths of the solo, a bar's flurry down the scale, then bent calls to the end";
                    break;
                case SoloStyle::heldBendsAnsweredByBursts:
                    p.writer = Writer::bendsBursts; p.lastAsWritten = true; p.legato = false;
                    p.description = "A held bend into the chord, answered by a burst of sixteenths falling down the scale and a bent landing, the bursts longer as the solo goes";
                    break;
                // (0.260.0) Round eleven's songs' solos (shapes only; our names).
                case SoloStyle::fifthSeesawInThrees:
                    p.writer = Writer::fifthSeesaw; p.lastAsWritten = true; p.legato = false;
                    p.description = "Two notes a fourth apart, the chord's root over its fifth, on a 3+3+2 grid, each two-bar phrase ending in a pickup and five sixteenths on the next chord's fifth, tighter later";
                    break;
                case SoloStyle::chromaticSighsDown:
                    p.writer = Writer::chromaticSighs; p.lastAsWritten = true; p.legato = false;
                    p.description = "Eighth notes: each bar a high chord tone sighing down by half steps to the next chord tone and rocking there, the second half higher with a note under each downbeat";
                    break;
                case SoloStyle::tuneInQuartersFourTimes:
                    p.writer = Writer::tuneInQuarters; p.lastAsWritten = true; p.legato = false;
                    p.description = "A plain four-bar tune in quarter notes stepping up from the tonic, two notes on 3 and 4, one held with a slow vibrato, played again and again";
                    break;
                case SoloStyle::unisonTwinRunsDown:
                    p.writer = Writer::unisonTwinRuns; p.lastAsWritten = true; p.legato = false;
                    p.description = "Two guitars in exact unison: a pickup into a held note, held notes answered by quick sixteenth groups, scale runs down each a step lower, falling fourth pairs to close";
                    break;
                case SoloStyle::stutterTrillClimb:
                    p.writer = Writer::stutterTrill; p.lastAsWritten = true; p.legato = false;
                    p.description = "Short spaced phrases answered by a second guitar's held notes, then a bar stuttering on one note, two bars of a half-step trill in dotted groups and a short climb";
                    break;
                case SoloStyle::repeatedNotesDownTheScale:
                    p.writer = Writer::repeatedDown; p.lastAsWritten = true; p.legato = false;
                    p.description = "Each scale note struck three times in sixteenths, stepping down from the key's octave for two bars, answered by a fourth rocked for two";
                    break;
                case SoloStyle::dottedRepeatsWholeTone:
                    p.writer = Writer::dottedRepeats; p.lastAsWritten = true; p.legato = false;
                    p.description = "One note repeated in a dotted grouping, then the same a half step lower, sparse fragments over a second guitar's held notes, a whole-tone climb in dotted eighths";
                    break;
                case SoloStyle::triadCellsQuarterWalk:
                    p.writer = Writer::triadCells; p.lastAsWritten = true; p.legato = false;
                    p.description = "Five-note triad cells in sixteenths each half bar, a top line over a pedal, a line in eighths, four quarters walking down, a sixteenth line, every eight bars";
                    break;
                // (0.270.0) Round twelve's songs' solos (shapes only; our names).
                case SoloStyle::cellsTurnsSweepsBarByBar:
                    p.writer = Writer::cellsTurnsSweeps; p.lastAsWritten = true; p.legato = false;
                    p.description = "An eight-bar plan, each bar on its chord: falling four-note cells and a held note, a falling scale, climbing neighbour turns, the triad down, triad cells falling, chromatic turns round the fifth, an octave dyad";
                    break;
                case SoloStyle::twinPickupsChromaticTurns:
                    p.writer = Writer::twinPickupsTurns; p.lastAsWritten = true; p.legato = false;
                    p.description = "Two leads a third apart: five eighths climbing from 2-and, four eighths round the octave on the next bar's 3 and 4, then held notes a half step apart and sixteenth turns";
                    break;
                case SoloStyle::cleanDoubleStopsThenTwinThirds:
                    p.writer = Writer::cleanStopsTwinThirds; p.lastAsWritten = true; p.legato = false;
                    p.description = "Clean double stops slid into and held, a six-note run down every second bar, then eighth phrases round the chord tones, a second lead a third under for the last quarter";
                    break;
                case SoloStyle::runsThenASweepOnEveryChord:
                    p.writer = Writer::runsThenSweeps; p.lastAsWritten = true; p.legato = false;
                    p.description = "Two calm bars, an arpeggio up and a chromatic fall, sixteenth climbs from the 1-e into held notes, then each chord's triad swept up and down to close";
                    break;
                case SoloStyle::chromaticClimbsTwinTremolo:
                    p.writer = Writer::chromaticClimbsTwinTremolo; p.lastAsWritten = true; p.legato = false;
                    p.description = "Two leads: held notes and chromatic sixteenth climbs, a falling arpeggio, a motif doubled an octave down; then one note picked over and over and a jump up held, a step lower each bar";
                    break;
                case SoloStyle::heldFlutterDiminishedCells:
                    p.writer = Writer::heldFlutterDimCells; p.lastAsWritten = true; p.legato = false;
                    p.description = "Held notes on the root, octave and fifth, a bar of a two-note flutter, five-note diminished cells moved up the chord, then quarters climbing a step at a time to a held top";
                    break;
                // (0.299.0) Round thirteen's songs' solos (shapes only; our names).
                case SoloStyle::sparseCriesLickTrill:
                    p.writer = Writer::sparseCries; p.lastAsWritten = true; p.legato = false;
                    p.description = "Sparse high cries bent a half step into the chord, one lick three times with a blues turn, an off-beat repeat, a climb, a two-bar half-step trill, a fall, then winding down to the root";
                    break;
                case SoloStyle::stutteredSixteenthsInThrees:
                    p.writer = Writer::stutterThrees; p.lastAsWritten = true; p.legato = false;
                    p.description = "High sixteenths broken by a rest every third step, so the line falls in three-note cells across the beat, shuffling among neighbouring notes, even and unbent";
                    break;
                case SoloStyle::longNotePickupsToPeaks:
                    p.writer = Writer::pickupsToPeaks; p.lastAsWritten = true; p.legato = false;
                    p.description = "One high note held for bars, then two-bar phrases: a sixteenth pickup into a held peak on the downbeat, a line falling to a held lower note; the peak held longer each time, a long last note and a fast fall";
                    break;
                case SoloStyle::heldPeaksTripletFalls:
                    p.writer = Writer::heldPeaksFalls; p.lastAsWritten = true; p.legato = false;
                    p.description = "High notes held with vibrato, then falls in sixteenths and sixteenth triplets; a run up into the top, the peak re-struck in triplets, a two-octave fall, then a climb out in eighth triplets to the top";
                    break;
                case SoloStyle::bentDyadsCyclingCell:
                    p.writer = Writer::bentDyadsCell; p.lastAsWritten = true; p.legato = false;
                    p.description = "Bent two-note stabs, a held dyad let down, one note bent in 3+3+2, runs down and up, held bends stepping down with grace notes, a three-note cell over a pedal, low stabs and a doubled climb to the top";
                    break;
                case SoloStyle::stopStartRiffingThrees:
                    p.writer = Writer::stopStartThrees; p.lastAsWritten = true; p.legato = false;
                    p.description = "Built from the band's rhythms: eighths from the and of one that stop short, two-note bends, one note repeated over a second guitar's octave, three-note cells down two octaves, a climb, then sparse held notes";
                    break;
                case SoloStyle::rollingCellsFlickedHolds:   // (0.307.0)
                    p.writer = Writer::rollingCells; p.lastAsWritten = true; p.legato = false;
                    p.description = "Three-note scale cells in sixteenths climbing a step each beat and a bar falling home; a high fifth held and flicked; triplet pairs and a bar of tenths; a turn on every beat landing higher; a run falling to the low tonic";
                    break;
                case SoloStyle::pickupNotesHighPushes:
                    p.writer = Writer::pickupPushes; p.lastAsWritten = true; p.legato = false;
                    p.description = "A ballad: the fifth held, the minor third, the root; a long sixth and an arpeggio up; then nearly silent, single notes pushed on the bar's last sixteenth climbing an octave, a top note with a triplet turn, a triplet fall home";
                    break;
                case SoloStyle::automatic: break;
            }
            if (p.notesPerBeat <= 0.0f)
                p.notesPerBeat = (p.startDensity + p.peakDensity) * 0.5f / 4.0f;   // (the player styles: their old densities)
            return p;
        }

        const ChordSpan& spanAt (const std::vector<ChordSpan>& spans, double songBeat)
        {
            for (const auto& s : spans)
                if (songBeat < s.end - 1.0e-9)
                    return s;
            return spans.back();
        }

        bool has (const std::vector<int>& list, int v) { return std::find (list.begin(), list.end(), v) != list.end(); }

        std::vector<int> chordPcs (const Chord& c)
        {
            const auto t = c.pitchClasses();
            return { t.begin(), t.end() };
        }

        // The scale over a chord: minor pentatonic on the key's minor root (its relative minor in a major key:
        // the major pentatonic) and the style's added notes; over a major chord, where the style does it, the
        // chord's own major pentatonic.
        std::vector<int> scaleOver (const ChordSpan& span, const Profile& p)
        {
            std::vector<int> out;
            const auto add = [&out] (int pc) { if (! has (out, pcOf (pc))) out.push_back (pcOf (pc)); };
            if (p.noThird)
            {
                // (0.133.0) The rock vamp's: the key's tonic, 2nd, 4th, 5th and b7, whatever the chord.
                for (const auto s : { 0, 2, 5, 7, 10 })
                    add (span.key.pitchClass() + s);
                return out;
            }
            if (p.sourScale || p.mixolydian)
            {
                // (0.136.0) The sour scale (the key's 1 2 4 5 b6 6: no third, no b7) or mixolydian on the key's tonic.
                for (const auto s : p.sourScale ? std::vector<int> { 0, 2, 5, 7, 8, 9 } : std::vector<int> { 0, 2, 4, 5, 7, 9, 10 })
                    add (span.key.pitchClass() + s);
                return out;
            }
            if (p.chordRootPhrygian)
            {
                // (0.135.0) The eastern scale (1 b2 3 4 5 b6 b7) moved onto each chord's own root.
                for (const auto s : { 0, 1, 4, 5, 7, 8, 10 })
                    add (span.chord.root + s);
                return out;
            }
            if (p.majorOnMajor && span.chord.type == Chord::Type::major)
            {
                for (const auto s : { 0, 2, 4, 7, 9 })
                    add (span.chord.root + s);
                if (p.blueOnMajor) { add (span.chord.root + 3); add (span.chord.root + 10); }
                return out;
            }
            const auto minorRoot = span.key.minor || p.minorOnTonic ? span.key.pitchClass() : span.key.pitchClass() + 9;
            for (const auto s : { 0, 3, 5, 7, 10 })
                add (minorRoot + s);
            if (p.ninth) add (minorRoot + 2);
            if (p.sixth) add (minorRoot + 9);
            if (p.majorThird) add (minorRoot + 4);
            if (p.aeolian) { add (minorRoot + 2); add (minorRoot + 8); }
            if (p.gypsy) { add (minorRoot + 2); add (minorRoot + 8); add (minorRoot + 11); }
            if (p.flatFive) add (minorRoot + 6);
            if (p.phrygianDominant) { add (minorRoot + 1); add (minorRoot + 4); add (minorRoot + 8); }
            return out;
        }

        std::vector<int> poolOf (const std::vector<int>& pcs, int low, int high)
        {
            std::vector<int> out;
            for (auto n = low; n <= high; ++n)
                if (has (pcs, pcOf (n)))
                    out.push_back (n);
            return out;
        }

        int nearestIndex (const std::vector<int>& pool, double pitch)
        {
            auto best = 0;
            for (size_t i = 1; i < pool.size(); ++i)
                if (std::abs (pool[i] - pitch) < std::abs (pool[(size_t) best] - pitch))
                    best = (int) i;
            return best;
        }

        // The nearest pitch in [low, high] with one of `pcs`.
        int nearestOf (const std::vector<int>& pcs, double around, int low, int high)
        {
            auto best = -1;
            for (auto n = low; n <= high; ++n)
                if (has (pcs, pcOf (n)) && (best < 0 || std::abs (n - around) < std::abs (best - around)))
                    best = n;
            return best < 0 ? juce::jlimit (low, high, juce::roundToInt (around)) : best;
        }

        struct Motif
        {
            std::vector<double> at;   // beats into the phrase
            std::vector<int> steps;   // scale steps from the note before (the first: 0)
        };

        // A phrase's rhythm: `count` notes on the grid inside `playable` beats, strong places first.
        std::vector<double> rhythmOf (int count, double playable, double grid, juce::Random& r, bool pickup)
        {
            std::vector<double> slots;
            for (auto x = 0.0; x < playable - 1.0e-9; x += grid)
                slots.push_back (x);
            count = juce::jlimit (1, juce::jmax (1, (int) slots.size()), count);
            std::vector<std::pair<double, double>> scored;   // (score, place)
            for (const auto x : slots)
            {
                const auto onBeat = std::abs (x - std::round (x)) < 1.0e-6;
                const auto onHalf = std::abs (x * 2.0 - std::round (x * 2.0)) < 1.0e-6;
                auto w = onBeat ? 1.0 : onHalf ? 0.7 : 0.45;
                if (pickup && x < 1.0e-6)
                    w *= 0.4;   // (a pickup start: off the first beat)
                scored.push_back ({ w * (0.6 + 0.8 * r.nextDouble()), x });
            }
            std::sort (scored.begin(), scored.end(), [] (const auto& a, const auto& b) { return a.first > b.first; });
            std::vector<double> out;
            for (int i = 0; i < count; ++i)
                out.push_back (scored[(size_t) i].second);
            std::sort (out.begin(), out.end());
            return out;
        }

        // An arch: up through the first half, down the second; steps of one, now and then two.
        std::vector<int> contourOf (int count, juce::Random& r)
        {
            std::vector<int> steps { 0 };
            for (int i = 1; i < count; ++i)
            {
                const auto rising = i < (count + 1) / 2;
                auto s = r.nextFloat() < 0.25f ? 2 : 1;
                if (r.nextFloat() < 0.2f)
                    s = -s;   // (a turn)
                steps.push_back (rising ? s : -s);
            }
            return steps;
        }

        void addNote (std::vector<LineNote>& notes, double at, double length, int pitch, int velocity)
        {
            LineNote n;
            n.beat = at;
            n.length = juce::jmax (0.05, length);
            n.pitch = pitch;
            n.velocity = GuitarVelocity::of (juce::jlimit (1, 127, velocity));
            notes.push_back (n);
        }
    }

    //==========================================================================
    const std::vector<SoloStyle>& soloStyles()
    {
        static const std::vector<SoloStyle> all { SoloStyle::automatic, SoloStyle::soaringBends, SoloStyle::rockSwagger,
                                                  SoloStyle::tapAndDive, SoloStyle::bluesHammer,
                                                  SoloStyle::screamAndDive, SoloStyle::thrashFire, SoloStyle::pinchSqueal,
                                                  SoloStyle::progPrecision, SoloStyle::glamFlash, SoloStyle::sleazeBlues,
                                                  SoloStyle::topHatMelody, SoloStyle::purpleScream, SoloStyle::gypsyShred,
                                                  SoloStyle::tensionRelease, SoloStyle::torturedBends, SoloStyle::grungeMelody,
                                                  SoloStyle::singingBends, SoloStyle::shuffleConversation, SoloStyle::slowBuildRakes,
                                                  SoloStyle::fallingMajorMelody, SoloStyle::sungInTheGaps, SoloStyle::rollingSequences,
                                                  SoloStyle::laidBackBends, SoloStyle::cycleTheme, SoloStyle::twoSpeeds, SoloStyle::lickTwice,
                                                  SoloStyle::repeatedBendClimb, SoloStyle::chordChasingArpeggios, SoloStyle::pedalDyadHook,
                                                  SoloStyle::hotStartCoolDown, SoloStyle::unisonBendAnthem, SoloStyle::octaveMelodyBuild,
                                                  SoloStyle::openStringPedalFire, SoloStyle::twinLeadHarmony, SoloStyle::easternTremoloStorm,
                                                  SoloStyle::whammyWail, SoloStyle::trillFallTag,
                                                  SoloStyle::cellWithTheChanges, SoloStyle::holdAndAccelerate, SoloStyle::whammyFire,
                                                  SoloStyle::legatoThrows, SoloStyle::squealsAndSextuplets, SoloStyle::chimingFourths,
                                                  SoloStyle::dottedBendChain, SoloStyle::hookThirdsHook, SoloStyle::bentRiffSolo,
                                                  SoloStyle::tremoloPedalOutro, SoloStyle::burstAndBend,
                                                  SoloStyle::burstBlocksSqueals, SoloStyle::bendsThenClimb, SoloStyle::bottomToTopClimb,
                                                  SoloStyle::burstBarBurst, SoloStyle::balladIntoFire, SoloStyle::halfSpeedBentCells,
                                                  SoloStyle::pedalClimbTremolo, SoloStyle::slowStaircaseBends, SoloStyle::loopedPullOffs,
                                                  SoloStyle::tritoneStaircase, SoloStyle::shuffleSnarl, SoloStyle::breakdownTrill,
                                                  SoloStyle::slowEasternTwins, SoloStyle::heldLineRisingCells, SoloStyle::statedRaisedDropped,
                                                  SoloStyle::tradedTurns, SoloStyle::callAndChant, SoloStyle::fixedHead, SoloStyle::shuffleTrade,
                                                  SoloStyle::sextupletLoopsDives, SoloStyle::pickedHymn, SoloStyle::oneTrickABlock, SoloStyle::turnsDownTheScale,
                                                  SoloStyle::octaveBallad, SoloStyle::steppingBendCalls, SoloStyle::contourCells, SoloStyle::loopedCellsAcross,
                                                  SoloStyle::fallingPedalSextuplets, SoloStyle::easternLegatoRuns, SoloStyle::cryingHalfSteps, SoloStyle::floatingLine,
                                                  SoloStyle::addNineMelody, SoloStyle::gearShiftStream, SoloStyle::barOstinato, SoloStyle::triadCellSweeps,
                                                  SoloStyle::heldOverFallingBass,
                                                  SoloStyle::heldBendTalker, SoloStyle::sprintBendRunDown, SoloStyle::slideInOutro, SoloStyle::sourBendsStabs,
                                                  SoloStyle::valleyLaunch, SoloStyle::chromaticVampFlow, SoloStyle::riffRegisterBreak,
                                                  SoloStyle::threesAcrossBlocks, SoloStyle::riffTalkCallStab, SoloStyle::riffDoubleStopUnison,
                                                  SoloStyle::tremoloThenTalk, SoloStyle::riffStutterBreak, SoloStyle::twinThirdsSingalong,
                                                  SoloStyle::swayingThirdsTheme, SoloStyle::stillCellMovingChords,
                                                  SoloStyle::holdPedalTwinStorm, SoloStyle::panelsOverTheChug, SoloStyle::sequenceThenTwinArpeggios, SoloStyle::trillThenHold,
                                                  SoloStyle::wahWaves, SoloStyle::majorRubOverMinorRiff, SoloStyle::octaveLeapsAndCries, SoloStyle::lateCallsBentHome,
                                                  SoloStyle::cellsUpShakeTheTop, SoloStyle::stopTimeDoubleStops, SoloStyle::pickupIntoChordStabs, SoloStyle::bluesCurlsUnderTheTonic,
                                                  SoloStyle::pickupQuarterBreak, SoloStyle::unpluggedPentatonicStream, SoloStyle::tripletHammerFallingTune, SoloStyle::tuneAnOctaveDown,
                                                  SoloStyle::riffOnAWarpedBar, SoloStyle::sungTwiceTurned, SoloStyle::seesawAndRing, SoloStyle::fourBendsAndOut,
                                                  SoloStyle::slideBluesCalls, SoloStyle::twinMelodyInOctaves, SoloStyle::cleanScoopedBallad, SoloStyle::eighthHookOnTheChanges, SoloStyle::tremoloThenFlurry, SoloStyle::heldBendsAnsweredByBursts,
                                                  SoloStyle::fifthSeesawInThrees, SoloStyle::chromaticSighsDown, SoloStyle::tuneInQuartersFourTimes, SoloStyle::unisonTwinRunsDown, SoloStyle::stutterTrillClimb, SoloStyle::repeatedNotesDownTheScale, SoloStyle::dottedRepeatsWholeTone, SoloStyle::triadCellsQuarterWalk,
                                                  SoloStyle::cellsTurnsSweepsBarByBar, SoloStyle::twinPickupsChromaticTurns, SoloStyle::cleanDoubleStopsThenTwinThirds, SoloStyle::runsThenASweepOnEveryChord, SoloStyle::chromaticClimbsTwinTremolo, SoloStyle::heldFlutterDiminishedCells,
                                                  SoloStyle::sparseCriesLickTrill, SoloStyle::stutteredSixteenthsInThrees, SoloStyle::longNotePickupsToPeaks, SoloStyle::heldPeaksTripletFalls, SoloStyle::bentDyadsCyclingCell, SoloStyle::stopStartRiffingThrees, SoloStyle::pickupNotesHighPushes,
                                                  SoloStyle::rollingCellsFlickedHolds };
        return all;
    }

    juce::String soloStyleName (SoloStyle s)
    {
        switch (s)
        {
            case SoloStyle::automatic: return "BY STYLE";
            case SoloStyle::soaringBends: return "SOARING BENDS";
            case SoloStyle::rockSwagger: return "ROCK 'N' ROLL SWAGGER";
            case SoloStyle::tapAndDive: return "TAP & DIVE";
            case SoloStyle::bluesHammer: return "BLUES HAMMER";
            case SoloStyle::screamAndDive: return "SCREAM & DIVE";
            case SoloStyle::thrashFire: return "THRASH FIRE";
            case SoloStyle::pinchSqueal: return "PINCH SQUEAL";
            case SoloStyle::progPrecision: return "PROG PRECISION";
            case SoloStyle::glamFlash: return "GLAM FLASH";
            case SoloStyle::sleazeBlues: return "SLEAZE BLUES";
            case SoloStyle::topHatMelody: return "TOP HAT MELODY";
            case SoloStyle::purpleScream: return "PURPLE SCREAM";
            case SoloStyle::gypsyShred: return "GYPSY SHRED";
            case SoloStyle::tensionRelease: return "TENSION & RELEASE";
            case SoloStyle::torturedBends: return "TORTURED BENDS";
            case SoloStyle::grungeMelody: return "GRUNGE MELODY";
            case SoloStyle::singingBends: return "SINGING BENDS";
            case SoloStyle::shuffleConversation: return "SHUFFLE CONVERSATION";
            case SoloStyle::slowBuildRakes: return "SLOW BUILD WITH RAKES";
            case SoloStyle::fallingMajorMelody: return "FALLING MAJOR MELODY";
            case SoloStyle::sungInTheGaps: return "SUNG IN THE GAPS";
            case SoloStyle::rollingSequences: return "ROLLING SEQUENCES";
            case SoloStyle::laidBackBends: return "LAID-BACK SWEET BENDS";
            case SoloStyle::cycleTheme: return "THEME EVERY ROUND";
            case SoloStyle::twoSpeeds: return "TWO SPEEDS";
            case SoloStyle::lickTwice: return "LICK TWICE TO END";
            case SoloStyle::repeatedBendClimb: return "REPEATED BEND CLIMB";
            case SoloStyle::chordChasingArpeggios: return "CHORD-CHASING ARPEGGIOS";
            case SoloStyle::pedalDyadHook: return "PEDAL DYAD HOOK";
            case SoloStyle::hotStartCoolDown: return "HOT START, COOL DOWN";
            case SoloStyle::unisonBendAnthem: return "UNISON BEND ANTHEM";
            case SoloStyle::octaveMelodyBuild: return "OCTAVE MELODY BUILD";
            case SoloStyle::openStringPedalFire: return "OPEN-STRING PEDAL FIRE";
            case SoloStyle::twinLeadHarmony: return "TWIN-LEAD HARMONY";
            case SoloStyle::easternTremoloStorm: return "EASTERN TREMOLO STORM";
            case SoloStyle::whammyWail: return "WHAMMY WAIL";
            case SoloStyle::trillFallTag: return "TRILL & FALL TAG";
            case SoloStyle::cellWithTheChanges: return "CELL WITH THE CHANGES";
            case SoloStyle::holdAndAccelerate: return "HOLD & ACCELERATE";
            case SoloStyle::whammyFire: return "WHAMMY FIRE";
            case SoloStyle::legatoThrows: return "LEGATO THROWS";
            case SoloStyle::squealsAndSextuplets: return "SQUEALS & SEXTUPLETS";
            case SoloStyle::chimingFourths: return "CHIMING FOURTHS";
            case SoloStyle::dottedBendChain: return "DOTTED BEND CHAIN";
            case SoloStyle::hookThirdsHook: return "HOOK, THIRDS, HOOK";
            case SoloStyle::bentRiffSolo: return "BENT RIFF SOLO";
            case SoloStyle::tremoloPedalOutro: return "TREMOLO PEDAL OUTRO";
            case SoloStyle::burstAndBend: return "BURST AND BEND";
            case SoloStyle::burstBlocksSqueals: return "BURST BLOCKS & SQUEALS";
            case SoloStyle::bendsThenClimb: return "BENDS, THEN THE CLIMB";
            case SoloStyle::bottomToTopClimb: return "BOTTOM-TO-TOP CLIMB";
            case SoloStyle::burstBarBurst: return "BURST, BAR, BURST";
            case SoloStyle::balladIntoFire: return "BALLAD INTO FIRE";
            case SoloStyle::halfSpeedBentCells: return "HALF-SPEED BENT CELLS";
            case SoloStyle::pedalClimbTremolo: return "PEDAL CLIMB & TREMOLO DYADS";
            case SoloStyle::slowStaircaseBends: return "SLOW STAIRCASE OF BENDS";
            case SoloStyle::loopedPullOffs: return "LOOPED PULL-OFF CELLS";
            case SoloStyle::tritoneStaircase: return "TRITONE STAIRCASE";
            case SoloStyle::shuffleSnarl: return "SHUFFLE SNARL";
            case SoloStyle::breakdownTrill: return "BREAKDOWN TRILL";
            case SoloStyle::slowEasternTwins: return "SLOW EASTERN TWINS";
            case SoloStyle::heldLineRisingCells: return "HELD LINE & RISING CELLS";
            case SoloStyle::statedRaisedDropped: return "STATED, RAISED, DROPPED";
            case SoloStyle::tradedTurns: return "TRADED TURNS";
            case SoloStyle::callAndChant: return "CALL & UNISON CHANT";
            case SoloStyle::fixedHead: return "FIXED HEAD, NEW ANSWERS";
            case SoloStyle::shuffleTrade: return "SHUFFLE TRADE";
            case SoloStyle::sextupletLoopsDives: return "SEXTUPLET LOOPS & DIVES";
            case SoloStyle::pickedHymn: return "PICKED HYMN";
            case SoloStyle::oneTrickABlock: return "ONE TRICK A BLOCK";
            case SoloStyle::turnsDownTheScale: return "TURNS DOWN THE SCALE";
            case SoloStyle::octaveBallad: return "OCTAVE BALLAD";
            case SoloStyle::steppingBendCalls: return "STEPPING BEND CALLS";
            case SoloStyle::contourCells: return "CONTOUR CELLS";
            case SoloStyle::loopedCellsAcross: return "LOOPED CELLS ACROSS THE BEAT";
            case SoloStyle::fallingPedalSextuplets: return "FALLING PEDAL SEXTUPLETS";
            case SoloStyle::easternLegatoRuns: return "EASTERN LEGATO RUNS";
            case SoloStyle::cryingHalfSteps: return "CRYING HALF STEPS";
            case SoloStyle::floatingLine: return "FLOATING LINE";
            case SoloStyle::addNineMelody: return "ADD-NINE MELODY";
            case SoloStyle::gearShiftStream: return "GEAR-SHIFT STREAM";
            case SoloStyle::barOstinato: return "BAR OSTINATO";
            case SoloStyle::triadCellSweeps: return "TRIAD CELL SWEEPS";
            case SoloStyle::heldOverFallingBass: return "HELD OVER A FALLING BASS";
            case SoloStyle::heldBendTalker: return "HELD-BEND TALKER";
            case SoloStyle::sprintBendRunDown: return "SPRINT, BEND, RUN DOWN";
            case SoloStyle::slideInOutro: return "SLIDE-IN OUTRO MELODY";
            case SoloStyle::sourBendsStabs: return "SOUR BENDS & STABS";
            case SoloStyle::valleyLaunch: return "VALLEY LAUNCH";
            case SoloStyle::chromaticVampFlow: return "CHROMATIC VAMP FLOW";
            case SoloStyle::riffRegisterBreak: return "RIFF-REGISTER BREAK";
            case SoloStyle::threesAcrossBlocks: return "THREES ACROSS THE BLOCKS";
            case SoloStyle::riffTalkCallStab: return "RIFF-TALK CALL & STAB";
            case SoloStyle::riffDoubleStopUnison: return "RIFF DOUBLE-STOP, UNISON PEAK";
            case SoloStyle::tremoloThenTalk: return "TREMOLO, THEN THE TALK";
            case SoloStyle::riffStutterBreak: return "RIFF STUTTER BREAK";
            case SoloStyle::twinThirdsSingalong: return "TWIN THIRDS SINGALONG";
            case SoloStyle::swayingThirdsTheme: return "SWAYING THIRDS THEME";
            case SoloStyle::stillCellMovingChords: return "STILL CELL, MOVING CHORDS";
            case SoloStyle::holdPedalTwinStorm: return "HOLD, PEDAL, TWIN, STORM";
            case SoloStyle::panelsOverTheChug: return "PANELS OVER THE CHUG";
            case SoloStyle::sequenceThenTwinArpeggios: return "SEQUENCE SOLO, THEN TWIN ARPEGGIOS";
            case SoloStyle::trillThenHold: return "TRILL, THEN HOLD";
            case SoloStyle::wahWaves: return "WAH WAVES";
            case SoloStyle::majorRubOverMinorRiff: return "MAJOR RUB OVER A MINOR RIFF";
            case SoloStyle::octaveLeapsAndCries: return "OCTAVE LEAPS & CRIES";
            case SoloStyle::lateCallsBentHome: return "LATE CALLS, BENT HOME";
            case SoloStyle::cellsUpShakeTheTop: return "CELLS UP, SHAKE THE TOP";
            case SoloStyle::stopTimeDoubleStops: return "STOP-TIME DOUBLE STOPS";
            case SoloStyle::pickupIntoChordStabs: return "PICKUP INTO CHORD STABS, RUNS TO LAND";
            case SoloStyle::bluesCurlsUnderTheTonic: return "BLUES CURLS UNDER THE TONIC";
            case SoloStyle::pickupQuarterBreak: return "PICKUP-QUARTER BREAK, LONG RING";
            case SoloStyle::unpluggedPentatonicStream: return "UNPLUGGED PENTATONIC STREAM";
            case SoloStyle::tripletHammerFallingTune: return "TRIPLET HAMMER, THEN FALLING TUNE";
            case SoloStyle::tuneAnOctaveDown: return "THE TUNE AN OCTAVE DOWN";
            case SoloStyle::riffOnAWarpedBar: return "THE RIFF ON A WARPED BAR";
            case SoloStyle::sungTwiceTurned: return "SUNG TWICE, TURNED";
            case SoloStyle::seesawAndRing: return "SEESAW AND RING";
            case SoloStyle::fourBendsAndOut: return "FOUR BENDS AND OUT";
            case SoloStyle::slideBluesCalls: return "SLIDE BLUES CALLS";
            case SoloStyle::twinMelodyInOctaves: return "TWIN MELODY IN OCTAVES";
            case SoloStyle::cleanScoopedBallad: return "CLEAN SCOOPED BALLAD";
            case SoloStyle::eighthHookOnTheChanges: return "EIGHTH-NOTE HOOK ON THE CHANGES";
            case SoloStyle::tremoloThenFlurry: return "TREMOLO, THEN A FLURRY";
            case SoloStyle::heldBendsAnsweredByBursts: return "HELD BENDS ANSWERED BY BURSTS";
            case SoloStyle::fifthSeesawInThrees: return "FIFTH SEESAW IN THREES, A REPEATED-NOTE TAG";
            case SoloStyle::chromaticSighsDown: return "CHROMATIC SIGHS DOWN THE CHORDS";
            case SoloStyle::tuneInQuartersFourTimes: return "THE TUNE IN QUARTERS, OVER AND OVER";
            case SoloStyle::unisonTwinRunsDown: return "UNISON TWIN, RUNS DOWN, FOURTHS TO CLOSE";
            case SoloStyle::stutterTrillClimb: return "STUTTER BAR, HALF-STEP TRILL, CLIMB HOME";
            case SoloStyle::repeatedNotesDownTheScale: return "REPEATED NOTES DOWN THE SCALE, ROCKING ANSWER";
            case SoloStyle::dottedRepeatsWholeTone: return "DOTTED REPEATS, A WHOLE-TONE CLIMB";
            case SoloStyle::triadCellsQuarterWalk: return "TRIAD CELLS, A QUARTER WALK DOWN";
            case SoloStyle::cellsTurnsSweepsBarByBar: return "FALLING CELLS, TURNS AND SWEEPS, BAR BY BAR";
            case SoloStyle::twinPickupsChromaticTurns: return "TWIN PICKUPS, CHROMATIC TURNS";
            case SoloStyle::cleanDoubleStopsThenTwinThirds: return "CLEAN DOUBLE STOPS, THEN TWIN THIRDS";
            case SoloStyle::runsThenASweepOnEveryChord: return "RUNS, THEN A SWEEP ON EVERY CHORD";
            case SoloStyle::chromaticClimbsTwinTremolo: return "CHROMATIC CLIMBS, TWIN TREMOLO";
            case SoloStyle::heldFlutterDiminishedCells: return "HELD, FLUTTER, DIMINISHED CELLS, CLIMB";
            case SoloStyle::sparseCriesLickTrill: return "SPARSE CRIES, A LICK THREE TIMES, A TRILL";
            case SoloStyle::stutteredSixteenthsInThrees: return "STUTTERED HIGH SIXTEENTHS IN THREES";
            case SoloStyle::longNotePickupsToPeaks: return "LONG FIRST NOTE, PICKUPS TO THE PEAKS";
            case SoloStyle::heldPeaksTripletFalls: return "HELD PEAKS, TRIPLET FALLS, A CLIMB OUT";
            case SoloStyle::bentDyadsCyclingCell: return "BENT DYADS, RUNS, A CYCLING CELL, A CLIMB";
            case SoloStyle::stopStartRiffingThrees: return "STOP-START RIFFING, THREES DOWN THE NECK";
            case SoloStyle::pickupNotesHighPushes: return "PICKUP NOTES, HIGH PUSHES, A TRIPLET FALL";
            case SoloStyle::rollingCellsFlickedHolds: return "ROLLING CELLS, FLICKED HOLDS, BEAT TURNS";
        }
        return "BY STYLE";
    }

    SoloStyle soloStyleNamed (const juce::String& name)
    {
        for (const auto s : soloStyles())
            if (soloStyleName (s).equalsIgnoreCase (name.trim()))
                return s;
        return SoloStyle::automatic;
    }

    juce::String soloStyleDescription (SoloStyle s)
    {
        if (s == SoloStyle::automatic)
            return "The guitar STYLE's own: rock SINGING BENDS, nu-metal one of the eight from your round-four songs by the take, thrash and groove LICK TWICE TO END, "
                   "metalcore ROLLING SEQUENCES or one of three melodic metal styles by the take, shred TWO SPEEDS";
        return profileOf (s).description;
    }

    SoloStyle soloStyleForGuitarStyle (int guitarStyle)
    {
        switch (guitarStyle)
        {
            case 1: case 5: return SoloStyle::lickTwice;          // (thrash, groove)
            case 3: return SoloStyle::rollingSequences;           // (metalcore)
            case 4: return SoloStyle::twoSpeeds;                  // (shred)
            default: return SoloStyle::singingBends;              // (rock, nu-metal)
        }
    }

    SoloStyle soloStyleForGuitarStyle (int guitarStyle, int variation)
    {
        if (guitarStyle == 2)
        {
            // (0.162.0) Nu-metal: one of the eight from the owner's round-four songs, by the take.
            static const SoloStyle eight[] { SoloStyle::threesAcrossBlocks, SoloStyle::riffTalkCallStab, SoloStyle::riffDoubleStopUnison,
                                             SoloStyle::tremoloThenTalk, SoloStyle::riffStutterBreak, SoloStyle::twinThirdsSingalong,
                                             SoloStyle::swayingThirdsTheme, SoloStyle::stillCellMovingChords };
            return eight[(size_t) (((variation % 8) + 8) % 8)];
        }
        if (guitarStyle == 3)
        {
            // (0.207.0) Metalcore: ROLLING SEQUENCES (the take 0 one, as before) or one of round six's three metal styles.
            static const SoloStyle four[] { SoloStyle::rollingSequences, SoloStyle::holdPedalTwinStorm, SoloStyle::panelsOverTheChug,
                                            SoloStyle::sequenceThenTwinArpeggios };
            return four[(size_t) (((variation % 4) + 4) % 4)];
        }
        return soloStyleForGuitarStyle (guitarStyle);
    }

    //==========================================================================
    LineIdea composeSolo (SoloStyle style, const std::vector<ChordSpan>& spans, double beatsPerBar, const GuitarTuning& tuning,
                          const GuitarVelocities& vel, int variation, double shortest, double bpm)
    {
        const auto titled = [] (SoloStyle st) -> juce::String
        {
            switch (st)
            {
                case SoloStyle::soaringBends: return "Soaring Bends";
                case SoloStyle::rockSwagger: return "Rock 'n' Roll Swagger";
                case SoloStyle::tapAndDive: return "Tap & Dive";
                case SoloStyle::bluesHammer: return "Blues Hammer";
                case SoloStyle::screamAndDive: return "Scream & Dive";
                case SoloStyle::thrashFire: return "Thrash Fire";
                case SoloStyle::pinchSqueal: return "Pinch Squeal";
                case SoloStyle::progPrecision: return "Prog Precision";
                case SoloStyle::glamFlash: return "Glam Flash";
                case SoloStyle::sleazeBlues: return "Sleaze Blues";
                case SoloStyle::topHatMelody: return "Top Hat Melody";
                case SoloStyle::purpleScream: return "Purple Scream";
                case SoloStyle::gypsyShred: return "Gypsy Shred";
                case SoloStyle::tensionRelease: return "Tension & Release";
                case SoloStyle::torturedBends: return "Tortured Bends";
                case SoloStyle::grungeMelody: return "Grunge Melody";
                case SoloStyle::singingBends: return "Singing Bends";
                case SoloStyle::shuffleConversation: return "Shuffle Conversation";
                case SoloStyle::slowBuildRakes: return "Slow Build With Rakes";
                case SoloStyle::fallingMajorMelody: return "Falling Major Melody";
                case SoloStyle::sungInTheGaps: return "Sung In The Gaps";
                case SoloStyle::rollingSequences: return "Rolling Sequences";
                case SoloStyle::laidBackBends: return "Laid-Back Sweet Bends";
                case SoloStyle::cycleTheme: return "Theme Every Round";
                case SoloStyle::twoSpeeds: return "Two Speeds";
                case SoloStyle::lickTwice: return "Lick Twice To End";
                case SoloStyle::repeatedBendClimb: return "Repeated Bend Climb";
                case SoloStyle::chordChasingArpeggios: return "Chord-Chasing Arpeggios";
                case SoloStyle::pedalDyadHook: return "Pedal Dyad Hook";
                case SoloStyle::hotStartCoolDown: return "Hot Start, Cool Down";
                case SoloStyle::unisonBendAnthem: return "Unison Bend Anthem";
                case SoloStyle::octaveMelodyBuild: return "Octave Melody Build";
                case SoloStyle::openStringPedalFire: return "Open-String Pedal Fire";
                case SoloStyle::twinLeadHarmony: return "Twin-Lead Harmony";
                case SoloStyle::easternTremoloStorm: return "Eastern Tremolo Storm";
                case SoloStyle::whammyWail: return "Whammy Wail";
                case SoloStyle::trillFallTag: return "Trill & Fall Tag";
                case SoloStyle::cellWithTheChanges: return "Cell With The Changes";
                case SoloStyle::holdAndAccelerate: return "Hold & Accelerate";
                case SoloStyle::whammyFire: return "Whammy Fire";
                case SoloStyle::legatoThrows: return "Legato Throws";
                case SoloStyle::squealsAndSextuplets: return "Squeals & Sextuplets";
                case SoloStyle::chimingFourths: return "Chiming Fourths";
                case SoloStyle::dottedBendChain: return "Dotted Bend Chain";
                case SoloStyle::hookThirdsHook: return "Hook, Thirds, Hook";
                case SoloStyle::bentRiffSolo: return "Bent Riff Solo";
                case SoloStyle::tremoloPedalOutro: return "Tremolo Pedal Outro";
                case SoloStyle::burstAndBend: return "Burst And Bend";
                case SoloStyle::burstBlocksSqueals: return "Burst Blocks & Squeals";
                case SoloStyle::bendsThenClimb: return "Bends, Then The Climb";
                case SoloStyle::bottomToTopClimb: return "Bottom-To-Top Climb";
                case SoloStyle::burstBarBurst: return "Burst, Bar, Burst";
                case SoloStyle::balladIntoFire: return "Ballad Into Fire";
                case SoloStyle::halfSpeedBentCells: return "Half-Speed Bent Cells";
                case SoloStyle::pedalClimbTremolo: return "Pedal Climb & Tremolo Dyads";
                case SoloStyle::slowStaircaseBends: return "Slow Staircase Of Bends";
                case SoloStyle::loopedPullOffs: return "Looped Pull-Off Cells";
                case SoloStyle::tritoneStaircase: return "Tritone Staircase";
                case SoloStyle::shuffleSnarl: return "Shuffle Snarl";
                case SoloStyle::breakdownTrill: return "Breakdown Trill";
                case SoloStyle::slowEasternTwins: return "Slow Eastern Twins";
                case SoloStyle::heldLineRisingCells: return "Held Line & Rising Cells";
                case SoloStyle::statedRaisedDropped: return "Stated, Raised, Dropped";
                case SoloStyle::tradedTurns: return "Traded Turns";
                case SoloStyle::callAndChant: return "Call & Unison Chant";
                case SoloStyle::fixedHead: return "Fixed Head, New Answers";
                case SoloStyle::shuffleTrade: return "Shuffle Trade";
                case SoloStyle::sextupletLoopsDives: return "Sextuplet Loops & Dives";
                case SoloStyle::pickedHymn: return "Picked Hymn";
                case SoloStyle::oneTrickABlock: return "One Trick A Block";
                case SoloStyle::turnsDownTheScale: return "Turns Down The Scale";
                case SoloStyle::octaveBallad: return "Octave Ballad";
                case SoloStyle::steppingBendCalls: return "Stepping Bend Calls";
                case SoloStyle::contourCells: return "Contour Cells";
                case SoloStyle::loopedCellsAcross: return "Looped Cells Across The Beat";
                case SoloStyle::fallingPedalSextuplets: return "Falling Pedal Sextuplets";
                case SoloStyle::easternLegatoRuns: return "Eastern Legato Runs";
                case SoloStyle::cryingHalfSteps: return "Crying Half Steps";
                case SoloStyle::floatingLine: return "Floating Line";
                case SoloStyle::addNineMelody: return "Add-Nine Melody";
                case SoloStyle::gearShiftStream: return "Gear-Shift Stream";
                case SoloStyle::barOstinato: return "Bar Ostinato";
                case SoloStyle::triadCellSweeps: return "Triad Cell Sweeps";
                case SoloStyle::heldOverFallingBass: return "Held Over A Falling Bass";
                case SoloStyle::heldBendTalker: return "Held-Bend Talker";
                case SoloStyle::sprintBendRunDown: return "Sprint, Bend, Run Down";
                case SoloStyle::slideInOutro: return "Slide-In Outro Melody";
                case SoloStyle::sourBendsStabs: return "Sour Bends & Stabs";
                case SoloStyle::valleyLaunch: return "Valley Launch";
                case SoloStyle::chromaticVampFlow: return "Chromatic Vamp Flow";
                case SoloStyle::riffRegisterBreak: return "Riff-Register Break";
                case SoloStyle::threesAcrossBlocks: return "Threes Across The Blocks";
                case SoloStyle::riffTalkCallStab: return "Riff-Talk Call & Stab";
                case SoloStyle::riffDoubleStopUnison: return "Riff Double-Stop, Unison Peak";
                case SoloStyle::tremoloThenTalk: return "Tremolo, Then The Talk";
                case SoloStyle::riffStutterBreak: return "Riff Stutter Break";
                case SoloStyle::twinThirdsSingalong: return "Twin Thirds Singalong";
                case SoloStyle::swayingThirdsTheme: return "Swaying Thirds Theme";
                case SoloStyle::stillCellMovingChords: return "Still Cell, Moving Chords";
                case SoloStyle::holdPedalTwinStorm: return "Hold, Pedal, Twin, Storm";
                case SoloStyle::panelsOverTheChug: return "Panels Over The Chug";
                case SoloStyle::sequenceThenTwinArpeggios: return "Sequence Solo, Then Twin Arpeggios";
                case SoloStyle::trillThenHold: return "Trill, Then Hold";
                case SoloStyle::wahWaves: return "Wah Waves";
                case SoloStyle::majorRubOverMinorRiff: return "Major Rub Over A Minor Riff";
                case SoloStyle::octaveLeapsAndCries: return "Octave Leaps & Cries";
                case SoloStyle::lateCallsBentHome: return "Late Calls, Bent Home";
                case SoloStyle::cellsUpShakeTheTop: return "Cells Up, Shake The Top";
                case SoloStyle::stopTimeDoubleStops: return "Stop-Time Double Stops";
                case SoloStyle::pickupIntoChordStabs: return "Pickup Into Chord Stabs, Runs To Land";
                case SoloStyle::bluesCurlsUnderTheTonic: return "Blues Curls Under The Tonic";
                case SoloStyle::pickupQuarterBreak: return "Pickup-Quarter Break, Long Ring";
                case SoloStyle::unpluggedPentatonicStream: return "Unplugged Pentatonic Stream";
                case SoloStyle::tripletHammerFallingTune: return "Triplet Hammer, Then Falling Tune";
                case SoloStyle::tuneAnOctaveDown: return "The Tune An Octave Down";
                case SoloStyle::riffOnAWarpedBar: return "The Riff On A Warped Bar";
                case SoloStyle::sungTwiceTurned: return "Sung Twice, Turned";
                case SoloStyle::seesawAndRing: return "Seesaw And Ring";
                case SoloStyle::fourBendsAndOut: return "Four Bends And Out";
                case SoloStyle::slideBluesCalls: return "Slide Blues Calls";
                case SoloStyle::twinMelodyInOctaves: return "Twin Melody In Octaves";
                case SoloStyle::cleanScoopedBallad: return "Clean Scooped Ballad";
                case SoloStyle::eighthHookOnTheChanges: return "Eighth-Note Hook On The Changes";
                case SoloStyle::tremoloThenFlurry: return "Tremolo, Then A Flurry";
                case SoloStyle::heldBendsAnsweredByBursts: return "Held Bends Answered By Bursts";
                case SoloStyle::fifthSeesawInThrees: return "Fifth Seesaw In Threes, A Repeated-Note Tag";
                case SoloStyle::chromaticSighsDown: return "Chromatic Sighs Down The Chords";
                case SoloStyle::tuneInQuartersFourTimes: return "The Tune In Quarters, Over And Over";
                case SoloStyle::unisonTwinRunsDown: return "Unison Twin, Runs Down, Fourths To Close";
                case SoloStyle::stutterTrillClimb: return "Stutter Bar, Half-Step Trill, Climb Home";
                case SoloStyle::repeatedNotesDownTheScale: return "Repeated Notes Down The Scale, Rocking Answer";
                case SoloStyle::dottedRepeatsWholeTone: return "Dotted Repeats, A Whole-Tone Climb";
                case SoloStyle::triadCellsQuarterWalk: return "Triad Cells, A Quarter Walk Down";
                case SoloStyle::cellsTurnsSweepsBarByBar: return "Falling Cells, Turns And Sweeps, Bar By Bar";
                case SoloStyle::twinPickupsChromaticTurns: return "Twin Pickups, Chromatic Turns";
                case SoloStyle::cleanDoubleStopsThenTwinThirds: return "Clean Double Stops, Then Twin Thirds";
                case SoloStyle::runsThenASweepOnEveryChord: return "Runs, Then A Sweep On Every Chord";
                case SoloStyle::chromaticClimbsTwinTremolo: return "Chromatic Climbs, Twin Tremolo";
                case SoloStyle::heldFlutterDiminishedCells: return "Held, Flutter, Diminished Cells, Climb";
                case SoloStyle::sparseCriesLickTrill: return "Sparse Cries, A Lick Three Times, A Trill";
                case SoloStyle::stutteredSixteenthsInThrees: return "Stuttered High Sixteenths In Threes";
                case SoloStyle::longNotePickupsToPeaks: return "Long First Note, Pickups To The Peaks";
                case SoloStyle::heldPeaksTripletFalls: return "Held Peaks, Triplet Falls, A Climb Out";
                case SoloStyle::bentDyadsCyclingCell: return "Bent Dyads, Runs, A Cycling Cell, A Climb";
                case SoloStyle::stopStartRiffingThrees: return "Stop-Start Riffing, Threes Down The Neck";
                case SoloStyle::pickupNotesHighPushes: return "Pickup Notes, High Pushes, A Triplet Fall";
                case SoloStyle::rollingCellsFlickedHolds: return "Rolling Cells, Flicked Holds, Beat Turns";
                case SoloStyle::automatic: break;
            }
            return "By Style";
        };
        LineIdea solo { LineIdea::Part::lead, "Solo: " + titled (style), {}, {} };
        if (spans.empty() || beatsPerBar <= 0.0 || style == SoloStyle::automatic)
            return solo;
        auto p = profileOf (style);
        juce::Random r ((juce::int64) variation * 7919 + (int) style * 131 + 17);
        const auto variationSeed = juce::jmax (0, variation);
        const auto origin = spans.front().start;
        const auto total = spans.back().end - origin;
        const auto low = juce::jmax (tuning.strings.size() > 1 ? tuning.strings[1] + 5 : tuning.lowest(), 45);
        const auto high = tuning.strings.back() + 22;
        const auto chordAt = [&] (double beat) -> const ChordSpan& { return spanAt (spans, beat + origin); };
        const auto chordTones = [&] (double beat) { return chordPcs (chordAt (beat).chord); };
        const auto scaleAt = [&] (double beat) { return scaleOver (chordAt (beat), p); };
        // (0.128.0) The notes a bend sings into over the chord there: its root and fifth, the minor key's fourth; over
        // a major chord its third and sixth too (the owner's Def Leppard solos: the 2nd up to the 3rd, the 5th to the 6th).
        const auto aimsAt = [&] (double beat)
        {
            const auto& span = chordAt (beat);
            if (p.keyAims)
            {
                // (0.135.0) The key's root and fifth whatever the chord (and the major key's third).
                const auto tonic = span.key.minor || p.minorOnTonic ? span.key.pitchClass() : span.key.pitchClass();
                std::vector<int> out { pcOf (tonic), pcOf (tonic + 7) };
                if (! span.key.minor && ! p.minorOnTonic)
                    out.push_back (pcOf (tonic + 4));
                return out;
            }
            const auto& c = span.chord;
            std::vector<int> out { pcOf (c.root), pcOf (c.root + (c.type == Chord::Type::diminished ? 6 : c.type == Chord::Type::augmented ? 8 : 7)) };
            if (c.type == Chord::Type::major)
            {
                out.push_back (pcOf (c.root + 4));
                out.push_back (pcOf (c.root + 9));
            }
            else
                out.push_back (pcOf ((span.key.minor ? span.key.pitchClass() : span.key.pitchClass() + 9) + 5));
            return out;
        };
        const auto aimAt = [&] (double beat, double around) { return nearestOf (aimsAt (beat), around, low + 2, high); };
        const auto phraseLength = p.phraseBars * beatsPerBar;
        const auto phrases = juce::jmax (1, (int) std::ceil (total / phraseLength - 1.0e-6));
        const auto shortestStep = shortest > 0.0 ? shortest : 0.0;
        const auto gridFor = [shortestStep] (double wanted) { return juce::jmax (wanted, shortestStep); };
        // (0.128.0) A fast passage's grid: as written when it runs at 7 to 13 notes a second at the song's tempo, else
        // the same kind (straight or triplet) nearest 10 a second (the owner's Metallica and Def Leppard solos: 8 to
        // 12 whatever the tempo); never faster than `shortest`. No tempo given: as written.
        const auto runGrid = [&gridFor, bpm] (double wanted)
        {
            if (bpm <= 0.0)
                return gridFor (wanted);
            const auto rate = [bpm] (double g) { return bpm / 60.0 / g; };
            if (rate (wanted) >= 7.0 && rate (wanted) <= 13.0)
                return gridFor (wanted);
            const auto triplet = std::abs (wanted * 3.0 - std::round (wanted * 3.0)) < 1.0e-6
                              && std::abs (wanted * 4.0 - std::round (wanted * 4.0)) > 1.0e-6;
            const std::vector<double> kinds = triplet ? std::vector<double> { 1.0 / 6.0, 1.0 / 3.0, 2.0 / 3.0 }
                                                      : std::vector<double> { 0.125, 0.25, 0.5 };
            auto best = wanted;
            for (const auto g : kinds)
                if (std::abs (rate (g) - 10.0) < std::abs (rate (best) - 10.0))
                    best = g;
            return gridFor (best);
        };
        auto& notes = solo.notes;

        std::vector<double> tensionTargets;
        const auto velocityAt = [&] (float t, bool accent)
        {
            const auto base = (float) vel.sustainSoft + ((float) vel.sustainHard - (float) vel.sustainSoft) * t;
            return vel.open (juce::roundToInt (base) + (accent ? 6 : 0));
        };

        std::vector<std::pair<double, double>> burstSpans;   // (from, to): no bends or vibrato added there
        // The style's signature passage from `burstFrom` to `landing` (0.116.0: placed as waves, not every other phrase).
        // (0.134.0) Three-note cells (up, up, back) played twice a beat, each beat a scale step higher, round again
        // two octaves up; and three-note cells in triplets, each beat a half step lower.
        const auto writeCellClimb = [&] (double from, double to, double startPitch, float t)
        {
            const auto g = runGrid (1.0 / 6.0);
            const int cell[] = { 0, 1, 2 };
            auto base = startPitch;
            auto k = 0;
            for (auto x = from; x < to - 1.0e-9; x += g, ++k)
            {
                const auto here = poolOf (scaleAt (x), low, high);
                if (here.empty())
                    continue;
                const auto beatIndex = (int) std::floor (x - from + 1.0e-6);
                auto at = nearestIndex (here, base) + beatIndex;
                if (at + 2 >= (int) here.size())
                {
                    base = startPitch;   // (round again)
                    at = nearestIndex (here, base);
                }
                addNote (notes, x, g, here[(size_t) juce::jlimit (0, (int) here.size() - 1, at + cell[k % 3])], velocityAt (t, k % 3 == 0));
            }
        };
        const auto writeChromaticDown = [&] (double from, double to, double startPitch, float t)
        {
            const auto g = gridFor (1.0 / 3.0);
            const int cell[] = { 0, -1, -3 };
            auto k = 0;
            for (auto x = from; x < to - 1.0e-9; x += g, ++k)
            {
                const auto beatIndex = (int) std::floor (x - from + 1.0e-6);
                addNote (notes, x, g, juce::jlimit (low, high, (int) startPitch - beatIndex + cell[k % 3]), velocityAt (t, k % 3 == 0));
            }
        };
        const auto writeBurst = [&] (double burstFrom, double landing, double centre, float t, int burstIndex, bool peak)
        {
            burstSpans.push_back ({ burstFrom, landing });
            auto pool = poolOf (scaleAt (burstFrom), low, high);
            if (pool.empty())
                return;
            auto idx = nearestIndex (pool, centre + 5.0);
            juce::ignoreUnused (burstIndex, peak);
            const auto kind = ! p.burstList.empty() ? p.burstList[(size_t) burstIndex % p.burstList.size()] : p.burst;
            switch (p.climaxRepeatedBends && peak ? Burst::repeatedBend : kind)
            {
                case Burst::repeatedBend:
                {
                    // (0.128.0) The same bend struck again and again (three to six times), then the next group a scale
                    // step higher: written under its note, bent up into it each time.
                    const auto g = runGrid (0.25);
                    auto target = aimAt (burstFrom, centre + 3.0);
                    auto inGroup = 3 + r.nextInt (4);
                    auto k = 0;
                    for (auto x = burstFrom; x < landing - 1.0e-9; x += g, ++k)
                    {
                        if (k == inGroup)
                        {
                            const auto here = poolOf (scaleAt (x), low, high);
                            const auto at = nearestIndex (here, target);
                            target = here[(size_t) juce::jmin ((int) here.size() - 1, at + 1)];
                            k = 0;
                            inGroup = 3 + r.nextInt (4);
                        }
                        const auto semis = target - 2 >= low ? 2 : 1;
                        addNote (notes, x, g, target - semis, velocityAt (t, k == 0));
                        notes.back().effect = LineNote::Effect::bend;
                        notes.back().amount = (float) semis;
                    }
                    break;
                }
                case Burst::chordArpeggio:
                {
                    // (0.128.0) The chord's notes up and back down (root, third, fifth, octave), starting again on
                    // each new chord from the note nearest where the last left off.
                    const auto g = runGrid (1.0 / 3.0);
                    const int shape[] = { 0, 1, 2, 3, 2, 1 };
                    auto around = centre;
                    auto k = 0;
                    const ChordSpan* was = nullptr;
                    for (auto x = burstFrom; x < landing - 1.0e-9; x += g, ++k)
                    {
                        const auto& span = chordAt (x);
                        if (&span != was)
                        {
                            was = &span;
                            k = 0;
                        }
                        const auto arp = poolOf (chordTones (x), low, high);
                        if (arp.empty())
                            continue;
                        const auto base = juce::jmin (nearestIndex (arp, around), juce::jmax (0, (int) arp.size() - 4));
                        const auto pitch = arp[(size_t) juce::jlimit (0, (int) arp.size() - 1, base + shape[k % 6])];
                        addNote (notes, x, g, pitch, velocityAt (t, k % 6 == 0));
                        if (k % 6 == 0)
                            around = pitch;
                    }
                    break;
                }
                case Burst::lowPedal:
                {
                    // (0.129.0) The low tonic (the open string's note) struck between the notes of a line climbing
                    // over it, five steps and back down.
                    const auto g = runGrid (0.25);
                    const auto& first = chordAt (burstFrom);
                    const auto tonic = first.key.minor ? first.key.pitchClass() : first.key.pitchClass() + 9;
                    const auto pedal = nearestOf ({ pcOf (tonic) }, (double) low, low, high);
                    auto k = 0;
                    for (auto x = burstFrom; x < landing - 1.0e-9; x += g, ++k)
                    {
                        if (k % 2 == 0)
                            addNote (notes, x, g, pedal, velocityAt (t, true));
                        else
                        {
                            const auto here = poolOf (scaleAt (x), low, high);
                            const auto base = nearestIndex (here, pedal + 2.0);
                            const auto step = (k / 2) % 10;
                            const auto at = juce::jlimit (0, (int) here.size() - 1, base + 1 + (step < 5 ? step : 9 - step));
                            addNote (notes, x, g, here[(size_t) at], velocityAt (t, false));
                        }
                    }
                    break;
                }
                case Burst::tremoloRun:
                {
                    // (0.129.0) Tremolo picking moving along the scale, half a beat a note (up two, down one):
                    // written as fast repeats where the instrument plays them, else each note held with the
                    // instrument's tremolo articulation.
                    const auto fast = shortestStep <= 0.13;
                    // (picks nearest 13 a second: 32nds, 16th triplets or 16ths by the tempo)
                    auto pickGrid = 0.125;
                    if (bpm > 0.0)
                        for (const auto g : { 1.0 / 6.0, 0.25 })
                            if (std::abs (bpm / 60.0 / g - 13.0) < std::abs (bpm / 60.0 / pickGrid - 13.0))
                                pickGrid = g;
                    const auto pick = fast ? gridFor (pickGrid) : 0.5;
                    auto pool = poolOf (scaleAt (burstFrom), low, high);
                    auto at = nearestIndex (pool, centre + 2.0);
                    auto k = 0;
                    for (auto x = burstFrom; x < landing - 1.0e-9; x += 0.5, ++k)
                    {
                        const auto here = poolOf (scaleAt (x), low, high);
                        at = juce::jlimit (0, (int) here.size() - 1, at + (k % 3 == 2 ? -1 : 1));
                        if (at >= (int) here.size() - 1 || at <= 0)
                            at = nearestIndex (here, centre);
                        const auto pitch = here[(size_t) at];
                        const auto until = juce::jmin (landing, x + 0.5);
                        if (fast)
                            for (auto y = x; y < until - 1.0e-9; y += pick)
                                addNote (notes, y, pick, pitch, velocityAt (t, std::abs (y - x) < 1.0e-9));
                        else
                        {
                            addNote (notes, x, until - x, pitch, velocityAt (t, true));
                            notes.back().technique = LineNote::Technique::tremolo;
                        }
                    }
                    break;
                }
                case Burst::chordCell:
                {
                    // (0.133.0) A one-bar cell of sixteenths on the chord (root, third, fourth, fifth, octave), the
                    // third on its first note: started again on each new chord, so it moves with the changes and
                    // lands on each chord's third.
                    const auto g = runGrid (0.25);
                    const int shape[] = { 1, 2, 3, 2, 1, 0, 1, 3, 4, 3, 2, 1, 0, 1, 2, 1 };
                    const ChordSpan* was = nullptr;
                    auto k = 0;
                    auto rootNote = 0;
                    for (auto x = burstFrom; x < landing - 1.0e-9; x += g, ++k)
                    {
                        const auto& span = chordAt (x);
                        if (&span != was)
                        {
                            was = &span;
                            k = 0;
                            rootNote = nearestOf ({ span.chord.root }, centre - 2.0, low, juce::jmax (low, high - 12));
                        }
                        const auto& c = span.chord;
                        const auto third = c.type == Chord::Type::minor || c.type == Chord::Type::diminished ? 3 : 4;
                        const auto fifth = c.type == Chord::Type::diminished ? 6 : c.type == Chord::Type::augmented ? 8 : 7;
                        const int degrees[] = { 0, third, 5, fifth, 12 };
                        addNote (notes, x, g, juce::jlimit (low, high, rootNote + degrees[shape[k % 16]]), velocityAt (t, k % 4 == 0));
                    }
                    break;
                }
                case Burst::accelerate:
                {
                    // (0.133.0) One note that sings over the chord held and shaken with the whammy (four beats at
                    // most, half the passage), then struck again and again, faster beat by beat: eighths, eighth
                    // triplets, sixteenths.
                    const auto target = aimAt (burstFrom, centre + 4.0);
                    const auto hold = juce::jmin (4.0, (landing - burstFrom) * 0.5);
                    addNote (notes, burstFrom, hold - 0.02, target, velocityAt (t, true));
                    notes.back().effect = LineNote::Effect::wobble;
                    notes.back().amount = 1.0f;
                    const auto from = burstFrom + hold;
                    const auto beats = juce::jmax (1.0, std::ceil (landing - from - 1.0e-6));
                    auto k = 0;
                    for (auto b = 0; from + b < landing - 1.0e-9; ++b)
                    {
                        const auto along = (double) b / beats;
                        const auto g = gridFor (along < 0.4 ? 0.5 : along < 0.65 ? 1.0 / 3.0 : 0.25);
                        const auto until = juce::jmin (landing, from + b + 1.0);
                        for (auto x = from + b; x + g <= until + 1.0e-9; x += g, ++k)   // (whole notes of the grid only)
                            addNote (notes, x, g, target, velocityAt (t, k % 2 == 0));
                    }
                    break;
                }
                case Burst::stairs:
                {
                    // (0.133.0) A staircase: each scale note struck three to six times in eighth triplets, then a
                    // step up (back down a few when it reaches the top).
                    const auto g = runGrid (1.0 / 3.0);
                    auto pitch = pool[(size_t) nearestIndex (pool, centre - 3.0)];
                    auto left = 3 + r.nextInt (4);
                    auto k = 0;
                    for (auto x = burstFrom; x < landing - 1.0e-9; x += g, ++k)
                    {
                        const auto here = poolOf (scaleAt (x), low, high);
                        if (here.empty())
                            continue;
                        auto at = nearestIndex (here, pitch);
                        if (left == 0)
                        {
                            at = at + 1 < (int) here.size() ? at + 1 : juce::jmax (0, at - 4);
                            left = 3 + r.nextInt (4);
                            k = 0;
                        }
                        pitch = here[(size_t) at];
                        addNote (notes, x, g, pitch, velocityAt (t, k == 0));
                        --left;
                    }
                    break;
                }
                case Burst::boxCells:
                {
                    // (0.133.0) Fast legato in the key's box (the chords not followed): a six-note cell (up, up, then
                    // down three) played three times in place, then three-note cells each starting two scale notes
                    // lower, round again at the bottom.
                    const auto g = runGrid (1.0 / 6.0);
                    const int six[] = { 0, 1, 2, 1, 0, -1 };
                    const int three[] = { 0, 2, 1 };
                    const auto base = juce::jlimit (1, juce::jmax (1, (int) pool.size() - 3), nearestIndex (pool, centre + 4.0));
                    const auto drops = juce::jmax (1, base / 2);
                    auto k = 0;
                    for (auto x = burstFrom; x < landing - 1.0e-9; x += g, ++k)
                    {
                        auto at = 0;
                        if (k < 18)
                            at = base + six[k % 6];
                        else
                        {
                            const auto j = k - 18;
                            at = base - 2 * ((j / 3) % drops) + three[j % 3];
                        }
                        addNote (notes, x, g, pool[(size_t) juce::jlimit (0, (int) pool.size() - 1, at)], velocityAt (t, k % 6 == 0));
                    }
                    break;
                }
                case Burst::cycledCells:
                {
                    // (0.133.0) A three-note cell (down from its top) cycled in sextuplets two to four times, then
                    // moved a scale note down, following the chords' scale.
                    const auto g = runGrid (1.0 / 6.0);
                    auto topPitch = pool[(size_t) nearestIndex (pool, centre + 4.0)];
                    auto cycles = 2 + r.nextInt (3);
                    auto k = 0;
                    for (auto x = burstFrom; x < landing - 1.0e-9; x += g, ++k)
                    {
                        const auto here = poolOf (scaleAt (x), low, high);
                        if (here.empty())
                            continue;
                        const auto top = juce::jmax (2, nearestIndex (here, topPitch));
                        addNote (notes, x, g, here[(size_t) juce::jlimit (0, (int) here.size() - 1, top - k % 3)], velocityAt (t, k % 3 == 0));
                        if (k % 3 == 2 && --cycles == 0)
                        {
                            cycles = 2 + r.nextInt (3);
                            topPitch = here[(size_t) juce::jmax (2, top - 1)];
                            if (topPitch < low + 5)
                                topPitch = here[(size_t) nearestIndex (here, centre + 4.0)];
                        }
                    }
                    break;
                }
                case Burst::fourthCycle:
                {
                    // (0.133.0) Three sixteenths cycled (so three against four): a note bent a whole step up into one
                    // that sings over the chord, then two fourths struck as double stops (the chord's root on top),
                    // following the chord.
                    const auto g = runGrid (0.25);
                    auto k = 0;
                    for (auto x = burstFrom; x < landing - 1.0e-9; x += g, ++k)
                    {
                        if (k % 3 == 0)
                        {
                            const auto target = aimAt (x, centre + 5.0);
                            addNote (notes, x, g, target - 2 >= low ? target - 2 : target, velocityAt (t, true));
                            if (target - 2 >= low)
                            {
                                notes.back().effect = LineNote::Effect::bend;
                                notes.back().amount = 2.0f;
                            }
                        }
                        else
                        {
                            const auto top = nearestOf ({ chordAt (x).chord.root }, centre + 3.0, juce::jmin (high, low + 5), high);
                            addNote (notes, x, g, top, velocityAt (t, false));
                            addNote (notes, x, g, top - 5, velocityAt (t, false));
                        }
                    }
                    break;
                }
                case Burst::dottedBends:
                {
                    // (0.133.0) A chain of whole-step bends struck every dotted quarter (three against four), each
                    // into a note that sings over the chord and held with vibrato, then a chromatic fall in eighth
                    // triplets (an octave at most) into the landing.
                    const auto fallFrom = burstFrom + 1.5 * juce::jmax (1.0, std::floor ((landing - burstFrom - 2.0) / 1.5 + 1.0e-9));
                    auto top = centre + 4.0;
                    for (auto x = burstFrom; x < juce::jmin (fallFrom, landing) - 1.0e-9; x += 1.5)
                    {
                        const auto target = aimAt (x, centre + 4.0);
                        top = juce::jmax (top, (double) target);
                        const auto held = juce::jmin (1.48, landing - x - 0.02);
                        addNote (notes, x, held, target - 2 >= low ? target - 2 : target, velocityAt (t, true));
                        if (target - 2 >= low)
                        {
                            notes.back().effect = LineNote::Effect::bend;
                            notes.back().amount = 2.0f;
                        }
                    }
                    const auto g = gridFor (1.0 / 3.0);
                    auto pitch = juce::jmin (high, (int) top + 1);
                    for (auto x = fallFrom; x + g <= landing + 1.0e-9 && pitch >= juce::jmax (low, (int) top - 12); x += g)
                        addNote (notes, x, g, pitch--, velocityAt (t, std::abs (x - std::round (x)) < 1.0e-6));
                    break;
                }
                case Burst::thirdDyads:
                {
                    // (0.133.0) Major thirds as double stops in eighths and sixteenths, the chord's third on top on each
                    // beat (moving with the chords), the notes between a scale step either side.
                    auto k = 0;
                    for (auto x = burstFrom; x < landing - 1.0e-9; ++k)
                    {
                        const auto onBeat = std::abs (x - std::round (x)) < 1.0e-6;
                        const auto g = gridFor (k % 4 < 2 ? 0.5 : 0.25);
                        const auto& c = chordAt (x).chord;
                        const auto third = pcOf (c.root + (c.type == Chord::Type::minor || c.type == Chord::Type::diminished ? 3 : 4));
                        auto upper = nearestOf ({ third }, centre + 4.0, juce::jmin (high, low + 5), high);
                        if (! onBeat)
                        {
                            const auto here = poolOf (scaleAt (x), low, high);
                            upper = here[(size_t) juce::jlimit (0, (int) here.size() - 1, nearestIndex (here, upper) + (k % 2 == 0 ? 1 : -1))];
                        }
                        const auto len = juce::jmin (g, landing - x);
                        addNote (notes, x, len, upper, velocityAt (t, onBeat));
                        addNote (notes, x, len, juce::jmax (low, upper - 4), velocityAt (t, false));
                        x += g;
                    }
                    break;
                }
                case Burst::bentRiff:
                {
                    // (0.133.0) A riff in eighths: a note bent a whole step up into one that sings over the chord,
                    // then a fourth struck as a double stop (the chord's root on top), in turn; one fast roll inside
                    // a box (sextuplets) in its last beat.
                    const auto g = gridFor (0.5);
                    const auto rollFrom = juce::jmax (burstFrom + 1.0, landing - 1.0);
                    auto k = 0;
                    for (auto x = burstFrom; x < rollFrom - 1.0e-9; x += g, ++k)
                    {
                        if (k % 2 == 0)
                        {
                            const auto target = aimAt (x, centre + 4.0);
                            addNote (notes, x, g - 0.02, target - 2 >= low ? target - 2 : target, velocityAt (t, true));
                            if (target - 2 >= low)
                            {
                                notes.back().effect = LineNote::Effect::bend;
                                notes.back().amount = 2.0f;
                            }
                        }
                        else
                        {
                            const auto top = nearestOf ({ chordAt (x).chord.root }, centre + 2.0, juce::jmin (high, low + 5), high);
                            addNote (notes, x, g - 0.02, top, velocityAt (t, false));
                            addNote (notes, x, g - 0.02, top - 5, velocityAt (t, false));
                        }
                    }
                    const auto rg = runGrid (1.0 / 6.0);
                    const auto base = juce::jlimit (2, juce::jmax (2, (int) pool.size() - 2), nearestIndex (pool, centre + 3.0));
                    const int roll[] = { 0, 1, 0, -1, -2, -1 };
                    k = 0;
                    for (auto x = rollFrom; x < landing - 1.0e-9; x += rg, ++k)
                        addNote (notes, x, rg, pool[(size_t) juce::jlimit (0, (int) pool.size() - 1, base + roll[k % 6])], velocityAt (t, k % 6 == 0));
                    break;
                }
                case Burst::tremoloPedal:
                {
                    // (0.133.0) One note held through the changes, tremolo-picked (16ths where the instrument plays
                    // them, else its tremolo articulation): the key's fifth, which most chords share or colour.
                    const auto& first = chordAt (burstFrom);
                    const auto pc = pcOf ((first.key.minor ? first.key.pitchClass() : first.key.pitchClass()) + 7);
                    const auto pitch = nearestOf ({ pc }, centre + 5.0, low, high);
                    if (shortestStep <= 0.13)
                    {
                        const auto g = gridFor (bpm > 0.0 ? juce::jlimit (0.125, 0.25, bpm / 60.0 / 16.0) : 0.25);
                        auto k = 0;
                        for (auto x = burstFrom; x < landing - 1.0e-9; x += g, ++k)
                            addNote (notes, x, juce::jmin (g, landing - x), pitch, velocityAt (t, k % 4 == 0));
                    }
                    else
                    {
                        addNote (notes, burstFrom, landing - burstFrom - 0.02, pitch, velocityAt (t, true));
                        notes.back().technique = LineNote::Technique::tremolo;
                    }
                    break;
                }
                case Burst::dyadBurst:
                {
                    // (0.133.0) Two-beat calls: the chord's root and fifth struck together again and again (an eighth,
                    // two sixteenths, then sixteenth triplets) answered by one note bent a whole step; past halfway,
                    // a flurry of three-note cells in sixteenth triplets under a fixed top note (the root), the two
                    // under it walking down a half step each beat.
                    const auto half = burstFrom + std::floor ((landing - burstFrom) * 0.5 / 2.0) * 2.0;
                    for (auto x = burstFrom; x < half - 1.0e-9; x += 2.0)
                    {
                        const auto root = nearestOf ({ chordAt (x).chord.root }, centre + 5.0, juce::jmin (high, low + 7), high);
                        std::vector<std::pair<double, double>> hits { { 0.0, 0.5 }, { 0.5, 0.25 }, { 0.75, 0.25 } };
                        const auto tg = gridFor (1.0 / 6.0);
                        for (auto y = 1.0; y < 1.5 - 1.0e-9; y += tg)
                            hits.push_back ({ y, tg });
                        for (const auto& [o, len] : hits)
                            if (x + o < juce::jmin (half, landing) - 1.0e-9 && o < 1.5 - 1.0e-9)
                            {
                                addNote (notes, x + o, len, root, velocityAt (t, o == 0.0));
                                addNote (notes, x + o, len, root - 5, velocityAt (t, false));
                            }
                        const auto target = aimAt (x + 1.5, centre + 4.0);
                        if (x + 1.5 < landing - 1.0e-9)
                        {
                            addNote (notes, x + 1.5, juce::jmin (0.48, landing - x - 1.5), target - 2 >= low ? target - 2 : target, velocityAt (t, true));
                            if (target - 2 >= low)
                            {
                                notes.back().effect = LineNote::Effect::bend;
                                notes.back().amount = 2.0f;
                            }
                        }
                    }
                    const auto g = runGrid (1.0 / 6.0);
                    auto k = 0;
                    for (auto x = half; x < landing - 1.0e-9; x += g, ++k)
                    {
                        const auto top = nearestOf ({ chordAt (x).chord.root }, centre + 6.0, juce::jmin (high, low + 7), high);
                        const auto walk = (int) std::floor (x - half);
                        const int cell[] = { 0, -3, -5 };
                        addNote (notes, x, g, k % 3 == 0 ? top : juce::jmax (low, top + cell[k % 3] - walk % 6), velocityAt (t, k % 3 == 0));
                    }
                    break;
                }
                case Burst::tritoneCells:
                {
                    // (0.134.0) Three-note cells (a note, a half step over, a fourth over that) twice a beat, each beat a
                    // fourth higher, round again an octave and a half up.
                    const auto g = runGrid (1.0 / 6.0);
                    const auto start = nearestOf ({ chordAt (burstFrom).chord.root }, centre - 5.0 + 5.0 * r.nextInt (2), low, high - 12);
                    const int cell[] = { 0, 1, 5 };
                    auto k = 0;
                    for (auto x = burstFrom; x < landing - 1.0e-9; x += g, ++k)
                    {
                        const auto beatIndex = (int) std::floor (x - burstFrom + 1.0e-6);
                        auto base = start + 5 * (beatIndex % 4);
                        if (base + 5 > high)
                            base -= 12;
                        addNote (notes, x, g, juce::jlimit (low, high, base + cell[k % 3]), velocityAt (t, k % 3 == 0));
                    }
                    break;
                }
                case Burst::dimTriplets:
                {
                    // (0.134.0) Diminished cells (a note and the minor thirds over it) in triplets, each beat a minor
                    // third higher, round again at the top.
                    const auto g = gridFor (1.0 / 3.0);
                    const auto start = nearestOf ({ chordAt (burstFrom).chord.root }, centre - 4.0, low, high - 9);
                    auto k = 0;
                    for (auto x = burstFrom; x < landing - 1.0e-9; x += g, ++k)
                    {
                        const auto beatIndex = (int) std::floor (x - burstFrom + 1.0e-6);
                        auto base = start + 3 * (beatIndex % 6);
                        if (base + 6 > high)
                            base -= 12;
                        addNote (notes, x, g, juce::jlimit (low, high, base + 3 * (k % 3)), velocityAt (t, k % 3 == 0));
                    }
                    break;
                }
                case Burst::thirdTrill:
                {
                    // (0.134.0) The minor and major third over the chord's root trilled, then a top note (the fifth, the
                    // flat sixth the next bar), in thirty-seconds; each note doubled a minor third under as a harmony
                    // (on a lane with two tracks, the second plays it).
                    const auto g = runGrid (0.125);
                    auto k = 0;
                    for (auto x = burstFrom; x < landing - 1.0e-9; x += g, ++k)
                    {
                        const auto bar = (int) std::floor (x / beatsPerBar + 1.0e-6);
                        const auto rootNote = nearestOf ({ chordAt (burstFrom).chord.root }, centre - 3.0, low + 3, high - 8);
                        const int cell[] = { 3, 4, bar % 2 == 0 ? 7 : 8 };
                        addNote (notes, x, g, rootNote + cell[k % 3], velocityAt (t, k % 3 == 0));
                        LineNote h = notes.back();
                        h.pitch -= 3;
                        h.harmony = true;
                        notes.push_back (h);
                    }
                    break;
                }
                case Burst::risingBentCells:
                {
                    // (0.134.0) Two-beat cells: an eighth, an eighth bent a half step up into the next scale note, that
                    // note held a beat with vibrato; each cell a scale step higher.
                    auto step = 0;
                    const auto first = (double) pool[(size_t) nearestIndex (pool, centre - 2.0)];
                    for (auto x = burstFrom; x + 2.0 <= landing + 1.0e-9; x += 2.0, ++step)
                    {
                        const auto here = poolOf (scaleAt (x), low, high);
                        if (here.size() < 2)
                            continue;
                        const auto at = juce::jlimit (0, (int) here.size() - 2, nearestIndex (here, first) + step);
                        const auto a = here[(size_t) at], b = here[(size_t) at + 1];
                        addNote (notes, x, 0.48, a, velocityAt (t, true));
                        addNote (notes, x + 0.5, 0.48, b - 1, velocityAt (t, false));
                        notes.back().effect = LineNote::Effect::bend;
                        notes.back().amount = (float) juce::jmax (1, b - (b - 1));
                        addNote (notes, x + 1.0, 0.98, b, velocityAt (t, false));
                        notes.back().effect = LineNote::Effect::vibrato;
                        notes.back().amount = p.vibrato;
                    }
                    break;
                }
                case Burst::dimCells:
                {
                    // (0.134.0) Diminished cells (a note and the minor thirds over it) twice a beat, each beat a fourth
                    // higher (round again an octave and a half up); then the top note struck four times and dropped
                    // down the shape, looped.
                    const auto g = runGrid (1.0 / 6.0);
                    const auto half = burstFrom + std::floor ((landing - burstFrom) * 0.5 + 1.0e-6);
                    const auto start = (double) nearestOf ({ chordAt (burstFrom).chord.root }, centre - 5.0, low, high - 12);
                    auto k = 0;
                    auto top = (int) start;
                    for (auto x = burstFrom; x < half - 1.0e-9; x += g, ++k)
                    {
                        const auto beatIndex = (int) std::floor (x - burstFrom + 1.0e-6);
                        auto base = (int) start + 5 * (beatIndex % 4);
                        if (base + 6 > high)
                            base -= 12;
                        const auto pitch = juce::jlimit (low, high, base + 3 * (k % 3));
                        top = juce::jmax (top, pitch);
                        addNote (notes, x, g, pitch, velocityAt (t, k % 3 == 0));
                    }
                    const int drop[] = { 0, 0, 0, 0, -3, -6 };
                    k = 0;
                    for (auto x = half; x < landing - 1.0e-9; x += g, ++k)
                        addNote (notes, x, g, juce::jlimit (low, high, top + drop[k % 6]), velocityAt (t, k % 6 == 0));
                    break;
                }
                case Burst::cellClimb:
                    writeCellClimb (burstFrom, landing, centre - 5.0, t);
                    break;
                case Burst::cellLoop:
                {
                    // (0.134.0) A one-beat cell: three notes pulled off down the scale in sixteenth triplets, then a
                    // note bent a whole step on the beat after, alternating between two notes that sing over the
                    // chord; looped eight times (a bar at a time), then moved a scale note up.
                    const auto g = gridFor (1.0 / 6.0);
                    auto k = 0;
                    auto lift = 0;
                    for (auto x = burstFrom; x < landing - 1.0e-9; x += 1.0, ++k)
                    {
                        if (k > 0 && k % 8 == 0)
                            ++lift;
                        const auto here = poolOf (scaleAt (x), low, high);
                        if (here.empty())
                            continue;
                        const auto top = juce::jlimit (2, (int) here.size() - 1, nearestIndex (here, centre + 2.0) + lift);
                        for (auto j = 0; j < 3 && x + j * g < landing - 1.0e-9; ++j)
                            addNote (notes, x + j * g, g, here[(size_t) (top - j)], velocityAt (t, j == 0));
                        const auto bendAt = x + 3.0 * g;
                        if (bendAt + 0.25 <= landing + 1.0e-9)
                        {
                            const auto aims = aimsAt (x);
                            const auto target = nearestOf ({ aims[(size_t) (k % 2) % aims.size()] }, (double) here[(size_t) top], low + 2, high);
                            addNote (notes, bendAt, juce::jmin (1.0 - 3.0 * g, landing - bendAt) - 0.02, target - 2, velocityAt (t, true));
                            notes.back().effect = LineNote::Effect::bend;
                            notes.back().amount = 2.0f;
                        }
                    }
                    break;
                }
                case Burst::pedalClimb:
                {
                    // (0.134.0) A pedal note (the chord's root) under a line that climbs a scale step every other
                    // note, in sixteenths, on up (round again two octaves over the pedal).
                    const auto g = runGrid (0.25);
                    const auto pedal = nearestOf ({ chordAt (burstFrom).chord.root }, centre - 5.0, low, high - 12);
                    auto step = 1;
                    auto k = 0;
                    for (auto x = burstFrom; x < landing - 1.0e-9; x += g, ++k)
                    {
                        if (k % 2 == 0)
                            addNote (notes, x, g, pedal, velocityAt (t, true));
                        else
                        {
                            const auto here = poolOf (scaleAt (x), low, high);
                            const auto base = nearestIndex (here, pedal);
                            if (base + step >= (int) here.size() || here[(size_t) (base + step)] > pedal + 24)
                                step = 1;
                            addNote (notes, x, g, here[(size_t) juce::jmin ((int) here.size() - 1, base + step)], velocityAt (t, false));
                            ++step;
                        }
                    }
                    break;
                }
                case Burst::fire:
                {
                    // (0.134.0) The fiery half: cells cycled down from a top note, then the cell climb, then cells
                    // falling a half step each beat into the landing.
                    const auto length = landing - burstFrom;
                    const auto a = burstFrom + std::floor (length / 3.0 + 1.0e-6);
                    const auto b = burstFrom + std::floor (length * 2.0 / 3.0 + 1.0e-6);
                    const auto g = runGrid (1.0 / 6.0);
                    auto topPitch = pool[(size_t) nearestIndex (pool, centre + 4.0)];
                    auto k = 0;
                    for (auto x = burstFrom; x < a - 1.0e-9; x += g, ++k)
                    {
                        const auto here = poolOf (scaleAt (x), low, high);
                        const auto top = juce::jmax (2, nearestIndex (here, topPitch));
                        addNote (notes, x, g, here[(size_t) (top - k % 3)], velocityAt (t, k % 3 == 0));
                    }
                    writeCellClimb (a, b, (double) low + 5.0, t);
                    writeChromaticDown (b, landing, juce::jmin ((double) high, centre + 9.0), t);
                    break;
                }
                case Burst::bentCells:
                {
                    // (0.134.0) For slow songs, in thirty-seconds: a four-note cell (a pre-bend let down, the note
                    // under it pulled off, the one under that) looped, then one note struck again and again, bent a
                    // whole step and a minor third in turn.
                    const auto g = runGrid (0.125);
                    const auto half = burstFrom + std::floor ((landing - burstFrom) * 0.5 + 1.0e-6);
                    auto k = 0;
                    for (auto x = burstFrom; x < half - 1.0e-9; x += g, ++k)
                    {
                        const auto here = poolOf (scaleAt (x), low, high);
                        const auto top = juce::jlimit (2, (int) here.size() - 1, nearestIndex (here, centre + 4.0));
                        const int cell[] = { 0, 0, -1, -2 };
                        addNote (notes, x, g, here[(size_t) (top + cell[k % 4])], velocityAt (t, k % 4 == 0));
                        if (k % 4 == 0 && here[(size_t) top] + 2 <= high)
                        {
                            notes.back().effect = LineNote::Effect::release;
                            notes.back().amount = 2.0f;
                        }
                    }
                    const auto target = aimAt (half, centre + 4.0);
                    k = 0;
                    for (auto x = half; x < landing - 1.0e-9; x += juce::jmax (g, 0.25), ++k)
                    {
                        const auto semis = k % 2 == 0 ? 2 : 3;
                        addNote (notes, x, juce::jmax (g, 0.25) - 0.02, juce::jmax (low, target - semis), velocityAt (t, k % 2 == 0));
                        notes.back().effect = LineNote::Effect::bend;
                        notes.back().amount = (float) semis;
                    }
                    break;
                }
                case Burst::sameBend:
                {
                    // (0.134.0) One bend struck again and again at the top: a minor third up into the chord's fifth's
                    // octave, held a beat and a half each time.
                    const auto& c = chordAt (burstFrom).chord;
                    const auto target = nearestOf ({ pcOf (c.root + 7), pcOf (c.root + 10) }, (double) high - 4.0, low + 3, high);
                    for (auto x = burstFrom; x < landing - 0.5 - 1.0e-9; x += 1.5)
                    {
                        addNote (notes, x, juce::jmin (1.48, landing - x - 0.02), target - 3, velocityAt (t, true));
                        notes.back().effect = LineNote::Effect::bend;
                        notes.back().amount = 3.0f;
                    }
                    break;
                }
                case Burst::pedalHook:
                {
                    // (0.128.0) A pedal note above, struck between the notes of a line walking down the scale under
                    // it (back to the top every five steps), the pedal following the chord's root.
                    const auto g = runGrid (0.25);
                    auto k = 0;
                    auto step = 0;
                    for (auto x = burstFrom; x < landing - 1.0e-9; x += g, ++k)
                    {
                        const auto here = poolOf (scaleAt (x), low, high);
                        const auto pedal = nearestOf ({ chordAt (x).chord.root }, centre + 7.0, low, high);
                        if (k % 2 == 0)
                            addNote (notes, x, g, pedal, velocityAt (t, true));
                        else
                        {
                            const auto top = nearestIndex (here, pedal - 1.0);
                            const auto at = juce::jlimit (0, (int) here.size() - 1, top - 1 - step);
                            addNote (notes, x, g, here[(size_t) at], velocityAt (t, false));
                            step = (step + 1) % 5;
                        }
                    }
                    break;
                }
                // (0.136.0, the owner's Stone Temple Pilots solos)
                case Burst::sprint:
                {
                    // Four sixteenths leaping up the scale about two octaves into a bend struck three or four times in
                    // eighths, then sixteenth runs of three to seven notes back down, a held bend between them.
                    const auto g = runGrid (0.25);
                    auto at = juce::jmax (0, nearestIndex (pool, centre - 7.0));
                    auto x = burstFrom;
                    for (auto i = 0; i < 4 && x < landing - 1.0e-9; ++i, x += g)
                    {
                        addNote (notes, x, g, pool[(size_t) juce::jmin ((int) pool.size() - 1, at)], velocityAt (t, i == 0));
                        at += 3;
                    }
                    const auto top = aimAt (x, (double) pool[(size_t) juce::jmin ((int) pool.size() - 1, at)]);
                    const auto eg = gridFor (0.5);
                    for (auto i = 0, strikes = 3 + r.nextInt (2); i < strikes && x + eg <= landing + 1.0e-9; ++i, x += eg)
                    {
                        addNote (notes, x, eg - 0.02, juce::jmax (low, top - 2), velocityAt (t, i == 0));
                        notes.back().effect = LineNote::Effect::bend;
                        notes.back().amount = 2.0f;
                    }
                    auto from = nearestIndex (pool, (double) top);
                    while (x < landing - 1.0e-9)
                    {
                        const auto runLength = 3 + r.nextInt (5);
                        for (auto i = 0; i < runLength && x < landing - 1.0e-9; ++i, x += g)
                        {
                            from = juce::jmax (0, from - 1);
                            addNote (notes, x, g, pool[(size_t) from], velocityAt (t, i == 0));
                        }
                        if (x + 1.0 <= landing + 1.0e-9)
                        {
                            const auto bentTo = aimAt (x, (double) pool[(size_t) from] + 2.0);
                            addNote (notes, x, 0.98, juce::jmax (low, bentTo - 2), velocityAt (t, true));
                            notes.back().effect = LineNote::Effect::bend;
                            notes.back().amount = 2.0f;
                            x += 1.0;
                            from = nearestIndex (pool, (double) bentTo + 2.0);
                        }
                    }
                    break;
                }
                case Burst::launch:
                {
                    // From the bottom of the neck the chord's notes straight up in sextuplets about two and a half
                    // octaves, then the key's flat three near the top struck six times in eighths, bent wider each time
                    // (a whole step, a whole step, a minor third, a minor third, a major third, a major third).
                    const auto length = landing - burstFrom;
                    const auto climbTo = burstFrom + juce::jmax (1.0, std::floor (length - 3.0 + 1.0e-6));
                    const auto g = runGrid (1.0 / 6.0);
                    auto x = burstFrom;
                    const auto arpFrom = poolOf (chordTones (x), low, high);
                    auto at = arpFrom.empty() ? 0 : nearestIndex (arpFrom, (double) low + 2.0);
                    for (; x < climbTo - 1.0e-9 && ! arpFrom.empty(); x += g)
                    {
                        const auto arp = poolOf (chordTones (x), low, high);
                        addNote (notes, x, g, arp[(size_t) juce::jmin ((int) arp.size() - 1, at)], velocityAt (t, false));
                        at = juce::jmin ((int) arp.size() - 1, at + 1);
                    }
                    const auto& span = chordAt (x);
                    const auto tonic = span.key.minor ? span.key.pitchClass() : span.key.pitchClass() + 9;
                    const auto struck = nearestOf ({ pcOf (tonic + 3) }, (double) high - 9.0, low, high - 4);
                    const float sizes[] = { 2.0f, 2.0f, 3.0f, 3.0f, 4.0f, 4.0f };
                    const auto eg = gridFor (0.5);
                    for (auto i = 0; i < 6 && x + eg <= landing + 1.0e-9; ++i, x += eg)
                    {
                        addNote (notes, x, eg - 0.02, struck, velocityAt (t, true));
                        notes.back().effect = LineNote::Effect::bend;
                        notes.back().amount = sizes[i];
                    }
                    break;
                }
                // (0.135.0, the owner's Oasis, Motley Crue and Dream Theater solos)
                case Burst::tremoloClimb:
                {
                    // Repeated notes climbing the scale: sixteenths, a new note each beat, then thirty-seconds, a new
                    // note each half beat (from the bar line halfway through).
                    const auto half = burstFrom + std::floor ((landing - burstFrom) * 0.5 / beatsPerBar + 0.5) * beatsPerBar;
                    const auto split = half > burstFrom + 1.0 && half < landing - 1.0 ? half : burstFrom + (landing - burstFrom) * 0.5;
                    auto at = juce::jmax (0, idx - 4);
                    auto k = 0;
                    for (const auto& part : { std::pair<double, double> { burstFrom, split }, { split, landing } })
                    {
                        const auto fast = part.first > burstFrom;
                        const auto g = runGrid (fast ? 0.125 : 0.25);
                        const auto every = fast ? 0.5 : 1.0;
                        auto changeAt = part.first + every;
                        for (auto x = part.first; x < part.second - 1.0e-9; x += g, ++k)
                        {
                            if (x >= changeAt - 1.0e-9)
                            {
                                at = juce::jmin ((int) pool.size() - 1, at + 1);
                                changeAt += every;
                            }
                            addNote (notes, x, g, pool[(size_t) at], velocityAt (t, k % 4 == 0));
                        }
                    }
                    break;
                }
                case Burst::diveCells:
                {
                    // A high note dived with the bar, then a fall in sixteenths through the scale; the cell played
                    // twice, then the next a scale step higher.
                    const auto g = runGrid (0.25);
                    auto top = juce::jmin ((int) pool.size() - 1, idx + 3);
                    auto cell = 0;
                    for (auto x = burstFrom; x < landing - 1.0e-9; x += 2.0, ++cell)
                    {
                        if (cell > 0 && cell % 2 == 0)
                            top = juce::jmin ((int) pool.size() - 1, top + 1);
                        const auto end = juce::jmin (landing, x + 2.0);
                        addNote (notes, x, juce::jmin (0.5, end - x), pool[(size_t) top], velocityAt (t, true));
                        notes.back().effect = LineNote::Effect::dive;
                        notes.back().amount = 12.0f;
                        auto at = top;
                        for (auto y = x + juce::jmax (0.5, g); y + g <= end + 1.0e-9; y += g)
                        {
                            at = juce::jmax (0, at - 1);
                            addNote (notes, y, g, pool[(size_t) at], velocityAt (t, false));
                        }
                    }
                    break;
                }
                case Burst::sandwich:
                {
                    // The low root, an inner note walking down the scale, the high root, in sextuplets.
                    const auto g = runGrid (1.0 / 6.0);
                    auto k = 0;
                    auto inner = -1;
                    for (auto x = burstFrom; x < landing - 1.0e-9; x += g, ++k)
                    {
                        const auto& c = chordAt (x).chord;
                        const auto lowRoot = nearestOf ({ c.root }, centre - 5.0, low, high - 12);
                        const auto here = poolOf (scaleAt (x), low, high);
                        if (inner < 0 || inner <= lowRoot)
                            inner = here[(size_t) juce::jmin ((int) here.size() - 1, nearestIndex (here, lowRoot + 11.0))];
                        const auto slot = k % 3;
                        const auto pitch = slot == 0 ? lowRoot : slot == 1 ? inner : juce::jmin (high, lowRoot + 12);
                        addNote (notes, x, g, pitch, velocityAt (t, slot == 0));
                        if (slot == 2)
                            inner = here[(size_t) juce::jmax (0, nearestIndex (here, inner) - 1)];
                    }
                    break;
                }
                case Burst::sextupletLoop:
                {
                    // One rising six-note cell, looped unchanged.
                    const auto g = runGrid (1.0 / 6.0);
                    const auto base = juce::jmin (juce::jmax (0, idx - 3), juce::jmax (0, (int) pool.size() - 6));
                    auto k = 0;
                    for (auto x = burstFrom; x < landing - 1.0e-9; x += g, ++k)
                        addNote (notes, x, g, pool[(size_t) juce::jmin ((int) pool.size() - 1, base + k % 6)], velocityAt (t, k % 6 == 0));
                    break;
                }
                case Burst::turns:
                {
                    // Each beat an eighth, then a quick turn round it (the note above, the note, the note under),
                    // a scale step lower each beat; halfway, again from an octave up.
                    const auto g = gridFor (1.0 / 6.0);
                    const auto midway = burstFrom + std::floor ((landing - burstFrom) * 0.5 + 1.0e-6);
                    auto at = juce::jmin ((int) pool.size() - 2, idx + 2);
                    for (auto x = burstFrom; x < landing - 1.0e-9; x += 1.0)
                    {
                        if (std::abs (x - midway) < 1.0e-6)
                            at = juce::jmin ((int) pool.size() - 2, at + 6);
                        at = juce::jlimit (1, (int) pool.size() - 2, at);
                        const auto end = juce::jmin (landing, x + 1.0);
                        addNote (notes, x, juce::jmin (0.5, end - x), pool[(size_t) at], velocityAt (t, true));
                        const int turn[] = { 1, 0, -1 };
                        auto i = 0;
                        for (auto y = x + 0.5; y + g <= end + 1.0e-9 && i < 3; y += g, ++i)
                            addNote (notes, y, g, pool[(size_t) (at + turn[i])], velocityAt (t, false));
                        --at;
                    }
                    break;
                }
                case Burst::contourCells:
                {
                    // Six-note cells of one contour (up three steps, back two) and its mirror, a cell a beat, turned
                    // every one or two beats; the next beat a step higher, the same, or an octave up.
                    const auto g = runGrid (1.0 / 6.0);
                    const int up[] = { 0, 1, 2, 3, 2, 1 };
                    auto base = juce::jlimit (3, juce::jmax (3, (int) pool.size() - 5), idx - 2);
                    auto mirrored = false;
                    auto k = 0;
                    auto beat = -1;
                    for (auto x = burstFrom; x < landing - 1.0e-9; x += g, ++k)
                    {
                        const auto b = (int) std::floor (x - burstFrom + 1.0e-6);
                        if (b != beat)
                        {
                            if (beat >= 0)
                            {
                                const auto pick = r.nextFloat();
                                base += pick < 0.5f ? 1 : pick < 0.8f ? 0 : 5;
                                if (base + 4 >= (int) pool.size())
                                    base = juce::jmax (3, idx - 4);   // (round again from the middle)
                                if (r.nextFloat() < 0.6f)
                                    mirrored = ! mirrored;
                            }
                            beat = b;
                            k = 0;
                        }
                        const auto step = mirrored ? -up[k % 6] : up[k % 6];
                        addNote (notes, x, g, pool[(size_t) juce::jlimit (0, (int) pool.size() - 1, base + step)], velocityAt (t, k % 6 == 0));
                    }
                    break;
                }
                case Burst::cellDisplacement:
                {
                    // A four-note cell looped across the sextuplets (it starts somewhere new each beat), then a
                    // six-note cell looped exactly, then a three-note one: each about a third of the passage.
                    const auto g = runGrid (1.0 / 6.0);
                    const auto length = landing - burstFrom;
                    const auto first = burstFrom + std::round (length / 3.0), second = burstFrom + std::round (length * 2.0 / 3.0);
                    const auto base = juce::jlimit (1, juce::jmax (1, (int) pool.size() - 5), idx - 2);
                    const auto chromaticUnder = pool[(size_t) base] - 1;
                    auto k = 0;
                    for (auto x = burstFrom; x < landing - 1.0e-9; x += g, ++k)
                    {
                        int pitch;
                        if (x < first - 1.0e-9)
                        {
                            const int cell[] = { 0, 2, 1, -9 };   // (-9: the half step under the cell's first note)
                            const auto s = cell[k % 4];
                            pitch = s == -9 ? chromaticUnder : pool[(size_t) (base + s)];
                        }
                        else if (x < second - 1.0e-9)
                        {
                            const int cell[] = { 0, 1, 3, 2, 1, -1 };
                            pitch = pool[(size_t) juce::jlimit (0, (int) pool.size() - 1, base + 1 + cell[k % 6])];
                        }
                        else
                        {
                            const int cell[] = { 4, 3, 1 };
                            pitch = pool[(size_t) juce::jlimit (0, (int) pool.size() - 1, base + cell[k % 3])];
                        }
                        addNote (notes, x, g, juce::jlimit (low, high, pitch), velocityAt (t, k % 6 == 0));
                    }
                    break;
                }
                case Burst::pedalDescent:
                {
                    // Each beat a high pair (a note and the step under it) over a low note some ten steps under, in
                    // sextuplets, the figure a scale step lower each beat for up to eight beats; then a run straight up.
                    const auto g = runGrid (1.0 / 6.0);
                    const auto beats = juce::jmin (8.0, std::floor ((landing - burstFrom) * 0.67 + 1.0e-6));
                    auto top = juce::jmin ((int) pool.size() - 1, juce::jmax (12, idx + 4));
                    auto k = 0;
                    auto x = burstFrom;
                    for (; x < burstFrom + beats - 1.0e-9; x += g, ++k)
                    {
                        const auto b = (int) std::floor (x - burstFrom + 1.0e-6);
                        const auto at = juce::jmax (11, top - b);
                        const int shape[] = { 0, -1, -10, 0, -1, -10 };
                        addNote (notes, x, g, pool[(size_t) juce::jmax (0, at + shape[k % 6])], velocityAt (t, k % 3 == 0));
                    }
                    auto at = juce::jmax (0, top - (int) beats - 10);
                    for (; x < landing - 1.0e-9; x += g, ++k)
                    {
                        addNote (notes, x, g, pool[(size_t) at], velocityAt (t, k % 6 == 0));
                        at = juce::jmin ((int) pool.size() - 1, at + 1);
                    }
                    break;
                }
                case Burst::legatoRuns:
                {
                    // Thirty-seconds: each beat a note, the note an octave up, then running down the scale back
                    // towards it; the next beat a step higher.
                    const auto g = runGrid (0.125);
                    auto base = juce::jlimit (0, juce::jmax (0, (int) pool.size() - 8), idx - 4);
                    auto k = 0;
                    auto beat = 0;
                    for (auto x = burstFrom; x < landing - 1.0e-9; x += g, ++k)
                    {
                        const auto b = (int) std::floor (x - burstFrom + 1.0e-6);
                        if (b != beat)
                        {
                            beat = b;
                            k = 0;
                            base = base + 1 + 7 >= (int) pool.size() ? juce::jmax (0, idx - 5) : base + 1;
                        }
                        const auto slot = k % 8;
                        const auto step = slot == 0 ? 0 : 8 - slot;   // (0, 7, 6, 5 ... 1)
                        const auto here = poolOf (scaleAt (x), low, high);
                        const auto from = nearestIndex (here, pool[(size_t) juce::jmin ((int) pool.size() - 1, base)]);
                        addNote (notes, x, g, here[(size_t) juce::jlimit (0, (int) here.size() - 1, from + step)], velocityAt (t, slot == 0));
                    }
                    break;
                }
                case Burst::progCells:
                {
                    // Cells played twice, then moved up a fourth (or an octave): sixteenths up to the bar line nearest
                    // the middle, then sextuplets; at the peak one cell looped right through.
                    const auto middle = burstFrom + std::round ((landing - burstFrom) * 0.5 / beatsPerBar) * beatsPerBar;
                    const auto shiftAt = middle > burstFrom && middle < landing ? middle : burstFrom + std::floor ((landing - burstFrom) * 0.5);
                    const std::vector<std::vector<int>> shapes { { 0, 1, 2, 1 }, { 0, 2, 1, 3, 2, 1 }, { 0, -1, 1, 0 }, { 0, 1, 2, 3, 1, 2 } };
                    const auto& shape = shapes[(size_t) ((burstIndex + variationSeed) % (int) shapes.size())];
                    auto base = juce::jlimit (0, juce::jmax (0, (int) pool.size() - 5), idx - 5);
                    auto played = 0, k = 0;
                    auto x = burstFrom;
                    while (x < landing - 1.0e-9)
                    {
                        const auto g = runGrid (x < shiftAt - 1.0e-9 ? 0.25 : 1.0 / 6.0);
                        addNote (notes, x, g, pool[(size_t) juce::jlimit (0, (int) pool.size() - 1, base + shape[(size_t) k])], velocityAt (t, k == 0));
                        x += g;
                        if (++k == (int) shape.size())
                        {
                            k = 0;
                            if (! peak && ++played % 2 == 0)
                            {
                                base += r.nextFloat() < 0.25f ? 5 : 3;
                                if (base + 4 >= (int) pool.size())
                                    base = juce::jmax (0, idx - 6);
                            }
                        }
                    }
                    break;
                }
                case Burst::triadCells:
                {
                    // The chord's triad up and down (three up, three down) in sextuplets, each cell two to four
                    // times, then a beat's half-step trill on its top note, the next cell a chord note higher.
                    const auto g = runGrid (1.0 / 6.0);
                    auto around = centre;
                    auto times = 2 + r.nextInt (3), played = 0, k = 0;
                    auto x = burstFrom;
                    while (x < landing - 1.0e-9)
                    {
                        const auto arp = poolOf (chordTones (x), low, high);
                        const auto base = juce::jlimit (0, juce::jmax (0, (int) arp.size() - 3), nearestIndex (arp, around));
                        const int shape[] = { 0, 1, 2, 2, 1, 0 };
                        if (played < times)
                        {
                            addNote (notes, x, g, arp[(size_t) (base + shape[k])], velocityAt (t, k == 0));
                            if (++k == 6) { k = 0; ++played; }
                            x += g;
                            continue;
                        }
                        const auto top = arp[(size_t) juce::jmin ((int) arp.size() - 1, base + 2)];
                        for (auto i = 0; i < 6 && x < landing - 1.0e-9; ++i, x += g)
                            addNote (notes, x, g, i % 2 == 0 ? top : juce::jmin (high, top + 1), velocityAt (t, i == 0));
                        around = arp[(size_t) juce::jmin ((int) arp.size() - 1, base + 1)];
                        if (around >= high - 7)
                            around = centre;
                        played = 0;
                        times = 2 + r.nextInt (3);
                    }
                    break;
                }
                case Burst::fourthCells:
                {
                    // Six-note stepwise cells in sixteenths, each a fourth (three scale steps) higher.
                    const auto g = runGrid (0.25);
                    const int shape[] = { 0, 1, 2, 1, 2, 3 };
                    auto base = juce::jlimit (0, juce::jmax (0, (int) pool.size() - 4), idx - 6);
                    auto k = 0;
                    for (auto x = burstFrom; x < landing - 1.0e-9; x += g, ++k)
                    {
                        if (k > 0 && k % 6 == 0)
                            base = base + 3 + 3 >= (int) pool.size() ? juce::jmax (0, idx - 7) : base + 3;
                        addNote (notes, x, g, pool[(size_t) juce::jlimit (0, (int) pool.size() - 1, base + shape[k % 6])], velocityAt (t, k % 6 == 0));
                    }
                    break;
                }
                case Burst::climbRun:
                {
                    // Up the scale in sixteenths from the bottom, two octaves (round again if there's room).
                    const auto g = runGrid (0.25);
                    auto at = 0;
                    const auto top = juce::jmin ((int) pool.size() - 1, 10);
                    for (auto x = burstFrom; x < landing - 1.0e-9; x += g)
                    {
                        addNote (notes, x, g, pool[(size_t) at], velocityAt (t, std::abs (x - std::round (x)) < 1.0e-6));
                        at = at >= top ? juce::jmax (0, top - 5) : at + 1;
                    }
                    break;
                }
                case Burst::threeOverFour:
                {
                    // A three-note cell looped in straight sixteenths, so it falls across the beat.
                    const auto g = runGrid (0.25);
                    const int cell[] = { 2, 1, 0 };
                    auto k = 0;
                    for (auto x = burstFrom; x < landing - 1.0e-9; x += g, ++k)
                    {
                        const auto here = poolOf (scaleAt (x), low, high);
                        const auto base = nearestIndex (here, centre + 2.0);
                        addNote (notes, x, g, here[(size_t) juce::jlimit (0, (int) here.size() - 1, base + cell[k % 3])], velocityAt (t, k % 3 == 0));
                    }
                    break;
                }
                case Burst::run:
                {
                    // Down the scale in 16ths.
                    const auto g = runGrid (0.25);
                    for (auto x = burstFrom; x < landing - 1.0e-9; x += g)
                    {
                        addNote (notes, x, g, pool[(size_t) idx], velocityAt (t, false));
                        idx = juce::jmax (0, idx - 1);
                    }
                    break;
                }
                case Burst::cell:
                {
                    // A three-note pull-off cell in triplets, repeated (the scale under the chord as it changes).
                    const auto g = runGrid (1.0 / 3.0);
                    auto k = 0;
                    for (auto x = burstFrom; x < landing - 1.0e-9; x += g, ++k)
                    {
                        const auto here = poolOf (scaleAt (x), low, high);
                        const auto base = nearestIndex (here, centre + 3.0);
                        const auto at = juce::jlimit (0, (int) here.size() - 1, base + 2 - (k % 3));
                        addNote (notes, x, g, here[(size_t) at], velocityAt (t, k % 3 == 0));
                    }
                    break;
                }
                case Burst::tapping:
                {
                    // Tap, pull off, hammer on: the chord's triad, the tap an octave over its root, following the chords.
                    const auto g = runGrid (1.0 / 3.0);
                    auto k = 0;
                    for (auto x = burstFrom; x < landing - 1.0e-9; x += g, ++k)
                    {
                        const auto& span = chordAt (x);
                        const auto rootNote = nearestOf ({ span.chord.root }, centre, low, high - 12);
                        const auto third = nearestOf ({ pcOf (span.chord.root + (span.chord.type == Chord::Type::minor
                                                                                  || span.chord.type == Chord::Type::diminished ? 3 : 4)) },
                                                      rootNote + 4, low, high);
                        const int shape[] = { rootNote + 12, rootNote, third };
                        addNote (notes, x, g, juce::jlimit (low, high, shape[k % 3]), velocityAt (t, k % 3 == 0));
                        notes.back().technique = LineNote::Technique::tapping;
                    }
                    break;
                }
                case Burst::displaced:
                {
                    // A six-note cell in 16ths (a beat and a half), looped so it lands somewhere new in each bar.
                    const auto g = runGrid (0.25);
                    const int cell[] = { 2, 1, 0, 1, 0, -1 };
                    auto k = 0;
                    for (auto x = burstFrom; x < landing - 1.0e-9; x += g, ++k)
                    {
                        const auto here = poolOf (scaleAt (x), low, high);
                        const auto base = nearestIndex (here, centre + 2.0);
                        const auto at = juce::jlimit (0, (int) here.size() - 1, base + cell[k % 6]);
                        addNote (notes, x, g, here[(size_t) at], velocityAt (t, k % 6 == 0));
                    }
                    break;
                }
                case Burst::chromaticShift:
                {
                    // A four-note cell moved up a fret every beat, outside the scale as it goes.
                    const auto g = runGrid (0.25);
                    const auto per = juce::jmax (1, juce::roundToInt (1.0 / g));
                    const auto here = poolOf (scaleAt (burstFrom), low, high);
                    const auto base = nearestIndex (here, centre);
                    int cell[4];
                    const int shape[] = { 0, 2, 1, 2 };
                    for (int c = 0; c < 4; ++c)
                        cell[c] = here[(size_t) juce::jlimit (0, (int) here.size() - 1, base + shape[c])];
                    auto k = 0;
                    for (auto x = burstFrom; x < landing - 1.0e-9; x += g, ++k)
                        addNote (notes, x, g, juce::jlimit (low, high, cell[k % 4] + k / per), velocityAt (t, k % 4 == 0));
                    break;
                }
                case Burst::repeatLick:
                {
                    // A three-beat lick in picked triplets, repeated so it starts somewhere new in each bar.
                    const auto g = runGrid (1.0 / 3.0);
                    const int lick[] = { 2, 1, 0, 2, 1, 0, 1, 0, -1 };
                    auto k = 0;
                    for (auto x = burstFrom; x < landing - 1.0e-9; x += g, ++k)
                    {
                        const auto here = poolOf (scaleAt (x), low, high);
                        const auto base = nearestIndex (here, centre + 3.0);
                        const auto at = juce::jlimit (0, (int) here.size() - 1, base + lick[k % 9]);
                        addNote (notes, x, g, here[(size_t) at], velocityAt (t, k % 9 == 0));
                    }
                    break;
                }
                case Burst::sixes:
                {
                    // Six-note groups down the scale in 16ths (each a step lower), drifting against the beat.
                    const auto g = runGrid (0.25);
                    const int six[] = { 0, -1, -2, -1, -2, -3 };
                    auto k = 0;
                    for (auto x = burstFrom; x < landing - 1.0e-9; x += g, ++k)
                    {
                        const auto here = poolOf (scaleAt (x), low, high);
                        const auto top = nearestIndex (here, centre + 9.0);
                        const auto at = juce::jlimit (0, (int) here.size() - 1, top - k / 6 + six[k % 6]);
                        addNote (notes, x, g, here[(size_t) at], velocityAt (t, k % 6 == 0));
                    }
                    break;
                }
                case Burst::fourSequence:
                {
                    // A four-note run down from a scale note, each one starting a step higher, in 16ths.
                    const auto g = runGrid (0.25);
                    const int four[] = { 0, -1, -2, -3 };
                    auto k = 0;
                    for (auto x = burstFrom; x < landing - 1.0e-9; x += g, ++k)
                    {
                        const auto here = poolOf (scaleAt (x), low, high);
                        const auto base = nearestIndex (here, centre);
                        const auto at = juce::jlimit (0, (int) here.size() - 1, base + k / 4 + four[k % 4]);
                        addNote (notes, x, g, here[(size_t) at], velocityAt (t, k % 4 == 0));
                    }
                    break;
                }
                case Burst::risingFlurry:
                {
                    const auto g = runGrid (0.25);
                    auto k = 0;
                    if (p.outburst && peak)
                    {
                        // The peak: an outburst outside the key, climbing by half steps.
                        const auto start = nearestOf (chordTones (burstFrom), centre + 2.0, low, high);
                        for (auto x = burstFrom; x < landing - 1.0e-9; x += g, ++k)
                            addNote (notes, x, g, juce::jlimit (low, high, start + k), velocityAt (t, k % 4 == 0));
                        break;
                    }
                    // Up the scale, turning back down a step every fourth note.
                    for (auto x = burstFrom; x < landing - 1.0e-9; x += g, ++k)
                    {
                        const auto here = poolOf (scaleAt (x), low, high);
                        const auto base = nearestIndex (here, centre - 2.0);
                        const auto at = juce::jlimit (0, (int) here.size() - 1, base + k - 2 * (k / 4));
                        addNote (notes, x, g, here[(size_t) at], velocityAt (t, k % 4 == 0));
                    }
                    break;
                }
                case Burst::sweep:
                {
                    // The chord's triad swept up and back down in triplets, following the chords.
                    const auto g = runGrid (1.0 / 3.0);
                    auto k = 0;
                    for (auto x = burstFrom; x < landing - 1.0e-9; x += g, ++k)
                    {
                        const auto arp = poolOf (chordTones (x), low, high);
                        const auto base = nearestIndex (arp, centre - 2.0);
                        const auto up = juce::jmin (4, (int) arp.size() - 1 - base);
                        const auto pos = k % juce::jmax (1, 2 * up);
                        const auto at = base + (pos <= up ? pos : 2 * up - pos);
                        addNote (notes, x, g, arp[(size_t) juce::jlimit (0, (int) arp.size() - 1, at)], velocityAt (t, pos == 0));
                    }
                    break;
                }
                case Burst::noise:
                {
                    // A noisy run: notes thrown around the scale and outside it, in 16ths.
                    const auto g = runGrid (0.25);
                    auto k = 0;
                    for (auto x = burstFrom; x < landing - 1.0e-9; x += g, ++k)
                        addNote (notes, x, g, juce::jlimit (low, high, juce::roundToInt (centre) + r.nextInt ({ -5, 8 })),
                                 velocityAt (t, k % 4 == 0));
                    break;
                }
                case Burst::turning:
                {
                    // (0.116.0) A three- to five-note cell turning round a note in 16ths, the cell kept while it moves a
                    // step at a time through the scale.
                    const auto g = runGrid (0.25);
                    const auto size = 3 + r.nextInt (3);
                    std::vector<int> cell;
                    for (int c = 0; c < size; ++c)
                        cell.push_back (c == 0 ? 0 : (c % 2 == 1 ? -1 : 1) * (1 + (c / 3)));
                    auto k = 0;
                    for (auto x = burstFrom; x < landing - 1.0e-9; x += g, ++k)
                    {
                        const auto here = poolOf (scaleAt (x), low, high);
                        const auto base = nearestIndex (here, centre + 1.0) + (k / size) * (r.nextFloat() < 0.6f ? -1 : 1);
                        const auto at = juce::jlimit (0, (int) here.size() - 1, base + cell[(size_t) (k % size)]);
                        addNote (notes, x, g, here[(size_t) at], velocityAt (t, k % size == 0));
                    }
                    break;
                }
                case Burst::flurry:
                {
                    // (0.116.0) Sextuplet flurries falling through a small box, a beat at a time, each from a little lower.
                    const auto g = runGrid (1.0 / 6.0);
                    auto k = 0;
                    for (auto x = burstFrom; x < landing - 1.0e-9; x += g, ++k)
                    {
                        const auto here = poolOf (scaleAt (x), low, high);
                        const auto beat = (int) std::floor ((x - burstFrom) + 1.0e-9);
                        const auto top = nearestIndex (here, centre + 6.0) - (beat % 3);
                        const auto in = (int) std::llround ((x - burstFrom - beat) / g);
                        const auto at = juce::jlimit (0, (int) here.size() - 1, top - in + (in >= 4 ? 2 : 0));
                        addNote (notes, x, g, here[(size_t) at], velocityAt (t, in == 0));
                    }
                    break;
                }
                case Burst::sequence:
                {
                    const auto g = runGrid (0.25);
                    auto k = 0;
                    if (t > 0.75f && burstIndex > 0)
                    {
                        // The climax: something outside, a chromatic climb.
                        const auto start = nearestOf (chordTones (burstFrom), centre, low, high);
                        for (auto x = burstFrom; x < landing - 1.0e-9; x += g, ++k)
                            addNote (notes, x, g, juce::jlimit (low, high, start + k), velocityAt (t, k % 4 == 0));
                    }
                    else if (burstIndex % 2 == 0)
                    {
                        // Six-note scale cells, each starting two steps higher (turning round at the top).
                        const int cell[] = { 0, 1, 2, 3, 2, 1 };
                        for (auto x = burstFrom; x < landing - 1.0e-9; x += g, ++k)
                        {
                            const auto here = poolOf (scaleAt (x), low, high);
                            const auto base = nearestIndex (here, centre - 4.0);
                            const auto span = juce::jmax (1, (int) here.size() - 4 - base);
                            auto climb = (k / 6) * 2;
                            climb = climb % (2 * span);
                            if (climb > span) climb = 2 * span - climb;
                            const auto at = juce::jlimit (0, (int) here.size() - 1, base + climb + cell[k % 6]);
                            addNote (notes, x, g, here[(size_t) at], velocityAt (t, k % 6 == 0));
                        }
                    }
                    else
                    {
                        // The chord's seventh arpeggio, one note each, up and back down.
                        for (auto x = burstFrom; x < landing - 1.0e-9; x += g, ++k)
                        {
                            const auto& span = chordAt (x);
                            auto tones = chordTones (x);
                            const auto seventh = pcOf (span.chord.root + (span.chord.type == Chord::Type::major
                                                                          && has (scaleAt (x), pcOf (span.chord.root + 11)) ? 11 : 10));
                            if (! has (tones, seventh))
                                tones.push_back (seventh);
                            const auto arp = poolOf (tones, low, high);
                            const auto base = nearestIndex (arp, centre - 3.0);
                            const auto up = juce::jmin (6, (int) arp.size() - 1 - base);
                            const auto pos = k % juce::jmax (1, 2 * up);
                            const auto at = base + (pos <= up ? pos : 2 * up - pos);
                            addNote (notes, x, g, arp[(size_t) juce::jlimit (0, (int) arp.size() - 1, at)], velocityAt (t, pos == 0));
                        }
                    }
                    break;
                }
            }
        };

        //======================================================================
        // (0.116.0, from the owner's Pink Floyd and Guns N' Roses solos, read for their shapes only) The phrase plan:
        //   - a phrase is a pickup (most start off beat 1: on an "and", beat 3, the last beat) running into its longest
        //     note, held 1.5-4 beats on a strong place; the held note is the breath, real rests come now and then;
        //   - busy passages come as waves (0-3, the biggest past halfway), each followed by a calm stretch, the last
        //     bars calm;
        //   - the register climbs to a peak past halfway (about 70 %) and comes back down to end on a held root;
        //   - chord tones where the phrase lands, not on every beat; pickups move by step, falling more than rising;
        //   - a call played again, the opening phrase back when the chords come round, rhythm cells kept with new notes.
        const auto bars = juce::jmax (1, (int) std::ceil (total / beatsPerBar - 1.0e-6));
        const auto archOf = [&p] (float t)
        {
            if (p.endHigh)
                return t;                                     // (the player styles that end high)
            if (p.falling)
                return 1.0f - 0.85f * t;                      // (each phrase lower)
            if (p.hotStart)
                return t < 0.15f ? 1.0f : 1.0f - 0.7f * (t - 0.15f) / 0.85f;   // (0.128.0: high at once, then down)
            return t <= p.peakAt ? t / juce::jmax (0.05f, p.peakAt) : 1.0f - 0.6f * (t - p.peakAt) / juce::jmax (0.05f, 1.0f - p.peakAt);
        };
        const auto centreAt = [&] (double beat)
        {
            const auto t = (float) juce::jlimit (0.0, 1.0, beat / juce::jmax (1.0e-6, total));
            auto c = (double) low + 7.0 + p.climb * archOf (t);
            if (p.octaveDownLate && t >= 0.5f && c - 12.0 >= low + 2)
                c -= 12.0;
            if (p.lowLastQuarter && t >= 0.75f)
                c = juce::jmax ((double) low + 4.0, c - 24.0);   // (0.134.0: the last quarter down low)
            if (p.lowRegister)
                c = (double) low + 5.0;                           // (0.136.0: down in the riff's register)
            if (p.valleyAt > 0.0f && t >= p.valleyAt - 0.1f && t < p.valleyAt + 0.06f)
                c = (double) low + 3.0;                           // (0.136.0: the dip to the bottom before the launch)
            return c;
        };

        // Where the waves go.
        struct Wave { double from, landing, until; bool peak; };
        std::vector<Wave> waves;
        {
            auto count = p.waves >= 0 ? p.waves : p.burstFrom > 1.0f ? 0 : p.burstEveryOther ? (bars >= 12 ? 3 : 2) : 1;
            if (bars < 4)
                count = juce::jmin (count, 1);
            std::vector<float> at;
            if (p.hotStart)
            {
                // (0.128.0) The fast passage first, then calm to the end.
                const auto startBars = bars >= 8 ? 2 : 1;
                const auto landing = startBars * beatsPerBar - juce::jmin (1.0, beatsPerBar * 0.25);
                waves.push_back ({ 0.0, landing, juce::jmin (total, landing + 2.0 + beatsPerBar * 0.5), true });
                count = 0;
            }
            if (! p.waveAts.empty())
                at = p.waveAts;   // (0.134.0: the style's own places)
            else if (p.middlePart)
                at = { 0.5f };   // (0.133.0: the ABA solo's middle part, a third of it long)
            else if (p.twoSpeed)
                at = { -1.0f };
            else if (count == 1) at = { 0.72f };
            else if (count == 2) at = { 0.4f, 0.74f };
            else if (count >= 3) at = { 0.3f, 0.56f, 0.8f };
            const auto burstBars = p.waveBars > 0 ? juce::jlimit (1, juce::jmax (1, bars / 4), p.waveBars)
                                 : p.middlePart ? juce::jmax (1, bars / 3) : bars >= 16 ? 2 : 1;
            for (size_t i = 0; i < at.size(); ++i)
            {
                if (p.twoSpeed)
                {
                    // The second half one continuous fast passage, the last bar calm.
                    const auto a = juce::jmax (1, bars / 2) * beatsPerBar;
                    const auto end = juce::jmax (a + beatsPerBar, (bars - 1) * beatsPerBar);
                    waves.push_back ({ a, end - beatsPerBar * 0.25, juce::jmin (total, end + beatsPerBar * 0.5), true });
                    break;
                }
                auto bar = juce::roundToInt (at[i] * (float) bars - (float) burstBars * 0.5f);
                bar = juce::jlimit (1, juce::jmax (1, bars - 2 - burstBars), bar);
                if (p.blocks && bars >= 8)
                    bar = juce::jlimit (1, juce::jmax (1, bars - 2 - burstBars), juce::jmax (4, juce::roundToInt ((float) bar / 4.0f) * 4));   // (0.134.0: on a four-bar line)
                const auto a = bar * beatsPerBar;
                if (! waves.empty() && a < waves.back().until - 1.0e-6)
                    continue;
                const auto landing = a + burstBars * beatsPerBar - juce::jmin (1.0, beatsPerBar * 0.25);
                const auto until = juce::jmin (total - (p.lickTwice && bars >= 6 ? 4.0 * beatsPerBar : 0.0), landing + 2.0 + beatsPerBar * 0.5);
                if (until <= landing + 0.5)
                    continue;
                waves.push_back ({ a, landing, until, i + 1 == at.size() });
            }
        }

        // The chords' cycle (where the progression comes round), for a theme brought back.
        double cycle = 0.0;
        {
            std::vector<std::pair<double, Chord>> seq;
            for (const auto& s : spans)
                seq.push_back ({ s.start - origin, s.chord });
            for (size_t n = 1; n <= seq.size() / 2 && cycle == 0.0; ++n)
            {
                auto same = seq.size() >= 2 * n;
                for (size_t i = n; i < seq.size() && same; ++i)
                    same = seq[i].second == seq[i - n].second;
                if (same && seq[n].first > beatsPerBar - 1.0e-6)
                    cycle = seq[n].first;
            }
        }

        struct Phrase { double start, end; std::vector<LineNote> notes; };
        std::set<long> copied;   // (onsets of notes played again: they take their original's bend or vibrato)
        struct CopyLink { long copyKey; int copyPitch; long sourceKey; int sourcePitch; };
        std::vector<CopyLink> copyLinks;
        std::vector<Phrase> history;
        const auto inScale = [&] (int pitch, double beat) { return has (scaleAt (beat), pcOf (pitch)); };
        const auto snapToScale = [&] (int pitch, double beat) { return inScale (pitch, beat) ? pitch : nearestOf (scaleAt (beat), pitch, low, high); };
        // The phrase's landing note: a chord tone (root, fifth, third; the style's own choice where it has one).
        const auto landingPitch = [&] (double beat, double around)
        {
            const auto& c = chordAt (beat).chord;
            const auto third = pcOf (c.root + (c.type == Chord::Type::minor || c.type == Chord::Type::diminished ? 3 : 4));
            const auto fifth = pcOf (c.root + (c.type == Chord::Type::diminished ? 6 : c.type == Chord::Type::augmented ? 8 : 7));
            if (p.thirdTargets)
                return nearestOf ({ third }, around, low, high);
            if (p.colourLandings && r.nextFloat() < 0.3f)
            {
                // (0.136.0) The chord's 2nd, 4th or 6th where the scale has it.
                std::vector<int> colours;
                for (const auto s : { 2, 5, 9 })
                    if (has (scaleAt (beat), pcOf (c.root + s)))
                        colours.push_back (pcOf (c.root + s));
                if (! colours.empty())
                    return nearestOf (colours, around, low, high);
            }
            if (p.ninthTargets && r.nextFloat() < 0.6f)
                return nearestOf ({ pcOf (c.root + 2) }, around, low, high);   // (0.135.0: the chord's ninth)
            if (p.commonTones)
            {
                // (0.135.0) A note this chord shares with the next, held over the change.
                const auto& here = chordAt (beat);
                const auto& next = chordAt (juce::jmin (total - 1.0e-3, here.end - origin + 1.0e-3));
                std::vector<int> shared;
                for (const auto pc : chordPcs (here.chord))
                    if (has (chordPcs (next.chord), pc))
                        shared.push_back (pc);
                if (! shared.empty())
                    return nearestOf (shared, around, low, high);
            }
            if (p.landThirdFifth)
                return nearestOf ({ third, fifth }, around, low, high);
            const auto pick = r.nextFloat();
            return nearestOf (pick < 0.45f ? std::vector<int> { c.root } : pick < 0.75f ? std::vector<int> { fifth } : std::vector<int> { third },
                              around, low, high);
        };

        auto cursor = 0.0;
        auto phraseNo = 0;
        auto previousLand = -1;
        auto repeatedLast = false;
        auto calmUntil = -1.0;
        auto lastLanding = -1;   // (the index of the last held note: it rings until the next phrase)
        size_t waveIndex = 0;
        auto burstCount = 0;
        const auto ringOn = [&] (double until)
        {
            if (lastLanding >= 0 && lastLanding < (int) notes.size())
            {
                auto& n = notes[(size_t) lastLanding];
                n.length = juce::jmax (n.length, until - n.beat - 0.02);
            }
        };
        // The opening: a held low note (where the style starts so).
        if (p.openHeld)
        {
            const auto hold = juce::jmin (total, beatsPerBar * (bars >= 8 ? 2.0 : 1.0)) - 0.25;
            addNote (notes, 0.0, hold, nearestOf ({ chordAt (0.0).chord.root }, (double) low + 2.0, low, high), velocityAt (0.0f, true));
            lastLanding = (int) notes.size() - 1;
            cursor = hold;
        }
        // (0.133.0) In on the downbeat with a high harmonic (the chord's root or fifth) held up to three beats,
        // scooped up into with the whammy from a fifth under.
        // (0.134.0) Four bars of held notes (from beat 2 to the bar's end, the band's beat 1 left alone) on the key's
        // root and its flat five in turn, each bar a tritone higher; sixteenths alternating the two on beat 1.
        if (p.tritoneOpening && bars >= 8)
        {
            const auto& first = chordAt (0.0);
            const auto tonic = first.key.minor ? first.key.pitchClass() : pcOf (first.key.pitchClass() + 9);
            const auto bottom = nearestOf ({ tonic }, (double) low + 5.0, low, juce::jmax (low, high - 18));
            for (auto b = 0; b < 4; ++b)
            {
                const auto o = b * beatsPerBar;
                const auto held = juce::jlimit (low, high, bottom + 6 * b);
                if (b > 0)
                    for (auto j = 0; j < 4; ++j)
                        addNote (notes, o + j * 0.25, 0.24, juce::jlimit (low, high, j % 2 == 0 ? held - 6 : held), velocityAt (0.3f, j == 0));
                addNote (notes, o + 1.0, beatsPerBar - 1.02, held, velocityAt (0.3f, true));
                notes.back().effect = LineNote::Effect::vibrato;
                notes.back().amount = p.vibrato;
            }
            burstSpans.push_back ({ 0.0, 4.0 * beatsPerBar });   // (the stair as written: no bends or squeals added)
            lastLanding = (int) notes.size() - 1;
            cursor = 4.0 * beatsPerBar;
        }
        // (0.134.0) The first half one long note a chord, each coming in an eighth before the bar line (tied over it),
        // raked into with two chord tones under it where the instrument plays such short notes.
        if (p.heldChordOpening && bars >= 4)
        {
            const auto upto = juce::jmax (2, bars / 2);
            auto line = centreAt (0.0) + 2.0;
            for (auto b = 0; b < upto; ++b)
            {
                const auto at = b == 0 ? 0.0 : b * beatsPerBar - 0.5;
                const auto& c = chordAt (b * beatsPerBar).chord;
                const auto third = pcOf (c.root + (c.type == Chord::Type::minor || c.type == Chord::Type::diminished ? 3 : 4));
                const auto pitch = nearestOf ({ third, pcOf (c.root) }, line, low + 9, high);
                line = pitch;
                if (b > 0 && shortestStep <= 0.1)
                    for (auto j = 2; j >= 1; --j)
                        addNote (notes, at - j / 24.0, 1.0 / 24.0, nearestOf (chordTones (b * beatsPerBar), (double) pitch - 4.0 * j, low, pitch - 1),
                                 velocityAt (0.3f, false));
                addNote (notes, at, (b + 1) * beatsPerBar - 0.5 - at - 0.02, pitch, velocityAt (0.3f, true));
                lastLanding = (int) notes.size() - 1;
            }
            cursor = upto * beatsPerBar - 0.5;
        }
        if (p.screamEntry && ! p.openHeld)
        {
            const auto hold = juce::jmin (total * 0.25, juce::jmin (3.0, beatsPerBar - 1.0));
            if (hold >= 1.0)
            {
                const auto& c = chordAt (0.0).chord;
                addNote (notes, 0.0, hold - 0.02, nearestOf ({ c.root, pcOf (c.root + 7) }, (double) high - 5.0, low, high), velocityAt (0.5f, true));
                notes.back().technique = LineNote::Technique::harmonic;
                notes.back().effect = LineNote::Effect::scoop;
                notes.back().amount = 7.0f;
                lastLanding = (int) notes.size() - 1;
                cursor = hold;
            }
        }
        const auto lickBars = p.lickTwice && bars >= 6 ? 4 : 0;
        // (0.128.0) The last note held long: the phrases stop that much before the end and the last landing rings on.
        const auto endHold = p.longEnds && lickBars == 0 && ! p.walkDown
                           ? (bars >= 16 ? 6.0 + 2.0 * r.nextDouble() : bars >= 8 ? 4.0 : 0.0) : 0.0;
        const auto phrasesEnd = total - lickBars * beatsPerBar - endHold;
        // (0.135.0) The styles that write (part of) their solo their own way. An opening writer leaves the phrase plan
        // to carry on after it; a whole writer leaves it nothing; the gear-shift stream leaves it the first half.
        auto loopEnd = phrasesEnd;
        const auto keyTonic = [&] (double beat)
        {
            const auto& span = chordAt (beat);
            return span.key.minor ? span.key.pitchClass() : pcOf (span.key.pitchClass() + 9);
        };
        const auto clear = [&] (double from)   // (whatever rang on stops where a written passage starts)
        {
            ringOn (from);
            for (auto& n : notes)
                if (n.beat < from - 1.0e-9)
                    n.length = juce::jmin (n.length, juce::jmax (0.05, from - n.beat - 0.02));
        };
        const auto heldAt = [&] (double at, double length, int pitch, float t)
        {
            addNote (notes, at, length, juce::jlimit (low, high, pitch), velocityAt (t, true));
            lastLanding = (int) notes.size() - 1;
        };
        std::vector<std::pair<int, bool>> endStack;   // (0.207.0: offsets from the last note rung with it, harmony or not)
        switch (p.writer)
        {
            case Writer::none:
            case Writer::gearStream:
                break;
            case Writer::fixedHead:
            {
                // Every other bar the same head; the bar after it a new answer each time (a line, double stops in
                // eighths, a chromatic climb into a bend).
                const auto box = poolOf (scaleAt (0.0), low, high);
                const auto rootNote = nearestOf ({ keyTonic (0.0) }, centreAt (0.0) + 7.0, low + 9, high - 3);
                const auto ri = nearestIndex (box, rootNote);
                const auto g = gridFor (0.25);
                const auto heldLength = juce::jmin (1.5, beatsPerBar * 0.375);
                const auto fallTo = beatsPerBar - heldLength;
                std::vector<LineNote> head;
                {
                    LineNote n;
                    n.beat = 0.0; n.length = 0.98; n.pitch = rootNote - 2;
                    n.velocity = GuitarVelocity::of (velocityAt (0.4f, true));
                    n.effect = LineNote::Effect::bend; n.amount = 2.0f;
                    head.push_back (n);
                    auto at = ri + 1;
                    for (auto x = 1.0; x + g <= fallTo + 1.0e-9; x += g)
                    {
                        at = juce::jmax (0, at - 1);
                        LineNote m;
                        m.beat = x; m.length = g; m.pitch = box[(size_t) at];
                        m.velocity = GuitarVelocity::of (velocityAt (0.4f, false));
                        head.push_back (m);
                    }
                    LineNote held;
                    held.beat = fallTo; held.length = heldLength; held.pitch = juce::jmax (low, rootNote - 12);
                    held.velocity = GuitarVelocity::of (velocityAt (0.4f, true));
                    held.effect = LineNote::Effect::vibrato; held.amount = p.vibrato;
                    head.push_back (held);
                }
                auto round = 0;
                for (auto bar = 0; bar * beatsPerBar < phrasesEnd - 1.0 - 1.0e-9; ++bar)
                {
                    const auto o = bar * beatsPerBar;
                    const auto t = (float) (o / total);
                    if (bar % 2 == 0 || bars < 2)
                    {
                        for (auto n : head)
                        {
                            n.beat += o;
                            notes.push_back (n);
                        }
                        lastLanding = (int) notes.size() - 1;
                        burstSpans.push_back ({ o, o + beatsPerBar });
                        continue;
                    }
                    const auto kind = round++ % 3;
                    const auto land = landingPitch (o + fallTo, (double) rootNote - 3.0);
                    if (kind == 0)
                    {
                        auto at = nearestIndex (box, rootNote - 5.0 + r.nextInt (4));
                        const auto beats = rhythmOf (6 + r.nextInt (3), fallTo, g, r, true);
                        for (const auto x : beats)
                        {
                            at = juce::jlimit (0, (int) box.size() - 1, at + (r.nextFloat() < 0.6f ? 1 : -1));
                            addNote (notes, o + x, g, box[(size_t) at], velocityAt (t, false));
                        }
                    }
                    else if (kind == 1)
                    {
                        auto at = nearestIndex (box, rootNote - 2.0);
                        for (auto x = 0.0; x + 0.5 <= fallTo + 1.0e-9; x += 0.5)
                        {
                            const auto upper = box[(size_t) at];
                            addNote (notes, o + x, 0.48, upper, velocityAt (t, true));
                            addNote (notes, o + x, 0.48, upper - (inScale (upper - 4, o + x) ? 4 : 3), velocityAt (t, false));
                            at = juce::jlimit (1, (int) box.size() - 1, at + (r.nextBool() ? -1 : 1));
                        }
                    }
                    else
                    {
                        const auto target = aimAt (o + fallTo, (double) rootNote - 3.0);
                        const auto from = juce::jmax (0.0, fallTo - 5.0 * g);
                        auto k = 0;
                        for (auto x = from; x + g <= fallTo + 1.0e-9; x += g, ++k)
                            addNote (notes, o + x, g, juce::jlimit (low, high, target - 2 - (5 - k)), velocityAt (t, k == 0));
                        heldAt (o + fallTo, heldLength - 0.02, target - 2, t);
                        notes.back().effect = LineNote::Effect::bend;
                        notes.back().amount = 2.0f;
                        burstSpans.push_back ({ o, o + beatsPerBar });
                        ++phraseNo;
                        continue;
                    }
                    heldAt (o + fallTo, heldLength - 0.02, land, t);
                    ++phraseNo;
                }
                cursor = loopEnd;
                break;
            }
            case Writer::callOpening:
            {
                // A call of three quarter-note bends (the third held), answered in sixteenths into a held note; then the
                // call and its answer again, exactly.
                if (bars < 2 || beatsPerBar < 3.0)
                    break;
                const auto target = aimAt (0.0, centreAt (0.0) + 3.0);
                const auto g = gridFor (0.25);
                const auto start = notes.size();
                for (auto b = 0; b < 3; ++b)
                {
                    addNote (notes, b, b == 2 ? beatsPerBar - 2.02 : 0.96, target - 2, velocityAt (0.3f, true));
                    notes.back().effect = LineNote::Effect::bend;
                    notes.back().amount = 2.0f;
                }
                const auto answer = beatsPerBar;
                const auto box = poolOf (scaleAt (answer), low, high);
                auto at = nearestIndex (box, target);
                for (auto x = answer; x + g <= answer + 2.0 + 1.0e-9; x += g)
                {
                    at = juce::jmax (0, at - (r.nextFloat() < 0.75f ? 1 : -1));
                    addNote (notes, x, g, box[(size_t) juce::jmin ((int) box.size() - 1, at)], velocityAt (0.3f, false));
                }
                heldAt (answer + 2.0, beatsPerBar - 2.02, landingPitch (answer + 2.0, (double) box[(size_t) juce::jmin ((int) box.size() - 1, at)]), 0.3f);
                const auto end = notes.size();
                auto writtenTo = 2.0 * beatsPerBar;
                if (bars >= 6)
                {
                    for (auto i = start; i < end; ++i)
                    {
                        auto n = notes[i];
                        n.beat += 2.0 * beatsPerBar;
                        notes.push_back (n);
                    }
                    lastLanding = (int) notes.size() - 1;
                    writtenTo = 4.0 * beatsPerBar;
                }
                burstSpans.push_back ({ 0.0, writtenTo });
                phraseNo += 2;
                cursor = writtenTo;
                break;
            }
            case Writer::preBendOpening:
            {
                // Held minor-third pre-bends shaken wide (written as they sound), the first two and a half bars.
                if (bars < 4)
                    break;
                const auto until = beatsPerBar * 2.5;
                auto x = 0.0;
                auto around = centreAt (0.0) + 5.0;
                while (x < until - 1.0e-9)
                {
                    const auto length = juce::jmin (until - x, 3.0 + 0.5 * r.nextInt (2));
                    const auto pitch = aimAt (x, around);
                    heldAt (x, length - 0.02, pitch, 0.2f);
                    notes.back().effect = LineNote::Effect::wobble;
                    notes.back().amount = 1.2f;
                    around = pitch - 2.0;
                    x += length;
                    ++phraseNo;
                }
                burstSpans.push_back ({ 0.0, until });
                cursor = until;
                break;
            }
            case Writer::pickedHymn:
            {
                // A singable theme (a note a beat, each picked four times, the last held) stated three times, the
                // last in octaves; between, octaves bent together and struck on the beat, then triplets (in the
                // middle gap a looped thirty-second cell instead), into a held note.
                const auto g = gridFor (0.25);
                const auto box = poolOf (scaleAt (0.0), low, high);
                auto at = nearestIndex (box, centreAt (0.0) + 2.0);
                const auto melodyNotes = 9;
                std::vector<int> theme;
                for (auto i = 0; i < melodyNotes; ++i)
                {
                    theme.push_back (box[(size_t) at]);
                    const auto rising = i < melodyNotes / 2;
                    at = juce::jlimit (1, (int) box.size() - 2, at + (r.nextFloat() < 0.8f ? (rising ? 1 : -1) : (rising ? -1 : 1)));
                }
                const auto themeLength = (double) melodyNotes + 2.0;
                std::vector<double> starts;
                for (const auto share : { 0.0, 0.35, 0.72 })
                {
                    auto o = std::floor (share * bars + 1.0e-6) * beatsPerBar;
                    if (! starts.empty())   // (in a short solo, as soon after the last as there's a bar's room)
                        o = juce::jmax (o, std::ceil ((starts.back() + themeLength + 1.0) / beatsPerBar - 1.0e-6) * beatsPerBar);
                    if (o + themeLength <= phrasesEnd + 1.0e-6)
                        starts.push_back (o);
                }
                for (size_t s = 0; s < starts.size(); ++s)
                {
                    const auto o = starts[s];
                    const auto octaves = s == 2;
                    clear (o);
                    for (auto i = 0; i < melodyNotes; ++i)
                        for (auto x = 0.0; x < 1.0 - 1.0e-9; x += g)
                        {
                            addNote (notes, o + i + x, g, theme[(size_t) i], velocityAt (0.5f, x < 1.0e-9));
                            if (octaves && theme[(size_t) i] + 12 <= high)
                            {
                                auto up = notes.back();
                                up.pitch += 12;
                                up.harmony = true;
                                notes.push_back (up);
                            }
                        }
                    const auto endNote = nearestOf (chordTones (o + melodyNotes), (double) theme.back(), low, high);
                    heldAt (o + melodyNotes, 1.98, endNote, 0.5f);
                    burstSpans.push_back ({ o, o + melodyNotes });
                    ++phraseNo;
                    // The gap after it.
                    const auto next = s + 1 < starts.size() ? starts[s + 1] : phrasesEnd;
                    auto x = o + themeLength;
                    if (next - x < 3.0)
                        continue;
                    const auto t = (float) (x / total);
                    const auto gapFrom = x;
                    auto bentAt = nearestIndex (box, (double) endNote);
                    for (auto i = 0; i < 4 && x + 1.0 <= next - 2.0 + 1.0e-9; ++i, x += 1.0)
                    {
                        const auto pitch = box[(size_t) bentAt];
                        for (const auto o12 : { 0, 12 })
                            if (pitch + o12 <= high && pitch - 2 >= low)
                            {
                                addNote (notes, x, 0.96, pitch - 2 + o12, velocityAt (t, true));
                                notes.back().effect = LineNote::Effect::bend;
                                notes.back().amount = 2.0f;
                            }
                        bentAt = juce::jlimit (1, (int) box.size() - 1, bentAt + (r.nextBool() ? 1 : -1));
                    }
                    if (s == 1)
                    {
                        const auto lg = runGrid (0.125);
                        const auto base = juce::jlimit (0, juce::jmax (0, (int) box.size() - 3), bentAt);
                        auto k = 0;
                        for (; x + lg <= juce::jmin (next - 2.0, x + beatsPerBar) + 1.0e-9; x += lg, ++k)
                            addNote (notes, x, lg, box[(size_t) (base + 2 - k % 3)], velocityAt (t, k % 3 == 0));
                    }
                    else
                    {
                        const auto tg = gridFor (1.0 / 3.0);
                        auto tAt = bentAt;
                        for (auto i = 0; i < 9 && x + tg <= next - 2.0 + 1.0e-9; ++i, x += tg)
                        {
                            tAt = juce::jmax (0, tAt - 1);
                            addNote (notes, x, tg, box[(size_t) tAt], velocityAt (t, i % 3 == 0));
                        }
                    }
                    burstSpans.push_back ({ gapFrom, x });
                    heldAt (x, next - x - 0.02, landingPitch (x, centreAt (x)), t);
                    ++phraseNo;
                }
                cursor = loopEnd;
                break;
            }
            case Writer::oneTrick:
            {
                // A slow first half (a two-bar statement of held notes, again an octave up, then new pitches in its
                // rhythm), then one trick a block: a shaken trill, a run to the bottom, a tremolo-picked climb.
                const auto scaleBy = beatsPerBar / 4.0;
                const std::pair<double, double> rhythm[] = { { 0.0, 1.5 }, { 1.5, 0.5 }, { 2.0, 2.0 }, { 4.0, 1.0 }, { 5.0, 1.0 }, { 6.0, 2.0 } };
                const auto half = juce::jmax (2, bars / 2) * beatsPerBar;
                std::vector<int> statement;
                auto around = centreAt (0.0);
                for (const auto& [x, length] : rhythm)
                {
                    const auto pitch = length >= 1.5 ? landingPitch (x * scaleBy, around) : snapToScale ((int) around + 2, x * scaleBy);
                    statement.push_back (pitch);
                    around = pitch;
                }
                for (auto o = 0.0, k = 0.0; o + 2.0 * beatsPerBar <= juce::jmin (half, phrasesEnd) + 1.0e-6; o += 2.0 * beatsPerBar, k += 1.0)
                {
                    for (size_t i = 0; i < 6; ++i)
                    {
                        auto pitch = statement[i];
                        if (k == 1.0 && pitch + 12 <= high)
                            pitch += 12;   // (the statement again, an octave up)
                        else if (k >= 2.0)
                            pitch = rhythm[i].second >= 1.5 ? landingPitch (o + rhythm[i].first * scaleBy, centreAt (o) + 2.0)
                                                            : snapToScale (pitch + (r.nextBool() ? 2 : -2), o + rhythm[i].first * scaleBy);
                        heldAt (o + rhythm[i].first * scaleBy, rhythm[i].second * scaleBy - 0.02, pitch, (float) (o / total));
                        if (k == 1.0)
                            copied.insert (std::lround (notes.back().beat * 960.0));
                    }
                    ++phraseNo;
                }
                if (half >= phrasesEnd - beatsPerBar)
                {
                    cursor = loopEnd;
                    break;
                }
                const auto block = bars >= 16 ? 2.0 * beatsPerBar : beatsPerBar;
                auto x = half;
                const auto g = gridFor (0.25);
                const auto box = poolOf (scaleAt (x), low, high);
                // A trill shaken a whole step.
                {
                    const auto from = x;
                    auto at = nearestIndex (box, centreAt (x) + 3.0);
                    const auto lower = box[(size_t) at];
                    for (auto k = 0; x + g <= from + block + 1.0e-9; x += g, ++k)
                        addNote (notes, x, g, k % 2 == 0 ? lower : juce::jmin (high, lower + 2), velocityAt ((float) (x / total), k % 4 == 0));
                    burstSpans.push_back ({ from, x });
                }
                // A run down to the bottom.
                if (x + block <= phrasesEnd - 1.0)
                {
                    const auto from = x;
                    auto at = nearestIndex (box, centreAt (x) + 5.0);
                    for (; x + g <= from + block + 1.0e-9; x += g)
                    {
                        addNote (notes, x, g, box[(size_t) at], velocityAt ((float) (x / total), false));
                        at = at > 0 ? at - 1 : nearestIndex (box, centreAt (x));
                    }
                    burstSpans.push_back ({ from, x });
                }
                // The tremolo climb to the peak.
                if (x < phrasesEnd - 2.0)
                {
                    const auto saved = p.burst;
                    p.burst = Burst::tremoloClimb;
                    const auto landing = phrasesEnd - 1.0;
                    writeBurst (x, landing, centreAt (x), (float) (x / total), 0, true);
                    p.burst = saved;
                    heldAt (landing, phrasesEnd - landing - 0.02, nearestOf (chordTones (landing), (double) high - 5.0, low, high), (float) (landing / total));
                }
                cursor = loopEnd;
                break;
            }
            case Writer::steppingCalls:
            {
                // Bent calls on beats two and four, each a scale step lower (on a chord note); a trill on a minor
                // third getting faster; the calls again an octave lower; round again, lower each time.
                const auto callBars = juce::jmax (1, juce::jmin (2 + r.nextInt (3), bars / 4));
                auto around = centreAt (0.0) + 4.0 + r.nextInt (6);
                auto x = 0.0;
                while (x < phrasesEnd - beatsPerBar + 1.0e-6)
                {
                    const auto box = poolOf (scaleAt (x), low, high);
                    auto at = nearestIndex (box, around);
                    const auto calls = [&] (double from, int bars, int octave)
                    {
                        for (auto b = 0; b < bars && from + (b + 1) * beatsPerBar <= phrasesEnd + 1.0e-6; ++b)
                            for (auto beat = 1.0; beat < beatsPerBar - 1.0e-6; beat += 2.0)
                            {
                                const auto when = from + b * beatsPerBar + beat;
                                const auto stepped = box[(size_t) juce::jlimit (0, (int) box.size() - 1, at)];
                                const auto tones = chordTones (when);
                                auto pitch = stepped + octave;
                                for (auto d = 0; d < 3 && ! has (tones, pcOf (pitch)); ++d)
                                    --pitch;   // (onto a chord note at or under the step)
                                if (! has (tones, pcOf (pitch)))
                                    pitch = stepped + octave;
                                pitch = juce::jlimit (low + 2, high, pitch);
                                heldAt (when, juce::jmin (1.8, from + bars * beatsPerBar - when - 0.02), pitch - 2, (float) (when / total));
                                notes.back().effect = LineNote::Effect::bend;
                                notes.back().amount = 2.0f;
                                burstSpans.push_back ({ when, when + 0.01 });   // (bent as written)
                                at = juce::jmax (1, at - 1);
                                ++phraseNo;
                            }
                    };
                    calls (x, callBars, 0);
                    x += callBars * beatsPerBar;
                    if (x >= phrasesEnd - beatsPerBar)
                        break;
                    // The trill on a minor third, faster each beat: eighths, triplets, sixteenths.
                    {
                        const auto from = x;
                        const auto lowerNote = box[(size_t) juce::jlimit (0, (int) box.size() - 1, at)];
                        const auto until = juce::jmin (phrasesEnd - beatsPerBar, from + beatsPerBar * 2.0);
                        auto k = 0;
                        while (x < until - 1.0e-9)
                        {
                            const auto beat = (int) std::floor ((x - from) / juce::jmax (1.0, (until - from) / 3.0) + 1.0e-6);
                            const auto g = gridFor (beat == 0 ? 0.5 : beat == 1 ? 1.0 / 3.0 : 0.25);
                            if (x + g > until + 1.0e-9)
                                break;
                            addNote (notes, x, g, k % 2 == 0 ? lowerNote : juce::jmin (high, lowerNote + 3), velocityAt ((float) (x / total), k % 2 == 0));
                            x += g;
                            ++k;
                        }
                        burstSpans.push_back ({ from, x });
                        x = from + std::ceil ((x - from) / beatsPerBar - 1.0e-6) * beatsPerBar;
                    }
                    // The calls again an octave lower.
                    const auto lowBars = juce::jmax (1, callBars / 2);
                    at = nearestIndex (box, around);
                    calls (x, lowBars, box[(size_t) at] - 12 >= low + 2 ? -12 : 0);
                    x += lowBars * beatsPerBar;
                    around -= 3.0;   // (lower each time round)
                    if (around < low + 8.0)
                        around = centreAt (x) + 6.0;
                }
                cursor = loopEnd;
                break;
            }
            case Writer::vampFlow:
            {
                // (0.136.0) Two bars of sixteenth runs by step (a half step passing between scale notes a whole step
                // apart now and then), then a bar held on a note that rubs, a half step under a chord note (the major
                // seventh under the root, the minor third under a major chord's third, the sharp four under the
                // fifth), bent up into it; round again.
                const auto g = gridFor (0.25);
                auto at = 0.0;
                auto cur = snapToScale ((int) centreAt (0.0), 0.0);
                auto dir = 1;
                while (at < phrasesEnd - beatsPerBar * 0.5)
                {
                    const auto runEnd = juce::jmin (phrasesEnd - 1.0, at + 2.0 * beatsPerBar);
                    for (auto x = at; x + g <= runEnd + 1.0e-9; x += g)
                    {
                        addNote (notes, x, g, juce::jlimit (low, high, cur), velocityAt ((float) (x / total), std::abs (x - std::round (x)) < 1.0e-6));
                        const auto here = poolOf (scaleAt (x + g), low, high);
                        auto next = here[(size_t) juce::jlimit (0, (int) here.size() - 1, nearestIndex (here, cur) + dir)];
                        if (std::abs (next - cur) == 2 && r.nextFloat() < 0.35f)
                            next = cur + dir;   // (the half step between)
                        if (r.nextFloat() < 0.15f)
                            dir = -dir;
                        if (next >= high - 3) dir = -1;
                        if (next <= low + 3) dir = 1;
                        cur = next;
                    }
                    burstSpans.push_back ({ at, runEnd });
                    if (runEnd >= phrasesEnd - 1.0 - 1.0e-6)
                    {
                        heldAt (runEnd, phrasesEnd - runEnd - 0.02, nearestOf (chordTones (runEnd), (double) cur, low, high), (float) (runEnd / total));
                        break;
                    }
                    const auto x = runEnd;
                    const auto holdEnd = juce::jmin (phrasesEnd, x + beatsPerBar);
                    const auto& ch = chordAt (x).chord;
                    const auto major = ch.type == Chord::Type::major;
                    const auto pick = r.nextInt (major ? 3 : 2);
                    const auto targetPc = pick == 0 ? pcOf (ch.root) : pick == 1 ? pcOf (ch.root + 7) : pcOf (ch.root + 4);
                    const auto target = nearestOf ({ targetPc }, (double) cur, low + 1, high);
                    heldAt (x, holdEnd - x - 0.02, target - 1, (float) (x / total));
                    notes.back().effect = LineNote::Effect::bend;
                    notes.back().amount = 1.0f;
                    burstSpans.push_back ({ x, x + 0.01 });
                    ++phraseNo;
                    cur = target;
                    at = holdEnd;
                }
                cursor = loopEnd;
                break;
            }
            case Writer::barOstinato:
            {
                // A bar-long figure of fourths and fifths in steady sixteenths, accents in threes and twos, a two-note
                // pickup marking the bar's end, played four bars (two in a short solo), then the phrase plan.
                const auto ostBars = bars >= 8 ? 4 : bars >= 4 ? 2 : 0;
                if (ostBars == 0)
                    break;
                const auto g = gridFor (0.25);
                const auto rootNote = nearestOf ({ chordAt (0.0).chord.root }, (double) low + 7.0, low, high - 14);
                const int groupOf3[] = { 0, 7, 12 }, groupOf2[] = { 5, 7 };
                const auto steps = (int) std::floor (beatsPerBar / g + 1.0e-6);
                for (auto b = 0; b < ostBars; ++b)
                {
                    const auto o = b * beatsPerBar;
                    auto k = 0;
                    while (k < steps)
                    {
                        const auto pickup = k >= steps - 2;
                        const auto inHalf = k % 8;
                        const auto in3 = inHalf < 6;
                        const auto j = in3 ? inHalf % 3 : inHalf - 6;
                        const auto pitch = pickup ? rootNote + (k == steps - 2 ? 10 : 12) : rootNote + (in3 ? groupOf3[j] : groupOf2[j]);
                        addNote (notes, o + k * g, g, juce::jlimit (low, high, pitch), velocityAt (0.4f, (in3 && j == 0) || (! in3 && j == 0)));
                        ++k;
                    }
                }
                burstSpans.push_back ({ 0.0, ostBars * beatsPerBar });
                cursor = ostBars * beatsPerBar;
                lastLanding = -1;
                break;
            }
            // (0.162.0) The round-four songs' solos (shapes only): each writes the whole solo, its own bends and
            // vibrato (the expression pass leaves it alone), ending on one long note.
            case Writer::threesBlocks:
            case Writer::riffTalk:
            case Writer::riffDoubleStop:
            case Writer::tremoloTalk:
            case Writer::stutterBreak:
            case Writer::twinThirds:
            case Writer::swayingThirds:
            case Writer::stillCell:
            {
                const auto g = gridFor (0.25);
                const auto take = (variationSeed + variationSeed / 4) % 4;   // (each take its own shapes)
                const auto lift = (variationSeed / 4) % 3 - 1;  // (and its register, a little up or down)
                const auto onBeat = [] (double x) { return std::abs (x - std::round (x)) < 1.0e-6; };
                const auto clampPool = [] (const std::vector<int>& pool, int i) { return pool[(size_t) juce::jlimit (0, (int) pool.size() - 1, i)]; };
                const auto stepIn = [&clampPool] (const std::vector<int>& pool, int pitch, int steps)
                {
                    return pool.empty() ? pitch : clampPool (pool, nearestIndex (pool, pitch) + steps);
                };
                // The key's minor blues (its minor tonic: a major key's relative minor), with the b5 and ninth where asked.
                const auto bluesOf = [&] (double x, bool flatFive, bool ninth)
                {
                    const auto t = keyTonic (x);
                    std::vector<int> pcs;
                    for (const auto s : { 0, 3, 5, 7, 10 })
                        pcs.push_back (pcOf (t + s));
                    if (flatFive) pcs.push_back (pcOf (t + 6));
                    if (ninth) pcs.push_back (pcOf (t + 2));
                    return poolOf (pcs, low, high);
                };
                // The key's own scale (major with a b7 in a major key, natural minor in a minor one).
                const auto keyScaleOf = [&] (double x)
                {
                    const auto& k = chordAt (x).key;
                    std::vector<int> pcs;
                    for (const auto s : k.minor ? std::vector<int> { 0, 2, 3, 5, 7, 8, 10 } : std::vector<int> { 0, 2, 4, 5, 7, 9, 10 })
                        pcs.push_back (pcOf (k.pitchClass() + s));
                    return poolOf (pcs, low, high);
                };
                const auto put = [&] (double at, double length, int pitch, float t, bool accent,
                                      LineNote::Effect effect, float amount, bool harmony)
                {
                    if (at < -1.0e-9 || at >= total - 1.0e-6)
                        return;
                    addNote (notes, at, juce::jmin (length, total - at), juce::jlimit (low, high, pitch), velocityAt (t, accent));
                    notes.back().effect = effect;
                    notes.back().amount = amount;
                    notes.back().harmony = harmony;
                };
                const auto plain = [&] (double at, double length, int pitch, float t, bool accent)
                {
                    put (at, length, pitch, t, accent, LineNote::Effect::none, 0.0f, false);
                };
                const auto ghost = [&] (double at, double length, int pitch)
                {
                    if (at < -1.0e-9 || at >= total - 1.0e-6)
                        return;
                    addNote (notes, at, length, juce::jlimit (low, high, pitch), vel.muteLoose);
                };
                const auto tAt = [&] (double x) { return (float) (x / juce::jmax (1.0e-6, total)); };
                const auto roundBeats = cycle > beatsPerBar - 1.0e-6 && cycle < total - 1.0e-6 ? cycle : 4.0 * beatsPerBar;
                const auto hold = juce::jmin (beatsPerBar, 4.0);
                auto endAt = juce::jmax (0.0, total - hold);    // (where the last long note starts)
                auto endPitch = nearestOf ({ keyTonic (endAt) }, centreAt (endAt), low, high);

                if (p.writer == Writer::threesBlocks)
                {
                    // One device a two-bar block, repeated exactly inside it: dotted quarters, dotted-eighth double
                    // stops, one note picked in sixteenths, a three-note cell looped across the beat (the fast one late).
                    const auto blockBeats = 2.0 * beatsPerBar;
                    const auto blocks = juce::jmax (1, (int) std::ceil (endAt / blockBeats - 1.0e-6));
                    for (auto b = 0; b < blocks; ++b)
                    {
                        const auto from = b * blockBeats, to = juce::jmin (endAt, from + blockBeats);
                        if (to <= from + 0.5)
                            break;
                        const auto f = (float) b / (float) blocks;
                        const auto t = tAt (from);
                        const auto pool = bluesOf (from, false, true);
                        const auto lift0 = lift;
                        const auto lift = f < 0.42f ? f / 0.42f : 1.0f - 0.6f * (f - 0.42f) / 0.58f;   // (the top at about 42%)
                        const auto centre = (int) std::round ((double) low + 7.0 + 12.0 * lift) + 2 * lift0;
                        const auto device = blocks == 1 ? 3 : blocks == 2 ? (b == 0 ? 0 : 3)
                                          : f < 0.25f ? 0 : f < 0.45f ? 1 : f < 0.62f ? 2 : 3;
                        if (device == 0)
                        {
                            const int cells[4][3] = { { 0, 1, -1 }, { 0, -1, 1 }, { 1, 0, -1 }, { 0, 2, 1 } };
                            const auto& cell = cells[take];
                            auto k = 0;
                            for (auto x = from; x + 1.5 <= to + 1.0e-9; x += 1.5, ++k)
                                plain (x, 1.46, stepIn (pool, centre, cell[k % 3]), t, k % 3 == 0);
                        }
                        else if (device == 1)
                        {
                            auto k = 0;
                            for (auto x = from; x + 0.75 <= to + 1.0e-9; x += 0.75, ++k)
                            {
                                const auto top = stepIn (pool, centre, k % 4 == 3 ? 1 : 0);
                                plain (x, 0.72, top, t, k % 4 == 0);
                                plain (x, 0.72, stepIn (pool, top, -2), t, false);   // (a third or fourth under)
                            }
                        }
                        else if (device == 2)
                        {
                            const auto note = stepIn (pool, centre, 0);
                            const auto mid = juce::jmin (to, from + beatsPerBar);
                            for (auto x = from; x + g <= mid + 1.0e-9; x += g)
                                plain (x, g, note, t, onBeat (x));
                            if (to - mid >= 0.5)
                                put (mid, to - mid - 0.02, stepIn (pool, note, 1), t, true, LineNote::Effect::vibrato, p.vibrato, false);
                        }
                        else
                        {
                            const auto top = stepIn (pool, centre + 3, 0);
                            const int cells[4][3] = { { 0, -1, -2 }, { 0, -2, -1 }, { -2, -1, 0 }, { 0, -1, 1 } };
                            const auto& cell = cells[take];
                            auto k = 0;
                            for (auto x = from; x + g <= to + 1.0e-9; x += g, ++k)
                                plain (x, g, stepIn (pool, top, cell[k % 3]), t, k % 3 == 0);
                        }
                    }
                }
                else if (p.writer == Writer::riffTalk)
                {
                    // A call, answered by fourth dyads and muted ghost hits in the riff's rhythm, twice (the second
                    // call's top a step higher); held whole-step bends and a two-note shake; an off-beat theme to the end.
                    const auto pool = bluesOf (0.0, false, false);
                    const auto root = nearestOf ({ keyTonic (0.0) }, (double) low + 2.0, low, high);
                    const auto lastBar = juce::jmax (1, (int) std::floor (endAt / beatsPerBar + 1.0e-6));
                    const auto callBars = lastBar >= 8 ? 4 : lastBar >= 4 ? 2 : 1;
                    const auto bendBars = lastBar >= 8 ? juce::jmax (1, (lastBar - callBars) / 3) : lastBar >= 6 ? 1 : 0;
                    const char* answers[] = { "x-gx-gx-x-gxg-x-", "x-x-gx-gx-gx-x--", "xg-xg-x-xg-x-xg-", "x--x-gx-x-gx-g-x" };
                    const char* answer = answers[take];
                    for (auto b = 0; b < callBars; ++b)
                    {
                        const auto o = b * beatsPerBar;
                        const auto t = tAt (o);
                        if (b % 2 == 0)
                        {
                            const auto from = nearestIndex (pool, root + 9.0) + lift;
                            for (auto k = 0; k < 5; ++k)
                                plain (o + k * 0.5, 0.48, clampPool (pool, from + k), t, k == 0);
                            put (o + 2.5, beatsPerBar - 2.52, clampPool (pool, from + 5 + (b / 2) % 2), t, true,
                                 LineNote::Effect::vibrato, p.vibrato, false);
                        }
                        else
                            for (auto k = 0; k < 16 && o + k * g < o + beatsPerBar - 1.0e-9; ++k)
                            {
                                const auto x = o + k * g;
                                if (answer[k] == 'x')
                                {
                                    plain (x, g * 0.9, root + 17, t, true);
                                    plain (x, g * 0.9, root + 12, t, false);
                                }
                                else if (answer[k] == 'g')
                                    ghost (x, g * 0.5, root + 12);
                            }
                    }
                    auto at = callBars * beatsPerBar;
                    for (auto b = 0; b < bendBars && at < endAt - 1.0e-6; ++b, at += beatsPerBar)
                    {
                        const auto t = tAt (at);
                        const auto fourth = nearestOf ({ pcOf (keyTonic (at) + 5) }, (double) root + 17.0, low, high);
                        put (at, 1.98, fourth, t, true, LineNote::Effect::bend, 2.0f, false);
                        const auto other = stepIn (pool, fourth, -1);
                        for (auto x = at + 2.0, k = 0.0; x + g <= juce::jmin (endAt, at + beatsPerBar) + 1.0e-9; x += g, k += 1.0)
                            plain (x, g, std::fmod (k, 2.0) < 0.5 ? fourth : other, t, onBeat (x));
                    }
                    const int themes[4][7] = { { 0, 1, 2, 1, 0, -1, 0 }, { 0, -1, 0, 1, 2, 1, 0 }, { 2, 1, 0, 1, 0, -1, -2 }, { 0, 2, 1, 0, -1, 0, 1 } };
                    const auto& theme = themes[take];
                    const auto themeTop = nearestIndex (pool, root + 19.0) + lift;
                    auto k = 0;
                    for (; at < endAt - 1.0e-6; at += beatsPerBar)
                        for (auto q = 0; q < 4; ++q)
                        {
                            const auto x = at + q + 0.5;
                            if (x >= endAt - 0.5 || (k % 7 == 6 && q == 3))
                                continue;
                            plain (x, 0.96, clampPool (pool, themeTop + theme[k % 7]), tAt (x), q == 0);
                            ++k;
                        }
                }
                else if (p.writer == Writer::riffDoubleStop)
                {
                    // Four bars round: minor-third double stops in the riff's rhythm; a bend and release, then a unison
                    // bend held; the bent note struck twice and a fall in three-note cells; the double stops a step up.
                    const auto pool = bluesOf (0.0, false, false);
                    const auto tonic = nearestOf ({ keyTonic (0.0) }, (double) low + 9.0, low, high);
                    const char* riffs[] = { "x--x--x-x--x-x--", "x-x--x--x-x--x--", "x--x-x--x--x-xx-", "xx--x--x-x--x--x" };
                    const char* riff = riffs[take];
                    for (auto o = 0.0, b = 0.0; o < endAt - 1.0e-6; o += beatsPerBar, b += 1.0)
                    {
                        const auto t = tAt (o);
                        const auto kind = (int) b % 4;
                        if (kind == 0 || kind == 3)
                        {
                            const auto top = stepIn (pool, tonic + 3, (kind == 3 ? 1 : 0) + lift);
                            for (auto k = 0; k < 16 && o + k * g < juce::jmin (endAt, o + beatsPerBar) - 1.0e-9; ++k)
                                if (riff[k] == 'x')
                                {
                                    plain (o + k * g, g * 1.8, top, t, k == 0);
                                    plain (o + k * g, g * 1.8, top - 3, t, false);
                                }
                        }
                        else if (kind == 1)
                        {
                            const auto fourth = nearestOf ({ pcOf (keyTonic (o) + 5) }, (double) tonic + 5.0, low, high);
                            put (o, 0.48, fourth, t, true, LineNote::Effect::bend, 2.0f, false);
                            put (o + 0.5, 0.48, fourth, t, false, LineNote::Effect::release, 2.0f, false);
                            const auto room = juce::jmin (endAt, o + beatsPerBar) - (o + 1.0);
                            if (room >= 0.5)
                            {
                                put (o + 1.0, room - 0.02, fourth, t, true, LineNote::Effect::bend, 2.0f, false);
                                put (o + 1.0, room - 0.02, fourth + 2, t, false, LineNote::Effect::none, 0.0f, true);   // (the unison)
                            }
                        }
                        else
                        {
                            const auto fifth = nearestOf ({ pcOf (keyTonic (o) + 7) }, (double) tonic + 7.0, low, high);
                            plain (o, 0.9, fifth, t, true);
                            plain (o + 1.0, 0.9, fifth, t, true);
                            auto k = 0;
                            for (auto x = o + 2.0; x + g <= juce::jmin (endAt, o + beatsPerBar) + 1.0e-9; x += g, ++k)
                                plain (x, g, stepIn (pool, fifth, -(k / 3) - (k % 3)), t, k % 3 == 0);
                        }
                    }
                    endPitch = nearestOf ({ pcOf (keyTonic (endAt) + 3) }, (double) tonic + 3.0, low, high);
                }
                else if (p.writer == Writer::tremoloTalk)
                {
                    // Half A: tremolo on the tonic moving on a four-bar cycle (tonic, the b7 then the ninth, tonic, the
                    // b5 under), a held top note every fourth bar; half B: the talking line.
                    const auto lastBar = juce::jmax (1, (int) std::floor (endAt / beatsPerBar + 1.0e-6));
                    const auto halfBars = lastBar >= 4 ? (lastBar + 1) / 2 : 0;
                    const auto tonic = nearestOf ({ keyTonic (0.0) }, (double) low + 9.0, low, high);
                    const auto trem = [&] (double from, double to, int pitch)
                    {
                        if (to <= from + 0.1)
                            return;
                        if (shortestStep <= 0.13)
                        {
                            const auto gt = gridFor (bpm > 0.0 ? juce::jlimit (0.125, 0.25, bpm / 60.0 / 16.0) : 0.125);
                            auto k = 0;
                            for (auto x = from; x < to - 1.0e-9; x += gt, ++k)
                                addNote (notes, x, juce::jmin (gt, to - x), juce::jlimit (low, high, pitch), velocityAt (tAt (x), k % 4 == 0));
                        }
                        else
                        {
                            addNote (notes, from, to - from - 0.02, juce::jlimit (low, high, pitch), velocityAt (tAt (from), true));
                            notes.back().technique = LineNote::Technique::tremolo;
                        }
                    };
                    for (auto b = 0; b < halfBars; ++b)
                    {
                        const auto o = b * beatsPerBar, e = o + beatsPerBar;
                        switch (b % 4)
                        {
                            case 1: trem (o, o + beatsPerBar * 0.5, tonic - 2); trem (o + beatsPerBar * 0.5, e, tonic + 2); break;
                            case 3:
                                trem (o, e, tonic - 6);
                                plain (o, beatsPerBar - 0.02, tonic + 5, tAt (o), true);   // (the held top note)
                                break;
                            default: trem (o, e, tonic); break;
                        }
                    }
                    const auto hb = halfBars * beatsPerBar;
                    const auto talkLength = endAt - hb;
                    const auto line = [&] (double from, double to, int start, int target)
                    {
                        const auto pool = bluesOf (from, true, false);
                        auto idx = nearestIndex (pool, start);
                        const auto goal = nearestIndex (pool, target);
                        auto x = from;
                        auto dir = goal >= idx ? 1 : -1;
                        auto run = 0, k = 0;
                        while (x < to - g + 1.0e-9)
                        {
                            const auto left = to - x;
                            auto len = r.nextFloat() < 0.72f ? g : 2.0 * g;
                            const auto held = ++k % 6 == 0 && left >= 1.5;
                            if (held)
                                len = 0.75 + 0.25 * r.nextInt (4);
                            len = juce::jmin (len, left);
                            const auto pitch = clampPool (pool, idx);
                            if (held && r.nextFloat() < 0.4f && pitch - 2 >= low)
                                put (x, len - 0.02, pitch - 2, tAt (x), true, LineNote::Effect::bend, 2.0f, false);
                            else
                                plain (x, len - 0.02, pitch, tAt (x), onBeat (x));
                            x += len;
                            if (++run >= 1 + r.nextInt (3))
                            {
                                run = 0;
                                dir = idx < goal ? 1 : idx > goal ? -1 : -dir;
                                if (r.nextFloat() < 0.3f)
                                    dir = -dir;
                            }
                            idx = juce::jlimit (0, (int) pool.size() - 1, idx + dir);
                        }
                        return x;
                    };
                    const auto call = [&] (double at)   // (in on the push: the fourth bent a whole step, late)
                    {
                        const auto fourth = nearestOf ({ pcOf (keyTonic (at) + 5) }, (double) tonic + 5.0, low, high);
                        put (at, 0.98, fourth, tAt (at), true, LineNote::Effect::bend, 2.0f, false);
                        return at + 1.0;
                    };
                    if (talkLength >= 8.0)
                    {
                        const auto s1 = hb + 0.75;
                        const auto e1 = line (call (s1), s1 + juce::jmax (1.5, talkLength * 0.1), tonic + 5, tonic + 3);
                        const auto s2 = std::ceil ((e1 + 0.5) / beatsPerBar - 1.0e-6) * beatsPerBar + 0.75;
                        const auto e2 = line (call (s2), juce::jmin (endAt - 4.0, s2 + talkLength * 0.36), tonic + 5, tonic + 10);
                        const auto s3 = e2 + 0.75;
                        const auto top = nearestOf ({ keyTonic (s3) }, (double) tonic + 12.0, low, high);
                        auto x = s3;
                        if (endAt - s3 > 4.0)
                        {
                            const auto pool = bluesOf (s3, true, false);
                            auto idx = nearestIndex (pool, top);
                            for (; x + g <= juce::jmin (endAt - 2.5, s3 + juce::jmax (1.5, talkLength * 0.1)) + 1.0e-9; x += g)
                                plain (x, g, clampPool (pool, idx--), tAt (x), onBeat (x));
                        }
                        line (x + 0.5, endAt, (int) top - 5, (int) top + 3);
                    }
                    else
                        line (call (hb + (talkLength >= 2.0 ? 0.75 : 0.0)), endAt, tonic + 5, tonic + 3);
                }
                else if (p.writer == Writer::stutterBreak)
                {
                    // One idea a bar: a bend into the tonic and a blues run down; a stutter in the riff's rhythm; an
                    // octave dive and swoop; a three-note cell looped; leaps, ending bent up into the high tonic.
                    const auto t0 = nearestOf ({ keyTonic (0.0) }, (double) low + 7.0 + 5.0 * lift, low + 5, high - 24);
                    const auto pool = bluesOf (0.0, true, true);
                    const auto lastBar = juce::jmax (0, (int) std::ceil (total / beatsPerBar - 1.0e-6) - 1);
                    for (auto b = 0; b <= lastBar; ++b)
                    {
                        const auto o = b * beatsPerBar, e = juce::jmin (total, o + beatsPerBar);
                        const auto t = tAt (o);
                        const auto idea = b == lastBar ? 4 : (b + take) % 4;
                        if (idea == 0)
                        {
                            put (o, 0.48, t0 + 10, t, true, LineNote::Effect::bend, 2.0f, false);
                            auto idx = nearestIndex (pool, t0 + 12);
                            auto x = o + 0.5;
                            for (; x + g <= e - 1.0 + 1.0e-9; x += g)
                                plain (x, g, clampPool (pool, idx--), t, onBeat (x));
                            put (x, e - x - 0.02, nearestOf ({ pcOf (t0 + 3) }, (double) clampPool (pool, idx), low, high), t, true,
                                 LineNote::Effect::vibrato, 0.4f, false);
                        }
                        else if (idea == 1)
                        {
                            plain (o, 0.48, t0 - 5, t, true);
                            plain (o + 0.5, 0.48, t0 - 5, t, false);
                            put (o + 1.0, 0.48, t0 + 3, t, true, LineNote::Effect::bend, 2.0f, false);
                            auto k = 0;
                            for (auto x = o + 1.5; x + g <= e - 0.5 + 1.0e-9; x += g, ++k)
                            {
                                if (k % 2 == 0)
                                    plain (x, g, t0 + 5, t, true);
                                else
                                    ghost (x, g * 0.6, t0 + 5);
                            }
                            put (e - 0.5, 0.48, t0 + 10, t, false, LineNote::Effect::release, 1.0f, false);
                        }
                        else if (idea == 2)
                        {
                            const int turn[] = { 0, -1, 0, 1 };
                            const auto hi = t0 + 12;
                            auto k = 0;
                            for (auto x = o; x + g <= o + 2.0 + 1.0e-9; x += g, ++k)
                                plain (x, g, stepIn (pool, hi, turn[k % 4]), t, onBeat (x));
                            put (o + 2.0, 0.98, hi, t, true, LineNote::Effect::dive, 12.0f, false);
                            put (e - 1.0, 0.98, hi, t, true, LineNote::Effect::scoop, 12.0f, false);
                        }
                        else if (idea == 3)
                        {
                            const int cells[4][3] = { { 14, 15, 17 }, { 15, 14, 12 }, { 12, 14, 15 }, { 17, 15, 14 } };
                            const auto& cell = cells[take];
                            auto k = 0;
                            for (auto x = o; x + g <= e + 1.0e-9; x += g, ++k)
                                plain (x, g, t0 + cell[k % 3], t, k % 3 == 0);
                        }
                        else
                        {
                            const int leap[] = { 6, 12, 15, 18, 12, 6 };
                            auto k = 0;
                            const auto leapsEnd = b == lastBar ? juce::jmax (o, e - 2.0) : e;
                            for (auto x = o; x + 0.5 <= leapsEnd + 1.0e-9; x += 0.5, ++k)
                                plain (x, 0.48, t0 + leap[k % 6], t, onBeat (x));
                        }
                    }
                    endAt = juce::jmax (0.0, total - juce::jmin (2.0, total));
                    endPitch = nearestOf ({ keyTonic (endAt) }, (double) t0 + 24.0, low, high);
                    clear (endAt);
                    notes.erase (std::remove_if (notes.begin(), notes.end(), [endAt] (const LineNote& n) { return n.beat >= endAt - 1.0e-6; }), notes.end());
                    put (endAt, total - endAt, endPitch - 2, 1.0f, true, LineNote::Effect::bend, 2.0f, false);
                    lastLanding = (int) notes.size() - 1;
                    burstSpans.push_back ({ 0.0, total });
                    cursor = loopEnd;
                    break;
                }
                else if (p.writer == Writer::twinThirds)
                {
                    // Every note with a second voice a third (two scale steps) above it: a call of the key's fifth bent a
                    // whole step three times and a fall, said twice (the tail a step higher the second time), an answer of
                    // turns leaping up to the bent tonic, then a hold, the run home in triplets and the chord's third.
                    const auto duet = [&] (double at, double length, int pitch, bool accent, LineNote::Effect effect, float amount, int harmonyAt)
                    {
                        put (at, length, pitch, tAt (at), accent, effect, amount, false);
                        put (at, length, harmonyAt != 0 ? harmonyAt : stepIn (keyScaleOf (at), pitch, 2), tAt (at), false, effect, amount, true);
                    };
                    const auto keyPc = chordAt (0.0).key.pitchClass();
                    const auto fifth = nearestOf ({ pcOf (keyPc + 7) }, (double) low + 14.0 + (take % 2) * 12.0 + 5.0 * lift, low + 4, high - 12);
                    const auto pool = keyScaleOf (0.0);
                    const auto unit = 2.0 * beatsPerBar;
                    const auto runLength = gridFor (1.0 / 3.0) * 12.0;
                    const auto endPart = 2.0 + runLength + juce::jmin (beatsPerBar, 4.0);
                    const auto answerLength = 1.5 * beatsPerBar;
                    auto avail = total - endPart;
                    const auto withAnswer = avail >= unit + answerLength;
                    if (withAnswer)
                        avail -= answerLength;
                    const auto units = juce::jmax (0, (int) std::floor (avail / unit + 1.0e-6));
                    const auto six = stepIn (pool, fifth, 1);
                    for (auto u = 0; u < units; ++u)
                    {
                        const auto o = u * unit;
                        const auto tail = u % 2;
                        duet (o, 0.98, fifth, true, LineNote::Effect::bend, 2.0f, 0);
                        duet (o + 1.0, 0.98, fifth, true, LineNote::Effect::bend, 2.0f, 0);
                        duet (o + 2.0, 0.48, fifth, false, LineNote::Effect::bend, 2.0f, 0);
                        duet (o + 2.5, 0.48, stepIn (pool, six, -1), false, LineNote::Effect::none, 0.0f, 0);
                        duet (o + 3.0, 0.48, stepIn (pool, six, -2), false, LineNote::Effect::none, 0.0f, 0);
                        duet (o + 3.5, beatsPerBar - 2.02, stepIn (pool, six, -3), true, LineNote::Effect::none, 0.0f, 0);
                        const auto b2 = o + beatsPerBar;
                        const auto from = stepIn (pool, six, -3);
                        duet (b2 + 1.75, 0.24, stepIn (pool, from, -1), false, LineNote::Effect::none, 0.0f, 0);
                        for (auto k = 0; k < 4; ++k)
                            duet (b2 + 2.0 + 0.5 * k, 0.48, stepIn (pool, from, (take >= 2 ? (k == 1 ? 2 : k == 2 ? 1 : k) : k) + (k >= 2 ? tail : 0)), k == 0,
                                  LineNote::Effect::none, 0.0f, 0);
                    }
                    auto at = units * unit;
                    if (withAnswer)
                    {
                        const auto n0 = stepIn (pool, fifth, 2);
                        const int turn[] = { 0, 1, 0, -1 };
                        auto k = 0;
                        for (auto x = at; x + g <= at + 2.0 + 1.0e-9; x += g, ++k)
                            duet (x, g, stepIn (pool, n0, turn[k % 4]), onBeat (x), LineNote::Effect::none, 0.0f, 0);
                        const auto top = nearestOf ({ keyPc }, (double) n0 + 5.0, low + 2, high);
                        duet (at + 2.0, 0.98, top - 2, true, LineNote::Effect::bend, 2.0f, top - 2 + 12);   // (the climax: an octave)
                        k = 0;
                        for (auto x = at + 3.0; x + g <= at + answerLength + 1.0e-9; x += g, ++k)
                            duet (x, g, stepIn (pool, top, -(k / 2) - (k % 2)), onBeat (x), LineNote::Effect::none, 0.0f, 0);
                        at += answerLength;
                    }
                    // The hold, the run home and the landing.
                    const auto holdPitch = stepIn (pool, fifth, 1);
                    duet (at, 1.98, holdPitch, true, LineNote::Effect::vibrato, 0.6f, 0);
                    const auto tg = gridFor (1.0 / 3.0);
                    auto idx = nearestIndex (pool, holdPitch - 7.0);
                    auto x = at + 2.0;
                    for (auto k = 0; k < 12 && x + tg <= total - 1.0 + 1.0e-9; ++k, x += tg)
                    {
                        duet (x, tg, clampPool (pool, idx), k % 3 == 0, LineNote::Effect::none, 0.0f, 0);
                        idx += k < 9 ? 1 : -1;
                    }
                    endAt = juce::jmin (x, total - 0.5);
                    const auto& lc = chordAt (endAt).chord;
                    endPitch = nearestOf ({ pcOf (lc.root + (lc.type == Chord::Type::minor || lc.type == Chord::Type::diminished ? 3 : 4)) },
                                         (double) clampPool (pool, idx), low, high - 7);
                }
                else if (p.writer == Writer::swayingThirds)
                {
                    // Each bar: the chord's root held, then pairs a third apart in eighths rising into the next chord's
                    // root; the same rule each round, so the theme comes back over the same chords; the last bar walks
                    // down to the tonic.
                    const auto pool = keyScaleOf (0.0);
                    const auto centre = (double) nearestOf ({ pcOf (keyTonic (0.0) + (take % 2 == 0 ? 7 : 10)) }, (double) low + 12.0 + 3.0 * lift, low + 5, high - 8);
                    const auto lastBar = juce::jmax (0, (int) std::ceil (total / beatsPerBar - 1.0e-6) - 1);
                    for (auto b = 0; b < lastBar; ++b)
                    {
                        const auto o = b * beatsPerBar;
                        const auto t = tAt (o);
                        const auto here = nearestOf ({ chordAt (o).chord.root }, centre, low, high);
                        const auto next = nearestOf ({ chordAt (o + beatsPerBar).chord.root }, centre, low, high);
                        const auto pickupsAt = beatsPerBar - 1.5;
                        put (o, juce::jmax (0.5, pickupsAt - 0.02), here, t, true, LineNote::Effect::vibrato, 0.5f, false);
                        const int shapes[4][3] = { { -2, 0, -1 }, { -2, -1, 0 }, { -3, -1, -2 }, { -1, -2, 0 } };
                        const auto& shape = shapes[take];
                        for (auto k = 0; k < 3; ++k)
                            plain (o + pickupsAt + 0.5 * k, 0.48, stepIn (pool, next, shape[k] + (k == 1 ? 1 : 0)), t, false);
                    }
                    const auto o = lastBar * beatsPerBar;
                    endPitch = nearestOf ({ keyTonic (o) }, centre - 4.0, low, high);
                    if (lastBar > 0)
                    {
                        // (the pickups before it walk down instead)
                        notes.erase (std::remove_if (notes.begin(), notes.end(), [o] (const LineNote& n) { return n.beat >= o - 1.5 - 1.0e-6; }), notes.end());
                        clear (o - 1.5);
                        for (auto k = 0; k < 3; ++k)
                            plain (o - 1.5 + 0.5 * k, 0.48, stepIn (pool, endPitch, 3 - k), tAt (o), k == 0);
                    }
                    endAt = o;
                }
                else if (p.writer == Writer::stillCell)
                {
                    // One six-note cell falling a scale step a note, its pitches kept whatever the chord; on the
                    // dominant (else every round's last bar) a gallop on the b6 then the fifth; each later round's cell
                    // from beat 2 a scale step higher.
                    const auto& key = chordAt (0.0).key;
                    const auto pool = keyScaleOf (0.0);
                    const auto top = nearestOf ({ key.pitchClass() }, (double) low + 16.0 + (take == 1 ? 12.0 : 0.0) + 4.0 * lift, low + 6, high - 2);
                    const auto lastBar = juce::jmax (0, (int) std::ceil (total / beatsPerBar - 1.0e-6) - 1);
                    const auto roundBars = juce::jmax (1, (int) std::round (roundBeats / beatsPerBar));
                    const auto hasDominant = [&] (int b) { return pcOf (chordAt (b * beatsPerBar).chord.root) == pcOf (key.pitchClass() + 7); };
                    auto anyDominant = false;
                    for (auto b = 0; b < lastBar; ++b)
                        anyDominant = anyDominant || hasDominant (b);
                    auto k = 0;
                    for (auto b = 0; b < lastBar; ++b)
                    {
                        const auto o = b * beatsPerBar, e = o + beatsPerBar;
                        const auto t = tAt (o);
                        const auto gallop = anyDominant ? hasDominant (b) : b % roundBars == roundBars - 1;
                        if (gallop)
                        {
                            const auto first = nearestOf ({ pcOf (key.pitchClass() + (key.minor ? 8 : 5)) }, (double) top - 5.0, low, high);
                            const auto second = nearestOf ({ pcOf (key.pitchClass() + (key.minor ? 7 : 4)) }, (double) first - 1.0, low, high);
                            for (auto q = 0.0; q < beatsPerBar - 1.0e-9; q += 1.0)
                            {
                                const auto pitch = q < beatsPerBar * 0.5 ? first : second;
                                plain (o + q, 0.48, pitch, t, true);
                                plain (o + q + 0.5, g, pitch, t, false);
                                plain (o + q + 0.5 + g, g, pitch, t, false);
                            }
                            k = 0;
                            continue;
                        }
                        const auto raise = b / roundBars;
                        for (auto x = o; x + g <= e + 1.0e-9; x += g, ++k)
                        {
                            const auto raiseHere = x - o >= 2.0 - 1.0e-9 ? raise : 0;
                            const int cells[4][6] = { { 0, -1, -2, -3, -4, -5 }, { 0, -2, -1, -3, -2, -4 }, { 0, -1, -3, -2, -4, -5 }, { 1, 0, -1, -2, -3, -4 } };
                            plain (x, g, stepIn (pool, top, raiseHere + cells[take][k % 6]), t, k % 6 == 0);
                        }
                    }
                    endAt = lastBar * beatsPerBar;
                    endPitch = nearestOf ({ chordAt (endAt).chord.root }, (double) top - 3.0, low, high);
                }
                clear (endAt);
                notes.erase (std::remove_if (notes.begin(), notes.end(), [endAt] (const LineNote& n) { return n.beat >= endAt - 1.0e-6; }), notes.end());
                heldAt (endAt, total - endAt, endPitch, 0.9f);
                burstSpans.push_back ({ 0.0, total });
                cursor = loopEnd;
                break;
            }
            // (0.207.0) The round-six songs' solos (shapes only; our names): each writes the whole solo as 0.162.0's do,
            // its own bends and shakes (the expression pass leaves it alone) and its own last note (`lastAsWritten`).
            case Writer::holdPedalTwin:
            case Writer::panelsChug:
            case Writer::sequenceTwinArps:
            case Writer::trillHold:
            case Writer::wahWaves:
            case Writer::majorRub:
            case Writer::octaveCries:
            case Writer::lateCalls:
            case Writer::cellsUp:
            case Writer::stopTime:
            case Writer::chordStabs:
            case Writer::bluesCurls:
            case Writer::pickupQuarter:
            case Writer::unpluggedStream:
            case Writer::tripletHammer:
            case Writer::tuneDown:
            case Writer::warpedRiff:
            case Writer::sungTwice:
            case Writer::seesaw:
            case Writer::fourBends:
            case Writer::slideCalls:
            case Writer::twinOctaves:
            case Writer::scoopBallad:
            case Writer::hookChanges:
            case Writer::tremoloFlurry:
            case Writer::bendsBursts:
            case Writer::fifthSeesaw:
            case Writer::chromaticSighs:
            case Writer::tuneInQuarters:
            case Writer::unisonTwinRuns:
            case Writer::stutterTrill:
            case Writer::repeatedDown:
            case Writer::dottedRepeats:
            case Writer::triadCells:
            case Writer::cellsTurnsSweeps:
            case Writer::twinPickupsTurns:
            case Writer::cleanStopsTwinThirds:
            case Writer::runsThenSweeps:
            case Writer::chromaticClimbsTwinTremolo:
            case Writer::heldFlutterDimCells:
            case Writer::sparseCries:
            case Writer::stutterThrees:
            case Writer::pickupsToPeaks:
            case Writer::heldPeaksFalls:
            case Writer::bentDyadsCell:
            case Writer::stopStartThrees:
            case Writer::pickupPushes:
            case Writer::rollingCells:
            {
                using E = LineNote::Effect;
                const auto bpb = beatsPerBar;
                const auto g = gridFor (0.25);
                const auto take = (variationSeed + variationSeed / 4) % 4;   // (each take its own shapes)
                const auto lift = (variationSeed / 4) % 3 - 1;               // (and its register, a little up or down)
                const auto onBeat = [] (double x) { return std::abs (x - std::round (x)) < 1.0e-6; };
                const auto clampPool = [] (const std::vector<int>& pool, int i) { return pool[(size_t) juce::jlimit (0, (int) pool.size() - 1, i)]; };
                const auto stepIn = [&clampPool] (const std::vector<int>& pool, int pitch, int steps)
                {
                    return pool.empty() ? pitch : clampPool (pool, nearestIndex (pool, pitch) + steps);
                };
                const auto& key0 = chordAt (0.0).key;
                const auto minorT = keyTonic (0.0);     // (the key's minor tonic: a major key's relative minor)
                const auto ownT = key0.pitchClass();     // (the key's own tonic)
                const auto scaleOn = [&] (int tonicPc, std::initializer_list<int> semis)
                {
                    std::vector<int> pcs;
                    for (const auto s : semis)
                        pcs.push_back (pcOf (tonicPc + s));
                    return poolOf (pcs, low, high);
                };
                const auto nearPc = [&] (int pc, double around) { return nearestOf ({ pcOf (pc) }, around, low, high); };
                const auto tAt = [&] (double x) { return (float) (x / juce::jmax (1.0e-6, total)); };
                const auto put = [&] (double at, double length, int pitch, float t, bool accent, E effect, float amount, bool harmony)
                {
                    if (at < -1.0e-9 || at >= total - 1.0e-6)
                        return;
                    addNote (notes, at, juce::jmin (length, total - at), juce::jlimit (low, high, pitch), velocityAt (t, accent));
                    notes.back().effect = effect;
                    notes.back().amount = amount;
                    notes.back().harmony = harmony;
                };
                const auto plain = [&] (double at, double length, int pitch, bool accent)
                {
                    put (at, length, pitch, tAt (at), accent, E::none, 0.0f, false);
                };
                const auto muted = [&] (double at, double length, int pitch)
                {
                    if (at < -1.0e-9 || at >= total - 1.0e-6)
                        return;
                    addNote (notes, at, length, juce::jlimit (low, high, pitch), vel.muteMid);
                };
                const auto held = [&] (double at, double length, int pitch, E effect, float amount)
                {
                    put (at, length, pitch, tAt (at), true, effect, amount, false);
                };
                // A note with a second guitar's (the lane's second track): its own pitch, in the same rhythm.
                const auto duet = [&] (double at, double length, int pitch, int second, bool accent, E effect, float amount)
                {
                    put (at, length, pitch, tAt (at), accent, effect, amount, false);
                    put (at, length, second, tAt (at), false, effect, amount, true);
                };
                // A note written under its target and bent (whole or half step, `slow`: over a long time) up into it.
                const auto bentUp = [&] (double at, double length, int target, int semis, bool slow)
                {
                    if (target - semis < low)
                        held (at, length, target, E::vibrato, p.vibrato);
                    else
                        held (at, length, target - semis, slow ? E::slowBend : E::bend, (float) semis);
                };
                const auto triadOf = [&] (double x)
                {
                    const auto& c = chordAt (x).chord;
                    const auto third = c.type == Chord::Type::minor || c.type == Chord::Type::diminished ? 3 : 4;
                    const auto fifth = c.type == Chord::Type::diminished ? 6 : c.type == Chord::Type::augmented ? 8 : 7;
                    return std::vector<int> { pcOf (c.root), pcOf (c.root + third), pcOf (c.root + fifth) };
                };
                // The bar-length places of a four-four figure (kept on the grid in other bars).
                const auto scaled = [&] (double x) { return std::round (x * bpb / 4.0 / 0.25) * 0.25; };
                const auto eraseFrom = [&] (double from)
                {
                    notes.erase (std::remove_if (notes.begin(), notes.end(), [from] (const LineNote& n) { return n.beat >= from - 1.0e-6; }), notes.end());
                };
                const auto lastBarAt = juce::jmax (0.0, (bars - 1) * bpb);
                auto endAt = juce::jmax (0.0, total - juce::jmin (bpb, 4.0));
                auto endPitch = nearPc (minorT, centreAt (endAt));
                auto endEffect = E::vibrato;
                auto endAmount = p.vibrato;

                if (p.writer == Writer::holdPedalTwin)
                {
                    // Four-bar blocks: A (two long notes, then a pedal in sixteenths with a neighbour above every fourth
                    // note, a new neighbour each beat), A' (the same long notes, then the chords' triads in triplets), B
                    // (a slow falling melody, a second guitar a diatonic third above), the last one C (three-note cells,
                    // then a scale climb to the held tonic).
                    const auto pool = scaleOn (minorT, { 0, 2, 3, 5, 7, 10 });
                    const auto diatonic = scaleOn (minorT, { 0, 2, 3, 5, 7, 8, 10 });
                    const auto blockBeats = 4.0 * bpb;
                    const auto blocks = juce::jmax (1, bars / 4);
                    const auto base = (double) low + 12.0 + 2.0 * lift;
                    const auto hold1 = nearPc (minorT + (take % 2 == 0 ? 7 : 3), base + 5.0);
                    const auto hold2 = stepIn (pool, hold1, take < 2 ? 1 : -1);
                    const auto opening = [&] (double o)
                    {
                        held (o, 0.75 * bpb - 0.02, hold1, E::vibrato, p.vibrato);
                        held (o + 0.75 * bpb, bpb - 0.02, hold2, E::vibrato, p.vibrato);
                    };
                    for (auto b = 0; b < blocks; ++b)
                    {
                        const auto o = b * blockBeats;
                        const auto end = b == blocks - 1 ? total : juce::jmin (total, o + blockBeats);
                        const auto busy = o + 2.0 * bpb;
                        const auto kind = b == blocks - 1 ? 3 : b % 3;
                        if (kind == 0)
                        {
                            opening (o);
                            const auto pedal = nearPc (minorT, base + 7.0);
                            auto k = 0;
                            for (auto x = busy; x < end - 1.0e-9; x += g, ++k)
                            {
                                const auto beatIndex = (int) std::floor (x - busy + 1.0e-6);
                                plain (x, g, k % 4 == 3 ? stepIn (pool, pedal, 1 + beatIndex % 3) : pedal, k % 4 == 0);
                            }
                        }
                        else if (kind == 1)
                        {
                            opening (o);
                            const auto tg = runGrid (1.0 / 3.0);
                            const int shape[] = { 0, 1, 2, 3, 2, 1 };
                            auto k = 0;
                            for (auto x = busy; x < end - 1.0e-9; x += tg, ++k)
                            {
                                const auto& c = chordAt (x).chord;
                                const auto dominant = pcOf (c.root) == pcOf (minorT + 7);
                                const auto pcs = dominant ? std::vector<int> { pcOf (minorT + 11), pcOf (minorT + 2), pcOf (minorT + 5) } : triadOf (x);
                                const auto tri = poolOf (pcs, low, high);
                                plain (x, tg, clampPool (tri, nearestIndex (tri, base + 3.0) + shape[k % 6]), k % 3 == 0);
                            }
                        }
                        else if (kind == 2)
                        {
                            const double at[] = { 0.0, 1.0, 1.5, 2.0, 3.5 };
                            const double len[] = { 0.98, 0.48, 0.48, 1.48, 0.48 };
                            for (auto bar = 0; bar < 4 && o + bar * bpb < end - 1.0e-9; ++bar)
                            {
                                auto idx = nearestIndex (diatonic, base + 10.0) - 2 * (bar / 2) - (bar % 2) * 5;
                                for (auto i = 0; i < 5; ++i, --idx)
                                {
                                    const auto x = o + bar * bpb + scaled (at[i]);
                                    if (x >= o + (bar + 1) * bpb - 1.0e-9)
                                        break;
                                    const auto pitch = clampPool (diatonic, idx);
                                    duet (x, len[i] * bpb / 4.0, pitch, clampPool (diatonic, idx + 2), i == 0,
                                          len[i] > 1.0 ? E::vibrato : E::none, len[i] > 1.0 ? p.vibrato : 0.0f);
                                }
                            }
                        }
                        else
                        {
                            const auto len = end - o;
                            const auto cg = runGrid (1.0 / 6.0);
                            const auto cellsEnd = o + juce::jmax (cg * 3.0, std::round (len * 0.5 / 0.5) * 0.5);
                            const auto topIdx = nearestIndex (pool, base + 10.0);
                            auto k = 0;
                            for (auto x = o; x < cellsEnd - 1.0e-9; x += cg, ++k)
                            {
                                const auto second = x >= o + (cellsEnd - o) * 0.5 - 1.0e-9;
                                const int cell[] = { 0, 1, 2 };
                                const int wide[] = { 0, 2, 4 };
                                plain (x, cg, clampPool (pool, topIdx + (second ? 1 + wide[k % 3] : cell[k % 3])), k % 3 == 0);
                            }
                            const auto tg = runGrid (1.0 / 3.0);
                            auto idx = nearestIndex (pool, base - 2.0);
                            auto x = cellsEnd;
                            for (auto step = 0; step < 9 && x + tg <= end - 1.5 + 1.0e-9; ++step, ++idx, x += tg)
                                plain (x, tg, clampPool (pool, idx), step % 3 == 0);
                            endAt = juce::jmin (x, total - 1.0);
                            endPitch = nearPc (minorT, (double) clampPool (pool, idx));
                        }
                    }
                }
                else if (p.writer == Writer::panelsChug)
                {
                    // Panels of one or two bars in turn; the last bar one high stab on the flat seven, rung.
                    const auto pool = scaleOn (minorT, { 0, 1, 3, 5, 7, 8, 10 });
                    const auto rootLow = nearPc (minorT, (double) low + 1.0);
                    const auto mid = nearPc (minorT, (double) low + 12.0 + 2.0 * lift);
                    const auto panelEnd = bars >= 2 ? lastBarAt : juce::jmax (0.0, total - 2.0);
                    const int panelBars[] = { 1, 2, 1, 1, 2, 1 };
                    auto bar = 0, kind = 0;
                    while (bar * bpb < panelEnd - 1.0e-6)
                    {
                        const auto o = bar * bpb;
                        const auto pb = juce::jmax (1, juce::jmin (panelBars[kind % 6], (int) std::ceil ((panelEnd - o) / bpb - 1.0e-6)));
                        const auto e = juce::jmin (panelEnd, o + pb * bpb);
                        switch (kind % 6)
                        {
                            case 0:
                            {
                                // The chug on the root and the flat second, then a leap two octaves up.
                                const char* chug = take % 2 == 0 ? "x-xx-xb-x-xxb-" : "xx-x-bx-xx-xb-";
                                auto k = 0;
                                for (auto x = o; x < e - 1.0 - 1.0e-9 && chug[k] != 0; x += g, ++k)
                                    if (chug[k] != '-')
                                        muted (x, g * 0.9, chug[k] == 'b' ? rootLow + 1 : rootLow);
                                held (e - 1.0, 0.98, rootLow + 24, E::vibrato, p.vibrato);
                                break;
                            }
                            case 1:
                            {
                                // A minor triad looped fast.
                                const auto cg = runGrid (1.0 / 6.0);
                                const auto tri = scaleOn (minorT, { 0, 3, 7 });
                                const auto i0 = nearestIndex (tri, (double) mid + 7.0);
                                const int cell[] = { 0, 1, 2 };
                                auto k = 0;
                                for (auto x = o; x < e - 1.0e-9; x += cg, ++k)
                                    plain (x, cg, clampPool (tri, i0 + cell[(k + take) % 3]), k % 3 == 0);
                                break;
                            }
                            case 2:
                            {
                                // Two held notes, the minor third and the fifth.
                                const auto h = (e - o) * 0.5;
                                held (o, h - 0.02, nearPc (minorT + 3, mid + 12.0), E::vibrato, p.vibrato);
                                held (o + h, h - 0.02, nearPc (minorT + 7, mid + 12.0), E::vibrato, p.vibrato);
                                break;
                            }
                            case 3:
                            {
                                // A sixteenth line two octaves down.
                                const auto i0 = nearestIndex (pool, (double) rootLow + 9.0);
                                auto k = 0;
                                for (auto x = o; x < e - 1.0e-9; x += g, ++k)
                                    plain (x, g, juce::jmax (low, clampPool (pool, i0 - k / 2 + (k % 2) * 2)), k % 4 == 0);
                                break;
                            }
                            case 4:
                            {
                                // A pedal-and-neighbour cell (the fifth, the flat sixth, the fifth, the note under), its
                                // second bar a copy with one note changed.
                                const auto fifth = nearPc (minorT + 7, (double) mid + 7.0);
                                const int cell[] = { fifth, stepIn (pool, fifth, 1), fifth, stepIn (pool, fifth, -1) };
                                auto k = 0;
                                for (auto x = o; x < e - 1.0e-9; x += g, ++k)
                                {
                                    const auto changed = x >= e - 4.0 * g - 1.0e-9 && k % 4 == 3 && pb > 1;
                                    plain (x, g, changed ? stepIn (pool, fifth, -2) : cell[k % 4], k % 4 == 0);
                                }
                                break;
                            }
                            default:
                            {
                                // A half-step trill.
                                const auto fifth = nearPc (minorT + 7, (double) mid + 7.0);
                                auto k = 0;
                                for (auto x = o; x < e - 1.0e-9; x += g, ++k)
                                    plain (x, g, k % 2 == 0 ? fifth : fifth + 1, k % 4 == 0);
                                break;
                            }
                        }
                        bar += pb;
                        ++kind;
                    }
                    endAt = panelEnd;
                    endPitch = nearPc (minorT + 10, (double) high - 6.0);
                }
                else if (p.writer == Writer::sequenceTwinArps)
                {
                    // The first half: two calls, four-note scale sequences (each a note higher) with a hold on beat three
                    // each bar, a minor-third trill, a falling run, a high minor sixth held. The second half: each chord's
                    // triad up and down in sixteenths with a second guitar a diatonic third above.
                    const auto pool = scaleOn (minorT, { 0, 2, 3, 5, 7, 8, 10 });
                    const auto half = bars >= 2 ? bars / 2 : 1;
                    const auto base = (double) low + 10.0 + 2.0 * lift;
                    auto seq = nearestIndex (pool, base);
                    for (auto b = 0; b < half; ++b)
                    {
                        const auto o = b * bpb;
                        const auto kind = b == 0 ? 0 : b == half - 1 ? 4 : (b == half - 2 && half >= 4) ? 3 : (b == half - 3 && half >= 5) ? 2 : 1;
                        if (kind == 0)
                        {
                            const auto i0 = nearestIndex (pool, base + 3.0);
                            plain (o, 0.48, clampPool (pool, i0), true);
                            plain (o + 0.5, 0.48, clampPool (pool, i0 + 1), false);
                            held (o + 1.0, 0.98, clampPool (pool, i0 + 2), E::vibrato, p.vibrato);
                            if (bpb >= 4.0)
                            {
                                for (auto k = 0; k < 4; ++k)
                                    plain (o + 2.0 + k * g, g, clampPool (pool, i0 + 1 + k), k == 0);
                                held (o + 2.0 + 4.0 * g, o + bpb - (o + 2.0 + 4.0 * g) - 0.02, clampPool (pool, i0 + 4), E::vibrato, p.vibrato);
                            }
                        }
                        else if (kind == 1)
                        {
                            const auto upto = o + juce::jmax (1.0, bpb - 2.0);
                            auto group = 0, k = 0;
                            for (auto x = o; x < upto - 1.0e-9; x += g, ++k)
                            {
                                if (k == 4) { k = 0; ++group; }
                                plain (x, g, clampPool (pool, seq + group + k), k == 0);
                            }
                            held (upto, o + bpb - upto - 0.02, clampPool (pool, seq + group + 4), E::vibrato, p.vibrato);
                            ++seq;
                        }
                        else if (kind == 2)
                        {
                            const auto tg = runGrid (1.0 / 8.0);
                            const auto n = clampPool (pool, seq + 2);
                            auto k = 0;
                            for (auto x = o; x < o + bpb - 1.0e-9; x += tg, ++k)
                            {
                                const auto down = x >= o + bpb * 0.5 - 1.0e-9 ? 1 : 0;
                                plain (x, tg, (k % 2 == 0 ? n : n + 3) - down, k % 4 == 0);
                            }
                        }
                        else if (kind == 3)
                        {
                            const auto i0 = nearestIndex (pool, base + 16.0);
                            auto k = 0;
                            for (auto x = o; x < o + bpb - g - 1.0e-9; x += g, ++k)
                                plain (x, g, clampPool (pool, i0 - k), k % 4 == 0);
                        }
                        else
                            held (o, bpb - 0.02, nearPc (minorT + 8, base + 12.0), E::vibrato, p.vibrato);
                    }
                    const int order[] = { 0, 1, 2, 3, 4, 3, 2, 1, 0, 1, 2, 3, 2, 1, 2, 3 };
                    const auto arpsEnd = bars >= 2 ? lastBarAt : total - 1.0;
                    auto k = 0;
                    auto lastPitch = (int) base;
                    for (auto x = half * bpb; x < arpsEnd - 1.0e-9; x += g, ++k)
                    {
                        const auto tri = poolOf (triadOf (x), low, high - 5);
                        const auto pitch = clampPool (tri, nearestIndex (tri, base + 1.0) + order[k % 16]);
                        duet (x, g, pitch, stepIn (pool, pitch, 2), k % 4 == 0, E::none, 0.0f);
                        lastPitch = pitch;
                    }
                    endAt = juce::jmax (half * bpb, arpsEnd);
                    endPitch = nearPc (chordAt (endAt).chord.root, (double) lastPitch);
                }
                else if (p.writer == Writer::trillHold)
                {
                    // A fast trill, then one phrase a bar or two: a pickup of one to four notes from beat two and a half
                    // or three into a note held for beats (bent up into from the fourth or the minor third now and then);
                    // the last phrase an octave lower, the last note back up.
                    const auto pool = scaleOn (minorT, { 0, 3, 5, 7, 10 });
                    const auto mid = (double) low + 14.0 + 2.0 * lift;
                    const auto tg = runGrid (1.0 / 8.0);
                    const auto trill = juce::jmin (3.0 + 2.0 * (take % 3), juce::jmax (1.0, 2.0 * bpb - 1.0), juce::jmax (1.0, total * 0.25));
                    const auto a = take % 2 == 0 ? nearPc (minorT + 5, mid + 5.0) : nearPc (minorT, mid + 5.0);
                    const auto b = take % 2 == 0 ? stepIn (pool, a, 1) : stepIn (pool, a, -1);
                    auto k = 0;
                    for (auto x = 0.0; x < trill - 1.0e-9; x += tg, ++k)
                        plain (x, tg, k % 2 == 0 ? a : b, k % 4 == 0);
                    const auto lastLand = bars >= 3 ? lastBarAt : juce::jmax (trill + 1.0, total - 2.0);
                    auto holdFrom = trill;
                    auto heldPitch = a;
                    auto heldBend = 0;
                    auto bar = (int) std::floor ((trill + 1.0) / bpb + 1.0e-6);
                    const auto pickupFor = [&] (int inBar, int count, int target, int shift)
                    {
                        const auto start = (inBar + 1) * bpb;
                        const auto sp = count <= 2 ? 0.5 : juce::jmax (g, 0.25);
                        for (auto i = 0; i < count; ++i)
                            plain (start - (count - i) * sp, sp - 0.02, stepIn (pool, target, -(count - i)) + shift, i == 0);
                        return start - count * sp;
                    };
                    const auto writeHeld = [&] (double upto)
                    {
                        if (heldBend > 0)
                            bentUp (holdFrom, upto - holdFrom - 0.02, heldPitch, heldBend, false);
                        else
                            held (holdFrom, upto - holdFrom - 0.02, heldPitch, E::vibrato, p.vibrato);
                    };
                    while ((bar + 1) * bpb < lastLand - 1.0e-6)
                    {
                        const auto pick = r.nextFloat();
                        const auto s = pick < 0.3f ? 0 : pick < 0.55f ? 5 : pick < 0.8f ? 3 : 7;
                        const auto target = nearPc (minorT + s, mid);
                        const auto count = 1 + r.nextInt (4);
                        const auto from = pickupFor (bar, count, target, 0);
                        writeHeld (from);
                        holdFrom = (bar + 1) * bpb;
                        heldPitch = target;
                        heldBend = (s == 7 || s == 5) && r.nextFloat() < 0.6f ? 2 : 0;
                        bar += 1 + (r.nextFloat() < 0.4f ? 1 : 0);
                        if ((bar + 1) * bpb > lastLand + 1.0e-6)
                            bar = (int) std::round (lastLand / bpb) - 1;
                    }
                    // The last phrase an octave down, the last note back up.
                    endPitch = nearPc (minorT, mid);
                    const auto from = pickupFor ((int) std::round (lastLand / bpb) - 1, 3, endPitch, -12);
                    writeHeld (juce::jmax (holdFrom + 0.5, from));
                    endAt = lastLand;
                }
                else if (p.writer == Writer::wahWaves)
                {
                    // A trill, three bursts of falling zigzag cells (each landing on a held note) with lighter triplet
                    // lines between, high on the flat seven and the octave; down to the low root over the last bars.
                    const auto pool = scaleOn (minorT, { 0, 3, 5, 7, 10 });
                    const auto top = nearPc (minorT, (double) low + 22.0 + 2.0 * lift);
                    const auto fg = runGrid (1.0 / 8.0);
                    const auto lg = runGrid (1.0 / 3.0);
                    const auto lowRoot = nearPc (minorT, (double) low + 2.0);
                    endAt = juce::jmax (0.0, total - juce::jmin (2.0, bpb));
                    endPitch = lowRoot;
                    const auto fallFrom = bars >= 6 ? (bars - 3) * bpb : juce::jmax (0.0, endAt - bpb);
                    const auto trill = juce::jmin (2.0, bpb);
                    auto k = 0;
                    for (auto x = 0.0; x < trill - 1.0e-9; x += fg, ++k)
                        plain (x, fg, k % 2 == 0 ? top : stepIn (pool, top, -1), k % 4 == 0);
                    auto cursorW = trill;
                    auto walk = nearestIndex (pool, (double) top - 2.0);
                    const auto lines = [&] (double from, double to)
                    {
                        auto j = 0;
                        for (auto x = from; x + lg <= to + 1.0e-9; x += lg, ++j)
                        {
                            if (j % 3 != 0 && r.nextFloat() < 0.25f)
                                continue;
                            walk += r.nextFloat() < 0.5f ? 1 : -1;
                            walk = juce::jlimit (nearestIndex (pool, (double) top - 10.0), nearestIndex (pool, (double) top + 2.0), walk);
                            plain (x, lg - 0.02, clampPool (pool, walk), j % 3 == 0);
                        }
                    };
                    auto burstNo = 0;
                    for (const auto f : { 1.0 / 16.0, 6.0 / 16.0, 12.0 / 16.0 })
                    {
                        const auto length = 4.5 + 0.5 * (take % 2);
                        const auto land = 1.25 + 0.25 * (double) r.nextInt (9);
                        const auto start = juce::jmax (cursorW, juce::jmin (std::round (f * bars) * bpb, std::floor ((fallFrom - length - land) / bpb) * bpb));
                        if (start + length + land > fallFrom + 1.0e-6)
                            continue;
                        lines (cursorW, start);
                        auto i0 = nearestIndex (pool, (double) top + 3.0);
                        auto j = 0;
                        auto x = start;
                        auto last = top;
                        for (; x < start + length - 1.0e-9; x += fg, ++j)
                        {
                            auto off = j % 2 == 0 ? -(j / 2) : -((j + 3) / 2);
                            if (clampPool (pool, i0 + off) < top - 14)
                            {
                                i0 += 5;
                                off = j % 2 == 0 ? -(j / 2) : -((j + 3) / 2);
                            }
                            last = clampPool (pool, i0 + off);
                            plain (x, fg, last, j % 4 == 0);
                        }
                        const auto landing = nearestOf ({ pcOf (minorT), pcOf (minorT + 10), pcOf (minorT + 7) }, (double) last, low, high);
                        if (burstNo == 1)
                            held (x, land - 0.02, landing, E::release, 2.0f);   // (the one slow release)
                        else
                            held (x, land - 0.02, landing, E::vibrato, p.vibrato);
                        cursorW = x + land;
                        ++burstNo;
                    }
                    lines (cursorW, fallFrom);
                    // Down to the low root: a falling triplet line, a short trill, the root.
                    const auto trillAt = juce::jmax (fallFrom, endAt - 1.0);
                    auto idx = nearestIndex (pool, (double) clampPool (pool, walk));
                    auto j = 0;
                    for (auto x = fallFrom; x + lg <= trillAt + 1.0e-9; x += lg, ++j)
                    {
                        const auto left = juce::jmax (1.0, (trillAt - x) / lg);
                        const auto want = nearestIndex (pool, (double) lowRoot + 3.0);
                        idx += idx > want && (r.nextFloat() < 1.6f / (float) left || j % 2 == 0) ? -1 : 0;
                        plain (x, lg - 0.02, clampPool (pool, idx), j % 3 == 0);
                    }
                    j = 0;
                    for (auto x = trillAt; x < endAt - 1.0e-9; x += fg, ++j)
                        plain (x, fg, j % 2 == 0 ? stepIn (pool, lowRoot, 1) : lowRoot, j == 0);
                }
                else if (p.writer == Writer::majorRub)
                {
                    // The key's major pentatonic on its own tonic, also in a minor key. A calm first half (long phrases,
                    // a long note, a rest, a bend and a bend let back down), then one build: a pedal cell climbing, the
                    // top turned round, a major-third double stop; two long notes bent up slowly.
                    const auto pool = scaleOn (ownT, { 0, 2, 4, 7, 9 });
                    const auto mid = (double) low + 14.0 + 2.0 * lift;
                    const auto calmEnd = juce::jmax (bpb, std::round (0.45 * bars) * bpb);
                    const auto L = juce::jmin (2.0 * bpb, juce::jmax (bpb, (total - calmEnd) / 4.0));
                    const auto finalAt = juce::jmax (calmEnd + 1.0, total - 2.0 * L);
                    // The calm: phrases of a few notes, each into a long note.
                    auto x = 0.5;
                    auto idx = nearestIndex (pool, mid);
                    auto phrase = 0;
                    while (x < calmEnd - 2.0)
                    {
                        const auto count = 4 + r.nextInt (3);
                        for (auto i = 0; i < count && x < calmEnd - 2.0; ++i)
                        {
                            const auto len = (i + take) % 3 == 1 ? 1.0 : 0.5;
                            plain (x, len - 0.02, clampPool (pool, idx), onBeat (x));
                            idx += r.nextFloat() < 0.6f ? 1 : -1;
                            x += len;
                        }
                        const auto longest = phrase == 0 ? 7.0 : 3.5;
                        const auto hold = juce::jmax (1.0, juce::jmin (longest, calmEnd - x - (phrase == 0 ? 1.0 : 0.0)));
                        const auto target = clampPool (pool, idx);
                        if (phrase == 1)
                            bentUp (x, hold - 0.02, nearPc (ownT + 4, (double) target), 2, false);   // (the second bent into the third)
                        else if (phrase == 2)
                            held (x, hold - 0.02, nearPc (ownT + 7, (double) target), E::bendBack, 2.0f);   // (bent and let back down)
                        else
                            held (x, hold - 0.02, target, E::vibrato, p.vibrato);
                        x += hold + (phrase == 0 ? juce::jmin (4.0, bpb) : 1.0);
                        ++phrase;
                    }
                    // The build.
                    const auto buildLength = finalAt - calmEnd;
                    const auto pedalEnd = calmEnd + std::floor (buildLength * 0.55);
                    const auto turnsEnd = calmEnd + std::floor (buildLength * 0.8);
                    auto ped = nearestIndex (pool, mid);
                    auto k = 0;
                    for (auto xb = calmEnd; xb < pedalEnd - 1.0e-9; xb += g, ++k)
                    {
                        if (k > 0 && k % 4 == 0 && onBeat (xb))
                            ++ped;
                        plain (xb, g, k % 4 == 3 ? clampPool (pool, ped + 2) : clampPool (pool, ped), k % 4 == 0);
                    }
                    const auto topPitch = clampPool (pool, ped + 2);
                    const int turn[] = { 0, 1, 0, -1 };
                    k = 0;
                    for (auto xb = pedalEnd; xb < turnsEnd - 1.0e-9; xb += g, ++k)
                        plain (xb, g, stepIn (pool, topPitch, turn[k % 4]), k % 4 == 0);
                    if (finalAt - turnsEnd >= 1.0)
                    {
                        const auto third = nearPc (ownT + 4, (double) topPitch);
                        held (turnsEnd, finalAt - turnsEnd - 0.02, third, E::vibrato, p.vibrato);
                        plain (turnsEnd, finalAt - turnsEnd - 0.02, juce::jmax (low, third - 4), false);
                    }
                    // Two long notes bent up slowly: the fifth into the sixth, then the second into the third.
                    const auto fifth = nearPc (ownT + 7, (double) topPitch - 2.0);
                    held (finalAt, total - L - finalAt - 0.02, fifth, E::slowBend, 2.0f);
                    endAt = total - L;
                    endPitch = nearPc (ownT + 2, (double) fifth - 2.0);
                    endEffect = E::slowBend;
                    endAmount = 2.0f;
                }
                else if (p.writer == Writer::octaveCries)
                {
                    // Sections across the solo: a minor-third double-stop burst, a phrase two octaves down, the top, a
                    // note bent into the root again and again, slow wide bends from the fourth, falling octave pairs
                    // dipped, a fifth double stop held, the last note bent up a fourth and back.
                    const auto pool = key0.minor ? scaleOn (ownT, { 0, 3, 5, 7, 10 }) : scaleOn (ownT, { 0, 2, 4, 5, 7, 9 });
                    const auto mid = (double) low + 12.0 + 2.0 * lift;
                    std::vector<std::pair<int, double>> plan { { 0, 5.0 }, { 1, 4.0 }, { 2, 4.0 }, { 3, 4.0 }, { 4, 4.0 }, { 5, 5.0 }, { 6, 4.5 } };
                    if (total < 32.0 - 1.0e-6)
                        plan = { { 0, 5.0 }, { 2, 4.0 }, { 3, 4.0 }, { 5, 5.0 } };
                    auto sum = 0.0;
                    for (const auto& s : plan)
                        sum += s.second;
                    const auto endLength = juce::jlimit (2.0, 6.0, total * 0.12);
                    const auto f = (total - endLength) / sum;
                    auto at = 0.0;
                    for (const auto& [kind, weight] : plan)
                    {
                        const auto from = std::round (at / 0.5) * 0.5;
                        at += weight * f;
                        const auto to = std::round (at / 0.5) * 0.5;
                        if (kind == 0)
                        {
                            auto top = nearPc (minorT + 3, mid + 7.0);
                            auto k = 0;
                            for (auto x = from; x < to - 0.5 - 1.0e-9; x += g, ++k)
                            {
                                if (k % 3 == 2)
                                    continue;
                                plain (x, g, top, k % 4 == 0);
                                plain (x, g, top - 3, false);
                                if (k % 4 == 3)
                                    top = stepIn (pool, top, r.nextBool() ? 1 : -1);
                            }
                            held (to - 0.5, 0.48, top, E::none, 0.0f);
                        }
                        else if (kind == 1 || kind == 2)
                        {
                            const auto around = kind == 1 ? (double) low + 4.0 : juce::jmin ((double) high - 4.0, mid + 21.0);
                            auto idx = nearestIndex (pool, around);
                            auto x = from;
                            for (auto i = 0; x < to - 1.5 - 1.0e-9; ++i, x += 0.5)
                            {
                                plain (x, 0.48, clampPool (pool, idx), i % 2 == 0);
                                idx += (i + take) % 3 == 2 ? -1 : 1;
                            }
                            held (x, to - x - 0.02, clampPool (pool, idx), E::vibrato, p.vibrato);
                        }
                        else if (kind == 3)
                        {
                            const auto root = nearPc (ownT, mid + 12.0);
                            const auto times = 3 + take % 2;
                            const auto each = juce::jmax (g, std::floor ((to - from) / times / 0.25) * 0.25);
                            for (auto i = 0; i < times; ++i)
                                bentUp (from + i * each, each - 0.02, root, 2, false);
                        }
                        else if (kind == 4)
                        {
                            const auto fourth = nearPc (ownT + 5, mid + 10.0);
                            const auto each = (to - from) * 0.5;
                            for (auto i = 0; i < 2; ++i)
                                held (from + i * each, each - 0.02, fourth, E::slowBend, 3.0f);
                        }
                        else if (kind == 5)
                        {
                            auto idx = nearestIndex (pool, mid + 14.0);
                            auto k = 0;
                            for (auto x = from; x < to - 1.0e-9; x += g, ++k, --idx)
                            {
                                const auto pitch = juce::jmax (low + 12, clampPool (pool, idx));
                                duet (x, g, pitch, pitch - 12, k % 4 == 0, E::dive, (float) (1 + (k % 3)));
                            }
                        }
                        else
                        {
                            const auto top = nearPc (ownT + 7, mid + 7.0);
                            held (from, to - from - 0.02, top, E::vibrato, p.vibrato);
                            plain (from, to - from - 0.02, top - 7, false);
                        }
                    }
                    endAt = std::round (at / 0.5) * 0.5;
                    endPitch = nearPc (ownT + 7, mid + 12.0);
                    endEffect = E::bendBack;
                    endAmount = 5.0f;
                }
                else if (p.writer == Writer::lateCalls)
                {
                    // Three short calls coming in late in the bar, each landing on the fourth bent up into from the minor
                    // third; then one long phrase building to about three and a half notes a beat; bends into chord tones.
                    const auto pool = scaleOn (minorT, { 0, 3, 5, 7, 9, 10 });
                    const auto mid = (double) low + 13.0 + 2.0 * lift;
                    const auto fourth = nearPc (minorT + 5, mid + 4.0);
                    const auto calls = bars >= 8 ? 3 : bars >= 5 ? 2 : 1;
                    const auto slot = 2.0 * bpb;
                    for (auto c = 0; c < calls; ++c)
                    {
                        const auto o = c * slot;
                        const auto entry = o + (bpb >= 3.0 ? 2.0 + 0.25 * (double) ((take + c) % 3 - 1) : bpb * 0.5);
                        const auto length = juce::jmin (6.0, slot - 1.5, 3.0 + c + 0.5 * (double) r.nextInt (3));
                        const auto pickups = 2 + c;
                        for (auto i = 0; i < pickups; ++i)
                            plain (entry + 0.5 * i, 0.48, stepIn (pool, fourth, -(pickups - i)), i == 0);
                        const auto landAt = entry + 0.5 * pickups;
                        bentUp (landAt, entry + length - landAt - 0.02, fourth, 2, true);
                    }
                    // The long phrase: notes on the sixteenths, ever more of them.
                    const auto from = calls * slot + (bpb >= 3.0 ? 2.0 : 0.5);
                    endAt = juce::jmax (from + 1.0, total - juce::jmin (2.0, bpb));
                    std::vector<double> onsets;
                    for (auto x = from; x < endAt - 0.5 - 1.0e-9; x += g)
                    {
                        const auto u = (x - from) / juce::jmax (1.0, endAt - from);
                        const auto perBeat = 1.0 + 2.5 * std::pow (u, 1.5);
                        if (onsets.empty() || r.nextDouble() < perBeat * g)
                            onsets.push_back (x);
                    }
                    auto idx = nearestIndex (pool, mid);
                    for (size_t i = 0; i < onsets.size(); ++i)
                    {
                        const auto x = onsets[i];
                        const auto next = i + 1 < onsets.size() ? onsets[i + 1] : endAt;
                        const auto len = juce::jmin (2.0, next - x) - 0.02;
                        idx += r.nextFloat() < 0.55f ? 1 : -1;
                        idx = juce::jlimit (nearestIndex (pool, mid - 5.0), nearestIndex (pool, mid + 12.0), idx);
                        const auto pitch = clampPool (pool, idx);
                        if (len >= 0.9 && r.nextFloat() < 0.7f)
                        {
                            // Into a chord tone: the fifth from the fourth, the root from the flat seven, the fourth from the
                            // minor third (whole steps), the flat seven from the sixth (a half step).
                            const auto pick = r.nextFloat();
                            const auto s = pick < 0.3f ? 7 : pick < 0.6f ? 0 : pick < 0.85f ? 5 : 10;
                            bentUp (x, len, nearPc (minorT + s, (double) pitch), s == 10 ? 1 : 2, true);
                            if (r.nextFloat() < 0.15f)
                                plain (x, len, notes.back().pitch - 4, false);   // (a major-third double stop)
                        }
                        else
                            plain (x, len, pitch, onBeat (x));
                    }
                    endPitch = nearPc (minorT, mid + 5.0) - 2;   // (the flat seven, bent slowly up into the root)
                    endEffect = E::slowBend;
                    endAmount = 2.0f;
                }
                else if (p.writer == Writer::cellsUp)
                {
                    // In eight-bar rounds: a stream of four-note cells (each played three or four times, then a scale
                    // step up), a held note shaken very wide, a long low note, two short climbs to the top held and shaken.
                    const auto pool = scaleOn (minorT, { 0, 2, 3, 5, 6, 7, 10 });
                    const auto unitBars = bars >= 8 ? 8 : bars;
                    const auto cg = runGrid (1.0 / 6.0);
                    const int cells[4][4] = { { 0, 1, 2, 1 }, { 0, 2, 1, 2 }, { 0, 1, 2, 3 }, { 2, 1, 0, 1 } };
                    const auto top = nearPc (minorT, juce::jmin ((double) high - 2.0, (double) low + 29.0));
                    for (auto ub = 0; ub < bars; ub += unitBars)
                    {
                        const auto ue = juce::jmin (bars, ub + unitBars);
                        const auto o = ub * bpb, e = ue == bars ? total : ue * bpb;
                        const auto L = ue - ub;
                        const auto streamBars = juce::jlimit (1, juce::jmax (1, L - 1), juce::roundToInt (3.0 * L / 8.0));
                        const auto streamEnd = o + streamBars * bpb;
                        const auto start = nearestIndex (pool, (double) low + 3.0 + lift);
                        auto idx = start;
                        const auto repeats = 3 + take % 2;
                        auto k = 0, played = 0;
                        for (auto x = o; x < streamEnd - 1.0e-9; x += cg, ++k)
                        {
                            if (k == 4) { k = 0; if (++played == repeats) { played = 0; ++idx; } }
                            if (clampPool (pool, idx + 3) > low + 27 || idx + 3 >= (int) pool.size())
                                idx = start;
                            plain (x, cg, clampPool (pool, idx + cells[take][k]), k == 0);
                        }
                        const auto R = e - streamEnd;
                        const auto f = R / 15.0;
                        const auto snap = [] (double v) { return std::round (v / 0.25) * 0.25; };
                        auto x = streamEnd;
                        if (R >= 6.0)
                        {
                            const auto h1 = snap (2.7 * f), h2 = snap (4.8 * f);
                            held (x, h1 - 0.02, nearPc (minorT + 7, (double) low + 19.0), E::wobble, 1.75f);
                            x += h1;
                            held (x, h2 - 0.02, nearPc (minorT, (double) low + 2.0), E::vibrato, p.vibrato);
                            x += h2;
                            // The first short climb into a held note.
                            auto ci = nearestIndex (pool, (double) low + 8.0);
                            for (auto i = 0; i < 7; ++i, x += g)
                                plain (x, g, clampPool (pool, ci + i), i == 0);
                            const auto h3 = juce::jmax (1.0, snap (1.5 * f));
                            held (x, h3 - 0.02, clampPool (pool, ci + 7), E::vibrato, p.vibrato);
                            x += h3;
                        }
                        // The second climb, to the top.
                        auto ci = nearestIndex (pool, (double) top - 2.0) - 7;
                        for (auto i = 0; i < 7 && x < e - 1.5; ++i, x += g)
                            plain (x, g, clampPool (pool, ci + i), i == 0);
                        if (ue == bars)
                        {
                            endAt = x;
                            endPitch = top;
                            endEffect = E::wobble;
                            endAmount = 1.5f;
                        }
                        else if (e - x > 0.5)
                            held (x, e - x - 0.02, top, E::wobble, 1.5f);
                    }
                }
                else if (p.writer == Writer::stopTime)
                {
                    // An octave tremolo near the top bent up a whole step, then held double stops one every other bar
                    // (where the band stops), a short run down and a minor-third shake between, a last double stop.
                    const auto pool = scaleOn (minorT, { 0, 1, 3, 5, 7, 10 });
                    const auto top = nearPc (minorT, (double) high - 6.0 + lift);
                    const auto mid = (double) low + 16.0 + 2.0 * lift;
                    const auto screamEnd = juce::jmin (bpb, total - 1.0);
                    if (shortestStep > 0.13)
                    {
                        held (0.0, screamEnd - 0.02, top - 2, E::bend, 2.0f);
                        notes.back().technique = LineNote::Technique::tremolo;
                        plain (0.0, screamEnd - 0.02, top - 14, false);
                        notes.back().technique = LineNote::Technique::tremolo;
                    }
                    else
                    {
                        // (the bend written in steps: a sampled guitar's tremolo restrikes each note)
                        auto k = 0;
                        for (auto x = 0.0; x < screamEnd - 1.0e-9; x += g, ++k)
                        {
                            const auto pitch = x < 1.0 - 1.0e-9 ? top - 2 : top;
                            plain (x, g, pitch, k % 4 == 0);
                            plain (x, g, pitch - 12, false);
                        }
                    }
                    auto runDone = false, shakeDone = false;
                    auto dyad = take;
                    for (auto b = 1; b < bars - 1; ++b)
                    {
                        const auto o = b * bpb;
                        if (b % 2 == 1)
                        {
                            const auto length = juce::jmin (bpb, 2.0 + 0.5 * (b % 4 == 1 ? 1 : 0)) - 0.02;
                            const auto n = stepIn (pool, nearPc (minorT + (dyad % 2 == 0 ? 7 : 0), mid + 5.0), 0);
                            switch (dyad++ % 3)
                            {
                                case 0: held (o, length, n, E::vibrato, p.vibrato); plain (o, length, n - 5, false); break;
                                case 1: held (o, length, n, E::vibrato, p.vibrato); plain (o, length, n - 12, false); break;
                                default: held (o, length, n, E::vibrato, p.vibrato); put (o, length, n - 2, tAt (o), false, E::bend, 2.0f, true); break;
                            }
                        }
                        else if (! runDone && bpb >= 3.0)
                        {
                            const auto i0 = nearestIndex (pool, mid + 9.0);
                            for (auto i = 0; i < 5; ++i)
                                plain (o + bpb - 1.5 + i * g, g, clampPool (pool, i0 - i), i == 0);
                            runDone = true;
                        }
                        else if (! shakeDone && bpb >= 3.0)
                        {
                            const auto n = nearPc (minorT, mid + 5.0);
                            auto k = 0;
                            for (auto x = o + bpb - 1.0; x < o + bpb - 1.0e-9; x += g, ++k)
                                plain (x, g, k % 2 == 0 ? n : n + 3, k == 0);
                            shakeDone = true;
                        }
                    }
                    endAt = bars >= 2 ? lastBarAt : juce::jmax (screamEnd, total - 1.5);
                    endPitch = nearPc (minorT, mid + 5.0);
                    endStack.push_back ({ -5, false });   // (the last double stop: a fourth under)
                }
                else if (p.writer == Writer::chordStabs)
                {
                    // A two-beat sixteenth pickup into a held four-note seventh chord of the chord there, up to three
                    // times (the last answered by the root), a short line into the root, then scale runs each landing on
                    // a held note a step higher; the last note the second.
                    const auto pool = scaleOn (minorT, { 0, 2, 3, 5, 7, 8, 10 });
                    const auto t0 = (double) nearPc (minorT, (double) low + 7.0 + 2.0 * lift);
                    auto units = bars >= 10 ? 3 : bars >= 7 ? 2 : 1;
                    const auto part2 = bars >= 5 ? 1 : 0;
                    if (2 * units + part2 >= bars)
                        units = juce::jmax (0, (bars - part2 - 1) / 2);
                    for (auto u = 0; u < units; ++u)
                    {
                        const auto o = 2 * u * bpb;
                        const auto pickupAt = o + juce::jmax (0.0, bpb - 2.0);
                        auto i0 = nearestIndex (pool, t0 - 1.0);
                        auto k = 0;
                        for (auto x = pickupAt; x < o + bpb - 1.0e-9; x += g, ++k)
                            plain (x, g, clampPool (pool, i0 + k / 2 + (k % 2)), k % 4 == 0);
                        const auto chordAtBeat = o + bpb;
                        const auto& c = chordAt (chordAtBeat).chord;
                        const auto rootP = nearPc (c.root, t0 + 3.0);
                        const auto third = c.type == Chord::Type::minor || c.type == Chord::Type::diminished ? 3 : 4;
                        const auto length = juce::jmin (3.0 + (u % 2), bpb) - 0.02;
                        for (const auto s : { 0, third, 7, 10 })
                            put (chordAtBeat, length, juce::jmin (high, rootP + s), tAt (chordAtBeat), s == 0, s == 10 ? E::vibrato : E::none,
                                 s == 10 ? p.vibrato : 0.0f, false);
                        if (u == units - 1)
                        {
                            const auto answerAt = chordAtBeat + length + 0.52;
                            const auto answerEnd = 2 * (u + 1) * bpb;
                            if (answerEnd - answerAt >= 1.0)
                                held (answerAt, answerEnd - answerAt - 0.02, nearPc (minorT, t0 + 3.0), E::vibrato, p.vibrato);
                        }
                    }
                    auto at = 2 * units * bpb;
                    if (part2 > 0)
                    {
                        const auto i0 = nearestIndex (pool, t0 + 10.0);
                        const auto lineAt = at + juce::jmin (1.0, bpb * 0.25);
                        const auto lineEnd = at + juce::jmax (1.0, bpb - 1.0);
                        auto k = 0;
                        for (auto x = lineAt; x < lineEnd - 1.0e-9; x += g, ++k)
                            plain (x, g, clampPool (pool, i0 + (k < 4 ? k : 6 - k)), k % 4 == 0);
                        held (lineEnd, at + bpb - lineEnd - 0.02, nearPc (minorT, t0 + 12.0), E::vibrato, p.vibrato);
                        at += bpb;
                    }
                    const auto runsBars = juce::jmax (1, bars - 2 * units - part2);
                    const auto runs = juce::jlimit (1, 4, runsBars / 2);
                    const auto slotBeats = (total - at) / runs;
                    auto i0 = nearestIndex (pool, t0 + 12.0);
                    for (auto q = 0; q < runs; ++q, ++i0)
                    {
                        const auto o = at + q * slotBeats;
                        const auto count = 8 + (take + q) % 3;
                        auto x = o + 1.0;
                        for (auto i = 0; i < count; ++i, x += g)
                            plain (x, g, clampPool (pool, i0 + (i < count / 2 + 2 ? i : count - i)), i % 4 == 0);
                        const auto landing = clampPool (pool, i0 + 3);
                        if (q == runs - 1)
                        {
                            endAt = juce::jmin (x, total - 1.0);
                            endPitch = nearPc (minorT + 2, (double) landing);
                        }
                        else
                            held (x, o + slotBeats - x - 0.02, landing, E::vibrato, p.vibrato);
                    }
                }
                else if (p.writer == Writer::bluesCurls)
                {
                    // The minor pentatonic on the key's tonic, in the octave under it (up to a minor third over it);
                    // eighths and sixteenths with triplets now and then, many off the beat; small curls on the fourth,
                    // sixth and tenth double stops; busiest two-thirds through, two slow bars, a short burst, the root.
                    const auto T = nearPc (ownT, (double) low + 15.0 + lift);
                    const auto pool = poolOf ({ pcOf (ownT), pcOf (ownT + 3), pcOf (ownT + 5), pcOf (ownT + 7), pcOf (ownT + 10) },
                                              juce::jmax (low, T - 12), juce::jmin (high, T + 3));
                    const auto tailFrom = bars >= 4 ? total - 2.0 * bpb : juce::jmax (0.0, total - bpb);
                    const auto burstFrom = bars >= 6 ? tailFrom - bpb : tailFrom;
                    const auto slowFrom = bars >= 8 ? burstFrom - 2.0 * bpb : burstFrom;
                    const auto canTriplet = gridFor (1.0 / 3.0) < 0.34;
                    const auto canSixteenth = g <= 0.26;
                    std::vector<double> onsets;
                    for (auto beat = 0.0; beat < slowFrom - 1.0e-9; beat += 1.0)
                    {
                        const auto u = beat / juce::jmax (1.0, slowFrom);
                        const auto d = 1.2 + 1.6 * std::exp (-std::pow ((u - 0.667) / 0.25, 2.0));
                        auto count = (int) d + (r.nextDouble() < d - std::floor (d) ? 1 : 0);
                        std::vector<double> cell;
                        if (count >= 3 && canTriplet && r.nextFloat() < 0.2f) cell = { 0.0, 1.0 / 3.0, 2.0 / 3.0 };
                        else if (count >= 4 && canSixteenth) cell = { 0.0, 0.25, 0.5, 0.75 };
                        else if (count == 3 && canSixteenth) cell = r.nextBool() ? std::vector<double> { 0.0, 0.5, 0.75 } : std::vector<double> { 0.0, 0.25, 0.5 };
                        else if (count >= 2) cell = r.nextFloat() < 0.6f || ! canSixteenth ? std::vector<double> { 0.0, 0.5 } : std::vector<double> { 0.5, 0.75 };
                        else cell = { r.nextFloat() < 0.55f ? 0.5 : 0.0 };
                        for (const auto c : cell)
                            onsets.push_back (beat + c);
                    }
                    auto idx = nearestIndex (pool, (double) T - 5.0);
                    for (size_t i = 0; i < onsets.size(); ++i)
                    {
                        const auto x = onsets[i];
                        const auto next = i + 1 < onsets.size() ? onsets[i + 1] : slowFrom;
                        const auto len = juce::jmin (1.5, next - x) - 0.02;
                        const auto u = x / juce::jmax (1.0, slowFrom);
                        const auto aim = (double) T - 10.0 + 13.0 * (u < 0.667 ? u / 0.667 : 1.0 - (u - 0.667) / 0.333 * 0.7);
                        const auto here = (double) clampPool (pool, idx);
                        idx += here < aim - 1.0 ? 1 : here > aim + 1.0 ? -1 : (r.nextBool() ? 1 : -1);
                        idx = juce::jlimit (0, (int) pool.size() - 1, idx);
                        auto pitch = clampPool (pool, idx);
                        const auto pc = pcOf (pitch - ownT);
                        if (pc == 3 && r.nextFloat() < 0.35f) pitch += 1;        // (the major third touched)
                        else if (pc == 10 && r.nextFloat() < 0.3f) pitch -= 1;   // (and the sixth)
                        auto effect = E::none;
                        auto amount = 0.0f;
                        if (len >= 0.45 && r.nextFloat() < 0.4f)
                        {
                            if (pc == 5) { effect = E::bend; amount = 1.0f; }                                   // (the fourth curled)
                            else if (pc == 10) { effect = E::bend; amount = r.nextFloat() < 0.3f ? 2.0f : 1.0f; }
                            else if (pc == 3 && r.nextFloat() < 0.4f) { effect = E::bend; amount = 2.0f; }
                            else if (pc == 9) { effect = E::bend; amount = 1.0f; }
                        }
                        put (x, len, pitch, tAt (x), onBeat (x), effect, amount, false);
                        if (effect == E::none && len >= 0.45 && r.nextFloat() < 0.1f)
                            put (x, len, pitch + (r.nextBool() ? 9 : 15), tAt (x), false, E::none, 0.0f, true);   // (a sixth or tenth over)
                    }
                    // Two slow bars, a short burst falling, the root held two bars.
                    auto sIdx = nearestIndex (pool, (double) T);
                    for (auto x = slowFrom; x < burstFrom - 1.0e-9; x += bpb)
                    {
                        plain (x, 0.98, clampPool (pool, sIdx), true);
                        plain (x + 1.0, 0.98, clampPool (pool, sIdx - 1), false);
                        if (bpb >= 3.0)
                            held (x + 2.0, bpb - 2.02, clampPool (pool, sIdx - 2), E::vibrato, p.vibrato);
                        sIdx -= 1;
                    }
                    auto k = 0;
                    for (auto x = burstFrom; x < tailFrom - 1.0e-9; x += g, ++k)
                        plain (x, g, clampPool (pool, (int) pool.size() - 1 - k / 2 - (k % 2)), k % 4 == 0);
                    endAt = tailFrom;
                    endPitch = T - 12 >= low ? T - 12 : T;
                }
                else if (p.writer == Writer::pickupQuarter)
                {
                    // One cell again and again with new notes: three sixteenths into a quarter on the beat, shaken; a run
                    // down and a long note halfway; one held bend near the end; a top note rung for the last quarter.
                    const auto pool = scaleOn (minorT, { 0, 2, 3, 5, 7, 10 });
                    const auto mid = (double) low + 14.0 + 2.0 * lift;
                    const auto ringFrom = bars > 4 ? juce::jmax (bpb, std::floor (0.75 * bars) * bpb) : lastBarAt;
                    const auto bendAt = ringFrom - 2.0;
                    const auto halfway = std::round (0.5 * bars) * bpb;
                    const auto runEnd = halfway + 6.0 * g;
                    const auto longEnd = runEnd + 3.0;
                    auto target = nearestIndex (pool, mid);
                    for (auto x = 1.0; x < bendAt - 1.0e-9; x += 2.0)
                    {
                        if (x - 0.75 < longEnd && x + 1.0 > halfway)
                            continue;
                        const auto from = clampPool (pool, target);
                        target += r.nextInt (5) - 2;
                        target = juce::jlimit (nearestIndex (pool, mid - 5.0), nearestIndex (pool, mid + 9.0), target);
                        for (auto i = 0; i < 3; ++i)
                        {
                            const auto pick = x - 0.75 + i * 0.25;
                            if (g <= 0.26 || i != 1)
                                plain (pick, juce::jmax (g, 0.25) - 0.02, stepIn (pool, from, (i + 1) * (target >= nearestIndex (pool, (double) from) ? 1 : -1)), i == 0);
                        }
                        held (x, 0.98, clampPool (pool, target), E::vibrato, p.vibrato);
                    }
                    if (halfway + 4.0 < bendAt)
                    {
                        const auto i0 = nearestIndex (pool, mid + 7.0);
                        for (auto i = 0; i < 6; ++i)
                            plain (halfway + i * g, g, clampPool (pool, i0 - i), i == 0);
                        held (runEnd, 2.98, clampPool (pool, i0 - 6), E::vibrato, p.vibrato);
                    }
                    if (bendAt >= 2.0)
                        bentUp (bendAt, 1.98, nearPc (minorT + 7, mid + 3.0), 2, false);
                    endAt = ringFrom;
                    endPitch = juce::jmin (high - 1, nearPc (minorT + 3, (double) nearPc (minorT, mid) + 15.0));
                }
                else if (p.writer == Writer::unpluggedStream)
                {
                    // A continuous line (no rest over half a beat), each bar entered on the and of one or on beat two
                    // (the note before tied over), in four-bar arches each ending lower; small bends on the fourth only.
                    const auto pool = scaleOn (minorT, { 0, 2, 3, 5, 7, 10 });
                    const auto slow = bpm > 0.0 && bpm < 70.0;
                    const auto start = (double) low + 12.0 + 2.0 * lift;
                    const auto endLength = juce::jlimit (1.5, 4.5, 1.5 + 1.0 * take);
                    endAt = juce::jmax (0.5, std::round ((total - endLength) / 0.5) * 0.5);
                    std::vector<double> onsets;
                    for (auto b = 0; b < bars; ++b)
                    {
                        const auto o = b * bpb;
                        auto x = o + (r.nextFloat() < 0.7f ? 0.5 : 1.0);
                        while (x < o + bpb - 1.0e-9 && x < endAt - 1.0e-9)
                        {
                            onsets.push_back (x);
                            const auto pick = r.nextFloat();
                            auto d = slow || g <= 0.26 ? (pick < 0.45f ? 0.5 : pick < 0.8f ? 0.25 : pick < 0.92f ? 1.0 : 0.75) : (pick < 0.85f ? 0.5 : 1.0);
                            if (slow)
                                d = g;
                            if (d == 0.25 && ! slow)
                            {
                                onsets.push_back (x + 0.25);   // (sixteenths in pairs)
                                d = 0.5;
                            }
                            x += d;
                        }
                    }
                    onsets.erase (std::remove_if (onsets.begin(), onsets.end(), [endAt] (double x) { return x >= endAt - 1.0e-6; }), onsets.end());
                    auto pitch = nearestOf (pool, start, low, high);
                    auto bendsLeft = juce::jlimit (5, 9, juce::roundToInt (7.0 * bars / 8.0));
                    for (size_t i = 0; i < onsets.size(); ++i)
                    {
                        const auto x = onsets[i];
                        const auto next = i + 1 < onsets.size() ? onsets[i + 1] : endAt;
                        const auto len = next - x - 0.02;
                        const auto arch = std::floor (x / (4.0 * bpb));
                        const auto phase = std::fmod (x, 4.0 * bpb) / (4.0 * bpb);
                        const auto up = phase < 0.5 ? phase * 2.0 : 2.0 - 2.0 * phase;
                        const auto aim = start - 2.0 * arch + 10.0 * up;
                        const auto pick = r.nextFloat();
                        const auto steps = pick < 0.6f ? 1 : pick < 0.75f ? 2 : 0;
                        const auto dir = pitch < aim - 1.0 ? 1 : pitch > aim + 1.0 ? -1 : (r.nextBool() ? 1 : -1);
                        pitch = stepIn (pool, pitch, steps * dir);
                        if (pcOf (pitch - minorT) == 7 && r.nextFloat() < 0.6f)
                            pitch = stepIn (pool, pitch, dir);   // (the fifth rare)
                        if (bendsLeft > 0 && len >= 0.45 && pcOf (pitch - minorT) == 5 && r.nextFloat() < 0.5f)
                        {
                            put (x, len, pitch, tAt (x), onBeat (x), E::bend, r.nextBool() ? 1.0f : 2.0f, false);
                            --bendsLeft;
                        }
                        else
                            plain (x, len, pitch, onBeat (x));
                    }
                    const int ends[] = { 0, 3, 5 };
                    endPitch = nearPc (minorT + ends[take % 3], (double) pitch);
                }
                else if (p.writer == Writer::tripletHammer)
                {
                    // One note hammered in quarter-note triplets across the bar lines, then in eighth triplets; then a
                    // falling major pentatonic tune (with the fourth) in eighths and quarter triplets, one long hold.
                    const auto hammerPc = key0.minor ? minorT + 7 : ownT + 9;
                    const auto relMajor = key0.minor ? minorT + 3 : ownT;
                    const auto pool = scaleOn (relMajor, { 0, 2, 4, 5, 7, 9 });
                    const auto note = nearPc (hammerPc, (double) low + 17.0 + 2.0 * lift);
                    const auto qt = gridFor (2.0 / 3.0), et = gridFor (1.0 / 3.0);
                    const auto hammerEnd = juce::jlimit (bpb, juce::jmax (bpb, total - 2.0 * bpb), std::round (0.4 * bars) * bpb);
                    const auto tightAt = juce::jmin (hammerEnd - bpb * 0.5, juce::jmax (bpb * 0.5, std::round (0.25 * bars) * bpb));
                    auto x = 0.0;
                    auto k = 0;
                    for (; x < tightAt - 1.0e-9; x += qt, ++k)
                        plain (x, qt - 0.04, note, k % 3 == 0);
                    for (; x < hammerEnd - 1.0e-9; x += et, ++k)
                        plain (x, et - 0.02, note, k % 3 == 0);
                    endAt = juce::jmax (hammerEnd + 1.0, total - juce::jmin (bpb, 3.0));
                    x = std::ceil (x / 0.5 - 1.0e-6) * 0.5 + 0.5;
                    auto phraseNo = 0;
                    auto lastPitch = note;
                    while (x < endAt - 2.0)
                    {
                        auto idx = nearestIndex (pool, (double) note + 7.0) - phraseNo % 2;
                        const auto count = 4 + r.nextInt (3);
                        for (auto i = 0; i < count && x < endAt - 1.5; ++i, --idx)
                        {
                            const auto triplets = (i + phraseNo) % 4 == 2 && x + 2.0 <= endAt - 1.5;
                            if (triplets)
                            {
                                for (auto j = 0; j < 3; ++j, --idx)
                                    plain (x + j * qt, qt - 0.04, clampPool (pool, idx), j == 0);
                                x += 3.0 * qt;
                                ++idx;
                            }
                            else
                            {
                                plain (x, 0.48, clampPool (pool, idx), onBeat (x));
                                x += 0.5;
                            }
                            lastPitch = clampPool (pool, idx);
                        }
                        const auto hold = juce::jmin (phraseNo == 1 ? 3.0 : 1.5, juce::jmax (0.5, endAt - x - 0.5));
                        held (x, hold - 0.02, clampPool (pool, idx), E::vibrato, p.vibrato);
                        lastPitch = clampPool (pool, idx);
                        x += hold + 0.5;
                        ++phraseNo;
                    }
                    endPitch = nearPc (key0.minor ? minorT + 3 : ownT + 9, (double) lastPitch);
                }
                else if (p.writer == Writer::tuneDown)
                {
                    // A low tune in two-bar units, A A' A A' then B (the second and minor third rocking) four times, each
                    // an exact copy; a long note on the and of four tied over each bar line; ornaments on the long notes.
                    const auto L = nearPc (minorT, (double) low + 12.0);
                    const auto pool = poolOf ({ pcOf (minorT), pcOf (minorT + 2), pcOf (minorT + 3), pcOf (minorT + 5), pcOf (minorT + 7), pcOf (minorT + 10) },
                                              L + 2, juce::jmin (high, L + 12));
                    const double at[] = { 1.0, 2.5, 3.0, 3.5, 5.0, 5.5, 6.5, 7.5 };
                    const double len[] = { 1.48, 0.48, 0.48, 1.48, 0.48, 0.98, 0.98, 1.48 };
                    struct N { double at, length; int pitch; E effect; float amount; };
                    const auto& c0 = chordAt (0.0).chord;
                    const auto phraseEnd = [&] (int pc, double around) { return nearestOf ({ pcOf (pc) }, around, L + 2, L + 12); };
                    const auto topA = pool.empty() ? L + 12 : pool.back();
                    std::vector<N> A, A2, Bu;
                    {
                        const int contours[4][8] = { { 0, -1, -2, 0, -1, 1, 0, 0 }, { 0, -2, 1, 0, -1, -1, 1, 0 },
                                                     { 0, -1, -1, 0, 1, -2, 1, 0 }, { 0, -3, 1, 0, -1, 2, -1, 0 } };
                        const auto& steps = contours[take];
                        auto idx = (int) pool.size() - 1 + juce::jmin (0, lift);
                        for (auto i = 0; i < 8; ++i)
                        {
                            idx += steps[i];
                            auto pitch = clampPool (pool, idx);
                            auto effect = E::none;
                            auto amount = 0.0f;
                            if (i == 0) { pitch = topA; effect = E::dive; amount = 7.0f; }               // (the fall from the top)
                            if (i == 3) { pitch = phraseEnd (minorT + 5, (double) pitch); effect = E::bendBack; amount = 2.0f; idx = nearestIndex (pool, (double) pitch); }
                            if (i == 7) { pitch = phraseEnd (c0.root + 7, (double) pitch); effect = E::dive; amount = 1.0f; }   // (the end dipped)
                            A.push_back ({ scaled (at[i]), len[i] * bpb / 4.0, pitch, effect, amount });
                        }
                        A2 = A;
                        A2[5].pitch = stepIn (pool, A[4].pitch, -1);
                        A2[6].pitch = stepIn (pool, A[4].pitch, -2);
                        A2[7].pitch = phraseEnd (c0.root + 10, (double) A2[6].pitch);
                    }
                    {
                        const auto second = phraseEnd (minorT + 2, (double) L + 2.0);
                        const auto third = phraseEnd (minorT + 3, (double) second + 1.0);
                        for (auto i = 0; i < 8; ++i)
                        {
                            const auto longOne = len[i] > 1.0;
                            Bu.push_back ({ scaled (at[i]), len[i] * bpb / 4.0, i % 2 == 0 ? third : second,
                                            longOne ? E::fastWobble : E::none, longOne ? 1.5f : 0.0f });
                        }
                    }
                    const auto unitBeats = 2.0 * bpb;
                    const auto units = juce::jmax (1, bars / 2);
                    const auto firstHalf = (units + 1) / 2;
                    const auto finalAt = bars >= 2 ? lastBarAt + bpb / 4.0 : juce::jmax (0.0, total - 1.0);
                    for (auto u = 0; u < units; ++u)
                    {
                        const auto& unit = u >= firstHalf ? Bu : u % 2 == 0 ? A : A2;
                        for (const auto& n : unit)
                        {
                            const auto x = u * unitBeats + n.at;
                            if (x < finalAt - 1.0e-6)
                                put (x, juce::jmin (n.length - 0.02, finalAt - x - 0.02), n.pitch, tAt (x), n.at < 1.0e-6 || n.at == 1.0, n.effect, n.amount, false);
                        }
                    }
                    endAt = finalAt;
                    const auto& lc = chordAt (endAt).chord;
                    const auto inTune = nearestOf ({ pcOf (lc.root + 7) }, (double) L + 7.0, L + 2, L + 12);
                    endPitch = inTune - 12 >= low ? inTune - 12 : inTune;   // (the last bar an octave lower)
                }
                else if (p.writer == Writer::warpedRiff)
                {
                    // Three notes high up in one-bar cells, each opening and ending on a long note; a four-bar cycle the
                    // same to the end; most notes shimmering, one pre-bend let down a cycle, two dips that stay down.
                    const auto T = juce::jlimit (low, juce::jmax (low, high - 10), nearPc (minorT, (double) tuning.strings.front() + 24.0));
                    const auto F = T + 7;
                    const auto S = T + 10 <= high ? T + 10 : T - 2;
                    const int cellPitches[4][5] = { { T, F, S, F, T }, { T, S, F, T, F }, { T, F, T, S, F }, { S, F, T, F, T } };
                    const auto five = g <= 0.26;
                    const auto cycleBars = bars > 1 ? bars - 1 : 1;
                    for (auto b = 0; b < cycleBars; ++b)
                    {
                        const auto o = b * bpb;
                        const auto c = (b + take) % 4;
                        const auto withFive = five && c % 2 == 1;
                        std::vector<std::pair<double, double>> rhythm = withFive
                            ? std::vector<std::pair<double, double>> { { 0.0, 1.48 }, { 1.5, 0.48 }, { 2.0, 0.23 }, { 2.25, 0.23 }, { 2.5, 1.48 } }
                            : std::vector<std::pair<double, double>> { { 0.0, 1.48 }, { 1.5, 0.48 }, { 2.0, 0.48 }, { 2.5, 1.48 } };
                        for (size_t i = 0; i < rhythm.size(); ++i)
                        {
                            const auto x = o + scaled (rhythm[i].first);
                            const auto length = rhythm[i].second * bpb / 4.0;
                            const auto pitch = cellPitches[c][i];
                            const auto last = i + 1 == rhythm.size();
                            auto effect = E::shimmer;
                            auto amount = 0.4f;
                            if (last && c == 1) { effect = E::release; amount = 2.0f; }          // (a pre-bend let down, once a cycle)
                            else if (last && (c == 0 || c == 2)) { effect = E::fallOff; amount = 4.0f; }   // (a dip that stays down, twice)
                            else if ((i + c) % 5 == 3) { effect = E::none; amount = 0.0f; }
                            put (x, length, pitch, tAt (x), i == 0, effect, amount, false);
                        }
                    }
                    endAt = bars > 1 ? lastBarAt : juce::jmax (0.0, total - 1.0);
                    endPitch = F;
                    endEffect = E::shimmer;
                    endAmount = 0.4f;
                }
                else if (p.writer == Writer::sungTwice)
                {
                    // A small tune of short phrases (most coming in as pickups), struck again and stepping, half-step turns
                    // on held notes, two chromatic climbs into the top; played twice, its last bars changed to land on the
                    // tonic; doubled an octave down by the second guitar.
                    const auto T = nearPc (minorT, (double) low + 23.0 + lift);   // (ten semitones round it, an octave over that free)
                    const auto pool = poolOf ({ pcOf (minorT), pcOf (minorT + 1), pcOf (minorT + 3), pcOf (minorT + 5), pcOf (minorT + 7),
                                                pcOf (minorT + 8), pcOf (minorT + 10) }, juce::jmax (low + 12, T - 5), juce::jmin (high, T + 5));
                    const auto onBeatPcs = std::vector<int> { pcOf (minorT), pcOf (minorT + 7), pcOf (minorT + 5) };
                    const auto tuneBars = bars >= 4 ? bars / 2 : bars;
                    const auto tuneBeats = tuneBars * bpb;
                    const auto tg = runGrid (1.0 / 6.0);
                    const auto detached = juce::jmax (0.25, g);
                    struct N { double at, length; int pitch; };
                    std::vector<N> tune;
                    auto x = 0.5;
                    auto pitch = T;
                    auto phrase = 0, turns = 0, climbs = 0;
                    while (x < tuneBeats - 1.0)
                    {
                        if (r.nextFloat() < 0.6f)
                        {
                            // A pickup: in on the and of four (half a beat before the bar line) or the and of one.
                            const auto bar = std::floor (x / bpb + 1.0e-6);
                            const auto pick = r.nextBool() ? (bar + 1) * bpb - 0.5 : bar * bpb + 0.5;
                            x = pick >= x - 1.0e-9 ? pick : (bar + 1) * bpb + 0.5;
                        }
                        if (x >= tuneBeats - 1.0)
                            break;
                        const auto climb = climbs < 2 && (phrase == 1 || phrase == 4);
                        const auto topNote = juce::jmax (pool.empty() ? T : pool.back(), low + 18);   // (room for the climb's octave under)
                        if (climb && x + 6.0 * g + 1.0 < tuneBeats)
                        {
                            for (auto i = 0; i < 6; ++i)
                                tune.push_back ({ x + i * g, g - 0.02, topNote - 6 + i });
                            x += 6.0 * g;
                            tune.push_back ({ x, 1.0 - 0.02, topNote });
                            pitch = topNote;
                            x += 1.0 + 0.5 + 0.5 * r.nextInt (3);
                            ++climbs;
                            ++phrase;
                            continue;
                        }
                        const auto count = 1 + r.nextInt (7);
                        for (auto i = 0; i < count && x < tuneBeats - 1.0; ++i)
                        {
                            const auto last = i == count - 1;
                            if (onBeat (x))
                                pitch = nearestOf (onBeatPcs, (double) pitch, juce::jmax (low + 12, T - 5), T + 5);
                            else if (r.nextBool())
                                pitch = stepIn (pool, pitch, r.nextBool() ? 1 : -1);
                            if (last && turns < 4 && x + 3.0 * tg + 1.0 < tuneBeats)
                            {
                                // A half-step turn into the held note.
                                tune.push_back ({ x, tg - 0.02, pitch });
                                tune.push_back ({ x + tg, tg - 0.02, pitch + 1 });
                                tune.push_back ({ x + 2.0 * tg, tg - 0.02, pitch });
                                x += 3.0 * tg;
                                ++turns;
                            }
                            tune.push_back ({ x, last ? 1.0 - 0.02 : detached - 0.02, pitch });
                            x += last ? 1.0 : 0.5;
                        }
                        x += 0.5 + 0.5 * r.nextInt (3);
                        ++phrase;
                    }
                    const auto landFrom = juce::jmax (tuneBeats, total - 2.0 * bpb);
                    for (auto copy = 0; copy < 2; ++copy)
                        for (const auto& n : tune)
                        {
                            const auto at = n.at + copy * tuneBeats;
                            if (at >= landFrom - 1.0e-6 || at >= total - 1.0e-6)
                                continue;
                            const auto length = juce::jmin (n.length, landFrom - at - 0.02);
                            duet (at, length, n.pitch, n.pitch - 12, onBeat (at), E::none, 0.0f);
                        }
                    // The landing: three eighths stepping down onto the tonic.
                    endPitch = T;
                    endAt = juce::jmin (total - 1.0, landFrom + 1.5 + 0.5);
                    for (auto i = 0; i < 3; ++i)
                        if (landFrom + 0.5 + 0.5 * i < endAt - 1.0e-6)
                        {
                            const auto n = stepIn (pool, T, 3 - i);
                            duet (landFrom + 0.5 + 0.5 * i, detached - 0.02, n, n - 12, i == 0, E::none, 0.0f);
                        }
                }
                else if (p.writer == Writer::seesaw)
                {
                    // Quarter notes on the beat seesawing between the chord's low root and a note an octave, fifth or
                    // seventh above, busiest first and dying away; the high ones bent or shaken (one scooped); a chord rung.
                    const auto ringAt = bars >= 4 ? total - 2.0 * bpb : juce::jmax (0.0, total - bpb);
                    auto onTop = take % 2 == 0;
                    auto scooped = false;
                    for (auto beat = 0.0; beat < ringAt - 1.0e-9; beat += 1.0)
                    {
                        const auto u = beat / juce::jmax (1.0, ringAt);
                        const auto d = 1.65 - 1.15 * u;
                        for (const auto into : { 0.0, 0.5 })
                        {
                            if ((into == 0.0 && r.nextDouble() >= juce::jmin (1.0, d)) || (into > 0.0 && (d <= 1.0 || r.nextDouble() >= d - 1.0)))
                                continue;
                            const auto x = beat + into;
                            const auto& c = chordAt (x).chord;
                            const auto rootLow = nearestOf ({ pcOf (c.root) }, (double) low + 3.0, low, high - 12);
                            if (r.nextFloat() < 0.75f)
                                onTop = ! onTop;
                            const auto length = into > 0.0 ? 0.48 : (r.nextDouble() < d - 1.0 ? 0.48 : 0.98);
                            if (! onTop)
                            {
                                plain (x, length, rootLow, into == 0.0);
                                continue;
                            }
                            const int ups[] = { 12, 7, 10 };
                            const auto up = rootLow + ups[r.nextInt (3)];
                            const auto pick = r.nextFloat();
                            if (! scooped && u > 0.3)
                            {
                                held (x, length, up, E::scoop, 1.0f);
                                scooped = true;
                            }
                            else if (pick < 0.4f && length > 0.5)
                                bentUp (x, length, up, 2, false);
                            else if (pick < 0.75f)
                                held (x, length, up, E::wobble, 0.5f);
                            else
                                plain (x, length, up, into == 0.0);
                        }
                    }
                    const auto& lc = chordAt (total - 0.5).chord;
                    endAt = ringAt;
                    endPitch = nearestOf ({ pcOf (lc.root) }, (double) low + 3.0, low, high);
                    const auto third = lc.type == Chord::Type::minor || lc.type == Chord::Type::diminished ? 15 : 16;
                    endStack = { { 7, false }, { 12, false }, { third, false } };
                }
                else if (p.writer == Writer::fourBends)
                {
                    // One note held, bent a whole step and let down; a pickup into a held minor third; two quicker phrases
                    // slid into from below; the peak climbing to the octave; a held minor third; out on power chords.
                    const auto pool = scaleOn (minorT, { 0, 3, 4, 5, 7, 9, 10 });
                    const auto mid = (double) low + 12.0 + 2.0 * lift;
                    const auto f = juce::jmax (0.25, (total - 2.0) / 34.0);
                    const auto at = [f] (double design) { return std::round (design * f / 0.25) * 0.25; };
                    const auto fourth = nearPc (minorT + 5, mid + 5.0);
                    const auto b3 = nearPc (minorT + 3, mid + 3.0);
                    held (0.0, at (5.5) - 0.02, fourth, E::bendBack, 2.0f);
                    const auto landB3 = juce::jmax (at (5.5) + 1.5, at (8.0));
                    for (auto i = 0; i < 3; ++i)
                        plain (landB3 - 1.5 + 0.5 * i, 0.48, stepIn (pool, b3, -(3 - i)), i == 0);
                    held (landB3, juce::jmax (0.5, at (10.0) - landB3) - 0.02, b3, E::vibrato, p.vibrato);
                    // The two quicker phrases.
                    auto lastPitch = b3;
                    const auto quick = [&] (double from, double to, int startPitch, int slide, int climbTo)
                    {
                        auto idx = nearestIndex (pool, (double) startPitch);
                        auto first = true;
                        auto x = from;
                        for (; x < to - 1.0 - 1.0e-9; x += g)
                        {
                            if (! first && r.nextDouble() >= 0.6)
                                continue;
                            if (climbTo > 0)
                                idx += r.nextFloat() < 0.75f ? 1 : -1;
                            else
                                idx += r.nextFloat() < 0.5f ? 1 : -1;
                            if (climbTo > 0)
                                idx = juce::jmin (idx, nearestIndex (pool, (double) climbTo) - 1);
                            idx = juce::jlimit (nearestIndex (pool, mid - 3.0), nearestIndex (pool, mid + 14.0), idx);
                            const auto pitch = clampPool (pool, idx);
                            if (first)
                            {
                                held (x, g * 2.0 - 0.02, pitch, E::slideIn, (float) slide);
                                x += g;   // (it takes two places)
                            }
                            else
                                plain (x, g - 0.02, pitch, onBeat (x));
                            first = false;
                            lastPitch = pitch;
                        }
                        const auto land = climbTo > 0 ? climbTo : lastPitch;
                        held (x, to - x - 0.02, land, E::vibrato, p.vibrato);
                        lastPitch = land;
                    };
                    const auto octave = nearPc (minorT, mid + 12.0);
                    if (at (20.5) > at (10.5) + 2.0)
                        quick (at (10.5), at (20.5), b3 + 2, 9, 0);
                    if (at (30.0) > at (22.0) + 2.0)
                        quick (at (22.0), at (30.0), b3, 12, octave);
                    endAt = juce::jmin (total - 2.5, juce::jmax (at (30.5), landB3 + 1.0));
                    endPitch = b3;
                }
                // (0.246.0) Round ten's solos (the owner's 56 songs: arena rock, ballads; shapes only, our names).
                else if (p.writer == Writer::slideCalls || p.writer == Writer::bendsBursts)
                {
                    // Calls: a note slid into, a few eighths (a burst of sixteenths for BURSTS), a bent landing on the chord.
                    const auto bursts = p.writer == Writer::bendsBursts;
                    const auto pool = scaleOn (minorT, { 0, 3, 5, bursts ? 7 : 6, 7, 10 });
                    const auto mid = (double) low + 12.0 + 2.0 * lift;
                    endAt = juce::jmax (0.0, total - juce::jmin (bpb, 4.0));
                    const auto phrases = juce::jmax (1, (int) std::floor (endAt / (2.0 * bpb) + 1.0e-6));
                    for (int ph = 0; ph < phrases; ++ph)
                    {
                        const auto x0 = ph * 2.0 * bpb + (ph % 2 == 1 ? 0.5 : 1.0);
                        const auto stop = juce::jmin (endAt, (ph + 1) * 2.0 * bpb) - 0.02;
                        if (x0 >= stop - 1.0)
                            continue;
                        auto pitch = nearPc (chordAt (x0).chord.root, mid + 2.0 * (ph % 3));
                        if (bursts && ph % 2 == 0)
                        {
                            bentUp (x0, juce::jmin (2.0, stop - x0) - 0.02, pitch, 2, false);
                            continue;
                        }
                        held (x0, 0.98, pitch, bursts ? E::vibrato : E::slideIn, bursts ? p.vibrato : 2.0f);
                        auto x = x0 + 1.0;
                        const auto count = bursts ? juce::jmin (8, 4 + 2 * ph) : juce::jmin (6, 3 + ph);
                        const auto step = bursts ? g : 0.5;
                        for (int i = 0; i < count && x < stop - 1.5; ++i, x += step)
                        {
                            pitch = stepIn (pool, pitch, r.nextFloat() < (bursts ? 0.75f : 0.5f) ? -1 : 1);
                            plain (x, step - 0.02, pitch, i == 0);
                        }
                        const auto& c = chordAt (x).chord;
                        const auto aim = nearPc (ph % 2 == 0 ? c.root : c.root + 7, (double) pitch);
                        if (stop - x >= 0.75)
                            bentUp (x, juce::jmin (2.5, stop - x), aim, 2, false);
                    }
                    endPitch = nearPc (chordAt (total - 0.5).chord.root, centreAt (endAt));
                }
                else if (p.writer == Writer::twinOctaves || p.writer == Writer::scoopBallad || p.writer == Writer::hookChanges)
                {
                    const auto twin = p.writer == Writer::twinOctaves, scoop = p.writer == Writer::scoopBallad;
                    const auto pool = scaleOn (minorT, { 0, 2, 3, 5, 7, 8, 10 });
                    const auto mid = (double) low + 14.0 + 2.0 * lift;
                    endAt = juce::jmax (0.0, total - juce::jmin (bpb, 4.0));
                    const auto octave = [&] (int pitch) { return pitch + 12 <= high ? pitch + 12 : pitch - 12; };
                    const auto note = [&] (double at, double length, int pitch, bool accent, E effect, float amount)
                    {
                        if (twin)
                            duet (at, length, pitch, octave (pitch), accent, effect, amount);
                        else
                            put (at, length, pitch, tAt (at), accent, effect, amount, false);
                    };
                    if (p.writer == Writer::hookChanges)
                    {
                        // One six-eighth hook moved onto each bar's chord (its first note the chord's root); every
                        // fourth bar a bent root held instead; the first two bars only the hook's first four notes.
                        const int shape[] { 0, 1, 2, 1, 0, -1 };
                        for (int bar = 0; bar < bars && bar * bpb < endAt - 1.0; ++bar)
                        {
                            const auto o = bar * bpb;
                            const auto root = nearPc (chordAt (o).chord.root, mid);
                            if (bar % 4 == 3)
                            {
                                bentUp (o + 0.5, juce::jmin (3.0, endAt - o - 0.5) - 0.02, root, 2, false);
                                continue;
                            }
                            const auto n = bar < 2 ? 4 : 6;
                            for (int i = 0; i < n; ++i)
                                plain (o + 0.5 + i * 0.5, i == n - 1 ? 1.0 : 0.48, stepIn (pool, root, shape[i]), i == 0);
                        }
                    }
                    else
                    {
                        // Two-bar phrases: a scooped (SCOOPED) or plain opener, steps through the key on quarters, then
                        // eighths as the solo goes, a bent or held landing on the chord's root or fifth.
                        const auto phrases = juce::jmax (1, (int) std::floor (endAt / (2.0 * bpb) + 1.0e-6));
                        auto pitch = nearPc (chordAt (0.0).chord.root, mid);
                        for (int ph = 0; ph < phrases; ++ph)
                        {
                            const auto o = ph * 2.0 * bpb;
                            const auto stop = juce::jmin (endAt, o + 2.0 * bpb) - 0.02;
                            auto x = o + (ph % 2 == 0 ? 0.5 : 1.0);
                            const auto step = ph * 2 < phrases ? 1.0 : 0.5;   // (quarters first, eighths later)
                            const auto count = step > 0.75 ? 3 : 5;
                            for (int i = 0; i < count && x < stop - 2.0; ++i, x += step)
                            {
                                pitch = stepIn (pool, pitch, r.nextFloat() < 0.6f ? 1 : -1);
                                pitch = juce::jlimit (low + 5, high - 13, pitch);
                                if (i == 0 && scoop)
                                    note (x, step - 0.02, pitch, true, E::scoop, 2.0f);
                                else
                                    note (x, step - 0.02, pitch, i == 0, E::none, 0.0f);
                            }
                            const auto& c = chordAt (x).chord;
                            const auto aim = nearPc (ph % 2 == 0 ? c.root : c.root + 7, (double) pitch);
                            if (stop - x >= 0.75)
                            {
                                if (ph % 2 == 1 && aim - 2 >= low)
                                    note (x, stop - x, aim - 2, true, E::bend, 2.0f);
                                else
                                    note (x, stop - x, aim, true, E::vibrato, p.vibrato);
                            }
                            pitch = aim;
                        }
                    }
                    endPitch = nearPc (chordAt (total - 0.5).chord.root, centreAt (endAt));
                    if (twin)   // (the last note doubled too)
                        put (endAt, total - endAt, octave (endPitch), 0.9f, false, E::vibrato, p.vibrato, true);
                }
                else if (p.writer == Writer::tremoloFlurry)
                {
                    // One high note picked over and over (on the instrument's shortest note) for the first three eighths
                    // of the solo, a bar's flurry down the scale, then bent calls to the end.
                    const auto pool = scaleOn (minorT, { 0, 3, 5, 7, 10 });
                    const auto mid = (double) low + 14.0 + 2.0 * lift;
                    endAt = juce::jmax (0.0, total - juce::jmin (bpb, 4.0));
                    const auto tremoloEnd = std::floor (bars * 3.0 / 8.0 + 1.0e-6) * bpb;
                    const auto note = nearPc (minorT + 7, mid + 5.0);
                    const auto step = juce::jmax (g, 0.25);
                    for (auto x = 0.0; x < tremoloEnd - 1.0e-6; x += step)
                        plain (x, step - 0.02, note, std::abs (std::fmod (x, 1.0)) < 1.0e-6);
                    auto pitch = note;
                    auto x = tremoloEnd;
                    for (int i = 0; i < 12 && x < endAt - 1.5; ++i, x += step)
                    {
                        pitch = stepIn (pool, pitch, -1);
                        plain (x, step - 0.02, pitch, i % 4 == 0);
                    }
                    auto ph = 0;
                    while (x < endAt - 3.0)
                    {
                        const auto& c = chordAt (x).chord;
                        const auto aim = nearPc (ph % 2 == 0 ? c.root : c.root + 7, mid);
                        bentUp (x, 1.98, aim, 2, false);
                        x += 2.0;
                        for (int i = 0; i < 3 && x < endAt - 1.0; ++i, x += 0.5)
                            plain (x, 0.48, stepIn (pool, aim, -(i + 1)), i == 0);
                        x += 1.0;
                        ++ph;
                    }
                    endPitch = nearPc (chordAt (total - 0.5).chord.root, centreAt (endAt));
                }
                // (0.260.0) Round eleven's songs' solos (shapes only; our names).
                else if (p.writer == Writer::fifthSeesaw)
                {
                    // Two notes a fourth apart (the chord's root above, its fifth below) on a 3+3+2 grid, each two-bar phrase
                    // ending in a three-note pickup and five sixteenths on the next chord's fifth; later phrases tighter.
                    const auto mid = (double) low + 12.0 + 2.0 * lift;
                    endAt = juce::jmax (0.0, total - juce::jmin (bpb, 4.0));
                    const auto pool = scaleOn (minorT, { 0, 2, 3, 5, 7, 8, 10 });
                    auto ph = 0;
                    for (auto o = 0.0; o < endAt - 1.0e-6; o += 2.0 * bpb, ++ph)
                    {
                        const auto& c = chordAt (o).chord;
                        const auto top = nearPc (c.root + (take % 2 == 0 ? 0 : 7), mid + 5.0);
                        const auto bottom = top - 5;
                        const char* grid = ph >= 2 ? "x--x--x-x--x--x-" : "x--x--x---x-x--x";
                        for (int k = 0, h = 0; k < 16; ++k)
                            if (grid[k] == 'x')
                                plain (o + scaled (k * 0.25), 0.23, h++ % 2 == 0 ? top : bottom, k == 0);
                        const auto second = o + bpb;
                        if (second >= endAt - 1.0e-6)
                            break;
                        const auto& nc = chordAt (o + 2.0 * bpb).chord;
                        const auto tag = nearPc (nc.root + 7, mid + 3.0);
                        for (int k = 0; k < 3; ++k)
                            plain (second + scaled ((8 + k) * 0.25), 0.23, stepIn (pool, tag, k - 3), k == 0);
                        for (int k = 11; k < 16; ++k)
                            plain (second + scaled (k * 0.25), 0.23, tag, k == 11);
                    }
                    endPitch = nearPc (chordAt (total - 0.5).chord.root, centreAt (endAt));
                }
                else if (p.writer == Writer::chromaticSighs)
                {
                    // Eighths: each bar a top chord tone, then half steps down to the next chord tone and a pair rocked;
                    // the second half from a higher chord tone, a dyad on each downbeat.
                    const auto mid = (double) low + 12.0 + 2.0 * lift;
                    endAt = juce::jmax (0.0, total - juce::jmin (bpb, 4.0));
                    const auto pool = scaleOn (minorT, { 0, 2, 3, 5, 7, 8, 10 });
                    for (int bar = 0; bar * bpb < endAt - 1.0e-6; ++bar)
                    {
                        const auto o = bar * bpb;
                        const auto later = bar >= bars / 2;
                        const auto tones = triadOf (o);
                        const auto top = nearPc (tones[(size_t) ((take + (later ? 2 : 1)) % 3)], mid + (later ? 9.0 : 5.0));
                        auto pitch = top;
                        std::vector<int> line { top, top - 1, top - 2 };
                        const auto landing = stepIn (pool, top - 2, -1);
                        const int rocks[3] { 1, -1, 2 };
                        const auto rock = stepIn (pool, landing, rocks[variationSeed % 7 % 3]);
                        line.push_back (landing);
                        line.push_back (rock);
                        line.push_back (landing);
                        line.push_back (rock);
                        line.push_back (landing);
                        for (int i = 0; i < 8 && o + i * 0.5 < endAt - 1.0e-6; ++i)
                        {
                            pitch = line[(size_t) i];
                            plain (o + scaled (i * 0.5), 0.46, pitch, i == 0);
                            if (later && i == 0)
                                plain (o, 0.46, nearPc (tones[0], pitch - 5.0), false);
                        }
                    }
                    endPitch = nearPc (chordAt (total - 0.5).chord.root, centreAt (endAt));
                }
                else if (p.writer == Writer::tuneInQuarters)
                {
                    // A four-bar tune in quarters (up from the tonic; two notes on 3 and 4; two more; one held from 2), played
                    // again and again, the last time only its first half; held notes with a slow vibrato.
                    const auto pool = scaleOn (minorT, { 0, 2, 3, 5, 7, 8, 10 });
                    const auto mid = (double) low + 12.0 + 2.0 * lift;
                    endAt = juce::jmax (0.0, total - juce::jmin (bpb, 4.0));
                    const auto base = stepIn (pool, nearPc (minorT, mid + 3.0), take % 2 == 0 ? 0 : 2);
                    for (auto o = 0.0; o < endAt - 1.0e-6; o += 4.0 * bpb)
                    {
                        const int bar1[4] { 0, 0, 1, 2 };
                        for (int i = 0; i < 4; ++i)
                            plain (o + scaled (i), 0.95, stepIn (pool, base, bar1[i]), i == 0);
                        const int two[2][2] { { 4, 3 }, { 1, 2 } };
                        for (int b = 0; b < 2; ++b)
                            for (int i = 0; i < 2; ++i)
                                plain (o + (b + 1) * bpb + scaled (2 + i), 0.95, stepIn (pool, base, two[b][i]), i == 0);
                        held (o + 3 * bpb + scaled (1), bpb - scaled (1) - 0.02, base, E::vibrato, p.vibrato);
                    }
                    endPitch = nearPc (chordAt (total - 0.5).chord.root, centreAt (endAt));
                }
                else if (p.writer == Writer::unisonTwinRuns)
                {
                    // Two guitars in exact unison (the second on the lane's second track): a pickup into a held note, held
                    // notes answered by quick sixteenth groups, then scale runs down, each starting a step lower, and falling
                    // fourth pairs before the end.
                    const auto pool = scaleOn (minorT, { 0, 2, 3, 5, 7, 8, 10 });
                    const auto mid = (double) low + 12.0 + 2.0 * lift;
                    endAt = juce::jmax (0.0, total - juce::jmin (bpb, 4.0));
                    const auto both = [&] (double at, double length, int pitch, bool accent, E effect)
                    {
                        put (at, length, pitch, tAt (at), accent, effect, effect == E::vibrato ? p.vibrato : 0.0f, false);
                        put (at, length, pitch, tAt (at), false, effect, effect == E::vibrato ? p.vibrato : 0.0f, true);
                    };
                    const auto tonic = nearPc (minorT + (take % 2 == 0 ? 7 : 3), mid + 5.0);
                    for (int k = 0; k < 3; ++k)
                        both (scaled (k * 0.25), 0.23, stepIn (pool, tonic, k - 3), k == 0, E::none);
                    both (scaled (0.75), bpb - scaled (0.75) - 0.02, tonic, true, E::vibrato);
                    const auto fourthsAt = juce::jmax (bpb, endAt - bpb);
                    auto top = stepIn (pool, tonic, 3);
                    for (int bar = 1; bar * bpb < fourthsAt - 1.0e-6; ++bar)
                    {
                        const auto o = bar * bpb;
                        if (bar < 3)
                        {
                            both (o, scaled (0.5) - 0.02, stepIn (pool, tonic, bar), true, E::vibrato);
                            const int at[] { 6, 7, 8, 12, 13, 14, 15 };
                            int h = 0;
                            for (const auto k : at)
                                both (o + scaled (k * 0.25), 0.23, stepIn (pool, tonic, 2 - (h++ % 4)), k == 8 || k == 14, E::none);
                        }
                        else
                        {
                            for (int k = 0; k < 12; ++k)
                                both (o + scaled (k * 0.25), 0.23, stepIn (pool, top, -k), k == 0, E::none);
                            both (o + scaled (3.0), bpb - scaled (3.0) - 0.02, stepIn (pool, top, -12), true, E::vibrato);
                            top = stepIn (pool, top, -1);
                        }
                    }
                    auto f = stepIn (pool, tonic, 2);
                    for (int i = 0; i < 4 && fourthsAt + i * scaled (1) < endAt - 1.0e-6; ++i)
                    {
                        both (fourthsAt + scaled (i), 0.46, f, i == 0, E::none);
                        both (fourthsAt + scaled (i) + scaled (0.5), 0.46, f + 5, false, E::none);
                        f = stepIn (pool, f, -1);
                    }
                    endPitch = nearPc (chordAt (total - 0.5).chord.root, centreAt (endAt));
                }
                else if (p.writer == Writer::stutterTrill)
                {
                    // Spacious short phrases from 1-and with a second guitar's held answers (the lane's second track), then a
                    // stutter bar on one note, two bars of a half-step trill in dotted groups (the second a step down) and a
                    // short climb.
                    const auto pool = scaleOn (minorT, { 0, 3, 5, 7, 10 });
                    const auto mid = (double) low + 12.0 + 2.0 * lift;
                    endAt = juce::jmax (0.0, total - juce::jmin (bpb, 4.0));
                    const auto half = juce::jmax (1, bars / 2);
                    for (int bar = 0; bar < half && bar * bpb < endAt - 1.0e-6; ++bar)
                    {
                        const auto o = bar * bpb;
                        if (bar % 2 == 0)
                        {
                            const auto start = nearPc (minorT + (take % 2 == 0 ? 7 : 3), mid + 3.0);
                            const auto count = 3 + (bar + take) % 4;
                            for (int i = 0; i < count; ++i)
                                plain (o + scaled (0.5 + i * 0.5), 0.46, stepIn (pool, start, (i % 2 == 0 ? 1 : -1) * (i / 2)), i == 0);
                        }
                        else
                            put (o, bpb - 0.02, nearPc (triadOf (o)[1], mid), tAt (o), false, E::vibrato, p.vibrato, true);
                    }
                    const auto stutterAt = half * bpb;
                    const auto note = nearPc (minorT + 7, mid + 7.0);
                    if (stutterAt < endAt - 1.0e-6)
                        for (int k = 0; k < 16; ++k)
                            if (juce::String ("xx--x-xx--x-xx-x")[k] == 'x')
                                plain (stutterAt + scaled (k * 0.25), 0.23, note, k % 4 == 0);
                    for (int b = 1; b <= 2; ++b)
                    {
                        const auto o = stutterAt + b * bpb;
                        if (o >= endAt - 1.0e-6)
                            break;
                        const auto t = stepIn (pool, note, 1 - b);
                        for (int k = 0; k < 16; ++k)
                        {
                            const auto pos = k % 3;
                            if (pos < 2)
                                plain (o + scaled (k * 0.25), 0.23, pos == 0 ? t : t - 1, pos == 0);
                        }
                    }
                    const auto climbAt = stutterAt + 3 * bpb;
                    if (climbAt < endAt - 1.0e-6)
                        for (int i = 0; i < 4; ++i)
                            plain (climbAt + scaled (i < 3 ? i * 0.25 : 2.25), i < 3 ? 0.23 : 1.7, stepIn (pool, note, i), i == 3);
                    endPitch = nearPc (chordAt (total - 0.5).chord.root, centreAt (endAt));
                }
                else if (p.writer == Writer::repeatedDown)
                {
                    // Four-bar blocks: two bars of each scale note struck three times in sixteenths, stepping down from the
                    // key's octave; then two bars of a fourth rocked (the fifth and the root under it), three sixteenths up
                    // into the next block.
                    const auto pool = scaleOn (minorT, { 0, 2, 3, 5, 7, 8, 10 });
                    const auto mid = (double) low + 12.0 + 2.0 * lift;
                    endAt = juce::jmax (0.0, total - juce::jmin (bpb, 4.0));
                    for (auto o = 0.0; o < endAt - 1.0e-6; o += 4.0 * bpb)
                    {
                        auto pitch = nearPc (minorT, mid + 12.0 - take);
                        for (int beat = 0; beat < 8 && o + beat < endAt - 1.0e-6; ++beat)
                        {
                            for (int k = 0; k < 3; ++k)
                                plain (o + scaled (beat + k * 0.25), 0.23, pitch, k == 0);
                            pitch = stepIn (pool, pitch, -1);
                        }
                        const auto fifth = nearPc (minorT + 7, mid + 5.0), root = fifth - 7;
                        for (int b = 2; b < 4; ++b)
                        {
                            const auto bo = o + b * bpb;
                            int h = 0;
                            static const char* const answers[3] { "x-xx-xx-------xx", "x-x-xx-x------xx", "xx-x-xx-------xx" };
                            const juce::String answer (answers[variationSeed % 7 % 3]);
                            for (int k = 0; k < 16; ++k)
                                if (answer[k] == 'x')
                                {
                                    const auto upInto = k >= 14 && b == 3;
                                    plain (bo + scaled (k * 0.25), 0.23, upInto ? stepIn (pool, fifth, k - 13) : (h++ % 2 == 0 ? fifth : root), k == 0);
                                }
                        }
                    }
                    endPitch = nearPc (chordAt (total - 0.5).chord.root, centreAt (endAt));
                }
                else if (p.writer == Writer::dottedRepeats)
                {
                    // One note repeated in a dotted grouping for two bars (the second a half step lower), sparse fragments
                    // answered by a second guitar's held notes, then a whole-tone climb in dotted eighths.
                    const auto pool = scaleOn (minorT, { 0, 3, 5, 7, 10 });
                    const auto mid = (double) low + 12.0 + 2.0 * lift;
                    endAt = juce::jmax (0.0, total - juce::jmin (bpb, 4.0));
                    const auto note = nearPc (minorT + (take % 2 == 0 ? 7 : 10), mid + 5.0);
                    for (int b = 0; b < 2 && b * bpb < endAt - 1.0e-6; ++b)
                        for (int k = 0; k < 16; ++k)
                            if (juce::String ("x--x--x--xx-----")[k] == 'x')
                                plain (b * bpb + scaled (k * 0.25), 0.23, note - b, k == 0);
                    const auto climbAt = juce::jmax (2.0 * bpb, endAt - bpb);
                    for (int bar = 2; bar * bpb < climbAt - 1.0e-6; ++bar)
                    {
                        const auto o = bar * bpb;
                        switch ((bar + take) % 3)
                        {
                            case 0: held (o, 1.5, stepIn (pool, note, 2), E::vibrato, p.vibrato); break;
                            case 1:
                                for (int i = 0; i < 3; ++i)
                                    plain (o + scaled (1.0 + i * 0.25), 0.23, stepIn (pool, note, 1 - i), i == 0);
                                break;
                            default:
                                plain (o + scaled (3.25), 0.23, stepIn (pool, note, -1), false);
                                plain (o + scaled (3.5), 0.48, note, true);
                                break;
                        }
                        put (o + scaled (2.0), bpb * 0.5 - 0.02, nearPc (triadOf (o)[0], mid), tAt (o), false, E::vibrato, p.vibrato, true);
                    }
                    const auto root = nearPc (chordAt (climbAt).chord.root, mid);
                    for (int i = 0; i < 6 && climbAt + scaled (i * 0.75) < endAt - 1.0e-6; ++i)
                        plain (climbAt + scaled (i * 0.75), 0.7, root - 2 + 2 * i, i == 0);
                    endPitch = nearPc (chordAt (total - 0.5).chord.root, centreAt (endAt));
                }
                else if (p.writer == Writer::triadCells)
                {
                    // An eight-bar plan: three bars of five-note triad cells in sixteenths each half bar, a bar of a top line
                    // stepping over a pedal, a bar of a line in eighths, four quarters walking down, a sixteenth line.
                    const auto pool = scaleOn (minorT, { 0, 2, 3, 5, 7, 8, 10 });
                    const auto mid = (double) low + 12.0 + 2.0 * lift;
                    endAt = juce::jmax (0.0, total - juce::jmin (bpb, 4.0));
                    for (int bar = 0; bar * bpb < endAt - 1.0e-6; ++bar)
                    {
                        const auto o = bar * bpb;
                        const auto step = bar % 8;
                        const auto tones = triadOf (o);
                        const auto root = nearPc (tones[0], mid + (take % 2) * 3.0);
                        if (step < 3)
                            for (int h = 0; h < 2; ++h)
                            {
                                const auto r = nearPc (tones[0], root + h * 3.0);
                                static constexpr int cells[3][5] { { 0, 1, 2, 3, 2 }, { 0, 2, 1, 3, 1 }, { 2, 1, 0, 3, 0 } };
                                const auto* cell = cells[variationSeed % 7 % 3];
                                for (int k = 0; k < 5; ++k)
                                {
                                    const auto t = cell[k] == 3 ? r + 12 : nearPc (tones[(size_t) cell[k]], r + 3.0);
                                    plain (o + scaled (h * 2.0 + k * 0.25), 0.23, t, k == 0);
                                }
                            }
                        else if (step == 3)
                        {
                            const auto pedal = root - 5;
                            for (int k = 0; k < 16; ++k)
                                plain (o + scaled (k * 0.25), 0.23, k % 2 == 0 ? pedal : stepIn (pool, root, k / 4), k % 4 == 0);
                        }
                        else if (step == 4)
                            for (int i = 0; i < 8; ++i)
                                plain (o + scaled (i * 0.5), 0.46, stepIn (pool, root, (i < 4 ? i : 7 - i)), i == 0);
                        else if (step == 5)
                            for (int i = 0; i < 4; ++i)
                                held (o + scaled (i), 0.95, stepIn (pool, root, 3 - i), i == 3 ? E::vibrato : E::none, i == 3 ? p.vibrato : 0.0f);
                        else
                            for (int k = 0; k < 16; ++k)
                                plain (o + scaled (k * 0.25), 0.23, stepIn (pool, root, step == 6 ? (k < 8 ? k : 15 - k) : 6 - k / 2), k == 0);
                    }
                    endPitch = nearPc (chordAt (total - 0.5).chord.root, centreAt (endAt));
                }
                // (0.270.0) Round twelve's songs' solos (shapes only; our names).
                else if (p.writer == Writer::cellsTurnsSweeps)
                {
                    // An eight-bar plan, each bar on its chord: falling four-note cells twice and a held note, a cell and a falling
                    // scale, climbing neighbour turns, the triad down, three-note triad cells falling, chromatic turns round the fifth,
                    // an octave dyad held.
                    const auto pool = scaleOn (minorT, { 0, 2, 3, 5, 7, 8, 10 });
                    const auto mid = (double) low + 14.0 + 2.0 * lift;
                    for (int bar = 0; bar * bpb < endAt - 1.0e-6; ++bar)
                    {
                        const auto o = bar * bpb;
                        const auto tones = triadOf (o);
                        const auto root = nearPc (tones[0], mid);
                        const auto fifth = nearPc (tones[2], (double) root + 4.0);
                        const auto step = (bar + take) % 8;
                        const auto cell = [&] (double at)
                        {
                            const int down[4] { 7, 6, (tones[1] - tones[0] + 12) % 12, 0 };
                            for (int k = 0; k < 4; ++k)
                                plain (at + k * 0.25, 0.23, root + down[k], k == 0);
                        };
                        if (step < 2)
                        {
                            cell (o);
                            cell (o + scaled (1.0));
                            held (o + scaled (3.0), scaled (1.0) - 0.05, root + 7, E::vibrato, p.vibrato);
                        }
                        else if (step == 2)
                        {
                            cell (o);
                            for (int k = 0; k < 8; ++k)
                                plain (o + scaled (1.0) + k * 0.25, 0.23, stepIn (pool, root + 7, -k), k == 0);
                            held (o + scaled (3.0), scaled (1.0) - 0.05, stepIn (pool, root + 7, -8), E::vibrato, p.vibrato);
                        }
                        else if (step == 3)
                            for (int b = 0; b < 4; ++b)
                            {
                                const auto n = stepIn (pool, root, b);
                                const int turn[4] { 0, 1, 0, -1 };
                                for (int k = 0; k < 4; ++k)
                                    plain (o + scaled (b * 1.0) + k * 0.25, 0.23, stepIn (pool, n, turn[k]), k == 0);
                            }
                        else if (step == 4)
                            for (int k = 0; k < 16; ++k)
                                plain (o + scaled (k * 0.25), 0.23, nearPc (tones[(size_t) (2 - k % 3)], (double) root + 12.0 - 4.0 * (k / 3)), k % 4 == 0);
                        else if (step == 5)
                            for (int k = 0; k < 15; ++k)
                            {
                                const int cellTones[3] { 0, 2, 1 };
                                plain (o + scaled (k * 0.25), 0.23, nearPc (tones[(size_t) cellTones[k % 3]], (double) root + 12.0 - 2.0 * (k / 3)), k % 3 == 0);
                            }
                        else if (step == 6)
                            for (int k = 0; k < 16; ++k)
                            {
                                const int turn[4] { 0, 1, 0, -1 };
                                plain (o + scaled (k * 0.25), 0.23, fifth + turn[k % 4], k % 4 == 0);
                            }
                        else
                        {
                            plain (o, scaled (4.0) - 0.05, root, true);
                            plain (o, scaled (4.0) - 0.05, root + 12, false);
                        }
                    }
                    endPitch = nearPc (chordAt (total - 0.5).chord.root, centreAt (endAt));
                }
                else if (p.writer == Writer::twinPickupsTurns)
                {
                    // Two leads a third apart: two-bar phrases of five eighths climbing from 2-and, then four eighths on the next
                    // bar's 3 and 4 round the octave; from two thirds in, held notes a half step apart, then sixteenth turns.
                    const auto pool = scaleOn (minorT, { 0, 2, 3, 5, 7, 8, 10 });
                    const auto mid = (double) low + 14.0 + 2.0 * lift;
                    const auto lateAt = std::floor (bars * 2.0 / 3.0 + 1.0e-6) * bpb;
                    const auto twin = [&] (double at, double length, int pitch, bool accent) { duet (at, length, pitch, stepIn (pool, pitch, -2), accent, E::none, 0.0f); };
                    auto ph = 0;
                    const auto twist = variationSeed % 7;   // (each take its own climb)
                    const int climbs[7][5] { { 2, 3, 4, 5, 7 }, { 0, 2, 3, 4, 7 }, { 1, 2, 4, 5, 7 }, { 2, 4, 3, 5, 7 },
                                             { 0, 1, 2, 4, 6 }, { 3, 2, 4, 5, 7 }, { 1, 3, 4, 6, 7 } };
                    for (auto o = 0.0; o < juce::jmin (lateAt, endAt) - 1.0e-6; o += 2.0 * bpb, ++ph)
                    {
                        const auto root = nearPc (chordAt (o).chord.root, mid);
                        const auto& climb = climbs[twist];
                        for (int i = 0; i < 5; ++i)
                            twin (o + scaled (1.5 + i * 0.5), 0.46, stepIn (pool, root, climb[i]), i == 0);
                        const auto top = stepIn (pool, root, 7);
                        const int answer[4] { 0, 1, 0, ph % 2 == 0 ? -2 : -1 };
                        for (int i = 0; i < 4 && o + bpb < endAt; ++i)
                            twin (o + bpb + scaled (2.0 + i * 0.5), 0.46, answer[i] == 1 ? top + 1 : stepIn (pool, top, answer[i]), i == 0);
                    }
                    auto x = lateAt;
                    auto pitch = nearPc (chordAt (x).chord.root + 7, mid + 3.0);
                    for (int i = 0; i < 2 && x < endAt - 1.0e-6; ++i, x += bpb)
                    {
                        duet (x, bpb - 0.05, pitch, pitch - 3, true, E::vibrato, p.vibrato);
                        pitch += 1;
                    }
                    for (int k = 0; x < endAt - 1.0e-6; ++k, x += 0.25)
                    {
                        const int turn[4] { 0, 1, 0, -1 };
                        twin (x, 0.23, stepIn (pool, pitch, turn[k % 4] - k / 8), k % 4 == 0);
                    }
                    endPitch = nearPc (chordAt (total - 0.5).chord.root, centreAt (endAt));
                }
                else if (p.writer == Writer::cleanStopsTwinThirds)
                {
                    // The first half clean double stops (a third or a fourth) held a beat and a half and slid into, a six-note run
                    // down every second bar; then eighth phrases round the chord tones with a sixteenth pickup, the last quarter
                    // with a second lead a third under.
                    const auto pool = scaleOn (minorT, { 0, 2, 3, 5, 7, 8, 10 });
                    const auto mid = (double) low + 12.0 + 2.0 * lift;
                    const auto halfAt = std::floor (bars / 2.0 + 1.0e-6) * bpb, twinAt = std::floor (bars * 3.0 / 4.0 + 1.0e-6) * bpb;
                    for (int bar = 0; bar * bpb < endAt - 1.0e-6; ++bar)
                    {
                        const auto o = bar * bpb;
                        const auto tones = triadOf (o);
                        const auto top = nearPc (tones[(size_t) (bar % 2 == 0 ? 1 : 2)], mid + 3.0);
                        if (o < halfAt - 1.0e-6)
                        {
                            const auto under = bar % 2 == 0 ? stepIn (pool, top, -2) : top - 5;
                            put (o, scaled (1.5) - 0.05, top, tAt (o), true, E::slideIn, 2.0f, false);
                            put (o, scaled (1.5) - 0.05, under, tAt (o), false, E::none, 0.0f, false);
                            plain (o + scaled (1.5), scaled (1.0) - 0.05, stepIn (pool, top, -1), false);
                            if (bar % 2 == 1)
                                for (int k = 0; k < 6; ++k)
                                    plain (o + scaled (2.5) + k * 0.25, 0.23, stepIn (pool, top + 12, -k - 1), k == 0);
                            else
                                held (o + scaled (2.5), scaled (1.5) - 0.05, top, E::vibrato, p.vibrato);
                            continue;
                        }
                        const auto withTwin = o >= twinAt - 1.0e-6;
                        const auto note = [&] (double at, double length, int pitch, bool accent)
                        {
                            if (withTwin)
                                duet (at, length, pitch, stepIn (pool, pitch, -2), accent, E::none, 0.0f);
                            else
                                plain (at, length, pitch, accent);
                        };
                        note (o, 0.23, stepIn (pool, top, -1), false);
                        note (o + 0.25, 0.23, top, true);
                        for (int i = 1; i < 7; ++i)
                            note (o + scaled (0.5 + (i - 1) * 0.5), 0.46, stepIn (pool, top, i % 3 == 0 ? -1 : (i % 2 == 0 ? 1 : 2)), false);
                    }
                    endPitch = nearPc (chordAt (total - 0.5).chord.root, centreAt (endAt));
                }
                else if (p.writer == Writer::runsThenSweeps)
                {
                    // Two calm bars (a held note, a falling fragment), a bar of an arpeggio up and a chromatic fall, then phrases
                    // from the 1-e climbing the scale into held notes; the last four bars each chord's triad swept up and down.
                    const auto pool = scaleOn (minorT, { 0, 2, 3, 5, 7, 8, 10 });
                    const auto mid = (double) low + 12.0 + 2.0 * lift;
                    const auto sweepsAt = juce::jmax (3.0 * bpb, endAt - 4.0 * bpb);
                    const auto twist = variationSeed % 7;   // (each take climbs from its own step)
                    for (int bar = 0; bar * bpb < endAt - 1.0e-6; ++bar)
                    {
                        const auto o = bar * bpb;
                        const auto tones = triadOf (o);
                        const auto root = nearPc (tones[0], mid);
                        if (o >= sweepsAt - 1.0e-6)
                        {
                            for (int k = 0; k < 16; ++k)
                            {
                                const auto rise = k < 8 ? k : 15 - k;
                                plain (o + scaled (k * 0.25), 0.23, nearPc (tones[(size_t) (rise % 3)], (double) root + 4.0 * rise), k % 8 == 0);
                            }
                            continue;
                        }
                        if (bar < 2)
                        {
                            held (o, scaled (2.0) - 0.05, stepIn (pool, root, 4 - bar + twist % 3), E::vibrato, p.vibrato);
                            for (int i = 0; i < 4; ++i)
                                plain (o + scaled (2.0 + i * 0.5), 0.46, stepIn (pool, root, 3 - bar - i + twist % 3), i == 0);
                        }
                        else if (bar == 2)
                        {
                            for (int k = 0; k < 8; ++k)
                                plain (o + k * 0.25, 0.23, nearPc (tones[(size_t) (k % 3)], (double) root + 3.0 * k), k == 0);
                            const auto from = root + 19;
                            for (int k = 0; k < 8; ++k)
                                plain (o + scaled (2.0) + k * 0.25, 0.23, from - k, k == 0);
                        }
                        else
                        {
                            for (int k = 0; k < 7; ++k)
                                plain (o + 0.25 + k * 0.25, 0.23, stepIn (pool, root, k + (bar + twist) % 3 - (twist % 2)), k == 0);
                            held (o + scaled (2.0), scaled (1.5) - 0.05, stepIn (pool, root, 7 + (bar + twist) % 3 - (twist % 2)), E::vibrato, p.vibrato);
                            for (int k = 0; k < 2; ++k)
                                plain (o + scaled (3.5) + k * 0.25, 0.23, stepIn (pool, root, 6 - k), false);
                        }
                    }
                    endPitch = nearPc (chordAt (total - 0.5).chord.root, centreAt (endAt));
                }
                else if (p.writer == Writer::chromaticClimbsTwinTremolo)
                {
                    // Two leads. The first half four-bar blocks: a held note and a chromatic sixteenth climb, a falling arpeggio,
                    // a motif doubled an octave down, a chromatic climb; the second half each bar one note picked in sixteenths
                    // for two and a half beats, then a jump up held, the two a third apart, a scale step lower each bar.
                    const auto pool = scaleOn (minorT, { 0, 2, 3, 5, 7, 8, 10 });
                    const auto mid = (double) low + 12.0 + 2.0 * lift;
                    const auto halfAt = std::floor (bars / 2.0 + 1.0e-6) * bpb;
                    const auto twist = variationSeed % 7;   // (each take's tremolo from its own note)
                    auto tremolo = stepIn (pool, nearPc (minorT + 7, mid + 7.0), twist % 4 - 1);
                    for (int bar = 0; bar * bpb < endAt - 1.0e-6; ++bar)
                    {
                        const auto o = bar * bpb;
                        const auto tones = triadOf (o);
                        const auto root = nearPc (tones[0], mid);
                        if (o >= halfAt - 1.0e-6)
                        {
                            for (int k = 0; k < 10; ++k)
                                duet (o + scaled (k * 0.25), 0.23, tremolo, stepIn (pool, tremolo, -2), k == 0, E::none, 0.0f);
                            const auto up = stepIn (pool, tremolo, 3);
                            duet (o + scaled (2.5), scaled (1.5) - 0.05, up, stepIn (pool, up, -2), true, E::vibrato, p.vibrato);
                            tremolo = stepIn (pool, tremolo, -1);
                            continue;
                        }
                        const auto kind = bar % 4;
                        if (kind == 0 || kind == 3)
                        {
                            const auto from = kind == 0 ? 2.5 : 2.0;
                            if (kind == 0)
                                duet (o, scaled (from) - 0.05, root + 7, root + 3, true, E::vibrato, p.vibrato);
                            const auto start = kind == 0 ? root + 7 : root + (bar / 4 + twist) % 3;
                            for (int k = 0; o + scaled (from) + k * 0.25 < o + bpb - 1.0e-6; ++k)
                                duet (o + scaled (from) + k * 0.25, 0.23, start + k, start + k - 3, k == 0, E::none, 0.0f);
                        }
                        else if (kind == 1)
                            for (int i = 0; i < 8; ++i)
                            {
                                const auto n = nearPc (tones[(size_t) (2 - i % 3)], (double) root + 12.0 - 2.5 * i);
                                duet (o + scaled (i * 0.5), 0.46, n, stepIn (pool, n, -2), i == 0, E::none, 0.0f);
                            }
                        else
                        {
                            const double at[5] { 0.0, 0.75, 1.5, 2.0, 3.0 };
                            const int steps[5] { 0, 2, 1, 4, 3 };
                            for (int i = 0; i < 5; ++i)
                            {
                                const auto n = stepIn (pool, root, steps[i]);
                                duet (o + scaled (at[i]), (i == 4 ? scaled (1.0) : 0.7) - 0.05, n, n - 12, i == 0, E::none, 0.0f);
                            }
                        }
                    }
                    endPitch = nearPc (chordAt (total - 0.5).chord.root, centreAt (endAt));
                }
                else if (p.writer == Writer::heldFlutterDimCells)
                {
                    // The first quarter held notes a bar each (the root, the octave, the fifth); a bar of a two-note flutter in
                    // sixteenths; five-note diminished cells in sixteenths moved up the chord; the last quarter quarters climbing
                    // a step at a time to a held top note.
                    const auto pool = scaleOn (minorT, { 0, 2, 3, 5, 7, 8, 10 });
                    const auto mid = (double) low + 10.0 + 2.0 * lift;
                    const auto heldEnd = juce::jmax (1, bars / 4);
                    const auto climbAt = std::floor (bars * 3.0 / 4.0 + 1.0e-6) * bpb;
                    for (int bar = 0; bar * bpb < juce::jmin (climbAt, endAt) - 1.0e-6; ++bar)
                    {
                        const auto o = bar * bpb;
                        const auto tones = triadOf (o);
                        const auto root = nearPc (tones[0], mid);
                        if (bar < heldEnd)
                        {
                            const int over[3] { 0, 12, 7 };
                            held (o, bpb - 0.05, root + over[bar % 3], E::vibrato, p.vibrato);
                        }
                        else if (bar == heldEnd)
                            for (int k = 0; k < 16; ++k)
                                plain (o + scaled (k * 0.25), 0.23, k % 2 == 0 ? root + 7 : stepIn (pool, root + 7, 1), k % 4 == 0);
                        else
                        {
                            const auto steps = (int) std::floor (bpb / 0.25 + 1.0e-6);
                            for (int k = 0; k < steps; ++k)
                            {
                                const auto cell = k / 5, inCell = k % 5;
                                const int dim[5] { 0, 3, 6, 9, 6 };
                                const auto base = nearPc (tones[(size_t) (cell % 3)], (double) root + 2.0 * cell);
                                plain (o + k * 0.25, 0.23, base + dim[inCell], inCell == 0);
                            }
                        }
                    }
                    auto pitch = nearPc (chordAt (climbAt).chord.root, mid);
                    auto x = climbAt;
                    for (; x < endAt - 2.0 - 1.0e-6; x += 1.0)
                    {
                        plain (x, 0.95, pitch, std::abs (std::fmod (x, bpb)) < 1.0e-6);
                        pitch = stepIn (pool, pitch, 1);
                    }
                    if (x < endAt - 1.0e-6)
                        held (x, endAt - x - 0.05, pitch, E::vibrato, p.vibrato);
                    endPitch = nearPc (chordAt (total - 0.5).chord.root, centreAt (endAt));
                }
                // (0.299.0) Round thirteen's songs' solos (shapes only; our names).
                else if (p.writer == Writer::sparseCries)
                {
                    // Over the bars by where they fall: sparse high cries (one to three notes, a half step under a chord tone and
                    // bent into it); one lick a bar (the ninth and the root in eighths, then a blues turn down in sixteenths);
                    // one note on the off-beat sixteenths; a climb in sixteenths; a bar of a half-step trill; a fall; winding down.
                    const auto pool = scaleOn (minorT, { 0, 2, 3, 5, 7, 8, 10 });
                    const auto high0 = (double) low + 24.0 + 2.0 * lift;
                    const auto nb = juce::jmax (1, (int) std::round (endAt / bpb));
                    const auto twist = variationSeed % 7;   // (each take its own cries)
                    for (int bar = 0; bar < nb; ++bar)
                    {
                        const auto o = bar * bpb;
                        const auto f = (double) bar / nb;
                        const auto tones = triadOf (o);
                        const auto r = nearPc (tones[0], high0);
                        if (f < 0.42)
                        {
                            const auto kind = (bar + twist) % 3;
                            const auto target = nearPc (tones[(size_t) ((bar + twist) % 3)], high0 + 2.0);
                            bentUp (o + scaled (kind == 1 ? 0.5 : 0.0), scaled (kind == 2 ? 1.5 : 2.5) - 0.05, target, 1, false);
                            if (kind == 2)
                            {
                                plain (o + scaled (2.0), scaled (1.0) - 0.05, target, true);
                                plain (o + scaled (2.0), scaled (1.0) - 0.05, stepIn (pool, target, -2), false);
                            }
                            else if (kind == 0 && twist % 2 == 1)
                                held (o + scaled (3.0), scaled (0.75), stepIn (pool, target, -1), E::vibrato, p.vibrato);
                        }
                        else if (f < 0.54)
                        {
                            for (int i = 0; i < 6; ++i)
                                plain (o + scaled (i * 0.5), 0.46, i % 2 == 0 ? r + 14 : r + 12, i % 2 == 0);
                            const int turn[4] { 9, 7, 3, 4 };
                            for (int k = 0; k < 4; ++k)
                                plain (o + scaled (3.0) + k * 0.25, 0.23, r + turn[k], k == 0);
                        }
                        else if (f < 0.58)
                        {
                            for (int k = 1; k < 12; k += 2)
                                plain (o + scaled (k * 0.25), 0.23, r + 7, false);
                        }
                        else if (f < 0.70)
                        {
                            const int climb[5] { -5, -3, 0, 2, (tones[1] - tones[0] + 12) % 12 };
                            for (int k = 0; k < 10; ++k)
                                plain (o + scaled (k * 0.25), 0.23, r - 12 + climb[k % 5] + 12 * (k / 5), k % 5 == 0);
                            held (o + scaled (2.5), scaled (1.5) - 0.05, r + 3, E::vibrato, p.vibrato);
                        }
                        else if (f < 0.78)
                        {
                            for (int k = 0; k < 16; ++k)
                                plain (o + scaled (k * 0.25), 0.23, k % 2 == 0 ? r : r - 1, k % 4 == 0);
                        }
                        else if (f < 0.83)
                        {
                            for (int k = 0; k < 12; ++k)
                                plain (o + scaled (k * 0.25), 0.23, stepIn (pool, r + 7, -k), k == 0);
                            held (o + scaled (3.0), scaled (1.0) - 0.05, stepIn (pool, r + 7, -12), E::vibrato, p.vibrato);
                        }
                        else
                        {
                            const auto count = 4 + (bar + twist) % 5;
                            for (int k = 0; k < count; ++k)
                                plain (o + scaled (1.0) + k * 0.25, 0.23, stepIn (pool, r, 2 - k), k == 0);
                        }
                    }
                    endPitch = nearPc (chordAt (total - 0.5).chord.root, centreAt (endAt) + 5.0);
                }
                else if (p.writer == Writer::stutterThrees)
                {
                    // High sixteenths broken by a rest every third step (two bars that turn round), shuffling among four or
                    // five neighbouring notes over the chord's root, even and unbent; the last bar two notes on 1 and 1-e.
                    const auto high0 = (double) low + 24.0 + 2.0 * lift;
                    const auto nb = juce::jmax (1, (int) std::round (endAt / bpb));
                    const auto twist = variationSeed % 7;   // (each take its own shuffle)
                    const juce::String rows[2] { "--x-xx-xx-xx-xx-", "xx--xxxx-xx-xxxx" };
                    const int around[5] { 0, 1, 2, 3, 4 };
                    auto k = 0;
                    for (int bar = 0; bar < nb; ++bar)
                    {
                        const auto o = bar * bpb;
                        const auto r = nearPc (chordAt (o).chord.root, high0);
                        if (bar == nb - 1 && nb > 1)
                        {
                            plain (o, 0.23, r, true);
                            plain (o + 0.25, 0.23, r + 1, false);
                            continue;
                        }
                        const auto& row = rows[(bar + take) % 2];
                        for (int s = 0; s < 16; ++s)
                            if (row[s] == 'x')
                                plain (o + scaled (s * 0.25), 0.23, r + around[(size_t) ((k++ * 3 + bar + twist) % 5)], false);
                    }
                    endPitch = nearPc (chordAt (total - 0.5).chord.root, centreAt (endAt));
                }
                else if (p.writer == Writer::pickupsToPeaks)
                {
                    // One high note held for bars; then two-bar phrases: four sixteenths up into a peak on the next downbeat
                    // (held longer each time it comes back), a line falling in eighths and sixteenths to a held lower note;
                    // the last two bars one note held, then a fast fall to the low register.
                    const auto pool = scaleOn (minorT, { 0, 2, 3, 5, 7, 8, 10 });
                    const auto high0 = (double) low + 22.0 + 2.0 * lift;
                    const auto twist = variationSeed % 7;
                    const auto peak = nearPc (minorT + (twist % 2 == 0 ? 7 : 3), high0 + 3.0);
                    const auto openBars = endAt >= 14.0 * bpb ? 2.5 : 1.5;
                    held (0.0, openBars * bpb - 1.05, stepIn (pool, peak, -1 - take % 2), E::vibrato, p.vibrato);
                    auto line = std::ceil (openBars - 1.0e-6) * bpb;
                    for (int returns = 0; line + 2.0 * bpb <= endAt - bpb + 1.0e-6; line += 2.0 * bpb, ++returns)
                    {
                        const auto thisPeak = returns % 2 == 0 ? peak : stepIn (pool, peak, -2);
                        for (int k = 0; k < 4; ++k)
                            plain (line - 1.0 + k * 0.25, 0.23, stepIn (pool, thisPeak, k - 4), k == 0);
                        const auto peakLength = juce::jmin (bpb - 0.5, 2.5 + 0.5 * (returns / 2));
                        held (line, peakLength - 0.05, thisPeak, E::vibrato, p.vibrato);
                        auto x = line + peakLength;
                        auto step = 1;
                        for (int k = 0; x < line + bpb + 1.5 - 1.0e-6; ++k, ++step)
                        {
                            const auto length = (k + take) % 3 == 2 ? 0.25 : 0.5;
                            plain (x, length - 0.04, stepIn (pool, thisPeak, -step), false);
                            x += length;
                        }
                        held (x, line + 2.0 * bpb - 1.0 - x - 0.05, stepIn (pool, thisPeak, -step), E::vibrato, p.vibrato);
                    }
                    if (line < endAt - 1.5)
                    {
                        held (line, endAt - line - 1.05, peak, E::vibrato, p.vibrato);
                        for (int k = 0; k < 4; ++k)
                            plain (endAt - 1.0 + k * 0.25, 0.23, stepIn (pool, peak, -3 * (k + 1)), k == 0);
                    }
                    endPitch = nearPc (chordAt (total - 0.5).chord.root, (double) low + 6.0);
                }
                else if (p.writer == Writer::heldPeaksFalls)
                {
                    // An eight-bar plan, each bar on its chord: a held peak then a fall in sixteenth triplets and sixteenths to a
                    // held note; a run up into the top root; the peak re-struck in triplets; the longest fall, two octaves; a
                    // climb in eighth triplets; the top root held. The bar before the end always the climb out.
                    const auto pool = scaleOn (minorT, { 0, 2, 3, 5, 7, 8, 10 });
                    const auto high0 = (double) low + 24.0 + 2.0 * lift;
                    const auto nb = juce::jmax (1, (int) std::round (endAt / bpb));
                    const auto tg = runGrid (1.0 / 6.0), eg = runGrid (1.0 / 3.0);
                    const auto twist = variationSeed % 7;
                    for (int bar = 0; bar < nb; ++bar)
                    {
                        const auto o = bar * bpb, end = o + bpb;
                        const auto tones = triadOf (o);
                        const auto top = nearPc (tones[(size_t) ((bar + twist) % 2 == 0 ? 0 : 2)], high0);
                        const auto kind = bar == nb - 1 ? 6 : (bar + (twist % 2)) % 8;
                        if (kind == 6)
                        {
                            auto n = stepIn (pool, top, -14);
                            auto k = 0;
                            for (auto x = o; x < end - 1.0e-6 && k < 12; x += eg, ++k, n = stepIn (pool, n, 1))
                                plain (x, eg - 0.02, n, k % 3 == 0);
                        }
                        else if (kind == 1)
                        {
                            for (int k = 0; k < 8; ++k)
                                plain (o + k * 0.25, 0.23, stepIn (pool, top, k - 8), k == 0);
                            held (o + scaled (2.0), scaled (2.0) - 0.05, top, E::vibrato, p.vibrato);
                        }
                        else if (kind == 3)
                        {
                            auto x = o;
                            for (int k = 0; k < 4; ++k, x += tg)
                                plain (x, tg - 0.02, top, k == 0);
                            held (x, end - x - 0.05, top, E::vibrato, p.vibrato);
                        }
                        else if (kind == 5)
                        {
                            auto x = o;
                            auto n = top;
                            for (int k = 0; k < 14 && x < o + scaled (2.5) - 1.0e-6; ++k, x += tg, n = stepIn (pool, n, -1))
                                plain (x, tg - 0.02, n, k % 3 == 0);
                            held (x, end - x - 0.05, n, E::vibrato, p.vibrato);
                        }
                        else if (kind == 7)
                        {
                            held (o, scaled (2.0) - 0.05, top, E::vibrato, p.vibrato);
                            plain (o + scaled (2.0), scaled (1.0) - 0.05, stepIn (pool, top, -1), true);
                            plain (o + scaled (3.0), scaled (1.0) - 0.05, stepIn (pool, top, -2), false);
                        }
                        else
                        {
                            const auto hold = (take % 2 == 0 ? 1.5 : 1.0);
                            held (o, scaled (hold) - 0.05, top, E::vibrato, p.vibrato);
                            auto x = o + scaled (hold);
                            auto n = stepIn (pool, top, -1);
                            for (; x < o + scaled (hold + 1.0) - 1.0e-6; x += tg, n = stepIn (pool, n, -1))
                                plain (x, tg - 0.02, n, false);
                            for (; x < o + scaled (3.25) - 1.0e-6; x += 0.25, n = stepIn (pool, n, -1))
                                plain (x, 0.23, n, false);
                            held (x, end - x - 0.05, n, E::vibrato, p.vibrato);
                        }
                    }
                    endPitch = nearPc (chordAt (total - 0.5).chord.root, high0);
                }
                else if (p.writer == Writer::bentDyadsCell)
                {
                    // Fifteen stages spread over the bars: bent dyads on 1-and, 2, 2-and, 3 and a long one on 3; a high dyad held
                    // and let down; one note bent in 3+3+2; a run down; a low dyad in 3+3+2; a run up; held bends stepping down
                    // with a grace note a third above; a three-note cell; the cell over a pedal; low bent stabs; a doubled climb.
                    const auto pool = scaleOn (minorT, { 0, 2, 3, 5, 7, 8, 10 });
                    const auto mid = (double) low + 17.0 + 2.0 * lift;
                    const auto nb = juce::jmax (1, (int) std::round (endAt / bpb));
                    const int plan[15] { 0, 0, 1, 2, 2, 3, 4, 4, 5, 6, 6, 7, 8, 9, 10 };
                    const auto twist = variationSeed % 7;
                    const auto hits332 = [&] (double o, int pitch, int second)
                    {
                        const int at[6] { 0, 3, 5, 8, 11, 13 };
                        for (int i = 0; i < 6; ++i)
                        {
                            const auto length = ((i < 5 ? at[i + 1] : 16) - at[i]) * 0.25 - 0.04;
                            const auto last = i == 5;
                            put (o + scaled (at[i] * 0.25), length, last ? pitch : pitch - 2, tAt (o), i == 0, last ? E::release : E::bend, 2.0f, false);
                            if (second > 0)
                                put (o + scaled (at[i] * 0.25), length, last ? second : second - 2, tAt (o), false, last ? E::release : E::bend, 2.0f, false);
                        }
                    };
                    for (int bar = 0; bar < nb; ++bar)
                    {
                        const auto o = bar * bpb;
                        const auto tones = triadOf (o);
                        const auto r = nearPc (tones[0], mid);
                        const auto third = r + (tones[1] - tones[0] + 12) % 12;
                        const auto stage = plan[(size_t) juce::jlimit (0, 14, (bar * 15) / nb)];
                        if (stage == 0)
                        {
                            const double at[4] { 0.5, 1.0, 1.5, 2.0 };
                            for (int i = 0; i < 4; ++i)
                            {
                                put (o + scaled (at[i]), 0.44, third - 2, tAt (o), i == 0, E::bend, 2.0f, false);
                                put (o + scaled (at[i]), 0.44, r - 2, tAt (o), false, E::bend, 2.0f, false);
                            }
                            put (o + scaled (3.0), scaled (1.0) - 0.05, third - 2 - twist % 2, tAt (o), true, E::slowBend, (float) (2 + twist % 2), false);
                        }
                        else if (stage == 1)
                        {
                            put (o, bpb - 0.05, r + 12, tAt (o), true, E::release, 3.0f, false);
                            put (o, bpb - 0.05, third + 12, tAt (o), false, E::release, 3.0f, false);
                        }
                        else if (stage == 2)
                            hits332 (o, nearPc (tones[(size_t) (bar % 2 == 0 ? 0 : 2)], mid + 10.0), 0);
                        else if (stage == 3)
                        {
                            for (int k = 0; k < 16; ++k)
                                plain (o + scaled (k * 0.25), 0.23, stepIn (pool, r + 12, -k + (k % 2 == 1 ? 1 : 0) - k / 2), k % 4 == 0);
                        }
                        else if (stage == 4)
                            hits332 (o, r - 5, r);
                        else if (stage == 5)
                        {
                            for (int k = 0; k < 16; ++k)
                                plain (o + scaled (k * 0.25), 0.23, stepIn (pool, r - 12, k), k % 4 == 0);
                        }
                        else if (stage == 6)
                        {
                            const auto start = stepIn (pool, r + 7, (bar + twist) % 3 - 1);
                            const double at[3] { 0.0, 1.5, 3.0 };
                            for (int i = 0; i < 3; ++i)
                            {
                                const auto n = stepIn (pool, start, -i);
                                bentUp (o + scaled (at[i]), (i == 2 ? scaled (1.0) : scaled (1.25)) - 0.05, n, 2, false);
                                if (i < 2)
                                    plain (o + scaled (at[i] + 1.25), 0.23, stepIn (pool, n, 2), false);
                            }
                        }
                        else if (stage == 7)
                        {
                            const int cell[3] { 0, 3, 5 };
                            for (int k = 0; k < 16; ++k)
                                plain (o + scaled (k * 0.25), 0.23, r + 12 + cell[k % 3], k % 3 == 0);
                        }
                        else if (stage == 8)
                        {
                            const int cell[3] { 0, 3, 0 };
                            for (int k = 0; k < 16; ++k)
                                plain (o + scaled (k * 0.25), 0.23, k % 2 == 0 ? r + 17 : r + 12 + cell[(k / 2) % 3], k % 4 == 0);
                        }
                        else if (stage == 9)
                        {
                            for (int i = 0; i < 4; ++i)
                            {
                                put (o + scaled (i * 1.0), 0.7, r - 13, tAt (o), i == 0, E::bend, 1.0f, false);
                                put (o + scaled (i * 1.0), 0.7, r - 6, tAt (o), false, E::bend, 1.0f, false);
                            }
                        }
                        else
                        {
                            for (int k = 0; k < 16; ++k)
                                plain (o + scaled (k * 0.25), 0.23, stepIn (pool, r, k / 2), k % 2 == 0);
                        }
                    }
                    endPitch = nearPc (chordAt (total - 0.5).chord.root, mid + 12.0);
                    endEffect = E::bend;
                    endAmount = 2.0f;
                    endPitch -= 2;
                    if (endPitch < low)
                    {
                        endPitch += 2;
                        endEffect = E::vibrato;
                        endAmount = p.vibrato;
                    }
                }
                else if (p.writer == Writer::stopStartThrees)
                {
                    // Sixteen stages spread over the bars, from the band's rhythms: eighths from the and of one (the second bar
                    // stopping after three), two-note bends, one note repeated over a second guitar's held octave, three-note
                    // cells down two octaves, eighths climbing, then sparse held notes with vibrato.
                    const auto pool = scaleOn (minorT, { 0, 2, 3, 5, 7, 8, 10 });
                    const auto high0 = (double) low + 22.0 + 2.0 * lift;
                    const auto nb = juce::jmax (1, (int) std::round (endAt / bpb));
                    const auto twist = variationSeed % 7;
                    const auto onRow = [&] (double o, const char* row, auto&& each)
                    {
                        auto hit = 0;
                        for (int s = 0; s < 16; ++s)
                            if (row[s] == 'x')
                                each (o + scaled (s * 0.25), s, hit++);
                    };
                    const char* sparseRows[3] { "x-----------x-x-", "x-------------xx", "x------xx------x" };
                    for (int bar = 0; bar < nb; ++bar)
                    {
                        const auto o = bar * bpb;
                        const auto tones = triadOf (o);
                        const auto r = nearPc (tones[0], high0);
                        const auto stage = juce::jlimit (0, 15, (bar * 16) / nb);
                        if (stage < 2)
                            onRow (o, stage == 0 ? "--x-x-x-x-x-x-x-" : "--x-x-x-x-x-----", [&] (double at, int, int hit)
                            {
                                plain (at, 0.46, nearPc (tones[(size_t) ((hit + twist) % 3)], high0 + (hit % 2) * 4.0), hit == 0);
                            });
                        else if (stage < 5)
                            onRow (o, "--x-x---x-x---x-", [&] (double at, int s, int hit)
                            {
                                const auto bend = s == 6 || s == 10;
                                const auto n = stepIn (pool, r, hit % 2);
                                put (at, (s == 14 ? 0.46 : 0.7), bend ? n - 2 : n, tAt (at), hit == 0, bend ? E::bend : E::none, bend ? 2.0f : 0.0f, false);
                                put (at, (s == 14 ? 0.46 : 0.7), bend ? n - 2 - 5 : n - 5, tAt (at), false, bend ? E::bend : E::none, bend ? 2.0f : 0.0f, false);
                            });
                        else if (stage == 5)
                            for (int k = 0; k < 8; ++k)
                                plain (o + scaled (k * 0.5), 0.46, stepIn (pool, r, (k % 4) - 1), k == 0);
                        else if (stage < 8)
                        {
                            const auto n = nearPc (tones[(size_t) (take % 2 == 0 ? 2 : 0)], high0 + 3.0);
                            onRow (o, "--x-x-----x---x-", [&] (double at, int, int hit) { plain (at, 0.46, n, hit == 0); });
                            for (const auto at : { 0.0, 1.5, 3.0 })
                                put (o + scaled (at), (at == 3.0 ? 1.0 : 1.5) - 0.05, n - 12, tAt (o), false, E::none, 0.0f, true);
                        }
                        else if (stage < 10)
                        {
                            const auto top = stepIn (pool, r + 7, -(stage - 8) * 8);
                            onRow (o, "xxx-xxx-xxx-xxx-", [&] (double at, int, int hit)
                            {
                                const auto cell = hit / 3;
                                plain (at, 0.23, stepIn (pool, top, -2 * cell - hit % 3), hit % 3 == 0);
                            });
                        }
                        else if (stage == 10)
                            for (int k = 0; k < 8; ++k)
                                plain (o + scaled (k * 0.5), 0.46, stepIn (pool, r - 7, k), k == 0);
                        else
                        {
                            const auto* row = sparseRows[(size_t) ((stage + twist) % 3)];
                            auto starts = std::vector<int>();
                            for (int s = 0; s < 16; ++s)
                                if (row[s] == 'x')
                                    starts.push_back (s);
                            for (size_t i = 0; i < starts.size(); ++i)
                            {
                                const auto next = i + 1 < starts.size() ? starts[i + 1] : 16;
                                const auto n = nearPc (tones[(size_t) ((i + (size_t) bar) % 3)], high0 + 2.0);
                                held (o + scaled (starts[i] * 0.25), (next - starts[i]) * 0.25 - 0.05, n, (next - starts[i]) >= 4 ? E::vibrato : E::none, (next - starts[i]) >= 4 ? p.vibrato : 0.0f);
                            }
                        }
                    }
                    endPitch = nearPc (chordAt (total - 0.5).chord.root, high0);
                }
                else if (p.writer == Writer::pickupPushes)
                {
                    // Twelve stages spread over the bars, a ballad: the fifth held, two sixteenths and a quarter on the minor
                    // third, the root on four; a long sixth and an arpeggio up; the fourth held over a note under; a third bent up
                    // from below and a step down with a pickup of the fifth; the first two again; nearly silent bars, a note
                    // pushed on the last sixteenth, climbing an octave; the top with a triplet turn; a triplet fall home; low.
                    const auto mid = (double) low + 12.0 + 2.0 * lift;
                    const auto nb = juce::jmax (1, (int) std::round (endAt / bpb));
                    const auto pool = scaleOn (minorT, { 0, 2, 3, 5, 7, 8, 10 });
                    const auto tonic = nearPc (minorT, mid);
                    const auto eg = runGrid (1.0 / 3.0);
                    const auto twist = variationSeed % 7;
                    auto pushes = 0;
                    for (int bar = 0; bar < nb; ++bar)
                    {
                        const auto o = bar * bpb;
                        const auto stage = juce::jlimit (0, 11, (bar * 12) / nb);
                        const auto t = tonic;
                        if (stage == 0 || stage == 4)
                        {
                            held (o, scaled (1.5) - 0.05, t + (take % 2 == 0 ? 7 : 5), E::vibrato, p.vibrato);
                            plain (o + scaled (1.5), 0.23, t + 3, true);
                            plain (o + scaled (1.75), 0.23, t + 3, false);
                            plain (o + scaled (2.0), scaled (1.0) - 0.05, t + 3, false);
                            held (o + scaled (3.0), scaled (1.0) - 0.05, t + 12, E::vibrato, p.vibrato);
                        }
                        else if (stage == 1 || stage == 5)
                        {
                            held (o, scaled (2.0) - 0.05, t + 8, E::vibrato, p.vibrato);
                            const int up[4] { 8, 12, 15, 19 };
                            for (int i = 0; i < 4; ++i)
                                plain (o + scaled (2.0 + i * 0.5), 0.46, t + up[i] - (twist % 3 == 2 && i == 3 ? 12 : 0), i == 0);
                        }
                        else if (stage == 2)
                        {
                            held (o, scaled (2.5) - 0.05, t + 5, E::vibrato, p.vibrato);
                            plain (o + scaled (2.5), scaled (1.5) - 0.05, t + 3, false);
                        }
                        else if (stage == 3)
                        {
                            bentUp (o, scaled (2.5) - 0.05, nearPc (triadOf (o)[1], mid + 3.0), 1, false);
                            plain (o + scaled (2.5), scaled (0.75) - 0.05, stepIn (pool, nearPc (triadOf (o)[1], mid + 3.0), -1), false);
                            for (int k = 0; k < 3; ++k)
                                plain (o + scaled (3.25 + k * 0.25), 0.23, t + 7, k == 0);
                        }
                        else if (stage < 9)
                        {
                            const auto n = stepIn (pool, t + 7, 2 + pushes * (1 + twist % 2));
                            ++pushes;
                            held (o + scaled (3.75), 1.0, n, E::vibrato, p.vibrato);
                        }
                        else if (stage == 9)
                        {
                            const auto top = stepIn (pool, t + 7, 3 + pushes * (1 + twist % 2));
                            plain (o + scaled (1.0), 0.23, stepIn (pool, top, -1), true);
                            plain (o + scaled (1.25), 0.23, stepIn (pool, top, -1), false);
                            held (o + scaled (1.5), scaled (1.5) - 0.05, top, E::vibrato, p.vibrato);
                            const int turn[3] { 1, 0, -1 };
                            auto x = o + scaled (3.0);
                            for (int k = 0; k < 3 && x < o + bpb - 1.0e-6; ++k, x += eg)
                                plain (x, eg - 0.02, stepIn (pool, top, turn[k]), k == 0);
                        }
                        else if (stage == 10)
                        {
                            const auto tones = triadOf (o);
                            auto x = o;
                            for (int k = 0; k < 12 && x < o + bpb - 1.0e-6; ++k, x += eg)
                                plain (x, eg - 0.02, nearPc (tones[(size_t) (2 - k % 3)], mid + 19.0 - 2.0 * k), k % 3 == 0);
                        }
                        else
                        {
                            held (o, scaled (2.5) - 0.05, nearPc (triadOf (o)[0], mid - 5.0), E::vibrato, p.vibrato);
                            plain (o + scaled (3.0), 0.46, nearPc (triadOf (o)[0], mid - 5.0) + 2, false);
                            plain (o + scaled (3.5), 0.46, nearPc (triadOf (o)[0], mid - 5.0) + 3, false);
                        }
                    }
                    endPitch = nearPc (chordAt (total - 0.5).chord.root, mid);
                }
                else if (p.writer == Writer::rollingCells)
                {
                    // (0.307.0, round fourteen's solo; shapes only) Four parts over the bars: three-note scale cells (a step up,
                    // a step up, a step back) in sixteenths starting a step higher each beat, a bar falling by scale to the low
                    // root; a high fifth held and answered by two flicks (a half step over, a step under), eighth neighbour
                    // phrases; rising eighth-triplet pairs and a bar of tenths (a second guitar); a four-note turn on every beat
                    // landing on the flat three, five, flat six and octave; then a scale run falling to the low tonic.
                    const auto mid = (double) low + 12.0 + 2.0 * lift;
                    const auto nb = juce::jmax (1, (int) std::round (endAt / bpb));
                    const auto pool = scaleOn (minorT, { 0, 2, 3, 5, 7, 8, 10 });
                    const auto tonic = nearPc (minorT, mid);
                    const auto eg = runGrid (1.0 / 3.0);
                    const auto sg = runGrid (0.25);
                    const auto twist = variationSeed % 7;
                    for (int bar = 0; bar < nb; ++bar)
                    {
                        const auto o = bar * bpb;
                        const auto part = juce::jlimit (0, 3, (bar * 4) / nb);
                        const auto inPart = bar - (part * nb + 3) / 4;
                        if (part == 0)
                        {
                            if (inPart % 3 == 2 || bar == nb / 4 - 1)
                            {
                                // A bar falling by scale from the top to the low root.
                                auto x = o;
                                for (int k = 0; x < o + bpb - 1.0e-6; ++k, x += sg)
                                    plain (x, sg - 0.02, stepIn (pool, tonic + 14, -k), k % 4 == 0);
                                continue;
                            }
                            for (int beat = 0; beat < (int) std::round (bpb); ++beat)
                            {
                                const auto start = stepIn (pool, tonic, beat + inPart * 4 + twist % 3 - (take == 3 ? 2 : 0));
                                static constexpr int cell[4] { 0, 1, 2, 1 };
                                for (int k = 0; k < 4; ++k)
                                    plain (o + beat + k * sg, sg - 0.02, stepIn (pool, start, cell[k]), k == 0);
                            }
                        }
                        else if (part == 1)
                        {
                            const auto top = nearPc (minorT + (take % 2 == 0 ? 7 : 10), mid + 7.0 + (twist % 2));
                            if (inPart % 2 == 0)
                            {
                                held (o, scaled (1.5) - 0.05, top, E::vibrato, p.vibrato);
                                plain (o + scaled (1.5), 0.23, top + 1, true);
                                plain (o + scaled (1.75), 0.23, stepIn (pool, top, -1), false);
                                held (o + scaled (2.0), scaled (1.5) - 0.05, top, E::vibrato, p.vibrato);
                                plain (o + scaled (3.5), 0.23, top + 1, true);
                                plain (o + scaled (3.75), 0.23, stepIn (pool, top, -1), false);
                            }
                            else
                                for (int k = 0; k < 8; ++k)
                                    plain (o + scaled (k * 0.5), 0.46, stepIn (pool, top, k % 2 == 0 ? -(k / 2) : -(k / 2) + 1), k == 0);
                        }
                        else if (part == 2)
                        {
                            if (inPart % 2 == 0)
                            {
                                auto x = o;
                                for (int k = 0; x < o + bpb - 1.0e-6; ++k, x += eg)
                                    plain (x, eg - 0.02, stepIn (pool, tonic, (k / 2) * 2 + k % 2 + twist % 2), k % 2 == 0);
                            }
                            else
                                for (int k = 0; k < 8; ++k)
                                {
                                    const auto n = stepIn (pool, tonic + 3, k % 4);
                                    duet (o + scaled (k * 0.5), 0.46, n, stepIn (pool, n, 2), k == 0, E::none, 0.0f);
                                }
                        }
                        else
                        {
                            static constexpr int lands[4] { 3, 7, 8, 12 };
                            for (int beat = 0; beat < (int) std::round (bpb); ++beat)
                            {
                                const auto land = tonic + lands[(beat + inPart + take) % 4];
                                const auto at = o + beat;
                                plain (at, sg - 0.02, land, true);
                                plain (at + sg, sg - 0.02, stepIn (pool, land, 1), false);
                                plain (at + 2 * sg, sg - 0.02, land, false);
                                plain (at + 3 * sg, sg - 0.02, stepIn (pool, land, -1), false);
                            }
                        }
                    }
                    // The last two bars before the held ending: a scale run falling to the low tonic.
                    {
                        const auto from = juce::jmax (0.0, endAt - 2.0 * bpb);
                        clear (from);
                        eraseFrom (from);
                        auto x = from;
                        for (int k = 0; x < endAt - 1.0e-6; ++k, x += sg)
                            plain (x, sg - 0.02, stepIn (pool, tonic + 12, -k), k % 4 == 0);
                    }
                    endPitch = nearPc (minorT, mid - 12.0);
                }
                endAt = juce::jlimit (0.0, juce::jmax (0.0, total - 0.25), endAt);
                clear (endAt);
                eraseFrom (endAt);
                put (endAt, total - endAt, endPitch, 0.9f, true, endEffect, endAmount, false);
                lastLanding = (int) notes.size() - 1;
                burstSpans.push_back ({ 0.0, total });
                cursor = loopEnd;
                break;
            }
        }
        if (p.writer == Writer::gearStream && bars >= 4)
            loopEnd = juce::jmax (beatsPerBar, std::floor (bars * 0.5 + 1.0e-6) * beatsPerBar);
        while (cursor < loopEnd - 0.5)
        {
            const auto t = (float) (cursor / juce::jmax (1.0e-6, total));
            // A wave here.
            if (waveIndex < waves.size() && cursor >= waves[waveIndex].from - beatsPerBar * 0.5 - 1.0e-6)
            {
                const auto& w = waves[waveIndex++];
                const auto from = juce::jmax (cursor, w.from);
                if (w.landing - from >= 0.75)
                {
                    ringOn (from);
                    const auto tw = (float) (from / total);
                    writeBurst (from, w.landing, centreAt (from) + 2.0, tw, burstCount++, w.peak);
                    const auto land = nearestOf (chordTones (w.landing), centreAt (w.landing) + 4.0, low, high);
                    addNote (notes, w.landing, w.until - w.landing - 0.02, land, velocityAt (tw, true));
                    lastLanding = (int) notes.size() - 1;
                    calmUntil = w.until + beatsPerBar;
                }
                cursor = juce::jmax (cursor, w.until);
                continue;
            }
            const auto limit = waveIndex < waves.size() ? juce::jmax (cursor, waves[waveIndex].from) : loopEnd;

            // Repetition: the call played again, the theme when the chords come round, the opening restated.
            const Phrase* copyFrom = nullptr;
            auto shift = 0.0;
            auto newNotes = false;
            auto forcedSteps = 0, octaveUp = 0;   // (0.135.0: a call raised; the opening an octave up)
            if (! history.empty())
            {
                const auto& prev = history.back();
                const auto barsOf = [&] (double beats) { return std::ceil (beats / beatsPerBar - 1.0e-6) * beatsPerBar; };
                // A period: the opening phrase's length in whole bars, rounded up to 1, 2, 4 or 8 bars (the theme:
                // the chords' cycle), so the copies fall where the tune and the chords come round.
                const auto& head = history.front();
                auto period = beatsPerBar;
                while (period < head.end - head.start - 1.0e-6 && period < 8.0 * beatsPerBar)
                    period *= 2.0;
                if (p.restate)
                    period = juce::jmax (period, 2.0 * beatsPerBar);   // (room for the tune to ring before it comes back)
                if (p.cycleTheme && cycle > 0.0)
                    period = cycle;
                const auto nextCopy = std::ceil ((cursor - head.start) / period - 1.0e-6) * period;
                // (the tune comes back on its place: the held note before it rings on up to it)
                if (p.octaveRestate && history.size() == 1)
                {
                    // (0.135.0) The first phrase again, an octave up, straight after it.
                    copyFrom = &head;
                    shift = barsOf (cursor - head.start + 1.0e-6);
                    octaveUp = 12;
                }
                else if (p.climbingCalls && phraseNo % 2 == 1 && phraseNo <= 5)
                {
                    // (0.135.0) The call back, each time two scale steps higher, its rhythm kept.
                    copyFrom = &head;
                    shift = barsOf (cursor - head.start + 1.0e-6);
                    newNotes = true;
                    forcedSteps = phraseNo + 1;
                }
                else if (p.restate || ((p.cycleTheme && cycle > 0.0) && nextCopy - (cursor - head.start) <= period * 0.5 + 1.0e-6))
                {
                    copyFrom = &head;
                    shift = nextCopy;
                }
                else if (p.repeatPair && ! repeatedLast && r.nextFloat() < 0.35f)
                {
                    copyFrom = &prev;
                    shift = barsOf (cursor - prev.start + 1.0e-6);
                }
                else if (p.seqShare > 0.0f && r.nextFloat() < p.seqShare)
                {
                    copyFrom = &prev;
                    shift = barsOf (cursor - prev.start + 1.0e-6);
                    newNotes = true;
                }
                if (copyFrom != nullptr && copyFrom->end + shift > limit + 1.0e-6)
                {
                    if (p.restate)
                    {
                        // (the tune only: no room for it again, the held note rings on)
                        ringOn (limit);
                        cursor = limit;
                        continue;
                    }
                    copyFrom = nullptr;
                }
            }
            if (copyFrom != nullptr)
            {
                ringOn (copyFrom->start + shift);
                Phrase again { copyFrom->start + shift, copyFrom->end + shift, {} };
                const auto steps = newNotes ? (forcedSteps != 0 ? forcedSteps : (r.nextBool() ? 2 : -2)) : 0;
                const auto octave = p.restate && (copyFrom->start + shift) >= total * 0.5 - 1.0e-6 ? 12 : octaveUp;   // (where the copy lands)
                for (auto n : copyFrom->notes)
                {
                    const auto sourceKey = std::lround (n.beat * 960.0);
                    const auto sourcePitch = n.pitch;
                    n.beat += shift;
                    if (newNotes)
                    {
                        const auto pool = poolOf (scaleAt (n.beat), low, high);
                        if (! pool.empty())
                            n.pitch = pool[(size_t) juce::jlimit (0, (int) pool.size() - 1, nearestIndex (pool, n.pitch) + steps)];
                    }
                    else
                        n.pitch = snapToScale (n.pitch + (n.pitch + octave <= high && n.pitch + octave >= low ? octave : 0), n.beat);
                    n.effect = LineNote::Effect::none;
                    notes.push_back (n);
                    again.notes.push_back (n);
                    copied.insert (std::lround (n.beat * 960.0));
                    copyLinks.push_back ({ std::lround (n.beat * 960.0), n.pitch, sourceKey, sourcePitch });
                    if (octaveUp > 0 && p.restateInOctaves && n.pitch - 12 >= low)
                    {
                        // (in octaves: the note an octave under it too, the second guitar's on a lane with two tracks)
                        auto under = n;
                        under.pitch -= 12;
                        under.harmony = true;
                        notes.push_back (under);
                    }
                }
                lastLanding = (int) notes.size() - 1;
                history.push_back (again);
                repeatedLast = true;
                cursor = again.end + (r.nextFloat() < p.restChance ? p.restBeats : 0.0);
                ++phraseNo;
                continue;
            }
            repeatedLast = false;

            // The landing place: a bar line, beat 3, or the last eighth before a bar line (tied over it).
            auto pickup = 0.5 * (double) (1 + r.nextInt (juce::jmax (1, juce::roundToInt (p.pickupMax * 2.0))));
            if (p.upbeatEntry && phraseNo == 0)
                pickup = juce::jmax (pickup, 1.0);
            const auto earliest = cursor + pickup;
            struct Place { double at; float weight; };
            std::vector<Place> places;
            for (auto bar = (int) std::floor (earliest / beatsPerBar); bar * beatsPerBar < earliest + beatsPerBar * 1.5; ++bar)
            {
                const auto o = bar * beatsPerBar;
                places.push_back ({ o, p.landBeat1 });
                places.push_back ({ o + beatsPerBar * 0.5, (1.0f - p.landBeat1) * (p.tiedLandings ? 0.25f : 0.6f) });
                places.push_back ({ o - beatsPerBar * 0.125, (1.0f - p.landBeat1) * (p.tiedLandings ? 0.75f : 0.4f) });   // (0.135.0: tied over)
            }
            auto weightSum = 0.0f;
            for (const auto& pl : places)
                if (pl.at >= earliest - 1.0e-6 && pl.at <= limit - 0.75)
                    weightSum += pl.weight;
            double landAt = -1.0;
            if (weightSum > 0.0f)
            {
                auto pick = r.nextFloat() * weightSum;
                for (const auto& pl : places)
                    if (pl.at >= earliest - 1.0e-6 && pl.at <= limit - 0.75)
                    {
                        if (pick < pl.weight) { landAt = pl.at; break; }
                        pick -= pl.weight;
                    }
            }
            if (landAt < 0.0)
            {
                // No room for a whole phrase: the held note rings on to the wave or the end.
                ringOn (limit);
                cursor = limit;
                continue;
            }
            auto hold = juce::jmin (p.holdMin + (p.holdMax - p.holdMin) * r.nextDouble(), limit - landAt);
            // (0.128.0) The first note the solo lands on held long (4 to 6 beats in 8 bars or more, 6 to 8 in 16).
            if (p.longEnds && history.empty() && bars >= 8)
                hold = juce::jmin (limit - landAt, juce::jmax (hold, (bars >= 16 ? 6.0 : 4.0) + 2.0 * r.nextDouble()));
            const auto pickStart = landAt - pickup;
            ringOn (pickStart);

            // How busy: the style's density, calmer after a wave, the two-speed solo slow first.
            auto perBeat = p.notesPerBeat;
            if (cursor < calmUntil)
                perBeat *= 0.5f;
            if (p.calmFirst && t < 0.375f)
            {
                perBeat *= 0.4f;   // (0.135.0: a note or two a bar first)
                hold = juce::jmin (limit - landAt, juce::jmax (hold, beatsPerBar * 0.75));
            }
            const auto grid = p.noSixteenths ? 0.5 : gridFor (perBeat > 1.6f ? 0.25 : 0.5);
            const auto count = juce::jlimit (1, juce::jmax (1, (int) std::floor (pickup / grid + 1.0e-6)),
                                             juce::roundToInt (perBeat * pickup * (0.7 + 0.6 * r.nextDouble())));
            auto at = rhythmOf (count, pickup, grid, r, false);
            if (p.upbeatEntry && phraseNo == 0)
                for (auto& x : at)
                    x = juce::jmax (x, 0.5 - pickStart);   // (in on an upbeat)
            at.erase (std::unique (at.begin(), at.end(), [] (double a, double b) { return std::abs (a - b) < 1.0e-6; }), at.end());

            Phrase phrase { pickStart, landAt + hold, {} };
            auto centre = centreAt (landAt);
            // (FALLING MAJOR MELODY: each phrase lands lower than the last, starting high again at the bottom)
            if (p.falling && previousLand > 0)
                centre = previousLand - 2 < low + 5 ? (double) low + p.climb : juce::jmin (centre, (double) previousLand - 2.0);
            auto land = landingPitch (landAt, centre);
            previousLand = land;
            // Pickups: by step into the landing, from above about two times in three.
            const auto falling = r.nextFloat() < 0.66f;
            {
                auto pool = poolOf (scaleAt (pickStart), low, high);
                if (! pool.empty())
                {
                    std::vector<int> pitches (at.size());
                    auto idx = nearestIndex (pool, land);
                    for (int i = (int) at.size() - 1; i >= 0; --i)
                    {
                        auto step = r.nextFloat() < 0.2f ? 2 : 1;
                        if (r.nextFloat() < 0.15f)
                            step = 0;   // (a repeated note)
                        idx = juce::jlimit (0, (int) pool.size() - 1, idx + (falling ? step : -step));
                        pitches[(size_t) i] = pool[(size_t) idx];
                    }
                    // (0.133.0) A two-note pickup thrown two octaves under the phrase (one under where there's no room).
                    if (p.throws && pitches.size() >= 3 && r.nextFloat() < 0.35f)
                        for (size_t i = 0; i < 2; ++i)
                            pitches[i] -= pitches[i] - 24 >= low ? 24 : pitches[i] - 12 >= low ? 12 : 0;
                    for (size_t i = 0; i < at.size(); ++i)
                    {
                        const auto x = pickStart + at[i];
                        auto pitch = snapToScale (pitches[i], x);
                        if (p.chromaticPassing && std::abs (at[i] - std::round (at[i])) > 1.0e-6 && r.nextFloat() < 0.25f)
                            pitch += r.nextBool() ? 1 : -1;
                        const auto next = i + 1 < at.size() ? pickStart + at[i + 1] : landAt;
                        addNote (notes, x, next - x, juce::jlimit (low, high, pitch), velocityAt (t, i == 0));
                        phrase.notes.push_back (notes.back());
                        if (p.harmonyThirds && phraseNo % 3 == 2)
                        {
                            const auto here = poolOf (scaleAt (x), low, high);
                            const auto k = nearestIndex (here, pitch);
                            if (k + 2 < (int) here.size())
                                addNote (notes, x, next - x, here[(size_t) k + 2], velocityAt (t, false));
                        }
                    }
                    // A grace note a whole step under the landing, just before it.
                    if (p.graceNotes && shortestStep <= 0.125 && r.nextFloat() < p.graceShare && land - 2 >= low)
                    {
                        addNote (notes, landAt - 0.125, 0.1, land - 2, velocityAt (t, false));
                        phrase.notes.push_back (notes.back());
                    }
                    if (p.tension && ! phrase.notes.empty() && land + 1 <= high)
                        tensionTargets.push_back (landAt);
                }
            }
            addNote (notes, landAt, hold - 0.02, land, velocityAt (t, true));
            lastLanding = (int) notes.size() - 1;
            phrase.notes.push_back (notes.back());
            // A chord rake under the landing now and then (two notes struck with it).
            if (p.rakes && r.nextFloat() < 0.3f)
                for (const auto under : { 5, 9 })
                    if (land - under >= low && inScale (land - under, landAt))
                    {
                        addNote (notes, landAt, juce::jmin (hold, 1.0), land - under, velocityAt (t, false));
                        break;
                    }
            history.push_back (phrase);
            cursor = landAt + hold + (r.nextFloat() < p.restChance ? p.restBeats : 0.0);
            if (p.longFirstRest && phraseNo == 0)
            {
                cursor += 4.0;       // (0.134.0: silence after the first statement,
                lastLanding = -1;    //  the held note not ringing on through it)
            }
            ++phraseNo;
        }

        // (0.135.0) GEAR-SHIFT STREAM: from halfway one unbroken stream of four-note turning cells (each played twice,
        // then moved a scale step), the gear shifting only at bar lines (sixteenths, sextuplets, thirty-seconds), one
        // cell looped at the top, then the held end.
        if (p.writer == Writer::gearStream && loopEnd < phrasesEnd - beatsPerBar)
        {
            clear (loopEnd);
            const auto from = loopEnd, until = phrasesEnd - 1.0;
            const auto streamBars = juce::jmax (1.0, std::floor ((until - from) / beatsPerBar + 1.0e-6));
            const auto gearAt = [&] (double x)
            {
                const auto bar = std::floor ((x - from) / beatsPerBar + 1.0e-6);
                const auto share = bar / streamBars;
                return share < 0.25 ? 0 : share < 0.6 ? 1 : share < 0.85 ? 2 : 3;
            };
            const int cell[] = { 0, 1, 0, -1 };
            auto pool = poolOf (scaleAt (from), low, high);
            auto base = juce::jlimit (1, juce::jmax (1, (int) pool.size() - 3), nearestIndex (pool, centreAt (from)));
            auto dir = 1, k = 0, cells = 0;
            auto x = from;
            while (x < until - 1.0e-9)
            {
                const auto gear = gearAt (x);
                const auto g = runGrid (gear == 0 ? 0.25 : gear == 2 ? 0.125 : 1.0 / 6.0);
                if (x + g > until + 1.0e-9)
                    break;
                addNote (notes, x, g, pool[(size_t) juce::jlimit (0, (int) pool.size() - 1, base + cell[k % 4])], velocityAt ((float) (x / total), k % 4 == 0));
                x += g;
                if (++k % 4 == 0 && gear < 3 && ++cells % 2 == 0)
                {
                    base += dir;
                    if (base >= (int) pool.size() - 2 || base <= 1)
                        dir = -dir;
                }
            }
            burstSpans.push_back ({ from, x });
            heldAt (x, phrasesEnd - x - 0.02, nearestOf (chordTones (x), (double) high - 5.0, low, high), 1.0f);
            ++phraseNo;
        }
        if (endHold > 0.0)
            ringOn (total);
        // (0.116.0) A two-bar lick played twice to finish.
        if (lickBars > 0)
        {
            ringOn (phrasesEnd);
            const auto from = phrasesEnd;
            burstSpans.push_back ({ from, total - beatsPerBar });   // (played the same both times: no bends added)
            const auto g = gridFor (0.25);
            auto pool = poolOf (scaleAt (from), low, high);
            if (! pool.empty())
            {
                std::vector<LineNote> lick;
                auto idx = nearestIndex (pool, centreAt (from) + 3.0);
                const auto length = 2.0 * beatsPerBar;
                for (auto x = 0.0; x < length - 1.0 - 1.0e-9; x += g)
                {
                    if (r.nextFloat() < 0.18f)
                        continue;
                    idx = juce::jlimit (0, (int) pool.size() - 1, idx + (r.nextFloat() < 0.6f ? -1 : 1));
                    LineNote n;
                    n.beat = x;
                    n.length = g;
                    n.pitch = pool[(size_t) idx];
                    n.velocity = GuitarVelocity::of (velocityAt (0.9f, std::abs (x - std::round (x)) < 1.0e-6));
                    lick.push_back (n);
                }
                LineNote held;
                held.beat = length - 1.0;
                held.length = 0.98;
                held.pitch = nearestOf (chordTones (from), (double) pool[(size_t) idx], low, high);
                held.velocity = GuitarVelocity::of (velocityAt (0.9f, true));
                lick.push_back (held);
                for (const auto copy : { 0.0, length })
                    for (auto n : lick)
                    {
                        n.beat += from + copy;
                        if (n.beat < total - 1.0e-6)
                            notes.push_back (n);
                    }
            }
        }
        // (0.116.0) Walking down to a long low root over the last two bars.
        if (p.walkDown && bars >= 4)
        {
            const auto from = total - 2.0 * beatsPerBar;
            notes.erase (std::remove_if (notes.begin(), notes.end(), [from] (const LineNote& n) { return n.beat >= from - 1.0e-6; }), notes.end());
            for (auto& n : notes)
                n.length = juce::jmin (n.length, juce::jmax (0.05, from - n.beat - 0.02));
            auto pool = poolOf (scaleAt (from), low, high);
            if (! pool.empty())
            {
                const auto rootLow = nearestOf ({ chordAt (total - 0.5).chord.root }, (double) low + 2.0, low, high);
                auto idx = nearestIndex (pool, rootLow + 9.0);
                for (auto x = from; x < total - beatsPerBar - 1.0e-9; x += 1.0)
                {
                    addNote (notes, x, 0.95, pool[(size_t) idx], velocityAt (0.6f, false));
                    idx = juce::jmax (0, idx - 1);
                }
                addNote (notes, total - beatsPerBar, beatsPerBar, rootLow, velocityAt (0.5f, true));
            }
        }

        // (0.134.0) The last quarter down low: everything from three quarters of the way an octave under .
        if (p.lowLastQuarter)
        {
            const auto from = total * 0.75 - 1.0e-6;
            for (auto& n : notes)
                if (n.beat >= from && n.pitch - 12 >= low)
                    n.pitch -= 12;   // (each note that fits; one already low stays)
        }
        std::stable_sort (notes.begin(), notes.end(), [] (const LineNote& a, const LineNote& b) { return a.beat < b.beat; });
        if (notes.empty())
            return solo;

        // The ending: the last note on the last chord's root, held to the end (one note: a rake or double stop
        // struck with it goes).
        {
            const auto lastBeat = notes.back().beat;
            auto top = notes.size() - 1;
            for (size_t i = 0; i < notes.size(); ++i)
                if (std::abs (notes[i].beat - lastBeat) < 1.0e-6 && notes[i].pitch > notes[top].pitch)
                    top = i;
            std::swap (notes[top], notes.back());
            notes.erase (std::remove_if (notes.begin(), notes.end() - 1, [lastBeat] (const LineNote& n) { return std::abs (n.beat - lastBeat) < 1.0e-6; }),
                         notes.end() - 1);
        }
        // (0.116.0) The last chord gets its own landing: a note held from before it lets go as it comes.
        if (const auto lastChord = spans.back().start - origin; ! p.lastAsWritten && notes.back().beat < lastChord - 1.0e-6 && total - lastChord >= 0.5)
        {
            for (auto& n : notes)
                n.length = juce::jmin (n.length, juce::jmax (0.05, lastChord - n.beat - 0.02));
            addNote (notes, lastChord, total - lastChord, notes.back().pitch, velocityAt (0.6f, true));
        }
        {
            auto& last = notes.back();
            const auto& c = chordAt (last.beat).chord;
            const auto& lastSpan = chordAt (last.beat);
            const auto minorTonicPc = lastSpan.key.minor ? lastSpan.key.pitchClass() : pcOf (lastSpan.key.pitchClass() + 9);
            const auto endPc = p.endTone == 1 ? (lastSpan.key.minor ? minorTonicPc : lastSpan.key.pitchClass())
                             : p.endTone == 2 ? pcOf (c.root + (c.type == Chord::Type::minor || c.type == Chord::Type::diminished ? 3 : 4))
                             : p.endTone == 3 ? pcOf (minorTonicPc + 3) : pcOf (c.root);   // (0.162.0: the key's note, else the root)
            // (0.162.0) A bent last note keeps its bend: the note it sounds is the one aimed for.
            const auto bentBy = p.endTone > 0 && (last.effect == LineNote::Effect::bend || last.effect == LineNote::Effect::slowBend)
                              ? juce::roundToInt (last.amount) : 0;
            if (! p.lastAsWritten)   // (0.207.0: the round-six writers choose their own last note)
                last.pitch = nearestOf ({ endPc }, p.endHigh ? (double) high - 4.0 : (double) last.pitch + bentBy, low + bentBy, high) - bentBy;   // (0.67.0: or high)
            last.length = juce::jmax (last.length, total - last.beat);
            last.technique = LineNote::Technique::normal;
        }

        // Expression: on long single notes outside the bursts, a bend into the note or vibrato.
        const auto inBurst = [&burstSpans] (double beat)
        {
            for (const auto& [a, b] : burstSpans)
                if (beat >= a - 1.0e-9 && beat < b - 1.0e-9)
                    return true;
            return false;
        };
        const auto single = [&notes] (size_t i)
        {
            for (size_t k = 0; k < notes.size(); ++k)
                if (k != i && std::abs (notes[k].beat - notes[i].beat) < HumanizeLimits::together)
                    return false;
            return true;
        };
        std::vector<LineNote> added;
        auto tremoloUsed = false;
        auto pinchBar = -2;
        auto dipUsed = false;
        auto overbendUsed = false;
        auto harmonicBar = -1;
        for (size_t i = 0; i < notes.size(); ++i)
        {
            auto& n = notes[i];
            if (inBurst (n.beat) || n.technique != LineNote::Technique::normal || ! single (i) || copied.count (std::lround (n.beat * 960.0)) > 0)
                continue;
            const auto t = (float) (n.beat / juce::jmax (1.0e-6, total));
            const auto isLast = i + 1 == notes.size();
            const auto minorRoot = chordAt (n.beat).key.minor ? chordAt (n.beat).key.pitchClass() : chordAt (n.beat).key.pitchClass() + 9;
            // Blues curls: a flat third bent a little sharp.
            if (p.curls && ! p.noBends && ! isLast && pcOf (n.pitch) == pcOf (minorRoot + 3) && n.length < 0.75 && r.nextFloat() < 0.5f)
            {
                n.effect = LineNote::Effect::bend;
                n.amount = 0.5f;
                continue;
            }
            // (0.116.0) A short note bent now and then (about one in twenty), a whole step.
            if (! p.escalate && ! p.noBends && n.length >= 0.25 && n.length < 0.75 && ! isLast && n.pitch - 2 >= low && r.nextFloat() < 0.05f)
            {
                const auto size = p.halfStepShortBends ? 1 : 2;   // (0.135.0: a half step where the style bends so)
                n.pitch -= size;
                n.effect = LineNote::Effect::bend;
                n.amount = (float) size;
                continue;
            }
            // (0.133.0) The whammy scooped up into a phrase's first note or a held note (2, 3 or now and then 12
            // semitones, in 0.06 s).
            if (p.scoopShare > 0.0f && ! isLast && n.length >= 0.25)
            {
                const auto opens = i == 0 || n.beat - (notes[i - 1].beat + notes[i - 1].length) > 0.4 || notes[i - 1].length >= 1.5;
                if ((opens || n.length >= 1.0) && r.nextFloat() < p.scoopShare)
                {
                    const auto pick = r.nextFloat();
                    n.effect = LineNote::Effect::scoop;
                    n.amount = p.scoopAmount > 0.0f ? p.scoopAmount : pick < 0.15f ? 12.0f : pick < 0.45f ? 3.0f : 2.0f;
                    continue;
                }
            }
            // (0.128.0) A slide up into a phrase's first note (after a rest or a long held note).
            if (! isLast && n.length >= 0.25 && n.pitch - 3 >= low)
            {
                const auto opens = i == 0 || n.beat - (notes[i - 1].beat + notes[i - 1].length) > 0.4 || notes[i - 1].length >= 1.5;
                if (opens && r.nextFloat() < p.slideShare)
                {
                    n.effect = LineNote::Effect::slideIn;
                    n.amount = 3.0f;
                    continue;
                }
            }
            if (n.length < 0.75 || isLast)
                continue;
            // (0.128.0) A fall-off out of a long held note now and then.
            if (n.length >= 1.5 && r.nextFloat() < p.fallShare)
            {
                n.effect = LineNote::Effect::fallOff;
                n.amount = p.fallAmount;
                continue;
            }
            const auto bar = (int) std::floor (n.beat / beatsPerBar);
            if (p.harmonics && bar % 4 == 0 && bar != harmonicBar && t > 0.15f)
            {
                harmonicBar = bar;
                n.technique = LineNote::Technique::harmonic;
                continue;
            }
            if (p.pinchSqueals && bar - pinchBar >= 2)
            {
                // A pinch-harmonic squeal shaken wide, every two bars at most.
                pinchBar = bar;
                n.velocity = GuitarVelocity::of (vel.pinch);
                n.effect = LineNote::Effect::vibrato;
                n.amount = p.vibrato;
                continue;
            }
            if (p.dip && ! dipUsed && t > 0.5f && n.length >= 1.0)
            {
                // (0.68.0) A whammy dip: down a semitone and back, like a voice.
                dipUsed = true;
                n.effect = LineNote::Effect::dive;
                n.amount = 1.0f;
                continue;
            }
            if (p.tremolo && ! tremoloUsed && t > 0.7f)
            {
                tremoloUsed = true;
                n.technique = LineNote::Technique::tremolo;
                continue;
            }
            // (0.129.0) The whammy bar: a held phrase end dived away (7 to 12 semitones, as far as the bend range
            // reaches), a held note shaken.
            if (p.diveShare > 0.0f && n.length >= 1.5 && r.nextFloat() < p.diveShare)
            {
                n.effect = LineNote::Effect::dive;
                n.amount = (float) (7 + r.nextInt (6));
                continue;
            }
            if (p.wobbleShare > 0.0f && n.length >= 1.0 && r.nextFloat() < p.wobbleShare)
            {
                n.effect = LineNote::Effect::wobble;
                n.amount = 1.0f;
                continue;
            }
            // (0.129.0) A trill: the note and the scale note above it in turn, fast, over its first two fifths,
            // then the note held.
            if (p.trillShare > 0.0f && n.length >= 2.0 && r.nextFloat() < p.trillShare)
            {
                const auto here = poolOf (scaleAt (n.beat), low, high);
                const auto at = nearestIndex (here, n.pitch);
                if (at + 1 < (int) here.size())
                {
                    const auto g = gridFor (bpm > 0.0 ? juce::jlimit (0.125, 0.25, bpm / 60.0 / 12.0) : 0.125);
                    const auto upper = here[(size_t) at + 1];
                    const auto until = n.beat + n.length * 0.4;
                    auto k = 0;
                    for (auto x = n.beat; x < until - g * 0.5; x += g, ++k)
                    {
                        LineNote m = n;
                        m.beat = x;
                        m.length = g;
                        m.pitch = k % 2 == 0 ? n.pitch : upper;
                        m.effect = LineNote::Effect::none;
                        added.push_back (m);
                    }
                    const auto held = n.beat + n.length - (n.beat + k * g);
                    n.beat += k * g;
                    n.length = held;
                    n.effect = LineNote::Effect::vibrato;
                    n.amount = p.vibrato;
                    continue;
                }
            }
            // (0.129.0) The anthem bend: the note struck, then bent slowly up into it from a whole step under.
            // (A real unison bend holds the note on another string while one bends up to it; a pitch bend moves the
            // whole channel, so here the bend comes after the strike.)
            if (p.unisonBends && n.length >= 2.0 && n.pitch - 2 >= low && r.nextFloat() < 0.5f)
            {
                const auto strike = juce::jmin (0.5, n.length / 3.0);
                LineNote bent = n;
                bent.beat = n.beat + strike;
                bent.length = n.length - strike;
                bent.pitch = n.pitch - 2;
                bent.effect = LineNote::Effect::slowBend;
                bent.amount = 2.0f;
                added.push_back (bent);
                n.length = strike - 0.02;
                n.effect = LineNote::Effect::ring;   // (no controller; kept off legato's overlap: the bend mustn't catch it)
                continue;
            }
            // (0.116.0) Bent before it's struck and let down onto its note (about a third of the bends in the
            // spacious solos), where the note a whole step up is in the scale.
            if (! p.noBends && r.nextFloat() < p.releaseShare && n.pitch + 2 <= high && has (scaleAt (n.beat), pcOf (n.pitch + 2)))
            {
                n.effect = LineNote::Effect::release;
                n.amount = 2.0f;
                continue;
            }
            // (0.128.0) Bends aimed: into a note that sings over the chord, else bent only one time in three.
            const auto aimed = ! p.aimedBends || has (aimsAt (n.beat), pcOf (n.pitch)) || r.nextFloat() < 0.33f;
            if (aimed && ! p.noBends && r.nextFloat() < p.bendChance)
            {
                // A bend: written under its note, bent up into it.
                auto weightSum = 0.0f;
                // (0.116.0) Bends of a step and a half or more are rare in real solos (4 in 101): weighed down.
                const auto weightOf = [] (float size, float w) { return size >= 3.0f ? w * 0.35f : w; };
                for (const auto& [size, w] : p.bends)
                    if (size <= 2.0f || t >= p.bigFrom)
                        weightSum += weightOf (size, w);
                auto pick = r.nextFloat() * weightSum;
                auto size = 2.0f;
                for (const auto& [s, w] : p.bends)
                    if (s <= 2.0f || t >= p.bigFrom)
                    {
                        if (pick < weightOf (s, w)) { size = s; break; }
                        pick -= weightOf (s, w);
                    }
                if (p.escalate)
                    size = t < 0.34f ? 1.0f : t < 0.67f ? 2.0f : 3.0f;   // (0.68.0: half, whole, a step and a half)
                if (p.bendByDegree)
                {
                    // (0.136.0) By the note the bend starts on: the 4th and b7 a whole step, the 5th a minor third, the
                    // 6th, b3 and b5 a half step, the root now and then a major third (else a whole step).
                    const auto& span = chordAt (n.beat);
                    const auto tonic = span.key.minor ? span.key.pitchClass() : span.key.pitchClass() + 9;
                    const auto degreeOf = [&] (int pitch) { return pcOf (pitch - tonic); };
                    std::vector<float> fits;
                    for (const auto s : { 2, 3, 1, 4 })
                    {
                        const auto d = degreeOf (n.pitch - s);
                        if ((s == 2 && (d == 5 || d == 10)) || (s == 3 && d == 7) || (s == 1 && (d == 9 || d == 3 || d == 6))
                            || (s == 4 && d == 0 && r.nextFloat() < 0.3f))
                            fits.push_back ((float) s);
                    }
                    size = fits.empty() ? 2.0f : fits[(size_t) r.nextInt ((int) fits.size())];
                }
                if (p.oneOverbend && ! overbendUsed && t >= 0.5f && n.length >= 1.5)
                {
                    size = 5.0f;   // (0.134.0: one big over-bend past halfway)
                    overbendUsed = true;
                }
                const auto semis = juce::roundToInt (size);
                if (n.pitch - semis >= low)
                {
                    n.pitch -= semis;
                    n.effect = LineNote::Effect::bend;
                    n.amount = size;
                    if (p.shortBends && size >= 2.0f && r.nextFloat() < 0.5f)
                        n.amount = size - 0.25f;   // (0.69.0) left a little short: it rubs against the chord
                    continue;
                }
            }
            if (p.doubleStops && r.nextFloat() < 0.3f)
            {
                // A 6th double stop: a note a sixth under it.
                LineNote under = n;
                under.pitch = p.octaveDoubleStops ? n.pitch - 12   // (0.136.0: octaves)
                            : p.fourthDoubleStops ? n.pitch - 5   // (0.116.0: fourths)
                            : p.thirdDoubleStops ? n.pitch - (has (scaleAt (n.beat), pcOf (n.pitch - 4)) ? 4 : 3)   // (0.68.0: thirds)
                                                 : n.pitch - (has (scaleAt (n.beat), pcOf (n.pitch - 9)) ? 9 : 8);
                if (under.pitch >= low)
                {
                    added.push_back (under);
                    continue;
                }
            }
            if (p.dipShare > 0.0f && n.length >= 1.0 && r.nextFloat() < p.dipShare)
            {
                n.effect = LineNote::Effect::dive;   // (0.136.0: a small whammy dip, down a semitone and back)
                n.amount = 1.0f;
                continue;
            }
            if (! p.vibratoLastOnly && (r.nextFloat() >= p.vibratoSkip || n.pitch < low + 12) && r.nextFloat() < p.vibratoHeld)
            {
                n.effect = LineNote::Effect::vibrato;
                n.amount = p.vibrato;
            }
        }
        notes.insert (notes.end(), added.begin(), added.end());

        // (0.134.0) Whammy squeals at phrase ends: held notes (not the last) taken down an octave where there's room
        // and pulled up 6 to 8 semitones with the bar (now and then an octave), spread over the solo.
        if (p.squeals > 0)
        {
            std::vector<size_t> candidates;
            for (size_t i = 0; i + 1 < notes.size(); ++i)
            {
                const auto& n = notes[i];
                if (n.length >= 0.75 && n.beat >= beatsPerBar - 1.0e-6 && ! inBurst (n.beat) && n.technique == LineNote::Technique::normal
                    && (n.effect == LineNote::Effect::none || n.effect == LineNote::Effect::vibrato) && single (i)
                    && copied.count (std::lround (n.beat * 960.0)) == 0)
                    candidates.push_back (i);
            }
            std::sort (candidates.begin(), candidates.end(), [&notes] (size_t a, size_t b) { return notes[a].beat < notes[b].beat; });
            const auto wanted = juce::jmin ((int) candidates.size(), juce::jmax (1, juce::roundToInt ((float) p.squeals * (float) bars / 16.0f)));
            for (auto k = 0; k < wanted; ++k)
            {
                auto& n = notes[candidates[(size_t) ((k * 2 + 1) * (int) candidates.size() / (2 * wanted))]];
                if (n.pitch - 12 >= low)
                    n.pitch -= 12;
                n.effect = LineNote::Effect::pullUp;
                n.amount = r.nextFloat() < 0.15f ? 12.0f : (float) (6 + r.nextInt (3));
            }
        }

        // (0.136.0) The soloist keeps playing rhythm: a short low chord stab (root and fifth, muted) in a gap of each bar
        // where nothing else starts, outside the busy passages and the last two bars.
        if (p.lowStabs && bars >= 4)
        {
            std::vector<double> starts;
            for (const auto& n : notes)
                starts.push_back (n.beat);
            const auto freeAt = [&starts] (double x)
            {
                for (const auto s : starts)
                    if (s > x - 0.24 && s < x + 0.49)
                        return false;
                return true;
            };
            std::vector<LineNote> stabs;
            for (auto b = 1; b < bars - 2; ++b)
                for (const auto into : { beatsPerBar - 1.0, beatsPerBar - 0.5, 1.5, 0.5 })
                {
                    const auto x = b * beatsPerBar + into;
                    if (inBurst (x) || ! freeAt (x))
                        continue;
                    const auto& c = chordAt (x).chord;
                    const auto root = nearestOf ({ c.root }, (double) low + 2.0, low, high - 7);
                    for (const auto o : { 0, 7 })
                    {
                        LineNote s;
                        s.beat = x; s.length = 0.25; s.pitch = root + o;
                        s.velocity = GuitarVelocity::of (vel.muteMid);
                        stabs.push_back (s);
                    }
                    break;
                }
            notes.insert (notes.end(), stabs.begin(), stabs.end());
        }

        // (0.116.0) A phrase played again bends and shakes as it did the first time (its notes written as theirs).
        {
            const auto bentBy = [] (const LineNote& n) { return n.effect == LineNote::Effect::bend ? juce::roundToInt (n.amount) : 0; };
            for (const auto& link : copyLinks)
            {
                const LineNote* source = nullptr;
                for (const auto& n : notes)
                    if (std::lround (n.beat * 960.0) == link.sourceKey && n.pitch + bentBy (n) == link.sourcePitch)
                        source = &n;
                if (source == nullptr)
                    continue;
                for (auto& n : notes)
                    if (std::lround (n.beat * 960.0) == link.copyKey && n.pitch == link.copyPitch && n.effect == LineNote::Effect::none)
                    {
                        n.pitch = source->pitch + (link.copyPitch - link.sourcePitch);
                        n.effect = source->effect;
                        n.amount = source->amount;
                        break;
                    }
            }
        }

        // (0.69.0) Tension: the note before each phrase's last note a half step above it, resolving down onto it
        // (where the last note isn't bent and the note before is a plain one in the same phrase).
        for (const auto target : tensionTargets)
            for (size_t i = 1; i < notes.size(); ++i)
                if (std::abs (notes[i].beat - target) < 1.0e-6)
                {
                    auto& before = notes[i - 1];
                    if (notes[i].effect != LineNote::Effect::bend && before.effect == LineNote::Effect::none
                        && before.technique == LineNote::Technique::normal && target - before.beat < phraseLength && notes[i].pitch + 1 <= high)
                        before.pitch = notes[i].pitch + 1;
                    break;
                }

        // The very last note: a dive (a pinch harmonic first), or held with vibrato.
        {
            auto* last = &notes.front();
            for (auto& n : notes)
                if (n.beat >= last->beat)
                    last = &n;
            if (p.scream)
            {
                // (0.67.0) Before it, a harmonic screamed up with the bar: the last held note before the end.
                LineNote* held = nullptr;
                for (auto& n : notes)
                    if (&n != last && n.length >= 0.5 && n.beat < last->beat - 1.0e-6 && ! inBurst (n.beat) && n.pitch - 3 >= low)
                        held = &n;
                if (held != nullptr)
                {
                    held->technique = LineNote::Technique::harmonic;
                    // (written 3 under its note; a note already bent: from where its own bend began)
                    held->pitch += (held->effect == LineNote::Effect::bend ? juce::roundToInt (held->amount) : 0) - 3;
                    held->effect = LineNote::Effect::bend;
                    held->amount = 3.0f;
                }
            }
            // (0.128.0) The style's endings (none listed: a dive where the style dives, else held with vibrato).
            auto ending = p.dive ? Ending::dive : Ending::held;
            if (! p.endings.empty())
            {
                auto sum = 0.0f;
                for (const auto& e : p.endings)
                    sum += e.second;
                auto pick = r.nextFloat() * sum;
                for (const auto& e : p.endings)
                {
                    if (pick < e.second) { ending = e.first; break; }
                    pick -= e.second;
                }
            }
            if (p.fifthsFallOnOdd && variation % 2 != 0)
                ending = Ending::chromaticFifthsFall;   // (0.207.0)
            const auto& lastChord = chordAt (last->beat).chord;
            const auto fifthOf = pcOf (lastChord.root + (lastChord.type == Chord::Type::diminished ? 6 : 7));
            // (the last bar written again: a passage running into a note on the last beat, held)
            const auto rewriteLastBar = [&] (bool repeated)
            {
                const auto from = juce::jmax (0.0, total - beatsPerBar);
                const auto top = nearestOf ({ lastChord.root }, (double) high - 4.0, low, high);
                notes.erase (std::remove_if (notes.begin(), notes.end(), [from] (const LineNote& n) { return n.beat >= from - 1.0e-6; }), notes.end());
                for (auto& n : notes)
                    n.length = juce::jmin (n.length, juce::jmax (0.05, from - n.beat - 0.02));
                const auto end = total - 1.0;
                const auto g = runGrid (repeated ? 0.25 : 1.0 / 3.0);
                auto pool = poolOf (scaleAt (from), low, high);
                if (pool.empty())
                    repeated = true;
                auto idx = pool.empty() ? 0 : nearestIndex (pool, top - 9.0);
                for (auto x = from; x < end - 1.0e-9; x += g)
                {
                    const auto pitch = repeated ? top : pool[(size_t) idx];
                    addNote (notes, x, g, pitch, velocityAt (0.9f, std::abs (x - std::round (x)) < 1.0e-6));
                    idx = juce::jmin ((int) pool.size() - 1, idx + 1);
                    if (! repeated && pool[(size_t) idx] >= top)
                        idx = juce::jmax (0, idx - 3);   // (round again, so the climb arrives on its top at the end)
                }
                addNote (notes, end, total - end, top, velocityAt (0.9f, true));
                last = &notes.back();
            };
            switch (ending)
            {
                case Ending::bendUp:
                {
                    // Bent up into the root or the fifth and held there.
                    const auto target = nearestOf (r.nextBool() ? std::vector<int> { lastChord.root } : std::vector<int> { fifthOf },
                                                   (double) last->pitch, low + 2, high);
                    last->pitch = target - 2;
                    last->effect = LineNote::Effect::bend;
                    last->amount = 2.0f;
                    break;
                }
                case Ending::fallOff:
                    last->effect = LineNote::Effect::fallOff;
                    last->amount = 5.0f;
                    break;
                case Ending::dive:
                    last->velocity = GuitarVelocity::of (vel.pinch);
                    last->effect = LineNote::Effect::dive;
                    last->amount = 12.0f;
                    break;
                case Ending::dropLow:
                    // Down to the low root, a beat, then the riff takes over.
                    last->pitch = nearestOf ({ lastChord.root }, (double) low, low, high);
                    last->length = juce::jmin (last->length, 1.0);
                    last->velocity = GuitarVelocity::of (velocityAt (1.0f, true));
                    last->effect = LineNote::Effect::none;
                    break;
                case Ending::repeatedTop:
                case Ending::tripletClimb:
                    if (total >= 2.0 * beatsPerBar)
                        rewriteLastBar (ending == Ending::repeatedTop);
                    last->effect = LineNote::Effect::vibrato;
                    last->amount = p.vibrato;
                    break;
                case Ending::trillFall:
                {
                    // (0.129.0) Trilled with the note above for half its length, then held and fallen off.
                    const auto here = poolOf (scaleAt (last->beat), low, high);
                    const auto at = nearestIndex (here, last->pitch);
                    const auto length = total - last->beat;
                    if (at + 1 < (int) here.size() && length >= 1.0)
                    {
                        const auto g = gridFor (bpm > 0.0 ? juce::jlimit (0.125, 0.25, bpm / 60.0 / 12.0) : 0.125);
                        const auto from = last->beat;
                        const auto pitch = last->pitch, upper = here[(size_t) at + 1];
                        auto k = 0;
                        std::vector<LineNote> trill;
                        for (auto x = from; x < from + length * 0.5 - g * 0.5; x += g, ++k)
                        {
                            LineNote m = *last;
                            m.beat = x;
                            m.length = g;
                            m.pitch = k % 2 == 0 ? pitch : upper;
                            m.effect = LineNote::Effect::none;
                            trill.push_back (m);
                        }
                        last->beat = from + k * g;
                        last->length = total - last->beat;
                        notes.insert (notes.end(), trill.begin(), trill.end());
                        std::stable_sort (notes.begin(), notes.end(), [] (const LineNote& a, const LineNote& b) { return a.beat < b.beat; });
                        last = &notes.back();
                    }
                    last->effect = LineNote::Effect::fallOff;
                    last->amount = 7.0f;
                    break;
                }
                case Ending::harmonicDives:
                {
                    // (0.133.0) The last bar: harmonics a beat each on the chord's notes stepping down, each dived a
                    // fifth away, then the low root dived an octave.
                    if (total < 2.0 * beatsPerBar)
                    {
                        last->effect = LineNote::Effect::dive;
                        last->amount = 12.0f;
                        break;
                    }
                    const auto from = total - beatsPerBar;
                    notes.erase (std::remove_if (notes.begin(), notes.end(), [from] (const LineNote& n) { return n.beat >= from - 1.0e-6; }), notes.end());
                    for (auto& n : notes)
                        n.length = juce::jmin (n.length, juce::jmax (0.05, from - n.beat - 0.02));
                    const auto tones = poolOf (chordTones (from), low, high);
                    auto at = tones.empty() ? 0 : nearestIndex (tones, (double) high - 3.0);
                    auto x = from;
                    for (; x < total - 1.0 - 1.0e-9 && ! tones.empty(); x += 1.0)
                    {
                        addNote (notes, x, 0.96, tones[(size_t) at], velocityAt (0.9f, true));
                        notes.back().technique = LineNote::Technique::harmonic;
                        notes.back().effect = LineNote::Effect::dive;
                        notes.back().amount = 7.0f;
                        at = juce::jmax (0, at - 1);
                    }
                    addNote (notes, x, total - x, nearestOf ({ lastChord.root }, (double) low, low, high), velocityAt (1.0f, true));
                    last = &notes.back();
                    last->effect = LineNote::Effect::dive;
                    last->amount = 12.0f;
                    break;
                }
                case Ending::divedDyad:
                {
                    // (0.133.0) Major thirds climbing a half step at a time in eighths into a double stop on the last
                    // chord's root (a third under it, in the scale), held two beats and dived an octave away.
                    const auto top = nearestOf ({ lastChord.root }, (double) last->pitch + 3.0, juce::jmin (high, low + 6), high);
                    const auto under = has (scaleAt (last->beat), pcOf (top - 4)) ? 4 : 3;
                    const auto held = juce::jmin (2.0, total - last->beat);
                    const auto climbFrom = total >= 2.0 * beatsPerBar ? total - beatsPerBar : total - held;
                    const auto heldFrom = total - held;
                    notes.erase (std::remove_if (notes.begin(), notes.end(), [climbFrom] (const LineNote& n) { return n.beat >= climbFrom - 1.0e-6; }), notes.end());
                    for (auto& n : notes)
                        n.length = juce::jmin (n.length, juce::jmax (0.05, climbFrom - n.beat - 0.02));
                    const auto steps = (int) std::floor ((heldFrom - climbFrom) / 0.5 + 1.0e-6);
                    for (auto i = 0; i < steps; ++i)
                    {
                        const auto upper = juce::jmax (low + 4, top - (steps - i));
                        addNote (notes, climbFrom + i * 0.5, 0.48, upper, velocityAt (0.8f, i % 2 == 0));
                        addNote (notes, climbFrom + i * 0.5, 0.48, upper - 4, velocityAt (0.8f, false));
                    }
                    addNote (notes, heldFrom, total - heldFrom, top - under, velocityAt (1.0f, true));
                    notes.back().effect = LineNote::Effect::dive;
                    notes.back().amount = 12.0f;
                    addNote (notes, heldFrom, total - heldFrom, top, velocityAt (1.0f, true));
                    last = &notes.back();
                    last->effect = LineNote::Effect::dive;
                    last->amount = 12.0f;
                    break;
                }
                case Ending::steppingDown:
                {
                    // (0.133.0) Notes held a bar each stepping down from the octave (b7, 5th, b3 in the scale there)
                    // to the last chord's root, each coming in a beat before the bar line and tied over it.
                    const auto m = juce::jlimit (0, 5, juce::jmin (bars - 1, bars / 3));
                    if (m < 2)
                    {
                        last->effect = LineNote::Effect::vibrato;
                        last->amount = p.vibrato;
                        break;
                    }
                    const auto from = total - m * beatsPerBar - 1.0;
                    notes.erase (std::remove_if (notes.begin(), notes.end(), [from] (const LineNote& n) { return n.beat >= from - 1.0e-6; }), notes.end());
                    for (auto& n : notes)
                        n.length = juce::jmin (n.length, juce::jmax (0.05, from - n.beat - 0.02));
                    const auto rootTop = nearestOf ({ lastChord.root }, (double) high - 6.0, juce::jmin (high, low + 12), high);
                    const int steps[] = { 12, 10, 7, 3, 0 };
                    for (auto k = 0; k < m; ++k)
                    {
                        const auto x = from + k * beatsPerBar;
                        const auto pitch = k == m - 1 ? rootTop - 12 : snapToScale (rootTop - 12 + steps[k + (5 - m)], x + 1.0);
                        addNote (notes, x, (k == m - 1 ? total - x : beatsPerBar - 0.02), juce::jlimit (low, high, pitch), velocityAt (0.8f, true));
                        if (k < m - 1)
                        {
                            notes.back().effect = LineNote::Effect::vibrato;
                            notes.back().amount = p.vibrato;
                        }
                    }
                    last = &notes.back();
                    last->effect = LineNote::Effect::vibrato;
                    last->amount = p.vibrato;
                    break;
                }
                case Ending::bendThenDive:
                    // (0.134.0) The root high up, bent into from a whole step under, held, then dived an octave.
                    last->pitch = nearestOf ({ lastChord.root }, (double) high - 4.0, low + 12, high);
                    last->effect = LineNote::Effect::bendDive;
                    last->amount = 12.0f;
                    break;
                case Ending::squealOut:
                {
                    // (0.134.0) A low fourth (the root and the fourth over it) squealed up with the bar and held.
                    const auto rootLow = nearestOf ({ lastChord.root }, (double) low + 2.0, low, high - 5);
                    const auto from = last->beat;
                    const auto length = total - from;
                    last->pitch = rootLow + 5;
                    last->effect = LineNote::Effect::pullUp;
                    last->amount = 8.0f;
                    last->length = length;
                    addNote (notes, from, length, rootLow, velocityAt (1.0f, true));
                    last = &notes.back();
                    last->effect = LineNote::Effect::pullUp;
                    last->amount = 8.0f;
                    break;
                }
                case Ending::tremoloDyads:
                {
                    // (0.134.0) The last two bars: a double stop tremolo-picked over the root (its upper note climbing
                    // the 2nd, b3, 4th and 5th a beat each), into the root and fifth held.
                    if (total < 3.0 * beatsPerBar)
                    {
                        last->effect = LineNote::Effect::vibrato;
                        last->amount = p.vibrato;
                        break;
                    }
                    const auto from = total - 2.0 * beatsPerBar;
                    notes.erase (std::remove_if (notes.begin(), notes.end(), [from] (const LineNote& n) { return n.beat >= from - 1.0e-6; }), notes.end());
                    for (auto& n : notes)
                        n.length = juce::jmin (n.length, juce::jmax (0.05, from - n.beat - 0.02));
                    const auto rootNote = nearestOf ({ lastChord.root }, (double) low + 7.0, low, high - 7);
                    const int uppers[] = { 2, 3, 5, 7 };
                    auto g = gridFor (0.125);
                    if (bpm > 0.0)
                        for (const auto c : { 1.0 / 6.0, 0.25 })
                            if (std::abs (bpm / 60.0 / c - 16.0) < std::abs (bpm / 60.0 / g - 16.0))
                                g = gridFor (c);
                    const auto heldFrom = total - beatsPerBar;
                    auto k = 0;
                    for (auto x = from; x + g <= heldFrom + 1.0e-9; x += g, ++k)
                    {
                        const auto beatIndex = juce::jmin (3, (int) std::floor ((x - from) / juce::jmax (1.0, beatsPerBar / 4.0) + 1.0e-6));
                        addNote (notes, x, g, rootNote + uppers[beatIndex], velocityAt (0.8f, k % 4 == 0));
                        addNote (notes, x, g, rootNote, velocityAt (0.8f, false));
                    }
                    addNote (notes, heldFrom, total - heldFrom, rootNote + 7, velocityAt (0.9f, true));
                    addNote (notes, heldFrom, total - heldFrom, rootNote, velocityAt (0.9f, true));
                    last = &notes.back();
                    last->effect = LineNote::Effect::vibrato;
                    last->amount = p.vibrato;
                    break;
                }
                // (0.136.0)
                case Ending::stabs:
                {
                    // Two short muted chord stabs (root, fifth, octave down low) back into the riff, the last on the last
                    // beat.
                    if (total < 2.0 * beatsPerBar)
                    {
                        last->effect = LineNote::Effect::vibrato;
                        last->amount = p.vibrato;
                        break;
                    }
                    const auto from = total - 1.5;
                    notes.erase (std::remove_if (notes.begin(), notes.end(), [from] (const LineNote& n) { return n.beat >= from - 1.0e-6; }), notes.end());
                    for (auto& n : notes)
                        n.length = juce::jmin (n.length, juce::jmax (0.05, from - n.beat - 0.02));
                    const auto rootLow = nearestOf ({ lastChord.root }, (double) low + 2.0, low, high - 12);
                    for (const auto at : { from, total - 1.0 })
                    {
                        addNote (notes, at, 0.2, rootLow + 7, vel.muteMid);
                        addNote (notes, at, 0.2, rootLow + 12, vel.muteMid);
                        addNote (notes, at, 0.2, rootLow, vel.muteMid);
                    }
                    last = &notes.back();
                    break;
                }
                case Ending::fifthPedal:
                {
                    // The key's fifth over the last bars (it doesn't follow the chords), struck again on the and of four
                    // into each bar, bent up into it from a half step under, the last one held to the end.
                    const auto m = juce::jlimit (1, 4, bars / 4);
                    if (bars < 3)
                    {
                        last->effect = LineNote::Effect::vibrato;
                        last->amount = p.vibrato;
                        break;
                    }
                    const auto from = total - m * beatsPerBar - 0.5;
                    notes.erase (std::remove_if (notes.begin(), notes.end(), [from] (const LineNote& n) { return n.beat >= from - 1.0e-6; }), notes.end());
                    for (auto& n : notes)
                        n.length = juce::jmin (n.length, juce::jmax (0.05, from - n.beat - 0.02));
                    const auto fifth = nearestOf ({ pcOf (lastChord.root + 7) }, centreAt (from) + 3.0, low + 2, high);
                    for (auto k = 0; k < m; ++k)
                    {
                        const auto x = from + k * beatsPerBar;
                        addNote (notes, x, k == m - 1 ? total - x : beatsPerBar - 0.02, fifth - 1, velocityAt (0.8f, true));
                        notes.back().effect = LineNote::Effect::bend;
                        notes.back().amount = 1.0f;
                    }
                    burstSpans.push_back ({ from, total });
                    last = &notes.back();
                    break;
                }
                case Ending::slowBendRoot:
                    // The flat seven under the root, bent slowly up into it and held.
                    last->pitch = juce::jmax (low, nearestOf ({ lastChord.root }, centreAt (last->beat), low + 2, high) - 2);
                    last->effect = LineNote::Effect::slowBend;
                    last->amount = 2.0f;
                    break;
                // (0.135.0)
                case Ending::unisonChant:
                {
                    // The high root bent into from a whole step under, struck again and again in eighths over the
                    // last bar, the last one held.
                    const auto top = nearestOf ({ lastChord.root }, (double) high - 5.0, low + 12, high);
                    const auto from = juce::jmax (last->beat, total - beatsPerBar);
                    const auto heldFrom = juce::jmax (from, total - juce::jmin (2.0, beatsPerBar * 0.5));
                    notes.erase (std::remove_if (notes.begin(), notes.end(), [from] (const LineNote& n) { return n.beat >= from - 1.0e-6; }), notes.end());
                    for (auto& n : notes)
                        n.length = juce::jmin (n.length, juce::jmax (0.05, from - n.beat - 0.02));
                    const auto g = gridFor (0.5);
                    for (auto x = from; x < heldFrom - 1.0e-9; x += g)
                    {
                        addNote (notes, x, g - 0.02, top - 2, velocityAt (0.9f, std::abs (x - std::round (x)) < 1.0e-6));
                        notes.back().effect = LineNote::Effect::bend;
                        notes.back().amount = 2.0f;
                    }
                    addNote (notes, heldFrom, total - heldFrom, top - 2, velocityAt (1.0f, true));
                    last = &notes.back();
                    last->effect = LineNote::Effect::bend;
                    last->amount = 2.0f;
                    burstSpans.push_back ({ from, total });
                    break;
                }
                case Ending::slowRelease:
                    // The top root, pre-bent a whole step and let down onto it.
                    last->pitch = nearestOf ({ lastChord.root }, (double) high - 4.0, low + 12, high - 2);
                    last->effect = LineNote::Effect::release;
                    last->amount = 2.0f;
                    break;
                case Ending::walkUp:
                {
                    // Three quarters walking up the scale into the root on the last beat.
                    if (total < 2.0 * beatsPerBar || beatsPerBar < 4.0)
                    {
                        last->effect = LineNote::Effect::vibrato;
                        last->amount = p.vibrato;
                        break;
                    }
                    const auto rootAt = total - 1.0;
                    const auto from = rootAt - 3.0;
                    notes.erase (std::remove_if (notes.begin(), notes.end(), [from] (const LineNote& n) { return n.beat >= from - 1.0e-6; }), notes.end());
                    for (auto& n : notes)
                        n.length = juce::jmin (n.length, juce::jmax (0.05, from - n.beat - 0.02));
                    const auto rootNote = nearestOf ({ lastChord.root }, centreAt (from) + 2.0, low + 5, high);
                    const auto here = poolOf (scaleAt (from), low, high);
                    const auto at = nearestIndex (here, rootNote);
                    for (auto i = 0; i < 3; ++i)
                        addNote (notes, from + i, 0.96, here[(size_t) juce::jmax (0, at - 3 + i)], velocityAt (0.8f, true));
                    addNote (notes, rootAt, 1.0, rootNote, velocityAt (0.9f, true));
                    last = &notes.back();
                    break;
                }
                case Ending::octaveDip:
                {
                    // The root in octaves, the bar pulsing it down and back.
                    last->pitch = nearestOf ({ lastChord.root }, (double) last->pitch, low, high - 12);
                    last->effect = LineNote::Effect::wobble;
                    last->amount = 1.0f;
                    auto upper = *last;
                    upper.pitch += 12;
                    upper.harmony = true;
                    notes.push_back (upper);
                    last = &notes.back();
                    break;
                }
                case Ending::lowDive:
                    last->pitch = nearestOf ({ lastChord.root }, (double) low + 2.0, low, high);
                    last->effect = LineNote::Effect::dive;
                    last->amount = 7.0f;
                    break;
                case Ending::climbToHold:
                {
                    // A sextuplet climb up the scale into the top root, held the last bars (four to eight beats).
                    const auto hold = juce::jlimit (beatsPerBar * 0.5, 8.0, total * 0.12);
                    const auto heldFrom = total - hold;
                    const auto from = juce::jmax (0.0, heldFrom - juce::jmin (beatsPerBar, 4.0));
                    if (from <= 0.0)
                    {
                        last->effect = LineNote::Effect::vibrato;
                        last->amount = p.vibrato;
                        break;
                    }
                    notes.erase (std::remove_if (notes.begin(), notes.end(), [from] (const LineNote& n) { return n.beat >= from - 1.0e-6; }), notes.end());
                    for (auto& n : notes)
                        n.length = juce::jmin (n.length, juce::jmax (0.05, from - n.beat - 0.02));
                    const auto top = nearestOf ({ lastChord.root }, (double) high - 3.0, low + 12, high);
                    const auto here = poolOf (scaleAt (from), low, high);
                    const auto g = runGrid (1.0 / 6.0);
                    const auto steps = juce::jmax (1, (int) std::floor ((heldFrom - from) / g + 1.0e-6));
                    const auto topAt = nearestIndex (here, top);
                    for (auto i = 0; i < steps; ++i)
                    {
                        // (from about two octaves under, in step, so it arrives on the top root)
                        const auto at = juce::jmax (0, topAt - steps + i);
                        addNote (notes, from + i * g, g, here[(size_t) at], velocityAt (0.9f, i % 6 == 0));
                    }
                    burstSpans.push_back ({ from, heldFrom });
                    addNote (notes, heldFrom, total - heldFrom, top, velocityAt (1.0f, true));
                    last = &notes.back();
                    last->effect = LineNote::Effect::vibrato;
                    last->amount = p.vibrato;
                    break;
                }
                case Ending::fallingReleases:
                {
                    // Held notes a bar each falling a scale step, each pre-bent a whole step and let down, onto the root.
                    const auto m = juce::jlimit (0, 5, juce::jmin (bars - 1, bars / 3));
                    if (m < 2)
                    {
                        last->effect = LineNote::Effect::release;
                        last->amount = 2.0f;
                        break;
                    }
                    const auto from = total - m * beatsPerBar;
                    notes.erase (std::remove_if (notes.begin(), notes.end(), [from] (const LineNote& n) { return n.beat >= from - 1.0e-6; }), notes.end());
                    for (auto& n : notes)
                        n.length = juce::jmin (n.length, juce::jmax (0.05, from - n.beat - 0.02));
                    const auto rootNote = nearestOf ({ lastChord.root }, centreAt (from), low + 5, high - 7);
                    for (auto k = 0; k < m; ++k)
                    {
                        const auto x = from + k * beatsPerBar;
                        const auto here = poolOf (scaleAt (x), low, high);
                        const auto at = nearestIndex (here, rootNote);
                        const auto pitch = k == m - 1 ? rootNote : here[(size_t) juce::jmin ((int) here.size() - 1, at + (m - 1 - k))];
                        addNote (notes, x, k == m - 1 ? total - x : beatsPerBar - 0.02, pitch, velocityAt (0.8f, true));
                        notes.back().effect = LineNote::Effect::release;
                        notes.back().amount = 2.0f;
                    }
                    burstSpans.push_back ({ from, total });
                    last = &notes.back();
                    break;
                }
                // (0.207.0)
                case Ending::powerChordStabs:
                case Ending::chromaticFifthsFall:
                {
                    // Out on power chords (root, fifth and octave) in sixteenths over the last two beats; or power chords
                    // (root and fifth) falling a half step each sixteenth into the low tonic over the last bar or so,
                    // the tonic struck on the last beat and held. The root is the last of each chord's notes.
                    const auto fall = ending == Ending::chromaticFifthsFall;
                    const auto sg = gridFor (0.25);
                    const auto from = fall ? juce::jmax (0.0, total - (bars >= 8 ? beatsPerBar + 1.0 : beatsPerBar)) : juce::jmax (0.0, total - 2.0);
                    if (total < (fall ? 2.0 * beatsPerBar : 4.0))
                    {
                        last->effect = LineNote::Effect::vibrato;
                        last->amount = p.vibrato;
                        break;
                    }
                    notes.erase (std::remove_if (notes.begin(), notes.end(), [from] (const LineNote& n) { return n.beat >= from - 1.0e-6; }), notes.end());
                    for (auto& n : notes)
                        n.length = juce::jmin (n.length, juce::jmax (0.05, from - n.beat - 0.02));
                    const auto rootLow = nearestOf ({ keyTonic (total - 0.5) }, (double) low + 2.0, low, high - 12);
                    const auto chordAtPitch = [&] (double x, double length, int root, bool octave)
                    {
                        addNote (notes, x, length, juce::jmin (high, root + 7), velocityAt (0.9f, true));
                        if (octave)
                            addNote (notes, x, length, juce::jmin (high, root + 12), velocityAt (0.9f, true));
                        addNote (notes, x, length, root, velocityAt (0.9f, true));
                    };
                    if (fall)
                    {
                        const auto steps = juce::jmax (1, (int) std::floor ((total - 1.0 - from) / sg + 1.0e-6));
                        for (auto k = 0; k < steps; ++k)
                            chordAtPitch (from + k * sg, sg * 0.9, juce::jmin (high - 7, rootLow + (steps - k)), false);
                        chordAtPitch (total - 1.0, 1.0, rootLow, false);
                    }
                    else
                        for (auto x = from; x < total - 1.0e-6; x += sg)
                            chordAtPitch (x, x + sg >= total - 1.0e-6 ? total - x : sg * 0.9, rootLow, true);   // (the last rings to the end)
                    burstSpans.push_back ({ from, total });
                    last = &notes.back();
                    break;
                }
                case Ending::held:
                    if (p.endTone > 0 && last->effect == LineNote::Effect::bend)
                        break;   // (0.162.0: bent up into the key's note and held there)
                    if (p.lastAsWritten && last->effect != LineNote::Effect::none)
                        break;   // (0.207.0: its own bend or shake)
                    last->effect = LineNote::Effect::vibrato;
                    last->amount = p.vibrato;
                    break;
            }
        }

        // (0.207.0) The notes rung with the last one (a double stop, a chord): in front of it, so it stays the last.
        if (! endStack.empty() && ! notes.empty())
        {
            auto at = notes.size() - 1;
            for (size_t i = 0; i < notes.size(); ++i)
                if (notes[i].beat >= notes[at].beat - 1.0e-9)
                    at = i;
            const auto base = notes[at];
            std::vector<LineNote> rung;
            for (const auto& [offset, harmony] : endStack)
            {
                auto n = base;
                n.pitch = base.pitch + offset;
                n.harmony = harmony;
                n.effect = LineNote::Effect::none;
                n.amount = 0.0f;
                if (n.pitch >= low - 5 && n.pitch <= high)
                    rung.push_back (n);
            }
            notes.insert (notes.begin() + (std::ptrdiff_t) at, rung.begin(), rung.end());
        }

        // (0.135.0) Two guitars trading turns: every second turn is the second guitar's (the lane's second track
        // where it has two; one track plays both), the second turn (or all the second guitar's) an octave down.
        if (! p.turnBars.empty())
        {
            std::vector<std::pair<double, int>> turns;   // (start, turn number)
            auto at = 0.0;
            for (auto i = 0; at < total - 1.0e-6; ++i)
            {
                turns.push_back ({ at, i });
                at += p.turnBars[(size_t) i % p.turnBars.size()] * beatsPerBar;
            }
            const auto turnOf = [&turns] (double beat)
            {
                auto out = 0;
                for (const auto& [start, i] : turns)
                    if (beat >= start - 0.5)   // (a pickup over the last turn's end starts the next turn)
                        out = i;
                return out;
            };
            for (auto& n : notes)
            {
                const auto turn = turnOf (n.beat);
                if (turn % 2 == 0 || n.keyswitch)
                    continue;
                n.harmony = true;
                if ((p.turnsLow == 2 || (p.turnsLow == 1 && turn == 1)) && n.pitch - 12 >= low)
                    n.pitch -= 12;
            }
        }

        // (0.129.0) Every note doubled an octave up (down where there's no room), or a twin lead's harmony.
        if (p.octaveDouble)
        {
            std::vector<LineNote> octaves;
            for (const auto& n : notes)
                if (! n.keyswitch && n.technique != LineNote::Technique::tapping)
                {
                    LineNote m = n;
                    m.pitch = n.pitch + 12 <= high ? n.pitch + 12 : n.pitch - 12;
                    if (m.pitch >= low - 5)
                        octaves.push_back (m);
                }
            notes.insert (notes.end(), octaves.begin(), octaves.end());
        }
        if (p.twin)
        {
            // Harmonised from two fifths of the way to the last bar: thirds (two scale steps up), fourths (three)
            // or octaves by the take; bends there written out (a pitch bend would bend both voices on one track).
            const auto mode = p.twinTenth ? 3 : variation % 3;   // (0.134.0: 3: an octave and a third over)
            const auto from = total * 0.4, to = juce::jmax (from, total - beatsPerBar);
            std::vector<LineNote> voice;
            for (auto& n : notes)
            {
                if (n.keyswitch || n.beat < from - 1.0e-9 || n.beat >= to - 1.0e-9)
                    continue;
                if (n.effect == LineNote::Effect::bend || n.effect == LineNote::Effect::release || n.effect == LineNote::Effect::slowBend)
                {
                    if (n.effect != LineNote::Effect::release)
                        n.pitch += juce::roundToInt (n.amount);
                    n.effect = LineNote::Effect::vibrato;
                    n.amount = p.vibrato;
                }
                else if (n.effect != LineNote::Effect::vibrato)
                    n.effect = LineNote::Effect::none;
                LineNote h = n;
                h.harmony = true;
                if (mode == 2)
                    h.pitch = n.pitch + 12 <= high ? n.pitch + 12 : n.pitch - 12;
                else
                {
                    const auto here = poolOf (scaleAt (n.beat), low, high + 7);
                    const auto at = nearestIndex (here, n.pitch);
                    h.pitch = here[(size_t) juce::jmin ((int) here.size() - 1, at + (mode == 0 || mode == 3 ? 2 : 3))];
                    if (mode == 3)
                        h.pitch = h.pitch + 12 <= high ? h.pitch + 12 : h.pitch - 12;
                }
                voice.push_back (h);
            }
            notes.insert (notes.end(), voice.begin(), voice.end());
        }

        // Swing (16ths, or 8ths), and legato: a note running a hair into the next a step or two away
        // (a hammer-on or pull-off on a sampled guitar).
        if (p.swing > 0.5f)
        {
            // Only where the next note leaves room (nothing closer than the shortest note after it).
            std::vector<double> starts;
            for (const auto& n : notes)
                starts.push_back (n.beat);
            std::sort (starts.begin(), starts.end());
            const auto room = juce::jmax (0.05, shortestStep - 0.04);
            const auto unit = p.swing8 ? 0.5 : 0.25;
            const auto shift = unit * (p.swing - 0.5f) * 2.0;
            for (auto& n : notes)
            {
                const auto pos = n.beat / unit;
                const auto k = std::llround (pos);
                if (std::abs (pos - (double) k) > 1.0e-6 || k % 2 == 0)
                    continue;
                const auto next = std::upper_bound (starts.begin(), starts.end(), n.beat + 1.0e-6);
                if (next == starts.end() || *next - (n.beat + shift) >= room)
                    n.beat += shift;
            }
        }
        // (0.68.0) Laid back: the melody (not the bursts) a little behind the beat.
        if (p.lateBeats > 0.0)
            for (auto& n : notes)
                if (! inBurst (n.beat))
                    n.beat += p.lateBeats;
        std::stable_sort (notes.begin(), notes.end(), [] (const LineNote& a, const LineNote& b) { return a.beat < b.beat; });
        if (p.legato)
            for (size_t i = 0; i + 1 < notes.size(); ++i)
            {
                auto& n = notes[i];
                const auto& next = notes[i + 1];
                const auto gap = next.beat - (n.beat + n.length);
                if (n.effect == LineNote::Effect::none && n.technique != LineNote::Technique::tremolo && single (i)
                    && std::abs (next.pitch - n.pitch) <= 2 && next.pitch != n.pitch && gap < 0.05 && gap > -0.01)
                    n.length = next.beat - n.beat + 0.02;
            }
        for (auto& n : notes)
        {
            n.pitch = juce::jlimit (low - 5, high, n.pitch);
            n.length = juce::jmin (n.length, juce::jmax (0.05, total - n.beat));
        }
        solo.description = juce::String (p.description) + " (" + juce::String (phraseNo) + " phrases, "
                         + juce::String (waves.size()) + (waves.size() == 1 ? " busy wave)" : " busy waves)");
        return solo;
    }
}
