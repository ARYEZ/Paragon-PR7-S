#include "engine/SectionTypes.h"
#include <unordered_map>

#include "engine/SongSections.h"
#include "engine/LaneWorlds.h"
#include <map>
#include <mutex>
#include <tuple>

namespace pr7s
{
    static std::vector<SectionType> sectionTypesUncached (const juce::String& sectionName)
    {
        // composerSectionFor: intro 0, verse 1, chorus 2, bridge 3, breakdown 4, ending 5, solo 6.
        const SectionType driving { "DRIVING", "Eighth notes driving the chorus on", RiffFlavour::drivingEighths };
        // (0.99.0, the owner's Another Life chorus, with Faster's syncopated bar) the guitar's eighths, the bass and the kick
        // locked in a syncopated figure under them.
        const SectionType syncopated { "SYNCOPATED DRIVE", "Driving eighths over a syncopated bass and kick: stab openings, pushed changes, a half-time snare",
                                       RiffFlavour::syncopatedDrive };
        const SectionType droning { "DRONING", "Chords rung across the bar, the band carrying the movement", RiffFlavour::droning };
        const SectionType staccato { "STACCATO CHUG", "Short palm-muted chugs and stops, the bass and the kick locked to them; the rhythm guitar picks the kind",
                                     RiffFlavour::pedalStabs,
                                     { RiffFlavour::pedalStabs, RiffFlavour::chugThrees,
                                       RiffFlavour::tritone, RiffFlavour::chugs, RiffFlavour::gallop, RiffFlavour::stopStart,
                                       RiffFlavour::gallopSqueal },   // (0.100.0: This Fire Burns' verse)
                                     SectionType::Band::staccato, 6 };
        // (0.96.0, the owner's) The bar split into a played part and a part left open; Waffle's BURST & SILENCE moved
        // here from STACCATO CHUG (the owner: it fits better).
        const SectionType split { "SPLIT CHUG", "The bar split: chugs or stabs in one part, the rest left open for the vocal", RiffFlavour::secondHalfStabs,
                                  { RiffFlavour::secondHalfStabs, RiffFlavour::firstHalfBurst, RiffFlavour::hitPush, RiffFlavour::burstSilence },
                                  SectionType::Band::split };
        // (0.97.0, the owner's: Masterpiece, Circle With Me, Clown, Crawling, In The End, The End of the Dream)
        const SectionType clean { "CLEAN VERSE", "The heavy guitar steps back: a clean guitar picked or ringing, or the keys carry the verse",
                                  RiffFlavour::openChords, {}, SectionType::Band::clean };
        // (0.100.0, the owner's Faster verse) palm-muted eighths with a plain backbeat under them.
        const SectionType muted { "MUTED DRIVE", "Palm-muted eighths, single notes then chords, a plain backbeat; the verse holds back for the chorus",
                                  RiffFlavour::mutedDrive };
        const SectionType sparse { "SPARSE", "Space for the voice: stabs, octaves, chords let ring", RiffFlavour::stabs,
                                   { RiffFlavour::stabs, RiffFlavour::octaves, RiffFlavour::openChords } };
        const SectionType heavy { "HEAVY CHUG", "The low string pounded: chugs, tritone grinds, stops; the bass and the kick locked to them", RiffFlavour::chugs,
                                  { RiffFlavour::chugs, RiffFlavour::tritone, RiffFlavour::stopStart, RiffFlavour::stabs },
                                  SectionType::Band::staccato };
        const SectionType creep { "CREEP", "A line creeping a half step at a time", RiffFlavour::creep };
        const SectionType open { "OPEN CHORDS", "Open chords let ring", RiffFlavour::openChords };
        const SectionType stabs { "STABS", "Short chord stabs with space between", RiffFlavour::stabs };
        // (0.102.0) A pre-chorus's own types first (the owner's songs, shapes only; our names), then the verse's
        // (a pre-chorus plays as a verse otherwise, so a block given one of those keeps it).
        if (sectionBaseOf (sectionName) == "Pre-Chorus")
        {
            const auto pre = SectionType::Band::preChorus;
            std::vector<SectionType> types { { "BUILD & STOP", "The verse's drive pushed toward the chorus, then everything stops for a beat before it lands", RiffFlavour::openChords, {}, pre },
                     { "GUITARS OUT, BASS CLIMBS", "The guitars drop out; the bass climbs in long pushed notes, keys and a high motif carry it", RiffFlavour::openChords, {}, pre },
                     { "CYCLE IN QUARTERS", "A still clean shape in eighths with a three-note cycle in quarters over it, ending on a two-bar stop", RiffFlavour::openChords, {}, pre },
                     { "CHUGS UNDER THE SHAPE", "Low muted chugs with the bass and kick on them, the verse's still shape played high over them", RiffFlavour::openChords, {}, pre },
                     { "STABS & GAPS", "The whole band on short stabs together, then silence for the voice, a pickup into the next bar", RiffFlavour::openChords, {}, pre },
                     { "RISING BASS", "Chords held or tremolo picked while the bass climbs a step a bar underneath", RiffFlavour::openChords, {}, pre },
                     // (0.123.0) From the owner's rock songs (shapes only; our names).
                     { "SHIFTING BURSTS, KICK JOINS", "Muted bursts of four sixteenths that move a beat later each bar, half time at first, then the kick joins every burst", RiffFlavour::openChords, {}, pre },
                     { "SNARE CARPET BUILD", "No kick: the snare and a crash on every sixteenth for a few bars over the riff, then the groove comes back with a shaker", RiffFlavour::openChords, {}, pre },
                     { "PEDAL WITH OPEN-HAT BEATS", "The low root on every sixteenth but the downbeat, climbing into the next bar, with open hats on the beats", RiffFlavour::openChords, {}, pre },
                     { "CHROMATIC CHUG, TREMOLO TRIAD", "A chug rocking between the root and the half step above, a high triad tremolo picked over it, into a snare roll", RiffFlavour::openChords, {}, pre },
                     { "OFF-BEAT SNARE, LOW BURSTS", "The snare and an open hat on every off eighth, no backbeat, under low muted bursts", RiffFlavour::openChords, {}, pre },
                     { "THREES ACROSS THE BAR", "A waltz feel kept in 4/4: three-beat cells that run across the bar lines, straight eighths from halfway", RiffFlavour::openChords, {}, pre  },
                     // (0.141.0) From the owner's 61 song files (shapes only; our names).
                     { "KICK OUT, LOW TREMOLO", "The kick out: low dyads tremolo-picked rocking a half step, hats and the snare only", RiffFlavour::openChords, {}, pre },
                     { "UNISON ROCKING RIFF", "The guitars and the bass in unison on a riff rocking between the root and the step under it", RiffFlavour::openChords, {}, pre },
                     { "RING & STAB UNDER CYMBAL EIGHTHS", "A chord rung each half bar and a high stab, a cymbal on every eighth, a high bent note over it", RiffFlavour::openChords, {}, pre },
                     { "UNISON EIGHTHS BUILD", "Everyone on every eighth, the kick, snare and floor tom together, then hits and a roll into the chorus", RiffFlavour::openChords, {}, pre },
                     { "TREMOLO PEDAL, THEN OCTAVE PUMP", "The root tremolo-picked under held chords, then the root and its octave pumped in eighths", RiffFlavour::openChords, {}, pre },
                     { "PAIRS IN 3+3+2, RING BAR", "Pairs of sixteenths on 3+3+2, every fourth bar a chord rung", RiffFlavour::openChords, {}, pre },
                     { "OCTAVES ROCKING TO THE TRITONE", "Low octaves rocking between the root and its tritone, the bass with them", RiffFlavour::openChords, {}, pre },
                     // (0.149.0) Round four (shapes only, our names).
                     { "STOP BARS IN TURN WITH THE RIFF", "Two bars of three dotted stabs, two bars of the riff, again, then a build of pushes", RiffFlavour::openChords, {}, pre },
                     { "MARCHING SNARE OVER HELD CHORDS", "No kick or cymbals: a soft marching snare under whole-note chords, stopping after beat 2", RiffFlavour::openChords, {}, pre },
                     { "DRUMS OUT, KEYS PULSE AND PUSHES", "Piano chords in halves, guitar pushes in each bar's second half, the drums back halfway", RiffFlavour::openChords, {}, pre },
                     { "SIXTEENTH ROOTS STEPPING DOWN", "A root stream one root a bar falling, then bursts of six and five, then high clashing stabs", RiffFlavour::openChords, {}, pre },
                     { "SIDESTICK DROP", "Only a kick on the 3+3+2 anchors and a side stick, root octaves on the anchors, a stop after the and of 2", RiffFlavour::openChords, {}, pre },
                     { "HIGH PEDAL IN 3+3+2 OVER A MOVING BASS", "High picked eighths on 3+3+2 over bass sixteenths on each new root", RiffFlavour::openChords, {}, pre },
                     // (0.183.0) Round six (the owner's 25 songs; shapes only, our names).
                     { "PIANO EIGHTHS, CLAPS ON THE BEATS, GUITARS RING", "No kick or snare: claps on every beat, piano chords in eighths, a guitar chord rung each bar with a pickup pair at its end", RiffFlavour::openChords, {}, pre },
                     { "QUARTER CHORDS OVER KICK EIGHTHS", "A full chord on every quarter, the last pushed, over the kick on every eighth and soft quarter claps that grow louder", RiffFlavour::openChords, {}, pre },
                     { "KICK EIGHTHS, THEN SNARE EIGHTHS", "The kick on the front half's eighths and the snare on the back half's, over a held chord and root eighths", RiffFlavour::openChords, {}, pre },
                     { "TRITONE CHORDS BETWEEN ROOT SINGLES, SNARE CLIMB", "Power chords a tritone and a fifth over the root between low root singles, the snare climbing in eighths", RiffFlavour::openChords, {}, pre },
                     { "DOTTED KICK, SNARE PAIRS, MUTED ROOT STABS", "The kick on a dotted 3+3+2 twice, snare pairs on 2 and 4, muted root stabs off the beat", RiffFlavour::openChords, {}, pre },
                     { "SIXTEENTHS UP A HALF STEP AFTER SIX", "Sixteenths with the bass: six on the root, ten a half step up, every bar, over ride sixteenths and snare eighths", RiffFlavour::openChords, {}, pre },
                     // (0.196.0) Round seven (the owner's 70 songs; shapes only, our names): three led by the ACOUSTIC lane
                     // (applying one switches it on), then two electric.
                     { "STRUMS AND STRINGS, DRUMS OUT", "An acoustic's quarter accents with light ups, two chords a bar climbing to the chorus, strings on 1 and 3, the drums out", RiffFlavour::openChords, {}, pre },
                     { "ACOUSTIC EIGHTHS, THEN A STUTTER", "An acoustic's full chords in eighths, every fourth bar a stutter: two chords pushed together, low strums, a sixteenth run; the kick and open hats on every eighth", RiffFlavour::openChords, {}, pre },
                     { "FULL ACOUSTIC EIGHTHS, 3+3+2 HIT, STOP", "An acoustic strumming every eighth, a bar of three held hits on 3+3+2, the last chord struck once and held; the band on the hits", RiffFlavour::openChords, {}, pre },
                     { "OFF-THE-ONE EIGHTHS, BASS ON THE EDGES", "A bar of quarter chords, then a bar of eighths coming in after the one; the bass only on the entry and the pickup", RiffFlavour::openChords, {}, pre },
                     { "FOUR-STAGE BUILD", "Root eighths alone over quarter kicks, then a stab cell joins, then everyone on eighths over a backbeat, then the snare on every quarter", RiffFlavour::openChords, {}, pre },
                     // (0.215.0) Round eight (the owner's 67 songs; shapes only, our names).
                     { "WHOLE-NOTE LINE FALLING, FOUR ON THE FLOOR", "The key's chord held while the bass falls a half step a bar under it, the kick on every quarter and no snare", RiffFlavour::openChords, {}, pre },
                     // (0.236.0) Round nine (the owner's 17 industrial songs; shapes only, our names).
                     { "RING ONCE, THE BASS MOVES THE CHANGES", "The key's chord struck once and left to ring while the bass moves the changes in eighths under it", RiffFlavour::openChords, {}, pre },
                     { "GAPPED QUARTERS OVER THE DISCO HAT", "Short power chords on 1, 2 and 4 with a gap on 3, over four on the floor and disco hats: closed on the beat, open on the and", RiffFlavour::openChords, {}, pre },
                     { "HELD HORN LINE OVER THE RIDE GALLOP", "A brassy note held from the and of 2, a step lower each bar, over power-chord eighths and a galloping ride", RiffFlavour::openChords, {}, pre },
                     // (0.242.0) Round ten (the owner's 56 songs; shapes only, our names).
                     { "HALF-BAR CHANGES INTO A 3+2+3 STOP", "Chords changing every half bar, the next one arriving early, the last bar three held hits on 1, the and of 2 and 4 with the band", RiffFlavour::openChords, {}, pre },
                     { "STOP-TIME HITS AND FILLS", "A bar of the chord and the bass and kick on 1, the and of 2, the and of 3 and 4, then a bar left to a drum fill; soft dyads and a pickup to end", RiffFlavour::openChords, {}, pre },
                     { "TRIADS CLIMBING BY STEP", "The keys' triads in eighths climbing a scale step at a time into the chorus, the bass climbing under them, toms on the e's to end", RiffFlavour::openChords, {}, pre },
                     { "VERSE RIFF, THE HATS DO THE BUILD", "The verse's guitar and bass unchanged; the hats alone build, from quarters to eighths to sixteenths", RiffFlavour::openChords, {}, pre },
                     // (0.254.0) Round eleven (the owner's 61 more songs; shapes only, our names).
                     { "BASS AND GUITAR TRADE BEATS IN SIXTEENTHS", "The bass on beats 1 and 3 in sixteenths, a high guitar note on beats 2 and 4, the kit building from hats to crash eighths", RiffFlavour::openChords, {}, pre },
                     { "UNISON HITS ON ONE, ONE-AND, TWO, THREE, THREE-AND, FOUR-AND", "Guitars and bass held between unison hits, the kick and crash with them, the last bar toms in eighths", RiffFlavour::openChords, {}, pre },
                     { "HELD HIGH NOTE OVER THE BASS CLIMB", "One fifth dyad held over the bass's sixteenth climb, a high answer every other bar, a sixteenth build at the end", RiffFlavour::openChords, {}, pre },
                     { "MUTED CHORD EIGHTHS, THE CHANGE ON FOUR", "Muted power chords on every eighth, the last two already the next chord, a dotted line over them", RiffFlavour::openChords, {}, pre },
                     { "ADD-NINE CHORDS HELD, SOFT CRASH QUARTERS", "Open add-nine chords held, a chord every two bars, over a half-time beat with soft crash quarters", RiffFlavour::openChords, {}, pre },
                     { "SNARE ON EVERY BEAT, KICK ON THE ANDS, HELD CHORDS", "Big chords held two bars over the snare on every beat and the kick on every and, a root run into the chorus", RiffFlavour::openChords, {}, pre },
                     { "SNARE QUARTERS ALONE UNDER A RISING HALF-STEP PAD", "A pad rising a half step a bar, the snare's quarters alone for a stretch with no kick or cymbals, then the beat back", RiffFlavour::openChords, {}, pre },
                     { "THE BURSTS STAY, KICK ON ONE, THREE, THREE-AND", "Big strums on acoustic and distorted guitar in a pushed figure, the sidestick bursts kept, the kick on 1, 3 and 3-and", RiffFlavour::openChords, {}, pre },
                     { "POWER-CHORD SIXTEENTHS UP TO THE FLAT FIVE AND BACK", "Power chords on every sixteenth climbing root, minor third, four, flat five and back down, a stop at the end", RiffFlavour::openChords, {}, pre },
                     { "FLAT-TWO HITS, A TOM RUN UNDER THE SIXTEENTHS", "The flat two's power chord on 1 and 2, then six sixteenths through the flat seven and the root, a tom run under them", RiffFlavour::openChords, {}, pre },
                     { "HALF-BAR CHANGES, THEN TWO BARS HELD OVER THE GALLOP", "A gallop on every beat, the chords changing each half bar, then the five held two bars", RiffFlavour::openChords, {}, pre },
                     { "TWO BARS OF OCTAVE TREMOLO ON THE FLAT SIX", "The root and octave of the flat six on every sixteenth, the bass in sixteenths on the same note, one high keys note", RiffFlavour::openChords, {}, pre },
                     { "HITS ON ONE, TWO, TWO-AND, FOUR, FOUR-AND, CRASH QUARTERS", "Heavy hits on 1, 2, 2-and, 4 and 4-and held to the next, the kick with them, the snare on 3, crash quarters", RiffFlavour::openChords, {}, pre },
                     // (0.266.0) Round twelve (the owner's ten more songs; shapes only, our names).
                     { "BASS FILLS THE GAP BARS, CHORDS WALK UP ON THE DOTS", "A bar left to the bass's sixteenth fill, then the chord on 1 and three chords climbing on 3, 3-a and 4-and, over double time", RiffFlavour::openChords, {}, pre },
                     { "HALF-NOTE CHORDS A FIFTH APART, A SIXTEENTH LINE", "Power chords a half note each, the second a fifth above the first, a lead line in sixteenths over them", RiffFlavour::openChords, {}, pre },
                     // (0.292.0) Round thirteen (the owner's songs; shapes only, our names).
                     { "PUSHED STABS, A ROOT PEDAL, THEN THE KICK ALONE", "Two bars of stabs, the last pushed onto 4-and and tied over, two bars of a muted root pedal from 1-and, the stabs again, then the kick alone on eighths under root eighths", RiffFlavour::openChords, {}, pre },
                     { "THREE-SIXTEENTH GROUPS FROM THE ANDS", "A low unison riff in groups of three sixteenths from the and of 1 and of 3, each answered by one hit; every second bar fills the last beat", RiffFlavour::openChords, {}, pre },
                     { "THREE STABS FROM ONE-AND, THEN A HALF BAR EMPTY", "Three stabs straight after the downbeat, then the back half of the bar empty, a new chord each bar, the fourth bar driving through in eighths", RiffFlavour::openChords, {}, pre },
                     { "NO BACKBEAT, A SNARE BURST EVERY SECOND BAR", "The backbeat goes: kick and pedal hat only, a sixteenth snare burst closing every second bar, the guitar and bass pushing eighths with a hole", RiffFlavour::openChords, {}, pre },
                     { "KICK EIGHTHS UNDER A CABASA, NO SNARE", "The snare and cymbals stop: only the kick on every eighth and a cabasa between, one low root held two bars, a tom pickup to end", RiffFlavour::openChords, {}, pre },
                     { "CLAPS JUST AFTER TWO AND FOUR", "Four on the floor, the snare gone: claps a sixteenth after 2 and 4, the pedal hat on every a, keys stabbing round the beat over root eighths", RiffFlavour::openChords, {}, pre },
                     { "GALLOP INTO EIGHTHS OVER SIXTEENTH BASS", "Each bar opens on a three-sixteenth gallop then plain eighths over root sixteenths, the fourth bar climbing into the next chord", RiffFlavour::openChords, {}, pre },
                     { "A BAR RUNG, THEN THREE PICKUP CHORDS", "One chord rung a whole bar, then a bar empty until three pickup chords into the next; the second time two pickups, then the figure", RiffFlavour::openChords, {}, pre },
                     { "EVERY BAR PUSHED, CRASHES ON TWO, THREE, FOUR", "Each new chord arrives on the and of 4 and rings over the bar line, the bass on 2, 3 and the push, the kick on the pushes, crashes riding the beats after", RiffFlavour::openChords, {}, pre },
                     // (0.303.0) Round fourteen (the owner's 29 songs; shapes only, our names).
                     { "KICK AND SNARE TAKING SIX SIXTEENTHS IN TURN, CRASH EIGHTHS", "Kick and snare taking the sixteenths in turn in sixes under crash eighths, guitar and bass on half-bar cells of five", RiffFlavour::openChords, {}, pre },
                     { "SIXTEENTHS CLIMBING A HALF STEP EACH BEAT", "A bar of low sixteenths climbing a half step each beat over kick sixteenths, then a syncopated answer bar", RiffFlavour::openChords, {}, pre },
                     { "DOTTED, QUARTER, EIGHTH, ROUND EVERY THREE BEATS", "One chord rung for six, four and two sixteenths, round every three beats across the bar lines, the kick and a fourth dyad with it", RiffFlavour::openChords, {}, pre },
                     { "RUNG CHORDS ON THE THREE-THREE-FOUR-THREE, A HIGH BENT PAIR ON FOUR", "A chord a bar struck on 1, 1-a, 2-and and 3-and and cut before 4, where a second guitar plays a high pair; the bass steps down in whole notes", RiffFlavour::openChords, {}, pre },
                     { "VERSE BEAT, MARACA SIXTEENTHS AND HATS JOIN, OFF-BEAT SAW", "The verse's beat with maracas on every sixteenth and hats joining, a low bass on the off eighths, a muted pendulum", RiffFlavour::openChords, {}, pre } };
            for (auto& t : sectionTypesFor ("Verse"))   // (0.118.0: the whole verse list, its new types too)
                types.push_back (std::move (t));
            return types;
        }
        // (0.110.0) A post-chorus's, an interlude's or an instrumental's own types first (the owner's songs, shapes only;
        // our names), then what it had: a post-chorus the chorus's, the others the bridge's.
        if (const auto base = sectionBaseOf (sectionName); base == "Post-Chorus" || base == "Interlude" || base == "Instrumental")
        {
            const auto i = SectionType::Band::interlude;
            const auto r = RiffFlavour::openChords;
            std::vector<SectionType> types {
                { "HOOK RIFF", "Pushed power chords under a two-voice lead hook doubled an octave down, every change an eighth early", r, {}, i },
                { "CHORUS CARRIES ON", "The chorus's drive keeps going under a tag (moving or frozen on the tonic), ending on two bars of stabs", r, {}, i },
                { "PEDAL IN THREES", "Sixteenths with the low root on every third, moving notes between, the band doubling it", r, {}, i },
                { "HIGH TRILL HOOK", "A high half-step trill over a chord tone, or chugs answered by a fast trill, over toms or the ride", r, {}, i },
                { "PEDAL & HIGH MELODY", "A muted low pedal or gallops carrying a high melody stepping down", r, {}, i },
                { "BURST & ANSWER", "A high burst answered by a walk down to the root, or chugs answered by a pinched slide", r, {}, i },
                { "STAB & ANSWER", "The band stabs and stops, the lead answers in the gap, the next chord comes in early", r, {}, i },
                { "TREMOLO OVER CHUGS", "Root chugs in threes under double kick, long tremolo-picked octaves falling over them", r, {}, i },
                { "CLEAN BREATH", "A clean arpeggio or a falling top note over toms, the band climbing back in", r, {}, i },
                { "TRITONE AIR & BUILD", "A slide up and a fall to the tritone, the tritone held, the guitar out, scratches building back", r, {}, i },
                { "CHROMATIC WOBBLE", "Muted low sixteenths wobbling a half step in odd groups across the bar line", r, {}, i  },
                // (0.141.0) From the owner's 61 song files (shapes only; our names).
                { "DOWN TO THE LOOP", "Down to a loop: a one-note synth arpeggio, a sequenced synth bass, high guitar bursts, a broken beat", r, {}, i },
                { "HATS AND ROOTS", "Only busy closed hats and the chorus's roots in halves, two high notes a bar over them", r, {}, i },
                { "HITS ON FOUR", "The band hits once a bar, on beat 4, and lets it ring into the next", r, {}, i },
                { "UNISON CHROMATIC RUNS", "Everyone on sixteenth runs climbing a half step at a time in odd groups, closed by quarter-note hits", r, {}, i },
                { "DOTTED NOTE OVER THE RIFF", "One high note every three sixteenths over the bass's sixteenth pedal riff", r, {}, i },
                { "SNARE ONLY ON FOUR AND FOUR-AND", "Chords held two bars with high stabs answering, the snare only on beat 4 and its and", r, {}, i },
                // (0.149.0) Round four (shapes only, our names).
                { "OFF-BEAT LOW DYADS UNDER A HIGH DRONE", "Muted low dyads on off-beat sixteenths, the root rung high, the bass busy round the root and flat seven", r, {}, i },
                { "CLAPS AND ONE GUITAR", "No kick: the snare and claps on every beat with a tambourine, one guitar's hook figure; keys and bass come in late", r, {}, i },
                { "BASS RIFF ALONE UNDER A HELD HIGH NOTE", "The bass's riff alone under one held high note, then the guitar joins", r, {}, i },
                // (0.170.0) Round five (the owner's 12 songs; shapes only, our names).
                { "NINTH CLASH IN EIGHTHS", "A root-and-ninth cluster on every eighth with the bass a whole step above it, crashes on the beats", r, {}, i },
                { "ONE CHORD RUNG OVER THE INTRO BEAT", "One open chord struck and rung eight bars over a half-time hat groove, the bass holding the root", r, {}, i },
                { "HELD SECOND CLUSTER, SIXTEENTH PICKUP", "A ninth-and-third cluster held each bar, a sixteenth pickup into the next chord, a tom groove", r, {}, i },
                // (0.196.0) Round seven (the owner's 70 songs; shapes only, our names): three led by the ACOUSTIC lane
                // (applying one switches it on), then four electric.
                { "ACOUSTIC UNDER THE RIFF", "An acoustic's chord-to-pedal strum under a low single-note riff, the bass doubling the riff and alone every fourth bar", r, {}, i },
                { "STRUM, THEN THE LOW-STRING WALK", "An acoustic's chord on 1 and its own bass line one bar, a climb of single notes and a pickup strum the next", r, {}, i },
                { "HIGH THIRDS OVER THE ARPEGGIO", "An acoustic's arch arpeggio over the chord's fifth, a second acoustic's high thirds in eighths over it, a ride bell", r, {}, i },
                { "BURST ON ONE UNDER HELD TRIADS", "A five-sixteenth tremolo burst on beat 1, then silence, under a high triad held each bar; kick, snare and open hat together on 2 and 4", r, {}, i },
                { "BELL ON THE DOTTED QUARTERS, GUITAR ALONE", "One guitar's power eighths over a ride bell on the dotted quarters, the bass out; the band takes it from halfway", r, {}, i },
                { "BASS BREAK, KICK ON THE QUARTERS", "The bass alone in sixteenth pairs over the kick on the quarters and closed hats, no snare, then a unison fill", r, {}, i },
                { "ALTERNATING BLAST UNDER TREMOLO CHORDS", "Tremolo-picked chords a bar each, the snare on the eighths and the kick between them, then kick sixteenths, a kick roll and two stabs", r, {}, i },
                // (0.215.0) Round eight (the owner's 67 songs; shapes only, our names).
                { "LOW PEDAL EVERY THIRD SIXTEENTH, CHROMATIC PAIRS ABOVE", "The key's low root on a 3+3+2 grid, chromatic pairs an octave up between, the bass on every sixteenth, the ride's bell on the eighths", r, {}, i },
                // (0.242.0) Round ten.
                { "ANTHEM HITS ON TWO, THREE-AND, FOUR-AND", "One chord a bar hit on 2, the and of 3 and the and of 4 by the whole band, root eighths under it, the last chord held two bars", r, {}, i },
                // (0.254.0) Round eleven.
                { "LOW AND HIGH IN 3+3+2, UP A HALF STEP", "A low power chord, its high octave and low again in 3+3+2, rising a half step each half bar, a crash on every hit", r, {}, i },
                { "PICKED MELODY FALLING BY HALF STEPS", "An acoustic picking one line in eighths, a top note falling by half steps in pairs to the chord, the verse's kit under it", r, {}, i },
                { "KEYS CHORD EIGHTHS OVER A FALLING BASS, BAND OUT", "The band out but the keys: chords on every eighth with the bass note falling under them, a snare pickup at the end", r, {}, i },
                { "HALF-NOTE DYADS, AN ORGAN ANSWER", "Root-fifth dyads on 1, 2-and and 4-and, an organ answering in the second half of every other bar, four on the floor", r, {}, i },
                { "CHORD ON ONE, PUSHES ON THE A OF ONE AND THREE", "A chord on 1 then pushes on the a of 1 and 3 and their neighbours, the next bar the same a step down, crash quarters", r, {}, i },
                { "UNISON STAB FIGURE ON ONE, SHAKER AFTER", "Every lane on one stab figure on 1 (1, 1-and, 1-a, 2-e), then only the shaker; a groove bar between", r, {}, i },
                { "UNISON LINE, KICK AND CRASH ON EVERY NOTE", "Four bars: the hook over a held chord, a unison line down the scale with kick and crash on every note, the five held, a tom bar", r, {}, i },
                { "SNARE OUT, TWIN TRILL OVER SIXTEENTH HATS", "Two guitars trilling root and the step above in sixteenths, the second a sixteenth late, over hats with no snare", r, {}, i },
                { "THREE CHORD PAIRS, THEN A LEAD BAR", "A bar of three chord pairs on eighths, then a bar left to the lead with only a drum pickup", r, {}, i },
                // (0.266.0) Round twelve.
                { "TWIN LEADS IN SIXES OVER A DOUBLE-TIME BEAT", "Twin leads in six-sixteenth cells across the bar, a power chord rung each bar, the bass pumping root sixteenths, a double-time beat", r, {}, i },
                { "GALLOP KICK, OCTAVE BURSTS, A PEDAL IN FIVES", "A low pedal under the fifth and sixth in runs of five, octave bursts, a gallop kick and clean double stops over them", r, {}, i },
                { "CLEAN PENDULUM ARPEGGIO, STRINGS AND BRASS JOIN", "One clean guitar swinging through the chord in eighths, a strings line, brass from halfway, the drums out until then", r, {}, i },
                // (0.292.0) Round thirteen.
                { "KICK EIGHTHS, CRASH ON ONE AND FOUR, TOM ANSWERS", "A build with the kick on every eighth and no backbeat, the band hitting on 1 and 4 and letting it ring, toms answering in one bar and snare pairs in the next", r, {}, i },
                { "TWO LOW BURSTS A BAR, THE KIT ON THE BURSTS", "Two bursts of low root sixteenths, four then five, and a single hit on the last sixteenth, the kick and snare inside the bursts, silence between", r, {}, i },
                { "SIXTEENTH CALL, CUT SHORT ANSWER", "A bar of sixteenth riff round the root and its dark neighbours, then the same riff stopping after beat 2, the drums going on through the gap", r, {}, i },
                // (0.303.0) Round fourteen.
                { "STACCATO EIGHTHS PUSHED INTO EACH BAR, NO KICK ON ONE OR THREE", "Clipped eighths with each bar's last eighth the next chord rung over the line, the kick on every eighth but 1 and 3, a snare on 3", r, {}, i },
                { "SPARSE TRITONE SINGLE NOTES, BASS OUT", "Sparse low single notes round the flat five, nothing else but a kick with each", r, {}, i },
                { "FOUR ON THE FLOOR, SNARE AND CLAP, A NEIGHBOUR BASS ON THE ANDS", "A dance post-chorus: four on the floor, snare and clap, a bass bouncing on the ands with a neighbour note, a keys figure over a held dyad", r, {}, i } };
            const auto before = sectionTypesFor (base == "Post-Chorus" ? juce::String ("Chorus") : juce::String ("Bridge"));
            types.insert (types.end(), before.begin(), before.end());
            return types;
        }
        switch (composerSectionFor (sectionName))
        {
            case 0:
            {
                // (0.111.0) An intro's own types first (the owner's songs, shapes only; our names), then the old two.
                const auto b = SectionType::Band::bookend;
                const auto r = RiffFlavour::openChords;
                return { { "RIFF ALONE, THEN THE BAND", "One guitar alone (a muted line or the riff), the band landing together halfway", r, {}, b },
                         { "FULL BAND FROM THE DOWNBEAT", "The riff at full force from the first beat", r, {}, b },
                         { "ARPEGGIO BUILD", "A clean arpeggio alone, the bass coming in by stages, the heavy band as a wall at the end", r, {}, b },
                         { "KEYS HOOK OVER A LOOP", "A keys hook or ostinato over a light loop, a guitar pickup into the next section", r, {}, b },
                         { "SWELL AND DRONE", "A swelling keys drone, one guitar chord swelled in, the band landing on the next section", r, {}, b },
                         { "STAB CALLS", "Bursts and stabs with the toms and silence between, then a riff", r, {}, b },
                         { "TREMOLO SWELL", "Tremolo-picked chords over the ride alone, the groove coming in halfway", r, {}, b },
                         { "HOLD AND ANSWER", "A low chord held, answered by two pickup hits or a high clash", r, {}, b },
                         { "DOWNBEAT HITS UNDER A LEAD", "A lead line over the band hitting only each bar's first beat", r, {}, b },
                         { "RIFF WITH DRUMS BUILDING", "The riff steady while the drums build: hits, a groove, a double-kick carpet", r, {}, b },
                         // (0.124.0) From the owner's rock songs (shapes only; our names).
                         { "BASS RIFF WITH TOMS", "The bass alone on the riff with the toms doubling it, a high tick on the quarters; the kick and snare late", r, {}, b },
                         { "PEDAL SEESAW, DOUBLE KICK", "Eighth chugs rocking from a low pedal to the notes above it over a double kick, a burst every fourth bar", r, {}, b },
                         { "TWO CELLS IN THREES", "A three-note cell in sixteenths on the guitar following the chords, a stepping keys cell over it that doesn't", r, {}, b },
                         { "KIT HITS IN PAIRS", "The kit and the guitars together in pairs of sixteenths on the dotted grid, then a bar of space", r, {}, b },
                         { "GAPPED PEDAL, BUILD INTO THE VERSE", "The low root in sixteenths with gaps on 2 and 4, the kick on every chug, a two-bar build into the verse", r, {}, b },
                         // (0.143.0) From the owner's 61 song files (shapes only; our names).
                         { "HOOK KEPT, BAND BUILT UNDER IT", "A hook alone that carries on unchanged while the drums, then the bass, then the riff come in under it", r, {}, b },
                         { "RIFF GROWS FROM THE RIDE", "The ride alone in sixteenths, then a high stab, then half the riff, then all of it with the kit", r, {}, b },
                         { "TOM GROOVE ALONE, THEN THE RIFF", "The toms and the kick in 3+3+2 with high stabs after the beat, then the band on the riff", r, {}, b },
                         { "TOMS ON THE CELL", "A six-sixteenth cell laid 6+6+4: the toms on its first two, the kick, snare and the guitar's dyad on the rest", r, {}, b },
                         { "PADS, THEN THE MACHINE LOOP", "Pads alone, then a piano ostinato and a machine loop with the pedal hat on every sixteenth", r, {}, b },
                         { "HEARTBEAT KICK", "The kick alone like a heartbeat, a soft tremolo note coming in, then the toms building", r, {}, b },
                         { "DRONE, DRUMS, THEN THE RIFF", "One clashing note held alone, then the drums alone, then the riff with the band", r, {}, b },
                         { "KEYS ALONE, THEN THE RIFF", "A sixteenth keys figure alone, then the riff and the band come in under it", r, {}, b },
                         // (0.151.0) From the owner's 54 new song files (round four; shapes only, our names).
                         { "SNARE-ROLL GROOVE, THE BAND JOINS", "The drums alone with the snare on every sixteenth, then the riff, then octaves in sixteenths over it, a stop to end", r, {}, b },
                         { "HYMN, THEN DOUBLE KICK UNDER IT", "Organ chords alone with a timpani roll, then hits and pickups over the kick on every sixteenth", r, {}, b },
                         { "QUARTER STRUMS OVER AN OFF-SIXTEENTH SNARE", "Full chords strummed on the beats, a high tone on 2, the snare off the sixteenths over the pedal hat", r, {}, b },
                         { "SIDE STICK AND HATS ON THE RIFF", "No kick or snare: the side stick and closed hats exactly on the riff, a shaker in sixteenths", r, {}, b },
                         { "HAND PERCUSSION ALONE, THEN THE RIFF", "Claps, tambourine and cowbell alone, then the muted riff, then the kit and the bass", r, {}, b },
                         { "ONE CHORD STRUMMED 3+3+3+3+4, RIFF JOINS", "The key's chord strummed on 3+3+3+3+4 alone, then the low riff and the bass under it", r, {}, b },
                         { "RIFF ALONE, SIXTEENTH ROOT PEDAL JOINS", "The riff alone, then the bass's root in sixteenths, then the hats, then the kick", r, {}, b },
                         { "SWELLS, THEN A FIXED HIGH FIGURE, THE KIT LAST", "Clean chords swelling, then a fixed high three-note figure with bass eighths, the hats, the kit last", r, {}, b },
                         // (0.185.0) Round six (the owner's 25 songs; shapes only, our names).
                         { "THE SAME CELL IN CANON", "One guitar on a short single-note cell round the root, a second (and third) guitar playing it three and six sixteenths later: a rolling sixteenth mesh", r, {}, b },
                         { "TOM BURSTS UNDER THE HALF-STEP RIFF", "A sixteenth cell rocking between the root and the half step over it, the floor tom and bursts of rack tom under it, no kick or snare", r, {}, b },
                         { "OSTINATO WITH GUITAR-AND-KICK HITS", "A three-note chromatic keys ostinato in eighths, the guitars, kick and splash together on a few scattered beats", r, {}, b },
                         { "CLAP CLAVE OVER SIXTEENTH HATS", "The drums alone: hats on every sixteenth, a clap clave, the kick on 1 and late in the bar; the band out or in later", r, {}, b },
                         { "HORN LINE ALONE, CRASH ON ONE", "A keys line in octaves alone, stepping up in eighths into a held note, one crash on the first 1; the band in on beat 3 of the last bar", r, {}, b },
                         { "TWO ROOTS AND A RUNG CHORD", "Two low roots and a ringing add-nine chord on every beat, the shape fixed over the pedal, a pickup on the and of 4 every fourth bar", r, {}, b },
                         // (0.198.0) Round seven (the owner's 70 songs; shapes only, our names): five led by the ACOUSTIC lane
                         // (applying one switches it on), then two electric.
                         { "ACOUSTIC ALONE, SHAKER AND HATS JOIN", "The verse's acoustic part alone, then closed hats and a shaker join halfway, a kick every four bars, strings swelling at the end", r, {}, b },
                         { "CHORUS CHORDS STRUMMED, THEN A TONIC LINK", "The chorus's chords strummed in growing fifth stacks with the band out, then two bars of the key's root and fifth in eighths alone", r, {}, b },
                         { "STRUMMED TRIADS IN SIXES, ALONE", "Close triads strummed in six-sixteenth cells (6+6+4 across the bar), a chord a bar, alone", r, {}, b },
                         { "NYLON DOUBLES THE INTRO, THEN LEAVES", "A picked arpeggio in 3+3+2 under a fixed top, a nylon doubling the electric for the first half, then leaving it alone", r, {}, b },
                         { "EMBELLISHED STRUM ALONE", "A two-bar one-chord strum with flicks alone, a slow line climbing the chord over it; the bass and a side stick from halfway", r, {}, b },
                         { "HIGH ONE-NOTE PULSE OVER A TRITONE BASS", "The key's note high in steady eighths, the bass holding the flat five with the root on 4-and, the ride and a kick, no snare", r, {}, b },
                         { "HELD TRIADS STEPPING DOWN, TAMBOURINE", "High triads held a bar, stepping down the key, a choir with them; the kick on 1 and 3, the ride, a tambourine off the beat", r, {}, b },
                         // (0.216.0) Round eight (the owner's 67 songs; shapes only, our names).
                         { "ROOT-AND-THIRD EIGHTHS ALONE, THE KIT IN STAGES", "A guitar's eighths rocking from the low root to the key's third alone, then hats, then the kick, then kick eighths, then everyone", r, {}, b },
                         { "BASS FLICKS UNDER A KEYS RUN", "The bass alone with three-sixteenth flicks on 1 and 3, then an organ's eight-note sixteenth run over it", r, {}, b },
                         // (0.236.0) Round nine (the owner's 17 industrial songs; shapes only, our names).
                         { "MUSIC-BOX OSTINATO, THE KIT BUILDS UNDER", "A high music-box figure on every eighth alone, then a side stick, a kick and sixteenth hats join a layer at a time", r, {}, b },
                         { "TRIBAL KICK EIGHTHS, FALLING BASS CELL", "The kick on every eighth under accented toms, the bass falling three notes each beat, a metallic stab every two bars", r, {}, b },
                         { "SPARSE BASS AND A HIGH RUB OVER KICK QUARTERS", "The kick on the quarters alone, a sparse bass root and fifth, a high note held against the half step above it", r, {}, b },
                         // (0.243.0) Round ten (the owner's 56 songs; shapes only, our names).
                         { "TWO GUITARS INTERLOCK, NO DRUMS", "Two clean guitars interlocking on the chords, one on the beats and one between, the bass and drums out", r, {}, b },
                         { "A CAPPELLA HOOK, THEN THE BAND", "The hook sung alone over nothing, the band's pickup on the last bar's 4 into the next section", r, {}, b },
                         { "PAD ALONE, THEN THE BASS PEDAL, THEN THE BAND", "A pad holding the chords alone, the bass coming in on the key's root a third of the way in, the band for the last third", r, {}, b },
                         { "PIANO ONE-NOTE PEDAL INTRO", "The piano repeating one note in sixteenths, the strings holding it, a clean guitar and a kick from halfway", r, {}, b },
                         { "INSTRUMENTAL VERSE ON A BROKEN TRIAD", "The verse's groove played with a guitar breaking each triad off the one, before anyone sings", r, {}, b },
                         { "A KIT HIT ON THE AND OF FOUR", "Almost silence: the hats counting, then the whole band hitting the last bar's and of 4 into the next", r, {}, b },
                         // (0.257.0) Round eleven (the owner's 61 more songs; shapes only, our names).
                         { "THE RIFF, A KICK ON ONE, THEN EVERYONE", "The guitar's muted riff alone, then the bass's root and a lone kick on 1 joining halfway, a held high note to end", r, {}, b },
                         { "ONE BAND HIT, THEN THE ARPEGGIO ALONE", "One band hit rung, a kick and crash, a lone bass note, then a clean sixteenth arpeggio alone in two octaves", r, {}, b },
                         { "SLOW CHROMATIC DESCENT, HIGH DYAD PEDAL OVER", "The bass alone falling a half step at a time, power chords joining on the same roots, a high root-and-fifth dyad on the eighths to finish", r, {}, b },
                         { "PICKED SIXTEENTH FIGURE UNDER A HIGH DYAD STAB", "One guitar alone: a high two-note stab, a rest, then a picked sixteenth figure round the low root and fifth", r, {}, b },
                         { "KEYS CHORD EIGHTHS ALONE, THEN THE PICKUP", "The keys alone on chord eighths with the bass note falling under them, the drums out but a pickup on the last bar", r, {}, b },
                         { "SNARE ON EVERY CHUG, THEN THE KICK", "Root chugs with a chord on 4-and, the snare on exactly every guitar hit, the kick joining on 1 and 3 from halfway", r, {}, b },
                         { "THE RIFF ALONE, QUARTER HITS, A TOM FILL", "Four-bar cycles: the riff alone for two bars, a bar of band hits on the quarters, then a sixteenth snare-and-tom fill", r, {}, b },
                         { "TWO-SIXTEENTH STAB OVER HAND PERCUSSION", "Two sixteenths on beat 1 with the kick and crash, the rest of the bar silent but congas in sixteenths", r, {}, b },
                         { "HELD CHORD OVER HAT SIXTEENTHS, THEN THE RIFF ALONE", "The low tonic chord held over closed-hat sixteenths, then the riff alone over open-hat eighths, a snare pickup into the band", r, {}, b },
                         { "HIGH NOTE IN THREES AND A FOUR", "One high root note on 3+3+3+3+4 sixteenths, held every fourth bar, the band out", r, {}, b },
                         { "INNER LINE OVER A HELD ROOT, FOUR ON THE FLOOR", "A clean low root held while a second note moves in half notes, root quarters on the bass, four on the floor with open hats", r, {}, b },
                         { "PAD BAR, PIANO OCTAVE ANSWER BAR", "A sus chord held on a pad, then a bar of the piano in octaves falling through four notes, in turn", r, {}, b },
                         { "BRASS HOOK OVER HELD STRINGS, NO DRUMS", "Strings holding the chord a bar with a short hook on top, a bass pedal, the drums out but a tom pickup in the last bars", r, {}, b },
                         // (0.267.0) Round twelve (the owner's ten new songs; shapes only, our names).
                         { "DISSONANT DYAD SIXTEENTHS ALONE, THEN THE BAND", "One guitar alone in sixteenth dyads, the low note falling a half step a beat against a moving top, the band's pickup into the last bar", r, {}, b },
                         { "CRASHING CHORD, FIVE CHROMATIC EIGHTHS, TOM ROLLS", "A power chord with the kick and crash, then five eighth chords by half steps round the root, a tom roll through the held part", r, {}, b },
                         { "DOTTED MUSIC BOX OVER A CREEPING BASS", "A high music box on the dotted quarters over held bass roots that climb by half steps in the last bar, the guitars and drums out", r, {}, b },
                         { "BASS FIGURE ALONE, THEN TWIN GUITARS", "The bass alone with a figure, then two guitars a third apart circling the chord over root bursts", r, {}, b },
                         { "PEDAL RIFF, HITS, THEN KICK AND SNARE TRADING", "A sixteenth pedal riff with a second guitar a third up, the drums hitting its tops, then the kick and snare trading sixteenths", r, {}, b },
                         { "SIXTEENTH BURSTS UNDER A CHROMATIC RIFF", "Root bursts in sixteenths on the beats with the kick, a lead falling chromatically then running up the chord in thirds", r, {}, b },
                         { "BEATS IN 3+3+2 ACROSS TWO BARS, UNISON HITS", "Two three-beat cells and a two-beat cell over two bars, the snare and toms on the guitar's hits", r, {}, b },
                         // (0.295.0) Round thirteen (the owner's songs; shapes only, our names).
                         { "ROLLED CHORD BEFORE THE BAR, A PICKED CLIMB", "A slow acoustic cell: a chord rolled on the last sixteenth before the bar and rung over it, a low step and dyads, then a picked climb on the next chord", r, {}, b },
                         { "OCTAVE RIFF WITH A STOP, SNARE ON THREE", "Guitar and bass in octaves on one eighth riff, the drums only a snare on 3, every fourth bar stopping after 2 with the kick in the hole", r, {}, b },
                         { "RING ONE, THEN THREE CRASHING CHORD HITS", "A chord on 1 rung half a bar over running bass, then three full-band hits with kick, snare and crash; the fourth bar a fill", r, {}, b },
                         { "TRITONE HITS, THEN A FALL UNDER THE HELD TOP", "A high tritone dyad on a syncopated figure, then a bar of its top held while the lower voice falls an octave in half steps, over a bass riff", r, {}, b },
                         { "SNARE SIXTEENTHS UNDER THE OPENING RIFF", "The riff in sixteenths on the root and a half step above, the drummer only rolling snare sixteenths, tom pairs into the groove", r, {}, b },
                         { "SHIMMER BAR ANSWERS A LOW RIFF BAR", "Two keys that never sound together: a low broken chord one bar, a high bar of plucked sixteenths the next", r, {}, b },
                         { "ONE GUITAR'S SIXTEENTH STREAM OVER A SYNCOPATED KIT", "One guitar's unbroken chord-tone sixteenths in the middle over a sparse syncopated bass and kick", r, {}, b },
                         { "RIFF ALONE, KICK AND CRASH ON THE LAST TWO SIXTEENTHS", "The riff alone, the kit answering only with kick and crash on the last two sixteenths of every other bar, a snare pickup to end", r, {}, b },
                         { "RIFF ON THE E OF EACH BEAT, TREMOLO CLUSTERS OVER", "A low riff off every downbeat with a run on 4, a high half-step cluster picked in sixteenths over it, toms under the backbeat", r, {}, b },
                         { "ONE-NOTE SYNTH IN PAIRS, THEN A WALL OF SIXTEENTHS", "One high synth note in two-sixteenth cells, the kit and bass coming in, then a guitar's muted sixteenth wall into the band", r, {}, b },
                         { "TOM GALLOPS ACROSS THE BAR LINE", "The kit alone over four on the floor, high and low tom gallops spilling over the bar line, a fading mallet run on them", r, {}, b },
                         { "BASS RIFF OVER KICK AND HATS, A FALLING NOTE EVERY TWO BARS", "The bass alone over a snareless groove, the guitar adding one low note every second bar, each a half step lower", r, {}, b },
                         { "UNISON EIGHTHS OVER A SNARE-EIGHTH BUILD", "Guitar and bass on one eighth line alone, then the snare on every eighth building under it, the kick joining at the end", r, {}, b },
                         { "PEDAL HAT ALONE, THEN A SNARE ON TWO-AND", "A two-note guitar figure over the pedal hat alone, then the kit with the snare late on 2-and, a snare and tom roll to end", r, {}, b },
                         { "LAYERS OVER A DOTTED-EIGHTH PULSE", "A clean note every three sixteenths across the bar lines, the parts joining one at a time until the backbeat", r, {}, b },
                         { "ROOT, TWO AND FLAT THREE CHURNING", "Bass and guitar churning in eighths on the bottom three notes of the minor scale, then the four", r, {}, b },
                         { "FIVE-EIGHTH CELL OVER FOUR-FOUR", "A cell of four eighths and a rest running across the bar lines on the low string, the floor tom doubling it", r, {}, b },
                         { "MELODY ON THE BEATS, INNER STRINGS ALTERNATING", "A fingerpicked acoustic: a bass and melody note together on the beat, two inner strings alternating in sixteenths between", r, {}, b },
                         // (0.304.0) Round fourteen (the owner's 29 songs; shapes only, our names).
                         { "HATS ALONE, A BASS FIGURE EVERY TWO BARS, FOURTHS STABS JOIN", "No kick or snare: hats on 1 and 3, a high bass figure every two bars then the low root held, keys of stacked fourths joining halfway", r, {}, b },
                         { "UNISON GROUPS OF TWO, THREE, THREE, FOUR", "Guitar, bass and kit on one figure of sixteenth groups of two, three, three and four, then kick sixteenths and a snare run", r, {}, b },
                         { "HIGH HALF-STEP EIGHTHS ALONE", "A high note and the half step under it in eighths, alone; the band comes in under it halfway", r, {}, b },
                         { "DOTTED CRASHES TWO BARS, KICK AND SNARE EIGHTHS TWO BARS", "Four bars round: snare and crash on the dotted quarters, a broken bar, then kick and snare together on every eighth, under the clipped riff", r, {}, b },
                         { "MUTED DYAD EIGHTHS ALONE, THEN THE KIT AND OFF-BEAT SYNTH", "Muted dyad eighths alone, then four on the floor with a clap on 4 and a synth on the off eighths", r, {}, b },
                         droning, open };
            }
            case 1:
            {
                // (0.118.0) Ten more from the owner's song files (shapes only, all in 4/4; our names), before DRONING
                // and SPARSE.
                const auto v = SectionType::Band::verse;
                const auto r = RiffFlavour::openChords;
                return { staccato, split, clean, muted,
                         { "PICKED LINE, KICK IN THREES", "One guitar picking single notes round the root on every eighth, the kick three times a bar (3+3+2) with the snare between", r, {}, v },
                         { "PICKED OSTINATO", "The power chords out: a picked single-note cell (or a high tremolo) over a held-back full beat", r, {}, v },
                         { "SKANK LINE", "A single-note line on every eighth over a pedal, the skank beat under it", r, {}, v },
                         { "LINE OVER HITS", "The skank line over a chord struck on each bar's one, the kick and crash only on the hits", r, {}, v },
                         { "THREE BARS AND A STOP", "Three bars of sixteenth chugs over four on the floor, the fourth one hit and silence", r, {}, v },
                         { "SIDESTICK PULSE", "Low single eighths and a side stick on the beats, the bass coming in halfway", r, {}, v },
                         { "OFF-BEAT SNARE", "A chord rung every other bar (or low bursts), the snare and an open hat on the off-beats, no backbeat", r, {}, v },
                         { "CHUGS, THEN DOTTED HITS", "Sixteenth chugs with holes for three bars, then dotted-quarter hits, the kick displaced under them", r, {}, v },
                         { "PEDAL RIFF IN SIXTEENTHS", "One guitar's sixteenth riff on a low pedal climbing the minor pentatonic, a plain rock beat under it", r, {}, v },
                         { "TRESILLO RIFF", "Power chords on a 3+3+2 figure in the first half bar, a high ostinato over it, hats and a sparse kick", r, {}, v },
                         // (0.139.0) Twelve more from the owner's 61 song files (shapes only, all in 4/4; our names).
                         { "BASS RIFF, HIGH NOTES RUNG", "The bass carries the riff in sixteenths, the guitar only rings high notes over it", r, {}, v },
                         { "RIFF BAR, HOOK BAR", "One bar the bass and the kick on a 3+3+2 figure, the next bar only a keys hook", r, {}, v },
                         { "DRUMS, BASS, GUITAR IN TURN", "The drums alone, then the bass, then the guitar's chugs, then a line: each a quarter of the verse", r, {}, v },
                         { "TOMS AND OCTAVE BASS", "No snare: the toms stepping down the kit, the bass jumping the octave, the guitar one rung chord", r, {}, v },
                         { "TOM FIGURE VERSE", "A two-bar figure on the toms with the snare on 3, the guitars out, then chugging on the tom hits", r, {}, v },
                         { "SIX-SIXTEENTH CELLS", "Root-and-tritone cells of six sixteenths laid 6+6+4 in each bar, the bass with them, the kick in pairs", r, {}, v },
                         { "HOLED SIXTEENTH PEDAL", "The muted root on a sixteenth stream with two holes, the kick (and toms) on the same stream", r, {}, v },
                         { "GUITAR CALLS, BASS ANSWERS", "The guitar's riff for three beats, then the bass answers alone in the gap", r, {}, v },
                         { "THREE-BAR CYCLE", "Nine chugs and three rests in a cell that runs across the bar lines, coming round every three bars, no backbeat", r, {}, v },
                         { "THREE-BAR RIFF, KICK AND BASS ON THE BEATS", "A guitar riff three bars long over the kick and the bass on beats 1 to 3, the snare only on 3", r, {}, v },
                         { "KICK AND BASS IN UNISON", "The guitars out: the kick and the bass on one syncopated line, the guitars coming in with bursts after 2 and 4", r, {}, v },
                         { "BASS GROOVE, GUITAR SQUEALS", "The bass's sixteenth groove over a funk kick, the guitar only a high squeal one bar and a burst the next", r, {}, v },
                         // (0.146.0) The guitar ideas from the owner's 61 songs as types of their own (shapes only; our names).
                         { "OCTAVE-JUMP PEDAL", "The low root in sixteenths jumping to its octave and the half step over it, hats on every sixteenth", r, {}, v },
                         { "PEDAL 7+3+3+3", "The low root on seven sixteenths, then three groups of three, a power chord opening each group and moving with it", r, {}, v },
                         { "DRIVEN ARPEGGIO", "A distorted broken chord in eighths over two octaves, the bass on 3+3+2 eighths, ride quarters", r, {}, v },
                         { "CHUG PAIRS, HIGH PINGS", "Low muted chug pairs, two short high notes in the gaps of beats 3 and 4", r, {}, v },
                         { "MUTED PEDAL, ACCENTS IN THREES", "A muted root pedal in sixteenths, accented fifth dyads every three (3+3+2+3+3+2)", r, {}, v },
                         // (0.147.0) Round four (the owner's 54 more songs; shapes only, our names).
                         { "HOOK OVER THE BEAT, GUITARS OUT", "The guitars out: a keys hook fixed over every chord, the bass on whole notes, the chorus's groove thinned", r, {}, v },
                         { "SEQUENCER VERSE, NO KIT", "No kit: clicks, an arpeggiator, whole-note bass and one guitar chord held three bars", r, {}, v },
                         { "HALF-STEP DROP PAIRS", "Two-sixteenth stabs, the chord a half step above dropping onto the root, the bass on its own sixteenth riff", r, {}, v },
                         { "TOM BURST WITH THE CELL, THEN SILENCE", "Three hits a dotted eighth apart with the toms rolling under them, then a bar of silence", r, {}, v },
                         { "TWO-NOTE SEESAW IN EIGHTHS", "Eighths rocking between a high chord tone and the fifth under it, over a bass and kick riff, the snare on 3", r, {}, v },
                         { "OFF-BEAT STABS WITH THE SNARE", "Short chords on every off-eighth with the snare doubling them", r, {}, v },
                         { "TRILL HOOK OVER HATS", "A high two-note trill alone over a hats-only groove", r, {}, v },
                         { "HELD CHORD A BAR, TWO HITS EVERY FOURTH", "A chord rung each bar over the riff's groove; every fourth bar two hits and a fill", r, {}, v },
                         { "STRINGS ALONE VERSE", "The band out: strings over a walking pad", r, {}, v },
                         { "TREMOLO LINE IN GROUPS", "A single-note line, each note a sixteenth burst in groups of 4, 3, 3 and 6, over root sixteenths", r, {}, v },
                         { "RIFF BARS AND THIN BARS IN TURN", "Two bars of a chug cell, two thin bars, a tom rumble every fourth pair", r, {}, v },
                         // (0.168.0) Round five (the owner's 12 songs; shapes only, our names).
                         { "PEDAL STUTTER UNDER OCTAVE THIRDS", "The low root on sixteenths broken up by a high two-octave dyad of the chord's third, chords rung over it", r, {}, v },
                         { "CHOKED EIGHTHS, HIGH COLOUR TONE HELD", "Short choked chords on every eighth, a high colour note held over each chord, a half-time kit", r, {}, v },
                         { "BASS RUNS UNDER HELD CHORDS", "One power chord held a bar with three high notes answering, the bass running sixteenths round the root", r, {}, v },
                         { "ONE RIFF, THE KIT CHANGES", "One double-picked riff the same every bar; the drums and the bass's density do the changing", r, {}, v },
                         { "OPEN OCTAVE BAR, FALLING TRITONE ANSWER", "An open-voiced bar with two beats left empty, answered by a bar stepping down to the tritone", r, {}, v },
                         { "PEDAL CELL WITH A HIGH ANSWER", "A low pedal on a 3+3+2 cell for half the bar, high notes answering it, falling a step a bar", r, {}, v },
                         // (0.181.0) Round six (the owner's 25 songs; shapes only, our names).
                         { "POWER CHORD PAIRS, MUTED OCTAVES IN THE GAPS", "Low power chords struck in pairs (a half step over the root, then the root), muted high octave notes filling the gaps", r, {}, v },
                         { "OCTAVE LINE THROUGH DEAD STRUMS", "An unbroken sixteenth stream: an octave line's notes in turn with dead strums of the whole chord, the bass walking its own line", r, {}, v },
                         { "BASS HOLDS, LEAD EIGHTHS, SNARE ON THE ONE", "The guitars out: the bass holds a dyad and drops a half step, a high line in the keys, the snare only on 1", r, {}, v },
                         { "ONE-STAB CALL OVER A SINGLE-NOTE RIFF", "A single-note riff, a second guitar calling with one chord every two bars, four on the floor", r, {}, v },
                         { "HIGH STACCATO CHORD EIGHTHS, KICK ON ONE AND THREE", "Short high triads on every eighth, the bass out, the kick on 1 and 3 and no snare", r, {}, v },
                         { "LOW ROOT EVERY THIRD EIGHTH, HALF TIME", "Single-note eighths, the low root every third one across the bar line, over a half-time kit", r, {}, v },
                         { "CLEAN RIFF, HELD BASS, GHOSTED HIP-HOP BEAT", "A clean sixteenth figure alone, the bass's roots held, a hip-hop beat with ghost notes", r, {}, v },
                         { "TWO CHORDS, TWO OPEN PEDALS", "Sixteenths in cells of four: the chord twice, the open low root twice; the chords move over the pedal", r, {}, v },
                         { "DOTTED CHORDS, SNARE ON TWO, THREE-E AND FOUR-A", "Power chords on the dotted eighths, root sixteenths to end the bar, the snare on 2, the e of 3 and the a of 4", r, {}, v },
                         { "CLEAN TWO-NOTE SIXTEENTHS OVER A BASS RIFF", "A clean guitar rocking two notes in sixteenths while the bass plays its own riff", r, {}, v },
                         { "HIGH OPEN-PEDAL RIFF OVER A SIXTEENTH ROOT", "The low root then high notes on the eighths, a second guitar's root on every sixteenth, the snare on the ands", r, {}, v },
                         { "KICK AND HAT EIGHTHS, BASS ALONE", "The guitars out, the bass's sixteenth riff alone over the kick and hats on every eighth", r, {}, v },
                         { "CLIPPED EIGHTH CHORDS UNDER A SINGLE-NOTE LINE", "Chords clipped to an eighth on, an eighth off, a second guitar's single-note line over them, kick runs on 1 and 3", r, {}, v },
                         { "FIVE PICKS AND A GAP", "Five sixteenths picked and one left out, the cell of six running across the bar line", r, {}, v },
                         // (0.194.0) Round seven (the owner's 70 songs; shapes only, our names): ten led by the ACOUSTIC
                         // lane (applying one switches it on), then eight electric.
                         { "CHORD TO OPEN PEDAL, TAMBOURINE ONLY", "An acoustic strums the chord, then lets its bass string fall to the open tonic under the top strings; no kit, a tambourine on 2 and 4", r, {}, v },
                         { "OFFBEAT STRUMS OVER A TOM TRESILLO", "High acoustic shapes struck off the beat, the bass and the floor tom on one 3+3+2 figure, no kick", r, {}, v },
                         { "LOW CHORD AND HIGH CLUSTER, BAR BY BAR", "An acoustic's low chord one bar and a high cluster over the same root the next, on a 3+3+2 lilt; the pedal hat and a dotted kick", r, {}, v },
                         { "ACOUSTIC JOINS HALFWAY ON THE RIFF", "The guitars out, the bass's sixteenth riff over sixteenth hats; halfway an acoustic strums the riff's rhythm, a build in the last bar", r, {}, v },
                         { "TWIN ACOUSTIC ARPEGGIOS", "Two acoustics picking one rhythm on different chord tones, one strum ringing under the start, whole-note bass from the second chord", r, {}, v },
                         { "FINGERPICKING, SHAKER AND HATS", "An acoustic picking eighths over a held bass note, its top fixed from the key; a shaker and hats, the kick rare", r, {}, v },
                         { "HIGH ROLLED TRIADS OVER A UNISON LINE", "An acoustic's high triads rolled, a breath, then picked, over the bass and a clean guitar on one slow line; half-time drums", r, {}, v },
                         { "STAB CELL ON THE WEAK SIXTEENTHS", "An acoustic's dyad stabs on the weak sixteenths one bar, silent the next, the bass's sixteenth riff owning the downbeats", r, {}, v },
                         { "DRONE PAIR AND HAMMER-ONS", "An acoustic's low root held under two notes a whole step apart, a hammer-on into each bass note; sixteenth hats and a shaker", r, {}, v },
                         { "CLEAN STRUM WITH FLICKS", "A soft strum with a down-up flick before the backbeat, on an acoustic (the clean electric with it if you like), a light backbeat", r, {}, v },
                         { "HIGH OSTINATO, LOW RIFF EVERY OTHER BAR", "A plucked high ostinato in octaves that never stops, a short low riff only every other bar, the bass with it", r, {}, v },
                         { "RIFF AFTER THE ONE, FOUR ON THE FLOOR", "The guitars and the bass in unison eighths from the and of 1, the downbeat always empty, the second half dropping to the tritone; four on the floor", r, {}, v },
                         { "STRINGS PULSE, GUITARS OUT", "The guitars and the bass out, strings on the root in staccato sixteenths over a dotted kick; a muted guitar cell from halfway", r, {}, v },
                         { "SIX CHUGS, TWO HITS, A BAR OF RING", "Six muted chugs, two hits and a chord rung through a bar where nothing is struck; the kick bursting on 1", r, {}, v },
                         { "PEDAL EIGHTHS, SUS4-TO-3 DYAD", "A muted root pedal with a high fourth-and-fifth dyad resolving to the third, the bass with the pedal, a snare pickup into the backbeat", r, {}, v },
                         { "GAPPED CHUGS, TREMOLO IN THE GAPS", "A chug bar with gaps, then three bars of two hits and a pickup while a second guitar tremolo-picks root and fifth in the gaps", r, {}, v },
                         { "GALLOP THEN TREMOLO NOTE", "A galloping chord cell, six sixteenths on one high note, then held chords; the kick on the gallop, crash eighths", r, {}, v },
                         { "CALL BAR, BASS ANSWER BAR", "A chord rung on 1 and three stabs late in the bar, then a bar left empty for the bass to answer", r, {}, v },
                         // (0.213.0) Round eight (the owner's 67 songs; shapes only, our names).
                         { "ROOT PAIRS IN THREES, TOP NOTE TURNS", "Sixteenth pairs on the low root in threes, a seventh then the octave over it, the last pair's top turning bar by bar", r, {}, v },
                         { "ROOT AND FLAT-SEVEN DYAD GROOVE", "The low root and the flat seventh over it on a busy sixteenth groove, the sixth every other two bars, the bass on its own groove", r, {}, v },
                         { "TWO POWER CHORDS TRADED ACROSS THE BAR", "Two power chords traded on 1, 2, its and, the a of 2, 3 and its and, the bass doubling", r, {}, v },
                         { "OFF-BEAT DYADS, SCRATCHES IN THE HOLES", "Root-and-fifth dyads off the beat in a two-bar figure, muted scratches filling only where they rest, the kick off the beat", r, {}, v },
                         { "THE DOWNBEAT LEFT OUT, BAR BY BAR", "One bar comes in on 2, the next on the and of 1, the eighths rocking to the chord a step under, the bass doubling", r, {}, v },
                         { "TWO EIGHTHS AND A REST, A LINE IN THE GAPS", "Two eighths and a rest each half bar with the bass, a clean guitar answering in the gaps", r, {}, v },
                         { "CHORD, THEN A SIXTEENTH RUN TO THE BAR LINE", "The low root and the octave chord, then a pentatonic run of sixteenths up to the bar line, the bass doubling it", r, {}, v },
                         { "SIX ON, TWO OFF", "A four-bar riff, its first two bars again, then two bars left empty while the drums go on", r, {}, v },
                         { "SEVEN-EIGHTH CYCLE OVER FOUR-FOUR", "A seven-eighth loop and groove running across the 4/4 bars over notes held fourteen eighths each; it lines up again every seven bars", r, {}, v },
                         { "OCTAVE GUITAR DOUBLES THE WALKING BASS RIFF", "A four-bar walking eighth line on the bass, the guitar doubling it in octaves, a sparse half-time kit", r, {}, v },
                         { "SHORT, SHORT, LONG UNISON, EIGHTHS TO END", "The guitar, the bass and the kick together on 1, the and of 2, the and of 3 and 4; the eighth bar in straight eighths", r, {}, v },
                         { "LINE BAR, CHORDS FROM ONE-AND", "Two-bar cycles: a single-note line bar, then power-chord eighths from the and of 1 on another degree", r, {}, v },
                         { "BASS ALONE, A HALF-STEP TOUCH, QUARTER HATS", "The guitars out, the bass's root eighths touching the half step above every other bar, quarter hats and a rare kick", r, {}, v },
                         { "PEDAL TRIAD WITH CLIMBING INNER VOICES", "The keys hold the key's root with two voices over it climbing and falling back, the bass and the kick on one pedal figure", r, {}, v },
                         { "UNISON LOW SIXTEENTHS OVER A TOM GROOVE", "The guitar and the bass on the low string in sixteenths, moving at the half bars, over a three-bar tom groove", r, {}, v },
                         // (0.234.0) Round nine (the owner's 17 industrial songs; shapes only, our names).
                         { "MACHINE LOOP, BASS RIFF, GUITARS OUT", "The guitars out: a two-bar quarter-note bass riff over a machine loop of kick eighths and sixteenth hats that never fills", r, {}, v },
                         { "BASS ON THE CHORUS RIFF, FOUR ON THE FLOOR", "The guitars out but a feedback chord or late triad stabs, the bass keeping the chorus's eighth riff over four on the floor with no snare", r, {}, v },
                         { "HIT ON ONE, PICKUP CHORDS ON FOUR", "The chord struck on 1 and left, two power chords pushed on 4 and its and into the next bar, over a glam stomp", r, {}, v },
                         { "SYNTH OCTAVE BURSTS, GUITARS AND HATS OUT", "The guitars and hats out: a synth octave burst on 1, the bass rocking root and flat seven, the riff's kick and snare", r, {}, v },
                         { "RIDE ONLY, BOOMS AND NOISE", "No kick or snare, only ride eighths and the pedal hat; low synth booms and noise stabs off the sixteenths over quarter roots", r, {}, v },
                         { "BASS AND ORGAN QUARTER RIFF, TWO STABS", "The bass and an organ on a quarter-note riff, short stabs on 1 and 2 every other bar, four on the floor with no hats", r, {}, v },
                         { "HIGH GUITARS CARRY IT, BASS OUT", "The bass and the low guitar out, two high guitars on three-note chords in eighths, closed hats, a sparse bar and a busy bar", r, {}, v },
                         { "SYNTH-BASS LOOP UNDER HALF TIME", "An interlocking two-bar synth bass under a half-time loop, strings holding one note every two bars, the guitars out", r, {}, v },
                         { "BASS AND ONE MUTED CHUG, DRUMS OUT", "The drums out: one guitar's muted sixteenths rocking a half step, the bass's roots under it", r, {}, v },
                         { "SOFT CHORD BAR, DOTTED OCTAVE PINGS", "A soft chord bar, then a bar of octave pings every three sixteenths; ghosted snares and loud-soft sixteenth hats", r, {}, v },
                         // (0.238.0) Round nine's swung types: twelve triplet eighths a bar, in 4/4 (shapes only, our names).
                         { "TRIPLET STOMP, TRITONE CHUG", "Everything in triplets: power chords on the root and the flat five over a two-beat stomp of snare, three kicks and a snare between", r, {}, v },
                         { "SHUFFLE STOMP", "A swung stomp: a low single-note shuffle on 1 and the a of each beat, the kick and floor tom together, no hats", r, {}, v },
                         // (0.240.0) Round ten's verses (the owner's 56 songs: arena rock, ballads, acoustic, alt-rock; shapes only, our names).
                         { "PIANO BALLAD VERSE", "A quiet piano verse: the root on 1 and a broken triad in eighths over it, the drums and bass out until halfway", r, {}, v },
                         { "POWER-BALLAD VERSE, GUITAR ANSWERS", "Piano whole-note chords under a ballad beat, a clean guitar answering in the gap at the end of every two bars", r, {}, v },
                         { "BAND HIT EVERY FOUR BARS UNDER THE PIANO", "Piano dyads on the eighths carry it; the guitar, the bass, the kick and a crash hit together on the first bar of every four", r, {}, v },
                         { "LOOP VERSE, BASS CLIMB EVERY BAR", "A loop that never fills, a chord rung then muted, the bass holding each root and climbing by step into the next", r, {}, v },
                         { "CHORD ON ONE, MUTED EIGHTH PEDAL", "A chord on 1, then the low root muted on the eighths, an organ stab with it, four on the floor under the ride", r, {}, v },
                         { "RIFF BAR, HITS BAR", "Two-bar cycles: a muted sixteenth pedal riff in groups of six, six and four, then a bar of wide chord hits", r, {}, v },
                         { "QUIET VERSE: MUTED DYADS, NO SNARE", "Muted dyads and a busy quiet bass, hats and the pedal hat with no snare at all, toms to end every fourth bar", r, {}, v },
                         { "BASS AND STRINGS STABS IN TURN UNDER PIANO EIGHTHS", "The piano's triads on every eighth, the bass stabbing the front of the bar and the strings the back, the guitars and drums out", r, {}, v },
                         { "PIANO HALF NOTES, BASS STEPPING BY INVERSIONS", "Wide piano chords in half notes, the bass stepping to the nearest chord tone, a half-time beat with the snare on 3", r, {}, v },
                         { "TOM-GROOVE VERSE, BROKEN POWER CHORDS", "The floor tom carries the groove with the kick, no snare or hats, the power chords broken into eighths over it", r, {}, v },
                         { "CHUNK BAR, SINGLE-NOTE ANSWER BAR", "Two-bar cycles: power-chord chunks on 1, its and and 2, then a bar of single notes answering on the eighths", r, {}, v },
                         { "PEDAL EIGHTHS, A TRIAD PULSE IN THE SECOND HALF", "The low root muted on the eighths throughout, a high triad pulse on the quarters (and the keys' eighths) from halfway", r, {}, v },
                         { "FOUR ON THE FLOOR, ONE CHIMING NOTE", "One high note chimed in eighths across the changes over the kick and hats on every quarter, no snare, a tom run every four bars", r, {}, v },
                         // (0.250.0) Round eleven's verses, part one (the owner's 61 more songs; shapes only, our names).
                         { "THREE SNARES AFTER A LONE KICK", "A lone kick on 1, the snare on 2, 3 and 4, floor tom pickups into the next bar; the guitars out, the keys rocking a minor third", r, {}, v },
                         { "PICKED SEVENTHS OVER A FALLING LINE", "An acoustic picking chord tones while the bass falls a half step a bar under the same chord, split hats and ride", r, {}, v },
                         { "ONE KEY NOTE IN 3+3+2, A STEP LOWER EACH BAR", "One keys note repeated in threes and twos, a scale step lower each bar, the bass in the same rhythm, the guitars out", r, {}, v },
                         { "LOW OCTAVE EIGHTHS UNDER A SHAKER", "The guitar's low root and octave on every eighth, a two-note climb every other bar, shaker sixteenths over a plain beat", r, {}, v },
                         { "SIX-BEAT RIFF ACROSS THE BAR", "A power-chord riff six beats long, so it starts two beats later each bar and comes back to the bar line every three", r, {}, v },
                         { "FIFTH AND FOURTH ROCKING OVER THE PEDAL", "A low pedal under fifth and fourth dyads in turn, the bar's last hit a half step above the root, crash quarters", r, {}, v },
                         { "FOUR ON, TWO OFF, UNISON SIXTEENTHS", "Guitars and bass in sixteenths in groups of four split by two rests, the last group a half step away, pairs in the fourth bar", r, {}, v },
                         { "MUTED EIGHTHS, STRUMS WITH AN OPEN-STRING TAIL", "A half-time verse: soft muted power-chord eighths, an acoustic strumming three times then the open strings on 4 and its and", r, {}, v },
                         { "CHROMATIC BASS CLIMB, KICK EVERY OTHER BAR", "The bass in sixteenths climbing by half steps over two bars, the kick on 1 of every other bar, the guitars out", r, {}, v },
                         { "STABS, THEN A PICKED RUN IN THE SAME BAR", "Power-chord stabs through the first half of the bar, then single notes picked through the chord's colours in the second", r, {}, v },
                         { "TWO TOMS FOR THE BACKBEAT, ROCKING TOP", "Two toms together on 2 and 4 in place of the snare, no cymbals, a clean top note rocking a half step on the quarters", r, {}, v },
                         { "TWO KICKS UNDER RINGING DYADS AND SHAKER", "Only two kicks a bar, on 1-and and 2, under shaker eighths and clean sus dyads ringing on the eighths", r, {}, v },
                         { "3+3 GROUPS, BEAT FOUR LEFT OPEN", "The kit in two groups of three eighths, beat 4 only an open hat; an acoustic picking root, root, fifth twice and ringing over 4", r, {}, v },
                         { "STICK LOOP, BASS ROOT PAIRS", "No kit: a stick and cabasa loop, the bass's root and octave on 1 and its and, a walk into every other bar", r, {}, v },
                         { "CHORD ON ONE, THE NEXT PUSHED ON FOUR, DOTTED LINE OVER", "A clean chord on 1, the next bar's chord struck on 4 and tied over, the keys on four dotted eighths above", r, {}, v },
                         { "BASS GROOVE, GUITAR ONLY ON THE PICKUPS", "A two-bar bass groove of held notes carries it, the guitar silent but three muted pickups every other bar", r, {}, v },
                         { "PIANO EIGHTHS AND PIZZICATO OCTAVES, NO BACKBEAT", "Piano chords on the beats and the root on the ands, no kick or snare, only hat eighths and a ride bell on 3-and", r, {}, v },
                         // (0.251.0) Round eleven's verses, part two.
                         { "TWO BARS OF RIFF, TWO OF KICK UNDER THE VOICE", "Two bars of a three-chord riff, then two bars of only the kick under the voice, a power chord pushed on 4 into the next", r, {}, v },
                         { "SIX-BAR RIFF, FOUR THE SAME AND TWO TO ANSWER", "A single-note riff doubled in octaves over six bars: four the same, then two answering on the fourth, crossing the four-bar phrases", r, {}, v },
                         { "CHORD RUNG, THREE EIGHTHS INTO THE NEXT", "An open chord struck on 1 and left to ring, then three eighths into the next, the bass in the same rhythm, brushed drums", r, {}, v },
                         { "DOTTED SYNTH BASS UNDER SIXTEENTH CHUGS", "Muted sixteenth chugs with accents over a dotted synth bass line (root, octave, flat seven, five, four, five), four on the floor", r, {}, v },
                         { "SIDESTICK BURSTS OVER FOUR ON THE FLOOR", "Four on the floor with sidestick bursts and sixteenth hats, an acoustic picking open strings, quiet muted chug runs", r, {}, v },
                         { "SHUFFLED HALF-BAR CHORDS WITH A MUTED SCRATCH", "A shuffle: a chord each half bar, struck twice, a muted scratch on the last triplet before the next", r, {}, v },
                         { "NYLON DYAD FLICKS OVER A BALLAD KICK", "A nylon guitar flicking a high fifth-and-octave dyad, a clean guitar seesawing two dyads, a ballad kick under a soft pad", r, {}, v },
                         { "TONIC HELD, THEN EIGHTHS ON THE OTHER THREE", "A bar on the tonic chord, then a bar of eighths through three more chords, the last held to the bar line", r, {}, v },
                         { "TWO GALLOP BARS, TWO BARS OF RING", "Two bars of a galloping root riff with the kick doubling it, then a high triad rung and a near-empty bar", r, {}, v },
                         { "SHORT CHORD STABS ON TWO, TWO-AND AND FOUR", "Muted full chords stabbed short on 2, its and and 4, piano syncopations under them, a tambourine on the quarters", r, {}, v },
                         { "SLAP OCTAVE BASS UNDER A SIXTEENTH ARPEGGIO", "A slap bass figure from root to octave and back under a synth arpeggio on every sixteenth, the kick on 1 only", r, {}, v },
                         { "SIXTEENTH BASS RIFF, A RUN TO THE BAR LINE", "The bass's sixteenth riff with a run to every bar line, a guitar dyad on 1 and three hits after it, hand drums", r, {}, v },
                         { "THE CHANGE PUSHED, THE NEXT DOWNBEAT EMPTY", "Two-bar cells: the next chord pushed in on the and of 4, the downbeat after it left empty, guitar and bass together", r, {}, v },
                         { "CANON LINES OVER A LAID-BACK SIXTEENTH KIT", "Two clean guitars on one falling sixteenth line, the second an eighth behind, over a laid-back sixteenth kit", r, {}, v },
                         { "ONE GUITAR'S EIGHTHS, A PEDAL HAT, THEN A DOUBLE", "A staged verse: one guitar's power-chord eighths, the pedal hat from halfway, a second guitar doubling from three quarters", r, {}, v },
                         { "TWO HELD EIGHTHS, FOUR SIXTEENTHS", "Each half bar the chord on two held eighths, then another chord in four sixteenths", r, {}, v },
                         { "OCTAVE STABS OVER DOUBLE-KICK PAIRS", "Root octave stabs in a pushed rhythm over double-kick pairs, the last group a step under", r, {}, v },
                         { "TWO-SHAPE SIXTEENTH SEESAW, BASS ROCKING UNDER", "Ten sixteenths seesawing between the root shape and the one a step up, then a held chord, the bass rocking under", r, {}, v },
                         { "SIXTEENTH CALL, DOTTED ANSWER", "A bar of sixteenth power chords calling, then a bar answering on dotted eighths from beat 3", r, {}, v },
                         { "KICK PICKUPS INTO EVERY BEAT, OCTAVE PICKUPS", "A kick sixteenth before every beat, quarter power chords, a clean second guitar's octaves with the same pickups", r, {}, v },
                         { "SHAKER SIXTEENTHS, CHORDS UNDER ONE TOP NOTE", "No kick or snare: shaker sixteenths and quarter hats, held keys chords that all keep one top note", r, {}, v },
                         { "HALF-NOTE CHORDS, KICK ON ONE AND TWO-AND", "Power chords with the third added in half notes, the kick on 1 and 2-and, open hats on the quarters", r, {}, v },
                         // (0.264.0) Round twelve's verses (the owner's ten more songs; shapes only, our names).
                         { "TREMOLO ROOT, THEN THE TRITONE, HALF A BAR EACH", "Sixteenth tremolo half a bar on the low root and half on the flat five, then a bar of the root, a double-time beat with a blast at the end", r, {}, v },
                         { "CHORDS CLIMB ON THE BEATS, A FOUR-NOTE CELL OVER", "Power chords climbing on 1, 2 and 3 and a flat-seven chug pair on 4, a lead's four-note sixteenth cell moved onto every chord", r, {}, v },
                         { "TRAIN BEAT UNDER A PICKED ACOUSTIC WITH RUNS", "An acoustic picking chord tones with a scale run into each change, the bass walking up, a train beat with the snare rolling", r, {}, v },
                         { "STAB, PUSH, SIXTEENTH CHUGS, A FLURRY BAR", "A chord stabbed on 1, the root's chord pushed on 2-and, root sixteenths from 3-and, every fourth bar a flurry round the root", r, {}, v },
                         { "FALLING QUARTER LINE OVER DYAD EIGHTHS", "A lead falling a half step in quarters over the rhythm guitar's eighths, the fifth dyad and the root in turn", r, {}, v },
                         { "LOW ROOTS WITH CHORD GRABS", "A ballad verse: the low root on the beats with the chord grabbed on 3 and its and and a higher chord on 4-and, ride eighths", r, {}, v },
                         { "TWIN THIRDS OVER TIED EIGHTH CHORDS", "Power-chord eighths with every change struck early on 4-and and tied over, twin leads in thirds over them", r, {}, v },
                         { "CHORD, CHUGS, THEN A FALLING LINE IN THIRDS", "A chord on 1 and 2-and with root sixteenths between, then the bar's end in sixteenth pairs falling in thirds, crash eighths", r, {}, v },
                         { "FIVE-HIT CLUSTER, THEN A PEDAL LEAD", "Five hits early in the bar and the rest left ringing, the kick on them, a high pedal lead from halfway", r, {}, v },
                         // (0.288.0) Round thirteen's verses, part one (the owner's songs; shapes only, our names).
                         { "THREE LATE CHORDS, A RUNG NOTE ANSWERS", "Two-bar call and answer with the first half of every bar empty: three late chords, then one rung note; no snare", r, {}, v },
                         { "SIDESTICK ON THREE AND THREE-A, FIFTH-UNDER DYADS", "A sparse verse: a dyad of the fifth under and the root on a few hits, the bass on 1 and 2, the sidestick on 3 and 3-a, no snare", r, {}, v },
                         { "BASS AND KICK COME IN ON THE AND OF ONE", "A low sixteenth guitar line; the bass and kick never play beat 1 and come in on its and, a shaker carpet and a plain backbeat", r, {}, v },
                         { "TRITONE STABS OVER A SIXTEENTH ROOT", "A high flat-two and flat-five dyad and the root's chord in turn, the bass on root sixteenths that rest on beat 4, a tom-heavy kit", r, {}, v },
                         { "OCTAVES ON THE BACKBEAT, KICK ON THE ANDS", "Low root eighths jumping an octave on 2 and 4, the second bar ending on a held fifth, the kick on every and under a plain backbeat", r, {}, v },
                         { "ROOT AND A STEP ON EVERY BEAT", "Every beat one three-sixteenth cell: the low root, a step above it struck twice, a rest; a whole step one bar, a minor third the next", r, {}, v },
                         { "OCTAVE PULSE, DOTTED PICKING ABOVE", "Keys hammer the key's tonic in octaves on every eighth, a clean guitar picks chord tones on the dotted eighths, two roots a bar", r, {}, v },
                         { "BASS GROOVE, GUITAR PINGS IN TURN", "The guitars leave the groove to the bass and drums: a low flat seven on 1 one bar, a high root on 4 the next; a china on 1, 2 and 4", r, {}, v },
                         { "BELL BURSTS AFTER ONE, A HIGH TRITONE SEESAW", "Kick and cymbal on 1 only, the ride bell in three-sixteenth bursts after it, a high root and flat five seesawing in a few bars", r, {}, v },
                         { "LOW CHORD HELD, SOFT HIGH SHAPE WITH A MOVING TOP", "One low chord a bar over soft hand percussion, a soft high shape whose top moves late in the bar: a neighbour, then the ninth", r, {}, v },
                         { "CHORDS A SIXTEENTH AHEAD OF THREE AND ONE", "No snare or cymbals: chords struck a sixteenth before 3 and 1 and held across, the bass locked to a kick ahead of the beats", r, {}, v },
                         { "RUNG TRIADS OVER A NEIGHBOUR-NOTE BASS GROOVE", "Rung triads in the middle register, a step down every other bar, the bass's groove on the low root and the half step over it", r, {}, v },
                         { "WAH STABS OVER MUTED SCRATCHES", "A low two-bar bass groove, short two-note guitar stabs and a fixed grid of dead-string scratches; nothing sustains", r, {}, v },
                         { "UNISON OFF-BEATS OVER A FRONT-LOADED KICK", "Guitars and bass in low unison on the ands, a run up them every other bar, the kick filling the first half of the bar, a ghost after 1", r, {}, v },
                         { "A CHORD BAR, THEN THE LOW STRING ANSWERS", "A two-bar cell: the chord picked in eighths, then a beat and a half of rest and the low root in eighths", r, {}, v },
                         { "THE CRASH WALKS TO THREE AND FOUR", "A two-bar kit cell: a backbeat with the crash on 1, then kick and crash on 3 and 4 with a riff bar that stops after 3", r, {}, v },
                         { "HIGH STABS OVER A SECOND-HALF CHUG", "The riff split: high octave stabs on 2, 3 and 4-and, a low chug through beats 3 and 4, the bass filling beat 2", r, {}, v },
                         { "3+3 RIFF WITH CRASHES ON ONE AND TWO-AND", "A low riff in 3+3+4 with a sixteenth tail, crashes on its two pushes every bar, high guitars trading a two-note call", r, {}, v },
                         { "OPEN-STRING EIGHTHS, A SECOND GUITAR IN THREES AND A GAP", "Chord tones on every eighth over the open low string, a second guitar's three eighths and a rest, the bass in pairs on 1 and 3", r, {}, v },
                         { "SHELL CHORDS ROCKING A HALF STEP, BASS LATE AND ON THE ANDS", "Eighths on a root, third and flat-seven shell sliding down a half step every other bar, the bass late in one bar and on the ands the next", r, {}, v },
                         { "GALLOP CHORDS, HOME BAR BETWEEN", "Gallop power chords on every beat, two chords a bar in the odd bars and the first chord in the even ones, four on the floor", r, {}, v },
                         { "THREE HITS, A HOLD, THREE ANSWER", "Stop time: three power-chord hits, a chord rung a bar, then hits on 2, 3 and 4 answering; the band only marks the hits", r, {}, v },
                         { "STEEL SIXTEENTHS WITH A BREATH AFTER ONE AND THREE", "A ballad verse on an acoustic strumming sixteenths with no stroke just after 1 and 3, a busy bass, tambourine on the backbeat", r, {}, v },
                         { "EIGHTHS THAT LEAVE OUT ONE AND THREE", "Power-chord eighths that never land on beat 1 and in odd bars skip beat 3 too, the bass holding roots, no hats at all", r, {}, v },
                         { "PAIRS ON THE DOTTED GRID, FOOT ON THE EIGHTHS", "Kick, bass and keys pairs on the dotted eighths, the hat split between the foot on the eighths and the hand between, a pickup into each bar", r, {}, v },
                         { "A PAIR ON ONE, A DIFFERENT TAIL EACH BAR", "Every bar starts on the same two eighths, then a different tail in a four-bar plan; a second guitar sneaks the next chord in on 4", r, {}, v },
                         { "FIVE AND A BREATH, IN TRIPLETS", "A triplet feel: five triplet eighths on the low root and a rest, twice a bar, the kick and snare on the middle triplet of each beat", r, {}, v },
                         // (0.289.0) Round thirteen's verses, part two (the owner's songs; shapes only, our names).
                         { "A BUSY BAR, THEN TWO CHORDS AND A HIGH ANSWER", "A two-bar cell: a busy palm-muted bar round the root, then two rung chords with a second guitar's high note answering on 3 and 4", r, {}, v },
                         { "LOW CHORD, A STEP UNDER, HIGH TRIAD PAIRS", "One bar again and again: a low power chord three times, one a step under, then the triad an octave up in two pairs; guitar and bass on one rhythm, a dancing kick", r, {}, v },
                         { "OFF-BEAT HAMMER FIGURE, ONE SHAPE ALL THROUGH", "A clean high figure off the beat on three notes of the key whatever the chords do, the bass carrying the roots with a run into each change", r, {}, v },
                         { "STABS ON ONE, TWO-AND, THREE-AND AND FOUR", "Guitars, bass and kick share one pushed figure while the crash rides quarters; a clean line creeps by half steps above", r, {}, v },
                         { "BASS RUN FROM ONE-E, KICK OFF THE ONE", "The bass runs eight sixteenths from just after the bar line, the kick avoids the downbeat, the guitar only rings a high fourth on the quarters", r, {}, v },
                         { "CHORD ON ONE, ANSWERS IN THE GAPS", "A four-bar plan of sparse chords with a second guitar's low dyads answering in the empty bars; from halfway the chords fill with eighths", r, {}, v },
                         { "BASS ALONE: A ROOT, THEN CLIMBING PAIRS", "The guitars drop out: the bass holds a root for a bar, then climbs in sixteenth pairs, over a busy linear beat", r, {}, v },
                         { "TRIPLET STRUM, A BARE HALF BAR EVERY OTHER BAR", "A clean strum in a rolling triplet feel, the bass on the dotted beats with soft ghosts; every fourth half bar bare but for a pickup", r, {}, v },
                         { "BASS BURST ON ONE, THEN DOTTED HITS", "The bass plays four sixteenths on 1 then hits three sixteenths apart, the guitar only strikes twice a bar, an organ fills", r, {}, v },
                         { "RIFF BAR, THEN ROOT SIXTEENTHS", "A two-bar unit: a syncopated power-chord riff stepping down, then two hits and muted root sixteenths; the kick doubles the riff bar", r, {}, v },
                         { "PAIRED HITS ON EACH BEAT, OPEN HAT ON TWO", "Guitar and bass in unison stab pairs on 1, 2 and 3, the kick in pairs too and the open hat lifting 2; the eighth bar stops for a roll", r, {}, v },
                         { "TWO NOTES, A CLIMB EVERY FOURTH BAR", "Guitar and bass on only the root and the step above it, low and sparse, climbing six eighths every fourth bar over half time", r, {}, v },
                         { "PAIRED RIFF, A HAT RUN WITH A HOLE", "Low notes in pairs with a gap, four to end the bar, the hats running seven sixteenths and stopping for an open hat and the pedal hat", r, {}, v },
                         { "TWO HITS, A BAR OF SPACE, CLAPS AND SHAKER", "Guitars and bass hit on 1 and 2-and and leave the rest empty over claps, a shaker and a broken kick; one held string note a bar steps down", r, {}, v },
                         { "PICKED CHORD IN PUSHES, THE BASS IN ITS RHYTHM", "A chord picked a note at a time in a two-bar push rhythm with holes, the bass in the same rhythm, a string note on the last sixteenth now and then", r, {}, v },
                         { "TOMS AND BASS IN ONE FIGURE, A LOOSE STRUM", "No kick or snare: the floor toms and the bass share one syncopated figure under a loosely strummed chord with flurries", r, {}, v },
                         { "TWO HITS AND A PICKUP OVER A DOUBLE-TIME BREAKBEAT", "Guitars and bass hit twice at the bar's start and push the next chord on 4-and, the rest left to a fast breakbeat", r, {}, v },
                         { "RIFF PAIR, CHROMATIC SLIDE-DOWN ANSWERS", "Two bars of a low muted riff, then two where guitar and bass slide down by half steps over kick eighths that stop for them", r, {}, v },
                         { "GRACE INTO THE ROOT, THE BACK HALF EMPTY", "A sparse acoustic figure filling the first half of the bar: a grace into the root, the fifth and octave rung, the flat seven under; the fourth bar fills", r, {}, v },
                         { "ROOT, ROOT, TWO, FLAT THREE, KICK ON TWO-A", "Guitar and bass climb root, root, two, flat three in muted eighths twice a bar; the kick hits 2-a and the open hat sits on the snare", r, {}, v },
                         { "OCTAVES ON ONE AND TWO, A LATE PAIR NEXT BAR", "A two-bar call: octaves on 1 and 2, then silence until two notes on 4 and 4-and of the next bar; dry half time", r, {}, v },
                         { "BASS ON TWO AND FOUR, PIANO TOP NOTES MOVING", "No rhythm guitar: the bass plays only 2 and 4, falling by half steps, the piano strikes the chord on 1 and moves its top note; a broken beat", r, {}, v },
                         { "AND-A STRUM OVER FOUR ON THE FLOOR, ORGAN SMEARS", "A strum on every beat and its and and a, four on the floor, an organ holding chords and smearing into a walk down", r, {}, v },
                         { "EIGHTH PAIRS, A HOLE ON THREE, PUSHED OVER", "A two-bar single-note riff in eighth pairs with a hole on 3 and its last note pushed over the bar line, crash quarters round it", r, {}, v },
                         { "SYNCOPATED RIFF, BELL SIXTEENTHS, HALF-BAR FILL EVERY SECOND BAR", "A sixteenth-syncopated chord riff over a kick figure and ride bell sixteenths; every second bar the bell stops for a half-bar fill", r, {}, v },
                         { "PICKED SIXTEENTHS, A SOFT PASSING BASS NOTE INTO EACH CHANGE", "A fingerpicked acoustic arpeggio in sixteenths, each half bar ending on a soft note a step from the next root", r, {}, v },
                         // (0.301.0) Round fourteen's verses (the owner's 29 songs; shapes only, our names).
                         { "ROOT ON THE BEAT, THE CHORD A HALF STEP UP ON THE E", "A short low root on every beat, then a power chord a half step up on the e; the bass on the beats, kick pairs and crash quarters", r, {}, v },
                         { "TWO CHORDS A HALF STEP APART IN DOTTED HALVES", "Two chords a half step apart, three beats and a long tie over the bar line, the second bar sparse; crash quarters and toms walking down", r, {}, v },
                         { "FIVE-AND-FOUR BURSTS, A HALF-STEP TAIL", "Two clipped sixteenth bursts a bar, five then four, each ending a half step up, with air between; the kick under the bursts", r, {}, v },
                         { "CHROMATIC CREEP IN A STOP-START CELL", "Guitar and bass in unison on an eight-step stop-start cell twice a bar, climbing three half steps and back, over a plain backbeat", r, {}, v },
                         { "STACCATO RIFF OVER A KICK-AND-FLOOR-TOM STOMP", "A four-bar riff of clipped and held eighths over kick and floor tom on every quarter, a high fourth dyad pulsing on the quarters", r, {}, v },
                         { "TWO HITS AND HALF A BAR OF AIR, A HIGH LINE FALLING OVER A PEDAL", "Chords on 1 and 2-and, then air; a second guitar rocks between the key's fifth and a line falling a half step a bar, ride eighths", r, {}, v },
                         { "FALLING THREE-CHORD CELL IN EIGHTHS, THE BASS WITH HOLES", "Power-chord eighths on a cell of three falling chords (3+3+2) every bar, the bass leaving holes on 3-and and 4-and", r, {}, v },
                         { "CHROMATIC CLIMB TO THE FIFTH, A SWELLING HIGH TRIAD", "A clean low line climbing to the fifth in sixteenths, a soft high triad swelling on beat 4, snare and sidestick on 2, 2-a and 3-and", r, {}, v },
                         { "KICK AND SNARE ONLY, MUTED PENDULUM UNDER A HELD KEYS CHORD", "A sparse verse: muted eighths rocking between two notes, a held low keys chord, no bass, only kick and snare", r, {}, v },
                         { "ARPEGGIO WITH THE CHANGE PUSHED ON TWO-AND, SIDESTICK BACKBEAT", "A clean low root held while an arpeggio runs over it, the next chord pushed in on 2-and; sidestick backbeat, no snare, no bass", r, {}, v },
                         { "KICK FOLLOWS THE PUSH EVERY OTHER BAR", "Picked chord eighths, every other bar the next chord pushed in on 2-and with the kick and the bass on it", r, {}, v },
                         { "LOUD-SOFT POWER EIGHTHS IN 3+3+2, A MOVING TOP DYAD", "A power chord on every eighth, the loudness saying 3+3+2, a second guitar's dyad moving from a third to a fourth; cabasa eighths", r, {}, v },
                         droning, sparse };
            }
            case 2:
            {
                // (0.115.0) Four more from the owner's 22 song files (shapes only; our names), after the first three.
                const auto c = SectionType::Band::chorus;
                const auto r = RiffFlavour::openChords;
                return { driving, syncopated, droning,
                         { "PUSHED CHORDS UNDER A FIXED HOOK", "Power chords struck rarely and held, each change pushed a beat early, under a hook that keeps its notes over every chord", r, {}, c },
                         { "TWIN HARMONY, HALF TIME", "A lead line on a 3+3+2 figure doubled a third under, power chords rung the bar, half-time drums", r, {}, c },
                         { "SIXTEENTH WALL, HALF-TIME KIT", "Muted power chords on every sixteenth over a half-time backbeat, a three-chord turnaround every fourth bar", r, {}, c },
                         { "GROUPED STREAM", "One guitar an unbroken wall of eighths, the bass and the kick in groups of fives with their rests off the beat", r, {}, c },
                         // (0.116.0) The other four.
                         { "TOM GROOVE RIFF", "The toms carry the time, the guitar on the off-beats, a lead ostinato in eighths, the bass bursting then leaving space", r, {}, c },
                         { "RING, THEN ANSWER", "A power chord rung a whole bar, answered next bar by hits after the beat; half time, a falling held lead", r, {}, c },
                         { "HALF-TIME CHORDS WITH AN OCTAVE PEDAL", "Chords held in half time while one note doubled at the octave is picked in eighths over every chord", r, {}, c },
                         { "CHUG BAR, CHORD BAR", "A bar of chugs on the low root answered by a bar of struck chords, a high squeal at the end of every other bar", r, {}, c },
                         // (0.140.0) 23 more from the owner's 61 song files (shapes only; our names).
                         { "DOTTED STREAM", "Power chords on 3+3+3+3+2+2 every bar, the bass and the kick on the dotted hits, open hats on the eighths", r, {}, c },
                         { "NEIGHBOUR TRILL WALL", "Full chords on every sixteenth, the bass trilling the root with the note under it, a plain backbeat, a run up the scale into the next part", r, {}, c },
                         { "TWO RUNG CHORDS A BAR", "A chord struck on the one and another on the and of 2, both rung, a crash on each", r, {}, c },
                         { "THREE DOTTED PUSHES", "A chord rung, then three chords pushed on 1, the a of 1 and the and of 2, the strings doubling them high", r, {}, c },
                         { "FOUR ON THE FLOOR, DYAD RIFF", "A high sixteenth dyad riff over four on the floor, the changes on 3+3+2 every other bar, open hats on the off-beats", r, {}, c },
                         { "SPLIT ON THE AND OF THREE", "Two chords a bar, the next one pushed in from the and of 3, the kick on the accents, the ride on the eighths", r, {}, c },
                         { "TREMOLO DYADS OVER RUNG CHORDS", "Chords rung in halves under high tremolo-picked dyads, the floor tom on 1, 1-and, 3 and 3-and", r, {}, c },
                         { "DOTTED CHORDS, HIGH TREMOLO NOTE", "Full chords on a dotted grid under one high chord note tremolo-picked, a crash on every eighth", r, {}, c },
                         { "THE RIFF IS THE CHORUS", "Every guitar and the bass in unison on a low chromatic riff, the kick on its hits, a china on the beats", r, {}, c },
                         { "HIGH TREMOLO DYAD OVER THE RIFF", "The low root and tritone on a gapped grid under a high dissonant dyad tremolo-picked over every chord", r, {}, c },
                         { "HELD CHORDS IN 3+3+2", "Three long chords rung across each bar on 3+3+2, the kick and a crash with each", r, {}, c },
                         { "DOTTED PEDAL CELL", "A six-sixteenth cell running 3 over 4: the low root moving with the chords, its top notes fixed", r, {}, c },
                         { "FIXED SHAPE, CREEPING ROOT", "A ringing arpeggio whose upper notes never change, only its root following the chords, a high two-note hook", r, {}, c },
                         { "CHROMATIC CHORDS UNDER A FIXED TREMOLO", "Power chords struck for half a bar and gone for the other half, a high chord tremolo-picked over all of it", r, {}, c },
                         { "HALF-NOTE CHORDS, OFF-BEAT OPEN HATS", "Chords held in halves, the open hat only on the off-beats, the fourth bar's changes pushed with a tom fill", r, {}, c },
                         { "HIT, HOLD, BURST INTO THE NEXT", "A chord struck and held, then three sixteenths of the next chord bursting into its bar", r, {}, c },
                         { "PUSH BAR, CELL BAR", "One bar a held chord and sixteenths pushing into the next, the next bar pairs of sixteenths", r, {}, c },
                         { "SYNCOPATED CHORDS WITH A PUSH BAR", "Syncopated chords one bar, the next a held chord and a sixteenth push up three chords over the toms", r, {}, c },
                         { "THREE-SIXTEENTH CELLS AFTER A HELD ONE", "A chord held a beat, then three sixteenths on each of the other beats, rocking the root and the half step", r, {}, c },
                         { "SHRINKING GROUPS", "Four bars of eighths in groups of 9, 8, 7 and 8, each a held chord and sixteenth pairs, the accents crossing the bar lines", r, {}, c },
                         { "HELD ROOTS CLIMBING, PUSHED LATE", "One chord a bar struck late and held into the next, a kick and a crash with each, the toms rolling", r, {}, c },
                         { "FALLING CELLS IN SIXES", "Three-note cells falling a half step at a time into the root, every six sixteenths, low", r, {}, c },
                         { "FOUR EIGHTHS, THEN A PUSH", "Four eighth-note chords, a gap, then pushes into the next bar, a high piano pulse over it", r, {}, c },
                         // (0.148.0) Round four (shapes only, our names).
                         { "ACOUSTIC STRUM CHORUS", "Full chords strummed in sixteenths, whole-note bass, strings holding; the drums out, toms alone, toms over four on the floor, or a dotted kick", r, {}, c },
                         { "BURST & HOLD, THEN A CARPET IN 3+2+3", "A unison burst into a held chord, then kick sixteenths under 3+2+3 chords, then a half-time riff", r, {}, c },
                         { "BREAKBEAT UNDER HELD CHORDS", "A double-time broken beat under a fixed keys ostinato and a clean 3+3+2 figure, whole-note bass", r, {}, c },
                         { "STOMP IN 3+3+2", "Every lane on 3+3+2 over a kick and floor tom stomp, a soft snare on 2 and 4", r, {}, c },
                         { "FALLING PUSHED CHORDS", "Two root chugs on 1, then three chords pushed onto the ands, each a step lower", r, {}, c },
                         { "HITS, THEN A WALL THE BASS LEAVES", "Two stabs, then a sixteenth wall; the bass only on the stabs; crash and splash eighths", r, {}, c },
                         { "RING THE ONE, RUN THE REST", "An open chord rung on 1, power chords running down the scale through the bar, a china on the quarters", r, {}, c },
                         { "BASS SIXTEENTHS, GUITARS OUT", "The bass on root sixteenths under a keys ostinato and a hip-hop break; the guitars out, stabbing or in a wall", r, {}, c },
                         { "THREE CHORDS, THEN A HELD BAR", "Three chords on 1, the and of 2 and 4, the next bar holding the last; the snare on 3 only", r, {}, c },
                         { "HELD CHORD WITH A RINGING TOP, BUSY KICK", "A chord struck and held with its ninth ringing on top, pushed into the next, over a busy sixteenth kick", r, {}, c },
                         { "CHANGES ON THREE", "Open eighths with each chord arriving on beat 3 over four on the floor", r, {}, c },
                         // (0.169.0) Round five (the owner's 12 songs; shapes only, our names).
                         { "HALF-STEP GRIND IN THREES, HIGH TONIC TREMOLO", "Low power chords grinding in threes between the root and the half step over it, the key's root high in sixteenths over them", r, {}, c },
                         { "FIXED DISSONANT CHORD, BASS ROCKS UNDER IT", "One dissonant cluster struck on every beat all chorus, the bass moving under it, a china on the eighths", r, {}, c },
                         { "LOW CHORD, HIGH CLASH, WALK BAR", "A low power chord answered by a high triad a half step over it, every third bar a chromatic walk down", r, {}, c },
                         { "RINGING, THEN DRIVING", "Four-bar phrases going from a rung chord to a syncopated figure to driving eighths, half time under them", r, {}, c },
                         { "TONIC BAR, CHROMATIC FALL BAR", "A bar of the key's root on 3+3+2, then a bar falling by half steps, a high seesaw over it", r, {}, c },
                         { "CALL, AIR, DRIVE", "A bar of hits, a bar of air with one soft high chord, two driving bars", r, {}, c },
                         { "RING THE OCTAVE OVER A MOVING BASS", "One high octave rung a bar, every fourth bar empty, the bass doing the moving, a half-time ride", r, {}, c },
                         // (0.182.0) Round six (the owner's 25 songs; shapes only, our names).
                         { "KICK AND TOMS 3+3+2 UP FRONT, BELL QUARTERS", "The kick and a low tom on the 3+3+2 front of the bar, the back half empty, the ride's bell on the quarters over a sixteenth power chord stream", r, {}, c },
                         { "BAND IN QUARTERS", "The whole band struck on every quarter, one chord a bar, crashes on the quarters", r, {}, c },
                         { "KICK ON ONE AND TWO, SNARE ON THREE", "Open chords on every eighth over the kick on 1 and 2 and the snare and a clap on 3, nothing on 4", r, {}, c },
                         { "POWER CHORDS IN THE THIRD-EIGHTH CYCLE", "Power chords on every eighth, the root's chord every third one across the bar line, the others round it; the kick on 1, the snare on 3", r, {}, c },
                         { "CHORDS ON ONE AND THE AND OF TWO, HIP-HOP KICK", "Two chords a bar struck on 1 and the and of 2 and held, over a hip-hop kick", r, {}, c },
                         { "HELD CHORDS IN 6+6+4 OVER A CLEAN ARPEGGIO", "Pushed power chords and a second guitar ringing on the 6+6+4 over a clean sixteenth arpeggio, the snare only on 4", r, {}, c },
                         { "KICK ON THE BEATS, SNARE ON THE ANDS UNDER 3+3+3+3+2+2", "Sixteenth power chords grouped 3+3+3+3+2+2 rocking a whole step, the bass stabbing each group, the kick on the beats and the snare on the ands", r, {}, c },
                         { "POWER CHORD AND MAJOR CHORD IN FOURS", "Sixteenths in fours: the power chord, then the same chord with its major third, over kick runs of four", r, {}, c },
                         { "UNISON HITS ON ONE, TWO AND THE LAST TRIPLET, HALF TIME", "The guitars and the bass in unison on the beat, the next beat and its last sixteenth, two chords a bar, over a half-time kit", r, {}, c },
                         { "KICK TRIPLE-SIXTEENTHS, SNARE AND CHINA ON THE ANDS", "Power chord pairs every six sixteenths, the kick in threes around the ands, the snare and the china on every and", r, {}, c },
                         // (0.195.0) Round seven (the owner's 70 songs; shapes only, our names): nine led by the ACOUSTIC
                         // lane (applying one switches it on), then nine electric.
                         { "BIG STRUMS UNDER POWER-CHORD QUARTERS", "An acoustic's full strums on 1 and 3 with light top strings between, a distorted guitar's power chords over it, half time with a tambourine", r, {}, c },
                         { "FIFTH STACKS GROWING IN THE BAR", "An acoustic strumming every eighth on root-fifth stacks that grow from the low strings to all five, a new chord's downbeat left empty", r, {}, c },
                         { "STRUM, EACH CHANGE AN EIGHTH EARLY", "An acoustic's root-fifth-octave strum, every new chord struck on the last eighth before its bar and tied over, the band on the pushes", r, {}, c },
                         { "SIXTEENTH STRUM, CHANGE ON THE E OF THREE", "An acoustic strumming in sixteenths with gaps, the next chord pushed onto the e of 3, over an overdriven chug if you like", r, {}, c },
                         { "BASS NOTE AND STRUM UNDER THE BAND", "An acoustic's bass note alone on 1, the upper strings strummed on the eighths after it, the full band under it with a crash every bar", r, {}, c },
                         { "TWO ACOUSTICS, TWO STRUMS", "One acoustic's bass note and strum, a second's syncopated full strums over it, strings added one by one", r, {}, c },
                         { "LILT IN THREES, POWER CHORDS ON TWO AND THREE", "An acoustic's strum in threes across the bar (3+3+3+3+4 sixteenths), distorted power chords on beats 2 and 3 only, the kick on 3", r, {}, c },
                         { "BASS-STRING STRUM UNDER THE CHUGS", "An acoustic's low strings and full strums tied every other bar, under palm-muted chugs: a sixteenth burst on 1, then eighths", r, {}, c },
                         { "THE VERSE'S RHYTHM AS POWER CHORDS", "The verse's flick strum played as low power chords: the same rhythm, distorted, the acoustic quietly under it", r, {}, c },
                         { "OPEN-STRING CHORD HITS", "A stacked-fourths chord a half step over the root held two beats, then every open string struck on 3, its and and 4", r, {}, c },
                         { "SYNCOPATED OPEN STRUM OVER THE EIGHTHS", "Power chords in straight eighths, a second guitar's open chords strummed on 1, 2, 2-a, 3-e, 3-and and 4 over them", r, {}, c },
                         { "WALTZ GROOVE ACROSS THREE BARS", "Chords struck every dotted quarter across the bar lines, the kit's twelve-sixteenth groove four times in three bars", r, {}, c },
                         { "DOTTED CHORDS, THEN A BAR OF ROOT EIGHTHS", "Three chords on the dotted quarters, then a bar of root eighths with a sixteenth push; the last bar lifted a half step", r, {}, c },
                         { "HELD CHORD, PUSHED PAIRS", "A chord held, then pairs of hits pushed later each bar, a fourth bar of eighths ringing out", r, {}, c },
                         { "HIT, THEN EIGHTHS OFF TWO-AND", "A chord on 1 rung three eighths, then power-chord eighths from the and of 2; every fourth bar straight eighths", r, {}, c },
                         { "IN ON TWO, ANSWERS ON THE ANDS", "A bar of eighths coming in on beat 2, answered by a full bar; the others stab the ands of 3 and 4; half time", r, {}, c },
                         { "ONE, TWO, THEN TWO PUSHES", "Every lane on 1 and 2, then two pushes on the a of 3 and the and of 4; the kit opens up for the second half", r, {}, c },
                         { "HALF TIME, KICK ON TWO, HELD PAIRS", "A power chord held and a short chord a minor third up in turn, then off-beat eighths; the kick on 2 and the a of 4, the snare on 3", r, {}, c },
                         // (0.214.0) Round eight (the owner's 67 songs; shapes only, our names).
                         { "SIX-HIT CHORD BAR OVER THE ROOTS", "Wide chords and the bass's roots on six hits a bar, the ride on the eighths from the and of 1", r, {}, c },
                         { "SIXTEENTH OCTAVES ON THE FLAT SEVEN OVER A ROOT RIFF", "The key's flat seventh, then its sixth, in octaves, eighths then sixteenths, over a root-and-seventh riff and a four-kick burst", r, {}, c },
                         { "OCTAVES CLIMB A STEP A BAR", "Octaves in eighths climbing the key's scale a step a bar with the bass, power chords under, the kick on every eighth", r, {}, c },
                         { "HALF-STEP SHOVE ON FOUR-AND", "Power-chord eighths, every second bar's last eighth shoved a half step up and held, the kick and bass with it", r, {}, c },
                         { "CHORDS ON ONE, THREE, FOUR, FOUR-AND", "High chords on 1, 3, 4 and its and, the next bar filling in, the bass after them, a half-time kit", r, {}, c },
                         { "AND-OF-ONE UNISON PUSHES", "The guitar, the bass and the kick together on the and of 1, the and of 2, 3, its and and the and of 4: nothing on 1", r, {}, c },
                         { "UNISON PUSH RIFF, PAIRED-SNARE BAR EVERY FOURTH", "A unison push riff on the bar's chord, every fourth bar busier with the snare in pairs and a splash", r, {}, c },
                         { "TWO HITS, THEN AIR", "Power chords on 1 and 2 only, the back half empty, the kick on 1, 2 and 4 and the snare on 3 and its answer", r, {}, c },
                         { "HALF-STEP POWER CHORDS EACH HALF BAR, BASS ROOT-FIFTH-OCTAVE-FIFTH", "Power-chord eighths a half bar each stepping a half step down and back, the bass on root, fifth, octave, fifth", r, {}, c },
                         { "UNISON HITS, THE KICK ITS OWN WAY", "The guitar and the bass on seven syncopated hits, the last held, the kick on its own pattern against them", r, {}, c },
                         // (0.235.0) Round nine (the owner's 17 industrial songs; shapes only, our names).
                         { "RING BAR, SIXTEENTH CHORD STREAM", "A two-bar cycle: the chord rung, then full chords on every sixteenth changing every half bar; the kick in clusters in the stream bar", r, {}, c },
                         { "HOLD BAR, CHUG BAR, HALF-TIME SNARE", "Three power chords held in one bar, the chord chugged in muted eighths the next; the snare half time in the hold bar, a crash every bar", r, {}, c },
                         { "WHOLE-BAR CHORDS FALLING BY HALF STEPS, CHOIR PEDAL", "One power chord a bar falling a half step each bar, a choir holding the key's fifth on top, a kick and snare build to end", r, {}, c },
                         { "HELD POWER CHORDS OVER THE LOOP", "A power chord held two bars is the only guitar, over the verse's synth-bass and half-time loop; the size from sustain, not rhythm", r, {}, c },
                         { "TWO CHORDS HELD OVER STACCATO ROOT QUARTERS", "Short root quarters on the bass, an organ and a choir holding each chord two bars, four on the floor with no hats", r, {}, c },
                         { "PAIRS STEPPING DOWN A STEP A BAR", "The chord, a high dyad stab and the chord a whole step lower traded each bar, a crash on every quarter", r, {}, c },
                         { "RIFF BAR, HALF-STEP SLIDE BAR", "A low riff bar, then a power chord a whole step up and one a half step up sliding back to the root, over a stomp", r, {}, c },
                         { "PUNK EIGHTHS IN 3+3+2, SNARE ON THE DOTS", "Power-chord eighths changing in groups of 3, 3 and 2, the snare on the dotted quarters and the kicks between, a skank bar every fourth", r, {}, c },
                         { "CHANT STOP: GUITAR ALONE", "The drums and the bass out: the guitar alone, the fifth held two half notes, then short root hits, two pickups at the end", r, {}, c },
                         // (0.238.0) The swung types, a chorus's too (one list serves both).
                         { "TRIPLET STOMP, TRITONE CHUG", "Everything in triplets: power chords on the root and the flat five over a two-beat stomp of snare, three kicks and a snare between", r, {}, c },
                         { "SHUFFLE STOMP", "A swung stomp: a low single-note shuffle on 1 and the a of each beat, the kick and floor tom together, no hats", r, {}, c },
                         // (0.241.0) Round ten's choruses (shapes only, our names).
                         { "POWER BALLAD CHORUS", "A big ballad chorus: full chords rung, the kick on 1, the and of 2 and 3, the bass walking into each change on 4, an organ or piano under it", r, {}, c },
                         { "THE FOURTH BAR HIT ON TWO, THREE, FOUR", "A plain chorus whose every fourth bar the whole band hits on 1, 2, 3 and 4 together", r, {}, c },
                         { "ANTHEM PUSH CHORUS", "A chord on 1 rung to the and of 3, the band pushing on 4 and its and into the next, open hats, brass answering in each second half", r, {}, c },
                         { "FIRST CHORUS UNPLUGGED", "The first chorus on acoustics alone: full strums on the beats, a second acoustic's triads on the ands, strings holding, no bass or kit", r, {}, c },
                         { "HALF-TIME BALLAD CHORUS, PUSH ON FOUR", "A two-bar half-time kit with the snare on 3, power chords on 1 and a push on 4, the bass doubling them", r, {}, c },
                         { "HOOK HALF, THEN FOUR ON THE FLOOR", "The first half held chords over a backbeat, the second half eighths over four on the floor with open hats", r, {}, c },
                         { "CHANT BARS", "Every other bar the band hits the four quarters together for a chant, claps on 2 and 4, a chord rung between", r, {}, c },
                         { "BASS DROPS OUT FOR THE CHORUS", "The bass and the low guitar out for the chorus: strings held every two bars over the verse's loop", r, {}, c },
                         { "ORCHESTRAL PULSE, NO SNARE", "No snare: the kick on the eighths under ride and pedal hat, string stabs on 1, the and of 2 and 3, a run up into every bar", r, {}, c },
                         { "TWO-BAR STAB CHORUS", "Short stabs on 1 and the and of 2, then on 1 and 3, piano triads on the eighths under them, the ride bell on the quarters", r, {}, c },
                         { "BALLAD CHORUS, MUTED SIXTEENTHS THROUGH THE CHORD", "Two palm-muted sixteenth runs a bar through each chord's notes over a ballad groove, the keys lifting on 2, its and and 3", r, {}, c },
                         { "HELD CHORDS UNDER PIANO TRIADS", "Power chords held under the piano's eighth triads, pushes on the and of 3 and the and of 4, the bass leaving beat 3 empty", r, {}, c },
                         // (0.252.0) Round eleven's choruses, part one (shapes only, our names).
                         { "HELD CHORDS OVER THE STOMP, STABS AROUND THE BEATS", "Wide chords held a bar over a stomp of a lone kick and snares on 2, 3 and 4, high octave dyads on every sixteenth but the beats", r, {}, c },
                         { "RING ON ONE, PUSHES ON TWO-A AND THREE-AND", "A power chord rung on 1, then pushed hits on 2, 2-a, 3-and, 4 and 4-e, each held to the next, the kick with them", r, {}, c },
                         { "FOUR CHORDS IN THE FIRST HALF, PEDAL BAR ANSWERS", "Four chords on the eighths of beats 1 and 2 with the back half silent, then a bar of low root pedal answering", r, {}, c },
                         { "QUARTER CHORDS, PUSH ON FOUR-AND, CRASH QUARTERS", "Half time: power chords on every quarter with the next pushed on 4-and, the crash on every quarter, an acoustic on the same quarters", r, {}, c },
                         { "EIGHTH CHORDS MOVING BY THIRDS AND HALF STEPS", "Guitar and bass in unison on one power chord a bar in eighths, the kick in pairs and the snare on every and", r, {}, c },
                         { "PHRYGIAN STABS OVER A DOUBLE-KICK PEDAL", "Root sixteenths with the flat two's power chord struck on 1, 3 and 4-and, the kick on every sixteenth", r, {}, c },
                         { "ROLLING SNARE BAR, BACKBEAT BAR, STRUMMED EIGHTHS", "Chords strummed on every eighth over a bar of rolling snares on 2, 3, 4 and its and, then a plain backbeat bar", r, {}, c },
                         { "CHORDS AND KICKS ON THE ANDS", "Power chords only on the ands with a kick and open hat on each, closed hats on the beats, a picked bar every other", r, {}, c },
                         { "UNISON SIXTEENTH RIFF, KICK ON THE A'S", "Guitar and bass in a sixteenth unison riff, the next chord in its last four, the kick on 1 and the a's of 1, 2 and 3", r, {}, c },
                         { "CRASH WASH OVER TRITONE STABS", "The root, then power chords on the flat five in a pushed figure, a walk back into the root in the second bar, the crash in broken sixteenths", r, {}, c },
                         { "HOOK IN BLOCK CHORDS OVER ROOT EIGHTHS", "A hook played as close triads moving together in eighths over the bass's root on every eighth, a fill every eight bars", r, {}, c },
                         // (0.253.0) Round eleven's choruses, part two (shapes only, our names).
                         { "ONE CHORD A BAR, TIED OVER EVERY OTHER", "A chord a bar in eighths, every other bar the last chord tied over its 1 before the new one comes in, crash quarters", r, {}, c },
                         { "OCTAVE LEAP, CLIMB TO THE FLAT SEVEN", "Guitar and bass in unison single notes over the tonic: the root, its octave, then a climb through the fifth and sixth to the flat seven", r, {}, c },
                         { "TRIPLE STABS UNDER A HORN LINE", "Muted unison stabs of two sixteenths and an eighth on 1 and 2-and, a horn line on the keys, four on the floor", r, {}, c },
                         { "TWO-BAR BROKEN BACKBEAT UNDER HELD PUSHES", "Chords held between pushes on 1, 2-and, 3, 4 and 4-and over a two-bar broken backbeat and accented sixteenth hats", r, {}, c },
                         { "SUS CHORD PICKED OVER THE BALLAD KICK", "A clean chord with its second in place of the third, picked in threes and twos, over a ballad kick and the ride", r, {}, c },
                         { "HALF TIME, KICK BURSTS WITH THE CHUGS", "Half time: root chugs with a push on 4-and, then two power chords, the kick bursting with them, the snare on 3", r, {}, c },
                         { "RIFF PAIR, A TOM RUN CLOSING EVERY SECOND BAR", "Two-bar cells: a low root riff, then pushed chords, a tom run closing the second bar", r, {}, c },
                         { "LOW-HIGH OCTAVE CHUGS IN THREES", "Groups of three sixteenths, the low root then its high octave held, three times, then five sixteenths on the fourth's power chord", r, {}, c },
                         { "TWICE-STRUCK OCTAVE ARPEGGIO BALLAD", "A synth arpeggio in octaves striking each chord tone twice, a pushed piano figure, clean chords on 1 and 3", r, {}, c },
                         { "PUSHED CHORD BAR THRICE, OCTAVE RUN BAR", "Three bars of a pushed chord rhythm, then a bar running the root in low and high octaves", r, {}, c },
                         { "FOUR ON THE FLOOR, HORN ANSWER EVERY OTHER BAR", "Four on the floor with open hats on the beats, quarter power chords, a horn answer of rising chord tones every other bar", r, {}, c },
                         { "ROOT BURST, THEN TWO CHORDS SWAPPING", "A burst on the root, two sixteenths on the fifth, then two chords swapping in sixteenths to 4-and", r, {}, c },
                         { "GALLOP OVER A 3+3+2 KICK", "A gallop on every beat over a kick in threes and twos, strings holding the chord with a hook on top", r, {}, c },
                         { "HALF TIME, THE ONE LEFT OUT EVERY OTHER BAR", "Half time with the crash on every quarter: every other bar the band and the kick leave beat 1 out", r, {}, c },
                         { "KICK ON ONE, TWO-AND AND THREE-AND, ARPEGGIO ABOVE", "A kick on 1, 2-and and 3-and under a sixteenth synth arpeggio and a slap bass figure, two or three picked guitar notes a bar", r, {}, c },
                         { "ROLLING PIANO OCTAVES UNDER CHOPPED STABS", "Piano octaves broken on the sixteenths under short muted chord stabs, a busy kick and a tambourine", r, {}, c },
                         // (0.265.0) Round twelve's choruses (shapes only, our names).
                         { "SNARE BURSTS IN THE CHUG GAPS", "A chord, four root sixteenths, a chord, four more, two chords; the kick and crash with the chords and four-sixteenth snare bursts in the gaps", r, {}, c },
                         { "PICKED ARPEGGIO, TOM EIGHTHS BEFORE THE SNARE", "A chord picked across two octaves in eighths, a chord a bar, over half time with toms on 1 and 2 before the snare on 3", r, {}, c },
                         { "TWIN HOOK IN THIRDS AFTER THE ONE, A WALK-DOWN BAR", "A chord on 1, then twin leads in thirds on the beats after it; every second bar three low notes walk down to the root", r, {}, c },
                         { "WHOLE CHORDS, 3+3+2 BASS, DOUBLE KICK", "Power chords rung a bar each, the bass on the dotted quarters, the kick on every sixteenth under ride bell pairs, a piano breaking the chords", r, {}, c },
                         { "HALF-STEP CHORDS ON A DOTTED PUSH", "Power chords on a dotted push (1, 2-and, 3, 4-and) moving by half steps round the fifth, the kick with them, the snare on 3 only", r, {}, c },
                         { "BALLAD CHORUS, THE BACKBEAT LATE ON TWO", "A ballad chorus: the snare late on 2-and and on 4, root eighths with octave pops, a whole-note melody with a second voice", r, {}, c },
                         { "TWO-BAR PUSH, THE SNARE LATE IN BAR ONE", "A pushed figure tied into the next bar, which answers late; the snare on 2 and 4-and in the first bar, on 2 and 4 in the second", r, {}, c },
                         // (0.290.0) Round thirteen's choruses, part one (the owner's songs; shapes only, our names).
                         { "TWO STRIKES, A HIGH NOTE STABBED IN THE BACK HALF", "Half time: a low chord struck twice and left ringing, one high note stabbed six times over 3 and 4 whatever the chord, the bass on the key's low root", r, {}, c },
                         { "HALF-TIME BAR, THEN A BACKBEAT BAR WITHOUT ITS ONE", "Two bars: a half-time bar of tied triad eighths, then a backbeat bar where nobody plays the 1 and the chord changes on 1-and", r, {}, c },
                         { "SYNCOPATED LOW UNISON, KICK WITH IT, CRASH EIGHTHS", "Guitar, bass and kick on one syncopated figure on the low root, a flat-five flick every second bar, the crash riding eighths over a plain backbeat", r, {}, c },
                         { "HELD CHORDS, THE BASS BURSTS ON THREE", "The guitars only hold power chords; the bass does the moving, root quarters then a sixteenth burst on 3, the floor tom and open hat on the ands", r, {}, c },
                         { "KICK AND TOM RUSH OVER ONE, SNARE ON FOUR", "Each bar slams in at the front: kick and floor tom on the first four sixteenths, a seven-sixteenth bass burst, one low chord rung, the snare only on 4", r, {}, c },
                         { "FOUR-NOTE ROLL UP, TWICE, THEN AIR", "Each chord rolled upward in four sixteenths on 1 and on 2-and, the back half of the bar left empty, the bass on two roots a bar in octaves", r, {}, c },
                         { "THREE DOTTED HITS, ANSWERED IN THE BACK HALF", "A six-bar figure of full-band hits a dotted eighth apart with silence round them: a call, its answer in the back half, a hit alone, four hits, a fill", r, {}, c },
                         { "THREE HITS, THEN FIVE, LOW AND WIDE", "Guitars and bass in unison on wide low chords, three hits one bar and five the next, each rung to the next, china quarters", r, {}, c },
                         { "TWO-BAR RIFF WITH A HOLE IN THE MIDDLE", "A low unison riff: a pickup line into the next bar, which hits 1 and 1-e, leaves two beats empty and ends on two pairs", r, {}, c },
                         { "RUNG CHORDS ON ONE AND FOUR, DOUBLE STOPS ABOVE", "Big chords rung on 1 and pushed onto 4, a lead running eighth-note double stops above, half time on the ride bell and open hat", r, {}, c },
                         { "SEVEN-SIXTEENTH SURGE, THEN RING", "The chord as seven straight sixteenths from 1 and rung; the next bar a hit, a burst on 2 and a pickup, an organ holding the chords", r, {}, c },
                         { "FOUR EIGHTH HITS, THEN A BAR RUNG", "Two bars: the band hits four eighths from 1 and one on 3-and with crashes, then rings the whole next bar while the kit answers with a china on 3", r, {}, c },
                         { "STRINGS ON ONE, TWO-AND AND THREE, LOW DYADS ANSWER", "Strings carry the rhythm high on 1, 2-and and 3 with the next chord pushed, low root-and-second dyads answering in a rhythm of their own", r, {}, c },
                         { "ONE STRIKE ON THREE, A BAR OF THREE QUARTERS, TREMOLO ABOVE", "One low chord a bar struck on 3 and rung over the bar line, a bar of three quarters in each four, a high tremolo on the key's notes above it all", r, {}, c },
                         { "GUITARS OFF THE BEAT, BASS FILLS THE HOLES", "Guitar pairs just after the beats, never on one, a second guitar ringing the chord, the bass filling every hole, the kick on the pushes", r, {}, c },
                         { "HALF-BAR STRING EIGHTHS, A PUSHED-ANDS BAR EVERY FOURTH", "A ballad chorus: strings in eighths for half of each bar over chord eighths; every fourth bar the band hits 1 and the ands with a crash on each", r, {}, c },
                         { "BROKEN SIXTEENTH CHUG, SNARE ON TWO, TWO-A, FOUR, FOUR-A", "Guitar and bass locked on a broken sixteenth chug moving to a dark neighbour every second bar, each backbeat doubled a sixteenth before the next beat", r, {}, c },
                         { "EIGHTHS FROM ONE-AND, A BAR OF ONE HIT ANSWERED ON FOUR", "Two bars of call and answer: low eighths from 1-and, then one chord struck and held while the bass answers on 4", r, {}, c },
                         { "CHORD ON THREE EVERY OTHER BAR, RIDE AND A ONE-SNARE BAR", "A chord struck on 3 every second bar and rung two bars, the bass climbing up to it, ride eighths with one snare a bar, on 1", r, {}, c },
                         { "SIXTEENTH STRUMS OVER HAT PAIRS", "The lift is in the hats: closed pairs on every beat and open on the ands, a sixteenth acoustic strum, piano sixteenths off the one, bass pushes", r, {}, c },
                         // (0.291.0) Round thirteen's choruses, part two (the owner's songs; shapes only, our names).
                         { "CRASHES ON THE CHORD HITS EVERY OTHER BAR", "Chords on a pushed two-bar figure rung to the next hit, the drummer crashing with the hits in the first bar of each pair over open-hat eighths, a high note on 1 and 4", r, {}, c },
                         { "THREE EIGHTHS FROM EACH OFF-BEAT HALF", "After the first downbeat the bass never plays 1 or 3: three eighths from 1-and and from 3-and, a pad stabbing on 1, 2-and and 4-and over a plain backbeat", r, {}, c },
                         { "A HELD HIT, THEN PUSHES, A BAR OF EIGHTHS ANSWERS", "A chord struck and rung a beat and a half, then pushes; the next bar answers in plain eighths, the bass with the guitar, a busy double-time kit", r, {}, c },
                         { "SIXTEENTH-PAIR HITS, A CLIMB INTO EACH", "A call bar of sixteenth pairs hit by the whole band with kick and crash, an answer bar round 2 and 3 over a backbeat, the bass climbing three steps into the next call", r, {}, c },
                         { "A BAR RUNG, THEN TWO PUSHES A STEP UNDER", "One chord rung a bar, then the next on 1, the chord a step under pushed onto 3-and and back on 4-e, crashes with the pushes", r, {}, c },
                         { "SIXTEENTH WALL WITH ONE HOLE ON TWO-E", "Almost unbroken sixteenth power chords with one silent sixteenth after beat 2, root sixteenths in the bass, open-hat eighths over a syncopated kick", r, {}, c },
                         { "TRIPLET PIANO, SKIPPING BASS", "A triplet feel in 4/4: piano triads on every triplet eighth, the bass and kick on a skipping figure, triplet hats and a tambourine on 2 and 4", r, {}, c },
                         { "KICK AND RIDE EIGHTHS, NO SNARE, PUSHED CHORDS", "The snare stops: kick and ride on straight eighths while the guitar pushes chords on 1-and, 3 and 4-and, every second bar a fuller figure", r, {}, c },
                         { "HALF-NOTE CHORDS, A SIXTEENTH PICKUP INTO THREE", "Big chords on 1 and 3, every second bar a sixteenth pickup before each, the bass with pickups into the chords, an organ on the offbeats", r, {}, c },
                         { "SNARE ON ONE, TWO AND THREE, FOUR LEFT EMPTY", "Guitar and bass on six eighths and a rested beat 4, the snare with the beats and also stopping, snare pairs over 3 and 4 in the second bar", r, {}, c },
                         { "SIXTEENTH SCALE RIFF, SNARE ON TWO, THREE-E AND FOUR", "Guitar and bass on a sixteenth scale riff in unison, up from the root and back, the snare on 2, 3-e and 4, kick pairs on 1 and 3", r, {}, c },
                         { "LOW BURSTS, A SIXTEENTH NEIGHBOUR LINE OVER", "Short syncopated low bursts on the root, a second guitar on unbroken sixteenths between two neighbouring notes, one cymbal on 2 and a tom pair after it", r, {}, c },
                         { "HALF-TIME RIFF, THE SECOND BAR PUSHED", "A two-bar half-time riff whose second bar starts on 1-and, leaning forward every other bar, crash quarters over a snare on 3", r, {}, c },
                         { "A CHORD RUN, THEN ONE HIT AND SPACE", "A bar of chords running up the scale on pushed eighths, then one chord on 2 and nothing, the drums carrying the space", r, {}, c },
                         { "SNARE EVERY SIX SIXTEENTHS, A RUNNING KICK", "The snare on 1, 2-and and 4, the kick running on nearly every off-sixteenth, the riff filling the same holes, a ride from the third bar", r, {}, c },
                         { "KICK SIXTEENTHS STOPPING FOR THE SNARE", "The kick on sixteenths all bar but the snare's beat, a low sixteenth bass drone, the guitars ringing half notes, strings answering in three stages", r, {}, c },
                         { "BALLAD, THE KICK OFF THE ONE", "A slow ballad chorus: the kick skipping 1 for 1-and and 3 under ride eighths, busy strummed chords, piano eighths, the bass moving off the one", r, {}, c },
                         { "UNISON BURST RIFF, SNARE ON TWO, TWO-A, FOUR, FOUR-A", "Guitars and bass in unison on two eighths and a sixteenth run, crash eighths over it, each backbeat doubled a sixteenth after", r, {}, c },
                         { "LOW-HIGH-LOW IN 6+4+6 OVER KICK EIGHTHS", "Big chords struck once a bar, a second guitar jumping low, high, low in 6+4+6 sixteenths, root eighths in the bass, the kick on every eighth", r, {}, c },
                         { "BASS NOTE, OFF-BEAT PAIR, SIXTEENTH RUSH", "An acoustic chorus: the low root, the chord on 1-and and 2, then sixteenth strums rushing to the bar line, a second part's off-beat pair", r, {}, c },
                         // (0.302.0) Round fourteen's choruses (the owner's 29 songs; shapes only, our names).
                         { "THREE ROOT HITS, THE FOURTH RUNG HIGH, TWO OFF-BEAT TRIPLES ANSWER", "A two-bar call and answer: three root hits and a high fourth rung over the bar line, then two off-beat triples; crash eighths over the kick on the hits", r, {}, c },
                         { "CHUG CELLS, A HIGH TREMOLO FOURTH ON FOUR", "Chug pairs on the root and a half step under for three beats, a second guitar's high fourth tremolo on beat 4, the kick never on the beat", r, {}, c },
                         { "EIGHTH CHORDS, A SOFT SECOND GUITAR ON THE DOTTED GRID", "Power-chord eighths with a second guitar soft on the dotted grid, a half-time kick, hats on the beats and a busy fourth bar", r, {}, c },
                         { "SNARE AND CRASH ON EVERY EIGHTH, KICK BURSTS BETWEEN", "The snare and crash on every eighth with kick bursts in the gaps, guitar and bass on the stop-start cell", r, {}, c },
                         { "THREE-SIXTEENTH STABS, THEN A CLIMBING EIGHTH TAIL", "Stabs of three sixteenths twice, then eighths climbing the flat two and minor third; the kick with the stabs, a tom bar every eight", r, {}, c },
                         { "THE BAND IN ON TWO EVERY OTHER BAR, CRASH EIGHTHS ACROSS THE BAR LINE", "Every other bar the band comes in on beat 2 with a two-bar line over the bar line, the crash running from 2 to the next bar's 3", r, {}, c },
                         { "STACCATO EIGHTHS ROUND THE TRITONE OVER KICK AND TOM TOGETHER", "Clipped power-chord eighths round the root, the flat two and the flat five, legato bass and a fourth dyad, kick and tom together with no cymbals", r, {}, c },
                         { "ROOT EIGHTHS, THEN A FLICKED ARPEGGIO HELD", "A ballad chorus with no kit: big open strums, the piano's low root eighths answered by a flicked rising arpeggio held", r, {}, c },
                         { "POWER-CHORD PAIRS ON ONE AND THREE, SIDESTICK ON THE E'S AND A'S", "Power-chord pairs on 1 and 3 with the kick, a sidestick filling the e's and a's, hats and tambourine on every sixteenth", r, {}, c },
                         { "CRASH EIGHTHS OVER EVERY-EIGHTH KICKS, POWER CHORDS TWO A BAR", "Power-chord eighths two chords a bar over a kick on every eighth and crash eighths", r, {}, c },
                         { "RUNG ON ONE AND TWO-AND OVER BUSY STRUMS", "A distorted chord rung on 1 and another voicing on 2-and over a busy acoustic strum, loud root eighths", r, {}, c },
                         { "PUSHED CHANGES ON THREE AND FOUR-AND, OPEN-HAT EIGHTHS", "Eighths changing on 3, the next chord pushed in on 4-and and kept through the next bar, open hat eighths", r, {}, c },
                         { "TWELVE-EIGHT BALLAD, A SECOND GUITAR ROLLING UP", "A twelve-eight feel in 4/4: the chord rung twice a bar, a second guitar rolling up root, fifth and octave, a triplet strum and beat", r, {}, c } };
            }
            case 3:
            {
                // (0.105.0) A bridge's own types first (the owner's songs, shapes only; our names), then the old three.
                const auto b = SectionType::Band::bridge;
                const auto r = RiffFlavour::openChords;
                return { { "HALF-TIME MELODIC", "Half time: a ringing chord with a melody on it, stabs in 3+3+2, a ghost-note groove into a triplet fill", r, {}, b },
                         { "HEAVY BUILD", "Scratches, dotted climbs, siren chugs or falling eighths into a harmonic, the kick with the guitar", r, {}, b },
                         { "LATE-CHANGE CLIMB", "Power chords climbing in sixteenths, each change a sixteenth late, the kick on every one", r, {}, b },
                         { "CLEAN BRIDGE", "Clean and bare: a pair of notes with the top stepping down, held octaves or a pedal, the band coming in late", r, {}, b },
                         { "SLIDING CHORDS", "A four-bar figure: chord and eighths, a lick, a line in quarters, a chord sliding down a half step", r, {}, b },
                         { "GUITARS OUT, THEN BACK", "The guitars drop out and come back for the end, lifting into the next chorus", r, {}, b },
                         { "SLIDE OVER A HELD ROOT", "A palm-muted root rung with a sliding triplet figure on top, in turn with syncopated stabs", r, {}, b },
                         // (0.122.0) The rock songs' bridges (the owner's first 22 MIDI files, shapes only; our names).
                         { "ONE GUITAR RUNS, THE BAND HITS", "One guitar runs on in eighths while the band only hits together, late in the bar, with an empty bar in every four", r, {}, b },
                         { "TWIN TREMOLO RUSH", "Two guitars tremolo-picking a third apart, turning round each bar, the kick and snare together on a gapped sixteenth grid", r, {}, b },
                         { "RING & CHUG SPLIT", "Chugs on a gapped grid with the kick in 3+3+2, then halfway the chords ring whole bars over crash quarters", r, {}, b },
                         { "DRUM BURSTS & PULSE", "No cymbals: kick and snare bursts and bars of sixteenths, a chord rung every two bars over a one-note quarter pulse", r, {}, b },
                         { "LAYERED FLOOR BUILD", "The kick on every eighth and toms closing each bar; the guitars come in by stages and it builds to a snare roll", r, {}, b },
                         { "UPPER-FIFTH CHORDS OVER A MOVING BASS", "Power chords on each chord's third held two bars in eighths while the bass moves under them every bar", r, {}, b },
                         { "CHROMATIC CREEP, NO BACKBEAT", "The low root creeping to its two half steps above, a flick at the bar's end, sparse kicks and no backbeat", r, {}, b },
                         { "CLIMB UNDER A TRILL", "The chords voiced higher bar by bar, the bass walking chromatically into them, the lead trilling two notes", r, {}, b },
                         { "KEYS CARRY THE CHORUS ALONE", "Everyone out but the keys: the chords with their pushes low and a high pedal stepping on top", r, {}, b },
                         // (0.142.0) From the owner's 61 song files (shapes only; our names).
                         { "CLEAN FIGURE, THEN DISTORTED", "A clean figure over the kick alone, then the distorted guitars take the same figure, hats in, a roll into the chorus", r, {}, b },
                         { "TOM OSTINATO, BAND THIN", "No cymbals: two toms in an eighth ostinato, the bass coming in by stages, a high held note over it", r, {}, b },
                         { "TOMS DOUBLE THE PEDAL", "Muted pedal bursts with the toms exactly on them, no kick or cymbals, a slow line falling in later", r, {}, b },
                         { "DOMINANT PEDAL BUILD", "The whole bridge on the key's fifth, building in three stages: quiet, sixteenths, then a carpet and a roll", r, {}, b },
                         { "TREMOLO CLUSTER OVER OPEN CHORDS", "An unbroken high half-step cluster tremolo over open ninth chords, the bass up high, a broken beat", r, {}, b },
                         { "PIANO AND CHOIR ALONE", "Everyone out but the piano's rising quarters and the choir holding the chord, a snare roll back in", r, {}, b },
                         { "TRESILLO BOTH HALVES", "Chords on a 3+3+2 figure in each half bar, the kick on the first half, the snare and a crash on the second", r, {}, b },
                         { "BASS ALONE, DOTTED", "The bass alone in double stops on a dotted hemiola, the drums coming in tribal", r, {}, b },
                         { "RIFF ON THE FOUR, NO BACKBEAT, THEN HOME", "The riff on the key's fourth with the kick and the ride, no snare, then on the tonic with the backbeat", r, {}, b },
                         { "BASS HOLDS THE GRID, THE BAND CARVES IT", "The bass keeps every pair of sixteenths while the band plays only a few of them", r, {}, b },
                         { "DRUMS DROP OUT, THE BAND CARRIES", "Chords in eighths growing every four bars, the drums stopping and the band carrying it alone", r, {}, b },
                         // (0.150.0) From the owner's 54 new song files (round four; shapes only, our names).
                         { "PARALLEL CLASH OVER THE BASS", "The bass alone round its root, then a three-note clash a half step over it on every eighth, over half time", r, {}, b },
                         { "ORCHESTRA ALONE, THEN THE WALL", "Strings and choir alone for the first half, then a wall of root sixteenths with kick pairs in threes", r, {}, b },
                         { "SNARE CARPET OVER THE FLOOR", "The guitars and bass out, a one-note keys loop, the snare on every sixteenth over four on the floor", r, {}, b },
                         { "LONG PULSE BUILD", "The kick on every beat, the snare coming in by stages, a high dyad in eighths over it", r, {}, b },
                         { "PAIRS EVERY THREE UNDER A HELD CHORD", "Low pairs every three sixteenths under a high chord held, a tom fill to end", r, {}, b },
                         { "THE HOOK'S RHYTHM ON LOW CHORDS", "Power chords on the hook's rhythm, on the root and the half step over it, then the chords in eighths", r, {}, b },
                         { "DOUBLED HITS ON ONE AND TWO, THEN HOLD", "Doubled hits on 1 and 2, a hit on the and of 2, then the chord held", r, {}, b },
                         { "BURSTS OF FIVE, LAYERED", "Bursts of five sixteenths, then fours, then a 3+3+3+3+4 strum laid over them", r, {}, b },
                         { "BELL GROOVE UNDER A TWO-CHORD DRONE", "Root, fifth and ninth rung on two chords in turn over a ride bell groove", r, {}, b },
                         { "HIGH CHROMATIC FALL OVER THE CHUG CELL", "The bass alone on a chug cell, then two high notes falling a half step each half bar over it", r, {}, b },
                         { "TRIBAL TOMS, DOTTED OCTAVES", "No snare or cymbals: tribal toms over the kick, root octaves on two figures in turn", r, {}, b },
                         { "UNISON STABS OVER HATS ONLY", "Everyone stabbing root octaves together over only the hats, three hits to end", r, {}, b },
                         { "EIGHTHS WITH AIR AT BOTH ENDS", "Bars in pairs: power chords in eighths, then eighths with air at both ends of the bar", r, {}, b },
                         { "ARPEGGIO UP AN OCTAVE, BASS STEPPING DOWN", "The drums out, an arpeggio an octave up, the bass falling a scale step a bar", r, {}, b },
                         // (0.161.0, round four's versions: All I Need's bridge) the pre-chorus's RISING BASS as a bridge too
                         { "RISING BASS", "Chords held or tremolo picked while the bass climbs a step a bar underneath", RiffFlavour::openChords, {}, SectionType::Band::preChorus },
                         // (0.171.0) Round five (the owner's 12 songs; shapes only, our names).
                         { "PEDAL CELL, FALLING TOP, CHORDS IN THE GAP", "A pedal cell whose top note falls each bar, then high chords rung in the gap it leaves", r, {}, b },
                         { "BASS AND RIDE ALONE, THE GUITAR DRIFTS IN", "The bass's four-bar cell and the ride alone, then single held clashing notes drifting in", r, {}, b },
                         { "LOW HIT, HIGH MAJOR-7TH DYAD, CHROMATIC CLIMB", "Low hits answered by a high dissonant dyad, then power chords climbing by half steps", r, {}, b },
                         { "FLAT-SEVEN OCTAVES, SUS TO MAJOR TOP", "Octave dyads round the flat seven, the top note turning from suspended to major", r, {}, b },
                         { "FLAT-TWO DRIVE TO THE SEVEN", "Eighths on the chord a half step over the root, landing on the flat seven", r, {}, b },
                         { "GUITAR ALONE: A BAR OF LINE, A BAR RUNG", "One guitar alone: a bar of single-note line, then a held figure and a rung chord", r, {}, b },
                         // (0.184.0) Round six (the owner's 25 songs; shapes only, our names).
                         { "BASS ARPEGGIO IN THREES, THE KIT CREEPS IN", "The bass alone on a root, fifth and octave in threes, the kit coming in by stages, a sixteenth guitar line late", r, {}, b },
                         { "ONE HIT, PICKED SINGLE LINE, HATS ONLY", "One hit together, then one guitar picking a line on a pedal over only hats and ride; the band back halfway", r, {}, b },
                         { "STICKS IN CLUSTERS, KICK QUARTERS, NO SNARE", "Side-stick clusters on every beat over a four-on-the-floor kick, a single-note riff, a stab bar every fourth", r, {}, b },
                         { "KICK AND SIDESTICK ON ONE AND THREE, GUITARS OUT", "The guitars out: the kick and a side stick on 1 and 3, root half notes, the keys carrying a line", r, {}, b },
                         { "BASS A STEP UNDER, CLUSTER TREMOLO JOINS", "The bass alone a whole step under the key, then a three-note cluster tremolo over it, stopping on beat 3", r, {}, b },
                         { "HELD CHORDS OVER A SIXTEENTH BASS PEDAL, NO SNARE", "A chord rung each bar over a sixteenth bass pedal, root stabs under it, no snare: the kick, ride and crash pushes", r, {}, b },
                         { "OCTAVES IN 2+1 CELLS OVER SIXTEENTH ROOTS", "Octaves in cells of two and one over the bass's sixteenth roots, crash eighths", r, {}, b },
                         { "RIDE AND BASS SIXTEENTHS UNDER A CLEAN ARPEGGIO", "No kick or snare: the ride and the bass in sixteenths under a clean arpeggio and a high held note, the groove back later", r, {}, b },
                         // (0.197.0) Round seven (the owner's 70 songs; shapes only, our names): three led by the ACOUSTIC lane
                         // (applying one switches it on), then six electric.
                         { "DOWN TO THE ACOUSTIC", "The band out: an acoustic alone, then hats and a shaker join, the last bar one chord rung", r, {}, b },
                         { "HIGH ARPEGGIO OVER A HELD STRUM", "The tonic strummed once every four bars under a high picked figure, then the acoustic's tied strum alone; no drums", r, {}, b },
                         { "PICKED UNISON ARPEGGIO, DRUMS OUT", "Two acoustics in unison: the bass note held on 1, then five eighths of chord tones over it; the drums out", r, {}, b },
                         { "KIT-LED BRIDGE, TWO-NOTE STABS", "The kit carries it: four on the floor and open hats, no snare, toms from halfway, then a backbeat and a roll; two-note stabs every other bar", r, {}, b },
                         { "FIXED HIGH NOTE OVER A WALKING LOW NOTE", "The key's note high on every eighth over the guitar's own low note walking the chords; the drums build in thirds", r, {}, b },
                         { "DISPLACED HALF-TIME BACKBEAT, CHROMATIC CLIMB", "A chord held a bar over the snare on 2-and and 4-and, then a unison figure climbing a half step a bar", r, {}, b },
                         { "TOM CARPET, SNARE ON THE OFF-BEATS", "No kick or backbeat: floor toms in groups of three, the snare and a crash off the beat, high tremolo triads over them", r, {}, b },
                         { "REPEATED-NOTE LINE IN 3+3+2", "A line of repeated notes in groups of 3, 3 and 2 eighths stepping through the chords, answered, over power-chord eighths", r, {}, b },
                         { "CHORDS UNDER A HELD HIGH THIRD", "High power chords on 1, 3 and the a of 4, then 2, 3 and 4, the chord's third held high a bar over them; half time on the ride", r, {}, b },
                         // (0.215.0) Round eight (the owner's 67 songs; shapes only, our names).
                         { "THREE-BAR DOTTED CYCLE UNDER A HIGH PEDAL", "A high root-and-fourth pedal in eighths over a three-bar cycle of the bass and the kick and crash every six sixteenths", r, {}, b },
                         { "HELD THIRDS CLUSTER, KICK AND HATS BUILD", "The key's minor and major third rung together for bars at a time over the kick and hats, the snare from halfway", r, {}, b },
                         { "SNARE ON TWO AND THREE, BASS ON ONE AND FOUR", "The snare on 2 and 3, the bass only on 1 and on 4 a half step under the next root, high root eighths, a held note from halfway", r, {}, b },
                         { "DOTTED CRASHES, CRASHES ON THE ANDS, A SNARE ROLL BAR", "Three-bar cycles of cymbals on the dotted quarters, then the ands, then a snare roll bar, over root and octave eighths", r, {}, b },
                         { "HATS ALONE, BASS PUSHES ON FOUR, TOM BUILD", "Open and pedal hats alone, the bass's one note on 4 held over the bar, a high line, then a kick-and-floor-tom build", r, {}, b },
                         { "BASS, HATS AND TOMS, THEN THE GUITAR AND FLOOR TOM", "The guitars out over the bass, hats and toms, then power-chord eighths with the floor tom on every eighth", r, {}, b },
                         { "HIGH DYAD EIGHTHS OVER SOFT TOM-AND-SNARE EIGHTHS", "A high dyad in eighths alone over soft snare and tom eighths, the bass only in a pickup, a build to end", r, {}, b },
                         { "BROKEN FOUR-BAR BEAT UNDER STEADY EIGHTHS", "Steady power-chord eighths over a four-bar broken beat, two eighths of bass a bar, the last two bars held", r, {}, b },
                         { "WHOLE-BAR CHORDS IN THE FLAT KEY, CHROMATIC SLIDE BACK", "Major chords borrowed from the minor key a bar each, then a single-note slide down into the key's fifth", r, {}, b },
                         { "BASS NEIGHBOUR SIXTEENTHS UNDER LATE DYADS", "The bass in sixteenths round the root and its flat seven, high dyads late in each bar, soft kick and snare under the ride", r, {}, b },
                         { "QUARTER STABS OVER A HELD BASS, KICK 1, 2-A, 3, 3-AND", "Full chords short on every quarter over the bass's held notes, the kick on 1, the a of 2, 3 and its and", r, {}, b },
                         { "RISING FIFTHS ON 1, 1-A, 2-AND, BAND OUT", "The band out: low fifths on 1, the a of 1 and the and of 2 rising up the key, the kick and an open hat with them, the kit back after four bars", r, {}, b },
                         // (0.236.0) Round nine (the owner's 17 industrial songs; shapes only, our names).
                         { "LOOP ALONE, THEN THE KEYS, THEN THE BASS", "A drum loop that never fills plays alone, the keys come in after a quarter, the bass from halfway, a guitar chord only at the end", r, {}, b },
                         // (0.242.0) Round ten (the owner's 56 songs; shapes only, our names).
                         { "QUIET BRIDGE, THEN A SNARE-ON-FOUR REBUILD", "Soft clean dyads with the bass and drums out, then the kick back with the snare only on 4, then the backbeat and a snare fill", r, {}, b },
                         { "UNISON PICKUPS INTO EACH DOWNBEAT", "The guitars and the bass in unison on a four-note pickup into each bar, then held, brass answering, a crash on 1, 2 and 3 to end", r, {}, b },
                         { "TWO-CHORD VAMP, OCTAVE BASS", "The bass carries a vamp in octaves on a syncopated figure, the guitar only stabbing on 4, a snare pickup every other bar", r, {}, b },
                         { "BOLERO CRESCENDO", "No backbeat: a dotted ostinato on the guitar and bass, floor tom and tambourine on its rhythm, the keys joining, everything louder bar by bar, up a fourth to end", r, {}, b },
                         { "TONIC PEDAL, ONE CHORD HELD", "The key's root on the bass's eighths and its chord held on the keys whatever the chords, one long guitar note every four bars, a snare build to end", r, {}, b },
                         { "HITS BAR, EIGHTHS BAR OVER A PEDAL", "Two-bar cycles of power-chord hits on 1, 3, 4 and its and, then a bar of eighths, over the key's root held on the bass", r, {}, b },
                         // (0.255.0) Round eleven (the owner's 61 more songs; shapes only, our names).
                         { "HELD CLUSTERS, RIDE ROLLS ONLY", "Three-note close clusters held a bar or two, no kick or snare, only ride rolls swelling in sixteenths", r, {}, b },
                         { "RUNG SEVENTHS, SNARE ON ONE ONLY", "A seventh chord struck once and rung two bars, an arpeggio up in the fourth bar, the snare on 1 only and the kick on 3 and 4-and", r, {}, b },
                         { "DOTTED SINGLE NOTES OVER THE ARPEGGIO", "An acoustic's ringing sixteenth arpeggio, high single chord tones over it on a dotted quarter then quarters", r, {}, b },
                         { "HIGH AND LOW TRIADS IN SIXTEENTHS", "The chord's high triad and low triad in turn in sixteenths, one high then two low, the kick on the quarters and no snare", r, {}, b },
                         { "QUARTER CHORDS ROCKING BY HALF STEPS", "Power chords on the quarters rocking a half and a whole step round the root, the snare on every beat and the kick between", r, {}, b },
                         { "ROOT, FIFTH, FOURTH EIGHTH CELL, HALF TIME", "An eighth cell of root, fifth and fourth with a gap, a strummed chord rung every other bar, a half-time beat", r, {}, b },
                         { "3+3+2 CHUG UNDER A FALLING OCTAVE LINE", "The root and the flat two on a 3+3+2 kick, a second guitar's octave chords falling a half step a bar from halfway", r, {}, b },
                         { "OPEN ADD-NINE ARPEGGIO, DOTTED CRASHES", "Open add-nine shapes picked in eighths, a chord a bar, crashes on 1, 2-and and 4", r, {}, b },
                         { "NO DOWNBEAT, SNARE RUN INTO FOUR", "Octave pairs falling a step every three sixteenths, the kick only on 2 and 3, a snare run into beat 4", r, {}, b },
                         { "BASS WALK, THEN TOMS, THE KIT, A TREMOLO WALL", "Four stages: the bass alone walking a two-chord pair, then floor toms, then the kick and picked dyads, then a tremolo wall", r, {}, b },
                         { "CLEAN RIFF, KICK EVERY THREE BEATS", "The chords picked quietly over a kick every three beats across the bar lines, quarter hats, no snare until a hit at the end", r, {}, b },
                         { "PIANO ROCKING, A UNISON CLIMB IN EACH BAR'S SECOND HALF", "Piano rocking the low root and the chord, the bass and strings holding the root then climbing into the next chord", r, {}, b },
                         { "BASS RIFF OVER KICK QUARTERS, THEN TOMS, THEN THE ROLL", "A walking bass riff alone over kick quarters, then toms under it, then a snare roll building into the next section", r, {}, b },
                         { "RIDE GALLOP ALONE OVER QUARTER CHORDS", "No kick or snare, the ride in a gallop over quarter power chords stepping down two bars a chord, long held tones above", r, {}, b },
                         { "THREE PUSHED HITS, A BAR OF RIDE", "The band on three pushed hits (1, 2-and, 4-and) with the kick and crash, then a bar of only the ride", r, {}, b },
                         { "CLEAN EIGHTH ARPEGGIO, SNARE ON TWO, THREE-AND, FOUR, FOUR-AND", "A clean root, fifth and octave in eighths over a kick on 1, 1-and, 2-and and 3 and a snare on 2, 3-and, 4 and 4-and", r, {}, b },
                         { "SHARP-FOUR ARPEGGIO, A HELD CHORD BAR", "A bar of an arpeggio falling from the raised fourth to the root, then the tonic chord held a bar, over the ride", r, {}, b },
                         { "HELD POWER CHORD, OCTAVE PICKUP INTO EACH BAR", "A power chord held each bar, an octave pair on the last sixteenths into the next, root eighths under", r, {}, b },
                         { "KIT IN EIGHTHS, THEN CRASH HITS AND TOM BARS", "Kick, snare and floor tom together on every eighth, then pairs of a crash-hit bar and a tom bar, the bass walking into the hits", r, {}, b },
                         { "SNARE ON TWO ONLY, TOM PAIR ON THREE-AND AND FOUR", "The snare on 2 only, a floor tom pair on 3-and and 4, the band pushing each change in on the and of 4", r, {}, b },
                         { "EVERYTHING ON THREE-AND AND FOUR-AND", "The kick, the bass and the strings only on 3-and and 4-and, the snare on 2, sixteenth hats", r, {}, b },
                         { "A NOTE CLIMBING A STEP A BEAT OVER A HELD OCTAVE", "One guitar holding the key's fifth in octaves, a second climbing a scale step every beat in sixteenths", r, {}, b },
                         // (0.266.0) Round twelve (the owner's ten more songs; shapes only, our names).
                         { "ROOT IN THREES AND A REST UNDER A STRING LINE", "The low root in sixteenths, three and a rest, under string dyads on a 3+3+2 line, half time with crash quarters", r, {}, b },
                         { "TWIN MELODY, THE BASS DOUBLING, A CHORD HELD", "Twin leads a third apart pushing into each half bar, the bass doubling the lower voice, the key's chord held under", r, {}, b },
                         { "HALF TIME, TWO CHORDS, PIANO ROCKING OVER", "Power chords in halves and then quarters over half time, a piano rocking a moving top over a held root", r, {}, b },
                         // (0.293.0) Round thirteen (the owner's songs; shapes only, our names).
                         { "LATE HITS GROW A HALF-STEP PICKUP", "The whole band hitting only on 3, 3-a, 4-e and 4-and, then a half-step pickup from the e of 1 with a busy ride groove under it", r, {}, b },
                         { "FIFTEEN-EIGHTH CELL ROLLING OVER THE BAR LINES", "A cell of held power chords fifteen eighths long looped in four so it starts somewhere new each time, crash and china quarters keeping the bar", r, {}, b },
                         { "ROOT ON ONE, A FALLING HALF STEP ABOVE, RIDE ONLY", "Almost empty: a low root on 1, two high notes falling a half step on 2 and 2-and, only a ride and a kick with a crash, a busier ride in the second half", r, {}, b },
                         { "ROOT ON ONE, A FOURTH STAB ON THREE-AND, BONGOS UNDER", "Two guitar notes a bar, the low root on 1 and a fourth dyad on 3-and, over a busy, quiet funk kit with bongos; the bass runs into every fourth bar", r, {}, b },
                         { "LOW PEDAL QUARTERS, KICK AND TOMS RUN FROM TWO-A", "No backbeat: kick and toms in unison sixteenths from 2-a to 4 and a cymbal on 4-and, under a low root in quarters with a top note changing each bar", r, {}, b },
                         { "KICK EIGHTHS, SNARE PAIR ON THREE, TOM PAIR NEXT BAR", "The kick on every eighth with no hats, a snare pair on 3 and 3-and, then the toms on the same pair, power chords in eighths a chord for two bars", r, {}, b },
                         { "ONE AND TWO-AND, A RUN-IN EACH BAR", "Chords struck on 1 and the and of 2 and held, the low guitar running three sixteenths up into every bar line", r, {}, b },
                         { "THREE ON, THREE OFF BURSTS", "A muted low root in bursts of three sixteenths with three-sixteenth holes, every second bar cut off after beat 2, over a half-time kit", r, {}, b },
                         { "HALF-NOTE CHORDS OVER A PICKED EIGHTH LINE", "One guitar striking the chord on 1 and 3, another picking steady eighths through it, root eighths under, the ride and pedal hat on the eighths together", r, {}, b },
                         { "BASS TO ONE NOTE EVERY TWO BARS, TOMS ON THREE", "The bass down to one low root every two bars under a high one-note quarter pulse, the kit turning to kick and toms in the middle of the bar", r, {}, b },
                         { "BASS DRONE UNDER A FLAT-TWO CHUG, SNARE ON THREE", "Three stages: one low chord a bar with open hats, then a root and flat-two chug over one held bass root and a half-time snare, then chords rung under crash quarters", r, {}, b },
                         { "CRASHED 3+3 BAR, SINGLE-NOTE ANSWER BAR", "A two-bar turn: full chords in threes with crashes on 1, 1-a and 2-and and the snare only on 4, answered by a bar of single notes with the snare off the beat", r, {}, b },
                         { "HATS ALONE ON THE DOTTED QUARTERS, THEN THE KICK STORM", "Hats alone on the dotted quarters over one low note a bar, then a double-kick figure under the riff's first half, then the backbeat back", r, {}, b },
                         { "RIDE FIGURE OVER ONE NOTE, NO BACKBEAT", "No snare: one ride figure with a china on 1-and, a kick and crash every third bar, a guitar picking one low note in eighths, a snare build to end", r, {}, b },
                         { "TWO OFF-BEAT STABS, A BAR OF AIR, THEN THE BASS", "One guitar playing two short chords on 1-and and 2-and, then nothing for a bar; halfway the bass comes in with a busy eighth riff", r, {}, b },
                         { "TWO STABS AND A GAP, SIXTEENTHS FILL THE GAP LATER", "Pairs of stabs on each half of the bar, the next bar only the first group and a gap; from halfway the gap fills with sixteenths", r, {}, b },
                         { "BACK-HALF SURGE, THEN THE WHOLE BAR", "A build: a chord rung on 1 and seven sixteenths surging through the back half with the kick and crash, growing to the whole bar and stopping halfway into a tom roll", r, {}, b },
                         { "BAND OUT, A SNARE BUILD, HIGH DYADS IN HALF NOTES", "Root eighths with the kit mostly out, a snare build, then half time, a high two-note shape climbing in half notes and a high note in quarters to end", r, {}, b },
                         { "BURSTS OF SIX, TOMS IN THE GAPS", "Guitars and bass in two six-sixteenth bursts a bar, the kick with them, the toms answering and the crashes on a 3+3+2 of the bursts", r, {}, b },
                         { "DOTTED BAR, OFF-BEAT BAR", "Three chords a dotted quarter apart with the crash, then a bar of chords on the off-beats with the kick, root eighths under both", r, {}, b },
                         { "SHUFFLE, NO KICK, CYMBALS ON THE SHUFFLE", "A shuffle with the kick gone: the snare on 2 and 4, a crash on the shuffle's notes, two high open chords strummed in turn; the kick back in the last bar", r, {}, b },
                         { "KICK ON ONE, STRINGS ON THE OFF-BEATS", "The band down to a kick on 1, a hat and shaker on 2 and 4, a held low bass and short string chords on the off-beats, the guitars out", r, {}, b },
                         { "BAND HOLDS, BASS STABS UP HIGH, SIXTEENTH HATS", "The guitars holding one soft chord a bar, the bass stabbing two high notes a dotted eighth apart, sixteenth hats, the last two bars building in threes", r, {}, b },
                         { "NINE-BEAT RIFF OVER FOUR-FOUR", "Bass and guitar in unison on one slow riff nine beats long, so over four it starts a beat later each time, a plain beat under it", r, {}, b },
                         { "SWAY TO THE FLAT SIX OVER A SIXTEENTH DRONE", "One chord a bar swaying between the section's chord and the same chord with its fifth raised a half step, over one note in sixteenths and a sparse kit", r, {}, b },
                         // (0.303.0) Round fourteen (the owner's 29 songs; shapes only, our names).
                         { "THREE CHORDS ACROSS THE BAR, A RUNG BAR, TWO TREMOLO BARS", "Four bars round: three chords as half-note triplets, the last rung through a bar, then two bars of high tremolo", r, {}, b },
                         { "OCTAVE QUARTERS, THEN SIXTEENTHS CLIMBING BY HALF STEPS", "Low single notes: a bar of quarters leaping from the octave, then sixteenths climbing by half steps in fours, half time under it", r, {}, b },
                         { "LEAPING EIGHTH LINE UNDER A ONE-NOTE TREMOLO", "An eighth line leaping round the root under a high one-note tremolo that falls every other bar, the kit building over four bars", r, {}, b },
                         { "TREMOLO SWITCHING BETWEEN TWO NOTES IN SIXES AND FOURS", "Sixteenths switching between the root and the fourth in groups of six and four, a second guitar's chord held over, whole-note bass", r, {}, b },
                         { "GUITARS OUT: CLEAN HIGH EIGHTHS, BASS PUSHED IN EACH BAR, TOM GROOVE", "The heavy guitars out: one clean high note in eighths, the bass pushed into each bar on 4-and, a tom groove", r, {}, b },
                         { "OCTAVE GALLOP WITH A HALF-STEP RUB, THE INTERVAL WIDENING", "A gallop on the root pedal, the top note rubbing a half step above the octave, the interval widening over the section", r, {}, b },
                         { "THE BAND CRASHES IN: UNISON CHORDS WITH A PICKUP UNDER, KEYS FALLING BY QUARTERS", "Guitar and bass in unison on a two-bar figure with a pickup a fourth under, a twin line falling from the seventh, keys falling by quarters", r, {}, b },
                         { "TWO HITS, A FOUR-AND PUSH, THEN EIGHTHS", "A two-bar cell: hits on 1, 1-and and 4 and the next chord pushed on 4-and, then eighths of it; the last two bars straight eighths", r, {}, b },
                         { "HIGH ROOT, FIFTH, LOW ROOT CASCADE OVER SWELLING DYAD EIGHTHS", "A lead cascading round the high root, the fifth and the root an octave down over dyad eighths that swell across each bar", r, {}, b },
                         { "FOUR ON THE FLOOR, OPEN HAT ON THE BEAT, CLOSED HATS BETWEEN", "A build with no snare: four on the floor, open hats on the beats and closed between, muted dyad eighths, the key's third in eighths over", r, {}, b },
                         { "OCTAVE STRINGS ROCKING ROOT AND FIFTH, A LOW DIP EVERY THIRD", "A twelve-eight feel in 4/4: strings in octaves rocking root and fifth on the triplet grid over the chord rung twice a bar", r, {}, b },
                         { "HAT PAIRS, OPEN HATS ON THE ANDS, NO KICK OR SNARE, RISING ARPEGGIO", "No kick or snare: hat pairs with open hats on the ands, a clean arpeggio ringing up two octaves and back, a soft pad", r, {}, b },
                         creep, open, droning };
            }
            case 4:
            {
                // (0.109.0) A breakdown's own types first (the owner's songs, shapes only; our names), then the old two.
                const auto d = SectionType::Band::breakdown;
                const auto r = RiffFlavour::chugs;
                return { { "CHROMATIC CRAWL", "Low power chords in quarters creeping inside a minor third, harmonics ringing in the gaps, the snare once in two bars", r, {}, d },
                         { "HIT & HOLD, THEN CARPET", "A stab and a held chord over half time, then muted eighths over a double-kick carpet", r, {}, d },
                         { "CHUG & SQUEAL", "Half-time chugs answered by a high clashing chord held over them", r, {}, d },
                         { "DOTTED TRITONE PUSH", "Dead-string scratches building, then power chords in a dotted push climbing to the tritone", r, {}, d },
                         { "TRIPLET CLUSTER", "A low clashing cluster in triplet groups with gaps, widening at the end as if slowing down", r, {}, d },
                         { "GAPPED SIXTEENTHS", "One muted chord in sixteenths carved by its gaps, or a chug stream stabbed with dark chords", r, {}, d },
                         { "THREES & TWOS", "Stabs and chugs grouped in threes and twos, the kick and china locked to them", r, {}, d },
                         { "CALL & CHUG", "A bar of bent single notes or high octaves, answered by a bar of chugs", r, {}, d },
                         { "HALF-TIME OPEN CHORDS", "Wide open chords on a sparse half-time rhythm, a melody over them, a build at the end", r, {}, d },
                         { "OFF-BEAT GALLOPS", "Single-note gallops coming in after the downbeat in bursts, a pinch squeal in a gap", r, {}, d },
                         // (0.122.0) The rock songs' breakdowns (the owner's first 22 MIDI files, shapes only; our names).
                         { "ONE BAR OF CHUGS, THREE OF AIR", "A bar of sixteenth chugs, a bar of two hits, two bars of air with only the ride keeping time", r, {}, d },
                         { "CHUGS UNDER SPARSE HITS", "Unbroken low eighths with their half-step neighbours under one or two big drum hits a bar, building at the end", r, {}, d },
                         { "DOUBLE-HIT UNISON RIFF", "The guitars and bass in unison: double hits, held notes and sixteenth runs, the kick on every double hit", r, {}, d },
                         { "ARPEGGIO, THEN THE RIFF UNDER IT", "The drums and guitars out under a keys arpeggio, then the riff and the band come back under it halfway", r, {}, d },
                         // (0.142.0) From the owner's 61 song files (shapes only; our names).
                         { "FOUR ON THE FLOOR, NO SNARE", "The kick on every beat and no snare, the guitars nearly out, the bass's 3+3+2, a build with open hats and a roll", r, {}, d },
                         { "OCTAVE PUMP WALL", "The root and its octave pumped in eighths, the kick on every eighth, the snare and a crash on every beat", r, {}, d },
                         { "BASS RIFF ALONE, GHOST GROOVE JOINS", "The bass alone on a 3+3+2 riff, a ghost-note groove without a backbeat joining, high pings on 3", r, {}, d },
                         { "SEVEN-BEAT RIFF ACROSS THE BAR", "A riff seven beats long running across the 4/4 bar lines over a steady backbeat", r, {}, d },
                         { "KEYS ALONE, THEN RINGING HITS", "The keys alone, then chords rung two bars each over half time, a 3+3+2 pickup to end", r, {}, d },
                         // (0.150.0) From the owner's 54 new song files (round four; shapes only, our names).
                         { "HALF-BAR CHUGS, HALF STEP EVERY FOURTH", "Low chugs in the first half bar, every fourth bar a half step up, the kick doubling them", r, {}, d },
                         { "PAIR STABS, THEN THE THREES", "Pair stabs on 1 and 3, then tremolo chords with the snare and kick in threes against each other", r, {}, d },
                         { "QUIET FALLING CELL OVER A LAMENT BASS", "The drums out: a quiet three-note cell falling a step a bar over a lament bass", r, {}, d },
                         { "HIGH NOTE TREMOLO OVER A HALF-TIME CHUG", "A low unison chug over half time, a high ninth tremolo-picked over it", r, {}, d },
                         // (0.184.0) Round six (the owner's 25 songs; shapes only, our names).
                         { "EIGHTH CHORDS WALKING THE HALF STEPS", "Power chords on the eighths with the bass, walking the root, its minor third, the half step over it and the flat fifth", r, {}, d },
                         { "FIVE-SIXTEENTH BURSTS UNDER A PICKED ARPEGGIO", "Bursts of five sixteenths with the bass and the kick under a picked high arpeggio, the snare on every beat", r, {}, d },
                         { "HALF-STEP FALL OVER THE OPEN ROOT", "Sixteenths a beat at a time: a chord, the same a half step down, the open root twice; a second guitar doubling", r, {}, d },
                         // (0.197.0) Round seven (the owner's 70 songs; shapes only, our names): one led by the ACOUSTIC lane
                         // (applying it switches it on), then four electric.
                         { "ONE ACOUSTIC ALONE", "Everyone out but one acoustic's tied strum, the kit down to a kick and tom with a snare and clap on 3", r, {}, d },
                         { "HELD HIT, UNISON SIXTEENTH PICKUP", "Every lane on one hit held three beats, then four sixteenths together on 4; then a stream of sixteenths and one last hit", r, {}, d },
                         { "THE BAND ANSWERS ON THE LAST EIGHTH", "The guitar's riff alone, the band answering together on the last eighths of every other bar", r, {}, d },
                         { "TOMS, SIDESTICK AND CLAPS", "The guitars and bass out: kick, snare flams, tom sixteenths, a side stick and claps, then muted chugs come back halfway", r, {}, d },
                         { "WIDE CHORD RUNG OVER THE CHUG", "The chug goes on while a second guitar rings a wide open chord on the first bar of every four", r, {}, d },
                         // (0.215.0) Round eight (the owner's 67 songs; shapes only, our names).
                         { "UNISON CHROMATIC LINE, A BAR OF ROOT TREMOLO", "A chromatic eighth line with the bass, then a bar of the root in sixteenths, open hat eighths with no backbeat", r, {}, d },
                         { "ONE HIT ON ONE-AND, EVERY OTHER BAR", "One chord on the and of 1, then silence and a silent bar, the kick and a crash with the hits, a walk up to the root to end", r, {}, d },
                         // (0.236.0) Round nine (the owner's 17 industrial songs; shapes only, our names).
                         { "DRONE AND HALF-STEP CALL OVER THE MACHINE", "A chord held two bars under a high half-step call, a drone in the keys and the bass, over a machine beat that never fills", r, {}, d },
                         { "HALF-STEP TICK OVER A LONE KICK", "Muted quarters on 2, 3 and 4 ticking between the root and the half step above, a lone kick every other bar under ride eighths", r, {}, d },
                         { "KEYS OVER THE MACHINE PULSE", "The bass on every sixteenth and a kick-and-clap machine pulse, a synth chord or arpeggio over it, the guitar out", r, {}, d },
                         { "STABS EVERY OTHER BAR OVER A CLICK", "Short stabs on 1 and its and every other bar with the bass and a kick, nothing between but a click", r, {}, d },
                         { "BASS PULSE UNDER HELD CHORDS, DRUMS OUT", "The drums out: the bass pulsing even eighths under chords held two bars", r, {}, d },
                         { "STOMP ALONE, THEN THE PULSE", "A stomp beat alone with claps, then the guitar's and the bass's muted eighths from halfway", r, {}, d },
                         // (0.242.0) Round ten (the owner's 56 songs; shapes only, our names).
                         { "DRUMS AND VOICES BREAKDOWN", "The band out but one chord: the groove alone for the voices, with claps or the floor tom on the beats", r, {}, d },
                         { "SUNG CHORUS OVER TOMS", "Toms alone under the voices, then the kit with a cowbell on 2 and 4 and the bass returning, a bar of snare sixteenths to end", r, {}, d },
                         { "HIT, THEN THE HOOK ALONE", "The band hits a chord and holds it a bar, then the keys' hook alone over silence", r, {}, d },
                         // (0.256.0) Round eleven (the owner's 61 more songs; shapes only, our names).
                         { "SNARE PAIRS ON THE HALF-STEP CELL", "The low root and the half step above in cells of three sixteenths, the snare in pairs every six sixteenths and the kick in the gaps", r, {}, d },
                         { "UNISON STAB BAR, BLAST BAR, IN TURN", "A bar of unison stabs with kick, crash and china on them, then a bar of the same chords as sixteenth singles over a blast", r, {}, d },
                         { "ONE CHORD RUNG FOUR BARS, SYNCOPATED HALF TIME", "One power chord struck and rung four bars, the bass pushing round the root and the flat three, a syncopated half-time kick", r, {}, d },
                         { "KICK ONE BAR, SNARE THE NEXT, CRASH QUARTERS", "Quarter power chords all through, the kick on 1 one bar and the snare on 1 the next, a crash on every quarter", r, {}, d },
                         { "DOTTED SNARE OVER SIXTEENTH KICKS", "Sixteenth kicks under a snare on 1, 2-and and 4, the guitar and bass tremolo on the root with the flat seven, a stutter cell every fourth pair of bars", r, {}, d },
                         { "FOUR CHUGS, THEN SIX BEATS RUNG", "Two-bar cells: four chugs with kick and crash, then the power chord rung for six beats over kick quarters", r, {}, d },
                         { "TOMS AND KICK ON THE HITS, NO CYMBALS", "Muted power-chord hits on 1, 2-a, 3 and 3-and, the kick and floor tom on exactly them, no snare and no cymbals", r, {}, d },
                         { "BAND HITS ON SNARE AND CRASH, NO KICK", "Every lane hitting together in a two-bar figure, the drums only snare and crash on the hits, no kick", r, {}, d },
                         { "DRUMS OUT, DOTTED SYNTH BASS AND A HIGH THIRD", "The drums out at first: a dotted octave bass riff and a high root and third on the keys, the chug and four on the floor from halfway", r, {}, d },
                         { "SYNCOPATED CHUG, GHOST SNARES", "Held power chords one bar, root chugs from 1-and the next, a syncopated kick and the snare on 3 with ghost notes", r, {}, d },
                         { "FOUR-SIXTEENTH BURST ON ONE, THEN SILENCE", "Four sixteenths on the root and a chord on 2, then the bar left silent, pushed chords into the next every fourth bar", r, {}, d },
                         { "HOOK OVER HELD ROOTS, KICK ON ONE AND FOUR-AND", "The root on 1 and the fifth on 4-and held under a hook on the keys, the kick on 1 and 4-and, open hats, the backbeat in the second half", r, {}, d },
                         // (0.266.0) Round twelve (the owner's ten more songs; shapes only, our names).
                         { "DOUBLE KICK UNDER A SLIDING PEDAL RIFF", "Eighth power chords sliding down a half step from the octave with the muted pedal between, double kick, scattered snare and crash hits", r, {}, d },
                         { "RING, RIDE, BURST IN THREE-BAR TURNS", "A chord rung and the ride, a bar of ride alone, then a burst of root sixteenths with kick and toms", r, {}, d },
                         // (0.294.0) Round thirteen (the owner's songs; shapes only, our names).
                         { "BONGOS AND TOMS, NO SNARE, UNDER A LOW PEDAL", "A low muted pedal with a hole on 2 over a tribal kit: kick, toms and bongos, no snare and hardly a cymbal", r, {}, d },
                         { "RUNG BARS, TWO LATE STRUMS, SIDESTICK ON TWO", "The band down to one acoustic: a chord rung three beats, then two quick strums pushing into the next, a sidestick on 2", r, {}, d },
                         { "EMPTY FRONT HALF, UNISON STUTTER IN THE BACK", "The first half of each bar empty but a kick and the china, the whole band stuttering six sixteenths over 3 and 4", r, {}, d },
                         { "BASS RIFF, HIGH NOTES ON TWO, THREE AND FOUR", "The guitar out: an eighth bass riff alone, high single chord tones answering on 2, 3 and 4 every other bar", r, {}, d },
                         { "TWO ON ONE, ONE ON TWO, THEN SILENCE", "The band hits the first two sixteenths and beat 2, then silence with quarter hats; the chugs and the kick fill the silence later, a snare roll to end", r, {}, d },
                         { "FOUR FROM ONE-A, THREE FROM FOUR, BELL SIXTEENTHS", "Two short unison bursts with the kick, from the a of 1 and from 4, over ride bell sixteenths, a soft chord answering on 4", r, {}, d },
                         { "PEDAL HAT EIGHTHS ALONE, A LONE KICK EVERY OTHER BAR", "A long quiet middle: the pedal hat in eighths, a lone kick every other bar, sparse chords rung two bars", r, {}, d },
                         { "BASS RIFF UNDER HAT SIXTEENTHS, CHINA ANSWERS", "The guitars out: the bass alone on the root and flat two under closed-hat sixteenths, china pairs in the holes", r, {}, d },
                         { "A CHORD EVERY TWO BARS OVER THE FLOOR", "Kick quarters and no backbeat, a chord struck every second bar and rung, a three-note low synth cell keeping time", r, {}, d },
                         { "BASS ON TWO AND FOUR UNDER HIGH QUARTERS", "High chords on every quarter, the bass only on 2 and 4, the kick on 1 and the snare on 3: nothing doubled", r, {}, d },
                         { "TWO-BAR CLUSTER RIFF, CRASH ON ONE AND THREE", "A dense chromatic cluster riff over two bars, the second leaving 1 empty, a crash on 1 and 3 every bar", r, {}, d },
                         { "THREE DOTTED STABS, THEN SPACE", "Three stabs a dotted eighth apart and three beats of nothing, a broken answer every other bar, toms in the gaps", r, {}, d },
                         // (0.303.0) Round fourteen (the owner's 29 songs; shapes only, our names).
                         { "KIT AND PERCUSSION ALONE, THEN THE GUITARS ANSWER", "The kit and low toms alone on one figure for half the section, then the guitars and bass answer in its gaps", r, {}, d },
                         { "BASS ALONE, A THREE-BAR ROOT-AND-FOURTH CYCLE", "The bass alone, loud, on a three-bar cycle of the low root and its fourth", r, {}, d },
                         { "THE BAND DROPS TO THE STRING SEESAW", "Everything drops out but strings seesawing in sixteenths between the chord's fifth and third, louder from halfway", r, {}, d },
                         { "CLEAN ARPEGGIO OVER BASS EIGHTHS, DRUMS OUT", "A clean arpeggio ringing over a held root, the bass in eighths walking down every other bar, no drums", r, {}, d },
                         heavy, staccato };
            }
            case 5:
            {
                // (0.111.0) An outro's own types first (the owner's songs, shapes only; our names), then the old two.
                const auto b = SectionType::Band::bookend;
                const auto r = RiffFlavour::openChords;
                return { { "INTRO RETURNS, LAST CHORD RINGS", "The opening riff back, then the last chord rung out", r, {}, b },
                         { "WINDING DOWN", "The hits thinning out (beats, halves, whole notes) to the last chord held", r, {}, b },
                         { "DEAD STOP", "The riff to the end, cut off on beat 3 of the last bar with nothing left ringing", r, {}, b },
                         { "STABS, THEN RING", "Two stabs a bar (or pushed chords), then the last chord rung out", r, {}, b },
                         { "FILL AND FINAL HIT", "The riff, a fill down the toms, one big final hit", r, {}, b },
                         { "HOOK ALONE TO THE END", "The band stops on a hit, a clean arpeggio or keys hook alone to one held note", r, {}, b },
                         { "SPEEDING HITS", "One chord hit in half notes, quarters, then eighths, then a stop", r, {}, b },
                         { "SPACED STABS", "Four chugs into a hit on 1, then three beats of silence, over and over", r, {}, b },
                         { "TRIPLE STAB STOP", "The drive to the last bar: three sixteenths on the key's chord, then silence", r, {}, b },
                         { "FALLING OCTAVE PEDAL", "The riff under octaves on every eighth, a step lower every four bars, three stabs to end", r, {}, b },   // (0.117.0)
                         // (0.124.0) From the owner's rock songs (shapes only; our names).
                         { "EVERY OTHER BAR EMPTY", "The chorus thinned: a chord a bar and a bar of space in turn, a high arpeggio over it, the last chord held", r, {}, b },
                         { "SINGLE-NOTE BAR, CHORD BAR", "A bar of low single notes, then a bar of power chords, in turn over half time with crash quarters", r, {}, b },
                         // (0.143.0) From the owner's 61 song files (shapes only; our names).
                         { "UNISON LINE TO THE END", "A single-note line on every eighth answered by held chords, power chords to end on one held", r, {}, b },
                         { "DOTTED-EIGHTH HIT CHAIN", "The band hits on the one, then every three sixteenths across the bar lines, the last chord held", r, {}, b },
                         { "UNISON CLIMB TO THE END", "Everyone climbing in sixteenths a step a beat, the kick filling in to every sixteenth, a hit to end", r, {}, b },
                         { "THREE DOTTED PUSHES, THEN RING", "Chords in eighths, then three pushes on 1, the a of 1 and the and of 2, the last chord rung", r, {}, b },
                         { "HITS AT BOTH ENDS", "The band only on 1, 1-and, 4 and 4-and, the last bar one hit", r, {}, b },
                         { "CHANT OVER A PEDAL BURST", "A low pedal burst a bar, a choir climbing a note a bar over it, crashes on the dotted eighths to end", r, {}, b },
                         { "BAND DROPS TO PADS AND PIANO", "The band stops on a splash, the key's note held, then strings pulsing and high piano to the end", r, {}, b },
                         { "TOM WALL UNDER THE LAST CHORD", "The riff, then the last chord held over the kick and floor tom on every sixteenth", r, {}, b },
                         // (0.151.0) From the owner's 54 new song files (round four; shapes only, our names).
                         { "BURSTS OFF THE BEAT TO THE END", "Bursts of five sixteenths off the beat with octave stabs between them, ending on one burst held", r, {}, b },
                         { "BASS RIFF ALONE TO THE END", "The bass alone on its riff to the end, everyone else out", r, {}, b },
                         { "CALL BAR, ANSWER BAR, CUT", "A bar of doubled hits answered by a bar of eighths, the last bar cut after beat 2", r, {}, b },
                         { "OSTINATO AND BEAT TO THE END", "A two-note keys figure and a plain beat to the end, the band out", r, {}, b },
                         // (0.185.0) Round six (the owner's 25 songs; shapes only, our names; also intro types).
                         { "HORN LINE ALONE, CRASH ON ONE", "A keys line in octaves alone, stepping up in eighths into a held note, one crash on the first 1; the band in on beat 3 of the last bar", r, {}, b },
                         { "TWO ROOTS AND A RUNG CHORD", "Two low roots and a ringing add-nine chord on every beat, the shape fixed over the pedal, a pickup on the and of 4 every fourth bar", r, {}, b },
                         // (0.198.0) Round seven (the owner's 70 songs; shapes only, our names): all led by the ACOUSTIC lane.
                         { "ROLLED LAST CHORD, FALLING TOP", "The strum to the last bar, its chord rolled low, middle, top, then three single notes falling from its top, ringing", r, {}, b },
                         { "STRUM OFF THE ONE TO THE END", "Full chords strummed off the beat, each coming in on beat 3, a crash and a tom fill every four bars; the last chord held", r, {}, b },
                         { "INTRO PICKING RETURNS, ONE CHORD HELD", "The intro's picked arpeggio back, alone, ending on one chord held a bar", r, {}, b },
                         { "DOTTED COUNTER-LINES OVER THE ARPEGGIO", "A picked arpeggio with a twin under it, a dotted counter-line stepping down over it, a second a third under from halfway", r, {}, b },
                         { "CHORD TO PEDAL, LAST CHORD HELD", "The chord to the open pedal strummed, a tambourine on 2 and 4, the bass walking up every other bar; the last chord held", r, {}, b },
                         // (0.236.0) Round nine (the owner's 17 industrial songs; shapes only, our names).
                         { "MACHINE STOMP OUTRO", "Power-chord eighths over the kick on every eighth and the snare and a splash on every quarter, the last bar one hit", r, {}, b },
                         { "HALF-TIME CHORDS OVER A MARCH", "Big chords on 1 and 3 over a snare march with no kick, the bass with the chords", r, {}, b },
                         // (0.243.0) Round ten (the owner's 56 songs; shapes only, our names).
                         { "VAMP TO A FADE", "The last chords looped, the band getting quieter bar by bar to the end", r, {}, b },
                         { "RIFF VAMP ON THE RELATIVE MINOR", "A new sixteenth pentatonic riff on the key's relative minor with the bass, a new groove, syncopated keys", r, {}, b },
                         { "SOLO OVER SNARE QUARTERS, BASS CLIMBING", "The snare on every quarter, the bass climbing a step a bar, chords rung under a solo to the end", r, {}, b },
                         { "ONE HIT A BAR TO THE END", "The band hits each bar's 1 together and lets go", r, {}, b },
                         { "EVERY BEAT HIT, THEN THE GUITAR ALONE", "The whole band hits every beat for the first half, then the guitar carries on alone", r, {}, b },
                         { "STRINGS SIXTEENTHS, ENDING ON THE FOUR", "Strings in sixteenths over whole-note bass, a tom roll, the last bar on the key's four chord", r, {}, b },
                         { "ENDS ON FLAT-SIX TO FLAT-SEVEN", "The last two bars the key's flat six and flat seven, the last struck once and held: unresolved", r, {}, b },
                         { "TOM BUILD INTO A DOUBLE-TIME CODA", "A tom build with hits on 3, then a double-time coda of eighths in unison, a snare stop to end", r, {}, b },
                         { "MAJOR TONIC TO END", "A pedal and strings in sixteenths building over a tom roll, the last chord the key's tonic as a major chord", r, {}, b },
                         { "HAND PERCUSSION, BAND OUT", "The band out: congas and bongos in sparse sixteenths and one soft pad note under the voices", r, {}, b },
                         { "THE KIT THINS, THE LAST CHORD RINGS", "The kit thinning to the kick on 1 and the ride, the guitar thinning with it, the last chord rung to the end", r, {}, b },
                         // (0.257.0) Round eleven (the owner's 61 more songs; shapes only, our names).
                         { "WHOLE-BAR CHORDS OVER A BASS ON ONE, THREE AND FOUR", "A chord a bar on one guitar, power chords on 1, 3 and 4 on the other and the bass, a half-time beat under crash quarters, one hit to end", r, {}, b },
                         { "EIGHTHS ON ONE AND FIVE IN TURN", "The tonic in eighths from the and of 1, then the fifth in eighths, in turn to the end, long high notes over it, the last bar rung", r, {}, b },
                         { "THE RIFF, THREE HITS AND OUT", "The riff over kick quarters, then the last bar's hits on 2, 2-and and 3 and nothing after", r, {}, b },
                         { "GUITAR ALONE, THEN THREE HITS RUNG TWICE", "The guitar alone, then three band hits on 1, 3 and 4-and rung a bar, twice, the last chord held to the end", r, {}, b },
                         { "OCTAVE TREMOLO CREEPING UP", "Root octaves in sixteenths climbing a half step every two beats, kick sixteenths and crash quarters under them, a hit to end", r, {}, b },
                         { "SNARE QUARTERS, KICK ON THREE-AND AND FOUR-AND", "The snare on every quarter, the kick only on 3-and and 4-and, hats on the ands, a slap bass figure and a keys arpeggio", r, {}, b },
                         // (0.267.0) Round twelve (the owner's ten new songs; shapes only, our names).
                         { "CRASHING CHORD, FIVE CHROMATIC EIGHTHS, TOM ROLLS", "A power chord with the kick and crash, then five eighth chords by half steps round the root, a tom roll through the held part", r, {}, b },
                         { "CLUSTER CHUGS, A PEDAL LEAD, DOUBLE KICK TO END", "Five-hit clusters under a high pedal lead, half time with crash eighths, double kick in the last quarter", r, {}, b },
                         // (0.295.0) Round thirteen (the owner's songs; shapes only, our names).
                         { "HALF-STEP PAIRS ON THE DOTTED EIGHTHS, TOMS ONLY", "A muted bar of half-step pairs a dotted eighth apart, then an open bar, over toms, kick and bongos with no snare", r, {}, b },
                         { "CHROMATIC QUARTER CLIMB, THE BAND ADDS ITSELF", "A two-bar line in plain quarters climbing from the flat three to the octave, the band joining a layer at a time, half time at the very end", r, {}, b },
                         { "KICK IN EVERY GAP, SNARE ON THE ANDS", "The band on root sixteenths, the snare on the off-beat eighths and the kick filling the gaps, a snare roll and a stop", r, {}, b },
                         { "DOTTED CHORDS OVER A BASS GALLOP, A BURST BAR EVERY FOURTH", "Chords on 1, 2-and and 4 over a galloping bass and double kick, every fourth bar three bursts of four sixteenths", r, {}, b },
                         { "KICK AND SNARE BURST, HALF BAR EMPTY, TO THE END", "Everyone on one broken burst in the first half of the bar and nothing in the second, two shapes in turn", r, {}, b },
                         { "SIX EIGHTHS, THEN A TWO-HIT PICKUP", "Six eighth chords and a silent 4, then a bar of nothing but a two-hit pickup, a tremolo and cymbals washing the gaps", r, {}, b },
                         { "UNISON STREAM WITH HOLES, OPEN HAT SIXTEENTHS", "The whole band on one sixteenth riff with holes, the kick with it, an open hat on every sixteenth, crash and china into the hole", r, {}, b },
                         { "KICK PAIRS, A PUSH BAR EVERY FOURTH", "Crash quarters over kick pairs and root eighths, high shapes ringing, every fourth bar a push through the second half, one hit to end", r, {}, b },
                         // (0.304.0) Round fourteen (the owner's 29 songs; shapes only, our names).
                         { "HATS ALONE, A BASS FIGURE EVERY TWO BARS, FOURTHS STABS JOIN", "No kick or snare: hats on 1 and 3, a high bass figure every two bars then the low root held, keys of stacked fourths joining halfway", r, {}, b },
                         { "THE CALL-AND-ANSWER RIFF STRETCHED TO DOTTED EIGHTHS", "The chorus's call and answer with every hit and length half again as long, so it runs across the bar lines; a crash every six sixteenths", r, {}, b },
                         { "THE KIT IN UNISON WITH A SPARSE RIFF", "A sparse syncopated riff with kick, snare and floor tom on every hit and nothing else; the last bar two hits and out", r, {}, b },
                         droning, stabs };
            }
            case 6: return { driving, droning };
            default: break;
        }
        return {};
    }

    static const std::vector<SectionType>& cachedTypesFor (const juce::String& sectionName)
    {
        static std::recursive_mutex lock;
        static std::map<juce::String, std::vector<SectionType>> kept;
        const std::lock_guard<std::recursive_mutex> l (lock);
        auto found = kept.find (sectionName);
        if (found == kept.end())
            found = kept.emplace (sectionName, sectionTypesUncached (sectionName)).first;
        return found->second;   // (never erased: the reference stays good)
    }

    std::vector<SectionType> sectionTypesFor (const juce::String& sectionName) { return cachedTypesFor (sectionName); }

    std::optional<SectionType> sectionTypeNamed (const juce::String& sectionName, const juce::String& type)
    {
        for (const auto& t : cachedTypesFor (sectionName))
            if (t.name.equalsIgnoreCase (type.trim()))
                return t;
        return std::nullopt;
    }

    static std::optional<SectionType> sectionTypeCalledUncached (const juce::String& type)
    {
        if (type.isEmpty())
            return std::nullopt;
        for (const auto* name : { "Intro", "Verse", "Chorus", "Bridge", "Breakdown", "Ending", "Solo", "Pre-Chorus", "Interlude" })
            if (auto t = sectionTypeNamed (name, type))
                return t;
        return std::nullopt;
    }

    std::optional<SectionType> sectionTypeCalled (const juce::String& type)
    {
        if (type.isEmpty())
            return std::nullopt;
        static std::mutex lock;
        static std::map<juce::String, std::optional<SectionType>> kept;
        const std::lock_guard<std::mutex> l (lock);
        auto found = kept.find (type);
        if (found == kept.end())
            found = kept.emplace (type, sectionTypeCalledUncached (type)).first;
        return found->second;
    }

    std::optional<RiffFlavour> typedGuitarFlavour (const ComposerState& s)
    {
        if (s.writtenRiffs)
            return std::nullopt;
        const auto t = sectionTypeCalled (s.sectionType);
        if (! t.has_value() || t->guitarFlavours.empty())
            return std::nullopt;
        const auto& lane = s.lane (ComposerLayer::guitar);
        const auto n = (int) t->guitarFlavours.size();
        const auto automatic = t->automaticFlavours > 0 ? juce::jmin (n, t->automaticFlavours) : n;
        return t->guitarFlavours[(size_t) (lane.approach >= 0 ? lane.approach % n : lane.variation % automatic)];
    }

    bool isSectionTypeOf (const juce::String& sectionName, const juce::String& type)
    {
        return type.isEmpty() || type.equalsIgnoreCase (standardSectionType) || sectionTypeNamed (sectionName, type).has_value();
    }

    juce::StringArray sectionApproaches (RiffFlavour flavour, ComposerLayer layer)
    {
        if (flavour == RiffFlavour::drivingEighths)
            switch (layer)
            {
                // (0.98.0, the owner's This Fire Burns and Faster choruses; our names)
                case ComposerLayer::guitar: return { "STRAIGHT EIGHTHS", "SYNCOPATED THIRD BAR", "OPEN AND MUTED IN TURN",
                                                      "SLIDES INTO THE CHANGES", "STRUMMED FULL CHORDS", "MOVING POWER CHORDS",
                                                      "PUSHED FOUR-CHORD TURNAROUND" };   // (0.117.0)
                case ComposerLayer::bass: return { "ROOT EIGHTHS", "DOUBLES THE GUITAR", "WALKING INTO THE CHANGES", "OCTAVE EIGHTHS",
                                                    "DOMINANT PEDAL ENDING", "LOCKED WITH THE KICK" };   // (0.117.0: the pedal before the kick)
                case ComposerLayer::chords: return { "HELD PADS", "ANSWERS IN BARS 3 AND 4", "HIGH EIGHTH PULSE", "SILENT" };
                case ComposerLayer::lead: return { "RINGING ARPEGGIO", "HELD NOTES & A SQUEAL", "DOUBLES THE RHYTHM AN OCTAVE UP",
                                                    "FALLING OCTAVE PEDAL" };   // (0.117.0)
                case ComposerLayer::drums: return { "DRIVING BACKBEAT", "HALF TIME, KICK ON THE EIGHTHS", "CYMBALS ON THE BEATS, KICKS BETWEEN",
                                                     "KICK WITH THE GUITAR", "DOUBLE KICK",
                                                     "CRASH ON THE BACKBEAT", "TRIBAL CALL & ANSWER" };   // (0.116.0)
                case ComposerLayer::melody: break;
            }
        if (flavour == RiffFlavour::mutedDrive)
            switch (layer)
            {
                // (0.100.0, the owner's Faster verse; our names)
                case ComposerLayer::guitar: return { "SINGLE NOTES, THEN CHORDS", "MUTED POWER CHORDS", "ROCKING CHORDS" };
                case ComposerLayer::bass: return { "ROOT EIGHTHS", "DOUBLES THE GUITAR", "ROOTS ON THE BEATS", "LOCKED WITH THE KICK" };
                case ComposerLayer::chords: return { "SILENT", "HELD PADS" };
                case ComposerLayer::lead: return { "DOUBLES THE RHYTHM AN OCTAVE UP", "SILENT" };
                case ComposerLayer::drums: return { "PLAIN BACKBEAT", "DRIVING KICK", "HALF TIME", "FOUR ON THE FLOOR" };   // (0.118.0)
                case ComposerLayer::melody: break;
            }
        if (flavour == RiffFlavour::syncopatedDrive)
            switch (layer)
            {
                // (0.99.0, the owner's Another Life chorus and Faster's syncopated bar; our names)
                case ComposerLayer::guitar: return { "STABS, THEN EIGHTHS", "SYNCOPATED THIRD BAR", "PUSHED CHANGES", "STABS, THEN PUSHES",
                                                      "PUSHED FOUR-CHORD TURNAROUND" };   // (0.117.0)
                case ComposerLayer::bass: return { "LOCKED SYNCOPATION", "ROOT EIGHTHS", "DOUBLES THE GUITAR", "DOMINANT PEDAL ENDING",
                                                    "LOCKED WITH THE KICK" };
                case ComposerLayer::chords: return { "HELD PADS", "STABS WITH THE BASS", "SILENT" };
                case ComposerLayer::lead: return { "THREE AGAINST FOUR", "HELD NOTES & A SQUEAL", "RINGING ARPEGGIO" };
                case ComposerLayer::drums: return { "SYNCOPATED KICK, HALF-TIME SNARE", "SYNCOPATED KICK, BACKBEAT", "KICK WITH THE GUITAR",
                                                     "CYMBALS ON THE BEATS, KICKS BETWEEN" };
                case ComposerLayer::melody: break;
            }
        if (flavour != RiffFlavour::droning)
            return {};
        switch (layer)
        {
            case ComposerLayer::guitar: return { "RUNG WHOLE", "PUSHED A BEAT EARLY", "MOVING TOP NOTE", "STRUCK TWICE", "SLIDING DOWN" };
            case ComposerLayer::bass: return { "HELD WITH THE GUITAR", "HELD, PULSED AT THE LOOP'S END", "EIGHTHS UNDER THE DRONE",
                                                "OCTAVE PULSE", "WALKING INTO THE CHANGES", "WHOLE NOTES", "LOCKED WITH THE KICK" };
            case ComposerLayer::chords: return { "HIGH PULSE", "CLIMBING MOTIF", "HELD THIRD", "HELD PADS", "ARPEGGIO", "OCTAVE BELLS", "SILENT" };
            case ComposerLayer::lead: return { "OCTAVES ON THE THIRDS", "OCTAVES ON THE ROOTS", "MUTED PEDAL IN THREES" };
            case ComposerLayer::drums: return { "OPEN HATS", "HALF TIME", "LOCKED TO THE PUSHES", "RIDE GROOVE", "TOM PULSE", "DOUBLE KICK", "CYMBALS ONLY",
                                                "THE GROOVE CARRIES ON" };   // (0.116.0)
            case ComposerLayer::melody: break;
        }
        return {};
    }

    // (0.105.0) The bridge types' options, lane by lane (the bass's last always LOCKED WITH THE KICK; an empty lead
    // list: the lead plays its own styles: in these bridges it carries the hook).
    juce::StringArray bridgeApproaches (const juce::String& type, ComposerLayer layer)
    {
        if (isRound3Type (type))
            return round3Approaches (type, layer);
        using L = ComposerLayer;
        const auto t = type.trim().toUpperCase();
        if (t == "HALF-TIME MELODIC")
            switch (layer)
            {
                case L::guitar: return { "RINGING CHORD & MELODY", "STABS IN 3+3+2", "RINGING COLOUR CHORDS" };
                case L::bass: return { "ROOTS HELD", "ROOT EIGHTHS", "LOCKED WITH THE KICK" };
                case L::chords: return { "ROOT OCTAVES", "HELD PADS", "SILENT" };
                case L::drums: return { "GHOST GROOVE, TRIPLET FILL", "HALF TIME" };
                case L::lead: case L::melody: break;
            }
        if (t == "HEAVY BUILD")
            switch (layer)
            {
                case L::guitar: return { "SCRATCH BUILD", "DOTTED CLIMB", "SIREN CHUG", "FALLING EIGHTHS & HARMONIC" };
                case L::bass: return { "DOUBLES THE GUITAR", "ROOTS HELD", "LOCKED WITH THE KICK" };
                case L::chords: return { "SILENT", "HELD PADS" };
                case L::lead: return { "SIREN BENDS", "SILENT" };
                case L::drums: return { "KICK WITH THE GUITAR", "HALF TIME", "BUILDING SNARE" };
                case L::melody: break;
            }
        if (t == "LATE-CHANGE CLIMB")
            switch (layer)
            {
                case L::guitar: return { "SIXTEENTHS, CHANGING LATE", "EIGHTHS, CHANGING LATE" };
                case L::bass: return { "DOUBLES THE GUITAR", "ROOTS HELD", "LOCKED WITH THE KICK" };
                case L::chords: return { "SUS4 PAD", "SILENT" };
                case L::drums: return { "KICK ON EVERY SIXTEENTH", "HALF TIME" };
                case L::lead: case L::melody: break;
            }
        if (t == "CLEAN BRIDGE")
            switch (layer)
            {
                case L::guitar: return { "FIXED PAIR, TOP STEPPING DOWN", "HELD OCTAVES", "PEDAL IN 3+3+2 & MELODY" };
                case L::bass: return { "OUT, THEN IN HALFWAY", "SILENT", "ROOTS HELD", "LOCKED WITH THE KICK" };
                case L::chords: return { "FIFTHS PULSE", "HELD PADS", "SILENT" };
                case L::drums: return { "SNARE MARCH HALFWAY", "NO DRUMS", "RIDE ONLY" };
                case L::lead: case L::melody: break;
            }
        if (t == "SLIDING CHORDS")
            switch (layer)
            {
                case L::guitar: return { "FOUR-BAR FIGURE", "HELD AND SLIDING" };
                case L::bass: return { "DOUBLES THE GUITAR", "ROOTS HELD", "LOCKED WITH THE KICK" };
                case L::chords: return { "HELD PADS", "SILENT" };
                case L::drums: return { "DRIVING BEAT", "HALF TIME" };
                case L::lead: case L::melody: break;
            }
        if (t == "GUITARS OUT, THEN BACK")
            switch (layer)
            {
                case L::guitar: return { "BACK HALFWAY", "BACK FOR THE LAST QUARTER" };
                case L::bass: return { "ROOTS HELD", "ROOT EIGHTHS", "LOCKED WITH THE KICK" };
                case L::chords: return { "HELD PADS", "ARPEGGIO", "SILENT" };
                case L::drums: return { "HALF TIME, THEN DRIVING", "TOMS, THEN DRIVING" };
                case L::lead: case L::melody: break;
            }
        if (t == "SLIDE OVER A HELD ROOT")
            switch (layer)
            {
                case L::guitar: return { "HELD ROOT & STABS IN TURN", "HELD ROOT ONLY" };
                case L::bass: return { "ROOTS HELD", "DOUBLES THE GUITAR", "LOCKED WITH THE KICK" };
                case L::chords: return { "SILENT", "HELD PADS" };
                case L::drums: return { "KICK WITH THE STABS", "HALF TIME" };
                case L::lead: case L::melody: break;
            }
        // (0.122.0) The rock songs' bridges (Composer.cpp's RockSection writes them).
        struct Lists { const char* name; juce::StringArray guitar, bass, keys, drums, lead; };
        static const Lists lists[] {
            { "ONE GUITAR RUNS, THE BAND HITS", { "DYADS RUN, HITS ON TOP", "DYADS RUN ONLY" }, { "THE HITS ONLY", "ROOTS HELD", "LOCKED WITH THE KICK" },
              { "SILENT", "ONE HELD NOTE" }, { "KICK & SNARE ON THE HITS", "HITS & A RIDE" }, {} },
            { "TWIN TREMOLO RUSH", { "TREMOLO IN THIRDS", "TREMOLO, ONE VOICE" }, { "ROOTS ON THE GRID", "ROOTS HELD", "LOCKED WITH THE KICK" },
              { "SILENT", "HELD PADS" }, { "KICK & SNARE ON THE GRID", "GRID, OPEN HATS BETWEEN" }, {} },
            { "RING & CHUG SPLIT", { "CHUGS, THEN RING", "CHUGS ALL THROUGH" }, { "DOUBLES THE GUITAR", "ROOTS HELD", "LOCKED WITH THE KICK" },
              { "SILENT", "HELD PADS" }, { "3+3+2, THEN CRASH QUARTERS", "3+3+2 ALL THROUGH" }, {} },
            { "DRUM BURSTS & PULSE", { "A CHORD EVERY TWO BARS", "A CHORD EVERY BAR" }, { "ROOTS HELD", "SILENT", "LOCKED WITH THE KICK" },
              { "QUARTER PULSE", "LONG NOTES", "SILENT" }, { "BURSTS, THEN SIXTEENTHS OR SILENCE", "BURSTS ONLY" }, {} },
            { "LAYERED FLOOR BUILD", { "OUT, OSTINATO, THEN TREMOLO", "OSTINATO FROM HALFWAY" }, { "ROOT QUARTERS", "DOTTED QUARTERS", "LOCKED WITH THE KICK" },
              { "ONE HELD NOTE A BAR", "DOTTED QUARTERS UP HIGH", "SILENT" }, { "FLOOR BUILD INTO A ROLL", "FLOOR BUILD, NO ROLL" }, {} },
            { "UPPER-FIFTH CHORDS OVER A MOVING BASS", { "EIGHTHS ON THE UPPER FIFTH", "HELD ON THE UPPER FIFTH" }, { "MOVING EACH BAR IN EIGHTHS", "ROOTS HELD", "LOCKED WITH THE KICK" },
              { "HELD PADS", "SILENT" }, { "DRIVING BEAT", "HALF TIME" }, {} },
            { "CHROMATIC CREEP, NO BACKBEAT", { "CREEP & HIGH STABS", "CREEP ONLY" }, { "DOUBLES THE GUITAR", "ROOTS HELD", "LOCKED WITH THE KICK" },
              { "SILENT", "LOW DRONE" }, { "NO BACKBEAT, OPEN HATS", "NO BACKBEAT, RIDE" }, { "LONG NOTES AT THE END", "SILENT" } },
            { "CLIMB UNDER A TRILL", { "CHORDS CLIMBING", "EIGHTHS CLIMBING" }, { "WALKING INTO EACH CHORD", "ROOTS HELD", "LOCKED WITH THE KICK" },
              { "SILENT", "HELD PADS" }, { "DRIVING BEAT", "HALF TIME" }, { "TRILL IN EIGHTHS", "TRILL IN SIXTEENTHS" } },
            { "KEYS CARRY THE CHORUS ALONE", { "GUITARS OUT" }, { "BASS OUT", "ROOTS HELD", "LOCKED WITH THE KICK" },
              { "PUSHED CHORDS & HIGH PEDAL", "PUSHED CHORDS ONLY" }, { "DRUMS OUT", "A KICK ON ONE" }, { "LEAD OUT", "LONG NOTES" } },
        };
        for (const auto& list : lists)
            if (t == list.name)
                switch (layer)
                {
                    case L::guitar: return list.guitar;
                    case L::bass: return list.bass;
                    case L::chords: return list.keys;
                    case L::drums: return list.drums;
                    case L::lead: return list.lead;
                    case L::melody: return {};
                }
        return {};
    }

    // (0.111.0) The intro and outro types' options, lane by lane (the bass's last always LOCKED WITH THE KICK; only
    // DOWNBEAT HITS UNDER A LEAD has a lead list).
    juce::StringArray verseApproaches (const juce::String& type, ComposerLayer layer)
    {
        if (isRound3Type (type))   // (0.146.0)
            return round3Approaches (type, layer);
        // (0.118.0) The verse types' options (the bass's last always LOCKED WITH THE KICK; no lead lists: the lead plays
        // its own styles; the keys and the drums their own).
        using L = ComposerLayer;
        struct Lists { const char* name; juce::StringArray guitar, bass, keys, drums; };
        static const Lists lists[] {
            { "PICKED LINE, KICK IN THREES", { "PICKED LINE", "PICKED LINE OVER CHORDS" }, { "ROOT EIGHTHS", "DOUBLES THE GUITAR", "LOCKED WITH THE KICK" },
              { "SILENT", "HELD PADS" }, { "3+3+2", "RUNNING THREES", "STRAIGHT ALTERNATION" } },
            { "PICKED OSTINATO", { "HIGH PICKED CELL", "LOW PICKED LINE", "HIGH TREMOLO", "OUT" }, { "CELLS OF THREE", "ROOTS HELD", "LOCKED WITH THE KICK" },
              { "SILENT", "SIXTEENTH ARPEGGIO" }, { "LIGHT FULL BEAT", "KICK AND HATS ONLY" } },
            { "SKANK LINE", { "UNISON LINE", "LINE WITH A THIRD ABOVE" }, { "DOUBLES THE GUITAR", "PEDAL ONLY", "LOCKED WITH THE KICK" },
              { "SILENT", "LOW PEDAL PAD" }, { "SKANK BEAT", "SKANK ON THE RIDE" } },
            { "LINE OVER HITS", { "LINE OVER RUNG CHORDS", "LINE ALONE" }, { "CHORD HITS", "ROOTS HELD", "LOCKED WITH THE KICK" },
              { "SILENT", "HELD PADS" }, { "HITS, THEN DOTTED", "CRASH ON ONE ONLY" } },
            { "THREE BARS AND A STOP", { "PEDAL + MOVING TOP", "SIXTEENTH STREAM" }, { "SIXTEENTH ROOTS", "ROOT EIGHTHS", "LOCKED WITH THE KICK" },
              { "SILENT", "HELD PADS" }, { "FOUR ON THE FLOOR", "PLAIN BACKBEAT" } },
            { "SIDESTICK PULSE", { "LOW EIGHTHS", "CHORD RUNG A BAR" }, { "IN HALFWAY", "ROOT EIGHTHS", "LOCKED WITH THE KICK" },
              { "HIGH PEDAL", "SILENT" }, { "SIDESTICK QUARTERS", "SIDESTICK AND HATS" } },
            { "OFF-BEAT SNARE", { "RUNG BAR, SILENT BAR", "LOW BURSTS" }, { "DOUBLES THE GUITAR", "ROOTS HELD", "LOCKED WITH THE KICK" },
              { "SILENT", "HELD PADS" }, { "OFF-BEAT SNARE", "OFF-BEAT SNARE, CRASH EIGHTHS" } },
            { "CHUGS, THEN DOTTED HITS", { "CHUGS, THEN DOTTED HITS", "CHUGS ONLY" }, { "DOUBLES THE GUITAR", "ROOTS HELD", "LOCKED WITH THE KICK" },
              { "SILENT", "HELD PADS" }, { "DISPLACED KICK", "KICK WITH THE CHUGS" } },
            { "PEDAL RIFF IN SIXTEENTHS", { "PEDAL EVERY OTHER NOTE", "PEDAL IN PAIRS" }, { "DOUBLES THE GUITAR", "ROOTS HELD", "LOCKED WITH THE KICK" },
              { "SILENT", "HELD PADS" }, { "PLAIN ROCK BEAT", "KICK WITH THE RIFF" } },
            { "TRESILLO RIFF", { "TRESILLO, THEN REST", "RIFF, THEN PULSE" }, { "DOUBLES THE GUITAR", "ROOTS HELD", "LOCKED WITH THE KICK" },
              { "HIGH FIFTH OSTINATO", "SILENT" }, { "HATS AND SPARSE KICK", "SNARE ON THE RIFF" } },
            // (0.139.0)
            { "BASS RIFF, HIGH NOTES RUNG", { "HIGH OCTAVES RUNG", "ONE HIGH NOTE A BAR", "HIGH SUS CHORD RUNG" }, { "SIXTEENTH RIFF", "RIFF WITH GAPS", "LOCKED WITH THE KICK" },
              { "SILENT", "HELD PADS" }, { "KICK WITH THE BASS", "PLAIN BACKBEAT" } },
            { "RIFF BAR, HOOK BAR", { "OUT", "DOUBLES THE RIFF BAR", "OUT, THEN DOUBLES THE RIFF BAR" }, { "RIFF BAR, SILENT BAR", "RIFF EVERY BAR", "LOCKED WITH THE KICK" },
              { "HOOK IN THE GAP BARS", "HOOK EVERY BAR" }, { "KICK WITH THE RIFF BAR, TOMS IN THE GAP", "HATS IN THE GAP" } },
            { "DRUMS, BASS, GUITAR IN TURN", { "CHUGS, THEN A LINE", "CHUGS TO THE END" }, { "RIFF FROM THE SECOND QUARTER", "ROOTS FROM THE SECOND QUARTER", "LOCKED WITH THE KICK" },
              { "SILENT", "PADS IN THE LAST QUARTER" }, { "TOMS, THEN THE BEAT", "HATS, THEN THE BEAT" } },
            { "TOMS AND OCTAVE BASS", { "ONE CHORD RUNG EVERY TWO BARS", "OUT" }, { "OCTAVE EIGHTHS", "ROOT EIGHTHS", "LOCKED WITH THE KICK" },
              { "HELD PADS", "SILENT" }, { "TOMS DOWN THE KIT", "TOMS AND HATS" } },
            { "TOM FIGURE VERSE", { "OUT, THEN CHUGS ON THE TOMS", "CHUGS ON THE TOMS" }, { "WITH THE CHUGS", "ROOTS HELD", "LOCKED WITH THE KICK" },
              { "SILENT", "HELD PADS" }, { "TWO-BAR TOM FIGURE", "TOM FIGURE WITH HATS" } },
            { "SIX-SIXTEENTH CELLS", { "ROOT AND TRITONE CELLS", "ROOT AND FIFTH CELLS" }, { "DOUBLES THE GUITAR", "ROOTS ON THE CELLS", "LOCKED WITH THE KICK" },
              { "SILENT", "HELD PADS" }, { "KICK PAIRS ON THE CELLS", "TOMS ON THE CELL" } },
            { "HOLED SIXTEENTH PEDAL", { "MUTED ROOT ON THE STREAM", "STREAM WITH A HIGH SIREN" }, { "DOUBLES THE GUITAR", "ROOTS HELD", "LOCKED WITH THE KICK" },
              { "SILENT", "HALF-STEP SIREN" }, { "KICK AND TOMS ON THE STREAM", "KICK ON THE STREAM, BACKBEAT" } },
            { "GUITAR CALLS, BASS ANSWERS", { "THREE-BEAT CALL", "TWO-BEAT CALL" }, { "ANSWERS IN THE GAP", "ANSWERS AND DOUBLES", "LOCKED WITH THE KICK" },
              { "SILENT", "HELD PADS" }, { "KICK ON THE CALL, SNARE ON THE ANSWER", "PLAIN BACKBEAT" } },
            { "THREE-BAR CYCLE", { "MUTED CYCLE", "POWER CHORD CYCLE" }, { "THE CYCLE, AN OCTAVE DOWN", "ROOTS HELD", "LOCKED WITH THE KICK" },
              { "SILENT", "HELD PADS" }, { "SNARE EVERY SIX, NO BACKBEAT", "PLAIN BACKBEAT" } },
            { "THREE-BAR RIFF, KICK AND BASS ON THE BEATS", { "THREE-BAR RIFF", "THREE-BAR RIFF, CHORDS" }, { "BEATS ONE TO THREE", "ROOTS HELD", "LOCKED WITH THE KICK" },
              { "SILENT", "HIT ON THREE" }, { "KICK ON ONE TO THREE, SNARE ON THREE", "PLAIN BACKBEAT" } },
            { "KICK AND BASS IN UNISON", { "OUT, THEN BURSTS AFTER TWO AND FOUR", "OUT" }, { "SYNCOPATED LINE WITH THE KICK", "ROOT ON ONE, THEN THE LINE", "LOCKED WITH THE KICK" },
              { "STRINGS HOLD THE ROOT", "HIGH BELL NOTES" }, { "KICK WITH THE BASS, SNARE LATE", "KICK WITH THE BASS, RIDE" } },
            { "BASS GROOVE, GUITAR SQUEALS", { "SQUEAL BAR, BURST BAR", "BURSTS ONLY" }, { "SIXTEENTH GROOVE", "ROOT EIGHTHS", "LOCKED WITH THE KICK" },
              { "SILENT", "HELD PADS" }, { "FUNK KICK", "PLAIN BACKBEAT" } },
        };
        const auto t = type.trim().toUpperCase();
        for (const auto& list : lists)
            if (t == list.name)
                switch (layer)
                {
                    case L::guitar: return list.guitar;
                    case L::bass: return list.bass;
                    case L::chords: return list.keys;
                    case L::drums: return list.drums;
                    default: return {};
                }
        return {};
    }

    juce::StringArray bookendApproaches (const juce::String& type, ComposerLayer layer)
    {
        if (isRound3Type (type))
            return round3Approaches (type, layer);
        using L = ComposerLayer;
        const auto t = type.trim().toUpperCase();
        struct Lists { const char* name; juce::StringArray guitar, bass, keys, drums, lead; };
        const juce::StringArray doubles { "DOUBLES THE GUITAR", "ROOTS HELD", "LOCKED WITH THE KICK" };
        static const Lists lists[] {
            { "RIFF ALONE, THEN THE BAND", { "MUTED LINE, THEN CHORDS", "RIFF ALONE, THEN DOUBLED" }, { "OUT, THEN DOUBLES", "ROOTS HELD", "LOCKED WITH THE KICK" }, { "PADS WHEN THE BAND COMES", "SILENT" }, { "OUT, THEN THE GROOVE", "HITS, THEN THE GROOVE" }, {} },
            { "FULL BAND FROM THE DOWNBEAT", { "SIXTEENTH CHUG RIFF", "THREE AGAINST FOUR" }, {}, { "SILENT", "HELD PADS" }, { "KICK WITH THE RIFF", "DOTTED KICKS, CRASH QUARTERS" }, {} },
            { "ARPEGGIO BUILD", { "ARPEGGIO, THEN THE WALL", "ARPEGGIO ALONE" }, { "IN BY STAGES", "ROOTS HELD", "LOCKED WITH THE KICK" }, { "CLIMBING HELD NOTES", "SILENT" }, { "WALL AT THE END", "CYMBAL SWELLS ONLY" }, {} },
            { "KEYS HOOK OVER A LOOP", { "PICKUP AT THE END", "OUT" }, { "HELD FROM HALFWAY", "ROOTS HELD", "LOCKED WITH THE KICK" }, { "QUARTER-NOTE HOOK", "SIXTEENTH OSTINATO" }, { "LIGHT LOOP", "HATS ONLY" }, {} },
            { "SWELL AND DRONE", { "ONE SWELLED CHORD", "OUT" }, { "OUT", "ROOTS HELD", "LOCKED WITH THE KICK" }, { "SWELLING DRONE", "HELD PADS" }, { "OUT, A HIT TO END", "CYMBAL SWELLS" }, {} },
            { "STAB CALLS", { "STABS, THEN THE RIFF", "BURST & SILENCE CALLS" }, {}, { "SILENT", "STABS WITH THE GUITAR" }, { "TOMS WITH THE STABS", "HITS ONLY" }, {} },
            { "TREMOLO SWELL", { "TREMOLO, RIFF REVEALED", "TREMOLO ONLY" }, {}, { "SILENT", "HELD PADS" }, { "RIDE, THEN THE GROOVE", "RIDE ONLY" }, {} },
            { "HOLD AND ANSWER", { "HELD CHORD, PICKUP HITS", "HELD CHORD, HIGH CLASH" }, {}, { "SILENT", "HELD PADS" }, { "CRASH ON THE HOLDS", "HALF TIME" }, {} },
            { "DOWNBEAT HITS UNDER A LEAD", { "HITS ON ONE", "HITS, THEN THE GROOVE" }, {}, { "SILENT", "HELD PADS" }, { "HITS AND A ROLL", "HITS, THEN BLAST" }, { "PEDAL MELODY", "SILENT" } },
            { "RIFF WITH DRUMS BUILDING", { "GALLOP RIFF", "CHUG & STAB RIFF" }, {}, { "SILENT", "LOW DRONE" }, { "HITS, GROOVE, CARPET", "HITS, THEN CARPET" }, {} },
            { "INTRO RETURNS, LAST CHORD RINGS", { "RIFF, THEN RING", "MUTED LINE, THEN RING" }, {}, { "HELD PADS", "SILENT" }, { "GROOVE, CRASH ON THE CHORD", "HALF TIME, CRASH ON THE CHORD" }, {} },
            { "WINDING DOWN", { "HITS THINNING OUT", "EIGHTHS THINNING OUT" }, {}, { "HELD PADS", "SILENT" }, { "THINNING WITH THE GUITAR", "RIDE, THEN CRASH" }, {} },
            { "DEAD STOP", { "RIFF, CUT AT THE BAR LINE", "HIGH CLASH, CUT" }, {}, { "SILENT", "LOW DRONE" }, { "KICK WITH THE RIFF, FLAM ON THE LAST", "HALF TIME" }, {} },
            { "STABS, THEN RING", { "TWO STABS A BAR", "PUSHED, THEN RING" }, {}, { "HELD PADS", "SILENT" }, { "KICK AND CRASH WITH THE STABS", "STRAIGHT, CRASH ON THE CHORD" }, {} },
            { "FILL AND FINAL HIT", { "RIFF, WALK, FINAL HIT", "DRIVE, FINAL HIT" }, {}, { "HELD PADS", "SILENT" }, { "FILL, THEN THE HIT", "DOUBLE KICK, FILL, HIT" }, {} },
            { "HOOK ALONE TO THE END", { "HIT, THEN CLEAN ARPEGGIO", "HIT, THEN OUT" }, { "HIT, THEN OUT", "ROOTS HELD", "LOCKED WITH THE KICK" }, { "HOOK IN QUARTERS", "SILENT" }, { "HIT, THEN WIND DOWN", "HIT, THEN OUT" }, {} },
            { "SPEEDING HITS", { "HALVES, QUARTERS, EIGHTHS", "AFTER A PICKUP BAR" }, {}, { "STABS WITH THE GUITAR", "SILENT" }, { "CRASH ON EVERY HIT", "KICK ON EVERY HIT" }, {} },
            { "SPACED STABS", { "WALK, THEN SPACED STABS", "SPACED STABS ONLY" }, {}, { "HIGH PULSE IN THE GAPS", "SILENT" }, { "TOMS WITH THE CHUGS", "KICK AND CRASH ON THE HITS" }, {} },
            { "TRIPLE STAB STOP", { "DRIVE, THEN THREE STABS", "CHUGS, THEN THREE STABS" }, {}, { "HELD PADS", "SILENT" }, { "DRIVING, STABS WITH THE BAND", "DOUBLE KICK, STABS" }, {} },
            { "FALLING OCTAVE PEDAL", { "RIFF, THEN THE STAB BAR", "EIGHTHS, THEN THE STAB BAR" }, {}, { "SILENT", "HELD PADS" }, { "KICK EIGHTHS, CRASH QUARTERS", "DRIVING BACKBEAT" }, { "FALLING OCTAVES", "SILENT" } },   // (0.117.0)
            // (0.124.0) The rock songs' intros and outros (written by RockSection in Composer.cpp).
            { "BASS RIFF WITH TOMS", { "HIGH TICK ON THE QUARTERS", "OUT, THEN THE RIFF" }, { "THE RIFF ALONE", "ROOTS HELD", "LOCKED WITH THE KICK" }, { "SILENT", "LOW DRONE" }, { "TOMS WITH THE BASS, KICK AND SNARE LATE", "TOMS ONLY" }, {} },
            { "PEDAL SEESAW, DOUBLE KICK", { "SEESAW CHUGS", "PEDAL CHUGS" }, {}, { "SILENT", "LOW DRONE" }, { "DOUBLE KICK, SNARE QUARTERS", "HALF TIME, CRASH QUARTERS" }, { "HIGH TWO-VOICE LINE", "SILENT" } },
            { "TWO CELLS IN THREES", { "ROOT-ROOT-FIFTH IN THREES", "WITH A FLICK, THEN STRUMMED" }, {}, { "STEPPING CELL IN THREES", "SILENT" }, { "SYNCOPATED KICK, OFF-SIXTEENTH HATS", "DRUMS OUT" }, {} },
            { "KIT HITS IN PAIRS", { "POWER CHORDS IN PAIRS", "WALL OF EIGHTHS" }, {}, { "DOTTED-QUARTER HIGH NOTES", "SILENT" }, { "KIT HITS IN PAIRS", "CRASH QUARTERS" }, {} },
            { "GAPPED PEDAL, BUILD INTO THE VERSE", { "GAPPED SIXTEENTHS", "GAPPED SIXTEENTHS, RUNS" }, {}, { "SILENT", "HELD PADS" }, { "KICK ON EVERY CHUG, THEN THE BUILD", "HALF TIME, THEN THE BUILD" }, {} },
            { "EVERY OTHER BAR EMPTY", { "CHORD HELD, BAR EMPTY", "CHORD STRUCK IN EIGHTHS, BAR EMPTY" }, { "ROOT EIGHTHS", "ROOTS HELD", "LOCKED WITH THE KICK" }, { "HELD PADS", "SILENT" }, { "GROOVE, DOWNBEAT-ONLY BAR", "HALF TIME, DOWNBEAT-ONLY BAR" }, { "HIGH QUARTER ARPEGGIO", "SILENT" } },
            { "SINGLE-NOTE BAR, CHORD BAR", { "SINGLE NOTES, THEN CHORDS", "CHORDS ALL THROUGH" }, {}, { "DOTTED-QUARTER HIGH NOTES", "SILENT" }, { "HALF TIME, SYNCOPATED KICK", "DRIVING BACKBEAT" }, {} },
        };
        for (const auto& list : lists)
            if (t == list.name)
                switch (layer)
                {
                    case L::guitar: return list.guitar;
                    case L::bass: return list.bass.isEmpty() ? doubles : list.bass;
                    case L::chords: return list.keys;
                    case L::drums: return list.drums;
                    case L::lead: return list.lead;
                    case L::melody: return {};
                }
        return {};
    }

    // (0.110.0) The interlude / post-chorus types' options, lane by lane (the bass's last always LOCKED WITH THE KICK; an
    // empty lead list: the lead plays its own styles).
    juce::StringArray interludeApproaches (const juce::String& type, ComposerLayer layer)
    {
        if (isRound3Type (type))
            return round3Approaches (type, layer);
        using L = ComposerLayer;
        const auto t = type.trim().toUpperCase();
        struct Lists { const char* name; juce::StringArray guitar, keys, drums, lead; };
        static const Lists lists[] {
            { "HOOK RIFF", { "PUSHED POWER CHORDS", "MUTED PEDAL TEASER", "HIGH DESCANT" }, { "PUSHED TRIADS", "SILENT" }, { "CRASH QUARTERS", "RIDE BELL EIGHTHS" }, { "TURNING HOOK", "HOOK, OCTAVE DOWN", "SILENT" } },
            { "CHORUS CARRIES ON", { "DRIVING EIGHTHS", "FROZEN ON THE TONIC" }, { "HELD PADS", "FALLING HIGH NOTES", "SILENT" }, { "SYNCOPATED KICK, RIDE", "STRAIGHT BACKBEAT" }, { "THREE AGAINST FOUR", "SILENT" } },
            { "PEDAL IN THREES", { "PEDAL IN THREES", "PEDAL, THEN RUNG CHORDS" }, { "SILENT", "LOW DRONE" }, { "DOUBLE KICK", "KICK ON THE PEDAL" }, {} },
            { "HIGH TRILL HOOK", { "HIGH TRILL", "CHUG & TRILL" }, { "SILENT", "HELD PADS" }, { "TOM GROOVE", "RIDE GROOVE" }, {} },
            { "PEDAL & HIGH MELODY", { "PEDAL & MELODY", "GALLOPS & DYADS" }, { "SLOW LINE DOWN", "SILENT" }, { "HALF TIME, PUSHED KICKS", "DRIVING" }, {} },
            { "BURST & ANSWER", { "BURST, WALK DOWN", "CHUGS, SLIDE DOWN" }, { "SILENT", "HELD PADS" }, { "KICK WITH THE GUITAR", "STRAIGHT BACKBEAT" }, {} },
            { "STAB & ANSWER", { "STAB, EARLY CHANGE", "UNISON BURST, HIGH CHORD" }, { "SILENT", "STABS WITH THE GUITAR" }, { "HITS WITH THE STABS", "TOMS WITH THE BURST" }, { "ANSWER IN THE GAP", "SILENT" } },
            { "TREMOLO OVER CHUGS", { "CHUGS IN THREES", "CHUGS WALKING DOWN" }, { "SILENT", "LOW DRONE" }, { "DOUBLE KICK, HALF TIME", "KICK ON THE CHUGS" }, { "TREMOLO OCTAVES", "SILENT" } },
            { "CLEAN BREATH", { "ARCH ARPEGGIO", "FALLING TOP NOTE" }, { "HELD PADS", "SILENT" }, { "ROLLING TOMS", "RIDE ONLY" }, {} },
            { "TRITONE AIR & BUILD", { "AIR, THEN SCRATCHES", "TRITONE HELD" }, { "SILENT", "LOW DRONE" }, { "CARRY THE GAP, BUILD", "HALF TIME" }, {} },
            { "CHROMATIC WOBBLE", { "WOBBLE IN ODD GROUPS", "WOBBLE & ACCENTS" }, { "SILENT", "LOW DRONE" }, { "KICK ON EVERY CHUG", "HALF TIME" }, {} },
        };
        for (const auto& list : lists)
            if (t == list.name)
                switch (layer)
                {
                    case L::guitar: return list.guitar;
                    case L::bass: return t == "CLEAN BREATH" ? juce::StringArray { "OUT, THEN IN HALFWAY", "ROOTS HELD", "LOCKED WITH THE KICK" }
                                                             : juce::StringArray { "DOUBLES THE GUITAR", "ROOTS HELD", "LOCKED WITH THE KICK" };
                    case L::chords: return list.keys;
                    case L::drums: return list.drums;
                    case L::lead: return list.lead;
                    case L::melody: return {};
                }
        return {};
    }

    // (0.115.0) The four chorus types' options, lane by lane (the bass's last always LOCKED WITH THE KICK; an empty lead
    // list: the lead plays its own styles).
    juce::StringArray chorusApproaches (const juce::String& type, ComposerLayer layer)
    {
        if (isRound3Type (type))   // (0.148.0)
            return round3Approaches (type, layer);
        using L = ComposerLayer;
        const auto t = type.trim().toUpperCase();
        struct Lists { const char* name; juce::StringArray guitar, bass, keys, drums, lead; };
        static const Lists lists[] {
            { "PUSHED CHORDS UNDER A FIXED HOOK", { "PUSHED & HELD", "PUSHED, GALLOP ENDING" }, { "DOUBLES THE GUITAR", "ROOTS HELD", "LOCKED WITH THE KICK" },
              { "HIGH PEDAL & STEPS", "SILENT" }, { "HALF-TIME TWO-BAR", "DOUBLE KICK, GAP AFTER THE SNARE" }, { "FIXED HOOK", "HIGH TWO-NOTE HOOK" } },
            { "TWIN HARMONY, HALF TIME", { "RUNG ON THE ONE", "LOCKS TO THE LINE AT THE END", "LOCKED TO THE LINE" }, { "WHOLE-NOTE ROOTS", "DOUBLES THE GUITAR", "LOCKED WITH THE KICK" },
              { "HELD PADS", "SILENT" }, { "HALF TIME, CRASHES ON 1 AND 3", "HALF TIME, KICKS ON THE ANDS", "KICK WITH THE LINE" }, { "TWIN LINE A THIRD UNDER", "DOTTED ARPEGGIO" } },
            { "SIXTEENTH WALL, HALF-TIME KIT", { "SIXTEENTH WALL", "WALL, OPEN ON THE BEATS" }, { "SIXTEENTHS ON THE ROOTS", "EIGHTHS ON THE ROOTS", "LOCKED WITH THE KICK" },
              { "SILENT", "HELD PADS" }, { "HALF TIME, CRASH EIGHTHS", "HALF TIME, RIDE EIGHTHS" }, {} },
            { "GROUPED STREAM", { "UNBROKEN EIGHTHS", "GROUPED FIVES" }, { "GROUPED FIVES", "DOUBLES THE GUITAR", "LOCKED WITH THE KICK" },
              { "HELD TOP NOTE", "SILENT" }, { "KICK IN GROUPS", "STRAIGHT BACKBEAT" }, {} },
            { "TOM GROOVE RIFF", { "OFF-BEAT EIGHTHS", "OFF-BEAT SINGLE NOTES" }, { "BURST, THEN SPACE", "ROOTS HELD", "LOCKED WITH THE KICK" },
              { "HELD PAD NOTE", "SILENT" }, { "TOMS FOR HATS", "MARCH: KICK AND FLOOR TOM", "TOMS ONLY" }, { "EIGHTH OSTINATO", "SILENT" } },
            { "RING, THEN ANSWER", { "RING, THEN HITS", "RING, THEN EIGHTHS" }, { "DOUBLES THE GUITAR", "ROOTS HELD", "LOCKED WITH THE KICK" },
              { "HELD PADS", "SILENT" }, { "HALF TIME, OPEN HATS", "HALF TIME, RIDE" }, { "FALLING HELD NOTES", "SILENT" } },
            { "HALF-TIME CHORDS WITH AN OCTAVE PEDAL", { "HELD, THEN TWO HALVES", "HELD WHOLE" }, { "DOUBLES THE GUITAR", "ROOTS HELD", "LOCKED WITH THE KICK" },
              { "SILENT", "HELD PADS" }, { "HALF-TIME 3-3-2 KICK", "SNARE ON 1 AND 3" }, { "OCTAVE PEDAL", "SILENT" } },
            { "CHUG BAR, CHORD BAR", { "CHUG BAR, CHORD BAR", "CHUG BARS ONLY" }, { "DOUBLES THE GUITAR", "ROOTS HELD", "LOCKED WITH THE KICK" },
              { "SILENT", "HELD PADS" }, { "KICK WITH THE CHUGS", "PLAIN BACKBEAT" }, { "FALLING SQUEAL", "SILENT" } },
            // (0.140.0)
            { "DOTTED STREAM", { "DOTTED STREAM", "PUSHED THREES" }, { "ON THE DOTTED HITS", "ROOTS HELD", "LOCKED WITH THE KICK" },
              { "SOFT SIXTEENTH ARPEGGIO", "SILENT" }, { "KICK ON THE DOTTED HITS", "KICK WITH THE GUITAR" }, { "LINE ON THE DOTTED GRID", "SILENT" } },
            { "NEIGHBOUR TRILL WALL", { "FULL CHORDS EVERY SIXTEENTH", "CHORDS IN EIGHTHS, TRILL ON TOP" }, { "TRILL ROOT AND STEP BELOW", "ROOT SIXTEENTHS", "LOCKED WITH THE KICK" },
              { "HELD PADS", "SILENT" }, { "PLAIN BACKBEAT, OPEN HATS", "DOTTED KICK, OPEN HATS" }, { "TRILL ROOT AND STEP BELOW", "TRILL ROOT AND THIRD" } },
            { "TWO RUNG CHORDS A BAR", { "TWO RUNG CHORDS", "SECOND A THIRD UP" }, { "HELD ROOTS, PICKUP INTO EACH PHRASE", "WITH THE STRIKES", "LOCKED WITH THE KICK" },
              { "STRINGS DOUBLE THE CHORDS HIGH", "SILENT" }, { "CRASH ON BOTH STRIKES", "RIDE, CRASH ON ONE" }, {} },
            { "THREE DOTTED PUSHES", { "RING, THEN THREE PUSHES", "THREE PUSHES EVERY BAR" }, { "ON THE PUSHES", "ROOTS HELD", "LOCKED WITH THE KICK" },
              { "STRINGS HIGH, HELD", "SILENT" }, { "KICK ON THE PUSHES, RIDE OFF-BEATS", "HALF TIME" }, {} },
            { "FOUR ON THE FLOOR, DYAD RIFF", { "DYAD RIFF, 3+3+2 CHANGES", "DYAD RIFF EVERY BAR" }, { "SYNCOPATED SIXTEENTHS", "ROOT EIGHTHS", "LOCKED WITH THE KICK" },
              { "SILENT", "HELD PADS" }, { "FOUR ON THE FLOOR, OPEN HATS OFF-BEAT", "FOUR ON THE FLOOR, SNARE FILL EVERY EIGHT" }, {} },
            { "SPLIT ON THE AND OF THREE", { "SPLIT ON THE AND OF THREE", "SPLIT, SECOND HALF HELD" }, { "WITH THE GUITAR, WALK AT THE END", "ROOTS HELD", "LOCKED WITH THE KICK" },
              { "STRINGS CHANGE WITH THE GUITAR", "SILENT" }, { "KICK ON THE ACCENTS, RIDE EIGHTHS", "DOUBLED KICK" }, {} },
            { "TREMOLO DYADS OVER RUNG CHORDS", { "CHORDS RUNG IN HALVES", "CHORDS RUNG, THEN QUARTERS" }, { "ROOTS HELD", "ROOT EIGHTHS", "LOCKED WITH THE KICK" },
              { "CHOIR NOTE HELD", "SILENT" }, { "FLOOR TOM BEAT", "FLOOR TOM BEAT, CRASH ON ONE" }, { "TREMOLO DYADS", "TREMOLO ON THE ROOT" } },
            { "DOTTED CHORDS, HIGH TREMOLO NOTE", { "DOTTED CHORDS", "DOTTED CHORDS, RUNS AT THE END" }, { "DOTTED QUARTERS", "DOUBLES THE GUITAR", "LOCKED WITH THE KICK" },
              { "SILENT", "HELD PADS" }, { "CRASH EIGHTHS, DOTTED KICK", "RIDE EIGHTHS, DOTTED KICK" }, { "HIGH TREMOLO NOTE", "SILENT" } },
            { "THE RIFF IS THE CHORUS", { "CHROMATIC UNISON RIFF", "RIFF WITH STOPS" }, { "DOUBLES THE GUITAR", "ROOTS HELD", "LOCKED WITH THE KICK" },
              { "SILENT", "LOW DRONE" }, { "KICK ON THE RIFF, CHINA ACCENTS", "KICK ON THE RIFF, BACKBEAT" }, {} },
            { "HIGH TREMOLO DYAD OVER THE RIFF", { "GAPPED ROOT AND TRITONE", "GAPPED POWER CHORDS" }, { "DOUBLES THE GUITAR", "ROOTS HELD", "LOCKED WITH THE KICK" },
              { "SILENT", "LOW DRONE" }, { "KICK ON THE RIFF, HAT FOOT WITH IT", "KICK ON THE RIFF, BACKBEAT" }, { "HIGH DISSONANT TREMOLO", "HIGH TREMOLO FIFTH" } },
            { "HELD CHORDS IN 3+3+2", { "THREE HELD CHORDS", "THREE HELD, ALL ON THE BAR'S CHORD" }, { "WITH THE CHORDS", "ROOTS HELD", "LOCKED WITH THE KICK" },
              { "HELD PADS", "SILENT" }, { "KICK ON THE 3+3+2, CRASH", "HALF TIME" }, {} },
            { "DOTTED PEDAL CELL", { "SIX-SIXTEENTH CELL, FIXED TOP", "CELL, MUTED" }, { "ROOT PAIRS", "ROOTS HELD", "LOCKED WITH THE KICK" },
              { "TWO VOICINGS A BAR", "SILENT" }, { "KICK ON THE PAIRS, OPEN HATS OFF-BEAT", "RIDE BELL EIGHTHS" }, {} },
            { "FIXED SHAPE, CREEPING ROOT", { "RINGING ARPEGGIO, FIXED TOP", "FIXED TOP, CHORD ON ONE" }, { "WHOLE-BAR ROOTS", "DOUBLES THE GUITAR", "LOCKED WITH THE KICK" },
              { "SILENT", "HELD PADS" }, { "CHINA ON ONE, OPEN HATS", "CRASH AND KICK ON ONE" }, { "HIGH TWO-NOTE HOOK", "SILENT" } },
            { "CHROMATIC CHORDS UNDER A FIXED TREMOLO", { "HALF BAR STRUCK, HALF BAR GAP", "STRUCK, THEN HELD" }, { "WITH THE HITS", "ROOTS HELD", "LOCKED WITH THE KICK" },
              { "SILENT", "HELD PADS" }, { "KICK WITH THE HITS, SNARE ON THREE", "KICK WITH THE HITS, BACKBEAT" }, { "FIXED HIGH TREMOLO CHORD", "FIXED HIGH TREMOLO NOTE" } },
            { "HALF-NOTE CHORDS, OFF-BEAT OPEN HATS", { "CHORDS ON ONE AND THREE", "WHOLE-BAR CHORDS" }, { "HALVES", "ROOTS HELD", "LOCKED WITH THE KICK" },
              { "STRINGS LINE ON TOP", "SILENT" }, { "OFF-BEAT OPEN HATS", "OFF-BEAT OPEN HATS, RIDE" }, {} },
            { "HIT, HOLD, BURST INTO THE NEXT", { "HOLD, THEN THREE INTO THE NEXT", "HOLD, THEN FOUR INTO THE NEXT" }, { "DOUBLES THE GUITAR", "ROOTS HELD", "LOCKED WITH THE KICK" },
              { "HELD PADS", "SILENT" }, { "SYNCOPATED KICK, OPEN HAT EIGHTHS", "HALF TIME" }, {} },
            { "PUSH BAR, CELL BAR", { "PUSH BAR, CELL BAR", "CELL BARS ONLY" }, { "DOUBLES THE GUITAR", "ROOTS HELD", "LOCKED WITH THE KICK" },
              { "SILENT", "HELD PADS" }, { "KICK ON EVERY HIT, OPEN HATS OFF-BEAT", "STRAIGHT ROCK BEAT" }, {} },
            { "SYNCOPATED CHORDS WITH A PUSH BAR", { "SYNCOPATED, THEN A PUSH", "SYNCOPATED EVERY BAR" }, { "DOUBLES THE GUITAR", "ROOTS HELD", "LOCKED WITH THE KICK" },
              { "SILENT", "HELD PADS" }, { "TOMS UNDER THE PUSH", "CRASH ON ONE, STRAIGHT" }, {} },
            { "THREE-SIXTEENTH CELLS AFTER A HELD ONE", { "HELD, THEN THREES", "HELD, THEN THREES ON THE ROOT" }, { "BASS CELLS", "ROOTS HELD", "LOCKED WITH THE KICK" },
              { "SILENT", "LOW DRONE" }, { "KICK WITH THE CELLS", "STRAIGHT ROCK BEAT" }, {} },
            { "SHRINKING GROUPS", { "SHRINKING GROUPS", "SHRINKING GROUPS, HELD CHORDS ONLY" }, { "DOUBLES THE GUITAR", "ROOTS HELD", "LOCKED WITH THE KICK" },
              { "SILENT", "HELD PADS" }, { "KICK ON THE GROUPS, CRASH EACH", "BACKBEAT UNDER THE GROUPS" }, {} },
            { "HELD ROOTS CLIMBING, PUSHED LATE", { "ONE ROOT A BAR ON THREE", "ONE ROOT A BAR ON THE AND OF TWO" }, { "WITH THE GUITAR LATE", "ROOTS HELD", "LOCKED WITH THE KICK" },
              { "HIGH DOUBLE, THREE OCTAVES UP", "SILENT" }, { "CRASH ON EACH STRIKE, TOMS", "HALF TIME" }, {} },
            { "FALLING CELLS IN SIXES", { "FALLING THREE-NOTE CELLS", "FALLING CELLS, POWER CHORDS" }, { "DOUBLES THE GUITAR", "ROOTS HELD", "LOCKED WITH THE KICK" },
              { "SILENT", "LOW DRONE" }, { "PEDAL HAT, KICK ON THE CELLS", "CHINA ON THE CELLS" }, {} },
            { "FOUR EIGHTHS, THEN A PUSH", { "FOUR EIGHTHS, THEN A PUSH", "FOUR EIGHTHS, THEN HOLD" }, { "FIRST-HALF EIGHTHS", "ROOT AND OCTAVE EIGHTHS", "LOCKED WITH THE KICK" },
              { "HIGH PIANO PULSE", "STRINGS IN 3+3+2" }, { "FOUR EIGHTHS, KICK WITH THE PUSH", "HALF TIME" }, {} },
        };
        for (const auto& list : lists)
            if (t == list.name)
                switch (layer)
                {
                    case L::guitar: return list.guitar;
                    case L::bass: return list.bass;
                    case L::chords: return list.keys;
                    case L::drums: return list.drums;
                    case L::lead: return list.lead;
                    default: return {};
                }
        return {};
    }

    // (0.109.0) The breakdown types' options, lane by lane (the bass's always DOUBLES THE GUITAR, ROOTS HELD, LOCKED WITH
    // THE KICK; only HALF-TIME OPEN CHORDS has a lead list: the others' lead plays its own styles).
    juce::StringArray breakdownApproaches (const juce::String& type, ComposerLayer layer)
    {
        if (isRound3Type (type))
            return round3Approaches (type, layer);
        using L = ComposerLayer;
        const auto t = type.trim().toUpperCase();
        struct Lists { const char* name; juce::StringArray guitar, keys, drums, lead; };
        static const Lists lists[] {
            { "CHROMATIC CRAWL", { "CRAWL & HARMONICS", "CRAWL & RAKES", "PLAIN QUARTERS" }, { "HIGH HELD NOTES", "SILENT" }, { "SNARE EVERY TWO BARS", "HALF TIME" }, {} },
            { "HIT & HOLD, THEN CARPET", { "HOLD, THEN EIGHTHS", "HIT & HOLD ONLY", "MUTED EIGHTHS ONLY" }, { "SILENT", "LOW PAD" }, { "HALF TIME, THEN CARPET", "HALF TIME", "CARPET" }, {} },
            { "CHUG & SQUEAL", { "CHUGS & HELD SQUEAL", "CHUG PAIRS & STAB", "SQUEAL ON 2 AND 4" }, { "SILENT", "HELD PADS" }, { "KICK WITH THE CHUGS, RIDE", "KICK WITH THE CHUGS, OPEN HATS" }, {} },
            { "DOTTED TRITONE PUSH", { "SCRATCHES, THEN THE PUSH", "THE PUSH ONLY", "ROOT & TRITONE, SCRATCHES" }, { "SILENT", "HELD PADS" }, { "KICK ON THE PUSHES", "HALF TIME" }, {} },
            { "TRIPLET CLUSTER", { "TRIPLETS, THEN WIDER", "TRIPLETS ONLY" }, { "SILENT", "LOW DRONE" }, { "KICK WITH THE TRIPLETS", "HALF TIME" }, {} },
            { "GAPPED SIXTEENTHS", { "GAPS IN THE SIXTEENTHS", "CHUG STREAM & DARK STABS" }, { "SILENT", "LOW DRONE" }, { "KICK WITH THE CHUGS", "DOUBLE-KICK CARPET" }, {} },
            { "THREES & TWOS", { "3+3+2 STABS & CHUGS", "3+3+3+3+2+2" }, { "SILENT", "STABS ON THE GROUPS" }, { "KICK & CHINA ON THE GROUPS", "GROUPS, THEN CARPET IN TURN" }, {} },
            { "CALL & CHUG", { "BENT CALL, CHUG ANSWER", "OCTAVE STABS, WALK DOWN" }, { "SILENT", "HELD PADS" }, { "KICK WITH THE ANSWER", "HALF TIME" }, {} },
            { "HALF-TIME OPEN CHORDS", { "OPEN CHORDS, SPARSE", "OPEN CHORDS, THEN BUILD" }, { "HELD PADS", "SILENT" }, { "HALF TIME, RIDE", "HALF TIME, THEN BUILD" }, { "MELODY ON TOP", "SILENT" } },
            { "OFF-BEAT GALLOPS", { "GALLOP BURSTS & SQUEAL", "GALLOP BURSTS" }, { "SILENT", "LOW DRONE" }, { "DOUBLE KICK ON THE GALLOPS", "HALF TIME" }, {} },
            // (0.122.0) The rock songs' breakdowns (Composer.cpp's RockSection writes them).
            { "ONE BAR OF CHUGS, THREE OF AIR", { "CHUGS, HITS, AIR", "AND A ROCKING CELL THE SECOND TIME" }, { "SILENT", "LOW DRONE" }, { "RIDE KEEPS TIME, THEN A BUILD", "RIDE KEEPS TIME" }, {} },
            { "CHUGS UNDER SPARSE HITS", { "EIGHTHS & NEIGHBOURS, HIGH FIGURE", "EIGHTHS & NEIGHBOURS" }, { "SILENT", "LOW DRONE" }, { "HITS IN TURN, THEN A BUILD", "HITS IN TURN" }, {} },
            { "DOUBLE-HIT UNISON RIFF", { "DOUBLE HITS & RUNS", "DOUBLE HITS ONLY" }, { "SILENT", "LOW DRONE" }, { "KICK WITH THE HITS, OPEN HATS", "KICK WITH THE HITS, HALF TIME" }, { "TRILL IN THE SECOND HALF", "SILENT" } },
            { "ARPEGGIO, THEN THE RIFF UNDER IT", { "OUT, THEN THE RIFF HALFWAY", "THE RIFF FROM A QUARTER IN" }, { "ARPEGGIO IN EIGHTHS", "ARPEGGIO IN SIXTEENTHS" }, { "OUT, THEN WITH THE RIFF", "OUT, THEN HALF TIME" }, { "ARPEGGIO AN OCTAVE UP", "SILENT" } },
        };
        for (const auto& list : lists)
            if (t == list.name)
                switch (layer)
                {
                    case L::guitar: return list.guitar;
                    case L::bass: return { "DOUBLES THE GUITAR", "ROOTS HELD", "LOCKED WITH THE KICK" };
                    case L::chords: return list.keys;
                    case L::drums: return list.drums;
                    case L::lead: return list.lead;
                    case L::melody: return {};
                }
        return {};
    }

    // (0.102.0) The pre-chorus types' options, lane by lane (the bass's last always LOCKED WITH THE KICK; none: the
    // lane plays its own styles).
    namespace
    {
        struct Round3Lists { const char* name; juce::StringArray guitar, bass, keys, drums, lead, acoustic; };   // (0.194.0: acoustic)
        const std::vector<Round3Lists>& round3Lists()
        {
            static const std::vector<Round3Lists> lists {
                // (0.141.0) Pre-choruses.
                { "KICK OUT, LOW TREMOLO", { "LOW TREMOLO, ROCKING HALF STEP", "LOW TREMOLO ON THE ROOT" }, { "TWO HELD ROOTS A BAR", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "NO KICK, HATS AND SNARE", "NO KICK, RIDE AND SNARE" }, {} },
                { "UNISON ROCKING RIFF", { "ROCKING RIFF", "ROCKING RIFF IN OCTAVES" }, { "DOUBLES THE GUITAR", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "ROCK BEAT, OPEN HATS", "STRAIGHT ROCK, CLOSED HATS" }, {} },
                { "RING & STAB UNDER CYMBAL EIGHTHS", { "RING AND STAB", "RING ONLY" }, { "ROOTS HELD", "DOUBLES THE GUITAR", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "CYMBAL EIGHTHS, SPARSE KICK", "RIDE EIGHTHS, SPARSE KICK" }, { "HIGH BENT NOTE", "SILENT" } },
                { "UNISON EIGHTHS BUILD", { "FULL CHORDS IN EIGHTHS", "CHORDS IN EIGHTHS, HIGH DYADS AT THE END" }, { "ROOT EIGHTHS", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "KICK, SNARE AND FLOOR TOM ON EVERY EIGHTH", "SNARE EIGHTHS, THEN SIXTEENTHS" }, {} },
                { "TREMOLO PEDAL, THEN OCTAVE PUMP", { "TREMOLO, CHORDS, THEN THE PUMP", "OCTAVE PUMP ONLY" }, { "HELD, THEN THE PUMP", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "SWELLS, TOMS, THEN THE PUMP", "PUMP ALL THROUGH" }, {} },
                { "PAIRS IN 3+3+2, RING BAR", { "PAIRS IN 3+3+2, THEN A RING BAR", "PAIRS EVERY BAR" }, { "DOUBLES THE GUITAR", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "KICK ON THE PAIRS", "HALF TIME, SNARE ON THREE" }, {} },
                { "OCTAVES ROCKING TO THE TRITONE", { "OCTAVES TO THE TRITONE", "OCTAVES ON THE ROOT" }, { "DOUBLES THE GUITAR", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "PUSHED KICK, OPEN HAT EIGHTHS", "CRASH ON ONE, OPEN HATS" }, {} },
                // (0.141.0) Post-choruses and interludes.
                { "DOWN TO THE LOOP", { "HIGH OCTAVE BURSTS", "OUT" }, { "TRESILLO ROOTS", "OUT", "LOCKED WITH THE KICK" },
                  { "ONE-NOTE ARPEGGIO WITH A RISING TAG", "SEQUENCED SYNTH BASS" }, { "INDUSTRIAL BROKEN BEAT", "CLOSED HATS ONLY" }, {} },
                { "HATS AND ROOTS", { "TWO HIGH NOTES A BAR", "OUT" }, { "CHORUS ROOTS IN HALVES", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "BUSY CLOSED HATS ONLY", "HATS AND A KICK ON ONE" }, {} },
                { "HITS ON FOUR", { "HIT ON FOUR, RING", "HIT ON ONE AND FOUR" }, { "WITH THE HITS", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "KICK AND CRASH ON FOUR, HATS", "KICK AND CRASH ON FOUR, RIDE" }, {} },
                { "UNISON CHROMATIC RUNS", { "CHROMATIC SIXTEENTH RUNS", "RUNS, THEN QUARTER HITS" }, { "DOUBLES THE GUITAR", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "KICK PAIRS, DOTTED SNARE", "KICK WITH THE RUNS" }, {} },
                { "DOTTED NOTE OVER THE RIFF", { "HIGH NOTE EVERY DOTTED EIGHTH", "DOTTED HIGH DYADS" }, { "SIXTEENTH PEDAL RIFF", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "RIDE BELL, BACKBEAT", "CHINA AND SPLASH" }, {} },
                { "SNARE ONLY ON FOUR AND FOUR-AND", { "HELD TWO BARS, HIGH STABS ANSWER", "HELD TWO BARS" }, { "EIGHTHS WITH A SKIP", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "SNARE ON FOUR AND FOUR-AND", "SNARE ON FOUR, CRASH ON ONE" }, {} },
                // (0.142.0) Bridges.
                { "CLEAN FIGURE, THEN DISTORTED", { "CLEAN FIGURE, THEN DISTORTED", "DISTORTED FROM THE START" }, { "ROOT EIGHTHS", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "CLEAN FIGURE ON THE KEYS", "SILENT" }, { "KICK ALONE, THEN HATS, THEN A ROLL", "FOUR ON THE FLOOR, HATS" }, {} },
                { "TOM OSTINATO, BAND THIN", { "HIGH HELD NOTE, LOW STAB EVERY FOUR", "OUT" }, { "IN THREE STAGES", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SLOW TWO-NOTE LINE", "SILENT" }, { "TWO-TOM OSTINATO", "TOMS AND KICK ONLY" }, {} },
                { "TOMS DOUBLE THE PEDAL", { "MUTED PEDAL BURSTS", "BURSTS, SLOW LINE FROM HALFWAY" }, { "DOUBLES THE GUITAR", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "TOMS ON THE BURSTS, THEN THE KIT", "TOMS ON THE BURSTS ONLY" }, {} },
                { "DOMINANT PEDAL BUILD", { "PEDAL ON FIVE IN THREE STAGES", "PEDAL ON FIVE IN SIXTEENTHS" }, { "FIVE HELD, THEN SIXTEENTHS", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SOFT HIGH TRILL IN THE MIDDLE", "SILENT" }, { "HALF TIME, SIXTEENTHS, THEN CARPET AND ROLL", "BUILDING SNARE" }, {} },
                { "TREMOLO CLUSTER OVER OPEN CHORDS", { "OPEN ADD-NINE CHORDS RUNG", "SUS CHORDS RUNG" }, { "HIGH BASS IN QUARTERS AND EIGHTHS", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "BROKEN BEAT, OUT IN THE SECOND HALF", "BROKEN BEAT ALL THROUGH" }, { "HIGH HALF-STEP CLUSTER TREMOLO", "SILENT" } },
                { "PIANO AND CHOIR ALONE", { "OUT", "ONE CHORD TO END" }, { "OUT", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "PIANO QUARTERS, THEN A REST", "CHOIR HOLDS THE CHORD" }, { "OUT, A SNARE ROLL TO END", "OUT" }, {} },
                { "TRESILLO BOTH HALVES", { "TRESILLO BOTH HALVES", "TRESILLO, NEXT CHORD IN THE SECOND HALF" }, { "DOUBLES THE GUITAR", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "KICK ON THE FIRST HALF, SNARE AND CRASH ON THE SECOND", "HALF TIME, RIDE" }, {} },
                { "BASS ALONE, DOTTED", { "OUT", "CHORD ON THE ONE EVERY FOUR" }, { "DOTTED DOUBLE STOPS", "PAIRS IN 3+3+2", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "OUT, THEN TRIBAL", "TRIBAL ALL THROUGH" }, {} },
                { "RIFF ON THE FOUR, NO BACKBEAT, THEN HOME", { "RIFF ON THE FOUR, THEN HOME", "RIFF ON THE BAR'S CHORD" }, { "DOUBLES THE GUITAR", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "KICK ON THE RIFF, RIDE, THEN THE BACKBEAT", "BACKBEAT ALL THROUGH" }, {} },
                { "BASS HOLDS THE GRID, THE BAND CARVES IT", { "PAIRS, THEN CARVED", "CARVED ALL THROUGH" }, { "PAIRS ALL THROUGH", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "SNARE WITH THE GUITAR, KICK IN THE HOLES", "KICK WITH THE GUITAR" }, {} },
                { "DRUMS DROP OUT, THE BAND CARRIES", { "CHORDS IN EIGHTHS, GROWING", "CHORDS IN EIGHTHS" }, { "ROOT EIGHTHS", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "BEAT, THEN OUT AFTER TWO AND A HALF BARS", "BEAT ALL THROUGH, OUT IN THE LAST BAR" }, {} },
                // (0.142.0) Breakdowns.
                { "FOUR ON THE FLOOR, NO SNARE", { "NEARLY OUT: HELD NOTE, THEN A MUTED PULSE", "HELD HIGH NOTES ONLY" }, { "WHOLE NOTE, THEN 3+3+2", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "FOUR ON THE FLOOR, NO SNARE", "FOUR ON THE FLOOR, HATS ONLY" }, {} },
                { "OCTAVE PUMP WALL", { "OCTAVE PUMP", "OCTAVE PUMP IN SIXTEENTHS" }, { "DOUBLES THE GUITAR", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "KICK EIGHTHS, SNARE AND CRASH ON EVERY BEAT", "KICK SIXTEENTHS, CRASH QUARTERS" }, {} },
                { "BASS RIFF ALONE, GHOST GROOVE JOINS", { "OUT, HIGH PINGS ON THREE", "OUT" }, { "3+3+2 RIFF ALONE", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "OUT, THEN A GHOST GROOVE", "GHOST GROOVE ALL THROUGH" }, {} },
                { "SEVEN-BEAT RIFF ACROSS THE BAR", { "SEVEN-BEAT RIFF", "FOUR AND THREE" }, { "DOUBLES THE GUITAR", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "STEADY BACKBEAT UNDER IT", "KICK WITH THE RIFF" }, {} },
                { "KEYS ALONE, THEN RINGING HITS", { "OUT, THEN CHORDS RUNG TWO BARS", "CHORDS RUNG FROM THE START" }, { "OUT, THEN ROOTS HELD", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "KEYS ALONE, THEN UNDER THE BAND", "KEYS ALONE, THEN OUT" }, { "A HIT, THEN HALF TIME", "HALF TIME FROM THE START" }, {} },
                // (0.143.0) Intros.
                { "HOOK KEPT, BAND BUILT UNDER IT", { "OUT, THEN THE RIFF AT THE LANDING", "LOW PEDAL, THEN THE RIFF" }, { "WHOLE NOTES, THEN A SIXTEENTH PEDAL", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "HOOK ALONE, KEPT ON TOP", "HIGH EIGHTHS HOOK" }, { "IN BEFORE THE BASS, THEN 3+3+2", "HATS FIRST, THEN THE GROOVE" }, {} },
                { "RIFF GROWS FROM THE RIDE", { "STAB, HALF THE RIFF, THEN ALL OF IT", "RIFF FROM HALFWAY" }, { "DOUBLES THE GUITAR", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "RIDE SIXTEENTHS, THEN THE KIT", "RIDE SIXTEENTHS ONLY" }, {} },
                { "TOM GROOVE ALONE, THEN THE RIFF", { "STABS AFTER THE BEAT, THEN THE RIFF", "RIFF FROM THE START" }, { "DOUBLES THE GUITAR", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "TOMS AND KICK IN 3+3+2, THEN THE BEAT", "TOMS ALL THROUGH" }, {} },
                { "TOMS ON THE CELL", { "ROOT AND DYAD ON THE CELL", "DYADS ONLY ON THE CELL" }, { "DOUBLES THE GUITAR", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "TOMS ON THE CELL", "TOMS ON THE CELL, THEN THE BEAT" }, {} },
                { "PADS, THEN THE MACHINE LOOP", { "OUT", "ONE SWELLED CHORD AT THE END" }, { "OUT", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "PADS, THEN A PIANO OSTINATO", "PADS ALL THROUGH" }, { "OUT, THEN THE LOOP", "OUT, THE LOOP IN THE LAST BAR" }, {} },
                { "HEARTBEAT KICK", { "QUIET SWELLS", "OUT" }, { "OUT", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "TREMOLO NOTE FROM A QUARTER IN", "LOW DRONE" }, { "HEARTBEAT, THEN TOMS", "HEARTBEAT ONLY" }, {} },
                { "DRONE, DRUMS, THEN THE RIFF", { "HELD CLASH, THEN THE RIFF", "RIFF FROM HALFWAY" }, { "OUT, THEN WITH THE RIFF", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "OUT, HATS IN SIXTEENTHS, THEN THE BEAT", "HATS, THEN THE BEAT" }, {} },
                { "KEYS ALONE, THEN THE RIFF", { "OUT, THEN THE RIFF", "OUT, THEN RUNG CHORDS" }, { "OUT, THEN ROOTS HELD", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SIXTEENTH KEYS FIGURE, THEN UNDER THE BAND", "SIXTEENTH KEYS FIGURE, THEN OUT" }, { "OUT, THEN RIDE AND HATS", "OUT, THEN THE BEAT" }, {} },
                // (0.143.0) Outros.
                { "UNISON LINE TO THE END", { "UNISON LINE, ANSWERED BY CHORDS", "LINE ALL THROUGH" }, { "DOUBLES, THEN HELD ROOTS", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "BACKBEAT, CRASHES ON THE ANSWERS", "BACKBEAT, TOM FILL TO END" }, {} },
                { "DOTTED-EIGHTH HIT CHAIN", { "HITS EVERY THREE SIXTEENTHS", "CHAIN IN THE LAST BARS ONLY" }, { "WITH THE PUSHES", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "KICK AND CRASH ON EVERY HIT", "KICK ON THE HITS, TOMS BETWEEN" }, {} },
                { "UNISON CLIMB TO THE END", { "CLIMB IN SIXTEENTHS", "CLIMB IN EIGHTHS" }, { "DOUBLES THE GUITAR", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "KICK ON EVERY SIXTEENTH BY THE END", "KICK EIGHTHS, CRASHES ON THE BEATS" }, {} },
                { "THREE DOTTED PUSHES, THEN RING", { "RIFF, THEN THREE PUSHES AND RING", "TWO PUSHES, THEN RING" }, { "WITH THE PUSHES", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "STRINGS HOLD THE LAST CHORD", "SILENT" }, { "CRASH ON EACH PUSH", "RIDE, THEN CRASH ON EACH PUSH" }, {} },
                { "HITS AT BOTH ENDS", { "HITS ON 1, 1-AND, 4, 4-AND", "HITS, THEN A HELD CHORD" }, { "WITH THE HITS AT BOTH ENDS", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "KICK AND SNARE WITH THE HITS", "KICK WITH THE HITS, SNARE ON THREE" }, {} },
                { "CHANT OVER A PEDAL BURST", { "PEDAL BURST", "PEDAL BURST, OCTAVES" }, { "WITH THE BURST", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "CHOIR CLIMBS A NOTE A BAR", "SILENT" }, { "SAMPLE HITS ON 1 AND 3, CRASH FILL", "BACKBEAT UNDER THE BURST" }, {} },
                { "BAND DROPS TO PADS AND PIANO", { "STOP ON A SPLASH, THEN THE TONIC HELD", "OUT" }, { "TONIC HELD, THEN OUT", "OUT", "LOCKED WITH THE KICK" },
                  { "STRINGS PULSE AND HIGH PIANO", "PADS ALONE" }, { "A SPLASH, THEN OUT", "OUT" }, {} },
                { "TOM WALL UNDER THE LAST CHORD", { "RIFF, THEN THE LAST CHORD HELD", "LAST CHORD HELD ALL THROUGH" }, { "RIFF, THEN HELD", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "KICK AND FLOOR TOM ON EVERY SIXTEENTH", "TOM WALL ALL THROUGH" }, {} },
                // (0.151.0) Round four's intros and outros.
                { "SNARE-ROLL GROOVE, THE BAND JOINS", { "RIFF, THEN OCTAVE SIXTEENTHS", "RIFF FROM A QUARTER IN" }, { "DOUBLES THE GUITAR", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "SNARE SIXTEENTHS, THEN THE GROOVE", "SNARE SIXTEENTHS ALL THROUGH" }, {} },
                { "HYMN, THEN DOUBLE KICK UNDER IT", { "OUT, THEN HITS AND PICKUPS", "HITS AND PICKUPS" }, { "DOUBLES THE GUITAR", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "HYMN CHORDS", "HELD PADS" }, { "TIMPANI, THEN DOUBLE KICK", "DOUBLE KICK ALL THROUGH" }, {} },
                { "QUARTER STRUMS OVER AN OFF-SIXTEENTH SNARE", { "QUARTER STRUMS, A HIGH TONE ON TWO", "QUARTER STRUMS" }, { "OUT", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "OFF-SIXTEENTH SNARE, PEDAL HAT", "OFF-SIXTEENTH SNARE, RIDE" }, {} },
                { "SIDE STICK AND HATS ON THE RIFF", { "THE RIFF ON THE ROOT", "THE RIFF IN OCTAVES" }, { "OUT", "DOUBLES THE GUITAR", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "SIDESTICK AND CLOSED HATS ON THE RIFF, SHAKER", "SIDESTICK AND CLOSED HATS ON THE RIFF" }, {} },
                { "HAND PERCUSSION ALONE, THEN THE RIFF", { "OUT, THEN THE MUTED RIFF", "THE MUTED RIFF" }, { "OUT, THEN WITH THE KIT", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "HAND PERCUSSION, THEN THE KIT", "HAND PERCUSSION ONLY" }, {} },
                { "ONE CHORD STRUMMED 3+3+3+3+4, RIFF JOINS", { "STRUM, THEN THE RIFF UNDER IT", "STRUM ALL THROUGH" }, { "BASS OUT, THEN THE RIFF", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "OUT, THEN THE GROOVE", "STRUM ACCENTS ON THE KICK" }, {} },
                { "RIFF ALONE, SIXTEENTH ROOT PEDAL JOINS", { "THE RIFF, ALONE AT FIRST", "THE RIFF, AN OCTAVE ADDED LATE" }, { "BASS OUT, THEN SIXTEENTH ROOTS", "ROOT SIXTEENTHS FROM THE START", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "HATS, THEN THE KICK", "HATS AND SNARE ON FOUR" }, {} },
                { "SWELLS, THEN A FIXED HIGH FIGURE, THE KIT LAST", { "SWELLS, THEN THE HIGH FIGURE", "HIGH FIGURE ALL THROUGH" }, { "OUT, THEN EIGHTHS", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "HATS, THEN THE KIT LAST", "HATS FROM A QUARTER IN" }, {} },
                { "BURSTS OFF THE BEAT TO THE END", { "BURSTS OFF THE BEAT, OCTAVE STABS", "BURSTS OFF THE BEAT" }, { "DOUBLES THE GUITAR", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "KICK AND CRASH ON THE BURSTS", "KICK ON THE BURSTS, BACKBEAT" }, {} },
                { "BASS RIFF ALONE TO THE END", { "OUT", "ONE CHORD HELD OVER IT" }, { "THE BASS RIFF", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "OUT", "A KICK ON EACH ONE" }, {} },
                { "CALL BAR, ANSWER BAR, CUT", { "CALL AND ANSWER, CUT", "CALL BARS, CUT" }, { "DOUBLES THE GUITAR", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "CALL, ANSWER, SNARE EIGHTHS", "CALL AND ANSWER, CRASH" }, {} },
                { "OSTINATO AND BEAT TO THE END", { "OUT", "CHORDS ON ONE" }, { "OUT", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "TWO-NOTE EIGHTHS TO THE END", "TWO-NOTE EIGHTHS, ALONE AT THE END" }, { "THE GROOVE TO THE END", "THE GROOVE, OUT AT THE END" }, {} },
                // (0.150.0) Round four's bridges and breakdowns.
                { "PARALLEL CLASH OVER THE BASS", { "CLASH SHAPE A HALF STEP OVER THE BASS", "CLASH SHAPE ON THE BEATS" }, { "CHROMATIC EIGHTHS ROUND THE ROOT", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "HALF TIME, PUSHED KICK, CRASH EIGHTHS", "HALF TIME, PUSHED KICK, RIDE" }, {} },
                { "ORCHESTRA ALONE, THEN THE WALL", { "OUT, THEN ROOT SIXTEENTHS", "ROOT SIXTEENTHS ALL THROUGH" }, { "BASS OUT, THEN SIXTEENTHS", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "STRINGS AND CHOIR, THEN THE PEDAL", "HELD PADS" }, { "OUT, THEN KICK PAIRS IN THREES", "KICK PAIRS IN THREES" }, {} },
                { "SNARE CARPET OVER THE FLOOR", { "OUT", "CHORDS FROM HALFWAY" }, { "BASS OUT, THEN ROOTS HALFWAY", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "ONE-NOTE SIXTEENTH LOOP, PIANO HALFWAY", "ONE-NOTE SIXTEENTH LOOP" }, { "SNARE CARPET, KICK EIGHTHS AT THE END", "SNARE CARPET, FOUR ON THE FLOOR" }, {} },
                { "LONG PULSE BUILD", { "HIGH DYAD EIGHTHS, MOVING LOWER VOICE", "HIGH DYAD EIGHTHS, FIXED" }, { "OUT, WHOLE NOTES, THEN EIGHTHS", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "OUT, THEN HELD", "SILENT" }, { "KICK QUARTERS, SNARE BY STAGES", "KICK QUARTERS ONLY" }, {} },
                { "PAIRS EVERY THREE UNDER A HELD CHORD", { "LOW PAIRS UNDER A HIGH CHORD", "LOW PAIRS ONLY" }, { "DOUBLES THE GUITAR", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "HELD PADS", "SILENT" }, { "KICK ON THE PAIRS, SNARE ON 3", "KICK ON THE PAIRS, BACKBEAT" }, {} },
                { "THE HOOK'S RHYTHM ON LOW CHORDS", { "HOOK RHYTHM ON I AND FLAT II", "HOOK RHYTHM ON THE CHORDS" }, { "EIGHTHS UNDER THE HOOK", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "KICK 1 AND 3-AND, GHOSTED BACKBEAT", "CRASH QUARTERS, BACKBEAT" }, {} },
                { "DOUBLED HITS ON ONE AND TWO, THEN HOLD", { "DOUBLED HITS, THEN HOLD", "DOUBLED HITS, HIGH OCTAVE" }, { "QUARTERS ON ONE AND TWO", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "HITS WITH THE GUITAR, A SNARELESS PAIR", "HITS WITH THE GUITAR" }, {} },
                { "BURSTS OF FIVE, LAYERED", { "BURSTS, FOURS, THEN THE STRUM", "BURSTS OF FIVE ONLY" }, { "DOUBLES THE GUITAR", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "KICK ON THE BURSTS, BACKBEAT LATE", "KICK ON THE BURSTS, SNARE ON 3" }, {} },
                { "BELL GROOVE UNDER A TWO-CHORD DRONE", { "ROOT-FIVE-NINE RUNG ON ONE", "ROOT-FIVE-NINE IN EIGHTHS" }, { "WHOLE NOTES ON THE DRONE", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "RIDE BELL GROOVE", "RIDE BELL, KICK ON ONE" }, {} },
                { "HIGH CHROMATIC FALL OVER THE CHUG CELL", { "BASS FIRST, THEN THE HIGH FALL", "HIGH FALL ALL THROUGH" }, { "THE CHUG CELL", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "PAD ON THE CELL", "SILENT" }, { "KICK ON THE CELL, SNARE MID-BAR", "KICK ON THE CELL, BACKBEAT" }, {} },
                { "TRIBAL TOMS, DOTTED OCTAVES", { "ROOT OCTAVES, TWO FIGURES IN TURN", "DOTTED OCTAVES" }, { "DOUBLES THE GUITAR", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "HIGH TONES ON THE DOTTED QUARTERS", "SILENT" }, { "KICK QUARTERS, TRIBAL TOMS", "TRIBAL TOMS ONLY" }, {} },
                { "UNISON STABS OVER HATS ONLY", { "UNISON STABS, TWO FIGURES", "UNISON STABS ON THE FIRST FIGURE" }, { "DOUBLES THE GUITAR", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "STABS WITH THE GUITAR", "SILENT" }, { "HATS ONLY, THREE HITS TO END", "PEDAL AND CLOSED HATS ONLY" }, {} },
                { "EIGHTHS WITH AIR AT BOTH ENDS", { "EIGHTHS, THEN EIGHTHS WITH AIR", "EIGHTHS WITH AIR EVERY BAR" }, { "DOUBLES THE GUITAR", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "KICK 1, 3, 3-AND, CRASH EVERY TWO", "KICK 1, 3, 3-AND, HATS" }, {} },
                { "ARPEGGIO UP AN OCTAVE, BASS STEPPING DOWN", { "ARPEGGIO UP AN OCTAVE", "ARPEGGIO IN SIXTEENTHS UP AN OCTAVE" }, { "STEPPING DOWN A BAR AT A TIME", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "STRINGS HELD", "SILENT" }, { "OUT, A SNARE PICKUP TO END", "OUT" }, {} },
                { "HALF-BAR CHUGS, HALF STEP EVERY FOURTH", { "HALF-BAR CHUGS", "HALF-BAR CHUGS, A HIGH FIGURE ON TOP" }, { "DOUBLES THE GUITAR", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "DOUBLE KICK WITH THE CHUGS, CRASHES", "KICK WITH THE CHUGS, SNARE ON 3" }, {} },
                { "PAIR STABS, THEN THE THREES", { "PAIR STABS, THEN TREMOLO CHORDS", "PAIR STABS ONLY" }, { "DOUBLES THE GUITAR", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "OCTAVE TREMOLO ON TOP", "SILENT" }, { "PAIRS, THEN SNARE AND KICK IN THREES", "PAIRS WITH THE GUITAR" }, {} },
                { "QUIET FALLING CELL OVER A LAMENT BASS", { "FALLING CELL IN SIXTEENTHS", "FALLING CELL IN EIGHTHS" }, { "LAMENT, A NOTE A BAR", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "THE CELL IN EIGHTHS", "SILENT" }, { "OUT", "SOFT KICK ON ONE" }, {} },
                { "HIGH NOTE TREMOLO OVER A HALF-TIME CHUG", { "HALF-TIME CHUG, HIGH TREMOLO", "HALF-TIME CHUG ONLY" }, { "DOUBLES THE GUITAR", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "HALF TIME WITH THE CHUG, TOM PICKUPS", "HALF TIME WITH THE CHUG" }, {} },
                // (0.185.0) Round six's intros and outros.
                { "THE SAME CELL IN CANON", { "THE CELL IN CANON, THREE VOICES", "THE CELL IN CANON, TWO VOICES" }, { "OUT TWO BARS, THEN ROOT STABS", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "HAT SIXTEENTHS, KICK EVERY OTHER BAR", "HAT SIXTEENTHS, BACKBEAT FROM HALFWAY" }, {} },
                { "TOM BURSTS UNDER THE HALF-STEP RIFF", { "ROCKING HALF-STEP CELL", "ROCKING CELL, POWER CHORDS FROM HALFWAY" }, { "OUT, THEN WITH THE RIFF", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "TOM BURSTS, NO KICK OR SNARE", "TOM BURSTS, THEN THE FULL KIT" }, {} },
                { "OSTINATO WITH GUITAR-AND-KICK HITS", { "HITS WITH THE KICK, THEN ONE CHORD HELD", "SCATTERED HITS WITH THE KICK" }, { "DOUBLES THE GUITAR", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "THREE-NOTE CHROMATIC OSTINATO", "CHROMATIC OSTINATO IN OCTAVES" }, { "KICK AND SPLASH ON THE HITS, THEN HALF TIME", "KICK AND SPLASH ON THE HITS" }, {} },
                { "CLAP CLAVE OVER SIXTEENTH HATS", { "OUT", "CHORDS FROM HALFWAY" }, { "OUT", "BASS PICKUP INTO THE NEXT", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "CLAP CLAVE, SIXTEENTH HATS", "CLAP CLAVE, THE KIT FROM HALFWAY" }, {} },
                { "HORN LINE ALONE, CRASH ON ONE", { "OUT", "OUT, THE BAND IN AT THE END" }, { "OUT", "IN ON THREE OF THE LAST BAR", "LOCKED WITH THE KICK" },
                  { "HORN LINE IN OCTAVES", "HORN LINE, ONE OCTAVE" }, { "CRASH ON THE FIRST ONE ONLY", "CRASH ON ONE, THE KIT IN AT THE END" }, {} },
                { "TWO ROOTS AND A RUNG CHORD", { "TWO ROOTS AND A FIXED ADD9", "TWO ROOTS AND A CHORD THAT FOLLOWS" }, { "BASS OUT, THEN ROOTS HALFWAY", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "OUT", "CLOSED HATS ONLY" }, {} },
                // (0.184.0) Round six's bridges and breakdowns.
                { "BASS ARPEGGIO IN THREES, THE KIT CREEPS IN", { "OUT, THEN A SIXTEENTH LINE", "SIXTEENTH LINE ALL THROUGH" }, { "ARPEGGIO IN THREES", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "CRASH, THEN RIDE CREEPS IN", "RIDE EIGHTHS, KICK IN THREES" }, {} },
                { "ONE HIT, PICKED SINGLE LINE, HATS ONLY", { "PICKED PEDAL LINE, THE SECOND JOINS", "PICKED PEDAL LINE ALONE" }, { "ONE HIT, THEN EIGHTHS HALFWAY", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "HATS AND RIDE ONLY, THEN TOMS CLIMB", "HATS AND RIDE EIGHTHS ONLY" }, {} },
                { "STICKS IN CLUSTERS, KICK QUARTERS, NO SNARE", { "SINGLE-NOTE RIFF, STAB BAR EVERY FOURTH", "THE SINGLE-NOTE LINE ALONE" }, { "ROOT QUARTERS UNDER THE RIFF", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "STICK CLUSTERS, KICK QUARTERS", "KICK QUARTERS, HATS, NO SNARE" }, {} },
                { "KICK AND SIDESTICK ON ONE AND THREE, GUITARS OUT", { "OUT", "ONE CHORD A BAR, SOFT" }, { "ROOT HALF NOTES", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "THE LINE IN OCTAVES", "HELD PADS" }, { "KICK AND SIDESTICK ON ONE AND THREE", "KICK AND SIDESTICK, HATS EIGHTHS" }, {} },
                { "BASS A STEP UNDER, CLUSTER TREMOLO JOINS", { "OUT, THEN A CLUSTER TREMOLO", "CLUSTER TREMOLO ALL THROUGH" }, { "A STEP UNDER THE KEY", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "BROKEN KICK, SNARE ON TWO AND FOUR, STOP", "BACKBEAT, CLOSED HATS" }, {} },
                { "HELD CHORDS OVER A SIXTEENTH BASS PEDAL, NO SNARE", { "CHORD RUNG, ROOT STABS UNDER IT", "CHORD RUNG EACH BAR" }, { "SIXTEENTH PEDAL, FOURTH BAR MOVES", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "KICK ON ONE, RIDE AND CRASH PUSHES, NO SNARE", "KICK ON ONE, RIDE QUARTERS, NO SNARE" }, {} },
                { "OCTAVES IN 2+1 CELLS OVER SIXTEENTH ROOTS", { "TONIC OCTAVES IN 2+1 CELLS", "OCTAVES IN 2+1 CELLS ON EACH ROOT" }, { "ROOT SIXTEENTHS", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "KICK FIGURE, CRASH EIGHTHS, SNARE TWO AND FOUR", "BACKBEAT, CLOSED HATS" }, {} },
                { "RIDE AND BASS SIXTEENTHS UNDER A CLEAN ARPEGGIO", { "CLEAN ARPEGGIO, A HIGH NOTE HELD", "CLEAN SIXTEENTH ARPEGGIO" }, { "ROOT SIXTEENTHS", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "RIDE SIXTEENTHS, THEN THE GROOVE", "RIDE SIXTEENTHS, CRASH ON ONE" }, {} },
                { "EIGHTH CHORDS WALKING THE HALF STEPS", { "EIGHTH POWER CHORDS WALKING HALF STEPS", "THE WALK AS MUTED SINGLES" }, { "DOUBLES THE GUITAR", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "KICK AND CRASH WITH THE WALK", "BACKBEAT, CLOSED HATS" }, {} },
                { "FIVE-SIXTEENTH BURSTS UNDER A PICKED ARPEGGIO", { "BURSTS OF FIVE, PICKED ARPEGGIO OVER", "FIVE-SIXTEENTH BURSTS ALONE" }, { "DOUBLES THE GUITAR", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "KICK BURSTS, SNARE ON EVERY BEAT, CRASH EIGHTHS", "KICK BURSTS, BACKBEAT" }, {} },
                { "HALF-STEP FALL OVER THE OPEN ROOT", { "HALF-STEP FALL, THE SECOND GUITAR DOUBLES", "HALF-STEP FALL, ONE GUITAR" }, { "DOUBLES THE GUITAR", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "HALF TIME, KICK ON THE OPEN ROOTS", "BACKBEAT, CLOSED HATS" }, {} },
                // (0.197.0) Round seven's bridges and breakdowns: the acoustic-led ones list the ACOUSTIC lane's options last.
                { "DOWN TO THE ACOUSTIC", { "OUT", "ONE CHORD RUNG IN THE LAST BAR" }, { "OUT, THEN THE ROOT ON ONE", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "STRINGS SWELL OVER THE LAST TWO BARS", "SILENT" }, { "HATS AND SHAKER JOIN, KICK EVERY FOURTH BAR", "SHAKER ALONE FROM HALFWAY" }, {},
                  { "FINGERPICKING, THE LAST BAR RUNG", "SOFT FLICK STRUM, THE LAST BAR RUNG" } },
                { "HIGH ARPEGGIO OVER A HELD STRUM", { "THE HIGH PICKING ON THE ELECTRIC", "OUT" }, { "OUT, ROOTS IN THE SECOND HALF", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "CRASH ON EACH TONIC STRUM ONLY", "SHAKER EIGHTHS IN THE SECOND HALF" }, {},
                  { "TONIC STRUM, HIGH PICKING, THEN THE TIED STRUM", "TONIC STRUM, HIGH PICKING ALL THROUGH" } },
                { "PICKED UNISON ARPEGGIO, DRUMS OUT", { "OUT", "SOFT CHORD ON EACH ONE" }, { "OUT", "THE BASS NOTE WITH IT", "LOCKED WITH THE KICK" },
                  { "STRINGS HOLD THE CHORD", "SILENT" }, { "SOFT SWELL INTO THE NEXT", "RIDE BELL ON ONE" }, {},
                  { "THE ARPEGGIO, TWO IN UNISON", "THE ARPEGGIO ALONE" } },
                { "KIT-LED BRIDGE, TWO-NOTE STABS", { "TWO-NOTE STABS EVERY OTHER BAR", "TWO-NOTE STABS EVERY BAR" }, { "ROOT ON THE STABS", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "FOUR ON THE FLOOR, TOMS, THEN A BACKBEAT AND A ROLL", "FOUR ON THE FLOOR, OPEN HATS, NO SNARE" }, {} },
                { "FIXED HIGH NOTE OVER A WALKING LOW NOTE", { "HIGH TONIC EIGHTHS OVER THE LOW ROOT", "HIGH TONIC EIGHTHS, A SECOND HOLDS THE ROOT" }, { "THE LOW NOTE WITH IT", "OUT", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "OUT, RIDE ON ONE, THEN SNARE AND TOM EIGHTHS", "RIDE ON ONE, THEN SNARE AND TOM EIGHTHS" }, {} },
                { "DISPLACED HALF-TIME BACKBEAT, CHROMATIC CLIMB", { "HELD CHORDS, THEN THE CLIMB IN UNISON", "THE FIGURE ALL THROUGH, CLIMBING AT THE END" }, { "THE FIGURE, CLIMBING WITH THE GUITAR", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "SNARE ON TWO-AND AND FOUR-AND, A TOM FLURRY EVERY FOUR", "THE DISPLACED BACKBEAT, NO FLURRIES" }, {} },
                { "TOM CARPET, SNARE ON THE OFF-BEATS", { "HIGH TREMOLO TRIADS", "HIGH TREMOLO TRIADS, A SECOND ON THE ROOT" }, { "ROOT SIXTEENTHS UNDER THE TOMS", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "FLOOR TOM CARPET, SNARE AND CRASH OFF THE BEAT", "TOM CARPET, KICK UNDER THE TOMS" }, {} },
                { "REPEATED-NOTE LINE IN 3+3+2", { "POWER EIGHTHS, A SECOND PLAYS THE LINE", "POWER EIGHTHS UNDER THE LINE" }, { "ROOT EIGHTHS UNDER THE LINE", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "THE REPEATED LINE ON THE KEYS" }, { "KICK EIGHTHS UNDER THE LINE, SNARE ON THREE", "RIDE EIGHTHS, SNARE ON TWO AND FOUR" },
                  { "REPEATED NOTES IN 3+3+2, THEN THE ANSWER", "REPEATED NOTES, AN OCTAVE UP" } },
                { "CHORDS UNDER A HELD HIGH THIRD", { "HIGH CHORDS ON 1-3-4A, THEN 2-3-4", "HIGH CHORDS, A SECOND HOLDS THE THIRD" }, { "DOUBLES THE HIGH CHORDS", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "THE HIGH THIRD HELD ON THE KEYS", "HELD PADS" }, { "HALF TIME ON THE RIDE, KICK ON ONE OR TWO AND FOUR-A", "RIDE QUARTERS, KICK WITH THE CHORDS" },
                  { "THE HIGH THIRD HELD A BAR", "THE HIGH THIRD, AN OCTAVE UP" } },
                { "ONE ACOUSTIC ALONE", { "OUT", "LOW CHORD EVERY FOURTH BAR" }, { "OUT", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "KICK AND TOM, SNARE AND CLAP ON THREE", "CLAP ON THREE ONLY" }, {},
                  { "THE TIED STRUM ALONE", "THE TIED STRUM, A SECOND AS THE BASS" } },
                { "HELD HIT, UNISON SIXTEENTH PICKUP", { "HELD HIT, FOUR SIXTEENTHS, THEN THE STREAM", "HELD HIT AND PICKUP EVERY BAR" }, { "WITH THE HITS AND THE STREAM", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "SNARE SIXTEENTHS UNDER THE HOLD, KICK ON THE PICKUP", "CRASH ON THE HIT, KICK WITH THE STREAM" }, {} },
                { "THE BAND ANSWERS ON THE LAST EIGHTH", { "THE RIFF ALONE, A SECOND ON THE ANSWERS", "THE RIFF, THE ANSWERS IN IT TOO" }, { "ONLY THE ANSWERS", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "KICK AND CRASH ON THE ANSWERS ONLY", "HATS UNDER THE RIFF, KICK AND CRASH ON THE ANSWERS" }, {} },
                { "TOMS, SIDESTICK AND CLAPS", { "OUT, THEN MUTED CHUGS HALFWAY", "MUTED CHUGS ALL THROUGH" }, { "OUT, THEN ROOT EIGHTHS HALFWAY", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "TOMS, SIDESTICK AND CLAP GROOVE", "TOMS AND CLAPS, KICK ON THE BEATS" }, {} },
                { "WIDE CHORD RUNG OVER THE CHUG", { "THE CHUG, A SECOND RINGS A WIDE CHORD EVERY FOURTH BAR", "THE CHUG, THE WIDE CHORD ON ITS OWN BARS" }, { "DOUBLES THE CHUG", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "KICK WITH THE CHUG, SNARE ON THREE", "KICK WITH THE CHUG, BACKBEAT" }, {} },
                // (0.198.0) Round seven's intros and outros: the acoustic-led ones list the ACOUSTIC lane's options last.
                { "ACOUSTIC ALONE, SHAKER AND HATS JOIN", { "OUT", "A SOFT CHORD EACH FOUR BARS ONCE THE KIT JOINS" }, { "THE ROOT ON ONE ONCE THE KIT JOINS", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "STRINGS SWELL INTO THE NEXT BLOCK", "SILENT" }, { "HATS AND A SHAKER HALFWAY, A KICK EACH FOUR BARS", "A SHAKER HALFWAY, A SOFT SNARE AT THE END" }, {},
                  { "THE VERSE'S PICKING ALONE", "THE VERSE'S SOFT STRUM ALONE" } },
                { "CHORUS CHORDS STRUMMED, THEN A TONIC LINK", { "OUT", "THE TONIC LINK ON THE ELECTRIC" }, { "OUT", "ROOT WHOLE NOTES UNTIL THE LINK", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "SHAKER EIGHTHS, LOUDER ON THE ANDS, OUT FOR THE LINK", "KICK EIGHTHS, SNARE ON THREE, CRASH QUARTERS, OUT FOR THE LINK" }, {},
                  { "FIFTH STACKS, THEN THE TONIC DYAD LINK", "FIFTH STACKS AND A SECOND'S SEESAW, THEN THE LINK" } },
                { "STRUMMED TRIADS IN SIXES, ALONE", { "OUT", "THE TRIAD CELLS HIGH ON THE ELECTRIC" }, { "OUT", "THE ROOT ON EACH CELL", "LOCKED WITH THE KICK" },
                  { "SILENT", "THE TRIAD CELLS ON THE KEYS" }, { "A CYMBAL SWELL ON THE LAST BAR ONLY", "THE BELL ON EACH CELL" }, {},
                  { "TRIADS STRUMMED IN CELLS OF SIX", "TRIAD CELLS, A SECOND'S HIGH THIRDS" } },
                { "NYLON DOUBLES THE INTRO, THEN LEAVES", { "THE ARPEGGIO ON THE ELECTRIC, ALL THROUGH", "THE ARPEGGIO ON THE ELECTRIC FROM HALFWAY" }, { "ROOTS WITH THE LOW CHANGES", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "THE BELL ON THE BEATS ONCE THE NYLON LEAVES", "A CRASH SWELL INTO THE BAND" },
                  { "A SWELLED NOTE EVERY OTHER BAR", "SILENT" },
                  { "NYLON DOUBLES THE FIRST HALF", "NYLON DOUBLES IT ALL THROUGH" } },
                { "EMBELLISHED STRUM ALONE", { "OUT", "THE CLIMBING LINE ON THE ELECTRIC" }, { "OUT", "ROOT WHOLE NOTES FROM HALFWAY", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "A SIDE STICK ON THE BEATS FROM HALFWAY", "A SIDE STICK ON TWO AND FOUR FROM HALFWAY" }, {},
                  { "THE EMBELLISHED FIGURE ALONE", "THE FIGURE, A SECOND CLIMBING THE CHORD" } },
                { "HIGH ONE-NOTE PULSE OVER A TRITONE BASS", { "THE KEY'S NOTE HIGH IN EIGHTHS", "THE HIGH PULSE, A SECOND HOLDS THE ROOT" }, { "FLAT FIVE HELD, THE ROOT ON FOUR-AND", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "RIDE EIGHTHS, KICK ON ONE AND FOUR-AND, NO SNARE", "RIDE EIGHTHS, A KICK ON ONE, TOMS AT THE END" }, {} },
                { "HELD TRIADS STEPPING DOWN, TAMBOURINE", { "HIGH TRIADS STEPPING DOWN THE KEY", "HIGH TRIADS ON THE CHORDS" }, { "OUT", "THE TRIAD'S ROOT HELD", "LOCKED WITH THE KICK" },
                  { "A CHOIR HOLDS THE TRIADS", "SILENT" }, { "KICK ON ONE AND THREE, RIDE, TAMBOURINE OFF THE BEAT", "TAMBOURINE OFF THE BEAT, A KICK ON ONE" }, {} },
                { "ROLLED LAST CHORD, FALLING TOP", { "OUT", "A FIFTH STACK HELD UNDER THE LAST CHORD" }, { "ROOTS HELD", "OUT", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "SHAKER EIGHTHS, NOTHING UNDER THE LAST CHORD", "A CRASH WITH THE LAST CHORD ONLY" }, {},
                  { "THE FIFTH STACKS, THEN THE ROLLED CHORD", "THE ARCH PICKING, THEN THE ROLLED CHORD" } },
                { "STRUM OFF THE ONE TO THE END", { "OUT", "POWER CHORDS COMING IN ON THREE" }, { "THE DOWNBEAT ALONE, CHANGING ON THREE", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "A CRASH ON ONE, A TOM FILL EVERY FOURTH BAR", "A CRASH ON EACH ONE, NO FILLS" }, {},
                  { "OFF THE ONE, THE LAST CHORD HELD", "OFF THE ONE, A SECOND AS THE BASS, THE LAST HELD" } },
                { "INTRO PICKING RETURNS, ONE CHORD HELD", { "OUT", "THE LAST CHORD HELD ON THE ELECTRIC" }, { "OUT", "ROOTS ON ONE, THE LAST CHORD HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "A SIDE STICK ON TWO AND FOUR AND A SHAKER", "THE BELL ON EACH ONE, A CRASH ON THE LAST CHORD" }, {},
                  { "THE ADD9 ARPEGGIO, THE LAST CHORD HELD", "THE NYLON PICKING, THE LAST CHORD HELD" } },
                { "DOTTED COUNTER-LINES OVER THE ARPEGGIO", { "TWO COUNTER-LINES, THE SECOND IN HALFWAY", "ONE DOTTED COUNTER-LINE" }, { "ROOTS HELD", "OUT", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "SOFT BACKBEAT, RIDE EIGHTHS, A CRASH TO END", "A SHAKER ON THE EIGHTHS, A KICK ON EACH ONE" }, {},
                  { "THE ARPEGGIO, A SECOND'S TWIN ARPEGGIO", "THE ARPEGGIO, ONE ACOUSTIC" } },
                { "CHORD TO PEDAL, LAST CHORD HELD", { "OUT", "A CLEAN CHORD RUNG EVERY TWO BARS" }, { "ROOT, PASSING NOTE, PEDAL, WALK-UPS", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "TAMBOURINE ON TWO AND FOUR, A CRASH AT EACH END", "TAMBOURINE EIGHTHS, A CRASH ON THE LAST CHORD" }, {},
                  { "THE PEDAL STRUM, THE LAST CHORD HELD", "THE PEDAL STRUM, A SECOND'S FILLS, THE LAST HELD" } },
                // (0.183.0) Round six's pre-choruses.
                { "PIANO EIGHTHS, CLAPS ON THE BEATS, GUITARS RING", { "CHORD RUNG, SIXTEENTH PICKUP PAIR", "MUTED EIGHTHS UNDER THE CLAPS" }, { "ROOTS HELD", "ROOT HELD, PICKUP PAIR", "LOCKED WITH THE KICK" },
                  { "PIANO CHORD EIGHTHS", "HELD PADS" }, { "CLAPS ON EVERY BEAT, CRASH ON ONE", "CLAPS ON THE BEATS, SPARSE KICK" }, {} },
                { "QUARTER CHORDS OVER KICK EIGHTHS", { "FULL CHORD QUARTERS, LAST PUSHED", "POWER CHORD QUARTERS, LAST PUSHED" }, { "EIGHTHS WALKING THE CHORD", "ROOT EIGHTHS", "LOCKED WITH THE KICK" },
                  { "PIANO CHORD EIGHTHS", "HELD PADS" }, { "KICK EIGHTHS, SOFT QUARTER CLAPS", "KICK EIGHTHS, BACKBEAT" }, {} },
                { "KICK EIGHTHS, THEN SNARE EIGHTHS", { "CHORD HELD A BAR", "HELD CHORD, EIGHTHS IN THE BACK HALF" }, { "ROOT EIGHTHS", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "KICK EIGHTHS FRONT, SNARE EIGHTHS BACK", "HALVES, SNARE ROLL TO END" }, {} },
                { "TRITONE CHORDS BETWEEN ROOT SINGLES, SNARE CLIMB", { "TRITONE AND HALF-STEP CHORDS BETWEEN ROOTS", "TRITONE CHORDS ALONE" }, { "WITH THE TRITONE CHORDS", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "SNARE CLIMB, CRASH ON ONE AND TWO-AND", "BACKBEAT, CLOSED HATS" }, {} },
                { "DOTTED KICK, SNARE PAIRS, MUTED ROOT STABS", { "MUTED ROOT STABS", "STABS AS POWER CHORDS" }, { "ROOTS HELD", "ON THE MUTED STABS", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "DOTTED KICK, SNARE PAIRS", "BACKBEAT, CLOSED HATS" }, {} },
                { "SIXTEENTHS UP A HALF STEP AFTER SIX", { "SIX ON THE ROOT, TEN A HALF STEP UP", "SIX AND TEN, MUTED SINGLES" }, { "DOUBLES THE GUITAR", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "RIDE SIXTEENTHS, SNARE EIGHTHS, STOP", "BACKBEAT, CLOSED HATS" }, {} },
                // (0.149.0) Round four's pre-choruses and post-choruses.
                { "STOP BARS IN TURN WITH THE RIFF", { "STOP BARS AND THE RIFF", "STOP BARS ONLY" }, { "DOUBLES THE GUITAR", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "STOPS, RIFF, BUILD", "STOPS AND A BACKBEAT" }, {} },
                { "MARCHING SNARE OVER HELD CHORDS", { "OUT", "HELD CHORDS" }, { "WHOLE NOTES", "OUT", "LOCKED WITH THE KICK" },
                  { "HELD PADS", "SILENT" }, { "MARCHING SNARE", "MARCHING SNARE WITH A KICK ON ONE" }, {} },
                { "DRUMS OUT, KEYS PULSE AND PUSHES", { "PUSHES IN THE SECOND HALF", "OUT" }, { "ROOTS HELD", "DOUBLES THE GUITAR", "LOCKED WITH THE KICK" },
                  { "CHORDS IN HALVES", "HELD PADS" }, { "OUT, THEN BACK HALFWAY", "OUT, A HIT TO END" }, {} },
                { "SIXTEENTH ROOTS STEPPING DOWN", { "STREAM, BURSTS, CLASHES", "STREAM ALL THROUGH" }, { "DOUBLES THE GUITAR", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "KICK ON THE BEATS, CRASH EACH STAGE", "HALF TIME" }, {} },
                { "SIDESTICK DROP", { "ROOT OCTAVES ON THE ANCHORS", "ANCHORS, THEN A STOP" }, { "OUT", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "TWO HIGH NOTES, A STEP APART", "HELD PADS" }, { "KICK AND SIDE STICK", "SIDE STICK ONLY" }, {} },
                { "HIGH PEDAL IN 3+3+2 OVER A MOVING BASS", { "HIGH PEDAL IN 3+3+2", "HIGH PEDAL, TOP STEPPING EACH BAR" }, { "SIXTEENTHS ON EACH ROOT", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "HELD ROOT", "HELD PADS" }, { "VERSE GROOVE, SNARE TRIPLE TO END", "HIP-HOP BREAK" }, {} },
                { "OFF-BEAT LOW DYADS UNDER A HIGH DRONE", { "OFF-BEAT DYADS, HIGH ROOT RUNG", "OFF-BEAT DYADS ONLY" }, { "BUSY ROOT AND FLAT SEVEN", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "PEDAL HAT QUARTERS, SYNCOPATED KICK", "KICK WITH THE DYADS" }, {} },
                { "CLAPS AND ONE GUITAR", { "THE HOOK FIGURE ALONE", "HOOK FIGURE AND CHORDS" }, { "OUT, THEN HELD ROOTS", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "OUT, THEN TRIADS HALFWAY", "HELD PADS" }, { "SNARE AND CLAPS ON EVERY BEAT", "CLAPS, TAMBOURINE AND A KICK" }, {} },
                { "BASS RIFF ALONE UNDER A HELD HIGH NOTE", { "HELD HIGH NOTE, THEN THE RIFF", "HELD NOTE, THEN TREMOLO IN TURN" }, { "THE RIFF ALONE", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "OUT, THEN THE RIDE", "RIDE ONLY" }, {} },
                // (0.148.0) Round four's choruses.
                { "ACOUSTIC STRUM CHORUS", { "SIXTEENTH STRUMS", "STRUMS WITH POWER CHORDS ON THE ACCENTS" }, { "WHOLE NOTES", "DOTTED WITH THE KICK", "LOCKED WITH THE KICK" },
                  { "STRINGS ON THE ROOT", "HELD PADS" }, { "NO DRUMS", "TOMS ALONE IN 3+3+3+3+4", "TOMS OVER FOUR ON THE FLOOR", "DOTTED KICK, BACKBEAT" }, {} },
                { "BURST & HOLD, THEN A CARPET IN 3+2+3", { "BURST, CARPET, RIFF", "BURST AND HOLD ALL THROUGH" }, { "DOUBLES THE GUITAR", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "BURST, CARPET, HALF TIME", "BURST AND HOLD DRUMS" }, {} },
                { "BREAKBEAT UNDER HELD CHORDS", { "CLEAN 3+3+2 FIGURE", "OUT" }, { "WHOLE NOTES", "EIGHTHS", "LOCKED WITH THE KICK" },
                  { "FIXED FOUR-NOTE OSTINATO", "HELD PADS" }, { "DOUBLE-TIME BREAKBEAT", "BREAKBEAT, KICK ON ONE" }, {} },
                { "STOMP IN 3+3+2", { "3+3+2 STOMP", "OCTAVE WALL OVER THE 3+3+2" }, { "ON THE 3+3+2", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "THE GRID AN OCTAVE UP", "HELD PADS" }, { "KICK AND FLOOR TOM STOMP", "STOMP WITH CRASH EIGHTHS" }, {} },
                { "FALLING PUSHED CHORDS", { "FALLING PUSHES", "FALLING PUSHES IN OCTAVES" }, { "DOUBLES THE GUITAR", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "DOUBLE-KICK GROOVE", "BACKBEAT, CLOSED HATS" }, {} },
                { "HITS, THEN A WALL THE BASS LEAVES", { "TWO HITS, THEN A SIXTEENTH WALL", "WALL ALL THROUGH" }, { "ON THE HITS ONLY", "DOUBLES THE GUITAR", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "SNARE ON TWO, ITS A AND FOUR, CRASH EIGHTHS", "PUSHED KICK, CRASH EIGHTHS" }, {} },
                { "RING THE ONE, RUN THE REST", { "RING AND RUN", "RING AND PUSH" }, { "DOUBLES THE GUITAR", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "CHINA QUARTERS, TOMS IN THE BACK HALF", "CHINA QUARTERS, PLAIN" }, {} },
                { "BASS SIXTEENTHS, GUITARS OUT", { "OUT", "OFF-BEAT STABS", "SIXTEENTH WALL" }, { "ROOT SIXTEENTHS", "EIGHTHS", "LOCKED WITH THE KICK" },
                  { "FIXED-TOP OSTINATO", "PAD DOUBLING THE BASS" }, { "HIP-HOP BREAK", "HIP-HOP BREAK, CRASH EVERY TWO BARS" }, {} },
                { "THREE CHORDS, THEN A HELD BAR", { "ON THE HITS", "HITS, THEN EIGHTHS" }, { "DOUBLES THE GUITAR", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "STABS ON THE HITS", "HELD PADS" }, { "SNARE ON THREE, KICK INTO THE NEXT", "SNARE ON THREE, SHAKER EIGHTHS" }, {} },
                { "HELD CHORD WITH A RINGING TOP, BUSY KICK", { "STRUCK, RINGING TOP, PICKUP", "STRUCK, RINGING TOP, TONIC BARS IN EIGHTHS" }, { "ROOTS HELD", "DOUBLES THE GUITAR", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "BUSY KICK, RIDE BELL, CHINA ON FOUR", "BUSY KICK, CRASH EVERY BAR" }, {} },
                { "CHANGES ON THREE", { "OPEN EIGHTHS, CHANGING ON THREE", "WITH A PASSING CHORD ON TWO" }, { "DOUBLES THE GUITAR", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "HELD PADS", "SILENT" }, { "FOUR ON THE FLOOR, BACKBEAT", "FOUR ON THE FLOOR, PICKUP SIXTEENTH" }, {} },
                // (0.171.0) Round five's bridges.
                { "PEDAL CELL, FALLING TOP, CHORDS IN THE GAP", { "FALLING TOP, CHORDS IN THE GAP", "PEDAL CELL, FALLING TOP" }, { "DOUBLES THE GUITAR", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "SOFT CRASH QUARTERS, SNARE ON THREE", "HALF TIME, SPARSE HATS" }, {} },
                { "BASS AND RIDE ALONE, THE GUITAR DRIFTS IN", { "OUT, THEN HELD CLASH TONES", "HELD CLASH TONES ALL THROUGH" }, { "FOUR-BAR CELL WITH EMPTY BARS", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "RIDE QUARTERS, CHINA EVERY EIGHT BARS", "RIDE QUARTERS, SNARE ON THREE" }, {} },
                { "LOW HIT, HIGH MAJOR-7TH DYAD, CHROMATIC CLIMB", { "LOW HITS, HIGH DYAD, CLIMB", "LOW HITS AND HIGH DYAD ONLY" }, { "DOUBLES THE GUITAR", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "CRASH, CHINA AND KICK TOGETHER", "BACKBEAT, CLOSED HATS" }, {} },
                { "FLAT-SEVEN OCTAVES, SUS TO MAJOR TOP", { "OCTAVES ROUND THE FLAT SEVEN", "OCTAVES ROUND THE FLAT SEVEN, NO TOP" }, { "DOUBLES THE GUITAR", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "HALF TIME, OPEN HATS, THEN CRASH QUARTERS", "BACKBEAT, CLOSED HATS" }, {} },
                { "FLAT-TWO DRIVE TO THE SEVEN", { "FLAT TWO IN EIGHTHS, THEN THE SEVEN", "FLAT TWO IN EIGHTHS ALL THROUGH" }, { "DOUBLES THE GUITAR", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "CRASH EVERY TWO BARS, DRIVING", "DRIVING EIGHTHS BEAT" }, {} },
                { "GUITAR ALONE: A BAR OF LINE, A BAR RUNG", { "A BAR OF LINE, A BAR RUNG", "LINE AND RUNG BARS IN TURN" }, { "OUT", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "OUT", "OUT, A SNARE ROLL TO END" }, {} },
                // (0.170.0) Round five's post-choruses and interludes.
                { "NINTH CLASH IN EIGHTHS", { "NINTH CLUSTER, TRITONE ENDING", "NINTH CLUSTER IN EIGHTHS" }, { "A WHOLE STEP ABOVE THE GUITAR", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "HIGH FIFTH EVERY TWO BARS", "SILENT" }, { "CRASH QUARTERS, KICK OFF THE BEAT", "SNARE ON THE DOTTED EIGHTHS" }, {} },
                { "ONE CHORD RUNG OVER THE INTRO BEAT", { "ONE CHORD RUNG EIGHT BARS", "ONE CHORD RUNG FOUR BARS" }, { "ROOT HELD UNDER IT", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "HALF-TIME HAT QUARTERS, KICK CYCLE", "RIDE QUARTERS, SNARE ON THREE" }, {} },
                { "HELD SECOND CLUSTER, SIXTEENTH PICKUP", { "HELD SECOND CLUSTER, PICKUP", "HELD SECOND CLUSTER ONLY" }, { "ROOT HELD, THEN THE PICKUP", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "TOM GROOVE, SPLASH QUARTERS", "BACKBEAT, CLOSED HATS" }, {} },
                // (0.169.0) Round five's choruses.
                { "HALF-STEP GRIND IN THREES, HIGH TONIC TREMOLO", { "GRIND IN THREES, HIGH TONIC TREMOLO", "GRIND IN THREES ONLY" }, { "DOUBLES THE GUITAR", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HIGH TONIC PEDAL" }, { "KICK ON THE GRIND, CRASH PAIRS", "BACKBEAT, OPEN HAT OFF-BEATS" }, {} },
                { "FIXED DISSONANT CHORD, BASS ROCKS UNDER IT", { "FIXED CLUSTER ON THE BEATS", "FIXED CLUSTER, PLAIN VOICING UNDER" }, { "WHOLE NOTES, FIFTH THEN ROOT", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "CLUSTER TOP AS A PAD" }, { "CHINA EIGHTHS, FLOOR TOM ACCENTS", "BACKBEAT, CLOSED HATS" }, {} },
                { "LOW CHORD, HIGH CLASH, WALK BAR", { "LOW CHORD, HIGH CLASH, WALK BAR", "LOW CHORD AND HIGH CLASH ONLY" }, { "ROOTS UNDER THE CLASH", "DOUBLES THE GUITAR", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "CRASH ON THE KICKS, RIDE BETWEEN", "BACKBEAT, CLOSED HATS" }, {} },
                { "RINGING, THEN DRIVING", { "RINGING, THEN DRIVING", "DRIVING EIGHTHS ALL THROUGH" }, { "DOUBLES THE GUITAR", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "HALF TIME, OPEN HATS, THEN CRASH QUARTERS", "BACKBEAT, CLOSED HATS" }, {} },
                { "TONIC BAR, CHROMATIC FALL BAR", { "TONIC BAR, CHROMATIC FALL BAR", "TONIC BAR EVERY BAR" }, { "DOUBLES THE GUITAR", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SEESAW OVER IT", "SILENT" }, { "RIDE EIGHTHS, CRASH ON THE FALL", "BACKBEAT, CLOSED HATS" }, {} },
                { "CALL, AIR, DRIVE", { "CALL, AIR, DRIVE", "CALL AND DRIVE, NO AIR" }, { "DOUBLES THE GUITAR", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "CALL, AIR, INTERLOCKING DRIVE", "BACKBEAT, CLOSED HATS" }, {} },
                { "RING THE OCTAVE OVER A MOVING BASS", { "HIGH OCTAVE RUNG A BAR", "HIGH OCTAVE IN EIGHTHS" }, { "WHOLE AND HALF NOTES, MOVING", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "HALF-TIME RIDE QUARTERS", "BACKBEAT, CLOSED HATS" }, {} },
                // (0.182.0) Round six's choruses.
                { "KICK AND TOMS 3+3+2 UP FRONT, BELL QUARTERS", { "ROOT POWER CHORD STREAM", "POWER CHORDS ON THE 3+3+2 FRONT" }, { "ROOTS HELD", "ROOT ON THE 3+3+2 FRONT", "LOCKED WITH THE KICK" },
                  { "SIXTEENTH CHORD FIGURE", "HELD PADS" }, { "KICK AND TOM 3+3+2 FRONTS, BELL QUARTERS", "BACKBEAT, CLOSED HATS" }, {} },
                { "BAND IN QUARTERS", { "FULL CHORDS ON THE QUARTERS", "POWER CHORDS ON THE QUARTERS" }, { "DOUBLES THE GUITAR", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "CHORD QUARTERS", "HELD PADS" }, { "CRASH QUARTERS, BACKBEAT, SNARE PICKUP", "BACKBEAT, CLOSED HATS" }, {} },
                { "KICK ON ONE AND TWO, SNARE ON THREE", { "OPEN CHORDS ON EVERY EIGHTH", "OPEN CHORDS, OCTAVES DOUBLED" }, { "ROOT EIGHTHS", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "STRING OCTAVES IN EIGHTHS", "HELD PADS" }, { "KICK ON ONE AND TWO, SNARE AND CLAP ON THREE", "BACKBEAT, CLOSED HATS" }, {} },
                { "POWER CHORDS IN THE THIRD-EIGHTH CYCLE", { "CYCLE OF CHORDS ROUND THE ROOT", "ROOT CHORD IN THE CYCLE, MUTED BETWEEN" }, { "DOUBLES THE GUITAR", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "KICK ON ONE, SNARE ON THREE, CRASH HALVES", "BACKBEAT, CLOSED HATS" }, {} },
                { "CHORDS ON ONE AND THE AND OF TWO, HIP-HOP KICK", { "CHORDS ON ONE AND TWO-AND, HELD", "CHORDS ON ONE AND TWO-AND, CLIPPED" }, { "DOUBLES THE GUITAR", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "HIP-HOP KICK, SPLASH QUARTERS", "BACKBEAT, CLOSED HATS" }, {} },
                { "HELD CHORDS IN 6+6+4 OVER A CLEAN ARPEGGIO", { "CHORDS IN 6+6+4, PUSHED HITS", "CHORDS RUNG IN 6+6+4" }, { "ROOT ON THE PUSHED HITS", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "CLEAN ARPEGGIO SIXTEENTHS", "HELD PADS" }, { "KICK ON ONE AND TWO-AND, SNARE ON FOUR", "BACKBEAT, CLOSED HATS" }, {} },
                { "KICK ON THE BEATS, SNARE ON THE ANDS UNDER 3+3+3+3+2+2", { "3+3+3+3+2+2, ROOT AND FLAT SEVEN", "3+3+3+3+2+2 ON ONE CHORD" }, { "STABS AT EACH GROUP'S START", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "KICK ON THE BEATS, SNARE ON THE ANDS", "BACKBEAT, CLOSED HATS" }, {} },
                { "POWER CHORD AND MAJOR CHORD IN FOURS", { "POWER CHORD FOUR, MAJOR CHORD FOUR", "POWER AND MAJOR IN EIGHTHS" }, { "FIVE SIXTEENTHS AND A REST", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "KICK FOURS, HELD SNARE, OPEN HATS", "BACKBEAT, CLOSED HATS" }, {} },
                { "UNISON HITS ON ONE, TWO AND THE LAST TRIPLET, HALF TIME", { "UNISON HITS, A WHOLE STEP UP HALFWAY", "UNISON HITS ON ONE CHORD" }, { "WITH THE UNISON HITS", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "HALF TIME, SNARE ROLL INTO THE CHANGE", "HALF TIME" }, {} },
                { "KICK TRIPLE-SIXTEENTHS, SNARE AND CHINA ON THE ANDS", { "PAIRS EVERY SIX SIXTEENTHS", "PAIRS EVERY SIX, RUNG" }, { "DOUBLES THE GUITAR", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "KICK TRIPLETS, SNARE AND CHINA ON THE ANDS", "BACKBEAT, CLOSED HATS" }, {} },
                // (0.196.0) Round seven's pre-choruses, post-choruses and interludes: the acoustic-led ones list the ACOUSTIC lane's options last.
                { "STRUMS AND STRINGS, DRUMS OUT", { "OUT", "SOFT CHORD RUNG EACH HALF BAR" }, { "OUT", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "HIGH STRINGS ON ONE AND THREE", "SILENT" }, { "CYMBAL SWELL ON THE LAST BAR", "OUT" }, {},
                  { "ACCENTS AND LIGHT UPS, RISING TO THE CHORUS", "ACCENTS AND LIGHT UPS, A SECOND'S HIGH THIRDS" } },
                { "ACOUSTIC EIGHTHS, THEN A STUTTER", { "OUT", "POWER EIGHTHS WITH THE STUTTER" }, { "ROOT EIGHTHS WITH THE STUTTER", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "KICK AND OPEN HATS ON EVERY EIGHTH, NO SNARE", "KICK EIGHTHS, SNARE ON THE STUTTER" }, {},
                  { "FULL EIGHTHS, THEN THE STUTTER BAR", "FULL EIGHTHS AND THE STUTTER, A SECOND'S HIGH THIRDS" } },
                { "FULL ACOUSTIC EIGHTHS, 3+3+2 HIT, STOP", { "OUT", "POWER CHORDS ON THE HITS" }, { "ON THE HITS, HELD BETWEEN", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "RIDE QUARTERS, SNARE ON THREE, A ROLL INTO THE STOP", "KICK AND CRASH ON THE HITS ONLY" }, {},
                  { "EIGHTHS, A 3+3+2 BAR, THE LAST CHORD HELD", "EIGHTHS AND THE HIT BAR, A SECOND AS THE BASS" } },
                { "OFF-THE-ONE EIGHTHS, BASS ON THE EDGES", { "QUARTER CHORDS, THEN EIGHTHS OFF THE ONE", "EIGHTHS OFF THE ONE EVERY BAR" }, { "ONLY THE ENTRY AND THE PICKUP", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "KICK BEFORE EACH SNARE, THEN KICK ON ONE-AND", "BACKBEAT, HATS ON THE EIGHTHS" }, {} },
                { "FOUR-STAGE BUILD", { "ROOT EIGHTHS, A SECOND'S CELL JOINS", "POWER EIGHTHS ALL THROUGH THE BUILD" }, { "A HIT EVERY TWO BARS, THEN THE CELL, THEN EIGHTHS", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "PADS FROM THE THIRD STAGE" }, { "QUARTERS, CELL, BACKBEAT, SNARE QUARTERS", "BACKBEAT FROM HALFWAY" }, {} },
                { "ACOUSTIC UNDER THE RIFF", { "LOW SINGLE-NOTE RIFF, A BAR OFF IN FOUR", "THE LOW RIFF IN OCTAVES" }, { "THE RIFF, ALONE EVERY FOURTH BAR", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "BACKBEAT, RIDE EIGHTHS, OUT IN THE BASS BAR", "HALF TIME, THE KICK ON THE RIFF" }, {},
                  { "THE PEDAL STRUM UNDER THE RIFF", "THE PEDAL STRUM, A SECOND AS THE BASS" } },
                { "STRUM, THEN THE LOW-STRING WALK", { "OUT", "ONE CHORD RUNG ON THE STRUM BARS" }, { "OUT", "ON ONE ONLY", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "GROOVE, THEN A DOWNBEAT-ONLY BAR", "OUT" }, {},
                  { "CHORD AND BASS LINE, THEN THE CLIMB", "THE WALK, A SECOND'S HIGH ANSWERS" } },
                { "HIGH THIRDS OVER THE ARPEGGIO", { "OUT", "SOFT CHORD RUNG EVERY TWO BARS" }, { "WHOLE NOTES", "OUT", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "RIDE BELL ON THE QUARTERS", "OUT" }, {},
                  { "THE ARCH, HIGH THIRDS OVER IT", "THE ARCH, A HIGH SEESAW OVER IT" } },
                { "BURST ON ONE UNDER HELD TRIADS", { "FIVE-SIXTEENTH BURST ON ONE", "THE BURST, A SECOND ON THE ROOT" }, { "ROOT AND FIFTH HELD", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "HIGH TRIAD AND OCTAVE HELD", "SILENT" }, { "KICK, SNARE AND OPEN HAT TOGETHER ON TWO AND FOUR", "THE STOMP, A CRASH EVERY FOUR BARS" }, {} },
                { "BELL ON THE DOTTED QUARTERS, GUITAR ALONE", { "POWER EIGHTHS, ALONE AT FIRST", "POWER EIGHTHS, ACCENTS ON THE BELL" }, { "OUT, THE ROOTS FROM HALFWAY", "OUT", "LOCKED WITH THE KICK" },
                  { "SILENT", "PADS FROM HALFWAY" }, { "RIDE BELL ON THE DOTTED QUARTERS, THE KIT FROM HALFWAY", "RIDE BELL ON THE DOTTED QUARTERS ALONE" }, {} },
                { "BASS BREAK, KICK ON THE QUARTERS", { "OUT, A UNISON FILL AT THE END", "OUT" }, { "SIXTEENTH PAIRS, A FILL AT THE END", "ROOT EIGHTHS, A FILL AT THE END", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "KICK QUARTERS, CLOSED HATS, NO SNARE", "KICK QUARTERS, RIDE EIGHTHS, NO SNARE" }, {} },
                { "ALTERNATING BLAST UNDER TREMOLO CHORDS", { "TREMOLO CHORDS, A SECOND A THIRD UP", "TREMOLO CHORDS ALONE" }, { "ROOT SIXTEENTHS UNDER THE TREMOLO", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "ALTERNATING BLAST, THEN KICK SIXTEENTHS", "ALTERNATING BLAST ALL THROUGH" }, {} },
                // (0.195.0) Round seven's choruses: the acoustic-led ones list the ACOUSTIC lane's options last.
                { "BIG STRUMS UNDER POWER-CHORD QUARTERS", { "POWER CHORDS ON BEATS TWO AND THREE", "POWER CHORDS ON ONE AND THREE, RUNG" }, { "ROOT ON ONE AND THE A OF FOUR", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "HELD PADS", "SILENT" }, { "HALF TIME, RIDE QUARTERS, TAMBOURINE ON THE ANDS", "HALF TIME, CRASH ON EVERY BAR" }, {},
                  { "BIG STRUMS, LIGHT TOPS ON THE ANDS", "BIG STRUMS, A SECOND'S HIGH SEESAW" } },
                { "FIFTH STACKS GROWING IN THE BAR", { "OUT", "POWER EIGHTHS UNDER THE STACKS" }, { "ROOT EIGHTHS WITH THE KICK", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "SHAKER EIGHTHS, LOUDER ON THE ANDS", "KICK EIGHTHS, SNARE ON THREE, CRASH QUARTERS" }, {},
                  { "FIFTH STACKS ON EVERY EIGHTH", "FIFTH STACKS, A SECOND'S HIGH SEESAW" } },
                { "STRUM, EACH CHANGE AN EIGHTH EARLY", { "OUT", "POWER CHORDS ON THE PUSHES" }, { "ROOTS ON THE PUSHES", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "KICK AND CRASH ON EVERY PUSH", "SIDESTICK BACKBEAT, SHAKER EIGHTHS" }, {},
                  { "THE PUSHED STRUM", "THE PUSHED STRUM, A SECOND'S HIGH THIRDS" } },
                { "SIXTEENTH STRUM, CHANGE ON THE E OF THREE", { "OUT", "OVERDRIVEN SIXTEENTH CHUG UNDER IT" }, { "ROOT SIXTEENTHS FOLLOWING THE PUSH", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "BACKBEAT, CRASH ON TWO AND FOUR", "OUT" }, {},
                  { "SIXTEENTH STRUM, THE CHANGE PUSHED", "SIXTEENTH STRUM, A SECOND'S FILLS" } },
                { "BASS NOTE AND STRUM UNDER THE BAND", { "OUT", "POWER CHORD RUNG EACH BAR" }, { "ROOT, THEN A HALF STEP UNDER THE NEXT", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "KICK ONE, TWO-AND, THREE, FOUR-AND, CRASH EVERY BAR", "OUT" }, {},
                  { "BASS NOTE, THEN THE STRUM", "BASS NOTE AND STRUM, HIGH ANSWERS OVER IT" } },
                { "TWO ACOUSTICS, TWO STRUMS", { "OUT", "CLEAN SLOW LINE ON THE CHORD TONES" }, { "ROOT, THEN FIFTH ON THREE", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "SIDESTICK QUARTERS, KICK ON ONE", "OUT" }, {},
                  { "BASS NOTE AND STRUM, SYNCOPATED STRUMS OVER", "SYNCOPATED FULL STRUMS, STRINGS ADDED ONE BY ONE" } },
                { "LILT IN THREES, POWER CHORDS ON TWO AND THREE", { "POWER CHORDS ON BEATS TWO AND THREE", "OUT" }, { "ROOT ON EACH THREE'S START", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "KICK ON THREE, RIDE, OPEN HATS", "CONGAS ON THE THREES, KICK ON THREE" }, {},
                  { "THE STRUM IN THREES", "THE STRUM IN THREES, A SECOND'S HIGH THIRDS" } },
                { "BASS-STRING STRUM UNDER THE CHUGS", { "MUTED BURST, THEN EIGHTHS", "MUTED BURST, A WALK-UP EVERY OTHER BAR" }, { "DOUBLES THE GUITAR", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "KICK WITH THE BURST, BACKBEAT, CRASH QUARTERS", "SHAKER EIGHTHS, SOFT KICK ON ONE" }, {},
                  { "BASS-STRING STRUM, TIED OVER", "BASS-STRING STRUM, A SECOND AS THE BASS" } },
                { "THE VERSE'S RHYTHM AS POWER CHORDS", { "FLICK EIGHTHS AS POWER CHORDS", "HALF-BAR CHORDS, A FLICK INTO EACH" }, { "ROOT EIGHTHS UNDER THE STRUM", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "BACKBEAT, RIDE EIGHTHS, PEDAL HAT ON THE BEATS", "HALF TIME, OPEN HAT QUARTERS UNDER THE STRUM" }, {},
                  { "THE FLICK STRUM, QUIET UNDER IT", "THE LIGHT-UPS STRUM, QUIET UNDER IT" } },
                { "OPEN-STRING CHORD HITS", { "FOURTHS CHORD, THEN THE OPEN STRINGS", "OPEN STRINGS ON EVERY HIT" }, { "HALF STEP OVER, THEN THE ROOT ON THE HITS", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "LOW ROOT PAD" }, { "KICK ON EVERY HIT, SNARE ON THREE", "BACKBEAT UNDER THE OPEN HITS" }, {} },
                { "SYNCOPATED OPEN STRUM OVER THE EIGHTHS", { "POWER EIGHTHS, A SECOND STRUMS OVER THEM", "POWER EIGHTHS ALONE" }, { "ROOT WITH THE STRUM'S BACK HALF", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "KICK WITH THE STRUM'S BACK HALF, OPEN HAT ANDS", "BACKBEAT, OPEN HAT ON THE ANDS" }, {} },
                { "WALTZ GROOVE ACROSS THREE BARS", { "POWER EIGHTHS, ACCENTS EVERY DOTTED QUARTER", "CHORDS RUNG EVERY DOTTED QUARTER" }, { "ROOTS ON THE DOTTED QUARTERS", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "TWELVE-SIXTEENTH GROOVE ACROSS THE BAR LINES", "KICK EVERY DOTTED QUARTER, BACKBEAT" }, {} },
                { "DOTTED CHORDS, THEN A BAR OF ROOT EIGHTHS", { "THREE DOTTED CHORDS, THEN ROOT EIGHTHS", "DOTTED CHORDS AND EIGHTHS, A HIGH TREMOLO DYAD OVER" }, { "DOUBLES THE GUITAR", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "DOTTED KICK, OPEN HAT EIGHTHS UNDER THE CHORDS", "BACKBEAT, CRASH QUARTERS UNDER THE DOTS" }, {} },
                { "HELD CHORD, PUSHED PAIRS", { "HELD CHORD, PAIRS PUSHED LATER EACH BAR", "PUSHED PAIRS, AN OCTAVE UP OVER THEM" }, { "ROOTS ON THE PUSHED PAIRS", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "HALF TIME, KICKS WITH THE PAIRS", "RIDE QUARTERS, SNARE ON THREE, KICK ON ONE" }, {} },
                { "HIT, THEN EIGHTHS OFF TWO-AND", { "HIT RUNG, EIGHTHS FROM TWO-AND", "HIT AND EIGHTHS, A SIXTH ABOVE ON A SECOND" }, { "ROOT ON ONE, THEN TWO-AND, THREE, THREE-AND, FOUR-AND", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "KICK ONE, TWO-AND, THREE, FOUR-AND, SNARE ON THREE", "SNARE ON THREE, RIDE QUARTERS" }, {} },
                { "IN ON TWO, ANSWERS ON THE ANDS", { "IN ON TWO, A FULL BAR ANSWERS", "IN ON TWO, A SECOND STABS THE ANDS" }, { "STABS ON THREE-AND AND FOUR-AND, THEN UNISON", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "HALF TIME, KICK ON ONE-AND AND THE STABS", "OPEN HAT QUARTERS, STRAIGHT BACKBEAT" }, {} },
                { "ONE, TWO, THEN TWO PUSHES", { "ONE, TWO, TWO PUSHES", "ONE, TWO, TWO PUSHES, DOWN A HALF STEP" }, { "DOUBLES THE GUITAR", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "OPEN HATS, THEN CRASHES ON ONE, TWO AND FOUR", "BACKBEAT, KICK ON THE PUSHES" }, {} },
                { "HALF TIME, KICK ON TWO, HELD PAIRS", { "HELD PAIRS AND OFF-BEAT EIGHTHS", "HELD PAIRS ON SINGLE LOW NOTES" }, { "DOUBLES THE GUITAR", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "SNARE ON THREE, KICK ON TWO AND FOUR-A", "KICK AND SNARE ONLY, HATS OUT" }, {} },
                // (0.168.0) Round five's verses.
                { "PEDAL STUTTER UNDER OCTAVE THIRDS", { "STUTTER UNDER OCTAVE THIRDS", "STUTTER, CHORDS RUNG OVER IT" }, { "SIXTEENTH ROOTS WITH TWO HOLES", "DOUBLES THE GUITAR", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "SYNCOPATED KICK PAIR, OPEN HATS", "CHINA EIGHTHS, SYNCOPATED KICK" }, {} },
                { "CHOKED EIGHTHS, HIGH COLOUR TONE HELD", { "CHOKED EIGHTHS", "CHOKED EIGHTHS, HIGH COLOUR TONE" }, { "ROOTS HELD", "EIGHTHS", "LOCKED WITH THE KICK" },
                  { "HIGH COLOUR TONE", "SILENT" }, { "HALF TIME, FOUR-BAR KICK CYCLE", "BACKBEAT, CLOSED HATS" }, {} },
                { "BASS RUNS UNDER HELD CHORDS", { "HELD CHORD, THREE HIGH ANSWERS", "HELD CHORD ONLY" }, { "SIXTEENTHS CIRCLING THE ROOT", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "BACKBEAT, HAT RUFF EVERY SECOND BAR", "BACKBEAT, CLOSED HATS" }, {} },
                { "ONE RIFF, THE KIT CHANGES", { "DOUBLE-PICKED RIFF", "DOUBLE-PICKED RIFF, OUT FOR FOUR BARS" }, { "THE RIFF IN EIGHTHS, THEN SIXTEENTHS", "THE RIFF IN SIXTEENTHS", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "RIDE SIXTEENTHS, KICK PAIRS", "KICK RUN, CRASH QUARTERS" }, {} },
                { "OPEN OCTAVE BAR, FALLING TRITONE ANSWER", { "OPEN OCTAVE BAR, TRITONE ANSWER", "OPEN OCTAVE BAR EVERY BAR" }, { "DOUBLES THE GUITAR", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "HALF-TIME HAT QUARTERS, KICK CYCLE", "BACKBEAT, CLOSED HATS" }, {} },
                { "PEDAL CELL WITH A HIGH ANSWER", { "PEDAL CELL, HIGH ANSWER", "PEDAL CELL ONLY" }, { "DOUBLES THE GUITAR", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "HALF TIME, SPARSE HATS", "HALF TIME, OPEN HAT QUARTERS" }, {} },
                // (0.194.0) Round seven's verses: the acoustic-led ones list the ACOUSTIC lane's options last.
                { "CHORD TO OPEN PEDAL, TAMBOURINE ONLY", { "OUT", "CLEAN HIGH DYADS OVER THE PEDAL" }, { "ROOT, PASSING NOTE, TONIC ON TWO-AND", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "TAMBOURINE BACKBEAT, CRASH EVERY FOUR BARS", "TAMBOURINE BACKBEAT, THE KIT FROM HALFWAY" }, {},
                  { "THE CHORD, THEN THE OPEN PEDAL", "PEDAL STRUM, A SECOND AS THE BASS", "PEDAL STRUM, FILLS OVER IT" } },
                { "OFFBEAT STRUMS OVER A TOM TRESILLO", { "OUT", "PICKED ROOTS ON THE TRESILLO" }, { "TRESILLO ROOT AND OCTAVE", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "FLOOR TOM ON THE TRESILLO, SNARE ON TWO AND FOUR", "FLOOR TOM TRESILLO, KICK ON ONE" }, {},
                  { "HIGH SHAPES OFF THE BEAT", "HIGH SHAPES, HIGH THIRDS OVER THEM" } },
                { "LOW CHORD AND HIGH CLUSTER, BAR BY BAR", { "OUT", "LOW POWER CHORD ON THE LILT" }, { "ROOT PICKUPS ONLY", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "PEDAL HAT, DOTTED KICK, CHINA AT THE PHRASE END", "DOTTED KICK, LATE SNARE, NO HATS" }, {},
                  { "LOW CHORD, HIGH CLUSTER", "LOW CHORD, HIGH CLUSTER, A SECOND ANSWERS" } },
                { "ACOUSTIC JOINS HALFWAY ON THE RIFF", { "OUT", "MUTED ROOTS ON THE RIFF FROM HALFWAY" }, { "THE BASS'S SIXTEENTH RIFF", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "SIXTEENTH HATS, KICK ON ONE-E AND THREE-E, A BUILD TO END", "SIXTEENTH HATS, PLAIN BACKBEAT" }, {},
                  { "OUT, THEN THE RIFF'S RHYTHM STRUMMED", "THE RIFF'S RHYTHM STRUMMED THROUGHOUT" } },
                { "TWIN ACOUSTIC ARPEGGIOS", { "OUT", "CLEAN STRUM ONCE EVERY FOUR BARS" }, { "WHOLE NOTES FROM THE SECOND CHORD", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "OUT", "SHAKER EIGHTHS, SIDESTICK ON FOUR" }, {},
                  { "TWO ARPEGGIOS, ONE RHYTHM", "ONE ARPEGGIO, A STRUM RINGING UNDER" } },
                { "FINGERPICKING, SHAKER AND HATS", { "OUT", "QUIET ELECTRIC DOUBLE OF THE PICKING" }, { "HELD ROOT, A REPEAT ON FOUR EVERY OTHER BAR", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "SHAKER AND HATS, KICK EVERY OTHER BAR", "SHAKER ALONE, THEN THE HATS" }, {},
                  { "PICKING OVER THE HELD ROOT", "PICKING, A SECOND ON A HIGH SEESAW" } },
                { "HIGH ROLLED TRIADS OVER A UNISON LINE", { "SLOW LINE WITH THE BASS", "OUT" }, { "SLOW UNISON LINE, WALKS INTO THE CHANGES", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "HALF TIME, KICK ONE, TWO-AND, FOUR, RIDE ON THE BEATS", "HALF TIME, SNARE ON THREE, CLOSED HATS" }, {},
                  { "ROLLED TRIADS, A BREATH, THEN PICKED", "ROLLED TRIADS, A SECOND'S FILLS" } },
                { "STAB CELL ON THE WEAK SIXTEENTHS", { "ON-BEAT STABS UNDER THE CELL", "OUT" }, { "SIXTEENTH RIFF ON THE DOWNBEATS", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "SOFT RIDE SIXTEENTHS, THEN THE GROOVE", "KICK ON ONE, ONE-AND, TWO-A, THREE, THREE-AND, FOUR-AND" }, {},
                  { "STAB CELL, A BAR OFF", "STAB CELL, A SECOND AS THE BASS" } },
                { "DRONE PAIR AND HAMMER-ONS", { "OUT", "CLEAN ROOT AND FIFTH ON ONE AND THREE" }, { "ROOT ON ONE, PUSHED INTO THREE", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "HIGH STRINGS ON ONE AND THREE", "SILENT" }, { "SIXTEENTH HATS AND SHAKER, KICK ONE, THREE, THREE-AND", "PEDAL HAT QUARTERS, RIDE EIGHTHS, BACKBEAT" }, {},
                  { "HAMMER-ONS UNDER THE DRONE PAIR", "HAMMER-ONS, HIGH THIRDS OVER THEM" } },
                { "CLEAN STRUM WITH FLICKS", { "OUT", "THE SAME STRUM ON A CLEAN ELECTRIC" }, { "ROOTS ON ONE AND THREE", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "SOFT BACKBEAT, HAT EIGHTHS", "SIDESTICK BACKBEAT, HAT EIGHTHS" }, {},
                  { "SOFT QUARTERS, FLICK INTO TWO AND FOUR", "SOFT EIGHTHS, FLICK INTO EACH HALF BAR", "SOFT ACCENTS, LIGHT UPS" } },
                { "HIGH OSTINATO, LOW RIFF EVERY OTHER BAR", { "LOW RIFF EVERY OTHER BAR, THE OSTINATO OVER IT", "LOW RIFF EVERY OTHER BAR ALONE" }, { "THE LOW RIFF, EVERY OTHER BAR", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "PLUCKED OSTINATO IN OCTAVES", "SILENT" }, { "HATS ON THE BEATS, THE KICK SWAPS EACH BAR", "HATS ON THE BEATS, PLAIN BACKBEAT" }, {} },
                { "RIFF AFTER THE ONE, FOUR ON THE FLOOR", { "UNISON LINE OFF THE ONE, TRITONE UNDER", "UNISON LINE OFF THE ONE, FOURTH UNDER" }, { "DOUBLES THE GUITAR", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "FOUR ON THE FLOOR, SNARE FROM HALFWAY", "FOUR ON THE FLOOR, OPEN AND PEDAL HATS, BACKBEAT" }, {} },
                { "STRINGS PULSE, GUITARS OUT", { "OUT, THEN A MUTED CELL FROM HALFWAY", "OUT" }, { "OUT", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "STRINGS ROOT SIXTEENTHS IN OCTAVES", "STRINGS ROOT SIXTEENTHS, ACCENTS IN THREES" }, { "DOTTED KICK, BACKBEAT, OPEN HAT QUARTERS", "DOTTED KICK, BACKBEAT, A DOTTED HIT TO END" }, {} },
                { "SIX CHUGS, TWO HITS, A BAR OF RING", { "SIX CHUGS, TWO HITS, RING A BAR", "SIX CHUGS, TWO HITS, HIGH NOTES IN THE GAP" }, { "DOUBLES THE GUITAR", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "KICK BURST, CRASH QUARTERS, CHINA ON FOUR", "BACKBEAT UNDER CRASH QUARTERS" }, {} },
                { "PEDAL EIGHTHS, SUS4-TO-3 DYAD", { "MUTED PEDAL, SUS4 TO THIRD DYADS", "MUTED PEDAL ALONE" }, { "DOUBLES THE GUITAR", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "SNARE PICKUP INTO TWO AND FOUR, PEDAL KICK", "BACKBEAT, QUARTER HATS, PEDAL KICK" }, {} },
                { "GAPPED CHUGS, TREMOLO IN THE GAPS", { "GAPPED CHUGS, TREMOLO SECOND GUITAR", "GAPPED CHUGS ALONE" }, { "DOUBLES THE GUITAR", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "DOTTED SNARE BAR, THEN OPEN HAT EIGHTHS", "KICK ON THE CHUGS, BACKBEAT, OPEN HATS" }, {} },
                { "GALLOP THEN TREMOLO NOTE", { "GALLOP CELL, HIGH THIRD IN SIXTEENTHS", "GALLOP CELL, A SECOND GUITAR ON THE FIFTH" }, { "WITH THE GALLOP", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "KICK GALLOP, SNARE ON TWO-AND, CRASH EIGHTHS", "KICK GALLOP, BACKBEAT, RIDE" }, {} },
                { "CALL BAR, BASS ANSWER BAR", { "CHORD RUNG, THREE STABS, A BAR OFF", "CHORD RUNG, THREE STABS, EVERY BAR" }, { "ANSWERS IN THE EMPTY BAR", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "HITS WITH THE CALL, GROOVE IN THE ANSWER", "HALF TIME UNDER THE CALL" }, {} },
                // (0.216.0) Round eight's intros.
                { "ROOT-AND-THIRD EIGHTHS ALONE, THE KIT IN STAGES", { "ROOT AND THE KEY'S THIRD IN EIGHTHS, A SECOND'S HITS", "ROOT AND THE KEY'S THIRD IN EIGHTHS ALONE" }, { "WITH THE SECOND GUITAR'S HITS", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "HATS ON TWO AND FOUR, THEN KICK, THEN KICK EIGHTHS", "HATS ON TWO AND FOUR, THEN A BACKBEAT" }, {} },
                { "BASS FLICKS UNDER A KEYS RUN", { "OUT", "A HIGH ROOT EVERY BAR FROM HALFWAY" }, { "FLICKS ON ONE AND THREE", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "EIGHT-NOTE RUN FROM HALFWAY", "EIGHT-NOTE RUN THROUGHOUT" }, { "CLOSED HAT QUARTERS ONLY", "CLOSED HATS, KICK ON ONE" }, {} },
                // (0.215.0) Round eight's pre-chorus, interlude, bridges and breakdowns.
                { "WHOLE-NOTE LINE FALLING, FOUR ON THE FLOOR", { "TONIC HELD OVER THE FALLING LINE", "THE CHORD OVER EACH BASS NOTE" }, { "WHOLE NOTES FALLING FROM THE ROOT", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "HELD PADS", "SILENT" }, { "FOUR ON THE FLOOR, SIXTEENTH HATS, NO SNARE", "FOUR ON THE FLOOR, EIGHTH HATS, NO SNARE" }, {} },
                { "LOW PEDAL EVERY THIRD SIXTEENTH, CHROMATIC PAIRS ABOVE", { "LOW PEDAL IN THREES, CHROMATIC PAIRS OVER", "LOW PEDAL IN THREES ALONE" }, { "ROOT SIXTEENTHS", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "RIDE BELL EIGHTHS, KICK ONE AND THREE", "RIDE BELL EIGHTHS, BACKBEAT ONLY" }, {} },
                { "THREE-BAR DOTTED CYCLE UNDER A HIGH PEDAL", { "HIGH ROOT AND FOURTH IN EIGHTHS", "HIGH ROOT AND FIFTH IN EIGHTHS" }, { "THE THREE-BAR DOTTED CYCLE", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "CRASH AND KICK EVERY SIX SIXTEENTHS", "KICK EVERY SIX SIXTEENTHS, RIDE QUARTERS" }, {} },
                { "HELD THIRDS CLUSTER, KICK AND HATS BUILD", { "THIRDS CLUSTER RUNG FOUR BARS", "THIRDS CLUSTER EVERY TWO BARS" }, { "ROOT ON THE DRIVING FIGURE", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "KICK AND HATS, THE SNARE FROM HALFWAY", "KICK AND HATS, NO SNARE" }, {} },
                { "SNARE ON TWO AND THREE, BASS ON ONE AND FOUR", { "HIGH ROOT EIGHTHS, A HELD NOTE FROM HALFWAY", "HIGH ROOT EIGHTHS" }, { "ROOT ON ONE, THE HALF STEP UNDER ON FOUR", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "SNARE ON TWO AND THREE, OPEN HAT QUARTERS", "SNARE ON TWO AND THREE, RIDE EIGHTHS" }, {} },
                { "DOTTED CRASHES, CRASHES ON THE ANDS, A SNARE ROLL BAR", { "ROOT AND OCTAVE EIGHTHS, THE ROLL BAR FROM ONE-AND", "ROOT AND OCTAVE EIGHTHS ALL THROUGH" }, { "ROOT EIGHTHS", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "DOTTED CRASHES, ANDS, SNARE ROLL BAR", "DOTTED CRASHES, ANDS, A BACKBEAT UNDER" }, {} },
                { "HATS ALONE, BASS PUSHES ON FOUR, TOM BUILD", { "HIGH ROOT EIGHTHS, HALF STEP UNDER ON ONE AND THREE", "OUT" }, { "ONE NOTE ON FOUR, HELD OVER", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "OPEN HATS ON TWO TO FOUR, PEDAL ON THE ANDS, TOM BUILD", "HATS ONLY, NO BUILD" }, {} },
                { "BASS, HATS AND TOMS, THEN THE GUITAR AND FLOOR TOM", { "OUT, THEN POWER-CHORD EIGHTHS", "MUTED EIGHTHS, THEN OPEN" }, { "ROOT EIGHTHS", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "TOMS AND HATS, THEN THE FLOOR TOM EIGHTHS", "TOMS AND HATS ALL THROUGH" }, {} },
                { "HIGH DYAD EIGHTHS OVER SOFT TOM-AND-SNARE EIGHTHS", { "HIGH DYAD EIGHTHS, THE LOWER NOTE MOVING", "HIGH DYAD EIGHTHS, THE LOWER NOTE FIXED" }, { "OUT, THEN A PICKUP", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "SOFT SNARE AND TOM EIGHTHS, A BUILD TO END", "SOFT TOM EIGHTHS ONLY" }, {} },
                { "BROKEN FOUR-BAR BEAT UNDER STEADY EIGHTHS", { "POWER-CHORD EIGHTHS, HELD TO END", "POWER-CHORD EIGHTHS ALL THROUGH" }, { "TWO EIGHTHS ON ONE", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "BROKEN FOUR-BAR BEAT", "BROKEN FOUR-BAR BEAT, RIDE" }, {} },
                { "WHOLE-BAR CHORDS IN THE FLAT KEY, CHROMATIC SLIDE BACK", { "BORROWED CHORDS RUNG, A SLIDE BACK", "BORROWED CHORDS IN EIGHTHS, A SLIDE BACK" }, { "THE BORROWED ROOTS", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "BORROWED CHORDS HELD", "SILENT" }, { "RIDE EIGHTHS, QUARTER HATS, A TOM FILL UNDER THE SLIDE", "BACKBEAT, A TOM FILL UNDER THE SLIDE" }, {} },
                { "BASS NEIGHBOUR SIXTEENTHS UNDER LATE DYADS", { "LATE HIGH DYADS, A HELD DYAD ON ONE AND TWO", "LATE HIGH DYADS ALONE" }, { "NEIGHBOUR SIXTEENTHS ROUND THE ROOT", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "RIDE EIGHTHS, SOFT KICK AND SNARE", "RIDE QUARTERS, SOFT KICK AND SNARE" }, {} },
                { "QUARTER STABS OVER A HELD BASS, KICK 1, 2-A, 3, 3-AND", { "SHORT CHORDS ON EVERY QUARTER", "SHORT POWER CHORDS ON EVERY QUARTER" }, { "ROOT ON ONE, HELD FROM ONE-AND, AGAIN ON THREE", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "HELD PADS", "SILENT" }, { "KICK ONE, TWO-A, THREE, THREE-AND, OPEN HAT ANDS", "KICK ONE, TWO-A, THREE, THREE-AND, CLOSED EIGHTHS" }, {} },
                { "RISING FIFTHS ON 1, 1-A, 2-AND, BAND OUT", { "OUT", "THE RISING FIFTHS ON THE GUITAR" }, { "OUT", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "LOW RISING FIFTHS", "HIGH RISING FIFTHS" }, { "KICK AND OPEN HAT WITH THE FIFTHS, THE KIT BACK AFTER FOUR", "KICK AND OPEN HAT WITH THE FIFTHS ALL THROUGH" }, {} },
                { "UNISON CHROMATIC LINE, A BAR OF ROOT TREMOLO", { "CHROMATIC LINE, THEN HARMONIC FLURRY", "CHROMATIC LINE, THEN OUT" }, { "CHROMATIC LINE, THEN ROOT TREMOLO", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "OPEN HAT EIGHTHS, KICK AND SNARE ON THE LINE", "OPEN HAT EIGHTHS ONLY" }, {} },
                { "ONE HIT ON ONE-AND, EVERY OTHER BAR", { "ONE HIT ON ONE-AND, A BAR OF SILENCE", "ONE HIT ON ONE-AND EVERY BAR" }, { "WITH THE HITS", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "KICK AND CRASH WITH THE HITS", "KICK WITH THE HITS, NO CYMBALS" }, {} },
                // (0.214.0) Round eight's choruses.
                { "SIX-HIT CHORD BAR OVER THE ROOTS", { "WIDE CHORDS ON SIX HITS", "POWER CHORDS ON SIX HITS" }, { "ROOTS ON THE SIX HITS", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "RIDE EIGHTHS FROM ONE-AND, KICK ONE AND THREE", "CRASH EVERY OTHER BAR, CLOSED HAT EIGHTHS" }, {} },
                { "SIXTEENTH OCTAVES ON THE FLAT SEVEN OVER A ROOT RIFF", { "OCTAVES ON THE SEVENTH OVER THE ROOT RIFF", "OCTAVES ON THE SEVENTH ALONE" }, { "THE ROOT GROOVE, SEVENTH AND SIXTH TAILS", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "FOUR-KICK BURST, HAT EIGHTHS, CRASH EVERY TWO", "FOUR-KICK BURST, RIDE QUARTERS" }, {} },
                { "OCTAVES CLIMB A STEP A BAR", { "POWER CHORD EIGHTHS, THE OCTAVES CLIMBING OVER", "THE OCTAVES CLIMBING ALONE" }, { "THE CLIMB IN OCTAVES", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "KICK EIGHTHS, SNARE QUARTERS, CRASH EVERY BAR", "KICK EIGHTHS, BACKBEAT, HAT QUARTERS" }, {} },
                { "HALF-STEP SHOVE ON FOUR-AND", { "EIGHTHS, A HALF-STEP SHOVE ON FOUR-AND", "EIGHTHS, THE SHOVE AND A BROKEN SECOND GUITAR" }, { "ROOT EIGHTHS, THE SHOVE ON FOUR-AND", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "KICK WITH THE SHOVE, CRASH QUARTERS", "KICK WITH THE SHOVE, OPEN HAT QUARTERS" }, {} },
                { "CHORDS ON ONE, THREE, FOUR, FOUR-AND", { "HIGH CHORDS ON ONE, THREE, FOUR, FOUR-AND", "POWER CHORDS ON ONE, THREE, FOUR, FOUR-AND" }, { "ROOT ON ONE, THEN AFTER THE GUITAR", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "HALF TIME, KICK ON FOUR-AND, RIDE EIGHTHS", "HALF TIME, KICK ON FOUR-AND, QUARTER HATS" }, {} },
                { "AND-OF-ONE UNISON PUSHES", { "UNISON PUSHES OFF THE ONE", "UNISON PUSHES, THE ONE STRUCK EVERY FOURTH BAR" }, { "ROOT EIGHTHS", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "KICK ON THE PUSHES, OPEN HATS ON TWO, THREE AND FOUR", "KICK ON THE PUSHES, RIDE EIGHTHS" }, {} },
                { "UNISON PUSH RIFF, PAIRED-SNARE BAR EVERY FOURTH", { "THE PUSH RIFF, A BUSIER FOURTH BAR", "THE PUSH RIFF EVERY BAR" }, { "DOUBLES THE GUITAR", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "KICK WITH THE RIFF, PAIRED SNARES EVERY FOURTH", "KICK WITH THE RIFF, PLAIN BACKBEAT" }, {} },
                { "TWO HITS, THEN AIR", { "POWER CHORDS ON ONE AND TWO, HIGH QUARTERS OVER", "POWER CHORDS ON ONE AND TWO ALONE" }, { "ON ONE AND TWO", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "KICK ONE, TWO AND FOUR, SNARE THREE AND FOUR-AND", "KICK ONE, TWO AND FOUR, PLAIN SNARE" }, {} },
                { "HALF-STEP POWER CHORDS EACH HALF BAR, BASS ROOT-FIFTH-OCTAVE-FIFTH", { "HALF-STEP POWER CHORDS EACH HALF BAR", "HALF-STEP POWER CHORDS EACH BAR" }, { "ROOT, FIFTH, OCTAVE, FIFTH EACH HALF BAR", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "SNARE ON TWO, TWO-A AND FOUR, OPEN QUARTERS", "SNARE ON TWO, TWO-A AND FOUR, CRASH QUARTERS" }, {} },
                { "UNISON HITS, THE KICK ITS OWN WAY", { "UNISON HITS, THE LAST HELD", "UNISON HITS, A CHORD EACH HALF BAR" }, { "DOUBLES THE GUITAR", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "THE KICK ITS OWN WAY, OPEN HATS ON TWO, THREE AND FOUR", "THE KICK ITS OWN WAY, CLOSED HAT EIGHTHS" }, {} },
                // (0.236.0) Round nine's pre-choruses, intros, bridge, breakdowns and outros.
                { "RING ONCE, THE BASS MOVES THE CHANGES", { "THE KEY'S CHORD RUNG EVERY TWO BARS", "THE KEY'S CHORD RUNG EVERY BAR" }, { "THE CHANGES IN EIGHTHS UNDER THE RING", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "HALF-TIME SNARE, RIDE EIGHTHS", "BACKBEAT, CLOSED HAT EIGHTHS" }, {} },
                { "GAPPED QUARTERS OVER THE DISCO HAT", { "POWER CHORDS ON 1, 2, 4, A GAP ON 3", "POWER CHORDS ON EVERY QUARTER, SHORT" }, { "ROOT EIGHTHS WITH GAPS", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "STABS WITH THE GAPPED QUARTERS" }, { "DISCO HAT: CLOSED ON THE BEAT, GHOST ON THE E, OPEN ON THE AND", "DISCO HAT, NO GHOSTS" }, {} },
                { "HELD HORN LINE OVER THE RIDE GALLOP", { "POWER-CHORD EIGHTHS UNDER THE HORN", "OUT" }, { "ROOT EIGHTHS", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "HORN NOTE FROM TWO-AND, FALLING A STEP A BAR", "HORN NOTE IN OCTAVES" }, { "RIDE GALLOP, FOUR ON THE FLOOR", "RIDE GALLOP, BACKBEAT" }, {} },
                { "MUSIC-BOX OSTINATO, THE KIT BUILDS UNDER", { "OUT", "HIGH ROOT RUNG FROM HALFWAY" }, { "ROOTS FROM HALFWAY", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "MUSIC-BOX EIGHTHS IN OCTAVES", "MUSIC-BOX EIGHTHS, ONE OCTAVE" }, { "SIDESTICK, THEN KICK, THEN SIXTEENTH HATS", "SIDESTICK QUARTERS ALL THROUGH" }, {} },
                { "TRIBAL KICK EIGHTHS, FALLING BASS CELL", { "METALLIC DYAD STAB EVERY TWO BARS", "OUT" }, { "THREE-NOTE FALL EACH BEAT", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "KICK EIGHTHS, ACCENTED TOMS", "KICK EIGHTHS, FLOOR TOM ONLY" }, {} },
                { "SPARSE BASS AND A HIGH RUB OVER KICK QUARTERS", { "OUT", "A HIGH NOTE RUBBING A HALF STEP" }, { "ONE ROOT A BAR, THE FIFTH ON FOUR", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "A HIGH HALF-STEP RUB HELD", "A HIGH NOTE HELD" }, { "KICK QUARTERS, NOTHING ELSE", "KICK QUARTERS, CLOSED HAT EIGHTHS" }, {} },
                { "LOOP ALONE, THEN THE KEYS, THEN THE BASS", { "OUT", "POWER CHORD HELD IN THE LAST QUARTER" }, { "IN FROM THE SECOND HALF, ROOT EIGHTHS", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "IN FROM THE SECOND QUARTER, PULSED CHORDS", "IN FROM THE SECOND QUARTER, HELD" }, { "TOM LOOP, KICK QUARTERS, NO FILLS", "STRAIGHT GROOVE, CLOSED EIGHTHS" }, {} },
                { "DRONE AND HALF-STEP CALL OVER THE MACHINE", { "THE CHORD HELD, A HALF-STEP CALL OVER", "THE CHORD HELD ALONE" }, { "ROOT DRONE IN SIXTEENTHS", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "DRONE ON THE KEY'S ROOT", "SILENT" }, { "MACHINE: KICK EIGHTHS, SNARE TWO AND FOUR, SIXTEENTH HATS", "MACHINE WITHOUT HATS" }, {} },
                { "HALF-STEP TICK OVER A LONE KICK", { "ROOT AND THE HALF STEP ABOVE ON TWO, THREE, FOUR", "ROOT ON TWO, THREE, FOUR" }, { "ROOT ON ONE, FIFTH ON THREE", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "KICK EVERY OTHER BAR, RIDE EIGHTHS", "KICK EVERY BAR, RIDE EIGHTHS" }, {} },
                { "KEYS OVER THE MACHINE PULSE", { "OUT", "MUTED ROOT EIGHTHS" }, { "SEQUENCED ROOT SIXTEENTHS", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "A SYNTH CHORD A BAR OVER THE PULSE", "A SYNTH ARPEGGIO OVER THE PULSE" }, { "KICK QUARTERS, CLAP TWO AND FOUR, SIXTEENTH HATS", "KICK QUARTERS, CLAP TWO AND FOUR" }, {} },
                { "STABS EVERY OTHER BAR OVER A CLICK", { "STABS ON ONE AND ONE-AND, EVERY OTHER BAR", "A STAB ON ONE, EVERY OTHER BAR" }, { "WITH THE STABS", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "ORCHESTRA HIT WITH THE STABS" }, { "A CLICK ON THE QUARTERS", "A CLICK ON THE EIGHTHS" }, {} },
                { "BASS PULSE UNDER HELD CHORDS, DRUMS OUT", { "THE CHORD HELD TWO BARS", "THE CHORD HELD A BAR" }, { "ROOT EIGHTHS PULSING", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "HELD PADS", "SILENT" }, { "OUT", "A CRASH EVERY FOUR BARS" }, {} },
                { "STOMP ALONE, THEN THE PULSE", { "OUT, THEN MUTED ROOT EIGHTHS FROM HALFWAY", "OUT" }, { "OUT, THEN ROOT EIGHTHS FROM HALFWAY", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "STOMP: KICK ONE AND THREE, SNARE TWO AND FOUR, NO CYMBALS", "STOMP WITH A TAMBOURINE" }, {} },
                { "MACHINE STOMP OUTRO", { "POWER-CHORD EIGHTHS, ONE HIT TO END", "THE CHORD HELD, ONE HIT TO END" }, { "ROOT AND OCTAVE EIGHTHS, ONE HIT TO END", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "KICK EIGHTHS, SNARE AND SPLASH QUARTERS, ONE HIT", "KICK EIGHTHS, SNARE QUARTERS, ONE HIT" }, {} },
                { "HALF-TIME CHORDS OVER A MARCH", { "A CHORD EACH HALF BAR", "A CHORD EACH BAR" }, { "ROOTS EACH HALF BAR", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "MARCH, NO KICK", "MARCH WITH A HALF-TIME KICK" }, {} },
                // (0.238.0) Round nine's swung types (verse and chorus).
                { "TRIPLET STOMP, TRITONE CHUG", { "TRIPLET POWER CHORDS, ROOT AND FLAT FIVE", "ONE TRIPLET STAB EVERY OTHER BAR", "MUTED TRIPLET CHUGS ON THE ROOT" },
                  { "DOUBLES THE GUITAR", "CARRIES THE TRIPLETS ALONE", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SAW DOUBLES THE TRIPLETS", "SILENT", "HELD PADS" }, { "TRIPLET STOMP CELL", "TRIPLET STOMP, RIDE ON THE BEATS", "HALF-TIME TRIPLET STOMP" }, {} },
                { "SHUFFLE STOMP", { "LOW SHUFFLE RIFF, TURNAROUND EVERY FOURTH BAR", "SHUFFLED POWER CHORDS" },
                  { "SHUFFLE ON EVERY TRIPLET, DRONE FIRST", "DOUBLES THE GUITAR", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "FLAT-SEVEN SHUFFLE PULSE", "SILENT", "HELD PADS" }, { "SHUFFLE STOMP, KICK AND FLOOR, NO HATS", "SHUFFLE BACKBEAT, SHUFFLED RIDE" }, {} },
                // (0.235.0) Round nine's choruses.
                { "RING BAR, SIXTEENTH CHORD STREAM", { "RING BAR, THEN A CHORD ON EVERY SIXTEENTH", "THE STREAM EVERY BAR" }, { "WITH THE RING AND THE STREAM", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "KICK CLUSTERS IN THE STREAM BAR, OPEN EIGHTHS", "STRAIGHT KICK, OPEN EIGHTHS" }, {} },
                { "HOLD BAR, CHUG BAR, HALF-TIME SNARE", { "HOLD BAR, THEN A CHUG BAR", "HOLD BAR, THEN A CHUG BAR, A SECOND GUITAR'S SIXTEENTHS" }, { "ROOTS UNDER THE HOLDS", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "HALF-TIME SNARE IN THE HOLD BAR, CRASH EVERY BAR", "PLAIN BACKBEAT, CRASH EVERY BAR" }, {} },
                { "WHOLE-BAR CHORDS FALLING BY HALF STEPS, CHOIR PEDAL", { "A CHORD A BAR, FALLING A HALF STEP", "A CHORD A BAR ON THE CHORDS" }, { "WHOLE-BAR ROOTS FALLING A HALF STEP", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "CHOIR ON THE KEY'S FIFTH, A VOICE FOLLOWING", "CHOIR CHORDS" }, { "RIDE QUARTERS, CRASH MOST BARS, A BUILD TO END", "RIDE QUARTERS, PLAIN" }, {} },
                { "HELD POWER CHORDS OVER THE LOOP", { "A POWER CHORD HELD TWO BARS", "A POWER CHORD HELD EACH BAR" }, { "INTERLOCKING TWO-BAR LOOP", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "A HIGH FIFTH HELD OVER THE CHORDS", "HELD PADS" }, { "HALF-TIME LOOP, SPLASH ON THREE", "HALF-TIME LOOP, QUARTER HATS" }, {} },
                { "TWO CHORDS HELD OVER STACCATO ROOT QUARTERS", { "OUT", "CHORDS HELD TWO BARS" }, { "SHORT ROOT QUARTERS", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "ORGAN AND CHOIR HOLD EACH CHORD", "HELD PADS" }, { "FOUR ON THE FLOOR, NO HATS, A FILL TO END", "FOUR ON THE FLOOR, NO HATS" }, {} },
                { "PAIRS STEPPING DOWN A STEP A BAR", { "CHORD, DYAD, A STEP DOWN AND BACK", "THE SAME, 2+3+3 BARS TO END" }, { "DOUBLES THE GUITAR", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "CRASH QUARTERS, OPEN HATS ON THE ANDS", "RIDE QUARTERS, OPEN HATS ON THE ANDS" }, {} },
                { "RIFF BAR, HALF-STEP SLIDE BAR", { "RIFF BAR, THEN II AND FLAT II", "RIFF BAR, THEN A RUNG CHORD" }, { "DOUBLES THE GUITAR", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "STOMP, CRASH ON THE RIFF BAR", "STOMP, OPEN EIGHTHS" }, {} },
                { "PUNK EIGHTHS IN 3+3+2, SNARE ON THE DOTS", { "EIGHTHS CHANGING IN 3+3+2", "EIGHTHS ON THE BAR'S CHORD" }, { "DOUBLES THE GUITAR", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "SNARE ON THE DOTS, KICKS BETWEEN, A SKANK BAR", "SNARE ON THE DOTS, KICKS BETWEEN" }, {} },
                { "CHANT STOP: GUITAR ALONE", { "FIFTH HELD, THEN FOUR SHORT ROOTS", "FIFTH HELD, THEN TWO SHORT ROOTS" }, { "OUT", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "OUT", "A KICK ON THE LAST BAR'S ONE" }, {} },
                // (0.213.0) Round eight's verses.
                { "ROOT PAIRS IN THREES, TOP NOTE TURNS", { "ROOT PAIRS, THE TOP TURNING", "ROOT PAIRS, THE OCTAVE ONLY" }, { "UNDER THE PAIRS", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "OPEN HAT QUARTERS, KICK ROUND THE PAIRS", "CLOSED HATS, KICK ROUND THE PAIRS" }, {} },
                { "ROOT AND FLAT-SEVEN DYAD GROOVE", { "SEVENTH DYADS, SIXTHS EVERY OTHER TWO BARS", "SEVENTH DYADS ONLY" }, { "THE ROOT GROOVE, SEVENTH AND SIXTH TAILS", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "KICK ON THE GROOVE, OFF-BEAT HATS", "KICK ON THE GROOVE, RIDE QUARTERS" }, {} },
                { "TWO POWER CHORDS TRADED ACROSS THE BAR", { "TRADED WITH THE CHORD A THIRD UNDER", "TRADED WITH THE NEXT CHORD" }, { "DOUBLES THE GUITAR", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "ALTERNATING KICK, OPEN HAT EIGHTHS, CRASH QUARTERS LATE", "ALTERNATING KICK, CLOSED HAT EIGHTHS" }, {} },
                { "OFF-BEAT DYADS, SCRATCHES IN THE HOLES", { "OFF-BEAT DYADS, A SECOND'S SCRATCHES", "OFF-BEAT DYADS ALONE" }, { "WITH THE DYADS", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "KICK OFF THE BEAT, SNARE LATE, OPEN HAT OFF-BEATS", "KICK OFF THE BEAT, PLAIN BACKBEAT" }, {} },
                { "THE DOWNBEAT LEFT OUT, BAR BY BAR", { "LATE ENTRIES, ROCKING TO THE FLAT SEVEN", "LATE ENTRIES ON THE BAR'S CHORD" }, { "DOUBLES THE GUITAR", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "CRASH ON TWO, OPEN HATS ON THREE AND FOUR", "BACKBEAT, OPEN HATS ON THREE AND FOUR" }, {} },
                { "TWO EIGHTHS AND A REST, A LINE IN THE GAPS", { "TWO EIGHTHS AND A REST, A CLEAN ANSWER", "TWO EIGHTHS AND A REST ALONE" }, { "DOUBLES THE GUITAR", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "DRIVING KICK, OPEN HAT EIGHTHS", "DRIVING KICK, CLOSED HAT EIGHTHS" }, {} },
                { "CHORD, THEN A SIXTEENTH RUN TO THE BAR LINE", { "CHORD, THEN THE RUN UP", "CHORD, THE RUN UP, THEN DOWN" }, { "DOUBLES THE GUITAR", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "SYNCOPATED KICK, SIXTEENTH HATS", "SYNCOPATED KICK, EIGHTH HATS" }, {} },
                { "SIX ON, TWO OFF", { "THE RIFF SIX BARS, TWO EMPTY", "THE RIFF EVERY BAR" }, { "DOUBLES THE GUITAR", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "HALF TIME, GHOST ON FOUR-A, CRASH ON THE RETURN", "HALF TIME, QUARTER HATS, NO GHOSTS" }, {} },
                { "SEVEN-EIGHTH CYCLE OVER FOUR-FOUR", { "SEVEN-EIGHTH LOOP OVER HELD NOTES", "SEVEN-EIGHTH LOOP ALONE" }, { "HELD NOTES FOURTEEN EIGHTHS EACH", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "SEVEN-EIGHTH GROOVE", "STRAIGHT BACKBEAT UNDER THE LOOP" }, {} },
                { "OCTAVE GUITAR DOUBLES THE WALKING BASS RIFF", { "THE WALKING LINE IN OCTAVES", "THE WALKING LINE, SINGLE NOTES" }, { "THE WALKING LINE", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "SPARSE HALF TIME", "HALF TIME, RIDE EIGHTHS UNDER THE LINE" }, {} },
                { "SHORT, SHORT, LONG UNISON, EIGHTHS TO END", { "SHORT, SHORT, LONG, THE EIGHTH BAR IN EIGHTHS", "SHORT, SHORT, LONG EVERY BAR" }, { "DOUBLES THE GUITAR", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "KICK WITH THE HITS, RIDE QUARTERS", "KICK WITH THE HITS, CLOSED HAT EIGHTHS" }, {} },
                { "LINE BAR, CHORDS FROM ONE-AND", { "A LINE BAR, THEN CHORDS FROM ONE-AND", "CHORDS FROM ONE-AND EVERY BAR" }, { "DOUBLES THE GUITAR", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "FLOOR TOM LINE BAR, BACKBEAT CHORD BAR", "BACKBEAT EVERY BAR, CRASH ON FOUR-A" }, {} },
                { "BASS ALONE, A HALF-STEP TOUCH, QUARTER HATS", { "OUT", "A CHROMATIC LINE FROM HALFWAY" }, { "ROOT EIGHTHS, A HALF-STEP TOUCH", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "QUARTER HATS, A KICK EVERY FOUR BARS", "QUARTER HATS, SIDESTICK BACKBEAT" }, {} },
                { "PEDAL TRIAD WITH CLIMBING INNER VOICES", { "OUT, THEN ROOT EIGHTHS", "ROOT EIGHTHS THROUGHOUT" }, { "THE PEDAL FIGURE", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "CLIMBING VOICES OVER THE PEDAL", "THE CHORDS OVER THE PEDAL" }, { "KICK ON THE BASS, NO CYMBALS", "KICK ON THE BASS, QUARTER HATS" }, {} },
                { "UNISON LOW SIXTEENTHS OVER A TOM GROOVE", { "LOW SIXTEENTHS ON THE THREE-BAR PLAN", "LOW SIXTEENTHS ON THE CHORDS" }, { "DOUBLES THE GUITAR", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "THREE-BAR TOM GROOVE, NO CYMBALS", "THREE-BAR TOM GROOVE, HATS ON THE BEATS" }, {} },
                // (0.243.0) Round ten's intros and outros.
                { "TWO GUITARS INTERLOCK, NO DRUMS", { "TWO CLEAN GUITARS INTERLOCKING", "ONE CLEAN ARPEGGIO" }, { "OUT", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "OUT", "A CYMBAL SWELL INTO THE END" }, {} },
                { "A CAPPELLA HOOK, THEN THE BAND", { "OUT UNTIL THE LAST BAR'S PICKUP", "OUT" }, { "A PICKUP ON FOUR OF THE LAST BAR", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "A HELD NOTE FOR THE VOICE" }, { "A SNARE PICKUP ON FOUR OF THE LAST BAR", "STICK CLICKS ON THE LAST BAR" }, {} },
                { "PAD ALONE, THEN THE BASS PEDAL, THEN THE BAND", { "IN FOR THE LAST THIRD, POWER CHORDS RUNG", "IN FOR THE LAST THIRD, EIGHTHS" }, { "IN AT A THIRD ON THE KEY'S ROOT, THEN THE ROOTS", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "PAD CHORDS THROUGHOUT", "PAD CHORDS, A HIGH NOTE ADDED" }, { "IN FOR THE LAST THIRD, A BACKBEAT", "CYMBALS FROM A THIRD, THE BEAT FOR THE LAST" }, {} },
                { "PIANO ONE-NOTE PEDAL INTRO", { "A CLEAN NOTE A BAR FROM HALFWAY", "OUT" }, { "OUT, THEN ROOTS FROM HALFWAY", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "PIANO ONE-NOTE SIXTEENTHS ON THE CHORD'S FIFTH", "PIANO SIXTEENTH PEDAL, STRING FIFTH HELD" }, { "OUT", "OUT, THEN A KICK ON ONE FROM HALFWAY" }, {} },
                { "INSTRUMENTAL VERSE ON A BROKEN TRIAD", { "A BROKEN TRIAD OFF THE ONE", "BROKEN TRIAD OFF THE ONE, A RUNG CHORD UNDER" }, { "ROOT EIGHTHS UNDER THE BROKEN TRIAD", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "KICK AND HAT QUARTERS, TAMBOURINE, A TOM RUN EVERY FOUR", "EIGHTH HATS, KICK ONE AND THREE" }, {} },
                { "A KIT HIT ON THE AND OF FOUR", { "ONE HIT ON THE LAST BAR'S FOUR-AND", "A HELD CHORD, THEN THE HIT" }, { "THE HIT ON THE LAST BAR'S FOUR-AND", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "HATS COUNT QUARTERS, A FULL-KIT HIT ON FOUR-AND", "SILENT, A FULL-KIT HIT ON FOUR-AND" }, {} },
                { "VAMP TO A FADE", { "A CHORD RUNG A BAR, FADING", "EIGHTHS, FADING" }, { "ROOT EIGHTHS, FADING", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "HELD PADS", "SILENT" }, { "THE LOOP, A FILL EVERY FOUR, FADING", "RIDE AND SHAKER SIXTEENTHS, A STOP BAR EVERY FOUR, FADING" }, {} },
                { "RIFF VAMP ON THE RELATIVE MINOR", { "MUTED PENTATONIC RIFF ON THE SIXTH", "THE PENTATONIC RIFF, OPEN" }, { "DOUBLES THE GUITAR", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SYNCOPATED SIXTEENTH DYADS", "SILENT" }, { "KICK OFF THE BEAT, OPEN HATS ON THE E'S", "KICK OFF THE BEAT, CLOSED HATS" }, {} },
                { "SOLO OVER SNARE QUARTERS, BASS CLIMBING", { "RUNG CHORDS UNDER THE SOLO", "OUT" }, { "CLIMBING BY STEP EACH BAR", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "HELD PADS", "SILENT" }, { "SNARE ON EVERY QUARTER, KICK ON ONE AND THREE", "SNARE QUARTERS, RIDE EIGHTHS" }, {} },
                { "ONE HIT A BAR TO THE END", { "ONE CHORD HIT ON EACH BAR'S ONE", "ONE HIT A BAR, THE LAST HELD" }, { "THE ROOT ON EACH BAR'S ONE", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "KICK AND CRASH ON EACH BAR'S ONE", "KICK AND CRASH ON ONE, HATS BETWEEN" }, {} },
                { "EVERY BEAT HIT, THEN THE GUITAR ALONE", { "EVERY BEAT HIT, THEN A CHORD ALONE A BAR", "EVERY BEAT HIT, THEN EIGHTHS ALONE" }, { "EVERY BEAT, THEN OUT", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "CHORDS ON EVERY BEAT, THEN OUT" }, { "KICK, SNARE AND CRASH ON EVERY BEAT, THEN OUT", "KICK ON EVERY BEAT, THEN OUT" }, {} },
                { "STRINGS SIXTEENTHS, ENDING ON THE FOUR", { "OUT", "A RUNG CHORD EVERY TWO BARS" }, { "WHOLE NOTES ON THE ROOT", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "STRING SIXTEENTHS, THE LAST BAR ON THE FOUR CHORD", "STRING SIXTEENTHS" }, { "THE TOMS ROLL TO THE END", "OUT" }, {} },
                { "ENDS ON FLAT-SIX TO FLAT-SEVEN", { "STRUMMED, THE LAST TWO BARS FLAT SIX, FLAT SEVEN", "POWER CHORDS, ENDING FLAT SIX, FLAT SEVEN" }, { "ROOTS, ENDING FLAT SIX, FLAT SEVEN", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "HELD, ENDING FLAT SIX, FLAT SEVEN", "SILENT" }, { "BACKBEAT, THE LAST CHORD STRUCK ONCE", "HALF TIME, THE LAST CHORD STRUCK ONCE" }, {} },
                { "TOM BUILD INTO A DOUBLE-TIME CODA", { "HITS ON THREE, THEN A UNISON EIGHTH RIFF", "HITS, THEN POWER-CHORD EIGHTHS" }, { "DOUBLES THE GUITAR", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "TOM BUILD, THEN DOUBLE TIME", "TOM BUILD, THEN A BACKBEAT" }, {} },
                { "MAJOR TONIC TO END", { "RUNG CHORDS, THE LAST THE MAJOR TONIC", "EIGHTH PULSE, THE LAST THE MAJOR TONIC" }, { "PEDAL, THE LAST THE TONIC", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "STRING SIXTEENTHS, ENDING ON THE MAJOR TONIC", "HELD PADS" }, { "EIGHTH PULSE, A TOM ROLL, A CRASH TO END", "TOM ROLL TO THE CRASH" }, {} },
                { "HAND PERCUSSION, BAND OUT", { "OUT", "ONE SOFT NOTE EVERY FOUR BARS" }, { "OUT", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "ONE SOFT PAD NOTE", "SILENT" }, { "CONGAS AND BONGOS IN SPARSE SIXTEENTHS", "CONGAS AND A SHAKER" }, {} },
                { "THE KIT THINS, THE LAST CHORD RINGS", { "RUNG CHORDS, THE LAST HELD TO THE END", "EIGHTHS THINNING, THE LAST HELD" }, { "ROOTS, THE LAST HELD", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "HELD PADS", "SILENT" }, { "THINNING TO KICK ON ONE AND RIDE", "THINNING TO THE RIDE ALONE" }, {} },
                // (0.242.0) Round ten's pre-choruses, post-chorus, bridges and breakdowns.
                { "HALF-BAR CHANGES INTO A 3+2+3 STOP", { "HALF-BAR CHORDS, THE LAST BAR 3+2+3", "HALF-BAR EIGHTHS, THE LAST BAR 3+2+3" }, { "HALF-BAR ROOTS, THE LAST BAR 3+2+3", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "HELD PADS", "SILENT" }, { "BUILDING EIGHTHS, THE LAST BAR 3+2+3", "SNARE QUARTERS BUILDING, THE LAST BAR 3+2+3" }, {} },
                { "STOP-TIME HITS AND FILLS", { "CHORD ON ONE HELD, THEN A BAR OUT", "CHORD ON ONE, PUSH ON TWO-AND" }, { "WITH THE KICK: ONE, TWO-AND, THREE-AND, FOUR", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "STOP TIME: A HIT BAR, THEN A FILL BAR", "STOP TIME, TOMS IN THE FILL BAR" }, {} },
                { "TRIADS CLIMBING BY STEP", { "OUT", "SINGLE-NOTE ANSWERS TO THE KEYS" }, { "ROOT EIGHTHS CLIMBING, A WALK DOWN TO END", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "TRIAD EIGHTHS CLIMBING BY STEP", "TRIADS CLIMBING, HALF NOTES" }, { "EIGHTH HATS, TOMS ON THE E'S TO END", "BACKBEAT, A SNARE FILL ON THE E'S TO END" }, {} },
                { "VERSE RIFF, THE HATS DO THE BUILD", { "THE VERSE'S MUTED EIGHTHS", "THE VERSE'S RUNG CHORDS" }, { "ROOT EIGHTHS UNDER THE BUILD", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "HATS FROM QUARTERS TO EIGHTHS TO SIXTEENTHS", "OPEN HATS JOINING BY BARS" }, {} },
                { "ANTHEM HITS ON TWO, THREE-AND, FOUR-AND", { "TRIADS ON TWO, THREE-AND, FOUR-AND", "POWER CHORDS ON TWO, THREE-AND, FOUR-AND" }, { "ROOT EIGHTHS ON THE ANTHEM HITS", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "THE ANTHEM TRIADS HELD", "SILENT" }, { "BACKBEAT, KICK QUARTERS, A STOP AFTER TWO", "BACKBEAT, OPEN HATS" }, {} },
                { "QUIET BRIDGE, THEN A SNARE-ON-FOUR REBUILD", { "SOFT CLEAN DYAD EIGHTHS", "SOFT DYADS, POWER CHORDS IN THE LAST QUARTER" }, { "OUT, THEN IN WITH THE REBUILD", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "HELD PADS", "SILENT" }, { "OUT, THEN SNARE ON FOUR, THEN THE BACKBEAT", "OUT, THEN THE BACKBEAT" }, {} },
                { "UNISON PICKUPS INTO EACH DOWNBEAT", { "A UNISON PICKUP RUN INTO EACH BAR, THEN HELD", "THE PICKUP RUN EVERY OTHER BAR" }, { "DOUBLES THE GUITAR", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "BRASS ANSWERS IN EIGHTHS", "SILENT" }, { "KICK ON ONE AND THE A OF TWO, TAMBOURINE", "BACKBEAT, CRASHES TO END" }, {} },
                { "TWO-CHORD VAMP, OCTAVE BASS", { "A STAB ON FOUR EVERY OTHER BAR", "RUNG CHORDS, A STAB ON FOUR" }, { "OCTAVES IN A SYNCOPATED FIGURE", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "HELD PADS", "SILENT" }, { "BACKBEAT, A SNARE PICKUP EVERY OTHER BAR", "RIDE BACKBEAT, A SNARE PICKUP" }, {} },
                { "BOLERO CRESCENDO", { "THE DOTTED OSTINATO, GROWING", "THE OSTINATO, CHORDS FROM HALFWAY" }, { "THE DOTTED OSTINATO", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "IN AT A QUARTER, A HIGH LINE FROM HALFWAY", "SILENT" }, { "NO BACKBEAT: FLOOR TOM AND TAMBOURINE ON THE OSTINATO, GROWING", "THE OSTINATO ON CONGAS, A ROLL EVERY FOUR" }, {} },
                { "TONIC PEDAL, ONE CHORD HELD", { "ONE LONG NOTE EVERY FOUR BARS", "THE TONIC CHORD RUNG EVERY TWO BARS" }, { "TONIC EIGHTHS, BEATS ACCENTED", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "THE TONIC CHORD HELD THROUGHOUT", "THE TONIC CHORD, A SECOND VOICE STEPPING" }, { "FULL GROOVE, A SNARE BUILD IN THE LAST BAR", "FULL GROOVE, CRASH EVERY EIGHT" }, {} },
                { "HITS BAR, EIGHTHS BAR OVER A PEDAL", { "HITS ON ONE, THREE, FOUR AND FOUR-AND, THEN EIGHTHS", "HITS ON ONE, THREE, FOUR AND FOUR-AND" }, { "THE TONIC PEDAL UNDER THE HITS", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "HELD PADS", "SILENT" }, { "BACKBEAT UNDER THE HITS, OPEN HAT ON FOUR-AND", "THE KICK WITH THE HITS" }, {} },
                { "DRUMS AND VOICES BREAKDOWN", { "OUT", "ONE CHORD ON THE FIRST BAR" }, { "OUT", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "ONE HELD PAD" }, { "THE GROOVE ALONE, CLAPS ON TWO AND FOUR", "THE GROOVE ALONE, FLOOR TOM ON THE BEATS" }, {} },
                { "SUNG CHORUS OVER TOMS", { "OUT", "BACK FOR THE LAST BAR" }, { "OUT, THEN ROOTS ON ONE AND THREE FROM HALFWAY", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "TOMS, THEN KIT AND COWBELL, A SNARE BAR", "TOMS THROUGHOUT" }, {} },
                { "HIT, THEN THE HOOK ALONE", { "A HIT HELD, THEN OUT", "A HIT HELD EVERY FOUR BARS" }, { "THE HIT HELD WITH THE GUITAR", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "THE HOOK ALONE AFTER THE HIT", "THE HOOK, AN OCTAVE UP" }, { "A HIT AND A CRASH, THEN OUT", "A HIT EVERY FOUR BARS, HATS BETWEEN" }, {} },
                // (0.241.0) Round ten's choruses.
                { "POWER BALLAD CHORUS", { "A FULL CHORD RUNG EACH BAR", "CHORDS ON ONE AND THREE, THE LAST BAR SPLIT" }, { "ONE, TWO-AND, THREE, A WALK ON FOUR", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "ORGAN TRIAD HELD, A VOICE MOVING ON THREE", "PIANO BROKEN TRIAD UNDER THE CHORUS" }, { "BALLAD CHORUS: KICK ONE, TWO-AND, THREE", "BALLAD CHORUS ON THE RIDE" }, {},
                  { "OPEN EIGHTH STRUMS UNDER THE BALLAD", "BIG STRUMS ON ONE AND THREE UNDER THE BALLAD" } },
                { "THE FOURTH BAR HIT ON TWO, THREE, FOUR", { "RUNG CHORDS, THE FOURTH BAR HIT ON TWO, THREE, FOUR", "EIGHTHS, THE FOURTH BAR HIT ON TWO, THREE, FOUR" }, { "ROOT EIGHTHS, THE FOURTH BAR'S HITS", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "HELD PADS", "SILENT" }, { "BACKBEAT, THE FOURTH BAR'S HITS", "HALF TIME, THE FOURTH BAR'S HITS" }, {} },
                { "ANTHEM PUSH CHORUS", { "CHORD ON ONE, HITS ON FOUR AND FOUR-AND", "THE PUSHES WITH A HIGH CHORD OVER THEM" }, { "ROOT EIGHTHS, LOCKED ON FOUR AND FOUR-AND", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "PAD HELD, BRASS ANSWERS IN THE SECOND HALF", "PAD HELD UNDER THE PUSHES" }, { "ANTHEM BEAT, OPEN HAT EIGHTHS", "ANTHEM BEAT, KICK ON THREE-AND EVERY OTHER BAR" }, {} },
                { "FIRST CHORUS UNPLUGGED", { "OUT", "ONE CLEAN CHORD RUNG A BAR" }, { "OUT", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "STRINGS HOLD THE CHORDS", "SILENT" }, { "OUT", "A TAMBOURINE ON TWO AND FOUR" }, {},
                  { "FULL STRUMS ON THE BEATS, TRIADS ON THE ANDS", "FULL STRUMS ON THE BEATS" } },
                { "HALF-TIME BALLAD CHORUS, PUSH ON FOUR", { "POWER CHORD ON ONE, A PUSH ON FOUR", "POWER CHORD ON ONE, THE SECOND BAR ON THREE" }, { "DOUBLES THE GUITAR", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "HELD PADS", "SILENT" }, { "TWO-BAR HALF-TIME KIT, PEDAL HAT QUARTERS", "TWO-BAR HALF-TIME KIT, OPEN HAT ON FOUR" }, {} },
                { "HOOK HALF, THEN FOUR ON THE FLOOR", { "RUNG CHORDS, THEN EIGHTHS FROM HALFWAY", "EIGHTHS THROUGHOUT, OPEN FROM HALFWAY" }, { "ROOTS HELD, THEN EIGHTHS FROM HALFWAY", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "HELD PADS", "SILENT" }, { "BACKBEAT, THEN FOUR ON THE FLOOR FROM HALFWAY", "HALF TIME, THEN FOUR ON THE FLOOR FROM HALFWAY" }, {} },
                { "CHANT BARS", { "QUARTER HITS EVERY OTHER BAR, RUNG BETWEEN", "QUARTER HITS EVERY BAR" }, { "THE QUARTER HITS WITH THE GUITAR", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "KICK AND SNARE ON THE QUARTERS, CLAPS ON TWO AND FOUR", "STOMP: KICK ON ONE AND THREE, SNARE AND CLAP ON TWO AND FOUR" }, {} },
                { "BASS DROPS OUT FOR THE CHORUS", { "OUT", "A HIGH RUNG CHORD EVERY TWO BARS" }, { "OUT", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "STRINGS HELD EVERY TWO BARS", "STRINGS HELD, PIANO ON ONE" }, { "THE VERSE'S LOOP WITH WOODBLOCK SIXTEENTHS", "THE VERSE'S LOOP" }, {} },
                { "ORCHESTRAL PULSE, NO SNARE", { "A LOW HELD LINE, A NOTE A BAR", "OUT" }, { "THE ORCHESTRAL PULSE", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "STRINGS STAB ONE, TWO-AND, THREE, A GLISSANDO INTO EACH BAR", "STRING STABS ON ONE, TWO-AND, THREE" }, { "KICK ON THE EIGHTHS, PEDAL HAT AND RIDE, NO SNARE", "CYMBALS ONLY, NO KICK OR SNARE" }, {} },
                { "TWO-BAR STAB CHORUS", { "STABS ON ONE AND TWO-AND, THEN ONE AND THREE", "THE STABS, THE LAST CHORD PUSHED ON FOUR-AND" }, { "ROOTS ON THE STABS", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "PIANO EIGHTH TRIADS UNDER THE STABS", "HELD PADS" }, { "RIDE BELL QUARTERS, KICK INTO EVERY OTHER BAR", "RIDE BELL QUARTERS, A THIRD SNARE EVERY FOURTH BAR" }, {} },
                { "BALLAD CHORUS, MUTED SIXTEENTHS THROUGH THE CHORD", { "MUTED SIXTEENTH RUNS THROUGH THE CHORD", "MUTED RUNS, A SECOND GUITAR RINGING" }, { "ROOT EIGHTHS WITH CHROMATIC APPROACHES", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "KEYS ON TWO, TWO-AND, THREE", "ELECTRIC PIANO QUARTERS" }, { "BALLAD GROOVE, KICK ON ONE AND THE A OF FOUR", "BALLAD GROOVE, A TOM PICKUP AT THE PHRASE ENDS" }, {} },
                { "HELD CHORDS UNDER PIANO TRIADS", { "HELD CHORD, PUSHES ON THREE-AND AND FOUR-AND", "HELD CHORD, ONE PUSH ON FOUR-AND" }, { "EIGHTHS WITH BEAT THREE EMPTY", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "PIANO EIGHTH TRIADS UNDER THE PUSHES", "HELD PADS" }, { "OPEN HAT ON TWO, THREE AND FOUR", "BALLAD RIDE ON THE ANDS" }, {} },
                // (0.257.0) Round eleven's intros and outros.
                { "THE RIFF, A KICK ON ONE, THEN EVERYONE", { "MUTED RIFF ALL THROUGH", "MUTED RIFF, A HIGH NOTE HELD TO END" }, { "OUT, THEN THE ROOT ON ONE", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "OUT, THEN A KICK ON ONE", "OUT, THEN A KICK AND CRASH ON ONE" }, {} },
                { "ONE BAND HIT, THEN THE ARPEGGIO ALONE", { "A HIT, THEN A SIXTEENTH ARPEGGIO IN TWO OCTAVES", "A HIT, THEN THE ARPEGGIO, ONE OCTAVE" }, { "A HIT, A LONE ROOT, THEN OUT", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "A HIT, KICK AND CRASH ON ONE, THEN OUT", "A HIT, THEN OUT" }, {} },
                { "SLOW CHROMATIC DESCENT, HIGH DYAD PEDAL OVER", { "OUT, THEN POWER CHORDS ON THE FALLING ROOTS", "POWER CHORDS ON THE FALLING ROOTS" }, { "ROOTS FALLING BY HALF STEPS, A BAR THEN TWO HALVES", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "A HIGH ROOT-AND-FIFTH DYAD ON THE EIGHTHS IN THE LAST QUARTER", "SILENT" }, { "KICK BAR, SNARE BAR, RIDE EIGHTHS", "KICK BAR, SNARE BAR, OPEN HAT SIXTEENTHS FROM HALFWAY" }, {} },
                { "PICKED SIXTEENTH FIGURE UNDER A HIGH DYAD STAB", { "A HIGH STAB, THEN A PICKED SIXTEENTH FIGURE", "THE PICKED FIGURE, A SECOND GUITAR ON THE STAB" }, { "OUT", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "OUT", "CLOSED HATS ON THE SIXTEENTHS" }, {} },
                { "KEYS CHORD EIGHTHS ALONE, THEN THE PICKUP", { "OUT", "ONE HELD NOTE A BAR" }, { "OUT", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "CHORD EIGHTHS, THE BASS NOTE FALLING", "CHORD EIGHTHS, A CHORD A BAR" }, { "OUT BUT A PICKUP ON THREE-AND, FOUR AND FOUR-AND", "OUT BUT A SNARE ROLL IN THE LAST BEAT" }, {} },
                { "SNARE ON EVERY CHUG, THEN THE KICK", { "ROOT CHUGS, A CHORD ON FOUR-AND", "ROOT CHUGS, CHORDS FROM TWO TO THREE-AND" }, { "DOUBLES THE GUITAR", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "SNARE ON EVERY GUITAR HIT, THE KICK FROM HALFWAY", "SNARE ON EVERY GUITAR HIT ALONE" }, {} },
                { "THE RIFF ALONE, QUARTER HITS, A TOM FILL", { "THE RIFF TWO BARS, THEN QUARTER HITS", "THE RIFF ALL THROUGH" }, { "IN ON THE THIRD BAR OF EACH FOUR", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "OUT, QUARTER HITS, THEN A SIXTEENTH TOM FILL", "OUT, THEN QUARTER HITS" }, {} },
                { "TWO-SIXTEENTH STAB OVER HAND PERCUSSION", { "TWO SIXTEENTHS ON ONE, A CHORD EVERY FIFTH BAR", "TWO SIXTEENTHS ON ONE, THEN SILENCE" }, { "DOUBLES THE GUITAR", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "CONGA SIXTEENTHS, KICK AND CRASH ON THE STAB", "CONGA SIXTEENTHS ALONE" }, {} },
                { "HELD CHORD OVER HAT SIXTEENTHS, THEN THE RIFF ALONE", { "A HELD CHORD, THEN THE RIFF FROM HALFWAY", "THE RIFF ALONE ALL THROUGH" }, { "OUT, THEN THE RIFF'S ROOTS IN THE LAST BAR", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "HAT SIXTEENTHS, THEN OPEN HAT EIGHTHS AND A PICKUP", "HAT SIXTEENTHS ALL THROUGH" }, {} },
                { "HIGH NOTE IN THREES AND A FOUR", { "A HIGH NOTE ON 3+3+3+3+4, HELD EVERY FOURTH BAR", "A HIGH NOTE ON 3+3+3+3+4" }, { "OUT", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "OUT", "CLOSED HATS ON THE PULSE" }, {} },
                { "INNER LINE OVER A HELD ROOT, FOUR ON THE FLOOR", { "A HELD ROOT, A SECOND NOTE MOVING IN HALF NOTES", "A HELD ROOT, THE INNER LINE IN QUARTERS" }, { "ROOT QUARTERS", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "KICK ONE, TWO, THREE, THREE-A, OPEN HATS ON THE BEATS", "FOUR ON THE FLOOR, OPEN HATS, CRASH EVERY TWO BARS" }, {} },
                { "PAD BAR, PIANO OCTAVE ANSWER BAR", { "OUT", "ONE HELD NOTE A BAR" }, { "A LOW ROOT ON ONE OF THE PAD BARS", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "A SUS PAD BAR, THEN A FALLING PIANO OCTAVE BAR", "THE SUS PAD EVERY BAR" }, { "PEDAL HAT ON TWO AND FOUR", "OUT" }, {} },
                { "BRASS HOOK OVER HELD STRINGS, NO DRUMS", { "OUT", "ONE HELD NOTE A BAR" }, { "A PEDAL A BAR", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "A HOOK OVER HELD STRINGS", "HELD PADS" }, { "OUT, THEN A TOM PICKUP IN THE LAST TWO BARS", "OUT UNTIL THE LAST BAR'S FILL" }, {} },
                { "WHOLE-BAR CHORDS OVER A BASS ON ONE, THREE AND FOUR", { "A CHORD A BAR, POWER CHORDS ON ONE, THREE AND FOUR", "A CHORD A BAR, ONE HIT TO END" }, { "ROOTS ON ONE, THREE AND FOUR", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "HELD PADS", "SILENT" }, { "HALF TIME, KICK ONE AND TWO, CRASH QUARTERS", "HALF TIME, RIDE ON THREE AND FOUR" }, {} },
                { "EIGHTHS ON ONE AND FIVE IN TURN", { "THE TONIC'S EIGHTHS, THEN THE FIFTH'S, IN TURN", "THE TONIC'S EIGHTHS, THEN THE FIFTH'S, THE LAST BAR RUNG" }, { "DOUBLES THE GUITAR", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "LONG HIGH NOTES ON THE TONIC AND THIRD", "SILENT" }, { "KICK AND SNARE QUARTERS", "OUT" }, {} },
                { "THE RIFF, THREE HITS AND OUT", { "THE RIFF, THEN HITS ON TWO, TWO-AND AND THREE", "THE RIFF, THEN ONE HIT ON TWO" }, { "DOUBLES THE GUITAR", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "KICK QUARTERS, THE LAST BAR'S THREE HITS", "BACKBEAT, THE LAST BAR'S THREE HITS" }, {} },
                { "GUITAR ALONE, THEN THREE HITS RUNG TWICE", { "ALONE, THREE HITS RUNG TWICE, THE LAST CHORD HELD", "ALONE, THEN THE LAST CHORD HELD" }, { "THE THREE HITS, THEN THE ROOT HELD", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "KICK AND CRASH ON THE THREE HITS", "OUT UNTIL THE LAST BAR'S FILL" }, {} },
                { "OCTAVE TREMOLO CREEPING UP", { "OCTAVE SIXTEENTHS UP A HALF STEP EVERY TWO BEATS", "OCTAVE SIXTEENTHS UP A HALF STEP EVERY BAR" }, { "THE CREEP AN OCTAVE UNDER", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "KICK SIXTEENTHS, CRASH QUARTERS, BACKBEAT", "KICK SIXTEENTHS, BACKBEAT, RIDE" }, {} },
                { "SNARE QUARTERS, KICK ON THREE-AND AND FOUR-AND", { "OUT", "TWO PICKED NOTES A BAR" }, { "SLAP FIGURE, ROOT TO OCTAVE AND BACK", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "A SIXTEENTH ARPEGGIO, ROOT, FIFTH AND OCTAVE", "HELD PADS" }, { "SNARE QUARTERS, KICK THREE-AND AND FOUR-AND, HATS ON THE ANDS", "SNARE QUARTERS, KICK THREE-AND AND FOUR-AND, RIDE" }, {} },
                // (0.256.0) Round eleven's breakdowns.
                { "SNARE PAIRS ON THE HALF-STEP CELL", { "HALF-STEP CELL IN THREES", "HALF-STEP CELL, NO RUN" }, { "DOUBLES THE GUITAR", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "SNARE PAIRS EVERY SIX SIXTEENTHS, KICK BETWEEN", "SNARE PAIRS, NO HATS" }, {} },
                { "UNISON STAB BAR, BLAST BAR, IN TURN", { "STABS, THEN THE CHORDS AS SIXTEENTH SINGLES", "UNISON STABS EVERY BAR" }, { "DOUBLES THE GUITAR", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "STABS WITH KICK, CRASH AND CHINA, THEN A BLAST BAR", "STABS WITH KICK AND CRASH, A BACKBEAT BAR" }, {} },
                { "ONE CHORD RUNG FOUR BARS, SYNCOPATED HALF TIME", { "ONE CHORD STRUCK AND RUNG FOUR BARS", "ONE CHORD RUNG TWO BARS" }, { "ROOT PUSHES WITH THE FLAT THREE", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "HALF-TIME SYNCOPATED KICK, RIDE QUARTERS", "HALF-TIME SYNCOPATED KICK, CLOSED HATS" }, {} },
                { "KICK ONE BAR, SNARE THE NEXT, CRASH QUARTERS", { "QUARTER POWER CHORDS, A CHORD A BAR", "QUARTER POWER CHORDS, EVERY FOURTH BAR HELD" }, { "DOUBLES THE GUITAR", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "KICK ON ONE, THEN SNARE ON ONE, CRASH QUARTERS", "KICK AND SNARE IN TURN, RIDE QUARTERS" }, {} },
                { "DOTTED SNARE OVER SIXTEENTH KICKS", { "TREMOLO ROOT WITH THE FLAT SEVEN, A STUTTER CELL EVERY FOURTH PAIR", "TREMOLO ROOT WITH THE FLAT SEVEN" }, { "DOUBLES THE GUITAR", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "A LOW STRING CHORD ON ONE AND TWO-AND", "SILENT" }, { "SIXTEENTH KICKS, SNARE ON ONE, TWO-AND AND FOUR", "SIXTEENTH KICKS, SNARE ON ONE, TWO-AND AND FOUR, OPEN HATS" }, {} },
                { "FOUR CHUGS, THEN SIX BEATS RUNG", { "FOUR CHUGS, THE THIRD ON THE FLAT TWO, THEN RUNG", "FOUR CHUGS ON THE ROOT, THEN RUNG" }, { "THE CHUGS, THEN THE ROOT HELD", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "KICK AND CRASH ON THE CHUGS, THEN KICK QUARTERS UNDER OPEN HATS", "KICK AND CRASH ON THE CHUGS, THEN A HALF-TIME BACKBEAT" }, {} },
                { "TOMS AND KICK ON THE HITS, NO CYMBALS", { "MUTED HITS ON ONE, TWO-A, THREE, THREE-AND", "MUTED HITS, A PUSH ON FOUR-AND EVERY OTHER BAR" }, { "DOUBLES THE GUITAR", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "KICK AND FLOOR TOM ON THE HITS, NOTHING ELSE", "KICK AND FLOOR TOM ON THE HITS, A TOM PAIR TO END" }, {} },
                { "BAND HITS ON SNARE AND CRASH, NO KICK", { "SUS AND ADD-NINE HITS IN A TWO-BAR FIGURE", "POWER-CHORD HITS IN A TWO-BAR FIGURE" }, { "THE TWO-BAR FIGURE'S ROOTS", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "CHORD HITS WITH THE BAND", "SILENT" }, { "SNARE AND CRASH ON THE HITS, NO KICK", "SNARE AND CRASH ON THE HITS, A SNARE SWELL TO END" }, {} },
                { "DRUMS OUT, DOTTED SYNTH BASS AND A HIGH THIRD", { "OUT, THEN THE SIXTEENTH CHUG FROM HALFWAY", "OUT" }, { "DOTTED OCTAVE RIFF ALONE", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "HIGH ROOT AND THIRD ON ONE AND ONE-A, AN ANSWER EVERY OTHER BAR", "HIGH ROOT AND THIRD ON ONE AND ONE-A" }, { "OUT, THEN FOUR ON THE FLOOR FROM HALFWAY", "OUT UNTIL THE LAST BAR'S FILL" }, {} },
                { "SYNCOPATED CHUG, GHOST SNARES", { "HELD CHORDS, THEN ROOT CHUGS FROM ONE-AND", "ROOT CHUGS FROM ONE-AND EVERY BAR" }, { "DOUBLES THE GUITAR", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "SYNCOPATED KICK, SNARE ON THREE WITH GHOSTS", "SYNCOPATED KICK, SNARE ON THREE, NO GHOSTS" }, {} },
                { "FOUR-SIXTEENTH BURST ON ONE, THEN SILENCE", { "THE BURST, PUSHED CHORDS EVERY FOURTH BAR", "THE BURST EVERY BAR" }, { "DOUBLES THE GUITAR", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "KICK WITH THE BURST, SNARE ON TWO, OPEN HATS ON ONE AND TWO", "KICK WITH THE BURST, SNARE ON TWO" }, {} },
                { "HOOK OVER HELD ROOTS, KICK ON ONE AND FOUR-AND", { "ROOT ON ONE, FIFTH ON FOUR-AND", "OUT" }, { "ROOT ON ONE, FIFTH ON FOUR-AND, HELD", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "A HOOK OVER HELD STRINGS", "HELD PADS" }, { "KICK ON ONE AND FOUR-AND, OPEN HATS, BACKBEAT IN THE SECOND HALF", "KICK ON ONE AND FOUR-AND, OPEN HATS" }, {} },
                // (0.255.0) Round eleven's bridges.
                { "HELD CLUSTERS, RIDE ROLLS ONLY", { "THREE-NOTE CLUSTERS HELD", "CLUSTERS HELD TWO BARS" }, { "OUT", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "RIDE ROLLS SWELLING, NO KICK OR SNARE", "RIDE ROLLS, THEN THE KIT BUILDS BACK" }, {} },
                { "RUNG SEVENTHS, SNARE ON ONE ONLY", { "A SEVENTH CHORD RUNG TWO BARS, AN ARPEGGIO UP IN THE FOURTH", "A SEVENTH CHORD RUNG TWO BARS" }, { "WITH THE KICK ON THREE AND FOUR-AND", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "SNARE ON ONE, KICK THREE AND FOUR-AND, TOMS EVERY FOURTH BAR", "SNARE ON ONE, KICK THREE AND FOUR-AND, RIDE QUARTERS" }, {} },
                { "DOTTED SINGLE NOTES OVER THE ARPEGGIO", { "HIGH CHORD TONES ON A DOTTED QUARTER, THEN QUARTERS", "OUT" }, { "ROOTS HELD", "ROOT EIGHTHS", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "THE VERSE GROOVE: KICK ONE, ONE-AND, TWO-A, THREE-AND", "THE VERSE GROOVE UNDER THE RIDE" }, {}, { "A RINGING SIXTEENTH ARPEGGIO" } },
                { "HIGH AND LOW TRIADS IN SIXTEENTHS", { "HIGH TRIAD, THEN LOW TRIAD TWICE, IN SIXTEENTHS", "HIGH AND LOW TRIADS, A ONE-NOTE OCTAVE LEAD FROM HALFWAY" }, { "DOTTED QUARTERS, A SLOW LINE BETWEEN ROOTS", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "KICK QUARTERS, SIXTEENTH HATS, NO SNARE, A ROLL AT THE END", "KICK QUARTERS, SIXTEENTH HATS, NO SNARE" }, {} },
                { "QUARTER CHORDS ROCKING BY HALF STEPS", { "QUARTER POWER CHORDS ROCKING BY HALF STEPS", "QUARTER POWER CHORDS ON THE ROOT" }, { "DOUBLES THE GUITAR", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "SNARE ON EVERY BEAT, KICK BETWEEN, DOUBLED IN BARS THREE AND FOUR", "SNARE ON EVERY BEAT, KICK BETWEEN, CRASH QUARTERS" }, {} },
                { "ROOT, FIFTH, FOURTH EIGHTH CELL, HALF TIME", { "ROOT, FIFTH, FOURTH CELL, A STRUMMED BAR EVERY OTHER", "THE ROOT, FIFTH, FOURTH CELL EVERY BAR" }, { "ROOTS HELD", "ROOT EIGHTHS", "LOCKED WITH THE KICK" },
                  { "HELD PADS", "SILENT" }, { "HALF TIME, KICK ONE, TWO-AND AND FOUR-AND, QUARTER HATS", "HALF TIME, KICK ONE, TWO-AND AND FOUR-AND, A SNARE BAR TO END" }, {} },
                { "3+3+2 CHUG UNDER A FALLING OCTAVE LINE", { "ROOT AND FLAT TWO ON THE 3+3+2, A FALLING OCTAVE LINE FROM HALFWAY", "ROOT AND FLAT TWO ON THE 3+3+2" }, { "DOUBLES THE GUITAR", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "3+3+2 KICK, SNARE ON THREE, RIDE, THEN OPEN SIXTEENTHS", "3+3+2 KICK, SNARE ON THREE, RIDE" }, {} },
                { "OPEN ADD-NINE ARPEGGIO, DOTTED CRASHES", { "OPEN ADD-NINE SHAPES PICKED IN EIGHTHS", "ADD-NINE SHAPES PICKED IN QUARTERS" }, { "ROOTS ON ONE, TWO-AND AND FOUR, THEN WHOLE NOTES", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "CRASH ON ONE, TWO-AND AND FOUR, QUARTER HATS", "RIDE EIGHTHS, KICK ON ONE, TWO-AND AND FOUR" }, {} },
                { "NO DOWNBEAT, SNARE RUN INTO FOUR", { "OCTAVE PAIRS FALLING A STEP EVERY THREE SIXTEENTHS", "THE FALLING OCTAVES, A SECOND GUITAR OFF THE BEAT" }, { "ROOTS ON ONE, TWO AND THREE", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "A BROKEN PIANO CHORD ON ONE, ONE-AND AND FOUR-AND", "SILENT" }, { "KICK ON TWO AND THREE, CRASH ON TWO, A SNARE RUN INTO FOUR", "KICK ON TWO AND THREE, CLOSED EIGHTHS" }, {} },
                { "BASS WALK, THEN TOMS, THE KIT, A TREMOLO WALL", { "OUT, SPARSE NOTES, PICKED DYADS, THEN A TREMOLO WALL", "OUT UNTIL THE LAST QUARTER, THEN A TREMOLO WALL" }, { "A TWO-CHORD PAIR IN EIGHTHS, THEN TREMOLO", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "OUT, FLOOR TOM EIGHTHS, THE KICK, THEN THE WALL", "FLOOR TOM EIGHTHS, THEN THE KICK" }, {} },
                { "CLEAN RIFF, KICK EVERY THREE BEATS", { "THE CHORDS PICKED QUIETLY", "OUT" }, { "OUT, THEN WHOLE NOTES", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "HELD PADS", "SILENT" }, { "KICK EVERY THREE BEATS, QUARTER HATS, A HIT AT THE END", "KICK EVERY THREE BEATS, QUARTER HATS" }, {} },
                { "PIANO ROCKING, A UNISON CLIMB IN EACH BAR'S SECOND HALF", { "OUT", "ONE HELD NOTE A BAR" }, { "ROOT HELD, THEN A CLIMB INTO THE NEXT CHORD", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "PIANO ROCKING: THE LOW ROOT ON THE BEATS, THE CHORD ON THE ANDS", "PIANO ROCKING, STRINGS CLIMBING WITH THE BASS" }, { "BALLAD KICK, AN OPEN HAT EVERY OTHER BAR", "BALLAD KICK UNDER THE RIDE" }, {} },
                { "BASS RIFF OVER KICK QUARTERS, THEN TOMS, THEN THE ROLL", { "OUT, ONE CHORD RUNG IN THE LAST BAR", "OUT" }, { "A WALKING RIFF, TWO NOTES A BEAT", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "KICK QUARTERS, THEN TOMS, THEN A SNARE ROLL", "KICK QUARTERS, THEN TOMS" }, {} },
                { "RIDE GALLOP ALONE OVER QUARTER CHORDS", { "QUARTER POWER CHORDS STEPPING DOWN, TWO BARS A CHORD", "QUARTER POWER CHORDS, A CHORD A BAR" }, { "ROOT QUARTERS", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "LONG TONES RISING AND FALLING BY STEP", "SILENT" }, { "RIDE GALLOP ALONE, A CRASH AND KICK TO START", "RIDE GALLOP ALONE" }, {} },
                { "THREE PUSHED HITS, A BAR OF RIDE", { "THREE PUSHED HITS, THEN A BAR OUT", "THREE PUSHED HITS EVERY BAR" }, { "THE HITS' ROOTS HELD", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "KICK AND CRASH ON THE HITS, THEN A BAR OF RIDE", "KICK AND CRASH ON THE HITS, RIDE BETWEEN" }, {} },
                { "CLEAN EIGHTH ARPEGGIO, SNARE ON TWO, THREE-AND, FOUR, FOUR-AND", { "CLEAN ROOT, FIFTH, OCTAVE EIGHTHS", "CLEAN EIGHTHS, A FIFTH DYAD HELD FROM HALFWAY" }, { "OUT, THEN ROOTS FROM HALFWAY", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "SNARE ON TWO, THREE-AND, FOUR AND FOUR-AND, NO HATS", "THE SAME KICK, BACKBEAT, NO HATS" }, {} },
                { "SHARP-FOUR ARPEGGIO, A HELD CHORD BAR", { "A SHARP-FOUR ARPEGGIO FALLING, THEN THE TONIC HELD", "THE ARPEGGIO EVERY BAR" }, { "THE TONIC ON THE CHORD BARS", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "RIDE QUARTERS, KICK ON ONE, NO SNARE", "RIDE EIGHTHS, KICK ON ONE, NO SNARE" }, {} },
                { "HELD POWER CHORD, OCTAVE PICKUP INTO EACH BAR", { "A POWER CHORD HELD, AN OCTAVE PAIR INTO THE NEXT", "A POWER CHORD HELD A BAR" }, { "ROOT EIGHTHS", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "KICK ONE, TWO-A, THREE, THREE-AND, OPEN HAT QUARTERS", "KICK ONE, TWO-A, THREE, THREE-AND, CLOSED HATS, CRASH EVERY FOUR" }, {} },
                { "KIT IN EIGHTHS, THEN CRASH HITS AND TOM BARS", { "ROOT EIGHTHS, THEN HITS AND A LONE NOTE", "ROOT EIGHTHS ALL THROUGH" }, { "ROOT EIGHTHS, THEN HELD AND A WALK", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "KICK, SNARE AND FLOOR TOM ON EVERY EIGHTH, THEN CRASH HITS AND TOM BARS", "KICK, SNARE AND FLOOR TOM ON EVERY EIGHTH, ALL THROUGH" }, {} },
                { "SNARE ON TWO ONLY, TOM PAIR ON THREE-AND AND FOUR", { "CLEAN CHORDS PUSHED, THE NEXT ONE EMPTY", "POWER CHORDS PUSHED, THE NEXT ONE EMPTY" }, { "DOUBLES THE GUITAR", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "SNARE ON TWO ONLY, A TOM PAIR, HAT EIGHTHS", "SNARE ON TWO ONLY, HAT EIGHTHS" }, {} },
                { "EVERYTHING ON THREE-AND AND FOUR-AND", { "OUT", "A CHORD ON THREE-AND AND FOUR-AND" }, { "THREE-AND ON THE ROOT, FOUR-AND ON THE NEXT", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "STRINGS STRUCK ON FOUR-AND, TIED OVER", "SILENT" }, { "KICK ON THREE-AND AND FOUR-AND, SNARE ON TWO, SIXTEENTH HATS", "KICK ON THREE-AND AND FOUR-AND, SNARE ON TWO, RIDE" }, {} },
                { "A NOTE CLIMBING A STEP A BEAT OVER A HELD OCTAVE", { "A HELD OCTAVE, A SECOND GUITAR CLIMBING A STEP A BEAT", "THE CLIMB ALONE" }, { "ONE, TWO-A, THREE-AND AND FOUR", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "KICK ONE, TWO-A, THREE-AND, RIDE EIGHTHS", "KICK ONE, TWO-A, THREE-AND, CLOSED EIGHTHS" }, {} },
                // (0.254.0) Round eleven's pre-choruses and post-choruses / interludes.
                { "BASS AND GUITAR TRADE BEATS IN SIXTEENTHS", { "HIGH THIRD IN SIXTEENTHS ON TWO AND FOUR", "HIGH THIRD ON TWO AND FOUR, A LOW STOP AT THE END" }, { "ROOT SIXTEENTHS ON ONE AND THREE", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "HATS AND RIDE, THEN KICK, SNARE PICKUPS AND CRASH EIGHTHS", "CRASH EIGHTHS, KICK AND SNARE PICKUPS ALL THROUGH" }, {} },
                { "UNISON HITS ON ONE, ONE-AND, TWO, THREE, THREE-AND, FOUR-AND", { "HELD UNISON HITS", "UNISON HITS, SHORT" }, { "DOUBLES THE GUITAR", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "KICK AND CRASH WITH THE HITS, TOM EIGHTHS TO END", "KICK WITH THE UNISON HITS, BACKBEAT" }, {} },
                { "HELD HIGH NOTE OVER THE BASS CLIMB", { "ONE FIFTH DYAD HELD, A HIGH ANSWER EVERY OTHER BAR", "ONE FIFTH DYAD HELD" }, { "SIXTEENTHS CLIMBING BY HALF STEPS OVER TWO BARS", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "KICK IN THREES, CRASH EVERY BAR, A SIXTEENTH BUILD AT THE END", "KICK IN THREES, BACKBEAT, HAT EIGHTHS" }, {} },
                { "MUTED CHORD EIGHTHS, THE CHANGE ON FOUR", { "MUTED EIGHTHS, THE NEXT CHORD ON FOUR", "MUTED EIGHTHS ON THE BAR'S CHORD" }, { "ROOT HELD, THE NEXT ON FOUR", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "FOUR NOTES ON DOTTED EIGHTHS", "SILENT" }, { "KICK ONE AND TWO-A, SIXTEENTH HATS WITH A HOLE", "KICK ONE AND TWO-A, CLOSED EIGHTHS" }, {} },
                { "ADD-NINE CHORDS HELD, SOFT CRASH QUARTERS", { "OPEN ADD-NINE CHORDS HELD, A CHORD EVERY TWO BARS", "ADD-NINE CHORDS HELD A BAR" }, { "ROOTS HELD", "ROOT QUARTERS", "LOCKED WITH THE KICK" },
                  { "ADD-NINE PADS", "SILENT" }, { "HALF TIME, SOFT CRASH QUARTERS", "HALF TIME, RIDE QUARTERS, SNARE ON THREE" }, {} },
                { "SNARE ON EVERY BEAT, KICK ON THE ANDS, HELD CHORDS", { "BIG CHORDS HELD TWO BARS, A ROOT RUN ON FOUR", "BIG CHORDS HELD TWO BARS" }, { "ROOTS HELD", "ROOT EIGHTHS", "LOCKED WITH THE KICK" },
                  { "A PAD EVERY TWO BARS", "SILENT" }, { "SNARE ON EVERY BEAT, KICK ON THE ANDS, OPEN HAT QUARTERS", "SNARE ON EVERY BEAT, KICK ON THE ANDS, RIDE" }, {} },
                { "SNARE QUARTERS ALONE UNDER A RISING HALF-STEP PAD", { "ONE CHORD RUNG, OUT, THEN CHUGS AT THE END", "OUT" }, { "DOTTED LINE: ROOT, OCTAVE, FLAT SEVEN, FIVE, FOUR, FIVE", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "A PAD NOTE RISING A HALF STEP A BAR", "SILENT" }, { "KICK AND SNARE QUARTERS, THEN SNARE QUARTERS ALONE, THEN THE BEAT", "SNARE QUARTERS ALONE" }, {} },
                { "THE BURSTS STAY, KICK ON ONE, THREE, THREE-AND", { "BIG DISTORTED STRUMS WITH THE ACOUSTIC", "OUT" }, { "ROOTS ON ONE AND TWO, THEN EIGHTHS", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "SIDESTICK BURSTS, KICK ONE, THREE AND THREE-AND", "KICK ONE, THREE AND THREE-AND, SIXTEENTH HATS" }, {}, { "BIG STRUMS IN A PUSHED FIGURE" } },
                { "POWER-CHORD SIXTEENTHS UP TO THE FLAT FIVE AND BACK", { "SIXTEENTHS UP TO THE FLAT FIVE AND BACK", "SIXTEENTHS UP TO THE FOUR AND BACK" }, { "DOUBLES THE GUITAR", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "KICK SIXTEENTHS ON ONE AND TWO, CRASH QUARTERS, A STOP AT THE END", "KICK SIXTEENTHS ON ONE AND TWO, BACKBEAT" }, {} },
                { "FLAT-TWO HITS, A TOM RUN UNDER THE SIXTEENTHS", { "FLAT-TWO HITS, THEN SIXTEENTHS", "FLAT-TWO HITS, SIXTEENTHS TO THE END EVERY BAR" }, { "DOUBLES THE GUITAR", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "TOM RUN UNDER THE SIXTEENTHS, OPEN EIGHTHS", "THE PUSHED KICK, OPEN EIGHTHS, NO TOMS" }, {} },
                { "HALF-BAR CHANGES, THEN TWO BARS HELD OVER THE GALLOP", { "GALLOP, HALF-BAR CHANGES, THEN THE FIVE HELD", "GALLOP, A CHORD A BAR" }, { "DOUBLES THE GUITAR", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "STRINGS FOLLOW, THEN HOLD", "HELD PADS" }, { "3+3+2 KICK, CRASH EVERY BAR, A SNARE PICKUP AT THE END", "3+3+2 KICK, BACKBEAT" }, {} },
                { "TWO BARS OF OCTAVE TREMOLO ON THE FLAT SIX", { "OCTAVE TREMOLO ON THE FLAT SIX", "OCTAVE TREMOLO ON THE FLAT THREE" }, { "SIXTEENTHS ON THE SAME NOTE, THE OCTAVE AT THE END", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "ONE HIGH NOTE", "SILENT" }, { "KICK ONE, TWO-A, THREE-AND, BACKBEAT, CRASH ON ONE", "KICK ONE, TWO-A, THREE-AND, A SNARE BUILD" }, {} },
                { "HITS ON ONE, TWO, TWO-AND, FOUR, FOUR-AND, CRASH QUARTERS", { "HEAVY HITS HELD TO THE NEXT", "HEAVY HITS, SHORT" }, { "DOUBLES THE GUITAR", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "KICK WITH THE HITS, SNARE ON THREE, CRASH QUARTERS", "KICK WITH THE HITS, SNARE ON THREE, RIDE" }, {} },
                { "LOW AND HIGH IN 3+3+2, UP A HALF STEP", { "LOW, HIGH, LOW IN 3+3+2, UP A HALF STEP EACH HALF BAR", "LOW AND HIGH IN 3+3+2 ON THE ROOT" }, { "THE LOW HITS", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "CRASH ON EVERY HIT, SNARE A SIXTEENTH EARLY", "KICK ONE, TWO-AND, THREE, FOUR-AND, SNARE EARLY" }, {} },
                { "PICKED MELODY FALLING BY HALF STEPS", { "OUT", "A HIGH NOTE HELD EVERY FOUR BARS" }, { "ROOTS HELD", "ROOT EIGHTHS", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "SPLIT HATS AND RIDE, A SNARE PICKUP EVERY EIGHT", "SIDESTICK BALLAD, RIDE ON THE ANDS" }, {}, { "A LINE FALLING BY HALF STEPS IN PAIRS" } },
                { "KEYS CHORD EIGHTHS OVER A FALLING BASS, BAND OUT", { "OUT", "ONE CHORD RUNG EVERY FOUR BARS" }, { "OUT", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "CHORD EIGHTHS, THE BASS NOTE FALLING UNDER", "CHORD EIGHTHS" }, { "NOTHING, A SNARE PICKUP AT THE END", "A SOFT KICK ON ONE" }, {} },
                { "HALF-NOTE DYADS, AN ORGAN ANSWER", { "ROOT-FIFTH DYADS ON ONE, TWO-AND AND FOUR-AND", "ROOT-FIFTH DYADS ON ONE AND TWO-AND" }, { "ROOT QUARTERS", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "AN ORGAN ANSWER EVERY OTHER BAR", "SILENT" }, { "FOUR ON THE FLOOR, BACKBEAT, CRASH ON EVERY ONE", "FOUR ON THE FLOOR, BACKBEAT, OPEN EIGHTHS" }, {} },
                { "CHORD ON ONE, PUSHES ON THE A OF ONE AND THREE", { "PUSHED CHORD BAR, THEN A STEP DOWN", "PUSHED CHORD BAR EVERY BAR" }, { "DOUBLES THE GUITAR", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "KICK ONE, ONE-A, TWO-AND, THREE-AND, FOUR-AND, CRASH QUARTERS", "KICK ONE, ONE-A, TWO-AND, THREE-AND, FOUR-AND, SNARE PICKUPS" }, {} },
                { "UNISON STAB FIGURE ON ONE, SHAKER AFTER", { "A STAB FIGURE ON ONE, THEN A GROOVE BAR", "THE STAB FIGURE ON ONE EVERY BAR" }, { "THE STAB FIGURE, THEN ROOTS", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "THE STAB FIGURE ON THE CHORD", "SILENT" }, { "THE FIGURE ON KICK AND SNARE, SHAKER AFTER", "THE FIGURE, THEN A GROOVE BAR" }, {} },
                { "UNISON LINE, KICK AND CRASH ON EVERY NOTE", { "HOOK, A UNISON LINE DOWN THE SCALE, FIVE HELD, TOM BAR", "THE UNISON LINE EVERY OTHER BAR" }, { "DOUBLES THE GUITAR", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "THE HOOK OVER A HELD CHORD", "SILENT" }, { "KICK AND CRASH ON EVERY NOTE OF THE LINE, A TOM BAR", "KICK AND CRASH ON EVERY NOTE OF THE LINE" }, {} },
                { "SNARE OUT, TWIN TRILL OVER SIXTEENTH HATS", { "TWIN TRILL IN SIXTEENTHS, ONE A SIXTEENTH LATE", "ONE TRILL IN SIXTEENTHS" }, { "WITH THE KICK'S PUSHES", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "SIXTEENTH HATS, NO SNARE, THEN THE SNARE BACK", "SIXTEENTH HATS, NO SNARE" }, {} },
                { "THREE CHORD PAIRS, THEN A LEAD BAR", { "THREE CHORD PAIRS, THEN A BAR OUT", "THREE CHORD PAIRS EVERY BAR" }, { "DOUBLES THE GUITAR", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "BUSY KICK BAR, THEN A PICKUP BAR", "BUSY KICK EVERY BAR, OPEN EIGHTHS" }, {} },
                // (0.253.0) Round eleven's choruses, part two.
                { "ONE CHORD A BAR, TIED OVER EVERY OTHER", { "EIGHTHS, EVERY OTHER BAR TIED OVER THE ONE", "THE TIED EIGHTHS, A FALLING TOP OVER A PEDAL" }, { "DOUBLES THE GUITAR", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "KICK TIED WITH THE BAND, CRASH QUARTERS", "KICK TIED WITH THE BAND, CLOSED EIGHTHS" }, {} },
                { "OCTAVE LEAP, CLIMB TO THE FLAT SEVEN", { "OCTAVE LEAP, CLIMB TO THE FLAT SEVEN, ON THE TONIC", "THE OCTAVE CLIMB AN OCTAVE UP" }, { "DOUBLES THE GUITAR", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "STRINGS HOLD THE ROOT AN OCTAVE UP", "SILENT" }, { "KICK ONE AND TWO-AND, OPEN HAT ON THREE-AND, A SNARE FILL IN BAR FOUR", "KICK ONE AND TWO-AND, CLOSED EIGHTHS, NO FILL" }, {} },
                { "TRIPLE STABS UNDER A HORN LINE", { "TRIPLE STABS ON ONE AND TWO-AND, A HALF-STEP TAG", "TRIPLE STABS ON ONE AND TWO-AND" }, { "OUT", "THE STABS ON THE ROOT", "LOCKED WITH THE KICK" },
                  { "A HORN LINE AROUND THE FIFTH AND FLAT SEVEN", "SILENT" }, { "FOUR ON THE FLOOR, BACKBEAT, CRASH ON EVERY ONE", "FOUR ON THE FLOOR, BACKBEAT, OPEN EIGHTHS" }, {} },
                { "TWO-BAR BROKEN BACKBEAT UNDER HELD PUSHES", { "HELD PUSHES ON ONE, TWO-AND, THREE, FOUR AND FOUR-AND", "THE PUSHES, A CHORD EVERY TWO BARS" }, { "DOUBLES THE GUITAR", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "TWO-BAR BROKEN BACKBEAT, ACCENTED SIXTEENTH HATS", "TWO-BAR BROKEN BACKBEAT, RIDE EIGHTHS" }, {} },
                { "SUS CHORD PICKED OVER THE BALLAD KICK", { "THE CHORD WITH ITS SECOND PICKED IN THREES AND TWOS", "OUT" }, { "LONG ROOTS ON ONE AND THREE-AND", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "STRINGS HOLD THE CHORD, A HIGH WHOLE-NOTE LINE", "HELD PADS" }, { "BALLAD KICK, RIDE EIGHTHS, CRASH EVERY TWO BARS", "BALLAD KICK, CLOSED EIGHTHS" }, {} },
                { "HALF TIME, KICK BURSTS WITH THE CHUGS", { "ROOT CHUGS WITH A PUSH ON FOUR-AND, THEN TWO POWER CHORDS", "ROOT CHUGS EVERY BAR" }, { "DOUBLES THE GUITAR", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "HALF TIME, KICK BURSTS WITH THE CHUGS, OPEN HAT QUARTERS", "HALF TIME, KICK BURSTS, CLOSED EIGHTHS" }, {} },
                { "RIFF PAIR, A TOM RUN CLOSING EVERY SECOND BAR", { "LOW ROOT RIFF, THEN PUSHED CHORDS", "THE LOW ROOT RIFF EVERY BAR" }, { "ROOT EIGHTHS", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "RIFF BAR, THEN A PUSHED BAR WITH A TOM RUN", "RIFF BAR EVERY BAR, NO TOM RUN" }, {} },
                { "LOW-HIGH OCTAVE CHUGS IN THREES", { "LOW ROOT, HIGH OCTAVE HELD, IN THREES, THEN THE FOURTH", "LOW-HIGH OCTAVES IN THREES ALL BAR" }, { "ROOT SIXTEENTHS, THE FLAT SEVEN ON FOUR", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "KICK IN THREES, A SNARE DRAG, RIDE EIGHTHS", "KICK IN THREES, BACKBEAT, RIDE EIGHTHS" }, {} },
                { "TWICE-STRUCK OCTAVE ARPEGGIO BALLAD", { "CLEAN CHORDS ON ONE AND THREE", "OUT" }, { "ONE AND THREE, FOUR EVERY OTHER BAR", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "OCTAVE ARPEGGIO, EVERY NOTE TWICE", "A PUSHED PIANO FIGURE" }, { "KICK ONE AND THREE, QUARTER HATS, HAND PERCUSSION", "KICK ONE AND THREE, QUARTER HATS" }, {} },
                { "PUSHED CHORD BAR THRICE, OCTAVE RUN BAR", { "THREE PUSHED BARS, THEN A LOW-HIGH OCTAVE RUN", "THE PUSHED BAR EVERY BAR" }, { "DOUBLES THE GUITAR", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "KICK WITH THE HITS, CRASH QUARTERS, THE RUN BAR WITH THE GUITAR", "KICK WITH THE HITS, CLOSED EIGHTHS" }, {} },
                { "FOUR ON THE FLOOR, HORN ANSWER EVERY OTHER BAR", { "QUARTER POWER CHORDS", "OUT" }, { "ROOT QUARTERS", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "A HORN ANSWER EVERY OTHER BAR", "SILENT" }, { "FOUR ON THE FLOOR WITH A THREE-AND PAIR, OPEN HATS ON THE BEATS", "PLAIN FOUR ON THE FLOOR, OPEN HATS ON THE BEATS" }, {} },
                { "ROOT BURST, THEN TWO CHORDS SWAPPING", { "ROOT BURST, THE FIFTH, THEN TWO CHORDS SWAPPING", "ROOT BURST, THEN THE FIFTH HELD" }, { "DOUBLES THE GUITAR", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "KICK ONE, ONE-A, TWO-AND, THREE, THREE-A, FOUR-AND, CRASH QUARTERS", "THE SAME KICK, BACKBEAT, RIDE EIGHTHS" }, {} },
                { "GALLOP OVER A 3+3+2 KICK", { "GALLOP ON EVERY BEAT", "GALLOP, POWER CHORDS ON THE BEATS" }, { "GALLOP ON ONE AND THREE, EIGHTHS BETWEEN", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "STRINGS HELD, A HOOK ON TOP", "HELD PADS" }, { "3+3+2 KICK, OPEN HAT ON ONE, TWO-AND AND THREE", "3+3+2 KICK, CRASH EVERY TWO BARS" }, {} },
                { "HALF TIME, THE ONE LEFT OUT EVERY OTHER BAR", { "THE ONE LEFT OUT, THEN EIGHTHS", "EIGHTHS EVERY BAR" }, { "DOUBLES THE GUITAR", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "HALF TIME, CRASH ON EVERY QUARTER, THE ONE LEFT OUT", "HALF TIME, RIDE QUARTERS, THE ONE LEFT OUT" }, {} },
                { "KICK ON ONE, TWO-AND AND THREE-AND, ARPEGGIO ABOVE", { "TWO OR THREE PICKED NOTES A BAR", "OUT" }, { "SLAP FIGURE, ROOT TO OCTAVE AND BACK", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SIXTEENTH ARPEGGIO, STRINGS HELD", "SIXTEENTH ARPEGGIO, ROOT FIFTH OCTAVE" }, { "KICK ONE, TWO-AND AND THREE-AND, SIXTEENTH HATS, OPEN ON ONE", "KICK ONE, TWO-AND AND THREE-AND, CLOSED EIGHTHS" }, {} },
                { "ROLLING PIANO OCTAVES UNDER CHOPPED STABS", { "MUTED FULL-CHORD STABS ON TWO, TWO-AND AND FOUR", "OUT" }, { "ROOT EIGHTHS, THE LOW OCTAVE ON THREE-AND AND FOUR-AND", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "PIANO OCTAVES BROKEN ON THE SIXTEENTHS", "HELD PADS" }, { "BUSY KICK, BACKBEAT, TAMBOURINE", "BUSY KICK, BACKBEAT, CLOSED EIGHTHS" }, {} },
                // (0.252.0) Round eleven's choruses, part one.
                { "HELD CHORDS OVER THE STOMP, STABS AROUND THE BEATS", { "HIGH OCTAVE DYADS ON EVERY SIXTEENTH BUT THE BEATS", "OUT" }, { "ROOTS HELD", "ROOT EIGHTHS", "LOCKED WITH THE KICK" },
                  { "WIDE HELD CHORDS, A BAR EACH", "HELD PADS" }, { "THE STOMP, HATS ON TWO AND FOUR, A HIT ON THREE TO START", "THE STOMP, CRASH ON ONE" }, {} },
                { "RING ON ONE, PUSHES ON TWO-A AND THREE-AND", { "RING ON ONE, PUSHES THROUGH THE BAR", "RING ON ONE, PUSHES, THE NEXT CHORD HALFWAY" }, { "ROOTS WITH THE KICK", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "KICK ONE, TWO-A, THREE-AND, FOUR-E, RIDE FROM ONE-AND", "THE PUSHED KICK, CLOSED EIGHTHS" }, {} },
                { "FOUR CHORDS IN THE FIRST HALF, PEDAL BAR ANSWERS", { "FOUR CHORDS ON THE EIGHTHS, THEN A PEDAL BAR", "FOUR CHORDS, THEN THE PEDAL MUTED" }, { "FOUR ROOTS, THEN ROOT AND TENTH SIXTEENTHS", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "A HELD HIGH NOTE", "SILENT" }, { "SYNCOPATED KICK, SNARE PAIRS ROUND THE BACKBEAT, OPEN EIGHTHS", "BACKBEAT, OPEN EIGHTHS" }, {} },
                { "QUARTER CHORDS, PUSH ON FOUR-AND, CRASH QUARTERS", { "QUARTER POWER CHORDS, THE NEXT PUSHED ON FOUR-AND", "QUARTER POWER CHORDS, A SECOND GUITAR AN OCTAVE UP" }, { "ROOT QUARTERS", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "WHOLE-NOTE CHORDS", "HELD PADS" }, { "HALF TIME: KICK ONE AND TWO, SNARE THREE, CRASH QUARTERS", "HALF TIME: KICK ONE AND TWO, SNARE THREE, RIDE QUARTERS" }, {}, { "THE SAME QUARTERS, STRUMMED" } },
                { "EIGHTH CHORDS MOVING BY THIRDS AND HALF STEPS", { "ONE POWER CHORD A BAR IN EIGHTHS", "POWER CHORDS IN EIGHTHS, OCTAVES ON TOP" }, { "DOUBLES THE GUITAR", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "KICK IN PAIRS, SNARE ON EVERY AND, OPEN EIGHTHS", "KICK IN PAIRS, BACKBEAT" }, {} },
                { "PHRYGIAN STABS OVER A DOUBLE-KICK PEDAL", { "ROOT SIXTEENTHS, THE FLAT TWO STRUCK ON ONE, THREE AND FOUR-AND", "ROOT SIXTEENTHS, THE MINOR THIRD'S HALF BAR" }, { "DOUBLES THE GUITAR", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "A HELD HIGH FIFTH" }, { "KICK ON EVERY SIXTEENTH, SNARE ONE, THREE AND FOUR-AND, CHINA EIGHTHS", "KICK ON EVERY SIXTEENTH, BACKBEAT" }, {} },
                { "ROLLING SNARE BAR, BACKBEAT BAR, STRUMMED EIGHTHS", { "CHORDS STRUMMED ON EVERY EIGHTH, THE HALF STEP ROCKING ON TOP", "CHORDS STRUMMED ON EVERY EIGHTH" }, { "ROOT EIGHTHS", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "HELD PADS", "SILENT" }, { "A ROLLING SNARE BAR, THEN A BACKBEAT BAR", "THE BACKBEAT BAR EVERY BAR" }, {} },
                { "CHORDS AND KICKS ON THE ANDS", { "POWER CHORDS ON THE ANDS, A PICKED BAR EVERY OTHER", "POWER CHORDS ON THE ANDS" }, { "WITH THE GUITAR'S ANDS", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "AN OCTAVE LINE ON THE ANDS", "SILENT" }, { "KICK AND OPEN HAT ON EVERY AND, BACKBEAT", "KICK ON EVERY AND, CLOSED HATS ON THE BEATS" }, {} },
                { "UNISON SIXTEENTH RIFF, KICK ON THE A'S", { "SIXTEENTH UNISON RIFF, THE NEXT CHORD IN THE LAST FOUR", "THE SIXTEENTH RIFF ON ONE CHORD" }, { "DOUBLES THE GUITAR", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "A LEADING-TONE GRACE ON TWO-A AND FOUR-A", "HELD PADS" }, { "KICK ONE, ONE-A, TWO-A AND THREE-A, ACCENTED RIDE", "THE SAME KICK ON THE A'S, CLOSED EIGHTHS" }, {} },
                { "CRASH WASH OVER TRITONE STABS", { "ROOT, THEN TRITONE STABS, A WALK BACK IN THE SECOND BAR", "ROOT AND TRITONE STABS EVERY BAR" }, { "DOUBLES THE GUITAR", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "AN OCTAVE STAB WITH EACH HIT", "SILENT" }, { "CRASH IN BROKEN SIXTEENTHS, KICK WITH THE STABS", "CHINA IN BROKEN SIXTEENTHS, KICK WITH THE STABS" }, {} },
                { "HOOK IN BLOCK CHORDS OVER ROOT EIGHTHS", { "THE HOOK IN CLOSE TRIADS", "A CHORD HELD A BAR" }, { "ROOT EIGHTHS", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "THE HOOK IN CLOSE TRIADS, IN EIGHTHS", "HELD PADS" }, { "KICK ONE, THREE AND THREE-AND, HAT KNOCKS, A FILL EVERY EIGHT", "KICK ONE, THREE AND THREE-AND, CLOSED EIGHTHS" }, {} },
                // (0.251.0) Round eleven's verses, part two.
                { "TWO BARS OF RIFF, TWO OF KICK UNDER THE VOICE", { "TWO BARS OF POWER CHORDS, TWO OUT, A PUSH ON FOUR", "TWO BARS OF POWER CHORDS, TWO OUT" }, { "DOUBLES THE GUITAR", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "TWO BARS OF BEAT, TWO OF KICK QUARTERS", "TWO BARS OF BEAT, TWO OF KICK AND HATS" }, {} },
                { "SIX-BAR RIFF, FOUR THE SAME AND TWO TO ANSWER", { "SINGLE-NOTE RIFF, SIX BARS A CYCLE", "THE SIX-BAR RIFF AN OCTAVE UP" }, { "DOUBLES THE GUITAR", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "ONE HIGH SYNTH HIT ON FOUR", "SILENT" }, { "KICK ONE, TWO-AND AND THREE-AND, CRASH ON FOUR IN THE ANSWER", "KICK ONE AND TWO-AND, RIDE EIGHTHS" }, {} },
                { "CHORD RUNG, THREE EIGHTHS INTO THE NEXT", { "CHORD RUNG, THREE EIGHTHS AT THE END", "CHORD RUNG, EIGHTHS FROM TWO-AND" }, { "ROOTS IN THE GUITAR'S RHYTHM", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "BRUSHED: KICK ON ONE, SNARE ON THREE, RIDE QUARTERS", "SIDESTICK ON THREE, RIDE QUARTERS" }, {}, { "OPEN CHORD RUNG, THREE EIGHTHS IN" } },
                { "DOTTED SYNTH BASS UNDER SIXTEENTH CHUGS", { "MUTED SIXTEENTH CHUGS, ACCENTS, A HALF STEP AT THE END", "ROOT EIGHTHS, A SIXTEENTH PAIR ON TWO-AND" }, { "DOTTED LINE: ROOT, OCTAVE, FLAT SEVEN, FIVE, FOUR, FIVE", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "FOUR ON THE FLOOR, HAND DRUM EIGHTHS, CRASH ON EVERY ONE", "FOUR ON THE FLOOR, BACKBEAT, CLOSED EIGHTHS" }, {} },
                { "SIDESTICK BURSTS OVER FOUR ON THE FLOOR", { "QUIET MUTED CHUG RUNS ON THE ROOT", "OUT" }, { "ROOT HELD A BEAT, THEN EIGHTHS", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "SIDESTICK BURSTS, SIXTEENTH HATS, FOUR ON THE FLOOR", "FOUR ON THE FLOOR, SIXTEENTH HATS, PEDAL HAT" }, {}, { "OPEN-STRING FIGURE IN SIXTEENTHS", "SYNCOPATED STRUMS UNDER THE FIGURE" } },
                { "SHUFFLED HALF-BAR CHORDS WITH A MUTED SCRATCH", { "HALF-BAR CHORDS, A MUTED SCRATCH BEFORE EACH", "HALF-BAR CHORDS, NO SCRATCH" }, { "ROOTS ON THE HALF BARS, PUSHED", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "SHUFFLE: OPEN HAT ON THE BEATS", "SHUFFLE: CLOSED HATS ON THE TRIPLETS" }, {} },
                { "NYLON DYAD FLICKS OVER A BALLAD KICK", { "TWO DYAD SHAPES IN SIXTEENTHS, A LONG NOTE EVERY SECOND BAR", "OUT" }, { "ONE, THREE AND THREE-AND, LONG", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "HELD PADS", "SILENT" }, { "BALLAD KICK, OPEN HAT ON FOUR-AND EVERY SECOND BAR", "BALLAD KICK, SIDESTICK BACKBEAT" }, {}, { "HIGH FIFTH-AND-OCTAVE DYAD FLICKS" } },
                { "TONIC HELD, THEN EIGHTHS ON THE OTHER THREE", { "TONIC BAR, THEN THREE CHORDS IN EIGHTHS", "TONIC BAR, THEN THE THREE CHORDS RUNG" }, { "ROOTS AND THE FIFTH UNDER, THEN THE GUITAR'S RHYTHM", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "OPEN HAT ON EVERY EIGHTH BUT ONE, FLOOR TOM ON ONE", "CLOSED EIGHTHS, CRASH ON ONE" }, {} },
                { "TWO GALLOP BARS, TWO BARS OF RING", { "TWO GALLOP BARS, A HIGH TRIAD RUNG, A NEAR-EMPTY BAR", "GALLOP ON EVERY BAR" }, { "THE GALLOP, THEN THE ROOT HELD", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SYNTH DOUBLES THE GALLOP", "SILENT" }, { "GALLOP KICK, OPEN HAT QUARTERS, A FILL IN BAR FOUR", "GALLOP KICK, CRASH EVERY TWO BARS" }, {} },
                { "SHORT CHORD STABS ON TWO, TWO-AND AND FOUR", { "MUTED FULL-CHORD STABS ON TWO, TWO-AND AND FOUR", "STABS ON TWO AND FOUR ONLY" }, { "ROOT EIGHTHS", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "PIANO ROOT AND FIFTH SYNCOPATIONS", "HELD PADS" }, { "KICK ONE, TWO-AND, THREE AND FOUR-AND, TAMBOURINE QUARTERS", "THE SAME KICK, CLOSED EIGHTHS" }, {} },
                { "SLAP OCTAVE BASS UNDER A SIXTEENTH ARPEGGIO", { "CHORD PUSHED ON TWO-AND, RUNG TO THE BAR LINE", "OUT" }, { "SLAP FIGURE, ROOT TO OCTAVE AND BACK", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SIXTEENTH ARPEGGIO, ROOT FIFTH OCTAVE", "SIXTEENTH ARPEGGIO, STRINGS HELD" }, { "KICK ON ONE ONLY, BACKBEAT, SIXTEENTH HATS", "KICK ON ONE, A SNARE RUN EVERY FOURTH BAR" }, {} },
                { "SIXTEENTH BASS RIFF, A RUN TO THE BAR LINE", { "ROOT AND HIGH THIRD ON ONE, THEN ONE-A, TWO AND TWO-AND", "OUT" }, { "SIXTEENTH PEDAL, A RUN TO THE BAR LINE", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "AN ORGAN LINE OF LONG NOTES", "SILENT" }, { "KICK ONE AND THREE, SNARE TWO, TWO-A AND FOUR, HAND DRUMS", "KICK ONE AND THREE, SNARE TWO, TWO-A AND FOUR, CLOSED EIGHTHS" }, {} },
                { "THE CHANGE PUSHED, THE NEXT DOWNBEAT EMPTY", { "CLEAN CHORDS PUSHED, THE NEXT ONE EMPTY", "POWER CHORDS PUSHED, THE NEXT ONE EMPTY" }, { "DOUBLES THE GUITAR", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "A PAD TIED THE SAME WAY", "SILENT" }, { "KICK PUSHED WITH THE BAND, HAT EIGHTHS", "KICK PUSHED WITH THE BAND, RIDE EIGHTHS" }, {} },
                { "CANON LINES OVER A LAID-BACK SIXTEENTH KIT", { "A FALLING SIXTEENTH LINE IN CANON", "THE FALLING LINE ALONE" }, { "ROOT AND FIFTH SIXTEENTH GROOVE", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "AN ORGAN IN THE SECOND HALF", "SILENT" }, { "LAID-BACK KIT, SNARE ON TWO, ITS AND, AND FOUR", "LAID-BACK KIT, NO HATS" }, {} },
                { "ONE GUITAR'S EIGHTHS, A PEDAL HAT, THEN A DOUBLE", { "POWER-CHORD EIGHTHS, DOUBLED FROM THREE QUARTERS", "POWER-CHORD EIGHTHS ALONE" }, { "OUT", "OUT, THEN ROOTS FROM HALFWAY", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "OUT, THEN PEDAL HAT QUARTERS FROM HALFWAY", "PEDAL HAT QUARTERS" }, {} },
                { "TWO HELD EIGHTHS, FOUR SIXTEENTHS", { "TWO HELD EIGHTHS, FOUR SIXTEENTHS ON THE FLAT SEVEN", "TWO HELD EIGHTHS, FOUR SIXTEENTHS ON THE FOUR" }, { "DOUBLES THE GUITAR", "ROOT EIGHTHS", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "NO KICK, OPEN HATS SKIPPING TWO AND FOUR", "PLAIN BACKBEAT, OPEN EIGHTHS" }, {} },
                { "OCTAVE STABS OVER DOUBLE-KICK PAIRS", { "ROOT OCTAVE STABS, THE LAST GROUP A STEP UNDER", "ROOT OCTAVE STABS" }, { "LOW ROOT, THEN ITS OCTAVE", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "DOUBLE-KICK PAIRS, OPEN HATS OFF THE BEAT", "DOUBLE-KICK PAIRS, CLOSED EIGHTHS" }, {} },
                { "TWO-SHAPE SIXTEENTH SEESAW, BASS ROCKING UNDER", { "TEN SIXTEENTHS SEESAWING TWO SHAPES, THEN A HELD CHORD", "THE SEESAW, ALWAYS A HELD CHORD" }, { "ROOT AND FLAT SEVEN, THEN FIFTH AND FOURTH ROCKING", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "KICK IN THREES, SNARE PICKUPS, CRASH EIGHTHS", "KICK IN THREES, CLOSED EIGHTHS" }, {} },
                { "SIXTEENTH CALL, DOTTED ANSWER", { "SIXTEENTH CALL, DOTTED-EIGHTH ANSWER", "THE CALL EVERY BAR" }, { "DOUBLES THE GUITAR", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "KICK ON THE CALL, HATS HALVED IN THE ANSWER", "KICK ON THE CALL, CLOSED EIGHTHS" }, {} },
                { "KICK PICKUPS INTO EVERY BEAT, OCTAVE PICKUPS", { "QUARTER POWER CHORDS, CLEAN OCTAVE PICKUPS", "QUARTER POWER CHORDS" }, { "ROOT QUARTERS", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "AN ANSWER EVERY FOUR BARS" }, { "KICK PICKUPS INTO EVERY BEAT, SNARE PICKUPS", "KICK PICKUPS, PLAIN BACKBEAT" }, {} },
                { "SHAKER SIXTEENTHS, CHORDS UNDER ONE TOP NOTE", { "OUT", "A HELD CLEAN CHORD ON ONE" }, { "ONE AND THREE", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "CHORDS UNDER ONE TOP NOTE, A PIANO FRAGMENT", "CHORDS UNDER ONE TOP NOTE" }, { "HAND PERCUSSION SIXTEENTHS, QUARTER HATS, A RIM TAP", "SHAKER SIXTEENTHS ONLY" }, {} },
                { "HALF-NOTE CHORDS, KICK ON ONE AND TWO-AND", { "HALF-NOTE POWER CHORDS WITH THE THIRD", "HALF-NOTE POWER CHORDS WITH THE FOURTH" }, { "TWO HITS: ONE AND TWO-AND", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "HELD PADS", "SILENT" }, { "KICK ON ONE AND TWO-AND, OPEN HAT QUARTERS", "KICK ON ONE AND TWO-AND, RIDE QUARTERS" }, {} },
                // (0.266.0) Round twelve's pre-choruses, interludes, bridges and breakdowns.
                { "BASS FILLS THE GAP BARS, CHORDS WALK UP ON THE DOTS", { "OUT, THEN A CHORD AND THREE CLIMBING ON THE DOTS", "THE CHORD HELD, THEN THREE CLIMBING ON THE DOTS" }, { "A SIXTEENTH FILL IN THE GAP BARS", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "DOUBLE TIME, THE CRASH ON ONE EVERY BAR", "DOUBLE TIME, THE CRASH WITH THE WALK" }, {} },
                { "HALF-NOTE CHORDS A FIFTH APART, A SIXTEENTH LINE", { "HALF-NOTE CHORDS, THE SECOND A FIFTH ABOVE", "HALF-NOTE CHORDS, A UNISON EIGHTH FILL AT THE END" }, { "DOUBLES THE GUITAR", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "HALF TIME, SNARE ON THREE, CRASH ON EACH CHORD", "BACKBEAT, OPEN QUARTERS, A ROLL INTO THE LAST BAR" }, { "A SIXTEENTH LINE OVER THE HALF NOTES", "SILENT" } },
                { "TWIN LEADS IN SIXES OVER A DOUBLE-TIME BEAT", { "ONE POWER CHORD RUNG EACH BAR", "ROOT SIXTEENTHS PUMPING UNDER THE LEADS" }, { "ROOT SIXTEENTHS IN PUMPED PAIRS", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "STRINGS HOLDING EACH BAR'S CHORD", "SILENT" }, { "DOUBLE TIME, KICK ON ONE, ONE-A AND TWO-AND", "DOUBLE TIME, NO OPEN HATS, A CRASH EVERY FOUR" }, { "TWIN LEADS IN SIX-SIXTEENTH CELLS", "ONE LEAD IN SIX-SIXTEENTH CELLS" } },
                { "GALLOP KICK, OCTAVE BURSTS, A PEDAL IN FIVES", { "A LOW PEDAL UNDER THE FIFTH AND SIXTH, IN FIVES", "ROOT OCTAVE BURSTS ON ONE AND THREE, THE PEDAL BETWEEN" }, { "SIXTEENTH PAIRS WITH THE GALLOP KICK", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "GALLOP KICK, OPEN HATS ON THE ANDS, A CHINA EVERY TWO BARS", "GALLOP KICK, RIDE EIGHTHS" }, { "CLEAN DOUBLE STOPS, A RUN DOWN EVERY SECOND BAR", "SILENT" } },
                { "CLEAN PENDULUM ARPEGGIO, STRINGS AND BRASS JOIN", { "CLEAN PENDULUM ARPEGGIO", "CLEAN PENDULUM, THE CHORD RUNG EVERY TWO BARS" }, { "OUT", "ROOTS FROM HALFWAY", "LOCKED WITH THE KICK" },
                  { "STRINGS LINE, THEN BRASS QUARTERS", "A CHOIR FROM THE THIRD QUARTER", "SILENT" }, { "DRUMS OUT, THEN HALF TIME FROM HALFWAY", "THE RIDE ALONE FROM HALFWAY" }, {} },
                { "ROOT IN THREES AND A REST UNDER A STRING LINE", { "THE LOW ROOT IN THREES AND A REST", "THE ROOT IN THREES, THEN WHOLE CHORDS" }, { "DOUBLES THE GUITAR", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "STRING DYADS IN 3+3+2", "STRING DYADS, A CHOIR FROM HALFWAY" }, { "HALF TIME, KICK ONE, ONE-AND, TWO-AND, CRASH QUARTERS", "HALF TIME, SNARE ON THREE, RIDE QUARTERS" }, {} },
                { "TWIN MELODY, THE BASS DOUBLING, A CHORD HELD", { "THE TONIC CHORD HELD TWO BARS AT A TIME", "EACH BAR'S CHORD HELD UNDER THE TWINS" }, { "DOUBLES THE LOWER VOICE", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "HALF TIME, KICK ON ONE AND FOUR, RIDE OFF ONE", "HALF-TIME SNARE, RIDE AND CRASH ON THREE" }, { "TWIN MELODY, PUSHED INTO EVERY HALF BAR", "ONE MELODY, PUSHED INTO EVERY HALF BAR" } },
                { "HALF TIME, TWO CHORDS, PIANO ROCKING OVER", { "TWO CHORDS IN HALVES, THEN QUARTERS", "HALVES AND QUARTERS, A CHROMATIC CLIMB TO END" }, { "ROOTS HELD", "DOUBLES THE GUITAR", "LOCKED WITH THE KICK" },
                  { "PIANO EIGHTHS, ROOT UNDER A MOVING TOP", "HELD PADS" }, { "HALF TIME, KICK ON ONE AND TWO-AND, SNARE AND CRASH ON THREE", "HALF TIME, RIDE ON THE QUARTERS" }, {} },
                { "DOUBLE KICK UNDER A SLIDING PEDAL RIFF", { "EIGHTH CHORDS SLIDING DOWN FROM THE OCTAVE, THE PEDAL BETWEEN", "ROOT-DYAD EIGHTHS UNDER THE KICK" }, { "DOUBLES THE GUITAR", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "DOUBLE KICK, SCATTERED SNARE AND CRASH", "DOUBLE KICK, CRASH EIGHTHS, SNARE ON THREE" }, {} },
                { "RING, RIDE, BURST IN THREE-BAR TURNS", { "RING, REST, THEN A ROOT BURST, THREE BARS A TURN", "RING ONE BAR, BURST THE NEXT" }, { "BURSTS THE ROOT WITH THE KICK", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "KICK BURSTS WITH TOMS, RIDE BETWEEN", "KICK BURSTS, NO TOMS" }, {} },
                // (0.267.0) Round twelve's intros and outros.
                { "DISSONANT DYAD SIXTEENTHS ALONE, THEN THE BAND", { "SIXTEENTH DYADS OVER A FALLING BASS NOTE, ALONE", "THE DYADS ALONE, THEN POWER CHORDS IN THE LAST BAR" }, { "OUT, THEN THE ROOT IN THE LAST BAR", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "OUT, A PICKUP ON FOUR AND FOUR-AND", "OUT, THEN DOUBLE TIME IN THE LAST BAR" }, {} },
                { "CRASHING CHORD, FIVE CHROMATIC EIGHTHS, TOM ROLLS", { "A CHORD, THEN FIVE CHROMATIC EIGHTH CHORDS", "THE CHROMATIC CHORDS, A SECOND GUITAR AN OCTAVE UP" }, { "THE ROOT UNDER EACH CHORD", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "KICK AND CRASH ON EVERY CHORD, TOM ROLLS BETWEEN", "KICK AND CRASH ON EVERY CHORD, NO TOMS" }, {} },
                { "DOTTED MUSIC BOX OVER A CREEPING BASS", { "OUT", "ONE HELD NOTE A BAR" }, { "ROOTS HELD, THEN A HALF-STEP CLIMB", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "MUSIC BOX ON THE DOTTED QUARTERS", "MUSIC BOX, THE PIANO DOUBLING FROM HALFWAY" }, { "OUT", "OUT UNTIL THE LAST BAR'S FILL" }, {} },
                { "BASS FIGURE ALONE, THEN TWIN GUITARS", { "OUT, THEN A NEIGHBOUR FIGURE IN THIRDS", "A NEIGHBOUR FIGURE IN THIRDS OVER ROOT BURSTS" }, { "A BASS FIGURE ALONE, THEN ROOT BURSTS", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "OUT, THEN THE KICK WITH THE BURSTS, QUARTER HATS", "OUT" }, {} },
                { "PEDAL RIFF, HITS, THEN KICK AND SNARE TRADING", { "A SIXTEENTH PEDAL RIFF, A SECOND GUITAR A THIRD UP", "THE PEDAL RIFF IN SIXTEENTHS, ONE GUITAR" }, { "DOUBLES THE GUITAR", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "UNISON BURSTS, THEN KICK AND SNARE TRADING SIXTEENTHS", "KICK AND SNARE TRADING SIXTEENTHS, RIDE SIXTEENTHS" }, {} },
                { "SIXTEENTH BURSTS UNDER A CHROMATIC RIFF", { "SIXTEENTH BURSTS WITH THE ROOT", "THE BURSTS ON ONE AND THREE ONLY" }, { "THE BURSTS WITH THE GUITAR", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "KICK ON THE BURSTS, SNARE AT EACH END, TOMS BETWEEN", "KICK ON THE BURSTS, SNARE ON THREE" },
                  { "A CHROMATIC EIGHTH FALL, THEN AN ARPEGGIO UP, IN THIRDS", "THE CHROMATIC FALL AND THE ARPEGGIO, ONE LEAD" } },
                { "BEATS IN 3+3+2 ACROSS TWO BARS, UNISON HITS", { "THREE-BEAT CELLS, THEN SIX SIXTEENTHS", "THREE-BEAT CELLS ACROSS THE BARS" }, { "DOUBLES THE GUITAR", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "HELD PADS", "CHOIR CHORDS" }, { "SNARE AND TOMS ON THE GUITAR'S HITS", "KICK ON THE GUITAR'S HITS, SNARE ON THE TWOS" }, {} },
                { "CLUSTER CHUGS, A PEDAL LEAD, DOUBLE KICK TO END", { "FIVE-HIT CLUSTER", "FIVE-HIT CLUSTER, A STEP UP EVERY OTHER BAR" }, { "DOUBLES THE GUITAR", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "HALF TIME, CRASH EIGHTHS, DOUBLE KICK THE LAST QUARTER", "HALF TIME, CRASH EIGHTHS, TWO UNISON HITS TO END" },
                  { "A PEDAL LEAD OVER THE CHUGS, THE LAST BAR HELD", "SILENT" } },
                // (0.265.0) Round twelve's choruses.
                { "SNARE BURSTS IN THE CHUG GAPS", { "CHORD, FOUR ROOT SIXTEENTHS, CHORD, FOUR, TWO CHORDS", "STOP CHORDS ON ONE, TWO-AND AND FOUR-AND" }, { "ROOTS ON THE CHORDS ONLY", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "KICK AND CRASH ON THE CHORDS, SNARE BURSTS IN THE GAPS", "STOP HITS, SNARE BURSTS, KICK SIXTEENTHS IN BARS THREE AND FOUR" }, {} },
                { "PICKED ARPEGGIO, TOM EIGHTHS BEFORE THE SNARE", { "PICKED ARPEGGIO ACROSS TWO OCTAVES", "POWER-CHORD EIGHTHS UNDER THE CHANGES" }, { "ROOT HALVES, A THREE-NOTE WALK ON THREE", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "HELD PADS", "SILENT" }, { "HALF TIME, TOMS ON ONE AND TWO BEFORE THE SNARE", "PLAIN HALF TIME, SNARE AND CRASH ON THREE" }, {} },
                { "TWIN HOOK IN THIRDS AFTER THE ONE, A WALK-DOWN BAR", { "CHORD ON ONE, TONES ON THREE AND FOUR, THEN THE WALK DOWN", "CHORD ON ONE EVERY BAR, HELD" }, { "DOUBLES THE GUITAR", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "KICK ONE AND THREE, OPEN EIGHTHS, A CRASH EVERY BAR", "KICK ON THREE-AND IN THE WALK BAR, RIDE EIGHTHS" }, { "TWIN HOOK IN THIRDS AFTER THE ONE", "SILENT" } },
                { "WHOLE CHORDS, 3+3+2 BASS, DOUBLE KICK", { "WHOLE-BAR POWER CHORDS", "WHOLE-BAR CHORDS, A PICKUP ON FOUR-AND" }, { "DOTTED QUARTERS, A PICKUP ON FOUR-AND", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "PIANO: THE CHORD ON ONE, THEN ITS TONES IN EIGHTHS", "HELD PADS" }, { "DOUBLE KICK, RIDE BELL PAIRS", "DOUBLE KICK, RIDE QUARTERS" }, {} },
                { "HALF-STEP CHORDS ON A DOTTED PUSH", { "DOTTED PUSH, CHORDS MOVING A HALF STEP", "DOTTED PUSH ON THE ROOT" }, { "DOUBLES THE GUITAR", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "HELD PADS", "SILENT" }, { "KICK WITH THE DOTTED PUSH, SNARE ON THREE, OPEN QUARTERS", "THE PUSH, CRASH QUARTERS IN THE ROOT BARS" }, {} },
                { "BALLAD CHORUS, THE BACKBEAT LATE ON TWO", { "ROOT AND CHORD GRABS", "WHOLE CHORDS RUNG" }, { "ROOT EIGHTHS, OCTAVE POPS", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "HELD PADS", "SILENT" }, { "SNARE ON TWO-AND AND FOUR, OPEN QUARTERS", "SNARE ON TWO-AND AND FOUR, RIDE EIGHTHS" }, { "WHOLE-NOTE MELODY, A SECOND VOICE A THIRD UNDER", "SILENT" } },
                { "TWO-BAR PUSH, THE SNARE LATE IN BAR ONE", { "TWO-BAR PUSH, TIED INTO BAR TWO", "THE PUSH EVERY BAR" }, { "DOUBLES THE GUITAR", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "SNARE ON TWO AND FOUR-AND, THEN TWO AND FOUR", "THE PUSHED KICKS, A PLAIN BACKBEAT" }, {} },
                // (0.264.0) Round twelve's verses.
                { "TREMOLO ROOT, THEN THE TRITONE, HALF A BAR EACH", { "ROOT AND FLAT FIVE TREMOLO, HALF A BAR EACH", "ROOT AND FIFTH TREMOLO, HALF A BAR EACH" }, { "SIXTEENTHS WITH THE TREMOLO", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "ROOT AND FLAT SEVEN ROCKING, A THIRD UP ON THREE-AND", "SILENT" }, { "DOUBLE TIME, A BLAST IN THE LAST TWO BARS", "BLAST ALL THE WAY" }, {} },
                { "CHORDS CLIMB ON THE BEATS, A FOUR-NOTE CELL OVER", { "CHORDS CLIMB ON ONE, TWO, THREE, CHUG PAIRS ON FOUR", "CHUG PAIRS ON TWO AND FOUR ONLY" }, { "DOUBLES THE GUITAR", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "KICK ONE AND THREE, OPEN HAT EIGHTHS, A TOM-EIGHTHS BAR EVERY EIGHT", "KICK ONE AND THREE, OPEN HAT EIGHTHS" }, { "A FOUR-NOTE SIXTEENTH CELL ON EACH CHORD", "SILENT" } },
                { "TRAIN BEAT UNDER A PICKED ACOUSTIC WITH RUNS", { "OUT", "A CLEAN FILL EVERY OTHER BAR" }, { "ROOT, A WALK UP, A PICKUP INTO THE NEXT", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "TRAIN BEAT, A THREE-TOM PICKUP EVERY EIGHT", "TRAIN BEAT, RIDE IN PLACE OF HATS" }, {}, { "PICKED CHORD TONES, A RUN INTO EACH CHANGE" } },
                { "STAB, PUSH, SIXTEENTH CHUGS, A FLURRY BAR", { "STAB, PUSH, CHUGS, A NEIGHBOUR FLURRY EVERY FOURTH", "STAB, PUSH, SIXTEENTH CHUGS" }, { "ROOT CHUGS WITH THE STABS", "DOUBLES THE GUITAR", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "KICK ONE AND THREE, OPEN QUARTERS, A DOUBLE-KICK FOURTH BAR", "KICK ONE AND THREE, OPEN QUARTERS, A CRASH EVERY FOUR" }, {} },
                { "FALLING QUARTER LINE OVER DYAD EIGHTHS", { "FIFTH DYAD AND ROOT IN EIGHTHS", "ROOT SIXTEENTHS, A DYAD ON ONE AND THREE" }, { "ROOTS HELD", "DOUBLES THE GUITAR", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "KICK ON ONE, ONE-AND, TWO-AND, THREE, THREE-AND, FOUR-AND", "THE PUSHED KICK, SNARE ON ONE, TWO-AND AND THREE" }, { "QUARTERS FALLING A HALF STEP", "SILENT" } },
                { "LOW ROOTS WITH CHORD GRABS", { "ROOT AND CHORD GRABS", "ROOT AND CHORD GRABS, A SIXTEENTH FILL EVERY FOURTH BAR" }, { "ROOTS WITH THE GRABS", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "HELD PADS", "SILENT" }, { "BALLAD KICK, RIDE EIGHTHS, A SNARE PAIR EVERY FOURTH BAR", "BALLAD KICK, CLOSED HAT EIGHTHS, NO PAIR" }, { "A RINGING DYAD AT EACH BAR'S END", "SILENT" } },
                { "TWIN THIRDS OVER TIED EIGHTH CHORDS", { "EIGHTH CHORDS, EVERY CHANGE TIED IN FROM FOUR-AND", "EIGHTH CHORDS ON THE BAR LINE" }, { "DOUBLES THE GUITAR", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "KICK WITH THE PUSH, SNARE ON THREE, OPEN QUARTERS", "DOUBLE KICK EVERY FOURTH BAR, RIDE QUARTERS" }, { "TWIN MELODY IN THIRDS", "SILENT" } },
                { "CHORD, CHUGS, THEN A FALLING LINE IN THIRDS", { "CHORD, ROOT SIXTEENTHS, PAIRS FALLING IN THIRDS", "CHORD AND ROOT SIXTEENTHS ONLY" }, { "FOLLOWS THE LOWER VOICE", "DOUBLES THE GUITAR", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "KICK FIGURE UNDER CRASH EIGHTHS, A DOUBLE-KICK PAIR EVERY EIGHT", "THE KICK FIGURE, RIDE EIGHTHS" }, {} },
                { "FIVE-HIT CLUSTER, THEN A PEDAL LEAD", { "FIVE-HIT CLUSTER", "FIVE-HIT CLUSTER, A STEP UP EVERY OTHER BAR" }, { "DOUBLES THE GUITAR", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "KICK WITH THE CLUSTER, QUARTER HATS, CRASH EIGHTHS FROM HALFWAY", "KICK WITH THE CLUSTER, QUARTER HATS" }, { "A HIGH PEDAL LEAD FROM HALFWAY", "SILENT" } },
                // (0.295.0) Round thirteen's intros and outros.
                { "ROLLED CHORD BEFORE THE BAR, A PICKED CLIMB", { "OUT", "A CLEAN DOUBLE OF THE ROLLED CHORDS" }, { "OUT", "THE ROOT UNDER EACH PUSH, HELD", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "OUT", "OUT, A SNARE PICKUP INTO THE NEXT" }, {}, { "ROLLED PUSH, PICKED CLIMB", "ROLLED PUSH, BOTH HALVES BUSY" } },
                { "OCTAVE RIFF WITH A STOP, SNARE ON THREE", { "UNISON OCTAVE RIFF, EVERY FOURTH BAR STOPPING", "UNISON OCTAVE RIFF, NO STOP" }, { "THE OCTAVE RIFF AN OCTAVE DOWN", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "SNARE ON THREE, THE KICK IN THE STOPS", "SNARE ON THREE, KICK ON ONE ONLY" }, {} },
                { "RING ONE, THEN THREE CRASHING CHORD HITS", { "A CHORD RUNG HALF A BAR, THEN THREE MOVING HITS", "A CHORD RUNG HALF A BAR, THREE HITS ON ONE CHORD" }, { "EIGHTHS AND SIXTEENTHS UNDER THE RING, THEN THE HITS", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "KICK, SNARE AND CRASH ON THE HITS, A FILL BAR", "KICK AND CRASH ON THE HITS, NO FILL" }, {} },
                { "TRITONE HITS, THEN A FALL UNDER THE HELD TOP", { "TRITONE HITS BAR, CHROMATIC FALL BAR", "TRITONE HITS EVERY BAR" }, { "ROOT RIFF WITH A HIGH PAIR", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "SYNCOPATED KICK, SNARE ON TWO AND THREE-E", "SYNCOPATED KICK, RIDE IN PLACE OF HATS" }, {} },
                { "SNARE SIXTEENTHS UNDER THE OPENING RIFF", { "HALF-STEP POWER CHORDS IN SIXTEENTHS, A GAP BEFORE FOUR", "THE HALF-STEP RIFF, A SECOND GUITAR'S HIGH ACCENTS" }, { "THE HALF-STEP RIFF ON THE LOW ROOT", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "SNARE SIXTEENTHS RISING, TOM PAIRS IN THE FOURTH BAR", "SNARE SIXTEENTHS, PEDAL HAT ON THE BEATS ONLY" }, {} },
                { "SHIMMER BAR ANSWERS A LOW RIFF BAR", { "OUT", "A CLEAN ROOT ON ONE OF THE SHIMMER BAR" }, { "DOUBLES THE LOW RIFF AN OCTAVE DOWN", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "LOW BROKEN CHORD, HIGH SIXTEENTHS ANSWERING", "THE LOW BROKEN CHORD ALONE", "SILENT" }, { "A LIGHT LOOP FROM THE SECOND BAR, NO CRASH", "OUT" }, {} },
                { "ONE GUITAR'S SIXTEENTH STREAM OVER A SYNCOPATED KIT", { "CHORD-TONE STREAM, THE TOP CHANGING EACH BEAT", "CHORD-TONE STREAM, ONE CELL ALL BAR" }, { "LOW ROOT, ITS OCTAVE ON THE AND OF TWO", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "SYNCOPATED KICK UNDER HATS, A CRASH ON THE FIRST ONE", "SYNCOPATED KICK, RIDE EIGHTHS" }, {} },
                { "RIFF ALONE, KICK AND CRASH ON THE LAST TWO SIXTEENTHS", { "A LOW RIFF, A HIGH PAIR PICKING UP EACH BAR", "THE LOW RIFF ALONE" }, { "DOUBLES THE GUITAR", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "KICK AND CRASH ON THE LAST TWO SIXTEENTHS EVERY OTHER BAR", "KICK AND CRASH ON THE LAST TWO SIXTEENTHS EVERY BAR" }, {} },
                { "RIFF ON THE E OF EACH BEAT, TREMOLO CLUSTERS OVER", { "E-NOTE RIFF, A HALF-STEP RUN ON FOUR", "E-NOTE RIFF, A RUN UP A STEP ON FOUR" }, { "THE E-NOTE RIFF AN OCTAVE DOWN", "A SECOND BASS ON THE QUARTERS", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "TOM SIXTEENTHS UNDER THE BACKBEAT", "THE BACKBEAT, PEDAL HAT EIGHTHS, NO TOMS" }, { "HALF-STEP CLUSTER TREMOLO, FALLING EACH BAR", "SILENT" } },
                { "ONE-NOTE SYNTH IN PAIRS, THEN A WALL OF SIXTEENTHS", { "A MUTED SIXTEENTH WALL INTO THE LAST BAR", "OUT" }, { "ROOT PAIRS ON ONE AND THREE", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "ONE HIGH NOTE IN PAIRS, THEN NOISE STABS", "ONE HIGH NOTE IN PAIRS ALL THROUGH", "SILENT" }, { "KICK ON ONE AND ONE-AND, A FILL INTO THE BAND", "KICK ON ONE AND ONE-AND, NO FILL" }, {} },
                { "TOM GALLOPS ACROSS THE BAR LINE", { "OUT, A HIGH NOTE ON FOUR-AND, THEN THE CHORD", "OUT" }, { "OUT", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "A FADING RUN ON THE GALLOPS", "SILENT", "HELD PADS" }, { "TOM GALLOPS OVER FOUR ON THE FLOOR", "TOM GALLOPS, NO SNARE" }, {} },
                { "BASS RIFF OVER KICK AND HATS, A FALLING NOTE EVERY TWO BARS", { "A LOW NOTE ON TWO EVERY OTHER BAR, FALLING", "OUT" }, { "ROOT RIFF, A PICKUP ON THREE-E EVERY OTHER BAR", "ROOT ON ONE AND ONE-AND ONLY", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "KICK ON ONE AND ONE-AND, SYNCOPATED HATS, NO SNARE", "KICK ON ONE AND ONE-AND, HAT EIGHTHS, NO SNARE" }, {} },
                { "UNISON EIGHTHS OVER A SNARE-EIGHTH BUILD", { "UNISON EIGHTH LINE ROUND THE CHORD", "THE EIGHTH LINE IN POWER CHORDS" }, { "THE EIGHTH LINE AN OCTAVE UNDER", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "SNARE EIGHTHS BUILDING AFTER THE FIRST HALF", "SNARE EIGHTHS FROM THE START" }, {} },
                { "PEDAL HAT ALONE, THEN A SNARE ON TWO-AND", { "TWO-NOTE FIGURE, THE LOW NOTE TO THE FLAT SEVEN", "TWO-NOTE FIGURE, HELD STILL" }, { "OUT", "ROOT ON ONE FROM THE KIT'S ENTRY", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "PEDAL HAT ALONE, THEN SNARE ON TWO-AND AND FOUR, A ROLL TO END", "PEDAL HAT ALONE, THEN A PLAIN BACKBEAT" }, {} },
                { "LAYERS OVER A DOTTED-EIGHTH PULSE", { "ONE CLEAN NOTE EVERY THREE SIXTEENTHS", "THE PULSE, THEN MUTED CHORD STABS" }, { "ROOT ON ONE, HELD, ONCE THE BACKBEAT COMES", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "PARTS JOINING ONE AT A TIME", "TAMBOURINE PULSE, THEN THE BACKBEAT" }, {} },
                { "ROOT, TWO AND FLAT THREE CHURNING", { "THE CHURN IN POWER CHORDS", "THE CHURN, SINGLE NOTES ON THE LOW STRING" }, { "CHURNING ON THE BOTTOM THREE NOTES", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "OUT", "FLOOR TOM ON EVERY ROOT" }, {} },
                { "FIVE-EIGHTH CELL OVER FOUR-FOUR", { "FIVE-EIGHTH CELL ON THE LOW STRING", "FIVE-EIGHTH CELL IN POWER CHORDS" }, { "THE FIVE-EIGHTH CELL IN UNISON", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "FLOOR TOM DOUBLING THE CELL, KICK ON ITS ACCENTS", "FLOOR TOM ON THE CELL, A CRASH WHEN IT LANDS ON ONE" }, {} },
                { "MELODY ON THE BEATS, INNER STRINGS ALTERNATING", { "OUT" }, { "OUT", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "OUT", "A SHAKER ON THE BEATS FROM HALFWAY" }, {}, { "PICKED MELODY OVER ALTERNATING INNER STRINGS", "INNER STRINGS ALTERNATING, NO MELODY" } },
                { "HALF-STEP PAIRS ON THE DOTTED EIGHTHS, TOMS ONLY", { "MUTED HALF-STEP PAIRS, THEN AN OPEN BAR", "MUTED HALF-STEP PAIRS EVERY BAR" }, { "THE HALF-STEP PAIRS AN OCTAVE DOWN", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "TOM GROOVE WITH BONGOS UNDER THE PAIRS, NO SNARE", "TOM GROOVE UNDER THE PAIRS, NO BONGOS, NO SNARE" }, {} },
                { "CHROMATIC QUARTER CLIMB, THE BAND ADDS ITSELF", { "QUARTER CLIMB FROM THE FLAT THREE", "QUARTER CLIMB, A SECOND GUITAR JOINS" }, { "THE CLIMB AN OCTAVE DOWN FROM THE SECOND LAYER", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "LAYERS OF QUARTERS, HALF TIME TO END", "RIDE QUARTERS, THEN KICK QUARTERS, NO BACKBEAT" }, {} },
                { "KICK IN EVERY GAP, SNARE ON THE ANDS", { "ROOT SIXTEENTHS, OCTAVE ACCENTS, CUT IN THE LAST BAR", "ROOT SIXTEENTHS WITHOUT ACCENTS, CUT IN THE LAST BAR" }, { "ROOT SIXTEENTHS, CUT WITH THE GUITAR", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "KICK IN THE GAPS, SNARE ON THE ANDS, A ROLL TO STOP", "KICK IN THE GAPS, SNARE ON THE ANDS, NO ROLL" }, {} },
                { "DOTTED CHORDS OVER A BASS GALLOP, A BURST BAR EVERY FOURTH", { "DOTTED CHORDS, A BURST BAR EVERY FOURTH", "DOTTED CHORDS ALL THROUGH" }, { "GALLOP ON THE ROOT, THE BURSTS WITH THE GUITAR", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "DOUBLE KICK, QUARTER SNARE, OFF-BEAT HATS, SNARE BURSTS", "DOUBLE KICK, QUARTER SNARE, NO BURSTS" }, {} },
                { "KICK AND SNARE BURST, HALF BAR EMPTY, TO THE END", { "BROKEN BURST IN THE FIRST HALF, THE FLAT TWO LAST", "BROKEN BURST, ALL ON THE ROOT" }, { "DOUBLES THE GUITAR", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "KICK AND SNARE BURSTS, TWO SHAPES IN TURN", "KICK AND SNARE BURSTS, ONE SHAPE" }, {} },
                { "SIX EIGHTHS, THEN A TWO-HIT PICKUP", { "SIX OPEN CHORDS, THEN A TWO-HIT PICKUP", "SIX OPEN CHORDS EVERY BAR" }, { "THE SIX AND THE PICKUP ON THE ROOT", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "CRASH EIGHTHS WITH THE CHORDS, A WASH IN THE GAP", "CRASH EIGHTHS WITH THE CHORDS, THE GAP EMPTY" }, { "TREMOLO OVER THE GAPS", "SILENT" } },
                { "UNISON STREAM WITH HOLES, OPEN HAT SIXTEENTHS", { "UNISON SIXTEENTH STREAM WITH HOLES, UP AND BACK", "THE STREAM WITH HOLES ON THE ROOT" }, { "THE STREAM AN OCTAVE LOWER", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "KICK WITH THE STREAM, OPEN HAT SIXTEENTHS, CRASH IN THE HOLE", "KICK WITH THE STREAM, CLOSED HAT EIGHTHS" }, {} },
                { "KICK PAIRS, A PUSH BAR EVERY FOURTH", { "LOW CHORD EIGHTHS UNDER TWO HIGH SHAPES", "THE LOW CHORD EIGHTHS ALONE" }, { "ROOT EIGHTHS PUSHING EVERY FOURTH BAR", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "KICK PAIRS UNDER CRASH QUARTERS, A PUSH BAR, ONE HIT TO END", "KICK PAIRS UNDER CRASH QUARTERS, NO PUSH" }, {} },
                // (0.294.0) Round thirteen's breakdowns.
                { "BONGOS AND TOMS, NO SNARE, UNDER A LOW PEDAL", { "LOW PEDAL WITH A HOLE ON TWO", "LOW ROOT PEDAL WITH A HOLE ON TWO" }, { "THE PEDAL AN OCTAVE DOWN, A HOLE ON TWO", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "TRIBAL TOMS AND BONGOS, NO SNARE", "TRIBAL TOMS, NO BONGOS, NO SNARE" }, {} },
                { "RUNG BARS, TWO LATE STRUMS, SIDESTICK ON TWO", { "OUT", "SOFT CHORD RUNG EVERY OTHER BAR" }, { "ONE ROOT ON ONE, THEN OUT", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "HIGH PAD NOTE EVERY OTHER BAR", "SILENT", "HELD PADS" }, { "SIDESTICK ON TWO ONLY, A BUILDING LAST BAR", "SIDESTICK ON TWO AND FOUR, A BUILDING LAST BAR" },
                  { "HIGH NOTES ON ONE, THE FIRST TWO BARS", "SILENT" }, { "RUNG, THEN FOUR-E AND FOUR-A", "RUNG, THEN THREE QUICK STRUMS" } },
                { "EMPTY FRONT HALF, UNISON STUTTER IN THE BACK", { "SIX-SIXTEENTH STUTTER, HITS A HALF STEP UP IN BAR FOUR", "SIX-SIXTEENTH STUTTER EVERY BAR" }, { "THE STUTTER IN THE LOWEST OCTAVE", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "KICK ON ONE, CHINA QUARTERS, SNARE ON THREE", "KICK WITH THE STUTTER, RIDE QUARTERS" }, {} },
                { "BASS RIFF, HIGH NOTES ON TWO, THREE AND FOUR", { "HIGH CHORD TONES ON TWO, THREE AND FOUR EVERY OTHER BAR", "HIGH CHORD TONES ON TWO, THREE AND FOUR EVERY BAR" }, { "EIGHTH RIFF ON THE ROOT, FLAT SEVEN AND SECOND", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "OUT", "RIDE QUARTERS ONLY" }, {} },
                { "TWO ON ONE, ONE ON TWO, THEN SILENCE", { "THREE SHOTS, THEN THE CHUGS FILL IN", "THREE SHOTS ALL THROUGH" }, { "THE THREE SHOTS ALONE", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "THREE SHOTS, THEN THE KICK AND SNARE ANSWER", "THREE SHOTS OVER QUARTER HATS ALL THROUGH" }, {} },
                { "FOUR FROM ONE-A, THREE FROM FOUR, BELL SIXTEENTHS", { "TWO MUTED BURSTS ON THE ROOT", "TWO BURSTS AS POWER CHORDS" }, { "THE TWO BURSTS ON THE ROOT", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "KICK ON THE BURSTS, BELL SIXTEENTHS", "KICK AND FLOOR TOM ON THE BURSTS, BELL EIGHTHS" }, { "ONE SOFT CHORD ON FOUR", "SILENT" } },
                { "PEDAL HAT EIGHTHS ALONE, A LONE KICK EVERY OTHER BAR", { "A FULL CHORD RUNG EVERY TWO BARS", "A CHORD ON TWO EVERY TWO BARS, A HIGH NOTE BETWEEN" }, { "ROOT ON THREE EVERY TWO BARS", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "PEDAL HAT EIGHTHS, A LONE KICK ON TWO-A", "PEDAL HAT EIGHTHS AND THE LONE KICK ONLY" }, {} },
                { "BASS RIFF UNDER HAT SIXTEENTHS, CHINA ANSWERS", { "OUT", "OUT, THEN ONE CHORD TO END" }, { "LOW RIFF ON THE ROOT AND FLAT TWO", "LOW RIFF ON THE ROOT AND FLAT TWO, NO DROP", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "HAT SIXTEENTHS, CHINA PAIRS IN THE GAPS", "HAT SIXTEENTHS ALONE" }, {} },
                { "A CHORD EVERY TWO BARS OVER THE FLOOR", { "ONE OPEN POWER CHORD EVERY TWO BARS", "ONE OPEN POWER CHORD EVERY BAR" }, { "THE ROOT HELD TWO BARS WITH THE GUITAR", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "THREE-NOTE LOW SYNTH CELL", "THE THREE-NOTE CELL AN OCTAVE UP", "SILENT", "HELD PADS" }, { "KICK QUARTERS, HAT PAIRS ON THE AND-A, NO SNARE", "KICK QUARTERS, HAT EIGHTHS, NO SNARE" }, {} },
                { "BASS ON TWO AND FOUR UNDER HIGH QUARTERS", { "HIGH QUARTER CHORDS OVER A LOW ROOT", "HIGH QUARTER CHORDS, A RIFF JOINS HALFWAY" }, { "OCTAVE ROOT ON TWO AND FOUR", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "KICK ON ONE, SNARE ON THREE, CHINA QUARTERS", "KICK ON ONE, SNARE ON THREE, A CRASH EVERY FOUR BARS" }, {} },
                { "TWO-BAR CLUSTER RIFF, CRASH ON ONE AND THREE", { "CHROMATIC CLUSTER RIFF OVER TWO BARS", "THE CLUSTER RIFF AS PLAIN POWER CHORDS" }, { "ROOT ON EACH GROUP'S FIRST HIT", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "CLUSTER KIT, CRASH ON ONE AND THREE, THEN RIDE QUARTERS", "CLUSTER KIT, CRASH ON ONE AND THREE ALL THROUGH" }, {} },
                { "THREE DOTTED STABS, THEN SPACE", { "DOTTED STABS, A BROKEN ANSWER BAR", "DOTTED STABS EVERY BAR" }, { "THE DOTTED STABS ON THE ROOT", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "KICK AND OPEN HAT ON THE STABS, TOMS IN THE GAPS", "KICK AND OPEN HAT ON THE STABS, NO TOMS" }, {} },
                // (0.293.0) Round thirteen's bridges.
                { "LATE HITS GROW A HALF-STEP PICKUP", { "LATE UNISON HITS, THEN THE HALF-STEP PICKUP", "LATE UNISON HITS ALL THROUGH" }, { "THE LATE HITS, THEN THE PICKUP ON THE ROOT", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "LATE KIT HITS, THEN A RIDE GROOVE UNDER THE PICKUP", "LATE KIT HITS, THEN A PLAIN BACKBEAT" }, {} },
                { "FIFTEEN-EIGHTH CELL ROLLING OVER THE BAR LINES", { "THE FIFTEEN-EIGHTH CELL, A STOP TO END", "THE CELL, FIFTEEN THEN SIXTEEN EIGHTHS" }, { "THE CELL IN THE LOWEST OCTAVE", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "CRASH AND CHINA QUARTERS, KICK WITH THE CELL", "RIDE QUARTERS, KICK WITH THE CELL, A BACKBEAT" }, {} },
                { "ROOT ON ONE, A FALLING HALF STEP ABOVE, RIDE ONLY", { "LOW ROOT, TWO HIGH NOTES FALLING A HALF STEP", "LOW ROOT, THE FALL AN OCTAVE HIGHER, NO ANSWER" }, { "ROOT HELD, THEN A PULSE", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "A HELD PAIR EACH BAR", "SILENT", "HELD PADS" }, { "KICK AND CRASH ON ONE, RIDE ON TWO TO FOUR, THEN A BUSY RIDE", "KICK AND CRASH ON ONE, RIDE ON TWO TO FOUR ALL THROUGH" }, {} },
                { "ROOT ON ONE, A FOURTH STAB ON THREE-AND, BONGOS UNDER", { "LOW ROOT, A FOURTH STAB ON THREE-AND", "LOW ROOT, THE STAB ON THREE-AND AND FOUR-AND" }, { "SPACE, THEN A RUN UP INTO EVERY FOURTH BAR", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "QUIET FUNK KIT WITH BONGOS", "QUIET FUNK KIT, NO BONGOS" }, {} },
                { "LOW PEDAL QUARTERS, KICK AND TOMS RUN FROM TWO-A", { "LOW ROOT QUARTERS, A NEW TOP NOTE EACH BAR", "WHOLE-BAR TRIADS CLIMBING THE SCALE" }, { "ROOT EIGHTHS WITH A HOLE ON FOUR, A HIGH FLAT TWO", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "KICK AND TOMS RUN FROM TWO-A, CRASH ON FOUR-AND", "KICK AND TOMS RUN FROM TWO-A, A BACKBEAT UNDER" }, {} },
                { "KICK EIGHTHS, SNARE PAIR ON THREE, TOM PAIR NEXT BAR", { "MUTED POWER-CHORD EIGHTHS, A CHORD EACH TWO BARS", "ONE CHORD RUNG EACH TWO BARS" }, { "LOW ROOT EIGHTHS, A CHORD EACH TWO BARS", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "KICK EIGHTHS, SNARE PAIR THEN TOM PAIR", "KICK EIGHTHS, THE SNARE PAIR EVERY BAR" }, { "SPARSE HIGH NOTES, A PICKUP INTO EACH CHANGE", "SILENT" } },
                { "ONE AND TWO-AND, A RUN-IN EACH BAR", { "HIGH CHORDS ON ONE AND TWO-AND, A LOW RUN INTO EACH BAR", "HIGH CHORDS ON ONE AND TWO-AND ALONE" }, { "ROOT ON ONE AND TWO-AND, HELD", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "THE HITS ON ONE AND TWO-AND, HELD", "SILENT", "HELD PADS" }, { "KICK ON THE HITS, RIDE EIGHTHS", "KICK ON THE HITS, SNARE ON THREE" }, {} },
                { "THREE ON, THREE OFF BURSTS", { "BURSTS OF THREE, POWER CHORDS STEPPING UP IN BAR FOUR", "BURSTS OF THREE EVERY BAR" }, { "THE BURSTS OF THREE, HALF AS BUSY", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "HALF TIME, HAT QUARTERS, PEDAL HAT ON THE ANDS", "HALF TIME UNDER THE BURSTS, RIDE QUARTERS" }, {} },
                { "HALF-NOTE CHORDS OVER A PICKED EIGHTH LINE", { "HALF-NOTE CHORDS ON ONE AND THREE", "PICKED EIGHTHS THROUGH ROOT, FIFTH, OCTAVE, SECOND, THIRD" }, { "LOW ROOT EIGHTHS, A CHORD EACH TWO BARS", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "RIDE AND PEDAL HAT EIGHTHS TOGETHER", "RIDE EIGHTHS, KICK ON ONE AND THREE" }, { "PICKED EIGHTH LINE OVER THE CHORDS", "SILENT" } },
                { "BASS TO ONE NOTE EVERY TWO BARS, TOMS ON THREE", { "HIGH NINTH IN QUARTERS FROM TWO", "HIGH NINTH ON EVERY QUARTER" }, { "ONE LOW ROOT HELD TWO BARS", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "TOMS IN THE MIDDLE OF THE BAR", "TOMS IN THE MIDDLE, HATS ON THE EIGHTHS" }, {} },
                { "BASS DRONE UNDER A FLAT-TWO CHUG, SNARE ON THREE", { "FLAT-TWO CHUG, THEN BARS RUNG", "FLAT-TWO CHUG ALL THROUGH" }, { "LOW ROOT ONCE A BAR, OCTAVE EIGHTHS INTO THE LAST", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "KICK ON ONE, OPEN HATS, THEN SNARE ON THREE, THEN CRASH QUARTERS", "SNARE ON THREE ALL THROUGH, OPEN HATS" }, {} },
                { "CRASHED 3+3 BAR, SINGLE-NOTE ANSWER BAR", { "CHORD BAR, THEN A SINGLE-NOTE ANSWER BAR", "THE CRASHED CHORD BAR EVERY BAR" }, { "ROOTS UNDER THE CHORD BAR, THE ROOT ALONE UNDER THE ANSWER", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "CRASHES ON THE 3+3, OFF-BEAT SNARES IN THE ANSWER", "CRASHES ON THE 3+3 EVERY BAR" }, {} },
                { "HATS ALONE ON THE DOTTED QUARTERS, THEN THE KICK STORM", { "ONE LOW NOTE A BAR, THE RIFF'S FIRST HALF, THEN THE RIFF", "THE RIFF'S FIRST HALF ALL THROUGH" }, { "DOUBLES THE GUITAR", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "DOTTED PAD STABS, THEN OUT", "DOTTED PAD STABS ALL THROUGH", "SILENT", "HELD PADS" }, { "HATS ON THE DOTS, A KICK STORM, THEN THE BACKBEAT", "THE KICK STORM ALL THROUGH" }, {} },
                { "RIDE FIGURE OVER ONE NOTE, NO BACKBEAT", { "ONE LOW NOTE IN EIGHTHS", "SPARSE CHORD STRIKES" }, { "ONE LOW ROOT HELD TWO BARS", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "RIDE FIGURE WITH A CHINA, A SNARE BUILD TO END", "RIDE FIGURE WITH A CHINA ALL THROUGH" }, {} },
                { "TWO OFF-BEAT STABS, A BAR OF AIR, THEN THE BASS", { "STABS ON ONE-AND AND TWO-AND, EVERY OTHER BAR", "STABS ON ONE-AND AND TWO-AND EVERY BAR" }, { "OUT, THEN A BUSY EIGHTH RIFF", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "OUT, THEN KICK WITH THE STABS AND RIDE EIGHTHS", "KICK WITH THE STABS, RIDE EIGHTHS ALL THROUGH" }, {} },
                { "TWO STABS AND A GAP, SIXTEENTHS FILL THE GAP LATER", { "STAB PAIRS, THE GAP FILLED FROM HALFWAY", "STAB PAIRS, THE GAP LEFT EMPTY" }, { "THE STAB PAIRS ON THE ROOT, THE GAP EMPTY", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "KICK PAIRS, CRASH ON ONE AND THREE", "KICK PAIRS, HAT EIGHTHS" }, {} },
                { "BACK-HALF SURGE, THEN THE WHOLE BAR", { "A CHORD RUNG, THEN A SURGE GROWING TO THE WHOLE BAR", "THE SURGE ON THE BACK HALF ONLY" }, { "THE SURGE ON THE ROOT", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "SURGE KICKS AND CRASHES, A TOM ROLL TO END", "SURGE KICKS, A PLAIN BACKBEAT" }, {} },
                { "BAND OUT, A SNARE BUILD, HIGH DYADS IN HALF NOTES", { "ROOT EIGHTHS, A LOW RIFF, CLIMBING HIGH DYADS", "ROOT AND FIFTH EIGHTHS ALL THROUGH" }, { "ROOT EIGHTHS, THE ROOT ON ONE AND THREE UNDER THE DYADS", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "KIT OUT, A SNARE BUILD, THEN HALF TIME", "SNARE BUILD, THEN HALF TIME WITH RIDE" }, {} },
                { "BURSTS OF SIX, TOMS IN THE GAPS", { "BURSTS OF SIX, OPEN ON THE FIRST", "BURSTS OF SIX ON THE ROOT ALONE" }, { "BURSTS OF SIX ON THE ROOT", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "KICK WITH THE BURSTS, TOMS ANSWER, CRASHES IN 3+3+2", "KICK WITH THE BURSTS, SNARE ON TWO AND FOUR" }, {} },
                { "DOTTED BAR, OFF-BEAT BAR", { "DOTTED CHORDS, THEN OFF-BEAT CHORDS", "DOTTED CHORDS EVERY BAR" }, { "ROOT EIGHTHS, A HOLE IN THE OFF-BEAT BAR", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "CRASH ON THE DOTS, KICK ON THE OFF-BEATS", "CRASH ON THE DOTS EVERY BAR" }, {} },
                { "SHUFFLE, NO KICK, CYMBALS ON THE SHUFFLE", { "STRUMMED SHUFFLE, TWO HIGH OPEN CHORDS", "STRUMMED SHUFFLE ON ONE CHORD" }, { "ONE LOW ROOT HELD TWO BARS", "OUT", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "SNARE ON TWO AND FOUR, A CRASH ON THE SHUFFLE, NO KICK", "SNARE ON TWO AND FOUR, A RIDE ON THE SHUFFLE, NO KICK" }, {} },
                { "KICK ON ONE, STRINGS ON THE OFF-BEATS", { "OUT", "A SOFT CHORD EVERY FOUR BARS" }, { "LOW ROOT HELD, A PICKUP PAIR EVERY OTHER BAR", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "OFF-BEAT STRING STABS, THE TOP STEPPING DOWN", "OFF-BEAT STRING STABS", "SILENT", "HELD PADS" }, { "KICK ON ONE, HAT AND SHAKER ON TWO AND FOUR, A WOOD BLOCK", "KICK ON ONE, HAT AND SHAKER ON TWO AND FOUR" }, {} },
                { "BAND HOLDS, BASS STABS UP HIGH, SIXTEENTH HATS", { "SOFT WHOLE-NOTE CHORDS, A BUILD IN THREES", "SOFT WHOLE-NOTE CHORDS, NO BUILD" }, { "HIGH DOTTED STABS, A WHOLE STEP APART", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "SIXTEENTH HATS FROM THE E, A BUILD IN THREES", "SIXTEENTH HATS ALL THROUGH, NO BUILD" }, {} },
                { "NINE-BEAT RIFF OVER FOUR-FOUR", { "THE NINE-BEAT RIFF IN POWER CHORDS", "THE NINE-BEAT RIFF IN SINGLE NOTES" }, { "THE NINE-BEAT RIFF ON THE LOW STRING", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "A BACKBEAT, A CRASH WHERE THE RIFF COMES ROUND", "A BACKBEAT, KICK WITH THE RIFF" }, {} },
                { "SWAY TO THE FLAT SIX OVER A SIXTEENTH DRONE", { "SWAY CHORDS: THE CHORD, THEN ITS FIFTH RAISED", "LOW ROOT, THEN THE FLAT SIX, A PAIR ON FOUR" }, { "ROOTS HELD", "OUT", "LOCKED WITH THE KICK" },
                  { "ONE NOTE IN SIXTEENTHS, ALL THE BRIDGE", "SILENT", "HELD PADS" }, { "CRASH ON EVERY ONE, SNARE ON TWO AND THREE, A BELL TAIL", "CRASH ON EVERY ONE, SNARE ON TWO AND THREE" }, {} },
                // (0.292.0) Round thirteen's pre-choruses and post-choruses / interludes.
                { "PUSHED STABS, A ROOT PEDAL, THEN THE KICK ALONE", { "STABS PUSHED OVER, A MUTED ROOT PEDAL, ROOT EIGHTHS TO END", "STABS PUSHED OVER, THE PEDAL TO THE END" }, { "THE STABS, A WALK, THEN ROOT EIGHTHS", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "STAB KICKS AND CRASHES, COWBELL PEDAL, KICK ALONE", "STAB KICKS, HAT QUARTERS ALL THROUGH, KICK ALONE" }, {} },
                { "THREE-SIXTEENTH GROUPS FROM THE ANDS", { "GROUPS OF THREE FROM THE ANDS, ROOT, OCTAVE, FLAT TWO", "GROUPS OF THREE ON THE ROOT ALONE" }, { "THE GROUPS ON THE ROOT, THE FIRST ACCENTED", "DOUBLES THE GUITAR", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "KICK ON EACH GROUP, SNARE ON TWO AND FOUR", "KICK ON EACH GROUP, SNARE ON THREE" }, {} },
                { "THREE STABS FROM ONE-AND, THEN A HALF BAR EMPTY", { "THREE STABS AFTER ONE, THE FOURTH BAR DRIVES", "THREE STABS AFTER ONE EVERY BAR" }, { "ROOTS UNDER THE GAP", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "THE VERSE BEAT UNDER THE STABS", "KICK WITH THE STABS, SNARE BACKBEAT" }, {} },
                { "NO BACKBEAT, A SNARE BURST EVERY SECOND BAR", { "EIGHTHS WITH A HOLE, A HIGH ROOT RUNG", "EIGHTHS WITH A HOLE" }, { "OCTAVE EIGHTHS WITH THE GUITAR", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "PEDAL HAT AND A CLOSING BURST", "PEDAL HAT, NO BURST" }, {} },
                { "KICK EIGHTHS UNDER A CABASA, NO SNARE", { "ROOT EIGHTHS WITH A HOLE", "A CHORD RUNG EVERY TWO BARS" }, { "ONE LOW ROOT HELD TWO BARS", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "KICK EIGHTHS AND A CABASA, A TOM PICKUP", "KICK EIGHTHS AND A SHAKER" }, {} },
                { "CLAPS JUST AFTER TWO AND FOUR", { "LOW CHORDS ON THE STABS' FIRST THREE", "OUT" }, { "ROOT EIGHTHS, A SIXTEENTH PUSH TO END", "ROOT EIGHTHS", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "STABS AROUND THE BEAT", "STABS AROUND THE BEAT, AN OCTAVE UP", "HELD PADS", "SILENT" }, { "FOUR ON THE FLOOR, LATE CLAPS", "FOUR ON THE FLOOR, CLAPS ON TWO AND FOUR" }, {} },
                { "GALLOP INTO EIGHTHS OVER SIXTEENTH BASS", { "GALLOP HEAD, THEN EIGHTHS", "GALLOP HEAD, THEN EIGHTHS, NO WALK" }, { "ROOT SIXTEENTHS, THE WALK IN BAR FOUR", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "GALLOP KICK, AN EXTRA SNARE ON THREE IN BAR FOUR", "GALLOP KICK, OPEN EIGHTHS, A CRASH EVERY BAR" }, {} },
                { "A BAR RUNG, THEN THREE PICKUP CHORDS", { "A BAR RUNG, THEN PICKUPS INTO THE NEXT", "A BAR RUNG, THEN TWO PICKUPS" }, { "ROOT ON THE GUITAR'S HITS, HELD", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "CRASH ON THE HELD CHORDS, KICK AND SNARE ON THE PICKUPS", "RIDE THROUGH, KICK AND SNARE ON THE PICKUPS" }, {} },
                { "EVERY BAR PUSHED, CRASHES ON TWO, THREE, FOUR", { "EACH CHORD PUSHED ON FOUR-AND, RUNG", "EACH CHORD ON ONE, RUNG" }, { "TWO, THREE AND THE PUSH", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "KICK ON THE PUSHES, CRASHES ON TWO, THREE AND FOUR", "KICK ON THE PUSHES, HATS AND A BACKBEAT" }, {} },
                { "KICK EIGHTHS, CRASH ON ONE AND FOUR, TOM ANSWERS", { "RUNG ON ONE AND FOUR, EVERY OTHER BAR", "RUNG ON ONE AND FOUR EVERY BAR" }, { "THE ONE AND FOUR HITS ON THE LOW ROOT", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "KICK EIGHTHS, CRASHES AND TOM ANSWERS", "KICK EIGHTHS, CRASHES AND SNARE PAIRS" }, { "HIGH NOTES IN THE GAPS", "SILENT" } },
                { "TWO LOW BURSTS A BAR, THE KIT ON THE BURSTS", { "TWO MUTED BURSTS AND A HIGH FIGURE", "TWO MUTED BURSTS" }, { "THE BURSTS ON THE ROOT", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "KICK AND SNARE INSIDE THE BURSTS", "KICK ON THE BURSTS, SNARE ON TWO AND FOUR" }, {} },
                { "SIXTEENTH CALL, CUT SHORT ANSWER", { "SIXTEENTH CALL ROUND THE ROOT, CUT SHORT", "SIXTEENTH CALL EVERY BAR" }, { "THE CALL'S ROOTS, CUT SHORT", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "PLAIN BEAT THROUGH THE GAP", "KICK WITH THE CALL, SNARE THROUGH THE GAP" }, {} },
                // (0.291.0) Round thirteen's choruses, part two.
                { "CRASHES ON THE CHORD HITS EVERY OTHER BAR", { "PUSHED CHORD FIGURE, RUNG TO THE NEXT HIT", "PUSHED CHORD FIGURE, BAR A EVERY BAR" }, { "EIGHTHS UNDER THE FIGURE", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "CRASH WITH THE HITS EVERY OTHER BAR", "KICK WITH THE HITS, A PLAIN SNARE" }, { "A HIGH ROOT ON ONE AND FOUR", "A HIGH FIFTH ON ONE AND FOUR", "SILENT" } },
                { "THREE EIGHTHS FROM EACH OFF-BEAT HALF", { "POWER CHORDS ON THE PAD'S STABS", "OUT" }, { "THREE FROM THE AND, A STEP BETWEEN", "THREE FROM THE AND, ON THE ROOT", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "STABS ON ONE, TWO-AND, FOUR-AND", "BRASS ON THE BASS'S RUNS", "HELD PADS", "SILENT" }, { "PLAIN BEAT, KICK ON ONE, ONE-AND, THREE, FOUR-AND", "THE KICK WITH THE BASS'S RUNS" }, {} },
                { "A HELD HIT, THEN PUSHES, A BAR OF EIGHTHS ANSWERS", { "HIT, HOLD, PUSHES, THEN EIGHTHS", "HIT, HOLD, PUSHES EVERY BAR" }, { "WITH THE GUITAR, THE PUSHES STEPPING", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SYNTH THIRDS IN THE HIT BAR", "HELD PADS", "SILENT" }, { "SNARE ON EVERY AND, BROKEN RIDE", "SNARE ON EVERY AND, HAT EIGHTHS" }, {} },
                { "SIXTEENTH-PAIR HITS, A CLIMB INTO EACH", { "THE PAIRS AS POWER CHORDS", "OUT" }, { "PAIRS AND A LOW CLIMB", "PAIRS ON THE ROOT", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "PAIRS, THEN THE ANSWER", "THE PAIRS EVERY BAR", "HELD PADS", "SILENT" }, { "PAIR CALL WITH CRASHES, BACKBEAT ANSWER", "PAIR CALL, RIDE ANSWER" }, {} },
                { "A BAR RUNG, THEN TWO PUSHES A STEP UNDER", { "RING, THEN PUSH A STEP UNDER", "RING, THEN PUSH ON THE ROOT" }, { "THE PUSHES WITH THE GUITAR, HELD", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "CRASH WITH THE PUSHES, SNARE TRIPLET ON TWO", "CRASH WITH THE PUSHES, A PLAIN SNARE" }, {} },
                { "SIXTEENTH WALL WITH ONE HOLE ON TWO-E", { "HOLED WALL, AN OCTAVE ABOVE DOUBLED", "HOLED WALL, ONE HOLE ONLY" }, { "STRAIGHT ROOT SIXTEENTHS UNDER THE WALL", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "SYNCOPATED KICK PAIRS, OPEN EIGHTHS", "KICK ON ONE AND THREE, OPEN EIGHTHS" }, {} },
                { "TRIPLET PIANO, SKIPPING BASS", { "POWER CHORDS ON EACH BEAT, HELD", "POWER CHORD ON ONE, HELD", "OUT" }, { "SKIPPING TRIPLET BASS", "SKIPPING TRIPLET BASS ON THE ROOT", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "PIANO ON EVERY TRIPLET, LOW", "PIANO ON EVERY TRIPLET, AN OCTAVE UP", "HELD PADS", "SILENT" }, { "KICK WITH THE SKIPPING BASS, TRIPLET HATS", "QUARTER KICK, TRIPLET HATS" }, {} },
                { "KICK AND RIDE EIGHTHS, NO SNARE, PUSHED CHORDS", { "PUSHED CHORDS, A FULLER SECOND BAR", "PUSHED CHORDS EVERY BAR" }, { "ROOT EIGHTHS, A NEIGHBOUR PAIR", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "KICK AND RIDE EIGHTHS, NO SNARE", "KICK AND RIDE EIGHTHS, A SNARE ON FOUR" }, {} },
                { "HALF-NOTE CHORDS, A SIXTEENTH PICKUP INTO THREE", { "HALF-NOTE CHORDS, PICKUPS EVERY OTHER BAR", "HALF-NOTE CHORDS EVERY BAR" }, { "ROOTS AND FIFTHS, PICKUPS INTO EACH", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "ORGAN ON THE OFFBEATS", "HELD PADS", "SILENT" }, { "HALF-NOTE BEAT, CRASH ON ONE AND THREE", "HALF-NOTE BEAT, RIDE EIGHTHS" }, {} },
                { "SNARE ON ONE, TWO AND THREE, FOUR LEFT EMPTY", { "SIX EIGHTHS AND A RESTED FOUR", "SIX MUTED EIGHTHS AND A RESTED FOUR" }, { "SIX EIGHTHS, THE FLAT SEVEN EVERY FOURTH BAR", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "SNARE WITH THE BEATS, FOUR EMPTY", "SNARE WITH THE BEATS, EVERY BAR ALIKE" }, {} },
                { "SIXTEENTH SCALE RIFF, SNARE ON TWO, THREE-E AND FOUR", { "SIXTEENTH SCALE RIFF, OCTAVE DOUBLED", "SIXTEENTH SCALE RIFF, SINGLE NOTES" }, { "THE SCALE RIFF AN OCTAVE UNDER", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "SNARE ON TWO, THREE-E AND FOUR, KICK PAIRS", "SNARE ON TWO, THREE-E AND FOUR, RIDE EIGHTHS" }, {} },
                { "LOW BURSTS, A SIXTEENTH NEIGHBOUR LINE OVER", { "LOW ROOT BURSTS, A HALF STEP PASSING", "LOW ROOT BURSTS, NO PASSING NOTE" }, { "THE LOW BURSTS IN THE BASS", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "ONE CYMBAL ON TWO, A TOM PAIR AFTER", "THE BURSTS IN THE KICK, PLAIN BACKBEAT" }, { "NEIGHBOUR SIXTEENTHS, THE PAIR MOVING", "NEIGHBOUR SIXTEENTHS, ONE PAIR", "SILENT" } },
                { "HALF-TIME RIFF, THE SECOND BAR PUSHED", { "PUSHED SECOND BAR, PASSING NOTES", "THE HALF-TIME RIFF EVERY BAR, ON ONE" }, { "THE RIFF'S ROOTS, THE SECOND BAR PUSHED", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "CRASH QUARTERS, SNARE ON THREE", "RIDE QUARTERS, SNARE ON THREE, THE SECOND BAR LATE" }, {} },
                { "A CHORD RUN, THEN ONE HIT AND SPACE", { "CHORD RUN UP AND BACK, THEN ONE HIT", "CHORD RUN, THE HIT ALWAYS ON TWO" }, { "RUN ROOTS, THEN A ROOT PULSE", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "PLAIN BACKBEAT UNDER THE RUN, RIDE QUARTERS", "PLAIN BACKBEAT, CRASH QUARTERS IN THE SPACE" }, {} },
                { "SNARE EVERY SIX SIXTEENTHS, A RUNNING KICK", { "HOLED RIFF WITH PASSING NOTES", "HOLED RIFF ON THE ROOT" }, { "THE HOLED RIFF ON THE ROOT", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "SNARE EVERY SIX, RUNNING KICK, RIDE FROM BAR THREE", "SNARE EVERY SIX, RUNNING KICK, HATS" }, {} },
                { "KICK SIXTEENTHS STOPPING FOR THE SNARE", { "LOW CHORDS IN HALF NOTES", "A LOW CHORD A WHOLE BAR" }, { "LOW SIXTEENTH DRONE, A HALF STEP PASSING", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "STRINGS IN THREE STAGES", "STRINGS, THE REPEATED TONE ALL THROUGH", "HELD PADS", "SILENT" }, { "KICK SIXTEENTHS AROUND THE SNARE", "KICK EIGHTHS AROUND THE SNARE" }, {} },
                { "BALLAD, THE KICK OFF THE ONE", { "BUSY STRUM FROM ONE-AND", "STRUM ON THE EIGHTHS FROM ONE-AND" }, { "ROOT, FIFTH AND OCTAVE OFF THE ONE", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "PIANO CHORDS ON EVERY EIGHTH", "HELD PADS", "SILENT" }, { "KICK ON ONE-AND AND THREE, RIDE EIGHTHS", "KICK ON ONE-AND AND THREE, HAT EIGHTHS" }, {} },
                { "UNISON BURST RIFF, SNARE ON TWO, TWO-A, FOUR, FOUR-A", { "BURST RIFF, A HIGH PULSE IN THE FIRST HALF", "BURST RIFF ON THE ROOT, NO PULSE" }, { "THE BURST RIFF ON THE ROOT", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "BURST KICK, CRASH EIGHTHS, A DOUBLED BACKBEAT", "BURST KICK, HAT EIGHTHS, A DOUBLED BACKBEAT" }, {} },
                { "LOW-HIGH-LOW IN 6+4+6 OVER KICK EIGHTHS", { "CHORD A BAR UNDER A LOW-HIGH-LOW SECOND GUITAR", "CHORD A BAR ONLY" }, { "ROOT EIGHTHS, A PASSING NOTE EVERY FOURTH BAR", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "KICK EIGHTHS, CRASH ON TWO", "KICK EIGHTHS, RIDE QUARTERS" }, {} },
                { "BASS NOTE, OFF-BEAT PAIR, SIXTEENTH RUSH", { "OUT", "SOFT POWER CHORDS ON ONE AND THREE" }, { "ROOT ON ONE AND TWO, A PUSH INTO THE NEXT", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "SOFT KIT UNDER THE STRUM", "TAMBOURINE AND KICK" }, {}, { "RUSH TO THE BAR LINE, AN OFF-BEAT PAIR", "RUSH TO THE BAR LINE" } },
                // (0.290.0) Round thirteen's choruses, part one.
                { "TWO STRIKES, A HIGH NOTE STABBED IN THE BACK HALF", { "TWO LOW STRIKES, THE FOURTH BAR RUNG", "TWO LOW STRIKES EVERY BAR" }, { "THE KEY'S LOW ROOT UNDER EVERY CHORD", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "HALF TIME, CHINA QUARTERS, STABS ON THE SNARE TO END", "HALF TIME, RIDE QUARTERS UNDER THE STABS" }, { "BACK-HALF HIGH STABS", "SILENT" } },
                { "HALF-TIME BAR, THEN A BACKBEAT BAR WITHOUT ITS ONE", { "TIED TRIAD EIGHTHS, THE NEXT CHORD ON ONE-AND", "TIED TRIAD EIGHTHS EVERY BAR" }, { "A STEP UNDER, THEN THE ROOT; LATE IN BAR TWO", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "HALF TIME, THEN A BACKBEAT WITHOUT ITS ONE, CRASH AND CHINA ON THE SNARES", "HALF TIME, THEN A BACKBEAT WITHOUT ITS ONE, HATS ONLY" }, {} },
                { "SYNCOPATED LOW UNISON, KICK WITH IT, CRASH EIGHTHS", { "LOW UNISON FIGURE, A TRITONE FLICK IN BAR TWO", "LOW UNISON FIGURE, NO FLICK" }, { "THE UNISON FIGURE, LOWEST OCTAVE", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "KICK ON THE FIGURE, CRASH EIGHTHS", "KICK ON THE FIGURE, RIDE EIGHTHS" }, {} },
                { "HELD CHORDS, THE BASS BURSTS ON THREE", { "HELD POWER CHORDS, A HALF-BAR CHANGE EVERY SECOND BAR", "HELD POWER CHORDS, RESTRUCK ON THREE" }, { "ROOT QUARTERS, THEN A SIXTEENTH BURST ON THREE", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "KICK ONE AND THREE, FLOOR TOM AND OPEN HAT ON THE ANDS", "KICK ONE AND THREE, CLOSED EIGHTHS" }, {} },
                { "KICK AND TOM RUSH OVER ONE, SNARE ON FOUR", { "LOW CHORD RUNG, A HIGH FALLING PAIR ON TWO", "LOW CHORD RUNG, THE PAIR EVERY BAR" }, { "SEVEN SIXTEENTHS FROM ONE", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "KICK AND FLOOR TOM RUSH, SNARE ON FOUR", "KICK RUSH, SNARE ON TWO AND FOUR" }, {} },
                { "FOUR-NOTE ROLL UP, TWICE, THEN AIR", { "ROLLS UP ON ONE AND TWO-AND, SUS THEN THIRD", "ROLLS UP ON ONE AND TWO-AND, BOTH WITH THE THIRD" }, { "TWO ROOTS A BAR IN OCTAVES", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "TONIC OCTAVE EIGHTHS", "HELD PADS", "SILENT" }, { "VERSE KICK, CRASH EVERY SECOND BAR, A TOM BAR EVERY FOURTH", "STRAIGHT BACKBEAT, RIDE EIGHTHS, A CRASH EVERY BAR" }, {} },
                { "THREE DOTTED HITS, ANSWERED IN THE BACK HALF", { "THE CALL AND ITS ANSWER, STEPPING DOWN", "THE CALL AND ITS ANSWER ON THE ROOT" }, { "THE HITS AN OCTAVE UNDER", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "KICK AND RIDE WITH THE HITS, OPEN HATS IN THE SPACE", "KICK WITH THE HITS, CRASH ON EACH CALL" }, {} },
                { "THREE HITS, THEN FIVE, LOW AND WIDE", { "THREE THEN FIVE, A HALF STEP ABOVE ON THE ONES", "THREE THEN FIVE ON THE ROOT" }, { "THE HITS, A HALF STEP UP ON THE ONES", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "CHINA QUARTERS, KICK WITH THE HITS", "CRASH QUARTERS, KICK ON THE HITS" }, { "TREMOLO ROOT AND FIFTH AN OCTAVE UP", "SILENT" } },
                { "TWO-BAR RIFF WITH A HOLE IN THE MIDDLE", { "PICKUP BAR, THEN PAIRS ROUND A HOLE", "PICKUP BAR, THEN PAIRS ON THE ROOT" }, { "THE RIFF WITH THE GUITAR, A FILLED LAST PAIR", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "KICK WITH THE RIFF, BACKBEAT, CLOSED EIGHTHS", "KICK WITH THE RIFF, RIDE QUARTERS" }, { "ONE HIGH BENT NOTE TO OPEN", "SILENT" } },
                { "RUNG CHORDS ON ONE AND FOUR, DOUBLE STOPS ABOVE", { "CHORD ON ONE, THE NEXT ON FOUR, THEN THREE EIGHTHS", "CHORD ON ONE AND FOUR EVERY BAR" }, { "ROOT ON ONE, THE NEXT ROOT ON FOUR", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "BELL EIGHTHS, OPEN HAT QUARTERS, DOTTED KICK", "BELL EIGHTHS, DOTTED KICK, NO HATS" }, { "DOUBLE STOPS IN THIRDS, EIGHTHS", "DOUBLE STOPS IN SIXTHS, EIGHTHS", "SILENT" } },
                { "SEVEN-SIXTEENTH SURGE, THEN RING", { "SEVEN SIXTEENTHS AND RING, A BURST AND A PICKUP", "SEVEN SIXTEENTHS AND RING EVERY BAR" }, { "ROOT ON ONE AND ON THE BURST", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "ORGAN CHORDS ON ONE AND THREE", "HELD PADS", "SILENT" }, { "BACKBEAT, KICK ON ONE AND ON THE BURST", "BACKBEAT, KICK ON THE SURGE, RIDE QUARTERS" }, {} },
                { "FOUR EIGHTH HITS, THEN A BAR RUNG", { "FOUR EIGHTHS AND THREE-AND, THEN A BAR RUNG", "FOUR EIGHTHS AND THREE-AND EVERY BAR" }, { "ROOT EIGHTHS ON ONE, A SECOND BASS ON THE FIFTH", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "CRASHES ON THE EIGHTHS, CHINA ON THREE NEXT BAR", "KICK WITH THE HITS, A PLAIN BACKBEAT, RIDE EIGHTHS" }, {} },
                { "STRINGS ON ONE, TWO-AND AND THREE, LOW DYADS ANSWER", { "LOW ROOT-AND-SECOND DYADS, A STEP UNDER ON FOUR", "LOW ROOT-AND-SECOND DYADS" }, { "THE LOW DYADS' RHYTHM ON THE ROOT", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "STRING CHORDS ON ONE, TWO-AND AND THREE, PUSHED", "STRING CHORDS ON ONE, TWO-AND AND THREE, EVERY BAR ALIKE", "HELD PADS", "SILENT" }, { "BACKBEAT, KICK WITH THE STRINGS", "HALF TIME UNDER THE STRINGS" }, {} },
                { "ONE STRIKE ON THREE, A BAR OF THREE QUARTERS, TREMOLO ABOVE", { "STRIKE ON THREE, RUNG; QUARTERS IN THE SECOND BAR", "STRIKE ON THREE EVERY BAR, RUNG" }, { "DOUBLES THE STRIKES, HELD TO THE NEXT", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "PUSHED KICK PAIR, PEDAL HAT EIGHTHS", "PUSHED KICK PAIR, RIDE EIGHTHS" }, { "HIGH TREMOLO ON THE KEY'S ROOT AND FIFTH", "HIGH TREMOLO ON THE KEY'S ROOT AND OCTAVE", "SILENT" } },
                { "GUITARS OFF THE BEAT, BASS FILLS THE HOLES", { "OFF-BEAT PAIRS, A DARK STEP ON THE SECOND", "OFF-BEAT PAIRS ON THE ROOT" }, { "HOLE FILLER", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "KICK ON THE PUSHES, A ROLL FROM THREE-AND", "KICK ON THE OFF-BEAT PUSHES, RIDE EIGHTHS" }, { "HELD CHORD ON ONE AND TWO-AND", "SILENT" } },
                { "HALF-BAR STRING EIGHTHS, A PUSHED-ANDS BAR EVERY FOURTH", { "CHORD EIGHTHS, A PUSHED BAR EVERY FOURTH", "CHORD EIGHTHS, A BAR RUNG EVERY FOURTH" }, { "ROOT EIGHTHS, A WALK UP IN THE FOURTH BAR", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "HALF-BAR STRING EIGHTHS", "HALF-BAR STRING EIGHTHS, THE SAME EVERY BAR", "HELD PADS", "SILENT" }, { "BALLAD BEAT, A PUSHED-ANDS BAR WITH CRASHES", "BALLAD BEAT, RIDE EIGHTHS" }, {} },
                { "BROKEN SIXTEENTH CHUG, SNARE ON TWO, TWO-A, FOUR, FOUR-A", { "BROKEN SIXTEENTH CHUG, A DARK NEIGHBOUR EVERY SECOND BAR", "BROKEN SIXTEENTH CHUG ON THE ROOT" }, { "THE CHUG'S RHYTHM AND ROOTS", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SYNTH EIGHTHS AN OCTAVE AND A HALF OVER", "HELD PADS", "SILENT" }, { "SNARE ON TWO, TWO-A, FOUR, FOUR-A", "SNARE ON TWO, TWO-A, FOUR, FOUR-A, RIDE" }, {} },
                { "EIGHTHS FROM ONE-AND, A BAR OF ONE HIT ANSWERED ON FOUR", { "CALL EIGHTHS FROM ONE-AND, THEN A REST BAR", "STRIKES ON ONE AND THREE, A RUN ON FOUR, THEN HELD" }, { "LOW EIGHTHS FROM ONE-AND, A HIGH OCTAVE ON FOUR", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "HAT EIGHTHS IN THE CALL, KICK AND CRASH ON THE ANSWER", "KICK WITH THE CALL EIGHTHS, A HIT ON ONE" }, { "THE FLAT THREE AN OCTAVE UP, A SIXTEENTH LATE", "SILENT" } },
                { "CHORD ON THREE EVERY OTHER BAR, RIDE AND A ONE-SNARE BAR", { "A CHORD ON THREE, RUNG TWO BARS", "A CHORD ON THREE EVERY BAR" }, { "WALKS UP TO THE CHORD, THEN HOLDS", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "RIDE EIGHTHS WITH A HOLE, ONE SNARE ON ONE", "RIDE EIGHTHS, A SNARE ON ONE, A PLAIN KICK" }, {} },
                { "SIXTEENTH STRUMS OVER HAT PAIRS", { "OUT", "SOFT POWER CHORDS ON ONE AND THREE" }, { "SIXTEENTH PUSHES", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "OFF-THE-ONE PIANO SIXTEENTHS", "HELD PADS", "SILENT" }, { "CLOSED PAIRS, OPEN ON THE ANDS", "HAT PAIRS, KICK ON ONE AND THREE" }, {}, { "SIXTEENTH STRUM, ONE BREATH A BEAT", "SIXTEENTH STRUM, DOWNS ON THE EIGHTHS" } },
                // (0.301.0) Round fourteen's verses (the owner's 29 songs; shapes only, our names).
                { "ROOT ON THE BEAT, THE CHORD A HALF STEP UP ON THE E", { "ROOT, THEN THE HALF STEP UP ON THE E", "ROOT, THEN THE MINOR THIRD UP ON THE E" }, { "ROOTS ON THE BEATS UNDER THE E CHORDS", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "KICK PAIRS ON ONE AND THREE, CRASH QUARTERS", "KICK PAIRS ON ONE AND THREE, RIDE QUARTERS" } },
                { "TWO CHORDS A HALF STEP APART IN DOTTED HALVES", { "ROOT THEN HALF STEP UNDER, DOTTED HALVES", "DOTTED HALVES, SINGLE NOTES" }, { "THE DOTTED HALVES WITH THE GUITAR", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "CRASH QUARTERS, TOMS WALKING DOWN", "CRASH QUARTERS, NO TOMS" } },
                { "FIVE-AND-FOUR BURSTS, A HALF-STEP TAIL", { "FIVE AND FOUR SIXTEENTH BURSTS, A HALF-STEP TAIL", "FIVE AND FOUR BURSTS ON THE ROOT" }, { "THE BURSTS, THE TAILS HELD", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HIGH NOTE ON EACH TAIL" }, { "KICK UNDER THE BURSTS, SNARE ON TWO AND THREE-A", "KICK UNDER THE BURSTS, SNARE ON TWO AND FOUR" } },
                { "CHROMATIC CREEP IN A STOP-START CELL", { "STOP-START CELL CREEPING THREE HALF STEPS", "STOP-START CELL, ROOT AND FLAT TWO" }, { "THE CELL AN OCTAVE UNDER", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "KICK ON ONE, ONE-AND, THREE, THREE-AND, CRASH EIGHTHS", "KICK ON ONE, ONE-AND, THREE, THREE-AND, RIDE EIGHTHS" } },
                { "STACCATO RIFF OVER A KICK-AND-FLOOR-TOM STOMP", { "CLIPPED AND HELD EIGHTHS, A FOUR-BAR RIFF", "CLIPPED EIGHTHS ON THE ROOT" }, { "THE CLIPPED RIFF'S ROOTS", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "FOURTH DYAD HELD ON EVERY QUARTER", "SILENT" }, { "KICK AND FLOOR TOM ON EVERY QUARTER", "KICK AND FLOOR TOM ON EVERY QUARTER, A CRASH EVERY BAR" } },
                { "TWO HITS AND HALF A BAR OF AIR, A HIGH LINE FALLING OVER A PEDAL", { "TWO HITS, A HIGH LINE FALLING OVER A PEDAL", "TWO HITS ONLY" }, { "THE TWO HITS ON THE ROOT", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "RIDE EIGHTHS, A SECOND KICK EVERY OTHER BAR", "CLOSED HATS, A SECOND KICK EVERY OTHER BAR" } },
                { "FALLING THREE-CHORD CELL IN EIGHTHS, THE BASS WITH HOLES", { "ROOT, HALF STEP UNDER, MINOR THIRD UNDER IN EIGHTHS", "THE FALLING CELL ENDING A FOURTH UNDER" }, { "ROOTS WITH HOLES ON THREE-AND AND FOUR-AND", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "KICK ON THE CELL'S FIRST CHORDS, SNARE ON TWO AND FOUR", "THE CELL'S KICKS, RIDE EIGHTHS" } },
                { "CHROMATIC CLIMB TO THE FIFTH, A SWELLING HIGH TRIAD", { "CLIMB TO THE FIFTH, A SWELLING HIGH TRIAD", "CHROMATIC CLIMB TO THE FIFTH ONLY" }, { "A HELD ROOT AND A LAST-SIXTEENTH PICKUP", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "ROOT PINGS IN TWO OCTAVES", "SILENT" }, { "SNARE ON TWO, TWO-A AND THREE-AND, NO FOUR", "SNARE ON TWO, TWO-A AND THREE-AND, SIXTEENTH HATS" } },
                { "KICK AND SNARE ONLY, MUTED PENDULUM UNDER A HELD KEYS CHORD", { "MUTED PENDULUM: TOP NOTE AND THE FIFTH UNDER", "MUTED PENDULUM, THE TOP NOTE ONLY" }, { "OUT", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "LOW ROOT AND FIFTH HELD, THE PENDULUM ON TOP", "LOW ROOT AND FIFTH HELD ONLY" }, { "KICK AND SNARE ONLY, A TOM TAG EVERY EIGHTH BAR", "KICK AND SNARE, PEDAL HAT ON THE OFF EIGHTHS" } },
                { "ARPEGGIO WITH THE CHANGE PUSHED ON TWO-AND, SIDESTICK BACKBEAT", { "LOW ROOT HELD, THE NEXT PUSHED ON TWO-AND, ARPEGGIO OVER", "LOW ROOT HELD, ARPEGGIO, NO PUSH" }, { "OUT", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "PAD FROM HALFWAY, PUSHED ON TWO-AND", "SILENT" }, { "KICK ON ONE, THREE, THREE-AND, SIDESTICK BACKBEAT", "SIDESTICK ONLY ON FOUR" } },
                { "KICK FOLLOWS THE PUSH EVERY OTHER BAR", { "PICKED CHORD EIGHTHS, THE NEXT PUSHED EVERY OTHER BAR", "PICKED TOP LINE, PUSHED EVERY OTHER BAR" }, { "ROOT EIGHTHS, A GAP FOR THE PUSH", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "KICK ON THE PUSH EVERY OTHER BAR, CLOSED HATS", "THE PUSH KICK, HATS ONLY FOR FOUR BARS" } },
                { "LOUD-SOFT POWER EIGHTHS IN 3+3+2, A MOVING TOP DYAD", { "LOUD-SOFT EIGHTHS IN 3+3+2, A SECOND GUITAR'S MOVING DYAD", "LOUD-SOFT POWER EIGHTHS IN 3+3+2" }, { "ROOTS ACCENTED 3+3+2, A WALK DOWN", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "KICK ONE, TWO-AND, THREE, CABASA EIGHTHS", "KICK ONE, TWO-AND, THREE, OPEN HAT EVERY OTHER BAR" } },
                // (0.302.0) Round fourteen's choruses (the owner's 29 songs; shapes only, our names).
                { "THREE ROOT HITS, THE FOURTH RUNG HIGH, TWO OFF-BEAT TRIPLES ANSWER", { "THREE ROOTS, A HIGH FOURTH RUNG, OFF-BEAT TRIPLES", "THREE ROOTS AND OFF-BEAT TRIPLES, NO HALF STEP" }, { "THE HITS, THE FIFTH UNDER THE RUNG NOTE", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "KICK ON THE THREE HITS, CRASH EIGHTHS", "KICK ON THE THREE HITS, RIDE BELL EIGHTHS" } },
                { "CHUG CELLS, A HIGH TREMOLO FOURTH ON FOUR", { "CHUG PAIRS, A HIGH FOURTH TREMOLO ON FOUR", "CHUG PAIRS, THE TREMOLO ON TWO AND FOUR" }, { "THE CHUG PAIRS, A REST ON FOUR", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "KICK ON E-AND-A, CRASH ON EVERY BEAT", "KICK ON E-AND-A, RIDE ON EVERY BEAT" } },
                { "EIGHTH CHORDS, A SOFT SECOND GUITAR ON THE DOTTED GRID", { "POWER EIGHTHS, A SOFT GUITAR ON THE DOTTED GRID", "POWER EIGHTHS, NO SECOND GUITAR" }, { "ROOT EIGHTHS, A BREATH EVERY FOURTH BAR", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "HALF-TIME KICK, HATS ON THE BEATS, A BUSY FOURTH BAR", "HALF-TIME KICK, RIDE ON THE BEATS, A BUSY FOURTH BAR" } },
                { "SNARE AND CRASH ON EVERY EIGHTH, KICK BURSTS BETWEEN", { "STOP-START CELL, ROOT AND FLAT TWO", "STOP-START CELL CREEPING THREE HALF STEPS" }, { "THE CELL AN OCTAVE UNDER", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "SNARE AND CRASH EIGHTHS, KICK BURSTS IN THE GAPS", "DOUBLE KICK SIXTEENTHS UNDER SNARE-AND-CRASH EIGHTHS" } },
                { "THREE-SIXTEENTH STABS, THEN A CLIMBING EIGHTH TAIL", { "THREE-SIXTEENTH STABS TWICE, A CLIMBING TAIL", "THREE-SIXTEENTH STABS ON THE ROOT" }, { "THE STABS AND TAIL AN OCTAVE UNDER", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "KICK WITH THE STABS, SNARE ON TWO-AND AND FOUR", "KICK WITH THE STABS, A TOM BAR EVERY EIGHTH" } },
                { "THE BAND IN ON TWO EVERY OTHER BAR, CRASH EIGHTHS ACROSS THE BAR LINE", { "IN ON TWO, A TWO-BAR LINE OF POWER CHORDS", "IN ON TWO, A HIGH BENT PAIR ON FOUR" }, { "THE TWO-BAR LINE WITH THE GUITAR", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "CRASH EIGHTHS FROM TWO ACROSS THE BAR LINE", "RIDE EIGHTHS FROM TWO ACROSS THE BAR LINE" } },
                { "STACCATO EIGHTHS ROUND THE TRITONE OVER KICK AND TOM TOGETHER", { "CLIPPED EIGHTHS ROUND THE TRITONE", "CLIPPED EIGHTHS, ROOT AND FLAT TWO ONLY" }, { "LEGATO EIGHTHS ROUND THE TRITONE", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "FOURTH DYAD IN LEGATO EIGHTHS", "SILENT" }, { "KICK AND TOM TOGETHER, NO CYMBALS", "KICK AND TOM TOGETHER, A CRASH EVERY FOUR BARS" } },
                { "ROOT EIGHTHS, THEN A FLICKED ARPEGGIO HELD", { "OUT", "A SOFT CHORD EACH BAR" }, { "WHOLE NOTES, A LAST-SIXTEENTH PICKUP", "OUT", "LOCKED WITH THE KICK" },
                  { "LOW ROOT EIGHTHS, THEN A FLICKED ARPEGGIO HELD", "THE FLICKED ARPEGGIO EVERY BAR" }, { "KIT OUT, A SOFT CYMBAL SWELL EVERY FOUR BARS", "SOFT KICK AND SIDESTICK ON THE BEATS" }, {}, { "BIG OPEN CHORDS, A PUSHED STRUM", "BIG OPEN CHORDS ON THE BEATS" } },
                { "POWER-CHORD PAIRS ON ONE AND THREE, SIDESTICK ON THE E'S AND A'S", { "POWER-CHORD PAIRS ON ONE AND THREE", "ONE PAIR A BAR" }, { "THE ROOT WITH EACH PAIR, HELD A BEAT", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "HIGH STRING ROOT HELD TWO BARS", "SILENT" }, { "PAIRS IN THE KICK, SIDESTICK ON THE E'S AND A'S", "PAIRS IN THE KICK, NO SIDESTICK" } },
                { "CRASH EIGHTHS OVER EVERY-EIGHTH KICKS, POWER CHORDS TWO A BAR", { "POWER EIGHTHS, TWO CHORDS A BAR", "POWER EIGHTHS, A HELD BAR EVERY EIGHT" }, { "ROOT EIGHTHS WITH THE TWO CHORDS", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "KICK ON EVERY EIGHTH, CRASH EIGHTHS", "KICK ON EVERY EIGHTH, CRASH QUARTERS" } },
                { "RUNG ON ONE AND TWO-AND OVER BUSY STRUMS", { "RUNG ON ONE, A NEW VOICING ON TWO-AND", "RUNG ON ONE ONLY" }, { "LOUD ROOT EIGHTHS", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "KICK ONE, TWO-AND, THREE, TAMBOURINE EIGHTHS, OPEN HAT ON FOUR-AND", "KICK ONE, TWO-AND, THREE, CLOSED HATS ONLY" }, {}, { "BUSY STRUM, DOWNS ON ONE, TWO-AND AND FOUR", "BUSY STRUM, ALL DOWNS" } },
                { "PUSHED CHANGES ON THREE AND FOUR-AND, OPEN-HAT EIGHTHS", { "EIGHTHS, CHANGES ON THREE AND A PUSH ON FOUR-AND", "EIGHTHS, CHANGES ON THREE, NO PUSH" }, { "ROOT EIGHTHS WITH THE PUSH", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "OPEN-HAT EIGHTHS, KICK ON THREE-AND AND FOUR-AND", "CLOSED-HAT EIGHTHS, KICK ON THREE-AND AND FOUR-AND" } },
                { "TWELVE-EIGHT BALLAD, A SECOND GUITAR ROLLING UP", { "CHORD RUNG TWICE A BAR, A SECOND GUITAR ROLLING ROOT-FIFTH-OCTAVE", "CHORD RUNG TWICE A BAR" }, { "ROOT HELD, TWO TRIPLET PICKUPS", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "TRIPLET BALLAD BEAT, OPEN HATS", "TRIPLET BALLAD BEAT, RIDE" }, {}, { "TRIPLET STRUM, THE SECOND PLACE SKIPPED" } },
                // (0.303.0) Round fourteen's pre-choruses, post-choruses, bridges and breakdowns (the owner's 29 songs; shapes only, our names).
                { "KICK AND SNARE TAKING SIX SIXTEENTHS IN TURN, CRASH EIGHTHS", { "HALF-BAR CELLS OF FIVE, THE LAST HELD", "HALF-BAR CELLS OF FIVE ON THE ROOT" }, { "THE HALF-BAR CELLS' LOW NOTES", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "KICK AND SNARE TRADING IN SIXES, CRASH EIGHTHS", "KICK AND SNARE TRADING IN SIXES, RIDE EIGHTHS" } },
                { "SIXTEENTHS CLIMBING A HALF STEP EACH BEAT", { "LOW SIXTEENTHS UP A HALF STEP A BEAT, A HELD ANSWER BAR", "LOW SIXTEENTHS UP A HALF STEP A BEAT, EVERY BAR" }, { "THE CLIMB AN OCTAVE UNDER", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "KICK SIXTEENTHS, THEN A SYNCOPATED ANSWER BAR", "KICK SIXTEENTHS ALL THROUGH" } },
                { "DOTTED, QUARTER, EIGHTH, ROUND EVERY THREE BEATS", { "ONE CHORD RUNG IN SIX, FOUR AND TWO ACROSS THE BARS", "ONE CHORD RUNG EVERY THREE BEATS" }, { "THE THREE-BEAT CELL'S LONG NOTES", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "FOURTH DYAD ON THE THREE-BEAT CELL", "SILENT" }, { "KICK WITH THE THREE-BEAT CELL, RIDE ON THREE AND FOUR", "KICK WITH THE THREE-BEAT CELL, RIDE QUARTERS" } },
                { "RUNG CHORDS ON THE THREE-THREE-FOUR-THREE, A HIGH BENT PAIR ON FOUR", { "RUNG ON ONE, ONE-A, TWO-AND, THREE-AND, A HIGH PAIR ON FOUR", "RUNG ON ONE, ONE-A, TWO-AND, THREE-AND" }, { "WHOLE NOTES STEPPING DOWN FROM THE FLAT SIX", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "KICK ON ONE, ONE-A, TWO-AND, THREE, RIDE ON THE ANDS", "KICK ON ONE, ONE-A, TWO-AND, THREE, HATS ON THE ANDS" } },
                { "VERSE BEAT, MARACA SIXTEENTHS AND HATS JOIN, OFF-BEAT SAW", { "MUTED PENDULUM: TOP NOTE AND THE FIFTH UNDER", "MUTED PENDULUM, THE TOP NOTE ONLY" }, { "OFF-BEAT LOW ROOT, AN OCTAVE JOINS HALFWAY", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "PLUCKED TOP NOTE EIGHTHS", "SILENT" }, { "VERSE BEAT WITH MARACA SIXTEENTHS, A FILL TO END", "VERSE BEAT, HATS ONLY" } },
                { "STACCATO EIGHTHS PUSHED INTO EACH BAR, NO KICK ON ONE OR THREE", { "CLIPPED EIGHTHS, THE NEXT CHORD RUNG OVER EACH BAR LINE", "CLIPPED EIGHTHS, NO PUSH" }, { "LEGATO EIGHTHS WITH THE PUSHES", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "KICK ON EVERY EIGHTH BUT ONE AND THREE", "KICK ON EVERY EIGHTH BUT ONE AND THREE, CLOSED HATS" } },
                { "SPARSE TRITONE SINGLE NOTES, BASS OUT", { "LOW ROOT, FLAT FIVE, FLAT TWO, FIFTH HELD", "LOW ROOT AND FLAT FIVE ONLY" }, { "OUT", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "A KICK WITH EACH NOTE", "KIT OUT, A SOFT CYMBAL SWELL EVERY FOUR BARS" } },
                { "FOUR ON THE FLOOR, SNARE AND CLAP, A NEIGHBOUR BASS ON THE ANDS", { "QUIET MUTED ROOT EIGHTHS", "OUT" }, { "NEIGHBOUR BOUNCE ON THE ANDS", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "TOP NOTE HELD ON ONE AND THREE, FIFTH ON THE ANDS", "LOW DYAD HELD ONLY" }, { "FOUR ON THE FLOOR, SNARE AND CLAP, A CLAVE BAR", "FOUR ON THE FLOOR, NO CLAP" } },
                { "KIT AND PERCUSSION ALONE, THEN THE GUITARS ANSWER", { "OUT, THEN FLAT-TWO ANSWERS IN THE DRUMS' GAPS", "OUT, THEN THE FLAT TWO RUNG" }, { "OUT, THEN THE ANSWERS' ROOTS", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "KIT AND TOMS IN ONE FIGURE", "KIT FIGURE, NO TOMS" } },
                { "BASS ALONE, A THREE-BAR ROOT-AND-FOURTH CYCLE", { "OUT", "A CHORD ON EACH CYCLE'S FIRST BEAT" }, { "THREE-BAR CYCLE ON THE ROOT AND FOURTH", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "KIT OUT, A SOFT CYMBAL SWELL EVERY FOUR BARS", "SOFT KICK AND SIDESTICK ON THE BEATS" } },
                { "THE BAND DROPS TO THE STRING SEESAW", { "OUT", "A SOFT CHORD EACH BAR" }, { "OUT", "LOCKED WITH THE KICK" },
                  { "STRING SEESAW IN SIXTEENTHS, LOUDER HALFWAY", "STRING SEESAW IN OCTAVES" }, { "KIT OUT, A SOFT CYMBAL SWELL EVERY FOUR BARS", "SOFT KICK AND SIDESTICK ON THE BEATS" } },
                { "CLEAN ARPEGGIO OVER BASS EIGHTHS, DRUMS OUT", { "CLEAN ARPEGGIO OVER A HELD ROOT", "CLEAN ARPEGGIO, THE ROOT NOT HELD" }, { "ROOT EIGHTHS, A WALK DOWN EVERY OTHER BAR", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "KIT OUT, A SOFT CYMBAL SWELL EVERY FOUR BARS", "SOFT KICK AND SIDESTICK ON THE BEATS" } },
                { "THREE CHORDS ACROSS THE BAR, A RUNG BAR, TWO TREMOLO BARS", { "HALF-NOTE TRIPLET CHORDS, A RUNG BAR, HIGH TREMOLO", "HALF-NOTE TRIPLET CHORDS, THEN RUNG" }, { "THE ROOTS OF THE TRIPLET CHORDS", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "CRASH AND KICK ON THE TRIPLET CHORDS, A WASH, THEN KICK SIXTEENTHS", "CRASH AND KICK ON THE TRIPLET CHORDS, A WASH, THEN A BACKBEAT" } },
                { "OCTAVE QUARTERS, THEN SIXTEENTHS CLIMBING BY HALF STEPS", { "OCTAVE LEAP QUARTERS, THEN HALF-STEP FOURS", "OCTAVE LEAP QUARTERS ONLY" }, { "THE QUARTERS AND FOURS AN OCTAVE UNDER", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "HALF TIME RIDE, KICK SIXTEENTHS UNDER THE CLIMB", "HALF TIME RIDE, NO KICK RUN" } },
                { "LEAPING EIGHTH LINE UNDER A ONE-NOTE TREMOLO", { "LEAPING EIGHTH LINE ON THE ROOT, FIFTH AND SIXTH", "THE LEAPING LINE IN POWER CHORDS" }, { "THE ROOT HELD UNDER THE LINE", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "A HIT, QUARTER HATS, THEN BEATS AND A FILL", "QUARTER HATS, A FILL EVERY FOURTH BAR" }, { "HIGH ONE-NOTE TREMOLO, THEN A HELD FALL", "HIGH ONE-NOTE TREMOLO ALL THROUGH" } },
                { "TREMOLO SWITCHING BETWEEN TWO NOTES IN SIXES AND FOURS", { "TREMOLO ROOT AND FOURTH IN SIXES AND FOURS, A HELD CHORD OVER", "TREMOLO IN SIXES AND FOURS ALONE" }, { "WHOLE-NOTE ROOTS", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "RIDE EIGHTHS, KICK ON ONE AND TWO-AND, SNARE ON THREE", "RIDE QUARTERS, SNARE ON THREE" } },
                { "GUITARS OUT: CLEAN HIGH EIGHTHS, BASS PUSHED IN EACH BAR, TOM GROOVE", { "CLEAN THIRD IN EIGHTHS, A HALF STEP UNDER TO END EACH BAR", "CLEAN THIRD IN EIGHTHS" }, { "ONE NOTE A BAR, PUSHED IN ON FOUR-AND", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "TOM GROOVE, SNARE ON THREE, A CRASH BAR EVERY FOURTH", "TOMS ON THE BEATS, SNARE ON THREE" } },
                { "OCTAVE GALLOP WITH A HALF-STEP RUB, THE INTERVAL WIDENING", { "GALLOP DYADS: OCTAVE AND FLAT NINE, WIDENING", "GALLOP DYADS: OCTAVE AND FLAT NINE" }, { "A BURST, THEN OUT, THEN THE GALLOP ON THE ROOT AND HALF STEP", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "KICK WITH EVERY GALLOP HIT, A CRASH EACH BAR", "KICK ON THE BEATS, A CRASH EACH BAR" } },
                { "THE BAND CRASHES IN: UNISON CHORDS WITH A PICKUP UNDER, KEYS FALLING BY QUARTERS", { "UNISON CHORDS WITH A FOURTH-UNDER PICKUP", "UNISON CHORDS, NO PICKUP" }, { "THE UNISON CHORDS' ROOTS", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "QUARTERS FALLING FIFTH, FOURTH, THIRD", "HELD PADS" }, { "KICK WITH THE UNISON HITS, A CRASH EVERY BAR", "KICK ON ONE AND THREE, A CRASH EVERY BAR" }, { "FALLING LINE FROM THE SEVENTH, THEN HELD", "SILENT" } },
                { "TWO HITS, A FOUR-AND PUSH, THEN EIGHTHS", { "HITS ON ONE, ONE-AND, FOUR, A PUSH, THEN EIGHTHS", "HITS ON ONE, ONE-AND, FOUR AND THE PUSH ONLY" }, { "ROOT EIGHTHS STRAIGHT THROUGH", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "PEDAL HAT SIXTEENTHS, A BUSY CRASH BAR", "RIDE EIGHTHS, A BUSY CRASH BAR" } },
                { "HIGH ROOT, FIFTH, LOW ROOT CASCADE OVER SWELLING DYAD EIGHTHS", { "DYAD EIGHTHS SWELLING, SUS ON THE SECOND BAR", "DYAD EIGHTHS, EVEN" }, { "ROOT EIGHTHS UNDER THE SWELL", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "OPEN-HAT EIGHTHS, KICK ON THREE-AND AND FOUR-AND", "CLOSED-HAT EIGHTHS, KICK ON THREE-AND AND FOUR-AND" }, { "HIGH ROOT, FIFTH, LOW ROOT CASCADE", "THE CASCADE EVERY OTHER BAR" } },
                { "FOUR ON THE FLOOR, OPEN HAT ON THE BEAT, CLOSED HATS BETWEEN", { "MUTED DYAD EIGHTHS, A SECOND GUITAR ON THE ROOT", "MUTED DYAD EIGHTHS" }, { "OUT", "ROOT QUARTERS UNDER THE BUILD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "FOUR ON THE FLOOR, OPEN HAT ON THE BEATS, CLOSED BETWEEN", "FOUR ON THE FLOOR, CLOSED HATS BETWEEN, NO OPEN HAT" }, { "THE KEY'S THIRD IN EIGHTHS, A STEP DOWN AND BACK", "SILENT" } },
                { "OCTAVE STRINGS ROCKING ROOT AND FIFTH, A LOW DIP EVERY THIRD", { "CHORD RUNG TWICE A BAR", "OUT" }, { "ROOT HELD EACH HALF BAR", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "STRINGS ROCKING ROOT AND FIFTH IN TRIPLETS", "HELD PADS" }, { "TRIPLET BALLAD BEAT, RIDE", "TRIPLET BALLAD BEAT, OPEN HATS" } },
                { "HAT PAIRS, OPEN HATS ON THE ANDS, NO KICK OR SNARE, RISING ARPEGGIO", { "RINGING ARPEGGIO UP TWO OCTAVES AND BACK", "RINGING ARPEGGIO, UP ONE BAR, DOWN THE NEXT" }, { "A ROOT A BAR FROM HALFWAY", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "HELD PADS", "SILENT" }, { "HAT PAIRS, OPEN ON THE ANDS, NO KICK OR SNARE", "HAT PAIRS ONLY" } },
                // (0.304.0) Round fourteen's intros and outros (the owner's 29 songs; shapes only, our names).
                { "HATS ALONE, A BASS FIGURE EVERY TWO BARS, FOURTHS STABS JOIN", { "OUT", "A LOW CHORD HELD FROM HALFWAY" }, { "A HIGH THREE-NOTE FIGURE, THEN THE LOW ROOT HELD", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "STACKED FOURTHS STABS IN A TWO-BAR RHYTHM", "STACKED FOURTHS HELD" }, { "HATS ALONE, A BEAT SHAPE FROM HALFWAY", "HATS ON ONE AND THREE ONLY" } },
                { "UNISON GROUPS OF TWO, THREE, THREE, FOUR", { "UNISON GROUPS OF 2, 3, 3, 4, A HALF STEP AT THE END", "UNISON GROUPS OF 2, 3, 3, 4 ON THE ROOT" }, { "THE UNISON GROUPS", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "KICK, SNARE AND FLOOR TOM ON THE GROUPS, THEN KICK SIXTEENTHS", "KICK AND CRASH ON THE GROUPS" } },
                { "HIGH HALF-STEP EIGHTHS ALONE", { "HIGH HALF-STEP EIGHTHS, THE BAND UNDER FROM HALFWAY", "HIGH HALF-STEP EIGHTHS ALONE ALL THROUGH" }, { "OUT, THEN THE ROOT FROM HALFWAY", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "OUT, THEN A BACKBEAT FROM HALFWAY", "OUT, THEN KICK EIGHTHS FROM HALFWAY" } },
                { "DOTTED CRASHES TWO BARS, KICK AND SNARE EIGHTHS TWO BARS", { "CLIPPED AND HELD EIGHTHS, A FOUR-BAR RIFF", "CLIPPED EIGHTHS ON THE ROOT" }, { "THE CLIPPED RIFF'S ROOTS", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "DOTTED CRASHES, THEN KICK AND SNARE TOGETHER IN EIGHTHS", "DOTTED CRASHES ALL THROUGH" } },
                { "MUTED DYAD EIGHTHS ALONE, THEN THE KIT AND OFF-BEAT SYNTH", { "MUTED DYAD EIGHTHS", "MUTED DYAD EIGHTHS, A SECOND GUITAR ON THE ROOT" }, { "OUT, THEN HELD PUSHES FROM HALFWAY", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "OFF-BEAT SYNTH ROOT FROM HALFWAY", "SILENT" }, { "OUT, THEN FOUR ON THE FLOOR WITH A CLAP ON FOUR", "OUT, THEN A PLAIN BEAT FROM HALFWAY" } },
                { "THE CALL-AND-ANSWER RIFF STRETCHED TO DOTTED EIGHTHS", { "THE THREE HITS AND TRIPLES STRETCHED BY HALF", "STRETCHED HITS ON THE ROOT ONLY" }, { "THE STRETCHED HITS", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "KICK ON THE STRETCHED HITS, A CRASH EVERY SIX SIXTEENTHS", "KICK ON THE STRETCHED HITS, RIDE" } },
                { "THE KIT IN UNISON WITH A SPARSE RIFF", { "SPARSE SYNCOPATED CHORDS, THE LAST A HALF STEP UP", "SPARSE SYNCOPATED CHORDS ON THE ROOT" }, { "THE SPARSE HITS", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "KICK, SNARE AND FLOOR TOM ON EVERY HIT ONLY", "KICK AND FLOOR TOM ON EVERY HIT" } },
                // (0.289.0) Round thirteen's verses, part two.
                { "A BUSY BAR, THEN TWO CHORDS AND A HIGH ANSWER", { "BUSY MUTED BAR, TWO RUNG CHORDS, EIGHTHS EVERY THIRD PAIR", "BUSY MUTED BAR, TWO RUNG CHORDS" }, { "BUSY BAR'S ROOTS, THEN ONE HELD ROOT", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "BUSY KICK BAR, THEN A BACKBEAT BAR", "BUSY KICK BAR, THEN A HALF-TIME BAR" }, { "HIGH ROOT OR FLAT SEVEN ON THREE AND FOUR", "SILENT" } },
                { "LOW CHORD, A STEP UNDER, HIGH TRIAD PAIRS", { "LOW-HIGH SPLIT FIGURE", "LOW-HIGH SPLIT FIGURE, THE LOW HALF ONLY" }, { "THE SPLIT FIGURE'S RHYTHM, A STEP UNDER ON TWO-AND", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "DISCO KICK, OPEN EIGHTHS, A TOM TAG EVERY FOURTH", "DISCO KICK, CLOSED EIGHTHS" } },
                { "OFF-BEAT HAMMER FIGURE, ONE SHAPE ALL THROUGH", { "OFF-BEAT THREE-NOTE FIGURE ON THE KEY", "OFF-BEAT FIGURE, NO TURN" }, { "ROOT RIFF WITH A THREE-NOTE RUN TO THE NEXT", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "CLUSTERED HATS, KICK ON THE A OF ONE", "KICK ON THE A OF ONE, RIDE EIGHTHS" }, {}, { "LOW ROOT AND A FIXED HIGH NOTE STRUMMED" } },
                { "STABS ON ONE, TWO-AND, THREE-AND AND FOUR", { "PUSHED STABS UNDER CRASH QUARTERS", "PUSHED STABS, THE SAME EVERY BAR" }, { "ROOTS ON THE PUSHED STABS", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "KICK ON ONE, ONE-AND, TWO-AND AND THREE-AND, CRASH QUARTERS", "KICK ON ONE, ONE-AND, TWO-AND AND THREE-AND, RIDE QUARTERS" }, { "CREEPING HALF-STEP LINE OVER THE STABS", "SILENT" } },
                { "BASS RUN FROM ONE-E, KICK OFF THE ONE", { "HIGH FOURTHS IN QUARTERS", "HIGH FOURTHS ON ONE AND THREE" }, { "EIGHT SIXTEENTHS FROM ONE-E", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "NO KICK ON ONE, GHOSTS ON TWO-A AND FOUR-A", "NO KICK ON ONE, RIDE EIGHTHS" } },
                { "CHORD ON ONE, ANSWERS IN THE GAPS", { "SPARSE CHORD PLAN, EIGHTHS IN THE SECOND HALF", "SPARSE CHORD PLAN ALL THROUGH" }, { "ROOTS ON THE SPARSE CHORDS", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "HALF-TIME SNARE, KICK WITH THE CHORDS", "HALF-TIME SNARE, KICK ON ONE AND THREE-AND" }, { "LOW FOURTH DYADS ON TWO AND THREE", "SILENT" } },
                { "BASS ALONE: A ROOT, THEN CLIMBING PAIRS", { "OUT", "ONE RUNG CHORD TO OPEN, THEN OUT" }, { "HELD ROOT BAR, THEN CLIMBING PAIRS", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "LINEAR FUNK SNARES, OPEN HAT EIGHTHS", "LINEAR FUNK SNARES, CLOSED HAT SIXTEENTHS" } },
                { "TRIPLET STRUM, A BARE HALF BAR EVERY OTHER BAR", { "TRIPLET STRUM, A HELD CHORD ON THE BARE HALF", "TRIPLET STRUM, NO BARE HALF" }, { "ROOT ON THE DOTTED BEATS, MUTED GHOSTS BEFORE", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "RIM AND KICK ON THE DOTTED BEATS", "KICK ON THE DOTTED BEATS, RIDE TRIPLETS" } },
                { "BASS BURST ON ONE, THEN DOTTED HITS", { "TWO HELD HITS A BAR, A GRACE AFTER ONE EVERY OTHER BAR", "TWO HELD HITS A BAR" }, { "FOUR ON ONE, THEN HITS THREE APART", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "ORGAN CHORDS IN A BUSY FIGURE", "HELD PADS", "SILENT" }, { "BACKBEAT UNDER THE BASS BURSTS", "BACKBEAT UNDER THE BASS BURSTS, RIDE EIGHTHS" } },
                { "RIFF BAR, THEN ROOT SIXTEENTHS", { "STEPPING-DOWN RIFF BAR, THEN MUTED ROOT SIXTEENTHS", "STEPPING-DOWN RIFF BAR, THEN TWO HITS" }, { "THE RIFF BAR, THEN TWO HITS", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "KICK WITH THE RIFF BAR, RIDE BELL QUARTERS", "KICK WITH THE RIFF BAR, CLOSED HAT EIGHTHS" } },
                { "PAIRED HITS ON EACH BEAT, OPEN HAT ON TWO", { "PAIRS ON THE BEATS IN UNISON", "PAIRS ON THE BEATS, ALL ON THE ROOT" }, { "THE PAIRS WITH THE GUITAR", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "KICK PAIRS, OPEN HAT ON TWO AND TWO-AND", "KICK PAIRS, CLOSED HAT EIGHTHS" } },
                { "TWO NOTES, A CLIMB EVERY FOURTH BAR", { "ROOT AND SECOND, SIX EIGHTHS UP EVERY FOURTH BAR", "ROOT AND SECOND, NO CLIMB" }, { "ROOT AND SECOND AN OCTAVE UNDER, THE CLIMB TOO", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "HALF TIME, OPEN-HAT QUARTERS", "HALF TIME, RIDE QUARTERS, NO RUNS" } },
                { "PAIRED RIFF, A HAT RUN WITH A HOLE", { "PAIRS AND A GAP, HIGH STABS EVERY OTHER BAR", "PAIRS AND A GAP" }, { "PAIRS AND A GAP ON THE ROOT AND THE STEPS", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "HAT RUN WITH A HOLE, OPEN HATS LATER", "HAT RUN WITH A HOLE, THE SAME ALL THROUGH" } },
                { "TWO HITS, A BAR OF SPACE, CLAPS AND SHAKER", { "TWO LOW HITS, SOFT QUARTERS IN THE FOURTH BAR", "TWO LOW HITS" }, { "THE TWO HITS ON THE LOW ROOT", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "ONE HELD NOTE A BAR STEPPING DOWN", "HELD PADS", "SILENT" }, { "CLAPS, SHAKER SIXTEENTHS, A BROKEN KICK", "CLAPS AND A BROKEN KICK, NO SHAKER" } },
                { "PICKED CHORD IN PUSHES, THE BASS IN ITS RHYTHM", { "PICKED CHORD TONES IN A TWO-BAR PUSH", "PICKED CHORD TONES ON THE EIGHTHS" }, { "THE PICKING RHYTHM ON THE ROOT AND FIFTH", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "ONE STRING NOTE ON THE LAST SIXTEENTH", "HELD PADS", "SILENT" }, { "BACKBEAT UNDER THE PICKING", "BACKBEAT UNDER THE PICKING, RIDE" } },
                { "TOMS AND BASS IN ONE FIGURE, A LOOSE STRUM", { "LOOSE STRUM WITH FLURRIES, PICKED FRAGMENTS", "LOOSE STRUM WITH FLURRIES" }, { "THE TOM FIGURE, POPPING ROOT AND OCTAVE", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "FLOOR TOMS IN THE BASS'S FIGURE, PEDAL HAT LATER", "FLOOR TOMS IN THE BASS'S FIGURE" } },
                { "TWO HITS AND A PICKUP OVER A DOUBLE-TIME BREAKBEAT", { "TWO HITS AND THE NEXT CHORD ON FOUR-AND", "TWO HITS, NO PICKUP" }, { "TWO HITS AND A PICKUP ON THE ROOTS", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "DOUBLE-TIME BREAKBEAT, A SNARE RUN IN BAR EIGHT", "DOUBLE-TIME BREAKBEAT, RIDE EIGHTHS" } },
                { "RIFF PAIR, CHROMATIC SLIDE-DOWN ANSWERS", { "LOW RIFF, THEN HALF-STEP SLIDES DOWN", "LOW RIFF ALL FOUR BARS" }, { "OCTAVE DOWN TO THE FLAT SEVEN", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "KICK EIGHTHS THAT STOP FOR THE SLIDES, OPEN HAT PAIRS", "KICK EIGHTHS ALL THROUGH, CRASHING BACKBEAT" } },
                { "GRACE INTO THE ROOT, THE BACK HALF EMPTY", { "OUT", "A ROOT AND FIFTH RUNG EACH BAR, SOFT" }, { "ROOT ON ONE, THE FLAT SEVEN UNDER ON THREE", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "SOFT KICK AND SIDESTICK", "SHAKER EIGHTHS AND A SOFT KICK" }, {}, { "GRACE, DYAD, FLAT SEVEN UNDER, A FULL FOURTH BAR", "GRACE, DYAD, FLAT SEVEN UNDER" } },
                { "ROOT, ROOT, TWO, FLAT THREE, KICK ON TWO-A", { "CLIMBING EIGHTH CHUG", "THE CLIMB ONCE, THEN THE ROOT HELD" }, { "THE CLIMB IN UNISON", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "KICK ON TWO-A, OPEN HAT WITH THE SNARE", "KICK ON TWO-A, CLOSED HAT EIGHTHS" } },
                { "OCTAVES ON ONE AND TWO, A LATE PAIR NEXT BAR", { "OCTAVE HITS AND A LATE PAIR", "CLEAN OCTAVE PEDAL, INNER HALF STEPS" }, { "ROOT ON ONE AND TWO ONLY", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "KICK ON ONE, SNARE ON THREE, OPEN HAT ON TWO AND FOUR", "KICK ON ONE, SNARE ON THREE, RIDE QUARTERS" } },
                { "BASS ON TWO AND FOUR, PIANO TOP NOTES MOVING", { "OUT", "SOFT CHORD ON ONE" }, { "TWO AND FOUR, FALLING HALF STEPS", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "PIANO CHORD ON ONE, TOP NOTE ON TWO-AND", "SLOW STRING LINE BY STEPS", "SILENT" }, { "BROKEN HIP-HOP KICK, RIDE EIGHTHS", "BROKEN HIP-HOP KICK, CLOSED HATS" } },
                { "AND-A STRUM OVER FOUR ON THE FLOOR, ORGAN SMEARS", { "AND-A STRUM", "AND-A STRUM, EVERY BAR THE SAME" }, { "ROOT EIGHTHS", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "ORGAN HELD, A SMEAR INTO A WALK DOWN", "ORGAN CHORDS HELD", "SILENT" }, { "FOUR ON THE FLOOR, SNARE PICKUPS ON FOUR", "FOUR ON THE FLOOR, BACKBEAT, NO PICKUPS" } },
                { "EIGHTH PAIRS, A HOLE ON THREE, PUSHED OVER", { "NOTE PAIRS AROUND THE ROOT, PUSHED OVER", "NOTE PAIRS, THE HOLE FILLED" }, { "THE PAIRS AN OCTAVE DOWN", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "CRASH QUARTERS, ONE TAKEN BY THE PUSH", "RIDE QUARTERS, ONE TAKEN BY THE PUSH" } },
                { "SYNCOPATED RIFF, BELL SIXTEENTHS, HALF-BAR FILL EVERY SECOND BAR", { "SYNCOPATED ROOT AND FLAT-SEVEN RIFF", "SYNCOPATED RIFF ON THE ROOT ALONE" }, { "ROOT, FIFTH, FLAT SEVEN, OCTAVE SYNCOPATED", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "RIDE BELL SIXTEENTHS, HALF-BAR FILL", "RIDE BELL EIGHTHS, HALF-BAR FILL" } },
                { "PICKED SIXTEENTHS, A SOFT PASSING BASS NOTE INTO EACH CHANGE", { "OUT", "A CLEAN DYAD ON EACH HALF BAR" }, { "HALF-BAR ROOTS WALKING IN", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "SOFT KICK AND SIDESTICK", "SHAKER EIGHTHS AND A SOFT KICK" }, {}, { "ARPEGGIO WITH A WALKING LAST NOTE", "ARPEGGIO WITH A WALKING LAST NOTE, A SECOND GUITAR'S PAIR" } },
                // (0.288.0) Round thirteen's verses, part one.
                { "THREE LATE CHORDS, A RUNG NOTE ANSWERS", { "LATE THREE-CHORD CALL, A RUNG FIFTH ANSWERS", "LATE THREE-CHORD CALL IN EVERY BAR" }, { "WALKS THE LATE CALL", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "KICK WITH THE LATE CALL, HAT PAIRS, NO SNARE", "KICK WITH THE LATE CALL, PEDAL HAT EIGHTHS" } },
                { "SIDESTICK ON THREE AND THREE-A, FIFTH-UNDER DYADS", { "FIFTH-UNDER DYAD STABS, A TURN EVERY FOURTH BAR", "FIFTH-UNDER DYAD STABS, NO TURN" }, { "ROOT ON ONE AND TWO, A PUSH ON FOUR-AND", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "SIDESTICK ON THREE AND THREE-A, OPEN HAT BEATS", "SIDESTICK ON THREE AND THREE-A, RIDE BEATS" } },
                { "BASS AND KICK COME IN ON THE AND OF ONE", { "LOW SIXTEENTH LINE WITH THE THIRD AND HALF STEPS", "LOW SIXTEENTH LINE ON THE ROOT ALONE" }, { "LATE FIGURE FROM ONE-AND", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "SHAKER SIXTEENTHS, KICK FROM ONE-AND", "CABASA SIXTEENTHS, KICK FROM ONE-AND, QUARTER HATS" } },
                { "TRITONE STABS OVER A SIXTEENTH ROOT", { "TRITONE DYAD AND ROOT CHORD IN TURN, A TREMOLO LATER", "TRITONE DYAD AND ROOT CHORD IN TURN" }, { "SIXTEENTH ROOT THAT RESTS ON FOUR", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "FLOOR TOM WITH THE KICK, TAMBOURINE ON THREE-E AND THREE-AND", "KICK ON ONE AND TWO-AND, HIGH TOM AND RIDE ON THE BACKBEAT" } },
                { "OCTAVES ON THE BACKBEAT, KICK ON THE ANDS", { "LOW ROOT EIGHTHS, THE OCTAVE ON TWO AND FOUR", "LOW ROOT EIGHTHS, A HIGH FIFTH STAB IN THE SECOND BAR" }, { "ROOT HELD, A HALF STEP UNDER ON THE ANDS", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "KICK ON EVERY AND, CLOSED HAT EIGHTHS", "KICK ON EVERY AND, RIDE EIGHTHS" } },
                { "ROOT AND A STEP ON EVERY BEAT", { "ROOT, STEP, STEP, REST", "ROOT, WHOLE STEP, WHOLE STEP, REST" }, { "CELL BAR, THEN A SYNCOPATED BAR", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "SPARSE KICK UNDER PEDAL HAT EIGHTHS", "SPARSE KICK UNDER CLOSED HAT EIGHTHS" } },
                { "OCTAVE PULSE, DOTTED PICKING ABOVE", { "DOTTED SINGLE CHORD TONES, OCTAVE LEAPS", "DOTTED ROOTS AND FIFTHS, LOW" }, { "TWO ROOTS A BAR, THE NEXT ON TWO-A", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "TONIC OCTAVE EIGHTHS, ACCENTS ON TWO AND FOUR", "TONIC OCTAVES, A FIFTH ROCKING OVER", "SILENT" }, { "KICK ONE, ONE-AND, TWO-AND, THREE-AND, BROKEN HATS", "KICK ONE, ONE-AND, TWO-AND, THREE-AND, RIDE EIGHTHS" } },
                { "BASS GROOVE, GUITAR PINGS IN TURN", { "LOW FLAT SEVEN, THEN A HIGH ROOT, BARS IN TURN", "A HIGH ROOT ON FOUR EVERY OTHER BAR" }, { "ROOT GROOVE, THE FLAT SEVEN UNDER", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "CHINA ON ONE, TWO AND FOUR, A SNARE ROLL TO END", "CHINA ON ONE, CLOSED HAT EIGHTHS" } },
                { "BELL BURSTS AFTER ONE, A HIGH TRITONE SEESAW", { "HIGH ROOT AND FLAT FIVE IN TURN, BARS FIVE AND SEVEN", "HIGH ROOT AND FLAT FIVE EVERY OTHER BAR" }, { "ROOT WITH CHROMATIC NEIGHBOURS", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "RIDE BELL IN THREES AFTER ONE", "RIDE BELL EIGHTHS AFTER ONE" } },
                { "LOW CHORD HELD, SOFT HIGH SHAPE WITH A MOVING TOP", { "LOW CHORD ON ONE, A PICKUP ON FOUR", "LOW CHORD ON ONE, HELD" }, { "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "SOFT HAND PERCUSSION, LOW MID HIGH HIGH", "SOFT HAND PERCUSSION ON THE EIGHTHS" }, { "SOFT HIGH SHAPE, THE TOP MOVES LATE", "SOFT HIGH SHAPE ON ONE AND THREE" } },
                { "CHORDS A SIXTEENTH AHEAD OF THREE AND ONE", { "OPEN FIFTHS ON THE PUSHES", "OUT" }, { "LOCKED TO THE KICK AHEAD OF THE BEATS", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "BRASSY CHORDS PUSHED A SIXTEENTH", "PAD TRIADS PUSHED A SIXTEENTH", "SILENT" }, { "PEDAL-HAT SIXTEENTHS, CONGAS AND COWBELL, NO BACKBEAT", "PEDAL-HAT SIXTEENTHS, KICK WITH THE BASS, NO BACKBEAT" } },
                { "RUNG TRIADS OVER A NEIGHBOUR-NOTE BASS GROOVE", { "RUNG TRIADS, ONE HELD, ONE STRUCK", "RUNG TRIADS HELD A BAR" }, { "NEIGHBOUR-NOTE GROOVE ON THE LOW ROOT", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "SNARE ON TWO, THREE-E AND FOUR", "SNARE ON TWO, THREE-E AND FOUR, CLOSED HATS" } },
                { "WAH STABS OVER MUTED SCRATCHES", { "TWO-NOTE STABS AND DEAD-STRING SCRATCHES", "TWO-NOTE STABS ALONE" }, { "LOW TWO-BAR GROOVE WITH THE FLAT SEVEN", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "BACKBEAT, THE KICK ON THE BASS'S HITS", "BACKBEAT, THE KICK ON THE BASS'S HITS, SIXTEENTH HATS" } },
                { "UNISON OFF-BEATS OVER A FRONT-LOADED KICK", { "LOW OFF-BEATS, A RUN UP THE ANDS", "LOW OFF-BEATS ONLY" }, { "DOUBLES THE GUITAR", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "FRONT-LOADED KICK, A GHOST AFTER ONE", "FRONT-LOADED KICK, CLOSED HAT EIGHTHS" } },
                { "A CHORD BAR, THEN THE LOW STRING ANSWERS", { "PICKED CHORD BAR, A LOW ROOT ANSWER", "PICKED CHORD BAR, A LOW ROOT ANSWER, A SECOND GUITAR STABS" }, { "ROOT AND OCTAVE EIGHTHS, A STEP UP AT THE END", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "BACKBEAT, CLOSED EIGHTHS, THEN OPEN QUARTERS", "KICK ONE AND THREE, CLOSED EIGHTHS, A PUSH IN BAR SIX" } },
                { "THE CRASH WALKS TO THREE AND FOUR", { "SIXTEENTH RIFF BAR, THEN A STOP AND A RUNG CHORD", "POWER CHORD BAR, THEN A STOP AND A RUNG CHORD" }, { "DOUBLES THE GUITAR", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "CRASH ON ONE, THEN CRASHES ON THREE AND FOUR", "CRASH ON ONE, THEN A CRASH ON THREE" } },
                { "HIGH STABS OVER A SECOND-HALF CHUG", { "HIGH OCTAVE STABS OVER A LOW SECOND-HALF CHUG", "LOW SECOND-HALF CHUG ALONE" }, { "ROOT AND A RUN ON TWO", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "KICK PUSHES INTO THREE, HAT EIGHTHS", "KICK PUSHES INTO THREE, RIDE QUARTERS" } },
                { "3+3 RIFF WITH CRASHES ON ONE AND TWO-AND", { "3+3 POWER CHORDS, A MUTED TAIL", "3+3 POWER CHORDS, NO TAIL" }, { "ROOTS ON THE 3+3, A REST ON ONE", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "CRASHES ON ONE AND TWO-AND, RIDE BETWEEN", "KICK ON THE 3+3, A CRASH ON ONE" }, { "TWO-BAR HIGH CALL, A THIRD GUITAR ANSWERS", "TWO-BAR HIGH CALL ALONE" } },
                { "OPEN-STRING EIGHTHS, A SECOND GUITAR IN THREES AND A GAP", { "DRONE EIGHTHS, A SECOND GUITAR IN THREES", "DRONE EIGHTHS OVER THE OPEN LOW STRING" }, { "PAIRS ON ONE AND THREE", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "KICK ON ONE-AND AND THREE-AND TOO, HAT EIGHTHS", "KICK ON ONE-AND AND THREE-AND TOO, RIDE" } },
                { "SHELL CHORDS ROCKING A HALF STEP, BASS LATE AND ON THE ANDS", { "SHELL EIGHTHS, A HALF STEP DOWN EVERY OTHER BAR", "SHELL EIGHTHS ON THE CHORD" }, { "LATE ON THREE, THEN ON THE ANDS", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "LIGHT BACKBEAT UNDER THE SHELLS" }, { "LATE SINGLE NOTES AND PAIRS", "SILENT" } },
                { "GALLOP CHORDS, HOME BAR BETWEEN", { "LOW GALLOP POWER CHORDS, A HOME BAR BETWEEN", "LOW GALLOP POWER CHORDS ON EACH CHORD" }, { "DOTTED SEQUENCER CELL EVERY HALF BAR", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SYNTH EIGHTHS, CHORD TONES, THE HOME ROOT ALONE", "SILENT" }, { "FOUR ON THE FLOOR, OPEN HAT GALLOPS", "FOUR ON THE FLOOR, CLOSED HAT GALLOPS" } },
                { "THREE HITS, A HOLD, THREE ANSWER", { "STOP-TIME HITS, A FOURTH UP AND A STEP UNDER", "STOP-TIME HITS ON THE CHORD" }, { "HELD ROOT UNDER EVERY HIT", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "KICK AND CRASH ON THE STOP-TIME HITS", "KICK ON THE STOP-TIME HITS, CLOSED QUARTERS" } },
                { "STEEL SIXTEENTHS WITH A BREATH AFTER ONE AND THREE", { "OUT", "ROOT AND FIFTH HELD UNDER THE STRUM" }, { "SIXTEENTH-PUSHED ROOTS, FIFTH AND OCTAVE INSIDE", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "PIANO CHORD ON ONE, HELD THE BAR", "SILENT" }, { "KICK ONE, TWO-A, THREE, TAMBOURINE ON THE BACKBEAT", "KICK ONE, TWO-A, THREE, SIDESTICK BACKBEAT" }, {}, { "BROKEN SIXTEENTH STRUM, THE LAST BAR OF EIGHT THINNED", "BROKEN SIXTEENTH STRUM, EVERY FOURTH BAR THINNED" } },
                { "EIGHTHS THAT LEAVE OUT ONE AND THREE", { "EIGHTHS AFTER THE DOWNBEAT, A NEW CHORD IN BARS SEVEN AND EIGHT", "EIGHTHS AFTER THE DOWNBEAT ON THE ROOT" }, { "ROOT ON ONE, THREE AND FOUR-AND", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "HIGH STAB ANSWER ON THE EVEN BARS", "SILENT" }, { "NO HATS, TOM RUNS IN BARS SEVEN AND EIGHT", "NO HATS, A LOW TOM ON FOUR-AND" } },
                { "PAIRS ON THE DOTTED GRID, FOOT ON THE EIGHTHS", { "OUT", "POWER CHORDS ON THE DOTTED GRID" }, { "DOTTED ROOTS", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "DOTTED PAIRS INTO A RUN", "DOTTED PAIRS ALONE", "SILENT" }, { "FOOT ON THE EIGHTHS, HAND BETWEEN", "FOOT ON THE EIGHTHS, RIDE ON THE BEATS" }, { "THREE-NOTE PICKUP INTO EACH BAR", "SILENT" } },
                { "A PAIR ON ONE, A DIFFERENT TAIL EACH BAR", { "PAIR AND TAIL, THE NEXT CHORD SNEAKED IN ON FOUR", "PAIR AND TAIL" }, { "THE ROOT WITH THE PAIR AND TAIL", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "KICK WITH THE PAIR AND TAIL, HAT EIGHTHS", "KICK WITH THE PAIR AND TAIL, RIDE QUARTERS" } },
                { "FIVE AND A BREATH, IN TRIPLETS", { "FIVE TRIPLETS AND A BREATH, ROOT AND OCTAVE", "FIVE TRIPLETS AND A BREATH ON THE ROOT" }, { "FIVE TRIPLETS AND A BREATH ON THE LOW ROOT", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "KICK AND SNARE ON THE MIDDLE TRIPLET", "KICK ON THE BEATS, SNARE ON THE MIDDLE TRIPLET" } },
                // (0.250.0) Round eleven's verses, part one.
                { "THREE SNARES AFTER A LONE KICK", { "OUT", "ONE MUTED ROOT ON ONE" }, { "ROOT HELD, THREE SIXTEENTHS INTO THE NEXT", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "MINOR THIRD ROCKING ON EACH BEAT AND ITS A", "HELD PADS" }, { "LONE KICK, SNARES ON TWO, THREE AND FOUR", "LONE KICK, HATS ON TWO AND FOUR" }, {} },
                { "PICKED SEVENTHS OVER A FALLING LINE", { "OUT", "A HIGH NOTE HELD EVERY FOUR BARS" }, { "THE FALLING LINE", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "SPLIT HATS AND RIDE, A SNARE PICKUP EVERY EIGHT", "SIDESTICK BALLAD, RIDE ON THE ANDS" }, {}, { "PICKED CHORD TONES OVER THE FALLING BASS" } },
                { "ONE KEY NOTE IN 3+3+2, A STEP LOWER EACH BAR", { "OUT", "A SOFT CHORD ON ONE EVERY TWO BARS" }, { "ROOTS IN 3+3+2 WITH A PASSING NOTE", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "ONE NOTE IN 3+3+2, A STEP LOWER EACH BAR", "HELD PADS" }, { "SIXTEENTH HATS WITH GAPS, OPEN ON THREE-AND AND FOUR-AND", "PLAIN BACKBEAT, CLOSED SIXTEENTHS" }, {} },
                { "LOW OCTAVE EIGHTHS UNDER A SHAKER", { "ROOT AND OCTAVE EIGHTHS, A CLIMB EVERY OTHER BAR", "OCTAVE EIGHTHS, A SECOND ON THE FLAT SEVEN" }, { "ROOTS HELD", "ROOT EIGHTHS", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "SHAKER SIXTEENTHS, KICK ONE AND THREE", "SHAKER EIGHTHS, OPEN HAT ON FOUR-AND" }, {} },
                { "SIX-BEAT RIFF ACROSS THE BAR", { "SIX-BEAT POWER-CHORD RIFF", "SIX-BEAT RIFF ON SINGLE NOTES" }, { "DOUBLES THE GUITAR", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "CRASH QUARTERS, KICK WITH THE RIFF'S PHRASE", "THE SNARE EVERY SIX SIXTEENTHS" }, {} },
                { "FIFTH AND FOURTH ROCKING OVER THE PEDAL", { "PEDAL UNDER FIFTH AND FOURTH DYADS, A HALF STEP UP AT THE END", "PEDAL AND FIFTH DYADS ONLY" }, { "ROOT ON THE RIFF'S HITS, THE HALF STEP TOO", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "KICK ON THE RIFF, CRASH QUARTERS", "KICK ON THE RIFF, CLOSED EIGHTHS" }, {} },
                { "FOUR ON, TWO OFF, UNISON SIXTEENTHS", { "SIXTEENTH GROUPS OF FOUR, TWO OFF", "GROUPS OF FOUR ON THE ROOT ONLY" }, { "DOUBLES THE GUITAR", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "KICK WITH THE GROUPS, SNARE AND CRASH ON THE ANDS IN BAR FOUR", "KICK WITH THE GROUPS, BACKBEAT" }, {} },
                { "MUTED EIGHTHS, STRUMS WITH AN OPEN-STRING TAIL", { "SOFT MUTED POWER-CHORD EIGHTHS", "OUT" }, { "ROOT ON ONE HELD, THEN THREE AND FOUR", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "HALF-NOTE CHORDS", "SILENT" }, { "HALF TIME: KICK ONE, TWO AND FOUR, SNARE ON THREE", "HALF TIME, RIDE QUARTERS" }, {}, { "THREE STRUMS, OPEN STRINGS ON FOUR AND FOUR-AND" } },
                { "CHROMATIC BASS CLIMB, KICK EVERY OTHER BAR", { "OUT", "ONE DYAD HELD FROM HALFWAY" }, { "SIXTEENTHS CLIMBING BY HALF STEPS OVER TWO BARS", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "LOW SYNTH ON THE BASS'S NOTES", "SILENT" }, { "KICK EVERY OTHER BAR, BACKBEAT, QUARTER HATS", "KICK EVERY OTHER BAR, RIDE EIGHTHS" }, {} },
                { "STABS, THEN A PICKED RUN IN THE SAME BAR", { "STABS, THEN A PICKED RUN", "STABS AND RUN, A SECOND GUITAR AN OCTAVE UP" }, { "ROOT ON THE STABS, OUT FOR THE RUN", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "KICK WITH THE STABS, BACKBEAT, HAT EIGHTHS", "KICK WITH THE STABS, RIDE EIGHTHS" }, {} },
                { "TWO TOMS FOR THE BACKBEAT, ROCKING TOP", { "TOP NOTE ROCKING A HALF STEP, A HIGH NOTE ON TWO AND FOUR", "TOP NOTE ROCKING A HALF STEP" }, { "ROOT EIGHTHS", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "HELD PADS", "SILENT" }, { "TWO TOMS ON TWO AND FOUR, NO SNARE OR CYMBALS", "TWO TOMS ON TWO AND FOUR, SHAKER EIGHTHS" }, {} },
                { "TWO KICKS UNDER RINGING DYADS AND SHAKER", { "RINGING SUS DYADS ON THE EIGHTHS", "RINGING SUS DYADS, A PICKED BAR EVERY OTHER" }, { "TWO NOTES WITH THE KICK", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "KICK ON ONE-AND AND TWO, SHAKER EIGHTHS", "KICK ON ONE-AND AND TWO, SHAKER AND HAT EIGHTHS" }, {} },
                { "3+3 GROUPS, BEAT FOUR LEFT OPEN", { "OUT", "A HIGH NOTE HELD A BAR" }, { "ROOTS ON ONE AND TWO-AND", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "ONE HIGH BELL NOTE A BAR", "SILENT" }, { "3+3 GROUPS, AN OPEN HAT ON FOUR", "THE KICK'S GROUPS ONLY" }, {}, { "ROOT, ROOT, FIFTH TWICE, RINGING OVER FOUR" } },
                { "STICK LOOP, BASS ROOT PAIRS", { "OUT", "A HIGH CHORD TONE EVERY FOUR BARS" }, { "ROOT AND OCTAVE ON ONE AND ONE-AND, A WALK EVERY OTHER BAR", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SOFT PAD, A HIGH FLOURISH EVERY OTHER BAR", "HELD PADS" }, { "STICK LOOP AND CABASA, NO KIT", "STICK LOOP, KICK ON ONE" }, {} },
                { "CHORD ON ONE, THE NEXT PUSHED ON FOUR, DOTTED LINE OVER", { "CHORD ON ONE, THE NEXT PUSHED ON FOUR", "CHORD ON ONE, A CLUSTER COLOUR, THE NEXT ON FOUR" }, { "ROOTS ON ONE AND ON THE PUSH", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "FOUR NOTES ON DOTTED EIGHTHS", "SILENT" }, { "OUT, THEN KICK ONE, ONE-A, TWO-A AND THREE-A", "SPARSE HATS AND BACKBEAT, OPEN HAT ON FOUR-AND" }, {} },
                { "BASS GROOVE, GUITAR ONLY ON THE PICKUPS", { "THREE MUTED PICKUPS EVERY OTHER BAR", "OUT" }, { "TWO-BAR GROOVE, HELD NOTES ON ONE AND TWO-AND", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "KICK ONE AND THREE-AND, BUSY HATS", "KICK ONE AND THREE-AND, RIDE" }, {} },
                { "PIANO EIGHTHS AND PIZZICATO OCTAVES, NO BACKBEAT", { "OUT", "PICKED TRIADS A BAR" }, { "TWO NOTES A BAR", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "PIANO CHORDS ON THE BEATS, THE ROOT ON THE ANDS", "PIZZICATO OCTAVES BOUNCING" }, { "HAT EIGHTHS, RIDE BELL ON THREE-AND, NO KICK OR SNARE", "HAT EIGHTHS ONLY" }, {} },
                // (0.240.0) Round ten's verses.
                { "PIANO BALLAD VERSE", { "A CLEAN DYAD EVERY OTHER BAR", "OUT" }, { "OUT, THEN ROOTS FROM HALFWAY", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "PIANO BROKEN TRIAD EIGHTHS", "PIANO BROKEN TRIAD, CHORD ON THE LAST EIGHTH" }, { "OUT, THEN A KICK ON ONE FROM HALFWAY", "SOFT SNARE TEXTURE, KICK FROM HALFWAY" }, {} },
                { "POWER-BALLAD VERSE, GUITAR ANSWERS", { "CLEAN ANSWERS IN THE GAPS", "A RUNG CHORD EVERY TWO BARS" }, { "WHOLE NOTES ON THE ROOT", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "PIANO WHOLE-NOTE CHORDS", "PIANO WHOLE NOTES, A PICKUP ON FOUR" }, { "BALLAD KICK AND SIDESTICK", "RIDE QUARTERS, KICK ON ONE" }, {} },
                { "BAND HIT EVERY FOUR BARS UNDER THE PIANO", { "A HIT ON ONE AND ONE-AND EVERY FOUR BARS", "A HIT ON ONE EVERY FOUR BARS, RUNG" }, { "HITS EVERY FOUR BARS WITH THE BAND", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "PIANO DYADS IN EIGHTHS", "PIANO DYADS, STRINGS HELD" }, { "KICK AND CRASH EVERY FOUR BARS", "KICK AND CRASH EVERY FOUR BARS, HATS BETWEEN" }, {} },
                { "LOOP VERSE, BASS CLIMB EVERY BAR", { "RUNG CHORD, MUTED EIGHTHS AFTER", "OUT" }, { "ROOT, THEN A CLIMB TO THE NEXT", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "LOOP: KICK ONE, TWO-AND, THREE", "LOOP: KICK ONE AND THREE, SIXTEENTH HATS" }, {} },
                { "CHORD ON ONE, MUTED EIGHTH PEDAL", { "DYAD ON ONE, THEN MUTED ROOT EIGHTHS", "POWER CHORD ON ONE, THEN MUTED ROOT EIGHTHS" }, { "ROOT HELD, A PICKUP ON FOUR", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "ORGAN STAB ON ONE", "SILENT" }, { "FOUR ON THE FLOOR, RIDE EIGHTHS, SNARE FILL EVERY OTHER BAR", "FOUR ON THE FLOOR, RIDE EIGHTHS" }, {} },
                { "RIFF BAR, HITS BAR", { "SIXTEENTH PEDAL RIFF, THEN CHORD HITS", "PEDAL RIFF, THEN ONE HELD CHORD" }, { "PEDAL EIGHTHS, THEN THE HITS", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "KICK ON THE GROUPS, THEN THE HITS", "BACKBEAT UNDER BOTH" }, {} },
                { "QUIET VERSE: MUTED DYADS, NO SNARE", { "MUTED DYADS ON ONE, ONE-AND AND THE BACK HALF", "ONE CLEAN CHORD RUNG A BAR" }, { "ONE, ONE-AND, TWO-AND, THREE, THREE-AND, FOUR-AND", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "NO SNARE: KICK AND HATS, TOMS EVERY FOURTH BAR", "NO SNARE: HATS AND PEDAL HAT" }, {} },
                { "BASS AND STRINGS STABS IN TURN UNDER PIANO EIGHTHS", { "OUT", "A SOFT HIGH FIFTH EACH BAR" }, { "STABS ON ONE AND ONE-AND", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "PIANO EIGHTH TRIADS, STRINGS ANSWERING", "PIANO EIGHTH TRIADS" }, { "OUT", "SWELLS ONLY, NO BEAT" }, {} },
                { "PIANO HALF NOTES, BASS STEPPING BY INVERSIONS", { "OUT", "POWER CHORDS ON THE LAST BARS" }, { "HALF NOTES STEPPING BY INVERSIONS", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "PIANO WIDE HALF NOTES", "PIANO HALF NOTES, PADS HELD" }, { "HALF TIME: KICK ON ONE, SNARE ON THREE, QUARTER HATS", "HALF TIME, KICK ON FOUR-AND EVERY OTHER BAR" }, {} },
                { "TOM-GROOVE VERSE, BROKEN POWER CHORDS", { "BROKEN POWER CHORDS IN EIGHTHS", "BROKEN POWER CHORDS, MUTED" }, { "ROOT EIGHTHS UNDER THE TOMS", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "FLOOR TOM GROOVE, NO SNARE OR HATS", "FLOOR TOM GROOVE, SNARE ON FOUR" }, {} },
                { "CHUNK BAR, SINGLE-NOTE ANSWER BAR", { "CHUNKS, THEN A SINGLE-NOTE ANSWER", "CHUNKS, THEN THE ANSWER AN OCTAVE UP" }, { "DOUBLES THE GUITAR", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "KICK WITH THE CHUNKS, BACKBEAT", "RIDE BELL QUARTERS, KICK WITH THE CHUNKS" }, {} },
                { "PEDAL EIGHTHS, A TRIAD PULSE IN THE SECOND HALF", { "ROOT PEDAL EIGHTHS, A HIGH TRIAD FROM HALFWAY", "ROOT PEDAL EIGHTHS" }, { "ROOT EIGHTHS, ACCENTED BEATS", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "TRIAD PULSE FROM HALFWAY", "SILENT" }, { "EIGHTH HATS, KICK ONE AND THREE", "TAMBOURINE AND KICK QUARTERS" }, {} },
                { "FOUR ON THE FLOOR, ONE CHIMING NOTE", { "ONE CHIMING NOTE IN EIGHTHS", "ONE CHIMING NOTE, A SECOND GUITAR OFF THE ONE" }, { "ROOT EIGHTHS UNDER THE CHIME", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "KICK AND HAT QUARTERS, TAMBOURINE, A TOM RUN EVERY FOUR", "KICK QUARTERS, EIGHTH HATS" }, {} },
                // (0.234.0) Round nine's verses.
                { "MACHINE LOOP, BASS RIFF, GUITARS OUT", { "OUT", "A FEEDBACK NOTE HELD" }, { "QUARTER-NOTE RIFF, TWO BARS", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "ONE DRONE NOTE, THEN OUT", "SILENT" }, { "MACHINE LOOP, HOLES FILLED", "MACHINE LOOP, PLAIN SIXTEENTHS" }, {} },
                { "BASS ON THE CHORUS RIFF, FOUR ON THE FLOOR", { "OUT, TRIAD STABS FROM HALFWAY", "A FEEDBACK CHORD, FOUR BARS" }, { "THE RIFF IN EIGHTHS", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "A HIGH SWELL EVERY FOUR BARS" }, { "FLOOR AND SIXTEENTH HATS, NEVER A FILL", "FLOOR AND EIGHTH HATS, NEVER A FILL" }, {} },
                { "HIT ON ONE, PICKUP CHORDS ON FOUR", { "HIT ON ONE, TWO PUSHED CHORDS ON FOUR", "HIT ON ONE, ONE PUSH" }, { "BUSY ROOTS WITH THE KICK", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "ORGAN ON THE HITS", "SILENT" }, { "GLAM STOMP, OPEN HAT EIGHTHS", "GLAM STOMP, CLOSED HATS" }, {} },
                { "SYNTH OCTAVE BURSTS, GUITARS AND HATS OUT", { "OUT", "HIGH NOTE ON TWO AND FOUR" }, { "ROOT AND FLAT SEVEN ROCKING", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "OCTAVE BURSTS ON ONE", "OCTAVE BURSTS ON ONE AND THREE" }, { "KICK AND SNARE, NO HATS", "KICK AND SNARE, RIDE BELL QUARTERS" }, {} },
                { "RIDE ONLY, BOOMS AND NOISE", { "CLEAN LONG CHORD TONES, THEN SHORT EIGHTHS", "OUT" }, { "QUARTER ROOTS", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "LOW BOOMS AND NOISE STABS", "LOW BOOMS ONLY" }, { "RIDE EIGHTHS, PEDAL HAT ON ONE AND THREE", "RIDE EIGHTHS ALONE" }, {} },
                { "BASS AND ORGAN QUARTER RIFF, TWO STABS", { "OUT", "STABS WITH THE SYNTH" }, { "QUARTER RIFF, THE LAST CHANGE PUSHED", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "ORGAN DOUBLES, STABS ON ONE AND TWO", "ORGAN DOUBLES ONLY" }, { "FOUR ON THE FLOOR, NO HATS, CLAPS ON THE STABS", "FOUR ON THE FLOOR, NO HATS" }, {} },
                { "HIGH GUITARS CARRY IT, BASS OUT", { "HIGH CHORDS IN EIGHTHS, TWO GUITARS", "HIGH CHORDS IN EIGHTHS" }, { "OUT", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "SPARSE BAR, BUSY BAR, CLOSED HATS", "STRAIGHT KICK, CLOSED HATS" }, {} },
                { "SYNTH-BASS LOOP UNDER HALF TIME", { "OUT", "SPARSE HELD NOTES" }, { "INTERLOCKING TWO-BAR LOOP", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "STRINGS ONE NOTE PER TWO BARS", "HELD PADS" }, { "HALF-TIME LOOP, QUARTER HATS", "HALF-TIME LOOP, OPEN QUARTERS" }, {} },
                { "BASS AND ONE MUTED CHUG, DRUMS OUT", { "MUTED SIXTEENTHS ROCKING A HALF STEP", "MUTED SIXTEENTHS ON THE ROOT" }, { "ROOTS ON ONE, ONE-AND, THREE", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "OUT", "ONE KICK A BAR" }, {} },
                { "SOFT CHORD BAR, DOTTED OCTAVE PINGS", { "SOFT CHORD, THEN OCTAVE PINGS", "OCTAVE PINGS EVERY BAR" }, { "ROOTS IN THE CHORD BAR", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "SPARSE KICK, GHOSTS, LOUD-SOFT HATS", "SPARSE KICK, PLAIN HATS" }, {} },
                // (0.181.0) Round six's verses.
                { "POWER CHORD PAIRS, MUTED OCTAVES IN THE GAPS", { "CHORD PAIRS, MUTED OCTAVES", "CHORD PAIRS ONLY" }, { "PAIRS UNDER THE CHORDS", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "KICK PAIRS, CRASH ON EVERY KICK", "KICK PAIRS, BACKBEAT ONLY" }, {} },
                { "OCTAVE LINE THROUGH DEAD STRUMS", { "OCTAVES AND DEAD STRUMS", "OCTAVE LINE ALONE" }, { "WALKING DOWN TO THE FIFTH", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "SYNCOPATED KICK, SNARE ANSWERS", "BACKBEAT, CLOSED HATS" }, {} },
                { "BASS HOLDS, LEAD EIGHTHS, SNARE ON THE ONE", { "OUT", "CHORD ON ONE, LET RING" }, { "DYAD HELD, A HALF STEP DOWN", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "HIGH LINE, QUARTERS THEN EIGHTHS", "HELD PADS" }, { "SNARE ON THE ONE", "SNARE ON ONE, PEDAL HAT EIGHTHS" }, {} },
                { "ONE-STAB CALL OVER A SINGLE-NOTE RIFF", { "SINGLE-NOTE RIFF, STAB CALL", "SINGLE-NOTE RIFF ALONE" }, { "ROOT QUARTERS, THEN EIGHTH PAIRS", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "FOUR ON THE FLOOR, CRASH ON BEAT FOUR", "FOUR ON THE FLOOR, BACKBEAT" }, {} },
                { "HIGH STACCATO CHORD EIGHTHS, KICK ON ONE AND THREE", { "HIGH STACCATO TRIADS", "HIGH TRIADS ON THE OFF-BEATS" }, { "OUT", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "STEPWISE LINE", "HELD PADS" }, { "KICK ON ONE AND THREE, NO SNARE", "KICK HALF NOTES, RIDE BACKBEAT" }, {} },
                { "LOW ROOT EVERY THIRD EIGHTH, HALF TIME", { "LOW ROOT EVERY THIRD EIGHTH", "THIRD-EIGHTH CYCLE, POWER CHORDS" }, { "DOUBLES THE GUITAR", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "DOTTED KICK, SNARE ON THREE, PEDAL HAT", "HALF TIME" }, {} },
                { "CLEAN RIFF, HELD BASS, GHOSTED HIP-HOP BEAT", { "CLEAN SIXTEENTH FIGURE", "CLEAN FIGURE, SECOND BAR RUNG" }, { "ROOTS ON ONE AND TWO-AND", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "GHOSTED HIP-HOP BEAT", "HIP-HOP BEAT ON THE RIDE" }, {} },
                { "TWO CHORDS, TWO OPEN PEDALS", { "CHORD, CHORD, PEDAL, PEDAL", "CHORD AND PEDAL IN EIGHTHS" }, { "CHORD ROOTS IN EIGHTHS", "TONIC PEDAL HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "BACKBEAT, CLOSED HATS", "ROCK BEAT, CLOSED HATS" }, {} },
                { "DOTTED CHORDS, SNARE ON TWO, THREE-E AND FOUR-A", { "DOTTED CHORDS, ROOT SIXTEENTHS", "DOTTED CHORDS, FLAT-SIX ANSWER" }, { "WITH THE DOTTED CHORDS", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "DOTTED KICK, SNARE ON TWO, THREE-E, FOUR-A", "BACKBEAT, CLOSED HATS" }, {} },
                { "CLEAN TWO-NOTE SIXTEENTHS OVER A BASS RIFF", { "CLEAN ROCKING SIXTEENTHS", "CLEAN ROCKING EIGHTHS" }, { "HELD ROOT, FIVE SHORT NOTES", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "SIXTEENTH HATS, OPEN ON TWO-A", "BACKBEAT, CLOSED HATS" }, {} },
                { "HIGH OPEN-PEDAL RIFF OVER A SIXTEENTH ROOT", { "HIGH RIFF OVER THE PEDAL", "HIGH RIFF ALONE" }, { "OUT", "ROOT SIXTEENTHS UNDER IT", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "KICK ON ONE-E, SNARE ON THE ANDS", "BACKBEAT, CLOSED HATS" }, {} },
                { "KICK AND HAT EIGHTHS, BASS ALONE", { "OUT", "OUT, THEN EIGHTHS FROM HALFWAY" }, { "ROOT SIXTEENTHS STEPPING DOWN", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "KICK AND HATS ON EVERY EIGHTH", "KICK EIGHTHS, THEN THE BACKBEAT" }, {} },
                { "CLIPPED EIGHTH CHORDS UNDER A SINGLE-NOTE LINE", { "CLIPPED CHORDS, SINGLE-NOTE LINE", "CLIPPED CHORDS ALONE" }, { "ROOT SIXTEENTHS STEPPING DOWN", "DOUBLES THE GUITAR", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "KICK RUNS ON ONE AND THREE, BACKBEAT", "BACKBEAT, CLOSED HATS" }, {} },
                { "FIVE PICKS AND A GAP", { "FIVE PICKS, SINGLE NOTES", "FIVE PICKS, POWER CHORDS" }, { "WITH THE FIRST OF EACH FIVE", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "KICK ON THE FIVES, SNARE ON TWO AND THREE", "HALF TIME" }, {} },
                // (0.147.0) Round four's verses.
                { "HOOK OVER THE BEAT, GUITARS OUT", { "OUT", "PICKUP CHORD EVERY FOURTH BAR" }, { "WHOLE NOTES", "PICKUPS ONLY", "LOCKED WITH THE KICK" },
                  { "TWO-NOTE EIGHTH OSTINATO", "STAB HOOK ON 4+2+4+2+4", "HELD PADS" }, { "SPARSE KICK BACKBEAT", "SNARE ON TWO AND THE AND OF THREE" }, {} },
                { "SEQUENCER VERSE, NO KIT", { "ONE CHORD HELD THREE BARS", "OUT" }, { "WHOLE NOTES", "EIGHTHS", "LOCKED WITH THE KICK" },
                  { "ARPEGGIATOR", "HELD PADS" }, { "CLICKS ONLY", "KICK QUARTERS AND TOMS, NO SNARE" }, {} },
                { "HALF-STEP DROP PAIRS", { "DROP PAIRS", "ANCHORS AND A FLAT-TWO BURST" }, { "OWN SIXTEENTH RIFF", "DOUBLES THE GUITAR", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "KICK BURSTS, PEDAL HAT", "KICK ON THE ANCHORS" }, {} },
                { "TOM BURST WITH THE CELL, THEN SILENCE", { "THREE-HIT CELL, THEN SILENCE", "CELL EVERY BAR" }, { "DOUBLES THE GUITAR", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "TOMS UNDER THE CELL", "DISPLACED, RIDE ON THE OFF-BEATS" }, {} },
                { "TWO-NOTE SEESAW IN EIGHTHS", { "SEESAW", "SEESAW OVER A HELD DYAD" }, { "KICK RIFF", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "KICK WITH THE BASS RIFF, SNARE ON THREE", "SIDESTICK AND HATS ON THE RIFF" }, {} },
                { "OFF-BEAT STABS WITH THE SNARE", { "OFF-BEAT STABS", "STABS ON THE ANDS AND THE FOUR" }, { "EIGHTHS", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "OSTINATO OVER", "SILENT" }, { "SNARE WITH THE STABS", "HIP-HOP BREAK" }, {} },
                { "TRILL HOOK OVER HATS", { "TRILL HOOK", "TRILL OVER THE CHUG CELL" }, { "OUT", "DOUBLES THE GUITAR", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "HATS ONLY", "KICK ON THE CHUGS" }, {} },
                { "HELD CHORD A BAR, TWO HITS EVERY FOURTH", { "HELD A BAR, HITS EVERY FOURTH", "RUNG TWO BARS AT A TIME" }, { "DOUBLES THE GUITAR", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "RIFF GROOVE UNDER, TOM FILL", "SPARSE KICK BACKBEAT" }, {} },
                { "STRINGS ALONE VERSE", { "OUT", "PICKUP CHORD EVERY FOURTH BAR" }, { "OUT", "PICKUP INTO THE NEXT", "LOCKED WITH THE KICK" },
                  { "STRINGS AND A WALKING PAD", "HELD PADS" }, { "OUT, KICK AND TOM ON THREE LAST BAR", "SOFT SNARE QUARTERS" }, {} },
                { "TREMOLO LINE IN GROUPS", { "TREMOLO LINE", "TREMOLO LINE, AN OCTAVE UP" }, { "ROOT SIXTEENTHS", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "SYNCOPATED KICK", "HALF TIME" }, {} },
                { "RIFF BARS AND THIN BARS IN TURN", { "RIFF TWO BARS, OUT TWO", "RIFF EVERY BAR" }, { "THE CELL", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "THIN BARS AND TOM RUMBLE", "CELL ALL THROUGH" }, {} },
                // (0.146.0) Verses: the guitar ideas as types of their own.
                { "OCTAVE-JUMP PEDAL", { "OCTAVE-JUMP PEDAL", "OCTAVE-JUMP PEDAL, HIGH HELD LINE" }, { "DOUBLES THE GUITAR", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "SIXTEENTH HATS, KICK WITH THE PEDAL", "HALF TIME, SIXTEENTH HATS" }, {} },
                { "PEDAL 7+3+3+3", { "PEDAL 7+3+3+3, MOVING CHORDS", "PEDAL 7+3+3+3, ONE CHORD" }, { "DOUBLES THE GUITAR", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "KICK WITH THE GROUPS", "ROCK BEAT, CLOSED HATS" }, {} },
                { "DRIVEN ARPEGGIO", { "DRIVEN ARPEGGIO", "DRIVEN ARPEGGIO, LAST BAR RUNG" }, { "3+3+2 EIGHTHS", "DOUBLES THE GUITAR", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "RIDE QUARTERS, BACKBEAT", "HALF-TIME RIDE" }, {} },
                { "CHUG PAIRS, HIGH PINGS", { "CHUG PAIRS, HIGH PINGS", "CHUG PAIRS ONLY" }, { "DOUBLES THE GUITAR", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "KICK WITH THE CHUG PAIRS", "BACKBEAT, CLOSED HATS" }, {} },
                { "MUTED PEDAL, ACCENTS IN THREES", { "ACCENTS IN THREES", "ACCENTS IN THREES OVER THE KEY'S ROOT" }, { "DOUBLES THE GUITAR", "ROOTS HELD", "LOCKED WITH THE KICK" },
                  { "SILENT", "HELD PADS" }, { "KICK ON THE ACCENTS", "DRIVING EIGHTHS BEAT" }, {} },
            };
            return lists;
        }
    }

    namespace
    {
        // (0.307.0) A type's row in round3Lists by name (the first row of that name, as the walk found), made once:
        // every lookup walked about a thousand rows with string compares, several times per lane composed.
        const Round3Lists* round3Row (const juce::String& type)
        {
            static const std::unordered_map<std::string, size_t> index = []
            {
                std::unordered_map<std::string, size_t> made;
                const auto& lists = round3Lists();
                for (size_t i = 0; i < lists.size(); ++i)
                    made.emplace (lists[i].name, i);   // (keeps the first)
                return made;
            }();
            const auto found = index.find (type.trim().toUpperCase().toStdString());
            return found == index.end() ? nullptr : &round3Lists()[found->second];
        }
    }

    bool isRound3Type (const juce::String& type)
    {
        return round3Row (type) != nullptr;
    }

    juce::StringArray round3Approaches (const juce::String& type, ComposerLayer layer)
    {
        using L = ComposerLayer;
        if (const auto* row = round3Row (type))
        {
            const auto& list = *row;
                switch (layer)
                {
                    case L::guitar: return list.guitar;
                    case L::bass: return list.bass;
                    case L::chords: return list.keys;
                    case L::drums: return list.drums;
                    case L::lead: return list.lead;
                    case L::acoustic: return list.acoustic;   // (0.194.0: the acoustic-led types)
                    default: return {};
                }
        }
        return {};
    }

    juce::StringArray preChorusApproaches (const juce::String& type, ComposerLayer layer)
    {
        if (isRound3Type (type))
            return round3Approaches (type, layer);
        using L = ComposerLayer;
        if (type == "BUILD & STOP")
            switch (layer)
            {
                case L::guitar: return { "MUTED EIGHTHS, THEN THE STOP", "ROOTS, DYADS, CHORDS", "STRIKE, CHUG, RING" };
                case L::bass: return { "ROOT EIGHTHS", "DOUBLES THE GUITAR", "PULSES", "LOCKED WITH THE KICK" };
                case L::chords: return { "DOMINANT PEDAL", "HELD PADS", "SILENT" };
                case L::lead: return { "SILENT", "RISING LINE" };
                case L::drums: return { "BEAT INTO A FILL", "RIDE AND A ROLL", "BUILDING SNARE" };
                case L::melody: break;
            }
        if (type == "GUITARS OUT, BASS CLIMBS")
            switch (layer)
            {
                case L::guitar: return { "GUITARS OUT", "HIGH THREE-NOTE CELL" };
                case L::bass: return { "PUSHED ROOTS", "OUT", "LOCKED WITH THE KICK" };
                case L::chords: return { "OCTAVE PAD", "PIANO SIXTEENTHS", "HELD STRINGS" };
                case L::lead: return { "HIGH MOTIF", "SILENT" };
                case L::drums: return { "BROKEN BEAT", "GHOST GROOVE", "HALF TIME" };
                case L::melody: break;
            }
        if (type == "CYCLE IN QUARTERS")
            switch (layer)
            {
                case L::guitar: return { "STILL SHAPE IN THREES", "STILL CLUSTER", "STILL SHAPE, SIXTEENTHS", "GUITARS OUT" };
                case L::bass: return { "ROOT EIGHTHS", "WHOLE NOTES", "LOCKED WITH THE KICK" };
                case L::chords: return { "SILENT", "HELD PADS" };
                case L::lead: return { "QUARTER CYCLE", "SILENT" };
                case L::drums: return { "GHOST GROOVE", "HALF-TIME HATS", "TOM GROOVE" };
                case L::melody: break;
            }
        if (type == "CHUGS UNDER THE SHAPE")
            switch (layer)
            {
                case L::guitar: return { "ROOT CHUGS", "CHUGS ON EVERY EIGHTH" };
                case L::bass: return { "DOUBLES THE GUITAR", "ROOT EIGHTHS", "LOCKED WITH THE KICK" };
                case L::chords: return { "SILENT", "HELD PADS" };
                case L::lead: return { "STILL CLUSTER, AN OCTAVE UP", "STILL SHAPE, AN OCTAVE UP", "SILENT" };
                case L::drums: return { "KICK WITH THE CHUGS", "HALF TIME" };
                case L::melody: break;
            }
        if (type == "STABS & GAPS")
            switch (layer)
            {
                case L::guitar: return { "STABS & GAPS", "STABS EVERY BAR" };
                case L::bass: return { "DOUBLES THE GUITAR", "LOCKED WITH THE KICK" };
                case L::chords: return { "SILENT", "HELD PADS" };
                case L::drums: return { "TOMS WITH THE HITS", "KICK WITH THE HITS" };
                case L::lead:
                case L::melody: break;
            }
        {
            // (0.123.0) The rock songs' pre-choruses.
            static const juce::StringArray bassList { "DOUBLES THE GUITAR", "ROOT QUARTERS", "LOCKED WITH THE KICK" };
            struct Lists { const char* name; juce::StringArray guitar, keys, drums, lead; };
            static const std::vector<Lists> lists {
                { "SHIFTING BURSTS, KICK JOINS", { "SHIFTING BURSTS", "BURSTS EVERY BAR" }, { "SILENT", "LOW DRONE" },
                  { "HALF TIME, THEN THE KICK JOINS", "KICK WITH THE BURSTS" }, { "SILENT", "LONG NOTES" } },
                { "SNARE CARPET BUILD", { "ROOT EIGHTHS", "HELD CHORDS" }, { "SILENT", "HELD PADS" },
                  { "SNARE CARPET, THEN THE GROOVE", "SNARE CARPET ALL THROUGH" }, {} },
                { "PEDAL WITH OPEN-HAT BEATS", { "SIXTEENTH PEDAL, CLIMBING", "EIGHTH PEDAL" }, { "SILENT", "LOW DRONE" },
                  { "OPEN HATS ON THE BEATS", "HALF TIME" }, {} },
                { "CHROMATIC CHUG, TREMOLO TRIAD", { "CHUG WITH THE HALF STEP", "CHUG ON THE ROOT" }, { "SILENT", "HELD PADS" },
                  { "GROOVE, THEN OFF-BEAT KICKS", "OFF-BEAT KICKS ALL THROUGH" }, { "TREMOLO TRIAD", "SILENT" } },
                { "OFF-BEAT SNARE, LOW BURSTS", { "LOW BURSTS", "RUNG BAR, SILENT BAR" }, { "SILENT", "HELD PADS" },
                  { "SNARE ON THE OFF-BEATS", "WITH EIGHTH CRASHES" }, {} },
                { "THREES ACROSS THE BAR", { "QUARTER AND FOUR EIGHTHS", "PEDAL WITH A FALLING NOTE" }, { "SILENT", "HELD PADS" },
                  { "THREE-BEAT CELLS", "STRAIGHT HALF TIME" }, {} } };
            for (const auto& t : lists)
                if (type == t.name)
                    switch (layer)
                    {
                        case L::guitar: return t.guitar;
                        case L::bass: return bassList;
                        case L::chords: return t.keys;
                        case L::drums: return t.drums;
                        case L::lead: return t.lead;
                        case L::melody: break;
                    }
        }
        if (type == "RISING BASS")
            switch (layer)
            {
                case L::guitar: return { "TREMOLO CHORDS", "HELD CHORDS" };
                case L::bass: return { "CLIMBS IN SIXTEENTHS", "CLIMBS IN EIGHTHS", "LOCKED WITH THE KICK" };
                case L::chords: return { "SILENT", "HELD PADS" };
                case L::drums: return { "BUILDING KICK", "BEAT INTO A FILL" };
                case L::lead:
                case L::melody: break;
            }
        return {};
    }

    SectionType::Band sectionBand (const ComposerState& s)
    {
        const auto t = sectionTypeCalled (s.sectionType);
        if (! t.has_value() || s.writtenRiffs || ! s.lane (ComposerLayer::guitar).on)
            return SectionType::Band::none;
        return t->band;
    }

    bool staccatoBand (const ComposerState& s)
    {
        return sectionBand (s) == SectionType::Band::staccato;
    }

    static juce::StringArray ownSectionApproaches (const ComposerState& s, ComposerLayer layer)
    {
        if (s.writtenRiffs)
            return {};
        if (const auto t = sectionTypeCalled (s.sectionType); t.has_value() && t->band == SectionType::Band::staccato)
        {
            if (layer == ComposerLayer::bass)
                return { "DOUBLES THE GUITAR", "ROOTS ON THE ACCENTS", "LOCKED WITH THE KICK" };
            if (layer == ComposerLayer::drums)
                return { "KICK ON EVERY CHUG", "KICK ON THE ACCENTS", "DOUBLE-KICK CARPET" };   // (0.100.0: This Fire Burns' verse)
        }
        if (const auto t = sectionTypeCalled (s.sectionType); t.has_value() && t->band == SectionType::Band::split)
        {
            if (layer == ComposerLayer::bass)
                return { "DOUBLES THE HITS", "HOLDS THROUGH THE GAPS", "LOCKED WITH THE KICK" };
            if (layer == ComposerLayer::drums)
                return { "KICK WITH THE HITS", "PLAIN BACKBEAT" };
        }
        if (const auto t = sectionTypeCalled (s.sectionType); t.has_value() && t->band == SectionType::Band::clean)
            switch (layer)
            {
                // (0.100.0, the owner's Another Life verse: PEDAL HOOK, MUTED DYAD WALK, the keys' OCTAVE DRONE, and the band
                // coming in halfway, as its first verse)
                case ComposerLayer::guitar: return { "RINGING ARPEGGIO", "PICKED CHORD", "SPARSE CLEAN NOTES", "GUITARS OUT", "HELD CHORD & PULSE",
                                                     "PEDAL HOOK", "MUTED DYAD WALK", "STILL SHAPE IN THREES", "STILL SHAPE, SIXTEENTHS",
                                                     "STILL CLUSTER" };
                case ComposerLayer::bass: return { "SYNCOPATED ROOTS", "EIGHTHS, CHANGING LATE", "WHOLE NOTES", "OCTAVE EIGHTHS",
                                                   "OUT, THEN IN HALFWAY", "LOCKED WITH THE KICK" };
                case ComposerLayer::drums: return { "LIGHT GROOVE", "HALF TIME, GHOST SNARES", "NO DRUMS", "OUT, THEN IN HALFWAY",
                                                    "HALF-TIME HATS", "TOM GROOVE" };
                case ComposerLayer::chords: return { "HELD PADS", "SIXTEENTH PULSE", "PIANO LINE", "SILENT", "OCTAVE DRONE" };
                // (0.101.0, Circle With Me's first clean guitar) the lead lane's own options under a clean verse; its
                // AUTOMATIC is the lead's style as before (the lane keeps its styles beside these).
                case ComposerLayer::lead: return { "SWELL MELODY", "SWELL, THEN WARBLE" };
                case ComposerLayer::melody: return {};
            }
        if (const auto t = sectionTypeCalled (s.sectionType); t.has_value() && t->band == SectionType::Band::preChorus)
            return preChorusApproaches (t->name, layer);
        if (const auto t = sectionTypeCalled (s.sectionType); t.has_value() && t->band == SectionType::Band::bridge)
            return bridgeApproaches (t->name, layer);
        if (const auto t = sectionTypeCalled (s.sectionType); t.has_value() && t->band == SectionType::Band::breakdown)
            return breakdownApproaches (t->name, layer);
        if (const auto t = sectionTypeCalled (s.sectionType); t.has_value() && t->band == SectionType::Band::interlude)
            return interludeApproaches (t->name, layer);
        if (const auto t = sectionTypeCalled (s.sectionType); t.has_value() && t->band == SectionType::Band::bookend)
            return bookendApproaches (t->name, layer);
        if (const auto t = sectionTypeCalled (s.sectionType); t.has_value() && t->band == SectionType::Band::chorus)
            return chorusApproaches (t->name, layer);
        if (const auto t = sectionTypeCalled (s.sectionType); t.has_value() && t->band == SectionType::Band::verse)
            return verseApproaches (t->name, layer);
        if (layer == ComposerLayer::guitar)
            if (const auto t = sectionTypeCalled (s.sectionType); t.has_value() && ! t->guitarFlavours.empty())
            {
                juce::StringArray names;   // (the type's riff kinds)
                for (const auto f : t->guitarFlavours)
                    names.add (riffFlavourName (f));
                return names;
            }
        const auto& flavours = riffFlavours();
        return sectionApproaches (flavours[(size_t) juce::jlimit (0, (int) flavours.size() - 1, s.riffFlavour)], layer);
    }

    // (0.161.0, the owner: "add the type-bound versions to their own types too") Round four's versions that only make
    // sense inside one type (the readers' notes on the owner's songs, shapes only, our names), added to that type's own
    // list: a bass option in front of LOCKED WITH THE KICK, any other after the type's own. Written by
    // `typeVersionLayer` (Composer.cpp), before the type's own writer.
    struct TypeVersion { const char* type; ComposerLayer layer; const char* name; };
    static const std::vector<TypeVersion>& typeVersions()
    {
        static const std::vector<TypeVersion> list {
            { "INTRO RETURNS, LAST CHORD RINGS", ComposerLayer::guitar, "THEME, THEN ONE LAST HIT" },
            { "INTRO RETURNS, LAST CHORD RINGS", ComposerLayer::chords, "THE HYMN ALONE AT THE END" },
            { "DEAD STOP", ComposerLayer::guitar, "FOUR EIGHTHS, THEN SILENCE" },
            { "HOOK ALONE TO THE END", ComposerLayer::chords, "HOOK WITH A ONE-BAR BREAK" },
            { "RIFF ALONE, THEN THE BAND", ComposerLayer::drums, "GHOST NOTES UNDER THE RIFF" },
            { "RING, THEN ANSWER", ComposerLayer::guitar, "ANSWER THROUGH THREE CHANGES" },
            { "DOTTED STREAM", ComposerLayer::guitar, "DOTTED, ENDING 3+3+3+3+4" },
            { "HELD CHORDS IN 3+3+2", ComposerLayer::guitar, "THREE CHORDS, THEN A HELD BAR" },
            { "CHROMATIC CHORDS UNDER A FIXED TREMOLO", ComposerLayer::drums, "DOTTED KICKS, CRASH QUARTERS" },
            { "HOOK KEPT, BAND BUILT UNDER IT", ComposerLayer::guitar, "THE BAND IN AT ONCE" },
            { "HOOK KEPT, BAND BUILT UNDER IT", ComposerLayer::guitar, "CHUG CELL OPENING ON A CLIMB" },
            { "KEYS ALONE, THEN RINGING HITS", ComposerLayer::bass, "IN AFTER THE DRUMS" },
            { "OCTAVE-JUMP PEDAL", ComposerLayer::guitar, "OCTAVE-JUMP PEDAL, FLAT-SEVEN FLIPS" },
            { "HOLED SIXTEENTH PEDAL", ComposerLayer::drums, "KICK ON EVERY NOTE, TOMS IN THE HOLES" },
            { "SNARE CARPET BUILD", ComposerLayer::drums, "SNARE CARPET, NO CRASH" },
            { "UNISON ROCKING RIFF", ComposerLayer::guitar, "UP A HALF STEP IN 2+1+3" },
            // (0.195.0) Round seven: the chorus's power-chord eighths with full chords on the first, fourth and seventh.
            { "DRIVING", ComposerLayer::guitar, "FULL CHORDS ON 1, 4 AND 7" },
            // (0.199.0) Round seven: each chord pushed onto the and of four before its bar and rung the whole bar.
            { "DRONING", ComposerLayer::guitar, "PUSHED WHOLE-BAR CHORDS" },
        };
        return list;
    }

    juce::StringArray typeVersionsOf (const juce::String& type, ComposerLayer layer)
    {
        juce::StringArray out;
        for (const auto& v : typeVersions())
            if (v.layer == layer && type.trim().equalsIgnoreCase (v.type))
                out.add (v.name);
        return out;
    }

    static juce::StringArray baseSectionApproachesUncached (const ComposerState& s, ComposerLayer layer)
    {
        // (0.219.0) A lane in another WORLD lists that world's parts, whatever the type.
        if (layer == ComposerLayer::chords && s.lane (layer).world == (int) LaneWorld::cyberpunk)
            return cyberpunkKeysOptions();
        auto names = ownSectionApproaches (s, layer);
        if (names.isEmpty())
            return names;
        const auto versions = typeVersionsOf (s.sectionType, layer);
        if (versions.isEmpty())
            return names;
        if (layer == ComposerLayer::bass && names[names.size() - 1] == "LOCKED WITH THE KICK")
        {
            names.remove (names.size() - 1);
            names.addArray (versions);
            names.add ("LOCKED WITH THE KICK");
            return names;
        }
        names.addArray (versions);
        return names;
    }

    static juce::StringArray extraApproachesUncached (ComposerLayer layer)
    {
        // (0.145.0) From the owner's 61 song files (shapes only, our names), offered under every named section type after
        // its own options.
        if (layer == ComposerLayer::drums)
            return { "DOUBLE-TIME PUNK BEAT", "SNARE ON EVERY BEAT, KICKS BETWEEN", "CRASH EIGHTHS, FULL TIME", "PHRASE-END SNARE RUN",
                     "ELECTRONIC HALF-TIME LOOP", "TOM RUN EVERY BAR", "TOM ROLL CARPET", "INDUSTRIAL BROKEN BEAT", "DISPLACED BACKBEAT",
                     // (0.155.0) Round four, the owner's 54 more song files.
                     "HIP-HOP BREAK", "SNARE ON TWO AND THE AND OF THREE", "KIT ON ONE AND THREE", "SNARE MARCH, CRASH EVERY BAR",
                     "SOFT SNARE QUARTERS", "CRASH QUARTERS BUILD", "OFF-SIXTEENTH SNARE", "BREAKBEAT",
                     "FOUR ON THE FLOOR, CRASH ON TWO THREE FOUR", "HIP-HOP BACKBEAT WITH A GHOST", "PEDAL HAT SIXTEENTHS UNDER THE BEAT",
                     // (0.159.0) Round four's new versions of drum parts we have.
                     "DOTTED KICK CHAIN, CRASH QUARTERS", "PULSE, SNARE CREEPS IN", "SPLASH QUARTERS, SNARE ON THREE",
                     "LOOP AND SIDESTICK SIXTEENTHS", "DISPLACED SNARE, RIDE BELL", "BROKEN BEAT, CRASH EIGHTHS",
                     "LAYERED DOUBLE KICK", "THE STOMP JOINS", "CARVED KICK, CHINA SIXTEENTHS",
                     "QUARTER HATS, BUSY KICK", "TOM GROOVE, SNARE ON THREE", "SNARE ON THE A OF TWO, CRASH EIGHTHS",
                     // (0.172.0) Round five (the owner's 12 songs).
                     "CRASH ON THE KICKS, RIDE BETWEEN", "HAND ON THE BEATS, FOOT ON THE ANDS", "SNARE ON THE DOTTED CHAIN, KICKS BETWEEN",
                     "SNARE DOUBLES THE UNISON CELL", "BACKBEAT, HAT RUFF EVERY SECOND BAR", "CRASH AND CHINA EIGHTHS, SNARE THICKENS",
                     "RIDE ON THE DOTTED LINE",
                     // (0.186.0) Round six (the owner's 25 songs); two are other types' own options, shared as they are.
                     "FOUR ON THE FLOOR, CRASH ON BEAT FOUR", "KICK AND TOM QUARTERS, EIGHTHS ON THREE", "SHAKER THREE-EIGHTH PAIRS",
                     "BACKBEAT DOUBLED ON THE E", "KICK BURSTS, BACKBEAT", "SNARE ON TWO, THREE-E, FOUR, FOUR-A",
                     "HALF-TIME HATS WITH A FOUR-BAR KICK CYCLE",
                     // (0.193.0) Round seven (the owner's 70 songs): under acoustic guitars.
                     "TAMBOURINE ON TWO AND FOUR ONLY", "SHAKER AND HATS, KICK EVERY FOURTH BAR", "HALF TIME WITH TAMBOURINE AND SHAKER",
                     "SHAKER SIXTEENTHS, CABASA, BACKBEAT", "RIDE EIGHTHS, PEDAL HAT, SHAKER", "FLOOR TOM IN 3+3+2, NO KICK",
                     "PEDAL HAT, DOTTED KICK, LATE SNARE", "MARACAS AND CONGAS IN THREES", "SIDESTICK AND SHAKER",
                     "BONGOS ON THE GUITAR'S RHYTHM", "TAMBOURINE EIGHTHS OVER THE BACKBEAT",
                     // (0.195.0) Round seven's choruses: the kick with an acoustic's strum.
                     "KICK ON THE STRUM",
                     // (0.199.0) Round seven's electric songs. Five are other types' own options (the same notes), shared as they are.
                     "KICK BURST, CRASH QUARTERS, CHINA ON FOUR", "KICK, SNARE AND OPEN HAT TOGETHER ON TWO AND FOUR",
                     "KICK AND HATS, BACKBEAT MOSTLY GONE", "SNARE QUARTERS, KICK ON THE LAST TWO ANDS", "KICK A SIXTEENTH BEFORE EACH SNARE",
                     "CYMBAL STABS WITH THE HIGH STABS", "KICK AND OPEN HATS ON EVERY EIGHTH, NO SNARE", "DANCE-PUNK BEAT",
                     "SNARE PICKUP INTO TWO AND FOUR, PEDAL KICK", "KICK AND TOM, SNARE AND CLAP ON THREE",
                     // (0.218.0) Round eight (the owner's 67 songs).
                     "OPEN HATS ON TWO, THREE AND FOUR, KICK ON THE RIFF", "SNARE ON ONE, TWO-AND AND FOUR", "CRASH AND SNARE ON THE DOTS, TOMS IN THE GAPS",
                     "KICK AND SNARE TOGETHER ON EVERY EIGHTH", "TWO CLOSED, ONE OPEN HAT EACH BEAT", "KICK PAIRS ON THE AND-A",
                     "SNARE ON TWO, A SIXTEENTH TRIPLE INTO THREE", "TOM PAIR INTO EVERY BAR", "TWO FLOOR TOMS, PEDAL HAT, NO KICK",
                     "TAMBOURINE ON THE ANDS, SNARE ON THREE", "HALF TIME, KICK ON TWO AND ITS AND, A PICKUP EVERY BAR", "SNARE ON TWO, THREE-E AND FOUR, CRASH EIGHTHS",
                     "KICK STREAM, TOMS, SNARE ON THE LATE ANDS", "KICK AND SNARE TOGETHER, TOMS ANSWER", "GHOSTS EITHER SIDE OF THREE",
                     "SNARE SIXTEENTHS AROUND TWO AND FOUR", "SNARE ON TWO, TWO-A, THREE-AND AND FOUR", "GROOVE BAR, FILL BAR",
                     "SNARE FOUR-STROKES ON TWO AND FOUR", "GHOST PAIRS INTO THE BACKBEAT AND THE ONE",
                     // (0.237.0) Round nine (the owner's 17 industrial songs); three are other types' own, shared as they are.
                     "SNARE ON THE DOTS, KICKS BETWEEN", "HATS IN THREES", "CRASH QUARTERS, KICK 2+3+3", "TWO-SOUND SIXTEENTH LOOP, NO FILLS",
                     "KICK EIGHTHS, TOMS ON ONE, TWO AND FOUR", "KICK EIGHTHS, TOMS IN THE BACK HALF", "KICK DOUBLED BY THE FLOOR TOM, BUSY",
                     "TOM LOOP, MOVING SNARE CELL", "SPLASH QUARTERS, A ROLL EVERY EIGHT",
                     "MACHINE LOOP, HOLES FILLED", "DISCO HAT: CLOSED ON THE BEAT, GHOST ON THE E, OPEN ON THE AND",
                     // (0.245.0) Round ten (the owner's 56 songs); three are other types' own, shared as they are.
                     "MACHINE BALLAD GROOVE", "SIXTEENTH HATS ACCENTED ON THE ANDS, CONGAS AND SHAKER", "SNARE AND THREE GHOSTS AFTER EACH BACKBEAT",
                     "KICK QUARTERS, SNARE ONLY ON THREE", "KICK AND BELL IN TWOS", "WOODBLOCK SIXTEENTHS", "SNARE AND CLAPS ON TWO, THREE AND FOUR",
                     "COWBELL BACKBEAT", "PEDAL HAT ON THE BEATS, CLOSED PAIRS", "KICK ON ONE AND ITS AND, SNARE ON THREE",
                     "FLOOR-TOM DRIVE UNDER OPEN-HAT EIGHTHS", "SIDESTICK ON TWO, CABASA SIXTEENTHS", "BALLAD HAT ON TWO AND FOUR ONLY",
                     "BALLAD GROOVE, KICK ON ONE AND THE A OF FOUR", "OPEN HAT ON TWO, THREE AND FOUR", "BALLAD RIDE ON THE ANDS",
                     // (0.259.0) Round eleven (the owner's 61 more songs); some are this round's types' own, shared as they are.
                     "HATS ON THE EIGHTHS, RIDE ON TWO-AND AND FOUR-AND", "LAID-BACK LOOP, OPEN HAT ON THREE-AND AND FOUR-AND", "SNARE A SIXTEENTH BEFORE TWO AND FOUR",
                     "TWO TOMS TOGETHER ON TWO AND FOUR", "ONE KICK EVERY TWO BARS, BACKBEAT, QUARTER HATS", "OPEN HAT AND CRASH EIGHTHS, CHINA ON TWO AND FOUR",
                     "SYNCOPATED KICK, SNARE PAIRS AROUND THE BACKBEAT", "HAT KNOCKS ON ONE-A, TWO AND FOUR", "CONGA AND WOODBLOCK ON TWO AND FOUR",
                     "FLOOR TOM WITH THE SNARE ON FOUR", "KICK BURST BAR, THEN KICKS ON THE ANDS", "KICK ON ONE AND THE A'S, RIDE", "CRASH WASH IN BROKEN SIXTEENTHS",
                     "TOMS ON TWO, TWO-AND AND FOUR, NO SNARE", "SIDESTICK BURSTS OF FIVE ON ONE AND THREE", "BALLAD KICK, A PICKUP INTO THREE, SIXTEENTH HATS",
                     "NO KICK, OPEN HATS SKIPPING TWO AND FOUR", "KICK PICKUPS INTO EVERY BEAT, SNARE ECHO", "DOUBLE-KICK PAIRS ON ONE AND THREE",
                     "BACKBEAT, A TOM RUN EVERY SECOND BAR", "KICK ON ONE ONLY, BACKBEAT, SIXTEENTH HATS", "OPEN HAT ON THE A-AND-ONE PAIRS",
                     "LAID-BACK KIT, SNARE ON TWO, ITS AND, AND FOUR", "DOUBLE KICK ON ONE, A TOM ON THREE-A", "CRASH ON NEARLY EVERY EIGHTH",
                     // (0.269.0) Round twelve (the owner's ten new songs); most are its types' own, shared as they are.
                     "KICK AND RIDE ON TWO AND FOUR ONLY", "KICK AND CRASH ON THE CHORDS, SNARE BURSTS IN THE GAPS", "HALF TIME, TOMS ON ONE AND TWO BEFORE THE SNARE", "TRAIN BEAT, A THREE-TOM PICKUP EVERY EIGHT", "KICK ONE AND THREE, OPEN QUARTERS, A DOUBLE-KICK FOURTH BAR", "SNARE ON TWO-AND AND FOUR, OPEN QUARTERS", "DOUBLE KICK, RIDE BELL PAIRS", "KICK AND SNARE TRADING SIXTEENTHS, RIDE SIXTEENTHS",
                     // (0.298.0) Round thirteen (the owner's newest songs); two drum options are its types' own, shared as they are.
                     "BREAKBEAT, SNARE AND CLAP PILED ON THE LAST BEAT", "CLOSED PAIR, OPEN PAIR, FOUR ON THE FLOOR", "TOM PAIRS AROUND THE BACKBEAT", "SNARE ON ONE-AND AND THREE-AND", "SNARE BUZZ CARPET, KICK ON ONE-AND, THREE, FOUR-AND", "FLOOR TOM BACKBEAT, KICK ONE, THREE, THREE-AND", "TOM EIGHTHS UNDER A SNARE-AND-KICK CALL", "SHAKER SIXTEENTHS BREATHING ON THE BACKBEAT", "SNARE ON TWO AND THREE-AND", "SIDESTICK BACKBEAT, A CRASH ON EVERY OTHER ONE", "A CRASH EVERY FIVE QUARTERS OVER THE BACKBEAT", "SNARE ON ONE, KICK IN THREES FROM TWO-AND", "KICK PAIRS, CRASHES IN THREES OF EIGHTHS", "OPEN HAT EVERY THIRD SIXTEENTH, PEDAL BETWEEN", "A THIRTEEN-EIGHTH FIGURE OVER STRAIGHT HATS", "THE KIT IN SIX-SIXTEENTH CELLS", "CRASH AND CHINA ON ONE, TWO-AND AND THREE, BELL OFF-BEATS", "KICK DOUBLED ON ONE AND THREE, CRASH QUARTERS", "PEDAL-HAT SIXTEENTHS, CONGAS AND COWBELL, NO BACKBEAT", "KICK EIGHTHS ALL THROUGH, CRASHING BACKBEAT",
                     // (0.306.0) Round fourteen (the owner's 29 songs); most are this round's types' own, shared as they are.
                     "FOUR ON THE FLOOR, A TOM ON THREE-AND", "KICK ONE, TWO-A, THREE-E, THREE-AND, TAMBOURINE SIXTEENTHS", "BALLAD BEAT, PEDAL HAT ON ONE-E AND THREE-E", "KICK ON E-AND-A, CRASH ON EVERY BEAT", "DOTTED CRASHES, THEN KICK AND SNARE TOGETHER IN EIGHTHS", "SNARE AND CRASH EIGHTHS, KICK BURSTS IN THE GAPS", "KICK ON EVERY EIGHTH BUT ONE AND THREE", "SNARE ON TWO, TWO-A AND THREE-AND, NO FOUR", "KICK ONE, TWO-AND, THREE, CABASA EIGHTHS", "KICK ON THE PUSH EVERY OTHER BAR, CLOSED HATS" };
        if (layer == ComposerLayer::bass)   // (0.160.0) round four's bass versions: put in front of LOCKED WITH THE KICK
            return { "DOUBLES THE GUITAR'S HIGH NOTES, OCTAVES DOWN", "PLAYS ONLY THE HEAD", "KEEPS THE CHORUS RHYTHM", "CARVED SIXTEENTH LINE",
                     "EIGHTHS, PICKUP INTO EACH BAR", "A NOTE A BAR, FALLING FROM THE KEY'S NOTE", "CHROMATIC EIGHTHS AROUND THE ROOT",
                     "DOTTED FIGURE WITH THE KICK",
                     // (0.186.0) Round six.
                     "DOTTED HALF AND TWO EIGHTHS", "STABS AT EACH GROUP'S START",
                     // (0.193.0) Round seven.
                     "ROOT ON ONE HELD, REPEAT ON FOUR", "ROOT-FIFTH TRESILLO WITH THE TOM", "LATE PUSHES UNDER HELD CHORDS",
                     "WALK-UPS EVERY SECOND BAR",
                     // (0.218.0) Round eight (the owner's 67 songs).
                     "OFF THE ONE, THE NEXT ROOT HELD FROM THREE", "EIGHT-NOTE SIXTEENTH OSTINATO ON THE KEY'S ROOT", "FUNK BASS, TWO SIXTEENTH CLUSTERS",
                     "HELD FROM TWO-AND", "EIGHTHS WITH A FIVE-SIXTEENTH RUN", "ROOT, A BURST, THEN OCTAVE EIGHTHS",
                     // (0.237.0) Round nine; ROOT AND FLAT SEVEN ROCKING is a type's own, shared as it is.
                     "DRONE PULSE, THEN THE RIFF", "ROOT AND FLAT SEVEN ROCKING",
                     // (0.245.0) Round ten; EIGHTHS WITH BEAT THREE EMPTY is a type's own, shared as it is.
                     "ONE, TWO-AND, THREE, FOUR", "LOCKED TO ONE, ONE-AND, THREE", "EIGHTHS WITH BEAT THREE EMPTY",
                     // (0.259.0) Round eleven (the owner's 61 more songs); some are this round's types' own, shared as they are.
                     "ROOT HELD, THREE-NOTE WALK DOWN ON FOUR", "ROOT AND TENTH SIXTEENTHS", "ROOT PAIR ON ONE, THREE NOTES INTO THE NEXT", "ON ONE AND TWO-AND, HELD",
                     "TWO-BAR GROOVE, CHROMATIC LANDING ON THE ROOT", "TWO-CHORD WALKING PAIRS", "CHROMATIC SLIDE DOWN TO THE FIFTH AT THE END",
                     "LOW ROOT AND HIGH OCTAVE IN THREES", "GALLOP ON ONE AND THREE, EIGHTHS BETWEEN", "ROOT HELD A BEAT, THEN EIGHTHS",
                     "SIXTEENTH PEDAL, A RUN TO THE BAR LINE",
                     // (0.269.0) Round twelve (the owner's ten new songs); most are its types' own, shared as they are.
                     "A SIXTEENTH FILL IN THE GAP BARS", "ROOT EIGHTHS, OCTAVE POPS",
                     // (0.298.0) Round thirteen (the owner's newest songs).
                     "DOTTED CALL, OFF-BEAT ANSWER", "PENTATONIC FLICK, OCTAVE DROP, THIRD HAMMERED", "TWO ROOTS, THEN A SEVEN-NOTE CLIMB", "ROOT EIGHTHS, A HALF-STEP SIXTEENTH KNOT",
                     // (0.306.0) Round fourteen (the owner's 29 songs); most are this round's types' own, shared as they are.
                     "DOTTED ROOT, A SHORT PUSH ON TWO-AND AND FOUR-AND", "ONE NOTE A BAR, PUSHED IN ON FOUR-AND", "NEIGHBOUR BOUNCE ON THE ANDS" };
        if (layer == ComposerLayer::guitar)   // (0.158.0) round four's riff kinds
            return { "CHUGS, THEN THREE CHORDS", "HIT, THEN BURSTS ON TWO AND FOUR", "PUSHED POWER CHORDS WITH A FLAT-TWO STAB",
                     "ROOT TWICE, TRITONE PUSHED IN", "SUS2 SPLIT BETWEEN TWO GUITARS", "TONIC WALL UNDER MOVING CHORDS",
                     // (0.159.0) Round four's new versions of riffs we have.
                     "CHORDS IN SIXTEENTHS UNDER A FIXED HIGH NOTE", "TRESILLO FOURTH DYADS", "FIXED LOW CLUSTER IN SIXTEENTHS",
                     "HIGH TRITONE EIGHTHS OVER RUNG CHORDS", "FOURTH DYADS ROCKING A HALF STEP", "CHUGS WITH A SIXTH",
                     "ROOT TO FIFTH IN THE BAR", "RIFF CELL TWICE A BAR", "DYAD STREAM, ROOT STEPPING EACH BAR",
                     "SIXTEENTH PEDAL OVER LATE HITS", "RUNG SYNCOPATION, TONIC AND HALF STEP", "DOTTED CHORDS, HIGH OCTAVE FIGURE",
                     "PEDAL WALL, CHORDS MOVING ON TOP", "ONE-NOTE SCRATCH RHYTHM", "PEDAL-TOP FINGERPICKING",
                     "FIXED FIGURE OVER HALF TIME", "TWO GUITARS IN TWO RHYTHMS", "ROCKING UP A STEP IN THREES",
                     "UNISON CELL ACROSS THE BAR", "DOUBLE HITS WITH SCRATCHES", "PEDAL IN THREES, CLIMBING",
                     // (0.172.0) Round five's versions of riffs we have.
                     "HALF-STEP DROP IN THREES", "SIXTEENTH NEIGHBOURS, CLASH AT THE END", "PEDAL RIFF WITH A CHROMATIC PICKUP",
                     "FLAT-FIVE CHORD HAMMERED", "CHROMATIC QUARTET INTO THE TONIC", "OCTAVE POWER CHORDS IN 3+3+2",
                     "CLEAN HELD CHORD, PUSHED INTO FOUR", "FLAT-THREE OCTAVE BURST EVERY FOURTH BAR", "RING THE FLAT TWO",
                     "HIGH NOTE SEESAW, TWO BARS EACH", "FOUR-NOTE CHROMATIC CELL, OCTAVE DYADS", "OUT, THEN THE BASS'S ROCKING LINE",
                     // (0.186.0) Round six's versions of riffs we have.
                     "ROOT TREMOLO EVERY OTHER BAR", "TRADED SINGLES BETWEEN TWO GUITARS", "HIGH DYAD TREMOLO OVER STAGGERED PAIRS",
                     // (0.193.0) Round seven: an electric guitar over an acoustic's strum.
                     "POWER-CHORD QUARTERS OVER THE STRUM", "THE VERSE'S STRUM, DISTORTED",
                     // (0.217.0) Round eight (the owner's 67 songs): riff shapes, clean parts and high lines for the guitar lane.
                    "ROOT HELD, SEVEN-NOTE RUN DOWN", "HIGH SECOND DYAD, THREE EIGHTH RESTRIKES", "OPEN ROOT SIXTEENTHS BETWEEN TWO SHAPES",
                    "TRIADS UP THE SCALE IN QUARTERS", "THE CHORD'S THIRD AND FIFTH ON THREE", "BROKEN POWER CHORD IN EIGHTHS",
                    "CHORD, CHORD, TOP, FIFTH", "EIGHTHS WITHOUT ONE AND TWO-AND", "TENTH DYAD EIGHTHS", "DRONE CHORD, TOP NOTE CLIMBING",
                    "A LINE AND ITS ECHO A BEAT LATER", "EIGHTHS WITH BEAT THREE EMPTY, THE NEXT BAR TIED", "HIGH ENTRIES A BEAT APART",
                    "CHORD STRUM, HIGH SEVENTH DYAD RINGS", "A QUARTER, THEN FIVES", "CHANGE ON TWO-A", "HIGH LINE STEPPING DOWN OVER EIGHTHS",
                    "FOUR CHORDS ON ONE AND THE THREE ANDS", "SIXTEENTH STRUM, A PASSING CHORD ON FOUR", "THREE-NOTE CELLS UNDER A FIXED TOP",
                    "HIGH ROOT ON THE BEATS, HALF STEP UNDER", "HIGH ROOT AND NINTH-FIFTH IN SIXTEENTHS", "PICKED 2+1 CELL INTO A HELD OCTAVE",
                    "ROOT-AND-THIRD STRUM IN SIXTEENTHS", "SIXTEENTH CHAIN, CHANGES ON THE E'S", "POWER-CHORD EIGHTHS, ADD-NINE CLUSTER ON FOUR",
                    "UNISON ON ONE, TWO, TWO-A, THREE-AND, FOUR, FOUR-E", "PUSHED CHORD RUNG THREE BARS", "TWO CHORDS EVERY THREE SIXTEENTHS",
                    "ROOT SIXTEENTHS, THE CHORD AT THE BAR'S END", "ROOT-FIFTH PICKED EIGHTHS, TWO-BAR ACCENTS", "HITS ON 1, 2, 2-AND, 4, 4-AND",
                    "LATE-ENTRY ARPEGGIO", "HIGH NINTH-ELEVENTH DYAD, A PEDAL BAR", "SIX-SIXTEENTH CELL, TOP AGAINST THE PEDAL",
                    "HIGH TREMOLO FOR HALF, THEN ROOT EIGHTHS", "TWO SHAPES IN EIGHTHS, HOLES MOVING", "CHORD, ROOT RUN, FLAT-FIVE TAIL",
                    "THREE CHORD HITS, A LINE DOWN", "CHROMATIC POWER CHORDS ROUND THE ROOT IN SIXTEENTHS", "PEDAL AND FALLING TOP, ROCKING",
                    "OPEN TOP STRINGS OVER A MOVING LOW NOTE", "WHOLE-STEP-UNDER BRACKET CHORDS", "ROOT, FLAT THREE, FOUR, FLAT FIVE WALK",
                    "HIGH THREE-NOTE CELLS OVER THE RIFF", "DYADS STRUCK THREE TIMES, STEPPING DOWN",
                    // (0.237.0) Round nine (the owner's 17 industrial songs); HIGH NOTE ON TWO AND FOUR is a type's own, shared as it is.
                    "POWER-CHORD BAR, BROKEN-OCTAVE BAR", "LOW CHUG ON THE BASS FIGURE", "CHORD, HIGH NOTE, MINOR DYAD IN EIGHTHS",
                    "TRIAD STABS ON TWO AND FOUR", "HOLED SINGLE-NOTE LINE, OCTAVE HELD EVERY FOURTH BAR", "TAKES OVER THE KEYS' OSTINATO",
                    "HIGH NOTE ON TWO AND FOUR",
                    // (0.245.0) Round ten (the owner's 56 songs); three are types' own, shared as they are.
                    "CHORDS ON TWO AND FOUR OVER THE BASS", "FULL CHORDS: EIGHTHS, THEN THE ANDS", "RING, THEN EIGHTHS, TWO-BAR CELL",
                    "RING ON ONE, MUTED CHUGS OFF THE BEAT", "HITS ON ONE, THREE, FOUR AND FOUR-AND", "CHUNKS, THEN A SINGLE-NOTE ANSWER",
                    "MUTED SIXTEENTH RUNS THROUGH THE CHORD",
                     // (0.259.0) Round eleven (the owner's 61 more songs); some are this round's types' own, shared as they are.
                     "HIGH DYADS AROUND THE BEATS", "LOW OCTAVES ON THE EIGHTHS, A TWO-NOTE CLIMB", "ROOT, FIFTH, HELD OCTAVE, IN FOURS", "OCTAVE FLIPS IN FOURS",
                     "QUIET MUTED CHUG RUNS ON THE ROOT", "PUSHED EIGHTH CHORDS, A REST ON THREE", "SIXTEENTH CHUG WITH ACCENTED PAIRS",
                     "STABS ON ONE, TWO, TWO-AND, THREE, FOUR, FOUR-AND", "OCTAVE PICKUPS INTO EVERY BEAT", "CHORD PUSHED ON TWO-AND, RUNG TO THE BAR LINE",
                     "MUTED FULL-CHORD STABS ON TWO, TWO-AND AND FOUR",
                     // (0.269.0) Round twelve (the owner's ten new songs); most are its types' own, shared as they are.
                     "A LOW PEDAL UNDER THE FIFTH AND SIXTH, IN FIVES", "ROOT AND FLAT FIVE TREMOLO, HALF A BAR EACH", "THE LOW ROOT IN THREES AND A REST", "ROOT AND CHORD GRABS", "EIGHTH CHORDS, EVERY CHANGE TIED IN FROM FOUR-AND",
                     // (0.298.0) Round thirteen (the owner's newest songs).
                     "THE LINE ECHOED TWICE, A SIXTEENTH APART", "CHORDS RUNG TWO BARS, EACH PUSHED A SIXTEENTH EARLY",
                     // (0.306.0) Round fourteen (the owner's 29 songs); most are this round's types' own, shared as they are.
                     "EACH NOTE STRUCK TWICE, A SIXTEENTH LINE", "THREE ROOTS AND THE HALF STEP, EVERY BEAT", "ROOT AND OCTAVE, THE OCTAVE SOFT", "CHROMATIC CLIMB TO THE FIFTH ONLY" };
        if (layer == ComposerLayer::chords)
            return { "SYNTH BASS SIXTEENTHS", "STRINGS ON THE QUARTERS", "PIANO ARPEGGIO IN 3+3+2", "PIZZICATO ARPEGGIO", "TIMPANI ROLL RISER",
                     // (0.155.0) Round four.
                     "ONE-NOTE SIXTEENTH LOOP", "ECHOING PLUCK", "DYAD PULSE IN SIXTEENTHS", "RIGHT HAND AFTER THE DOWNBEAT",
                     "LEFT HAND ON TWO AND FOUR", "HALF-BAR BROKEN CHORD", "SYNCOPATED PIANO FIGURE", "STRINGS EIGHTHS OVER A HELD PAD",
                     "TWO SYNTHS IN CALL AND ANSWER", "OFF-BEAT SYNTH STABS", "STRINGS SIXTEENTH PEDAL IN THREES",
                     "CHOIR STABS ON THE DOTTED GRID", "TRIAD ARPEGGIO IN SIXTEENTHS", "HIGH STAB ON TWO AND FOUR", "FIXED HIGH DYAD IN SIXTEENTHS",
                     // (0.159.0) Round four's new versions of keys parts we have.
                     "FIXED TOP, ROOT UNDER IT", "FALLING FOUR-NOTE CELL", "CHOIR STABS ON THE ACCENTS",
                     "STRINGS QUARTER, EIGHTH, EIGHTH", "STRINGS DOTTED-QUARTER LINE", "HIGH STAB HOOK, FIXED",
                     "FIVE-NOTE CHORDS ON ONE AND THREE", "HIGH STRINGS MOTIF", "TONIC AND STEP SIXTEENTH LOOP",
                     "PIANO TRIADS ON THE QUARTERS", "TONIC EIGHTH PULSE", "PAD CHORDS IN HALF NOTES",
                     // (0.172.0) Round five.
                     "HIGH COLOUR TONE", "HIGH TONIC PEDAL",
                     // (0.186.0) Round six.
                     "SIXTEENTH PIANO PULSE", "STEPPING EIGHTHS INTO A HELD NOTE, OCTAVES", "DOTTED CALL, PUSHED ANSWER",
                     "STACCATO ONE-NOTE EIGHTHS OVER OCTAVE ROOTS", "PUMP BETWEEN TWO CHORDS", "OCTAVE ROOT AND TOP, CHORDS ON THE ANDS",
                     // (0.193.0) Round seven.
                     "STRINGS HALF NOTES WITH THE STRUM", "OCTAVE COUNTERLINE", "CELLO DOUBLES THE RIFF", "STRINGS PULSE ON THE ROOT",
                     "BELL DOUBLES THE GUITAR",
                     // (0.199.0) Round seven: a type's own plucked ostinato, shared as it is.
                     "PLUCKED OSTINATO IN OCTAVES",
                     // (0.218.0) Round eight (the owner's 67 songs).
                     "FALLING SCALE EIGHTHS, A HELD TOP", "PIANO STABS IN 3+2+3", "PULSE ON EVERY EIGHTH BUT THE ONE",
                     "OFF-BEAT BELLS, FOUR VOICES ROTATING", "DYAD PICKUP PHRASE EVERY FOUR BARS", "BROKEN TRIAD EACH HALF BAR",
                     "SIXTEEN-SIXTEEN-EIGHTH CELL, FIXED NOTES", "LEFT HAND HELD, RIGHT-HAND FIVE-NOTE RUN EACH HALF",
                     // (0.237.0) Round nine (the owner's 17 industrial songs); LOW BOOMS AND NOISE STABS is a type's own, shared as it is.
                     "SAW DOUBLES THE GUITAR CHUG", "NOISE HITS ON TWO AND FOUR", "ORCHESTRA HIT BURSTS", "MUSIC BOX UP-ARPEGGIO",
                     "THE BAR'S ROOT IN EIGHTHS, HIGH", "SYNTH CALLS ON 2, 3, 3-AND, 4-AND", "TRITONE SEESAW IN EIGHTHS",
                     "QUARTER-NOTE CHORD-TONE CYCLE, HIGH", "LOW BOOMS AND NOISE STABS",
                     // (0.245.0) Round ten (the owner's 56 songs); KEYS ON TWO, TWO-AND, THREE is a type's own, shared as it is.
                     "BALLAD CHORUS PIANO PUSHES", "TALK-BOX HOOK", "REVERSE SWELLS INTO EVERY OTHER BAR", "ORGAN CHORD EIGHTHS",
                     "ORGAN SIXTEENTH STAB PULSE", "BALLAD PIANO 3+3+2 WITH TOP-LINE FILLS", "SYNTH BRASS STABS", "BALLAD PIANO ROCKING COMP",
                     "KEYS ON TWO, TWO-AND, THREE",
                     // (0.259.0) Round eleven (the owner's 61 more songs); some are this round's types' own, shared as they are.
                     "TWO-NOTE ROCK ON EACH BEAT AND ITS A", "ONE-NOTE STAB LINE, A NEW NOTE EACH BAR", "BROKEN CHORD FROM BEAT TWO",
                     "QUARTER OCTAVES AND FIFTHS, A MELODY FROM TWO-A", "POUNDED QUARTER CHORDS OVER A BROKEN LEFT HAND", "PIZZICATO OCTAVE BOUNCE",
                     "HIGH FLOURISH EVERY OTHER BAR", "LEADING-TONE GRACE ON TWO-A AND FOUR-A", "ONE HIGH SYNTH HIT ON EVERY FOUR", "BRASS LINE AROUND THE FIFTH",
                     "OCTAVE ARPEGGIO, EVERY NOTE STRUCK TWICE", "TWO SIXTEENTH STABS ON ONE", "PIANO OCTAVES BROKEN ON THE SIXTEENTHS",
                     // (0.269.0) Round twelve (the owner's ten new songs); most are its types' own, shared as they are.
                     "FOUR-NOTE CELL FOLLOWING THE CHORDS", "PIANO EIGHTHS, ROOT UNDER A MOVING TOP", "ROOT AND FLAT SEVEN ROCKING, A THIRD UP ON THREE-AND",
                     // (0.298.0) Round thirteen (the owner's newest songs).
                     "STACCATO STRING CELLS ENDING HELD",
                     // (0.306.0) Round fourteen (the owner's 29 songs); most are this round's types' own, shared as they are.
                     "PIANO: OCTAVE ROOT ON ONE, THEN DYADS AND OCTAVES IN TURN", "BROKEN CHORD EIGHTHS, THE TOP CLIMBING AT THE END", "CHORD ROLLED IN OVER THREE SIXTEENTHS, HELD THE BAR", "STACKED FOURTHS STABS IN A TWO-BAR RHYTHM", "FOURTH DYAD HELD ON EVERY QUARTER", "TOP NOTE HELD ON ONE AND THREE, FIFTH ON THE ANDS" };
        // (0.317.0, the owner) LEAD GUITAR's octave layers over the guitar's riff, after every type's own lead options.
        if (layer == ComposerLayer::lead)
            return octaveLayerNames();
        return {};
    }

    // (0.173.0) Built once (the lists never change): every lane idea under a type asked for them, strings and all.
    juce::StringArray extraApproaches (ComposerLayer layer)
    {
        static const juce::StringArray drums = extraApproachesUncached (ComposerLayer::drums), bass = extraApproachesUncached (ComposerLayer::bass),
                                       guitar = extraApproachesUncached (ComposerLayer::guitar), chords = extraApproachesUncached (ComposerLayer::chords),
                                       lead = extraApproachesUncached (ComposerLayer::lead);
        switch (layer)
        {
            case ComposerLayer::drums: return drums;
            case ComposerLayer::bass: return bass;
            case ComposerLayer::guitar: return guitar;
            case ComposerLayer::chords: return chords;
            case ComposerLayer::lead: return lead;
            default: return {};
        }
    }

    // (0.263.0) Both lists depend only on the type, the layer, the riff flavour, written riffs and the keys' world:
    // kept per those (they were built again from about a hundred names on every call, many times per compose).
    using ApproachKey = std::tuple<juce::String, int, int, bool, bool, bool>;
    static ApproachKey approachKey (const ComposerState& s, ComposerLayer layer, bool full)
    {
        return { s.sectionType, (int) layer, s.riffFlavour, s.writtenRiffs,
                 layer == ComposerLayer::chords && s.lane (layer).world == (int) LaneWorld::cyberpunk, full };
    }

    static juce::StringArray keptApproaches (const ComposerState& s, ComposerLayer layer, bool full);

    juce::StringArray baseSectionApproaches (const ComposerState& s, ComposerLayer layer) { return keptApproaches (s, layer, false); }
    juce::StringArray sectionApproaches (const ComposerState& s, ComposerLayer layer) { return keptApproaches (s, layer, true); }

    static juce::StringArray sectionApproachesUncached (const ComposerState& s, ComposerLayer layer)
    {
        if (layer == ComposerLayer::chords && s.lane (layer).world == (int) LaneWorld::cyberpunk)   // (0.219.0)
            return cyberpunkKeysOptions();
        auto names = baseSectionApproachesUncached (s, layer);
        if (names.isEmpty() || ! sectionTypeCalled (s.sectionType).has_value())
            return names;
        // (0.160.0) The bass's go in front of LOCKED WITH THE KICK, which stays last (the composer finds it there);
        // a bass list that doesn't end with it takes none.
        if (layer == ComposerLayer::bass)
        {
            if (names[names.size() - 1] != "LOCKED WITH THE KICK")
                return names;
            names.remove (names.size() - 1);
            for (const auto& n : extraApproaches (layer))
                names.addIfNotAlreadyThere (n);
            names.add ("LOCKED WITH THE KICK");
            return names;
        }
        for (const auto& n : extraApproaches (layer))
            names.addIfNotAlreadyThere (n);
        return names;
    }

    static juce::StringArray keptApproaches (const ComposerState& s, ComposerLayer layer, bool full)
    {
        static std::recursive_mutex lock;
        static std::map<ApproachKey, juce::StringArray> kept;
        const auto key = approachKey (s, layer, full);
        const std::lock_guard<std::recursive_mutex> l (lock);
        auto found = kept.find (key);
        if (found == kept.end())
        {
            if (kept.size() > 4096)
                kept.clear();
            found = kept.emplace (key, full ? sectionApproachesUncached (s, layer) : baseSectionApproachesUncached (s, layer)).first;
        }
        return found->second;   // (a copy, under the lock)
    }

    juce::String approachName (const ComposerState& s, ComposerLayer layer)
    {
        const auto names = sectionApproaches (s, layer);
        if (names.isEmpty())
            return {};
        const auto a = s.lane (layer).approach;
        return a >= 0 ? names[a % names.size()] : juce::String ("AUTOMATIC");
    }

    void applySectionType (ComposerState& s, const juce::String& sectionName, const juce::String& type)
    {
        const auto& flavours = riffFlavours();
        const auto indexOf = [&flavours] (RiffFlavour f)
        { return (int) std::distance (flavours.begin(), std::find (flavours.begin(), flavours.end(), f)); };
        for (auto& l : s.lanes)
            l.approach = -1;
        if (const auto t = sectionTypeNamed (sectionName, type))
        {
            s.sectionType = t->name;
            s.riffFlavour = indexOf (t->flavour);
            s.writtenRiffs = false;
        }
        else
        {
            s.sectionType = {};
            s.riffFlavour = indexOf (RiffFlavour::any);
        }
        // (0.194.0) A type that writes the ACOUSTIC lane (round seven's acoustic-led verses) switches it on.
        if (! round3Approaches (s.sectionType, ComposerLayer::acoustic).isEmpty())
            s.lane (ComposerLayer::acoustic).on = true;
    }

    const std::vector<SectionTransition>& sectionTransitions()
    {
        static const std::vector<SectionTransition> list {
            { noTransition, "Straight into the next block" },
            { "STOP", "Everyone hits the last bar's first beat together, then silence" },
            { "BREATH", "Everyone stops for the last beat" },
            { "SNARE ROLL", "Sixteenth snares from the and of three, getting louder" },
            { "DRUMS BUILD", "The last bar the drums alone, building eighths into sixteenths" },
            { "BASS ALONE", "The last bar the bass alone" },
            { "SILENT BAR", "The last bar silent (the singer alone)" },
            { "WALK DOWN", "The bass and guitar walk down a half step at a time into the next chord" },
            { "WALK UP", "The bass and guitar walk up a half step at a time into the next chord" },
            { "PINCH SLIDE", "The guitar's pinch harmonic sliding down over the last two beats" },
            { "MUTED LINK", "The last two bars palm-muted eighths, the keys and lead out" },
            { "SHORT BAR: 1 BEAT", "The last bar one beat long, the band hitting it together", 1 },
            { "SHORT BAR: 2 BEATS", "The last bar two beats long, the band hitting each beat together", 2 },
            { "SHORT BAR: 3 BEATS", "The last bar three beats long, the band hitting each beat together", 3 },
            // (0.144.0) From the owner's 61 song files (shapes only; our names).
            { "3+3+2 PICKUP, CUT ON THREE", "The band chugs two beats with the snare on 3+3+2, hits beat 3 together, then silence" },
            { "DOTTED-EIGHTH FILL", "The chords ring while the snare and toms hit every three sixteenths across the last bar" },
            { "RIFF ALONE BAR", "The last bar the guitar's riff alone, a kick and snare on its last two sixteenths" },
            { "BURST PICKUP", "Everyone on four sixteenths over the last beat, a snare fill under them" },
            { "SCALE RUN UP", "The bass and guitar run up the scale in sixteenths into the next chord, the snare rolling" },
            { "BAND EIGHTH RAMP", "The last two bars everyone on the next chord in eighths, the snare and toms on every eighth, sixteenths to end" },
            { "HALF-STEP PICKUP STABS", "Two power chords on the last beat, the root then a half step up, a crash on the last sixteenth" },
            { "HELD BAR", "The guitars ring one chord the whole last bar, the bass out, the drums keep time" },
            { "TREMOLO HOLD", "The root tremolo-picked over a held bass note for the last bar" },
            { "RIFF CUT SHORT", "Everyone stops after the last bar's twelfth sixteenth" },
            { "TWO SILENT BARS", "The last two bars silent" },
            { "DROP TO BASS AND KICK", "The last bar only the bass and the kick" },
            { "TOM CASCADE", "Four falling groups of tom hits across the last bar, high to floor" },
            { "STRINGS RUN, THEN HOLD", "The drums out, the keys running up in sixteenths then holding the chord, the band holding it" },
            { "HIT, TWO PUSHES, SILENCE", "A hit on the one, two stabs on the a of 2 and the e of 3, then silence" },
            { "SNARE BURST, HIT AND HOLD", "A burst of sixteenth snares on beat 2, then everyone hits beat 3 and holds" },
            { "LONG STOP, BELL COUNT-IN", "A chord held a bar, then a bar of silence with the ride's bell counting in" },
            { "UNISON EIGHTHS BAR", "The last bar the kick, snare and floor tom on every eighth with the band" },
            { "CYMBAL ROLL BAR", "The last bar the bass alone under hats, then crashes in sixteenths" },
            { "GROWING CHORD", "The last bar the guitar in sixteenths, its chord growing from two notes to five over toms" },
            { "KICK & SNARE ROLL", "The last half bar the kick and snare in turn on every sixteenth" },
            // (0.154.0) Round four, from the owner's 54 more song files (shapes only; our names).
            { "RISER INTO THE NEXT", "The last bar the guitar tremolos the next chord's root and the crashes swell, no kick or snare" },
            { "UNISON SYNCOPATED BAR", "The last bar everyone hits together on 1, the a of 1, the and of 2, the and of 3 and the a of 3" },
            { "CLAP BREAK", "The last bar the band out, claps on every beat" },
            { "DOTTED HITS, THEN A SILENT BAR", "Everyone on dotted eighths across the bar before last, then a silent bar" },
            { "THREE STABS AND A HOLD, TWICE", "The last two bars three eighth stabs, then the chord held to the bar line" },
            { "TIMPANI ROLL", "The band holds the chord while the floor tom rolls in sixteenths, getting louder" },
            { "HIT ON ONE, BASS FIGURE", "Everyone hits the last bar's one, then the bass alone walks up the scale into the next chord" },
            { "THREE BEATS OF SILENCE", "Everyone stops for the last three beats" },
            { "TRITONE HIT, RUNG BAR", "The last bar a power chord on the tritone struck once and rung, the bass under it" },
            { "CHORD ON ONE, SNARE PICKUP", "The chord struck on the one and held, a sixteenth snare pickup on beat 4" },
            { "GALLOP BAR, SNARE ON THE ANDS", "The last bar the guitar, bass and kick gallop, the snare on every and" },
            { "TWO HITS AND TOMS", "Hits on 1 and the and of 1, then the toms fall in sixteenths to the bar line" },
            { "PUSHED STOP", "Everyone pushes the next bar's hit onto the and of 4 and holds it, then silence" },
            { "HELD BAR, DRUMS PICK UP", "The band rings one chord the last bar, the drums out until a sixteenth pickup over beats 3 and 4" },
            { "STRINGS CLIMB, TOM ROLL", "The keys climb the chord in eighths over a floor tom roll, the band holding the chord" },
            { "HIT, THEN MUTED EIGHTHS IN", "A hit on the one rung two beats, then palm-muted eighths on the next chord's root" },
            { "DROP TO CLEAN, SNARE BUILD", "The last bar a clean picked chord, the bass out, the snare building eighths into sixteenths" },
            { "STOP, THREE-SNARE PICKUP", "A hit on the one, silence, then three snares on the last three sixteenths" },
            { "HITS ON TWO AND THREE, TOMS UNDER", "The band hits beats 2 and 3 while the toms roll sixteenths under them" },
            { "TOM RUMBLE BARS", "The last two bars the chord held each bar over toms on every sixteenth, ghosted" },
            { "HALF-STEP BURST BAR", "The last bar sixteenth bursts on the root, then a half step up, in turn each beat" },
            { "RIFF ALONE, TWO BARS", "The last two bars the guitar's riff alone" },
            { "UNISON SIXTEENTHS BAR", "The last bar everyone on every sixteenth, the kick with them, the snare on the beats" },
            { "SIXTEENTH SWELL, CUT SHORT", "The last bar everyone on sixteenths swelling, cut after the twelfth" },
            { "SIX-SIXTEENTH TURNAROUND", "The last bar a six-sixteenth cell twice, then a hit held to the bar line" },
            { "DROP TO KEYS AND LEAD", "The last bar only the keys and the lead" },
            { "CUT AT THE HALF BAR", "Everyone stops halfway through the last bar" },
            // (0.172.0) Round five (the owner's 12 songs; shapes only, our names).
            { "UNISON HIT BAR A HALF STEP UNDER", "The last bar everyone hitting together in threes and twos on the chord a half step under, the snare and toms on every hit" },
            { "A HIT, TWO SILENT BARS, KICK PICKUP", "One hit on the last two bars' first beat, then silence, then a lone kick on the last sixteenth" },
            { "TWO STABS AND A SILENT BAR", "The last bar two stabs on its first two sixteenths, then nothing" },
            { "HALF-BAR TOM FILL", "The band stops halfway through the last bar, the drums filling the first half on the snare and toms" },
            { "MUTED BREATH BAR", "The last bar only a palm-muted root in eighths, a snare on 1 and a hat on 3" },
            { "HIGH SOFT NOTES, BAND OUT", "The last bar the band out, four soft high notes held a beat each" },
            // (0.186.0) Round six (the owner's 25 songs; shapes only, our names).
            { "BAND HITS ON THE SNARE BUILD", "The last bar silent for half a bar, then everyone hits together on the snare's sixteenths" },
            { "MARCHING SNARE STOP, 2 BARS", "The band stops after one hit, the snare alone on a marching figure for the last two bars, claps on the beats" },
            { "STOP FOR ONE BEAT", "The last bar thinned to one hit rung three beats, a kick and an open hat, then a beat of silence" },
            { "ONE GUITAR'S SIXTEENTHS, TWO BARS", "The last two bars one guitar alone on the root in sixteenths" },
            { "STUTTERED STOP ON FOUR", "The last bar everyone hits 1, 2 and 3, a snare on the a before 2 and 3, beat 4 silent" },
            { "BAND IN ON BEAT THREE", "The last bar empty until beat 3, then the band and the kit in on eighths" },
            { "SNARE PICKUP ON THE AND OF THREE", "The band holds the last bar's one, the snare picks up from the and of 3 into the next" },
            { "SNARE EIGHTHS TO THE BAR'S END", "The last bar the band holds its chord, the snare on 1 then on every eighth from beat 3" },
            { "TOM SIXTEENTHS ON BEAT FOUR", "The kick, the toms and the snare together on the last beat's sixteenths" },
            { "ONE BAR OF THE RIFF ALONE, HATS HELD", "The last bar the guitar's riff alone with closed hats keeping the eighths" },
            { "KICK HELD A BAR, THEN THE RIFF ALONE", "The bar before last only the kick on the quarters, then the guitar's riff alone" },
            { "CHORD RUNG A BAR, LAST-16TH KICK PICKUP", "The last bar one chord rung, a lone kick on its last sixteenth" },
            { "UNISON HITS, THEN HELD SILENCE", "The bar before last everyone on the same hits (1, the and of 1, the and of 2, the and of 3 and 4), then a silent bar" },
            { "BAND HIT HELD TWO AND A HALF BEATS, RIDE PICKUP", "A hit on the last bar's one held two and a half beats, then the ride picks up on the eighths" },
            { "SNARE SIXTEENTHS ON THREE INTO THE CHANGE", "The last bar's second half a snare fill in sixteenths, the band holding the chord" },
            // (0.199.0) Round seven (the owner's 70 songs; shapes only, our names; an acoustic lane that's on strums with the band).
            { "CHORD TIED OVER THE BAR LINE", "The next section's first chord struck on the last eighth and held over the bar line, so the next section starts on a rest" },
            { "RING THE BAR, THEN SILENCE", "The bar before last one chord struck and rung the whole bar, then a silent bar" },
            { "BAND HIT, EMPTY BAR", "The bar before last a short hit on its one, then nothing until the next section" },
            { "SILENT BAR, HALF-BAR STRUM PICKUP", "A silent bar, then half a bar of silence and a two-beat strum in eighths into the next" },
            { "STOP AFTER TWO BEATS", "The last bar played to beat 2, a hit there, then two beats of silence" },
            { "HATS ALONE BREAK", "The last two bars only the closed hats on the eighths (a china on the first one, two splashes), a snare pickup on the last beat" },
            { "DRUMS ALONE, BLAST, THEN THREE CHORDS", "The bar before last the drums alone, kick and snare taking turns on the sixteenths; then three chords with the kit on 1, 3 and 4" },
            { "CHROMATIC POWER-CHORD FALL", "The last bar power chords falling a half step a sixteenth from an octave over the next chord's root down to it, toms falling under them" },
            { "PUSHED STRUM STUTTER", "The last bar a stuttered push (1, the a of 1, 2, the e of 2, the e and the and of 3), then sixteenths on 4 with the next chord" },
            { "OFF-EIGHTH KICKS INTO A STOP", "The last bar the band and the kick on the off eighths (1-and, 2-and, 3-and), one hit on 4, then silence" },
            // (0.216.0) Round eight (the owner's 67 songs; shapes only, our names).
            { "ROOT HELD, HALF-STEP NEIGHBOURS ON FOUR", "The last bar's chord held to 4, then a half step over, a half step under and back on the last sixteenths, toms under them" },
            { "SNARE AND TOMS TRADING SIXTEENTHS", "The last bar every sixteenth on the snare or a tom, no kick or cymbal, the band holding its chord" },
            { "BLUES WALK DOWN IN THREES", "The last bar the root held, then the guitar and the bass walking down the blues scale every three sixteenths, crashes and splashes with it" },
            { "TWO QUARTER HITS AND AIR", "The last bar two hits on 1 and 2, a whole step under the next chord and then on it, then two beats of air" },
            { "FOURTH DYADS CLIMBING ON THE DOTTED GRID", "The last bar the root, then four fourth dyads climbing a half step each on the dotted sixteenths up to just under the next chord" },
            { "TWO CHORDS IN THREE EIGHTHS, BASS ON THE ANDS", "The last bar two chords, three eighths each, this one and the next, the bass answering on the ands" },
            { "HELD CHORD, THREE STEPS UP ON TOP", "The last bar one chord rung, three high notes climbing on 2, 3 and 4 over it, the bass walking up and a small fill" },
            { "CHROMATIC BASS FALL INTO THE NEXT", "The last bar the bass falling a half step a sixteenth into the next chord's root, the snare and floor tom under it" },
            { "A BAR OF HITS, HALF A BAR OF AIR, EIGHTHS", "The bar before last five hits, then half a bar of air with the bass walking up, then eighths on the next chord" },
            { "OFF-BEAT STABS BAR, KICK AND CRASH WITH THEM", "The last bar every lane only on the off-beats (the and of each beat), the kick and a crash with them" },
            { "SIXTEENTH PAIRS ON EVERY BEAT", "The last bar the guitar and the bass on a pair of sixteenths each beat, the snare and floor tom on the eighths, no cymbal" },
            { "A BAR OF DYAD TREMOLO, THEN THE CHORD HELD", "The bar before last two dyads tremolo-picked in turn, then the chord struck and held, the snare and a crash on 1 and 2" },
            { "ALL-LANE SIXTEENTH CELL, KICK AND OPEN HAT QUARTERS", "The last bar the guitar, the bass and the keys on one sixteenth cell (root, root, the seventh and the octave high), the kick and an open hat on the quarters" },
            { "EIGHTHS TO BEAT THREE, THEN SILENCE", "The last bar the chord on the first five eighths, then silence until the next section, the kick and a crash only on 1" },
            { "THREE EVEN STRUMS FALLING", "The last bar three chords held five, six and five sixteenths, falling from the key's flat six to its five and four" },
            // (0.237.0) Round nine (the owner's 17 industrial songs; shapes only, our names).
            { "QUARTER-NOTE TRIPLET HITS INTO THE NEXT", "The last bar's second half three hits as quarter-note triplets, the kick and snare with them" },
            { "KICK AND OPEN HAT ON THE LAST EIGHTH", "Everything stops an eighth early; the next chord pushed onto the last eighth with a kick and an open hat" },
            { "KICK SIXTEENTHS FOR THE LAST HALF BAR", "The band plays on; the kick on every sixteenth for the last half bar, getting louder" },
            { "TWO BARS CLIMBING A HALF STEP", "The last two bars the band in eighths, the second bar a half step higher, the kick under every eighth" },
            { "FEEDBACK RING IN", "The last bar the band out but one high guitar note left to feed back, a soft crash and a held keys note" },
            { "KICK THREE, SNARE BURSTS", "The last bar the band and the kick on 1, 2 and 3, then a sixteenth snare burst on 4" },
            { "SNARE ON EVERY BEAT INTO THE STOP", "The last two bars the band, the kick and the snare on every beat, the last beat left silent" },
            // (0.244.0) Round ten (the owner's 56 songs; shapes only, our names).
            { "STOP BAR BEFORE THE NEXT", "The last bar every lane hits 1 and 2 together and stops, two keys stabs on 3 and 4 in the silence" },
            { "DRUM-DROP BAR", "The last bar the drums drop out while everyone else plays on" },
            { "FLAT-SIX LAUNCH, TWO BARS", "The last two bars on the key's flat six, the guitar and bass on a sixteenth figure, the kit coming in on a snare run" },
            { "THINNING ROLL BUILD", "The last two bars a snare roll that thins into groups of three over kick quarters, the keys out, the bass walking up to the five" },
            { "UNISON 3+3+3+3+4 BAR", "The last bar the band in unison on 3+3+3+3 sixteenths, then four sixteenths straight into the next" },
            { "TWO-BEAT PICKUP BAR", "The last bar's first two beats silent, then a pickup of eighths on the next chord with snare eighths" },
            { "TOM EIGHTHS UNDER A RINGING CHORD", "The last bar one chord struck and left ringing, toms on the eighths from beat 2, the bass walking into the next root" },
            { "KICK QUARTERS, THEN KICK AND SNARE QUARTERS", "The last two bars the kick on every quarter, the snare joining it on every quarter in the last bar" },
            { "PAIRED-SIXTEENTH BUILD BAR", "The last bar snare sixteenths in pairs, then four straight, over kick quarters" },
            { "BAND HITS FROM TWO-AND", "The last bar everyone hits together on every eighth from the and of 2" },
            { "KEYS GLISSANDO INTO THE DOWNBEAT", "Twelve short keys notes sweeping up two octaves over the last beat into the next downbeat" },
            { "EVERYTHING ON ONE, HELD", "The last bar every lane strikes its chord on 1 together and holds it the bar" },
            { "BALLAD TOM FILL BAR", "The band plays on; the last half bar a tom fill falling from the high tom to the floor" },
            { "ROOT SIXTEENTHS BUILD", "The last bar the guitar and bass on the root in sixteenths and the snare with them, all getting louder" },
            { "STOP, TWO HITS ON FOUR", "The last bar one hit on 1, silence, then two hits on 4 and its and on the next chord" },
            { "TWO BARS OF KIT ALONE", "The last two bars the drums alone, the kit's groove going on and a fill over the last two beats" },
            // (0.258.0) Round eleven (the owner's 61 more songs; shapes only, our names).
            { "BAND OUT FROM THREE-AND, THE BASS RINGS ACROSS", "The last bar the kick on 1 and the snare on 2 and 3, then everything stops from 3-and but the bass's root, left ringing over the bar line" },
            { "FLOOR TOMS, THEN A CRASH SIXTEENTH RUSH", "The last bar every lane out, floor toms on 2-a, 3-e and 3-and, then crash sixteenths rushing to the bar line" },
            { "KICK AND CRASH SIXTEENTHS, NO SNARE", "The last bar the kick and crash on every sixteenth, no snare, the guitar and bass on the root in sixteenths" },
            { "KICK AND CRASH EIGHTHS, NO SNARE", "The last bar the kick and crash on every eighth, no snare, the guitar and bass on root eighths" },
            { "SNARE AND CRASH ON ONE-AND AND TWO-AND", "The last bar the snare and crash on 1-and and 2-and, the kick on 1, 2, 3-and and 4-and, the bass on the next chord's root and fifth in eighths" },
            { "DOTTED KICKS INTO TWO SNARE SIXTEENTHS", "The last bar the kick in threes then eighths, the band on the kicks, the snare on 2 and 4 then two sixteenths into the next" },
            { "DRUMS OUT, THEN SNARE SIXTEENTHS FROM TWO-A", "The drums out a bar under a held root, then snare sixteenths from the a of 2 to the bar line, a crash on 4-and" },
            { "KICK AND TOM PAIRS, THEN THREE DOTTED HITS", "A bar of kick-and-tom pairs with the band on them, then a bar silent at first and three dotted hits on 3, 3-a and 4-and" },
            { "QUARTER HITS, THEN A TOM PICKUP", "A bar of band hits on every quarter with snare and crash, then one hit on 1 and a tom pickup on 3, 3-and and 4" },
            { "CHORD RUNG, THE CYMBALS KEEP TIME", "The chord struck once and rung two bars, no kick or snare, the open hat and ride keeping the eighths" },
            { "FLAT-TWO SIXTEENTHS IN UNISON", "The last two beats the guitar, bass and kick in unison sixteenths on the flat two of the next chord, the snare only on 2" },
            { "SNARE AND TOM EIGHTHS SWELLING, TWO BARS", "The last two bars the snare and floor tom on every eighth swelling from soft to full, the band re-striking the chord with them" },
            { "KICK AND SNARE IN UNISON SIXTEENTHS", "The last bar the kick and snare together on a broken sixteenth pickup, the guitar and bass on it too" },
            { "KICK QUARTERS ALONE, A BAND HIT ON FOUR", "A bar of kick quarters alone, then the kick on 1, 2 and 3 and the whole band hitting the flat six on 4" },
            { "TWO HELD CHORDS A HALF STEP APART, DRUMS OUT", "The drums and bass out, the five rung a bar and then the flat six a bar" },
            { "A SIXTEENTH ARPEGGIO BAR, THEN THE CHORD RUNG", "A bar of the guitars in sixteenths through the chord, then the next chord rung with a tom pickup on 4 and 4-a" },
            { "ONE HIT, THEN A LONE SNARE ON FOUR", "The last bar the whole band on 1, nothing on 2 and 3, the snare alone on 4" },
            { "SNARE AND TOM SIXTEENTHS, TWO KICKS UNDER", "The last bar the snare and toms in broken sixteenths, two kicks under them, the guitar's root muted on a pickup" },
            { "SNARE IN THREES, THEN A SIXTEENTH ROLL", "A bar of the snare in threes with a gap, then a bar of sixteenths, the guitar and bass chugging with it" },
            { "SNARE, THEN TOMS, THEN KICK SIXTEENTHS", "The last bar sixteenths passing from the snare to the toms to the kick under one held chord" },
            { "THREE BAND HITS ON TWO, THREE AND FOUR", "The last bar one chord held on 1, then the whole band with the snare and crash on 2, 3 and 4" },
            { "A BASS-ALONE BAR AFTER A TOM PICKUP", "A bar with a tom pickup, then the band out but the bass playing a riff alone, one crash on 1" },
            { "SNARE AND OPEN HAT QUARTERS, A HIT AND STOP", "A bar of the snare and open hat on every quarter with the kick between, then one hit on 1 and silence" },
            { "SNARE GALLOP ALONE, BAND OUT", "The last bar the band stops; the snare alone in a gallop with one kick on 1" },
            { "KIT IN EIGHTHS, A TOM ROLL TO THE CHANGE", "The kick, snare and floor tom together on every eighth over a bar and a half, then a tom roll to the change" },
            { "KICK AND TOMS IN THREES, A SNARE TAG", "The last bar the kick and toms together in threes, a snare tag at the end, the band holding one chord" },
            { "THE BASS SLIDES DOWN ALONE, A SNARE BREAK BAR", "One band hit, the bass alone sliding down by half steps and holding, then a bar of snare and kick breaks with guitar stabs on 2 and 4" },
            { "THREE DOTTED HITS, THEN SILENCE", "The last bar three band hits a dotted eighth apart from 1, then silence to the bar line" },
            { "KICK PAIRS UNDER A SIXTEENTH CHORD BURST", "The last bar kick pairs, the snare on 2 and 3, the guitar's chord in sixteenths from 3 to the bar line, a crash on the last sixteenth" },
            { "FOUR CRASH QUARTERS, THEN A HELD CHORD", "A bar of the band, kick and crash on every quarter, then one chord held a bar with the drums out" },
            { "SYNCOPATED HIT BAR, A LONE SNARE AND TOM ON FOUR", "A bar of syncopated band hits with the snare and crash on each, then silence but a snare and tom on 4" },
            { "BAND EIGHTHS FROM ONE-AND, TOMS WITH THEM", "The last bar every lane on the eighths from 1-and, the kick and floor tom with them, no snare" },
            { "TWO-BAR ROLL IN THREES", "Two bars of snare and toms in threes from a kick and crash on 1, the band holding one chord" },
            { "THREE DOTTED-QUARTER TOM HITS", "The last bar the snare and floor tom on three dotted quarters, the kick between, the guitar and bass with the toms" },
            { "TOM SIXTEENTHS, KICK PAIRS IN THE GAPS", "The last bar toms in sixteenths falling to the floor tom, the kick in pairs in their gaps" },
            { "CHORD PAIRS WITH THE SNARE, A SIXTEENTH RUN IN", "The last bar chord pairs with the kick, the snare on 1, 2-and and 4, then a sixteenth snare run into the next" },
            { "A BAR AND A HALF OF SNARE SIXTEENTHS", "Snare sixteenths for a bar and a half over the guitar's chugs, then the kick and crashes on 3, 4 and 4-and, the band on the next chord at 3" },
            { "ONE HELD HIT, THEN A HALF-BAR SNARE FILL", "One band hit with the kick and crash held two bars, hats counting the last bar, a snare fill in its second half" },
            // (0.268.0) Round twelve (the owner's ten new songs; shapes only, our names).
            { "THREE FALLING DOTTED HITS, HALF A BAR SILENT", "The last bar three chords falling on 1, 1-a and 2-and with the kick and crash, then half a bar of silence" },
            { "QUARTER-NOTE CHORD CLIMB, SNARE SIXTEENTHS ON THREE", "The last bar a chord on every beat climbing a half step at a time into the next, the kick and crash on 1, 2 and 4, snare sixteenths on 3" },
            { "KICK SIXTEENTHS, SNARE IN THREES, CHORDS CLIMB HALF STEPS", "The last bar the kick on every sixteenth, the snare in threes with a tom after each, chords climbing half steps on 1, 2 and 3" },
            { "KICK AND TOM EIGHTHS IN UNISON, SNARE ON FOUR", "The last bar the kick and floor tom together on the eighths from 1-and, the snare and crash on 4, three low notes falling under" },
            { "CRASH EIGHTHS, KICK AND SNARE ANSWERING", "The last bar the crash on every eighth, the kick and snare answering each other, the band stabbing with the kick" },
            { "SNARE AND CRASH ON EVERY BEAT, KICK PAIRS BETWEEN", "The last two bars the snare and crash on every beat with kick pairs between, the band on the quarters, two toms at the end" },
            { "BAND OUT, HATS IN THREES UNDER AN ARPEGGIO", "The last bar one snare-and-tom hit, then only hats in threes and the ride while a guitar arpeggio plays alone" },
            { "DOTTED-HALF CLIMB BY HALF STEPS", "The last two bars three chords a dotted half apart, each a half step higher into the next, with the kick and crash" },
            { "UNISON SCALE RUN INTO A DIMINISHED ARPEGGIO", "The last bar the band in unison up the scale in sixteenths, then up a diminished arpeggio from the fifth in eighths" },
            { "SILENCE, THEN ONE CHINA", "The chord cut after a beat with a tom pair, then silence but for one china on the last bar's 4" },
            { "DOMINANT EIGHTHS, ONE HIT, SILENCE", "The bar before the last the key's five chord in eighths, then one band hit on the last bar's 1 and silence" },
            { "HELD HIT, A KICK PAIR ON THREE", "One band hit held a bar, then a silent bar but for a kick on 3 and 3-e and a snare on 3-e" },
            // (0.297.0) Round thirteen (the owner's new songs; shapes only, our names).
            { "TOM RUN, HAT SIXTEENTHS, A HALF BAR OF SNARE SIXTEENTHS", "A bar of tom runs over the low pedal, then the hats alone for half a bar and snare sixteenths rising into the next" },
            { "HITS EVERY THREE BEATS ACROSS THE BAR LINES", "The last two bars three full-band hits three beats apart (kick, snare and crash), each rung to the next" },
            { "UNISON BURSTS, THEN DOTTED SNARES", "A bar of the guitar and snare in unison bursts with holes, then a bar of snare and china on the dotted quarters, the kick between" },
            { "HELD BAR, THEN THE ARPEGGIO ALONE UNDER TWO SHOTS", "A soft chord rung a bar with one kick, crash and china, then a guitar arpeggio alone under two crash-and-snare shots" },
            { "UNISON SIXTEENTH SLAM IN THE BACK HALF", "The last bar's second half the kick, snare, china, guitar and bass on every sixteenth together, the guitar climbing by half steps" },
            { "SNARE ON ONE AND THREE, KICK AND CRASH ON THE ANDS", "A tom roll bar, then the snare on 1 and 3 and the kick and crash on the ands, the band in two pairs, a half step above then the root" },
            { "ONE HIT, THEN A BAR OF SNARE SIXTEENTHS", "One band hit and a bar of hats alone, then a bar of rising snare sixteenths over kick quarters, the band silent" },
            { "TWO PUSHED HITS, A SILENT BAR, A TOM ON FOUR", "Two hits of the next chord on 1-and and 2 with the kick and crash, then a silent bar but for a floor tom on 4 and a bass pickup" },
            { "THE WHOLE KIT IN EIGHTHS, A CUT ON TWO", "A bar of kick, pedal hat and floor tom on every eighth, then a thinner bar with a snare on 4-and, one chord rung over both" },
            { "TWO-BAR UNISON BREAK ON THE LOW ROOT", "Two bars of the guitar, kick and snare alone in one rhythm on the low root, the bass and keys out" },
            { "ONE HIT, TWO QUIET BARS, A SWELLING SIXTEENTH BAR", "One held hit, quiet eighths without the drums or bass, then a bar of chord sixteenths swelling with a snare roll" },
            { "CRASH PAIRS, THEN A TOM RUN UP", "The last bar crash-and-snare pairs on 1-and and 2-and with the band, then a tom run up in sixteenths with the keys running up the scale" },
            { "FOUR PAIRS ON THE DOTTED EIGHTHS, THEN A GAP", "A bar of low eighths with a high double, then four sixteenth pairs a dotted eighth apart climbing by half steps, then silence" },
            { "SNARE ROLL ACROSS THE BAR LINE, THE RIFF ON THREE", "The last bar one hit, a snare on 2, then snare sixteenths from 3 under the guitar's high chord-tone eighths" },
            { "ONE HIT, TWO SIDESTICK CLICKS, THEN IN", "The last bar one short figure on 1, then only the sidestick on 2 and 3 and nothing on 4" },
            { "TWO-BAR SNARE TURN INTO A STOP", "The last bar a snare figure on 2-and, 3-e and 3-a and four snare sixteenths on 4 while the band's last hit rings" },
            { "BURST, THEN THE BASS ALONE", "The last bar a burst of the root and flat two in the first half with the kit, then the bass alone" },
            { "THREES OF SIXTEENTHS TO THE LAST HIT", "The last bar the snare and tom in threes of sixteenths with the kick in the gaps, the guitar and bass on root sixteenths" },
            { "QUARTERS, A STOP ON THREE, BELL HITS, IN AT THE HALF BAR", "Quarters stopping after 3, a bar of bell and ride hits with a bass pickup, then the band in again at the half bar" },
            { "OFF-BEAT KICKS UNDER SNARE QUARTERS", "The last bar the kick on every off-beat eighth under snare quarters, open hats on the ands, a short low figure in the second half" },
            { "KICK AND TOM EIGHTHS, CUT AT THREE-AND", "A bar of band and kick eighths, the guitar falling to the flat seven, then kick and floor tom eighths stopping at 3-and with two snares" },
            { "CRASH HITS, THEN THE BAND OFF THE ONE", "A bar of crash-and-snare hits on 2, 3, 3-and and 4 over the guitar's eighths, then a bar with beat 1 empty, the band back on 1-and" },
            { "SNARE ON ONE, TWO, THREE, TOMS, CRASH ON THE PUSH", "The last bar snare quarters, two toms, then the kick and crash on 4-and pushing the next chord in" },
            { "HELD CHORD, THE KICK DOUBLING EVERY TWO BARS", "One low chord held two bars while only the kick plays, faster every half bar up to sixteenths, the bell on each half" },
            // (0.305.0) Round fourteen (the owner's 29 songs; shapes only, our names).
            { "A SIXTEENTH-TRIPLET CHROMATIC FALL ON THREE AND FOUR", "The last bar's second half six power chords in sixteenth triplets falling a half step each from the flat five to the flat two, a snare and tom on each" },
            { "FOUR DOTTED-EIGHTH UNISON HITS", "The last bar four band hits a dotted eighth apart (a half step up, a minor third up, the root twice), kick, snare and crash on each" },
            { "THE BAND SWELLS ON ONE CHORD IN SIXTEENTHS", "The last bar every lane on the next chord in sixteenths, the snare with them, all swelling in loudness into the next block" },
            { "A BAR OF TOM SIXTEENTHS, THE BAND RINGS", "The last bar three toms on every sixteenth, no kick, snare or cymbal, the band's first figure then ringing" },
            { "TWO BARS OF SIXTEENTH WALL, A CHORD A BAR", "The last two bars every lane in sixteenths, a chord a bar (the chord, then a flat six up), kick sixteenths and snare eighths" },
            { "ONE HIT, THEN A BROKEN SNARE-AND-TOM BAR", "One band hit and a bar of kick, ride and a late snare, then a bar of the drums alone on a broken snare and tom figure" },
            { "KICK AND SNARE ON EVERY BEAT, THEN SNARE EIGHTHS INTO SIXTEENTHS", "A bar of kick and snare on every beat, then snare eighths into rising sixteenths, the band's chords on each beat" },
            { "ONE KICK, THEN SNARE AND CLAP ON FOUR", "The last bar one kick on 1 and nothing until a snare and clap on 4, the band holding" },
            { "TWO BARS OUT, THEN A SNARE AND FLOOR-TOM BURST", "One kick and crash, the keys alone for a bar and a beat, then snare and floor tom together and toms down into the next block" },
            { "HELD CHORD, KICK QUARTERS, A SNARE PICKUP", "Three eighth hits and two toms, then one chord held a bar over kick quarters and a snare pickup on 4" },
            { "TOMS AND KICKS FROM TWO-A OUT OF SILENCE", "Two silent bars but for the drums coming in on 2-a of the last: toms, kicks and snares in a broken run into the next block" },
            { "A HIT, A BAR AND A HALF OF AIR, SNARE AND TOM ON FOUR", "One band hit with kick and crash, a bar and a half of nothing, then a tom and a snare with a crash on 4" },
            { "HAT PICKUP OUT OF SILENCE", "Two silent bars, then two closed hats and an open one leading into the next block's downbeat" },
            { "FLOOR-TOM QUARTERS BUILD, STOPPING ON TWO-AND", "A bar of floor-tom quarters and toms over muted eighths, then the band and toms on three eighths and silence from 2-and" },
        };
        return list;
    }

    std::optional<SectionTransition> sectionTransitionNamed (const juce::String& name)
    {
        if (name.isEmpty() || name.equalsIgnoreCase (noTransition))
            return std::nullopt;
        for (const auto& t : sectionTransitions())
            if (t.name.equalsIgnoreCase (name))
                return t;
        return std::nullopt;
    }
}
