# Changelog

Each version's notes appear on its GitHub Release page.

## 0.337.0

The PR7-S mark made to pop, and the studio's 7S tile on every song in the Hub (the owner asked).

- **The mark in NEON** on the Hub and the studio's transport bar: the letters lifted off the panel by a deep shadow, the 7 a lit tube in the family's pink-to-orange with a glow round it, and a speed streak under the letters.
- **The subtitle in FIRE** ("HUB - RECORDING STUDIO" and "RECORDING STUDIO"): larger, in the family's gradient with a pearl rim and a glow, and with room between it and the mark.
- **The Hub's song list** shows the 7S tile (the app's icon) beside each song, in place of the plain white page.

## 0.336.0

**PR7 TUNE: live pitch correction on any channel.** The last of the ideas from ML Studio: its vocal tuning is SnapTune (by NicoFerni, AGPL-3, the same licence as the studio), and SnapTune 2.4.0's engine is now one of the studio's own effects. It's first in every insert menu.

- **What it does:** whatever plays through the channel is pulled onto the scale as it plays, from the hard "robot" snap (RETUNE SPEED 0) to gentle correction, with HUMANIZE for held notes, NOTE TRANSITION, KEEP VIBRATO (or add one), FORMANT, MIX, a VOICE type and MIDI target notes. SnapTune's eight factory presets are its programs (Hard Tune, Melodic Trap, Natural, Subtle Polish, Deep Robot, Bright Pop, Hard Tune Vibrato, Smooth Glide).
- **Two modes:** STUDIO keeps the singer's formants (each cycle of the voice moved, not stretched) and runs about 62 ms behind; the studio's delay compensation lines it up with the rest. LIVE runs about 3 ms behind, to hear yourself in tune while recording.
- **It starts on the song's key** (major or minor) when you add it; change it in its window.
- **ORACLE and PR7 TUNE:** ORACLE edits a take already recorded, note by note; PR7 TUNE corrects whatever plays, live. ORACLE's SOUND ENGINE has a third choice, **PR7 TUNE**: edited notes made by PR7 TUNE's method instead of the stretcher. It keeps short notes crisp and the voice's character. Notes with a formant change still use the stretcher.
- Its window is the plain list of its controls for now (no picture of the pitch yet).

## 0.335.0

**A better note reader for Audio to MIDI, and six stems.** Ideas from ML Studio (Michael Lane's open-source studio, GPL-3), checked against what we had before taking them.

- **Several notes at once now uses dettato.** KobiMusic's dettato transcriber (Apache 2.0) replaces Basic Pitch for chords, guitars and keys: the clip menu's "several notes at once", and the Other stem (and the new Guitar and Piano stems) after Separate Stems. Tested on 12 songs it had never heard (from the Slakh2100 test set, each with distorted or overdriven guitar), it found 73% of the notes at the right time and pitch; Basic Pitch found 40%. It's slower: on a four-core processor about 6 seconds for every 8 seconds of sound (a three-minute song takes about 8 minutes, or 4 with FASTER, which reads every 4 seconds instead of every 2 and was just as accurate on the song we checked). A graphics card is much quicker. Its model (82 MB) comes with Separate Stems' DOWNLOAD; until it's downloaded, Basic Pitch is used as before.
- **SIX STEMS.** A new switch on SEPARATE STEMS: the guitar and the piano come out on tracks of their own too (Demucs v4's six-source model, MIT), so a guitar part goes to MIDI without the keys in it. The Other track is what's left, and the six still add up to the mix. Its model is 115 MB, with the same DOWNLOAD.
- **DOWNLOAD THE NEW MODELS:** the page offers just the two new models when the others are already there; separating with four stems doesn't need them.

What stays: our stem separation (its vocal model measured about 5-6 dB cleaner than the plain Demucs model ML Studio uses), and ADTOF for drums to MIDI (dettato's drum model was measured too: a tie overall, and ADTOF is better on snares and toms).

## 0.334.0

- **The progress box moves while a song closes or opens.** The box showed its first step ("unloading Drums's plug-ins (1 of 34)", 0%) until the job was over. The studio draws the box while it's busy unloading or loading plug-ins, when nothing else can run. Windows drawn with the graphics card only paint when the next screen frame comes round, and no frame comes while the studio is busy, so the box never changed. The box now always draws with the processor, which paints straight away. DRAW WITHOUT THE GRAPHICS CARD still sets every other window as before.

## 0.333.0

**LINK TEMPO now changes the loop you put in the song, not only what you hear in the MediaBay.** Until now LINK TEMPO stretched the preview only: a loop dragged into the song (or placed with USE IT or a double-click) played at its own tempo, so a 120 BPM loop in a 100 BPM song came out the same with LINK TEMPO on or off.

With LINK TEMPO on, a loop placed from the MediaBay or the Media rack is now warped to the song: it fills as many beats as it holds (a two-bar loop at 120 fills two bars at 100), its two ends pinned by warp markers, stretched with the time-stretch algorithm chosen for new clips. Its tempo comes from where LINK TEMPO's preview takes it: the file's own tags, a "120bpm" or a fitting number in its name, else heard. Because it's warped, it follows the song if you change the tempo later, and RESET WARP in the part menu puts it back to its own speed.

With LINK TEMPO off, or for a hit with no tempo found, the file is placed as it is, as before. Files dragged in from outside the studio are placed as they are.

## 0.332.0

**The MediaBay keeps your search.** Clicking back to the studio and opening the MediaBay again (F5) used to bring it back empty: closing it threw the window away, search, filters and results with it. Now it's hidden and shown again as you left it, for the whole session.

**LINK TEMPO works on loops the MediaBay had no tempo for.** LINK TEMPO stretches a loop to the song's tempo only when it knows the loop's tempo, and it knew it only from tags inside the file or a name with "bpm" in it ("Beat 120bpm"). A loop called "Rock Beat 120" or "Groove_A" had none, so it played as it was. Now, when LINK TEMPO is on and no tempo is known:

- a number of its own in the name (60 to 200) is taken when the loop's length is a whole number of beats at it;
- else the tempo is heard: the loop's hits are found and the beats counted, the same way TEMPO DETECTION works, and the nearest whole number of beats sets the tempo.

A line over the waveform says what LINK TEMPO did ("LINK TEMPO: 120 BPM (FOUND BY EAR) TO THE SONG'S 100 BPM"), or that no tempo was found. Hits shorter than half a second and files over a minute are left as they are.

## 0.331.0

**Closing no longer seems to freeze behind a plug-in window.** Your log showed the studio didn't hang while closing: it never started closing. The song had unsaved changes, so the X asked "Save the song?", but that question opened underneath the PR7-K window you had open. Plug-in windows are kept above the studio so they don't vanish behind it, and that put PR7-K over the question too. The studio was waiting for an answer you couldn't see, and every click went to the hidden question, so it looked frozen.

- Question boxes (Save the song?, and every other question or message) now always open above every window, plug-in windows included.
- While a question or progress box is waiting, plug-in windows stop staying on top, so a click anywhere brings the box forward.



A speed pass over the whole studio (three reviews: the audio engine, the studio's own work between your clicks, and the screen). Nothing you hear or see changes; less work is done to get there.

- **Edits on songs with ORACLE-edited vocals:** every edit checked each edited recording once per clip (a comped vocal of 200 clips: 200 disk checks and 200 walks through the song). Now once per recording, and the AI voice model's file is looked for on the disk at most once a second.
- **Undo and redo:** they copied all of the song's automation twice on every step. The step's automation is now shared, copied only when a lane's shown state differs.
- **The master's automation** is no longer copied on every edit when it hasn't changed (the tracks' already weren't), and the old tempo and bar maps are freed after the audio engine is let go, not while it waits.
- **Dragging** on the tempo row, with DRAW / MUTE / ZOOM boxes, on automation lanes and drawing a note in the MIDI editor: only the strip being changed is drawn again (each mouse move redrew the whole arrangement or editor).
- **ORACLE:** moving the mouse over the segments redraws only the segment strips (it redrew the whole editor), its drawing does only the part asked for, and its tempo is no longer worked out again for every segment drawn.
- **The MediaBay** redraws its header only when its words change while scanning (it was 20 times a second).
- **Saving** a song with ORACLE edits writes its segments in one pass (thousands of segments took a walk through the list for each one).

## 0.329.0

- **Double Speed and Half Speed for MIDI.** If a musician recorded his MIDI with his song set to 200 BPM and yours is at 100, his parts land in your song at half speed. Right-click one of his parts (or several selected ones) and choose **Speed > Double Speed From Bar 1 (Recorded at Twice the Tempo)**. Each part plays in half as many beats, so at your 100 BPM it sounds the way he played it. Its start moves too, so a part that began at bar 9 of his song now begins at bar 5 of yours, lined up with the rest. Pitches, velocities and pitch bends don't change. One undo step.
  - **Speed > Double Speed (Half as Long)** and **Half Speed (Twice as Long)** do the same but keep the first selected part where it starts (the others keep their distance from it, scaled).
  - **Half Speed From Bar 1 (Recorded at Half the Tempo)** is the other way round: for MIDI recorded at 50 BPM into a song at 100.
  - In the MIDI editor, **CONVERT > Speed** does it to the selected notes, counted from the first of them; the part grows to the next bar line if they run past its end. With no notes selected it does the whole part.
  - In KEYS (MIDI category): **Double Speed (Half as Long)** and **Half Speed (Twice as Long)**, with no keys given, for the Stream Deck. They work on the MIDI editor's selected notes, else the parts selected in the arrangement, else the whole part open in the MIDI editor.
  - Audio clips and frozen tracks are left alone (time-stretch audio with the SELECT tool's Time Stretch sizing).

## 0.328.0

- **AUTO KEY in ORACLE: set a key and the whole vocal fits into it**, the way Auto-Tune Pro's automatic mode works, instead of moving notes one by one. Turn on AUTO KEY at the top of ORACLE's panel (it finds the notes first if they haven't been found). Every note is pulled onto the nearest note of the key while it plays. Nothing is moved by hand, and the take itself is never changed.
  - **KEY:** SONG KEY (the song's key where the clip plays; it follows the chord track and the SECTIONS row's keys, so a key change re-tunes the take), CHROMATIC (the nearest semitone), or any of the 30 keys.
  - **RETUNE SPEED** (0-400 ms): how fast a note is pulled onto its note. 0 snaps at once and flattens the vibrato, which gives the hard, robotic sound. 10-50 ms suits a modern pop vocal. 100 ms and slower only pulls the note's centre and leaves its vibrato and scoops.
  - **HUMANIZE:** long held notes are pulled more slowly than quick ones, so they keep a little natural drift.
  - **FLEX-TUNE:** a note sung well away from the key's note is left more alone (a deliberate bend or blue note stays). Notes already near their target are still corrected. OFF corrects every note.
  - **NATURAL VIBRATO:** the singer's own vibrato turned down (OFF flattens it) or up.
  - Your own segment edits still work and come first: AUTO KEY tunes what they leave. To fix a note sung on the wrong scale note, move that segment near the right one and AUTO KEY lands it.
  - The display draws the corrected line, with the sung line faint under it. Every change is one undo step and is saved with the song. BYPASS and RESET work as before.
  - The rules are our own, made to behave like Auto-Tune's controls. A note changes at once on a jump of more than a semitone, and only after 20 ms of being nearer another note on a smaller move, so a vibrato doesn't flicker between two notes.
  - It works on the recording, not live while you sing. You hear it as soon as it's turned on, through the same pitch shifter (or the AI voice engine) as ORACLE's other edits.

## 0.327.0

- **ARCHITECT works with an empty chord track, from your riff alone.** A SECTIONS block with no chords on the chord track but a riff of its own (+ MY RIFF) is built over the chords read from that riff, in the riff's key when the song has none set. This now holds everywhere a block is built: BUILD in ARCHITECT (with + CHORD TRACK off nothing is written onto the chord track), ROLL MUSIC in the block editor, changing a built block's TYPE, and a blueprint's BUILD THE MUSIC. Before, everything but ARCHITECT's own page quietly did nothing without chords on the chord track.
- ARCHITECT aimed at such a block switches CHORDS FROM to MY RIFF by itself.
- A block with neither chords nor a riff: ROLL MUSIC says so instead of doing nothing.

## 0.326.0

- **A studio update no longer puts PR7-K, PR7-D and PR7-G back beside the studio** when it finds them somewhere else (your G:\Paragon Studio\Plugins). UPDATE NOW used to copy the whole zip into the studio's folder, Backline included, so the copies you deleted came back and the UPDATES page listed each one twice. Now each part of the zip is copied on its own, and a Backline plug-in found outside the studio's folder is left out (the UPDATES page updates that copy where it is). The session log names what was left out. A fresh unzip still has all three.

## 0.325.0

- **The Hub opens maximised** on the screen the studio is on (the middle one of your three), not as a small window in the middle. Its title bar now has minimise and maximise keys too, so you can still make it smaller; un-maximised it goes back to the old centred size.

## 0.324.0

A speed pass: three reviewers read the engine, the message thread and the screen, and each finding was checked before anything changed. Nothing here changes how anything sounds or looks.

- **ORACLE's BREATHS and "S" SOUNDS sliders don't redo the pitch edits.** Each step of the drag used to run the whole pitch-shift again. Now the pitch-edited sound is kept, and a slider step only scales it. A pitch edit still renders again, once.
- **The sections' chords are looked at only when something changed.** After every edit, the studio compared every block's chords with what it saw last, to rewrite music whose chords changed. Now it skips that when neither the chord track nor the blocks have moved. When it does look, it works out the chords' lengths once for all blocks, not once per block.
- **Delay compensation copies only the tracks it holds back.** Once any plug-in was late, every track's sound went into the delay history each block. Now only a track that waits on some path does. A track that starts to need it starts from silence.
- **The Channel Strip's side chain rests while the gate and compressor are off.** With only SAT, COLOUR or WIDTH on, the strip still copied and filtered the sound for a detector nobody was listening to. It now stops 30 ms after both are off and starts clean when one comes back.
- **Finding a moved plug-in walks the plug-in folders once,** not once per missing plug-in, and the folder list is kept until the scan settings change.
- **The UPDATES page lists the plug-ins only when you open it** (or a check runs), so the Hub doesn't look through the plug-in folders on every start.

The compressor's and gate's own maths (a log and an exponential every sample) is PR7-C's code; a note went to PR7-C's chat to make that faster there, and the studio will copy the change back.

## 0.323.1

The UPDATES page talks only about the studio.

- A plug-in updated in place now says "Updated: the studio uses the new version the next time it loads it". One put in place when the studio closed says "this is the new version". The old notes told you to rescan in another program; that's gone.
- PLUGINS shows the new version number straight after an update, with no rescan. The studio writes the new number into its own list of scanned plug-ins; nothing is loaded to do it.
- A copy that another program is holding still waits, and asks you to close that program first.

## 0.323.0

**CHECK FOR UPDATES is now an UPDATES page that updates the studio and every Paragon plug-in on your computer.** It works like PR7-U's page, for the studio's side of the family.

- **One row per app.** The studio first, then every Paragon plug-in it finds: the ones in PLUGINS' list, the Backline, and any `Paragon PR7-...vst3` in your plug-in folders (G:\Paragon Studio\Plugins included). Each row shows the app's tile, its name, what it is, the folder it's in, and a pill: INSTALLED, UPDATE, CHECKING, DOWNLOADING, AFTER THE STUDIO CLOSES or UPDATED TO. Rows with a newer version have an UPDATE key, and every row has a menu: What's New, Show in Its Folder, Open the Release Page, Download the Zip Only.
- **What's new** for the selected row is shown at the right.
- **At the foot:** how many updates are out, CHECK NOW and UPDATE ALL. UPDATE ALL does the plug-ins first and the studio last, because the studio's own update closes it and starts it again.
- **The key** beside SETTINGS is now called UPDATES. After a check finds something it lights up with the count, for example UPDATES (3). The once-a-day check when the Hub opens now covers the plug-ins too.

**Each plug-in is updated in the folder it's already in.** Nothing is copied anywhere else, so nothing is doubled up. The version shown is read from the plug-in's own folder, so it's right even before your DAW rescans.

**Plug-ins in use can't be replaced until they're let go.** Windows locks a plug-in's file while a program has it loaded, and the studio keeps every plug-in it loaded until it closes (since 0.80.1, to stop the freezes in your earlier logs). So:
- **Not loaded in this session:** the plug-in is swapped straight away.
- **Loaded here, or held by another program such as your DAW:** the new version waits in Documents\Paragon PR7-S\Updates and is put in place once the studio closes. **RESTART TO FINISH** does that now: the studio closes, the plug-ins are copied in, and the studio starts again. Closing the studio any other way does the same copy.
- **At the next start**, the page tells you what was updated. If another program still had a plug-in open, it tells you that one wasn't updated: close that program and press UPDATE again. What happened is in update log.txt in that same folder.

**Can't be checked here:** the copy on Windows itself, and whether Windows refuses to move a plug-in folder that a DAW has loaded. That refusal is how the studio tells a plug-in is in use. Swapping folders, the waiting copies and the next start's report are tested here on Linux.

## 0.322.0

**The Inspector's insert names are the same size as the instrument's name.** The insert slots are now as tall as the instrument key, so their text matches it. Four inserts show at once; scroll the list to see the other twelve.

## 0.321.0

**A section moved onto music no section covers now replaces that music instead of playing on top of it.**

Before, if you dragged a block into a stretch of the song that had music but no block over it, the block's music was laid over what was already there. That meant two drum beats on the same track, two riffs at once. Music outside the blocks was left in place even where a block now landed.

Now:
- Where a block lands, only that block's music plays there. The music that was under it is taken out.
- Music either side of where it lands stays where it was.
- The same holds with ARRANGE ONLY on, and when a block is pushed later into music by another one.
- Undo brings the music back.

## 0.320.1

**The ARRANGE ONLY key is always on the SECTIONS row.** In 0.320.0 it only showed when the track list was wide, so at the usual width it was hidden.

- It now comes before FIND SECTIONS and BLUEPRINTS.
- When room is short it reads ARRANGE, and the KEY box shrinks to make room for it.
- It lights while the switch is on.

## 0.320.0

**ARRANGE ONLY on the SECTIONS row** (you asked: blocks laid over music that's already written, moved and duplicated like an arranger, without the chords changing anything; and the key changed without the chords moving). One switch for the whole song: **ARRANGE ONLY** on the SECTIONS row's header (also in the row's right-click menu).

While it's on, the blocks are labels over the music:

- **A new block moves nothing.** It starts at the bar you put it on (inside another block: straight after it) and runs as long as you asked, or up to the next block. The music under it stays where it is.
- **Dragging a block** takes its music and its chords with it, as before. **Duplicating** copies them.
- **Making a block longer or shorter** moves only its end. Nothing after it is pushed, and no music is cut out.
- **Deleting a block** removes only the label. The music stays.
- **Changing chords never rewrites notes.** Your MIDI stays as you played it.
- **The writing tools are off:** section types, Into the Next, ROLL MUSIC, blueprints' BUILD and opening a block in ARCHITECT. ARCHITECT goes back to its own chords and length.

**Songs brought in from your other DAW** (DAWproject import, and Import Tracks from Project) start with ARRANGE ONLY on. New songs start with it off. Switch it off and the blocks write music again as before.

**Changing the key without moving anything.** The SECTIONS row's KEY menu now has two groups:

- **CHANGE THE KEY AND MOVE THE MUSIC INTO IT** is the old way: the chords and notes move into the new key.
- **CHANGE THE KEY ONLY (KEEP THE CHORDS AND NOTES)** sets the song's key (the scale strip, KEY CHECK, the suggestions) and leaves every chord and note as written.

Under ARRANGE ONLY the key-only group comes first, and a block's own key in the section editor keeps the music too.

## 0.319.0

**More harmony layers on LEAD GUITAR** (you asked: "like a sixth above the riff"). Five more, after 0.318.0's. Like the others they follow whatever riff the GUITAR lane plays, and they're offered after every section type's own lead options.

- **SIXTH ABOVE THE RIFF:** the riff as single notes a sixth higher, the key's own sixth over each note (minor or major, whichever is in the key there). Sweeter and more open than the third.
- **TWIN SIXTHS:** the riff on LEAD GUITAR's first track and the sixth above it on its second. On your two Octave Guitar tracks that's a twin-guitar harmony in sixths; on one track you hear both.
- **FOURTH ABOVE THE RIFF:** the riff a fourth higher (on the one note of the key without a plain fourth, its sharp fourth). Hollow, the old-metal sound.
- **TENTH ABOVE THE RIFF:** the third above the riff an octave higher: the harmony floating well over the wall of guitars.
- **THIRD AND FIFTH ABOVE THE RIFF:** both together on every note: a three-voice harmony stacked on the riff.

The LEAD lane's OCTAVE LAYER tone is chosen for these too. Checked by tests (every note the right interval, in the key where the riff is); not heard here.

## 0.318.0

**More octave ideas on LEAD GUITAR** (you asked: "like a harmony a third above the riff"). Five more layers, after the four from 0.317.0. Each follows whatever riff the GUITAR lane plays, as those do, and they're offered after every section type's own lead options too.

- **THIRD ABOVE THE RIFF:** the riff as single notes a third higher: the key's own third over each note (a minor or major third, whichever is in the key there), an octave over the low string. A harmony guitar.
- **THIRD ABOVE, IN OCTAVES:** that third as octave shapes (the harmony doubled an octave up).
- **FIFTH ABOVE THE RIFF:** the riff a fifth higher, the key's own fifth (a flat fifth on the one note of the key that has no perfect one): darker and heavier.
- **TWIN THIRDS:** the riff on LEAD GUITAR's first track and the third above it on its second. With your "Octave Guitar L" and "Octave Guitar R" tracks that's a twin-guitar harmony across the two sides; on one track you hear both.
- **HIGH POWER CHORDS ON THE RINGING HITS:** the riff's ringing hits as power chords (root, fifth and octave) up over the low string's octave, rung to the next.
- Chromatic notes in a riff (one not in the key) get a minor third, or a perfect fifth, over them.
- The tones: the thirds and the fifth suggest OCTAVE LAYER, TWIN THIRDS and the power chords WIDE LAYER.
- **Not checked here:** how they sound with your guitars; that needs your ears.

## 0.317.0

**SOLO GUITAR and the octave layers** (what you asked for: the rhythm guitars doubled by the same riff as octave shapes, the trick heard on so many big choruses). ARCHITECT's LEAD lane is split in two.

- **SOLO GUITAR** (a new lane under LEAD GUITAR): every solo. Its menu is the SOLO STYLE list (your favourites and recent, MORE SOLO STYLES... for all of them), and it switches on by itself when you pick the SOLO section. It gets the solo tones (SOARING LEAD, SHRED LEAD, BLUES LEAD, AMBIENT LEAD, TWIN LEAD) and finds tracks named Solo Guitar or Solo.
- **LEAD GUITAR** (the old LEAD lane): the section types' own lead parts and the six lead lines as before, plus four **octave layers** that follow whatever riff the GUITAR lane plays (any riff kind, a section type's riff, a shared option, MY RIFF, its locked bars and its hand-over into the next block):
  - **OCTAVE DOUBLE:** every hit of the riff as an octave shape (the root and its octave, the string between muted) an octave over the low string; the palm-muted chugs palm-muted.
  - **HIGH OCTAVE DOUBLE:** the same an octave higher, bright over the wall.
  - **OCTAVES ON THE RINGING HITS** (what LEAD GUITAR starts on when you switch it on): only the riff's open, ringing hits, each held right up to the next; the chugs left to the low guitar.
  - **OCTAVES ON THE ACCENTS, RUNG:** an octave shape two octaves over the low string on the riff's accents (its open hits, held notes and each bar's first), rung over the chugs between.
  They're in LEAD GUITAR's style menu, and offered after the own lead options of every section type that has them.
- **Your octave tracks:** LEAD GUITAR plays on every track with OCTAVE in its name, the way the rhythm lane finds your rhythm guitars: tracks called "Octave Guitar L" and "Octave Guitar R" both get the octave part (the Hub's ARCHITECT TRACKS: LEAD GUITAR's usual names are now Lead Guitar, Octave Guitar, Octave with EVERY MATCHING TRACK on). If you'd saved your own lead names, Octave Guitar and Octave were added to them once; take them out there if you don't want them.
- **LEAD GUITAR's tones** (PR7-G, as the other guitar lanes): OCTAVE LAYER (evened out, a small room, no echo: the double stays locked to the riff), WIDE LAYER (a doubler and a plate for ringing octaves) and LINE LAYER (a short ducking echo for the lead lines). Like every tone, they set PR7-G's effects, not its amp's gain. A tone you'd chosen for LEAD before is now SOLO GUITAR's, and LEAD GUITAR starts on AUTOMATIC.
- **Your songs:** a song or a built section whose LEAD played the whole solo opens with it on SOLO GUITAR: the same notes, on the same track, and a chord change rebuilds it as the solo. Blueprints' Solo blocks put their solo on SOLO GUITAR too.
- The shapes are our own rule (each hit's lowest note and the octave over it), not taken from any song. **Not checked here:** how the doubles sound with your guitars; that needs your ears.

## 0.316.0

**ORACLE's AI voice engine** (the last of the three PitchNet ideas you chose). ORACLE's panel has a SOUND ENGINE row: **STRETCHER** (how edited notes were made until now) or **AI VOICE**.

- **What it does:** an AI voice engine (OpenVPI's PC-NSF-HiFiGAN, the same one PitchNet uses) sings each edited note again from the singer's own sound (its vowels, breath and tone, read from the recording) at the new pitch. A stretcher shifts the old sound, which starts to sound phasey and robotic on big moves; the voice engine makes it again instead. Unedited parts stay the recording itself, sample for sample, as before.
- **Download:** the first time you click AI VOICE, ORACLE asks, then downloads it (56 MB) into the stem models folder with its notice. **Its makers allow it for non-commercial use only** (CC BY-NC-SA 4.0): not for songs you sell or are paid for. That's why it's a download you choose and isn't in the studio's zips (the same as the drums-to-MIDI model).
- **Speed:** on the processor it sings about 10 seconds of voice in 6 (measured here on 4 cores); on Windows it uses the graphics card when it can, which is several times faster. Only edited notes are sung, and each note is kept once sung, so editing one note sings that note again, not the whole take.
- **Formants:** a note with a FORMANT change keeps the stretcher (the voice engine keeps the singer's formants as they are). If the engine fails for any reason, that note falls back to the stretcher (noted in the session log).
- **Checked here:** the input matches the engine's own maths (within 0.002 of DiffSinger's), and the real engine sang a test tone at 0, +2 and -5 semitones within a few cents of what was asked. **Not checked here:** how it sounds on your vocals; that needs your ears. Click STRETCHER to compare.
- Stereo recordings come back mono inside the notes the engine sings (it makes one voice).

## 0.315.0

**Breaths and "s" sounds in ORACLE** (the second of the three PitchNet ideas you chose). ORACLE finds the breaths and the consonant hiss ("s", "sh", "t", "f", a breathy "h") in a recording and lets you turn them up or down on their own, without touching the notes.

- **Where they are:** shaded down ORACLE's display, breaths in pearl and "s" sounds in pink, with a line along the bottom and BREATH / S written where there's room.
- **BREATHS AND "S" SOUNDS** in ORACLE's panel: two level bars for the whole recording, -60 dB (OFF) to +12 dB. Turn the breaths down or off between phrases; tame harsh "s" sounds (a de-esser for this one take) or bring out weak consonants. You hear it as you drag; letting go is one undo step. Double-click a bar for 0 dB.
- **The notes stay sample for sample** (tested): only the breaths and "s" sounds change, each change eased over 5 ms so nothing clicks.
- **How it finds them:** ported from PitchNet's own detector (AGPL, like the studio). Each moment's energy is split into low, middle and high frequencies and measured against the take's own background and singing level, so the recording's volume doesn't matter. Unpitched sound mostly up high is an "s"; unpitched, unperiodic sound centred between 1 and 4.5 kHz is a breath. Then each noise is judged by what's around it: short and touching a note, a consonant; 150 ms or longer, a breath; an "s" has to be within 175 ms of singing, a breath within a second. It works best with AI pitch (0.314.0), which tells singing from noise more surely than YIN.
- Saved with the song; ORACLE's BYPASS bypasses these levels too.
- **Limits:** the levels are for the whole recording, not breath by breath yet. Tested on made-up recordings (a noise breath, a hiss "s", sung tones), not yet on your vocals.

## 0.314.0

**ORACLE finds pitch with AI** (the first of the three PitchNet ideas you chose). ORACLE's panel has a new row, FIND PITCH WITH: **AI (SWIFTF0)** (on by default) or **YIN** (ORACLE's method until now).

- **What it does:** SwiftF0, a small trained pitch network (MIT licence, 135 KB, shipped beside the app), decides where the voice is pitched and in which octave. Those are YIN's weak spots: breaths, grit, quiet tails and wrong octaves. Where YIN agrees with it (within a semitone), YIN's finer 5 ms detail is kept, so vibratos stay as smooth as before; where YIN is a whole octave out, its curve is moved onto the right octave; elsewhere the network's pitch is used.
- **Breath isn't pitched any more:** in the tests, breath noise before and after a note is no longer taken for notes, and a breathy note comes out as one segment.
- **Where it helps:** every ORACLE analysis, Extract MIDI, harmony voices, and the vocals in Separate Stems' MIDI.
- **Where it doesn't:** the network can't hear below 46.9 Hz, so the bass in Stems to MIDI (down to your low A) still uses YIN alone.
- **Your existing ORACLE edits:** the segments and your changes stay as they are, but the pitch curve under them is found again the new way, so an edited note can sound slightly different. Click YIN to hear them exactly as before. To have the segments themselves found again the new way, use FUNCTIONS > Reanalyze Audio (that resets that clip's edits).
- It runs on the processor and takes a fraction of a second for a minute of singing.

## 0.313.0

**Album artwork for MP3 and FLAC mixdowns** (you asked). EXPORT's page has an ARTWORK row whenever FLAC or MP3 is chosen: a small copy of the picture, its name, CHOOSE... and CLEAR. The picture is remembered for next time.

- **MP3:** the picture goes into the file's ID3 tag as the front cover, so players, phones and stores show it. If INSERT AN ID3 TAG is off, the file gets a tag holding only the picture.
- **FLAC:** the picture goes in as the file's front-cover picture. The sound is untouched (tested sample for sample against an export without it).
- **Which pictures:** JPEG and PNG go in as they are. A GIF, or anything over 3000 pixels on a side, is made a JPEG of at most 3000 pixels (what music stores ask for at most).
- A file that isn't a picture stops the export with a message, before anything is written.
- Stems (channels a file each) take the same picture. WAV files carry none.

## 0.312.0

Your report: imported vocal tracks said MUTED but played at full volume until halfway through the chorus.

- **Why:** Import Tracks from Project turned R (read automation) on for every track that brought automation with it, even if the old song wasn't reading it. Your vocals had a mute automation lane that was off until mid-chorus and on from there. With R on, that lane decided mute and the M button was ignored, so the vocals played until the lane's point.
- **Imports read automation as the old song did:** an imported track's R is on only if it was on in the song it came from.
- **M works over a mute lane:** clicking M on a track whose mute lane is being read is now heard from the play position until the lane's next point, then the lane takes over again. Stopping or moving the play position hands mute back to the lane.
- **The track list says what you hear:** MUTED, MUTED BY ITS LANE, or MUTED, ITS LANE PLAYS IT (the M is on but the lane is playing the track).

## 0.311.0

**Section edges as the reference DAW's events, and hitpoints only for the WARP tool.**

- Dragging a SECTIONS block's left or right edge now moves only that edge: no other block is pushed later and nothing in the song moves. Grow a block into the one next to it and that one gives up those bars (its other edge stays, at least a bar is left); grow it into a gap and the gap's bars are taken in. Linked copies move their edge together, and a block that gives up bars leaves its linked copies (it no longer matches them).
- The edge is easier to catch and follows at once: within 8 px of it (was 5), from just outside the block too (a press in the gap beside a block's edge grabbed nothing before), on blocks 10 px wide and up, and it moves from the first couple of pixels instead of six. It still lands on the nearest bar line.
- A block ending on a SHORT BAR keeps its end (its short bar belongs at its last bar). The length menu (shorter / longer by bars) is unchanged.
- Hitpoints (the thin pearl flags with a triangle on top) show only while the WARP tool is on, where they're used. They showed on any selected audio clip before.
- A test that failed by chance on Linux (its temporary folder's random name once held the word it searched for) now names its folder from letters no searched word uses; 0.310.0 had no Linux zip for it.

## 0.310.0

**Plug-ins moved to a new folder are found again.** You moved every plug-in to G:\Paragon Studio\Plugins so they can update themselves; a song saved before that remembers each plug-in's old path.

- When a song opens and a plug-in isn't where it was saved, the studio looks it up by its ID (the code every VST3 plug-in carries; failing that, the same name and maker). First among the plug-ins PLUGINS has scanned, then by its file's name in the plug-in folders: the standard VST3 folders, the folders you've added to PLUGINS' scan, and every folder a scanned plug-in lives in. So once PLUGINS knows about G:\Paragon Studio\Plugins (scan it once, or keep one plug-in there scanned), every song finds its plug-ins there.
- The song is pointed at the new place, so saving it writes the new path, and PLUGINS' list drops the old place for the new one. The session log says what was found where.
- The Backline (PR7-K, PR7-D, PR7-G) is looked for in those folders too, so the studio's own synth, drums and guitar effects are found after the move.
- Only the same kind is taken (an instrument never stands in for an effect); a plug-in found nowhere is reported as missing, as before.

## 0.309.0

**Solid part bodies in the arrangement** (the last item of the optimization round). The sound is unchanged.

- A part's body is now drawn in one solid colour: its row's colour (with the cycle's tint where the part lies in the cycle) and the part's own colour mixed in once. It's the same colour the see-through body gave, but the screen no longer blends every pixel of every part, which costs most on wide windows across several screens.
- The difference you can see: the bar and beat lines (and marker lines) no longer show faintly through a part's body.
- KEEP BARS (shortening a section) now veils the parts in the bars that would go, not only the empty rows; under a solid body the veil wouldn't show.

## 0.308.0

**The rest of the optimization round** (what 0.307.0 left for later). The sound is unchanged.

- **Linked sections:** after an edit, only the tracks whose music changed are read again across the linked blocks. Before, an edit on one track re-read every track of every linked block, on every undo step.
- **Lighter undo steps for automation:** a track's automation lanes are now shared between the song and its undo history until they change, as its parts have been since 0.165.0. An undo step no longer copies every lane's every point, which mattered on songs with long, dense automation.
- **Meters drawn from kept pictures:** the mixer's and the track list's meters (and the progress bars) are drawn from two pictures made once per size (every segment off, every segment lit), instead of one rectangle per segment every frame. They look the same; a segment's edge can differ by a shade where it falls between screen pixels.
- **Warped audio stretched off the screen's thread:** while you work, a warped clip that needs stretching again (a marker moved, the tempo changed) is stretched on a thread of its own. Meanwhile the clip plays its previous stretch, or nothing the first time, then the new one as soon as it's ready. Before, the studio stopped until the stretch was done, which could take seconds on a long take. Exports, Render in Place, Bounce and Freeze still stretch everything first, so what they write is exact.

## 0.307.0

**A full optimization pass.** Three reviewers read the code separately: the audio engine; the rest of the studio's work (ARCHITECT, saving, linked sections, FIND SECTIONS); and the screen drawing. Every finding was checked in the code before anything changed. The sound is unchanged: mixing still happens in the same order, so the output is identical to the bit.

**Dragging is lighter on the screen:**
- Moving, resizing, trimming, fading or sizing a part in the arrangement redraws only the stretch the part covers, where it was and where it is now. It used to redraw the whole arrangement, 5760 px wide on your three screens, on every mouse movement.
- Moving or resizing notes in the MIDI editor does the same.
- The automation bend handle redraws only its own spot. Moving from one lane to another no longer leaves the first lane's handle drawn.

**The audio engine:**
- Tracks are found from a compact list of ids, several times per track per block.
- A pass of group and FX channels that usually take next to nothing runs on the main audio thread instead of waking every helper thread. Waking them costs time, and each helper then spins for a while.
- An edit holds the engine's lock for less time: the lookups are done before the lock is taken.

**ARCHITECT:**
- The FILLS list is made only when what it comes from changes, not on every refresh.
- The section-type lists (about a thousand of them) are found by name through an index instead of a walk.
- While FIND A RIFF searches, only the status line redraws.

**Less copying:** a key change and FIND SECTIONS' ACCEPT no longer copy the tracks they don't change.

**The BOOSTER** no longer refreshes while hidden.

## 0.306.0

**FIND SECTIONS:** an older song (opened from a DAWproject, or any song with MIDI) laid out on the SECTIONS row so ARCHITECT can work with it.

- **FIND SECTIONS** on the SECTIONS row (also in the row's right-click menu) guesses the song's sections. With drum MIDI it uses the drums: groove changes, crashes, fills, half time, the cymbal. It also looks at where the riffs change, the same reading LEARN MY BAND uses. Without drum MIDI it compares four-bar phrases and cuts where the music turns. It names each section (intro, verse, pre-chorus, chorus, bridge, breakdown, solo, outro...) by what repeats and how busy it is.
- The blocks arrive as a **DRAFT** (dashed edges, "SECTIONS: DRAFT"). Move them, drag their edges, rename them, delete them, or right-click to **Split Here** or **Join With the Next**. Nothing in the song moves while you do: in a draft the blocks are only labels over the music.
- **ACCEPT** then:
  - works out the song's key from its notes. A key and its relative major or minor share every note, so it picks the one whose home note opens the most sections and ends the song;
  - reads each section's chords from your riffs onto the chord track: a chord every half bar, its root from the lowest notes, its third the one played, else the key's own chord on that root;
  - links repeats (one name, the same length, the same chords), so an edit to one later changes the others;
  - keeps the rhythm guitar's notes in each section (its first 16 bars) as that section's riff for ARCHITECT. Linked copies share one;
  - leaves every section STANDARD.
- **Your choice when you accept:** your own tracks keep their notes when a section's chords change later, or follow the new chords. A track's choice can be changed any time from the track menu: **Keep Its Notes When Chords Change**. A track keeping its notes also stays put when the song's key changes.
- **CANCEL** puts the SECTIONS row back as it was before FIND SECTIONS. Find and Accept are one undo step each.

## 0.305.0

Round fourteen's shared options and solo, which finishes the round (the owner's 29 songs; shapes only, our names). This release also carries 0.304.0's intros, outros and transitions: 0.304.0 wasn't published because some older tests still counted the lists' old lengths.

**Shared options** (offered under any section type, in the lane's option list):
- Guitar: EACH NOTE STRUCK TWICE, A SIXTEENTH LINE; THREE ROOTS AND THE HALF STEP, EVERY BEAT; ROOT AND OCTAVE, THE OCTAVE SOFT; CHROMATIC CLIMB TO THE FIFTH ONLY.
- Bass (before LOCKED WITH THE KICK): DOTTED ROOT, A SHORT PUSH ON TWO-AND AND FOUR-AND; ONE NOTE A BAR, PUSHED IN ON FOUR-AND; NEIGHBOUR BOUNCE ON THE ANDS.
- Keys: PIANO: OCTAVE ROOT ON ONE, THEN DYADS AND OCTAVES IN TURN; BROKEN CHORD EIGHTHS, THE TOP CLIMBING AT THE END; CHORD ROLLED IN OVER THREE SIXTEENTHS, HELD THE BAR; STACKED FOURTHS STABS IN A TWO-BAR RHYTHM; FOURTH DYAD HELD ON EVERY QUARTER; TOP NOTE HELD ON ONE AND THREE, FIFTH ON THE ANDS.
- Drums: FOUR ON THE FLOOR, A TOM ON THREE-AND; KICK ONE, TWO-A, THREE-E, THREE-AND, TAMBOURINE SIXTEENTHS; BALLAD BEAT, PEDAL HAT ON ONE-E AND THREE-E; KICK ON E-AND-A, CRASH ON EVERY BEAT; DOTTED CRASHES, THEN KICK AND SNARE TOGETHER IN EIGHTHS; SNARE AND CRASH EIGHTHS, KICK BURSTS IN THE GAPS; KICK ON EVERY EIGHTH BUT ONE AND THREE; SNARE ON TWO, TWO-A AND THREE-AND, NO FOUR; KICK ONE, TWO-AND, THREE, CABASA EIGHTHS; KICK ON THE PUSH EVERY OTHER BAR, CLOSED HATS.

**Solo style:** ROLLING CELLS, FLICKED HOLDS, BEAT TURNS: three-note scale cells in sixteenths climbing a step each beat and a bar falling home; a high note held and flicked a half step over and a step under; triplet pairs and a bar of tenths (a second guitar); a four-note turn on every beat landing higher each time; a scale run falling to the low tonic. Only one of the 29 songs has a guitar solo.

## 0.304.0

Round fourteen's intros, outros and transitions (the owner's new songs; shapes only, our names).

- Intro (5): HATS ALONE, A BASS FIGURE EVERY TWO BARS, FOURTHS STABS JOIN (an outro too); UNISON GROUPS OF TWO, THREE, THREE, FOUR; HIGH HALF-STEP EIGHTHS ALONE; DOTTED CRASHES TWO BARS, KICK AND SNARE EIGHTHS TWO BARS; MUTED DYAD EIGHTHS ALONE, THEN THE KIT AND OFF-BEAT SYNTH.
- Outro (2 more): THE CALL-AND-ANSWER RIFF STRETCHED TO DOTTED EIGHTHS (a two-bar figure half again as long, running across the bar lines); THE KIT IN UNISON WITH A SPARSE RIFF.
- Transitions (14, in INTO THE NEXT): A SIXTEENTH-TRIPLET CHROMATIC FALL ON THREE AND FOUR; FOUR DOTTED-EIGHTH UNISON HITS; THE BAND SWELLS ON ONE CHORD IN SIXTEENTHS; A BAR OF TOM SIXTEENTHS, THE BAND RINGS; TWO BARS OF SIXTEENTH WALL, A CHORD A BAR; ONE HIT, THEN A BROKEN SNARE-AND-TOM BAR; KICK AND SNARE ON EVERY BEAT, THEN SNARE EIGHTHS INTO SIXTEENTHS; ONE KICK, THEN SNARE AND CLAP ON FOUR; TWO BARS OUT, THEN A SNARE AND FLOOR-TOM BURST; HELD CHORD, KICK QUARTERS, A SNARE PICKUP; TOMS AND KICKS FROM TWO-A OUT OF SILENCE; A HIT, A BAR AND A HALF OF AIR, SNARE AND TOM ON FOUR; HAT PICKUP OUT OF SILENCE; FLOOR-TOM QUARTERS BUILD, STOPPING ON TWO-AND.

## 0.303.0

Round fourteen's other sections: 24 types from the owner's new songs (shapes only, our names), each with options for every lane.

- Pre-chorus (5): KICK AND SNARE TAKING SIX SIXTEENTHS IN TURN, CRASH EIGHTHS; SIXTEENTHS CLIMBING A HALF STEP EACH BEAT; DOTTED, QUARTER, EIGHTH, ROUND EVERY THREE BEATS; RUNG CHORDS ON THE THREE-THREE-FOUR-THREE, A HIGH BENT PAIR ON FOUR; VERSE BEAT, MARACA SIXTEENTHS AND HATS JOIN, OFF-BEAT SAW.
- Post-chorus / interlude (3): STACCATO EIGHTHS PUSHED INTO EACH BAR, NO KICK ON ONE OR THREE; SPARSE TRITONE SINGLE NOTES, BASS OUT; FOUR ON THE FLOOR, SNARE AND CLAP, A NEIGHBOUR BASS ON THE ANDS.
- Bridge (12): THREE CHORDS ACROSS THE BAR, A RUNG BAR, TWO TREMOLO BARS; OCTAVE QUARTERS, THEN SIXTEENTHS CLIMBING BY HALF STEPS; LEAPING EIGHTH LINE UNDER A ONE-NOTE TREMOLO; TREMOLO SWITCHING BETWEEN TWO NOTES IN SIXES AND FOURS; GUITARS OUT: CLEAN HIGH EIGHTHS, BASS PUSHED IN EACH BAR, TOM GROOVE; OCTAVE GALLOP WITH A HALF-STEP RUB, THE INTERVAL WIDENING; THE BAND CRASHES IN: UNISON CHORDS WITH A PICKUP UNDER, KEYS FALLING BY QUARTERS; TWO HITS, A FOUR-AND PUSH, THEN EIGHTHS; HIGH ROOT, FIFTH, LOW ROOT CASCADE OVER SWELLING DYAD EIGHTHS; FOUR ON THE FLOOR, OPEN HAT ON THE BEAT, CLOSED HATS BETWEEN; OCTAVE STRINGS ROCKING ROOT AND FIFTH, A LOW DIP EVERY THIRD (a twelve-eight feel on the triplet grid in 4/4); HAT PAIRS, OPEN HATS ON THE ANDS, NO KICK OR SNARE, RISING ARPEGGIO.
- Breakdown (4): KIT AND PERCUSSION ALONE, THEN THE GUITARS ANSWER; BASS ALONE, A THREE-BAR ROOT-AND-FOURTH CYCLE; THE BAND DROPS TO THE STRING SEESAW; CLEAN ARPEGGIO OVER BASS EIGHTHS, DRUMS OUT.

The bridges sit before CREEP / OPEN CHORDS / DRONING, the breakdowns before HEAVY CHUG / STACCATO CHUG.

## 0.302.0

Round fourteen's choruses: thirteen chorus types from the owner's new songs (shapes only, our names), each with options for every lane, at the end of the chorus's TYPE menu:

- THREE ROOT HITS, THE FOURTH RUNG HIGH, TWO OFF-BEAT TRIPLES ANSWER
- CHUG CELLS, A HIGH TREMOLO FOURTH ON FOUR
- EIGHTH CHORDS, A SOFT SECOND GUITAR ON THE DOTTED GRID
- SNARE AND CRASH ON EVERY EIGHTH, KICK BURSTS BETWEEN
- THREE-SIXTEENTH STABS, THEN A CLIMBING EIGHTH TAIL
- THE BAND IN ON TWO EVERY OTHER BAR, CRASH EIGHTHS ACROSS THE BAR LINE
- STACCATO EIGHTHS ROUND THE TRITONE OVER KICK AND TOM TOGETHER
- ROOT EIGHTHS, THEN A FLICKED ARPEGGIO HELD (a ballad chorus: acoustic and piano, no kit)
- POWER-CHORD PAIRS ON ONE AND THREE, SIDESTICK ON THE E'S AND A'S
- CRASH EIGHTHS OVER EVERY-EIGHTH KICKS, POWER CHORDS TWO A BAR
- RUNG ON ONE AND TWO-AND OVER BUSY STRUMS
- PUSHED CHANGES ON THREE AND FOUR-AND, OPEN-HAT EIGHTHS
- TWELVE-EIGHT BALLAD, A SECOND GUITAR ROLLING UP (a twelve-eight feel written on the triplet grid in 4/4)

## 0.301.0

Round fourteen begins: the owner's 29 new songs, read for their shapes only (our own names; no song is copied). This release adds twelve verse types, each with its own options for every lane:

- ROOT ON THE BEAT, THE CHORD A HALF STEP UP ON THE E
- TWO CHORDS A HALF STEP APART IN DOTTED HALVES
- FIVE-AND-FOUR BURSTS, A HALF-STEP TAIL
- CHROMATIC CREEP IN A STOP-START CELL
- STACCATO RIFF OVER A KICK-AND-FLOOR-TOM STOMP
- TWO HITS AND HALF A BAR OF AIR, A HIGH LINE FALLING OVER A PEDAL
- FALLING THREE-CHORD CELL IN EIGHTHS, THE BASS WITH HOLES
- CHROMATIC CLIMB TO THE FIFTH, A SWELLING HIGH TRIAD
- KICK AND SNARE ONLY, MUTED PENDULUM UNDER A HELD KEYS CHORD
- ARPEGGIO WITH THE CHANGE PUSHED ON TWO-AND, SIDESTICK BACKBEAT
- KICK FOLLOWS THE PUSH EVERY OTHER BAR
- LOUD-SOFT POWER EIGHTHS IN 3+3+2, A MOVING TOP DYAD

They sit in the verse's TYPE menu before DRONING and SPARSE. Everything is in 4/4.

## 0.300.0

**The MIDI editor zooms all the way out.** G (and the mouse wheel and the ruler drag) used to stop at a fixed limit: with the editor at its 200% size that showed only about 20 bars across a 1920-wide screen. Now it goes on out until the whole song fits across the notes, so you can see a whole long part, or the song around it, at once. H zooms back in as before.

- When zoomed far out, the bar lines thin out (every 2nd, 4th, 8th bar...) instead of crowding into a solid block.
- Shift+F still fits the part you're editing.
- Can't be checked here: how it feels on your three screens.

## 0.299.1

**UPDATE NOW works on a PC whose .cmd files have no program set.** On your PC, UPDATE NOW opened Windows' "Select an app to open this .cmd file" box instead of installing. The update's helper is a small .cmd script, and PR7-S left it to Windows to know how to run that kind of file; on your PC that setting had been lost (another program you installed can do that), so Windows asked which app to open it with. PR7-S now hands the script straight to Windows' own Command Prompt (cmd.exe), which runs it whatever the file settings say.

- If that box comes up from 0.299.0's UPDATE NOW, close it without picking anything; copy `Documents\Paragon PR7-S\Updates\0.299.0` over the PR7-S folder once by hand (with PR7-S closed). From 0.299.1 on, UPDATE NOW installs by itself.
- Can't be checked here: the swap on Windows itself (the cloud computers are Linux).

## 0.299.0

**Round thirteen, the last part: seven new solo styles** from the owner's newest songs' solos (shapes only, our own names). With the lead lane on, pick them from its Solo Style menu:

- **SPARSE CRIES, A LICK THREE TIMES, A TRILL.** High cries a note or two a bar, each bent a half step into a chord tone; one lick a bar (the ninth and the root in eighths, a blues turn down); one note on the off-beat sixteenths; a climb; a bar of a half-step trill; a fall; then winding down to the root.
- **STUTTERED HIGH SIXTEENTHS IN THREES.** High sixteenths with a rest every third step, so the line falls in three-note cells across the beat, shuffling among neighbouring notes, even and unbent; the last bar two notes and silence.
- **LONG FIRST NOTE, PICKUPS TO THE PEAKS.** One high note held for bars, then two-bar phrases: four sixteenths up into a peak on the downbeat, held longer each time it comes back, a line falling to a held lower note; a long last note and a fast fall to the low register.
- **HELD PEAKS, TRIPLET FALLS, A CLIMB OUT.** High notes held with vibrato, then falls in sixteenths and sixteenth triplets; a run up into the top, the peak re-struck in triplets, a two-octave fall, and a climb out in eighth triplets to the top.
- **BENT DYADS, RUNS, A CYCLING CELL, A CLIMB.** Bent two-note stabs, a held dyad let down, one note bent in 3+3+2, runs down and up, held bends stepping down with grace notes, a three-note cell over a pedal, low bent stabs and a doubled climb to the top.
- **STOP-START RIFFING, THREES DOWN THE NECK.** A solo built from the band's rhythms: eighths from the and of one that stop short, two-note bends, one note repeated over a second guitar's held octave, three-note cells down two octaves, a climb, then sparse held notes.
- **PICKUP NOTES, HIGH PUSHES, A TRIPLET FALL.** A short ballad solo: the fifth held, the minor third, the root; a long sixth and an arpeggio up; nearly silent bars with one note pushed on each bar's last sixteenth, climbing an octave; the top with a triplet turn; a triplet fall home.
- Fixed: a test of the update helper failed on GitHub's Linux machine, so 0.297.1 and 0.298.0 have no Linux download; this one does.

The songs' thirty-second runs and very fast slides are written as sixteenths (the instruments' shortest note), and the second guitar's octave goes to the lead lane's second track. That finishes round thirteen. Can't be checked here: how they sound.

## 0.298.0

**Round thirteen's shared lane options: 27 of them** from the owner's newest songs, shapes only, our own names. Every section type can now use these in its lane menus (after its own options; the bass ones stay in front of LOCKED WITH THE KICK). Twenty-five are new; two are drum options of round thirteen's own types, shared exactly as they play there (two of the songs' kit parts were the same as those):

- **Drums:**
  - **BREAKBEAT, SNARE AND CLAP PILED ON THE LAST BEAT.** A one-bar breakbeat with the snare and claps stacked on beat 4, tambourine and shaker; from halfway low toms under the pile.
  - **CLOSED PAIR, OPEN PAIR, FOUR ON THE FLOOR.** No snare: the kick on every beat, two closed hat sixteenths then two open ones.
  - **TOM PAIRS AROUND THE BACKBEAT.** Tom pairs, high then low, round 2 and 4, a two-bar kick, no hats but one open hat.
  - **SNARE ON ONE-AND AND THREE-AND.** The snare off the beat, open hats on every and, a two-bar syncopated kick.
  - **SNARE BUZZ CARPET, KICK ON ONE-AND, THREE, FOUR-AND.** A soft snare press roll on every sixteenth through a four-bar cell, the kick pushing.
  - **FLOOR TOM BACKBEAT, KICK ONE, THREE, THREE-AND.** The backbeat on the floor tom, then from halfway back on the snare.
  - **TOM EIGHTHS UNDER A SNARE-AND-KICK CALL.** The floor tom on every eighth under a two-bar snare and kick call.
  - **SHAKER SIXTEENTHS BREATHING ON THE BACKBEAT.** Shaker sixteenths that leave room on 2 and 4 for the snare and tambourine, a snare fill every fourth bar.
  - **SNARE ON TWO AND THREE-AND.** The backbeat's second snare half a beat early.
  - **SIDESTICK BACKBEAT, A CRASH ON EVERY OTHER ONE.** A brisk sidestick backbeat over closed eighths.
  - **A CRASH EVERY FIVE QUARTERS OVER THE BACKBEAT.** A plain backbeat with a crash landing two eighths earlier each bar, round again every five bars.
  - **SNARE ON ONE, KICK IN THREES FROM TWO-AND.** A lone snare on 1, then the kick every three sixteenths to the bar line.
  - **KICK PAIRS, CRASHES IN THREES OF EIGHTHS.** Kick pairs on 1 and 3, three crash eighths, a gap, three more.
  - **OPEN HAT EVERY THIRD SIXTEENTH, PEDAL BETWEEN.** The open hat every three sixteenths across the bar lines, the pedal hat after each.
  - **A THIRTEEN-EIGHTH FIGURE OVER STRAIGHT HATS.** Straight hats over a kick and snare cell thirteen eighths long that lands somewhere new each bar.
  - **THE KIT IN SIX-SIXTEENTH CELLS.** The whole kit cycling every six sixteenths across the bar lines.
  - **CRASH AND CHINA ON ONE, TWO-AND AND THREE, BELL OFF-BEATS.** Cymbals on a dotted riff's hits, the ride bell between.
  - **KICK DOUBLED ON ONE AND THREE, CRASH QUARTERS.** A fast kit with kick pairs and crash quarters, a fill bar every eight.
  - Shared from round thirteen's types: **PEDAL-HAT SIXTEENTHS, CONGAS AND COWBELL, NO BACKBEAT** and **KICK EIGHTHS ALL THROUGH, CRASHING BACKBEAT**.
- **Bass:**
  - **DOTTED CALL, OFF-BEAT ANSWER.** A two-bar figure: a dotted call of roots and octaves, then an off-beat answer ending on the third and flat seven.
  - **PENTATONIC FLICK, OCTAVE DROP, THIRD HAMMERED.** Down the pentatonic from the octave, the root high then low, the third four times on 4.
  - **TWO ROOTS, THEN A SEVEN-NOTE CLIMB.** Two roots, a silence, then seven sixteenths climbing to the octave.
  - **ROOT EIGHTHS, A HALF-STEP SIXTEENTH KNOT.** Root eighths with a knot of the flat two in the middle of the bar.
- **Guitar:**
  - **THE LINE ECHOED TWICE, A SIXTEENTH APART.** A high hook on the chord's tones, echoed a sixteenth and two sixteenths later (the echoes on the lane's second track when it has one).
  - **CHORDS RUNG TWO BARS, EACH PUSHED A SIXTEENTH EARLY.** Each chord struck once on the last sixteenth before its bar and rung two bars.
- **Keys:**
  - **STACCATO STRING CELLS ENDING HELD.** High strings in short eighths, each two-bar cell ending on a held quarter, low strings on 1 and 3.

Can't be checked here: how they sound. Next: round thirteen's solos.

## 0.297.1

**Two fixes, and the first release with CHECK FOR UPDATES.** 0.296.0 (the update button) and 0.297.0 (24 transitions) never got their own downloads: a test of the update helper's Linux script failed on Windows. Both are in this one.

- **Fixed: a SECTIONS block's Type menu now picks any type.** Right-click a block, Type: only the first 99 types of a list could be chosen, and the verse and chorus lists are now well past 200. Every type in the menu can be picked again.
- **Fixed: the update helper's Linux test runs only on Linux.** It checked the script's text with Linux paths, which Windows rewrites. The Windows script's own test was already Windows-only. Nothing changed in the update button itself.
- **This is the one to download by hand.** From here on, the Hub's CHECK FOR UPDATES finds new versions and offers to install them.

## 0.297.0

**Round thirteen's transitions: 24 new ones** (INTO THE NEXT on a SECTIONS block) from the owner's newest songs, shapes only, our own names. Each changes only the block's last bar or two (shapes that ran three or four bars in the songs are squeezed into two):

- **TOM RUN, HAT SIXTEENTHS, A HALF BAR OF SNARE SIXTEENTHS.** A bar of tom runs over the low pedal, then the hats alone and rising snare sixteenths into the next.
- **HITS EVERY THREE BEATS ACROSS THE BAR LINES.** Three full-band hits three beats apart, each rung to the next.
- **UNISON BURSTS, THEN DOTTED SNARES.** The guitar and snare in unison bursts with holes, then snare and china on the dotted quarters.
- **HELD BAR, THEN THE ARPEGGIO ALONE UNDER TWO SHOTS.** A soft chord rung a bar, then a guitar arpeggio alone under two crash-and-snare shots.
- **UNISON SIXTEENTH SLAM IN THE BACK HALF.** The last half bar the kick, snare, china, guitar and bass on every sixteenth, the guitar climbing.
- **SNARE ON ONE AND THREE, KICK AND CRASH ON THE ANDS.** A tom roll bar, then the beat turned inside out under two pairs of band hits.
- **ONE HIT, THEN A BAR OF SNARE SIXTEENTHS.** One hit and a bar of hats, then rising snare sixteenths over kick quarters, the band silent.
- **TWO PUSHED HITS, A SILENT BAR, A TOM ON FOUR.** Two hits of the next chord, then silence but for a floor tom and a bass pickup.
- **THE WHOLE KIT IN EIGHTHS, A CUT ON TWO.** Kick, pedal hat and floor tom on every eighth, then a thinner bar, one chord rung over both.
- **TWO-BAR UNISON BREAK ON THE LOW ROOT.** The guitar, kick and snare alone in one rhythm for two bars, the bass and keys out.
- **ONE HIT, TWO QUIET BARS, A SWELLING SIXTEENTH BAR.** One held hit, quiet eighths, then a bar of chord sixteenths swelling with a snare roll.
- **CRASH PAIRS, THEN A TOM RUN UP.** Crash-and-snare pairs with the band, then toms and keys running up in sixteenths.
- **FOUR PAIRS ON THE DOTTED EIGHTHS, THEN A GAP.** Low eighths, then four sixteenth pairs climbing by half steps, then silence.
- **SNARE ROLL ACROSS THE BAR LINE, THE RIFF ON THREE.** One hit, a snare on 2, then snare sixteenths under high guitar eighths.
- **ONE HIT, TWO SIDESTICK CLICKS, THEN IN.** A short figure on 1, then only the sidestick on 2 and 3.
- **TWO-BAR SNARE TURN INTO A STOP.** A snare figure and four snare sixteenths on 4 while the band's last hit rings.
- **BURST, THEN THE BASS ALONE.** A burst of the root and flat two with the kit, then the bass alone.
- **THREES OF SIXTEENTHS TO THE LAST HIT.** The snare and tom in threes with the kick in the gaps over root sixteenths.
- **QUARTERS, A STOP ON THREE, BELL HITS, IN AT THE HALF BAR.** Quarters stopping after 3, bell and ride hits, the band back at the half bar.
- **OFF-BEAT KICKS UNDER SNARE QUARTERS.** The kick on every off-beat eighth under snare quarters and a short low figure.
- **KICK AND TOM EIGHTHS, CUT AT THREE-AND.** Band and kick eighths, then kick and floor tom eighths stopping at 3-and with two snares.
- **CRASH HITS, THEN THE BAND OFF THE ONE.** Crash-and-snare hits over the guitar's eighths, then a bar with beat 1 empty.
- **SNARE ON ONE, TWO, THREE, TOMS, CRASH ON THE PUSH.** Snare quarters, two toms, then the kick and crash pushing the next chord in on 4-and.
- **HELD CHORD, THE KICK DOUBLING EVERY TWO BARS.** One chord held while only the kick plays, faster every half bar up to sixteenths.

Can't be checked here: how they sound. Next: the rest of round thirteen.

## 0.296.0

**CHECK FOR UPDATES in the Hub** (the owner asked). A new key beside SETTINGS in the Hub's header asks GitHub whether a newer Paragon PR7-S is out and answers on a page of its own: "UP TO DATE: 0.296.0", or "0.297.0 IS READY" with the notes of every version since yours (newest first, in a scrolling view) and three keys:

- **UPDATE NOW** downloads the zip for your computer into Documents/Paragon PR7-S/Updates (a progress bar with CANCEL; a download that fails or stops short is deleted and nothing changes), unpacks it, asks about unsaved changes the way closing does, then quits the studio. A small helper waits until the studio has really gone, copies the new files over the studio's folder (the program, PR7-K, PR7-D, PR7-G and the libraries beside it) and starts the new version, which shows "UPDATED TO 0.297.0" once. What the helper did is written in Updates/update log.txt.
- **DOWNLOAD ONLY** downloads the zip and shows it in its folder: you unzip it yourself.
- **LATER** does nothing now.

On HUB SETTINGS, **Check for updates when the Hub opens** (on to start) asks once a day at most and quietly: it shows nothing unless there's a newer version, and then the key lights up as UPDATE READY instead of popping a box up. The check sends nothing about you or your computer, only the question.

**One limit:** the studio can't change its own files in a folder Windows guards, such as Program Files. There UPDATE NOW says so and opens the unpacked new version for you to copy over by hand; keeping the studio on your Desktop or in Documents lets UPDATE NOW do it all. A DAW elsewhere holding PR7-K, PR7-D or PR7-G open keeps those files from being replaced; the log names them.

Also: Check for Updates is in KEYS (File) with no key of its own, and the Linux build can now reach the internet (it uses libcurl).

Can't be checked here: the swap and restart on Windows (the Windows helper is a .cmd file that waits for the studio to close, copies with robocopy and starts the new exe; its text is tested, but it couldn't be run). The Linux helper was run here, and the check really asked GitHub.

## 0.295.0

**Round thirteen's intros and outros: 18 more intro types and 8 more outro types** from the owner's newest songs. They were read for their shapes only, never copied; the names are our own. Each type has its own options for the lanes the song had (guitar, bass, drums, and keys, a second guitar on the lead lane or the acoustic where it had them), everything in 4/4. Intros go in an intro's TYPE list before DRONING and OPEN CHORDS, outros in an outro's before DRONING and STABS.

Intros:

- **ROLLED CHORD BEFORE THE BAR, A PICKED CLIMB.** A slow acoustic cell: a chord rolled on the last sixteenth before the bar and rung over it, a low step and three dyads to end that bar, then a picked climb on the next chord; the band out or a soft clean double. Choosing it turns the ACOUSTIC lane on.
- **OCTAVE RIFF WITH A STOP, SNARE ON THREE.** Guitar and bass on one eighth riff in octaves (the octave, root, flat three, four, flat seven held), the drums only a snare on 3; every fourth bar stops after 2 with the kick in the hole, every eighth bar kick and crash eighths.
- **RING ONE, THEN THREE CRASHING CHORD HITS.** A chord on 1 rung half a bar while the bass runs underneath, then three full-band hits on 3, 3-a and 4-and with kick, snare and crash, each moving; the fourth bar a snare fill.
- **TRITONE HITS, THEN A FALL UNDER THE HELD TOP.** A high root and flat five on a syncopated figure, then a bar of the flat five held on top while the lower voice falls an octave in half steps, over a bass riff with a high pair and a light syncopated kit.
- **SNARE SIXTEENTHS UNDER THE OPENING RIFF.** The riff in power-chord sixteenths on the root and a half step above, a gap before 4, the drummer only rolling snare sixteenths with the pedal hat on the beats; every fourth bar two tom pairs into the groove.
- **SHIMMER BAR ANSWERS A LOW RIFF BAR.** Two keys that never sound together: a low broken chord one bar, a high plucked bar of sixteenths the next, each picking up the other; the bass doubling the low one.
- **ONE GUITAR'S SIXTEENTH STREAM OVER A SYNCOPATED KIT.** Unbroken chord-tone sixteenths in the middle, the top note changing each beat, over a sparse bass and a syncopated kick.
- **RIFF ALONE, KICK AND CRASH ON THE LAST TWO SIXTEENTHS.** The riff alone, a high second guitar picking up each bar, the kit answering only with kick and crash together on the last two sixteenths of every other bar.
- **RIFF ON THE E OF EACH BEAT, TREMOLO CLUSTERS OVER.** A low riff off every downbeat with a run on 4, a second guitar picking a high half-step cluster that falls a half step a bar, the floor tom busy under a plain backbeat.
- **ONE-NOTE SYNTH IN PAIRS, THEN A WALL OF SIXTEENTHS.** One high synth note in two-sixteenth cells, stabs from halfway, the kit and bass coming in with a kick on 1 and 1-and, then a guitar's muted sixteenth wall into the last bar.
- **TOM GALLOPS ACROSS THE BAR LINE.** The kit alone over four on the floor: a high-tom gallop on 3 answered by a low-tom gallop that spills over the bar line, a fading mallet run on the toms, one high guitar note and a chord at the end.
- **BASS RIFF OVER KICK AND HATS, A FALLING NOTE EVERY TWO BARS.** The bass alone over a snareless groove (the kick on 1 and 1-and, syncopated hats), the guitar adding one low note every second bar, each a half step lower.
- **UNISON EIGHTHS OVER A SNARE-EIGHTH BUILD.** Guitar and bass on one eighth line walking round the chord alone, then the snare on every eighth building under it, the kick on every eighth in the last bar.
- **PEDAL HAT ALONE, THEN A SNARE ON TWO-AND.** A two-note guitar figure over the pedal hat alone, then the kit with the snare late on 2-and and on 4, two bars of snare and tom roll to end.
- **LAYERS OVER A DOTTED-EIGHTH PULSE.** One clean note every three sixteenths across the bar lines; a tambourine on the pulse, pedal hat cells, a kick, a tom pair and the backbeat join one at a time.
- **ROOT, TWO AND FLAT THREE CHURNING.** Bass and guitar churning in eighths on the bottom three notes of the minor scale, then the four; the fourth time the root held.
- **FIVE-EIGHTH CELL OVER FOUR-FOUR.** A cell of four eighths and a rest (the root, the flat two, the root, the root held) running across the bar lines on the low string, the floor tom doubling it and the kick on its accents.
- **MELODY ON THE BEATS, INNER STRINGS ALTERNATING.** A fingerpicked acoustic: a bass and melody note together on the beat, the melody moving by step, two inner strings alternating in sixteenths between. Choosing it turns the ACOUSTIC lane on.

Outros:

- **HALF-STEP PAIRS ON THE DOTTED EIGHTHS, TOMS ONLY.** A muted bar of half-step pairs a dotted eighth apart, then an open bar of two roots and a long flat two, over a kick, toms and bongos with no snare.
- **CHROMATIC QUARTER CLIMB, THE BAND ADDS ITSELF.** A two-bar line in plain quarters climbing from the flat three to the octave and dropping to the low root, the band joining a layer of quarters at a time, half time at the very end.
- **KICK IN EVERY GAP, SNARE ON THE ANDS.** The band on root sixteenths with octave accents, the snare on the off-beat eighths and the kick filling the gaps, then a snare roll and a stop.
- **DOTTED CHORDS OVER A BASS GALLOP, A BURST BAR EVERY FOURTH.** Chords on 1, 2-and and 4 over a galloping bass and double kick; every fourth bar three bursts of four sixteenths on one chord, the snare alone with them.
- **KICK AND SNARE BURST, HALF BAR EMPTY, TO THE END.** Everyone on one broken burst in the first half of the bar (the flat two on its last four) and nothing in the second, two drum shapes in turn.
- **SIX EIGHTHS, THEN A TWO-HIT PICKUP.** Six open chords on the eighths and a silent 4, then a bar of nothing but a two-hit pickup; a second guitar's tremolo and the cymbals wash the gaps.
- **UNISON STREAM WITH HOLES, OPEN HAT SIXTEENTHS.** The whole band on one sixteenth riff with holes, walking the minor scale and back, the kick with it, an open hat on every sixteenth, crash and china into the hole on 3.
- **KICK PAIRS, A PUSH BAR EVERY FOURTH.** Crash quarters over kick pairs, root eighths low with two high shapes ringing on the second guitar; every fourth bar a push through the second half, one hit to end.

Can't be checked here: how they sound. Next: round thirteen's transitions and shared options.

## 0.294.0

**Round thirteen's breakdowns: 12 more breakdown types** from the owner's newest songs. They were read for their shapes only, never copied; the names are our own. Each type has its own guitar, bass and drums options, and keys, a second guitar (the lead lane) or the acoustic where the song had them, everything in 4/4. They're in a breakdown's TYPE list before HEAVY CHUG and STACCATO CHUG.

- **BONGOS AND TOMS, NO SNARE, UNDER A LOW PEDAL.** A low muted pedal with a hole on 2 (the flat seven and the root in turn), the bass an octave down, over a tribal kit of kick, toms and bongos with no snare; a tom run to end.
- **RUNG BARS, TWO LATE STRUMS, SIDESTICK ON TWO.** The band down to one acoustic: a chord rung three beats, then two quick strums pushing into the next bar, a sidestick on 2, a high pad note every other bar and a building last bar. Choosing it turns the ACOUSTIC lane on.
- **EMPTY FRONT HALF, UNISON STUTTER IN THE BACK.** Nothing in the first half of the bar but a kick and the china; the whole band stutters six sixteenths over 3 and 4, every fourth bar two hits a half step up.
- **BASS RIFF, HIGH NOTES ON TWO, THREE AND FOUR.** The guitar out: the bass alone on an eighth riff (root, flat seven, second), the guitar answering with single high chord tones on 2, 3 and 4 every other bar; no drums, or ride quarters.
- **TWO ON ONE, ONE ON TWO, THEN SILENCE.** The band hits the first two sixteenths and beat 2, then silence with quarter hats; later muted chugs and the kick and snare fill the silence, a snare roll to end.
- **FOUR FROM ONE-A, THREE FROM FOUR, BELL SIXTEENTHS.** Two short unison bursts with the kick over ride bell sixteenths and no snare, a second guitar's soft chord on 4.
- **PEDAL HAT EIGHTHS ALONE, A LONE KICK EVERY OTHER BAR.** A long quiet middle: the pedal hat in eighths, a lone kick on the a of 2 every other bar, a snare on 3 from halfway, chords rung two bars.
- **BASS RIFF UNDER HAT SIXTEENTHS, CHINA ANSWERS.** The guitars out: the bass alone on the root and the flat two under closed-hat sixteenths, china pairs filling the holes every other bar.
- **A CHORD EVERY TWO BARS OVER THE FLOOR.** The kick on every quarter and no backbeat, a power chord every second bar rung, a three-note low synth cell keeping time.
- **BASS ON TWO AND FOUR UNDER HIGH QUARTERS.** High chords on every quarter, the bass only on 2 and 4, the kick on 1 and the snare on 3: nothing doubled; a low riff can join halfway.
- **TWO-BAR CLUSTER RIFF, CRASH ON ONE AND THREE.** Dense chromatic chords (the power chord with the half and whole step above the root) in a two-bar riff, the second bar leaving 1 empty, a crash on 1 and 3.
- **THREE DOTTED STABS, THEN SPACE.** Three stabs a dotted eighth apart with the kick and open hat, then space; a broken answer every other bar, toms in the gaps.

Can't be checked here: how they sound. Next: round thirteen's other sections.

## 0.293.0

**Round thirteen's bridges: 25 more bridge types** from the owner's newest songs. They were read for their shapes only, never copied; the names are our own. Each type has its own guitar, bass and drums options, and keys or a second guitar (the lead lane) where the song had them, everything in 4/4 (the shuffle is written on a triplet grid inside 4/4, the nine-beat riff simply runs across the bar lines). They're in a bridge's TYPE list before CREEP, OPEN CHORDS and DRONING.

- **LATE HITS GROW A HALF-STEP PICKUP.** The whole band hitting only on 3, 3-a, 4-e and 4-and, then a half-step pickup from the e of 1 with a busy ride groove under it.
- **FIFTEEN-EIGHTH CELL ROLLING OVER THE BAR LINES.** A cell of held power chords fifteen eighths long looped in four so it starts somewhere new each time, crash and china quarters keeping the bar.
- **ROOT ON ONE, A FALLING HALF STEP ABOVE, RIDE ONLY.** Almost empty: a low root on 1, two high notes falling a half step on 2 and 2-and, only a ride and a kick with a crash, a busier ride in the second half.
- **ROOT ON ONE, A FOURTH STAB ON THREE-AND, BONGOS UNDER.** Two guitar notes a bar, the low root on 1 and a fourth dyad on 3-and, over a busy, quiet funk kit with bongos; the bass runs into every fourth bar.
- **LOW PEDAL QUARTERS, KICK AND TOMS RUN FROM TWO-A.** No backbeat: kick and toms in unison sixteenths from 2-a to 4 and a cymbal on 4-and, under a low root in quarters with a top note changing each bar.
- **KICK EIGHTHS, SNARE PAIR ON THREE, TOM PAIR NEXT BAR.** The kick on every eighth with no hats, a snare pair on 3 and 3-and, then the toms on the same pair, power chords in eighths a chord for two bars.
- **ONE AND TWO-AND, A RUN-IN EACH BAR.** Chords struck on 1 and the and of 2 and held, the low guitar running three sixteenths up into every bar line.
- **THREE ON, THREE OFF BURSTS.** A muted low root in bursts of three sixteenths with three-sixteenth holes, every second bar cut off after beat 2, over a half-time kit.
- **HALF-NOTE CHORDS OVER A PICKED EIGHTH LINE.** One guitar striking the chord on 1 and 3, another picking steady eighths through it, root eighths under, the ride and pedal hat on the eighths together.
- **BASS TO ONE NOTE EVERY TWO BARS, TOMS ON THREE.** The bass down to one low root every two bars under a high one-note quarter pulse, the kit turning to kick and toms in the middle of the bar.
- **BASS DRONE UNDER A FLAT-TWO CHUG, SNARE ON THREE.** Three stages: one low chord a bar with open hats, then a root and flat-two chug over one held bass root and a half-time snare, then chords rung under crash quarters.
- **CRASHED 3+3 BAR, SINGLE-NOTE ANSWER BAR.** A two-bar turn: full chords in threes with crashes on 1, 1-a and 2-and and the snare only on 4, answered by a bar of single notes with the snare off the beat.
- **HATS ALONE ON THE DOTTED QUARTERS, THEN THE KICK STORM.** Hats alone on the dotted quarters over one low note a bar, then a double-kick figure under the riff's first half, then the backbeat back.
- **RIDE FIGURE OVER ONE NOTE, NO BACKBEAT.** No snare: one ride figure with a china on 1-and, a kick and crash every third bar, a guitar picking one low note in eighths, a snare build to end.
- **TWO OFF-BEAT STABS, A BAR OF AIR, THEN THE BASS.** One guitar playing two short chords on 1-and and 2-and, then nothing for a bar; halfway the bass comes in with a busy eighth riff.
- **TWO STABS AND A GAP, SIXTEENTHS FILL THE GAP LATER.** Pairs of stabs on each half of the bar, the next bar only the first group and a gap; from halfway the gap fills with sixteenths.
- **BACK-HALF SURGE, THEN THE WHOLE BAR.** A build: a chord rung on 1 and seven sixteenths surging through the back half with the kick and crash, growing to the whole bar and stopping halfway into a tom roll.
- **BAND OUT, A SNARE BUILD, HIGH DYADS IN HALF NOTES.** Root eighths with the kit mostly out, a snare build, then half time, a high two-note shape climbing in half notes and a high note in quarters to end.
- **BURSTS OF SIX, TOMS IN THE GAPS.** Guitars and bass in two six-sixteenth bursts a bar, the kick with them, the toms answering and the crashes on a 3+3+2 of the bursts.
- **DOTTED BAR, OFF-BEAT BAR.** Three chords a dotted quarter apart with the crash, then a bar of chords on the off-beats with the kick, root eighths under both.
- **SHUFFLE, NO KICK, CYMBALS ON THE SHUFFLE.** A shuffle with the kick gone: the snare on 2 and 4, a crash on the shuffle's notes, two high open chords strummed in turn; the kick back in the last bar.
- **KICK ON ONE, STRINGS ON THE OFF-BEATS.** The band down to a kick on 1, a hat and shaker on 2 and 4, a held low bass and short string chords on the off-beats, the guitars out.
- **BAND HOLDS, BASS STABS UP HIGH, SIXTEENTH HATS.** The guitars holding one soft chord a bar, the bass stabbing two high notes a dotted eighth apart, sixteenth hats, the last two bars building in threes.
- **NINE-BEAT RIFF OVER FOUR-FOUR.** Bass and guitar in unison on one slow riff nine beats long, so over four it starts a beat later each time, a plain beat under it.
- **SWAY TO THE FLAT SIX OVER A SIXTEENTH DRONE.** One chord a bar swaying between the section's chord and the same chord with its fifth raised a half step, over one note in sixteenths and a sparse kit.

Can't be checked here: how they sound. Next: round thirteen's other sections.

## 0.292.0

**Round thirteen's pre-choruses and post-choruses / interludes: 12 more types** from the owner's newest songs. They were read for their shapes only, never copied; the names are our own. Each type has its own guitar, bass and drums options, and keys or a high second guitar (the lead lane) where the song had them, everything in 4/4. The pre-choruses are after the pre-chorus's own types (before the verse's); the post-chorus / interlude ones after theirs.

- **PUSHED STABS, A ROOT PEDAL, THEN THE KICK ALONE** (pre-chorus). Two bars of stabs, the last one pushed onto 4-and and tied over, two bars of a muted root pedal from 1-and, the stabs again, then the kick alone on eighths under root eighths and one snare on 4.
- **THREE-SIXTEENTH GROUPS FROM THE ANDS** (pre-chorus). A low unison riff in groups of three sixteenths from the and of 1 and of 3, each answered by one hit, every second bar filling its last beat; the kick on each group.
- **THREE STABS FROM ONE-AND, THEN A HALF BAR EMPTY** (pre-chorus). Three short stabs straight after the downbeat and the back half of the bar empty, a new chord each bar, the fourth bar driving through in eighths over the verse's beat.
- **NO BACKBEAT, A SNARE BURST EVERY SECOND BAR** (pre-chorus). The backbeat goes: kick and pedal hat only, a sixteenth snare burst closing every second bar, the guitar and bass pushing eighths with a hole.
- **KICK EIGHTHS UNDER A CABASA, NO SNARE** (pre-chorus). The snare and cymbals stop: the kick on every eighth and a cabasa between, one low root held two bars, a tom pickup to end.
- **CLAPS JUST AFTER TWO AND FOUR** (pre-chorus). Four on the floor with the snare gone: claps a sixteenth after 2 and 4, the pedal hat on every a, keys stabbing round the beat over root eighths.
- **GALLOP INTO EIGHTHS OVER SIXTEENTH BASS** (pre-chorus). Each bar opens on a three-sixteenth gallop then plain eighths over root sixteenths; every fourth bar climbs into the next chord, a last bar of quarters.
- **A BAR RUNG, THEN THREE PICKUP CHORDS** (pre-chorus). One chord rung a whole bar, then a bar empty until three pickup chords into the next; the second time two pickups, then a figure on the root.
- **EVERY BAR PUSHED, CRASHES ON TWO, THREE, FOUR** (pre-chorus). Each new chord arrives on the and of 4 and rings over the bar line, the bass on 2, 3 and the push, the kick on the pushes, crashes riding the beats after it.
- **KICK EIGHTHS, CRASH ON ONE AND FOUR, TOM ANSWERS** (post-chorus / interlude). A build with the kick on every eighth and no backbeat, the band hitting on 1 and 4 and letting it ring, toms answering in one bar and snare pairs in the next, single high notes in the gaps.
- **TWO LOW BURSTS A BAR, THE KIT ON THE BURSTS** (post-chorus / interlude). Two bursts of low root sixteenths, four then five, and a hit on the last sixteenth, the kick and snare inside the bursts, silence between.
- **SIXTEENTH CALL, CUT SHORT ANSWER** (post-chorus / interlude). A bar of sixteenth riff round the root and its dark neighbours, then the same riff stopping after beat 2 while the drums go on through the gap.

One bass option was renamed so it isn't confused with an older one: THE ONE AND FOUR HITS ON THE LOW ROOT.

Can't be checked here: how they sound. Next: round thirteen's other sections.

## 0.291.0

**Round thirteen's choruses, part two: 20 more chorus types** from the owner's newest songs. They were read for their shapes only, never copied; the names are our own. Each type has its own guitar, bass and drums options, and keys, a second guitar (the lead lane) or an acoustic strum where the song had them, everything in 4/4 (the one triplet feel is written on a triplet grid inside 4/4). They're at the end of a chorus's TYPE list, after part one's.

- **CRASHES ON THE CHORD HITS EVERY OTHER BAR.** Chords on a pushed two-bar figure rung to the next hit, the drummer crashing with the hits in the first bar of each pair over open-hat eighths, a high note on 1 and 4.
- **THREE EIGHTHS FROM EACH OFF-BEAT HALF.** After the first downbeat the bass never plays 1 or 3: three eighths from 1-and and from 3-and, a pad stabbing on 1, 2-and and 4-and over a plain backbeat.
- **A HELD HIT, THEN PUSHES, A BAR OF EIGHTHS ANSWERS.** A chord struck and rung a beat and a half, then pushes; the next bar answers in plain eighths, the bass with the guitar, a busy double-time kit.
- **SIXTEENTH-PAIR HITS, A CLIMB INTO EACH.** A call bar of sixteenth pairs hit by the whole band with kick and crash, an answer bar round 2 and 3 over a backbeat, the bass climbing three steps into the next call.
- **A BAR RUNG, THEN TWO PUSHES A STEP UNDER.** One chord rung a bar, then the next on 1, the chord a step under pushed onto 3-and and back on 4-e, crashes with the pushes.
- **SIXTEENTH WALL WITH ONE HOLE ON TWO-E.** Almost unbroken sixteenth power chords with one silent sixteenth after beat 2, root sixteenths in the bass, open-hat eighths over a syncopated kick.
- **TRIPLET PIANO, SKIPPING BASS.** A triplet feel in 4/4: piano triads on every triplet eighth, the bass and kick on a skipping figure, triplet hats and a tambourine on 2 and 4.
- **KICK AND RIDE EIGHTHS, NO SNARE, PUSHED CHORDS.** The snare stops: kick and ride on straight eighths while the guitar pushes chords on 1-and, 3 and 4-and, every second bar a fuller figure.
- **HALF-NOTE CHORDS, A SIXTEENTH PICKUP INTO THREE.** Big chords on 1 and 3, every second bar a sixteenth pickup before each, the bass with pickups into the chords, an organ on the offbeats.
- **SNARE ON ONE, TWO AND THREE, FOUR LEFT EMPTY.** Guitar and bass on six eighths and a rested beat 4, the snare with the beats and also stopping, snare pairs over 3 and 4 in the second bar.
- **SIXTEENTH SCALE RIFF, SNARE ON TWO, THREE-E AND FOUR.** Guitar and bass on a sixteenth scale riff in unison, up from the root and back, the snare on 2, 3-e and 4, kick pairs on 1 and 3.
- **LOW BURSTS, A SIXTEENTH NEIGHBOUR LINE OVER.** Short syncopated low bursts on the root, a second guitar on unbroken sixteenths between two neighbouring notes, one cymbal on 2 and a tom pair after it.
- **HALF-TIME RIFF, THE SECOND BAR PUSHED.** A two-bar half-time riff whose second bar starts on 1-and, leaning forward every other bar, crash quarters over a snare on 3.
- **A CHORD RUN, THEN ONE HIT AND SPACE.** A bar of chords running up the scale on pushed eighths, then one chord on 2 and nothing, the drums carrying the space.
- **SNARE EVERY SIX SIXTEENTHS, A RUNNING KICK.** The snare on 1, 2-and and 4, the kick running on nearly every off-sixteenth, the riff filling the same holes, a ride from the third bar.
- **KICK SIXTEENTHS STOPPING FOR THE SNARE.** The kick on sixteenths all bar but the snare's beat, a low sixteenth bass drone, the guitars ringing half notes, strings answering in three stages.
- **BALLAD, THE KICK OFF THE ONE.** A slow ballad chorus: the kick skipping 1 for 1-and and 3 under ride eighths, busy strummed chords, piano eighths, the bass moving off the one.
- **UNISON BURST RIFF, SNARE ON TWO, TWO-A, FOUR, FOUR-A.** Guitars and bass in unison on two eighths and a sixteenth run, crash eighths over it, each backbeat doubled a sixteenth after.
- **LOW-HIGH-LOW IN 6+4+6 OVER KICK EIGHTHS.** Big chords struck once a bar, a second guitar jumping low, high, low in 6+4+6 sixteenths, root eighths in the bass, the kick on every eighth.
- **BASS NOTE, OFF-BEAT PAIR, SIXTEENTH RUSH.** An acoustic chorus: the low root, the chord on 1-and and 2, then sixteenth strums rushing to the bar line, a second part's off-beat pair.

Can't be checked here: how they sound. Next: round thirteen's other sections.

## 0.290.0

**Round thirteen's choruses, part one: 20 chorus types** from the owner's newest songs. They were read for their shapes only, never copied; the names are our own. Each type has its own guitar, bass and drums options, and keys, a second guitar (the lead lane) or an acoustic strum where the song had them, everything in 4/4. They're at the end of a chorus's TYPE list.

- **TWO STRIKES, A HIGH NOTE STABBED IN THE BACK HALF.** Half time: a low chord struck twice and left ringing, one high note of the key stabbed six times over 3 and 4 whatever the chord, the bass on the key's low root.
- **HALF-TIME BAR, THEN A BACKBEAT BAR WITHOUT ITS ONE.** A half-time bar of tied triad eighths, then a backbeat bar where nobody plays the 1 and the chord changes on 1-and; crash and china on every snare.
- **SYNCOPATED LOW UNISON, KICK WITH IT, CRASH EIGHTHS.** Guitar, bass and kick on one syncopated figure on the low root, a flat-five flick every second bar, the crash riding eighths.
- **HELD CHORDS, THE BASS BURSTS ON THREE.** The guitars only hold power chords; the bass does the moving, root quarters then a sixteenth burst on 3, the floor tom and open hat on the ands.
- **KICK AND TOM RUSH OVER ONE, SNARE ON FOUR.** Kick and floor tom on the first four sixteenths, a seven-sixteenth bass burst, one low chord rung with a high falling pair, the snare only on 4.
- **FOUR-NOTE ROLL UP, TWICE, THEN AIR.** Each chord rolled upward in four sixteenths on 1 (with the fourth) and on 2-and (with the third), the back half empty, the bass on two roots a bar in octaves, the keys pulsing the key's root.
- **THREE DOTTED HITS, ANSWERED IN THE BACK HALF.** A six-bar figure of full-band hits a dotted eighth apart with silence round them: a call, its answer, a hit alone, the answer, four hits and a fill.
- **THREE HITS, THEN FIVE, LOW AND WIDE.** Guitars and bass on wide low chords, three hits then five, each rung to the next, china quarters; a second guitar can tremolo the root and fifth above.
- **TWO-BAR RIFF WITH A HOLE IN THE MIDDLE.** A low unison riff: a pickup line into the next bar, which hits 1 and 1-e, leaves two beats empty and ends on two pairs; one high bent note to open.
- **RUNG CHORDS ON ONE AND FOUR, DOUBLE STOPS ABOVE.** Big chords on 1 and pushed onto 4, a lead running eighth-note double stops in thirds or sixths, half time on the ride bell.
- **SEVEN-SIXTEENTH SURGE, THEN RING.** The chord as seven straight sixteenths and rung; the next bar a hit, a burst on 2 and a pickup, an organ on 1 and 3.
- **FOUR EIGHTH HITS, THEN A BAR RUNG.** The band hits four eighths from 1 and one on 3-and with crashes, then rings the next bar while the kit answers with a china on 3.
- **STRINGS ON ONE, TWO-AND AND THREE, LOW DYADS ANSWER.** Strings carry the rhythm high with the next chord pushed, low root-and-second dyads answering in their own rhythm.
- **ONE STRIKE ON THREE, A BAR OF THREE QUARTERS, TREMOLO ABOVE.** One low chord a bar struck on 3 and rung over the bar line, a bar of three quarters in each four, a high tremolo on the key's notes that never follows the chords.
- **GUITARS OFF THE BEAT, BASS FILLS THE HOLES.** Guitar pairs just after the beats, never on one, a second guitar ringing the chord, the bass filling every hole, the kick on the pushes.
- **HALF-BAR STRING EIGHTHS, A PUSHED-ANDS BAR EVERY FOURTH.** A ballad chorus: strings in eighths for half of each bar over chord eighths; every fourth bar the band hits 1 and the ands with a crash on each.
- **BROKEN SIXTEENTH CHUG, SNARE ON TWO, TWO-A, FOUR, FOUR-A.** Guitar and bass on a broken sixteenth chug moving to a dark neighbour every second bar, each backbeat doubled a sixteenth before the next beat.
- **EIGHTHS FROM ONE-AND, A BAR OF ONE HIT ANSWERED ON FOUR.** Low eighths from 1-and, then one chord held while the bass answers with a high root on 4.
- **CHORD ON THREE EVERY OTHER BAR, RIDE AND A ONE-SNARE BAR.** A chord struck on 3 every second bar and rung two bars, the bass walking up to it, ride eighths with one snare a bar, on 1.
- **SIXTEENTH STRUMS OVER HAT PAIRS.** The lift is in the hats: closed pairs on every beat and open on the ands, a sixteenth acoustic strum, piano sixteenths off the one, bass pushes.

Can't be checked here: how they sound. Next: round thirteen's choruses, part two.

## 0.289.0

**Round thirteen, part two: 26 more verse types** from the owner's newest songs. They were read for their shapes only, never copied; the names are our own. Each type has its own guitar, bass and drums options (keys, lead or acoustic parts where the song had them), everything in 4/4 (the one 6/8 strum is written as a rolling triplet feel). This release also carries **0.288.0** (below), which was never published on its own: its Windows tests failed because one of its guitar parts (LOW SIXTEENTH LINE WITH THE THIRD AND HALF STEPS) read one note past the end of its list, which Windows filled with a wrong pitch. It's fixed, and every part of both releases was checked for the same mistake.

- **A BUSY BAR, THEN TWO CHORDS AND A HIGH ANSWER.** A two-bar cell: a busy palm-muted bar round the root, then two rung chords, a second guitar's high note answering on 3 and 4.
- **LOW CHORD, A STEP UNDER, HIGH TRIAD PAIRS.** One bar again and again: a low power chord three times, one a step under on 2-and, then the triad an octave up in two pairs; a dancing kick with a tom tag every fourth bar.
- **OFF-BEAT HAMMER FIGURE, ONE SHAPE ALL THROUGH.** A clean high figure off the beat on three notes of the key whatever the chords do, the bass on the roots with a three-note run into each change.
- **STABS ON ONE, TWO-AND, THREE-AND AND FOUR.** Guitars, bass and kick share one pushed figure under crash quarters; a clean line creeps up by half steps above.
- **BASS RUN FROM ONE-E, KICK OFF THE ONE.** The bass runs eight sixteenths from just after the bar line, no kick on 1, the guitar only ringing a high fourth on the quarters.
- **CHORD ON ONE, ANSWERS IN THE GAPS.** A four-bar plan of sparse chords, a second guitar's low dyads in the empty bars; from halfway the chords fill with eighths.
- **BASS ALONE: A ROOT, THEN CLIMBING PAIRS.** The guitars drop out: a bar of one held root, a bar of sixteenth pairs climbing, over a busy linear beat.
- **TRIPLET STRUM, A BARE HALF BAR EVERY OTHER BAR.** A clean strum in a rolling triplet feel (written in 4/4), the bass on the dotted beats with soft ghosts before them; every fourth half bar bare but for a pickup.
- **BASS BURST ON ONE, THEN DOTTED HITS.** Four bass sixteenths on 1, then hits three sixteenths apart walking to the next chord; the guitar strikes only twice a bar, an organ fills.
- **RIFF BAR, THEN ROOT SIXTEENTHS.** A syncopated power-chord riff stepping down, then two hits and muted root sixteenths; the kick doubles the riff bar under the ride bell.
- **PAIRED HITS ON EACH BEAT, OPEN HAT ON TWO.** Guitar and bass in unison pairs on 1, 2 and 3, the kick in pairs too, the open hat lifting 2; the eighth bar stops for a snare roll.
- **TWO NOTES, A CLIMB EVERY FOURTH BAR.** Only the root and the step above it, low and sparse, six eighths climbing every fourth bar, over half time.
- **PAIRED RIFF, A HAT RUN WITH A HOLE.** Low notes in pairs with a gap and four to end the bar, the hats running seven sixteenths and stopping for an open hat and the pedal hat.
- **TWO HITS, A BAR OF SPACE, CLAPS AND SHAKER.** Guitars and bass hit on 1 and 2-and only, over claps, a shaker and a broken kick; one held string note a bar steps down.
- **PICKED CHORD IN PUSHES, THE BASS IN ITS RHYTHM.** The chord picked a note at a time in a two-bar push rhythm, the bass in the same rhythm, a string note on a bar's last sixteenth now and then.
- **TOMS AND BASS IN ONE FIGURE, A LOOSE STRUM.** No kick or snare: the floor toms and the bass share one syncopated figure under a loose strum with flurries before each bar line.
- **TWO HITS AND A PICKUP OVER A DOUBLE-TIME BREAKBEAT.** Two hits at the bar's start and the next chord pushed on 4-and, the rest left to a fast breakbeat.
- **RIFF PAIR, CHROMATIC SLIDE-DOWN ANSWERS.** Two bars of a low muted riff, then two where guitar and bass slide down by half steps while the kick eighths stop for them.
- **GRACE INTO THE ROOT, THE BACK HALF EMPTY.** An acoustic figure that fills the first half of the bar: a grace into the root, the fifth and octave rung, the flat seven under from 3; the fourth bar fills.
- **ROOT, ROOT, TWO, FLAT THREE, KICK ON TWO-A.** Guitar and bass climb root, root, two, flat three in muted eighths twice a bar; the kick hits 2-a, the open hat sits on the snare.
- **OCTAVES ON ONE AND TWO, A LATE PAIR NEXT BAR.** Octaves on 1 and 2, then silence until two notes on 4 and 4-and of the next bar (or a clean octave pedal with a falling inner note); dry half time.
- **BASS ON TWO AND FOUR, PIANO TOP NOTES MOVING.** No rhythm guitar: the bass only on 2 and 4, falling by half steps, the piano's chord on 1 with its top note moving; a broken hip-hop kick.
- **AND-A STRUM OVER FOUR ON THE FLOOR, ORGAN SMEARS.** A strum on every beat and its and and a over four on the floor, an organ holding chords and smearing into a walk down every eighth bar.
- **EIGHTH PAIRS, A HOLE ON THREE, PUSHED OVER.** A two-bar riff of single notes in eighth pairs, a hole on 3 and its last note pushed over the bar line, the crash quarters leaving 1 to the push.
- **SYNCOPATED RIFF, BELL SIXTEENTHS, HALF-BAR FILL EVERY SECOND BAR.** A syncopated riff on the root, the flat seven and the fourth over ride bell sixteenths; every second bar the bell stops for a snare and tom fill.
- **PICKED SIXTEENTHS, A SOFT PASSING BASS NOTE INTO EACH CHANGE.** A fingerpicked acoustic arpeggio, each half bar ending on a soft note a step from the next root, so the bass walks into every change.

Can't be checked here: how they sound. Next: round thirteen's other sections.

## 0.288.0

**Round thirteen, part one: 27 new verse types** from the owner's newest songs. They were read for their shapes only, never copied; the names are our own. Each type has its own guitar, bass and drums options (keys, lead or acoustic parts where the song had them), and everything is in 4/4 (the one triplet feel is written on the triplet grid).

- **THREE LATE CHORDS, A RUNG NOTE ANSWERS.** The first half of every bar left empty: three late chords tied over, then one rung note answers; the kick with the chords, no snare.
- **SIDESTICK ON THREE AND THREE-A, FIFTH-UNDER DYADS.** A dyad of the fifth under and the root on a few hits, the bass on 1 and 2, the sidestick on 3 and 3-a in place of a snare.
- **BASS AND KICK COME IN ON THE AND OF ONE.** A low sixteenth guitar line; the bass and kick never play beat 1, a shaker carpet and a plain backbeat hold the time.
- **TRITONE STABS OVER A SIXTEENTH ROOT.** A high flat-two and flat-five dyad and the root's chord in turn over root sixteenths that rest on 4; a tom-heavy kit with a tambourine.
- **OCTAVES ON THE BACKBEAT, KICK ON THE ANDS.** Low root eighths jumping an octave on 2 and 4, the kick on every and against a plain backbeat.
- **ROOT AND A STEP ON EVERY BEAT.** One three-sixteenth cell a beat: the low root, the note a step over it twice, a rest; the bass doubles it one bar and syncopates the next.
- **OCTAVE PULSE, DOTTED PICKING ABOVE.** Keys hammer the key's tonic in octaves on every eighth, a clean guitar picks chord tones on the dotted eighths, two roots a bar.
- **BASS GROOVE, GUITAR PINGS IN TURN.** The guitars leave the groove to the bass and drums: a low flat seven one bar, a high root the next; a china on 1, 2 and 4.
- **BELL BURSTS AFTER ONE, A HIGH TRITONE SEESAW.** Kick and cymbal on 1 only, the ride bell in three-sixteenth bursts after it, a high root and flat five seesawing in a few bars.
- **LOW CHORD HELD, SOFT HIGH SHAPE WITH A MOVING TOP.** One low chord a bar over soft hand percussion, a very soft high shape on the lead lane whose top moves late in the bar.
- **CHORDS A SIXTEENTH AHEAD OF THREE AND ONE.** No snare or cymbals: chords struck just before 3 and 1 and held across, the bass locked to a kick ahead of the beats.
- **RUNG TRIADS OVER A NEIGHBOUR-NOTE BASS GROOVE.** Rung middle triads, a step down every other bar, the bass on the lowest root and the half step over it; the snare on 2, 3-e and 4.
- **WAH STABS OVER MUTED SCRATCHES.** A low two-bar bass groove, short two-note stabs and a second guitar's dead-string scratches; nothing sustains.
- **UNISON OFF-BEATS OVER A FRONT-LOADED KICK.** Guitar and bass in low unison on the ands with a run up them, the kick filling the first half of the bar.
- **A CHORD BAR, THEN THE LOW STRING ANSWERS.** The chord picked in eighths for a bar, then the low root in eighths after a beat and a half of rest.
- **THE CRASH WALKS TO THREE AND FOUR.** A backbeat with the crash on 1, then a bar where kick and crash land on 3 and 4 with a riff that stops after 3.
- **HIGH STABS OVER A SECOND-HALF CHUG.** High octave stabs on 2, 3 and 4-and, a low chug through beats 3 and 4, the bass filling beat 2.
- **3+3 RIFF WITH CRASHES ON ONE AND TWO-AND.** A low riff in 3+3+4 with a muted tail, crashes on its two pushes, high guitars trading a two-note call on the lead lane.
- **OPEN-STRING EIGHTHS, A SECOND GUITAR IN THREES AND A GAP.** Chord tones on every eighth over the key's low root ringing, a second guitar's three eighths and a rest.
- **SHELL CHORDS ROCKING A HALF STEP, BASS LATE AND ON THE ANDS.** Eighths on a root, third and flat-seven shell sliding down a half step every other bar.
- **GALLOP CHORDS, HOME BAR BETWEEN.** Gallop power chords on every beat over four on the floor: two chords a bar, then a bar back on the first chord.
- **THREE HITS, A HOLD, THREE ANSWER.** Stop time: three hits, a chord rung a bar, then hits on 2, 3 and 4 answering; the band only marks the hits.
- **STEEL SIXTEENTHS WITH A BREATH AFTER ONE AND THREE.** A ballad verse on an acoustic strumming sixteenths with no stroke just after 1 and 3, a busy bass, tambourine on the backbeat.
- **EIGHTHS THAT LEAVE OUT ONE AND THREE.** Power-chord eighths that never land on 1 (and in odd bars skip 3 too), no hats at all, tom runs in bars seven and eight.
- **PAIRS ON THE DOTTED GRID, FOOT ON THE EIGHTHS.** Kick, bass and keys pairs on the dotted eighths, the pedal hat on the eighths and the hand between, a pickup into each bar.
- **A PAIR ON ONE, A DIFFERENT TAIL EACH BAR.** The same two eighths open every bar, then a different tail in a four-bar plan; a second guitar sneaks the next chord in on 4.
- **FIVE AND A BREATH, IN TRIPLETS.** A triplet feel: five triplet eighths on the low root and a rest twice a bar, kick and snare on the middle triplet of each beat.

Can't be checked here: how they sound. Next: round thirteen's verses, part two.

## 0.287.0

- **A song saved as a blueprint keeps the gaps between its sections.** Since 0.283.0 sections can sit anywhere on the SECTIONS row with empty bars between them, but SAVE... in BLUEPRINTS laid them end to end. Now each section is saved at its own bar, the blueprint's strip shows the gaps, and using it in another song puts every section (and its chords) back in the same place. Our own blueprints still lie end to end.

## 0.286.0

- **Choose which bars to keep when a section gets shorter** (you asked). Pick a shorter length from a block's length menu (right-click > MORE..., or the block editor's LENGTH box, or Other...) and nothing is cut yet: a window of the new length appears over the block, and the bars outside it are shaded down the whole arrangement. Drag the window along the block like a cycle range (or click a bar to move it there). Then press KEEP (or Enter, or double-click the window): those bars become the section, moved to its start, and the rest of its music goes. CANCEL (or Escape) leaves it as it was.
- Linked copies keep the same bars.
- Making a block longer from the menu works as before: what follows moves.
- One undo step takes it back.

## 0.285.0

- **A block's right edge now keeps its music too** (you asked). Dragged in, the block ends earlier and nothing in the song moves: the bars it lets go become a gap with their music still in them, the same as the left edge. Dragged back out, it takes those bars in again, music and all. Dragged out far enough to run into the next block, it still pushes that block (and the ones after, if they're in the way) later, music with them.
- The length menu (right-click a block) works as before: making a block shorter there drops the music in the bars cut off.
- A block ending on a SHORT BAR transition still drops the music past its new end when its right edge is dragged in (the short bar has to stay on its last bar).

## 0.284.0

- **Drag a SECTIONS block's edge to change its length** (you asked). Point at either end of a block: the pointer turns into the left-right arrows, then drag. It snaps to the nearest bar line and shows the block as it would be while you drag.
  - **The right edge** works as the length menu does: longer pushes only the block it runs into (and the music from there on), shorter leaves a gap. The bars cut off the end of a block lose their music, as with the length menu.
  - **The left edge** moves where the block starts and keeps where it ends. Nothing moves in the song: dragged earlier, the block takes in the bars before it (never past the block before); dragged later, those bars are left as a gap with their music still in them.
  - A linked copy changes with its links, as with the length menu.
  - One Undo puts it back.

## 0.283.0

- **Sections go anywhere on the SECTIONS row** (you asked: "i need to be able to create a section and drag it wherever i want"). Blocks no longer have to sit end to end from bar 1, and there can be empty bars between them.
  - **Make one where you want it:** double-click any empty bar on the SECTIONS row, pick the section (Chorus, Verse...), then its length. It starts on that bar. A chorus 32 bars in: double-click bar 33.
  - **Drag it anywhere:** grab a block and let go on any bar. Its music (the parts on every track, its chords, markers, automation, tempo changes) goes with it, and the space it leaves stays empty.
  - **Dropped onto other blocks:** they move later just far enough to make room, and the ones that already have room stay put. Dropped inside a block, it goes in front of it (the block's first half) or after it (its second half).
  - **Made longer:** it only pushes the block it runs into. **Made shorter, or deleted:** a gap is left; nothing after it moves.
  - The other ways of adding sections are as before: + SECTION and ARCHITECT's + ADD add after the last block, a blueprint lays its sections end to end from bar 1, and Insert Before / After put an empty block straight after the one before, pushing what's there.
- Songs saved before this version open exactly as they were (their blocks end to end from bar 1).
- Not yet: dragging a block's edge to change its length, and saving a song with gaps as a blueprint (its sections are saved end to end).

## 0.282.0

- **Separate Stems no longer stops when the graphics card gives up** (your report: "THE GPU WILL NOT RESPOND TO MORE COMMANDS", error 887A0006). That's Windows resetting a graphics card whose one job ran too long. Now the studio does the same step again on the processor, carries on with the rest there, and doesn't ask the card again until you restart the studio. The stems come out the same, only slower. The session log notes when it happens.
- Why the card gave up isn't known yet: the vocal model is very large, and Windows allows a graphics card about two seconds for one job. If it happens every time on your card, THE PROCESSOR from the start saves the failed attempt.

## 0.281.0

- **The BOOSTER's fader matches the mixer's** (you asked). The Inspector's BOOSTER level fader had kept PR7-C's chrome channel-fader cap. It now has the mixer faders' look: the groove lit in the family gradient from the bottom up to the cap, and the black cap with the neon-lit stripe. Its scale, range and behaviour are unchanged.

## 0.280.0

**STEMS TO MIDI, part three: the drums, onto PR7-D's map.** That finishes the plan: separate a song, and every stem comes out as MIDI.

- **Notes to MIDI: Drums (onto PR7-D's Map)** in any audio clip's menu. It reads kick, snare, toms, hi-hat and cymbals and writes them onto a new drum track "<track> MIDI" under the clip, which plays PR7-D on its own map (General MIDI notes if PR7-D isn't there).
- **Separate Stems'** box is now THEN EVERY STEM TO MIDI: vocals and bass through ORACLE, the other stem through Basic Pitch, the drums through this.
- **The reader is ADTOF** (Zehren, Alunno and Bientinesi), trained on 359 hours of real songs. It's the most accurate drum reader we could find. **Its licence is non-commercial (CC BY-NC-SA 4.0):** fine for your personal use, not for selling, as agreed. So it isn't in the zip: DOWNLOAD THE MODELS on the Separate Stems page fetches it (1.8 MB) with the stem models. If you already have those, it downloads just this one.
- **How exact the port is:** our C++ gives exactly the hits ADTOF-pytorch's own Python gives, on a test groove (23 of 23) and on the drum stems of two real songs (180 of 180, 140 of 140).
- **How much separation costs:** on the first song, the hits read from our separated drum stem matched those from its real drum stem with a score of 0.89 (kicks and hats all there, a third of the snares and the few toms lost). On the second song they matched exactly.
- **Velocities are ours:** ADTOF says only where each drum is hit, not how hard. Each hit's velocity is its drum's own frequencies' level at the hit, against that drum's loudest (30 dB quieter: velocity 38).
- **Not yet:** ride against crash (ADTOF has one cymbal class, written as a crash), open against closed hi-hat, and ghost-note detail.
- **DOWNLOAD THE MODELS** now checks each file against the size the server reports, not one written into the studio (0.278.0's stale size refused the right file).

## 0.279.0

**STEMS TO MIDI, part two: chords, guitars and keys.** ORACLE reads one note at a time, which suits a voice or a bass but not chords. This adds a reader for several notes at once.

- **Notes to MIDI: Several at Once (Chords, Guitars, Keys)** in any audio clip's menu. It reads the clip as it plays and writes the notes onto a new instrument track "<track> MIDI" under it, each note with its own velocity. On that MIDI part, **Detect Chords** (part menu) then fills the chord track.
- **Separate Stems** with THEN THE VOCALS, BASS AND OTHER TO MIDI now also turns the Other stem (the guitars, keys and the rest) into MIDI.
- **The reader is Spotify's Basic Pitch** (Apache 2.0). Its small trained model (230 KB) ships beside the app, so nothing more is downloaded, and it runs on the processor in seconds. Its own Python note-making code was ported to C++, and on a test sound it gives exactly the notes its Python code gives.
- **Our own tidy.** Basic Pitch hears a note's upper harmonics as faint extra notes (an octave, an octave and a fifth, two octaves up). A note is left out when a note at least 1/0.7 times as strong (about 43% stronger) is sounding at one of those intervals under it as it starts. Played octaves and power chords, which are about as loud as their roots, stay.
- **How good it is:** on two songs of the MUSDB test set, the notes read from our separated Other stem matched 78% and 66% of those read from the song's real Other stem (the separation loses a little). Nothing can yet say how close either is to what the players played. Expect to tidy the MIDI by hand, more for distorted guitars than for clean keys.
- **Fixed: Separate Stems on a 48 kHz interface.** The studio holds recordings at the interface's rate. Separate Stems read the clip as if it were at 44.1 kHz, so on an interface running at 48 kHz the stems came out slower and about 1.5 semitones flat. It now reads the clip at the studio's own rate and resamples properly (with a low pass first) to the models' 44.1 kHz. A new test plays a 44.1 kHz 440 Hz tone through a 48 kHz studio and checks it comes back at 440 Hz and the right length.
- Not yet: drums to MIDI (part three), pitch bends from the reader.

## 0.278.1

- **DOWNLOAD THE MODELS works.** The SCNet drum-and-bass model on the models release is 221,658,331 bytes (the final conversion, with its tables built in), but the studio still expected the earlier test conversion's size, so its download would have stopped with "stopped short". The file itself is the right one (its checksum is the one the separation was tested with); only the expected size changed.

## 0.278.0

- **STEMS TO MIDI, part one: the vocals and the bass** (the owner's plan: stems into ORACLE, MIDI out).
  - **Separate Stems** has a new box, ticked to start with: **THEN THE VOCALS AND BASS TO MIDI (ORACLE)**. After separating, ORACLE finds the notes of the Vocals and Bass stems and writes them onto a new MIDI track straight under each stem ("Vocals MIDI", "Bass MIDI"), each note at its own velocity.
  - **On any audio clip,** the menu has **Notes to MIDI with ORACLE**, in two kinds: "a voice or a lead" and "a bass, down to A0".
  - **The bass range:** ORACLE usually listens from 60 Hz up. That misses the lowest notes of the band's drop A bass (A0 is 27.5 Hz), so the bass kind listens from 25 Hz. A test plays A0, E1, A1 and D2 and checks they come back as exactly those notes.
  - **Fixing notes:** the notes found stay in ORACLE, so you can put any right there (double-click the stem) and extract again. A note ORACLE got wrong is easier to fix there than in the MIDI.
  - **Next:** chords and rhythm guitar from the "other" stem, then the drums onto PR7-D's map.
- **The stem models are published** ("Stem models" release): the workflow that converts them couldn't start at first because two of its Python libraries didn't match.

## 0.277.0

- **SEPARATE STEMS** (the owner asked for the cleanest stems a stereo mix can give, to take into ORACLE for MIDI). Right-click an audio event and choose **Separate Stems (Vocals, Drums, Bass, Other)...**. The event is split into four stems, which land on a new folder track "<event> STEMS" straight under its track, an audio track for each stem, lined up where the event was. The original event is muted; the stems add back up to it exactly.
  - **How:** four trained models, chosen by measuring them on songs whose true stems are known:
    - the vocals come from BS-RoFormer, the cleanest vocal model there is;
    - the rest goes to Demucs v4 fine-tuned (Meta's) and SCNet XL, and the two are mixed: SCNet for most of the drums, half each for the bass;
    - "other" is what's left.
  - **How clean:** on two songs from the standard test set (24 s each), SDR (higher is cleaner) was vocals 14.7 and 15.6 dB, drums 10.4 and 12.8, bass 11.0 and 16.7, other 11.3 and 10.8. On the first song, Demucs alone gave drums 8.3.
  - **Runs on your graphics card** through DirectML (any DirectX 12 card, your NVIDIA included), or on the processor. The progress box shows how far it has got, and CANCEL stops it. **BEST** (the default) is a little cleaner and slower than **FASTER**.
  - **The models (about 1.2 GB)** are downloaded once, from the separate "Stem models" release of this repo, into Documents/Paragon PR7-S/Stem Models: DOWNLOAD THE MODELS on the Separate Stems page. ONNX Runtime (Microsoft's, MIT licence) comes in the zip beside the app: keep onnxruntime.dll and DirectML.dll in the same folder.
  - **What it can't do:** separate two guitars from each other, or a guitar from keys (both are in "other"). Faint bleed between stems remains; it's quieter than with the older models, but it's there.
  - **Not checked here:** the sound by ear, and the graphics card (the cloud machine has none; the tests run the processor).

## 0.276.0

- **VariAudio is now ORACLE** (the owner's name). The window is "Paragon PR7-S: ORACLE", the clip menu's item and the key command read ORACLE, the Edit History names its steps ORACLE, and the key that reads a recording's notes is FIND THE NOTES (was EDIT VARIAUDIO). Songs and settings are unchanged: everything ORACLE did before is kept in songs as before.

## 0.275.0

- **CONVERT in KEYS** (the owner asked, for the Stream Deck): every CONVERT choice is now a key command under MIDI in KEYS, 45 in all (three ways x fifteen values), named like "Convert: Chop Into 1/8", "Convert: Set Lengths To 1/16 Triplet", "Convert: Snap Starts and Lengths To 1/4 Dotted". None has a key to start with: give one in KEYS (or put it in a macro), then point a Stream Deck Hotkey button at that key. Each works on the MIDI editor's selected notes (none selected: the whole part), only while the editor is open, one undo step, as the menu.

## 0.274.0

- **CONVERT in the MIDI editor** (the owner asked: highlight some MIDI and turn it into eighth notes, quarter notes, sixteenths, 32nds...). A new CONVERT key under QUANTIZE opens a menu with three ways, each offering the whole note to the 32nd, dotted half to dotted sixteenth, and triplet half to triplet 32nd:
  - **Chop Into Repeated Notes:** each selected note becomes repeated notes of that value across its own length, at the same pitch and velocity. A held two-beat chord becomes four eighth-note hits; notes no longer than the value stay as they are.
  - **Set Every Length To:** each note keeps its start and pitch, and its length becomes the value.
  - **Snap Starts and Lengths To:** starts move onto that grid (as QUANTIZE) and lengths round to a whole number of the value, at least one.
  It works on the selected notes, or on the whole part when nothing is selected, as QUANTIZE does; it's one undo step, and the converted notes stay selected for the next try. A changed note never runs into the next note of the same pitch, and two of one pitch snapped onto the same spot become one (the louder kept).

## 0.273.0

- **Every question box in the progress box's design** (the owner asked: all dialogue and confirmation boxes as the main box of 0.272.0). The PR7-S mark now runs large and centred across the top of every question box (saving, deleting, renaming, the warnings and notices), with the title and message centred under it in a larger font (the title 26, the message 20, as the progress box's), and the keys a little taller (34 px). Before, a small mark sat at the top left with the text beside it. Boxes that ask for a name or a choice keep their field under the message.

## 0.272.0

- **The mixer's faders lit like PR7-G's graphic EQ** (the owner asked). The cap's light was a thin coloured line; it is now the unit's lit key stripe, the same neon tube the PR7-G's EQ faders and lit keys have: a red glow round it and a white-hot core. The slot and the lit bar from the foot to the cap are as before, in the family gradient. This applies to every channel's volume fader in the mixer, in its window, and in the Inspector's FADER section.
- **The track list without the volume knob** (the owner asked). Each track's level meter now sits at the row's right end where the knob was, and the track's name runs up to it, 32 px further than before, so longer names fit. A track's volume is still set in the Inspector, the mixer and its automation lane. Short (zoomed-out) rows show the meter now too.
- **The progress box: the PR7-S mark readable** (the owner chose it from three mock-ups). The mark was squeezed into a small square at the top left, a few pixels tall; it now runs large and centred across the top, with what's being done centred under it (on two lines when it's long: it was cut off on one) and the bar under that, with CANCEL beside it. The line "The studio carries on when it's done" is gone. The box is 520 px wide (was 460).

## 0.271.0

Two of your asks: Import Tracks from Project, and the automation that went messy when SECTIONS blocks were moved or edited.

**IMPORT > Tracks from Project...** brings tracks from another PR7-S song into this one, working the way the manual's Import Tracks from Project does. Choose a song, then its Import Options dialog opens:

- **TRACKS:** every track of that song, each with a tick to import it and a DESTINATION: NEW TRACK, or one of this song's tracks of the same kind (a folder onto a folder).
  - The buttons: SELECT ALL, DESELECT ALL, EXPAND ALL and COLLAPSE ALL (folders), SELECT MATCHING (the ticked tracks onto your tracks with the same name), RESET (back to NEW TRACK), and a search.
  - Ticking a folder ticks what's in it.
  - The song's tempo track, signature track, chord track, marker track and SECTIONS row are listed first. Each replaces this song's.
- **TRACK DATA TO BE IMPORTED:**
  - EVENTS AND PARTS; on existing tracks, REPLACE ALL EVENTS AND PARTS or ADD EVENTS AND PARTS.
  - IMPORT POSITION: ABSOLUTE, RELATIVE or CURSOR. Cursor puts the other song's start at your playhead. It can't be used when the signature track is ticked, as the manual says.
  - RANGE (bar.beat to bar.beat, or USE LOCATORS): only what's inside it.
  - CHANNEL AND INSPECTOR SETTINGS: volume, pan, EQ, channel strip, booster, the instrument and inserts with their settings, sends, output, MIDI input and channel, drum map, quick controls.
  - AUTOMATION. Turning it off when importing onto an existing track resets that track's automation, as the manual says.
- **IMPORT POSITION FOR NEW TRACKS:** below the selected track, or at the bottom of the track list.
- **PROJECT SETTINGS:** both songs' file names, sample rates, tempos and signatures.
- **MEDIA FILES:**
  - COPY TO ACTIVE PROJECT FOLDER. Off, the recordings are used where they are.
  - CONVERT SAMPLE RATE. Available when the rates differ and the files are copied; it writes the copies at this song's rate.

Rules followed from the manual:

- Never imported: R / W, record enable, monitor, mute, solo and visibility. R comes on again for a track whose imported automation has points, since that's how the studio plays automation.
- Tracks that point at each other keep doing so: sends, outputs, folders and link groups.
- A channel that isn't imported is looked for here by name. Not found: the output goes to the master and the send is left out. The report says so.
- A group, FX channel or folder chosen as a destination is replaced by the imported one. A folder's old tracks go, and the imported folder's tracks take their place.

Not like the manual, because the studio hasn't got these:

- **Track versions:** "Create a New Track Version" isn't offered.
- **A project start time and frame rate:** a song always starts at bar 1, so RELATIVE POSITION is the same as ABSOLUTE.
- **Undo doesn't take new tracks away again,** as with any track you add. It does put back what the import changed on existing tracks.

**Automation when SECTIONS blocks move or change length.** Every move or length change used to add two automation points at every block's edges, on every automated lane, even for blocks that didn't move and where the line already ran through smoothly. A few moves left lanes full of pairs of nodes at every section line. Now:

- blocks that stay where they are get no new points;
- an edge point isn't added where the lane already has one;
- an edge point that changes nothing is left out: one sitting on the straight line between its neighbours, or a step holding the same value.

Your own points are never removed. Each block still keeps its own levels wherever it lands. Moving a block back and forth no longer grows the lane: tested five times over.

## 0.270.0

**Round twelve, part seven: six new solo styles** from the owner's new songs' solos (shapes only, our own names). With the lead lane on, pick them from its Solo Style menu:

- **FALLING CELLS, TURNS AND SWEEPS, BAR BY BAR.** An eight-bar plan, each bar on its chord: falling four-note cells and a held note, a falling scale, climbing neighbour turns, the triad down, three-note triad cells falling, chromatic turns round the fifth, an octave dyad.
- **TWIN PICKUPS, CHROMATIC TURNS.** Two leads a third apart: five eighths climbing from 2-and, four eighths round the octave on the next bar's 3 and 4, then held notes a half step apart and sixteenth turns.
- **CLEAN DOUBLE STOPS, THEN TWIN THIRDS.** Double stops slid into and held, a six-note run down every second bar, then eighth phrases round the chord tones, a second lead a third under for the last quarter.
- **RUNS, THEN A SWEEP ON EVERY CHORD.** Two calm bars, an arpeggio up and a chromatic fall, sixteenth climbs from the 1-e into held notes, then each chord's triad swept up and down to close.
- **CHROMATIC CLIMBS, TWIN TREMOLO.** Two leads: held notes and chromatic sixteenth climbs, a falling arpeggio, a motif doubled an octave down; then one note picked over and over and a jump up held, a step lower each bar.
- **HELD, FLUTTER, DIMINISHED CELLS, CLIMB.** Held notes on the root, octave and fifth, a bar of a two-note flutter, five-note diminished cells moved up the chord, then quarters climbing a step at a time to a held top.

The songs' sextuplet runs and sweeps are written as sixteenths (the instruments' shortest note), and the twin leads' second voice goes to the lead lane's second track. That finishes round twelve. Can't be checked here: how they sound.

## 0.269.0

**Round twelve, part six: eighteen shared lane options.** Every section type can now use these in its lane menus (after its own options; the bass ones stay in front of LOCKED WITH THE KICK). Sixteen are options of round twelve's own types, shared exactly as they play there; two are new:

- **Guitar:** A LOW PEDAL UNDER THE FIFTH AND SIXTH, IN FIVES; ROOT AND FLAT FIVE TREMOLO, HALF A BAR EACH; THE LOW ROOT IN THREES AND A REST; ROOT AND CHORD GRABS; EIGHTH CHORDS, EVERY CHANGE TIED IN FROM FOUR-AND.
- **Drums:** KICK AND RIDE ON TWO AND FOUR ONLY (new: nothing else in the kit); KICK AND CRASH ON THE CHORDS, SNARE BURSTS IN THE GAPS; HALF TIME, TOMS ON ONE AND TWO BEFORE THE SNARE; TRAIN BEAT, A THREE-TOM PICKUP EVERY EIGHT; KICK ONE AND THREE, OPEN QUARTERS, A DOUBLE-KICK FOURTH BAR; SNARE ON TWO-AND AND FOUR, OPEN QUARTERS; DOUBLE KICK, RIDE BELL PAIRS; KICK AND SNARE TRADING SIXTEENTHS, RIDE SIXTEENTHS.
- **Bass:** A SIXTEENTH FILL IN THE GAP BARS; ROOT EIGHTHS, OCTAVE POPS.
- **Keys:** FOUR-NOTE CELL FOLLOWING THE CHORDS (new: the chord's root, third, root and the fifth under in sixteenths, moved onto every chord); PIANO EIGHTHS, ROOT UNDER A MOVING TOP; ROOT AND FLAT SEVEN ROCKING, A THIRD UP ON THREE-AND.

Not shared: the options that read the guitar lane (they'd be empty under a type whose guitar is out), and the acoustic part (shared acoustic options are styles of their own). Can't be checked here: how they sound.

## 0.268.0

**Round twelve, part five: twelve new transitions** (INTO THE NEXT on a SECTIONS block) from the owner's new songs, shapes only, our own names. Each changes only the block's last bar or two:

- **THREE FALLING DOTTED HITS, HALF A BAR SILENT.** Three chords falling on 1, 1-a and 2-and with the kick and crash, then silence.
- **QUARTER-NOTE CHORD CLIMB, SNARE SIXTEENTHS ON THREE.** A chord on every beat climbing a half step at a time into the next section, snare sixteenths through beat 3.
- **KICK SIXTEENTHS, SNARE IN THREES, CHORDS CLIMB HALF STEPS.** The kick on every sixteenth, the snare in threes with a tom after each, chords climbing on 1, 2 and 3.
- **KICK AND TOM EIGHTHS IN UNISON, SNARE ON FOUR.** The kick and floor tom together on the eighths, the snare and crash on 4, three low notes falling under.
- **CRASH EIGHTHS, KICK AND SNARE ANSWERING.** The crash on every eighth, the kick and snare trading, the band stabbing with the kick.
- **SNARE AND CRASH ON EVERY BEAT, KICK PAIRS BETWEEN.** Two bars of the snare and crash on every beat with kick pairs between, two toms at the end.
- **BAND OUT, HATS IN THREES UNDER AN ARPEGGIO.** One hit, then only hats in threes and the ride under a guitar arpeggio alone (a lead-in to a solo).
- **DOTTED-HALF CLIMB BY HALF STEPS.** Three chords a dotted half apart over the last two bars, each a half step higher.
- **UNISON SCALE RUN INTO A DIMINISHED ARPEGGIO.** The band in unison up the scale in sixteenths, then up a diminished arpeggio in eighths.
- **SILENCE, THEN ONE CHINA.** The chord cut after a beat with a tom pair, then silence but for one china on the last 4.
- **DOMINANT EIGHTHS, ONE HIT, SILENCE.** The key's five chord in eighths, then one band hit and silence.
- **HELD HIT, A KICK PAIR ON THREE.** One hit held a bar, then a silent bar with just a kick pair and a snare on 3.

Can't be checked here: how they sound.

## 0.267.0

**Round twelve, part four: eight new intro and outro types** from the owner's new songs (shapes only, our own names), each with its own options per lane. This release also carries **0.266.0** (below), which was never published on its own.

- **DISSONANT DYAD SIXTEENTHS ALONE, THEN THE BAND** (intro). One guitar alone in sixteenth dyads, the low note falling a half step each beat against a top a fourth, a tritone or a third above. The drums come in with a pickup on the last bar's 4 and 4-and, or with a bar of double time.
- **CRASHING CHORD, FIVE CHROMATIC EIGHTHS, TOM ROLLS** (intro and outro). A power chord on 1 with the kick and crash, then five eighth chords moving by half steps round the root, the next bar a step lower. A tom roll fills the held part; a second guitar can double it an octave up.
- **DOTTED MUSIC BOX OVER A CREEPING BASS** (intro). A high music box on the dotted quarters, the bass holding roots and climbing by half steps in the last bar, the guitars and drums out. A piano can double the music box from halfway.
- **BASS FIGURE ALONE, THEN TWIN GUITARS** (intro). The bass alone with a figure, then two guitars a third apart circling the chord over root bursts, the kick with the bursts.
- **PEDAL RIFF, HITS, THEN KICK AND SNARE TRADING** (intro). A sixteenth pedal riff with a second guitar a third up; the drums hit the riff's tops, then the kick and snare trade sixteenths under the ride.
- **SIXTEENTH BURSTS UNDER A CHROMATIC RIFF** (intro). Root bursts in sixteenths with the kick, the snare on each burst's ends and toms between. With the lead lane on, a lead falls chromatically and runs up the chord in thirds. The songs' sextuplets are written as sixteenths, the owner's shortest note.
- **BEATS IN 3+3+2 ACROSS TWO BARS, UNISON HITS** (intro). Two three-beat cells and a two-beat cell over two bars, in 4/4, the snare and toms on the guitar's hits.
- **CLUSTER CHUGS, A PEDAL LEAD, DOUBLE KICK TO END** (outro). Five-hit clusters under a high pedal lead, half time with crash eighths, double kick in the last quarter or two unison hits to end.

The second guitar and the twin lead's second voice go to their lane's second track, as before.

Can't be checked here: how they sound.

## 0.266.0

**Round twelve, part three: ten new types for the pre-chorus, interlude, bridge and breakdown** from the owner's new songs (shapes only, our own names), each with its own options per lane:

- Pre-chorus: **BASS FILLS THE GAP BARS, CHORDS WALK UP ON THE DOTS** (chords ring in turn with bars the bass fills, then chords climbing on the dotted quarters) and **HALF-NOTE CHORDS A FIFTH APART, A SIXTEENTH LINE** (two half-note chords a bar, the second a fifth higher, a sixteenth line over them).
- Interlude / post-chorus: **TWIN LEADS IN SIXES OVER A DOUBLE-TIME BEAT** (two leads in six-sixteenth cells, the second voice for the lead lane's second track, root sixteenths pumping under), **GALLOP KICK, OCTAVE BURSTS, A PEDAL IN FIVES** (root-octave bursts on 1 and 3 with the pedal between, a gallop kick) and **CLEAN PENDULUM ARPEGGIO, STRINGS AND BRASS JOIN** (a clean arpeggio swinging between two notes, the strings and a brass line coming in over it).
- Bridge: **ROOT IN THREES AND A REST UNDER A STRING LINE**, **TWIN MELODY, THE BASS DOUBLING, A CHORD HELD** and **HALF TIME, TWO CHORDS, PIANO ROCKING OVER**.
- Breakdown: **DOUBLE KICK UNDER A SLIDING PEDAL RIFF** (eighth chords sliding down from the octave with the pedal between, over double kick) and **RING, RIDE, BURST IN THREE-BAR TURNS** (a chord rung, a bar of ride, then a root burst, three bars a turn).

Can't be checked here: how they sound. (Published inside 0.267.0.)

## 0.265.0

**Round twelve, part two: seven new chorus types** from the owner's new songs (shapes only, our own names), each with its own options per lane:

- **SNARE BURSTS IN THE CHUG GAPS.** A chord, four root sixteenths, a chord, four more, two chords. The kick and crash land with the chords, and four-sixteenth snare bursts fill the gaps. There's also a stop version.
- **PICKED ARPEGGIO, TOM EIGHTHS BEFORE THE SNARE.** A chord picked across two octaves in eighths, over half time with toms on 1 and 2 before the snare on 3. The bass walks into each change.
- **TWIN HOOK IN THIRDS AFTER THE ONE, A WALK-DOWN BAR.** A chord on 1, then twin leads in thirds on the beats after it. Every second bar three low notes walk down to the root. The second voice goes to the lead lane's second track.
- **WHOLE CHORDS, 3+3+2 BASS, DOUBLE KICK.** Power chords rung a bar each, the bass on the dotted quarters, double kick under ride-bell pairs, a piano breaking the chords.
- **HALF-STEP CHORDS ON A DOTTED PUSH.** Power chords on 1, 2-and, 3 and 4-and moving by half steps round the fifth, the kick with them, the snare on 3 only.
- **BALLAD CHORUS, THE BACKBEAT LATE ON TWO.** The snare late on 2-and and on 4, root eighths with octave pops, a whole-note melody with a second voice.
- **TWO-BAR PUSH, THE SNARE LATE IN BAR ONE.** A pushed figure tied into the next bar, which answers late. The snare is on 2 and 4-and in the first bar, on 2 and 4 in the second.

Can't be checked here: how they sound. Next: round twelve's pre-chorus, interlude, bridges and breakdowns.

## 0.264.0

**Round twelve, part one: nine new verse types** from the owner's ten new songs. They were read for their shapes only (two readers), never copied; the names are our own. Each type has its own guitar, bass, keys and drums options, and a lead or acoustic part where the song had one. Odd meters in the files are written as groupings in 4/4.

- **TREMOLO ROOT, THEN THE TRITONE, HALF A BAR EACH.** Sixteenth tremolo: half a bar on the low root, half on the flat five, then a bar of the root. In the second four bars the other note moves. A double-time beat, with a blast in the last two bars of every eight (or all the way).
- **CHORDS CLIMB ON THE BEATS, A FOUR-NOTE CELL OVER.** Power chords on 1, 2 and 3 climbing scale steps, a flat-seven chug pair on 4. The lead plays a four-note sixteenth cell (root, third, root, the fifth under) moved onto every chord.
- **TRAIN BEAT UNDER A PICKED ACOUSTIC WITH RUNS.** An acoustic picks chord tones, then runs up the scale into the next chord. The bass walks up and leads into each root. A train beat with the snare rolling round the backbeat, three toms into every ninth bar.
- **STAB, PUSH, SIXTEENTH CHUGS, A FLURRY BAR.** A chord a minor third up stabbed on 1, the root's chord pushed on 2-and, root sixteenths from 3-and. Every fourth bar is a sixteenth flurry round the root over double kick.
- **FALLING QUARTER LINE OVER DYAD EIGHTHS.** A lead falling a half step in quarters from the fifth, over eighths of the fifth dyad and the root.
- **LOW ROOTS WITH CHORD GRABS.** A ballad verse: the low root on the beats, the chord grabbed on 3 and its and, a higher chord on 4-and. A ringing high dyad at each bar's end, a ballad kick with ride eighths.
- **TWIN THIRDS OVER TIED EIGHTH CHORDS.** Power-chord eighths, every change struck early on 4-and and tied over the bar line. Twin leads in thirds; the second voice goes to the lead lane's second track.
- **CHORD, CHUGS, THEN A FALLING LINE IN THIRDS.** A chord on 1 and 2-and with root sixteenths between, then sixteenth pairs falling in thirds. Crash eighths, and double kick in bars five and six of every eight.
- **FIVE-HIT CLUSTER, THEN A PEDAL LEAD.** Five hits early in the bar, the rest left ringing, the kick on the same five. A high pedal lead from halfway, the crash on the eighths from there.

Can't be checked here: how they sound. Next: round twelve's choruses.

## 0.263.0

**ARCHITECT opens on the right section** (the owner: working on the bridge, closing ARCHITECT and going to the verse opened it on the bridge again):
- Opening ARCHITECT again goes to the SECTIONS block the playhead is in. A click on a block puts the playhead at its start. With the playhead outside the row, it goes to the block chosen; with neither, it stays where it was. Before, the kept window always came back on the block it was last on.
- A block that isn't built yet no longer takes the last built block's lanes. It starts from the lanes as they were before the built one's were loaded, with its own section, type and chords. A built block still opens with its own lanes, as it was built.

Also a whole optimization pass. Three reviewers read the audio engine, the message thread (ARCHITECT, the blueprints, saving and opening) and the screen. Each finding was checked in the code before it was fixed. What changed:

**ARCHITECT**
- A lane's style menu and MORE OPTIONS list a section type's options by name at once. Before, every option's notes were worked out on each click (a hundred or more under a named type). The browser now makes each option's picture a few at a time, as the library grooves' already did. The parts are the same as before (tested note for note).
- The section types' option lists are kept once worked out. They were built again from about a hundred names on every call, many times per compose.
- The lane headers no longer search the track list for their tracks on every paint. The answer is kept until a track's name, kind, frozen or disabled state, or the lanes' names change.
- ROLL MUSIC no longer asks PR7-G for its settings and rewrites the tone's section automation on every roll. Those follow the blocks' names, not the music, so a roll left them as they were. A track that just got its PR7-G still gets them.
- Building a block's lanes skips the parts outside the block when checking what was edited by hand.

**Screen**
- Mixer strips are opaque: their meters' 30 Hz redraws no longer redraw the mixer and the window under them. The picture is the same.
- The transport draws its badge and key labels only when a redraw reaches them. The screens' 30 Hz redraws drew and outlined the PR7-S mark each time, only to throw it away.
- The Channel Strip window's gain-reduction bars redraw only themselves, not the whole gate and compressor modules with their knobs.
- The Inspector's VISIBILITY rows are laid out and drawn again only when something they show changes. Before, every edit redid every row.
- The pickers' favourites (blueprints, options) are read from the settings once, and again only when they change. Before, they were read for every row painted.

**Audio**
- With delay compensation off, the per-block latency plan is skipped (every delay is 0, as it was worked out to be).

Not done, and why:
- Multi-output instruments: one with 32 or more outputs switched on makes the audio buffer allocate memory each block. Narrowing them to stereo could change where a plug-in routes its sound, so that's the owner's call.
- Moving delay compensation's copies onto the cores, and dropping a copy: measured as small.
- Making a blueprint's tracks before writing its music, so Undo goes back in one step: it changes the build's order, so it's left for its own release.
- Faster meters drawn from kept pictures, and a few smaller items.

Nothing was timed on the owner's computer. The parts ARCHITECT makes are unchanged, and the sound is unchanged.

## 0.262.0

Blueprints rebuilt, as you asked: many more of them, a proper picker, and every section filled with music the moment one loads.

- **133 new blueprints**, read from your song files for their form only:
  - Each keeps its song's sections in order, their lengths in bars, which ones repeat (as linked copies), the chords as steps of the key, and the tempo.
  - None of the songs' notes are copied, and they're named in our own words (by tempo, mode and what the form does), never by the songs'.
  - With the first ten that makes 143.
- **Loading a blueprint builds every section** (BUILD THE MUSIC, on by default):
  - Each section gets the section type and the option on each lane that play most like that section of the song: where its kick and snare fall, how busy and how held its guitar and bass are, and which instruments play.
  - This was measured, not copied: every type and every option was composed and measured (about 445,000 measurements), then compared with each song section.
  - The drums take the groove from your library whose kick and snare sit nearest the song's.
  - Linked copies get the same music. Tracks are found by your ARCHITECT TRACKS names (or made).
  - Undo takes the music back.
- **ROLL MUSIC** in a section's editor (right-click a block): a new take of that section on every lane. It sometimes draws another of the lane's options too, and the drums another of the grooves that fit. Linked copies follow; it builds an unbuilt section too.
- **ARCHITECT opens a built section as it was built** (its lanes, options and takes), so ROLL and BUILD INTO carry on from what's there.
- **The picker:**
  - Grouped by the kind of song each comes from (alt rock, riff metal, nu-metal, pop-rock, hard rock, punk, metalcore, industrial, acoustic, power ballads, prog, ballads, grunge and more).
  - Search (names, descriptions, section types), filters for the group, length, tempo and major or minor.
  - A star on each row to keep favourites (a FAVOURITES group).
- **The first ten's plain riff sections** now have section types that suit them.

What to know:

- The matching works from measures, so some picks will be closer to the song than others. ROLL any section you don't like.
- With no groove library the drums are the type's own, as before.
- Nothing here could be checked by ear.

## 0.261.0

The duplicate check you asked for: every section type, every lane and every option in its menu composed over the same chords (675 types, about 258,000 parts) and compared note for note.

- **No menu offers two names for the same notes any more.** Three did, all drum options shared under every type:
  - **LAYERED DOUBLE KICK** played exactly as DRONING's DOUBLE KICK and LATE-CHANGE CLIMB's KICK ON EVERY SIXTEENTH. It's rewritten: the double kick in pairs with a gap after each, the floor tom layered on 1 and 3, the snare on 2 and 4, a china on the ands.
  - **SIDESTICK BURSTS OF FIVE ON ONE AND THREE** played exactly as another type's own SIDESTICK BURSTS, SIXTEENTH HATS, FOUR ON THE FLOOR. It's rewritten: the same sidestick bursts with the kick on 1 and 3 only, open hat eighths and a snare on 4.
  - Each keeps its place in the list, so a song that chose it opens on the same choice (now playing the new part).
- **A permanent check:** the test suite now composes every option of every type and fails if two names in one menu write the same notes, so later rounds can't add copies.

Left as they are, on purpose:

- **Plain support parts that match across different types** (about a hundred: held pads, roots on 1 and 3, root eighths, bass out until halfway). They're never in the same menu as each other: each is the plain part its own type needs, under a name that says what it does there.
- **Verse SPARSE and Outro STABS** come out the same on their first take, because SPARSE starts on stabs. SPARSE also offers octaves and chords let ring, so they aren't the same idea.

## 0.260.0

Round eleven's solos, from the solos in your songs (shapes only, our own names): eight more SOLO STYLES (133 with BY STYLE), at the end of the lead lane's solo list:

- **FIFTH SEESAW IN THREES, A REPEATED-NOTE TAG:** Two notes a fourth apart, the chord's root over its fifth, on a 3+3+2 grid, each two-bar phrase ending in a pickup and five sixteenths on the next chord's fifth, tighter later.
- **CHROMATIC SIGHS DOWN THE CHORDS:** Eighth notes: each bar a high chord tone sighing down by half steps to the next chord tone and rocking there, the second half higher with a note under each downbeat.
- **THE TUNE IN QUARTERS, OVER AND OVER:** A plain four-bar tune in quarter notes stepping up from the tonic, two notes on 3 and 4, one held with a slow vibrato, played again and again.
- **UNISON TWIN, RUNS DOWN, FOURTHS TO CLOSE:** Two guitars in exact unison (the second on the lane's second track): a pickup into a held note, held notes answered by quick sixteenth groups, scale runs down each a step lower, falling fourth pairs to close.
- **STUTTER BAR, HALF-STEP TRILL, CLIMB HOME:** Short spaced phrases answered by a second guitar's held notes, then a bar stuttering on one note, two bars of a half-step trill in dotted groups and a short climb.
- **REPEATED NOTES DOWN THE SCALE, ROCKING ANSWER:** Each scale note struck three times in sixteenths, stepping down from the key's octave for two bars, answered by a fourth rocked for two.
- **DOTTED REPEATS, A WHOLE-TONE CLIMB:** One note repeated in a dotted grouping, then the same a half step lower, sparse fragments over a second guitar's held notes, a whole-tone climb in dotted eighths.
- **TRIAD CELLS, A QUARTER WALK DOWN:** Five-note triad cells in sixteenths each half bar, a top line over a pedal, a line in eighths, four quarters walking down, a sixteenth line, every eight bars.

That finishes round eleven. Next: a full check of every section type and option for duplicates (notes that come out the same under different names), with a test so new rounds can't add copies.

## 0.259.0

Round eleven's shared options, from your songs (shapes only, our own names). These are offered under every section type, at the end of each lane's list. Ten of them are this round's section types' own options, now shared exactly as they play there.

**Drums** (25): HATS ON THE EIGHTHS, RIDE ON TWO-AND AND FOUR-AND, LAID-BACK LOOP, OPEN HAT ON THREE-AND AND FOUR-AND, SNARE A SIXTEENTH BEFORE TWO AND FOUR, TWO TOMS TOGETHER ON TWO AND FOUR, ONE KICK EVERY TWO BARS, BACKBEAT, QUARTER HATS, OPEN HAT AND CRASH EIGHTHS, CHINA ON TWO AND FOUR, SYNCOPATED KICK, SNARE PAIRS AROUND THE BACKBEAT, HAT KNOCKS ON ONE-A, TWO AND FOUR, CONGA AND WOODBLOCK ON TWO AND FOUR, FLOOR TOM WITH THE SNARE ON FOUR, KICK BURST BAR, THEN KICKS ON THE ANDS, KICK ON ONE AND THE A'S, RIDE, CRASH WASH IN BROKEN SIXTEENTHS, TOMS ON TWO, TWO-AND AND FOUR, NO SNARE, SIDESTICK BURSTS OF FIVE ON ONE AND THREE, BALLAD KICK, A PICKUP INTO THREE, SIXTEENTH HATS, NO KICK, OPEN HATS SKIPPING TWO AND FOUR, KICK PICKUPS INTO EVERY BEAT, SNARE ECHO, DOUBLE-KICK PAIRS ON ONE AND THREE, BACKBEAT, A TOM RUN EVERY SECOND BAR, KICK ON ONE ONLY, BACKBEAT, SIXTEENTH HATS, OPEN HAT ON THE A-AND-ONE PAIRS, LAID-BACK KIT, SNARE ON TWO, ITS AND, AND FOUR, DOUBLE KICK ON ONE, A TOM ON THREE-A, CRASH ON NEARLY EVERY EIGHTH.

**Bass (in front of LOCKED WITH THE KICK)** (11): ROOT HELD, THREE-NOTE WALK DOWN ON FOUR, ROOT AND TENTH SIXTEENTHS, ROOT PAIR ON ONE, THREE NOTES INTO THE NEXT, ON ONE AND TWO-AND, HELD, TWO-BAR GROOVE, CHROMATIC LANDING ON THE ROOT, TWO-CHORD WALKING PAIRS, CHROMATIC SLIDE DOWN TO THE FIFTH AT THE END, LOW ROOT AND HIGH OCTAVE IN THREES, GALLOP ON ONE AND THREE, EIGHTHS BETWEEN, ROOT HELD A BEAT, THEN EIGHTHS, SIXTEENTH PEDAL, A RUN TO THE BAR LINE.

**Keys** (13): TWO-NOTE ROCK ON EACH BEAT AND ITS A, ONE-NOTE STAB LINE, A NEW NOTE EACH BAR, BROKEN CHORD FROM BEAT TWO, QUARTER OCTAVES AND FIFTHS, A MELODY FROM TWO-A, POUNDED QUARTER CHORDS OVER A BROKEN LEFT HAND, PIZZICATO OCTAVE BOUNCE, HIGH FLOURISH EVERY OTHER BAR, LEADING-TONE GRACE ON TWO-A AND FOUR-A, ONE HIGH SYNTH HIT ON EVERY FOUR, BRASS LINE AROUND THE FIFTH, OCTAVE ARPEGGIO, EVERY NOTE STRUCK TWICE, TWO SIXTEENTH STABS ON ONE, PIANO OCTAVES BROKEN ON THE SIXTEENTHS.

**Guitar** (11): HIGH DYADS AROUND THE BEATS, LOW OCTAVES ON THE EIGHTHS, A TWO-NOTE CLIMB, ROOT, FIFTH, HELD OCTAVE, IN FOURS, OCTAVE FLIPS IN FOURS, QUIET MUTED CHUG RUNS ON THE ROOT, PUSHED EIGHTH CHORDS, A REST ON THREE, SIXTEENTH CHUG WITH ACCENTED PAIRS, STABS ON ONE, TWO, TWO-AND, THREE, FOUR, FOUR-AND, OCTAVE PICKUPS INTO EVERY BEAT, CHORD PUSHED ON TWO-AND, RUNG TO THE BAR LINE, MUTED FULL-CHORD STABS ON TWO, TWO-AND AND FOUR.

Next: round eleven's solos. Then a full check of every section type and option for duplicates (notes that come out the same under different names).

## 0.258.0

Round eleven's transitions, from your songs (shapes only, our own names). There are 38, after the others in each block's INTO THE NEXT list. Each one changes only the last bar or two of its block:

- **BAND OUT FROM THREE-AND, THE BASS RINGS ACROSS:** The last bar the kick on 1 and the snare on 2 and 3, then everything stops from 3-and but the bass's root, left ringing over the bar line.
- **FLOOR TOMS, THEN A CRASH SIXTEENTH RUSH:** The last bar every lane out, floor toms on 2-a, 3-e and 3-and, then crash sixteenths rushing to the bar line.
- **KICK AND CRASH SIXTEENTHS, NO SNARE:** The last bar the kick and crash on every sixteenth, no snare, the guitar and bass on the root in sixteenths.
- **KICK AND CRASH EIGHTHS, NO SNARE:** The last bar the kick and crash on every eighth, no snare, the guitar and bass on root eighths.
- **SNARE AND CRASH ON ONE-AND AND TWO-AND:** The last bar the snare and crash on 1-and and 2-and, the kick on 1, 2, 3-and and 4-and, the bass on the next chord's root and fifth in eighths.
- **DOTTED KICKS INTO TWO SNARE SIXTEENTHS:** The last bar the kick in threes then eighths, the band on the kicks, the snare on 2 and 4 then two sixteenths into the next.
- **DRUMS OUT, THEN SNARE SIXTEENTHS FROM TWO-A:** The drums out a bar under a held root, then snare sixteenths from the a of 2 to the bar line, a crash on 4-and.
- **KICK AND TOM PAIRS, THEN THREE DOTTED HITS:** A bar of kick-and-tom pairs with the band on them, then a bar silent at first and three dotted hits on 3, 3-a and 4-and.
- **QUARTER HITS, THEN A TOM PICKUP:** A bar of band hits on every quarter with snare and crash, then one hit on 1 and a tom pickup on 3, 3-and and 4.
- **CHORD RUNG, THE CYMBALS KEEP TIME:** The chord struck once and rung two bars, no kick or snare, the open hat and ride keeping the eighths.
- **FLAT-TWO SIXTEENTHS IN UNISON:** The last two beats the guitar, bass and kick in unison sixteenths on the flat two of the next chord, the snare only on 2.
- **SNARE AND TOM EIGHTHS SWELLING, TWO BARS:** The last two bars the snare and floor tom on every eighth swelling from soft to full, the band re-striking the chord with them.
- **KICK AND SNARE IN UNISON SIXTEENTHS:** The last bar the kick and snare together on a broken sixteenth pickup, the guitar and bass on it too.
- **KICK QUARTERS ALONE, A BAND HIT ON FOUR:** A bar of kick quarters alone, then the kick on 1, 2 and 3 and the whole band hitting the flat six on 4.
- **TWO HELD CHORDS A HALF STEP APART, DRUMS OUT:** The drums and bass out, the five rung a bar and then the flat six a bar.
- **A SIXTEENTH ARPEGGIO BAR, THEN THE CHORD RUNG:** A bar of the guitars in sixteenths through the chord, then the next chord rung with a tom pickup on 4 and 4-a.
- **ONE HIT, THEN A LONE SNARE ON FOUR:** The last bar the whole band on 1, nothing on 2 and 3, the snare alone on 4.
- **SNARE AND TOM SIXTEENTHS, TWO KICKS UNDER:** The last bar the snare and toms in broken sixteenths, two kicks under them, the guitar's root muted on a pickup.
- **SNARE IN THREES, THEN A SIXTEENTH ROLL:** A bar of the snare in threes with a gap, then a bar of sixteenths, the guitar and bass chugging with it.
- **SNARE, THEN TOMS, THEN KICK SIXTEENTHS:** The last bar sixteenths passing from the snare to the toms to the kick under one held chord.
- **THREE BAND HITS ON TWO, THREE AND FOUR:** The last bar one chord held on 1, then the whole band with the snare and crash on 2, 3 and 4.
- **A BASS-ALONE BAR AFTER A TOM PICKUP:** A bar with a tom pickup, then the band out but the bass playing a riff alone, one crash on 1.
- **SNARE AND OPEN HAT QUARTERS, A HIT AND STOP:** A bar of the snare and open hat on every quarter with the kick between, then one hit on 1 and silence.
- **SNARE GALLOP ALONE, BAND OUT:** The last bar the band stops; the snare alone in a gallop with one kick on 1.
- **KIT IN EIGHTHS, A TOM ROLL TO THE CHANGE:** The kick, snare and floor tom together on every eighth over a bar and a half, then a tom roll to the change.
- **KICK AND TOMS IN THREES, A SNARE TAG:** The last bar the kick and toms together in threes, a snare tag at the end, the band holding one chord.
- **THE BASS SLIDES DOWN ALONE, A SNARE BREAK BAR:** One band hit, the bass alone sliding down by half steps and holding, then a bar of snare and kick breaks with guitar stabs on 2 and 4.
- **THREE DOTTED HITS, THEN SILENCE:** The last bar three band hits a dotted eighth apart from 1, then silence to the bar line.
- **KICK PAIRS UNDER A SIXTEENTH CHORD BURST:** The last bar kick pairs, the snare on 2 and 3, the guitar's chord in sixteenths from 3 to the bar line, a crash on the last sixteenth.
- **FOUR CRASH QUARTERS, THEN A HELD CHORD:** A bar of the band, kick and crash on every quarter, then one chord held a bar with the drums out.
- **SYNCOPATED HIT BAR, A LONE SNARE AND TOM ON FOUR:** A bar of syncopated band hits with the snare and crash on each, then silence but a snare and tom on 4.
- **BAND EIGHTHS FROM ONE-AND, TOMS WITH THEM:** The last bar every lane on the eighths from 1-and, the kick and floor tom with them, no snare.
- **TWO-BAR ROLL IN THREES:** Two bars of snare and toms in threes from a kick and crash on 1, the band holding one chord.
- **THREE DOTTED-QUARTER TOM HITS:** The last bar the snare and floor tom on three dotted quarters, the kick between, the guitar and bass with the toms.
- **TOM SIXTEENTHS, KICK PAIRS IN THE GAPS:** The last bar toms in sixteenths falling to the floor tom, the kick in pairs in their gaps.
- **CHORD PAIRS WITH THE SNARE, A SIXTEENTH RUN IN:** The last bar chord pairs with the kick, the snare on 1, 2-and and 4, then a sixteenth snare run into the next.
- **A BAR AND A HALF OF SNARE SIXTEENTHS:** Snare sixteenths for a bar and a half over the guitar's chugs, then the kick and crashes on 3, 4 and 4-and, the band on the next chord at 3.
- **ONE HELD HIT, THEN A HALF-BAR SNARE FILL:** One band hit with the kick and crash held two bars, hats counting the last bar, a snare fill in its second half.

Next: round eleven's shared options, then its solos.

## 0.257.0

Round eleven's intros and outros, from your songs (shapes only, our own names).

**Intro** (13, before DRONING and OPEN CHORDS):

- **THE RIFF, A KICK ON ONE, THEN EVERYONE:** The guitar's muted riff alone, then the bass's root and a lone kick on 1 joining halfway, a held high note to end.
- **ONE BAND HIT, THEN THE ARPEGGIO ALONE:** One band hit rung, a kick and crash, a lone bass note, then a clean sixteenth arpeggio alone in two octaves.
- **SLOW CHROMATIC DESCENT, HIGH DYAD PEDAL OVER:** The bass alone falling a half step at a time, power chords joining on the same roots, a high root-and-fifth dyad on the eighths to finish.
- **PICKED SIXTEENTH FIGURE UNDER A HIGH DYAD STAB:** One guitar alone: a high two-note stab, a rest, then a picked sixteenth figure round the low root and fifth.
- **KEYS CHORD EIGHTHS ALONE, THEN THE PICKUP:** The keys alone on chord eighths with the bass note falling under them, the drums out but a pickup on the last bar.
- **SNARE ON EVERY CHUG, THEN THE KICK:** Root chugs with a chord on 4-and, the snare on exactly every guitar hit, the kick joining on 1 and 3 from halfway.
- **THE RIFF ALONE, QUARTER HITS, A TOM FILL:** Four-bar cycles: the riff alone for two bars, a bar of band hits on the quarters, then a sixteenth snare-and-tom fill.
- **TWO-SIXTEENTH STAB OVER HAND PERCUSSION:** Two sixteenths on beat 1 with the kick and crash, the rest of the bar silent but congas in sixteenths.
- **HELD CHORD OVER HAT SIXTEENTHS, THEN THE RIFF ALONE:** The low tonic chord held over closed-hat sixteenths, then the riff alone over open-hat eighths, a snare pickup into the band.
- **HIGH NOTE IN THREES AND A FOUR:** One high root note on 3+3+3+3+4 sixteenths, held every fourth bar, the band out.
- **INNER LINE OVER A HELD ROOT, FOUR ON THE FLOOR:** A clean low root held while a second note moves in half notes, root quarters on the bass, four on the floor with open hats.
- **PAD BAR, PIANO OCTAVE ANSWER BAR:** A sus chord held on a pad, then a bar of the piano in octaves falling through four notes, in turn.
- **BRASS HOOK OVER HELD STRINGS, NO DRUMS:** Strings holding the chord a bar with a short hook on top, a bass pedal, the drums out but a tom pickup in the last bars.

**Outro** (6, before DRONING and STABS):

- **WHOLE-BAR CHORDS OVER A BASS ON ONE, THREE AND FOUR:** A chord a bar on one guitar, power chords on 1, 3 and 4 on the other and the bass, a half-time beat under crash quarters, one hit to end.
- **EIGHTHS ON ONE AND FIVE IN TURN:** The tonic in eighths from the and of 1, then the fifth in eighths, in turn to the end, long high notes over it, the last bar rung.
- **THE RIFF, THREE HITS AND OUT:** The riff over kick quarters, then the last bar's hits on 2, 2-and and 3 and nothing after.
- **GUITAR ALONE, THEN THREE HITS RUNG TWICE:** The guitar alone, then three band hits on 1, 3 and 4-and rung a bar, twice, the last chord held to the end.
- **OCTAVE TREMOLO CREEPING UP:** Root octaves in sixteenths climbing a half step every two beats, kick sixteenths and crash quarters under them, a hit to end.
- **SNARE QUARTERS, KICK ON THREE-AND AND FOUR-AND:** The snare on every quarter, the kick only on 3-and and 4-and, hats on the ands, a slap bass figure and a keys arpeggio.

Next: round eleven's transitions and shared options, then its solos.

## 0.256.0

Round eleven's breakdowns, from your songs (shapes only, our own names). There are 12, and they go in the Breakdown list just before HEAVY CHUG and STACCATO CHUG:

- **SNARE PAIRS ON THE HALF-STEP CELL:** The low root and the half step above in cells of three sixteenths, the snare in pairs every six sixteenths and the kick in the gaps.
- **UNISON STAB BAR, BLAST BAR, IN TURN:** A bar of unison stabs with kick, crash and china on them, then a bar of the same chords as sixteenth singles over a blast.
- **ONE CHORD RUNG FOUR BARS, SYNCOPATED HALF TIME:** One power chord struck and rung four bars, the bass pushing round the root and the flat three, a syncopated half-time kick.
- **KICK ONE BAR, SNARE THE NEXT, CRASH QUARTERS:** Quarter power chords all through, the kick on 1 one bar and the snare on 1 the next, a crash on every quarter.
- **DOTTED SNARE OVER SIXTEENTH KICKS:** Sixteenth kicks under a snare on 1, 2-and and 4, the guitar and bass tremolo on the root with the flat seven, a stutter cell every fourth pair of bars.
- **FOUR CHUGS, THEN SIX BEATS RUNG:** Two-bar cells: four chugs with kick and crash, then the power chord rung for six beats over kick quarters.
- **TOMS AND KICK ON THE HITS, NO CYMBALS:** Muted power-chord hits on 1, 2-a, 3 and 3-and, the kick and floor tom on exactly them, no snare and no cymbals.
- **BAND HITS ON SNARE AND CRASH, NO KICK:** Every lane hitting together in a two-bar figure, the drums only snare and crash on the hits, no kick.
- **DRUMS OUT, DOTTED SYNTH BASS AND A HIGH THIRD:** The drums out at first: a dotted octave bass riff and a high root and third on the keys, the chug and four on the floor from halfway.
- **SYNCOPATED CHUG, GHOST SNARES:** Held power chords one bar, root chugs from 1-and the next, a syncopated kick and the snare on 3 with ghost notes.
- **FOUR-SIXTEENTH BURST ON ONE, THEN SILENCE:** Four sixteenths on the root and a chord on 2, then the bar left silent, pushed chords into the next every fourth bar.
- **HOOK OVER HELD ROOTS, KICK ON ONE AND FOUR-AND:** The root on 1 and the fifth on 4-and held under a hook on the keys, the kick on 1 and 4-and, open hats, the backbeat in the second half.

Next: round eleven's intros and outros.

## 0.255.0

Round eleven's bridges, from your songs (shapes only, our own names). There are 22, and they go in the Bridge list just before CREEP, OPEN CHORDS and DRONING:

- **HELD CLUSTERS, RIDE ROLLS ONLY:** Three-note close clusters held a bar or two, no kick or snare, only ride rolls swelling in sixteenths.
- **RUNG SEVENTHS, SNARE ON ONE ONLY:** A seventh chord struck once and rung two bars, an arpeggio up in the fourth bar, the snare on 1 only and the kick on 3 and 4-and.
- **DOTTED SINGLE NOTES OVER THE ARPEGGIO:** An acoustic's ringing sixteenth arpeggio, high single chord tones over it on a dotted quarter then quarters.
- **HIGH AND LOW TRIADS IN SIXTEENTHS:** The chord's high triad and low triad in turn in sixteenths, one high then two low, the kick on the quarters and no snare.
- **QUARTER CHORDS ROCKING BY HALF STEPS:** Power chords on the quarters rocking a half and a whole step round the root, the snare on every beat and the kick between.
- **ROOT, FIFTH, FOURTH EIGHTH CELL, HALF TIME:** An eighth cell of root, fifth and fourth with a gap, a strummed chord rung every other bar, a half-time beat.
- **3+3+2 CHUG UNDER A FALLING OCTAVE LINE:** The root and the flat two on a 3+3+2 kick, a second guitar's octave chords falling a half step a bar from halfway.
- **OPEN ADD-NINE ARPEGGIO, DOTTED CRASHES:** Open add-nine shapes picked in eighths, a chord a bar, crashes on 1, 2-and and 4.
- **NO DOWNBEAT, SNARE RUN INTO FOUR:** Octave pairs falling a step every three sixteenths, the kick only on 2 and 3, a snare run into beat 4.
- **BASS WALK, THEN TOMS, THE KIT, A TREMOLO WALL:** Four stages: the bass alone walking a two-chord pair, then floor toms, then the kick and picked dyads, then a tremolo wall.
- **CLEAN RIFF, KICK EVERY THREE BEATS:** The chords picked quietly over a kick every three beats across the bar lines, quarter hats, no snare until a hit at the end.
- **PIANO ROCKING, A UNISON CLIMB IN EACH BAR'S SECOND HALF:** Piano rocking the low root and the chord, the bass and strings holding the root then climbing into the next chord.
- **BASS RIFF OVER KICK QUARTERS, THEN TOMS, THEN THE ROLL:** A walking bass riff alone over kick quarters, then toms under it, then a snare roll building into the next section.
- **RIDE GALLOP ALONE OVER QUARTER CHORDS:** No kick or snare, the ride in a gallop over quarter power chords stepping down two bars a chord, long held tones above.
- **THREE PUSHED HITS, A BAR OF RIDE:** The band on three pushed hits (1, 2-and, 4-and) with the kick and crash, then a bar of only the ride.
- **CLEAN EIGHTH ARPEGGIO, SNARE ON TWO, THREE-AND, FOUR, FOUR-AND:** A clean root, fifth and octave in eighths over a kick on 1, 1-and, 2-and and 3 and a snare on 2, 3-and, 4 and 4-and.
- **SHARP-FOUR ARPEGGIO, A HELD CHORD BAR:** A bar of an arpeggio falling from the raised fourth to the root, then the tonic chord held a bar, over the ride.
- **HELD POWER CHORD, OCTAVE PICKUP INTO EACH BAR:** A power chord held each bar, an octave pair on the last sixteenths into the next, root eighths under.
- **KIT IN EIGHTHS, THEN CRASH HITS AND TOM BARS:** Kick, snare and floor tom together on every eighth, then pairs of a crash-hit bar and a tom bar, the bass walking into the hits.
- **SNARE ON TWO ONLY, TOM PAIR ON THREE-AND AND FOUR:** The snare on 2 only, a floor tom pair on 3-and and 4, the band pushing each change in on the and of 4.
- **EVERYTHING ON THREE-AND AND FOUR-AND:** The kick, the bass and the strings only on 3-and and 4-and, the snare on 2, sixteenth hats.
- **A NOTE CLIMBING A STEP A BEAT OVER A HELD OCTAVE:** One guitar holding the key's fifth in octaves, a second climbing a scale step every beat in sixteenths.

DOTTED SINGLE NOTES OVER THE ARPEGGIO switches the acoustic guitar lane on.

Next: round eleven's breakdowns.

## 0.254.0

Round eleven's pre-choruses and post-choruses / interludes, from your songs (shapes only, our own names).

**Pre-chorus** (13, after the pre-chorus's own types and before the verse types):

- **BASS AND GUITAR TRADE BEATS IN SIXTEENTHS:** The bass on beats 1 and 3 in sixteenths, a high guitar note on beats 2 and 4, the kit building from hats to crash eighths.
- **UNISON HITS ON ONE, ONE-AND, TWO, THREE, THREE-AND, FOUR-AND:** Guitars and bass held between unison hits, the kick and crash with them, the last bar toms in eighths.
- **HELD HIGH NOTE OVER THE BASS CLIMB:** One fifth dyad held over the bass's sixteenth climb, a high answer every other bar, a sixteenth build at the end.
- **MUTED CHORD EIGHTHS, THE CHANGE ON FOUR:** Muted power chords on every eighth, the last two already the next chord, a dotted line over them.
- **ADD-NINE CHORDS HELD, SOFT CRASH QUARTERS:** Open add-nine chords held, a chord every two bars, over a half-time beat with soft crash quarters.
- **SNARE ON EVERY BEAT, KICK ON THE ANDS, HELD CHORDS:** Big chords held two bars over the snare on every beat and the kick on every and, a root run into the chorus.
- **SNARE QUARTERS ALONE UNDER A RISING HALF-STEP PAD:** A pad rising a half step a bar, the snare's quarters alone for a stretch with no kick or cymbals, then the beat back.
- **THE BURSTS STAY, KICK ON ONE, THREE, THREE-AND:** Big strums on acoustic and distorted guitar in a pushed figure, the sidestick bursts kept, the kick on 1, 3 and 3-and.
- **POWER-CHORD SIXTEENTHS UP TO THE FLAT FIVE AND BACK:** Power chords on every sixteenth climbing root, minor third, four, flat five and back down, a stop at the end.
- **FLAT-TWO HITS, A TOM RUN UNDER THE SIXTEENTHS:** The flat two's power chord on 1 and 2, then six sixteenths through the flat seven and the root, a tom run under them.
- **HALF-BAR CHANGES, THEN TWO BARS HELD OVER THE GALLOP:** A gallop on every beat, the chords changing each half bar, then the five held two bars.
- **TWO BARS OF OCTAVE TREMOLO ON THE FLAT SIX:** The root and octave of the flat six on every sixteenth, the bass in sixteenths on the same note, one high keys note.
- **HITS ON ONE, TWO, TWO-AND, FOUR, FOUR-AND, CRASH QUARTERS:** Heavy hits on 1, 2, 2-and, 4 and 4-and held to the next, the kick with them, the snare on 3, crash quarters.

**Post-chorus / interlude** (9, after their own types, before the chorus or bridge types):

- **LOW AND HIGH IN 3+3+2, UP A HALF STEP:** A low power chord, its high octave and low again in 3+3+2, rising a half step each half bar, a crash on every hit.
- **PICKED MELODY FALLING BY HALF STEPS:** An acoustic picking one line in eighths, a top note falling by half steps in pairs to the chord, the verse's kit under it.
- **KEYS CHORD EIGHTHS OVER A FALLING BASS, BAND OUT:** The band out but the keys: chords on every eighth with the bass note falling under them, a snare pickup at the end.
- **HALF-NOTE DYADS, AN ORGAN ANSWER:** Root-fifth dyads on 1, 2-and and 4-and, an organ answering in the second half of every other bar, four on the floor.
- **CHORD ON ONE, PUSHES ON THE A OF ONE AND THREE:** A chord on 1 then pushes on the a of 1 and 3 and their neighbours, the next bar the same a step down, crash quarters.
- **UNISON STAB FIGURE ON ONE, SHAKER AFTER:** Every lane on one stab figure on 1 (1, 1-and, 1-a, 2-e), then only the shaker; a groove bar between.
- **UNISON LINE, KICK AND CRASH ON EVERY NOTE:** Four bars: the hook over a held chord, a unison line down the scale with kick and crash on every note, the five held, a tom bar.
- **SNARE OUT, TWIN TRILL OVER SIXTEENTH HATS:** Two guitars trilling root and the step above in sixteenths, the second a sixteenth late, over hats with no snare.
- **THREE CHORD PAIRS, THEN A LEAD BAR:** A bar of three chord pairs on eighths, then a bar left to the lead with only a drum pickup.

Next: round eleven's bridges, then breakdowns.

## 0.253.0

The other 16 of round eleven's choruses, from your songs (shapes only, our own names). They go after part one's at the end of the Chorus list.

- **ONE CHORD A BAR, TIED OVER EVERY OTHER:** A chord a bar in eighths, every other bar the last chord tied over its 1 before the new one comes in, crash quarters.
- **OCTAVE LEAP, CLIMB TO THE FLAT SEVEN:** Guitar and bass in unison single notes over the tonic: the root, its octave, then a climb through the fifth and sixth to the flat seven.
- **TRIPLE STABS UNDER A HORN LINE:** Muted unison stabs of two sixteenths and an eighth on 1 and 2-and, a horn line on the keys, four on the floor.
- **TWO-BAR BROKEN BACKBEAT UNDER HELD PUSHES:** Chords held between pushes on 1, 2-and, 3, 4 and 4-and over a two-bar broken backbeat and accented sixteenth hats.
- **SUS CHORD PICKED OVER THE BALLAD KICK:** A clean chord with its second in place of the third, picked in threes and twos, over a ballad kick and the ride.
- **HALF TIME, KICK BURSTS WITH THE CHUGS:** Half time: root chugs with a push on 4-and, then two power chords, the kick bursting with them, the snare on 3.
- **RIFF PAIR, A TOM RUN CLOSING EVERY SECOND BAR:** Two-bar cells: a low root riff, then pushed chords, a tom run closing the second bar.
- **LOW-HIGH OCTAVE CHUGS IN THREES:** Groups of three sixteenths, the low root then its high octave held, three times, then five sixteenths on the fourth's power chord.
- **TWICE-STRUCK OCTAVE ARPEGGIO BALLAD:** A synth arpeggio in octaves striking each chord tone twice, a pushed piano figure, clean chords on 1 and 3.
- **PUSHED CHORD BAR THRICE, OCTAVE RUN BAR:** Three bars of a pushed chord rhythm, then a bar running the root in low and high octaves.
- **FOUR ON THE FLOOR, HORN ANSWER EVERY OTHER BAR:** Four on the floor with open hats on the beats, quarter power chords, a horn answer of rising chord tones every other bar.
- **ROOT BURST, THEN TWO CHORDS SWAPPING:** A burst on the root, two sixteenths on the fifth, then two chords swapping in sixteenths to 4-and.
- **GALLOP OVER A 3+3+2 KICK:** A gallop on every beat over a kick in threes and twos, strings holding the chord with a hook on top.
- **HALF TIME, THE ONE LEFT OUT EVERY OTHER BAR:** Half time with the crash on every quarter: every other bar the band and the kick leave beat 1 out.
- **KICK ON ONE, TWO-AND AND THREE-AND, ARPEGGIO ABOVE:** A kick on 1, 2-and and 3-and under a sixteenth synth arpeggio and a slap bass figure, two or three picked guitar notes a bar.
- **ROLLING PIANO OCTAVES UNDER CHOPPED STABS:** Piano octaves broken on the sixteenths under short muted chord stabs, a busy kick and a tambourine.

Next: the pre-choruses, post-choruses and interludes, bridges and breakdowns.

## 0.252.0

Round eleven's first 11 chorus types, from your songs (shapes only, our own names). They go at the end of the Chorus list, and each lane gets its own options.

- **HELD CHORDS OVER THE STOMP, STABS AROUND THE BEATS:** Wide chords held a bar over a stomp of a lone kick and snares on 2, 3 and 4, high octave dyads on every sixteenth but the beats.
- **RING ON ONE, PUSHES ON TWO-A AND THREE-AND:** A power chord rung on 1, then pushed hits on 2, 2-a, 3-and, 4 and 4-e, each held to the next, the kick with them.
- **FOUR CHORDS IN THE FIRST HALF, PEDAL BAR ANSWERS:** Four chords on the eighths of beats 1 and 2 with the back half silent, then a bar of low root pedal answering.
- **QUARTER CHORDS, PUSH ON FOUR-AND, CRASH QUARTERS:** Half time: power chords on every quarter with the next pushed on 4-and, the crash on every quarter, an acoustic on the same quarters.
- **EIGHTH CHORDS MOVING BY THIRDS AND HALF STEPS:** Guitar and bass in unison on one power chord a bar in eighths, the kick in pairs and the snare on every and.
- **PHRYGIAN STABS OVER A DOUBLE-KICK PEDAL:** Root sixteenths with the flat two's power chord struck on 1, 3 and 4-and, the kick on every sixteenth.
- **ROLLING SNARE BAR, BACKBEAT BAR, STRUMMED EIGHTHS:** Chords strummed on every eighth over a bar of rolling snares on 2, 3, 4 and its and, then a plain backbeat bar.
- **CHORDS AND KICKS ON THE ANDS:** Power chords only on the ands with a kick and open hat on each, closed hats on the beats, a picked bar every other.
- **UNISON SIXTEENTH RIFF, KICK ON THE A'S:** Guitar and bass in a sixteenth unison riff, the next chord in its last four, the kick on 1 and the a's of 1, 2 and 3.
- **CRASH WASH OVER TRITONE STABS:** The root, then power chords on the flat five in a pushed figure, a walk back into the root in the second bar, the crash in broken sixteenths.
- **HOOK IN BLOCK CHORDS OVER ROOT EIGHTHS:** A hook played as close triads moving together in eighths over the bass's root on every eighth, a fill every eight bars.

Next: the other 16 choruses.

## 0.251.0

The rest of round eleven's verses: 22 more types from your 61 songs, read for their shapes only and given our own names. They go after part one's, before DRONING and SPARSE.

**A fix from 0.250.0:** the acoustic options of three verse types were filed under the lead lane, so the acoustic lane stayed off and the lead's menu showed acoustic parts. The three are PICKED SEVENTHS OVER A FALLING LINE, MUTED EIGHTHS, STRUMS WITH AN OPEN-STRING TAIL and 3+3 GROUPS, BEAT FOUR LEFT OPEN. They now switch the acoustic lane on and play there. A test checks every acoustic-led verse of this round.

- **TWO BARS OF RIFF, TWO OF KICK UNDER THE VOICE:** Two bars of a three-chord riff, then two bars of only the kick under the voice, a power chord pushed on 4 into the next.
- **SIX-BAR RIFF, FOUR THE SAME AND TWO TO ANSWER:** A single-note riff doubled in octaves over six bars: four the same, then two answering on the fourth, crossing the four-bar phrases.
- **CHORD RUNG, THREE EIGHTHS INTO THE NEXT:** An open chord struck on 1 and left to ring, then three eighths into the next, the bass in the same rhythm, brushed drums.
- **DOTTED SYNTH BASS UNDER SIXTEENTH CHUGS:** Muted sixteenth chugs with accents over a dotted synth bass line (root, octave, flat seven, five, four, five), four on the floor.
- **SIDESTICK BURSTS OVER FOUR ON THE FLOOR:** Four on the floor with sidestick bursts and sixteenth hats, an acoustic picking open strings, quiet muted chug runs.
- **SHUFFLED HALF-BAR CHORDS WITH A MUTED SCRATCH:** A shuffle: a chord each half bar, struck twice, a muted scratch on the last triplet before the next.
- **NYLON DYAD FLICKS OVER A BALLAD KICK:** A nylon guitar flicking a high fifth-and-octave dyad, a clean guitar seesawing two dyads, a ballad kick under a soft pad.
- **TONIC HELD, THEN EIGHTHS ON THE OTHER THREE:** A bar on the tonic chord, then a bar of eighths through three more chords, the last held to the bar line.
- **TWO GALLOP BARS, TWO BARS OF RING:** Two bars of a galloping root riff with the kick doubling it, then a high triad rung and a near-empty bar.
- **SHORT CHORD STABS ON TWO, TWO-AND AND FOUR:** Muted full chords stabbed short on 2, its and and 4, piano syncopations under them, a tambourine on the quarters.
- **SLAP OCTAVE BASS UNDER A SIXTEENTH ARPEGGIO:** A slap bass figure from root to octave and back under a synth arpeggio on every sixteenth, the kick on 1 only.
- **SIXTEENTH BASS RIFF, A RUN TO THE BAR LINE:** The bass's sixteenth riff with a run to every bar line, a guitar dyad on 1 and three hits after it, hand drums.
- **THE CHANGE PUSHED, THE NEXT DOWNBEAT EMPTY:** Two-bar cells: the next chord pushed in on the and of 4, the downbeat after it left empty, guitar and bass together.
- **CANON LINES OVER A LAID-BACK SIXTEENTH KIT:** Two clean guitars on one falling sixteenth line, the second an eighth behind, over a laid-back sixteenth kit.
- **ONE GUITAR'S EIGHTHS, A PEDAL HAT, THEN A DOUBLE:** A staged verse: one guitar's power-chord eighths, the pedal hat from halfway, a second guitar doubling from three quarters.
- **TWO HELD EIGHTHS, FOUR SIXTEENTHS:** Each half bar the chord on two held eighths, then another chord in four sixteenths.
- **OCTAVE STABS OVER DOUBLE-KICK PAIRS:** Root octave stabs in a pushed rhythm over double-kick pairs, the last group a step under.
- **TWO-SHAPE SIXTEENTH SEESAW, BASS ROCKING UNDER:** Ten sixteenths seesawing between the root shape and the one a step up, then a held chord, the bass rocking under.
- **SIXTEENTH CALL, DOTTED ANSWER:** A bar of sixteenth power chords calling, then a bar answering on dotted eighths from beat 3.
- **KICK PICKUPS INTO EVERY BEAT, OCTAVE PICKUPS:** A kick sixteenth before every beat, quarter power chords, a clean second guitar's octaves with the same pickups.
- **SHAKER SIXTEENTHS, CHORDS UNDER ONE TOP NOTE:** No kick or snare: shaker sixteenths and quarter hats, held keys chords that all keep one top note.
- **HALF-NOTE CHORDS, KICK ON ONE AND TWO-AND:** Power chords with the third added in half notes, the kick on 1 and 2-and, open hats on the quarters.

Two of them use a swung, triplet grid in 4/4: SHUFFLED HALF-BAR CHORDS WITH A MUTED SCRATCH, and the six-bar riff, which crosses the four-bar phrases on purpose. That's still no meter change.

Next: round eleven's choruses.

## 0.250.0

Round eleven begins: you uploaded 61 more songs, and six readers went through them for their shapes only. Nothing from them is copied, and they aren't in the app or the repo. This release adds the first 17 verse types from them, with our own names. They go in the Verse list before DRONING and SPARSE. Each lane gets its own choices, and the bass's last choice is always LOCKED WITH THE KICK.

- **THREE SNARES AFTER A LONE KICK:** the kick only on 1 with a pickup, the snare on 2, 3 and 4, and floor tom pickups. The guitars are out and the keys rock a minor third.
- **PICKED SEVENTHS OVER A FALLING LINE:** an acoustic picks chord tones while the bass falls a half step a bar under the same chord. The hats and ride are split.
- **ONE KEY NOTE IN 3+3+2, A STEP LOWER EACH BAR:** one keys note in threes and twos, a scale step lower each bar. The bass plays the same rhythm.
- **LOW OCTAVE EIGHTHS UNDER A SHAKER:** the guitar's low root and octave on the eighths, climbing two notes every other bar, with shaker sixteenths.
- **SIX-BEAT RIFF ACROSS THE BAR:** a six-beat power-chord riff in 4/4, so it lands two beats later each bar and meets the bar line again every three bars.
- **FIFTH AND FOURTH ROCKING OVER THE PEDAL:** a low pedal under fifth and fourth dyads in turn. The bar's last hit is a half step up.
- **FOUR ON, TWO OFF, UNISON SIXTEENTHS:** sixteenths in groups of four split by two rests, with the last group a half step away and pairs in the fourth bar.
- **MUTED EIGHTHS, STRUMS WITH AN OPEN-STRING TAIL:** half time. Soft muted eighths, and an acoustic that strums three times, then plays the open strings on 4 and its and.
- **CHROMATIC BASS CLIMB, KICK EVERY OTHER BAR:** the bass climbs by half steps in sixteenths over two bars.
- **STABS, THEN A PICKED RUN IN THE SAME BAR:** stabs in the first half of the bar, then single notes through the chord's colours.
- **TWO TOMS FOR THE BACKBEAT, ROCKING TOP:** two toms in place of the snare and no cymbals. A clean top note rocks a half step.
- **TWO KICKS UNDER RINGING DYADS AND SHAKER:** only two kicks a bar, under clean sus dyads ringing on the eighths.
- **3+3 GROUPS, BEAT FOUR LEFT OPEN:** the kit in two threes with an open hat on 4. The acoustic picks root, root, fifth twice and rings over 4.
- **STICK LOOP, BASS ROOT PAIRS:** no kit, just sticks and cabasa. The bass plays its root and octave on 1 and its and.
- **CHORD ON ONE, THE NEXT PUSHED ON FOUR, DOTTED LINE OVER:** each next chord is struck on 4 and tied over the bar line, with the keys on dotted eighths.
- **BASS GROOVE, GUITAR ONLY ON THE PICKUPS:** a held two-bar bass groove, with three muted guitar pickups every other bar.
- **PIANO EIGHTHS AND PIZZICATO OCTAVES, NO BACKBEAT:** piano chords on the beats, with no kick or snare.

Next come the rest of the verses, then choruses, the other sections, intros and outros, transitions and shared options, and solos.

## 0.249.0

**STRIP PRESETS, and PR7-C's factory presets on the channel strip** (your answer: presets of the strip's own, PR7-C kept as a plug-in).

- **The strip's menu** (STRIP in its window, or right-click the Inspector's CHANNEL STRIP title) now starts with **PRESETS**:
  - **From PR7-C**: PR7-C's factory presets in its seven banks (Drums, Bass, Guitars, Synths & Keys, Vocals & Voice, Mix, Mastering), each with its PR7-C slot (A01 Kick Punch...), the genre and signature-sound sets included.
  - **My Presets**: yours. **Save This Strip as a Preset...** asks for a name and keeps it as a file in Documents/Paragon PR7-S/Strip Presets (a name already there gets " 2"). **Delete** takes one away.
- **What comes over from a PR7-C preset:** everything the strip has, exactly as PR7-C sets it: the gate / expander, the compressor (its character, distortion and every value), the SC filter, saturation, the console colour's THD and V GAIN, mono maker and width. PR7-C's HPF and LPF set to "SC" (on what the dynamics hear) become the strip's SC FILTER.
- **What doesn't:** PR7-C's five-band EQ, its HPF / LPF on the sound, and its limiter. The strip doesn't have those (the studio's channel EQ and the BOOSTER do the first two, PR7-X the limiter), so a preset that was only those (Master Transparent Limit) isn't listed, and the rest leave those parts for you to set on the channel EQ if you want them.
- **Applying a preset** is one undo step and **keeps your strip's console channel** and ANALOG / DIGITAL (each channel's own, as on a desk).
- Track presets already carry the strip (0.248.0), so a track preset saved with a strip brings it back.

The presets are PR7-C's own starting points (its notes: never tuned by ear); this only carries them across. Not checked here: how they sound.

## 0.248.0

**The CHANNEL STRIP: PR7-C's console modules on every channel and the master** (your handoff and answers: compensation first, then these modules, in PR7-C's fixed order, in the Inspector and a window of its own). PR7-C stays a plug-in for your other DAWs.

What it is: the parts of PR7-C the studio's channel didn't already have, copied from PR7-C 0.5.0's own sound code unchanged (so they sound as PR7-C does), in PR7-C's order around the studio's channel EQ:

- **GATE / EXP** with its **SC FILTER**: THRESHOLD (-30 for very quiet sources), RANGE, RATIO for the expander, FAST / MED / SLOW, HOLD, RELEASE (or LINEAR). The SC FILTER shapes only what the gate and compressor listen to, never the sound; **EDGE** makes them listen harder to the harsh upper mids, **LISTEN** lets you hear what they hear.
- **COMPRESSOR**: VCA, OPTO, FET and **MODERN** (with its CLEAN / 2ND / 2ND + 3RD distortion), THRESHOLD, RATIO (SOFT to infinite), ATTACK, RELEASE, AUTO, MAKE UP; **LINK** works both sides together.
- *(then the channel's own EQ, where PR7-C's EQ sits)*
- **SATURATION**: DRIVE (the level kept), HARMONICS (2nd to 3rd), VCA CLIP, MIX.
- **CONSOLE COLOUR**: THD, V GAIN (the noise floor) and the **console channel** (1 to 72, each with its own small differences; ANALOG gives the right side the next channel). **RANDOM CH.** gives this strip a channel no other strip in the song uses, or (the strip's menu) re-rolls every strip.
- **MONO MAKER** and **STEREO WIDTH**.

Where it is:

- **The Inspector's CHANNEL STRIP section** (between INSERTS and EQUALIZERS): GATE, COMP, SAT, COLOUR and WIDTH switch each module on or off right there; **EDIT** opens the strip's window with every control. Right-click the section's title for the strip's menu (every module off, back to how it starts, random console channels).
- **The mixer**: right-click a channel (or the master) for **Channel Strip...**.
- A knob's drag is heard as it moves and is one undo step when you let go; the strip is saved with the song, undone, in the Edit History, and carried by track presets.

The delay: while any module is on, the strip delays the sound a constant 7 samples (0.15 ms at 48 kHz; PR7-C's own, from its saturation's and THD's oversampling). 0.247.0's delay compensation lines everything up by it, so a snare's top and bottom mics, one through the strip, still meet. All off, the strip isn't there at all: the sound passes untouched.

Every behaviour is PR7-C's design (modelled on a classic British console channel; MODERN inspired by a modern studio compressor; the saturation inspired by a harmonics generator): the amounts are our guesses, never tuned by ear. Next (0.249.0): strip presets, PR7-C's factory presets brought over where their parts fit.

Not checked here: how it sounds, by ear.

## 0.247.0

**Plug-in delay compensation** (the first step towards the built-in channel strip, as you chose: compensation first).

Some plug-ins play their sound late: a look-ahead limiter waits a few milliseconds to see what's coming, oversampling and linear-phase filters take time too. Until now the studio played that late sound as it came, so a track through such a plug-in landed behind the others. The same sound on two tracks (a snare's top and bottom mics, a doubled guitar) with a late plug-in on one comb-filtered, a thin, phasey sound.

- **Every path lined up:** each track, group channel, FX channel and send is held back so they all meet the latest one, through groups into groups and sends into FX channels (a send before the fader meets the FX channel's other inputs at its own place). Each plug-in tells the studio how late it is; the studio works it out again every block, so a plug-in that changes its delay is followed at once. A bypassed plug-in counts for nothing.
- **The whole mix comes out that much later.** That's how compensation works, and why:
  - **The click** is held back with the music, so it stays on the beat you hear.
  - **Recordings** (audio and MIDI) are put back by it: you played along to what you heard, so the takes land where you meant them.
  - **Exports**, Render in Place and Freeze leave it out: an export starts exactly on its first beat, as before.
- **SETTINGS: DELAY COMPENSATION**, on to start with. It shows how much the plug-ins add, in milliseconds, or that there's nothing to line up. Switched off, it plays as before 0.247.0, for playing live through a slow plug-in.
- **Not done:** the play bar doesn't move back by the delay (at a few milliseconds you won't see it), and there is no "constrain" mode that skips compensation only while recording. The longest hold is 32,768 samples (0.68 s at 48 kHz); a path later than that is held back as far as it goes.

Not checked here: real plug-ins' reported delays (tested with a test plug-in that reports its own exactly), or how it sounds, by ear.

## 0.246.0

Round ten, part seven: six solo styles from your 56 songs' solos (shapes only, our own names), and the SECTIONS row's numbers fitted into their boxes.

- **SLIDE BLUES CALLS:** two-bar calls, each opening with a note slid into, a few eighths, and a bend landing on the chord's root or fifth.
- **TWIN MELODY IN OCTAVES:** a stepping melody with its octave on the lane's second track, quarters first and eighths later, the landings bent or held.
- **CLEAN SCOOPED BALLAD:** the same kind of melody, alone, each phrase opening with a scoop up into its note.
- **EIGHTH-NOTE HOOK ON THE CHANGES:** one six-eighth hook moved onto each bar's chord; every fourth bar a bent root held instead.
- **TREMOLO, THEN A FLURRY:** one high note picked over and over for the first three eighths of the solo, a flurry down the scale, then bent calls to the end.
- **HELD BENDS ANSWERED BY BURSTS:** a held bend, then a burst of sixteenths answering it, in turn.
- **The SECTIONS row's numbers** (your report: too big, sticking out of their boxes) are now drawn at a size that fits the box, and shrunk further when a number is wider than its box.

The sounds can't be checked by ear here.

## 0.245.0

Round ten, part six: shared options from your 56 songs, offered under every section type (shapes only, our own names). Eight of them are round ten's types' own options, now offered everywhere as they play.

- **Guitar:** CHORDS ON TWO AND FOUR OVER THE BASS, FULL CHORDS: EIGHTHS, THEN THE ANDS, RING, THEN EIGHTHS, TWO-BAR CELL, RING ON ONE, MUTED CHUGS OFF THE BEAT; and from the types, HITS ON ONE, THREE, FOUR AND FOUR-AND, CHUNKS, THEN A SINGLE-NOTE ANSWER, MUTED SIXTEENTH RUNS THROUGH THE CHORD.
- **Drums:** MACHINE BALLAD GROOVE, SIXTEENTH HATS ACCENTED ON THE ANDS, CONGAS AND SHAKER, SNARE AND THREE GHOSTS AFTER EACH BACKBEAT, KICK QUARTERS, SNARE ONLY ON THREE, KICK AND BELL IN TWOS, WOODBLOCK SIXTEENTHS, SNARE AND CLAPS ON TWO, THREE AND FOUR, COWBELL BACKBEAT, PEDAL HAT ON THE BEATS, CLOSED PAIRS, KICK ON ONE AND ITS AND, SNARE ON THREE, FLOOR-TOM DRIVE UNDER OPEN-HAT EIGHTHS, SIDESTICK ON TWO, CABASA SIXTEENTHS, BALLAD HAT ON TWO AND FOUR ONLY; and from the types, BALLAD GROOVE, KICK ON ONE AND THE A OF FOUR, OPEN HAT ON TWO, THREE AND FOUR, BALLAD RIDE ON THE ANDS.
- **Bass** (before LOCKED WITH THE KICK): ONE, TWO-AND, THREE, FOUR (beat 4 a passing note into the next root), LOCKED TO ONE, ONE-AND, THREE; and EIGHTHS WITH BEAT THREE EMPTY.
- **Keys:** BALLAD CHORUS PIANO PUSHES, TALK-BOX HOOK (a sliding single-note lead in the gaps), REVERSE SWELLS INTO EVERY OTHER BAR, ORGAN CHORD EIGHTHS, ORGAN SIXTEENTH STAB PULSE, BALLAD PIANO 3+3+2 WITH TOP-LINE FILLS, SYNTH BRASS STABS, BALLAD PIANO ROCKING COMP; and KEYS ON TWO, TWO-AND, THREE.
- **The ACOUSTIC lane's styles:** Hybrid pick and strum, Strum on the beats, triads on the ands, Fingerpicked roll, Strum every eighth but the and of one, alternating bass.

**0.244.0 comes with this release.** Its Windows build stopped: the transitions are one long chain of choices, and the Windows compiler refuses one nested more than 128 deep (0.244.0 made it 131). The new transitions are now a chain of their own; what they play is unchanged. 0.244.0 was never published, so this release carries its sixteen transitions (see 0.244.0 below).

Not checked here: how it sounds, by ear.

## 0.244.0

Round ten, part five: sixteen transitions from your 56 songs (shapes only, our own names), in every block's INTO THE NEXT menu after the last ones. Each changes only the block's last bar or two.

- **STOP BAR BEFORE THE NEXT:** every lane hits 1 and 2 together and stops, two keys stabs on 3 and 4 in the silence.
- **DRUM-DROP BAR:** the drums drop out for the last bar while the band plays on.
- **FLAT-SIX LAUNCH, TWO BARS:** the last two bars on the key's flat six, guitar and bass on a sixteenth figure, the kit coming in on a snare run.
- **THINNING ROLL BUILD:** a snare roll over the last two bars that thins into groups of three, the keys dropping out, the bass walking up to the five.
- **UNISON 3+3+3+3+4 BAR:** the band in unison on four groups of three sixteenths, then four straight ones.
- **TWO-BEAT PICKUP BAR:** the last bar's first two beats silent, then a pickup of eighths on the next chord.
- **TOM EIGHTHS UNDER A RINGING CHORD:** one chord struck and left ringing, toms on the eighths, the bass walking into the next root.
- **KICK QUARTERS, THEN KICK AND SNARE QUARTERS:** the kick on every quarter, the snare joining it for the last bar.
- **PAIRED-SIXTEENTH BUILD BAR:** snare sixteenths in pairs, then four straight.
- **BAND HITS FROM TWO-AND:** everyone on every eighth from the and of 2.
- **KEYS GLISSANDO INTO THE DOWNBEAT:** twelve keys notes sweeping up two octaves over the last beat.
- **EVERYTHING ON ONE, HELD:** every lane strikes on 1 and holds the bar.
- **BALLAD TOM FILL BAR:** a tom fill falling from the high tom to the floor over the last half bar.
- **ROOT SIXTEENTHS BUILD:** the guitar, the bass and the snare in sixteenths, getting louder.
- **STOP, TWO HITS ON FOUR:** a hit on 1, silence, then two hits on 4 and its and on the next chord.
- **TWO BARS OF KIT ALONE:** the drums alone for the last two bars, a fill to end.

Not built: the key-change pivots your songs use (a last chorus up two or three, a chorus up a fourth). Each SECTIONS block already takes its own key (SONG KEY off ALL SECTIONS SYNCED), so a key change is set there rather than as a transition. Not checked here: how it sounds, by ear.

## 0.243.0

Round ten, part four: six intros and eleven outros from your 56 songs (shapes only, our own names, all in 4/4). Each comes before DRONING and the list's last type.

**Intros:**
- **TWO GUITARS INTERLOCK, NO DRUMS:** two clean guitars interlocking on the chords (one on the beats, one between, on the lane's second track), the bass and drums out.
- **A CAPPELLA HOOK, THEN THE BAND:** nothing under the sung hook; the guitar, bass and a snare pickup (or stick clicks) come on the last bar's 4.
- **PAD ALONE, THEN THE BASS PEDAL, THEN THE BAND:** a pad alone, the bass in on the key's root a third of the way in, the band for the last third.
- **PIANO ONE-NOTE PEDAL INTRO:** the piano repeating one note in sixteenths (strings holding it), a clean note and a kick from halfway.
- **INSTRUMENTAL VERSE ON A BROKEN TRIAD:** the verse's groove with a guitar breaking each triad off the one.
- **A KIT HIT ON THE AND OF FOUR:** the hats counting (or silence), then the whole band hitting the last bar's and of 4.

**Outros:**
- **VAMP TO A FADE:** the last chords looped, every lane getting quieter bar by bar (the drums with a fill every four, or ride and shaker sixteenths with a stop bar every four).
- **RIFF VAMP ON THE RELATIVE MINOR:** a new two-bar sixteenth pentatonic riff on the key's relative minor, the bass doubling, syncopated keys, a new groove with the kick off the beat.
- **SOLO OVER SNARE QUARTERS, BASS CLIMBING:** the snare on every quarter, the bass a step higher each bar, chords rung for a solo.
- **ONE HIT A BAR TO THE END:** the band hits each bar's 1 and lets go.
- **EVERY BEAT HIT, THEN THE GUITAR ALONE:** everyone on every beat for the first half, then the guitar alone.
- **STRINGS SIXTEENTHS, ENDING ON THE FOUR:** strings in sixteenths over whole-note bass and a tom roll, the last bar on the key's four chord.
- **ENDS ON FLAT-SIX TO FLAT-SEVEN:** the last two bars the key's flat six and flat seven, the last struck once and held: it doesn't resolve.
- **TOM BUILD INTO A DOUBLE-TIME CODA:** a tom build with hits on 3, then double time (a unison eighth riff), a snare stop to end.
- **MAJOR TONIC TO END:** a pedal and strings building over a tom roll, the last chord the key's tonic as a major chord (in a minor key, the bright ending).
- **HAND PERCUSSION, BAND OUT:** congas and bongos (or congas and a shaker) and one soft pad note.
- **THE KIT THINS, THE LAST CHORD RINGS:** the kit thinning to the kick on 1 and the ride, the guitar thinning with it, the last chord held.

The outros that end on fixed chords (flat six and flat seven, the major tonic, the four) play those whatever the block's chords are: that's the point of them. Not checked here: how it sounds, by ear.

## 0.242.0

Round ten, part three: fourteen types for the other sections from your 56 songs (shapes only, our own names, all in 4/4).

**Pre-choruses** (after HELD HORN LINE OVER THE RIDE GALLOP, before the verse types):
- **HALF-BAR CHANGES INTO A 3+2+3 STOP:** chords changing every half bar (the next chord arriving early), the last bar three held hits on 1, the and of 2 and 4 with the whole band and a crash.
- **STOP-TIME HITS AND FILLS:** a bar of the chord with the bass and kick on 1, the and of 2, the and of 3 and 4, then a bar left to a drum fill (or toms); soft dyads and a pickup to end.
- **TRIADS CLIMBING BY STEP:** the keys' triads climbing a scale step at a time (a new one every three eighths, or in half notes), the bass climbing and walking down to end, toms or snares on the e's of the last bar.
- **VERSE RIFF, THE HATS DO THE BUILD:** the verse's guitar and bass unchanged, the hats alone building from quarters to eighths to sixteenths (or open hats joining).

**Post-chorus / interlude:** **ANTHEM HITS ON TWO, THREE-AND, FOUR-AND**: one chord a bar hit by the whole band on 2, the and of 3 and the and of 4, root eighths under it, the last chord held two bars.

**Bridges** (before CREEP, OPEN CHORDS and DRONING):
- **QUIET BRIDGE, THEN A SNARE-ON-FOUR REBUILD:** soft clean dyads, the bass and drums out for the first half, then the kick back with the snare only on 4, then the backbeat and a snare fill.
- **UNISON PICKUPS INTO EACH DOWNBEAT:** the guitar and bass in unison on a four-note run into each bar, then held, brass answering, crashes on 1, 2 and 3 to end.
- **TWO-CHORD VAMP, OCTAVE BASS:** the bass carries it in octaves on a syncopated figure, the guitar only stabbing on 4.
- **BOLERO CRESCENDO:** no backbeat, a dotted ostinato on the guitar and bass with the floor tom and tambourine (or congas) on its rhythm, everything louder bar by bar, up a fourth for the last quarter.
- **TONIC PEDAL, ONE CHORD HELD:** the key's root on the bass and its chord on the keys whatever the chords are, one long guitar note every four bars, a snare build to end.
- **HITS BAR, EIGHTHS BAR OVER A PEDAL:** two-bar cycles of hits on 1, 3, 4 and its and, then eighths, over the key's root on the bass.

**Breakdowns** (before HEAVY CHUG and STACCATO CHUG):
- **DRUMS AND VOICES BREAKDOWN:** the band out but the groove (claps on 2 and 4, or the floor tom on the beats) for the voices.
- **SUNG CHORUS OVER TOMS:** toms alone, then the kit with a cowbell and the bass returning, a bar of snare sixteenths to end.
- **HIT, THEN THE HOOK ALONE:** the band hits a chord and holds it, then the keys' hook alone.

Also fixed: two of 0.241.0's new tests looped over notes of a temporary that was already gone. They passed here by luck but could fail on Windows; the music was never affected. Not checked here: how it sounds, by ear.

## 0.241.0

Round ten, part two: twelve chorus types from your 56 songs (shapes only, our own names, all in 4/4). They come at the end of the chorus list.

- **POWER BALLAD CHORUS:** full chords rung (or on 1 and 3, the last bar split), the kick on 1, the and of 2 and 3 with a pickup into every fourth bar, the bass on the same three and walking into each change on 4, an organ triad with a moving voice or a broken piano triad. The ACOUSTIC lane comes on with open eighth strums or big strums on 1 and 3.
- **THE FOURTH BAR HIT ON TWO, THREE, FOUR:** a plain chorus whose every fourth bar the whole band hits on all four beats.
- **ANTHEM PUSH CHORUS:** a chord on 1 rung to the and of 3, the band pushing on 4 and its and into the next chord, open hats, a pad with brass answering in each second half (a second guitar can hold a high chord, on the lane's second track).
- **FIRST CHORUS UNPLUGGED:** acoustics alone (full strums on the beats, a second acoustic's triads on the ands), strings holding, no bass or kit (or a tambourine).
- **HALF-TIME BALLAD CHORUS, PUSH ON FOUR:** a two-bar half-time kit with the snare on 3, power chords on 1 and a push on 4, the bass doubling.
- **HOOK HALF, THEN FOUR ON THE FLOOR:** held chords over a backbeat, then eighths over four on the floor from halfway.
- **CHANT BARS:** every other bar the band hits the four quarters together for a chant, claps on 2 and 4.
- **BASS DROPS OUT FOR THE CHORUS:** the bass and low guitar out, strings held every two bars over the verse's loop (with woodblock sixteenths, or without).
- **ORCHESTRAL PULSE, NO SNARE:** the kick on the eighths under ride and pedal hat, string stabs on 1, the and of 2 and 3 with a run up into every bar, the bass on a pulse figure.
- **TWO-BAR STAB CHORUS:** stabs on 1 and the and of 2, then 1 and 3, piano triads in eighths, the ride bell on the quarters.
- **BALLAD CHORUS, MUTED SIXTEENTHS THROUGH THE CHORD:** two palm-muted sixteenth runs a bar through each chord's notes, a ballad groove with the kick on 1 and the a of 4, the keys lifting on 2, its and and 3.
- **HELD CHORDS UNDER PIANO TRIADS:** power chords held under eighth piano triads, pushes on the and of 3 and the and of 4, the bass leaving beat 3 empty.

Not checked here: how it sounds, by ear.

## 0.240.0

Round ten, part one: thirteen verse types from the 56 songs you uploaded (80s arena rock, power ballads, acoustic versions, 70s rock and 90s alt-rock). Shapes only, our own names, everything in 4/4. They sit in the verse list before DRONING and SPARSE; each lane's options are listed under the type.

- **PIANO BALLAD VERSE:** the piano's root on 1 and a broken triad in eighths over it (or with the whole chord on the last eighth); the drums and bass out until halfway, then a soft kick on 1 and the roots (or a soft sixteenth snare texture); a clean dyad every other bar.
- **POWER-BALLAD VERSE, GUITAR ANSWERS:** piano whole-note chords (or with a pickup on 4), the bass on whole notes walking in every fourth bar, a ballad kick and sidestick, and a clean guitar answering in the gap at the end of every two bars.
- **BAND HIT EVERY FOUR BARS UNDER THE PIANO:** piano dyads in eighths carry it; the guitar, bass, kick and a crash hit together on 1 and its and of every fourth bar, then silence.
- **LOOP VERSE, BASS CLIMB EVERY BAR:** a loop that never fills, a chord rung then muted, the bass holding each root and climbing by step into the next.
- **CHORD ON ONE, MUTED EIGHTH PEDAL:** a dyad or power chord on 1, then the low root muted on the eighths, an organ stab with it, four on the floor under the ride.
- **RIFF BAR, HITS BAR:** two-bar cycles of a muted sixteenth pedal in groups of six, six and four, then wide chord hits on 1, 3 and 4.
- **QUIET VERSE: MUTED DYADS, NO SNARE:** muted dyads, a quiet busy bass, hats and the pedal hat, no snare at all.
- **BASS AND STRINGS STABS IN TURN UNDER PIANO EIGHTHS:** piano triads on every eighth, the bass stabbing the front of the bar and the strings the back, guitars and drums out (or cymbal swells).
- **PIANO HALF NOTES, BASS STEPPING BY INVERSIONS:** wide piano half notes, the bass moving to the nearest chord tone instead of jumping to each root, half time with the snare on 3.
- **TOM-GROOVE VERSE, BROKEN POWER CHORDS:** the floor tom and kick carry the groove with no snare or hats, the power chord broken into eighths.
- **CHUNK BAR, SINGLE-NOTE ANSWER BAR:** power-chord chunks on 1, its and and 2, then a bar of single notes answering.
- **PEDAL EIGHTHS, A TRIAD PULSE IN THE SECOND HALF:** the muted low root throughout, a high triad pulse from halfway.
- **FOUR ON THE FLOOR, ONE CHIMING NOTE:** one high note chimed in eighths across the changes (a second guitar breaking the triads off the one, on the lane's second track), the kick and hat on every quarter, no snare, a tom run every four bars.

Next in this round: the choruses, the other sections, intros and outros, transitions and shared options, then solos. Not checked here: how it sounds, by ear.

## 0.239.0

Round nine's swung types: the last part of the 17 industrial songs. Until now every type was written on straight sixteenths; these two sit on a triplet grid instead, twelve triplet eighths a bar, still in 4/4 (no meter change). Shapes only, our own names. Each is a verse type and a chorus type.

- **TRIPLET STOMP, TRITONE CHUG:** everything in triplets. The guitar's choices are TRIPLET POWER CHORDS, ROOT AND FLAT FIVE (three on the root, one on the flat five, a rest and the root every two beats, the fourth bar's back half turning to the flat third), ONE TRIPLET STAB EVERY OTHER BAR (room for the voice) and MUTED TRIPLET CHUGS ON THE ROOT. The bass doubles the guitar or CARRIES THE TRIPLETS ALONE. The keys can play SAW DOUBLES THE TRIPLETS, two octaves up and a little softer. The drums play TRIPLET STOMP CELL (the snare on the beat, the kick on the next three triplets, a snare between, no hats), the same with the ride on every beat, or HALF-TIME TRIPLET STOMP.
- **SHUFFLE STOMP:** swung. The guitar plays LOW SHUFFLE RIFF, TURNAROUND EVERY FOURTH BAR (single notes on 1 and the a of each beat, root, flat third and octave, every fourth bar a turnaround on the fourth and flat sixth then the flat third and second) or SHUFFLED POWER CHORDS. The bass's SHUFFLE ON EVERY TRIPLET, DRONE FIRST holds a root drone for the first half, then the riff. The keys play FLAT-SEVEN SHUFFLE PULSE. The drums play SHUFFLE STOMP, KICK AND FLOOR, NO HATS (the kick and floor tom on the three triplets of beats 1 and 3, the snare on 2 and 4 with a kick on their a, a crash every two bars) or SHUFFLE BACKBEAT, SHUFFLED RIDE.

Shared options (ROOTS HELD, LOCKED WITH THE KICK, HELD PADS and the extras under every type) still play their straight versions under these types. Notes are a third of a beat apart at the closest, so Shreddage's shortest note (a sixteenth) keeps them all. Not checked here: how it sounds, by ear.

## 0.238.0

ARCHITECT's swells and vibrato no longer leak into the next part, and you choose which controllers they move (you found a riff after one with swells turning your instrument most of the way down, with every PR7-G preset).

**What was happening.** For a lead or clean guitar, ARCHITECT writes MIDI controllers into the part, sent to the instrument on that track (never to the effects after it: PR7-S passes no MIDI to inserts):
- a **swell**: CC 11 (expression) from 0 up over the note's first beat and a half; once a part has a swell, every other note starts CC 11 at 110;
- **vibrato**: CC 1 (the mod wheel) up to 96 over a held note and back to 0;
- **bends, dives, slides and the rest**: pitch bend.

A controller stays where it was last set until another one comes. So whatever a part left behind carried on into the next part, and what CC 11 and CC 1 do depends on how the instrument maps them (volume, its own effects, something else).

**What changed.**
- **Every ARCHITECT part ends at rest.** A 128th of a beat before its end, whatever its notes moved goes back: the swell controller to full (127), the vibrato controller to 0, pitch bend to the centre. Only what the part used is reset. Parts you made before this still have no reset at their end: build or ROLL them again to get it.
- **SWELL CC and VIBRATO CC on each instrument** (HUB > INSTRUMENTS, under SHORTEST NOTE): the controller numbers ARCHITECT uses on that instrument, 11 and 1 to start (profiles saved before keep those), or OFF to write none. Type a number 1-127 or OFF. The lead lane uses the lead's instrument (else the guitar's), the clean guitar and rhythm lanes the guitar's, the bass the bass's.

Not checked here: what CC 11 and CC 1 do in your own libraries (Shreddage, Kontakt instruments). That mapping is in each instrument's own settings; set the numbers to match, or OFF.

## 0.237.0

Round nine's shared options and transitions, from the 17 industrial songs. Shapes only, our own names.

**Seven new transitions** (a block's INTO THE NEXT):
- **QUARTER-NOTE TRIPLET HITS INTO THE NEXT:** the last half bar three hits as quarter-note triplets.
- **KICK AND OPEN HAT ON THE LAST EIGHTH:** everything stops an eighth early, then the next chord is pushed onto the last eighth with a kick and an open hat.
- **KICK SIXTEENTHS FOR THE LAST HALF BAR:** the band plays on while the kick runs sixteenths, getting louder.
- **TWO BARS CLIMBING A HALF STEP:** the last two bars in eighths, the second a half step higher.
- **FEEDBACK RING IN:** the band drops out except one high guitar note left to feed back, a soft crash and a held keys note.
- **KICK THREE, SNARE BURSTS:** the band and kick on 1, 2 and 3, then a sixteenth snare burst on 4.
- **SNARE ON EVERY BEAT INTO THE STOP:** the last two bars on every beat with the snare, the very last beat left silent.

**New options offered under every section type:**
- **Guitar:** POWER-CHORD BAR, BROKEN-OCTAVE BAR; LOW CHUG ON THE BASS FIGURE; CHORD, HIGH NOTE, MINOR DYAD IN EIGHTHS; TRIAD STABS ON TWO AND FOUR; HOLED SINGLE-NOTE LINE, OCTAVE HELD EVERY FOURTH BAR; TAKES OVER THE KEYS' OSTINATO.
- **Drums:** HATS IN THREES; CRASH QUARTERS, KICK 2+3+3; TWO-SOUND SIXTEENTH LOOP, NO FILLS; KICK EIGHTHS, TOMS ON ONE, TWO AND FOUR; KICK EIGHTHS, TOMS IN THE BACK HALF; KICK DOUBLED BY THE FLOOR TOM, BUSY; TOM LOOP, MOVING SNARE CELL; SPLASH QUARTERS, A ROLL EVERY EIGHT.
- **Bass:** DRONE PULSE, THEN THE RIFF (the key's root in sixteenths for the first half, then a riff on the chords).
- **Keys:** SAW DOUBLES THE GUITAR CHUG; NOISE HITS ON TWO AND FOUR; ORCHESTRA HIT BURSTS; MUSIC BOX UP-ARPEGGIO; THE BAR'S ROOT IN EIGHTHS, HIGH; SYNTH CALLS ON 2, 3, 3-AND, 4-AND; TRITONE SEESAW IN EIGHTHS; QUARTER-NOTE CHORD-TONE CYCLE, HIGH.

Six parts from 0.234.0-0.236.0's types are now shared too, played exactly as they are there: SNARE ON THE DOTS, KICKS BETWEEN; the disco hat beat; MACHINE LOOP, HOLES FILLED; ROOT AND FLAT SEVEN ROCKING; LOW BOOMS AND NOISE STABS; HIGH NOTE ON TWO AND FOUR.

## 0.236.0

Fifteen more types from the 17 industrial songs, for the other sections, each after that section's newest types. Shapes only, our own names.

**Pre-chorus**
- **RING ONCE, THE BASS MOVES THE CHANGES:** the key's chord struck once and left ringing, while the bass carries the chord changes in eighths underneath.
- **GAPPED QUARTERS OVER THE DISCO HAT:** short power chords on 1, 2 and 4 with beat 3 left empty, over four on the floor and disco hats (closed on the beat, a ghost after it, open on the and).
- **HELD HORN LINE OVER THE RIDE GALLOP:** a brassy keys note held from the and of 2, a step lower each bar, over power-chord eighths and a galloping ride.

**Intro**
- **MUSIC-BOX OSTINATO, THE KIT BUILDS UNDER:** a high music-box figure alone, then a side stick, a kick and sixteenth hats come in a layer at a time.
- **TRIBAL KICK EIGHTHS, FALLING BASS CELL:** the kick on every eighth under accented toms, the bass falling three notes on each beat, a metallic high stab every two bars.
- **SPARSE BASS AND A HIGH RUB OVER KICK QUARTERS:** the kick on the quarters and almost nothing else, a sparse bass and a high note held against the half step above it.

**Bridge**
- **LOOP ALONE, THEN THE KEYS, THEN THE BASS:** a drum loop that never fills plays alone, the keys come in after a quarter of the section, the bass from halfway.

**Breakdown**
- **DRONE AND HALF-STEP CALL OVER THE MACHINE:** a chord held two bars with a high half-step call, a drone under it, over a machine beat.
- **HALF-STEP TICK OVER A LONE KICK:** muted quarters ticking between the root and the half step above, a lone kick every other bar under ride eighths.
- **KEYS OVER THE MACHINE PULSE:** the guitar out; a sequenced bass pulse and a kick-and-clap beat with a synth chord or arpeggio over them.
- **STABS EVERY OTHER BAR OVER A CLICK:** short stabs every other bar, nothing between them but a click.
- **BASS PULSE UNDER HELD CHORDS, DRUMS OUT:** the drums out, the bass pulsing under held chords.
- **STOMP ALONE, THEN THE PULSE:** a stomp beat with claps alone, then the guitar's and the bass's muted eighths from halfway.

**Outro**
- **MACHINE STOMP OUTRO:** the kick on every eighth and the snare and a splash on every quarter under power-chord eighths, ending on one hit.
- **HALF-TIME CHORDS OVER A MARCH:** big chords on 1 and 3 over a snare march with no kick.

## 0.235.0

Nine new chorus types from the same 17 songs, at the end of a chorus's TYPE menu. Shapes only, our own names.

- **RING BAR, SIXTEENTH CHORD STREAM:** a bar of the tonic left ringing, then a bar of full chords on every sixteenth, a new chord each beat, the kick pushing with it.
- **HOLD BAR, CHUG BAR, HALF-TIME SNARE:** a bar of three held chords (the last one pushed) over a half-time snare, then a bar of one chord in muted eighths with the second guitar's sixteenth mutes on the lane's second track, open hat quarters and a crash every bar.
- **WHOLE-BAR CHORDS FALLING BY HALF STEPS, CHOIR PEDAL:** a chord a bar, each a half step lower, while the keys hold the key's fifth above them like a choir; ride quarters, with a sixteenth kick and snare build in the last bar.
- **HELD POWER CHORDS OVER THE LOOP:** a power chord held two bars per chord over the half-time synth-bass loop; the lead can hold the fifth or the octave.
- **TWO CHORDS HELD OVER STACCATO ROOT QUARTERS:** short root quarters under chords held two bars each (the last four bars as one), the keys holding with them, four on the floor with no hats.
- **PAIRS STEPPING DOWN A STEP A BAR:** a chord on the beat, then pairs stepping down and back within the bar, the whole figure a step lower each bar; the last two bars of eight in 2+3+3+2+3+3 groups; crash quarters with open hats on the ands.
- **RIFF BAR, HALF-STEP SLIDE BAR:** a riff bar, then a bar sliding down by half steps into the root.
- **PUNK EIGHTHS IN 3+3+2, SNARE ON THE DOTS:** the snare on 1, the and of 2 and 4, the kicks between them, open hats on the eighths, every fourth bar a skank bar.
- **CHANT STOP: GUITAR ALONE:** the drums and bass out. The guitar holds two long chords, then four short root hits, with pickups in the last bar to bring the band back in the next section.

## 0.234.0

Ten new verse types from the 17 industrial songs you sent. They're in a verse's TYPE menu, before DRONING and SPARSE. The songs were read for their shapes only: no song's notes are copied, and the names are our own.

What's new about them is how much they leave out. In many of these verses the guitars drop away and the bass, the drums and the keys carry the song, with the guitars saved for the chorus.

- **MACHINE LOOP, BASS RIFF, GUITARS OUT:** a two-bar bass riff in quarter notes over a drum loop that never fills: the kick on every eighth and sixteenth hats, with a tambourine in the hats' gaps.
- **BASS ON THE CHORUS RIFF, FOUR ON THE FLOOR:** four on the floor with no snare and sixteenth hats. The guitar is out until halfway, then plays high triad stabs on 2 and 4; or a single feedback chord rings the first four bars.
- **HIT ON ONE, PICKUP CHORDS ON FOUR:** a power chord struck on 1 and left to ring, then two chords pushed on 4 and its and into the next bar, over a stomping glam beat. An organ can double the hits.
- **SYNTH OCTAVE BURSTS, GUITARS AND HATS OUT:** a short synth burst on 1 in octaves, the bass rocking between the root and the flat seven, kick and snare with no hats.
- **RIDE ONLY, BOOMS AND NOISE:** no kick or snare, just ride eighths and the pedal hat. Low synth booms and high noise stabs sit off the beat, over quarter-note roots; a clean guitar holds long notes, then plays short eighths.
- **BASS AND ORGAN QUARTER RIFF, TWO STABS:** the bass and an organ two octaves up on a quarter-note riff, every other bar's last change pushed a sixteenth early. Short stabs (with claps) land on 1 and 2 every other bar, over four on the floor with no hats.
- **HIGH GUITARS CARRY IT, BASS OUT:** the bass and low guitar out. Two high guitars play three-note chords in eighths, the second guitar on the lane's second track. The kick alternates a sparse bar and a busy bar.
- **SYNTH-BASS LOOP UNDER HALF TIME:** a two-bar synth bass that fits between the kicks of a half-time loop, the snare only on 3. Strings hold one note every two bars and climb at the end.
- **BASS AND ONE MUTED CHUG, DRUMS OUT:** the drums out. One guitar plays muted sixteenths rocking a half step, never following the chords, with the bass's roots under it.
- **SOFT CHORD BAR, DOTTED OCTAVE PINGS:** a soft chord bar, then a bar of high octave pings every three sixteenths, over ghosted snares and loud-soft sixteenth hats.

Each lane in these types has its own options: two guitar parts, the bass's own part plus ROOTS HELD and LOCKED WITH THE KICK, keys, and two drum beats.

Not checked here: how they sound on your instruments.

## 0.233.0

FIND A RIFF IN THE MEDIABAY gives you a different 100 riffs each time you search. Before, it always gave the same list: the same key, tempo and section brought back the same 100 riffs every time. It also read at most 4,000 files, always the same ones first, so most of a big library was never looked at.

**What changed:**
- **A different share of your library each search.** The files whose names and tempos look most promising are still more likely to be read, but each search also draws at random from the rest. Over a few searches, the whole library gets its turn.
- **Riffs you've just been shown go to the back.** The studio remembers the last 600 riffs it listed. The next search puts them behind ones you haven't seen; they only come back when nothing new is good enough.
- **At most 6 from one folder,** until every folder has had its turn. A single pack whose files say "riff" or "verse" in their names can't fill the whole list any more.
- **Close scores come out in a new order** each search. The list is still shown best first.

What still holds: the quality setting (+ MY RIFF > Riff Quality), the riffs you've hidden, and moving into the song's key all work as before. A riff that sounds right still has to score well to be listed: variety never lets weaker riffs push out good ones.

## 0.232.0

ARCHITECT's library fills now come from where you keep them. Toontrack keeps a song's fills in a FILLS folder of its own, not in folders named after the sections, so the old rule (fills ranked by section words) kept missing them.

**Where the drums lane's fills come from, in this order:**

1. **The groove's own song folder.** From the playing groove's folder, ARCHITECT walks up to the first folder holding a FILLS folder. For CHORUS 02 in High Energy Grooves / Chemical Metal, that's Chemical Metal, so its FILLS folder comes first. If that's not enough, its TRANSITIONS folder comes next.
2. **Your favourite folders' fills** (the Hub's GROOVE FOLDERS).
3. **Other packs that aren't Toontrack.**

Fills from other Toontrack songs are never used, unless they're inside a favourite folder.

**Topped up:** the song folder's fills always come first. When there are fewer than 12, the next groups join behind them. Each fill place plays the next fill in turn, shuffled within each group (ROLL gives another order).

**Two bars at most, played whole.** A fill file plays from its first note to its end, so a two-bar fill takes the last two bars before the fill place. A one-bar file whose only note in its second bar is the crash on the bar line counts as one bar. Fills longer than two bars are never used.

**The FILLS list** (bar locks) still opens on FILLS FOR THIS GROOVE, now in this order, each marked with where it comes from. ROLL there draws from the nearest 12. With a bar locked before an open bar, a two-bar fill plays only its last bar.

A file counts as a fill when it's in a folder named FILL / FILLS or TRANSITION / TRANSITIONS (any case, "Fills 1" too), or, as before, when "fill" is in its name or path. BREAKS folders don't count.

Not checked here: your real Toontrack folders. The test library is laid out as you described.

## 0.231.0

**FIND A RIFF can strum a pad's chords.** In 0.230.0 a pad's chords always came back as ringing power chords. Now there's a choice in + MY RIFF > Riff Quality > PADS PLAYED AS:
- **Ringing Power Chords:** as 0.230.0.
- **Strummed Chords (new):** each chord is the full shape a guitar holds, five or six notes from the root's string, between E2 and E5. It's strummed on the eighths of each bar in the classic pattern: down, (rest), down, up, (rest), up, down, up.
  - Down strokes sweep the whole shape low to high.
  - Up strokes catch the top four strings high to low, a little softer.
  - Every chord change starts with a down stroke wherever it falls.
  - Each strum rings until the next one.

The choice is remembered. Riffs already found keep the way they were found: run FIND A RIFF again to hear the other style. Those pads say "PAD: strummed as chords".

What to know:
- The strumming pattern and the chord shapes are our own.
- A chord the pad doesn't make clear is still a best guess. Strumming shows a wrong third more than a power chord does, since a power chord has no third.
- Strumming suits an acoustic or clean guitar better than a distorted one. The pad lands on whichever lane you choose for your riff.
- Not checked by ear here.

## 0.230.0

**Automation points no longer pile up.** While you moved a fader (or a plug-in knob) with W on, the studio only knows where the playhead is once per audio block (about 46 ms at a 2048 buffer). Every movement inside one block was written onto the same spot, so 10 or 20 points sat on top of each other. And the tidying-up that thins a pass's points measures each point against its neighbours, which it can't do for points on the exact same spot, so all of them were kept.
- Now each block writes one point, the latest value. Where a pass starts (or a latched control is touched again) the jump there is kept. Before the pass is thinned, any spot still holding several points is cut to where its jump starts and where it lands.
- Drawing a line with DRAW never leaves two points on one spot.
- A song saved with stacked points has them cut down when it opens (any terminator point is kept).

**FIND A RIFF takes pads now.** Pad MIDI (held, stacked chords) was left out as "no riff". Now it's found and marked "PAD: played as chords", in its own group, PADS AS CHORDS. When you hear it or use it, it's rewritten as a guitar would play it:
- Each chord change is read as a chord (the same way Detect Chords reads them), in the song's key.
- It's played as a power chord (root, fifth, octave) on the low strings (root between A1 and G#2), struck at each change and on every half bar while the chord holds, and left ringing to the next strike.
- With a Shreddage profile on the lane, those groups go through the power-chord keyswitch as any power chord does.

What to know:
- It's our own rule. Pads with only two notes, or with colourful chords (sus, added notes, slash chords), are read as their nearest plain chord or by their lowest note. Those say "some chords a best guess".
- It isn't checked here by ear.

## 0.229.0

The SECTIONS row's blocks are numbered and can be moved by number, as the track list's tracks are. This release also has another speed round, and it fixes a level that jumped while ARCHITECT played.

**Section numbers**
- **Every block shows its place,** 1, 2, 3 from the left, in a box at its top left.
- **Double-click the number** and type a new one (Enter, or click elsewhere). The block moves there and the others close up around it. Its music moves with it, as when it's dragged: parts, chords, markers and automation. It's one undo step. A number past the end puts it last.
- **A double-click on the rest of the block** still opens it in ARCHITECT.
- **The block editor** (right-click a block) has a POSITION box: choose 1 OF 6, 2 OF 6 and so on.
- Linked copies stay linked wherever they move.

**Fixed**
- **A level jumped while ARCHITECT played.** Dragging any fader, pan, EQ or BOOSTER control while ARCHITECT's lanes were heard played the lanes' tracks at the song's own fader levels until the drag was let go, then jumped back to the lanes' levels. Each drag step now keeps the lanes' levels, and a lane bar's drag no longer makes every lane's notes again on each step.

**Speed** (three reviews of the whole studio: the audio engine, the screen, and the work between them; each finding checked in the code)
- **ARCHITECT's drums with a big groove library:**
  - **Fills:** the fills to go with a groove are now found with a plain byte compare. Comparing folder paths a letter at a time was slow: on a 100,000-groove library that was 30-300 ms every time the drums were made, a ROLL or GENERATE, or a groove measured in the browser.
  - **Bar locks:** a locked fill is now found by its path at once. Before, it ranked the whole library first, for every look.
- **The TYPE and SOLO STYLE browsers open at once.** Each option's drums or solo is made a few at a time as the list shows, as the groove browser's are. Before, all of them were made first: about a second with 90 chorus types.
- **Find a Riff starts at once.** Sorting your 200,000 groove paths and checking every MIDI file's folders for drums now happens on the search's own thread. Before, the window could hold for a second or two first on a big MediaBay.
- **ARCHITECT's refreshes:** its state is no longer parsed twice on every refresh when nothing changed. The lane levels are no longer re-read from the settings 240 times a second, or the instrument profiles on every refresh.
- **The screen:**
  - **The SECTIONS row:** it works out every block's place once per paint. It walked the row from the start for each block, twice, and with 30 blocks that was 90 walks a frame.
  - **Lit words:** each word drawn in the family gradient was measured afresh on every paint. Now each one is measured once and remembered.
  - **The MIDI editor:** the cycle shading is one colour instead of a gradient over the whole height. At 2-6 % you can't see the difference. The side panel and the velocity lane are drawn only where the screen is redrawn; the playhead's strips redrew every velocity bar.
  - **The option browser:** it no longer looks at the Inspired By file on disk on every paint, and draws only the parts it was asked to redraw.
  - **The info line** no longer walks every part in the song ten times a second during any drag when no part is chosen.
  - **ARCHITECT:** a locked bar's fill name is read once per paint, only for the bars redrawn. A track click redraws only the lanes' "heard on" lines, not the whole page.
- **The audio engine:**
  - The MediaBay preview no longer looks up its channels for every sample.
  - PR7-D's link messages get room in advance, so they can't make the audio thread allocate memory.

Not done, and why:
- **Telling plug-ins their input is silent:** this would need a change inside JUCE's plug-in host, and plug-ins differ in whether they honour it.
- **Plug-ins that move their own meters, marked as changed for auto-save:** stopping that could miss settings a plug-in changes while it plays.
- **Lane browsers making each option as it's shown:** this needs ARCHITECT's choices made one at a time.
- **Linked sections reusing unchanged slices:** listed for the next round.

Nothing here has been heard or timed on your machine. The numbers come from reading the code and the tests here.

## 0.228.0

Find a Riff checks how much each MIDI file is like a guitar riff, and leaves out the ones that aren't.

- **A riff score for every file.** It's worked out from the notes alone:
  - how many hits a bar;
  - how much rhythm there is (how many different places in the bar it plays);
  - how much of it is long held notes;
  - how much is chords of four notes or more;
  - whether it jumps round the keyboard between quick notes;
  - whether its bars repeat each other's shape;
  - how many of its bars are empty;
  - whether it sits low enough for riffing.

  A file that fails badly on hits, held notes, stacked chords or leaps is pulled right down, whatever else it does well. A one-note pad or a five-note chord bed doesn't make a riff, however in key it is.
- **The score leads the order:** riff quality first, then how much is in the key, then a guitar's range, the tempo and the section's name. Each riff's description starts with its riff score and names what's weak ("mostly held notes", "big stacked chords", "only 1.5 hits a bar", "jumps round the keyboard").
- **+ MY RIFF > Riff Quality:**
  - **Strict:** only clear riffs.
  - **Normal:** the new default.
  - **Everything:** the old way, with no quality filter.
- **Hide a riff:** right-click a riff in the list for **Hide This Riff**, and that file is never listed again. **Riff Quality > Show the Hidden Riffs Again** brings them all back.
- **Synth lines come down to the low strings:** of the octaves that fit a guitar about as well, the one that puts the line's middle note between C1 and C3 is chosen, where a guitar riffs. Before, a synth lead could stay up the neck.

The score can't hear. It judges the shape of the notes, so a file it passes can still sound like nothing on your guitar sound. Hiding it is the answer there.

## 0.227.2

Find a Riff now finds synth MIDI. You use it as guitar MIDI once it's moved into a guitar's range, and the finder already moves every riff by octaves to fit.

- **Pack names don't count as drums.** 0.227.1 left out any file with a word like "kit", "beat" or "groove" anywhere in its path. Sample packs are often called "... Kit" or "... Beats" and keep their synth MIDI beside the drums, so those files were left out too. Now "kit", "beat", "groove" and "fill" only count in the file's own name. A folder only counts as drums when its name says drums outright (drums, percussion, kick, snare, hats, cymbals, toms, or a drum library's name).
- **A file named as a melodic part is kept.** Names saying synth, lead, bass, chords, arp, pad, pluck, keys, melody, riff, guitar, line, hook, sequence or stab win over the folders around them. So "Drum & Bass Beats/Reese Bass Line.mid" is found. "Bass Drum.mid" is still a drum.
- **The notes are still checked** for every file. A drum groove in a folder of synth MIDI is left out by what it plays.

## 0.227.1

**Find a Riff no longer lists drum grooves.** You found it offering your Toontrack drum MIDI as riffs ("Variation_01 (200-S125@Bridge)"). Those files sit in folders like G:\Paragon MIDI\Toontrack\000329@21st_Century_Metal\520@Straight_7#4\200-S125@Bridge: none of the nearest three folder names says "drums", the word "Toontrack" was four folders up (the check only looked three), and their notes are on channel 1, so they passed as riffs. Now a file is left out as drums when any of these is true:

- **Where it is:** it's in PR7-D's groove library or inside a folder PR7-D links, or it's one of the drum grooves ARCHITECT's drums lane uses.
- **Its path:** any folder along the whole path says drums, kit, groove, fill, snare and the like, or names a drum library (Toontrack, EZX, SDX, EZdrummer, Superior, BFD), or has Toontrack's numbered "NNN@Name" folders.
- **Its notes:** it plays a kick, a snare and hats or cymbals on the drum kit's notes, with the kick struck together with a hat or cymbal: a drum groove whatever its name. A guitar riff low in drop A (A1, C2, D2, F#2...) isn't caught by this: tested.

## 0.227.0

**Find a riff in the MediaBay.** You asked whether ARCHITECT could look through your MediaBay for riffs in the song's key that would suit the part. ARCHITECT's + MY RIFF menu now has **Find a Riff in the MediaBay (in the Song's Key)...**

- **What it reads:** every MIDI file the MediaBay scans, on a thread of its own so the studio keeps working. The status line counts the files as they're read.
- **What it leaves out:** drum files (a drum word such as drums, kit, groove, beat, fill or snare in the name or folders, the DRUMS category, or only channel-10 notes), audio files, files longer than 16 bars (songs, not riffs), and files with fewer than three notes.
- **Moved into the song's key:** a riff's key comes from the MediaBay (your tag, the name's or the file's), else it's guessed from its notes. The riff is moved into the song's key the short way (E minor to A minor goes up 5). A major riff going into a minor key goes to that key's relative major (the same notes), so it keeps its sound: a C major riff in an A minor song isn't moved at all. It then moves by whole octaves to sit in a guitar's range (A0 to E5).
- **Scored, the best first:** how much of it is in the key after moving (this counts the most), how much a guitar can play, its tempo against the song's (twice or half as fast counts, but less), the section's word in its name or folders (another section's word counts against it), and words such as riff, guitar, chug.
- **The list:** the riffs open in the option browser, grouped IN THE SONG'S KEY, MOSTLY IN KEY and MOVED INTO KEY. Each says its fit and why ("in key 100%, MOVED +5 (from E minor), 2 bars, 120 BPM, says verse"), and its first bars are drawn.
- **HEAR:** choosing a riff plays it on the riff's lane with the rest of the band. Nothing is kept until USE IT.
- **USE IT:** loads the riff as MY RIFF (moved into the key) for the chosen block or section, the other lanes following it as with any riff you paste. BUILD then builds the section on it.
- **Limits:** MIDI files only for now. The score can't hear whether a riff is any good: it only measures how well it fits. Up to 4,000 files are read, the likeliest by name and tempo first, and the best 100 shown.

## 0.226.0

**A riff for each part of the song.** You asked to use one riff for the chorus and a different one for the verse. Until now a song held one riff, and every section ARCHITECT built used it.

- **Each SECTIONS block has its own riff:** with a block chosen in ARCHITECT, + MY RIFF puts the riff on that block (and its linked copies). It only asks which lane the riff plays on; the block already says what part it is.
- **Moving between blocks:** click a verse and the guitar plays the verse riff, the band following it; click the chorus and it plays the chorus riff. A block without a riff has its lanes write their own parts, and the lane the riff was on is let go.
- **No block chosen:** "This riff is my chorus" puts it on every Chorus block that has no riff yet, and the first of them is chosen.
- **New blocks:** a new Chorus of its own (not a linked copy) starts on the riff your other Chorus has. Blocks with other names start with none.
- **Choosing a riff by hand:** the + MY RIFF menu lists the chosen block's choices: every riff in the song, with the blocks using it, and No Riff. So a bridge can play the verse riff.
- **Taking a riff off:** "Take <riff> off <block>" takes it off that block only.
- **On the row:** a block with a riff says RIFF after its bar count.
- **Undo** takes back giving a block a riff or taking it off.
- **Fixed:** a built block whose chords or type changed was built again without your riff, so the riff's lane got new music. It now plays the block's riff.
- **Your chords stay:** a riff pasted where the chord track already has chords (you set the verse's progression first) keeps them. The band follows your progression and BUILD doesn't write the riff's chords over it. Where the chord track is empty, the riff's own chords are used and written there, as before.
- **Where they disagree:** the status line says which bars the riff's own chords and the chord track's differ ("bar 3: the riff says A, the track D minor").
- **Fit My Riff to the Chords** (in + MY RIFF): moves each note of your riff onto the chord under it, as Follow Chord Track does, with the same rhythm, lengths and shape. Off, the riff plays exactly as you played it. It's kept with the block's riff, and a rebuild after a chord change fits it to the new chords.
- **Older songs:** a song's one riff goes onto the blocks of the riff's section when it opens (a chorus riff onto the Chorus blocks). Without a SECTIONS row nothing changes: one riff, as before.

## 0.225.0

**The MediaBay guesses tags from file and folder names.** You sent three of your sample-pack files after 0.224.0 still showed no tags. None of them carry any tags inside: two hold nothing but the sound, the third only the program that saved it. So there was nothing to read, and the filter columns stayed empty.

- **Tags from the names:** a file whose own tags don't say gets a category, style and character guessed from the words in its name, then from up to three folders above it.
  - "Chug Guitar" is GUITAR / CHUG, "Lead Synth" SYNTH / LEAD, "Lead Guitar" GUITAR / LEAD, "Cello" STRINGS / SOLO.
  - "Crash Cymbals" is DRUMS / CYMBAL, "Gritty Bass Guitar" BASS, "Dark Drone FX" AMBIENCE / DRONE, "Hats" DRUMS / HI-HAT.
  - Styles come from words like djent, metalcore, trap, house or lo-fi, so "Afro House Essentials" gives ELECTRONIC / HOUSE.
  - Character comes from the name only: WET is PROCESSED, DRY is DRY, DARK is DARK, GRITTY is DISTORTED.
- **Folders:** a folder's words count only when the file's name says nothing. A folder called SFX, Kit or Loops says nothing about its files, so everything under your SFX folder isn't sound effects.
- **Your own tags win:** a tag the file carries comes first, and any tag you set in the MediaBay comes before both.
- **The key:** "Ghosthack-A_Kit 01_Chug Guitar_Am" was read as A. The bare "A" early in the name won over the "Am" later on. A single letter now gives way to a later part that says more, so it reads Am.
- **One rescan:** your locations are read again once on the next scan. With your library that takes a while.
- **Our word lists:** these are guesses from words, so some will be wrong or left blank, for example "Distant Bells". Change any of them in the Inspector, and the change is kept.

## 0.224.0

**The MediaBay reads audio files' tags as the other DAW writes them.** You reported that loops showing their category, style and character in the other DAW came in here with every attribute empty, so the filter columns had nothing to list.

- **The cause:** the other DAW keeps its MediaBay tags inside a WAV (its iXML chunk) under names we weren't looking for. The category and sub-category are one value, "Drum&Perc|Kick", called MusicalInstrument; the style is "Style|Sub" in MusicalStyle. Our reader looked only for names containing "category", so it found nothing, and where it did find a value it kept only the part after the bar.
- **Read now:** MusicalInstrument (or MusicalCategory) gives CATEGORY and SUB CATEGORY, and MusicalStyle gives STYLE and SUB STYLE. MusicalCharacter's words become the CHARACTER sides, and MusicalTempo the tempo. MediaComment is read as the comment, and MediaGenre is the style when there's no MusicalStyle. MediaCategoryPost is the category when there's no MusicalInstrument.
- **Searchable:** the library name, album, artist, title, company and keywords can be found by the search box.
- **Apple Loops (AIFF):** their tags are read too. The genre becomes the style, the instrument the category, and descriptors such as Electric, Distorted, Clean, Dry or Dark become CHARACTER sides. The rest can be searched.
- **A WAV's INFO genre** is the style when nothing else gives one.
- **Every file is read once more:** your locations are read again on the next scan to pick these up. Tags you set yourself are kept: a file's own tags are used only where you haven't tagged it.
- **Not read:** MP3 files' ID3 tags, and whatever the other DAW keeps only in its own database rather than in the files.
- **A guess:** the other DAW's tag names aren't published. These are the ones sound libraries and tag editors write.

## 0.223.0

**The FILLS list follows the groove too.** When you lock bars on the drums lane, the FILLS list (in the drums lane's menu and its options window) now starts with the fills that belong to the groove playing. These are the same ones the drums lane uses on its own since 0.222.0: that groove's own song folder first, then its pack, with Toontrack's before other packs'. They have a group of their own at the top, FILLS FOR THIS GROOVE, and the window opens on it. The rest of the section's fills, the beat maker's fills and a learned drummer's fills follow under FILLS, as before, with nothing listed twice.

ROLL on locked bars now draws each open bar's fill from the groove's own fills, as long as it has two or more. If it has fewer, ROLL picks from the whole list, as before.


**More fills, and fills that belong to the groove.** You heard about ten fills over and over across hundreds of library grooves, and they weren't Toontrack's. Three things caused it:

- For each part of a song (verse, chorus...), the drums lane picked its fill from only the top four fills. Fills that scored the same (most of them) were ranked by their file names, so the same four came up every time.
- Fills from your favourite groove folders went ahead of everything else, including Toontrack's.
- The one fill chosen played at every fill spot in the section, whatever groove was playing.

Now the fills come from where the groove is:

- **The groove's own song first.** Packs ship fills alongside each song's grooves, so the fills from the playing groove's own song folder come first, then fills from the same pack.
- **Toontrack's before anyone else's.** A Toontrack groove only gets other packs' fills when Toontrack has fewer than four to offer. A groove from another pack keeps its own song's fills first, then Toontrack's.
- **A different fill at each fill spot.** The drums lane picks from up to 12 fills, shuffled by the take, so ROLL gives a new set and fills don't repeat back to back.

The description on the drums lane says which fills it used. Fills in a folder you've left out (electronic, brushes and the rest) are still never used. The FILLS list for locked bars (0.202.0) is unchanged.


**ARCHITECT now composes over the chords you gave a section.** You changed a SECTIONS block's chords (in the block editor, or by moving chords on the chord track) and opened ARCHITECT on it, but it still played the original chords. The reason: with CHORDS FROM set to LIBRARY, ARCHITECT composed a block over the library progression and never looked at that block's chords on the chord track. A song keeps ARCHITECT's settings (since 0.206.0), so a song that started on LIBRARY stayed on it.

Now, when ARCHITECT works on a block and that block's chords on the chord track are new to it, it switches CHORDS FROM to CHORD TRACK and uses them. "New" means you aimed it at another block that has chords, or the chords inside the block changed. Your own choice still counts: pick LIBRARY afterwards and it stays on LIBRARY until those chords change again. A block with no chords on the chord track composes from the library, as before.


**A PR7-K sound for each CYBERPUNK part.** When the keys lane is in the CYBERPUNK world and its track plays PR7-K, BUILD now writes a matching sound into that PR7-K, as the guitar lanes already get a PR7-G tone. The status line says which one went on ("KEYS: CYBER PUMP PAD ON PR7-K"). Thirteen sounds, one for each part, our own (made from PR7-K's own saws, pulses, sines, unison, filter, envelopes, DELAY and REVERB; not copied from its presets):

- FILTER-OPENING ARPEGGIO: **CYBER PLUCK ARP**: bright detuned saws and a pulse an octave up, a resonant filter snapping shut, ping-pong echoes.
- GATED STABS IN 3+3+2: **CYBER GATED STAB**: wide saws over a saw an octave down, short, a plate around them.
- PULSING OCTAVE BASS: **CYBER PULSE BASS**: a saw, a pulse an octave down and a sine sub through a driven filter.
- PUMPING PADS ON THE KICK: **CYBER PUMP PAD**: very wide saws, slow and soft, whose level follows the part's pumping.
- OCTAVE LEAD HOOK: **CYBER OCTAVE LEAD**: a narrow pulse with vibrato growing in over a saw an octave down, echoed.
- RISER: **CYBER RISER**: detuned saws and noise through a resonant filter, sixteenth echoes into a hall.
- GLITCH STUTTER: **CYBER GLITCH**: a thin crushed pulse, short digital blips.
- DARK PAD: **CYBER DARK PAD**: wide saws, a triangle under and a quiet pulse over, a slow cathedral.
- SUB DROPS, STABS ON THE CHUGS: **CYBER SUB DROP**: a sine with a sub for the drops, saws an octave up for the stabs.
- SIXTEENTH SEQUENCE: **CYBER SEQUENCE**: a saw and a detuned narrow pulse through a resonant filter.
- CHORD ON EVERY KICK: **CYBER KICK CHORD**: wide saws snapping open and dying fast.
- BELL MOTIF WITH ECHOES: **CYBER BELL**: sines an octave apart with a quiet triangle on top, ringing away.
- ARPEGGIO FADING OUT: **CYBER FADE ARP**: soft saws and a triangle, long ping-pong echoes and a hall.

**Your own PR7-K sound is safe.** BUILD only writes over a fresh PR7-K (Init) or one of these sounds. If you've picked your own sound on that track, BUILD leaves it alone. To use the patch anyway, right-click the keys lane in ARCHITECT and choose **Put the Matching Patch on Its Track (PR7-K)**.

**The filter and pumping moves now reach PR7-K.** The parts write the filter as CC 74 and the pumping as CC 11. A patch links CC 74 to PR7-K's FILTER CUTOFF through its MIDI LEARN; your own MIDI LEARN links are kept. CYBER PUMP PAD also routes PR7-K's EXPRESSION (CC 11) to its AMP VOLUME, so it plays at full level until the part starts dipping.

A patch starts from a clean slate: every PR7-K switch off, the oscillators, filter, amp and play knobs it uses back to PR7-K's defaults, any loaded wavetable, SFZ instrument or drawing let go, and the modulation matrix replaced. PR7-K's OUTPUT and its other knobs are left as they were. The settings are tested (the right values land in PR7-K's saved state); the sounds haven't been heard here, so tell me which ones need work.

## 0.219.0

**A lane's WORLD, and CYBERPUNK keys.** You can now keep a metal song's guitar, bass and drums on their section types and give the keys a cyberpunk feel. Open the keys lane's style menu in ARCHITECT and choose a WORLD at the top: ROCK / METAL (THE SECTION'S) is how it always was, CYBERPUNK swaps the keys' options for synth parts. Only the keys lane changes; the rest of the band carries on with the section type. The lane's header shows CYBERPUNK WORLD, the choice is saved with the song and in a built section's recipe, and choosing the first world again puts the keys back.

The keys still follow the section's chords and key, and some parts lock to the band: the pumping pads duck on every kick of the drums lane, and the sub drops' stabs land on the guitar's chugs. AUTOMATIC picks a part for the kind of section (pre-chorus by its type, the others by the drums lane's section), so a chorus gets a chorus part and a pre-chorus gets the riser. Thirteen parts, our own design from the genre's usual habits (not from any one song):

- **FILTER-OPENING ARPEGGIO** (intro): sixteenths over the chord's root, fifth, octave and third, the filter opening across every four bars.
- **GATED STABS IN 3+3+2** (verse): short sus and add9 chords on a 3+3+2 grid, the filter jumping bar by bar.
- **PULSING OCTAVE BASS** (verse): a sequenced synth bass, the root and its octave in turn on every sixteenth.
- **PUMPING PADS ON THE KICK** (chorus): wide pads whose level dips on every kick and swells back.
- **OCTAVE LEAD HOOK** (chorus): a two-bar hook high over the band, doubled an octave under, turned home every fourth bar.
- **RISER: ARPEGGIO CLIMBS, FILTER SWEEPS** (pre-chorus): an arpeggio climbing two octaves while the filter sweeps open, landing on the next section's chord.
- **GLITCH STUTTER** (bridge): chord tones chopped into stutters, gaps and repeats, the filter stepping about.
- **DARK PAD, THE FLAT SIX ON TOP** (bridge): held pads with the key's sixth (a minor key's flat six) on top.
- **SUB DROPS, STABS ON THE CHUGS** (breakdown): a sub note on every bar with the filter closing after it, stabs on the guitar's hits.
- **SIXTEENTH SEQUENCE, SLOW FILTER WAVE** (verse, solo): a pushing sixteenth figure of the root and its octave, the filter rising and falling over two bars.
- **CHORD ON EVERY KICK** (breakdown, chorus): the chord stabbed on each kick.
- **BELL MOTIF WITH ECHOES** (intro, outro): a high three-note bell figure, each note echoed a dotted eighth later, softer.
- **ARPEGGIO FADING OUT, FILTER CLOSING** (outro).

**About the filter and pumping moves:** they're written into the part as MIDI controllers: CC 74 for the filter (the usual filter-cutoff controller) and CC 11 for the level. A synth that doesn't respond to those controllers plays the notes without the moves; learn them to its filter and volume to hear them. The notes and controllers are tested; the sound hasn't been checked by ear.

## 0.218.0

Round eight's last part: shared drum, bass and keys options for ARCHITECT, from your 67 songs (shapes only, our names, all 4/4). They work under any section type, after the type's own options (MORE OPTIONS: FROM YOUR SONGS). That finishes round eight.

**20 drum parts**, among them:
- OPEN HATS ON TWO, THREE AND FOUR, KICK ON THE RIFF (the kick follows the guitar)
- CRASH AND SNARE ON THE DOTS, TOMS IN THE GAPS
- KICK AND SNARE TOGETHER ON EVERY EIGHTH
- TWO FLOOR TOMS, PEDAL HAT, NO KICK
- TAMBOURINE ON THE ANDS, SNARE ON THREE
- HALF TIME, KICK ON TWO AND ITS AND, A PICKUP EVERY BAR
- GHOSTS EITHER SIDE OF THREE
- GROOVE BAR, FILL BAR
- SNARE FOUR-STROKES ON TWO AND FOUR

**6 bass parts** (LOCKED WITH THE KICK stays last):
- OFF THE ONE, THE NEXT ROOT HELD FROM THREE
- EIGHT-NOTE SIXTEENTH OSTINATO ON THE KEY'S ROOT
- FUNK BASS, TWO SIXTEENTH CLUSTERS
- HELD FROM TWO-AND
- EIGHTHS WITH A FIVE-SIXTEENTH RUN
- ROOT, A BURST, THEN OCTAVE EIGHTHS

**8 keys parts:**
- FALLING SCALE EIGHTHS, A HELD TOP
- PIANO STABS IN 3+2+3
- PULSE ON EVERY EIGHTH BUT THE ONE
- OFF-BEAT BELLS, FOUR VOICES ROTATING
- DYAD PICKUP PHRASE EVERY FOUR BARS
- BROKEN TRIAD EACH HALF BAR
- SIXTEEN-SIXTEEN-EIGHTH CELL, FIXED NOTES
- LEFT HAND HELD, RIGHT-HAND FIVE-NOTE RUN EACH HALF

## 0.217.0

Round eight's shared options for ARCHITECT, from your 67 songs (shapes only, our names, all 4/4). Shared options work under any section type: they sit after the type's own options in a lane's style menu and in MORE OPTIONS (the group FROM YOUR SONGS).

**46 guitar parts**, among them:
- ROOT HELD, SEVEN-NOTE RUN DOWN
- OPEN ROOT SIXTEENTHS BETWEEN TWO SHAPES
- TRIADS UP THE SCALE IN QUARTERS
- A LINE AND ITS ECHO A BEAT LATER
- CHANGE ON TWO-A
- SIXTEENTH CHAIN, CHANGES ON THE E'S
- TWO CHORDS EVERY THREE SIXTEENTHS
- CHROMATIC POWER CHORDS ROUND THE ROOT IN SIXTEENTHS
- WHOLE-STEP-UNDER BRACKET CHORDS
- DYADS STRUCK THREE TIMES, STEPPING DOWN

Riff shapes, clean picking, high lines over the riff and chord strums make up the rest. Each one follows the section's chords and key. A bass on DOUBLES THE GUITAR and kicks on the guitar's hits follow whichever guitar part you choose.

**Ten acoustic guitar styles** for the ACOUSTIC GUITAR lane:
- Low open pedal under moving shapes
- One-a strum, the change drops four-and
- Two strum bursts a bar
- Full strum every six, third dyads between
- Bass note, then a syncopated upper strum
- Open strum on 1, 2, 2-and, 3-and, 4
- Drone strum, top slid in
- Alternating-bass boom-chick
- Rolled strum, change on three, a walking bar
- Downstrokes on one and two, light sixteenths after

## 0.216.0

Two intro types and fifteen transitions for ARCHITECT from your 67 songs (shapes only, our names, all 4/4), and a place for your own notes of which songs inspired each style.

Intros (after HELD TRIADS STEPPING DOWN, TAMBOURINE):
- **ROOT-AND-THIRD EIGHTHS ALONE, THE KIT IN STAGES:** one guitar rocking from the low root to the key's third, then hats, then the kick, then kick eighths, then everyone.
- **BASS FLICKS UNDER A KEYS RUN:** the bass alone with three-sixteenth flicks on 1 and 3, then an eight-note keys run over it.

Transitions (INTO THE NEXT, in the last two bars):
- ROOT HELD, HALF-STEP NEIGHBOURS ON FOUR
- SNARE AND TOMS TRADING SIXTEENTHS
- BLUES WALK DOWN IN THREES
- TWO QUARTER HITS AND AIR
- FOURTH DYADS CLIMBING ON THE DOTTED GRID
- TWO CHORDS IN THREE EIGHTHS, BASS ON THE ANDS
- HELD CHORD, THREE STEPS UP ON TOP
- CHROMATIC BASS FALL INTO THE NEXT
- A BAR OF HITS, HALF A BAR OF AIR, EIGHTHS
- OFF-BEAT STABS BAR, KICK AND CRASH WITH THEM
- SIXTEENTH PAIRS ON EVERY BEAT
- A BAR OF DYAD TREMOLO, THEN THE CHORD HELD
- ALL-LANE SIXTEENTH CELL, KICK AND OPEN HAT QUARTERS
- EIGHTHS TO BEAT THREE, THEN SILENCE
- THREE EVEN STRUMS FALLING

**Your own "inspired by" notes.** The options window (MORE OPTIONS, the TYPE and SOLO browsers) shows "Inspired by: ..." under an option's description when your own file names it. The file lives only on your computer: Documents/Paragon PR7-S/Inspired By.txt, one line per style, `STYLE NAME | what inspired it`, lines starting with # ignored. Edit it in any text editor; the studio reads it again when it changes. Without the file nothing is shown. It is never part of the studio or its releases.

## 0.215.0

Sixteen new section types for ARCHITECT from your 67 songs (shapes only, our names, all 4/4). Each type has two guitar parts, its own bass part (then ROOTS HELD and LOCKED WITH THE KICK), the keys' SILENT and HELD PADS, and two drum parts.

Pre-chorus:
- **WHOLE-NOTE LINE FALLING, FOUR ON THE FLOOR:** the key's chord held while the bass falls a half step a bar under it, the kick on every quarter, no snare.

Post-chorus / interlude:
- **LOW PEDAL EVERY THIRD SIXTEENTH, CHROMATIC PAIRS ABOVE:** the low root on a 3+3+2 grid, chromatic pairs an octave up between, the ride's bell on the eighths.

Bridge (twelve):
- **THREE-BAR DOTTED CYCLE UNDER A HIGH PEDAL:** a high pedal over a three-bar cycle of the bass, with kick and crash every six sixteenths.
- **HELD THIRDS CLUSTER, KICK AND HATS BUILD:** the minor and major third rung together for bars, the snare from halfway.
- **SNARE ON TWO AND THREE, BASS ON ONE AND FOUR.**
- **DOTTED CRASHES, CRASHES ON THE ANDS, A SNARE ROLL BAR.**
- **HATS ALONE, BASS PUSHES ON FOUR, TOM BUILD.**
- **BASS, HATS AND TOMS, THEN THE GUITAR AND FLOOR TOM.**
- **HIGH DYAD EIGHTHS OVER SOFT TOM-AND-SNARE EIGHTHS.**
- **BROKEN FOUR-BAR BEAT UNDER STEADY EIGHTHS.**
- **WHOLE-BAR CHORDS IN THE FLAT KEY, CHROMATIC SLIDE BACK.**
- **BASS NEIGHBOUR SIXTEENTHS UNDER LATE DYADS.**
- **QUARTER STABS OVER A HELD BASS, KICK 1, 2-A, 3, 3-AND.**
- **RISING FIFTHS ON 1, 1-A, 2-AND, BAND OUT.**

Breakdown (two):
- **UNISON CHROMATIC LINE, A BAR OF ROOT TREMOLO.**
- **ONE HIT ON ONE-AND, EVERY OTHER BAR:** one chord, then silence and a silent bar, a walk up to the root to end.

## 0.214.0

Ten new chorus types for ARCHITECT, from your 67 songs (shapes only, our names, all 4/4). Each type has two guitar parts, its own bass part (then ROOTS HELD and LOCKED WITH THE KICK), the keys' SILENT and HELD PADS, and two drum parts.

- **SIX-HIT CHORD BAR OVER THE ROOTS:** wide chords and the bass on 1, 2, its and, the and of 3, 4 and its and.
- **SIXTEENTH OCTAVES ON THE FLAT SEVEN OVER A ROOT RIFF:** the key's flat seventh, then its sixth, in octaves, over a root riff and a four-kick burst.
- **OCTAVES CLIMB A STEP A BAR:** octaves and the bass climbing the key's scale a step a bar, with the kick on every eighth.
- **HALF-STEP SHOVE ON FOUR-AND:** every second bar's last eighth shoved a half step up and held.
- **CHORDS ON ONE, THREE, FOUR, FOUR-AND:** high chords over a half-time kit, with the bass coming in after them.
- **AND-OF-ONE UNISON PUSHES:** the guitar and the kick together, with nothing on 1.
- **UNISON PUSH RIFF, PAIRED-SNARE BAR EVERY FOURTH:** a push riff, every fourth bar busier.
- **TWO HITS, THEN AIR:** power chords on 1 and 2, the back half empty.
- **HALF-STEP POWER CHORDS EACH HALF BAR, BASS ROOT-FIFTH-OCTAVE-FIFTH.**
- **UNISON HITS, THE KICK ITS OWN WAY:** seven syncopated hits, with the kick on a pattern of its own.

## 0.213.0

Fifteen new verse types for ARCHITECT, from the 67 songs you uploaded on 23 November. The songs were read for their shapes only: rhythms, which chord tones, how the lanes lock together. Nothing was copied and the names are ours. Each type has two guitar parts, its own bass part (then ROOTS HELD and LOCKED WITH THE KICK), the keys' SILENT and HELD PADS, and two drum parts. Everything is in 4/4.

- **ROOT PAIRS IN THREES, TOP NOTE TURNS:** sixteenth pairs on the low root in threes, the top of the last pair turning bar by bar.
- **ROOT AND FLAT-SEVEN DYAD GROOVE:** the low root with the flat seventh over it on a busy sixteenth groove, the sixth every other two bars.
- **TWO POWER CHORDS TRADED ACROSS THE BAR:** two chords traded on 1, 2, its and, the a of 2, 3 and its and.
- **OFF-BEAT DYADS, SCRATCHES IN THE HOLES:** dyads off the beat, and a second guitar's muted scratches only where they rest.
- **THE DOWNBEAT LEFT OUT, BAR BY BAR:** one bar comes in on 2, the next on the and of 1.
- **TWO EIGHTHS AND A REST, A LINE IN THE GAPS:** a clean answer in the gaps.
- **CHORD, THEN A SIXTEENTH RUN TO THE BAR LINE:** a pentatonic run, with the bass doubling it.
- **SIX ON, TWO OFF:** a riff, its first two bars again, then two empty bars while the drums play on.
- **SEVEN-EIGHTH CYCLE OVER FOUR-FOUR:** a loop and groove seven eighths long running across the bars. The bars stay 4/4 and the loop lines up again every seven bars.
- **OCTAVE GUITAR DOUBLES THE WALKING BASS RIFF:** a four-bar walking eighth line.
- **SHORT, SHORT, LONG UNISON, EIGHTHS TO END:** hits on 1, the and of 2, the and of 3 and 4, with every eighth bar in straight eighths.
- **LINE BAR, CHORDS FROM ONE-AND:** a single-note bar, then chords from the and of 1.
- **BASS ALONE, A HALF-STEP TOUCH, QUARTER HATS:** the guitars out, a chromatic guitar line from halfway as an option.
- **PEDAL TRIAD WITH CLIMBING INNER VOICES:** the keys hold the key's root, with two voices over it climbing and falling back.
- **UNISON LOW SIXTEENTHS OVER A TOM GROOVE:** a three-bar tom groove with no cymbals.

## 0.212.0

ARCHITECT finds a block's chords again when CYCLE is on. The owner's VERSE block showed "The chord track has no chords" while its chords sat on the chord track.

- **Why:** with CHORDS FROM: CHORD TRACK, ARCHITECT read only the chords inside the cycle while CYCLE was on, then kept those inside the block. A block outside the cycle was left with nothing.
- **Now** a SECTIONS block reads every chord on the chord track, whatever the cycle. Without a block chosen, the cycle still picks the chords as before.

## 0.211.0

GROOVE FOLDERS now says where ARCHITECT's drum grooves come from. The owner's page listed only the MediaBay's Ghosthack folder, not their Toontrack folders.

- **A line under the title says where the grooves come from.** ARCHITECT reads PR7-D's groove library first: the folders linked on PR7-D's GROOVES tab, as PR7-D listed them. It uses the MediaBay's drum MIDI only when PR7-D gives it no grooves. The line names the source and the count. When PR7-D gives none, it says why: PR7-D's list wasn't found (with the path it looked in), no folders are linked, the folders haven't been scanned yet, or every groove was left out (and for what).
- **The page refreshes once PR7-D's library has loaded.** PR7-D's list is read in the background. A page opened before it finished showed the MediaBay's folders and kept showing them.
- **ADD A GROOVE FOLDER...** adds a folder of MIDI grooves to the MediaBay and scans it. ARCHITECT uses the MediaBay when PR7-D has no grooves.

## 0.210.0

ARCHITECT's drums lane, after your report: it kept pulling beats that weren't from your favourites and weren't the song's part ("Variation 1", "Variation 2" instead of verse or chorus grooves).

- **Only grooves for the song's part.** When your Toontrack packs had fewer than 100 grooves for the part (a verse, say), the list was topped up with Toontrack grooves that name no part at all, which is where "Variation 1, Variation 2..." came from. Now every groove in the list names the part in its folders or its name. A part with few grooves gets a shorter list, never other grooves. A part no groove names at all (a solo, say) still borrows the nearest part's grooves (the chorus's), as before.
- **Part names read as whole words.** "Reverse" or "Universe" counted as a verse, "Introspective" as an intro, "Hooked" as a chorus and "Consolation" as a solo. Now only the word itself counts ("Verse 2", "Verse2", "CHORUS_A" still do).
- **ROLL stays in your favourite folders.** With favourite folders set (HUB > GROOVE FOLDERS), ROLL goes round only your favourites, each once before any comes back. The rest of the list (the other Toontrack grooves and other packs) is still there to pick by hand from the drums lane's menu and the options browser. AUTOMATIC already took a favourite.
- The groove names in the menus are as before, so the grooves you've starred keep their stars.

## 0.209.0

The chord roll keys stand out (you asked).

- **ROLL CHORDS** in ARCHITECT and **ROLL** in the section editor now show a die beside their name, both drawn in the family's red, pink and orange, so they read at a glance among the plain keys. Disabled (ARCHITECT reading the chord track with no block chosen), they're drawn faint.

## 0.208.0

CHORD ROLL: a section's chords drawn anew in its key, as often as you like, leaning toward the chords that usually go together; and one way to add chords in ARCHITECT and the rest of the studio.

- **ROLL CHORDS** on ARCHITECT's chord line (left of the chord names). With a SECTIONS block chosen (say a SOLO in D# minor), each press writes new chords for that block onto the chord track: the lanes you built there are written again over them in the same styles (their settings kept), linked copies of the block change with it, and one Undo takes it all back. ARCHITECT then reads its chords from the chord track. Without a block, it swaps the progression's chords for new ones and keeps its rhythm. Pressing it again never gives the same chords twice in a row.
- **How the chords are chosen** (our design): chord by chord. The first chord is drawn by how often our progressions (the progression library and the popular progressions the chord pads show) open on it: the tonic most often, but well under 70 % of the time, and any chord of the key can open. Each next chord is drawn by the chord before it: how often those progressions go from that chord to this one (a minor key's minor v and major V apart), with a little room for every move so nothing is ruled out, and never the same chord twice in a row. A round's last chord leans toward one that leads back to its first, and toward the next section's first chord when it has one. Only chords of the key.
- **The section's feel weights it**: a verse stays near home, a pre-chorus leaves the tonic and leans toward V, a chorus lifts toward VI, III, VII and IV, a bridge seldom opens on the tonic, a breakdown sits on the tonic with longer chords more often, an outro comes home at the end, a solo makes a loop that comes round to its first chord.
- **The rhythm**: one chord a bar in rounds of four bars repeated through the section, now and then two-bar chords in long sections, and in bridges and solos sometimes a new round of four. When the block already has two or more chords filling it, their lengths are kept and only the chords change (CLEAR CHORDS first for a fresh rhythm).
- **ROLL** in the block editor (right-click a block), beside + CHORD: the same roll.
- **POPULAR IN THE KEY** at the top of ARCHITECT's PROGRESSION menu: the popular progressions the chord pads and progression window show, with the same names (those all in the key). Choosing one plays the library's progression with those chords when there is one, else puts its chords in turn over the progression's.

## 0.207.0

Solos, round six: twenty new solo styles from your new songs' solos (read for their shapes only: how the phrases sit, their rhythm, register, note choice and techniques; never a solo note for note; the names are ours). Each writes the whole solo its own way, so the styles you already have play exactly as before.

From melodic metal solos:
- **HOLD, PEDAL, TWIN, STORM**: four-bar blocks, one idea each: two long notes then a picked pedal with a neighbour above, the same long notes then the chords' triads in triplets, a slow falling melody with a second guitar a third above, and a storm of three-note cells and a scale climb to a held note.
- **PANELS OVER THE CHUG**: short panels in turn over a low chug: a chug figure and a two-octave leap, a minor triad looped fast, two held notes, a line two octaves down, a pedal-and-neighbour cell, a half-step trill, one high stab on the flat seven.
- **SEQUENCE SOLO, THEN TWIN ARPEGGIOS**: two calls, four-note scale sequences climbing with a hold on beat three each bar, a minor-third trill, a falling run, a high minor sixth; then two guitars a third apart picking each chord's triad.
- The first two end, on every other take, with **power chords falling a half step each sixteenth into the low tonic** (a new ending).

From grunge solos with a wah and slow bends:
- **TRILL, THEN HOLD**: in on a fast trill, then one phrase a bar, a few pickup notes into a long held note, whole-step bends, an octave lower before the last phrase.
- **WAH WAVES**: three bursts of falling zigzag cells, each landing on a held note, lighter triplet lines between, down to the low root at the end.
- **MAJOR RUB OVER A MINOR RIFF**: the key's major pentatonic over a minor riff, a calm first half, one build, two long notes bent up slowly.
- **OCTAVE LEAPS & CRIES**: big register leaps, a note bent into the root again and again, falling octave pairs dipped with the bar, the last note bent up a fourth and back.
- **LATE CALLS, BENT HOME**: three short calls coming in late in the bar, then one long build; most held notes start a slow bend into a chord tone.
- **CELLS UP, SHAKE THE TOP**: four-note cells each played three or four times and moved up, two octaves; held notes shaken very wide.

From alternative rock solos, electric and unplugged:
- **STOP-TIME DOUBLE STOPS**: a screaming octave tremolo, then held double stops one every other bar where the band stops.
- **PICKUP INTO CHORD STABS, RUNS TO LAND**: sixteenth pickups into held four-note seventh chords, then scale runs each landing a step higher, ending on the second.
- **BLUES CURLS UNDER THE TONIC**: low, in the octave under the tonic, small half-step curls, many notes off the beat.
- **PICKUP-QUARTER BREAK, LONG RING**: one cell (three sixteenths into a quarter) again and again with new notes, then a top note rung for the last quarter.
- **UNPLUGGED PENTATONIC STREAM**: a quiet continuous line with no real rests, rising and falling every four bars, small bends on the fourth only.
- **TRIPLET HAMMER, THEN FALLING TUNE**: one note hammered in triplets across the bar lines, then a falling major pentatonic tune.

From sparse grunge solos that play the tune:
- **THE TUNE AN OCTAVE DOWN**: a low singable tune in two-bar units played as exact copies, ornaments only on its long notes.
- **THE RIFF ON A WARPED BAR**: three notes high up, a four-bar cycle played the same to the end, the whammy bar shimmering most notes.
- **SUNG TWICE, TURNED**: a small tune of pickups and repeated notes with half-step turns, played twice, doubled an octave down by the lane's second guitar.
- **SEESAW AND RING**: quarter notes seesawing between the low root and a note up high, busiest first and dying away, a chord rung at the end.
- **FOUR BENDS AND OUT**: few phrases each ending on a long note, slides in from below, and out on power chords in sixteenths (a new ending).

Also:
- **BY STYLE with the metalcore guitar** now picks ROLLING SEQUENCES (the first take, as before) or one of the three melodic metal styles above, by the take.
- **New whammy and bend moves** written as pitch bend: a slow narrow shimmer, a wide fast shake, and a bend let back down onto its note.
- The options window files the new styles under BENDS, MELODIC, FAST RUNS & CELLS, TREMOLO & TRILLS, WHAMMY & SQUEALS and OTHER.

Where I had to come close rather than exact: the files' 32nds are written as sixteenths or sixteenth triplets (your shortest note), the octave scream's bend is written in steps when it's picked in sixteenths, and THE RIFF ON A WARPED BAR uses its own riff cell (the solo can't see the guitar lane's riff). I can't listen here: these are checked by numbers, not by ear.

## 0.206.0

Two fixes from your reports.

**1. ARCHITECT no longer brings in another song's lanes.** You closed a song, started a new one from your clean template, opened ARCHITECT, and the lanes and riff from the previous song were still there. That was because ARCHITECT kept its settings in the studio's own settings file (shared by every song), and its window, kept open in the background since 0.176.0, also remembered what it had worked out.

- **ARCHITECT now belongs to the song.** Everything you set in it (each lane's style, ON, LOCK, BUSY, OCTAVE, the bar locks, the key, the progression, SYNC, the section and its type, and your pasted riff with whether the guitar plays it and whether the chords come from it) is saved inside the .pr7s file.
- **A new song starts ARCHITECT clean.** Opening another song brings that song's own ARCHITECT back; a template carries its ARCHITECT settings, so a new song from it starts from them.
- **The kept window starts over** when the song changes: the old song's hearing stops, the options window closes, ideas taken from IDEAS, chords you swapped, bars chosen and tracks picked by hand are forgotten, and it aims at the new song's first SECTIONS block not built yet. (Your MIXER, IDEAS tab choice and the Hub's ARCHITECT TRACKS are preferences and stay.)
- **Old songs** have no ARCHITECT settings saved in them, so they open with ARCHITECT clean once. The old shared setting isn't read any more (it's left in the settings file, unused).
- **Changing something in ARCHITECT now marks the song unsaved** (SAVE lights up), because it's part of the song. It isn't an undo step. Just opening ARCHITECT doesn't mark it.
- Swapped chords and chords chosen by hand on the lanes are still not saved (they're forgotten with the song, as before).

**2. ARCHITECT's volumes.** The level bar on each lane showed the wrong thing: a lane with no track of its own showed (and moved!) the fader of whatever track was selected, which is why your CHORDS lane read BASS's 0 dB. And your template's tracks (BASS, RHYTHM GUITAR LEFT/RIGHT, LEAD GUITAR, CLEAN GUITAR, DRUMS) were all at 0 dB, and tracks ARCHITECT finds keep their own fader, so the Hub's levels never reached them. As you put it, ARCHITECT's volume is for hearing the ideas in ARCHITECT; once the music is in the song, the mixer is its volume. So now:

- **The lane bar is the lane's ARCHITECT level**, the same number as ARCHITECT TRACKS in the Hub (change one, the other follows). It never reads or moves a track's fader.
- **HEAR plays each lane at its ARCHITECT level.** The tracks it plays through get that level only while hearing; your mixer faders stay exactly as they are. Pan, effects, mute and the mixer's solo are still the track's own (as in 0.76.0). Moving a lane's bar while HEAR plays is heard at once. It's a setting, not an undo step.
- **BUILD, USE ALL and IDEAS' USE IT:** a track ARCHITECT makes starts at the lane's level (as since 0.201.0), and now so does a track it finds that is still empty (your template's), the first time it writes onto it, in the same undo step as the music. So right after BUILD it sounds the way it did in HEAR. A track that already has music keeps its fader.
- Changing a section's type that switches on a new lane does the same for that lane's empty track.

I can't listen here: the levels are checked by numbers, not by ear.

## 0.205.0

The guitar tones now change from section to section (the second step of your PR7-G idea). When ARCHITECT builds a LEAD, CLEAN GUITAR or ACOUSTIC GUITAR lane and puts PR7-G on its track (0.204.0), it also writes **PR7-G's effects as automation, block by block of the SECTIONS row**: a little less echo and room in the verse, the tone as chosen in the chorus, more space in the bridge, a dry and tight breakdown.

- **What moves:** five of PR7-G's knobs: the modulation's mix, the delay's mix and feedback, the reverb's mix and size. Nothing else (your amp, cab, drive, EQ and the effects' types stay as they are).
- **How much (our own table, set on paper):** the chorus plays the tone exactly as chosen. Against that:
  - **Verse:** drier (delay mix 60%, reverb mix 70%, modulation 80%, a little less feedback and a slightly smaller room), so the vocal has room.
  - **Pre-Chorus:** just a touch drier than the chorus (90%), building towards it.
  - **Bridge:** wetter (reverb mix +30%, delay +25%, modulation +20%, a bigger room).
  - **Breakdown:** dry and tight (delay mix 40%, reverb mix 50%, a smaller room).
  - **Solo:** a bit more echo (+15%) and a closer room (reverb 90%).
  - **Intro:** open (reverb +40%, delay +30%, a bigger room).
  - **Interlude, Post-Chorus and Instrumental:** a little wetter (+10 to +20%).
  - **Outro, Ending, Tag and Coda:** the tails ring out (reverb +50%, delay +30%, more feedback, the biggest room).
  - Every value stays inside PR7-G's own range (the delay's feedback never past its 95%).
- **What it starts from:** the tone ARCHITECT put on (one of ours, by its name in PR7-G); with one of your own rigs, PR7-G's knobs as they are now. A tone that doesn't use an effect (SOARING LEAD has no modulation) gets no lane for it.
- **The lanes are hidden** (five lanes under every guitar track would bury the arrangement). To see them: open the track's automation, or use the lane menu's **Show All Used**. You can edit them as any automation; the track's R (read) is switched on.
- **Building again or changing the row:** right-click the lane in ARCHITECT: **Write the Tone's Section Changes (PR7-G)** writes them again over the whole SECTIONS row on each of the lane's tracks (what was inside the row is replaced; points of yours after the row's end are kept). The status line says how many sections were written, or why not (no PR7-G, no SECTIONS blocks).
- **The switch:** Hub > ARCHITECT TRACKS, under the rows: **TONES CHANGE WITH THE SECTIONS** (on to start). Off: BUILD writes no automation (the tone still goes on).
- One undo step takes BUILD's section changes away (the PR7-G insert itself is its own step, as in 0.204.0).
- I can't listen to it here: the table is a starting point for your ears.

## 0.204.0

Lead, clean and acoustic guitar parts now come with effects (you asked: "we would never just have a plain clean guitar, there'd always be some modulation, delays, reverb, same with leads"). When ARCHITECT builds a LEAD, CLEAN GUITAR or ACOUSTIC GUITAR lane onto a track, it puts **Paragon PR7-G** (the family's guitar processor) on that track's effect slots with a tone that suits the part.

- **The tone is chosen from the part's style.** A shred solo gets a short, tight echo and a small plate so fast runs stay clear; a bluesy solo a slapback echo and a spring; a slow, singing melody sustain, a slow chorus, long echoes and a big space; a twin-guitar solo an echo bouncing left and right. A clean arpeggio gets a stereo chorus, a dotted echo and a hall; a clean pedal or hook part a throbbing tremolo and a spring; clean swells long tape echoes and a huge space. The acoustic gets a small room (or a doubled, wide sound for big strums, or a hall and a soft echo for picked parts), and its amp and cab are switched off: an acoustic shouldn't go through a guitar amp.
- **Our tones (11):** SOARING LEAD (the lead's usual one), SHRED LEAD, BLUES LEAD, AMBIENT LEAD, TWIN LEAD; CLEAN SHIMMER (the clean guitar's usual one), CLEAN PULSE, CLEAN SWELL; ACOUSTIC ROOM (the acoustic's usual one), ACOUSTIC WIDE, ACOUSTIC AIR. They're our own designs, set on paper from what each effect does: I can't listen to them here, so they're starting points for your ears.
- **Your amp stays yours.** A tone only sets PR7-G's compressor, modulation, delay and reverb (and turns its other effect blocks off so you know what you're hearing). Your amp model, cab IR, drive, EQ and levels aren't touched. The rig name in PR7-G reads the tone's name.
- **Choose per lane:** Hub > ARCHITECT TRACKS has a **TONE** box on the LEAD, CLEAN GUITAR and ACOUSTIC GUITAR rows: AUTOMATIC (BY STYLE), OFF (nothing is added), one of our tones, or one of **your own PR7-G rigs** (every rig you've saved in PR7-G is listed under MY RIGS). A rig sets everything it holds, its amp and cab too unless it was saved to keep the current ones.
- **Your own PR7-G is left alone:** if the track already has PR7-G on it, BUILD doesn't change it. To put the tone on anyway, right-click the lane in ARCHITECT: **Put the Suggested Tone on Its Track (PR7-G)**.
- After BUILD the status line says what went on ("LEAD: SHRED LEAD ON PR7-G").
- **PR7-G now ships beside the studio**, as PR7-K and PR7-D do (the Backline). If it isn't there and hasn't been scanned in PLUGINS, nothing is added.
- **Next step (a later release):** the effects changing from section to section (more echo in the chorus, less in the verse) by automation.

## 0.203.0

Every open bar on the drums lane gets its own fill (you asked: "make each open bar get its own fill"). In 0.202.0 every bar you left unlocked played the same fill.

- **ROLL** (and GENERATE) on drums with bars locked now gives each open bar a fill of its own, picked at random. A bar never gets the fill it just had. When there are three fills or more to choose from, it never gets the same fill as the open bar before it either. With bars 1-3 and 5-7 locked, bar 4 and bar 8 end on two different fills. The status line names each bar's fill.
- **Choosing a fill by hand** (the drums' FILLS options): choose the open bars you want first (drag across them), and the fill goes into those bars only. With no bar chosen, it goes into every open bar, as before. The options window's title says which: "FOR THE OPEN BARS CHOSEN", or "FOR THE BARS NOT LOCKED".
- **On the lane:** each open bar's fill is written at the foot of the bar ("FILL: ..."), when there's room.
- Songs and saved ARCHITECT settings from 0.202.0 open as they were (their one fill plays in every open bar until you roll or choose again).

## 0.202.0

BAR LOCKS in ARCHITECT: keep the bars of a lane you like, and roll only the rest (you asked: "lock bars 1-3 and 5-7, hit roll and get better fills for the end of each four bars").

- **Choosing bars:** in a lane's notes, drag sideways across the bars you want (they light up). Hold Shift or Ctrl while you drag, or Shift/Ctrl-click a bar, to add more bars to the ones already chosen. A plain click lets the chosen bars go (with nothing chosen, a click still plays or stops, as before). Dragging up or down still takes the lane out as a MIDI file.
- **Locking them:** press the lane's new **LOCK BARS** key (beside ROLL), or right-click the lane: Lock the Chosen Bars, Unlock the Chosen Bars, Unlock All Bars. Locked bars are shaded, with a red line over them and LOCKED written in them. With nothing chosen, the key reads **UNLOCK ALL** and lets every bar go.
- **What stays:** a locked bar keeps exactly the notes it had when you locked it (what you were hearing, keyswitches included). ROLL, GENERATE, a new style or approach, BUSY, the section type: they all rewrite only the bars not locked. A note from an unlocked bar never rings into a locked one (it's cut where the locked bar starts), and a locked note stops where its locked bars end.
- **The whole-lane LOCK** works as before: the whole lane stays as it is through GENERATE.
- **Drums with bars locked, ROLL gives you fills:** each ROLL puts a different fill into every bar that isn't locked (bars 4 and 8 in your example). The bar after a fill (bar 5) gets a crash and a kick on its first beat if it hasn't one, so the fill lands. To roll the groove itself instead, right-click the lane: Roll the Groove (No Fill).
- **The FILLS list:** open the drums' options (the style key's MORE OPTIONS, or right-click > Choose a Fill for the Bars Not Locked...). With bars locked it opens on a **FILLS** group: one-bar fills from your library's fill files (your favourite folders first), the beat maker's four kinds (snare roll, round the toms, snare and toms in turn, snare then the toms) over one beat and over two, and your learned drummer's fills when a drummer is chosen. Each one plays at once when highlighted (Up / Down to go through them), with your locked bars around it; USE IT keeps it. Choosing a groove or a style again takes the fill away.
- **Everywhere:** HEAR, USE ALL, BUILD, Use Only This Layer and dragging a lane out all use the lane with its locked bars. SYNC followers follow the leader as it plays, locked bars included.
- **Saved:** the locks and the kept notes are saved with ARCHITECT's settings, so they're still there when you close and open its window, or open the studio again. A section built into a SECTIONS block keeps them in its recipe.
- **When locks are let go (our choices):** a locked bar past the end of the section (a shorter LENGTH or block) is let go. When the chords change under a pitched lane (another progression, key, block or a changed chord), its locked bars are let go, since their notes were written for the old chords; the drums' locked bars stay. When a built block's chords change and its lanes are written again, the same rule: the drums keep their locked bars, the pitched lanes are written fresh.

Also: Hub > ARCHITECT TRACKS fits at the Hub's usual size now (the lower lanes and the reset key had run off the bottom of the panel): the rows are a little tighter and scroll when the panel is short.

## 0.201.0

ARCHITECT now loads each new track at your levels.

- **Your levels by default:** a track ARCHITECT makes for a lane starts with its fader at the level you set. The lanes start at your numbers: CHORDS -11.5 dB, MELODY -9.5 dB, BASS -5.5 dB, and GUITAR, LEAD, CLEAN GUITAR, ACOUSTIC GUITAR and DRUMS at 0.0 dB.
- **Every way ARCHITECT makes a track:** BUILD, USE ALL, using one lane, the TRACK menu's "Make the track now", a section type that switches on a lane with no track yet, and IDEAS' USE IT when it makes a new track. HEAR never makes a track (it plays on the lane's track, or the selected one), so it isn't affected.
- **Your own mix is left alone:** a track ARCHITECT finds by name (your "Bass", "Guitar L"...) keeps its fader where you put it. The levels are only for tracks ARCHITECT makes itself. This was our choice, so a BUILD never moves faders you've already mixed.
- **Changing them:** Hub > ARCHITECT TRACKS has a LEVEL bar on each lane's row. Drag it (half-dB steps), double-click to type a value ("-8", "-6 dB"), or Ctrl-click for the usual level. The levels are saved with the rest of the ARCHITECT TRACKS settings.
- **Resetting:** the page's reset key is now ALL BACK TO THE USUAL NAMES AND LEVELS. It puts the names back and the levels back to the numbers above.

Next: locking bars in a lane, so ROLL changes only some bars of a part (the bar-lock idea).

## 0.200.0

EXPORT writes FLAC and MP3 now, not only WAV (you asked: a 6-minute WAV was over a 30 MB upload limit). The export page has a **FILE TYPE** box, and each type shows its own options, laid out after the reference DAW's Export Audio Mixdown file formats.

**WAVE (.wav):** as before: 16-bit, 24-bit or 32-bit float, nothing taken away. The biggest files (a 6-minute stereo mix at 24-bit / 48 kHz is about 100 MB).

**FLAC (.flac):** lossless: the file plays back exactly what a WAV of the same bit depth holds, sample for sample, but usually about half the size (it depends on the music: a dense metal mix shrinks less than a quiet one).
- **BITS:** 24-bit (for mastering) or 16-bit (CD quality). FLAC holds whole numbers only, so there's no 32-bit float: asked for, it writes 24-bit.
- **COMPRESSION:** 0 (the fastest) to 8 (the smallest). Since FLAC is lossless the sound is the same at every level; a higher one only takes a little longer and makes the file a few percent smaller. 5 is the usual.
- **SAMPLE RATE:** as for WAV.

**MP3 (.mp3):** small files for sending and listening, made by the LAME encoder, now built into the studio.
- **BIT RATE:** 8 to 320 kbps (constant). Higher sounds better and makes a bigger file. **To send a mix, use 320 kbps:** a 6-minute song is about 14 MB. 192 or 256 kbps are good and smaller; 128 kbps is fine for a rough listen; 64 and under are for speech and demos.
- **SAMPLE RATE:** 8 kHz to 48 kHz, or as the export (if MP3 can hold it). The mix is rendered at the interface's rate and the encoder converts it.
- **HIGH-QUALITY MODE:** the encoder takes a slower, more careful pass, and picks the sample rate itself for the bit rate (so the sample rate box goes grey, as the reference's does). On by default.
- **INSERT AN ID3 TAG:** the song's name and more written into the file, so players and phones show them: TITLE (the song's name to start with), ARTIST, ALBUM, YEAR, GENRE (the standard list, or type your own), TRACK and COMMENT. Written both ways players read them (ID3 version 2 at the start, version 1 at the end).
- Every MP3 also carries the encoder's information frame, so players show the right length and can play it without a gap at the start.

**For all three:** MONO still makes one channel (left and right averaged), and channel exports (stems, a file each) and cycle-marker exports use the chosen type and its extension. Your choices are kept for next time, except the MP3 title (it starts as the song's name) and the track number. The file chooser names the file with the right extension.

**Credit:** MP3 encoding by LAME 3.100 (lame.sourceforge.io, LGPL v2 or later), compiled into the studio from its own source (the MP3 patents have expired). FLAC by the encoder that comes with JUCE.

## 0.199.0

The last release of round seven, from the owner's 70 song files (read for their shapes only; the names and descriptions are ours): ten new transitions, ten more drum options shared under every section type, a keys part shared the same way, and a new guitar option for DRONING. All in 4/4.

**Transitions** (INTO THE NEXT on a block; each keeps to the block's last two bars; when the ACOUSTIC GUITAR lane is on it strums with the band's hits):
- **CHORD TIED OVER THE BAR LINE:** the next section's first chord struck on the last eighth and held over the bar line, so the next section starts on a rest.
- **RING THE BAR, THEN SILENCE:** the bar before last one chord struck (a crash with it) and rung the whole bar, then a silent bar.
- **BAND HIT, EMPTY BAR:** the bar before last a short hit on its one (the snare with the kick), then nothing until the next section.
- **SILENT BAR, HALF-BAR STRUM PICKUP:** a silent bar, then half a bar of silence and a two-beat strum in eighths into the next (the guitar's power chords with it, the bass and keys held from beat 3, the kick and snare picking up).
- **STOP AFTER TWO BEATS:** the last bar played to beat 2, a hit there, then two beats of silence.
- **HATS ALONE BREAK:** the last two bars only the closed hats on the eighths, a china on the first one and two splashes, a snare pickup in sixteenths on the very last beat.
- **DRUMS ALONE, BLAST, THEN THREE CHORDS:** the bar before last the drums alone, the kick and the snare taking turns on every sixteenth; then the whole band with the kit on 1, 3 and 4.
- **CHROMATIC POWER-CHORD FALL:** the last bar power chords falling a half step every sixteenth from an octave over the next chord's root down to it (the bass with them), toms falling under them.
- **PUSHED STRUM STUTTER:** the last bar a stuttered push (1, the a of 1, 2, the e of 2, the e and the and of 3), then sixteenths on beat 4 already on the next chord; the acoustic strums the stutter (low strings in the middle), every lane plays it.
- **OFF-EIGHTH KICKS INTO A STOP:** the last bar the band and the kick on the off eighths (1-and, 2-and, 3-and), one hit with a crash on 4, then silence.

**Drum options shared under every named section type** (after each type's own):
- **KICK AND HATS, BACKBEAT MOSTLY GONE:** open hats on the quarters, the kick on the guitar's accents, the snare only on 3 of every second bar and on all four beats of every fourth.
- **SNARE QUARTERS, KICK ON THE LAST TWO ANDS:** the snare on every beat, the kick only on 3-and and 4-and, a crash on every quarter.
- **KICK A SIXTEENTH BEFORE EACH SNARE:** the snare on every beat (the section's first left to the crash), the kick on the sixteenth before each, a crash on every bar's one.
- **CYMBAL STABS WITH THE HIGH STABS:** a crash on 2-and and a china on 4-and where a guitar would stab high, closed hats on the other eighths.
- **DANCE-PUNK BEAT:** the kick on every beat, the snare on every off eighth, a crash on every quarter; the section's last bar snare sixteenths alone.
- Five of the plan's shapes were already written as other types' own options, so they're shared as they are under their existing names rather than as copies under new ones: the plan's "kick burst on one, china on four" is **KICK BURST, CRASH QUARTERS, CHINA ON FOUR**; "kick and snare together on two and four" is **KICK, SNARE AND OPEN HAT TOGETHER ON TWO AND FOUR**; "kick eighths, open hats, no snare" is **KICK AND OPEN HATS ON EVERY EIGHTH, NO SNARE**; "backbeat with a sixteenth pickup" is **SNARE PICKUP INTO TWO AND FOUR, PEDAL KICK**; "tom pulse, clap on three" is **KICK AND TOM, SNARE AND CLAP ON THREE**.

**Keys, shared:** the plan's "plucked octave ostinato" was already a verse type's own part, so it's shared as **PLUCKED OSTINATO IN OCTAVES**, playing the same notes under any type.

**Guitar, DRONING:** **PUSHED WHOLE-BAR CHORDS**, the last of DRONING's guitar options: each bar's chord struck an eighth early, on the and of four before its bar line (the first on the section's one), and rung across the whole bar; the droning bass doubles it as it doubles the others.

**Our guesses:** which chord the pickups and pushes land on (the stutter's sixteenths and the fall go to the next section's chord, the strum pickup stays on the block's own); the toms under the fall, the hats break's splashes and the blast's crash are ours; the guitar's accents stand in for "the riff" the kick follows (with no guitar, a fixed figure); the DRONING version's full chord adds the third over the octave, and the bass's late entry the songs had isn't written (it doubles the strikes). Nothing saved moves: the new transitions and options are appended at the ends of their lists.

That finishes round seven.

## 0.198.0

**Seven more intro types and five more outro types**, from the owner's 70 song files (round seven, read for their shapes only; the names and descriptions are ours). Ten are led by the ACOUSTIC GUITAR lane, two are electric. All in 4/4. The intros are in an intro block's TYPE menu after TWO ROOTS AND A RUNG CHORD (before DRONING and OPEN CHORDS); the outros in an outro, ending, tag or coda block's after TWO ROOTS AND A RUNG CHORD (before DRONING and STABS).

**Intros, acoustic-led** (choosing one switches the ACOUSTIC GUITAR lane on and writes it):
- **ACOUSTIC ALONE, SHAKER AND HATS JOIN:** the verse's acoustic part alone (the fingerpicking or a soft strum with flicks); from halfway closed hats and a shaker on the eighths, a kick on the first bar of every four, the bass's root on 1; a soft snare on 3 near the end and strings swelling in over the last two bars. The GUITAR lane is OUT first.
- **CHORUS CHORDS STRUMMED, THEN A TONIC LINK:** the chords strummed in fifth stacks that grow inside the bar (or with a second acoustic's high seesaw), the band out but a shaker or a light kit, then the last two bars the key's root and fifth in eighths alone into the next block. The GUITAR lane is OUT first (or plays the link).
- **STRUMMED TRIADS IN SIXES, ALONE:** close triads strummed in six-sixteenth cells, 6+6+4 across the bar, a chord a bar (the fourth bar two); no kit but a cymbal swell into the band or the ride's bell on each cell. The GUITAR lane is OUT first.
- **NYLON DOUBLES THE INTRO, THEN LEAVES:** a picked arpeggio in 3+3+2 under a fixed top on a clean electric, a nylon doubling it for the first half and then leaving it alone (or staying); the bass on the arpeggio's low changes, a swelled lead note every other bar, the ride's bell once the nylon leaves.
- **EMBELLISHED STRUM ALONE:** the two-bar one-chord strum with its flicks alone (or with a second acoustic climbing the chord slowly); the bass's whole notes and a side stick from halfway. The GUITAR lane is OUT first.

**Intros, electric:**
- **HIGH ONE-NOTE PULSE OVER A TRITONE BASS:** the key's note two octaves up in steady eighths, never moving, rocking a half step down and fading in the last bar; the bass holding the flat five with the root on 4-and, walking up at the end; the ride on the eighths with its bell late in beats 2 and 4, the kick on 1 and 4-and, no snare or hats, toms down in the last bar.
- **HELD TRIADS STEPPING DOWN, TAMBOURINE:** high triads with their octave held a bar, stepping down the key (the tonic and the step under in turn, then a half step and a third down), a choir with them; the kick on 1 and 3, the ride, a tambourine on every off-beat eighth, no snare; a low note held on 3 of the last bar into the next block.

**Outros, all acoustic-led:**
- **ROLLED LAST CHORD, FALLING TOP:** the fifth stacks strummed (or the arch picking) to the last bar, its chord rolled (the low strings, the middle a sixteenth later, the top three after), then three notes falling from its top on 2-and, 3-and and 4-and, a second acoustic holding a fifth stack. The GUITAR lane is OUT first.
- **STRUM OFF THE ONE TO THE END:** full chords strummed off the beat, each coming in on beat 3, the bass on the downbeat alone and changing on 3; a crash every four bars with a tom fill, the last chord held. The GUITAR lane is OUT first.
- **INTRO PICKING RETURNS, ONE CHORD HELD:** the intro's picked arpeggio back alone (the add-nine arpeggio or the two-bar nylon picking), ending on one chord held a bar; a side stick and a shaker, or the ride's bell. The GUITAR lane is OUT first.
- **DOTTED COUNTER-LINES OVER THE ARPEGGIO:** an acoustic arpeggio with a second acoustic's twin on the same rhythm; over it the GUITAR lane's counter-line on sixteenths 4 and 10, then 0, 6, 12 and 14, a scale step lower every note, a second guitar a third under it from halfway; the last chord held.
- **CHORD TO PEDAL, LAST CHORD HELD:** the chord strummed then the open tonic dropped in under it (or with a second acoustic's fills); the bass's root, a passing note, the key's low note, a walk up every other bar; a tambourine on 2 and 4 with a crash at each end. The GUITAR lane is OUT first.

Each type has its own guitar, bass, keys and drums options (the bass's last is still LOCKED WITH THE KICK), with the shared options after them; NYLON DOUBLES THE INTRO has lead options too. A second guitar's or second acoustic's part goes onto the lane's second track when it has two, as before.

**Our guesses:** where a part comes in (halfway, the last two bars) is scaled to the block; the songs that slowed at the end are written as a held or rolled last chord (the architect writes no tempo); the stepping triads follow the key, not the chord track (a second option follows the chords); the counter-line's starting note (the key's fifth, high) and the roll's split of low and middle strings are ours; the kits under the acoustic intros and outros are ours where the songs had none.

**Not checked here:** how it sounds. The tests check the shapes (which lanes play, where the hits fall, the acoustic lane switched on and written).

## 0.197.0

**Nine more bridge types and five more breakdown types**, from the owner's 70 song files (round seven, read for their shapes only; the names and descriptions are ours). Four are led by the ACOUSTIC GUITAR lane, ten are electric. All in 4/4. The bridges are in a bridge, middle 8 or break block's TYPE menu after RIDE AND BASS SIXTEENTHS UNDER A CLEAN ARPEGGIO (before CREEP, OPEN CHORDS and DRONING), and in an interlude's after the interlude's own; the breakdowns in a breakdown block's after HALF-STEP FALL OVER THE OPEN ROOT (before HEAVY CHUG and STACCATO CHUG).

**Bridges, acoustic-led** (choosing one switches the ACOUSTIC GUITAR lane on and writes it):
- **DOWN TO THE ACOUSTIC:** the band out and an acoustic alone (fingerpicking, or a soft strum with flicks); from halfway closed hats and a shaker on the eighths with a kick every fourth bar; the last bar one chord rung. The GUITAR lane is OUT first.
- **HIGH ARPEGGIO OVER A HELD STRUM:** the key's chord strummed once every four bars under a second acoustic's high picked figure (the key's note on 1 and 4-and, its fifth and ninth rocking between), then the tied bass-string strum alone; no kit but a crash on each strum (or a shaker later). The GUITAR lane can play the high figure on an electric.
- **PICKED UNISON ARPEGGIO, DRUMS OUT:** each chord's bass note held on 1, then five eighths of its tones from the and of 2, two acoustics in unison (or one); strings holding the chord; only a crash swell into the next block, or a ride bell on 1. The GUITAR lane is OUT first.

**Bridges, electric:**
- **KIT-LED BRIDGE, TWO-NOTE STABS:** the kit carries it: four on the floor and open hats with no snare, toms on 2-and and 3 from halfway, a backbeat near the end and a sixteenth snare roll growing into the next; the guitar and bass come in after a few bars with a two-note stab on 1 and a pickup, every other bar.
- **FIXED HIGH NOTE OVER A WALKING LOW NOTE:** the key's note high on every eighth, never moving, over the guitar's own low note walking the chords a bar each (or a second guitar holding it); the drums build in thirds: nothing, the ride on 1, then the snare and a floor tom on every eighth.
- **DISPLACED HALF-TIME BACKBEAT, CHROMATIC CLIMB:** a chord held a bar over the snare on 2-and and 4-and, the kick pushed off the beat; the last bars the whole band on one figure climbing a half step a bar; a tom flurry every fourth bar.
- **TOM CARPET, SNARE ON THE OFF-BEATS:** no kick or backbeat: floor toms in groups of three, the snare and a crash off the beat; high three-note chords tremolo-picked over it, root sixteenths in the bass.
- **REPEATED-NOTE LINE IN 3+3+2:** a line of repeated notes in groups of three, three and two eighths, a chord tone each, then an answering bar falling through them, over power-chord eighths; on the lead lane, a second guitar or the keys.
- **CHORDS UNDER A HELD HIGH THIRD:** high power chords on 1, 3 and the a of 4, then on 2, 3 and 4, with the chord's third held high a bar over them (the keys, the lead or a second guitar); half time on the ride.

**Breakdowns, acoustic-led:**
- **ONE ACOUSTIC ALONE:** everyone out but one acoustic's tied bass-string strum (or with a second acoustic playing the bass), the kit down to a kick and floor tom on 1 (then on 2) with a snare and clap on 3. The GUITAR lane is OUT first.

**Breakdowns, electric:**
- **HELD HIT, UNISON SIXTEENTH PICKUP:** every lane on one hit held three beats, then four sixteenths together on 4, the snare in sixteenths under the hold; then a stream of sixteenths from halfway and one last hit.
- **THE BAND ANSWERS ON THE LAST EIGHTH:** a low single-note riff alone; every other bar the bass, a second guitar, the kick and a crash answer together on the last eighth (or the last two).
- **TOMS, SIDESTICK AND CLAPS:** the guitars and bass out: the kick, snare grace notes, toms in sixteenths, a side stick and claps; muted chugs come back halfway.
- **WIDE CHORD RUNG OVER THE CHUG:** the chug on 3+3+3+3+2+2 goes on while a second guitar rings a wide open chord (root, sixth, ninth, fifth and ninth above) on the first bar of every four, then rejoins the chug.

Each type has its own guitar, bass, keys and drums options (the bass's last is still LOCKED WITH THE KICK), with the shared options after them; REPEATED-NOTE LINE IN 3+3+2 and CHORDS UNDER A HELD HIGH THIRD have lead options too. A second guitar's or second acoustic's part goes onto the lane's second track when it has two, as before.

**Our guesses:** the songs' sections were longer than our usual eight bars, so where a part comes in (a quarter, a third, halfway, the last three bars of eight) is scaled to the block; the bridge in threes and the drop in sixes were in other meters and are written as groupings in 4/4; CHORDS UNDER A HELD HIGH THIRD holds the chord's own third (the reader called it the major third); the claps' places in TOMS, SIDESTICK AND CLAPS are ours.

**Not checked here:** how it sounds. The tests check the shapes (which lanes play, where the hits fall, the acoustic lane switched on and written).

## 0.196.0

**Five more pre-chorus types and seven more post-chorus / interlude types**, from the owner's 70 song files (round seven, read for their shapes only; the names and descriptions are ours). Six are led by the ACOUSTIC GUITAR lane, six are electric. All in 4/4. The pre-choruses are in a pre-chorus block's TYPE menu after SIXTEENTHS UP A HALF STEP AFTER SIX (before the verse's types); the others in a post-chorus, interlude or instrumental block's TYPE menu after HELD SECOND CLUSTER, SIXTEENTH PICKUP.

**Pre-chorus, acoustic-led** (choosing one switches the ACOUSTIC GUITAR lane on and writes it; the GUITAR lane's first option is OUT, as the songs had no electric there):
- **STRUMS AND STRINGS, DRUMS OUT:** the acoustic's quarter accents with light ups (or a second acoustic's high thirds over it), strings on 1 and 3, the drums out but for a ride swell on the last bar if you like.
- **ACOUSTIC EIGHTHS, THEN A STUTTER:** full chords in eighths, every fourth bar a stutter (this chord on 1, the next on its e, its low strings, a sixteenth run up into it); the kick and open hats on every eighth, no snare.
- **FULL ACOUSTIC EIGHTHS, 3+3+2 HIT, STOP:** every eighth strummed, the third bar of each eight three held hits on 3+3+2, the last chord struck once and held; the bass and drums on the hits, an eighth roll before the stop.

**Pre-chorus, electric:**
- **OFF-THE-ONE EIGHTHS, BASS ON THE EDGES:** a bar of quarter chords, then a bar of eighths coming in after the one; the bass only on the entry and the pickup; the kick a sixteenth before each snare under the quarter bars.
- **FOUR-STAGE BUILD:** root eighths over quarter kicks, then a second guitar's stab cell (with the bass and kick), then everyone on eighths over a backbeat with crash quarters, then the snare on every quarter with no kick and a high note a bar over it.

**Post-chorus / interlude, acoustic-led:**
- **ACOUSTIC UNDER THE RIFF:** the acoustic's chord-to-pedal strum under a low single-note riff; the bass doubles the riff and plays it alone every fourth bar.
- **STRUM, THEN THE LOW-STRING WALK:** a chord on 1 and the acoustic's own bass line (root, octave, root, fourth), then a bar of single notes climbing and a pickup strum on three strings, then five; a groove that drops to a downbeat-only bar.
- **HIGH THIRDS OVER THE ARPEGGIO:** the arch arpeggio over the chord's fifth, a second acoustic's high thirds (or high seesaw) over it, whole-note bass, a ride bell on the quarters.

**Post-chorus / interlude, electric:**
- **BURST ON ONE UNDER HELD TRIADS:** a five-sixteenth tremolo burst on beat 1, then silence, under a high triad held each bar; the bass holds the root and fifth; kick, snare and open hat together on 2 and 4 only.
- **BELL ON THE DOTTED QUARTERS, GUITAR ALONE:** one guitar's power eighths over a ride bell on 1, the and of 2 and 4, the bass out; the bass, pads and kit come in halfway.
- **BASS BREAK, KICK ON THE QUARTERS:** the bass alone in sixteenth pairs over the kick on the quarters and closed hats (or the ride), no snare, then a unison fill on the last bar.
- **ALTERNATING BLAST UNDER TREMOLO CHORDS:** tremolo-picked chords a bar each (a second guitar a third up), sixteenth roots, the snare on the beats and the kick between them, then kick sixteenths under it, then a kick roll and two stabs.

Each type has its own guitar, bass, keys and drums options (the bass's last is still LOCKED WITH THE KICK), with the shared options after them. A second guitar's or second acoustic's part goes onto the lane's second track when it has two, as before.

**Not checked here:** how it sounds. The tests check the shapes (which lanes play, where the hits fall, the acoustic lane switched on and written).

## 0.195.0

**Eighteen more chorus types**, from the owner's 70 song files (round seven, read for their shapes only; the names and descriptions are ours). Nine are led by the ACOUSTIC GUITAR lane, nine are electric. All in 4/4. You'll find them in a chorus block's TYPE menu, after KICK TRIPLE-SIXTEENTHS, SNARE AND CHINA ON THE ANDS.

**Acoustic-led** (choosing one switches the ACOUSTIC GUITAR lane on and writes it, as the 0.194.0 verses do; where the song had no electric guitar, the GUITAR lane's first option is OUT):
- **BIG STRUMS UNDER POWER-CHORD QUARTERS:** full strums on 1 and 3 with light top strings between (or a second acoustic's high seesaw over them); power chords on beats 2 and 3, or on 1 and 3; half time with a ride and a tambourine on the ands, or a crash every bar.
- **FIFTH STACKS GROWING IN THE BAR:** every eighth strummed on root-fifth stacks growing from the low strings to all five, a new chord's downbeat left empty; a shaker alone, or kick eighths with crash quarters.
- **STRUM, EACH CHANGE AN EIGHTH EARLY:** each new chord struck on the bar's last eighth and tied over; the bass, an electric and the kick with a crash on every push.
- **SIXTEENTH STRUM, CHANGE ON THE E OF THREE:** a sixteenth strum with gaps, the next chord pushed onto the e of 3; an overdriven chug under it if you like.
- **BASS NOTE AND STRUM UNDER THE BAND:** the bass string alone on 1, the upper strings on the eighths after it, the band under it with a crash every bar.
- **TWO ACOUSTICS, TWO STRUMS:** the bass note and strum, with a second acoustic's syncopated full strums over it, its strings added one by one.
- **LILT IN THREES, POWER CHORDS ON TWO AND THREE:** the strum in threes across the bar (3+3+3+3+4 sixteenths), power chords only on beats 2 and 3, the kick on 3; congas on the threes as the other kit.
- **BASS-STRING STRUM UNDER THE CHUGS:** the low-strings strum tied every other bar, under palm-muted chugs (a sixteenth burst on 1, then eighths), the bass and kick with the chugs.
- **THE VERSE'S RHYTHM AS POWER CHORDS:** the flick strum's rhythm (in eighths, or into each half bar) played as low power chords, the acoustic quietly under it.

**Electric:**
- **OPEN-STRING CHORD HITS:** a stacked-fourths chord a half step over the root held two beats, then every open string struck on 3, its and and 4; the kick with every hit.
- **SYNCOPATED OPEN STRUM OVER THE EIGHTHS:** power chords in straight eighths, a second guitar's open chords strummed on 1, 2, 2-a, 3-e, 3-and and 4; the bass and kick locked with the strum's back half.
- **WALTZ GROOVE ACROSS THREE BARS:** chords every dotted quarter across the bar lines, the kit's twelve-sixteenth groove four times in three bars (a slow three in 4/4, no meter change).
- **DOTTED CHORDS, THEN A BAR OF ROOT EIGHTHS:** three chords on the dotted quarters, then root eighths with a sixteenth push; the last bar a half step up; a high tremolo dyad over it on the other option.
- **HELD CHORD, PUSHED PAIRS:** a chord held, then pairs of hits pushed later each bar, a fourth bar of eighths ringing out; the pushes doubled an octave up on the other option.
- **HIT, THEN EIGHTHS OFF TWO-AND:** a chord rung three eighths, then eighths from the and of 2, every fourth bar straight eighths; a second guitar a sixth above.
- **IN ON TWO, ANSWERS ON THE ANDS:** a bar coming in on 2, a full bar answering, the bass (and a second guitar) only on the ands of 3 and 4 in the entry bars; half time.
- **ONE, TWO, THEN TWO PUSHES:** every lane on 1 and 2, then the a of 3 and the and of 4; the kit opens to crashes for the second half; a half step down every second four bars on the other option.
- **HALF TIME, KICK ON TWO, HELD PAIRS:** a held chord and a short one a minor third up in turn, then off-beat eighths; the kick on 2 and the a of 4, the snare on 3.

Each type has its own guitar, bass, keys and drums options (the bass's last is still LOCKED WITH THE KICK), with the shared options after them. A second guitar's or second acoustic's part goes onto the lane's second track when it has two, as before.

**Two new options inside existing types:**
- **KICK ON THE STRUM** (a drums option under every type): the kick on 1, 2, 2-and, 3-and and 4, the snare on 2 and 4, open hats on the eighths.
- **FULL CHORDS ON 1, 4 AND 7** (DRIVING's guitar, after PUSHED FOUR-CHORD TURNAROUND): power-chord eighths with the full chord on the first, fourth and seventh eighth, every second bar a sixteenth run down to the root. DRIVING's bass DOUBLES THE GUITAR follows it. (A DRIVING guitar or shared option saved by its place moves down one.)

**Renamed from the plan:** four of the plan's names were already in use, so the types have their own: FIFTH STACKS GROWING IN THE BAR (the plan's GROWING FIFTHS STRUM, an acoustic style), STRUM, EACH CHANGE AN EIGHTH EARLY (STRUM, CHANGE PUSHED AN EIGHTH, an acoustic style), LILT IN THREES, POWER CHORDS ON TWO AND THREE (LILTING STRUM IN THREES, an acoustic style) and THE VERSE'S RHYTHM AS POWER CHORDS (THE VERSE'S STRUM, DISTORTED, a shared guitar option since 0.193.0). The styles and the option keep theirs.

**Fixed:** changing a built block to an acoustic-led type (0.194.0's verses or these choruses) now writes the ACOUSTIC GUITAR lane there straight away, onto the lane's tracks (ARCHITECT TRACKS' names, or a new "Acoustic Guitar" track as BUILD makes), in the same undo step as the type change. Before, it only appeared when the block was built again.

**Not checked here:** how it sounds. The tests check the shapes (which lanes play, where the hits fall, the acoustic lane switched on and written).

## 0.194.0

**Eighteen more verse types**, from the owner's 70 song files (round seven, read for their shapes only; the names and descriptions are ours). Ten are led by the new ACOUSTIC GUITAR lane, eight are electric. All in 4/4. You'll find them in a verse block's TYPE menu, after FIVE PICKS AND A GAP.

**How the acoustic ones work:** choosing one of the ten switches ARCHITECT's ACOUSTIC GUITAR lane on, and the type writes it: the lane's menu lists the type's acoustic options (most are the 0.193.0 styles, some with a SECOND ACOUSTIC part of their own). Where the song had no electric guitar, the GUITAR lane's first option is OUT; the other option adds an electric part over the acoustic. Choosing another type later leaves the acoustic lane on (switch it off if you don't want it): it then plays its own styles again.

**Acoustic-led:**
- **CHORD TO OPEN PEDAL, TAMBOURINE ONLY:** the acoustic strums the chord, then its bass string falls to the open tonic under the top strings; no kit, a tambourine on 2 and 4; the bass's root, a passing note, the tonic on 2-and.
- **OFFBEAT STRUMS OVER A TOM TRESILLO:** high acoustic shapes off the beat; the bass and the floor tom together on x-----x---x-x-x-, no kick.
- **LOW CHORD AND HIGH CLUSTER, BAR BY BAR:** a low chord one bar, a high cluster over the same root the next, on a 3+3+2 lilt; the pedal hat, a dotted kick, the snare late on 4.
- **ACOUSTIC JOINS HALFWAY ON THE RIFF:** the guitars out, the bass's sixteenth riff over sixteenth hats; halfway the acoustic strums the riff's rhythm on root-fifth-octave shapes; a snare and kick build in the last bar.
- **TWIN ACOUSTIC ARPEGGIOS:** two acoustics picking one rhythm (x-x-x-x---x-x-x-) on different chord tones, the second from the second chord (or one strum rung under every four bars); whole-note bass from the second chord.
- **FINGERPICKING, SHAKER AND HATS:** eighths over a held bass note with a fixed top; a shaker and hats, the kick rare.
- **HIGH ROLLED TRIADS OVER A UNISON LINE:** high triads rolled, a breath, then picked, over the bass and a clean guitar on one slow line walking into each change; half-time drums.
- **STAB CELL ON THE WEAK SIXTEENTHS:** dyad stabs on the weak sixteenths one bar, silent the next, the bass's sixteenth riff owning the downbeats.
- **DRONE PAIR AND HAMMER-ONS:** a low root held under two notes a whole step apart, a hammer-on into each bass note; sixteenth hats and a shaker.
- **CLEAN STRUM WITH FLICKS:** a soft strum with a down-up flick before the backbeat (quarters, eighths, or light ups), a light backbeat.

**Electric:**
- **HIGH OSTINATO, LOW RIFF EVERY OTHER BAR:** a plucked high ostinato in octaves that never stops (keys, or a second guitar), a short low riff only every other bar with the bass.
- **RIFF AFTER THE ONE, FOUR ON THE FLOOR:** the guitar and bass in unison eighths from the and of 1, the downbeat always empty, the second half a tritone (or a fourth) under; the snare only from halfway.
- **STRINGS PULSE, GUITARS OUT:** the guitars and bass out, strings on the root in staccato sixteenths over a dotted kick; a muted guitar cell from halfway, three dotted hits to end.
- **SIX CHUGS, TWO HITS, A BAR OF RING:** six muted chugs, two hits and a chord rung through a bar where nothing is struck; the kick bursting on 1, crash quarters, a china on 4.
- **PEDAL EIGHTHS, SUS4-TO-3 DYAD:** a muted root pedal, a high fourth-and-fifth dyad resolving to the third; a snare pickup into 2 and 4.
- **GAPPED CHUGS, TREMOLO IN THE GAPS:** a chug bar with gaps, then three bars of two hits and a pickup while a second guitar tremolo-picks root and fifth in the gaps.
- **GALLOP THEN TREMOLO NOTE:** a galloping chord cell, six sixteenths on the chord's third high, then a bar of three held chords; the kick on the gallop, crash eighths.
- **CALL BAR, BASS ANSWER BAR:** a chord rung on 1 and three stabs late in the bar, then a bar left empty for the bass's answer.

Each type has its own guitar, bass, keys and drums options (the bass's last is still LOCKED WITH THE KICK), with the shared options after them. A second guitar's part (the ostinato, the tremolo, the high notes) goes onto the lane's second track when it has two, as before.

**Renamed from the plan:** two types share their names with acoustic lane styles, so they have their own: LOW CHORD AND HIGH CLUSTER, BAR BY BAR (the plan's ROOT CHORD AND HIGH CLUSTER IN TURN) and STAB CELL ON THE WEAK SIXTEENTHS (STAB CELL, A BAR ON, A BAR OFF). The styles keep theirs.

**Not checked here:** how it sounds. The tests check the shapes (which lanes play, where the hits fall, the acoustic lane switched on).

## 0.193.0

**An ACOUSTIC GUITAR lane in ARCHITECT**, from the owner's 70 song files (their acoustic and unplugged parts, read for their shapes only), and acoustic-friendly options for the drums, bass, keys and guitar.

**How to use it:**
- **The lane is off to start with**, so your songs build as before. In ARCHITECT, press its ON (the lane after CLEAN GUITAR) and pick a style from its menu. It follows the chords of whatever section you build, under any section type (the types don't write it yet: that comes with the next releases' acoustic types).
- **Give it a track** on the Hub's ARCHITECT TRACKS page (the new ACOUSTIC GUITAR row). Without one, building makes a new track called "Acoustic Guitar". Put an acoustic guitar instrument on it.
- **SECOND ACOUSTIC** (the new key on the lane's second row): what the lane's second track plays when you give the lane two tracks (two names on ARCHITECT TRACKS, or EVERY MATCHING TRACK). LOOSER COPY (the usual: a second take of the same part), HIGH PEDAL SEESAW, HIGH ANSWERS OVER A RINGING STRING, HIGH THIRDS, AS THE BASS, FILLS ONLY, TWIN ARPEGGIO. On one track both parts play there.

**The 35 styles:**
- **Strums:** BIG STRUMS ON ONE AND THREE, LIGHT TOPS BETWEEN; GROWING FIFTHS STRUM; SPLIT STRUM, FIXED HIGH TRIAD; BASS-STRING STRUM, TIED EVERY OTHER BAR; BASS NOTE AND STRUM; STRUM, CHANGE PUSHED AN EIGHTH; SIXTEENTH STRUM, CHANGE PUSHED; STRUM OFF THE ONE; CHORD TO OPEN PEDAL; THREE-BAR STRUM CYCLE, HIGH SHAPES; EMBELLISHED STRUM; STRUM WITH FLICKS: QUARTERS / EIGHTHS / LIGHT UPS; SKIPPING STRUM; ACOUSTIC POWER EIGHTHS; LILTING STRUM IN THREES; STRUMMED TRIADS IN SIXES; HIGH ROLLED TRIADS, STRUM, BREATHE, PICK; OFFBEAT HIGH STRUMS.
- **Picking:** FINGERPICKED EIGHTHS OVER A HELD BASS; FALLING CASCADE OVER THE BASS; BASS HAMMER-ON, DRONE PAIR ABOVE; ADD9 ARPEGGIO; NYLON TWO-BAR PICKING; NYLON ARPEGGIO UNDER A FIXED TOP; ARCH ARPEGGIO OVER THE FIFTH; FIXED-TOP FINGERPICKING; HELD BASS, ARCH ON TOP; ONE-BAR FINGERPICK, ONE BAR OF AIR; FIXED HIGH FIGURE, WALK ON THE FOURTH BAR; STAB CELL, A BAR ON, A BAR OFF; ROOT CHORD AND HIGH CLUSTER IN TURN.
- **Following the guitar lane:** STRUMMED TONIC ON THE RIFF'S ACCENTS (the key's tonic as a major chord struck where the guitar's riff hits hardest); STRUM UNDER THE RIFF (the chord-to-pedal strum kept low under the riff, every fourth bar left to the riff alone).

**The strum details are our rules:** the files had no strum direction or dynamics (every note of a chord on the same tick, flat velocities). So: open chords from the root's string (root, fifth, octave, third, fifth, octave) with an open string's ninth, major seventh or sixth on top where it fits; strums spread 5-15 ms, down strokes low to high, up strokes high to low; on-beat downs about 100, off-beat ups about 80, sixteenth ups about 65, soft top-string strums 30-50; each strum rings until the next one, picked notes until the note comes again or the chord changes. Everything is between E2 and E5, in 4/4.

**Shared options (under every section type, after its own):**
- **Drums:** TAMBOURINE ON TWO AND FOUR ONLY; SHAKER AND HATS, KICK EVERY FOURTH BAR; HALF TIME WITH TAMBOURINE AND SHAKER; SHAKER SIXTEENTHS, CABASA, BACKBEAT; RIDE EIGHTHS, PEDAL HAT, SHAKER; FLOOR TOM IN 3+3+2, NO KICK; PEDAL HAT, DOTTED KICK, LATE SNARE; MARACAS AND CONGAS IN THREES; SIDESTICK AND SHAKER; BONGOS ON THE GUITAR'S RHYTHM; TAMBOURINE EIGHTHS OVER THE BACKBEAT. (General MIDI's hand percussion notes: tambourine 54, shaker 82, cabasa 69, maracas 70, congas 62-64, bongos 60-61; check your drum instrument has them.)
- **Bass** (before LOCKED WITH THE KICK, which stays last): ROOT ON ONE HELD, REPEAT ON FOUR; ROOT-FIFTH TRESILLO WITH THE TOM; LATE PUSHES UNDER HELD CHORDS; WALK-UPS EVERY SECOND BAR.
- **Keys:** STRINGS HALF NOTES WITH THE STRUM; OCTAVE COUNTERLINE; CELLO DOUBLES THE RIFF; STRINGS PULSE ON THE ROOT; BELL DOUBLES THE GUITAR.
- **Guitar:** POWER-CHORD QUARTERS OVER THE STRUM; THE VERSE'S STRUM, DISTORTED.

**Also fixed:** a lane's chosen option past the 16th in its list was read back as the 16th when a song or built section was opened again (the shared options run well past 16). It now reads back as chosen.

**Not done yet:** a General MIDI program for the new track (the studio doesn't set programs anywhere: pick the instrument yourself). Listening to all of this is for you: the tests check the shapes (where the strums fall, the voicings, the directions, the rings), not how it sounds.

## 0.192.0

**ARCHITECT finds a lane's tracks by the words in their names** (the owner: the guitar lane, set to "Rhythm", played only on RHYTHM GUITAR LEFT, never RHYTHM GUITAR RIGHT).

- **What was wrong:** a lane's track names (HUB > ARCHITECT TRACKS) had to match a track's whole name exactly. "Rhythm" didn't match "Rhythm Guitar Left" or "Rhythm Guitar Right". With nothing found, the lane fell back to the track you had selected, which happened to be RHYTHM GUITAR LEFT.
- **Now:** a name also finds every track whose name contains all of its words, in any case. "Rhythm" finds RHYTHM GUITAR LEFT and RHYTHM GUITAR RIGHT; the usual "Guitar" finds them too.
- **Whole words only:** "Rhythm" doesn't find "Rhythmic Pad". A name of two words needs both.
- **Ties are left alone:** a track another lane's names fit as well stays that lane's. LEAD GUITAR stays the lead's and CLEAN GUITAR the clean guitar's, even though both have "Guitar" in them.
- **An exact name still comes first.**
- **To send one lane to both tracks, tick EVERY MATCHING TRACK** for it on the Hub's ARCHITECT TRACKS page. Untick it and the lane plays on the first one only (the higher one in the track list).

## 0.191.0

The screen's half of the speed round (0.190.0 did the engine's). What you see should not change: the new drawing was compared with the old pixel for pixel in the three finishes (the studio, the wide 5760 view, the MIDI editor with CHORD GUIDES and a cycle, the mixer, the Hub, the EQ, the BOOSTER, ARCHITECT, KEYS). Almost everything is identical; the chord guides' colours differ by at most one shade of 255 here and there (rounding), and a few pixels of the mixer's fader caps by one shade.

**What was slow, and what changed:**

- **The MIDI editor looked for its part through the whole song for every note it drew**, twice a note, and again on every mouse move. It now remembers where the part is and only checks it's still there (looking again when a part was added, removed or undone). In a 600-part song with a 2,000-note part: a mouse move over the notes 3 ms to 0.003 ms; the editor's whole picture 6.5-8.5 ms to 3.4-5 ms. The chord guides work out each chord's notes once, not for every row, and the drum map is looked up once per picture.
- **The black keys' shadows were blurred again on every redraw.** Every key (the MIDI editor's panel, ARCHITECT's lanes, the mixer, the Hub...) made and blurred its soft shadow each time it was drawn. The blurred shadow is now kept and drawn again (the last 64 shapes), the same for the chrome bezels and the BOOSTER's fader cap. A panel of 120 keys: 26-34 ms to 8-10 ms. Checked pixel for pixel against JUCE's own shadow at 100, 150 and 200 %.
- **The chord guides** were drawn as see-through colour over each row; the middle of each guide is now drawn as the solid colour it would make (the edges still see-through), so each pixel is written once.
- **The track list redrew every row on every change** (a note moved, a part selected, a fader let go). Each row now notes what it shows and redraws only when that changed; the lane rows and take rows likewise, and the list as a whole only when rows come or go.
- **Things worked out again on every frame or paint:** the tempo map and the signatures (the transport's TIME screen, the tempo row, the bar lines) are kept until the tempo or a signature changes; the arrangement's row layout is kept until the song changes (it was worked out 2-3 times a picture and twice a mouse move, each a walk of the folders); a part's range of pitches and a folder's blocks are kept per change; the MIDI editor's timer no longer measures the whole song every frame; automation lanes find the points near what's being redrawn by halving instead of walking every point.
- **ARCHITECT's option window while it measures** redrew the whole (full-screen) window 60 times a second; now only the rows that were measured and the count at the top (the whole window when what's shown can change). The search's words are split once, not once per option.
- **Smaller:** the chord pads, the MediaBay and the EQ window stop drawing while they're put away; the header's logo is drawn only when the redraw reaches it; the track list says it covers itself, so what's behind it isn't drawn first.

**The numbers (here, software drawing, 1500 x 900 unless said):** a mouse move in the MIDI editor 3 ms to 0.003 ms; the MIDI editor's whole picture 6.5-8.5 to 3.4-5 ms; 120 keys 26-34 to 8-10 ms; the whole window at 5760 wide about the same (39-52 before, 43-57 after: this test's own noise is that wide; its time is mostly the arrangement and mixer, which this round didn't change much).

**Not done, and why:**
- **The cycle tint and the shade outside the part in the MIDI editor** stay see-through: the tint is drawn over the notes (folding it into the rows would change the notes' colour), and the shade's edge falls part-way through a pixel, so it can't be folded in exactly. Each is one rectangle a picture.
- **The soft glow round each note with CHORD GUIDES on** stays: changing it is a look change, your call.
- **The arrangement's kept picture for Page Scroll and the glide while stopped:** it's kept only for Stationary Cursor. Using it for the others touches how every edit marks the picture stale: too risky for this round.
- **The mixer strips** don't cover their own first pixel column, so they can't be marked as covering themselves without changing their look.

## 0.190.0

A speed round: the places where the studio did the same work over and over, or held the audio up while it worked. Nothing you hear or see should change: the tests compare the old way and the new one and get the same notes, the same samples and the same counts.

**What was slow, and what changed:**

- **A track click redid work that only an edit needs.** Clicking a track (a selection, nothing else) made ARCHITECT compose every lane again, KEY CHECK check the whole song again, and the MIDI editor guess the song's key again. Now a click only redraws what shows the selection; they work again only when the song itself changes. The key guess is made once per change and shared by KEY CHECK and the MIDI editor's key marks.
- **ARCHITECT made the same lane many times.** Composing a section, the guitar's riff was made again by the bass, the drums, the keys and the lead (each follows it), and again for picking the groove. Now each lane is made once per composition and shared. Composing every lane of a busy chorus type: 0.46 ms to 0.26 ms here. With your groove library, the grooves that fit the section are now sorted out once and kept, so a guitar change only scores those again, not the whole library.
- **Warped audio clips were looked up again on every change.** Every fader move asked for each warped clip's stretched sound again. Now a warped clip is kept while its markers, the tempo and its recording are the same: an update after a fader move with 20 warped clips takes about a microsecond, and no stretch is asked for. The stretch memory now lets go of the least recently used stretches first, and never one a clip is still playing (before, it emptied itself all at once and every clip was stretched again). A VariAudio edit to one recording now throws away only that recording's stretches, not every recording's.
- **VariAudio's pitch rendering** found each moment's segment by walking every segment, every 128 samples. It now finds it directly: much quicker on a long, heavily edited take.
- **The MediaBay's filter columns** counted their values one column at a time, each walking every file. All the columns are now counted in one walk, and kept until the search or the files change. Four columns over 120,000 files: 43 ms to 10 ms (54 ms the way 0.189.0 did it). A scan's results are now sorted and indexed on the scanning thread, not the screen's.
- **The audio no longer gives up at the first try.** When the screen was swapping something in at the exact moment the audio wanted it, the audio played one block of silence. It now tries again for up to half a millisecond (never waiting, never taking memory) before doing that. The EQ's new settings are worked out before, not while, the audio is held.
- **Smaller things:** the engine no longer copies every automation lane on every change when none changed; ending notes that were deleted walks only the notes, not every controller event; the cores' shared counters sit apart so they don't slow each other down; auto-save tells whether a plug-in's settings changed by a number, not by reading every byte of every plug-in; renders and exports copy the song without the plug-ins' saved settings (several MB each); edits to a few parts leave every other track's parts shared with the undo history; opening a song lists its recordings faster; plug-in windows no longer ask a VST3 whether it has a window after it has just opened one (Kontakt builds its window to answer).

**New in SETTINGS: how many cores the tracks share.** Beside MULTI-CORE AUDIO there's a choice: AUTOMATIC (every core but one, as before) or a number of helper threads. Fewer leaves cores free for a plug-in that runs threads of its own.

**A tip if the studio crackles under load with Kontakt:** Kontakt has its own Multiprocessor Support setting, in its own options. Inside PR7-S, turn it off: the studio already spreads the tracks over the cores, and both fighting for the same cores can crackle. If it still crackles, try 2 or 3 helper threads in SETTINGS.

**Not done, on purpose (for later rounds):**
- Group and FX channels started as soon as what feeds them is done (they still wait for a whole stage): it changes the order of the multi-core work, so it needs its own careful release.
- Automation shared with the undo history (as parts are): a bigger change to how the song is stored.
- A mono track processed as one channel instead of two: it touches every plug-in's set-up.
- Reading a song and the MediaBay's store off the screen's thread: the screen would need to show half-loaded states.
- Keeping VariAudio's rendered pieces between edits.
- The screen's own list (the MIDI editor finding its part for every note, the keys' shadows blurred on every paint, the track list redrawing every row, the tempo map rebuilt on every timer tick, and more): next, in 0.191.0.

**What I couldn't check here:** how much of this you'll feel on your machine with your plug-ins. The numbers above are from the tests here; the crackle tip is general advice, not something I could try with Kontakt.

## 0.189.0

You asked for the flat orange to go, for the family gradient in its place, for the line under the Hub's mark to be the gradient too, and for the info line's pink message to be white. All four are done.

- **The flat orange is now the family gradient, everywhere the studio used it.** That's the pink to red to orange of the family (the same three colours as the track colours, lit a little for the dark panels). Shapes carry it across their own width: scroll bar thumbs (along their length), the Hub's section triangles and selected rows, selection boxes, range edges, lit keys and LEDs, the warp markers, table headers' sort arrows, drop-down arrows and the outline round a box you're typing in. Words that were orange carry it across their own letters: the Hub's PROJECTS tab and its RECENT / TEMPLATES / IN ... headings, lit key names, the info line's values, the MIDI editor's heading, the Tempo Track Editor's labels, the progression filters, the key commands' keys, the tool keys' names and icons, and so on. Over 150 places were changed, most of them through one helper, so a word or shape is always coloured the same way.
- **"HUB - RECORDING STUDIO 0.189.0"** under the Hub's mark is now the gradient across its words, pink at the start to orange at the version, instead of the printed red. The same goes for "RECORDING STUDIO" under the main window's mark, and the caption under the mark on the pages framed like the Hub (PLUGINS, SETTINGS, KEYS).
- **The info line's message is white.** "2 POINTS SELECTED: CHANGES MOVE THEM ALL..." is pearl white now, not pink, and so is the MIDI editor's "N NOTES: CHANGES MOVE...". With several things selected, their values are white too. A single selection's values are the gradient, so you can still tell the two apart, as the manual asks ("shown in another color").
- **The cycle's tint** across the arrangement's rows is the family red now, not orange. It's a faint wash, so it stays one colour (a gradient there would slow the arrangement's drawing). The master's automation lines, which had no track colour of their own, are the family red too.

Where the gradient can't go, and is pearl white instead:

- **Text you're typing**, in any box (the FOLDER NAME's UNTITLED, the search boxes, a value being typed). JUCE, the toolkit the studio is built on, draws that text itself in one colour. The cursor is white as well. The outline round the box you're typing in is the gradient.

Left as they were, on purpose: the LED screens' digits, the meters, the playhead, track, part and note colours, the chord guides, the automation keys' R / W / writing colours, the markers', sections' and lanes' own colours, and recording red.

What I couldn't check here: how it looks on your screens. I checked renders of the Hub, the arrangement with the info line, and the mixer in all three finishes, and scanned them for the old orange. The only old orange left in them is the LED screens' digits and the level meters.

## 0.188.0

A fifth way to stretch audio clips: **RUBBER BAND**. It lets you compare a second open-source stretch engine with our CLEAN on the same clip, and keep whichever sounds better to you.

- **Where it is:** the part menu's **Time Stretch Algorithm** list on an audio clip, after TAPE. It's also in **For Clips Stretched From Now On**, if you want every new stretch to use it.
- **What it is:** the Rubber Band Library's newer "finer" engine (its R3 engine), an open-source stretcher by Particular Programs. It keeps the pitch, like CLEAN.
- **How it works:** it reads the whole clip through once before it stretches, so it can plan the stretch with the entire sound in view. Like the other algorithms, it works ahead of time, not while playing, so nothing extra runs on the audio thread.
- **How long it takes:** in a timing test here, 10 seconds of stereo stretched to 14 seconds took about 1.5 seconds with RUBBER BAND against about 0.25 seconds with CLEAN: roughly six times as long. A long clip may take a moment longer to be ready after you change its stretch.
- **Saved with the song:** the stamp reads WARP: RUBBER BAND. An older version of the studio (0.187.0) opening a song saved with it plays those clips as TAPE (the pitch follows the speed). A song from a later version, with an algorithm this one doesn't know, opens those clips as CLEAN too.

Why the other engine: CLEAN, VOICE and LIGHT all come from one engine, Signalsmith Stretch. Rubber Band is built a different way, so on drums, guitars and big stretches the two can sound noticeably different. Which one sounds better is a matter of ear and material.

The licence: Rubber Band is under the GPL (version 2 or later), and the studio is AGPLv3, so the two fit together. The README now credits it, along with Signalsmith Stretch and Catch2 (the tests' framework).

What I couldn't check here:

- **I haven't listened to it.** The tests check that a 440 Hz tone stretched 1.5 times stays at 440 Hz, stays about as loud, comes out exactly the length asked for, and has no broken samples. They don't tell you how it sounds on a real recording.
- **The Windows build isn't checked here.** Rubber Band is compiled from its single-file version, which uses its own FFT and resampler and needs no other libraries. CI's Windows job is the first real Windows build.

## 0.187.0

You asked for the SELECT tool's three sizing modes, so you can press 1 again and switch from normal resizing to time stretching. They work as the manual describes, and you can switch between them two ways:

- Press **1** again while SELECT is already the tool: Normal Sizing, then Sizing Moves Contents, then Sizing Applies Time Stretch, then back to Normal.
- Click the **SELECT** key again: a menu of the three, with the one in use ticked.

The key and the mouse pointer show which mode is on. Moves Contents adds two little chevrons to the arrow, and Time Stretch adds a small waveform. The key's tooltip names the mode. The studio remembers your choice.

- **NORMAL SIZING:** how resizing has always worked. Drag a part's edge and you see more or less of what's in it. The notes and the audio stay where they are in the song.
- **SIZING MOVES CONTENTS:** drag a part's left edge and what's in it goes with the edge. A MIDI part's notes and controllers keep their places from the part's start, so they move with it. An audio clip keeps its offset, so its sound starts where the clip now starts. The end stays where it was. The manual says only that "the content follows". At the right edge the content already stays with the start, so dragging the right edge works as it does in Normal Sizing.
- **SIZING APPLIES TIME STRETCH:** drag either edge, and what's in the part is stretched or squeezed to fit. The other edge stays put.
  - **MIDI parts:** every note's start and length, and every controller, are scaled by the new length over the old.
  - **Audio clips:** the recording isn't changed. The clip gets warp markers that map its old length onto the new one, and it plays faster or slower through the warp system you already have. Use Flatten (Hitpoints and Warp) when you want it written as a new file.
  - A stretched clip shows a small waveform before WARP in its title strip.
  - With several parts selected, they're all stretched by the same amount.
  - The drag snaps to the grid, as other edge drags do, and the whole drag is one undo step.

**The stretch engine is not the other DAW's.** That program uses a licensed commercial engine we can't ship. Ours is Signalsmith Stretch, an open one, so a stretch will sound somewhat different, especially on big changes. The part menu's **Time Stretch Algorithm** menu sets how the selected clips are stretched (one undo step). Its **For Clips Stretched From Now On** submenu sets the default for new stretches. The four choices have our own names:

- **CLEAN:** keeps the pitch. The best for most things, and the default.
- **VOICE:** keeps the pitch, and also asks the engine to keep a voice's character, for vocals. With no pitch change this makes only a small difference.
- **LIGHT:** keeps the pitch, and is quicker to work out but a little rougher.
- **TAPE:** doesn't stretch at all. It plays the audio faster or slower, as a tape machine would, so a faster clip sounds higher and a slower one lower.

When the algorithm isn't CLEAN, a clip's stamp names it, for example WARP: TAPE. It's saved with the song.

Not done yet:

- Normal Sizing still resizes only the part you grab (Moves Contents and Time Stretch resize all the selected parts).
- Ctrl+Alt to adapt fades while sizing isn't done.
- Only the dragged part shows its new shape while you drag. The other selected parts change when you let go.

## 0.186.0

The last of the releases for the 25 song files you uploaded: fifteen new transitions and eighteen new options for the lanes under every section type. That finishes round six. As always they're read for their shapes only: no song is copied, and the names are ours.

Transitions (INTO THE NEXT on a block; each keeps to the block's last two bars):

- **BAND HITS ON THE SNARE BUILD:** the last bar silent for half a bar, then everyone hits together on the snare's rising sixteenths.
- **MARCHING SNARE STOP, 2 BARS:** one hit, then the snare alone on a marching figure for two bars with claps on the beats.
- **STOP FOR ONE BEAT:** the last bar one hit rung three beats with a kick and an open hat, then a beat of silence (a three-beat bar in the files, written in 4/4: no meter change).
- **ONE GUITAR'S SIXTEENTHS, TWO BARS:** the last two bars one guitar alone on the root in sixteenths.
- **STUTTERED STOP ON FOUR:** everyone on 1, 2 and 3, a snare on the a before 2 and 3, beat 4 silent.
- **BAND IN ON BEAT THREE:** the last bar empty until beat 3, then the band and kit on eighths.
- **SNARE PICKUP ON THE AND OF THREE**, **SNARE EIGHTHS TO THE BAR'S END**, **SNARE SIXTEENTHS ON THREE INTO THE CHANGE:** the band holds the chord while the snare picks up (sixteenths from the and of 3; 1 then every eighth from 3; sixteenths over the second half).
- **TOM SIXTEENTHS ON BEAT FOUR:** the kick, toms and snare together on the last beat's sixteenths; the band plays on.
- **ONE BAR OF THE RIFF ALONE, HATS HELD:** the guitar's riff alone with closed hats on the eighths.
- **KICK HELD A BAR, THEN THE RIFF ALONE:** the bar before last only the kick on the quarters, then the riff alone.
- **CHORD RUNG A BAR, LAST-16TH KICK PICKUP:** one chord rung, a lone kick on the last sixteenth.
- **UNISON HITS, THEN HELD SILENCE:** everyone on the same hits through the bar before last, then a silent bar.
- **BAND HIT HELD TWO AND A HALF BEATS, RIDE PICKUP:** a hit held, then the ride picks up on the eighths.

Lane options, offered under every named section type after its own:

- **Drums:** KICK AND TOM QUARTERS, EIGHTHS ON THREE; SHAKER THREE-EIGHTH PAIRS; BACKBEAT DOUBLED ON THE E; SNARE ON TWO, THREE-E, FOUR, FOUR-A; HALF-TIME HATS WITH A FOUR-BAR KICK CYCLE. Two were already other types' own options and are now shared as they are rather than as near copies: FOUR ON THE FLOOR, CRASH ON BEAT FOUR (the files' "crash on four every two") and KICK BURSTS, BACKBEAT (the files' "kick bursts on one and three").
- **Keys:** SIXTEENTH PIANO PULSE; STEPPING EIGHTHS INTO A HELD NOTE, OCTAVES; DOTTED CALL, PUSHED ANSWER; STACCATO ONE-NOTE EIGHTHS OVER OCTAVE ROOTS; PUMP BETWEEN TWO CHORDS; OCTAVE ROOT AND TOP, CHORDS ON THE ANDS.
- **Bass** (in front of LOCKED WITH THE KICK, which stays last): DOTTED HALF AND TWO EIGHTHS, and STABS AT EACH GROUP'S START (the files' "three-sixteenth stabs on the groups": the same stabs a chorus type already had as its own, now shared as they are).
- **Guitar:** ROOT TREMOLO EVERY OTHER BAR; TRADED SINGLES BETWEEN TWO GUITARS; HIGH DYAD TREMOLO OVER STAGGERED PAIRS (the second guitar's notes go on the lane's second track when it has two).

Our choices where the files didn't say: the pitches of the traded singles and the stepping line, the half-time kick cycle (no file showed one whole), which chord the pump answers with (the next bar's). A note on a bass saved on LOCKED WITH THE KICK under a named type: it now reads as the first new bass option (the list grew in front of it), as in 0.160.0; choose it again.

Not checked here: how they sound (listening is yours).

## 0.185.0

Six new intro types from the 25 song files you uploaded, two of them also outro types, the fifth of the releases for them (then the transitions and smaller options). As always they're read for their shapes only: no song is copied, and the names are ours. Pick them under TYPE on an intro (or outro) block.

- **THE SAME CELL IN CANON:** one guitar on a short single-note cell round the root (a half step under it, the fifth over), a second guitar playing it three sixteenths later and a third six later, a rolling sixteenth mesh (or two voices only). The later voices go on the lane's second track when the guitar lane is on two or three tracks (COMPOSER TRACKS). The bass out for two bars, then root stabs (or roots held); only hats in sixteenths with the pedal hat, a kick every other bar (or a backbeat from halfway).
- **TOM BURSTS UNDER THE HALF-STEP RIFF:** a sixteenth cell rocking between the root and the half step over it, every second bar on the fourth and the flat fifth (or as power chords from halfway); no kick or snare: the floor tom and a splash on 1 and 3, the rack tom in bursts of four (or the full kit from halfway: kick eighths, china quarters, the snare on the ands of 2 and 4); the bass out, then doubling the riff from halfway.
- **OSTINATO WITH GUITAR-AND-KICK HITS:** a three-note chromatic keys ostinato in eighths across two bars (low, or in octaves), the guitar's power chords, the kick and a splash together on a few scattered beats (then one chord held a bar and half time from halfway, or the hits all through).
- **CLAP CLAVE OVER SIXTEENTH HATS:** the drums alone: hats on every sixteenth, a clap clave, the kick on 1 and late in the bar, a low tom (or the kit's backbeat joining from halfway); the guitar out (or chords from halfway), the bass out (or a pickup alone into the next section).
- **HORN LINE ALONE, CRASH ON ONE** (intro and outro): the keys lane alone on a line in octaves (or one octave), stepping up in eighths into a held note, back down in the next bar; one crash on the first 1, the band in on beat 3 of the last bar (or kept out).
- **TWO ROOTS AND A RUNG CHORD** (intro and outro): on every beat two muted low roots and a ringing add-nine chord, the same shape over the key's low note whatever the chord (or following each bar's root), every fourth bar ending on a pickup on the and of 4; the bass out, then roots halfway; the drums out or closed hats only.

Each has two guitar, three bass (LOCKED WITH THE KICK last), two keys and two drums options. Our choices where the files didn't say: the cell's notes, the scattered hits' places, the stages' lengths (halves of the section), the other lanes' options.

Fixed: ARCHITECT's groove list could, rarely, show another section's grooves: its kept lists were known by where they sat in memory, and a new list could land where a freed one had been. Each kept list now holds the grooves it was made from.

Not checked here: how they sound (listening is yours).

## 0.184.0

Eight new bridge types and three new breakdown types from the 25 song files you uploaded, the fourth of the releases for them (then intros and outros, and the transitions and smaller options). As always they're read for their shapes only: no song is copied, and the names are ours. Pick them under TYPE on a bridge or breakdown block.

Bridges:

- **BASS ARPEGGIO IN THREES, THE KIT CREEPS IN:** the bass alone on the root, fifth and octave in threes (or the roots held), the kit coming in by stages (a crash, then the ride in sixteenths, then a ride groove; or the ride groove all through), the guitar out until a sixteenth single-note line halfway (or the line all through).
- **ONE HIT, PICKED SINGLE LINE, HATS ONLY:** one hit together on the first 1, then one guitar picking an eighth line between the low root and the chord over only hats and ride; from halfway a second guitar's muted eighths, the bass's eighths, kick and snare on 1 and 3 and a tom climb to end (or the line and the hats alone).
- **STICKS IN CLUSTERS, KICK QUARTERS, NO SNARE:** a single-note riff round the root with a stab bar every fourth (or the riff alone), side-stick clusters on every beat over the kick on the quarters (or the kick with closed hats), the bass's root quarters.
- **KICK AND SIDESTICK ON ONE AND THREE, GUITARS OUT:** the guitars out (or one soft chord a bar), only the kick and a side stick on 1 and 3 (or with hats), the bass's root half notes, the keys carrying a line in octaves.
- **BASS A STEP UNDER, CLUSTER TREMOLO JOINS:** the bass alone on the note a whole step under the key's, a three-note cluster tremolo over it from halfway (or all through), a broken kick under the snare on 2 and 4, everything stopping on beat 3 of the last bar.
- **HELD CHORDS OVER A SIXTEENTH BASS PEDAL, NO SNARE:** a chord rung each bar with a second guitar's root stabs under it (or the chord alone), the bass on every sixteenth (the fourth bar moving to the key's fourth and the half step over its note), no snare: the kick on 1, a syncopated ride and crashes on the pushes (or ride quarters).
- **OCTAVES IN 2+1 CELLS OVER SIXTEENTH ROOTS:** octaves in cells of two and one sixteenths on the key's note whatever the chord (or on each root), the bass's root sixteenths, a kick figure under crash eighths.
- **RIDE AND BASS SIXTEENTHS UNDER A CLEAN ARPEGGIO:** no kick or snare: the ride and the bass in sixteenths under a clean arpeggio with a high note held over it (or the arpeggio alone), the kick and snare back halfway (or the ride alone all through).

Breakdowns:

- **EIGHTH CHORDS WALKING THE HALF STEPS:** power chords on the eighths walking the root, its minor third, the half step over it and the flat fifth (or the walk as muted singles), the bass doubling it, the kick and crashes with the walk.
- **FIVE-SIXTEENTH BURSTS UNDER A PICKED ARPEGGIO:** muted bursts of five sixteenths, the gaps filled in the last bar, a second guitar picking a high arpeggio over them (or the bursts alone), the kick in bursts of four, the snare on every beat and crash eighths (or a backbeat).
- **HALF-STEP FALL OVER THE OPEN ROOT:** each beat a chord a half step over the root, the root's, then the open root twice; every second bar the chord and the one a half step under in threes over the open root and a climb from the flat fifth; a second guitar an octave up from the second bar (or one guitar), the kick on the open roots under half time.

Each has two guitar, three bass (LOCKED WITH THE KICK last), two keys and two drums options. Sixteenth tremolo stands for anything faster (your shortest note). Our choices where the files didn't say: the single-note lines' notes, the bridges' other options, the stages' lengths (halves and quarters of the section). Not checked here: how they sound (listening is yours).

## 0.183.0

Six new pre-chorus types from the 25 song files you uploaded, the third of the releases for them (then bridges and breakdowns, intros and outros, and the transitions and smaller options). As always they're read for their shapes only: no song is copied, and the names are ours. Pick them under TYPE on a pre-chorus block.

- **PIANO EIGHTHS, CLAPS ON THE BEATS, GUITARS RING:** no kick and no snare, a clap on every beat and a crash on the first bar (or a sparse kick under the claps), piano chords on every eighth, the guitar ringing one chord a bar with a sixteenth pickup pair at its end (or muted eighths), the bass's roots held (or held with the pickup pair).
- **QUARTER CHORDS OVER KICK EIGHTHS:** a full chord (or a power chord) on every quarter, the next bar's chord pushed in on the last sixteenth, the bass's own eighth line through the chord (or root eighths), piano eighths, the kick on every eighth under soft quarter claps that get louder from halfway (or a plain backbeat).
- **KICK EIGHTHS, THEN SNARE EIGHTHS:** the kick on the front half's eighths and the snare on the back half's (every second bar only on 3), hats on 1 and its and and an open hat on 2, over a chord held a bar (or held, then eighths in the back half) and root eighths; the other drums option rolls the snare through the last bar.
- **TRITONE CHORDS BETWEEN ROOT SINGLES, SNARE CLIMB:** power chords a tritone over the root and a half step above that, low root singles between them (or the chords alone), the bass on the same chords, the kick syncopated, the snare climbing in eighths through 2 and 3, crashes on 1 and the and of 2, the last bar thinned out for the drop.
- **DOTTED KICK, SNARE PAIRS, MUTED ROOT STABS:** the kick on a dotted 3+3+2 twice, snare pairs on 2 and 4 with their ands, hats on the a of 1 and of 3, muted root stabs off the beat (or the same stabs as power chords), the bass one long root a bar (or on the stabs).
- **SIXTEENTHS UP A HALF STEP AFTER SIX:** sixteenths every bar, six on the root and ten a half step up (power chords, or muted singles), the bass doubling them, the ride on every sixteenth, the snare on every eighth, then the last bar's snare sixteenths and a two-beat stop.

Our choices where the files didn't say: the bass's eighth line in QUARTER CHORDS, the pickup pair's chord, the last bar of the tritone type, the other drums options (a plain backbeat). Not checked here: how they sound (listening is yours).

## 0.182.0

Ten new chorus types from the 25 song files you uploaded, the second of the releases for them (then pre-choruses, bridges and breakdowns, intros and outros, and the transitions and smaller options). As always they're read for their shapes only: no song is copied, and the names are ours. Pick them under TYPE on a chorus block (they're also under the post-chorus's list, which takes every chorus type).

- **KICK AND TOMS 3+3+2 UP FRONT, BELL QUARTERS:** the kick and a low tom together on 1, the a of 1, the and of 2 and 3, the back half of the bar empty, the snare on 2 and 4 and the ride's bell on the quarters. The guitar a stream of sixteenth power chords on the root (or the chords on the 3+3+2 front alone), the bass's roots held, a sixteenth figure in the keys.
- **BAND IN QUARTERS:** everyone on every beat: full chords (or power chords), one chord a bar, crashes on the quarters and a snare pickup into every fourth bar.
- **KICK ON ONE AND TWO, SNARE ON THREE:** open chords on every eighth (a second guitar can double the root in octaves), the bass's root eighths, octaves in the keys, the kick on 1 and 2, the snare and a clap on 3 rung through 4, a shaker on the eighths.
- **POWER CHORDS IN THE THIRD-EIGHTH CYCLE:** power chords on every eighth, the root's chord every third one so the cycle runs across the bar line, the others a whole step, a major third and a fourth under it in turn, every second bar's end held. The kick on 1, the snare on 3, crashes on 1 and 3.
- **CHORDS ON ONE AND THE AND OF TWO, HIP-HOP KICK:** two chords a bar, the bar's root on 1 and a whole step under it on the and of 2, held (or short), over a hip-hop kick with splashes on the quarters.
- **HELD CHORDS IN 6+6+4 OVER A CLEAN ARPEGGIO:** pushed power chords (1, 2, the and of 2, the and of 3, 4, the and of 4) with a second guitar ringing the octave on the 6+6+4, the clean sixteenth arpeggio in the keys, the bass on the pushes, the snare only on 4.
- **KICK ON THE BEATS, SNARE ON THE ANDS UNDER 3+3+3+3+2+2:** sixteenth power chords grouped 3+3+3+3+2+2, rocking between the root and a whole step under it (or all on the key's root), the bass stabbing each group's start.
- **POWER CHORD AND MAJOR CHORD IN FOURS:** sixteenths in fours, the power chord and then the same chord with its major third on top; the bass five sixteenths and a rest; kick runs of four with the snare on 2 and 4 rolled softly through the beat.
- **UNISON HITS ON ONE, TWO AND THE LAST TRIPLET, HALF TIME:** the guitar and the bass together on the beat, the next beat and its last sixteenth, each rung to the next, the second half of each bar a whole step up, over a half-time kit with a snare roll into every fourth bar. The song plays these in a triplet feel; here they're straight sixteenths in 4/4 (the hits on 1, 2 and the a of 2, then 3, 4 and the a of 4), as your grid is sixteenths.
- **KICK TRIPLE-SIXTEENTHS, SNARE AND CHINA ON THE ANDS:** power chord pairs every six sixteenths, the kick on every sixteenth but the ands, the snare and the china on every and.

Where a second guitar plays, its notes go on the lane's second track when it has two. Our choices where the files didn't say: the second chord of CHORDS ON ONE AND THE AND OF TWO (a whole step under), the cycle's other chords, the keys' figures. Not checked here: how they sound (listening is yours).

## 0.181.1

A fix for your report: renders cut into pieces at the section lines.

- **What was wrong:** the SECTIONS row copies an edit in one linked section (your repeated choruses) into its links. After Render in Place made its new track, the next change anywhere made the link check see a track that wasn't there before, take that as an edit to the first linked chorus, and copy that chorus's slice of the render over every other linked chorus. That cut the render at those choruses' edges (the white dots), and the later choruses played the first chorus's audio.
- **Now:** the link check goes track by track. A track's music is copied into the links only when it changed in exactly one of the linked sections (you edited that section). A track that's new (a render, an import) or that changed in several sections at once (a whole-song edit) is left as it is. Editing inside one chorus still changes its links, as before.
- **CLIPS "as one event":** parts chosen one by one on a track now render as one clip from the first one's start to the last one's end ("as block events": parts that meet join, a gap still splits). Before, each chosen part was its own render.

Renders already cut stay as they are: render those tracks again (undo back past the cut if you still can).

## 0.181.0

Fourteen new verse types from the 25 song files you uploaded, the first of the releases for them (then choruses, pre-choruses, bridges and breakdowns, intros and outros, and the transitions and smaller options). As always they're read for their shapes only: no song is copied, and the names are ours. Pick them under TYPE on a verse block (they're also under the pre-chorus's list, which takes every verse type).

- **POWER CHORD PAIRS, MUTED OCTAVES IN THE GAPS:** low power chords struck in pairs (a half step over the root, then the root), muted high octave notes in the gaps, every second bar ending on a chromatic octave run. Drums: a kick on 1, the and of 1, the a of 2 and 3 with a crash on every kick and snare answers off the sixteenths, or the same kick under a plain backbeat.
- **OCTAVE LINE THROUGH DEAD STRUMS:** an unbroken sixteenth stream, an octave note of a line round the root and then a dead strum of the whole chord, in turn (or the octave line alone in eighths). The bass walks its own line down to the fifth in eighths.
- **BASS HOLDS, LEAD EIGHTHS, SNARE ON THE ONE:** the guitars out (or one chord let ring); the bass holds the root and its fifth two and a half beats, then drops a half step. A high line in the keys, quarters from the and of 2 in the first half, eighths in the second. The backbeat turned round: the snare only on 1, then from halfway snare sixteenths on 1 and the hat pedal on the eighths.
- **ONE-STAB CALL OVER A SINGLE-NOTE RIFF:** bars in pairs, a single-note riff then root-and-fifth dyads on the quarters, a second guitar calling with one chord on 1 and a push on the last sixteenth every two bars. Four on the floor, a crash on beat 4 of every second bar.
- **HIGH STACCATO CHORD EIGHTHS, KICK ON ONE AND THREE:** short high triads opened out over the octave on every eighth (or only the off-beats), the bass out, a stepwise line in the keys, the kick on 1 and 3 and no snare.
- **LOW ROOT EVERY THIRD EIGHTH, HALF TIME:** single-note eighths, the low root every third one so the cycle runs across the bar line (3+3+3+3+3+1 over two bars), the bass doubling it, a half-time kit with the kick on the dotted quarters and the hat pedal.
- **CLEAN RIFF, HELD BASS, GHOSTED HIP-HOP BEAT:** a soft two-bar sixteenth figure of the chord's notes, the bass on 1 and the and of 2, a hip-hop beat with ghost snares (or on the ride without them).
- **TWO CHORDS, TWO OPEN PEDALS:** sixteenths in cells of four, the chord twice and the key's open low root twice; the chords move, the pedal stays. The bass on the chords' roots in eighths, or the key's root held.
- **DOTTED CHORDS, SNARE ON TWO, THREE-E AND FOUR-A:** power chords on the dotted eighths (the root, a whole step up, a minor third up, the root), root sixteenths to end the bar, a second guitar's flat-six dyad answering every second bar. The kick with the chords, the snare on 2, the e of 3 and the a of 4.
- **CLEAN TWO-NOTE SIXTEENTHS OVER A BASS RIFF:** a clean guitar rocking the chord's third and its root an octave up, while the bass holds the root and then plays five short notes. Closed hats on every sixteenth with an open one on the a of 2.
- **HIGH OPEN-PEDAL RIFF OVER A SIXTEENTH ROOT:** the low root three sixteenths, then high chord notes on the eighths, a second guitar's low root on every sixteenth under it. The kick on 1 and its e only, the snare on every and.
- **KICK AND HAT EIGHTHS, BASS ALONE:** the guitars out (or in from halfway on eighths), the bass's sixteenth riff stepping down to the flat seven and the sixth, the kick and hats on every eighth and no snare.
- **CLIPPED EIGHTH CHORDS UNDER A SINGLE-NOTE LINE:** power chords an eighth on and an eighth off, a whole step up every second bar, a second guitar's single-note line over them. Kick runs of four sixteenths on 1 and 3.
- **FIVE PICKS AND A GAP:** five sixteenths picked and one left out, the cell of six running across the bar line (the song had it in a triplet feel; written here in straight sixteenths, in 4/4). The bass on the first of each five, the kick on the cell, the snare on 2 and 3.

Where a second guitar plays, its notes go on the lane's second track when it has two. Not checked here: how they sound (listening is yours).

## 0.180.0

The options window plays what you highlight, and the arrow keys move through it (you asked).

- **A highlighted option plays at once.** In ARCHITECT's options window (MORE OPTIONS on a lane, and the solo styles), clicking a row now plays it straight away, in time with the song, as HEAR did: in the drums' library grooves the groove swaps as you go down the list. If ARCHITECT wasn't playing, it starts. Closing the window without USE IT still puts back what was there; double-click or USE IT keeps it.
- **Up / Down move through the list** (whatever the group, search or FEEL / ENERGY filter shows), each one heard as you land on it. **Enter** is USE IT. The arrows work straight away when the window opens, and in the search box too.
- The section TYPE window moves with the arrows but doesn't play each type as you pass it (a type rebuilds every lane): HEAR is still there for that.

## 0.179.0

Quicker with a big groove library (you asked: "do all of it so long as it doesn't negatively affect the experience"). Nothing you see or hear is different: the same grooves, the same counts, the same parts, sooner. Timed here with a made-up library of 100,000 grooves (your own disk and folders will give other numbers).

- **The GROOVE FOLDERS tab.** Each folder's count was worked out by going through every groove in it one at a time, every time its row was drawn (a top folder: about 100,000 steps a row, on every scroll). Now both ends of the folder are found by halving (about 17 steps), and each count and each folder's list of subfolders is kept until the library is read again. Your favourites are read once, not once a row. The tab's first drawing went from 113 ms to 12 ms, a redraw with every pack open from 52 ms to 1 ms, a star clicked from 53 ms to 2 ms. A star you mark in ARCHITECT shows on the tab while it's open too. Opening the tab still reads the library's list (about 80 ms here): left as it is, since that's short and doing it in the background would show an empty tree first.
- **The drums lane's short menu** no longer makes all 200 grooves' parts just to show their names (it only needs the names): 114 ms down to 1 ms the first time.
- **MORE OPTIONS opens straight away** with the 200 names. Each groove's feel, energy and picture are made a few at a time while the window is open (about a frame's worth of work at once, so it never stops answering): the one chosen first, then the rows you can see, then the rest. The top line says "MEASURING: n TO GO" until it's done. Opening it went from 58 ms to 37 ms here, where the files were already in memory; on your machine the old way also read 200 files from disk before the window appeared, and that wait is what's gone. The FEEL and ENERGY keys are there from the start; a groove not measured yet joins a FEEL filter when it is. What's made is kept, so opening it again is instant.
- **More groove files kept in memory:** 1,024 (was 256), so going back to a section you've heard doesn't read its 200 files again.

Not done: sorting by feel from PR7-D's own rhythm notes without opening the files. Its notes hold the kick and snare only, so the feel and energy could come out differently from what the groove really plays; making the real ones in the background got the browser open at once without that.

## 0.178.0

Favourite groove folders, and 200 library grooves for each section (you asked: 50 from your favourites, 100 from the rest of Toontrack, 50 from your other packs).

- **Mark folders as favourites, two ways.** The Hub has a new tab, **GROOVE FOLDERS**: your groove library as a folder tree (the folders PR7-D links), each folder with how many grooves ARCHITECT can use in it. Click a folder's star to mark it; everything inside it counts with it (a folder inside a favourite one shows a dim star). Or, in ARCHITECT's drums options, right-click a groove and choose **Mark Its Folder as a Favourite** (or **Unmark**); the list sorts itself again on the spot. Favourites are kept in PR7-S's settings, for every song.
- **200 grooves a section, split 50 / 100 / 50.** The same rules as before (no fills, no left-out styles, 4 to 16 bars, naming the section, best fit to your riff first), then: the best 50 from your favourite folders, the best 100 from the rest of Toontrack, the best 50 from your other packs. A group short passes its places on: favourites to Toontrack, then your other packs; Toontrack (after its own grooves for other sections, as before) to your other packs, then the favourites; your other packs to Toontrack, then the favourites. With no favourites marked, their 50 go to Toontrack (150 Toontrack, 50 others).
- **Automatic prefers your favourites.** Before you ROLL, the groove picked is one from your favourite folders whenever the section has any. ROLL still goes through all 200 in a random order, none again until you've heard them all (so about one roll in four is a favourite). Fills come from your favourite folders first too.
- **The options list shows the three groups:** FAVOURITE FOLDERS, TOONTRACK, YOUR OTHER PACKS, and the drums menu's Library Groove list says how many came from each.

## 0.177.0

The drums lane's options are your library's grooves now (you asked: "if it is selecting 100 riffs from my library why wouldn't I literally hear 100 different options?").

- **The options are the grooves.** While the drums play grooves from your library, the drums lane's style menu and MORE OPTIONS show the section's grooves themselves: up to 100, each with its name, folder, length and tempo, a picture of its first bars, and HEAR / USE IT. Before, the options list showed the section type's drum options, and the library groove played over every one of them, so they all sounded the same. They're grouped TOONTRACK and YOUR OTHER PACKS, with the feel and energy filters and the search as for any options. HEAR plays a groove and puts the one before back if you close without USE IT; USE IT keeps that groove on the section. The menu's short list has Automatic (ROLL goes through them all in a random order, as before) and your favourite and recent grooves, kept apart from the type's options. Turn **Grooves from My Library** off and the type's drum options come back.
- **Fit the Kick to the Riff is off by default.** You hear each groove's kick as the drummer played it. Turn it on in the drums lane's menu when you want the kicks pulled onto your riff. A song or ARCHITECT setting saved before this version opens with it off too (it was on only because that was the old default); once you turn it on it stays on.

## 0.176.0

ARCHITECT opens and closes without the lag (you said there was still a decent amount).

- **Your groove library is labelled once per read, not every time ARCHITECT needs it.** Every groove in PR7-D's library gets labelled by its section words, fills and left-out styles. With your 100,000 grooves that took over a second on the screen's thread. It ran the first time ARCHITECT opened after a song loaded, and again whenever the tempo, style or bar length changed, or PR7-D rewrote its index after checking its folders. Now it happens once, on the background thread that already reads PR7-D's index. After a change only the scores are added up and sorted. Here, the first opening's first paint went from 1.2 seconds to under 50 ms. The list and its order are exactly the same as before; a test checks it for every style.
- **The window is kept when you close it.** Before, ARCHITECT's whole window was built from scratch on every opening and taken down on every closing. On Windows that costs more than on our test machine. Now closing hides it and opening shows it again (its timers rest while hidden). It opens on the block you were on; if that block is gone, it opens on the first block not built, as before. Going back to the Hub still closes it with the song's other tools.

## 0.175.0

Speed, round eight. Three reviewers read the audio thread, the screen and the edit path again. I checked every finding in the code before changing anything, and each change is tested to give exactly what it gave before.

**The screen:**
- **The MIDI editor's playhead** no longer lays out the whole info line and every bar of the ruler on every frame while playing (60 times a second). With many notes selected, that was the biggest cost left in the editor.
- **The arrangement** only sorts the parts that the playhead's strip touches. Before, every track sorted all of its parts 60 times a second.
- **ARCHITECT while it plays** only redraws what the playhead passes over. Before, every frame laid out its header, the song strip and all seven lanes' headers.

**ARCHITECT:**
- **The drums options with library drums on** are worked out once, not 50 to 80 times. While library drums are on, every drums option plays your library's groove, and each one used to generate the riff again to fit it.
- **The TYPE browser** builds only the drums for each type, not every lane (lead and solo included).
- **The chord progressions** for a key, genre and mood are found once and kept. The header looked them up again on every redraw.
- **A block's chords changed:** only the lanes still as built are composed again, and only the tracks whose notes actually move are copied.

**The edit path:**
- **Frozen tracks** are now checked with one quick look on every change. Before, their parts were compared note by note, even on every step of a fader drag.

**Audio:**
- **Starting playback, jumping and the cycle coming round:** each controller's value is now found by looking back from the playhead, not by walking every controller event from the song's start. A drawn CC or pitch-bend lane makes tens of thousands of events, and they were all walked again at every cycle wrap, in the same audio block.
- **The click** stops working through the block once its sound has finished.

## 0.174.0

Speed, round seven: the two look changes you OK'd and the riskier redraw changes left over from 0.173.0.

**The two look changes:**
- **The cycle's tint is drawn solid** in each row instead of as a see-through layer over the whole arrangement (3-4 ms a redraw on a wide window). It looks the same as before: the same colour, over the grid lines too.
- **Notes inside parts sit on whole pixels.** In-between positions made the drawing smooth every note's edges, more than twice the work (46,000 notes: 17 ms down to 7). At normal zoom you won't see a difference.

**Redraws:**
- **An edit to one part redraws only its track's row** (and the folder it's in), not the whole arrangement across your three screens. This covers editing notes or controllers, resizing, muting, and the info line's fields.
- **The MIDI editor isn't redrawn when another track's parts change.** Moving or muting parts in the arrangement redrew the whole editor (52 ms at 200 % across three screens).
- **Muting parts copies only their own tracks' parts.** Before, every track's parts were copied, which also made every row redraw.
- **The transport's screens** (POSITION, TIME, CPU, OUT, TEMPO, SIGNATURE) keep their frames and glass as pictures. Only the numbers are drawn each frame.
- **The EQ window** keeps its grid and its curve as pictures while the spectrum moves between them. The curve is drawn again only when the EQ changes.
- **The Media rack does nothing while it's hidden.** It used to check for scans ten times a second even with the right zone closed.

**Fixed along the way:** a finished MediaBay scan was taken in by whichever of the MediaBay window and the Media rack asked first, and the other one never refreshed. Both see it now.

## 0.173.0

Speed, round six (you asked for another full pass). Three reviewers looked at the audio, the screen, and the edits / ARCHITECT, every finding was checked in the code and measured, and only changes that give exactly the same sound and picture went in.

**ARCHITECT, much quicker:**
- **Section types were built again on every question.** Every time ARCHITECT asked "what types does a chorus have?" it made the whole list of about 280 types afresh, up to nine times per lane. Now each section's list is made once and kept. Opening the TYPE options went from about 1 second to 23 ms, a lane's option menu from 32 ms to under 1 ms, and composing a section's lanes from 10-21 ms to about 0.4 ms. What it writes is identical (checked note for note).
- **The shared options lists** (the FROM YOUR SONGS ones) are made once, not on every call.
- **The melody lane composed six melodies to use one.** Now it composes only the one asked for (the same notes as before, tested).
- **The library-groove pools** were kept for 6 sections, fewer than a song has, so they were thrown away and worked out again all the time. Now 16 are kept.
- **The lane menu** no longer works out every option's music just to show their names.

**Editing:**
- **Linked sections checked on every undo step.** The SECTIONS row compared every linked block's music after every edit (about 2 ms of every 3). Now it skips the check when the song has no linked blocks, or when nothing they're made from changed.
- The PR7-D link no longer copies every track's parts to look at them.

**Audio:**
- **The channel EQ works on both sides at once** (the processor's two-number registers): about 1.6 times quicker on stereo channels, bit for bit the same sound. Channels with no EQ bands on skip it entirely.
- The click's loop runs only while a click is sounding.

**The screen:**
- **Recording no longer redraws the whole window** several times a second: only the take's row, from where it started to the playhead. Before, the arrangement (24-31 ms), the MIDI editor (52 ms) and the track list were all redrawn while you recorded.
- **Waveforms are drawn bar by bar** again: with software drawing, the way 0.164.0 batched them was about 13 times slower on long recordings (31,000 bars: 42 ms down to 3 ms). The picture is the same (at most one shade out of 255 at a bar's anti-aliased edge).

**Not done, and why:**
- Two would change the look slightly, so they're your call: the cycle's tint drawn solid instead of see-through (saves 3-4 ms a redraw), and notes in parts placed on whole pixels (16 ms down to 6 on a busy song).
- Riskier ones left for another round: the MIDI editor and the arrangement redrawing only rows that changed, keeping the transport screens' frames and the EQ window's curve layers as pictures, and the Media rack's timer while it's hidden.

## 0.172.0

The last of the five releases from your 12 songs (round five): the smaller additions. These are shared options, offered in the lane's menu under every section type after the type's own (they're in the option browser's FROM YOUR SONGS group), plus six transitions. Shapes only, our names.

**Riff versions (the guitar lane; the bass's DOUBLES THE GUITAR follows them):**
- **HALF-STEP DROP IN THREES:** groups of 3+3+2, the chord a half step over the root dropping onto the root.
- **SIXTEENTH NEIGHBOURS, CLASH AT THE END:** fourteen sixteenths round the root, then a high minor triad a half step over it rung over the bar line.
- **PEDAL RIFF WITH A CHROMATIC PICKUP:** the root on every other sixteenth, then a pickup onto the chord a major third up.
- **FLAT-FIVE CHORD HAMMERED:** a power chord with the tritone over it in sixteenths for two bars, then a turnaround bar.
- **CHROMATIC QUARTET INTO THE TONIC:** four power chords climbing by half steps into the key's root, a beat each.
- **OCTAVE POWER CHORDS IN 3+3+2:** the root three eighths, the flat seven three, the root two; every second bar ending on the half step over the root.
- **CLEAN HELD CHORD, PUSHED INTO FOUR:** a clean chord held, the change pushed into beat 4.
- **FLAT-THREE OCTAVE BURST EVERY FOURTH BAR:** three bars of the chorus rhythm, then a high octave burst on the key's flat third.
- **RING THE FLAT TWO:** single notes, then the half step over the root left ringing nine beats.
- **HIGH NOTE SEESAW, TWO BARS EACH:** one high note held two bars, the flat sixth and the fifth in turn.
- **FOUR-NOTE CHROMATIC CELL, OCTAVE DYADS:** a low four-note cell falling by half steps, ending on two falling octave dyads.
- **OUT, THEN THE BASS'S ROCKING LINE:** the guitar out for the first half, then rocking between the root and the flat seven.

**Drums:** CRASH ON THE KICKS, RIDE BETWEEN; HAND ON THE BEATS, FOOT ON THE ANDS (the hat by hand on the beats, the hat pedal on the ands); SNARE ON THE DOTTED CHAIN, KICKS BETWEEN; SNARE DOUBLES THE UNISON CELL; BACKBEAT, HAT RUFF EVERY SECOND BAR; CRASH AND CHINA EIGHTHS, SNARE THICKENS; RIDE ON THE DOTTED LINE.

**Keys:** HIGH COLOUR TONE and HIGH TONIC PEDAL, now under every type.

**Transitions (INTO THE NEXT):**
- **UNISON HIT BAR A HALF STEP UNDER:** the last bar everyone hitting together in threes and twos on the chord a half step under, the snare and toms on every hit.
- **A HIT, TWO SILENT BARS, KICK PICKUP:** one hit, silence, then a lone kick on the last sixteenth.
- **TWO STABS AND A SILENT BAR.**
- **HALF-BAR TOM FILL:** the band stops halfway through the last bar, the drums filling the first half.
- **MUTED BREATH BAR:** only a palm-muted root in eighths, a snare on 1 and a hat on 3.
- **HIGH SOFT NOTES, BAND OUT:** four soft high notes held a beat each.

Not checked here: how they sound.

## 0.171.0

Six new bridge types from your 12 songs (round five, the fourth of five releases). Shapes only, our names; under TYPE on a Bridge, Middle 8 or Break block (the interlude and instrumental lists take them too).

- **PEDAL CELL, FALLING TOP, CHORDS IN THE GAP:** power chords on a pedal cell (x--x--x-x-------), a top note falling each bar (fifth, third, second, root), a push from the half step under every fourth bar; from halfway the last hit becomes a high chord in fourths rung in the gap, climbing a step each bar. Drums: soft crashes on the beats, the snare on 3.
- **BASS AND RIDE ALONE, THE GUITAR DRIFTS IN:** the bass's four-bar cell (two bars playing, two empty) and the ride alone; the guitar comes in late with single held notes that clash with the chord (its major third, the half step over the root, the major seventh, the tritone), ending on a chord rung. A china ends every eighth bar.
- **LOW HIT, HIGH MAJOR-7TH DYAD, CHROMATIC CLIMB:** low hits on 1 and its and answered by a high dyad of the major third and seventh, then power chords climbing by half steps in sixteenths every second bar. Drums: the crash, china and kick together.
- **FLAT-SEVEN OCTAVES, SUS TO MAJOR TOP:** octave dyads round the key's flat seven, its top note going from the fourth to the major third, then the root and the half step over it; the next bar the root, the flat seven and the flat six.
- **FLAT-TWO DRIVE TO THE SEVEN:** the power chord a half step over the key's root on every eighth, landing on the flat seven held for the last bar, over a driving beat (the song's file had only the guitar: the bass and drums are ours).
- **GUITAR ALONE: A BAR OF LINE, A BAR RUNG:** one guitar with the band out: a bar of single-note line, a bar of the fifth, third and fifth held, then a power chord rung two bars (or a line bar and a rung bar in turn).

Not checked here: how they sound.

## 0.170.0

Three new post-chorus / interlude types from your 12 songs (round five, the third of five releases). Shapes only, our names; under TYPE on a Post-Chorus, Interlude or Instrumental block.

- **NINTH CLASH IN EIGHTHS:** the root, its ninth and the ninth an octave up on every eighth, in the second half every third eighth's ninth rising to the third, every fourth bar ending on a held tritone; the bass plays a whole step above the guitar's root, rocking a half step in the last two bars of four. Drums: a crash on every beat with the kick on the off-eighths, or the snare on every dotted eighth. Keys: the key's fifth high every two bars.
- **ONE CHORD RUNG OVER THE INTRO BEAT:** one open chord struck and left ringing eight bars (or four), the bass holding the root, over a half-time hat groove or the ride.
- **HELD SECOND CLUSTER, SIXTEENTH PICKUP:** a ninth-and-third cluster held three beats, then a sixteenth pickup of the next chord on beat 4 (the bass with it), over a tom groove with splashes on the beats.

Not checked here: how they sound.

## 0.169.0

Seven new chorus types from your 12 songs (round five, the second of five releases). Shapes only, our names; under TYPE on a chorus block (the hook, post-chorus and interlude lists take the chorus types too).

- **HALF-STEP GRIND IN THREES, HIGH TONIC TREMOLO:** low power chords grinding in three-sixteenth cells, the half step over the root then the root held, every second bar turning on the half step and the fourth; a second guitar holds the key's root high in straight sixteenths. Drums: the kick on every hit of the grind, crashes in sixteenth pairs on 1 and 3.
- **FIXED DISSONANT CHORD, BASS ROCKS UNDER IT:** one dissonant cluster on the key's root (its fifth, sixth and a raised fourth) struck on every beat for the whole chorus, whatever the chords, with a high major-seventh dyad on each bar's last sixteenth; the bass moves under it on whole notes. Drums: a china on the eighths, floor tom accents.
- **LOW CHORD, HIGH CLASH, WALK BAR:** a low power chord answered by a high minor triad a half step over it, every third bar a walk of power chords stepping down by half steps on the pushes. Drums: the new CRASH ON THE KICKS, RIDE BETWEEN (a crash on every eighth with a kick, the ride on the others).
- **RINGING, THEN DRIVING:** four-bar phrases thickening from a rung chord to a syncopated figure to two bars of driving eighths over a half-time kit (it suits chords a third apart, as the song had: put them on the chord track).
- **TONIC BAR, CHROMATIC FALL BAR:** a bar of the key's root on 3+3+2, then a bar of the flat seven falling by half steps, every fourth bar cut at the half; the keys play a high seesaw over it.
- **CALL, AIR, DRIVE:** four-bar cycles: a bar of short-long hits, a bar of air with one soft high chord, two bars of eighths rocking to the half step over the root, the snare and kick interlocking.
- **RING THE OCTAVE OVER A MOVING BASS:** one high octave rung a bar (the key's root, fifth, flat sixth, then an empty bar), the bass doing the moving under a half-time ride.

Not checked here: how they sound.

## 0.168.0

Six new verse types from the 12 songs you uploaded, the first of the five releases for them (then choruses, post-choruses, bridges, and the smaller additions). As always they're read for their shapes only: no song is copied, and the names are ours. Pick them under TYPE on a verse block (they're also under the pre-chorus's list, which takes every verse type).

- **PEDAL STUTTER UNDER OCTAVE THIRDS:** the low root on sixteenths broken up by a high dyad of the chord's third, two octaves apart, with a root-and-fifth pickup into each change. Its second guitar option adds the chords rung over it on a syncopated figure (on a second track when the lane has two). Bass: sixteenth roots with two holes. Drums: a two-bar syncopated kick with open hats or a china on the eighths.
- **CHOKED EIGHTHS, HIGH COLOUR TONE HELD:** two bars of short choked chords on every eighth (root, octave and third, no fifth), then two of a power chord with its top note moving 9, 3, 9. A high note held over each chord: the seventh, then the third (a second guitar, or the keys). A half-time kit with a four-bar kick cycle.
- **BASS RUNS UNDER HELD CHORDS:** one power chord held a bar, a minor sixth on top every second bar and a half step up every fourth, three high notes answering in the second half, while the bass runs sixteenths round the root. Drums: a plain backbeat with a hat ruff every second bar.
- **ONE RIFF, THE KIT CHANGES:** one double-picked riff of eight scale notes, the same every bar whatever the chord; the bass plays it two octaves down in eighths, then sixteenths for the last two bars. Drums: the ride on every sixteenth with kick pairs and a kick-and-snare run into the next section, or a busier kick with a crash on every beat.
- **OPEN OCTAVE BAR, FALLING TRITONE ANSWER:** bars in pairs: an open voicing on the eighths with beat 3 left empty, then a bar stepping down to the flat seven and the tritone. A half-time kit with hats on the beats.
- **PEDAL CELL WITH A HIGH ANSWER:** the low root on a 3+3+2 cell for half the bar, then high notes answering it, falling from the third to the root over four bars. A half-time kit with a few syncopated hats.

Not checked here: how they sound (listening is yours).

## 0.167.0

Two fixes from your reports.

**The MIDI editor's lag:** the soft glow round every note (0.166.0) is gone. Each note had three see-through rounded halos drawn round it on every redraw; on a busy song across your screens that added about half again to every full redraw here, and likely far more on Windows, especially drawing without the graphics card. The notes keep the slightly brighter body and the light line along their top (they cost nothing), and with CHORD GUIDES on they keep the pearl glow they had before 0.166.0.

Also, as a safety net: the arrangement and the MIDI editor only redraw 60 times a second with the play bar standing still (Stationary Cursor) while their kept picture is actually saving work. If it ever has to be drawn whole frame after frame on your screen, they drop back to 30 a second.

Measured here, a full MIDI editor redraw at 5760 px wide and 200 %: 34 ms with the halos, 24 ms without.

**Some automation dots bigger and brighter than others:** those were several points sitting on the same spot (writing automation by moving a control can leave a few within a pixel or two, and two on the same beat where it jumps). Each drew its see-through glow, and the glows added up into a bigger, brighter blob. Points on the same spot on screen are now drawn as one dot. Every point is still there and plays, selects and edits as before; only the drawing changed.

Not checked here: whether the lag you saw is fully gone on your machine (I couldn't reproduce it exactly). If the editor still drags, tell me whether it's while playing, while editing notes or all the time.

## 0.166.0

**The MIDI editor, round two of the scrolling fix, and glowing notes** (you asked for both).

**The MIDI editor while it scrolls under a still play bar (Stationary Cursor):**
- **It's kept as a picture while the song plays,** as the arrangement has been since 0.165.0. Each frame copies the picture and draws only the thin strip that scrolled into view; the keys, the side panel and the play bar stay drawn on top. An edit or a click redraws just its own columns.
- **The scroll is smooth:** it follows the play bar where it's drawn, 60 times a second, instead of the audio's block steps (about 20 uneven jumps a second at your 2048 buffer).
- Measured here, a frame at 5760 px wide and the editor's 200 % size: **25.6 ms drawn whole, 4.1 ms kept as a picture.**

**The notes glow,** like the automation lines: each note has a soft halo in its own velocity colour (orange, pink, red), a brighter body and a bright line along its top. Muted notes don't glow. With CHORD GUIDES on, the halo is pearl white so it stands out from the guide rows. Drum diamonds glow too.

The kept picture was compared with a full redraw at 100 %, 150 % and 200 % display scale, after scrolls of several sizes, a partial redraw and an edit: no difference beyond a shade where a strip meets the picture.

Not checked here: the smoothness on your screens and graphics card, and how the glow looks to your eye at your display's size (screenshots in all three finishes were checked).

## 0.165.0

**Speed, round six** (you asked: fix the three things left from round five). Each was checked against the old way before it went in.

**The arrangement while it scrolls under a still play bar (Stationary Cursor):**
- **It's kept as a picture while the song plays.** Each frame copies the picture and draws only the thin strip that scrolled into view. It used to draw the whole arrangement every frame, across all three of your screens. Anything else that changes (an edit, a click, a selection) redraws just its own columns of the picture. The play bar, the tempo lane's BPM labels and the LOCKED labels are drawn on top, because they stay where they are on the screen.
- **The scroll is smooth and twice as often.** The view used to follow the audio's block steps. At your 2048 buffer that's about 20 jumps a second, unevenly, and it redrew only 30 times a second because a frame was expensive. It now follows the play bar where it's drawn, 60 times a second.
- **The same fixes help the normal view too.** Things that used to be lined up with the screen are now lined up with the song: dashed lines, glow round automation points just past the edge, the round ends of the glowing automation lines.

**Undo:**
- **Each undo step shares every track it didn't change** instead of copying the whole song's notes. The engine's note of what it last built shares the same way, so checking which tracks changed is one look for each untouched track instead of comparing every note. On a song of 30 tracks of 2000 notes, a fader move with an undo step went from about 0.7 ms to 0.06 ms, and a note edit costs about 0.3 ms. The undo history also takes far less memory: a step holds only the tracks that changed.
- **A safety check in the tests:** every recent undo step is checked against its own copy on each new step, undo and redo. Anything that wrote into a kept step by mistake would stop the tests. None did.

**The channel EQ:** each band's filter stages now run together, sample by sample, in full precision. It's about 1.5 times faster with 4 to 12 stages on. The sound changes only by rounding about 100 dB down (the old way rounded between stages; the new way doesn't).

Measured here, before and after:

| | Before | After |
|---|---|---|
| A frame of Stationary Cursor at 5760 px wide | 5 to 7 ms | 0.6 to 1 ms |
| A fader move with an undo step (30 tracks x 2000 notes) | about 0.7 ms | 0.06 ms |
| The EQ with 8 stages, a 2048 block in stereo | 71 µs | 46 µs |

The kept picture was compared with a full redraw at 100 %, 150 % and 200 % display scale, after scrolls of several sizes, a partial redraw and an edit: none of them differ by more than a shade where a strip meets the picture.

Not checked here: the smoothness on your screens and graphics card (the picture is copied the same way on Windows, but I can only time it here).

## 0.164.0

**Speed, round five** (you asked: another optimization pass on the whole studio). Three reviewers read the code (the audio thread, what happens on each edit, the screen). I checked every finding in the code before changing anything, and every change was checked to give the same result as before.

**The audio thread** (fewer chances of a dropout, at your 2048 buffer especially):
- **Each track's MIDI buffer had a fixed size of about 450 events.** Controller ramps are written 128 times a beat, so a track with pitch bend, vibrato and a swell (what the Architect writes for solos) could pass that in one large block. The buffer then grew while the audio was playing. Now each track's buffer is sized for its busiest block whenever its notes change, or when the audio device's block size changes, never during playback.
- **The MIDI input queue** is now made big enough when the audio device starts. Before, it first grew while holding the lock the audio thread waits on.
- **SysEx coming in from a controller** was copied for every track on every block. It's now passed through as it came.
- **The audio thread used to spin at full speed** while it waited for the other cores to finish their tracks (tens of milliseconds behind a heavy instrument). That kept a whole core busy, competing with the helpers and the plug-ins' own threads on your 4-core machine. Now it waits briefly, then sleeps until the last track is done. The sound is the same.

**Editing:**
- **The song file is written in one pass.** The same slow way of adding lines that made the MediaBay's save take minutes was also used for parts and automation lanes. A part of thousands of notes and controller points wrote slowly on every save, backup and track preset.
- **Undo copies only the tracks whose parts changed.** It used to copy every track's notes on every undo.
- **The check for linked SECTIONS copies** used to copy the whole song several times on each undo step. It now copies only the parts inside each block.
- **The check whether PR7-D's song needs sending again** used to write every drum note out as text on every change. It now uses a quick number made from the same notes.
- **Each update** no longer copies every MIDI track's drum map and the chord track just to compare them.

**The screen** (your window spans three screens):
- **Waveforms are drawn in one go per clip**, not one rectangle at a time, and each pixel's position is worked out once.
- **Clicking a track repaints only the rows it changes**: the selected row, and the alternating shades between it and the track selected before. It used to repaint the whole arrangement.
- **The Inspector** (when hidden with F1) and **the Architect's page** (behind its IDEAS tab, or with its window closed) no longer keep updating themselves every frame.

Measured on the test songs here, before and after:

| | Before | After |
|---|---|---|
| The whole window at 5760 px wide | 47 ms | 29 ms |
| The arrangement at 5760 px wide | 17 ms | 10 ms |
| The window at 1500 px | 27 ms | 14 ms |
| Saving a song with 100 MB of plug-in settings | about 1.7 s | about 1.5 s |

The screens were compared pixel by pixel with the last version: identical at 5760 wide, and at most one colour level apart in a few pixels elsewhere.

Not done this round, and why:
- **Finding each track's output and sends by a stored link instead of a search:** a few microseconds a block, with a risk of a link left pointing nowhere.
- **Combining the channel EQ's filter stages into one pass:** about 3% of a core with 30 EQs on, a larger rewrite.
- **A stored picture of the arrangement while Stationary Cursor scrolls it:** the largest screen cost left, and a big change.

Not checked here: your plug-ins and your interface (the audio-thread changes can only be heard and measured on your machine).

## 0.163.0

**The MediaBay at 120,000 files** (you: "the lag is insane and makes it basically unusable"). Measured with 120,000 made-up files, before and after this release:

- **Saving its list took about four minutes.** JUCE's XML adds each new line by walking to the end of the list, so 120,000 files was about 7 billion steps. It saved after every scan, and two seconds after every rating or tag. Now it builds the list in one pass and writes it on a thread of its own, so the window keeps going while it writes. This was the big one: the minutes-long freezes.
- **Typing in the search** searched every file on every key (0.9 s for the first letter). Now each file's search text is made once and kept (only a file whose tags change is made again). The search also waits for a short pause in your typing (about a fifth of a second), and Enter searches at once.
- **Choosing a folder** checked each of the 120,000 files' paths through the disk-path routines (0.4 s). Now it compares text it worked out once.
- **Sorting by name or folder** compared names letter by letter 2 million times (0.35 s and 1.2 s). Now each file's place is worked out once.
- **The Inspector and the attribute menus** looked through every file to find the selected ones. Now they read the selected rows directly.
- **The Media rack** (the right zone) counted every file twice on each paint of its HOME page, and built a line of text for every file when it showed a results page. Now the counts are kept until something changes, and the text is made only for the rows you can see.

(The before/after timings are in the commit and the speed test `"[.perf-mediabay]"`.)

**Rename a file from the MediaBay** (you asked): right-click a result, then **Rename...**. The file is renamed on disk and keeps its extension, rating and tags. You can't rename it over a file that's already there, or to an empty name. The same menu has **Show in Its Folder** and **Remove Its Rating**.

**The family's gradient in place of the flat orange** in the MediaBay and the Media rack: selected rows, the playing file's bar, the headings, the stars, the scan boxes, the waveform, the top line and the rack's tab.

Not checked here: your library itself (the timings are on made-up files of the same count), and Windows' file renaming (a file another program holds open can't be renamed: you get a message saying so).

## 0.162.0

**Eight new solo styles from the solos in your round-four songs** (you asked; shapes only, our own names). The round-three and round-four readers had skipped solos, so four readers went back through every file that had a lead stretch. Most of those songs have no guitar solo; eight do: Stricken, Ten Thousand Fists, So Cold, Awake, Straight Out of Line, I'm Not Okay (I Promise), What I've Done and In Pieces. One style from each:

- **THREES ACROSS THE BLOCKS** (Stricken): one idea per two-bar chord block, repeated exactly and changed at the block line. In order: dotted quarters, dotted-eighth double stops, one note picked in sixteenths for a bar, then a three-note cell looped across the beat. Minor pentatonic plus the ninth, no bends.
- **RIFF-TALK CALL & STAB** (Ten Thousand Fists): a one-bar call answered by fourth dyads and muted ghost hits in the riff's rhythm. Then the call again, its top note a step higher. Then held whole-step bends and a two-note shake, and a two-bar theme on the off-beats to the end.
- **RIFF DOUBLE-STOP, UNISON PEAK** (So Cold): minor-third double stops in the riff's rhythm, then a bend and release. Next a unison bend held three beats, the bent note struck twice, and a fall in three-note cells. The key's minor third held over the last bar.
- **TREMOLO, THEN THE TALK** (Awake): the first half is tremolo picking on the key's tonic, moving on a four-bar cycle. The second half is a bluesy line that comes in on the band's push, says its opening call twice and bends late. Where the instrument's shortest note is longer than a sixteenth, the tremolo is one held note on its tremolo key.
- **RIFF STUTTER BREAK** (Straight Out of Line): a short, hot break with one idea a bar:
  - a bend into the tonic and a blues run down;
  - one note stuttered in the riff's rhythm with ghost hits;
  - an octave dive and swoop;
  - a three-note cell looped;
  - a bar of leaps.

  No rests; it bends up into the high tonic at the end.
- **TWIN THIRDS SINGALONG** (I'm Not Okay): two guitars a third apart from the first note. The second guitar goes on the lead lane's second track; one track plays both.
  - The call: the key's fifth bent a whole step three times, then a fall.
  - The call said twice, with only its tail changed.
  - An answer of turns leaping up to the bent tonic.
  - The one fast run: triplets home onto the chord's third.
- **SWAYING THIRDS THEME** (What I've Done): a small theme in about an octave. Pairs a third apart in eighths rise into a note held on each chord's root. Each time round the chords it comes back the same, and its last bar walks down to the tonic.
- **STILL CELL, MOVING CHORDS** (In Pieces): one falling six-note cell kept at the same pitches while the chords change under it. It stops on the dominant bar for a gallop on one note. Each later round rises a step, with no rests, and it ends on the last chord's root, straight into the next section.

**What these eight have in common**, so they all do it:
- one steady pace, with at most one fast run near the end (no waves of bursts);
- rests of half a beat at most;
- ideas repeated exactly rather than raised and developed;
- the key's scale over every chord;
- whole-step bends only, on long notes;
- one long last note on the key's own note (its tonic or minor third, or the chord's third), not always the last chord's root.

**BY STYLE with the nu-metal guitar style** now plays one of these eight, a different one for each take (ROLL). Rock keeps SINGING BENDS, and your other 92 solo styles are unchanged.

As always, these come from the readers' measurements, not from listening, so play them before you trust them.

## 0.161.0

**The versions that belong to one type, added to that type** (you asked; round four, shapes only, our own names). Each is a new option in its own type's list (after the type's own options; a bass one just in front of LOCKED WITH THE KICK), in the browser's THIS TYPE'S OWN group:

- **INTRO RETURNS, LAST CHORD RINGS** (outro, The Heart of Everything): guitar **THEME, THEN ONE LAST HIT** (the opening theme back, then the band drops away to one chord on the last bar's one); keys **THE HYMN ALONE AT THE END** (from halfway, organ and choir chords held a bar each).
- **DEAD STOP** (Praise): guitar **FOUR EIGHTHS, THEN SILENCE**.
- **HOOK ALONE TO THE END** (Faint, In Pieces): keys **HOOK WITH A ONE-BAR BREAK**.
- **RIFF ALONE, THEN THE BAND**: drums **GHOST NOTES UNDER THE RIFF** (soft ghost snares and hats under the riff alone, the full groove from halfway).
- **RING, THEN ANSWER** (By Myself): guitar **ANSWER THROUGH THREE CHANGES**.
- **DOTTED STREAM** (Angel's Son, Keep Away): guitar **DOTTED, ENDING 3+3+3+3+4**.
- **HELD CHORDS IN 3+3+2** (Heavy): guitar **THREE CHORDS, THEN A HELD BAR**.
- **CHROMATIC CHORDS UNDER A FIXED TREMOLO** (Enemy): drums **DOTTED KICKS, CRASH QUARTERS**.
- **HOOK KEPT, BAND BUILT UNDER IT** (Heavy Is the Crown, Beautiful): guitar **THE BAND IN AT ONCE** (the hook alone, then the whole band together, not in stages) and **CHUG CELL OPENING ON A CLIMB**.
- **KEYS ALONE, THEN RINGING HITS** (In Pieces): bass **IN AFTER THE DRUMS**.
- **OCTAVE-JUMP PEDAL**: guitar **OCTAVE-JUMP PEDAL, FLAT-SEVEN FLIPS**.
- **HOLED SIXTEENTH PEDAL** (The Heart of Everything): drums **KICK ON EVERY NOTE, TOMS IN THE HOLES**.
- **SNARE CARPET BUILD** (Part of Me): drums **SNARE CARPET, NO CRASH**.
- **UNISON ROCKING RIFF** (Licking Cream): guitar **UP A HALF STEP IN 2+1+3**.

**RISING BASS** (a pre-chorus type) is now on the bridge's type list too (All I Need's bridge).

As before, these come from the readers' short notes, so listen before you trust them.

**One thing to know:** under these 13 types, the shared options (FROM YOUR SONGS) after the new ones moved down a place or two. A section saved with one of those shared options chosen under one of these types will open on the option next to it. Pick it again to get it back. Built blocks keep their music until you rebuild them.

## 0.160.0

**Eight bass versions from your songs, in front of LOCKED WITH THE KICK** (you asked; round four, shapes only, our own names). They're on the bass lane's list under every named section type whose bass list ends with LOCKED WITH THE KICK, after the type's own options and just in front of it. LOCKED WITH THE KICK stays last. In the browser they're in FROM YOUR SONGS.

- **DOUBLES THE GUITAR'S HIGH NOTES, OCTAVES DOWN** (I Stand Alone): the bass plays the guitar's top notes, its pings and stabs over the chugs, octaves down, and stays silent under the low chugs.
- **PLAYS ONLY THE HEAD** (Don't Stay): the bass doubles the guitar's first seven sixteenths of each bar, then leaves the rest of the bar to the guitar.
- **KEEPS THE CHORUS RHYTHM** (The Emptiness Machine): the chorus's chord rhythm on one root a bar, for a verse where the guitars drop back.
- **CARVED SIXTEENTH LINE** (Papercut): three, a gap, one, four, a gap. Pair it with the drums' CARVED KICK, CHINA SIXTEENTHS from 0.159.0 and the kick doubles it.
- **EIGHTHS, PICKUP INTO EACH BAR** (In My Remains): root eighths with a three-note pickup walking into the next chord.
- **A NOTE A BAR, FALLING FROM THE KEY'S NOTE** (All I Need): one note a bar, a scale step lower each bar, starting again every four.
- **CHROMATIC EIGHTHS AROUND THE ROOT** (Given Up): eighths circling the root through its half-step and whole-step neighbours.
- **DOTTED FIGURE WITH THE KICK** (Angel's Son).

The two that follow the guitar read whatever the guitar lane is playing, including the riff kinds from 0.158.0 and 0.159.0.

When a type has no guitar for those two to follow (the guitar out, or no high notes), they play a part of their own instead of going silent: the root and its octave on the beats for HIGH NOTES, a short head figure on the root for THE HEAD.

**Two fixes you reported:**
- **The option browser** (MORE OPTIONS..., MORE TYPES..., MORE SOLO STYLES...) now opens as a window of its own, centred on the screen the Architect is on and maximized. It's freely resizable (down to 820 x 480) and has the usual minimise / maximise / close buttons. Closing it works as closing the old box did: a HEAR you tried without USE IT goes back.
- **The style menus are names only.** Every option used to carry its whole description in brackets, which made the menu as wide as your screen, so SOLO STYLE's list opened far off to the left, outside it. Now the lane's style menu, the solo styles, the riff flavours and the TYPE menu show just the names, and each submenu opens beside its menu. What each one does is still in the browser.

**One thing to know about songs saved on LOCKED WITH THE KICK:** a song remembers a lane's option by its place in the list, and the new options now sit where LOCKED WITH THE KICK used to be. A section saved with its bass on LOCKED WITH THE KICK will open on DOUBLES THE GUITAR'S HIGH NOTES, OCTAVES DOWN instead. Pick LOCKED WITH THE KICK again to get it back. Built blocks keep the music they already have until you rebuild them.

## 0.159.0

**45 new versions of styles we already had, from your songs** (round four, the readers' "new versions" lists; shapes only, our own names). Each is a guitar, drums or keys option on the shared lists, so it shows under every named section type, after the type's own options. In the option browser they're in the FROM YOUR SONGS group, and FEEL / ENERGY and the search find them.

**Guitar (21):**
- **CHORDS IN SIXTEENTHS UNDER A FIXED HIGH NOTE** (Enemy): power chords on every sixteenth following the chords, with a second guitar holding the key's fifth high.
- **TRESILLO FOURTH DYADS** (Given Up): fourth dyads on 3+3+2, twice a bar: the bar's chord, then the next.
- **FIXED LOW CLUSTER IN SIXTEENTHS** (Leave Out All the Rest): a low cluster of the key's note, its second and third on every sixteenth that never moves, with the chords rung over it.
- **HIGH TRITONE EIGHTHS OVER RUNG CHORDS** (Praise): the riff's power chords rung, a second guitar's high tritone dyad fixed in eighths.
- **FOURTH DYADS ROCKING A HALF STEP** (Part of Me).
- **CHUGS WITH A SIXTH** (Beautiful): a chug cell of three, gap, three, three, the second group opening on a major sixth.
- **ROOT TO FIFTH IN THE BAR** (Beautiful): the chord for half a bar, then its fifth; every second bar a flat six.
- **RIFF CELL TWICE A BAR** (Forsaken): one cell in each half of the bar.
- **DYAD STREAM, ROOT STEPPING EACH BAR** (Bender): the key's note and its tritone on the sixteenths with a hole every eight, a whole step lower every other bar.
- **SIXTEENTH PEDAL OVER LATE HITS** (Bender): one guitar's low sixteenth pedal seesawing a whole step, the other hitting the and of 2 and 4.
- **RUNG SYNCOPATION, TONIC AND HALF STEP** (Don't Stay).
- **DOTTED CHORDS, HIGH OCTAVE FIGURE** (Awake): chords on 1, the and of 2 and 4 with a half-step pickup, then a second guitar's high octaves from halfway.
- **PEDAL WALL, CHORDS MOVING ON TOP** (Bender): full chords on every sixteenth over the key's fixed low note, the upper chord following the progression.
- **ONE-NOTE SCRATCH RHYTHM** (With You): one muted note, a broken pattern of ten to twelve hits drawn again every bar.
- **PEDAL-TOP FINGERPICKING** (Angel's Son): the same top note on every other sixteenth, the root and third under it.
- **FIXED FIGURE OVER HALF TIME** (Somewhere I Belong): a high three-note figure that keeps its notes over every chord, a second guitar ringing the chords.
- **TWO GUITARS IN TWO RHYTHMS** (Somewhere I Belong): eighths in one guitar, 1-2-2&-3-4-4& an octave up in the other.
- **ROCKING UP A STEP IN THREES** (Straight Out of Line): the root and the step above in groups of three across the beat.
- **UNISON CELL ACROSS THE BAR** (Bender): a twelve-sixteenth cell running across the bar lines.
- **DOUBLE HITS WITH SCRATCHES** (One Step Closer).
- **PEDAL IN THREES, CLIMBING** (Black): a soft pedal, every third note higher and climbing a step every two bars.

The ones with a second guitar put it on the lane's second track when you give the guitar lane two (Hub > ARCHITECT TRACKS). A type's DOUBLES THE GUITAR bass follows whichever you choose.

**Drums (12):** DOTTED KICK CHAIN, CRASH QUARTERS (Enemy); PULSE, SNARE CREEPS IN (Iridescent: four on the floor, the snare entering by quarters of the section); SPLASH QUARTERS, SNARE ON THREE (Part of Me); LOOP AND SIDESTICK SIXTEENTHS (Leave Out All the Rest); DISPLACED SNARE, RIDE BELL (I Stand Alone); BROKEN BEAT, CRASH EIGHTHS (I Stand Alone); LAYERED DOUBLE KICK (Whatever); THE STOMP JOINS (Castle of Glass: kick and floor tom together, a soft snare on 2 and 4); CARVED KICK, CHINA SIXTEENTHS (Papercut); QUARTER HATS, BUSY KICK (In My Remains); TOM GROOVE, SNARE ON THREE (Bender); SNARE ON THE A OF TWO, CRASH EIGHTHS (Lying From You).

**Keys (12):** FIXED TOP, ROOT UNDER IT (In Pieces); FALLING FOUR-NOTE CELL (In Pieces); CHOIR STABS ON THE ACCENTS (The Heart of Everything); STRINGS QUARTER, EIGHTH, EIGHTH and STRINGS DOTTED-QUARTER LINE (The Heart of Everything); HIGH STAB HOOK, FIXED (Heavy Is the Crown); FIVE-NOTE CHORDS ON ONE AND THREE (In My Remains); HIGH STRINGS MOTIF (Faint); TONIC AND STEP SIXTEENTH LOOP (With You); PIANO TRIADS ON THE QUARTERS (Bleed It Out); TONIC EIGHTH PULSE (Faint); PAD CHORDS IN HALF NOTES (Given Up).

**What isn't in this release:**
- The bass versions (DOUBLES THE PINGS AN OCTAVE DOWN, BASS PLAYS ONLY THE HEAD, BASS KEEPS THE CHORUS RHYTHM). Every bass list ends with LOCKED WITH THE KICK, and saved songs remember that option by its place in the list, so anything added after it would have to be put in front of it. I can do that if you want them.
- A few that only make sense inside one type (INTRO RETURNS with the hymn, DEAD STOP as four eighths, RING, THEN ANSWER through three changes, DOTTED STREAM ending 3+3+3+3+4). I can add those to their own types.
- Some were already covered by what we have (the readers said so), and the keys and transition ones they listed came in 0.154.0 and 0.155.0.

All of these come from the readers' short notes, not a bar-by-bar reading, so they're our reading of each name. Listen before you trust them.

## 0.158.0

**Six riff kinds from your songs as guitar options** (round four; shapes only, our own names). They're on the guitar lane's list under every named section type, after the type's own options, in the browser's FROM YOUR SONGS group:

- **CHUGS, THEN THREE CHORDS:** muted chugs on the root for half a bar, then three ringing power chords (the root, the minor third, the fourth) at 3+3+2 sixteenths.
- **HIT, THEN BURSTS ON TWO AND FOUR:** a power chord on 1, then muted sixteenth bursts filling beats 2 and 4. Beat 3 stays open.
- **PUSHED POWER CHORDS WITH A FLAT-TWO STAB:** power chords on 1 and the and of 2, a short stab a half step up, then the next chord pushed onto the and of 4 and held over the bar line.
- **ROOT TWICE, TRITONE PUSHED IN:** the root struck twice, then a tritone dyad pushed in on the and of 2 and rung, the same again in the second half.
- **SUS2 SPLIT BETWEEN TWO GUITARS:** one chord split between two guitars, one playing root and fifth, the other the second, fifth and octave. Put the guitar lane on two tracks (Hub > ARCHITECT TRACKS, your left and right guitars) and each guitar gets its half. On one track you hear both together.
- **TONIC WALL UNDER MOVING CHORDS:** a wall of muted sixteenths on the key's tonic that never moves, with the chords changing over it as rung triads on 1 and 3.

When a type's bass is on **DOUBLES THE GUITAR**, it now doubles whichever of these riffs you've chosen, and the kick options that follow the guitar follow it too. That was why 0.145.0 left the guitar out of the shared lists, and it's fixed now.

These six were built from the readers' short notes on your songs (Greed, The Howling, Praise, By Myself, Bleed It Out), not from a bar-by-bar reading, so they're our reading of what each name describes.

**Two browser fixes:**
- The groups on the left now follow their set order (BY STYLE, then BENDS, MELODIC... for solos).
- Solos used to read almost all BROKEN / CALM. Now a line only counts as broken when it's off the sixteenth grid (triplets, sextuplets), and its busyness counts only the bars it plays. Each solo's picture shows its busiest two bars, not the first two, where most solos are still resting.

## 0.157.0

**The same short menus and browser for TYPE, the solo styles and INTO THE NEXT** (the second half of the option picker you chose).

- **TYPE in ARCHITECT:** the menu now shows STANDARD, the type you're on, your ★ favourites and the last four types you used. **MORE TYPES...** opens the browser with every type for that kind of section (a chorus has about 46), in groups: CHORUS TYPES, VERSE TYPES, RIFF TYPES and so on. Each type's FEEL and ENERGY are measured from the drums it writes (the library grooves are left out of that, or every type would measure the same). The browser draws two bars of those drums. **HEAR** tries the type with your lanes and puts the old one back if you close without **USE IT**. On a block that's already built, HEAR is hidden, because changing a built block's type rebuilds its music.
- **Solo styles:** the lead lane's **Solo Style** submenu now holds the style you're on, your favourites and the recent ones. **MORE SOLO STYLES...** opens all 92 in the browser, grouped by their main technique: BENDS, MELODIC, FAST RUNS & CELLS, TAPPING & LEGATO, TREMOLO & TRILLS, WHAMMY & SQUEALS, OTHER. Each solo's feel and energy are measured from the solo it writes, and HEAR tries it.
- **INTO THE NEXT** (the block menu and the block editor) and the block menu's **Type** list are now in groups. The 62 transitions are sorted into STOPS & SILENCES, SHORT BARS, ROLLS & BUILDS, WALKS & SLIDES, DROP-OUTS, HELD CHORDS and HITS TOGETHER, each its own submenu (or a heading in the block editor's list). Transitions only change a block's last bar or two, so there's no feel to filter by. The groups do that job here.

The groups are our own sorting, made from the words in each name, so a few could sit better elsewhere. Tell me which and I'll move them.

## 0.156.0

**A shorter style menu and a browser for every option** (you chose mock-up D with C's feel filters). The lanes' option lists had grown to 30 and more, so each lane's style key in ARCHITECT now opens a short menu:

- **Automatic**, then the section type's own options (or the lane's styles when there's no type).
- **★ Favourites and Recent**: the options you've starred and the last four you used on that lane.
- **MORE OPTIONS...** at the bottom opens the option browser with everything. The rest of the menu (Sync To, the library grooves, the riff flavours, the solo style...) is where it was.

**The option browser:**

- **Groups on the left with counts:** ★ FAVOURITES, RECENT, EVERYTHING, THIS TYPE'S OWN, FROM YOUR SONGS, STYLES.
- **A search box** that looks through every group (any word of a name or description).
- **FEEL keys** (STRAIGHT, HALF TIME, DOUBLE TIME, BROKEN) and **ENERGY keys** (CALM, MEDIUM, HEAVY): one of each at a time, clicked again to let go.
- **The chosen option's details:** what it does, its feel and energy, and its first two bars drawn (a drum grid of cymbals, snare, toms and kick, or a small piano roll for the other lanes).
- **HEAR** plays it with your other lanes. If you close the browser without **USE IT**, the lane goes back to what it had. Double-click a row to use it. Click a row's star (or ★ FAVOURITE) to keep it in your favourites, which stay between sessions.

The feel and energy are measured from the notes each option writes, not labels anyone typed in, so treat them as a guide. Fills (the last beat of a bar, the last bar of a phrase) and ghost notes don't count. ELECTRONIC HALF-TIME LOOP still reads as straight because its backbeat is a clap.

Next, 0.157.0: the same browser for TYPE, INTO THE NEXT and the solo styles.

## 0.155.0

**Eleven more drum options and fifteen more keys options from your 54 song files** (round four, shapes only; our own names). Like 0.145.0's, they're offered under every named section type, after that type's own options, so the songs you've built keep their choices. Pick one from the drums or keys lane's style menu in ARCHITECT.

- **Drums:** HIP-HOP BREAK, SNARE ON TWO AND THE AND OF THREE, KIT ON ONE AND THREE, SNARE MARCH, CRASH EVERY BAR, SOFT SNARE QUARTERS, CRASH QUARTERS BUILD, OFF-SIXTEENTH SNARE, BREAKBEAT, FOUR ON THE FLOOR, CRASH ON TWO THREE FOUR, HIP-HOP BACKBEAT WITH A GHOST, PEDAL HAT SIXTEENTHS UNDER THE BEAT.
- **Keys:** ONE-NOTE SIXTEENTH LOOP, ECHOING PLUCK, DYAD PULSE IN SIXTEENTHS, RIGHT HAND AFTER THE DOWNBEAT, LEFT HAND ON TWO AND FOUR, HALF-BAR BROKEN CHORD, SYNCOPATED PIANO FIGURE, STRINGS EIGHTHS OVER A HELD PAD, TWO SYNTHS IN CALL AND ANSWER, OFF-BEAT SYNTH STABS, STRINGS SIXTEENTH PEDAL IN THREES, CHOIR STABS ON THE DOTTED GRID, TRIAD ARPEGGIO IN SIXTEENTHS, HIGH STAB ON TWO AND FOUR, FIXED HIGH DYAD IN SIXTEENTHS.

Four of these were already options inside one or two of 0.147.0's verse types (HIP-HOP BREAK, SNARE ON TWO AND THE AND OF THREE, SOFT SNARE QUARTERS, ONE-NOTE SIXTEENTH LOOP); now every type has them. BREAKBEAT here is a classic break, not the beat of 0.148.0's BREAKBEAT UNDER HELD CHORDS (that one stays with its chorus type). Two ideas were left out: the twelve-eight ballad beat (it needs a triplet feel, and you'd rather keep everything in straight 4/4), and "the kit only on the band's hits" (an option on the shared list can't see what the guitar plays, so it would be guessing).

## 0.154.0

**27 more transitions from your 54 song files** (round four, read for their shapes only; our own names). They're in INTO THE NEXT on every block of the SECTIONS row (right-click a block, or its editor), after the ones from 0.144.0. Each one only changes the end of its block, and the melody is never touched:

- **Stops and silences:** THREE BEATS OF SILENCE, CUT AT THE HALF BAR, PUSHED STOP (the next bar's hit pushed onto the and of 4 and held), STOP, THREE-SNARE PICKUP, DOTTED HITS, THEN A SILENT BAR.
- **Hits together:** UNISON SYNCOPATED BAR, UNISON SIXTEENTHS BAR, THREE STABS AND A HOLD, TWICE, TWO HITS AND TOMS, HITS ON TWO AND THREE, TOMS UNDER, SIX-SIXTEENTH TURNAROUND, HALF-STEP BURST BAR, GALLOP BAR, SNARE ON THE ANDS, SIXTEENTH SWELL, CUT SHORT.
- **Held chords:** CHORD ON ONE, SNARE PICKUP, TRITONE HIT, RUNG BAR, HELD BAR, DRUMS PICK UP, TIMPANI ROLL (the floor tom rolling under the held chord), TOM RUMBLE BARS, STRINGS CLIMB, TOM ROLL.
- **Drop-outs:** CLAP BREAK, RIFF ALONE, TWO BARS, DROP TO KEYS AND LEAD, DROP TO CLEAN, SNARE BUILD, HIT ON ONE, BASS FIGURE (the bass alone walking up into the next chord), HIT, THEN MUTED EIGHTHS IN, RISER INTO THE NEXT (the guitar tremolos the next chord's root while the crashes swell).

Two of your songs' transitions were left out because we already have them: BREATH (two beats) is our BREATH, and the riff cut at the half bar became CUT AT THE HALF BAR beside our RIFF CUT SHORT.

## 0.153.0

**Automation lines glow** (you asked, from PR7-K's envelopes). A lane that's playing back draws its line as neon in the track's colour: soft halos around a bright line, with a hot, paler core. Under the line, a wash of the colour fades to nothing at the lane's foot. The points are glowing dots on the line. Selected points stay pearl white circles, so you can still tell them apart. In Trim, the curve that plays glows too. A lane that isn't playing back (R off, or the lane muted) stays plain grey, so you can see at a glance what's heard.

## 0.152.1

**THE COMPOSER is now ARCHITECT, and F7 opens it** (you asked). Every place the name showed is renamed: the window's title, the key on the chord pads and in IDEAS, OPEN IN THE ARCHITECT in a block's editor and menu, ARCHITECT TRACKS in the Hub, and the tooltips. **F7** opens ARCHITECT straight away (it was free); pressed again it brings the window to the front. It's also in KEYS as Window > Open Architect, so you can move it to another key or a Stream Deck button. Your settings and songs carry over: only the names on screen changed.

**SEVEN-BAR CYCLE (from The Ghost Woman and the Hunter) put right** (you told us how to tell the parts apart). The verses are the clean picked figure over the low A, now with the type CLEAN VERSE, so the composer writes them without the heavy guitars. The choruses are the seven-chord cycle, heavy, typed DRONING, whose drums open up on the cymbals. Your MIDI file couldn't show this: it has one guitar on a distorted sound the whole way and the same hi-hat beat everywhere.

## 0.152.0

**BLUEPRINTS: a song's whole layout as a preset to start from** (you asked: "choose specific songs and we create their section layout as a template ... like we do with expansion rigs"). BLUEPRINTS is a new key on the SECTIONS row (also in the row's right-click menu and in KEYS as Window > Blueprints).

The window lists our ten on the left. Pick one and you see:
- its blocks drawn as the SECTIONS row would show them;
- its description, tempo and length;
- each block's type, the transition into the next block, and its chords in the key you pick.

The controls:
- **KEY:** starts on the blueprint's own key; change it and the chords move with it.
- **CHORDS:** on, the blueprint's chords go onto the chord track inside the row; off, the chord track is left alone (your choice: "carry chords but give the option to turn the chords off").
- **TEMPO:** on, the song takes the blueprint's tempo.
- **USE IT:** lays out the SECTIONS row from bar 1: names, lengths, linked copies (edit one chorus and the other choruses change), section types and transitions, with the song's key set. If the row already has blocks, it asks before replacing them. The music already in the song isn't moved. One undo step.
- **SAVE THIS SONG'S SECTIONS AS A BLUEPRINT...:** keeps your own row as a blueprint, saved as a .pr7blueprint file in Documents/Paragon PR7-S/Blueprints. Your blueprints are listed after ours, and DELETE removes them (ours can't be deleted).

**Our ten, from the songs you chose.** Each form was read from your files for its layout only: sections, bars, repeats, chords as steps of the key, tempo. No notes were taken. The names are ours:

| Blueprint | Song | Tempo, key | Bars |
|---|---|---|---|
| STADIUM BUILD | Edge of the Earth | 110, F minor | 122 |
| SEVEN-BAR CYCLE | The Ghost Woman and the Hunter | 100, A minor | 72 |
| RAP VERSE, SUNG HOOK | Papercut | 75, C# minor | 58 |
| QUIET VERSE, LOUD RETURN | The Emptiness Machine | 91, D minor | 74 |
| RIFF BOOKENDS | Remember | 82, C# minor | 84 |
| PIANO HOOK FIRST | Call Me When You're Sober | 93, E minor | 82 |
| CLEAN INTRO, LONG CLIMB | Enter Sandman | 120, E minor | 169 |
| CLEAN VERSE, HEAVY CHORUS | Until It Sleeps | 115, G# minor | 126 |
| RIFF-LED LIFT | At the End of August | 99, A minor | 91 |
| STILL VERSE, HUGE CHORUS | Circle With Me (from the tabs) | 103, Ab minor | 100 |

Where the songs leave 4/4, the layouts were kept in 4/4 (your rule):
- Remember's odd-metre verse bars count as whole bars.
- Until It Sleeps' 6-beat refrain phrases are laid out as 12 bars.
- At the End of August's 2/4 stops are a STOP into each chorus.
- Circle With Me is written at 206 in half time, so it's laid out at 103 with half the bars.

Our guesses:
- **Section types:** each block's section type is our pick for its character, and its chords are read from power chords: where a chord's third isn't played, the key decides major or minor.
- **The C chords in Edge of the Earth** could be minor or major.

## 0.151.0

**Eight intro types and four outro types from your 54 new songs** (round four, the fifth group). The intros are in the intro's TYPE menu after KEYS ALONE, THEN THE RIFF; the outros in the outro's (and ending's, tag's, coda's) after TOM WALL UNDER THE LAST CHORD. Each writes the guitar, bass, keys and drums, two options a lane; the bass's last is LOCKED WITH THE KICK. Shapes only, our names.

Intros:
- **SNARE-ROLL GROOVE, THE BAND JOINS:** the drums alone with the snare on every sixteenth, then the riff, then octaves in sixteenths over it, a stop halfway through the last bar. (Don't Stay)
- **HYMN, THEN DOUBLE KICK UNDER IT:** organ chords alone with a timpani roll (the floor tom) at their end, then a hit on each one and a four-sixteenth pickup over the kick on every sixteenth. (The Heart of Everything)
- **QUARTER STRUMS OVER AN OFF-SIXTEENTH SNARE:** full chords strummed on the beats with a high tone on 2, the snare off the sixteenths over the pedal hat, the bass out. (Denial)
- **SIDE STICK AND HATS ON THE RIFF:** no kick or snare, the side stick and closed hats exactly on the riff, a shaker in sixteenths. (Part of Me)
- **HAND PERCUSSION ALONE, THEN THE RIFF:** claps, tambourine and cowbell alone, then the muted riff, then the kit and the bass. (Given Up)
- **ONE CHORD STRUMMED 3+3+3+3+4, RIFF JOINS:** the key's chord strummed on 3+3+3+3+4 alone, then the low riff and the bass under it. (Keep Away)
- **RIFF ALONE, SIXTEENTH ROOT PEDAL JOINS:** the riff alone, then the bass's root in sixteenths, then the hats with the snare on 4, then the kick. (One Step Closer)
- **SWELLS, THEN A FIXED HIGH FIGURE, THE KIT LAST:** clean chords held three beats, then a fixed high three-note figure with bass eighths, the hats from a quarter in, the kit last. (Somewhere I Belong)

Outros:
- **BURSTS OFF THE BEAT TO THE END:** bursts of five sixteenths off the beat with high octave stabs between them, ending on one burst held, the kick and a crash on the bursts. (Trust)
- **BASS RIFF ALONE TO THE END:** the bass alone on its riff, everyone else out (or one chord held over it, a kick on each one). (Keep Away)
- **CALL BAR, ANSWER BAR, CUT:** a bar of doubled hits answered by a bar of eighths, the last bar cut after beat 2. (Somewhere I Belong)
- **OSTINATO AND BEAT TO THE END:** a two-note keys figure on every eighth and a plain beat to the end, the band out; or the figure alone for the last quarter. (What I've Done)

Left out: the readers' FADE BY VELOCITY (a fade every lane would get, not a type of its own).

## 0.150.0

**Fourteen bridge types and four breakdown types from your 54 new songs** (round four, the fourth group). The bridges are in the bridge's TYPE menu (and the middle 8's, break's, instrumental's) after DRUMS DROP OUT, THE BAND CARRIES; the breakdowns after KEYS ALONE, THEN RINGING HITS. Each writes the guitar, bass, keys and drums, two options a lane; the bass's last is LOCKED WITH THE KICK. Shapes only, our names.

Bridges:
- **PARALLEL CLASH OVER THE BASS:** the bass alone round its root in eighths, then a three-note clash a half step over it on every eighth, over half time with crash eighths and a snare roll to end. (Given Up)
- **ORCHESTRA ALONE, THEN THE WALL:** strings and choir alone for the first half, then root sixteenths on guitar, bass and keys with kick pairs in threes. (The Heart of Everything)
- **SNARE CARPET OVER THE FLOOR:** the guitars and bass out, a one-note keys loop, the snare on every sixteenth but one over four on the floor, piano from halfway, kick eighths at the end. (In My Remains)
- **LONG PULSE BUILD:** the kick on every beat, the snare coming in by stages (a pickup, eighths, sixteenths), a high dyad in eighths with the key's fifth fixed on top. (Iridescent)
- **PAIRS EVERY THREE UNDER A HELD CHORD:** low pairs every three sixteenths under a high chord held, the kick on the pairs, a tom fill to end. (Forsaken)
- **THE HOOK'S RHYTHM ON LOW CHORDS:** power chords on the hook's rhythm, two bars on the key's root and two on the half step over it, then the chords in eighths. (Heavy Is the Crown)
- **DOUBLED HITS ON ONE AND TWO, THEN HOLD:** doubled hits on 1 and 2 with the fifth under, then the chord held; bars 5 and 6 without the snare. (Somewhere I Belong)
- **BURSTS OF FIVE, LAYERED:** bursts of five sixteenths, then fours, then a 3+3+3+3+4 strum laid over them, the backbeat coming in with it. (Keep Away)
- **BELL GROOVE UNDER A TWO-CHORD DRONE:** root, fifth and ninth rung on the key's root and its flat third in turn over a ride bell groove. (I Stand Alone)
- **HIGH CHROMATIC FALL OVER THE CHUG CELL:** the bass alone on a chug cell, then two high notes falling a half step each half bar, the snare only mid-bar. (The Howling)
- **TRIBAL TOMS, DOTTED OCTAVES:** no snare or cymbals, tribal toms over the kick, root octaves on two figures in turn, high tones on the dotted quarters. (Denial)
- **UNISON STABS OVER HATS ONLY:** everyone stabbing root octaves together over only the hats, three hits to end. (New Divide)
- **EIGHTHS WITH AIR AT BOTH ENDS:** bars in pairs, power chords in eighths, then eighths from beat 2 to the and of 3 only. (Faint)
- **ARPEGGIO UP AN OCTAVE, BASS STEPPING DOWN:** the drums out, an arpeggio an octave up, the bass falling a scale step a bar, a snare pickup to end. (All I Need)

Breakdowns:
- **HALF-BAR CHUGS, HALF STEP EVERY FOURTH:** low chugs in the first half bar, every fourth bar a half step up, the kick doubling them, crashes after. (From the Inside)
- **PAIR STABS, THEN THE THREES:** pair stabs on 1 and 3, then tremolo chords with the snare and kick in threes against each other, an octave tremolo on top. (Wasteland)
- **QUIET FALLING CELL OVER A LAMENT BASS:** the drums out, a quiet three-note cell falling a step a bar over a lament bass (root, flat seven, flat six, five). (The Howling)
- **HIGH NOTE TREMOLO OVER A HALF-TIME CHUG:** a low unison chug over half time, a high ninth tremolo-picked over it, tom pickups. (Enemy)

**Fixed:** 0.147.0's HELD CHORD A BAR, TWO HITS EVERY FOURTH had a guitar option named like an older type's (HELD TWO BARS), so the older one's part played in its place: it's RUNG TWO BARS AT A TIME now and plays its own (one power chord rung two bars at a time). Songs keep their choice.

## 0.149.0

**Six pre-chorus types and three post-chorus / interlude types from your 54 new songs** (round four, the third group). The pre-choruses are in the pre-chorus's TYPE menu after OCTAVES ROCKING TO THE TRITONE; the post-choruses are in the post-chorus's and interlude's after SNARE ONLY ON FOUR AND FOUR-AND. Each writes the guitar, bass, keys and drums, two to four options a lane; the bass's last is LOCKED WITH THE KICK. Shapes only, our names.

Pre-choruses:
- **STOP BARS IN TURN WITH THE RIFF:** a bar of the riff, then a bar stopped on one hit, in turn. (Forsaken)
- **MARCHING SNARE OVER HELD CHORDS:** no kick or cymbals, a soft snare figure under whole-note chords rising, stopping halfway through the last bar. (Heavy Is the Crown)
- **DRUMS OUT, KEYS PULSE AND PUSHES:** the kit out, the keys pulsing eighths with the guitar pushing into each change. (The Emptiness Machine)
- **SIXTEENTH ROOTS STEPPING DOWN:** one root a bar in sixteenths, falling down the scale, then bursts of six and five, then high clashing stabs. (Trust)
- **SIDESTICK DROP:** the kick on the 3+3+2 anchors with a side stick, everything stopping after the and of 2 in the last bar. (Figure.09)
- **HIGH PEDAL IN 3+3+2 OVER A MOVING BASS:** a high note picked in 3+3+2 while the bass moves under it. (P5hng Me A*wy)

Post-choruses / interludes:
- **OFF-BEAT LOW DYADS UNDER A HIGH DRONE:** low root-and-fifth dyads on the off-beats, a high note held over them. (Denial)
- **CLAPS AND ONE GUITAR:** claps on every beat, no kick, one guitar playing the riff. (Bleed It Out)
- **BASS RIFF ALONE UNDER A HELD HIGH NOTE:** the bass's riff alone with one high note held over it. (Moon Baby)

## 0.148.0

**Eleven chorus types from your 54 new songs** (round four, the second group). They're in the chorus's TYPE menu after FOUR EIGHTHS, THEN A PUSH. Each writes the guitar, bass, keys and drums, two to four options a lane; the bass's last is LOCKED WITH THE KICK. Shapes only, our names.

- **ACOUSTIC STRUM CHORUS:** full chords strummed in sixteenths (x==x-xx==x-xxxxx), whole-note bass, strings on the root. Its drums are the song's escalation: none, toms alone on 3+3+3+3+4, toms over four on the floor, then a dotted kick with a backbeat. (Angel's Son)
- **BURST & HOLD, THEN A CARPET IN 3+2+3:** four bars of a sixteenth burst into a held chord (the snare and crash only on 4), two bars of 3+2+3 chords over kick sixteenths, two bars of a half-time riff. (Forsaken)
- **BREAKBEAT UNDER HELD CHORDS:** a double-time broken beat (or its thinned form, the kick only on 1) under a fixed four-note keys ostinato and a clean 3+3+2 figure. (Breaking the Habit)
- **STOMP IN 3+3+2:** every lane on 3+3+2 over a kick and floor tom stomp with a soft snare on 2 and 4; or an octave wall over it. (Castle of Glass)
- **FALLING PUSHED CHORDS:** two root chugs on 1, then power chords pushed onto the ands of 2, 3 and 4, each a scale step lower. (Whatever)
- **HITS, THEN A WALL THE BASS LEAVES:** two stabs, then a sixteenth wall; the bass only on the stabs; a crash and splash on the eighths. (Lying From You)
- **RING THE ONE, RUN THE REST:** an open chord rung on 1, chords running down the scale through the bar, the half step under the root pushed on the and of 4, a china on the quarters. (Greed)
- **BASS SIXTEENTHS, GUITARS OUT:** root sixteenths on the bass, a fixed-top keys ostinato, a hip-hop break; the guitars out, stabbing the off-beats or in a wall (use them in that order, one per chorus, to make the choruses grow). (In Pieces)
- **THREE CHORDS, THEN A HELD BAR:** three chords on 1, the and of 2 and 4, the next bar holding the last; the snare only on 3, two kicks into the next pair. (Heavy)
- **HELD CHORD WITH A RINGING TOP, BUSY KICK:** the chord struck and held with its ninth ringing on top, pushed into the next on the and of 4, over a busy kick, ride bell and a china on 4. For slow songs. (Wasteland)
- **CHANGES ON THREE:** open eighths with each chord arriving on beat 3 (a passing chord on beat 2 every other bar) over four on the floor. (Burn It Down)

Where a chord moves down a step from the low string's root, it's written from the octave: the 7-string's low A has nothing under it.

## 0.147.0

**Eleven verse types from your 54 new songs** (round four, the first group: verses, then choruses, pre/post-choruses, bridges and breakdowns, intros and outros, transitions, then the options and new versions of styles we have). They're in the verse's TYPE menu after MUTED PEDAL, ACCENTS IN THREES (and in the pre-chorus's, after its own). Each writes the guitar, bass, keys and drums together, with two or three options a lane; the bass's last is always LOCKED WITH THE KICK. Shapes only, our names; the songs are named here as where each came from.

- **HOOK OVER THE BEAT, GUITARS OUT:** the guitars out (or only a pickup chord every fourth bar), a keys hook fixed over every chord (the key's root and fifth in eighths, or the key's triad stabbed on 4+2+4+2+4), whole-note bass or pickups only, a sparse backbeat or the snare on 2 and the and of 3. (Heavy Is the Crown, What I've Done, By Myself)
- **SEQUENCER VERSE, NO KIT:** one chord held three bars, an arpeggiator, whole-note bass, only clicks for drums (or the kick on the quarters with toms, no snare). (New Divide)
- **HALF-STEP DROP PAIRS:** two-sixteenth stabs on 1, the a of 2 and 4, the chord a half step above dropping onto the root, the bass on its own sixteenth riff; or power chords on the 3+3+2 anchors with a flat-two burst. (Denial, Figure.09)
- **TOM BURST WITH THE CELL, THEN SILENCE:** three hits a dotted eighth apart with the toms rolling under them, then a silent bar. (Awake)
- **TWO-NOTE SEESAW IN EIGHTHS:** a high chord tone and the fifth under it in turn, climbing each half bar, over a two-bar bass and kick riff, the snare on 3 (or a side stick and hats on the riff). (Part of Me)
- **OFF-BEAT STABS WITH THE SNARE:** short chords on every off-eighth, the snare with them, a keys ostinato over; or a hip-hop break. (In Pieces)
- **TRILL HOOK OVER HATS:** a high two-note trill alone over a hats-only groove, or over a low chug cell. (Beautiful)
- **HELD CHORD A BAR, TWO HITS EVERY FOURTH:** a chord rung each bar over a double-kick groove; every fourth bar two hits and a snare and tom fill. (Whatever)
- **STRINGS ALONE VERSE:** the band out, strings over a pad walking down a step a bar; a kick and tom on 3 at the end. (Forsaken)
- **TREMOLO LINE IN GROUPS:** a single-note line, each note a sixteenth burst in groups of 4, 3, 3 and 6, over root sixteenths. (Wasteland)
- **RIFF BARS AND THIN BARS IN TURN:** two bars of a chug cell, two thin bars, a tom rumble every fourth pair. (The Howling, its 6/8 riff as straight 4/4)

The 12/8 ballad feel two songs have is left out, as you chose: everything stays in straight 4/4.

## 0.146.0

**The five guitar ideas from your 61 songs as verse types of their own** (you asked, after 0.145.0 left them out of the option lists). They're in the verse's TYPE menu after BASS GROOVE, GUITAR SQUEALS (and so in the pre-chorus's too, which takes the verse's types after its own). Each writes the guitar, bass, keys and drums together, so the bass's DOUBLES THE GUITAR always doubles the riff you hear.

- **OCTAVE-JUMP PEDAL:** the low root in sixteenths jumping to its octave and the half step over it (xxxxxx-x-xxxxx--). Guitar: the pedal, or the pedal with a high note held a bar over it, stepping down the key. Drums: sixteenth hats with the kick on the pedal's notes, or half time with sixteenth hats. (It's On)
- **PEDAL 7+3+3+3:** the low root on seven sixteenths, then three groups of three, a power chord opening each group. Guitar: the chords moving a scale step each group, or one chord. Drums: the kick with the groups, or a rock beat. (Opiate)
- **DRIVEN ARPEGGIO:** a distorted broken chord in eighths over two octaves. Guitar: all through, or with the last bar's chord rung. The bass's first option is the root on 3+3+2 eighths. Drums: the ride on the quarters with a backbeat, or a half-time ride. (Medicate)
- **CHUG PAIRS, HIGH PINGS:** low muted chug pairs with two short high notes in the gaps of beats 3 and 4. Guitar: with the pings, or the pairs only. Drums: the kick on every chug, or a plain backbeat.
- **MUTED PEDAL, ACCENTS IN THREES:** a muted root pedal in sixteenths, accented root-fifth dyads on 3+3+2+3+3+2. Guitar: on each chord's root, or the pedal staying on the key's root while the accents follow the chords. Drums: the kick on the accents, or a driving eighths beat.

The bass under each: DOUBLES THE GUITAR, ROOTS HELD, LOCKED WITH THE KICK; the keys SILENT or HELD PADS, plus 0.145.0's keys and drums options after them. Shapes only, our names; the songs are named here as where each came from.

## 0.145.0

**More drums and keys options inside every section type**, the last group in your order: the smaller ideas from your 61 songs that weren't whole sections. Under any named section type (not STANDARD), the drums and keys lanes' style menus list these after the type's own options, so songs you've built keep their choices.

- **Drums:** DOUBLE-TIME PUNK BEAT (the snare and an open hat on every off-beat eighth), SNARE ON EVERY BEAT, KICKS BETWEEN, CRASH EIGHTHS, FULL TIME, PHRASE-END SNARE RUN (every fourth bar the snare runs sixteenths through the second half), ELECTRONIC HALF-TIME LOOP (the pedal hat and a tom on 3), TOM RUN EVERY BAR, TOM ROLL CARPET (no kick or cymbals), INDUSTRIAL BROKEN BEAT (with a china), DISPLACED BACKBEAT.
- **Keys:** SYNTH BASS SIXTEENTHS, STRINGS ON THE QUARTERS (in octaves), PIANO ARPEGGIO IN 3+3+2, PIZZICATO ARPEGGIO, TIMPANI ROLL RISER (the key's note low, a roll swelling every fourth bar).
- The bass's LOCKED WITH THE KICK follows these drums too.
- **Not added: the guitar ideas** (an octave-jump pedal, a 7+3+3+3 pedal, a driven arpeggio, chug pairs with high pings, accents in threes). The bass's DOUBLES THE GUITAR options read each section type's own guitar part, so a new guitar option there would leave the bass doubling a riff you don't hear. They'd fit as their own section types instead: say if you want them.

That finishes your list from the 61 songs (everything but the solos).

## 0.144.0

**21 new transitions from your 61 songs**, the sixth group in your order. They're on each block's INTO THE NEXT menu (the block editor and the block's right-click menu), after SHORT BAR: 3 BEATS. A transition rewrites how a block hands over to the next one, usually its last bar or two, and leaves the melody alone.

- **3+3+2 PICKUP, CUT ON THREE:** the band chugs two beats with the snare on 3+3+2, hits beat 3 together, then silence. (I'm Not Okay)
- **DOTTED-EIGHTH FILL:** the chords ring while the snare and toms hit every three sixteenths across the last bar. (Here to Stay)
- **RIFF ALONE BAR:** the last bar the guitar's riff alone, with a kick and a snare on its last two sixteenths. (Going Under)
- **BURST PICKUP:** everyone on four sixteenths over the last beat, a snare fill under them. (Helena)
- **SCALE RUN UP:** the bass and the guitar run up the scale in sixteenths into the next block's first chord, the snare rolling. (Shame, So Cold)
- **BAND EIGHTH RAMP:** the last two bars everyone on the next chord in eighths, the snare and toms on every eighth, sixteenths over the last beat. (Intolerance, Medicate)
- **HALF-STEP PICKUP STABS:** two power chords on the last beat, the root then a half step up, a crash on the last sixteenth. (It's On)
- **HELD BAR:** the guitars ring one chord the whole last bar, the bass out, the drums keep time. (No One, Prayer)
- **TREMOLO HOLD:** the root tremolo-picked over a held bass note. (Part of Me, Opiate)
- **RIFF CUT SHORT:** everyone stops after the last bar's twelfth sixteenth. (Remember, Prayer)
- **TWO SILENT BARS:** the last two bars silent. (My Gift To You, H.)
- **DROP TO BASS AND KICK:** the last bar only the bass and the kick. (Tourniquet, Trash, Alone I Break)
- **TOM CASCADE:** four falling groups of tom hits across the last bar, high to floor. (Voices)
- **STRINGS RUN, THEN HOLD:** the drums out, the keys running up in sixteenths then holding the chord with the band. (What You Want)
- **HIT, TWO PUSHES, SILENCE:** a hit on the one, two stabs on the a of 2 and the e of 3, then silence. (Diary of Jane)
- **SNARE BURST, HIT AND HOLD:** a burst of sixteenth snares on beat 2, then everyone hits beat 3 and holds. (Diary of Jane)
- **LONG STOP, BELL COUNT-IN:** a chord held a bar, then a bar of silence with the ride's bell counting in. (Divine)
- **UNISON EIGHTHS BAR:** the last bar the kick, snare and floor tom on every eighth with the band. (Sober, The Ghost of You, Ten Thousand Fists)
- **CYMBAL ROLL BAR:** the last bar the bass alone under hats, then crashes in sixteenths. (Ten Thousand Fists)
- **GROWING CHORD:** the last bar the guitar in sixteenths, its chord growing from two notes to five over toms. (Stinkfist)
- **KICK & SNARE ROLL:** the last half bar the kick and the snare in turn on every sixteenth. (The Ghost of You)

The song names are only here for you; the app shows our own names.

**Next:** the last group, the options inside the existing types (new drum, keys, guitar and bass options from the same songs).

**Checked:** a test runs all 21 over an eight-bar block and checks four things for each: the melody is untouched, the earlier bars are as they were, nothing runs past the end, and the band's lanes change. It also checks some of their shapes:
- the two silent bars, and the cut after the twelfth sixteenth;
- only kicks in DROP TO BASS AND KICK;
- the dotted fill on sixteenths 4, 7, 10 and 13;
- the tom cascade falling high to floor;
- the scale run ending a step under the next chord's root.

Not checked here: how they sound (your ears).

## 0.143.0

**Eight new intro types and eight new outro types from your 61 songs**, the fifth group in your order. The intro's TYPE menu lists them after GAPPED PEDAL, BUILD INTO THE VERSE; the outro's (and the ending's, tag's and coda's) after SINGLE-NOTE BAR, CHORD BAR. Every lane has two options, and the bass three (the last LOCKED WITH THE KICK).

**Intros:**
- **HOOK KEPT, BAND BUILT UNDER IT:** a hook on the keys alone (the chord's root and fifth rocking in sixteenths, or high eighths), carrying on unchanged while the band builds under it. The drums come in a quarter of the way, before the bass (whole notes, then a sixteenth pedal). The guitar's riff arrives at the landing, with the kick on 3+3+2 and a crash on every eighth. (Diary of Jane, Farther Away, Falling Away From Me, Everybody's Fool, Ghost of You)
- **RIFF GROWS FROM THE RIDE:** the ride alone in sixteenths, then a high tritone stab, then half the riff, then all of it with the kit. (Blind)
- **TOM GROOVE ALONE, THEN THE RIFF:** the toms and the kick in 3+3+2 with no cymbals, high stabs just after the beat, then the band on a sixteenth chug riff. (What You Want)
- **TOMS ON THE CELL:** a six-sixteenth cell laid 6+6+4. The toms play its first two, and the kick, the snare and the guitar's root-and-tritone dyad its third and fifth. (Divine)
- **PADS, THEN THE MACHINE LOOP:** pads alone, then a piano ostinato and a machine loop with the pedal hat on every sixteenth and no snare. (Haunted, Imaginary)
- **HEARTBEAT KICK:** the kick alone like a heartbeat, a soft tremolo note coming in, quiet swelled chords, then the toms building. (Third Eye)
- **DRONE, DRUMS, THEN THE RIFF:** one clashing note held alone, then the drums alone in sixteenth hats, then the riff with the band. (It's On)
- **KEYS ALONE, THEN THE RIFF:** a sixteenth keys figure alone, then the riff and the band come in under it. (My Last Breath)

**Outros:**
- **UNISON LINE TO THE END:** a single-note line on every eighth answered by held chords, then power chords on every eighth to end on one held. (Intolerance, Lateralus)
- **DOTTED-EIGHTH HIT CHAIN:** the band hits on the one, then every three sixteenths across the bar lines, the last chord held. The kick and a crash come with every hit. (46&2, Undertow, Whisper)
- **UNISON CLIMB TO THE END:** everyone climbing in sixteenths a scale step a beat. The kick fills in from quarters to every sixteenth, then a hit to end. (Vicarious)
- **THREE DOTTED PUSHES, THEN RING:** chords in eighths, then three pushes on 1, the a of 1 and the and of 2, with a crash on each and the last chord rung. (Taking Over Me, So Cold)
- **HITS AT BOTH ENDS:** the band only on 1, 1-and, 4 and 4-and, the last bar one hit. (Sober)
- **CHANT OVER A PEDAL BURST:** a low pedal burst a bar with a choir climbing a note a bar over it, and crashes on the dotted eighths to end. (Whisper)
- **BAND DROPS TO PADS AND PIANO:** the band stops on a splash with the key's note held, then strings pulse and a high piano plays to the end. (Imaginary)
- **TOM WALL UNDER THE LAST CHORD:** the riff, then the last chord held over the kick and the floor tom on every sixteenth. (Aenima)

The song names are only here for you; the app shows our own names.

**Next:** the 21 transitions (INTO THE NEXT), then the options inside the existing types.

**Checked:**
- A test makes every option of every lane in all 16 types and checks each is a different part.
- Another checks their shapes: the hook from the start with the drums a quarter in and the guitar at the landing; the heartbeat's kicks; no drums before the loop and the pedal hat on every sixteenth; the hit chain every three sixteenths; the hits only at both ends; the tom wall's 64 sixteenths; the band dropping out after two bars.
- Not checked here: how they sound (your ears).

## 0.142.0

**Eleven new bridge types and five new breakdown types from your 61 songs**, the fourth group in your order. The bridge's TYPE menu lists them after KEYS CARRY THE CHORUS ALONE (before CREEP, OPEN CHORDS and DRONING). The breakdown's lists them after ARPEGGIO, THEN THE RIFF UNDER IT (before HEAVY CHUG and STACCATO CHUG). Every lane has two options, the bass three (the last LOCKED WITH THE KICK). Only TREMOLO CLUSTER OVER OPEN CHORDS gives the lead a part of its own.

**Bridges:**
- **CLEAN FIGURE, THEN DISTORTED:** a clean figure over the kick alone for the first half. Then the distorted guitars take the same figure, hats come in, and a snare roll leads into the chorus. (No One)
- **TOM OSTINATO, BAND THIN:** no cymbals at all. Two toms play an eighth-note ostinato, and the bass comes in by stages: a root every two bars, then root-and-fifth, then eighths. A very high held note rings over it, with a low stab every fourth bar. (Intolerance, Lateralus)
- **TOMS DOUBLE THE PEDAL:** muted pedal bursts with the toms exactly on them and no kick or cymbals. From halfway a slow line falls a step a bar and the kit comes back quietly. (Vicarious)
- **DOMINANT PEDAL BUILD:** the whole bridge on the key's fifth, building in three stages: quiet neighbour notes in half time, then muted sixteenths with a soft high trill, then power chords over a double-kick carpet and a roll into the chorus. (Believe)
- **TREMOLO CLUSTER OVER OPEN CHORDS:** open ninth (or sus) chords rung under an unbroken high half-step cluster, tremolo-picked on the lead. The bass plays up high over a broken beat that drops out halfway. (Falling Away From Me)
- **PIANO AND CHOIR ALONE:** everyone out but the piano's rising quarter notes and the choir holding the chord, then a snare roll brings the band back. (Everybody's Fool)
- **TRESILLO BOTH HALVES:** chords on 3+3+2 in each half bar, the kick on the first half and the snare with a crash on the second. (Voices)
- **BASS ALONE, DOTTED:** the bass alone in double stops on a dotted hemiola across two bars, or pairs in 3+3+2. The drums come in tribal halfway: kick pairs with the floor tom, pedal hat. (Sober, Stinkfist)
- **RIFF ON THE FOUR, NO BACKBEAT, THEN HOME:** the riff on the key's fourth with the kick on it and the ride, no snare. Then on the tonic with the backbeat and open hats. (Here to Stay)
- **BASS HOLDS THE GRID, THE BAND CARVES IT:** the bass keeps every pair of sixteenths, while the band plays only a few of them in the second half. The snare doubles the guitar, with the kick in the holes. (Divine)
- **DRUMS DROP OUT, THE BAND CARRIES:** chords in eighths growing every four bars. The drums stop two and a half bars in and the band carries it alone. (Save Yourself)

**Breakdowns:**
- **FOUR ON THE FLOOR, NO SNARE:** the kick on every beat and no snare. The guitars are nearly out (a high held note, then a muted pulse), and the bass alternates a whole note with a 3+3+2 bar. The last two bars build with open hats and a snare roll. (Got the Life)
- **OCTAVE PUMP WALL:** the root and its octave pumped in eighths, the kick on every eighth, the snare and a crash on every beat. (Medicate)
- **BASS RIFF ALONE, GHOST GROOVE JOINS:** the bass alone on a 3+3+2 riff. A ghost-note groove with no backbeat joins halfway, with high pings on beat 3. (Blind)
- **SEVEN-BEAT RIFF ACROSS THE BAR:** a riff seven beats long running across the 4/4 bar lines, so it starts a beat earlier each time. A steady backbeat plays under it. The other option plays it a bar plus three beats with beat 4 rung. (Down With the Sickness)
- **KEYS ALONE, THEN RINGING HITS:** the keys alone, then chords rung two bars each over half time, ending in a 3+3+2 pickup. (I'm Not Okay, Going Under)

The song names are only here for you; the app shows our own names.

**Next:** the intros and outros (16 types).

**Checked:** a test makes every option of every lane in all 16 types and checks each is a different part. Another checks their shapes:
- no cymbals in the tom ostinato, and the bass's three stages;
- only the kick in the clean figure's first half, then hats;
- the dominant pedal on the key's fifth;
- the pump's kick on every eighth and a crash on every beat;
- no snare in FOUR ON THE FLOOR until its build;
- the seven-beat riff coming round every seven beats;
- nothing but the keys in PIANO AND CHOIR ALONE.

Not checked here: how they sound (your ears).

## 0.141.0

**Seven new pre-chorus types and six new post-chorus / interlude types from your 61 songs**, the third group in your order. The pre-chorus TYPE menu lists them after THREES ACROSS THE BAR. The post-chorus and interlude menus list them after CHROMATIC WOBBLE. Each type sets every lane: two options for the guitar, the keys and the drums, and three for the bass, whose last is always LOCKED WITH THE KICK. Only RING & STAB UNDER CYMBAL EIGHTHS gives the lead a part of its own; the others leave the lead on its own styles.

**Pre-choruses:**
- **KICK OUT, LOW TREMOLO:** the kick drops out. Low dyads are tremolo-picked, rocking a beat at a time between the root and the half step over it. Hats (or the ride) and the snare carry the time, with a fill to end. (Got the Life)
- **UNISON ROCKING RIFF:** the guitars and the bass in unison on a riff rocking between the root and the step under it, with a rock beat and open hats. (Trash)
- **RING & STAB UNDER CYMBAL EIGHTHS:** each half bar a chord rung, then a high stab. A cymbal plays every eighth (crash and splash in turn), with a sparse kick. The lead can hold one high bent note a bar. (Stinkfist)
- **UNISON EIGHTHS BUILD:** everyone on every eighth, the kick, the snare and the floor tom together. The last bar hits only on 1, 1-and, 4 and 4-and, with a roll into the chorus. (Sober, The Ghost of You, Ten Thousand Fists)
- **TREMOLO PEDAL, THEN OCTAVE PUMP:** in thirds. First the root tremolo-picked under a chord held every two bars, then under chords on 1 and 3. Then the root and its octave pumped in eighths, with the kick on every eighth and a crash on every beat. (Opiate)
- **PAIRS IN 3+3+2, RING BAR:** pairs of sixteenths on 3+3+2, with every fourth bar a chord rung. (Coming Undone)
- **OCTAVES ROCKING TO THE TRITONE:** low octaves rocking between the root and its tritone, the bass with them, over a pushed kick. (Falling Away From Me)

**Post-choruses and interludes:**
- **DOWN TO THE LOOP:** the band drops to a loop. A one-note synth arpeggio with a rising tag at the end of each bar (or a sequenced synth bass), high muted guitar bursts, a tresillo bass and a broken industrial beat, or closed hats only. (Save Yourself)
- **HATS AND ROOTS:** only busy closed hats and the chorus's roots in halves, with two high notes a bar over them. (Here to Stay)
- **HITS ON FOUR:** the band hits once a bar, on beat 4, with the next chord, and lets it ring. (BBK)
- **UNISON CHROMATIC RUNS:** everyone on sixteenth runs climbing a half step at a time in odd groups (3+4+3+3+3), closed by a bar of quarter-note hits. (Undertow, Vicarious)
- **DOTTED NOTE OVER THE RIFF:** one high note every three sixteenths over the bass's sixteenth pedal riff. (46&2)
- **SNARE ONLY ON FOUR AND FOUR-AND:** chords held two bars with high stabs answering. The snare plays only on beat 4 and its and. (Sober)

The song names are only here for you; the app shows our own names.

**Next:** the bridges and breakdowns (16 types).

**Checked:** a test makes every option of every lane in all 13 types and checks each is a different part. Another checks their shapes: no kick in KICK OUT, the build's eighths and its last bar, the hits only on beat 4 with the next chord, the snare only on 4 and its and, a note every three sixteenths, and the loop's twelve sixteenths and rising tag. Not checked here: how they sound (your ears).

## 0.140.0

**23 new chorus types from your 61 songs**, the second group in the order you chose. They're on the chorus's TYPE menu after CHUG BAR, CHORD BAR, and a post-chorus lists them too. Each sets what the guitar, bass, keys and drums do, with two options per lane (the bass three, the last always LOCKED WITH THE KICK). Ten of them also give the lead lane two options of its own; the others leave the lead on its own styles.

- **DOTTED STREAM:** power chords on 3+3+3+3+2+2 every bar, each ringing into the next. The bass and the kick are on the dotted hits, with open hats on the eighths. A lead line can ride the same grid. (Prayer, Remember)
- **NEIGHBOUR TRILL WALL:** the full chord on every sixteenth. The bass trills its root with the scale note under it, over a plain backbeat. A sixteenth run up the scale leads into the next part. (Shame, So Cold, Stinkfist)
- **TWO RUNG CHORDS A BAR:** a chord struck on the one and again on the and of 2 (or a chord a third up), both rung, with a crash on each. (Somebody Someone, Taking Over Me, Stinkfist)
- **THREE DOTTED PUSHES:** one bar a rung chord, the next three chords pushed on 1, the a of 1 and the and of 2, the last held. The strings double them high. (Taking Over Me, So Cold)
- **FOUR ON THE FLOOR, DYAD RIFF:** a high sixteenth dyad riff over four on the floor, with the open hat on every off-beat. Every other bar the changes fall on 3+3+2. (Got the Life)
- **SPLIT ON THE AND OF THREE:** two chords a bar, the next bar's chord pushed in from the and of 3. The kick is on the accents and the ride on the eighths. (Going Under)
- **TREMOLO DYADS OVER RUNG CHORDS:** chords rung in halves under high tremolo-picked dyads. The floor tom plays 1, 1-and, 3 and 3-and, with a dotted fill to end. (Here to Stay)
- **DOTTED CHORDS, HIGH TREMOLO NOTE:** full chords on a dotted grid under one high chord note tremolo-picked, with a crash on every eighth. (Diary of Jane)
- **THE RIFF IS THE CHORUS:** every guitar and the bass in unison on a low chromatic riff. The kick is on its hits and a china on the beats. (Blind, Awaken, BBK)
- **HIGH TREMOLO DYAD OVER THE RIFF:** the low root and its tritone on a gapped grid, under a high dissonant dyad that stays the same over every chord. The hi-hat's foot can double the kick. (BBK)
- **HELD CHORDS IN 3+3+2:** three long chords rung across each bar, the third the next chord pushed in. (Blow Me Away, Crawl Away)
- **DOTTED PEDAL CELL:** a six-sixteenth cell running 3 over 4. Only its low root follows the chords; its top notes stay fixed. (Tourniquet)
- **FIXED SHAPE, CREEPING ROOT:** a ringing arpeggio whose three upper notes never change while its root follows the chords, with a high two-note hook. (Trash)
- **CHROMATIC CHORDS UNDER A FIXED TREMOLO:** power chords struck for half a bar and silent for the other half, under a high chord tremolo-picked the whole time. The tremolo is in sixteenths, your shortest note. (Thoughtless)
- **HALF-NOTE CHORDS, OFF-BEAT OPEN HATS:** chords held in halves, the open hat only on the off-beats. The fourth bar's changes are pushed, with a tom fill. (Whisper)
- **HIT, HOLD, BURST INTO THE NEXT:** a chord struck and held, then three sixteenths of the next chord bursting into its bar. (Haunted)
- **PUSH BAR, CELL BAR:** one bar a held chord with sixteenths pushing into the next, the next bar sixteenth pairs. (So Cold)
- **SYNCOPATED CHORDS WITH A PUSH BAR:** syncopated chords, then a bar that rings and pushes up three chords over the toms, with a breath bar every eighth bar. (Stinkfist; its odd meter played in 4/4)
- **THREE-SIXTEENTH CELLS AFTER A HELD ONE:** a chord held a beat, then three sixteenths on each other beat, rocking the root and the half step. (Down With the Sickness)
- **SHRINKING GROUPS:** four bars of eighths grouped 9, 8, 7 and 8, so the accents cross the bar lines, with a crash on each group, all in 4/4. (Lateralus)
- **HELD ROOTS CLIMBING, PUSHED LATE:** one chord a bar struck late (on 3, or the and of 2) and held into the next, with a kick and a crash on each. (Let's Get This Party Started)
- **FALLING CELLS IN SIXES:** three-note cells falling a half step at a time into the root, every six sixteenths. (Divine)
- **FOUR EIGHTHS, THEN A PUSH:** four eighth-note chords, a gap, then pushes into the next bar, with a high piano pulse or strings in 3+3+2. (Imaginary)

The song names are only here for you; the app shows our own names.

**Next:** the pre-choruses and post-choruses (13 types).

**Checked:** a test makes every option of every lane in all 23 types and checks each is a different part. Another checks their shapes: the dotted grid's hits, the trill, the pushed chord on the and of 3, four on the floor with off-beat hats, the shrinking groups' crashes on eighths 0, 9, 17 and 24, the fixed tremolo's two notes, the burst's three sixteenths, and the fixed arpeggio top. Not checked here: how they sound (your ears).

## 0.139.0

**Twelve new verse types from your 61 songs.** You uploaded 61 more song files and asked for every section to be built out except solos. Six readers went through every song, every section and every part (shapes only: rhythms, registers, how the parts lock together, never notes copied). That gave about 80 new section types, 21 transitions and about 40 options. You chose to build it all, verses first. This release is the verses: twelve new types on the verse's TYPE menu, after TRESILLO RIFF and before DRONING and SPARSE. A pre-chorus lists them too, after its own.

Each type sets what the guitar, bass, keys and drums do, and each lane has two or three options. The bass always ends with LOCKED WITH THE KICK. The lead plays its own styles, as with the other verse types.

- **BASS RIFF, HIGH NOTES RUNG:** the bass carries the riff in sixteenths (its root, a flick to the b7 under it, its octave and its fifth). The guitar only rings high notes over it: octaves, one held note a bar, or a high sus chord. The kick plays on the bass's hits. (From Awaken, BBK, Ball Tongue, Crawl Away.)
- **RIFF BAR, HOOK BAR:** one bar the bass and the kick play a 3+3+2 figure (the root three times, the fifth three times). The next bar only a keys hook plays. The guitar is out, doubles the riff bars, or comes in halfway. (From Let's Get This Party Started, My Gift To You.)
- **DRUMS, BASS, GUITAR IN TURN:** the verse builds in quarters. First the drums alone (toms on a 3+3+2 cell, or hats), then the bass, then the guitar's chugs, then a falling single-note line, with the snare's backbeat in the last quarter. (From Lateralus, It's On, No One.)
- **TOMS AND OCTAVE BASS:** no snare. The toms step down the kit in sixteenths, the kick is on the quarters, and the bass jumps the octave every other eighth. The guitar rings one chord every two bars, or is out. A snare fill closes the verse. (From Shame.)
- **TOM FIGURE VERSE:** a two-bar figure on the toms with the snare on 3. The guitars are out the first half, then palm-mute the low root on every tom hit, with the bass on the same hits. (From Farther Away.)
- **SIX-SIXTEENTH CELLS:** cells six sixteenths long, laid 6+6+4 in each bar. The low root plays twice, then the root with its tritone (or fifth). The kick plays in pairs on each cell's start, or the toms take the cell. (From Divine.)
- **HOLED SIXTEENTH PEDAL:** the muted low root on a sixteenth stream with two holes. The kick, with the floor tom if you like, plays the same stream under a snare on 2 and 4. There's an option with a high two-note siren over it. (From Down With the Sickness.)
- **GUITAR CALLS, BASS ANSWERS:** the guitar plays its riff for three beats (or two) and stops. The bass answers alone in the gap with two notes ending on the root. The kick is on the call and the snare on the answer, with a tom fill every fourth bar. (From Undertow.)
- **THREE-BAR CYCLE:** a cell of nine chugs and three rests, twelve sixteenths long, so it runs across the bar lines and comes round every three bars, all in 4/4. There's no backbeat: the snare plays every six sixteenths and a crash marks each time the cycle comes round. (From Aenima.)
- **THREE-BAR RIFF, KICK AND BASS ON THE BEATS:** a guitar riff three bars long, so each time it starts on a different bar of the four. Under it the kick and the bass play beats 1 to 3 and the snare only beat 3. (From Coming Undone.)
- **KICK AND BASS IN UNISON:** the guitars are out. The kick and the bass play one syncopated sixteenth line, hit for hit, with no snare for three bars. Strings hold the root, or a high bell note rings now and then. The guitars come in halfway with bursts after 2 and 4. (From Tourniquet.)
- **BASS GROOVE, GUITAR SQUEALS:** the bass plays a sixteenth groove with a rest after beats 1 and 3, over a funk kick with ghost snares. The guitar plays only a high held squeal with vibrato in one bar and a six-note burst at the next bar's end. (From Got the Life.)

The song names are only here for you; the app shows our own names.

**Next, in the order you chose:** the choruses (23 types), then the pre-choruses and post-choruses, then the bridges and breakdowns, then the intros and outros, then the 21 transitions and the options inside the existing types.

**Checked:** a test makes every option of every lane in all twelve types and checks each is a different part. Another checks each type's shape: the bass and the kick together where they should be, the guitar silent where it should be, the three-bar cycle coming round every twelve sixteenths, the stream's two holes, and the snare only where each type puts it. Not checked here: how they sound (your ears).

## 0.138.0

**IDEAS' DRUMS tab offers your Toontrack grooves, not the MediaBay's.** The FROM MY LIBRARY column on IDEAS' DRUMS tab was still using its old way from before 0.137.0: every drum MIDI file the MediaBay had scanned, ranked by its name. That's why it showed single-drum Ghosthack files (a hi-hat alone, a kick alone) when your Toontrack grooves are in PR7-D's library.

- **The same pool as the composer:** the column now shows exactly the composer's drums lane pool from 0.137.0. That means PR7-D's groove library first, 66 of the 100 from your Toontrack folder, only grooves named for the section, 4 to 16 bars, none from the left-out styles, best fit to the guitar first. MORE GROOVES pages through them six at a time.
- **The section** comes from BUILD SECTION's choice (verse, chorus...). Changing it brings that section's grooves.
- **The MediaBay's drum MIDI** is only used when PR7-D's library has no grooves at all, as in the composer.

**Synced drums play your Toontrack grooves too** (you asked). Before, drums following another lane (the SYNC key, or the drums lane's SYNC TO) skipped the library and were written by the beat maker. That's why your K94 drummer profile came back in your screenshot. Now, with library grooves on:

- **The groove:** it comes from the same 100-groove pool, ranked by how it fits the lane the drums follow.
- **The kicks:** they're put on that lane's hits. DOUBLE THE SYNC TRACK gives a kick on every hit; without it, a kick on its accents. The groove's own kicks are taken out, so the kick plays exactly with the lane it follows.
- **Everything else:** snares, hats, cymbals and fills stay as the groove has them.
- **Fallback:** with library grooves off (the drums lane's menu), synced drums are written by the beat maker as before.

**Checked:** a test builds a PR7-D library and checks the IDEAS tab lists exactly the composer's verse pool, then the chorus's. Another checks synced drums: the library groove plays, its kicks land exactly on the guitar's accents (or every hit with DOUBLE), and its ride is kept. Not checked here: your own library, and how it sounds (your ears).

## 0.137.0

**The composer's drums lane, rebuilt to your rules.** Before, it picked among the handful of library grooves whose file names scored best, so ROLL kept giving you about five beats, and nothing listened to the riff. Now, for each section:

1. **A pool of 100 grooves** (was 24, and ROLL only ever reached the top 5 to 8).
2. **Two thirds from your Toontrack folder:** 66 of the 100 come from a folder with "Toontrack" in its name, 34 from your other folders. If there were ever too few other grooves, Toontrack makes up the rest.
3. **The section's name first:** a verse takes only grooves with "verse" in their name or folders; a chorus "chorus" (or refrain, hook); a bridge "bridge" (or middle 8, interlude); and so on. If a section has no grooves of its own name, it borrows the nearest kind's: an intro, bridge or breakdown takes the verse's, an ending or solo the chorus's.
4. **Only 4 to 16 bars.** Nothing shorter or longer is offered.
5. **Scored by how the kick and snare fit the guitar.** Each groove's kicks are lined up against the rhythm guitar's hits: kicks that land on the riff and riff accents that get a kick both count, and snares on a backbeat or a guitar hit. The best fits come first. The style's words and the tempo still count, but only a little. The kick and snare come from PR7-D's groove index, so this works on your 100,000 grooves without opening every file.
6. **The kick fitted a little to the riff:** where the guitar has an accent with no kick, a kick is added there (the groove's own kick sound and its usual velocity); a kick just off a guitar hit moves onto it. Two changes a bar at most, the bar's first kick never moved, snares, hats and cymbals left as written. Turn it off in the drums lane's menu: **Fit the Kick to the Riff**.
7. **ROLL goes through all 100 in a random order.** You won't hear one again until you've heard all of them; then a new random order starts (never with the one you just heard). The order is kept with the song.

**Styles left out:** any groove in a folder whose name says electronic, brushes, jazz, big band, R&B or reggae, or whose genre label says so, is never offered. That goes for fills too.

**Fills** follow the same rules: never from those folders, and the Toontrack folder's first.

**The drums lane's menu** lists all 100 (name, folder, bars), says how many are from Toontrack, and still lets you pick any by hand. ROLL's status line shows how many of the 100 you've heard.

**Honest limits:**

- **The fit is our own measure** of kick and snare against the guitar's rhythm, not a listening test. It needs PR7-D's groove index (PR7-D keeps each groove's kick and snare there); grooves found only through the MediaBay are still offered by name and length, but without the riff fit.
- **The groove's length** comes from PR7-D's index (or the MediaBay's reading of the file); a file the index gives no length for is left out.
- **The riff the drums fit to** is the rhythm guitar lane (or your pasted riff's lane). With the guitar lane off, the pool is ranked by name, style and tempo alone.

**Checked:** tests cover the pool's size and its two-thirds share, the section and the nearest kind, the bar limits, the left-out styles and fills, the fit ranking, ROLL's full round with no repeats (and the next round), the kick fitting, and PR7-D's index read. Not checked here: your library itself (80,000 Toontrack grooves) and how the beats sound against your riffs (your ears).

## 0.136.0

**Solos from your 13 Stone Temple Pilots files**, read for their solos' shapes only, never copied; our own names. Three readers went through them.

- **Only five lead passages turned up:**
  - Meatplow: a solo.
  - Piece of Pie: a solo and an outro lead.
  - Silvergun Superman: an outro solo.
  - Where the River Goes: a solo and an outro solo.
  - Vasoline: a short lead break.
- **No guitar solo in the files:**
  - Crackerman: the file says its solo is missing.
  - Dead and Bloated, Interstate Love Song, Plush, Sexy Type Thing, Still Remains, Unglued and Wicked Garden.
- **What they share:**
  - phrases breathe on a held bend, not on silence (one or two rests in 30 bars);
  - bends on a quarter of the notes, in many sizes, mostly held to the note's end;
  - half steps as common as whole steps;
  - vibrato on every held note;
  - no tune played back;
  - one busy bar now and then, the biggest about three quarters of the way.

**GRUNGE MELODY put right.** It was built in 0.69.0 from published lessons, and these files showed it was off on almost every point:

- busier, with almost no rests;
- vibrato on every held note (not only the last);
- half-step bends as common as whole steps;
- now and then a note slid off an octave;
- phrases coming in off the beat and tied over the bar line;
- no tune played again, no noise bursts, no random chromatic notes.

**Seven new styles**, in the lead lane's Solo Style menu and IDEAS' SOLO box:

- **HELD-BEND TALKER:** for a long solo over a one-chord riff.
  - Phrases end on a bend held to its end.
  - Each bend is sized by the note it starts on: the 5th bends a minor third, the 6th a half step, the 4th and flat 7th a whole step, the root now and then a major third.
  - One busy bar every few bars, each busier than the last.
  - Octave double stops, hardly a rest.
- **SPRINT, BEND, RUN DOWN:** for a short solo over a power-chord riff.
  - Held bends, then four notes leaping two octaves up into a bend struck again and again, then sixteenth runs back down.
  - One big over-bend, no vibrato.
  - Two short chord stabs back into the riff to end.
- **SLIDE-IN OUTRO MELODY:**
  - a grace note sliding into each long note, held with slow vibrato;
  - small whammy dips;
  - the tune coming round with the chords.
- **SOUR BENDS & STABS:**
  - the key's 2nd, 4th and both sixths (no third, no flat seven);
  - half-step bends as common as whole steps, shallow vibrato, notes slid off an octave;
  - low chord stabs between the phrases (the soloist keeps playing rhythm), and one falling bar near the end;
  - the fifth held over the last chords as they change.
- **VALLEY LAUNCH:**
  - a dip to the very bottom of the neck, then a chord arpeggio launched to the top;
  - the climax: one high note struck six times, bent wider each time (a whole step up to two);
  - one low note to finish.
- **CHROMATIC VAMP FLOW:** for one-chord vamps.
  - Two bars of sixteenth runs by step with half steps passing between.
  - Then a bar on a note that rubs, a half step under a chord note, bent up into it.
  - No rests.
- **RIFF-REGISTER BREAK:** a short break down in the rhythm guitar's register.
  - Mixolydian, with a three-note cell looped across the beat and quick half-step bends.
  - The low flat seven bent slowly up into the root to end.

**Honest limits:**

- **Few files with solos:** only five lead passages in 13 files, two of them short, so each style rests on one or two solos.
- **Left out:**
  - Interstate Love Song's slide hook (it's an intro, not a solo).
  - Piece of Pie's answers in parallel thirds.
  - Meatplow's opening double stop bent together and its 2/4 bars (no meter changes, as you asked).

**Checked:** tests cover:

- the bend sizes by the note;
- the bend struck again and the two stabs;
- the grace notes and the dips;
- the sour scale, the stabs and the fifth at the end;
- the widening bends and the low last note;
- the vamp's runs by step and its half-step bends;
- the low register and the slow bend into the root;
- GRUNGE MELODY's vibrato and both bend sizes.

Not checked here: the sound in Shreddage (your ears).

## 0.135.0

**Solos from your 24 new files** (4 Oasis, 10 Mötley Crüe, 10 Dream Theater), read for their solos' shapes only, never copied; our own names. Five readers went through them.

- **Not every file has a guitar solo:**
  - Wonderwall, Too Fast for Love, Wild Side, Girls Girls Girls and Kickstart My Heart have none.
  - Under a Glass Moon's solo is a synth line, so it was used with caution.
  - In the Name of God's instrumental is played with the keys.
- **What the readers found:**
  - Oasis: repetition (half of every loop the same each time round), bends aimed at the key's root and fifth whatever the chord, the minor pentatonic over major chords, slow bends often let down again, no rests.
  - Mötley Crüe: a slow, held start with the first phrase played again an octave up, whole-step bends, fast parts made of repeated or looped notes rather than scale runs, and a long held note to end.
  - Dream Theater: almost no rests, long streams of six or eight notes a beat with the gear shifting only at bar lines, cells played twice then moved up a fourth, few bends and none inside the streams.

**Three styles put right.** They were built in 0.67.0 and 0.68.0 from published lessons, and these files showed they were off:

- **GLAM FLASH:**
  - a slow start of held notes, with the first phrase again an octave up;
  - whole-step bends;
  - no double stops in thirds;
  - hardly a rest;
  - a tremolo-picked climb late in the solo, and a whole bar on the top root let down from a bend to end.
- **SLEAZE BLUES:**
  - a triplet shuffle;
  - no flat five, no whammy dip and no quick run;
  - lines that fall more than they rise, and a bend into the root to end.
- **PROG PRECISION:**
  - held notes chained without rests;
  - long streams of cells played twice and moved up a fourth or an octave, shifting from sixteenths into sextuplets at the bar line;
  - one cell looped at the peak;
  - few bends, and no sweeps or strict scale sequences (the files have almost none).

**21 new styles**, in the lead lane's Solo Style menu and IDEAS' SOLO box:

- **From the Oasis files:**
  - **TRADED TURNS:** two guitars trading eight-bar turns, the second an octave down, in eighths and quarters with slow bends aimed at the key's root and fifth. On a LEAD lane with two tracks, each guitar plays on its own track.
  - **CALL & UNISON CHANT:** a call of three quarter-note bends answered in sixteenths, then the call again exactly; a run up from the bottom string, a three-note cell looped across the beat, and the top root bent into again and again in eighths to end.
  - **FIXED HEAD, NEW ANSWERS:** in one box, every other bar the same head (a bend into the root, a fall, the root shaken) and a new answer in between each time.
- **From the Mötley Crüe files:**
  - **SHUFFLE TRADE:** two guitars trading short turns in a triplet shuffle, the second lower (on its own track where there are two).
  - **SEXTUPLET LOOPS & DIVES:** minor-third pre-bends shaken wide to start, then a different trick in each busy wave: a six-note cell looped, a high note dived, repeated-note stairs, the low and high root round a note walking down. The low root dived to end.
  - **PICKED HYMN:** a singable theme, a note a beat with each note picked four times, stated three times (the last in octaves), octaves bent together between, and the root in octaves with the whammy pulsing to end.
  - **ONE TRICK A BLOCK:** a slow first half (its first phrase again an octave up), then one trick per block: a shaken trill, a run to the bottom, a tremolo-picked climb, and the top root let down from a bend.
  - **TURNS DOWN THE SCALE:** a chord-tone melody, and waves of turns (an eighth and a quick neighbour turn, a step lower each beat, then again an octave up).
  - **OCTAVE BALLAD:** straight sixteenths and no bends at all, the first phrase again an octave higher in octaves, and four quarters walking up into the next section.
  - **STEPPING BEND CALLS:** bent calls on beats two and four, each a step lower; a minor-third trill getting faster; the calls again an octave down.
- **From the Dream Theater files:**
  - **CONTOUR CELLS:** sextuplet streams of one shape (up three, back two) and its mirror, moved each beat, into a climb and a long top root.
  - **LOOPED CELLS ACROSS THE BEAT:** a four-note cell looped across the sextuplets so it lands somewhere new each beat, then a six-note cell looped exactly.
  - **FALLING PEDAL SEXTUPLETS:** a high pair over a low note, the figure falling a step a beat, then a run straight up.
  - **EASTERN LEGATO RUNS:** the eastern scale moved onto each chord's root; held notes first, then thirty-second legato runs leaping an octave and running down.
  - **CRYING HALF STEPS:** slow, for half-time drums: half-step bends twice as often as whole steps, held notes falling away with the bar or scooped into, and a call raised each time it returns.
  - **FLOATING LINE:** held notes tied over the bar lines, phrases coming in off the beat, quick flurries at a half and three quarters of the way.
  - **ADD-NINE MELODY:** a slow major-key melody landing on the chord's ninth, getting busier towards the end, with trills on held notes.
  - **GEAR-SHIFT STREAM:** a melody, then from halfway one unbroken stream of turning cells shifting gear at the bar lines (sixteenths, sextuplets, thirty-seconds), one cell looped at the top.
  - **BAR OSTINATO:** a bar-long figure of fourths and fifths in sixteenths, accented in threes and twos, played four times, then sextuplet cells and a bent melody.
  - **TRIAD CELL SWEEPS:** the chord's triad up and down in sextuplets, each cell two to four times, with a half-step trill between.
  - **HELD OVER A FALLING BASS:** held notes the chords share while the bass moves under them, a run of cells each a fourth higher, and held notes falling a step a bar, each let down from a bend, to end.

**Honest limits:**
- Two of the readers' ideas are written as a trill instead: one note shaken by a bend while another is held over it can't be done, because a pitch bend moves every note on the track.
- The odd meters (7/8, 15/8 and the rest) are taken as the feel inside 4/4 (threes and twos), since you asked for no meter changes.
- Under a Glass Moon's synth line may not be what the guitar plays.

**Checked:** tests cover each new style's own shape:
- the second guitar's turns and their octave;
- the call played back exactly, and the head the same every other bar;
- the looped cells, the four-times picking and the turns;
- no bends in the ballad, and the walk up;
- the calls on two and four;
- the sextuplet streams, the eastern flat two, the half-step bends and the ties over the bar line;
- the gear order, the ostinato, the triad cells and the falling releases.

The fixed styles' tests were rewritten to what the files show. Not checked here: the sound in Shreddage (your ears).

## 0.134.0

**Solos from your eleven Pantera files** (read for their solos' shapes only, never copied; our own names). Three readers went through them:

- **Ten of the eleven have a guitar solo; Cemetery Gates and This Love have a second lead too.** Strength Beyond Strength has no solo: only a lead fill and a slow twin melody.
- **What these solos have in common:**
  - whole blocks of fast notes (about 6 a beat, 11 to 14 a second) trade with blocks of held bends;
  - there's almost no silence;
  - bends are mostly a whole step (the 4th up to the 5th, the flat 7th up to the root), with one big over-bend per solo;
  - the whammy bar squeals at the ends of phrases, three or four times a solo;
  - the notes follow the key, not each chord;
  - short cells loop three to eight times;
  - the climbs are two to three octaves.

**SCREAM & DIVE put right.** It was built in 0.67.0 from published lessons, not from files, and these files showed it was off:

- **Bends:** mostly whole steps now (half steps were the most common before).
- **Thirds:** no major third over the minor any more.
- **Rests:** almost none.
- **Fast passages:** diminished cells climbing by fourths, in blocks, where it used to shift licks up a fret at a time.
- **Squeals:** whammy squeals at the ends of phrases.

It still ends on a harmonic screamed up with the bar and a dive bomb.

**Fifteen new styles**, in the lead lane's Solo Style menu and IDEAS' SOLO box:

- **BURST BLOCKS & SQUEALS:** calm bars of held bends and whole blocks of fire on four-bar lines: diminished cells climbing by fourths, then a top note struck four times and dropped. Squeals at the phrase ends, and a squeal (or a bend into a dive) to end.
- **BENDS, THEN THE CLIMB:** three quarters held bends, nearly every note bent. Then one burst of cells climbing a scale step a beat for two octaves, and the last note bent into and dived away.
- **BOTTOM-TO-TOP CLIMB:** from the bottom of the neck to the top over the whole solo. A pull-off cell and a bend looped, squeals and dives, and the top note bent into the root and dived.
- **BURST, BAR, BURST:** a storm of fast cells, then a wild middle on the whammy bar (notes shaken, scooped and squealed, fourths), then a climb to the top note bent into the root and held.
- **BALLAD INTO FIRE:** half a ballad (long held notes on the chord's third and root), then fire for the second half: cells cycled, a climb, and cells falling a half step each beat into the top note dived.
- **HALF-SPEED BENT CELLS:** for slow songs, in thirty-seconds: pre-bends let down again and again, and a note shaken between a whole-step and a minor-third bend.
- **PEDAL CLIMB & TREMOLO DYADS:** a pedal note under a line that climbs on, minor-third bends on the held notes. To end, a tremolo-picked double stop over the root, climbing into a held fifth.
- **SLOW STAIRCASE OF BENDS:** slow and climbing, each phrase a step higher, then one minor-third bend struck again and again at the top, and the root held long.
- **LOOPED PULL-OFF CELLS:** built from one-beat cells (three notes pulled off, then a bend) looped and moved up, with squeals and a bend into a dive to end.
- **TRITONE STAIRCASE:** four bars of held notes on the key's root and flat five, each a tritone higher, coming in after the band's first beat. Then blocks of cells (a half step, then a fourth) moved up a fourth each beat, squeals, and a bend into the root to end.
- **SHUFFLE SNARL:** a snarling shuffle blues: both thirds, the flat five, swung runs, diminished triplets climbing a minor third each beat, big bends, and a bend into a dive to end.
- **BREAKDOWN TRILL:** for a breakdown: the minor and major third trilled in thirty-seconds under a top note that swaps between the fifth and the flat sixth each bar, harmonised a minor third under (on a LEAD lane with two tracks, the second plays the harmony).
- **SLOW EASTERN TWINS:** slow and eastern (the flat second and the major third over the minor): long notes scooped up from a minor third under, a second guitar an octave and a third above, and a climb out to end.
- **HELD LINE & RISING CELLS:** the first half one long note on each chord, each coming in an eighth early with a rake into it (where your instrument plays notes that short). Then a three-note cell bent a half step climbs a scale step each time into a long last note.
- **STATED, RAISED, DROPPED:** a raked phrase held and bent, then a long silence. Up an octave early, calls played again, one big over-bend past halfway, and the last quarter dropped an octave, dived away to end.

**Two new whammy shapes behind them:**

- a **pull-up**: the bar pulled up 6 to 8 semitones (now and then an octave) a moment after the pick and held;
- a **bend into a dive**: bent up into the note, held, then dived an octave.

Both reach only as far as your instrument's bend range (HUB > INSTRUMENTS); a range of 12 gives the whole squeal.

**Honest limits:**

- The files can't show pinch harmonics or real vibrato width: their exports write one stock vibrato.
- The oblique bends (one note of a double stop bent against the other held) aren't written. A pitch bend moves every note on the channel, so both notes would bend.

**Checked:** tests cover the tritone stair, the diminished triplets, the harmony a minor third under and the one an octave and a third over, the early entries and half-step cells, the silence after the first phrase, the squeals, the diminished cells, the blocks on four-bar lines, the late climb, the looped cells, the chromatic fall, the repeated minor-third bend, the release cells, the pedal, the new endings, and the two new whammy shapes' timing. Not checked here: the sound in Shreddage (your ears).

## 0.133.0

**Solos from your nine Van Halen files** (read for their solos' shapes only, never copied; our own names). Three readers went through them:

- **Seven of the nine have a guitar solo.** Runaround's file is only its intro, so it has none. Runnin' With the Devil's is a short composed break.
- **None of them has wide two-handed tapping.** The fast passages are legato cells inside one box, repeated notes, and the whammy bar. So TAP & DIVE stays as it was; the new styles are built from what the files do.

Eleven new styles, in the lead lane's Solo Style menu and IDEAS' SOLO box:

- **CELL WITH THE CHANGES:** a one-bar cell of sixteenths that starts again on each new chord, so it lands on that chord's third every time. It ends with major thirds climbing a half step at a time into a double stop on the root, dived an octave away.
- **HOLD & ACCELERATE:** in on the downbeat with a high harmonic scooped up into with the whammy. Short bursts answered by bends, then the signature: one note held and shaken with the whammy, then struck again and again, faster each beat (eighths, eighth triplets, sixteenths). To end: harmonics a beat each stepping down the chord, each dived away, then the low root dived an octave.
- **WHAMMY FIRE:** in at full speed, then staircases of repeated notes (each note struck three to six times in triplets, then a step up). The whammy scoops into the held notes and dives about half the phrase ends away. A dive to end.
- **LEGATO THROWS:** high notes against fast legato runs down to low landings, and pickups thrown two octaves under the phrase they lead into. The fast cells stay in the key's box: one played three times in place, then stepped down. A run up into a long last note to end.
- **SQUEALS & SEXTUPLETS:** in on a harmonic squeal, then down into three-note cells cycled in sextuplets, with pentatonic leaps between. Every held note is shaken, with hardly a bend.
- **CHIMING FOURTHS:** bright and major: bends struck and let down, fourths as double stops, and a cycle of a bent note plus two fourths that runs three against four. It ends on a high bend held to the end.
- **DOTTED BEND CHAIN:** whole-step bends struck every dotted quarter (three against four), each held and shaken, with a chromatic fall in triplets between the chains and a lick played twice to end.
- **HOOK, THIRDS, HOOK:** a short hook played again and again, a middle third of major-third double stops that move with the chords (each chord's third on top), then the hook back. Nothing faster than sixteenths.
- **BENT RIFF SOLO:** a riff more than a run: whole-step bends traded with fourths in eighths, one fast roll, the rock scale with no third at all (the key's 1, 2, 4, 5 and flat 7). It falls an octave at the end.
- **TREMOLO PEDAL OUTRO:** one note tremolo-picked through the moving chords (with your instrument's tremolo key when its shortest note is a 16th). It ends on held notes stepping down the chord, each one coming in a beat early.
- **BURST AND BEND:** in on a scream, then the root and fifth struck together again and again, each burst answered by one bent note. Then a flurry of triplet cells under a fixed top note, held notes shaken with the whammy, and a dive to end.

**What every one of them does, as the files did:**

- Phrases run into each other: a rest of half a beat at most; the held notes are the breath.
- The busiest passage comes in the first half, not right at the end.
- Nearly all bends are a whole step; the big pitch moves come from the whammy.
- Every held note gets vibrato.

**Two changes for every solo, not just the new ones:**

- **Vibrato starts sooner:** about 15% into a held note (it was 30%), as in all of these files. It is fully on by two thirds of the note.
- **A new whammy scoop:** up into the note from 2, 3 or (now and then) 12 semitones under, reaching pitch in 0.06 seconds: twice as quick as the slide. It reaches only as far as your instrument's bend range (HUB > INSTRUMENTS); a range of 12 gives the full octave.

**Checked:** tests cover each style's own habit:

- the cell landing on each chord's third;
- the held note followed by the same note struck faster and faster;
- the repeated-note staircases;
- the two-octave throws;
- the cycled cells;
- the fourth double stops;
- the endings;
- the dotted-quarter bends and the chromatic fall;
- the thirds with the chord's third on top;
- the no-third scale;
- the tremolo and the stepping-down ending;
- the repeated double stops;
- hardly a rest over a beat;
- the scoop's speed and the vibrato's start.

Not checked here: the sound in Shreddage (your ears).

**Honest limit:** HOOK, THIRDS, HOOK reuses the engine's restated motif for its hook. The hook comes back, but not note for note as in the real solo's A-B-A.

**Your Pantera files are next:** read already, they become their own round (0.134.0).

## 0.132.0

**The play bar black, outlined in the gradient** (you chose it from the mock-up).

- **What changed:** the play line is now a black bar with a thin outline down both sides, red-pink at the top to orange at the foot, the same gradient as before, with the same soft glow round it. Its marker on the ruler is a black triangle outlined in the gradient.
- **Wider than the mock-up:** 4 pixels instead of 3, so the black middle still shows over the dark empty parts of the arrangement.
- **While recording:** it stays plain red.

**A crash fixed** (0.131.0 was published a few minutes before this fix went in): a part's right-click menu could still answer after its arrangement view had gone, for example after the song was closed while the menu was open, and the studio stopped. The menu now does nothing in that case. The comp handle's To Front menu got the same fix. The tests found this one, not your log.

## 0.131.0

**The playhead in the mixer's colours** (you asked).

- **What changed:** the play line is drawn like a mixer channel's lit volume fader: a 3-pixel line in the family's red / pink / orange gradient, pink at the top and orange at the foot, with the fader's soft halo round it. Its marker on the ruler is the gradient's pink. Before, it was pearl white with a pink glow.
- **Where:** the arrangement and the MIDI editor.
- **While recording:** it stays plain red, as before, so you can see at a glance that you're recording.

**OUT shows the level going out now** (you asked).

- **What was wrong:** OUT on the transport held the loudest peak since you last clicked it ("DB MAX"), so it never came down.
- **What changed:** it now shows the loudest peak of every 5 seconds ("DB PEAK"). It goes up and down with the music, as the channel meters do, but the number changes only once every 5 seconds, so it doesn't flicker.
  - The output is still read 30 times a second, so no peak is missed between updates.
  - The screen is redrawn only when the number changes.
- **A click on OUT** shows what the current 5 seconds have heard straight away, and starts a new 5 seconds.

## 0.130.0

**Auto-save no longer freezes the studio every five minutes** (your session log of 15 November).

- **What was wrong:** to write a backup, the studio asked every plug-in for its settings, on the same thread that draws the window. Each of your four Kontakt 8 instances takes about a second to answer, so every five minutes the window stopped for 0.7 to 1.4 seconds. The log caught it again and again: SLOW notes at 01:14, 01:24, 01:29, 01:39, 01:54 and 02:09, each pointing at the auto-save asking Kontakt.
- **What changed:** auto-save now asks a plug-in only when something may have changed its settings:
  - one of its parameters moved;
  - the plug-in said it changed (Kontakt does when you load an instrument);
  - its window was opened since the last backup, or is open now;
  - the studio gave it settings (a preset).
  For every other plug-in the backup uses the settings it gave last time.
- **The trade-off:** a plug-in that changes itself without telling the studio would have that change left out of the backup until something else marks it. Pressing SAVE (Ctrl+S) still asks every plug-in, every time, so saved songs are as complete as before.

**From the same log, not the studio's own code:**

- **The crash at 02:12** happened inside PR7-G 0.58.0's own window, while it was drawing itself. A bad pointer was read in PR7-G's code. The studio only passed Windows' message on, and can't catch an error inside a plug-in's own copy of JUCE. A note for PR7-G's chat describes it.
- **The 7-second freeze at 01:18** was PR7-O drawing with the graphics card, even though the studio draws without it. A note for PR7-O's chat asks for the same "no graphics card" switch.

## 0.129.0

**Solos, round two from your Metallica and Def Leppard files** (read for their shapes only, never copied; our own names). Seven new styles, in the lead lane's Solo Style menu and IDEAS' SOLO box:

- **UNISON BEND ANTHEM:** long notes struck, then bent slowly back up into themselves (the bend rises over half a second to 1.3 s), wide and singing, with one short run near the end.
  - **Honest limit:** a real unison bend holds one string while another bends up to meet it. A MIDI pitch bend moves every note on the channel at once, so here the bend comes just after the note is struck, not alongside it.
- **OCTAVE MELODY BUILD:** the melody played in octaves, every note doubled, building from held notes to a busy end.
- **OPEN-STRING PEDAL FIRE:** fast picking against the low tonic: the low note struck between the notes of a line climbing over it. It ends back down on the low root.
- **TWIN-LEAD HARMONY:** one guitar alone, then two in harmony from about two fifths of the way in. The harmony is thirds, fourths or octaves, depending on the take.
  - **Two tracks:** put the LEAD lane on two tracks: in HUB > COMPOSER TRACKS, give LEAD two track names (e.g. "Lead L, Lead R") and tick EVERY MATCHING TRACK. The upper track plays the lead and the lower one the harmony, as a real twin lead.
  - **One track:** both voices play on it. The harmonised part has no bends, because a bend would bend both voices.
- **EASTERN TREMOLO STORM:** an eastern colour (the flat second, the major third over the minor): tremolo-picked notes moving along the scale, half-step bends, a dive to end.
  - On an instrument whose SHORTEST NOTE is a 16th (Shreddage), the tremolo is played with its tremolo articulation instead of written-out fast notes.
- **WHAMMY WAIL:** the whammy bar everywhere: held notes shaken, phrase ends dived away (7 to 12 semitones), a dive or a fall-off to finish.
  - The dives only reach as far as your instrument's bend range (HUB > INSTRUMENTS).
- **TRILL & FALL TAG:** held notes trilled with the note above, phrases falling off at their ends, and a closing tag that trills, then falls off.

**New pitch-bend shapes behind them:** a slow bend, and a whammy wobble (the wheel up and down about 5.5 times a second).

**Checked:** tests cover each style's passages, the harmony's intervals, the second track getting the harmony alone, the slow bend's rise, and the wobble going both ways. Not checked here: the sound in Shreddage (your ears).

## 0.128.0

**Solos, round one from your Metallica and Def Leppard files** (read for their shapes only, never copied; our own names in the app):

What changes in every solo style:
- **Fast runs at a player's speed:** the fast passages now aim for 8 to 12 notes a second, which is what those solos do at any tempo. At 66 BPM that means 32nds, at 120 16ths, and at 200 triplets or 8ths. Before, they were always 16ths, so a slow song's run crawled at about 4 notes a second.
  - Your instrument's **SHORTEST NOTE** still wins. Shreddage's is a 16th, so on a slow song the runs stay 16ths there. Lower SHORTEST NOTE in HUB > INSTRUMENTS if you want the faster ones.
- **Bends aimed at the notes that sing:** a held note gets bent mostly when it lands on the chord's root or fifth, or the minor key's fourth. Over a major chord, its third and sixth count too: the 2nd bent up to the 3rd and the 5th up to the 6th, as in the Def Leppard solos.
- **Bends shaped by length:** a bend's rise now depends on the note. A quick one rises in about 60 ms, a long held one in up to 0.7 s (it was always 0.19 s).
- **Slides and fall-offs:** a phrase's first note now and then slides up into its pitch from three frets under. A long held note now and then falls off at its end. Both are written as pitch bend, so your bend range sets how far they reach.
- **Long first and last notes:** in a solo of 8 bars or more, the first note it lands on is held 4 to 6 beats, and the last note rings for the last 4 to 8. If the last chord comes in under it, it's struck again on that chord's root.
  - FALLING MAJOR MELODY and SUNG IN THE GAPS keep their tune-like phrasing instead.
- **BLUES HAMMER's climax:** it is now written as the repeated bends its description always promised.

Four new styles, each built on those habits:
- **REPEATED BEND CLIMB:** the same bend struck three to six times, then the next group a step higher. It ends bent up into the root or fifth, or on the top note hammered out.
- **CHORD-CHASING ARPEGGIOS:** fast arpeggios that change with every chord, melodic phrases landing on the chord's third or fifth, and a triplet climb to the top root at the end.
- **PEDAL DYAD HOOK:** a high pedal note picked between a line walking down under it, short calls played twice, and fourth double stops. It ends on the top note repeated.
- **HOT START, COOL DOWN:** in at full speed with a fast run high up, then longer, lower, slower notes. It ends in a fall-off, a held note, or a drop to the low root back into the riff.

The new endings any style can use: bent up into the root or fifth and held, a fall-off, a dive, a drop to the low root, the top note repeated, and a triplet climb out. The older styles end as before.

**Checked:** tests cover the speed at 66 and 220 BPM (and that SHORTEST NOTE wins), the repeated bends climbing, bends aimed, slides, fall-offs, the long first and last notes, each new style's passages and endings, and the pitch bend for slides and fall-offs. Not checked here: how it sounds in Shreddage (your ears).

**Round two** when you say so: UNISON BEND ANTHEM, OCTAVE MELODY BUILD, OPEN-STRING PEDAL FIRE, TWIN-LEAD HARMONY (a second track), EASTERN TREMOLO STORM, WHAMMY WAIL, TRILL & FALL TAG.

## 0.127.0

**The rhythm guitar plays its power chords through Shreddage's power chord articulation (C#-1)** (you asked):
- **What was going on:** the composer has done this since 0.63.0: a power chord becomes its root alone after C#-1 (Shreddage's power chord articulation, the same velocity layers), and single notes go back to C-1 (Sustain). But it only did it when a Shreddage profile in the Hub's **INSTRUMENTS** page was ticked for the **GUITAR LANE**. Only the Djinn bass was there to start with, and making a Shreddage profile with + NEW didn't tick the lane, so the composer kept writing power chords out note by note.
- **Now:** if your guitar lane has no instrument, **Shreddage Jupiter** goes there by itself, and on the lead lane too if that has none. If you'd already made a Shreddage profile, that one gets ticked instead of a new one being added. This happens once: if you take it off the lane later, it stays off. A Shreddage made with + NEW also takes the guitar and lead lanes when they're free.
- **Single-note riffs stay single notes:** the chugs, pedal riffs and djent-style lines (nu-metal, metalcore, modern metal) play note by note on C-1. Only a root with its fifth (and octaves) turns into the power chord key. Fuller chords with a third, tritone shapes and the high stabs are still written out, because the articulation plays only a root and fifth.
- **Checked:** a new test runs every riff kind and every section type's guitar options, with and without humanize. No power chord is left written out, and the C#-1 key is pressed throughout. Not checked here: the sound itself in Shreddage (your ears).
- **To check it:** HUB > INSTRUMENTS should show Shreddage Jupiter with GUITAR LANE lit. Rogue works the same way: tick it for the guitar lane instead if that's the one you use.

## 0.126.0

**The composer's lanes no longer get locked to the guitar** (you found that picking certain kinds of guitar chords made every other instrument follow the guitar, with SYNC off):
- **What was wrong:** four of the guitar's riff kinds (DRONING, DRIVING EIGHTHS, SYNCOPATED DRIVE, MUTED DRIVE) each came with a whole band written around them. Picking one of them in the guitar's Riff Flavour menu took over the bass, keys, lead and drums, even when the section's type was STANDARD or something else, and those lanes' menus then offered only the band's parts.
- **Now:** the band follows the guitar only when the section's **TYPE** is that kind (a DRONING chorus, a DRIVING chorus...). Picking a riff kind for the guitar on its own changes only the guitar.
- **PLAY ITS OWN STYLES:** under a section type, each lane's style menu has **Play Its Own Styles**: that instrument steps out of the type's band and plays its usual styles; **Follow the Section Type Again** brings it back. Each lane's title says **FOLLOWS THE SECTION TYPE** or **OWN STYLES**.

**SYNC TO, lane by lane** (you asked: sync the bass and drums together, or bass, drums and the synth pad, but not every instrument):
- Each lane's style menu has **Sync To**: that lane alone follows another lane's rhythm (the bass to the drums, the keys to the drums...), and every other lane plays its own part.
- It follows what the other lane really plays, its section type's part included. The SYNC key at the top still makes every lane follow one lane, as before; a lane's own SYNC TO wins over it.
- DOUBLE THE SYNC TRACK works with it on the bass and the drums. A lane others follow says SYNC LEADER on its title.

## 0.125.0

**CHORD GUIDES toned down, as you asked:**
- **Half as strong:** the guides are about half their old strength, so they sit in the background.
- **The bright sliver is gone:** that was a solid mark I drew at the start of each chord, and it looked exactly like a note.
- **Colours by how good the note is:** red for the best notes (the chord's own notes, the root a shade stronger), orange for the next best (the chord's added notes, like a 7th), pink for the borderline passing notes (in the key but not in the chord). Notes outside the key get no colour. The stripe on the piano keys follows the same colours.
- **The notes you played glow:** while the guides are on, each note you played has a soft pearl-white glow round it, so it stands out from the guides behind it.

## 0.124.0

You asked for the intro and outro ideas next, from your first 22 MIDI files (the rock bands). That's **seven new section types**: five intros and two outros. As before, only the songs' shapes were used, never their notes, and the names are ours. They come after the existing ones in an intro or outro block's TYPE menu. Each instrument has its options in its menu.

**New intro types**
- **BASS RIFF WITH TOMS:** the bass alone on the riff, with the floor tom doubling every note. A guitar can tick a high note on the quarters, or stay out until the last quarter and then play the riff. The kick and snare come in for the last quarter.
- **PEDAL SEESAW, DOUBLE KICK:** eighth chugs rocking from the key's low tonic to the notes a third to a sixth above it, over sixteenth kicks with the snare on every quarter. Every fourth bar is a burst of sixteenths a step under. The lead can play two high voices over it.
- **TWO CELLS IN THREES:** the guitar cycles root, root, fifth in sixteenths across the beats, following the chords. The keys cycle three stepping notes over it that never change with the chords, getting louder as they go. A second guitar option adds a flick, then strums the full chord from halfway.
- **KIT HITS IN PAIRS:** the kick, snare, hat and guitars together in pairs of sixteenths on the dotted grid (1, 2-and, 4), then a bar with just one crash. The keys can play high notes on the same dotted grid.
- **GAPPED PEDAL, BUILD INTO THE VERSE:** the low root in sixteenths with gaps on 2 and 4 and the octave on 3, the kick on every chug, crash quarters. The last two bars are a build (kick sixteenths, snare and crash eighths) into the verse.

**New outro types**
- **EVERY OTHER BAR EMPTY:** the chorus thinned out. A bar of the chord (held, or struck in eighths), then a bar of space, in turn, with a high quarter-note arpeggio over it. The drums alternate a groove bar with a bar of just a kick and crash on the 1, and the last chord is held.
- **SINGLE-NOTE BAR, CHORD BAR:** a bar of low single notes in eighths (the 1 left empty), then a bar of power chords. The drums have the snare on 3 only, a syncopated kick, a crash on every quarter and a shaker. The keys play high notes on the dotted grid.

**Left out on purpose:**
- **The intro with a short bar every four:** you said no time signature changes.
- **The ending that slows the tempo while the last chord rings:** the composer writes notes, not tempo changes. I can add that if you want it.

**What I couldn't check:** how they sound. The tests check the shapes (where the toms, kicks, snares, gaps and pairs land, the keys' cell not following the chords, the empty bars, the held last chord). They also check that every option of every lane writes a different part.

## 0.123.0

Two things you asked for: the speed pass (the lag dragging the cycle, and the rough first click in the track list), and the pre-chorus ideas from your first 22 MIDI files (the rock bands).

**Dragging the cycle, in the MIDI editor and the arrangement**
- **What was wrong:** every mouse move while you dragged the cycle (an end, or the whole range) counted as a full change to the song. The studio rebuilt every track for the audio engine. It saved a whole copy of the song as an undo step. Every open view (track list, Inspector, mixer, MIDI editor, arrangement) redrew from scratch. On a big song that's a lot of work dozens of times a second.
- **Now:** while you drag, only the cycle's two ends go to the audio engine, so what you hear loops at the new place straight away. Only the cycle strips are redrawn. When you let go, it's one change and **one undo step** (it used to leave dozens in the Edit History).
- **Clicking or dragging the playhead along a ruler** had the same problem: every view rebuilt itself each time. They all draw the playhead from their own clocks anyway, so that's gone too.

**The first click in the track list after opening a song**
- **What I think it was:** to know whether a track's instrument has a window to open, the studio asks the plug-in. A VST3 answers by building its whole editor. That's slow for big instruments (Kontakt, for one), and it happened on the first click on each track, through the Inspector. Now the studio takes it that a VST3 has an editor (nearly all do) without building it. If one hasn't, its window shows its knobs plainly.
- **Two smaller things on the same path:**
  - A song with a PR7-D drums track now sends PR7-D its song while the song opens (inside the progress box), not on your first click.
  - A track click (or arming, or SNAP) no longer makes the studio re-check every linked section block's music. Only real edits do.
- **What I couldn't check:** your plug-ins aren't here, so I can't time your exact click. The session log notes SLOW pauses since 0.113.0: if a first click still sticks, the log will say where.

**Six new pre-chorus types** (shapes only from the songs, our names; after the existing ones in a pre-chorus block's TYPE menu)
- **SHIFTING BURSTS, KICK JOINS:** muted bursts of four sixteenths, moved a beat later the next bar, then two bars of eighths into the next chord. The drums start half time and from halfway the kick joins every burst. The last bar is snare eighths and a stop.
- **SNARE CARPET BUILD:** no kick. The snare and a crash on every sixteenth (one left out a bar for breath) for four bars over the riff, then the groove comes back with a shaker in eighths.
- **PEDAL WITH OPEN-HAT BEATS:** the low root on every sixteenth but the downbeat, every second bar climbing a half step at a time into the next. Open hats on the beats, the snare on the "e" of 1, on 2 and on 4.
- **CHROMATIC CHUG, TREMOLO TRIAD:** a chug rocking between the root and the half step above (every fourth bar on the minor third). The lead can tremolo-pick a high triad over it: the key's own, or the relative major in a minor key. The plain groove turns into off-beat kicks halfway and ends in a sixteenth snare roll.
- **OFF-BEAT SNARE, LOW BURSTS:** the snare and an open hat on every off eighth, never on 2 and 4, under low muted bursts. Optionally a crash on every eighth.
- **THREES ACROSS THE BAR:** the waltz feel from one song kept in 4/4 (you said no meter changes). Three-beat cells run across the bar lines (a power chord, then four muted eighths), with matching three-beat drum cells. It turns into straight eighths from halfway.

Every type's bass offers DOUBLES THE GUITAR, ROOT QUARTERS and LOCKED WITH THE KICK.

**What I couldn't check:** how they sound. The tests check the shapes (where the bursts, pedals, hats and snares land, the triad's notes, the three-beat cells) and that every option of every lane writes a different part.

## 0.122.0

You chose the bridges and breakdowns first from the ideas left in your first 22 MIDI files (the rock bands). That's **13 new section types**: 9 bridges and 4 breakdowns. As before, only the songs' shapes were used, never their notes, and the names are ours.

Each type sets what every instrument does, with options for each instrument in its menu. They come after the existing types in a block's TYPE menu.

**New bridge types**
- **ONE GUITAR RUNS, THE BAND HITS:** one guitar keeps root-and-fifth eighths going without a break, while the bass and drums play only the hits together (late in the bar, an empty bar in every four, a pickup into the next section). The guitar can add power chords on the hits.
- **TWIN TREMOLO RUSH:** two guitars tremolo-pick a third apart, stepping up and back each bar. The kick and snare play together on a gapped sixteenth grid, and the last bar stops halfway.
- **RING & CHUG SPLIT:** chugs on the gapped grid with the kick in 3+3+2, then halfway the chords ring for whole bars over crash quarters.
- **DRUM BURSTS & PULSE:** no cymbals. The kick and snare play bursts and bars of sixteenths, a chord rings every two bars, and the keys keep one note pulsing in quarters.
- **LAYERED FLOOR BUILD:** the kick on every eighth and toms closing each bar. The guitars come in by stages (a picked figure, then a high tremolo), building into a snare roll.
- **UPPER-FIFTH CHORDS OVER A MOVING BASS:** the guitar holds a power chord on each chord's third for two bars while the bass moves under it every bar. This gives the open "major seventh" colours.
- **CHROMATIC CREEP, NO BACKBEAT:** the low root, then its two half steps above, and a quick flick at the bar's end. Sparse kicks, the snare only once every two bars, long lead notes at the end.
- **CLIMB UNDER A TRILL:** the chords are voiced higher bar by bar, the bass walks a half step into each new chord, and the lead trills two notes.
- **KEYS CARRY THE CHORUS ALONE:** everyone drops out but the keys, which play the chords with each change pushed an eighth early and a high pedal on top. It suits the spot before the last chorus.

**New breakdown types**
- **ONE BAR OF CHUGS, THREE OF AIR:** a bar of sixteenth chugs, a bar of two hits, then two bars of space with only the ride keeping time. The guitar can fill the space with a rocking figure the second time round.
- **CHUGS UNDER SPARSE HITS:** unbroken low eighths with their half steps and octave, under only one or two big drum hits a bar. It builds over the last quarter.
- **DOUBLE-HIT UNISON RIFF:** the guitars and bass in unison with double hits, held notes and sixteenth runs, and the kick on every hit. The lead can trill over the second half.
- **ARPEGGIO, THEN THE RIFF UNDER IT:** the drums and guitars drop out under a keys arpeggio, then the riff and the band come back under it halfway (or a quarter in), stopping on the and of 1 of the last bar.

**What I couldn't check:** how they sound. The tests check the shapes: where the hits land, the gapped grid, the guitar on each chord's third over the moving bass, the creep's half steps, the pushed chords, the silent bars and the stop. They also check that every option of every lane writes a different part.

## 0.121.0

You asked for the MIDI editor to show which notes fit the chord, plus a faint tint for the rest of the key.

**CHORD GUIDES in the MIDI editor.**
- A new key in the editor's side panel, under SNAP. It's on to start with, and the editor remembers your choice.
- Wherever the chord track has a chord, the piano roll lights that chord's notes in every octave, for exactly as long as the chord lasts:
  - the **root** with the strongest red stripe;
  - the **3rd and 5th** in pink (or a sus chord's 2nd / 4th, and a slash chord's bass note);
  - **added notes** like a 7th, 9th or 11th in a lighter orange;
  - the **key's other notes** with a very faint pearl tint, so the safe passing notes show too.
- When the chord changes, the lit rows change with it, so a two-chord bar shows two sets.
- **The piano keys** on the left light up the same way for the chord under the playhead, and follow it as the song plays.
- Each lit row also gets a short solid mark in its colour where the chord starts, so red, pink and orange are easy to tell apart.
- It's drawn behind the grid and your notes, so the notes stay as easy to read as before.
- **Transposed parts:** if the part has a TRANSPOSE on the info line, the guide shows the rows that will *sound* right. For example, with the part transposed +2, the written B-flat row lights as the C chord's root.
- **Where it doesn't show:**
  - where there's no chord on the chord track (before the first chord, or in a gap between chords);
  - in the drum view, or on a drum track.

**What I couldn't check:** how it looks on your screen at your size; the screenshot shows how it renders here. The tests check every level: root, 3rd/5th, added notes and key notes under C, G7 and A minor; nothing in a gap; the transpose; drums left out; the stripes drawn redder than the plain rows; the key turning it off and on.

## 0.120.0

Your two composer tweaks.

**Every lane's keys in two rows.**
- When the lanes were short, all the keys were squeezed into one row and their words couldn't be read. Now every lane has two rows under its name, whatever its height:
  - **First row:** ON, LOCK, ROLL, then the style.
  - **Second row:** TRACK, BUSY, the string choice (bass and guitar), then OCTAVE.
- The lane headers are 60 pixels wider to give the words room; the notes beside them are that much narrower.
- The small "heard on ..." line under the keys shows only when the lane has room for it.

**OCTAVE: a lane up or down an octave.**
- A new key on every lane but the drums. Click it for Up an Octave, Down an Octave, or a set amount from +2 to -2 octaves (As Written is 0). The key lights up while the lane isn't as written.
- It moves the whole lane's notes, your pasted riff included when it's on that lane. Keyswitches (string choice, power chords, articulations) stay on their notes.
- It's done last, so a lane following through SYNC follows what was written, not the moved octave. For example, the bass doubling a guitar you moved up still plays the guitar's riff at its own octave.
- It's kept with the composer's settings and with each built section, so BUILD INTO and later rebuilds (a chord or type change) keep the octave.
- I don't stop you going past the instrument's range: if you move a 7-string guitar part down, the low notes go under its low A. That's on purpose, in case the track plays something else.

**What I couldn't check:** how the moved parts sound. The tests check the notes move 12 semitones per octave, the keyswitches don't, the drums never move, the setting is kept, and every lane's keys sit in two rows inside the header without overlapping.

## 0.119.0

You asked for Cubase's Insert Silence / Delete Silence to move the whole song, and found that the section menu's insert made a copy of the Intro. Both fixed.

**Insert Silence and Delete Time move everything, when the range covers every track.**
- Press **2** for the Range tool and drag from the top track to the bottom one over the bars you want, e.g. bar 1 to bar 5 for four bars before the song. Then right-click and choose **Insert Silence** (Ctrl+Shift+E) or **Delete Time** (Shift+Backspace).
- With every track in the range, it now moves:
  - every track's parts, hidden tracks too;
  - the chord track;
  - the markers;
  - the tempo changes;
  - the time-signature changes;
  - the automation, the master's included;
  - the SECTIONS row.
- Before, only the parts moved, so the chords, sections and tempo ended up out of line with the music.
- **The SECTIONS row:**
  - Silence on a block's edge (bar 1 before the Intro, for example) adds a new empty block of that many bars, named like the block it goes in front of.
  - Silence inside a block makes that block longer.
  - Delete Time shortens the blocks it covers and removes any block wholly inside it.
  - A block made longer or shorter is unlinked from its linked copies, since its music no longer matches theirs.
  - A block holds 64 bars at most. Anything past that becomes a new block after it.
- **Whole bars:** the signatures and the SECTIONS row follow only when the range is whole bars (it is when SNAP is on and you drag along the bar lines). A range of a beat or two still moves the music, chords, markers, tempo and automation, but leaves the signatures and the blocks as they were.
- A range over only some tracks works as before: just those tracks' parts move.
- It's all one undo step.

**The block menu's "Insert a Section Before / After" adds an empty block.**
- It's renamed "Insert an Empty Section Before / After".
- Before, choosing a name the song already had (Intro before the Intro) made a linked copy of that block, music and all. Now it's always an empty block of 8 bars; change its LENGTH to 4 if you want.
- For a linked copy, use **Duplicate**.

**What I couldn't check:** nothing here is sound, so the tests cover it: four bars inserted at bar 1 and taken out again (the notes, chords, marker, tempo ramp, the 3/4 change moving from bar 9 to bar 13, the automation, the blocks), silence inside a block, Delete Time across two blocks and over a whole one, a range over one track only, and the menu's empty block.

## 0.118.0

The verse round: ten new verse types from your song files, all in 4/4, plus two drum ideas. As before, they're shapes only; nothing is copied.

**Ten new verse types.** A verse block's TYPE menu has them after MUTED DRIVE. A pre-chorus block's menu lists them too, since it offers the verse types after its own.
- **PICKED LINE, KICK IN THREES** (Rose of Sharyn's 6/8 verse, in 4/4):
  - One guitar picks single notes round each bar's root on every eighth. The other option adds a power chord rung under it.
  - The drums play the kick three times a bar, on 1, the "and" of 2 and 4 (3+3+2), with the snare and the ride's bell on the eighths between.
  - The other drum options: RUNNING THREES (a kick every third eighth, running across the bar lines, so it lines up again every three bars) and STRAIGHT ALTERNATION (kick on the beats, snare on the "ands").
- **PICKED OSTINATO:**
  - The power chords drop out for a high three-note picked cell, a low picked line round the root, a high tremolo, or the guitar out.
  - Under it, a held-back full beat or KICK AND HATS ONLY (no snare).
- **SKANK LINE:**
  - A single-note line on every eighth: the bar's root as a pedal every other note, the notes a half step, minor third, fourth and fifth above it in between, and a falling turn in the eighth bar.
  - The drums play the skank beat: snare on every beat, kick on every off-beat eighth.
- **LINE OVER HITS:**
  - The skank line over a chord struck on each bar's first beat and left ringing.
  - The kick and crash play only with those hits, then on dotted quarters, then a fill.
- **THREE BARS AND A STOP:**
  - Three bars of muted sixteenths (a fixed low note under the chord, or a stream with gaps).
  - Every fourth bar the whole band hits beat 1 together, then silence.
  - FOUR ON THE FLOOR under it.
- **SIDESTICK PULSE:**
  - Low single eighths (or a chord rung each bar), a side stick on every beat and nothing else.
  - The bass comes in halfway.
  - A high pedal note on the keys at each phrase start.
- **OFF-BEAT SNARE:**
  - A chord rung every other bar, or low bursts.
  - The snare and an open hat together on every off-beat, the kick syncopated, no backbeat.
- **CHUGS, THEN DOTTED HITS:**
  - Sixteenth chugs with holes for three bars, then a bar of dotted-quarter hits.
  - The kick plays a displaced pattern with a china on each kick, or follows the chugs.
- **PEDAL RIFF IN SIXTEENTHS:**
  - One guitar's sixteenth riff: the low root every other note (or in pairs), the others climbing the minor pentatonic, a flick at the end of every second bar.
  - A plain rock beat under it that doesn't follow the riff.
- **TRESILLO RIFF:**
  - Power chords on a 3+3+2 figure in the first half of the bar, then rest (every fourth bar the figure through the bar), or the figure one bar and chugs the next.
  - A high keys ostinato on the key's fifth that ignores the chord changes.
  - Hats and a sparse kick, or the snare on the riff's hits.

Every type has its own guitar, bass, keys and drum options, and the bass's last option is always LOCKED WITH THE KICK. The lead keeps its own styles.

**FOUR ON THE FLOOR** is also MUTED DRIVE's new fourth drum option: the kick on every beat, the snare on the "ands" of 1 and 2 and on 3 and 4, sixteenth hats.

**Deleting a section** (you asked): right-click the block on the SECTIONS row, MORE..., Delete. The block and its music go, and everything after moves up to close the gap. It's one undo step.

**What I couldn't check:** how any of it sounds. The tests check the shapes, such as the 3+3+2 kick, the stop bar's silence in every lane, the skank beat and the pedal, and that every option is a different part.

## 0.117.0

The last three ideas from your song files, put where we agreed. As before, they're shapes only; nothing is copied.

**PUSHED FOUR-CHORD TURNAROUND: a guitar option under DRIVING and SYNCOPATED DRIVE.**
- The last bar of every four plays four quick chords instead of one, each a pair of muted sixteenths into a hit (`mmx-x-mmx---mmx-`). The other three bars play the type's first shape.
- In a minor key the four chords are bVII, i, III, iv (in A minor: G, A, C, D), as in your song. In a major key I use V, I, iii, IV: that's my own choice, the same moves through the major scale.
- In that bar, whatever else is chosen:
  - the bass plays the same pushes;
  - the drums keep their downbeat, then put a tom on each push and a crash on the last one;
  - the keys stay out, because their chords would be the chord track's, not the turnaround's.
- What doesn't follow the turnaround: that bar plays its own four chords, not your chord track's. All four are in the key, but the lead and the melody keep playing over the chord track's chord there.

**DOMINANT PEDAL ENDING: a bass option under DRIVING and SYNCOPATED DRIVE.**
- The bass plays its line as usual, then holds the key's fifth (E in A minor) on every eighth while the chords keep moving above it. That's the last four bars of an 8-bar chorus, the last two of a 4-bar one.
- The second half of the idea, the guitars climbing back into the chorus, is the WALK UP choice already in a block's INTO THE NEXT menu.
- LOCKED WITH THE KICK is still last on the bass menu. One side effect: a DRIVING or SYNCOPATED DRIVE block built before this with LOCKED WITH THE KICK chosen now reads that choice as DOMINANT PEDAL ENDING when it's built again. Pick LOCKED WITH THE KICK again on those blocks.

**FALLING OCTAVE PEDAL: a new outro type, and a lead option under DRIVING.**
- **The outro** (last in the Outro / Ending / Tag / Coda TYPE menu):
  - The guitar keeps a chug riff going (or open power-chord eighths).
  - The lead plays one note of the key and its octave on every eighth, held four bars, then a step lower down the scale: in A minor A, then G, then F, then E.
  - The drums play a kick on every eighth, a crash on every beat and a snare on the first beat of every second bar, or a straight groove instead.
  - The last bar is three stabs on its dotted quarters from the whole band, the last left to ring.
- **Under DRIVING**, FALLING OCTAVE PEDAL is the lead's fourth option, for a last chorus. It's close to 0.116.0's OCTAVE PEDAL, but that one picks the best-fitting note and stays on it; this one walks down a step every four bars.

**What I couldn't check:** how any of it sounds. The tests check the shapes: the chords and their places in the turnaround bar, the bass on the fifth, the octaves falling, and that every option is a different part.

## 0.116.0

The other chorus candidates from your song files: four more chorus types, and three more drum parts under the chorus types you already had. As before, each was read from your songs for its shape only; nothing is copied.

**Four more chorus types.** A chorus block's TYPE menu now has these after the four from 0.115.0:
- **TOM GROOVE RIFF:**
  - The guitar plays off the beat, in eighths or single notes.
  - The drums play toms where the hats would be. The other options are a march (the kick and the floor tom together on every sixteenth) and toms alone.
  - The bass plays a burst of sixteenths from the downbeat, then leaves space. Later in the section it fills each bar's second half with the chord's notes.
  - The lead can play an eighth-note figure in the upper middle.
- **RING, THEN ANSWER:**
  - The guitar rings a chord, then answers it with hits or with eighths.
  - The drums are half time, with open hats or the ride.
  - The lead plays long high notes that fall a step every two bars.
- **HALF-TIME CHORDS WITH AN OCTAVE PEDAL:**
  - The guitar holds its chords, or splits each bar into two halves.
  - The lead picks one note of the key doubled at the octave on every eighth, changing only every four bars. It picks the note that sits best with those bars' chords.
  - The drums play half time with a 3-3-2 kick, or the snare and a crash on 1 and 3.
- **CHUG BAR, CHORD BAR:**
  - The guitar plays a bar of chugs, then a bar of chords (or chugs only).
  - The kick follows every chug.
  - The lead can add a high three-note squeal falling over the end of every other bar.

The keys can hold one soft high note a bar, or stay out. The bass's last option is still LOCKED WITH THE KICK.

**More drums under the chorus types you had:**
- **DRIVING** has two new drum parts:
  - CRASH ON THE BACKBEAT: a crash with every snare on 2 and 4, the kick and a closed hat on 1 and 3.
  - TRIBAL CALL & ANSWER: a two-bar call and answer. One bar has snare-and-crash hits against the kick; the next has the kick under side-stick clicks.
- **DRONING** has THE GROOVE CARRIES ON: a busier groove with open hats, so the drums keep moving while the guitar rings.

**What I couldn't check:** how any of it sounds. The tests check the shapes (where each note lands, which drums play, that every option is a different part), not the feel.

## 0.115.0

Two of your asks: four new chorus types from your song files, and the guitar solo rebuilt from the Pink Floyd and Guns N' Roses solos you uploaded.

**Four new chorus types.** A chorus block's TYPE menu now has these after DRIVING, SYNCOPATED DRIVE and DRONING. Each was read from your songs for its shape only; nothing is copied.
- **PUSHED CHORDS UNDER A FIXED HOOK:**
  - The guitar strikes power chords rarely and holds them, every chord change pushed a beat early over the bar line.
  - The lead plays a two-bar hook using only the key's 1, 2, 3 and 5, so the same notes fit every chord.
  - The bass doubles the pushes.
  - The keys hold a high note with a second voice stepping under it.
- **TWIN HARMONY, HALF TIME:**
  - The lead plays a line on a 3+3+2 figure, doubled a third under.
  - The guitar rings a chord on each bar's first beat, or locks to the line (at the end, or all through).
  - The drums are half time.
- **SIXTEENTH WALL, HALF-TIME KIT:**
  - Muted power chords on every sixteenth, with a three-chord turnaround every fourth bar.
  - The bass is in sixteenths on the roots.
  - The kit plays half time under it, with crash or ride eighths and a kick-and-snare turnaround.
- **GROUPED STREAM:**
  - One guitar plays an unbroken wall of eighths, or eighths grouped five, a rest, five, a rest, four.
  - The bass and the kick play in groups whose rests fall just off the beat.

Each instrument has its own options in its style menu, and the bass's last option is always LOCKED WITH THE KICK.

**The guitar solo, rebuilt.** Three readers measured every solo in the new files, shapes only. Real solos turned out to work quite differently from ours, so every solo style now follows what they do:
- **Phrases end on held notes.** Most phrases are a short pickup running into one long held note, which gets the bend or the vibrato. That held note is the breath; real silences come only now and then (ours rested after every phrase).
- **Phrases start off the beat.** Only about one in five real phrases starts on beat 1. Ours now start on an "and", on beat 3 or in the last beat, tied over the bar line.
- **Busy passages come in waves.** There are one to three of them, each followed by a calm stretch. Ours used to get busier and busier to the end.
- **The solo peaks past halfway and comes back down.** The register climbs to about 70% of the way through, then falls to end on a held root. Ours used to climb to the very end; the styles built around ending high still do.
- **Bends are mostly whole steps**, onto chord tones. Bends of a step and a half or more are now rare (real solos had 4 in 101).
- **Pre-bends.** Some notes are bent before they're struck and let down onto their note.
- **Bends rise in about 0.2 seconds at any tempo**, not a share of the beat.
- **Vibrato goes on held notes only.**
- **Chord tones where a phrase lands, not forced onto every beat.** The pickups move by step, falling more often than rising.

**Ten new solo styles** (our names), from those solos:
- **SINGING BENDS:** few notes, each phrase a pickup into one long bent note.
- **SHUFFLE CONVERSATION:** a blues shuffle in triplets; a call and its answer played twice.
- **SLOW BUILD WITH RAKES:** a ballad build; waves of fast falling flurries with chord rakes between them.
- **FALLING MAJOR MELODY:** major key, each phrase lower than the last, grace notes into the held notes.
- **SUNG IN THE GAPS:** an eighth-note melody starting mid-bar. It comes back when the chords come round, and the second half is an octave lower.
- **ROLLING SEQUENCES:** opens on one held low note, then builds in waves of turning cells.
- **LAID-BACK SWEET BENDS:** behind the beat, slow bends, walking down to a long low root.
- **THEME EVERY ROUND:** the opening phrase comes back each time the chords come round, with fast figures in the later rounds.
- **TWO SPEEDS:** a slow, bendy first half, then one fast passage.
- **LICK TWICE TO END:** the blues scale, fourth double stops, and a two-bar lick played twice to finish.

**BY STYLE now picks one of these** from the guitar STYLE:

| Guitar STYLE | Solo style |
|---|---|
| Rock, nu-metal | SINGING BENDS |
| Thrash, groove | LICK TWICE TO END |
| Metalcore | ROLLING SEQUENCES |
| Shred | TWO SPEEDS |

The sixteen player styles keep their own tricks (tapping, dives, sweeps, squeals) but now phrase the new way.

What can't be checked here: how the solos sound. That's for your ears; tell me what to change.

## 0.114.0

Three of your asks: the song's key on the SECTIONS row, your riff on the lane you choose, and a CLEAN GUITAR lane.

**The song's key on the SECTIONS row.** The row has a KEY button ("KEY: C MAJOR"). Choose a key and everything in the song moves into it in one undo step:
- **Chords:** the chord track's chords.
- **Notes:** every pitched track's notes. Drums aren't touched.
- **What the composer built:** its recipe is noted in the new key, so a later rebuild stays in it.

How the move works:
- **Same mode** (C major to D major): everything moves up or down the short way.
- **Major to minor, or minor to major:** each note goes to the same step of the new scale. E in C major becomes Eb in C minor. A chord built on the old key's own scale takes the new key's chord on that step: F becomes Fm, Am becomes Ab.

**All Sections Synced to One Key** is in the same menu and is on to start with. While it's on, every section is in the song's key, and changing the key anywhere (the row, a block's editor, the composer's KEY box) changes it for the whole song.

Untick it for key changes:
- A block's editor then has THIS SECTION'S KEY, which moves only that section's music (and its linked copies).
- The block shows its own key, and the KEY button reads "KEY: C MAJOR +".
- The chord track's key strip follows each section's key.

Tick it again and every section moves back into the song's key.

**MY RIFF on the lane you choose, exactly as you played it.** + MY RIFF now has BUILD A SECTION FROM MY RIFF (from the selected part, or a MIDI file) as well as ONLY LOAD MY RIFF. After THIS RIFF IS MY... you choose the lane it plays on: guitar, bass, lead, clean guitar, chords, melody or drums.

On that lane the riff is played note for note:
- No humanize, no transition changes and no playable-note trimming.
- No keyswitches added.
- It's repeated to the section's length, nothing more.

The lane is locked, and every other lane follows its rhythm. That's SYNC on your riff's lane, with the bass doubling it, so the band's first parts are built off your riff. Dragging a part onto the composer asks for the lane too. "My Riff Plays on the..." moves it to another lane later.

**CLEAN GUITAR, a lane after LEAD.** Its styles are the clean parts:
- Ringing arpeggio, picked chord, sparse clean notes, held chord & pulse.
- Pedal hook, muted dyad walk.
- Still shape in threes, still shape in sixteenths, still cluster.
- Swelled melody.

It's off until you turn it on, so songs build as before. It goes onto a "Clean Guitar" track. COMPOSER TRACKS in the Hub has a row for it, so you can point it at your own clean guitar track or tracks.

**Your 22 song MIDI files** in the manuals repo have been read for their shapes only (nothing copied). What they suggest for new section types is in the reply that comes with this release. You choose which to build first.

## 0.113.0

Two of your reports: the screen pausing when you click a track, and the studio hanging when you close or open a song.

**Closing a song shows its progress.** Closing a song unloads every plug-in in it, one after another. Kontakt and similar plug-ins can take several seconds each to unload. Before, nothing showed on screen while that happened, so the studio looked hung and Windows could call it "Not Responding". Now the progress box shows each track as its plug-ins unload ("Closing the song: unloading Bass's plug-ins (3 of 12)"). Opening a song does the same for the song it replaces, then shows each plug-in loading as before.

**Closing back to the Hub no longer loads PR7-K for nothing.** Closing a song used to make a fresh empty song with a PR7-K track. The next song you opened unloaded that track straight away. Now closing to the Hub leaves no track at all, so one load and one unload are gone.

**Clicking a track: what I found, and what I need from you.** I timed a track click in a heavy test song: 30 tracks of 2,000 notes each, the full window three screens wide, and the composer open with a 100,000-groove library. Each click took about 3 ms in the studio, plus about 40 ms to redraw the window. Nothing in the studio comes close to the second you see. That points at your plug-ins (Kontakt and the like) being asked something when a track is selected, and I can't load them here.

To find it, the session log now writes down any pause of the screen over 0.7 s. It records what the screen was doing at that moment: which plug-in or which part of the studio, with the calls by name. It writes at most one such note every 15 seconds and 30 a session. A hang over 10 seconds is still written as FROZEN, as before.

Please do this:
1. Install 0.113.0.
2. Click a few tracks, then close a song and open one.
3. Send me the newest log from the Logs folder beside the studio's settings: `%APPDATA%\Paragon PR7-S\Logs`.

The SLOW and FROZEN notes in it will show what to fix.

## 0.112.1

**The composer is fast again with your 100,000-groove PR7-D library.** You said the composer lagged so much it was unusable. Your library was the cause.

What was wrong: on every roll, generate, style change or song edit, the composer went through all 100,000 grooves word by word, twice, looking for "verse", "chorus", "fill" and so on in each name, and copied the whole list each time. Measured here with 100,000 grooves:

| | 0.112.0 | 0.112.1 |
|---|---|---|
| ROLL / GENERATE | about 0.5 s | about 1.5 ms |
| The drums lane's menu | 3.5 s | 3 ms |
| Opening the composer | 0.5 s | 26 ms |
| Reading PR7-D's library (once, and again after PR7-D changes it) | 1-1.4 s with the screen frozen | in the background, the screen free |

What changed:
- Each groove's words are read once, when the library is read, not on every click.
- Choosing a groove keeps only the best few (it picks among the top 8, and fills among the top 4) instead of sorting all 100,000.
- The groove list is shared, not copied every time the composer looks at it.
- PR7-D's library is read on a thread of its own. The first time you open the composer in a session, the drums lane uses its own beats for a second or two, then switches to your library grooves once they're read.

The grooves chosen are exactly the same as before: a test checks the quick way against the old one for every section, beats and fills.

## 0.112.0

**COMPOSER TRACKS: choose which tracks each composer lane plays on, and play a lane on two (or more) tracks.** You asked for the bass lane to find your "Bass" track by default, and for the guitar to go to your guitar left and guitar right.

- **A new Hub tab, COMPOSER TRACKS** (under TRACK COLOURS). A row for each composer lane: BASS, GUITAR, LEAD, CHORDS, MELODY, DRUMS. Each row has:
  - **TRACK NAMES:** the names of the tracks that lane plays on, separated by commas (for example `Bass, Bass DI, Djinn`). Upper or lower case doesn't matter. The lane plays on the first track it finds with any of those names. The first name is also what BUILD calls a new track when none exists.
  - **EVERY MATCHING TRACK:** on, the lane plays on every track with one of those names, so `Guitar L, Guitar R` with this on writes the riff onto both. Off, it plays on the first one only.
  - Under each row: what that lane finds in the song you have open (`IN THIS SONG: GUITAR L + GUITAR R`), or the track BUILD will make.
- **PLAY THE COPIES A LITTLE LOOSE** (on at first): when a lane plays on two or more tracks, each copy after the first is humanized again with its own small timing and velocity differences, like a second take, so left and right aren't the exact same performance. Velocities stay in their layers (palm mutes stay palm mutes). Off: the same notes on each track.
- **ALL BACK TO THE USUAL NAMES** puts every lane back to Bass, Guitar, Lead Guitar, Piano, Melody and Drums, one track each.
- In the composer, a lane's TRACK key shows every track it plays on (`TRACKS: GUITAR L + GUITAR R`). HEAR, USE ALL, BUILD and a lane's own Use write and play on all of them. A track you pick in a lane's TRACK menu still wins while the composer is open.
- A block on the SECTIONS row built onto two tracks keeps both: change its chords and both are rebuilt, the second still its own looser take.

Worth knowing:
- The names must match whole track names (`Guitar L` won't match `Guitar Left`); add both if you use both.
- A lane's volume in the composer moves the first of its tracks.
- Dragging a lane out as a MIDI file gives the first take.
- I can't hear these here: tell me if the looser copy is too loose or not loose enough.

## 0.111.0

**Intros and outros get types of their own** (the last step of your plan for section types; your songs' openings and endings read for their shapes only, our names). An **Intro** block's TYPE menu starts with ten new types, and an **Outro**, **Ending**, **Coda** or **Tag** block's with nine; DRONING and OPEN CHORDS / STABS are still under them. Each type writes the guitar, bass, keys and drums (one of them the lead too), with options in every lane's menu.

Intros:
- **RIFF ALONE, THEN THE BAND** (Faster, Black, Jaded, Going Under): one palm-muted line spelling the chords (each move an eighth early), or the chug riff, alone; the band lands together halfway, the drums with a fill into it.
- **FULL BAND FROM THE DOWNBEAT** (Stricken, The End of the Dream, Wildfire, This Calling): the riff at full force from beat 1, or a unison three-note cell turning against the bar.
- **ARPEGGIO BUILD** (Waterhaul, Come Clarity, Masterpiece, Waffle): a clean sixteenth arpeggio alone, the bass coming in by stages (a held note, eighths, then doubling), the heavy guitar and double kick as a wall for the last quarter.
- **KEYS HOOK OVER A LOOP** (In The End, Papercut, Crawling): a keys hook in quarters (or a sixteenth ostinato) over a light loop, the bass from halfway, a guitar pickup of octave sixteenths at the end.
- **SWELL AND DRONE** (Another Life, Circle With Me): two high notes swelling in every two bars, one guitar chord swelled in halfway, a snare pickup into the next section.
- **STAB CALLS** (Clown, Sweet Sacrifice, Ten Ton Hammer): four stabs, a chord a half step down, the octave ringing, with the toms in unison; then a riff on the root and its half-step neighbours. Or burst-and-silence calls.
- **TREMOLO SWELL** (At the End of August): root and fifth tremolo-picked over the ride alone, the groove coming in halfway, the last bars one guitar alone playing the riff.
- **HOLD AND ANSWER** (The End of Heartache, Whole): a low chord held, answered by two hits a minor third up on 3 and 4, or by a high clash in eighths.
- **DOWNBEAT HITS UNDER A LEAD** (All Night Lights): the band hits only each bar's first beat while the lead plays a sixteenth pedal melody; a snare roll at the end, or a blast from halfway.
- **RIFF WITH DRUMS BUILDING** (This Fire Burns): a gallop or chug riff steady while the drums build from single hits to a groove to a double-kick carpet.

Outros:
- **INTRO RETURNS, LAST CHORD RINGS** (Parallels, This Calling, Clown, Left Behind): the opening riff (or muted line) back, then the last chord rung out with a crash.
- **WINDING DOWN** (Tears Don't Fall, This Fire Burns, Another Life): chords on the beats, then half notes, then whole notes, then the last chord held. Your songs also slow the tempo there; this only thins the rhythm (slowing down would need the tempo track: say if you'd like that as an option).
- **DEAD STOP** (Wildfire, Whole, Ten Ton Hammer, Crawling): the riff to the end, cut off on beat 3 of the last bar with nothing left ringing (a snare flam on the last hit).
- **STABS, THEN RING** (Another Life, Masterpiece): two quarter-note stabs a bar (or pushed chords), then the last chord rung out.
- **FILL AND FINAL HIT** (Faster, Sweet Sacrifice, your band's drums): the riff, a bar walking muted single notes over a fill down the toms, one big chord with a kick and a crash.
- **HOOK ALONE TO THE END** (In The End, Waterhaul, Left Behind): the band stops on one hit; a clean arpeggio or the keys' hook carries on alone to one held note, the drums winding down or out.
- **SPEEDING HITS** (The Void): one chord hit by the whole band in half notes, then quarters, then eighths, a crash on each, then a stop.
- **SPACED STABS** (Clown): a chromatic walk down, then four chugs on beat 4 into a hit on 1 and three beats of silence, a high pulse in the gaps.
- **TRIPLE STAB STOP** (Papercut, Going Under): the drive to the last bar, which is three sixteenths on the key's chord and silence.

Worth knowing:
- The bass's options end with **LOCKED WITH THE KICK** as always; some types start with their own (OUT, THEN DOUBLES, IN BY STAGES, HELD FROM HALFWAY, OUT, HIT, THEN OUT).
- Several of the tab-only songs showed one guitar, so their bass and drums are my guess at the usual way.
- I can't listen to these here, so tell me which ones don't sound like your songs.

That finishes the plan for section types: every kind of section now has types from your songs.

## 0.110.0

**Post-choruses, interludes and instrumentals get types of their own** (the next step of your plan, starting with Faster's hook riff; your songs read for their shapes only, our names). A **Post-Chorus**, **Interlude** or **Instrumental** block's TYPE menu now starts with eleven new types; under them are the types it had before (a post-chorus the chorus's, an interlude or instrumental the bridge's). Each type writes the guitar, bass, keys and drums, and four of them the lead too, with options in every lane's menu.

- **HOOK RIFF** (Faster's): open power chords in eighths, each new chord struck on the bar's last eighth and held over the bar line, with the bass, keys and kick pushing with it. The lead plays a two-voice hook in eighths: a small turn a step and two over the high root against one low note a bar from the chord, the fourth bar climbing to its peak and stepping home. Options: the hook an octave down (as the second guitar doubles it), a muted pedal teaser instead of the chords, or a high descant; the drums with a crash on every beat or ride-bell eighths (the short post-chorus's).
- **CHORUS CARRIES ON** (Another Life, The End of the Dream): the chorus's driving eighths keep going under the tag, moving with the chords or frozen on the key's chord, the lead a three-note cell drifting across the bar line, ending on two bars of stabs.
- **PEDAL IN THREES** (Stricken, Black): sixteenths with the low root on every third one and moving notes between, the band doubling it, double kick under it.
- **HIGH TRILL HOOK** (The Heart and the Shape, The Void, The End of Heartache): a high half-step trill over a chord tone on 1, or chugs answered by a fast trill coming down every two bars, over a tom or ride groove.
- **PEDAL & HIGH MELODY** (This Calling, Circle With Me): a muted low root carrying a high melody that steps down every two bars and ends on a bend, or gallops answered by high dyads; the bass holding roots under half time.
- **BURST & ANSWER** (Waffle, The End of Heartache): a bar of high power chords answered by a walk down to the root, or a bar of chugs answered by a pinched dyad sliding down.
- **STAB & ANSWER** (Call Me When You're Sober, Clown): the band stabs and stops, the lead answers in the gap, the next chord comes in a sixteenth early; or a unison burst left ringing on a high chord.
- **TREMOLO OVER CHUGS** (All Night Lights, Jaded): root chugs in threes under double kick, long tremolo-picked octaves falling a step a bar.
- **CLEAN BREATH** (Come Clarity, At the End of August): a clean arpeggio arching over each chord (the band climbing back in at the end), or a still pair under a falling top note over rolling toms; the bass comes in halfway.
- **TRITONE AIR & BUILD** (Ten Ton Hammer, Capricorn): a chord sliding up to a high note and falling to the tritone, the tritone held, the guitar out (the ride carrying the gap), then dead-string scratches building back with the snare.
- **CHROMATIC WOBBLE** (Wildfire): muted low sixteenths wobbling a half step in groups of odd lengths that slide across the bar line, the kick on every one.

Worth knowing:
- The bass's options: **DOUBLES THE GUITAR** (its low notes), **ROOTS HELD**, **LOCKED WITH THE KICK**; CLEAN BREATH's starts with **OUT, THEN IN HALFWAY**.
- Hook and Riff blocks keep their old types (your choice).
- Most of the tab-only songs showed one guitar, so their bass and drums are my guess at the usual way. Faster's band-out moment is the SILENT BAR transition.
- I can't listen to these here, so tell me which ones don't sound like your songs (the HOOK RIFF above all).

Next, as planned: intro and outro types.

## 0.109.0

**Breakdowns get types of their own** (the next step of your plan; your songs' breakdowns read for their shapes only, our names). A Breakdown block's TYPE menu now starts with ten new types, with HEAVY CHUG and STACCATO CHUG still under them. Each type writes the guitar, bass, keys and drums (and, for one of them, the lead), and every lane's menu has its options, as with the bridge types.

- **CHROMATIC CRAWL** (Circle With Me): low power chords in quarters creeping up inside a minor third and back to the root on 4, with high harmonics (or a rake) ringing on 3, or plain quarters. Drums: the kick under the guitar, a china on 3 and the snare only once every two bars, or half time. Keys: one high note at a time, held two bars.
- **HIT & HOLD, THEN CARPET** (This Fire Burns): a stab and a held chord, then four muted eighths, over half time; from halfway, muted eighths wandering inside a minor third over a sixteenth double-kick carpet. Either half on its own is an option too.
- **CHUG & SQUEAL** (Clown, Whole): half-time root chugs answered by a high clashing chord held a minor ninth up (a chromatic pickup every fourth bar); or chug pairs and a high stab (a bar of the stab in eighths every fourth bar); or a high note bent up on 2 and 4. Drums: the kick on every chug with the ride, or with open hats and a crash every bar.
- **DOTTED TRITONE PUSH** (Ten Ton Hammer, Capricorn): dead-string scratches growing into eighths, then power chords in a dotted push climbing to the tritone; or the push alone; or the root against the tritone on dotted eighths with scratches in the gaps.
- **TRIPLET CLUSTER** (Wildfire): a low clashing cluster (a half step over the root, with its fifth and octave) in groups of triplets with gaps, the last bars in wider triplets so it sounds like it slows down.
- **GAPPED SIXTEENTHS** (Parallels, Stricken): one muted chord in sixteenths, the groove made only by where the gaps fall; or a non-stop chug stream stabbed with dark chords. Drums: the kick with the chugs, or a double-kick carpet.
- **THREES & TWOS** (The Heart and the Shape, Another Life, your band's drum MIDI): chugs grouped 3+3+2 (a high clashing chord every fourth bar), or a dark chord taking turns with the root chug in 3+3+3+3+2+2. Drums: the kick and china on the groups, or a bar of that in turn with a bar of double kick.
- **CALL & CHUG** (The End of Heartache, Waffle): a bar of single low notes bent and let go, answered by a bar of chugs ending on a flat-second accent; or high octave stabs answered by a walk down to the root.
- **HALF-TIME OPEN CHORDS** (The Void): wide open chords on a sparse half-time rhythm, moving with your chords, optionally building at the end (whole notes, quarters, eighths). The lead can play a slow melody on top.
- **OFF-BEAT GALLOPS** (This Calling): single-note gallops on the low root coming in after the downbeat, in bursts of three and two, a pinch squeal in a gap; the kick on every gallop note.

Worth knowing:
- Every type's bass: **DOUBLES THE GUITAR** (its low notes only: not the harmonics, high stabs or scratches), **ROOTS HELD**, or **LOCKED WITH THE KICK**.
- The breakdowns follow your chord track: the low root is each bar's chord root, and the clashing steps (the flat second, the tritone, the minor ninth) are the breakdowns' own, so KEY CHECK will point them out.
- Five of these breakdowns came from guitar-only tabs (Ten Ton Hammer, Whole, Wildfire, Parallels, The End of Heartache), so their bass and drums are my guess at the usual way, not your songs'. Faster has no breakdown; its band-out moment is already the SILENT BAR transition.
- I can't listen to these here, so tell me which ones don't sound like your songs.

Next, as planned: interlude/post-chorus (Faster's HOOK RIFF), then intro/outro.

## 0.108.0

**PR7-D plays the composer's drums from its own song track** (you asked for full integration). This needs PR7-D 0.83.0, which comes in this zip.

- **How it works.** When the composer builds drums on a track playing PR7-D (new drum tracks do), PR7-S doesn't send PR7-D the notes any more. It lays the drums out in PR7-D's SONG TRACK: a block per section, each holding that section's groove and fills on PR7-D's own drums. PR7-D swaps to that song (your kit isn't touched) and plays it in time with PR7-S's playhead.
- **The Drums track keeps a muted copy to look at.** You still see the drums in the arrangement, greyed. The bass's LOCKED WITH THE KICK and SYNC still read their kicks, and MIDI export still has drums. The copy is muted because otherwise PR7-D would play every hit twice: once from its song, once from the track.
- **Edit the drums in PR7-D.** EDIT PLAY STYLE, the grid editor, FIND SIMILAR, moving and lengthening blocks: about half a second after you stop editing, PR7-D writes the changes back and the copy on PR7-S's Drums track follows. A section you've edited this way counts as changed by hand, so a chord change won't rebuild over it.
- **It keeps up with the song.** Move a section on the SECTIONS row, build a new one, change a type or a transition, or move the copy: PR7-D's song is updated to match.
- **HEAR in the composer** asks PR7-D to keep its song quiet while the composer plays a drum idea through it, then lets it play again.
- **Turning it off:** the composer's drums menu has **PR7-D Plays the Drums from Its Song Track**. Off, the drums go on the track as notes, as before.

Worth knowing:
- The link needs PR7-D 0.83.0 or newer (the one in this zip). An older PR7-D ignores the messages, so the drums would be silent: the copy on the track is muted.
- Drum parts built before this release stay as they were (notes on the track). Building a section again links it.
- I can't run PR7-D inside PR7-S here. Each side was tested on its own (PR7-S writes and sends exactly what PR7-D's tests read and play), so please try it on Windows and tell me if PR7-D stays silent or plays twice.

## 0.107.0

**The composer's drums come from PR7-D's groove library, and PR7-D ships with the studio as its house drum kit** (you asked: "you can't leverage the groove library that is scanned into the PR7-D?", and to ship PR7-D like PR7-K: the start of the Backline).

- **PR7-D's grooves in the composer.** The drums lane now reads the grooves PR7-D already knows: the folders you linked on its GROOVES page, as PR7-D read them. Nothing to scan twice. PR7-S only reads PR7-D's list, never changes it. If PR7-D has no grooves listed on this computer, the MediaBay's drum MIDI is used as in 0.106.0.
- **The right drums for each pack.** Packs are written for different kits, and PR7-D knows each linked folder's note layout (its FILES' MAP). Each groove's notes are now turned into the drum track's own: the PR7-D Map when the Drums track plays PR7-D, General MIDI otherwise. A hi-hat stays a hi-hat, and the toms and cymbals land on the right drums.
- **Better choices.** The packs' own labels count when a groove is chosen: a groove labelled as a fill is used as a fill even without "fill" in its name, an ending counts as an ending, and the genre counts toward your style. Grooves in a different time signature from the song are left out. Folders you excluded in PR7-D are left out here too.
- **PR7-D is the studio's drums.** It now comes in the zip beside the app, as PR7-K does (keep `Paragon PR7-D.vst3` in the same folder as the app). New drum tracks play it: the composer's Drums track, BUILD, IDEAS' drums, and a new **PR7-D (the studio's drums)** item in the Add Track menu. They open on the PR7-D Map, so the MIDI editor shows PR7-D's drum names. If PR7-D isn't found, drum tracks start on the studio's synth as before.
- **The Backline.** The release now fetches the family's instruments in one step (PR7-K and PR7-D for now), so more of your instruments can join it the same way.

Worth knowing:
- It reads PR7-D's list as it was last scanned in PR7-D. A folder you've just added appears once PR7-D has read it (open GROOVES in PR7-D once).
- Folders set to PR7-D's CUSTOM map are taken as they are, since only PR7-D knows that map.
- Sections built before this release keep their drums until they're built again.
- I can't run PR7-D here or see your library, so this was tested with groove files and a PR7-D list I made in its format. Tell me if a pack's drums land in the wrong places.

## 0.106.0

**The composer's drums come from your groove library by default** (you asked: "those are much better grooves than what we are currently generating").

- **The drums lane now plays a groove from your own drum MIDI**: the files the MediaBay has scanned, the same ones IDEAS shows under DRUMS > FROM MY LIBRARY. It does this whenever the library has grooves, in every section, over the section types' own drum parts too.
- **The groove is chosen by the section.** A file whose folder or name says Verse is used for a verse, Chorus for a chorus, and likewise Intro, Bridge, Breakdown, Outro and Solo (most groove packs are laid out in folders like that). Your style's words and the song's tempo count too, as in IDEAS.
- **ROLL on the drums lane picks another of the section's best grooves.** In the drums lane's menu, **Library Groove** lists them by name if you want one in particular.
- **Fills from your library.** A file with "fill" in its name puts its last bar at the end of every phrase (DRUM SETTINGS' FILL EVERY bars) and on the section's last bar.
- **The bass's LOCKED WITH THE KICK follows the library groove's kick.**
- **Turning it off:** the drums lane's menu has **Grooves from My Library**. Untick it to go back to the type's drums or the generator's for that section.
- **When it doesn't apply:**
  - With SYNC on another lane, the drums still follow that lane (they have to lock to its hits), so they're generated as before.
  - With no drum MIDI scanned, nothing changes.
  - A section built before this release changes only when it's built again (a new type, transition or chords).
- I can't tell how your packs name their folders. If the wrong grooves come up for a section, tell me what the folders are called and I'll teach it those words.

## 0.105.0

**Bridges get types of their own** (the next step of the plan from your songs, read for their shapes only). A Bridge block's TYPE menu now starts with seven new types; the old three (CREEP, OPEN CHORDS, DRONING) are still under them. Each type writes every lane it has options for, and the options are in each lane's menu as usual.

- **HALF-TIME MELODIC** (Another Life). Guitar: a chord rung with a short melody on it, power-chord stabs in 3+3+2, or colour chords (with the ninth) let ring. Bass held or in eighths. Keys: root octaves (silent under the stabs), pads or nothing. Drums: a half-time groove with ghost snares, the last two bars a triplet fill round the toms. The lead plays its own styles here, because in your song it carries the hook.
- **HEAVY BUILD** (Ten Ton Hammer, Clown, Faint). Guitar: SCRATCH BUILD (dead-string scratches, then muted chords on every eighth from halfway), DOTTED CLIMB (power chords on dotted quarters: root, flat second, third, then the flat seventh and the root), SIREN CHUG (a syncopated chug that goes half time halfway), FALLING EIGHTHS & HARMONIC (octave, fifth, minor third, second, then a harmonic). Lead: SIREN BENDS (whole-step bends on 2 and 4) or silent. Drums: the kick on every guitar hit, half time, or a snare building from quarters to sixteenths.
- **LATE-CHANGE CLIMB** (Sweet Sacrifice). Power chords on every sixteenth (or eighth), each new chord arriving one step late, the kick on every sixteenth, a sus4 pad on top.
- **CLEAN BRIDGE** (At the End of August, All Night Lights, Waterhaul). Guitar: two notes struck in 3+3+2 with the top stepping down a scale step every two bars, held octaves, or a pedal in 3+3+2 with a melody between. The bass and a soft snare march come in halfway (or no drums, or just the ride). Keys: a fifths pulse, pads or nothing.
- **SLIDING CHORDS** (This Calling). A four-bar guitar figure: a chord, four eighths, a chord; eighths then a lick; a line in quarters; a chord sliding down a half step. Or only the held chord and its slide. A driving or half-time beat.
- **GUITARS OUT, THEN BACK** (Left Behind). No guitar until halfway (or the last quarter), then power chords on the eighths, the last bar an octave up to lift into the chorus. Half time (or a tom pulse) until the guitars come back, then a driving beat with a crash.
- **SLIDE OVER A HELD ROOT** (Another Life). A palm-muted root rung on 1 with a sliding triplet figure on top, taking turns with bars of syncopated stabs (or every bar held). The kick on the stabs, or half time.

Worth knowing:
- An **Interlude, Instrumental, Middle 8 or Break** block counts as a bridge, so it gets these types too until those get their own.
- The bass's last option is always **LOCKED WITH THE KICK**, as with the other types.
- I can't listen to these here, so tell me which ones don't sound like your songs.

**Your question about the drums:** the composer doesn't pick grooves from your MIDI library on its own. Its drums come from (1) the section type's own drum part when the type writes the drums (as these do), else (2) the beat generator's rules, or the drummer you taught it on LEARN A DRUMMER if you chose one with DRUMMER. Your library's grooves are on IDEAS, DRUMS tab, FROM MY LIBRARY (matched to the style and tempo); a card's USE IT has "Into the Composer's DRUMS lane", which puts that groove in the lane and locks it.

Next, as planned: breakdown types, then interlude/post-chorus (Faster's HOOK RIFF), then intro/outro.

## 0.104.0

**Transitions: how each block hands over to the next** (the third step of the plan from your songs, read for their shapes only). Every block on the SECTIONS lane now has an **INTO THE NEXT** choice, in its editor (right-click the block) and in its MORE... menu. It changes the block's last bar (two bars for MUTED LINK) so the next part lands the way your songs do it:

- **STOP:** the whole band hits the last bar's first beat together, then silence (the stop before a chorus: Faster, Left Behind, The End of the Dream).
- **BREATH:** everyone stops for the last beat only.
- **SNARE ROLL:** sixteenth snares from the "and" of three, louder each hit. Everything else plays on.
- **DRUMS BUILD:** the last bar is the drums alone, eighth snares building into sixteenths.
- **BASS ALONE:** the last bar is the bass alone.
- **SILENT BAR:** the last bar silent, room for the singer alone (before a last chorus).
- **WALK DOWN / WALK UP:** the bass and guitar walk a half step at a time into the next block's first chord, the kick with them.
- **PINCH SLIDE:** the guitar's last two beats are one pinch harmonic diving down (the whammy bar).
- **MUTED LINK:** the last two bars palm-muted eighths on the guitar and bass, hats, kick and snare; keys and lead out.
- **SHORT BAR: 1, 2 or 3 BEATS:** the block's last bar is cut short (All Night Lights, At the End of August), and the band hits each of its beats together. This changes the song's time signature for that one bar and back after it, and everything after the block moves up to meet it.

What you'll see: a block with a transition has a pink edge at its end and the transition's name after its bars.

Worth knowing:
- **The melody (the singer's line) is never changed**, whatever the transition.
- **A lane that's silent stays silent:** a transition only writes into lanes that play in that block.
- **A built block is rebuilt at once** with its new ending. Lanes you've edited by hand are kept as you left them. It's one undo step, the moved music of a SHORT BAR included.
- **Linked copies share their transition**, as they share their length. To give the last chorus a different ending, unlink it first (MORE..., Unlink).
- I can't listen to these here, so tell me which ones feel wrong.

Next, as planned: the bridge, breakdown, interlude/post-chorus (Faster's HOOK RIFF) and intro/outro types.

## 0.103.0

**The SECTIONS lane, the way you asked for it** (the owner: "I need to be able to go to the lane where the blocks are, double-click an empty lane and add a block, add the entire song's worth of blocks ahead of time, and edit each block").

- **The lane is there by default** in every song, new or old. You didn't know it existed because it was hidden until you added it from the track menu. You can still hide it from its menu, and a song where you hid it stays that way.
- **Lay the whole song out first:** double-click the empty lane after the last block to add the next one (Intro, Verse, Pre-Chorus, Chorus...). Blocks sit end to end from bar 1, so a new block goes after the last.
- **Drag a block** to change the order (start on the verse instead of the chorus); its music moves with it, as before.
- **Double-click a block** to open the composer on it and build its music, as before.
- **New: right-click a block for its editor:**
  - **Name** (Verse, Chorus, Bridge...), **Type** (the section's types, e.g. DRIVING or DRONING for a chorus) and **Length** in bars (what follows moves).
  - **Song key:** the scale for the whole song.
  - **The block's chords, chosen from that key.** Click a chord to change it to another of the key's chords, change how long it lasts (half a bar up to 8 bars), move it earlier or later, or remove it. Drag a chord sideways to put it somewhere else in the order. **+ CHORD** adds one: the key's first chord to start, then the chord the one before suggests (always from the key). A chord outside the key is edged pink. The line above the chords tells you how many of the block's bars are filled.
  - **OPEN IN THE COMPOSER** builds the block. **MORE...** has the rest: insert a block before or after, duplicate (linked or not), unlink, set the locators to it, delete.
- If a block's music is already built, changing its chords builds it again over the new chords (as changing the chord track already did), and linked copies of the block follow.

The chords live on the chord track, so you'll see them there too (it's shown when you give a block its first chords). As always, tell me what doesn't feel right. Next: transitions between the blocks (stops, rolls, pickups and short bars) as 0.104.0.

## 0.102.0

**Pre-choruses get types of their own** (the second step of the plan from all your songs, read for their shapes only). Until now a pre-chorus borrowed the verse's types. Now its TYPE menu starts with six new ones (the verse's types are still under them, so a block you've already typed keeps its type). Each one writes every lane it has options for, and the options are in each lane's menu as usual.

- **BUILD & STOP** (Faster, Left Behind, Call Me When You're Sober, The End of the Dream). The verse's drive pushed toward the chorus, then the band stops for the last beat so the chorus lands harder.
  - **Guitar:** MUTED EIGHTHS, THEN THE STOP. ROOTS, DYADS, CHORDS (Left Behind's build: single muted notes, then two-note shapes, then power chords in sixteenths, with half a bar of silence before the chorus). STRIKE, CHUG, RING (Call Me: a chord struck, three chugs, then struck again and left ringing).
  - **Bass:** ROOT EIGHTHS, DOUBLES THE GUITAR, PULSES (The End of the Dream), LOCKED WITH THE KICK.
  - **Keys:** DOMINANT PEDAL (Faster: the key's fifth held in octaves over every chord, the pull toward the chorus), HELD PADS, SILENT.
  - **Lead:** SILENT or RISING LINE (a held note a bar, climbing).
  - **Drums:** BEAT INTO A FILL (Faster: a snare and tom fill, then the stop), RIDE AND A ROLL (Call Me: a snare roll from the and of 3 straight into the chorus, through the stop), BUILDING SNARE.
- **GUITARS OUT, BASS CLIMBS** (Crawling, Going Under, Waffle). The guitars drop out and the bass climbs in long notes, each next chord pushed in on the and of 3.
  - **Keys:** OCTAVE PAD, PIANO SIXTEENTHS (Going Under's busy piano), HELD STRINGS.
  - **Lead:** HIGH MOTIF (Crawling: each bar's root, then the same high figure).
  - **Guitar:** GUITARS OUT, or a HIGH THREE-NOTE CELL (Waffle's dissonant cell against the beat).
  - **Drums:** BROKEN BEAT, GHOST GROOVE, HALF TIME.
- **CYCLE IN QUARTERS** (Circle With Me's pre-chorus). The verse's still clean shape carries on in eighths, with a second three-note cycle in quarters over it on the lead (three against four, a climb every fourth bar, the next phrase a step lower).
  - **Drums:** a ghost-note groove (or the verse's grooves).
  - **The ending:** the last two bars are the song's stop. The band hits once, then there's only one held note before the chorus.
- **CHUGS UNDER THE SHAPE** (The Void's pre-chorus). Low muted chugs with the bass doubling them and the kick on every chug. Over them the lead plays the verse's still shape an octave up (STILL CLUSTER or STILL SHAPE).
- **STABS & GAPS** (Sweet Sacrifice). The whole band on short sixteenth stabs together (the chord, then a step under it), then silence for the voice, and a two-note pickup into the next bar. The second bar fills in more of it. The toms (or the kick) and the bass play exactly the guitar's hits.
- **RISING BASS** (At the End of August). Tremolo-picked or held power chords while the bass climbs a scale step every bar, in sixteenths or eighths, whatever the chords do. The kick builds from eighths to sixteenths.

**Turn the lead lane on** for the types that use it (CYCLE IN QUARTERS and CHUGS UNDER THE SHAPE, mostly). Under STABS & GAPS and RISING BASS the lead plays its own styles.

As always I can't hear these here, so tell me what needs work. Next in the plan: transitions (stops, rolls, pickups and short bars between sections).

## 0.101.0

**Circle With Me's clean verse** (the first step of the new plan from all your tabs and MIDI, read for their shapes only). You were right: our CLEAN VERSE named Circle With Me, but every clean part we had moved its shape with each chord, and that's not what the song does.

**What the song does.** The clean guitar holds **one shape that never moves**: the key's own minor chord, up high on the top three strings. It picks those three notes low, middle, high, around and around over straight eighths, palm-muted. Three notes over eight eighths only come round every two bars, so the pattern lands in a new place each beat. The bass moves underneath, so the same three notes change colour on every chord. A second clean guitar swells single notes in and holds them, stepping down the scale, and the drums stay in, in half time.

**New in CLEAN VERSE** (choices in each lane's menu; AUTOMATIC picks as before, so sections you've built don't change):
- **Guitar: STILL SHAPE IN THREES.** The key's chord (its note, third and fifth) held up high and picked in threes over eighths, palm-muted, never moving with the chords. Every fourth bar one top note drops a step, as the open string does in the song.
- **Guitar: STILL SHAPE, SIXTEENTHS.** The same in sixteenths, for when you set the song at its half-time tempo. The tab is written at 206 with the snare on 3, which most people would set as 103.
- **Guitar: STILL CLUSTER.** From The Void and Jaded, which you sent today: the same idea on the key's third, fifth and sixth (in a minor key: b3, 5, b6, a close cluster), picked middle, top, low, dropping to the key's note on the last eighth of each cycle.
- **Lead: SWELL MELODY.** Circle With Me's first clean guitar. Single notes swelled in from nothing and held, stepping down the key's scale from its third. Two bars a note at first, then one bar each near the end, so the verse quietly speeds up. It's on the lead lane, so turn the lead on and give it a clean guitar. The lead's own styles are still there beside it.
- **Lead: SWELL, THEN WARBLE.** The song's second verse: each note held for its first half, then picked again in eighths, every other one bent a quarter tone.
- **Drums: HALF-TIME HATS.** Hats on the eighths with every third one opened a little, the snare on 3, a few kicks round beat 1, toms at the end into the next section.
- **Drums: TOM GROOVE.** The second verse: kick and toms on the eighths, the hat's foot on every beat, a flammed snare on 4.
- Choose a still shape and leave the rest on AUTOMATIC, and the band goes as in the song: the bass in eighths changing a little late (whole notes under STILL CLUSTER), HALF-TIME HATS, and the keys out.

**The swells** are written as expression (controller 11) rising from nothing at the start of each note. Most sampled guitars and Kontakt instruments answer controller 11; if yours doesn't, the notes just play without the fade.

As always I can't hear these here, so tell me what needs work. Next in the plan: the pre-chorus types.

## 0.100.0

**The verses from your tabs** (the third step of the plan: This Fire Burns, Faster and Another Life's verses, read for their shapes only).

**A new verse type, MUTED DRIVE** (Faster's verse). It sits after CLEAN VERSE in the verse's TYPE menu. The guitar plays palm-muted eighths the whole way and holds back for the chorus.
- **Guitar:** SINGLE NOTES, THEN CHORDS (two bars of muted root notes, then muted power chords, the last bar rocking between two chords: Faster), MUTED POWER CHORDS, ROCKING CHORDS. Each one walks up into whatever comes next at its end.
- **Bass:** ROOT EIGHTHS, DOUBLES THE GUITAR, ROOTS ON THE BEATS, LOCKED WITH THE KICK.
- **Drums:** PLAIN BACKBEAT (closed hats in eighths, kick on 1 and 3, snare on 2 and 4), DRIVING KICK, HALF TIME, with a fill into every four bars.
- **Keys:** SILENT or HELD PADS. **Lead:** DOUBLES THE RHYTHM AN OCTAVE UP (Faster's lead) or SILENT.

**STACCATO CHUG gets This Fire Burns' verse:**
- **GALLOP & SQUEAL** for the guitar: the root galloped (an eighth and two sixteenths, muted), the second bar answered by a pinch-harmonic squeal and a stab on the sixth, the fourth bar turning round on the seventh.
- **DOUBLE-KICK CARPET** for the drums: sixteenths on the kick and the snare on every beat, whatever the guitar does, until the last bar of each four, where the kick locks to the guitar's hits.
- Both are choices in the lane's menu. AUTOMATIC still picks among the original options, so a section already built on AUTOMATIC keeps its riff if it's rebuilt.

**CLEAN VERSE gets Another Life's verse:**
- **Guitar:** **PEDAL HOOK** (the key's note picked low in eighths, a short hook on top on the key's fifth and the steps either side of it, the same notes over every chord) and **MUTED DYAD WALK** (palm-muted two-note shapes in eighths, the root underneath, the top note stepping inside the chord).
- **Keys:** **OCTAVE DRONE** (the key's note and its octave held two bars at a time through every chord).
- **Bass and drums:** **OUT, THEN IN HALFWAY**: silent for the first half of the section, then in (the bass on its syncopated roots, the drums in half time). Another Life leaves the band out of its first verse and brings them in on the second. Our composer builds one section at a time, so the closest we can do inside one section is to come in halfway. For the song's exact shape, give verse 1 NO DRUMS and verse 2 the half-time groove.
- These are choices in the lane's menus too; AUTOMATIC picks as before.

As always I can't hear these here, so tell me what needs work. That finishes the three-song plan; next could be the pre-chorus, breakdown, interlude and bridge types from the same tabs, when you want them.

## 0.99.0

**A new chorus type, SYNCOPATED DRIVE** (the second step of the plan from your tabs; Another Life's chorus with Faster's syncopated bar, read for their shapes only). It sits between DRIVING and DRONING in the chorus's TYPE menu. The guitar still drives in eighths, but the bass and kick lock into a syncopated figure under it: **1, the and of 2, and 4 held over the bar line, then a bar of off-beats**.

- **Rhythm guitar** (four options; AUTOMATIC picks one by the take):
  - **STABS, THEN EIGHTHS** (Another Life): two bars of stabs (chord, chord, silence), then two bars of eighths.
  - **SYNCOPATED THIRD BAR** (Faster): eighths, the third bar of every four rung across the beats.
  - **PUSHED CHANGES:** eighths, with each bar's last eighth already playing the next chord (the change arrives early).
  - **STABS, THEN PUSHES:** the stab opening, then pushed changes.
- **Bass:** LOCKED SYNCOPATION (the figure above, the chord's root on each hit), ROOT EIGHTHS, DOUBLES THE GUITAR, LOCKED WITH THE KICK.
- **Drums:** SYNCOPATED KICK, HALF-TIME SNARE (the kick on the figure, the snare on 3, open hats on the beats: Another Life), SYNCOPATED KICK, BACKBEAT (the snare on 2 and 4, the ride in eighths), KICK WITH THE GUITAR, CYMBALS ON THE BEATS, KICKS BETWEEN. A crash every four bars, a fill into them.
- **Keys:** HELD PADS, STABS WITH THE BASS (the chord stabbed short on the figure), SILENT.
- **Lead:** THREE AGAINST FOUR (Another Life: three of the chord's notes going round in eighths, so the figure crosses the beats), HELD NOTES & A SQUEAL, RINGING ARPEGGIO.

The new riff kind also appears in the guitar's Riff Flavour list as SYNCOPATED DRIVE, and brings its band with it, the same way DRIVING EIGHTHS and DRONING do.

**0.98.0 comes with it:** 0.98.0 (the DRIVING chorus's band, notes below) was never published. One of its new tests read a result after it had been thrown away, so it passed on Linux by luck and failed on Windows. The app itself was fine; the test is fixed, and this release carries both.

**Not done yet:** in Another Life the chords also change halfway through some bars. The composer's chords are still one per bar (or as the chord track has them), so that part is up to the chords you write. I can't hear any of this here, so tell me what needs work. Next is 0.100.0, the verses.

## 0.98.0

**The DRIVING chorus gets a full band** (the first step of the plan from your This Fire Burns, Faster and Another Life tabs; the tabs were read for their shapes only, nothing copied). Until now DRIVING only set the rhythm guitar; the bass, drums, keys and lead played their usual styles over it. Now each of them has its own DRIVING options, listed in the lane's menu, like DRONING's.

- **Rhythm guitar** (six options; AUTOMATIC picks any shape, as before):
  - **STRAIGHT EIGHTHS:** power chords on every eighth, walking into the next chord at the end.
  - **SYNCOPATED THIRD BAR** (Faster): eighths, but the third bar of every four is rung across the beats.
  - **OPEN AND MUTED IN TURN** (This Fire Burns): one bar ringing open, the next palm-muted.
  - **SLIDES INTO THE CHANGES** (Faster): eighths, with every second bar sliding into the next chord (a whole step under, a half step under, then the chord).
  - **STRUMMED FULL CHORDS** (Faster's second guitar).
  - **MOVING POWER CHORDS:** the power chord moving around inside the bar.
- **Bass:** ROOT EIGHTHS, DOUBLES THE GUITAR, WALKING INTO THE CHANGES (This Fire Burns: up the scale into each new chord), OCTAVE EIGHTHS, LOCKED WITH THE KICK.
- **Drums:** DRIVING BACKBEAT (the ride in eighths), HALF TIME, KICK ON THE EIGHTHS (This Fire Burns: the kick on every eighth, the snare on 3), CYMBALS ON THE BEATS, KICKS BETWEEN (Faster), KICK WITH THE GUITAR, DOUBLE KICK. Every option has a crash on each four bars and a fill into them.
- **Keys:** HELD PADS, ANSWERS IN BARS 3 AND 4 (Faster: two bars out, then a short figure), HIGH EIGHTH PULSE, SILENT.
- **Lead:** RINGING ARPEGGIO (This Fire Burns), HELD NOTES & A SQUEAL (a pinch harmonic bent up at the end of every four bars), DOUBLES THE RHYTHM AN OCTAVE UP (Faster).

Left on AUTOMATIC, the bass, drums, keys and lead pick among their options by the take. ROLL gives you another. This also applies when you pick the DRIVING EIGHTHS riff flavour without a section type, the same way DRONING works. With SYNC on, the lanes follow the sync lane as before.

I can't hear these here, so tell me which ones need work. Next is 0.99.0, the SYNCOPATED DRIVE chorus type from Another Life.

## 0.97.2

**The bass can always lock to the kick** (you asked). Under every section type that writes the bass (DRONING, STACCATO CHUG, HEAVY CHUG, SPLIT CHUG, CLEAN VERSE), the bass's options now end with **LOCKED WITH THE KICK**: the chord's root on every kick that type's drums play, so the bass and kick hit together whichever drum option you choose. With no drums in the part (CLEAN VERSE's NO DRUMS), it plays the root on every beat. STANDARD already had this as the bass's last style.

**More keys and drums for the droning chorus**, seven options each.
- **Keys:** HIGH PULSE, CLIMBING MOTIF, HELD THIRD, plus new:
  - **HELD PADS:** each chord the guitar strikes, held softly to the next strike.
  - **ARPEGGIO:** the chord's notes up and down in eighths, high and soft.
  - **OCTAVE BELLS:** the root and its octave up high on 1 and 3.
  - **SILENT.**
- **Drums:** OPEN HATS, HALF TIME, LOCKED TO THE PUSHES, plus new:
  - **RIDE GROOVE:** ride eighths with the bell on 1; kick on 1, 3 and the and of 3; snare on 2 and 4.
  - **TOM PULSE:** floor tom in eighths, kick on 1, snare on 3, a tom fill into each four bars.
  - **DOUBLE KICK:** sixteenths on the kick, snare on 2 and 4, china on every beat.
  - **CYMBALS ONLY:** a crash every other bar, the ride soft on the beats, the kick on each bar's 1.

As before, AUTOMATIC picks among the original options. The new ones are in each lane's menu. I can't hear them here; tell me which ones need work.

## 0.97.1

**The DRONING chorus's bass had one bassline listed seven times** (your report). Under a section type, the type writes some lanes itself (DRONING writes the bass, keys, lead and drums), and those lanes ignored the style you picked. So the STYLES list showed the same bassline over and over.

Now, for a lane the section type writes, the lane's menu lists the type's own options instead, each a different part with its description. Picking one changes the part. This applies to DRONING (bass, keys, lead, drums), STACCATO CHUG and SPLIT CHUG (bass, drums) and CLEAN VERSE (guitar, bass, drums, keys). Lanes the type leaves alone keep their usual styles, and so does every lane with SYNC on.

**Four more basslines for the droning chorus**, six in all:
- HELD WITH THE GUITAR (as before)
- HELD, PULSED AT THE LOOP'S END (as before)
- **EIGHTHS UNDER THE DRONE:** the root in steady eighths under the ringing guitar.
- **OCTAVE PULSE:** eighths jumping between the root and its octave.
- **WALKING INTO THE CHANGES:** the root held, then two eighths stepping through the key's scale into the next chord.
- **WHOLE NOTES:** the root struck once a bar.

All of them follow the guitar's pushes: a chord the guitar hits a beat early changes the bass early too. AUTOMATIC still picks between the first two.

## 0.97.0

**CLEAN VERSE, a new verse type**, from your examples: Evanescence's Masterpiece and The End of the Dream, Spiritbox's Circle With Me, KoRn's Clown, Linkin Park's Crawling and In The End. I read them for their shapes only; nothing is copied, and your files aren't in the repo.

In all of them the heavy guitar steps back and something lighter carries the verse. The guitar's five approaches:
- **RINGING ARPEGGIO** (Masterpiece): the chord picked one note at a time in a pushed eighth-note pattern. The low note follows each chord's root while the top two notes stay put (the key's 2nd and 3rd) and ring over every chord.
- **PICKED CHORD** (Circle With Me's second clean guitar): a close three-note shape of each chord picked in steady eighths, low, middle, high, in threes across the bar.
- **SPARSE CLEAN NOTES** (Circle With Me's first clean guitar, Clown's clean line): one high chord tone struck twice a bar and held, stepping down every two bars. The last bar of eight is picked in eighths.
- **GUITARS OUT** (Crawling, In The End): no guitar at all; the keys carry the verse.
- **HELD CHORD & PULSE** (The End of the Dream): a power chord struck and left ringing for two bars, or until the chord changes.

The band's options:
- **Bass:** SYNCOPATED ROOTS (Masterpiece), EIGHTHS, CHANGING LATE (Circle With Me: each change lands an eighth after the chord), WHOLE NOTES (Crawling), OCTAVE EIGHTHS (The End of the Dream).
- **Drums:** LIGHT GROOVE (Masterpiece: kick on 1 with a push after it, snare on 2 and 4, closed hats), HALF TIME, GHOST SNARES (Crawling), NO DRUMS (Circle With Me's verse).
- **Keys:** HELD PADS, SIXTEENTH PULSE (Crawling's pulse on the key's fifth), PIANO LINE (In The End's low quarters), SILENT.

Left on AUTOMATIC, the bass, drums and keys take the option that went with the guitar's part in your songs. For example, PICKED CHORD comes with no drums, no keys and the late-changing bass, as in Circle With Me. Any of them can be changed in the lane's style menu (Approach). The melody and lead play as usual.

Notes:
- In the Clown MIDI you sent, the heavy riff keeps going under the clean line in the verse, so I used only its clean line (for SPARSE CLEAN NOTES).
- I can't hear it here. The tests check the notes (chord tones, the ringing top notes, where the bass changes), not the sound.

## 0.96.0

**SPLIT CHUG, a new verse type** (from your three: Linkin Park's Papercut, Evanescence's Going Under and Call Me When You're Sober). I read the MIDI for its shapes only; nothing is copied, and your files aren't in the repo.

The idea: the bar is split. One part is played, chugs or stabs, and the rest is left open for the vocal. STACCATO CHUG fills the whole bar; SPLIT CHUG leaves room. The drums also keep time through the gaps instead of going quiet with the guitar.

The guitar's approaches:
- **SECOND-HALF STABS** (Going Under's shape): a chord on 1, the first half left empty, then stabs in the second half. The fourth bar of a phrase is one chord and a breath.
- **FIRST-HALF BURST** (Papercut's shape): a burst of chugs and a chord move in the first half, the second half silent. Now and then the second half holds a chord instead, and the phrase's last bar picks up into the next.
- **HIT & PUSH** (Call Me's shape): one chord on 1 (or three quick chugs), the bar left open, then a push a step under the next chord on the last sixteenths, held into the bar line.
- **BURST & SILENCE** (Waffle's shape), moved here from STACCATO CHUG as you asked. STACCATO CHUG keeps its other six.

The bass: **DOUBLES THE HITS** (the default: the guitar's rhythm and notes) or **HOLDS THROUGH THE GAPS** (the same notes, each held until the next, so the open space has a floor under it).

The drums: **KICK WITH THE HITS** (the default: the kick catches every guitar hit, snare on 2 and 4) or **PLAIN BACKBEAT** (kick on 1 and 3, snare on 2 and 4, open hats and ride on the eighths, a little snare turn every fourth bar, whatever the guitar does: Call Me's feel).

The names are a start; we can change them later. I can't hear any of this here, so tell me what sounds off.

## 0.95.0

**STACCATO CHUG, from your three verses** (Sevendust's Black and Waffle, Disturbed's Stricken). I read the MIDI for its shapes only; nothing is copied, and your files aren't in the repo.

What all three verses share, now built into STACCATO CHUG:
- **The bass doubles the guitar's chugs**: same rhythm, same notes, an octave down (Stricken) or in unison (Waffle).
- **The kick plays every chug.** The snare stays on 2 and 4, the hats or ride play quarters, and every fourth bar turns.

The bass's and drums' approaches under STACCATO CHUG (and HEAVY CHUG): DOUBLES THE GUITAR / ROOTS ON THE ACCENTS, and KICK ON EVERY CHUG / KICK ON THE ACCENTS.

**Three new rhythm guitar riff kinds**, first in STACCATO CHUG's guitar approaches:
- **PEDAL & STABS** (Black's shape): the low string chugged in sixteenths with a power chord stabbed every third sixteenth, so the stabs run in threes across the bar. The stab climbs every bar or two (4th, 5th...), and the phrase's last bar ends on a rest and two muted chords.
- **CHUGS IN THREES** (Stricken's shape): a rest and two muted power chords over and over, with a chromatic walk up on the bar's last sixteenths. The second bar walks twice, and every fourth bar climbs on ringing power chords.
- **BURST & SILENCE** (Waffle's shape): a hit, a gap, a burst of four chugs (the last held), a pair, then silence. A dissonant cluster stab fills the silence every other bar, and the phrase's last bar picks up into the next.

TRITONE CHUG, CHUGS, GALLOP and STOP-START stay in the list after them. AUTOMATIC goes through all seven, one per take. The three are also in the guitar's Riff Flavour menu for any section.

Notes:
- The third file was **Waffle**, not My Last Serenade. I used Waffle, since it's what you sent.
- I can't hear it here. The tests check that the bass and the kick land on the guitar's chugs, not how it sounds.
- The keys, lead and melody keep their usual styles in a STACCATO CHUG verse; none of the examples had them.

## 0.94.0

**Section types** (you asked: a chorus is either DRIVING or DRONING, that decides what every instrument does, and each instrument has its own options within it).

- **Every block has a TYPE.** Right-click a block on the SECTIONS row: **Type** lists that section's types. A new block starts as **STANDARD**, which is the composer as before (every lane its own styles). The block shows its type ("CHORUS 1 - DRONING"), linked copies share it, and it's saved with the song.
- **The types:**
  - **Chorus:** DRIVING and DRONING (yours).
  - **Verse: STACCATO CHUG** (yours): one verse type whose rhythm guitar approaches are its chug kinds: TRITONE CHUG, CHUGS, GALLOP, STOP-START. Black, My Last Serenade and Stricken will flesh it out once I have their parts.
  - **The other sections:** my suggestions, taken from the guitar riffs we already have. Keep or remove any of them.
    - Intro: DRONING, OPEN CHORDS.
    - Verse (besides STACCATO CHUG): DRONING, SPARSE (stabs, octaves or ringing chords, as approaches).
    - Bridge: CREEP, OPEN CHORDS, DRONING.
    - Breakdown: HEAVY CHUG (chugs, tritone grind, stop-start, stabs), STACCATO CHUG.
    - Ending: DRONING, STABS.
    - Solo: DRIVING, DRONING.
  - A section plays as its kind: a Pre-Chorus has the verse's types, a Hook the chorus's, and so on.
- **The type decides what the instruments do.** It sets the rhythm guitar's riff, and under DRONING the whole band follows: the bass doubles the ringing chords and the keys, lead and drums carry the movement (Crawling, Clown, Circle With Me).
- **Each instrument's options within the type.** In the composer, a lane's style menu now starts with **Approach**. Under STACCATO CHUG, HEAVY CHUG and SPARSE the rhythm guitar picks its riff kind there. Under DRONING:
  - **Rhythm guitar:** rung whole, pushed a beat early, moving top note, struck twice, sliding down.
  - **Bass:** held with the guitar, or held and pulsed at the loop's end.
  - **Keys:** high pulse, climbing motif, held third.
  - **Lead:** octaves on the thirds, octaves on the roots, muted pedal in threes.
  - **Drums:** open hats, half time, locked to the pushes.

  AUTOMATIC lets the style and the take choose, as before. ROLL and GENERATE give a new take within the approach you chose.
- **The composer's TYPE key** (next to SECTION) shows the block's type and changes it.
- **Changing a built block's type builds it again at once.** The lanes you haven't touched are written again for the new type; your own edits stay. It's one undo step. **HUB SETTINGS** has "Ask before changing a built section's type", off by default.

Honest gaps:
- Only DRONING has a band part of its own. Under DRIVING, STACCATO CHUG and the suggested types, the guitar plays the type's riff and the bass, keys, lead and drums play their usual styles.
- To give DRIVING and STACCATO CHUG their own band, send full MIDI or every instrument's tab (for STACCATO CHUG: Black, My Last Serenade, Stricken's verses), as you did for the droning choruses.

## 0.93.0

**The composer works block by block** (your song engine overhaul, part four, the last). With a SECTIONS row in the song, the composer follows it:

- **The SONG strip shows your blocks.** Each block of the SECTIONS row is a chip in the composer's SONG strip, with its bar, its length and BUILT once it has music from the composer. The block you're composing is lit; click any chip to compose that block.
- **The composer opens on the first block not yet built**, with its section, bars and chords.
- **BUILD moves on by itself.** After BUILD INTO a block, the composer goes to the next block not yet built, with its section set, ready for the next BUILD. The song is built front to back, part by part.
- **NEXT became + ADD.** The suggested next parts (a chorus after a verse, a bridge after a second chorus, an ending...) add a block of that kind at the end of the row and aim the composer at it. A name already in the song arrives as a linked copy, with its music.
- **Songs without a SECTIONS row** keep the SONG strip as it was: sections built one after another at the playhead.

That finishes the four parts we agreed:
1. **Blocks on the SECTIONS row** that carry their music when moved.
2. **Linked copies.**
3. **Chords rewriting the music.**
4. **The composer working block by block.**

## 0.92.0

**Change a section's chords and its music follows** (your song engine overhaul, part three). When the chords inside a block on the SECTIONS row change, the music in that block is rewritten to fit. That covers a chord swapped by hand on the chord track, a new progression, or the same chords in a different order.

- **What the composer built is built again.** When you BUILD into a block, the block remembers how: the composer's settings and which lane went onto which track.
  - Change the block's chords and each of those lanes is built again over the new chords from the same settings: the same rhythm, feel, riff shape and take, with the notes on the new chords.
  - This only happens for a lane you haven't changed since, so your own work is never thrown away.
- **Everything else follows the chords.** Any track with pitched notes in the block moves its notes onto the new chords, keeping your rhythm. That covers parts you played or edited, and built lanes you've changed by hand. It uses Follow Chord Track's "Chords & Scales" rule: a chord's third goes to the new chord's third, its fifth to its fifth, and other notes move along the scale.
- **Drums are left alone.**
- **Linked copies follow too.** Change the chords in one chorus and every linked chorus is rewritten the same way.
- **One undo step** takes back the chord change and the rewrite together.
- **Moving a block, or changing its length, doesn't count as a chord change**, so nothing is rewritten then. Undo never rewrites anything either.
- The recipe is saved with the song, so a block you built last week still rebuilds when you change its chords.

**Limits, honestly:**
- A lane rebuilt from the recipe is built as the lane's own style. An idea you took from the IDEAS tab, or your pasted riff, comes back as the lane's own style, not the taken idea.
- Notes that follow the chords keep their octave and rhythm. A followed line can land a little higher or lower than you'd have written it by hand.
- I can't hear the results here, so please try it on a real section.

## 0.91.0

**Linked copies on the SECTIONS row** (your song engine overhaul, part two: "repeated parts should be a linked copy").

- **Repeats are linked.** On the SECTIONS row:
  - **Duplicate** now makes a linked copy.
  - **Adding a section whose name is already in the song** gives a linked copy of the last one, with its length and its music. Add a second Chorus and you get your chorus again.
  - Linked blocks show a small chain at their top right.
- **Edit one, they all change.** Whatever you change inside a linked block is copied into its linked copies:
  - notes in the MIDI editor;
  - a part added, moved or deleted, on any track;
  - quantize or humanize;
  - the composer building into it;
  - its chords on the chord track.

  It happens as part of the same edit, so one Undo takes back the edit and its copies together.
- **Linked blocks keep one length and one name.** Changing the length or the section of one changes them all.
- **Making a block different:**
  - **Unlink** in a block's menu makes it its own from then on. Its music stays as it is, ready to change into a variation.
  - **Duplicate as Its Own Copy** makes an unlinked copy.
- Links are saved with the song.

**Not linked:** tempo and time-signature changes, markers, automation, and frozen tracks. A block's tempo, markers and automation are its own.

**One limit:** if a single edit changes two linked blocks in different ways, the first in the song wins and is copied into the other. Dragging a part from Chorus 1 into Chorus 2 is an example. Undo puts it back.

## 0.90.0

**The SECTIONS row: the song as blocks** (your song engine overhaul, part one). A row at the top of the arrangement, above the chord track, where the song is laid out as its parts in order: intro, verse, pre-chorus, chorus, bridge, breakdown, solo, outro and the rest (21 names).

- **Adding the row:** + ADD TRACK > Sections row. Or right-click it later for "Add a Section at the End".
- **Adding blocks:** + SECTION on the row (or a double-click on the empty row after the last block) adds one after the last, 8 bars long.
  - It names the bars that follow, so music already there isn't moved.
  - The blocks always sit end to end from bar 1: no gaps, no overlaps.
- **Each block's menu (right-click):**
  - **Section:** change what it is.
  - **Length:** 1 to 32 bars, or any number up to 64 with "Other...".
  - **Insert a Section Before / After.**
  - **Duplicate.**
  - **Set the Locators to It** (to loop it).
  - **Delete.**
- **Repeats are numbered:** a name that comes back reads Chorus 1, Chorus 2...
- **Drag a block to rearrange the song, and its music goes with it.** Everything inside the block moves to its new place:
  - the parts on every track (a part crossing a block's edge is cut there);
  - its chords and scales on the chord track;
  - its markers and automation;
  - its tempo and time-signature changes. A block in 3/4 stays in 3/4 wherever it lands.

  The other blocks slide to make room, and the whole move is one undo step.
- **What follows a block moves with the block's length:**
  - **Inserting** a block before others moves them later.
  - **Lengthening** a block moves what follows later; **shortening** it moves what follows sooner and drops what was past its new end.
  - **Deleting** a block takes its music and closes the gap.
- **Double-click a block to open the composer on it.**
  - **SECTION** is set from the block's kind: Pre-Chorus plays as a verse, Post-Chorus as a chorus, Outro as an ending.
  - **LENGTH** is the block's bars, and the chords are cut at its end.
  - **HEAR** plays the block's place in the song, and the key reads BUILD INTO CHORUS 2 (or whichever block).
  - **BUILD** writes into the block.
  - Double-click another block to work on that one.

**Not yet (the next releases, as we agreed):**
- **Linked copies:** a repeated chorus that changes when any one of them changes. A block copied with Duplicate gets its own copy of the music for now.
- **Changed chords rewriting the music** in their blocks.
- **The composer working block by block**, with the SECTIONS row taking over from its SONG strip.

**Two notes:**
- **Frozen tracks don't move with their blocks** (their parts are locked). Unfreeze a track before rearranging.
- **Duplicate makes a plain copy, not a linked one.** If you change one chorus, the other doesn't follow yet.

## 0.89.1

**Circle With Me's chorus in the droning band** (every instrument's tab you sent, read for how each part supports the ringing guitar; nothing of the song is copied). Its chorus confirmed what 0.89.0 does: the bass doubles the ringing guitar's roots, held, pushes and all, and the drums lock to the pushes. It also showed four more ways to carry the movement, so each is now one of the band's choices:

- **Lead, third style: a muted pedal in threes.** Palm-muted eighths on the key's root, octave and fifth, in a cell of three notes against a bar of eight, so it runs across the bar lines. It stays on the key's note under every chord (Circle With Me's second guitar, the main motion in its chorus). Every fourth bar slips a whole step down and back at its end.
- **Keys, third style: a held note a chord.** Each chord's third, held over it and moving by the nearest step, struck with the guitar, pushes included. In the second half of every eight bars, each new chord comes in from two scale steps above, a quarter at a time, down onto its third.
- **Drums, a third take (ROLL): locked to the pushes.** Half time for a fast song:
  - Cymbals on the half notes.
  - The snare once every two bars.
  - The kick on the downbeat and on every chord the guitar pushes early, with a crash.
  - The fourth bar's kicks on beats 2, 3 and 4, the eighth bar's in eighths.
- **Bass, every other take (ROLL):** the last bar of every eight is pulsed in eighths, to drive into the loop's start. The rest stays held.

In Circle With Me's chorus the second keys and both clean guitars stay silent. That's a good sign the droning chorus wants fewer layers: you may want to switch the melody lane off for it.

## 0.89.0

**The droning chorus's band** (your next step after 0.88.0: with the rhythm guitar ringing its chords, "most of the rhythmic or interesting stuff comes from the lead guitar the bass guitar the keyboards in the drums"). From the full MIDI you sent for Crawling and Clown, read for how each instrument supports the ringing guitar; nothing of either song is copied.

- **The band follows on its own.** When the composer's guitar lane is set to **Riff Flavour > DRONING**, the other lanes play their droning-chorus parts. Set the guitar to any other flavour (or WRITTEN RIFFS, or your own riff) and they go back to their usual styles.
- **Bass:** doubles the guitar's low strikes and holds each as long as the guitar rings it. It follows the slides down and the chords pushed early, like the bass in both songs. The guitar's top notes, ringing over a held chord, are left to the guitar.
- **Keys (the chords lane):** up high on the key's fifth, over every chord.
  - Its first style is a steady pulse (Crawling's), in sixteenths or eighths: BUSY decides, and the beats lean in a little louder.
  - Its second style is a short two-bar figure round the fifth (Clown's clean part), climbing a step at a time through the last bar of every four.
  - Each ROLL draws another figure.
- **Lead:** a shimmer of octaves in sixteenths on each chord's third. Its second style uses the root instead. The key's own note sits on top in the first half of every four bars, then drops out. BUSY under the low end plays eighths.
- **Drums:** each ROLL draws one of two beats.
  - **Open hats** (Crawling's): open hat on the eighths, kick on 1 and 3, snare on 2 and the and of 3. Every fourth bar pushes with extra kicks and a crash on its last beat.
  - **Half time** (Clown's): closed hats on the beats, the snare on 3, the kick moving between bars, and a short fill closing every four bars.
  - Both crash on the first beat of every four bars.
- **The melody lane** plays as before (it's the singer's).
- **SYNC still wins:** with SYNC on, the band follows the sync lane as in 0.86.0.
- **A fix to 0.86.0's SYNC:** the chord stabs, the doubled bass and the guitar's chugs looked up the chord as if the section started at the song's beginning. For a section built later in the song (a second chorus after a verse), they could play the wrong chord's notes. They read the right chord now.

## 0.88.0

**DRONING: the ringing chorus** (your second chorus kind, from your examples: Without Me, Capricorn, Clown and Circle With Me, the rhythm guitar part you sent after). Read for their shapes only; nothing copied.

- **A new riff flavour for the composer's guitar:** in the guitar lane's style menu, pick **Riff Flavour > DRONING**. The guitar strikes a chord and lets it ring across the bar, leaving the space to the lead, bass, keys and drums.
- **Every GENERATE or ROLL draws one of these shapes:**
  - **A chord a bar, rung whole** (Without Me's chord-a-bar shape). Big full chords with the third, or power chords.
  - **Struck, then the next chord pushed a beat early** (Circle With Me). The chord rings through two bars, then the next chord is struck on beat 4 of the bar before (sometimes on the and of 4) and tied across the bar line.
  - **The power chord held, a top note moving over it** (Capricorn). The low notes ring the whole bar while a single high note steps between the octave, the third and the fifth.
  - **Struck again halfway.**
  - **Rung, then the chord sliding down a half step at a time into the next bar** (Clown).
  - **The last bar stepping into the next chord** on its last beat.
- **The rings last.** A chord rings until the next thing the guitar strikes, never past its own chord. If the chord changes on a bar line where a push was meant to ring, the guitar strikes the new chord there instead of leaving a silent gap.
- **BUSY** changes how often it strikes, not the riff. Over the middle, some whole-bar chords are struck again halfway; under it, struck-twice and moving bars ring whole instead.
- **In a verse** it rings power chords only and keeps the moving top note for the chorus.
- DRONING is never picked by ANY, like DRIVING EIGHTHS. ANY's riffs are the same as before.
- **A fix to 0.87.0:** in DRIVING EIGHTHS' picked bars, the high notes (the octave and the fifth above it) were played at the palm-mute velocity. They ring open now.

For now this is the guitar's part only. The rest of the droning chorus (the lead, bass, keys and drums carrying the movement) is the next step. See the note in my reply.

## 0.87.0

**DRIVING EIGHTHS: the hard driving chorus** (your idea, from your nine examples: This Fire Burns, The End of Heartache, Faint, Faster, Tears Don't Fall, This Calling, Left Behind, Come Clarity and Parallels). I read each tab for its shape only; nothing of any of them is copied.

- **A new riff flavour for the composer's guitar.** In the guitar lane's style menu, pick **Riff Flavour > DRIVING EIGHTHS**. It's built for the chorus: power chords on every eighth note, left to ring, changing with the chords.
- **Every GENERATE or ROLL draws one of these chorus shapes** (each from your examples):
  - **The wall, then a muted stretch and a walk** (This Fire Burns). Open chords, then palm-muted ones, then single notes stepping down into the next chord.
  - **All open, with the chord itself walking** (The End of Heartache). The whole power chord steps a whole step and a half step into the next chord.
  - **Power chords moving inside the bar** (Faint). The eighths in groups of 3+3+2 (or 3+2+3), each group a power chord on another note over the root.
  - **A punch bar, then a bar split in half** (Faster). Ringing hits with space between them, then the root for half the bar and another chord for the other half.
  - **A chord a bar, the last bar split in half** (Left Behind).
  - **Full chords strummed down and up** (Tears Don't Fall). Bigger chords with the chord's third, the top note moving halfway through the bar, and sometimes a dead-string scratch on the beat.
  - **Big chords rung for whole bars** (This Calling: at a fast tempo the drums do the driving).
  - **The chord picked one note an eighth** (Come Clarity's pre-chorus; its chorus has no guitar in that file), or **the muted low string as a pedal under high notes** (Parallels' double-time chorus).
- **The walk only happens before a chord change.** If the next bar is the same chord, it plays muted chords there instead of walking to the chord it's already on.
- **In other sections:**
  - **Verse:** the muted stretch comes first, and the strummed and ringing bars are played muted.
  - **Breakdown:** the same shapes in quarter notes.
- **The whole band on it:** turn **SYNC** on with the guitar leading, and DOUBLE THE SYNC TRACK on the bass and drums. The kick lands on every eighth and the bass doubles the riff, walk included. Without DOUBLE, the kick and bass take the accents.
- DRIVING EIGHTHS is never picked by ANY: it's a whole chorus shape you choose on purpose. ANY's riffs are the same as before.

These are our own rules; tell me which shapes sound right and which don't, and I'll weight them.

## 0.86.0

**SYNC in the composer** (your idea: find a riff you love, then write the whole band to it).

- **SYNC** in the composer's header: pick the lane that leads (any lane: guitar, drums, bass, chords, melody or lead). Its lane is locked so the riff you found stays, and it's marked SYNC LEADER. Every other lane is then written to its rhythm, and each lane says what it's doing (FOLLOWS THE GUITAR, DOUBLES THE GUITAR).
- **It stays on.** Unlock the leader and roll it, and everything follows its new rhythm. GENERATE rolls the others, still following it. SYNC: OFF puts every lane back on its own.
- **How each lane follows.** The leader's rhythm is every hit it plays; its accents are the ones that stand out (open notes, held notes and the first hit of each bar; with the drums leading, the kicks on the beat).
  - **Drums:** the kick on the leader's accents, with the snare, cymbals and fills still the section's own (verse, chorus, breakdown...).
  - **Bass:** the chords' roots on the accents.
  - **Chords (piano):** a stab of the chord on each accent, held to the next.
  - **Guitar** (when another lane leads): palm-muted chugs on every hit, power chords let ring on the accents.
  - **Melody and lead:** looser, as you suggested. They keep their own line, and any note within a sixteenth of an accent moves onto it, so they land with the band without copying every chug.
- **DOUBLE THE SYNC TRACK** (in the bass's and drums' style menus): every hit, metal style.
  - The drums put a kick on every chug.
  - The bass doubles the riff's notes, playing the lowest note of each hit in its own low octave and staying near the note before (no octave jumps between power chords). Under a high stab (like the tritone grind over the chugs) it holds the chord's root instead of doubling the stab.
  - With the drums leading, the bass plays on every kick.

What you hear is our own rule set; tell me where it sounds wrong and I'll change it.

## 0.85.3

**Your three tweaks.**

- **One take by default.** Recording again over a part now replaces it: one take, recorded over again, no lanes. That goes for audio, MIDI and cycle recording; in a cycle the last whole lap is kept. Takes on lanes are still there when you want them: right-click the record key and tick **Keep Every Take on a Lane of Its Own** (or pick each mode below it, as before). The choice is saved with the song. Songs that were left on the old default now open on the new one.
- **The studio's X goes back to the Hub.** Closing the studio window asks to save (if anything's unsaved), closes the song and shows the Hub on its own. The Hub's X then quits the program. Opening or creating a song from the Hub brings the studio back with it. The studio now starts that way too: just the Hub, so its X quits straight away. A HUB opened over a song still only closes when you click its X. Quitting from Windows itself (the taskbar's Close window, logging off) still quits.
- **Chords on the chord track work like clips.**
  - **Move:** drag a chord or a selection, snapped; Alt-drag copies. Where a chord lands, it cuts out the chords underneath, and where it came from is left empty (a gap, no chord) instead of the chord before running on.
  - **Lengthen or shorten:** drag either edge (the pointer turns into the left-right arrow). Grown over the next chord, that one gives way; shortened, a gap is left. The last chord can be any length now, not just a bar.
  - **Cut:** the SPLIT tool cuts a chord in two where you click, as does Split Here in its menu, or Alt+X at the playhead. GLUE joins a chord to the next one.
  - **Copy, cut, paste and duplicate:** Ctrl+C, Ctrl+X, Ctrl+V (at the playhead) and Ctrl+D, and the same in the chord's right-click menu. Delete leaves a gap, as with clips.
  - Each edit is one undo step. Chords from the progression library or the composer now each get their own length, so a two-bar last chord lasts two bars.
- **It tells you when you go out of key.**
  - The key you pick in the composer now goes onto the chord track's key strip with its chords. If you pick E minor and write the chords, the chord track knows it's E minor.
  - A chord outside the key in force now has a pink edge (and OUT OF KEY where there's room), as well as the pink numeral it had before.
  - After a move, a stretch, a paste, a split or a chord change that leaves the key, a note over the chord track says so for a few seconds, for example "OUT OF KEY: C# (BAR 5) ISN'T IN E MINOR".
  - With the key strip following the chords (AUTO SCALES), it says when an edit moves the key instead.

## 0.85.2

**Speed, round four** (you asked for another round). Three reviewers read the code, one each for the sound, editing and the screen. I checked each finding before changing anything. Nothing sounds or looks different; things just take less time.

- **Auto-save no longer holds up the screen.** Every few minutes the backup copy wrote the whole song out as text on the screen's own thread, the plug-ins' saved settings included. It now only checks whether anything changed (quickly, without writing the song out), and the writing happens in the background, as SAVE already does. On a test song with 100 MB of plug-in settings, the screen used to wait well over a second; now it waits 70 to 80 ms. A fader you dragged still counts as a change.
- **The composer works again only when it has to.** Any edit to the song (a note moved anywhere, a part renamed) made the composer rewrite all six lanes while its window was open, and read the DRUMMER profile from disk each time. Now it keeps the lanes unless something they're made from changed (the key, chords, styles, settings, tempo, profiles, your riff), and keeps the drummer profile until its file changes.
- **Play from a new place, jumps and the cycle coming round:** the instruments are brought up to date with the song's controllers (sustain, mod wheel, bends) from those alone, not by walking every note of the track. This happens as the sound starts, so a long, busy track starts sooner.
- **Sends:** each block, the engine finds a track's send lanes in one pass, not one pass for each of the eight slots, twice.
- **PERFORM on the pads:** the pattern player no longer works out every step's notes every 2 ms; only the steps due now.
- **KEY CHECK:** each note is checked against the key without building the key's scale each time.
- **Screen:**
  - With Stationary Cursor on, the whole arrangement moves under the play bar every frame. While playing it now redraws 30 times a second, not 60: the bar stands still there, so smoothness isn't lost.
  - The MIDI editor's controller lanes draw only the part that's on screen. A long recorded mod-wheel or pitch-bend lane was built and drawn end to end for every move of the play bar.
  - Mixer strips repaint only when something they show changes (name, colour, selection, link group, pan, slots). Before, any edit repainted every strip, and docked in the wide layout they span the whole window.

**Not done yet** (found, but bigger or riskier):

- While recording, the whole arrangement is still redrawn with each new note.
- The arrangement isn't drawn once and moved under a Stationary Cursor.
- Waveforms are still drawn a pixel at a time.
- Folder parts are worked out on every frame.
- The EQ window's curve is redrawn even when nothing changed.
- Saving still copies the song (the plug-ins' settings with it) before writing it in the background.
- A chord edit with Follow Chord Track on is still about 5 ms.

## 0.85.1

**TRITONE CHUG learns your third example** (Flaw's Whole, the breakdown at 2:20; its shape only, nothing copied).

- **The grind last.** The hammer kind can now put the grind on the bar's last eighth, ringing into the next bar, after the chugs instead of before them.
- **The grind over a power chord.** The chugs can be a muted power chord in pairs of eighths, as in that breakdown, not only the open low string. Over the chugged chord the grind is its flat ninth and ninth, half a step apart: the same rub as Ten Ton Hammer's flat fifth and fifth.
- **A new answer bar:** every fourth bar can strike the grind in straight eighths, where the others walk power chords.
- Breakdowns lean to this shape. In a test run of 300 groove riffs, about 1 in 10 came out this way, for example three bars of muted power-chord chugs with the grind on the last eighth, then a bar of the grind in eighths.

Everything else is as in 0.85.0: pick **Riff Flavour > TRITONE CHUG** in the guitar lane's style menu, then GENERATE.

## 0.85.0

**The rhythm guitar generator, first round: TRITONE CHUG** (you: GENERATE gave the same riff over and over; you're redesigning the song engine around the rhythm guitar, with the tritone chug riff first).

- **A new riff every time.** The composer's guitar no longer picks from six written riffs a style. Every riff is built from scratch, so GENERATE or ROLL gives a brand-new one. A thousand GENERATEs give at least 950 different riffs (tested), and it never hands back any of the last 200 it gave you.
- **The riff's type ("flavour"):** in the guitar lane's style menu, **Riff Flavour**. **TRITONE CHUG** is the one to try. The others (CHUGS, GALLOP, CREEP, STABS, OCTAVES, STOP-START, OPEN CHORDS) still use the first, rougher rules; ANY picks a different type each time. A chosen type stays until you change it.
- **TRITONE CHUG is built from your two examples**, their shapes only (nothing of either song copied). It writes one of two kinds:
  - **The hammer kind (Ten Ton Hammer's intro):** a high chord of the flat fifth and the fifth together, two octaves up (the half-step grind you love), struck and left to ring over the open low string, answered by chugs. The bar plays three times, then an answer bar: power chords walking dark notes (the flat second, flat third, fourth, flat fifth, fifth, flat sixth), a stop, a half-step creep, or a run of chugs. Each GENERATE draws all of it again: the grind's voicing (mostly yours; sometimes the flat fifth doubled, or the root and flat fifth up high, or the grind an octave lower), how long it rings, whether it lands on the downbeat, the "and" or after the chugs, the chug rhythm (kept the same bar to bar, as a riff repeats), a half-step chug or not, and the answer.
  - **The djent kind (Wildfire's riffs):** the chug is the tritone itself (the low string a half step up under the open fifth and octave), palm-muted in groups of two, three or four sixteenths that run on across the bar line, pinch harmonics on the same shape, a bar of open chugs with low notes bent a half step, or the chord let ring at the end.
  - Metalcore and nu-metal lean to the djent kind, groove and thrash to the hammer kind.
- **The section shapes it:** a breakdown rings the grind longer with sparser chugs; a chorus leans to the bigger voicings.
- **BUSY now thickens or thins the same riff.** Before this round it could swap the riff for a different one.
- **Written Riffs** in the same menu brings back the old six of each style.

This is a first round to judge by ear. Tell me what's off, from "the grind should ring longer" to "never use that answer bar", and send more riffs you love; I'll tune the rules. Then your questions about the other kinds of rhythm.

## 0.84.1

**Your three reports about selecting and dragging.**

- **A big select box lagged.** Every move of the mouse redrew the whole arrangement, and your window spans three screens. Now only what changed is redrawn: the box's old and new edges and the strip it newly covers or leaves. Tested: a box over most of the view, grown by a few pixels, redraws under a tenth of the view (it was all of it).
- **Selected clips on different tracks didn't all move.** Most likely you picked them with Ctrl-click, the other DAW's way. Ctrl-click only selected the one clicked, so the earlier clips dropped out of the selection (the track rows stayed lit, so it looked as if all three were selected), and only one moved. Now **Ctrl-click adds a clip or part to the selection**, and Ctrl-click on a selected one takes it out again. Shift-click and a box already worked and still do. Tested with three audio clips on three tracks, chosen each of the three ways: dragging one moves all three.
- **Takes on lanes:** dragging several selected takes drew them all on the track's own row, stacked on top of each other, so it looked as if only one was moving. They're now drawn on their own lanes while you drag. (They did all move when you let go.)
- **The select box scrolls at the edges of the view.** Before, the view only scrolled once the mouse went *past* its edge, and on the right-hand screen's edge the mouse can't go any further. Now holding the box within about 24 pixels of any edge scrolls the view that way, and the further in you go, the faster it scrolls. It works across the song and down the tracks.

If the clips still don't all move together, tell me how you selected them (Ctrl-click, Shift-click, a box, or clicking the tracks in the track list) and I'll look again.

## 0.84.0

**KEY CHECK: every note and chord outside the key, in one list** (you asked how to make sure everything in a song is in the right key; your rules: the same rule the chord track uses, and skip the drums).

- **Open it** from a part's right-click menu or the chord track's menu (Key Check: Notes Outside the Key...), or the Window > Key Check command (no key given; set one in KEYS if you want).
- **What counts as in the key** is exactly the chord track's rule: the key's seven notes, and in a minor key also the raised seventh (G# in A minor, as the harmonic minor's V and V7 use). It's tested against the chord track's own check for every chord in all 30 keys.
- **Which key:** AUTOMATIC uses the chord track's keys where the chord track has them (a key change part way through is followed), else the key guessed from the song's notes (the same guess as + MY RIFF). Or pick any of the 30 keys in the KEY box.
- **What's checked:** every note on instrument tracks, as you hear it (a part's TRANSPOSE counted), and every chord on the chord track. Drum tracks are skipped (a drum map, the drum editor, MIDI channel 10, or "drum"/"perc" in the name). Muted parts and muted notes are skipped too.
- **The list:** each note's bar, its track, the note, and the nearest note of the key (a half step away; a tie goes down). Click a row and the MIDI editor opens on that part with the note selected and the playhead on it. FIX moves that one note; FIX ALL NOTES moves every listed note. Each is one Undo. Chords outside the key are listed but not changed for you: swap them on the chord track. The list checks again whenever the song changes.
- **In the MIDI editor:** while KEY CHECK is open, every note outside the key has a pearl-white ring. (A ring, not a colour: the notes' colours already show their velocities.)
- A note outside the key isn't always a mistake (a passing note, a blues third, a borrowed chord): FIX only the ones you didn't mean.

## 0.83.4

**Drag a riff into the composer and it builds the section** (you asked: drag a MIDI part from the main window into MY RIFF and have it build that part).

- **From the arrangement:** drag a MIDI part out of the main window and over the composer's window. The composer lights up in the family's gradient and says LET GO TO BUILD A SECTION AROUND THIS RIFF. Let go and it asks THIS RIFF IS MY... (intro, verse, chorus, bridge, breakdown, ending, solo). Pick one and that whole section is built: your riff becomes MY RIFF, its key and chords are read from it, the guitar plays it, and the drums, bass and everything else that's switched on are built around it, after the last section you built. The part you dragged stays where it was in the arrangement.
- **MIDI files** dropped on the composer from the desktop or a folder do the same: the section question, then the build. (Before, a drop only set the riff and you had to click BUILD yourself.)
- **+ MY RIFF's menu** still only takes the riff (From the Selected Part / From a MIDI File), so you can change the lanes before building.
- The drag stays inside the studio (the part is handed to the composer directly), so it doesn't depend on Windows' file dragging. Dropped anywhere else, a part moves (or drags out as a file) as before.
- One Undo takes the built section back.

What can't be checked here: the drag on your Windows screens (tested with the mouse moves simulated, not a real hand on a real mouse).

## 0.83.3

**LEARN MY BAND: fast picking on the rhythm guitar** (you said the record's fast picking lost notes). The reader found each pick by a jump in loudness, smoothed over 40 ms so a low string's own waves wouldn't count. On a ringing string, picked fast, the loudness hardly moves between picks, so most picks were never seen. Measured on test DIs made the way a picked string sounds (each pick starts the string again, a short bright pick noise, the string ringing on):

| Playing | Before | Now |
|---|---|---|
| Open 16ths at 180 BPM | 5 of 24 picks | 24 of 24 |
| Tremolo 32nds at 140 BPM (power chord) | 1 of 36 | 36 of 36 |
| Power-chord 16ths at 160 BPM | 1 of 20 | 20 of 20 |
| Palm-muted 16th chugs at 200 BPM | 32 of 32 | 32 of 32 |

- **The pick's click:** every pick starts with a short bright noise (the plectrum on the string), heard even when the loudness doesn't change. The reader now listens for it above 1.5 kHz as well as for the loudness jump. Only clicks about as loud as your own picks count, within 40 dB of the guitar's sound at that moment: a held chord's dying high end wobbles too, and that mustn't become extra notes (tested: a chord held 1.5 s stays one note, slow riffs keep their hits).
- **Muted or open on fast picks:** "how fast does it die" was measured with a 25 ms window that reached into the next pick, so fast palm mutes read as open and some fast open picks as muted. It's now measured on each note's own cycle, just after the pick to just before the next one. On the tests: none of 112 fast notes read the wrong way (7 of 32 mutes were wrong before).
- **Pitch on very short notes:** a pick 50 ms long is too short to tell a low A's harmonics apart, so tremolo notes were found and then thrown away. The pitch is now read over at least 80 ms, and a fast pick that still can't be read takes the note of the pick before.

**What I can't check here:** your real DIs. These are made-up test guitars built to behave like picked strings. Read your songs again with READ THE SONGS, compare with the DI, and tell me what's still off.

- **Reading a song again keeps the review song before it:** it was written over, so corrections you'd made in it were lost. Now the old one is kept beside the new one as "<song> before <date and time>.pr7s". If you can share one DI with your corrected MIDI, I can measure the reader on your own playing.

## 0.83.2

**Speed, round three's leftovers** (you asked: fix the remaining slow ones too). The places 0.83.1 left, each checked to give the same result as before:

- **Chord edits with Follow Chord Track:** every note worked out its chord's key and notes again, one note at a time. Now notes under the same chords share one table of answers. A chord edit on the heavy test song: 11 ms -> 4.4 ms (the same pitches, tested note by note).
- **Every undoable edit:** each one compared the whole song with the step before to name it for the Edit History. The names are now worked out only when the Edit History is opened (the same names). An edit with an undo step: about 1.9 ms -> 1.0 ms. One small difference: if more than MAX STEPS edits pass without the window being opened, the oldest step kept reads "Earliest Kept" (the copy it would be compared with has gone).
- **Opening a song:** the recordings are read several at a time, on their own threads, while the plug-ins load (they were read one after another before the first plug-in started). How much faster depends on your disk and how many recordings the song has.
- **The mixer and the track list while playing:** a mixer strip whose meter is the only thing moving now redraws just the meter, not the whole strip; track-list rows are drawn as solid (nothing behind them is painted first), and their state text only when it's in the strip being redrawn.
- **The composer while you HEAR:** only the thin strip the playhead passes through is redrawn in each lane, not the whole lane every frame.

Left as it is: **saving.** The file is already written in the background; what stays on the screen's thread is asking each plug-in for its settings (plug-ins must be asked there) and one copy of the song. That copy could only be avoided by taking the settings away from the song while the file is written, which disabled and frozen tracks rely on, so it isn't worth the risk.

What can't be checked here: timings on your machine (these are this one's), and the song-open speed with your recordings and disk.

## 0.83.1

**Speed, round three** (you asked: the studio running even more efficiently). The studio's own speed tests and three reviews of the code (the audio engine, what happens on each edit, the screen's redraws) found the places where time went; each fix below was checked to give the same sound and picture as before.

- **Fader, pan, send, EQ and BOOSTER drags are much lighter.** Every step of a drag used to rebuild every track's notes and clips in the engine (and the EQ and BOOSTER redrew every view). Now a drag's steps only set the levels; letting go does the full update and the undo step, as before. On a 30-track test song a drag's step went from 0.22 ms to 0.003 ms (more with warped audio).
- **The composer while you hear it:** every change (a fader step too) copied every plug-in's saved settings, Kontakt-sized ones included. It no longer copies them: they were never needed for playing.
- **The cores take the heaviest tracks first.** Each audio block hands the tracks to your computer's cores in turn; a heavy instrument late in the track list (your Kontakt bass) was started last, so the whole block waited on it. Now the tracks that usually take longest start first. The sound is the same to the last bit; the spikes from one heavy plug-in should be shorter.
- **The transport redraws about twice as fast.** Half its time went on painting the pearl surface behind the screens (a large textured picture scaled down 30 times a second); it's now drawn once and reused. Measured here: the whole transport 9.5 ms -> 4.9 ms; the whole window 40 ms -> 19 ms (5760 wide: 50 -> 24).
- **Meters and the MIDI editor while playing:** the track list's and mixer's meters redraw only when a lit segment changes, not on every tiny fall (about half the frames on the track list's meters, fewer on the tall mixer meters); the automation lanes' values only when the number changes; the MIDI editor draws only the strip the playhead passes through, and where following notes sound is worked out once, not on every redraw.
- **Smaller ones:** solo with several soloed tracks (the composer solos up to six) worked out in one pass; the output meters measure the master once, not six times; warped audio clips looked up without writing their markers out as text on every update.

What can't be checked here: how much smoother it feels on your three screens with software drawing; the timings above are this machine's.

## 0.83.0

**The Edit History** (you asked: as the other DAW's Edit > History). Every edit you can undo is listed in a window, oldest at the top: what it was (ACTION), when (TIME), whether it's in force (STATE: DONE or UNDONE) and DETAILS (which track and part, or a note you type).

- **The bar:** a separator in the family's gradient sits under the step the song is at. Drag it **up** to undo back to any point, **down** to redo; the song changes as you drag, so you can listen at each step. Everything under the bar is undone (dimmed) until you make a new edit, which replaces those steps, as Undo always has.
- **Opening it:** right-click **UNDO** or **REDO** in the header, or the **Edit > History** command in KEYS (no key at first: give it one there or on your Stream Deck).
- **Also:** Up / Down move the bar a step; a click at the very left of a row puts the bar under it; double-click DETAILS to type a note ("the good take"). **MAX STEPS** is how many edits are kept (100 as before; up to 1000; the oldest go first).
- **The names are worked out by the studio** from what changed between one step and the next ("Move Part", "Volume", "Edit Notes", "Tempo", "Split"...), with the track and part in DETAILS. When one edit changed several things it reads as the first and names the rest. That's our own wording: a guess at what you did, not your exact words.
- **The same limits as Undo:** going back puts back what Undo always has (parts, notes, the mix, automation, tempo, signature, markers, chords...); adding or removing whole tracks and plug-in settings inside a plug-in aren't undone, so those steps show but going past them leaves the tracks as they are. The list starts again when a song is opened or started.

## 0.82.6

Your two asks from the export talk:

- **Mono export.** The export page has a **Mono** box beside "Include the click": left and right are averaged into one channel. It works for the main mix and for a batch (every channel's file, every cycle marker's file comes out mono), and it's remembered for next time.
- **Glue joins any audio clips.** Before, the glue tool only joined pieces of one recording lying end to end (a split put back); clips from different recordings refused. Now those are joined too: the clips as you hear them (their volumes, fades, warps and the crossfades between them, silence in any gaps) are written into one new file, "<track> glued 01.wav" beside the song's recordings, and one clip of it takes their place. Your original recordings stay untouched on disk, and Undo brings the separate clips back. A split glued back to its own recording still becomes one clip of the same file, with no new file. The glued clip starts at 0 dB with no fades (they're printed in).


**Your keyboard files as you named them** ("keys 1.midi", "pad2.midi", "lead.midi": a file per part). A MIDI file is now the drums only when its name says drums (drum, drums, kit, perc...); any MIDI file named for something a keyboard player plays (keys, piano, pad, lead, synth, bass, arp, strings, organ...) is a keyboard part. Before, "lead.midi" would have been taken for the drums ("lead" only meant the lead guitar's DI) and a synth bass's "bass.midi" likewise. A MIDI file named nothing we know (just the song's name) is still the drums, and a WAV named lead is still the lead guitar's DI. In the review song each keyboard part's track is named after its file ("KEYS: pad2", "KEYS: lead"), so the part kinds stay told apart for the learning.


**The keyboards join LEARN MY BAND** (you have every keyboard part as the players' own MIDI). Nothing has to be heard: the notes, their timing, how hard each was played and the sustain pedal are read exactly as programmed.

- **Finding them:** a MIDI file whose name says keys, keyboard(s), piano, synth, pad(s), organ, Rhodes, strings or keytar is the keyboards ("Song 3 keys.mid", "Song 3 Piano.mid"); any other MIDI file is still the drums. Each keyboard file shows on the song's row with a menu (KEYS / NOT USED), so a file named something else can be put right. A second MIDI file that isn't obviously the drums waits on that menu.
- **In the review song:** a track per part in the file ("KEYS: Piano", "KEYS: Pad"...), each with its own MIDI channel, the notes and controllers (sustain pedal, mod wheel, pitch bend) as they are.
- **Lining them up:** your drum MIDI started 8 bars before the DIs, so the keyboards' MIDI is checked the same way. If the drums' move lines its notes up with the guitars and bass about as well as anything, it gets the same move (files exported from one session). Otherwise it's placed by its own best fit against the DIs. The page says which.
- **Not checked on your files yet:** send a song's keyboard MIDI along with its DIs and drums and I'll check the placement as I did the drums.


**Your songs broken into their parts** (you asked). Every review song LEARN MY BAND writes now opens with its sections marked: a "Sections" marker track with a cycle marker per part, named and numbered (Intro, Verse 1, Pre-Chorus 1, Chorus 1, Post-Chorus 1, Verse 2, ... Solo, Breakdown, Outro).

- **How it finds them:** the drum learner's section finder reads your drummer's MIDI (where the groove changes, crashes, fills into a change, the hand moving between hats, ride and china, half time). Where the rhythm guitar's and bass's riff changes at the same bar line, that tips a close call. Boundaries go onto four-bar lines when they're within a bar of one, pieces under two bars join a neighbour, and neighbouring parts that play alike are one part.
- **How it names them:** the drums give intro, verse, chorus, bridge, breakdown and outro (the part that comes back most is the verse, the bigger repeated one the chorus). Then the band's words: a short part between a verse and a chorus that plays like neither is a **pre-chorus**; a short part after a chorus that plays like no verse is a **post-chorus** (an **interlude** when it plays the intro's groove again); where the lead DI plays far busier than anywhere else, a **solo**. Parts that come back are numbered in order (the third verse is Verse 3).
- **Every name you listed, and more, to choose from:** right-click a cycle marker, **Name as a Song Section**: Intro, Verse, Pre-Chorus, Chorus, Post-Chorus, Hook, Refrain, Bridge, Middle 8, Breakdown, Build-Up, Drop, Solo, Instrumental, Interlude, Riff, Break, Tag, Outro, Ending, Coda. The numbers redo themselves: name a part Verse and the verses are numbered 1, 2, 3 in order again. Drag a marker's edges to move a section; double-click its name to type your own.
- **On your first song:** 17 sections, starting with an 18-bar Verse 1 (no intro found: if the song has one, rename and move it), choruses at bars 83, 99 and 133, a breakdown at 91, the outro at 149. It's a guess from patterns, not from hearing the song as you do: expect to rename and move a few. The corrected sections are what 0.83.0 will learn from, so each player's verse habits and chorus habits are kept apart.


**Djinn Bass 2 tuned to your bass: drop A, A E A D G** (you asked). The profile had A D A D G from the screenshot in 0.62.0; its second string is now E. Your saved profile is updated once when you open the Hub's INSTRUMENTS page or the composer, and everything else in it (keyswitches, range, bend) stays as you set it. If you change the tuning by hand later, it's kept. What changes in use: the composer's bass on Djinn works out strings and frets with an E string, so ONLY STRING 2 and the low-string choices put notes where your bassist would.


**LEARN MY BAND knows your band's tunings** (you told me: every song on a 7-string guitar and a 5-string bass, both in drop A). The reader now only listens for notes those instruments can play: nothing under the low A string, nothing past the 24th fret.

- **Why it matters:** the hardest mistake for a pitch reader is the octave. A low, heavy note can look like the note an octave under it, because the sound repeats at both. On your first song, 264 of the rhythm guitar's 1,883 hits (14 %) came out under the guitar's low A, which a drop A 7-string can't play: those were octave slips. Now a root under the low string is looked for an octave up instead, where it really was.
- **The bass:** a note read a half step or a whole step under the low A is taken as the low A itself (a slack string, or read a hair flat); further under, it goes up an octave.
- **The tunings it assumes:** guitar A E A D G B E (low to high), bass A E A D G, 24 frets. If the bass is strung differently (your Djinn profile has A D A D G), tell me: only the lowest string matters for this release, and that's the A either way.


**LEARN MY BAND, part one: reading your record.** The idea engine is going to learn from what your band actually played. This first part reads the record and shows you what it heard, so you can put it right before anything is learned from it.

- **Where:** the composer's **+ MY RIFF** menu, "Learn My Band: Read Our Record...", or the Window.LearnMyBand command in KEYS.
- **CHOOSE FOLDER...** reads your record's folder: a folder per song, or every song's files together (their names tell them apart). For each song it finds the drum MIDI and the DIs, and guesses who played each DI from its name ("bass", "rhythm", "lead", "gtr 1" / "gtr 2"). Each DI has a menu to put that right. The tempo comes from the drum MIDI (type another if it's wrong).
- **READ THE SONGS** listens to every DI and writes a review song per song (in Documents/Paragon PR7-S/Band Record/<record>/<song>): the drummer's MIDI on a drum track, each DI on an audio track, and under each DI an instrument track with what was heard on it. **OPEN** opens it (asking to save your song first). Put wrong notes right in the MIDI editor, with the DI beside them to compare, and save: those corrected songs are what the engine learns from next.
- **What it hears:** bass and lead lines note by note, down to the bass's low A at 27.5 Hz, repeated picks on one note split, bends read as bends; rhythm guitar hit by hit, its lowest note (a power chord's root, not an octave under), power chords, palm mutes. Palm mutes go in your Shreddage mute layer, open notes in the sustain layer, by how hard they were played.
- **Lining up the drums (from your first song):** your song's drum MIDI started 8 bars before the DIs, and the DIs ran 0.23 % slow against 120 BPM (120 on the click plays as 119.72 in the files: a sample rate a hair off somewhere, inaudible but 0.7 s by the end). The reader finds both by itself, moves the drums into place and fits the DIs to the click, so the song stays at your 120 BPM. It says what it did on the page. On your song, 666 of the drummer's 951 kicks then have a bass or guitar note within 30 ms.
- **Honest limits:** checked on your bass DI, rhythm DI and drum MIDI, and on test sounds; no lead DI yet. Rhythm guitar is the hardest part (chords): power chords and single notes read best, bigger chords less well. Expect to correct some notes. A five-minute song with two DIs takes about a minute and a half to read.

Your four asks from this round:

- **Set the cycle from the MIDI editor** so a passage loops while you edit. The editor's ruler now has the arrangement's cycle strip along its top. Drag in the strip to make a new loop (CYCLE turns on), drag either end's flag to move just that end, drag the range to slide it, and click inside it to turn CYCLE on or off. Ctrl-click anywhere in the ruler sets the left locator and Alt-click the right one, as in the arrangement. **P** (after a click in the editor) puts the loop round the notes you've selected (rounded out to the grid), or round the whole part when none are selected. **Alt+P** does that, turns CYCLE on and plays. The loop also shows faintly down the notes.
- **SNAP on and off inside the MIDI editor.** A new SNAP key sits under the grid box (J after a click in the editor). Lit, notes you move, draw, resize or split land on the grid as before. Off, they go exactly where you put them. Holding Ctrl still gives one free drag with SNAP lit. It's the editor's own setting and is remembered; the header's SNAP is still the arrangement's.
- **The SPLIT tool is a straight razor** (key and pointer, in the arrangement and the MIDI editor): a solid blade with an outlined handle on its pivot. The pointer cuts at the middle of the blade's edge.
- **Stereo renders look stereo.** I checked Render in Place of instrument tracks: the files it writes are stereo (two channels), and a new test proves the left and right sides come through apart. But the arrangement drew every audio clip as one combined waveform, so a stereo file looked mono. Now a stereo recording is drawn with each side in its own half, left over right, when the track is tall enough (at least 24 pixels of waveform), with a faint line between. Mono files still draw as one. One honest note: a guitar plug-in that plays in the middle (both sides the same) renders as a stereo file with two identical halves; its pan isn't in the file, because Render in Place (with Channel Settings) leaves the fader and pan out of the render and puts them on the new track instead.

**Selected automation points are circles** (you asked): the lit points are now pearl-white circles with a dark edge instead of squares, a touch bigger than the unselected points so they stand out. Unselected points stay as they were; where you click to grab a point hasn't changed.

## 0.80.1

**A fix for the freeze in your 0.79.0 log (after Render in Place disabled your second guitar track).** That track was the last one playing PR7-I and PR7-G, so the plug-in host let go of their files. When a plug-in's file is let go, Windows runs the plug-in's own clean-up while it holds a lock every other thread has to wait for; your log shows that clean-up starting the graphics card there, and the NVIDIA driver waiting on that lock for good. Now a plug-in's file, once loaded, stays in memory until the studio closes: disabling, removing or rendering a track still unloads its plug-ins (their sound, memory for samples and CPU go), but the file itself is never let go mid-session, so that clean-up never runs. The session log notes each file kept. A plug-in you've used and removed stays a few megabytes in memory until you close the studio.

The other freeze in the same log (21:34, 11 seconds, then it carried on) was inside PR7-D's own window code, waiting on something of PR7-D's: that one is PR7-D's to fix, not the studio's.

## 0.80.0

Three tweaks you asked for.

**Selected automation points light up, with no box around them (as the other DAW does).** With two or more points selected, the arrangement drew a box round them with seven little handles (tilt, compress, scale, stretch), each a place the mouse could catch. Now only the selected points change: they're pearl white and a size bigger, and nothing else is drawn. The box's tools are still there if you want them: right-click the lane, **Editing Box for Selected Points (Tilt, Scale, Stretch)** switches it on (and off again); the choice is remembered.

**TRACK COLOURS in the Hub: a default colour for each type of track, and its track-list colour.** A new tab under INSTRUMENTS. For each type (instrument, audio, FX channel, group channel, folder):
- **COLOUR:** click it for the family's 75 colours, or AUTOMATIC (red, pink and orange in turn by place, as before). Every new track of that type starts with it, and SET TRACK COLOUR TO DEFAULT in the colour menu gives it back.
- **COLOUR IN THE TRACK LIST** and **HOW MUCH** (1-100 %): new tracks of that type start with their colour over their row (the step further you asked for).
- **APPLY TO THIS SONG'S TRACKS** gives the open song's tracks their type's look now (Undo takes it back); **ALL AUTOMATIC** puts every type back.
- COLOUR TRACKS IN ORDER (the colour menu) still wins while it's on. MIDI, sampler, drum and VCA types don't exist here: drums and samplers are instrument tracks.

**The BOOSTER's values typed in.** Double-click the TRIM knob or the level fader (or the number under either) and type a value, as on the other faders: "-3", "+2.5 dB", "-inf" for silence; Enter sets it, one undo step. Ctrl-click puts it back to 0 dB (a double-click used to; it now opens the box, as everywhere else).

## 0.79.0

**COLOUR IN ORDER: tracks coloured by their number (you asked).** The colour menu's colours are numbered as they're laid out: 1-3 are the wide three (pink, red, orange), then the grid row by row, left to right, 75 in all. Switch on COLOUR TRACKS IN ORDER at the foot of the menu and track 1 takes colour 1, track 2 colour 2 and so on; track 76 starts again at colour 1. While it's on, each swatch shows its number.
- **The range:** FROM TRACK and TO TRACK set which track numbers it covers (all the way up is "to the last", however many tracks come later).
- **Track types:** INSTRUMENT, AUDIO, GROUP, FX and FOLDER can each be ticked or unticked. Unticked tracks keep their own colour and aren't counted, so the coloured ones run through the colours with no gaps (the first track in the range takes the FROM number's colour).
- **It keeps matching:** move a track, add or remove one, undo: the colours follow the numbers. While it's on it wins over a colour picked by hand for those tracks (the menu says so). Hidden tracks and tracks inside a folded folder have no number in the track list, so they aren't counted while they're out of sight.
- It's saved with the song.

## 0.78.3

**The play bar no longer stutters while playing (you reported it).** The play bar took its place from the audio engine, which only says where the song is once per block of sound. At your buffer size (2048 samples) that's about 21 times a second, in jumps of 46 ms, and the screen drew it 30 times a second: some frames it stood still, others it leapt. Now, between blocks, the play bar carries on by the clock at the song's tempo (never more than one block ahead, never past the cycle's end, never stepping back), and it's drawn 60 times a second while playing, in the arrangement and the MIDI editor. Only the play bar's thin strip is redrawn each frame (about 0.3 ms). Its glow was never the cause: it's three thin rectangles.

## 0.78.2

**The Inspector opens laid out as you asked.** The track's basics, INSERTS, EQUALIZERS and BOOSTER are open; ROUTING, CHORDS, SENDS, FADER and QUICK CONTROLS are folded (click a title to open one). It's put in place once when 0.78.2 first starts; after that, whatever you open or fold is kept as before.

**A default template for every new song.** HUB SETTINGS has a new box, DEFAULT TEMPLATE (under DEFAULT DRUM MAP):

- **NONE** (as before): a new song is empty.
- **Any of your templates** (Documents/Paragon PR7-S/Templates): NEW and CREATE EMPTY start from it: its tracks, instruments, effects and their settings, the mixer, the tempo. It's still a new song of its own: saving asks where (or, with CREATE EMPTY, it's saved in its own new folder), and the template itself is never changed.
- **SAVE THIS SONG AS A TEMPLATE...** beside the box saves the song that's open as a template. The naming box has a new choice, **Save as the default**, which saves it and makes it the default in one go.
- If the chosen template is moved or deleted, new songs start empty and the box shows it as NOT FOUND.

## 0.78.1

**The ruler's zoom flipped (you asked).** Drag down in the ruler to zoom in, up to zoom out, in the arrangement and the MIDI editor. The bar you grabbed still stays under the mouse, and a click still moves the playhead.

**Another freeze after Render in Place, inside the graphics card's driver.** Your 0.78.0 log showed the studio stuck 10 seconds after Render in Place disabled the track, on the screen's thread, inside the NVIDIA driver (d3d11), with DRAW WITHOUT THE GRAPHICS CARD on. What was still using the card: JUCE's display sync (it times every window's redraws to the screen's refresh) opened a Direct3D connection to each graphics adapter for every window, even windows drawn by the processor, and closed and reopened it on the screen's thread whenever Windows announced a change. That's where the studio stopped. With DRAW WITHOUT THE GRAPHICS CARD on, the display sync now only listens for the screen's refresh and no Direct3D connection is made at all: nothing in the studio talks to the graphics card's driver. (Switching the setting off makes the connections again for drawing with the card.) I can't make your NVIDIA driver hang here, so this is the fix for what the log shows, not a reproduced case: if it ever freezes again, the log will say where.

## 0.78.0

**Drag the ruler down to zoom out.** Hold the left mouse button in the ruler (the time bar along the top of the arrangement) and drag down: the view zooms out. Drag up: it zooms in. Every 80 pixels halves (or doubles) the zoom, and the bar you grabbed stays under the mouse. A click, or a drag sideways, still moves the playhead as before. The MIDI editor's ruler does the same. Note: the other DAW's manual has it the other way round (down zooms in); this is built the way you asked. Say if you'd like it flipped.

**SOLO EDITOR in the MIDI editor.** A new SOLO EDITOR key in the editor's panel, under INSTRUMENT. While it's lit, only the track you're editing is heard, so you can work on a part without the rest of the song. It follows the editor: open another track's part and that track is the soloed one; close the editor and everything is heard again (the key stays lit for next time). It never touches the tracks' own S buttons, isn't saved with the song, and exports and renders always hear the whole song. There's also a key command for it (MIDI > Solo Editor, no key given yet), for the Stream Deck.

**Render in Place keeps mono tracks mono.** A mono audio track now renders to a mono file on a new mono track; a stereo track (and every instrument) still renders in stereo. Before, every render was a stereo file on a stereo track. The two sides are averaged into one, so a centred mono track comes out at the level it played.

**The BOOSTER.** A new section in the Inspector, right under EQUALIZERS, that works like PR7-C's OUTPUT TRIM:

- **TRIM:** a knob from -12 to +12 dB, in 0.1 dB steps.
- **The fader:** PR7-C's chrome channel fader with its scale (10, 5, 0, -5, -10, -20, -30, -40, -inf), from +10 dB down to silence at the bottom. Shift-drag for fine moves.
- The two add together, as in PR7-C. The boost comes after the channel's EQ and before its sends and fader, so it raises (or lowers) what goes into everything after it. Moves are smoothed (no clicks while you drag).
- Double-click either for 0 dB. Each drag is one undo step. It's saved with the song and carried in track presets. The master has one too.

## 0.77.4

**VISIBILITY lights the selected track.** Click a track in the track list (or the mixer, or move with Up/Down) and its row in the left zone's VISIBILITY tab lights up in the accent colour, and the list scrolls to it if it's out of view. Before, nothing there showed which track was selected.

**The MIDI editor's horizontal scroll bar moved up.** It now sits right under the notes, above the velocity lane and the other controller lanes. Before, it was at the very bottom of the editor, under the velocities, and in a window taller than the screen it ended up off the bottom. The lanes now reach the editor's bottom edge, and the line you drag to make the lanes taller is just above the scroll bar.

## 0.77.3

**A default drum map for every song.** HUB SETTINGS has a new box, DEFAULT DRUM MAP (under DRAG HIGHLIGHT):

- **AUTOMATIC** (as before): the GM Map, or the PR7-D Map on tracks playing PR7-D.
- **GM MAP**, **PR7-D MAP**, or **any map in your Drum Maps folder** (Documents/Paragon PR7-S/Drum Maps, such as a .drm exported from another program): that one map everywhere a drum map is chosen for you. That means new drum tracks from the composer and IDEAS, the drum editor's first open on a track, and Change Instrument. Songs opening also get it, on any track that was on the GM Map or the PR7-D Map.
- A track on a drum map of your own keeps it. If the chosen map is no longer in the folder, AUTOMATIC is used until it's back.

**The horizontal scroll bar always shows.** It was always there, under the MIDI editor and the arrangement, but when the whole song fit on the screen it had no handle and looked missing. Now there's always half a screen of room past what's in view, so the handle always shows and you can scroll on to the right.

**The MIDI editor's tools look like the main window's.** SELECT, DRAW, SPLIT, ERASE, MUTE and LINE in the editor's panel are the same keys as the TOOLS row's, with the same icons. ERASE and MUTE also show the main window's eraser and mute pointers over the notes. Leaving the velocity lane now puts the tool's pointer back; before, it stayed the plain arrow.

## 0.77.2

**The MIDI editor names PR7-D's drums as PR7-D does.** PR7-D starts on its GROOVE LIBRARY note layout (SETTINGS > MAP), where the notes aren't General MIDI's: note 50 is Cymbal 2's mute hit, 27 China 1, 41 the second floor tom, and so on up to 127. The MIDI editor only knew the General MIDI names, so many drum rows were named after the wrong drum (and notes under 27 or over 87 had no name at all).

- **A new built-in drum map, the PR7-D Map:** every note from 6 to 127 named exactly as PR7-D names it (copied from PR7-D's own table). It changes names only: every note still goes to PR7-D as it is, so nothing sounds different.
- **Chosen by itself:** a track playing PR7-D gets the PR7-D Map when the drum editor first needs a map, when you change a track's instrument to PR7-D, and when a song opens whose PR7-D track is on the GM Map (as songs from before this version are). If PR7-D itself is set to GENERAL MIDI, the GM Map stays. A drum map of your own is never swapped.
- **In the MAP menus** (the MIDI editor's and the Inspector's DRUMS): "PR7-D Map (built in)" beside the GM Map.

Not covered yet: PR7-D's ROOT and CUSTOM layouts (choose the map by hand there, or make one in the Drum Map Setup), and switching PR7-D's MAP while the song is open (the names follow the next time the song opens, or pick the map in the menu).

## 0.77.1

**The left side can be grabbed too.**

- **MIDI parts in the arrangement:** the left edge now drags the part's start (the pointer turns into the two-way arrow there, as on the right edge). The notes stay where they are in the song; drag it left to make room before them, right to cut the beginning off (notes before the new start are left out). Before, only audio clips had a left edge; a MIDI part's left side just moved the whole part.
- **Notes in the MIDI editor:** a note's left end drags its start, its end staying put (several selected notes move together; not past the part's start, and each keeps at least a grid step). Before, only the right end lengthened a note.
- The middle still moves, Alt still copies, and each drag is one undo step.

**The MIDI editor's MUTE tool** (as the arrangement's): MUTE in the editor's panel, or key 7. Click a note to mute it (again to unmute; with several selected, the selection), or drag a box: everything it touches is muted, or unmuted when it all was. Muted notes stay in the part, drawn faded with a pale outline, and aren't played (nor exported to MIDI files or dragged out); they're saved with the song. Humanize leaves them where they are.

**The mixer's numbers follow straight away:** moving a fader or typing a value (double-click) now shows the new dB (and pan) under it at once. Before, the number was redrawn only when something else made the strip redraw, such as the next click.

## 0.77.0

**Render in Place always mutes, disables and hides the original, however it's started.**

- **Before:** rendering a whole track (from the track list, the Inspector's RENDER) muted, disabled and hid it, but rendering a stretch (a range over part of a take, selected parts, Alt+R with parts selected) only muted the parts rendered and left the track playing, enabled and in view.
- **Now:** the same every time: the parts rendered are muted, and the track is muted, disabled (its plug-ins unloaded: no CPU) and hidden once everything has been rendered. VISIBILITY shows it again and ENABLE TRACK loads its plug-ins back.
- **The Render in Place page no longer asks** what to do with the original (keep, mute, disable, remove, hide): it says what will happen instead.
- **A warning on the page** when a track has parts outside what you're rendering: disabling the track silences them too.
- Several stretches of one track rendered together (two parts selected) each render with sound first; the track is disabled only after the last one.

## 0.76.1

**A freeze after Render in Place (with Mute or Disable the source) when drawing without the graphics card.**

- **What the log showed:** the render itself finished and the drums track was disabled, then ten seconds later the screen froze inside the NVIDIA driver (Direct2D), the same place as the earlier freezes, even though DRAW WITHOUT THE GRAPHICS CARD was on.
- **Why the setting didn't cover it:** on Windows the framework the studio is built on gives every new window (a menu, the render's progress box) a graphics-card drawing context first, and makes every image (shadows, the screens' glow, icons) on the graphics card, whatever the window draws with. The setting only switched windows over afterwards, so each window that opened or closed (the progress box, right where this froze) still went through the graphics card's driver.
- **Now, with the setting on, nothing is made on the graphics card at all:** new windows are made with the processor's drawing from the start, and images are made in memory. The studio's copy of the framework is patched for this (two lines, the same switch the framework already uses when it runs under Wine).
- It's set before the first window opens, so the whole session is drawn by the processor.

## 0.76.0

**Mixing while the composer plays.**

- **What was wrong:** the composer plays its layers through a copy of the song. Any change to the song, a fader moved in the mixer included, threw that copy away and stopped the playback, so you couldn't hear what you were fixing.
- **Now the composer keeps playing** through faders, pan, inserts, EQ, mute and solo: each change is played straight into what you're hearing. It only stops when its tracks can't play it any more (a track removed), or with the transport's stop.
- **Mute and solo in the mixer count while composing:** a muted layer's track goes silent; soloing one of the layers' tracks plays it alone (the rest of the song stays silent as before).
- **A VOLUME bar on every composer lane:** the fader of the track that lane is heard on, the same one as in the mixer (they move together). Double-click it for 0 dB. Each drag is one undo step.
- **MIXER** (in the composer's header) opens the mixer in its own window in front of the composer, for inserts, EQ and the rest, while it keeps playing.

## 0.75.0

**Your own riff in the composer, the key locked for the song, and chords per section from the key.**

- **+ MY RIFF** (beside SECTION): paste in a riff from a selected MIDI part, or from a MIDI file (or drop a .mid on the composer), then say which section it is ("this is my verse riff"). The composer then:
  - **guesses the key** from it (the riff's low pedal and roots count most). Change KEY if it's wrong before you build: the chords and every suggestion follow;
  - **reads its chords** (a chord every half bar: the low notes' root, its third if you play one, else the key's own chord on it). A chord outside the key (a flat second or flat fifth, say) is kept as you played it and shown **pink**;
  - **the guitar plays your riff** (MY RIFF in its style menu), repeated over the section, exactly as written while RIFF SETTINGS are in the middle;
  - **the drums lock their kick to your riff's hits**, and the bass (locked to the kick) follows them.
- **The next sections come from your riff:** after your verse, the chorus suggested is your riff opened up (fewer palm mutes, looser), a breakdown tightens it into chugs, a second verse brings it back exactly; a new riff for contrast is offered too. The NEXT keys now say which: (MY RIFF), (SAME RIFF) or (NEW RIFF).
- **The key is locked for the whole song** once a section is built (KEY greys out; the summary says "(locked)"). Right-click the SONG strip to start the song again. The composer never changes the song's tempo: it's shown beside the key.
- **Chords change per section, only from the key:** the PROGRESSION menu now offers only progressions whose chords all fit the key, and any chord on the composer's chord ruler can be clicked and swapped for one of the key's own chords (swapped ones are underlined; "Back to..." puts it back). The chords you hear are the ones written onto the chord track when you build.
- The composer is 1700 wide to fit it all.

## 0.74.0

**The composer is now the songwriting suite: IDEAS lives inside it, and a song is built a section at a time.**

- **One window, two tabs: COMPOSE and IDEAS.** Everything the IDEAS window had (piano, guitar, bass, patterns, melody and drums cards; tuning, velocities, humanize, riff, drum and melody settings, solo styles, the drummer, library grooves, BUILD SECTION) is the composer's IDEAS tab. Every way into IDEAS (the chord track's IDEAS key, the pads, the menus) now opens the composer on that tab; the separate IDEAS window is gone.
- **IDEAS deals for the composer's chords**, placed where the next section will go, so a card's USE IT onto a track lands in the right bars. Opened from chosen chords on the chord track, it uses those until the composer's chords change.
- **A card into the composer:** USE IT's menu has "Into the Composer's ... lane". The card goes into its lane (piano and patterns into CHORDS, melodies into MELODY, rhythm into GUITAR, and so on), locked so GENERATE keeps it; the lane reads FROM IDEAS. ROLL or its style menu gives the lane its own again, and so does changing the chords (a card made for other chords wouldn't fit).
- **SECTION** (beside BUILD): intro, verse, chorus, bridge, breakdown, ending or solo. The drums play that section's beat; SOLO also switches the lead on to the whole solo.
- **BUILD <SECTION>** writes the lanes that are on as that section onto their tracks, *after the last section built* (the first at the playhead's bar), with the chords on the chord track: one undo step. The next section is then chosen for you (what usually comes next, with its riff opened up or tightened, as BUILD SECTION suggested before) and the status line says why. Change it with SECTION or the NEXT keys.
- **SONG strip:** the sections built so far in order (where each starts and how long it is), and up to three NEXT keys. Right-click the strip to forget the sections (the song's parts stay; the next BUILD goes at the playhead again).
- USE ALL still writes at the playhead's bar, as before. HEAR now plays where BUILD would put the section.

## 0.73.4

- **Menus no longer flicker with DRAW WITHOUT THE GRAPHICS CARD on.** Every new window (a menu, a submenu, a question box) is made by JUCE with the graphics card's drawing, and the studio switched new windows to the processor's drawing only once a second, so a menu was first drawn one way and redrawn the other a moment later: the "mini glitches". Menus and question boxes are now switched the moment they're made, before they're first drawn, and anything else is checked four times a second instead of once.

## 0.73.3

- **The session log names a plug-in that freezes while loading** (your Kontakt 8 log). Loading a plug-in's file, and giving a plug-in its saved settings, are now marked steps, so if the studio freezes in the middle of either, the freeze report says so under "Under way" ("Loading the instrument Kontakt 8 (...)", or "Giving Kontakt 8 its settings"), with how long it had been at it. Before, they were plain notes and the report said "nothing marked".
  - This doesn't fix the freeze itself: your log shows it stopped inside Kontakt's own start-up, waiting for something else. It makes the next report say exactly which step it was in, which tells us whether it's the loading or the settings.
  - The log now writes each load as "Starting: ..." and "done: ... (n ms)", so you can also see how long every plug-in takes to load.

## 0.73.2

- **OUT holds the loudest peak since you last clicked it** (you asked), as a mixer's max readout does. It only ever goes up; **click OUT** to start again (it reads -INF until the next sound). It turns red over 0 dB, so a clip anywhere in a pass stays on screen until you click it away. The screen now reads **DB MAX**, and its tooltip says so.
  - It's still read 30 times a second (no peak is missed), and it's redrawn only when a louder peak comes, so it's the lightest it's been on the CPU.

## 0.73.1

- **OUT is one number now** (you asked): the two L/R bars are gone; the screen shows the output's peak in dB, large, as CPU shows its percent (red over 0 dB, -INF in silence).
- **It flickers less** (you: it moved more than it needs to). Before, the number was worked out 30 times a second and showed the peak held for 1.5 seconds, then fell with the meter, changing every 30th of a second as it fell. Now the output's peaks are still read 30 times a second (so no peak is missed), but the number is worked out only about **four times a second**, and it's the **loudest peak of the last second** (left and right together). So a hit holds for about a second, and the number steps rather than slides.
  - It also redraws its screen at most four times a second (before: up to 30), so it's lighter on the CPU than 0.73.0's.

## 0.73.0

- **TAP, M and S on the header's top row** (you asked), right of the quantize box:
  - **TAP** taps the tempo as before; right-click it for the tap modes.
  - **M** and **S** turn every mute and every solo off at once (they were in the track list's header). Each lights while something is muted or soloed.
- **The output meter is an LCD now** (you asked), the same size as the CPU screen and right beside it, so there are two screens either side of POSITION and TIME. It reads **OUT**, the held peak in dB (red over 0 dB), and a bar each for L and R.
  - **CPU:** it costs less than the old meter, not more. It's only redrawn when the level it shows changes (the old meters were two components redrawn on their own), and it reads the same peaks the old meter did.
- **Tracks are numbered** (you asked): 1 at the top, counting down. The number belongs to the place, not the track: move the third track to the seventh place and it reads 7. Folder tracks and FX/group channels count as places too. Folded-away and hidden tracks aren't numbered (they aren't in the list).
- **Double-click a track's number and type another to move it there** (you asked). Type 5 on track 97: it goes to place 5, and the tracks from 5 to 96 move down one. Moving down works the same way. A folder takes its tracks with it. Undo puts it back.
- **The track's colour in the track list** (you asked, as the other DAW's): in the colour menu (the colour key in the track list's header, or the track menu's Colour), **COLOUR IN THE TRACK LIST** and a bar from **1 % to 100 %**. It's per track: only the tracks the menu was opened for (the selected ones) change. Off, the row stays as it was: dark, with the colour down the left edge. Saved with the song.

## 0.72.0

- **AUTO-SAVE** (you asked), on **HUB SETTINGS** under HUMANIZE:
  - **How often:** OFF, or every 1, 2, 5, 10, 15 or 30 minutes (every 5 to begin with).
  - **How many kept:** the newest 3, 5, 10, 20 or 50 copies of each song (10 to begin with); older ones are deleted.
  - **SHOW BACKUPS** opens the folder the current song's backups go into.
  - **Backups are copies:** your song's own file changes only when you SAVE. They go into a **Backups** folder beside the song (Documents/Paragon PR7-S/Backups for a song not saved yet), named with the song and the date and time ("Riff backup 2026-11-07 14-05-00").
  - A copy is made only while the song has unsaved changes, never while recording or rendering, and not again when nothing changed since the last one.
  - **To go back to one:** OPEN it (from the Hub's CHOOSE FILE... or the studio's OPEN), then SAVE AS. A backup remembers where the song's recordings are, so it opens with them; SAVE AS copies them beside the new song.
- **An X on every automation lane** (you couldn't find how to delete one): in the track list, beside the lane's M. It removes that lane and its points only; Undo puts it back. (It was already in the lane's menu, as Remove Parameter: click the lane's name, or right-click the lane.)

## 0.71.1

- **Clicking the info line's VALUE (or START) opens it for typing now** (you: 50 clicks, nothing). The info line refreshes ten times a second; each time it rebuilt its fields but, when their text hadn't changed, didn't give them their places on screen again, so a click found no field there (a right-click doesn't look for one: that's why HIDE worked). They're placed on every refresh now. A test now does exactly what you did (the line refreshes, then a click on VALUE) and failed before the fix.
- **Bebas Neue everywhere** (you: unless lowercase is needed). The rule is now built in: any text without a font of its own is Bebas, so JUCE's own boxes are too (SETTINGS' DEVICE / SAMPLE RATE..., the EQ window's value boxes and its scale, text boxes, tooltips), along with every page that still used Inter (the EQ window, the chord pads' key list and suggestions, IDEAS' cards, the MediaBay and Media rack, the composer, the progressions, LEARN A DRUMMER).
  - **Kept in Inter because small letters matter:** chord names and Roman numerals (Cm7 is minor, CM7 major; ii and II are different chords), and a secondary dominant's reason, which names its numeral. The LED screens' figures stay as they were.
  - **Keys are spelled out** in the key list and scale names ("B-FLAT MAJOR"): Bebas has no small letters, so "Bb" would read "BB", and neither font has a ♭ sign.
  - Two suggestion reasons are now in words ("the natural minor's minor five: a softer pull than the major five"; "deceptive: the five goes to the minor six instead of home") so they read right in capitals.

## 0.71.0

- **The info line opens for typing with one click** (you asked: double-click VALUE to type). A click (or a double-click) on VALUE or START opens it as a clear box, white on black with an orange edge; type, Enter. This worked on the test machine with real mouse clicks, even after clicking a point first, so we couldn't see why it didn't for you on Windows. The box now also takes the keyboard back if something steals it just as it opens, which is our best guess at what happened. Tell us if it still doesn't open.
- **Mixer faders move in half-dB steps when dragged** (you asked). Typed values (double-click the fader) take any value, and automation isn't rounded.
- **The cycle strip's red / pink / orange gradient in place of the plain orange** (you asked) on the faders (orange at the foot, pink at the top), the pan knobs, every value bar (the EQ window's GAIN, FREQ, Q, OUTPUT; the Inspector's VOL and PAN...), the lit lights (MULTI-CORE AUDIO, the channel tick boxes) and the item under the mouse in every drop-down menu.
- **Drop-down menus in the studio's look:** the dark panel with the question boxes' red edge, and the item under the mouse lit in the gradient. We checked every menu in PR7-S goes through this look. **The menu in your PR7-D picture is PR7-D's own** (a plug-in draws its own menus inside its window): it needs the same change in PR7-D.
- **EQ presets in the Inspector** (you asked): EQUALIZERS has **BYPASS | PRESETS | EDIT**. PRESETS (also in the EQ window and on the section's title, right-click) now has **Starting Points**, our 20 common moves by source (lead vocal, backing vocals, scream, telephone voice, kick, snare, toms, overheads, drum bus, bass, rhythm and lead guitar, acoustic, piano, pads, master, a low cut), as well as your own saved presets. They're starting points: adjust by ear.
- **The EQ curve shows the ordinary pointer** (you asked), not a cross-hair; the frequency, note and level readout stays at the top right.
- **What a song opened without can be removed** (you asked). The "Some instruments, effects or recordings are missing" box now has **REMOVE THEM** and **KEEP THEM**. REMOVE THEM empties the missing effects' slots, deletes the clips whose recording is missing, and gives a track whose instrument is missing the studio's synth (its MIDI parts stay). KEEP THEM leaves the song as it was, for when they're installed. Undo puts the clips back (plug-in changes aren't undo steps anywhere in the studio).
- **The mixer, MIDI editor and chord pads open docked at the height you showed:** the ruler, the master's row and five full tracks above them (at your vertical zoom). The heights dragged before are reset to this once; drag the line to change it again.
- **SETTINGS and KEYS in the Hub's look** (you asked), as PLUGINS: the pearl header with the mark, and the page in the Hub's red-edged panel.

## 0.70.0

- **Solo works by routing** (you asked). Solo a track and you hear only that track, everything routed into it, and the channels it goes on through to the master. Solo your vocal group and you hear only the vocals routed into it: no other vocals, no instruments. Groups into groups work too: solo a bus and every group and track feeding it plays.
  - A soloed track still feeds its own group and the FX channels it sends to.
  - Soloing an FX channel (a reverb) keeps the tracks that send into it playing, or the reverb would have nothing to play. That's our choice; the other DAW's manual doesn't say.
  - Tracks routed into a soloed group lose their sends to FX channels outside the group (the reverb isn't on the group's path), so a soloed group plays dry unless the group itself sends to the reverb.
- **Top and Bottom** (the other DAW's Navigate > Top / Bottom): select the first or last track in the track list and scroll to it. They're in KEYS under NAVIGATE, with no key yet: the other DAW uses Home and End, but Home is your Go to Start, so set your own (End is free).
- **The mixer and the track list follow each other:** click a channel in the mixer and the track list (and arrangement) scrolls to that track and highlights it. Pick a track in the track list (or with Up/Down, Top/Bottom, or a new track) and the mixer scrolls to its channel.
- **The composer's lead lane** has **Solo Style** at the bottom of its style menu (the same setting as IDEAS' SOLO box). Choosing one switches the lane to the solo so you hear it.

## 0.69.1

- **The SOLO box is where you can see it** (you couldn't find it). It's now on the right of the **LEAD** column's title, on IDEAS' guitar tab. In 0.66.0 to 0.69.0 it sat in the row of tabs, and an IDEAS window narrower than 1600 (yours was about 1360) squeezed it to nothing. A test now checks it's visible, readable and uncovered at widths from 1000 to 1600.
- The IDEAS window opens 1360 wide again.

## 0.69.0

- **Solo styles, round four, the last of your list** (the names are ours). Four more in SOLO: on IDEAS' guitar tab (and the composer's lead lane), sixteen in all plus BY STYLE:
  - **GYPSY SHRED:** melody first, phrases landing on the chords' thirds, gypsy-jazz minor colour (natural minor's 2 and b6, harmonic minor's raised 7th), the higher phrases harmonised a third above, picked sweeps of each chord's arpeggio in triplets, octave bends and a whammy dip. No legato (the player calls it his weak spot).
  - **TENSION & RELEASE:** note choice over speed. High, clean phrases, each one's last note approached from a dissonant half step above, clean picked runs held back for later.
  - **TORTURED BENDS:** short and singable, a scene change in the song. Slow bends held, some left a quarter tone short so they rub against the chord, wide dark vibrato, a phrase harmonised a third above, one quick burst.
  - **GRUNGE MELODY:** sparse and simple. The opening tune played again through the solo (an octave up in the second half), the way a vocal melody comes back; a chromatic passing note now and then; vibrato only on the last note; no whammy at all. One take in four (MORE IDEAS) is a noisy one, with a burst of notes thrown around the scale.
- **The research** (`docs/solo-styles`): two of these players are well covered in their own words; the other two less so (interviews only, or writers and bandmates), and their sheets say so. As before, note counts, bend sizes and vibrato are mostly our estimates: tune by ear.
- **What a MIDI part can't do:** the wah, feedback, noise and amp sounds these players use. The solos give the notes, bends and vibrato; the tone is yours.

## 0.68.0

- **Solo styles, round three** (you asked; the names are ours). Four more in SOLO: on IDEAS' guitar tab (and the composer's lead lane):
  - **GLAM FLASH:** sustained notes and long bends held with vibrato, lyrical double stops in thirds, melodic answers, and the one fast picked run saved for the very end.
  - **SLEAZE BLUES:** a bluesman's melody you could hum. Two-bar phrases and their answers, a bend held on most bars, room left for a singer, one whammy dip (down a semitone and back, "like a voice"), a quick run near the end and a long held note to finish.
  - **TOP HAT MELODY:** melody first. Slow, loose bends and held notes laid back a little behind the beat, a motif played again higher, then a wilder second half of four-note runs climbing the scale. Major pentatonic over major chords.
  - **PURPLE SCREAM:** restrained, then soaring. The blue notes (b3, b7) over major chords, a motif coming back higher each time, bends that grow (a half step, then a whole step, then a step and a half), rising flurries, one outburst outside the key at the peak, and a screaming high note to end.
- **The research was thinner this round** (the sheets in `docs/solo-styles` say so at the top): one player's habits come mostly from a magazine feature and lesson descriptions, and another rarely spoke about guitar, so bandmates and writers fill in. These four lean more on our own estimates than the earlier eight: tune by ear.

## 0.67.0

- **Solo styles, round two** (you asked; the names are ours). Four more in SOLO: on IDEAS' guitar tab (and the composer's lead lane):
  - **SCREAM & DIVE:** aggressive groove-metal lead. The blues scale with the major 3rd and 6th, slow half-step bends from below, a lick shifted up a fret every beat (outside the scale as it climbs), a harmonic screamed up a minor third with the bar, and a dive bomb to end.
  - **THRASH FIRE:** comes in on an upbeat with a vocal-like pentatonic melody, then a picked triplet lick three beats long, repeated so it starts somewhere new in each bar. Wide vibrato, and it ends high.
  - **PINCH SQUEAL:** a pentatonic melody first, then picked six-note runs down the boxes (each group a step lower, drifting against the beat), pinch-harmonic squeals shaken wide in the gaps (one every two bars at most), very wide vibrato on phrase ends. Major pentatonic over major chords.
  - **PROG PRECISION:** natural minor (its 2 and b6 heard), singing in-tune bends, then picked six-note scale sequences climbing two steps at a time and seventh-chord arpeggios up and back down, building to a chromatic climb at the climax.
- **The research** is in `docs/solo-styles` (a sheet per player, 16-21 sources each, several from the players' own magazine columns). Techniques only, never their solos. As before, note counts, bend sizes and vibrato speeds are mostly our estimates: tune by ear.
- **Every style's fast passages now come later** in a short solo (they're placed counting back from the end), so even an 8-bar solo builds.
- **Dives and screams** need the bend range set as for 0.66.0: Shreddage's Pitch Bend Range and the INSTRUMENTS profile's BEND RANGE the same, 12 or more.

## 0.66.0

- **Solo styles, round one** (you asked: solos in the manner of players you love). On IDEAS' guitar tab, **SOLO:** chooses how the whole solo (the last lead card, and BUILD SECTION > SOLO) is written:
  - **BY STYLE:** as in 0.65.0, made from your STYLE's six leads.
  - **SOARING BENDS:** slow and spacious. A singing motif that keeps coming back, long notes bent slowly into their pitch, restrained vibrato, climbing to big bends and one short fast run near the end.
  - **ROCK 'N' ROLL SWAGGER:** loose, swung bluesy rock. Short call-and-response phrases, the major 6th and both thirds, 6th double stops, repeated licks midway, a tremolo-picked accent.
  - **TAP & DIVE:** melodic phrases traded with tapped arpeggios that follow the chords, legato runs, a harmonic now and then, big bends, ending on a pinch harmonic and a whammy dive.
  - **BLUES HAMMER:** major and minor mixed, flat thirds curled sharp, a six-note lick repeated so it lands somewhere new in each bar, big over-bends near the climax.
- **How a solo is built** (the same for every style, as players build one): a short motif is stated, answered (the same rhythm, a new ending), stated higher, then developed. The style's signature passage comes in the later phrases. Notes get busier and higher through the solo, chord tones sit on the downbeats and phrase ends, and the last note is the last chord's root, held.
- **The names are ours.** The research behind each style is in the repository (`docs/solo-styles`): a technique sheet per player, from guitar lessons and interviews. No player's solo is copied; only habits (scales, phrasing, bends, vibrato, techniques). Note counts and some details are our estimates, marked as such in the sheets: tune by ear.
- **Bends by size:** a bend can now be a half step, a whole step, or 1.5 to 2.5 steps. It's written in proportion to your INSTRUMENTS profile's BEND RANGE. A bend bigger than the range is written higher and bent only as far as the range reaches, so it still lands on its note.
- **Dive bombs:** the whammy dive is pitch bend down an octave, so it needs a big range. Set **Shreddage's Pitch Bend Range and the profile's BEND RANGE to the same number, 12 or more**. With the default 2, the dive only drops a whole step.
- **Shreddage's technique keys:** Tapping (A-1), Tremolo (F#-1) and Harmonics (G#-1) are pressed before the notes that use them, then Sustain (C-1) again. Staccato (D-1), Choke (G-1) and FX (A#-1) are listed too. **To get them, add Jupiter or Rogue again from + NEW in INSTRUMENTS** (a profile you already have keeps its old keys). Each key's USE menu has the new uses: Tapping, Tremolo, Harmonics.
- **Vibrato depth** now varies by style (some styles hold back on high notes).
- **The composer:** the LEAD lane's Solo style follows SOLO.
- The IDEAS window is wider (1600) to fit the new box.

## 0.65.0

- **A SOLO section for guitars** (you asked). SOLO is now a song section next to INTRO, VERSE, CHORUS, BRIDGE, BREAKDOWN and ENDING.
- **BUILD SECTION > SOLO** writes:
  - **Lead Guitar: a whole solo.** It's made from your STYLE's own six leads, ordered from the calmest to the busiest, a lead every two bars. So it starts melodic and climbs to the style's fastest playing at the end:
    - GROOVE and NU-METAL: octave melodies, sirens and pinch pings.
    - THRASH: tremolo and chromatic runs.
    - SHRED: sweeps, legato and tapping.
    - ROCK: pentatonic and blues.
  - **Bends and vibrato:** each two-bar phrase's longest note is bent up a whole step into its note, other long notes get vibrato, and the last note rings to the end with vibrato. On a track these play as pitch bend and the mod wheel, as in 0.64.0.
  - **Guitar: your riff, thinned out under the solo**, so the lead has room.
  - **Drums: a SOLO beat**, driven on the ride. A learned drummer plays the section you marked SOLO on LEARN A DRUMMER, else their chorus.
  - **Bass:** locked to the kick, as in the other sections.
- **NEXT suggests a solo** after the second chorus or after a bridge, and after the solo, the chorus again, a breakdown or the ending. One solo per song.
- **The solo is also the seventh lead card** on IDEAS' guitar tab: HEAR it, or USE IT anywhere.
- **The composer:** the LEAD lane's style menu has **Solo**, and the DRUMS lane has the **SOLO** beat.
- **LEARN A DRUMMER** can now mark a section of a song as SOLO.

## 0.64.0

- **A new guitar STYLE: GROOVE** (you asked, after Machine Head's "Ten Ton Hammer" and Kittie's "Brackish"). Palm-muted chugs on the low string, answered by a high, dissonant two-note **stab** two octaves up. Six riffs, all ours, written in the spirit of those songs rather than copied:
  - **Tritone stab:** a ringing tritone with vibrato, then four chugs (the Ten Ton Hammer idea). On your 7-string in A: A2 + D#3 over the low A.
  - **Bent stab:** a chug, then a whole step (the flat 7th and the octave) bent up a whole step, the phrase ending on a ringing unison note (the Brackish idea). In A: G2 + A2 bent up to A2 + B2, then B2.
  - **Backbeat stabs** (on beats two and four, with the snare), **Off-beat stabs**, **Stab gallop**, **Half-time stabs** (the breakdown).
  - The stab sits over the riff's low note (the key's note on the lowest string), so it follows the key you're in.
- **Bends and vibrato are written into the part** when a riff goes onto a track (USE IT, BUILD SECTION, the composer, dragging a lane out as MIDI):
  - **A bend** is pitch bend: straight at the attack, up a whole step over the first half of the note (an 8th at most), back to none as the note ends, before the next chug. It uses the BEND RANGE in the guitar's INSTRUMENTS profile (2 for Jupiter and Rogue, Shreddage's default: so the bend goes all the way up), else 2.
  - **Vibrato** is the mod wheel (CC 1), Shreddage's vibrato controller: none for the first third of the note, rising after, back to 0 as it ends.
  - A pitch bend bends the whole channel. The riffs never start a chug while a stab is bent, so only the stab bends.
- **RIFF SETTINGS and the composer's ROLL leave the stabs alone:** PALM MUTES never mute them, BUSYNESS never drops them, and LOW STRING never folds them down.
- **The rest of GROOVE** borrows from NU-METAL: its leads (octave melodies, sirens, pinch pings), drum beats, beat generator rules and fills. FROM MY LIBRARY looks for grooves named groove, Pantera, sludge, nu-metal or bounce.
- **Not yet:**
  - IDEAS' HEAR previews play the notes without the bend or vibrato. The part on a track, and the composer's HEAR, play them.
  - A unison is written as one note: two of the same note on one channel would cut each other off.

## 0.63.1

- **Nothing faster or shorter than a 16th on your libraries** (you asked: for Shreddage and Djinn Bass the shortest a note should be is a 16th, and 16th chugs should be rare). Each INSTRUMENTS profile now has two settings:
  - **SHORTEST NOTE** (any, 1/32, 1/16, 1/8; 1/16 for Djinn, Jupiter and Rogue):
    - A hit starting less than that after the one before is left out. A hit is a note, or notes played together.
    - Every note is at least that long, unless the next hit or the end of the part comes first.
    - A few milliseconds early still counts (HUMANIZE moves notes slightly), so a humanized 16th isn't dropped.
  - **16TH CHUGS IN A ROW** (any, 1-4; 2 for Jupiter and Rogue): palm-muted hits (velocity 1-59) a 16th apart may come at most that many in a row. Later ones in the run are left out until a longer gap or an open note breaks it.
    - So a gallop (an 8th then two 16ths) and a pair of 16ths still play.
    - Machine-gun runs of 16th chugs get thinned to pairs.
    - The 32nd- and 16th-triplet bursts in the metal styles' fills are mostly left out on these guitars.
- **Where:** the composer's BASS, GUITAR and LEAD lanes, and IDEAS' bass and guitar tabs, whenever the lane's INSTRUMENTS profile is used. The bass gets the shortest note only; it has no chug limit.
- **Your saved profiles:** Djinn Bass 2 from 0.62.0 picks up 1/16 by itself. Guitars added before this version pick up 1/16 and two chugs.
- **Also in this release (0.63.0):** power chords played by Shreddage's power chord keyswitch (C#-1), single notes back on Sustain (C-1).

## 0.63.0

- **Power chords played by Shreddage's power chord articulation** (you asked: its recorded power chords sound better than three notes on Sustain). For a guitar with an INSTRUMENTS profile (your Jupiter and Rogue):
  - **Each power chord is written as its root alone**, after your Power Chords key (C#-1), so Shreddage plays its own power chord sample. A power chord here means notes starting together: a root and its fifth, with octaves of either.
  - **Single notes and other chords go back to Sustain (C-1).** The keys stay on until changed, so the studio adds a key only where the riff switches between power chords and single notes, plus one before the first note so the guitar starts in the right mode.
  - **A key sits on the same beat as its note.** The manual says Shreddage takes keys first, so nothing is nudged.
- **Velocities carry over:** the root keeps the loudest velocity of the chord it replaces. You told me C#-1 has the same velocity layers as C-1, so palm-muted chugs stay palm-muted power chords (1-59) and open ones stay open (60-119).
- **Left as written:** octave chords, the tritone dyads, the higher chord shapes and strummed shapes. They aren't power chords (a strum's notes don't start together), so they stay on Sustain as full notes.
- **Where:** the composer's GUITAR and LEAD lanes, and IDEAS' guitar tab (rhythm and lead), whenever the INSTRUMENTS profile used for that lane has keys marked **Power chords** and **Single notes**. The keys are written onto the track and into dragged-out MIDI files.
- **INSTRUMENTS page:** a keyswitch can now be marked "Power chords (a root alone)" or "Single notes".
  - Jupiter and Rogue from + NEW come marked.
  - **If you added them before this version**, add them again (or mark C#-1 and C-1 yourself), or no keys will be written.
- **Worth knowing:**
  - Shreddage's power chords are root, fifth and octave, so they'll sound a little bigger than the root-and-fifth chords written before.
  - IDEAS' HEAR plays its preview through the selected track's instrument. On a track that isn't Shreddage, the two keys (C-1, C#-1) sound as very low notes.

## 0.62.2

- **Shreddage Jupiter and Rogue set up from the Jupiter manual and your map.** The presets on + NEW now have:
  - **Your articulations:** Sustain on C-1 (palm mute 1-59, sustain 60-119, rakes 120-126, pinch harmonics 127) and Power Chords on **C#-1**. 0.62.1 had Power Chords on C-2: that was a mix-up.
  - **The manual's force-string keys** (its Behavioral Keyswitches, page 34): C-2 forces the low A string, and each key up forces the next string, to F#-2 for the high E. G-2 turns forcing off.
  - **Pitch bend range 2**, the manual's default.
- **ONLY STRING on the guitar lane now drives Shreddage's string:** the string's force key is held from the part's start. Then **G-2 is pressed just after the part's last note starts**. Shreddage's force keys latch (stay on until turned off), so without G-2 the guitar would stay stuck on that string for everything played after the part.
- **A keyswitch can now be marked "Turns forcing off"** on the INSTRUMENTS page, for any library that has such a key.
- **Already in your profile list?** If you added Jupiter or Rogue with 0.62.1, delete it and add it again from + NEW to get these keys.
- **Not checked:** Rogue's map is assumed to be the same as Jupiter's (the same Shreddage 3.5 engine); the manual sent was Jupiter's. If Rogue differs, change its keys on the INSTRUMENTS page, or tell me.

## 0.62.1

- **Shreddage Jupiter and Rogue in INSTRUMENTS** (as you gave them). Each is one click on **+ NEW** in the Hub's INSTRUMENTS tab, set up as follows:
  - **Tuning:** 7-string drop A, A0 E1 A1 D2 G2 B2 E3.
  - **Frets:** 24, so either guitar is written from A0 to E5.
  - **Velocity layers:** 1-59 palm mute, 60-119 sustain, 120-126 rakes, 127 pinch harmonics. They start from your VELOCITIES values, so any by-ear changes you made there come along.
  - **Keyswitches:** Sustain on C-1 and Power Chord Sustain on C-2. Both sit below the lowest string, so the composer never writes a note on them.
- **Which guitar plays which lane:** mark one for the composer's GUITAR lane and the other (or the same one) for the LEAD lane. Each lane then uses that guitar's range and velocity layers.
- **Not yet:**
  - Neither guitar has force-string keys, so ONLY STRING on the guitar lane moves the notes onto that string without a keyswitch.
  - The two articulation keyswitches are kept, but nothing switches them yet. A part written for Sustain plays as written, as long as Shreddage is on Sustain.

## 0.62.0

- **INSTRUMENTS in the Hub** (you asked: rules for each instrument you use). A third tab beside PROJECTS and HUB SETTINGS, with a profile per sample library. Each profile holds:
  - **name** and kind (bass or guitar);
  - **strings**, low to high, typed as notes;
  - **frets**;
  - **lowest and highest note** it may play (empty: from the lowest string to the top string's last fret);
  - **bend range**;
  - **keyswitches**: each a name, its note, and whether it's an articulation or forces a string;
  - for guitars, **velocity layers**;
  - which composer lane it's **used for** (BASS, GUITAR or LEAD lane; each lane uses one).
- **Djinn Bass 2 is built in**, set from your screenshot: your tuning A0 D1 A1 D2 G2, 24 frets, bend range 4, and its keyswitch map. The articulations Djinn leaves out (shown grey there) aren't listed. Its five Force String keys force strings 1 to 5. It's used for the composer's BASS lane from the start, so the bass is written only from A0 to G4 and never lands on a keyswitch key.
- **Note names:** Djinn names notes as the studio does (key 0 is C-2, middle C is C3), so your A0 is the same note in both: MIDI note 33.
- **The composer's string menu** (the BASS and GUITAR lanes; it was LOW STRING) has three choices:
  - **Any string.**
  - **Low string:** as much as it can.
  - **String 1 to 5 only:** the whole part on that string, one note at a time; chords keep their lowest note. With an INSTRUMENTS profile, that string's keyswitch is held from the part's start to its end. It's written onto the track and into dragged-out MIDI files, so Djinn plays the string you chose whether its keyswitches latch or only last while held. The lane says which keyswitch it holds.
- **The bass tunings now show their notes** (e.g. "4-string standard (E0 A0 D1 G1)"), so it's clear they sit an octave under where Djinn puts its strings. When an INSTRUMENTS profile is used for a lane, its tuning and range win.
- **Not yet:**
  - The other keyswitches (slap, pop, palm mute...) are kept but no rule uses them yet.
  - IDEAS doesn't use the profiles yet; only the composer does.
  - Next: profiles for your Shreddage Jupiter and Rogue, as you asked.
- **Worth checking by ear:** play an A0 into Djinn from the MIDI editor. It should sound your open low string. If it sounds an octave off, change the strings on the INSTRUMENTS page.

## 0.61.0

- **The composer's ROLL makes a new take and keeps the approach** (you asked). On BASS with Root and fifth chosen, ROLL now plays another Root and fifth part over the same chords: another rhythm, other notes between the roots, other lead-ins into the next chord. The approach only changes when you choose it in the menu beside ROLL. GENERATE does the same for every unlocked lane, and both keep the PROGRESSION too (choose another in its menu).
  - **Why the bass and the chords were rebuilt:** IDEAS' bass and piano parts had only one to six written versions of each approach, so rolling kept landing on the same riffs. In the composer they're now made from rules per approach (where its notes may fall in a bar, which notes it may use, how it gets to the next chord), and each roll draws a new part within them. Parts repeat like a player's would: a bar, the same bar or a small change of it, the bar again, and a fill leading into the next phrase. In our tests ten rolls of every approach gave at least seven different parts, and every chord's first bass note stays on its root.
  - **Guitar, lead, melody and drums:** melody, rock leads and drums already drew new parts per roll. Rhythm guitar now also changes a few hits per take (a root moved to its octave or fifth, or in the metal styles to the flat second or minor third, and an accent turned palm muted or open), at the same places in every bar so the riff still repeats. The other styles' leads start somewhere else in their line, higher or lower, and swap their two rhythms.
- **BUSY on every lane:** from sparse to busy, kept when you roll. 50% is the approach as it usually goes. On the bass and chords it sets how many notes each bar draws. On the guitar it's RIFF SETTINGS' busyness, on the melody its density and on the drums the generator's density (the kicks).
- **LOW STRING on the bass and guitar lanes:** played on the lowest string as much as it can be (from the open string to the 12th fret). On the bass the roots go there and fifths go under the root where they fit. Only the Octaves approach's high notes leave the low string, because they are the approach. The key's menu also holds the tuning. **The bass now has a tuning of its own:** 4-string standard, 5-string standard, 4-string drop D, 4-string drop C, 5-string drop A or 6-string. It sets the bass's range (the lowest string to two octaves over it), so nothing is written below your bass's lowest note.
- **Not yet (0.62.0, as planned):** the Hub's INSTRUMENTS profiles (each instrument's range, tuning, velocity layers and keyswitches), and a riff played on one chosen string through keyswitches. Those wait for Djinn Bass 2's keyswitch list.

## 0.60.0

- **Routing with no limits but loops, as the other DAW's** (you asked: any track to any track, never itself). Any track that makes sound (audio, instrument, group channel, FX channel, a folder with its group channel) can now have its output go to the master, **any group channel, or any FX channel**. Groups into FX channels, FX channels into groups, and FX channels into other FX channels all work.
  - **FX channels have an OUT and sends of their own now** (in the mixer, the Inspector and their right-click menu), so an FX channel can send to another FX channel too.
  - **The one rule left:** nothing may lead back into itself, by its output or by a send. The menus leave out (or grey, marked "would loop back") a destination that would make a loop. A song with a loop in it opens with the loop broken.
  - **Order:** the mixer works out the order the channels are mixed in whenever routing changes, so every channel is mixed after everything feeding it, whatever order the tracks sit in, on one core or several.
  - **What the other DAW doesn't do either:** an audio or instrument track isn't an output destination there (its output goes to busses, groups or FX channels; a group can feed an audio track's *input* for recording a submix). That's left out here too; say if you want it.
- **NEW froze the studio (your log): a switch to test the likely cause.** The log shows the screen's thread waiting inside the graphics card's driver (NVIDIA's DirectX driver) just after the new song was set up: not in the studio's own steps, which had all finished. Drawing the whole studio at your three screens' width right after NEW takes 30 ms here and nothing in it is drawn oversized, so it couldn't be reproduced without your graphics card. New in SETTINGS: **DRAW WITHOUT THE GRAPHICS CARD**, which draws every studio window with the processor instead. If NEW stops freezing with it on, the driver is to blame (updating the NVIDIA driver may then fix it with the switch off again); if it still freezes, the log will say where now.

## 0.59.0

- **Groups into groups** (you asked: "John verse vox" and "John chorus vox" both into a "John vox" group, and that one into the master). A group channel now has an OUTPUT of its own: in the mixer (OUT on its strip), in the Inspector, and in its right-click menu. Choose the master or any other group, as deep as you like (verse vox into John vox into All vox).
  - **Loops are refused:** a group can't go to itself, or to a group that leads back to it. Those choices aren't offered, and a song saved with a loop opens with it broken (that group back to the master).
  - **Mixing order:** groups are mixed in the right order whatever order they sit in: a group is mixed only once everything feeding it is in, on one core or several.
  - **Removing a group** sends what went into it back to the master, as before.
  - FX channels still go to the master only.
- **A composer lane dragged out as a MIDI file:** press on a lane's notes and drag (a click still plays and stops it). Drop it on a track in the arrangement, on the desktop, into another program, or onto a plug-in's window. The file is the lane's notes from bar 1, with the song's tempo there. The drums are on channel 10 (General MIDI's drum channel); the other lanes on their track's channel. The file is named "Composer bass - Walking.mid" and so on.

## 0.58.0

- **THE COMPOSER, a new page with all the layers stacked** (you asked: one page, a lock and a re-roll on each layer, one GENERATE button). Open it from IDEAS (COMPOSER, top right), from the chord pads (COMPOSER, second row), or give the "Composer" command a key in KEYS.
  - **Six lanes over the same bars:** CHORDS, MELODY, BASS, GUITAR, LEAD and DRUMS, each drawn as a little piano roll under the chord names.
  - **Each lane has ON** (heard and used), **LOCK** (kept through GENERATE), **ROLL** (another style and other choices for that lane alone), its **style** (a menu of its six: the same ideas as IDEAS' tabs) and its **TRACK**.
  - **GENERATE** rolls every unlocked lane at once. ROLL on CHORDS picks another progression from the library too.
  - **The chords** come from our progression library, chosen by **KEY, GENRE and MOOD**, repeated to **LENGTH** (4, 8 or 16 bars); pick one by name with PROGRESSION. Or use **CHORD TRACK** to write the layers under the chord track's chords.
  - **STYLE** (rock, thrash, nu-metal, metalcore, shred) drives the guitar, lead and drums. The bass's seventh style plays the roots on every kick of the drums lane, so the two lock together. IDEAS' settings (riff, drum, melody, humanize, velocities, tuning, drummer) all apply.
  - **A locked lane** keeps its style and choices. With the chords locked as well, its notes stay exactly the same; when the chords change, it plays the same idea over the new chords (notes that no longer fit can't be kept).
  - **HEAR** plays every lane that's on, together and looped, **through your song's own tracks**, so the bass sounds on your bass instrument and the drums on your drums. Those tracks play alone, from the playhead's bar, and **the song itself isn't changed** while you listen. Rolling, locking or switching lanes while it plays carries on from where it is. STOP, Space, or any change to the song ends it, and the playhead goes back to where it was.
  - **Which track each lane uses:** the one you choose in its TRACK menu; else a track named for it (Bass, Drums, Guitar, Lead Guitar, Piano, Melody); else, while you listen, the selected track. The drums are only heard on a track of their own (on a piano they'd be noise), and the TRACK menu can make that track for you.
  - **USE ALL** writes the lanes that are on onto their tracks at the playhead's bar (one undo step), and the library's chords onto the chord track (+ CHORD TRACK). USE ALL's menu writes one lane alone.
  - **Our own page and rules:** the layers are the ideas IDEAS already makes. Not yet: dragging a lane out as a MIDI file, and sounds of its own (it plays your tracks' instruments).

## 0.57.6

- **The Audio Alignment panel works the way you asked:** two lanes, REFERENCE on top and TARGET under it, each with its own **+** and CLEAR at its left. Select an audio event in the arrangement and click **+** beside REFERENCE; select the events to line up and click **+** beside TARGET; then ALIGN AUDIO. An empty lane says what to do. Each lane's header names what it holds (with several targets, a box under TARGET picks the one shown). The SELECTION row across the top is gone: the lanes' keys do its job.

## 0.57.5

**The spike report names each plug-in's own time** (you asked, after your 0.57.3 log showed the Bass track, Kontakt 8 with PR7-B, as the slow one).
- Each slow track in a SPIKE line now lists every plug-in on it with its own time in that block and its usual time, slowest first. For example: `"Bass" 42.9 ms (usually 16.1 ms) [Kontakt 8 30.1 ms (usually 11.0 ms), Paragon PR7-B 12.4 ms (usually 4.9 ms)]` (made-up numbers to show the shape).
- So we'll see whether it's Kontakt or PR7-B that jumps. If PR7-B is a big part of it, that's our own plug-in, and I can speed it up in PR7-B.
- Timing each plug-in costs a few hundred nanoseconds per plug-in per block. Nothing else in the sound changes.

**Please** play the song until it clicks a few times (with your usual settings, so we compare like with like), close the studio, and send me the newest log from `%APPDATA%\Paragon PR7-S\Logs`.

## 0.57.4

**Question boxes now have the progress box's clean corners** (you saw squared-off ends at the corners of CREATE EMPTY and the other boxes).
- **What was wrong:** the box is drawn as a rounded rectangle, but Windows held it in a solid square window, so the square's corners showed outside the rounded edge. On top of that, the toolkit drew its own square drop shadow round the window.
- **The fix:** every question and naming box (CREATE EMPTY, Rename, Save as Template, tempo, markers, signatures, presets, drum names, MediaBay attributes, key-command macros, and the standard yes/no boxes) is now a see-through window with no square shadow, as the progress box has always been.
- **Not checked here:** this cloud machine doesn't draw see-through windows the way Windows does. The test confirms every box is now made see-through with the square shadow off, but please tell me how they look on your screen.

**About your clicks** (your log from 0.57.3, thank you): every click was a block that took 42–56 ms when it lasts 46 ms. There were no silent blocks from the studio and no late calls from your interface. In every spike:
- the Bass track (Kontakt 8 with PR7-B) took 40–55 ms, though it usually takes 13–20 ms;
- every other track was 2 to 3 times slower too, at the same moment.

When everything slows down together like that, the processor usually had less to give at that moment. Things to try: Windows' **High performance** power plan, and **Multiprocessing** off in Kontakt's Engine options. The first spikes also came within a second of opening a plug-in window. Next, the spike report will give each plug-in's own time, so we can see whether PR7-B or Kontakt is the heavy one.

## 0.57.3

**Finding your clicks** (you hear clicks, and PEAK and OVER jump, with the CPU meter at about 29% and a buffer of 2048). At 2048 samples each audio block lasts about 43 ms. When OVER lights, one block took longer than all 43 ms, while the average shows 29%. Something occasionally holds the audio up for tens of milliseconds, and the meter can't say what.

- **The spike report.** The session log now gets a line for every audio block that took 90% or more of its time. It also gets a line when a block played silence because the engine was busy taking a change in (that one never showed on the meter at all), and when the audio driver called later than it should. Each line gives:
  - how long the block took against its length;
  - the tracks' and the master's time, and how many helper cores were working;
  - the slowest tracks, with their plug-ins and how long each usually takes. For example: `SPIKE: a block took 17.1 ms of its 10.7 ms (160%); ... slowest: "Rhythm Left (D)" [Kontakt] 14.2 ms (usually 1.10 ms)`.
  - It tells apart a plug-in that suddenly takes far longer than usual, a block of silence from the studio itself, and a driver or Windows calling late (the computer, not the studio).
  - At most one line a second; the spikes in between are counted. Nothing is allocated or waited for on the audio thread to do this.
- **The POSITION and TIME screens are cheaper to redraw** (they redraw 30 times a second while playing). Each redraw blurred the screens' shadows again and asked the system's fonts for the width of the figures. Both are now made once and kept. **Measured: 5.8 ms to 3.0 ms per redraw.** I compared the transport before and after in all three finishes, at 100% and 150% display scaling: every pixel is the same.

**Please play the song until it clicks a few times, close the studio, and send me the newest log** from `%APPDATA%\Paragon PR7-S\Logs` (paste `%APPDATA%` into Explorer's address bar). The SPIKE lines say where the time went.

## 0.57.2

**Speed, round two: audio tracks and VariAudio.** All 424 tests pass, and the sound is unchanged.

- **Audio tracks keep their clips when only the mix changes.** Every change in the song, even a fader nudge, made the studio work out every audio track's clips again: which takes are heard, the auto crossfades, where each clip lands in samples. MIDI tracks stopped doing this in 0.34.2. Now an audio track remembers what its clips were made from (its clips, which lane is soloed, the auto fades, the tempo, and the sounds they play) and keeps them while all of that is the same.
  - **Measured:** on 24 audio tracks of 120 comped clips each, a fader move went from **6.8 ms to 0.12 ms**, and a clip edit from 6.6 ms to 0.5 ms.
  - A VariAudio or warp edit gives the clip a new sound, so its clips are made again.
- **VariAudio edits are checked more cheaply.** On every change in the song, each edited recording's VariAudio edits were written out as text (every number of every edited note) to check whether its edited sound was still current. Now that text is written only when the edits change.
  - **Measured:** a vocal with 60 edited notes: **0.27 ms to 0.004 ms** per change. The old cost grew with every edited note.
- **The MediaBay's search** keeps each file's searchable text (name, folder, tags...) between keystrokes, instead of building it for every file on every key you type. It's made again when the files, their tags or their ratings change. Not timed here; it matters most on a big library.

**Looked at and left as it was:** editing a chord while 8 tracks follow the chord track takes about 7 ms on a big test song. I tried two changes: answers worked out once and reused, and quicker searches through the chords. They cut the work counted by a profiler by a quarter, but not the time on the clock. Most of what's left is sorting the rebuilt notes. It's one click, and 7 ms is under a single screen frame, so I took those changes back out rather than keep extra code that didn't measurably help.

**Next:**
- the screen: the transport's screens and the meters drawn more cheaply;
- recordings loaded in the background when a song opens;
- VariAudio and warping rendered in the background.

## 0.57.1

**Speed, round one** (you asked to make the studio run more efficiently). Three reviewers went through everything added since the last speed pass (0.34.5): the audio, the screen, and the waits. I checked each finding against the code before changing anything, and all 421 tests still pass. The sound is unchanged: the audio changes give exactly the same samples.

**Audio and plug-ins**
- **Automated plug-in knobs are now set only when they move.** Before, every change in the song (even a fader nudge) made the studio send every automated knob to its plug-in again, though nothing had moved. Plug-ins such as Kontakt take a parameter event as a reason to do work, so this was extra load on every change.
- **Comped audio tracks are much cheaper to update.** Working out the auto crossfades looked at every other clip again for every clip. The cost grew with the cube of the number of clips, and it ran on every change, fader moves included. On a track of 100 comped or sliced clips that was tens of thousands of steps per change; now it is worked out once per track.
- **The channel EQ** works on left and right together: the same samples, quicker.

**The screen** (your window spans three monitors, so every full redraw is big)
- **While recording,** the screen used to redraw everything 30 times a second whether or not anything arrived. Now it redraws when notes come in, and otherwise five times a second (so a growing audio recording still shows).
- **The MIDI editor, the Inspector and the chord pads** no longer redraw at all on a fader, pan or send move. The arrangement and mixer already worked this way.
- **The arrangement's playhead** redraws only a thin strip each frame, but the grid, ruler ticks, bar numbers and markers were still worked out across the whole width every frame. Now only the strip is.
- **The info line** no longer re-sorts the selected parts ten times a second (with Ctrl+A on a big song, that was millions of checks a second while idle).

**Waits**
- **IDEAS** makes only the tab you're looking at (and what BUILD SECTION uses). It made every tab on each change, and read your library's groove files each time.
- **LEARN A DRUMMER** reads your folder in the background, counting the songs as it goes, so the window doesn't freeze on a big folder.
- **MediaBay ratings and tags** are saved once you stop clicking. Every star or tag rewrote the whole database file, which is megabytes for a big sample library.

**Measured here** (a test song of 32 tracks with 2,000 notes each, EQ on every channel, Follow Chord Track and automation):
- an engine update after a fader move: 0.2 ms;
- one audio block: 0.44 ms of 10.7 ms;
- IDEAS after a change: 0.3 ms (making every tab, as before: 1.3 ms);
- reading 40 drum songs: 38 ms.

These are on this cloud machine with stand-in instruments, not your plug-ins.

**Next (0.57.2):**
- audio tracks keeping their clips when only the mix changed;
- VariAudio and warping rendered in the background;
- recordings loaded in the background when a song opens;
- the MediaBay search;
- the transport's screens and the meters drawn more cheaply.

## 0.57.0

**Build a whole section** (you chose BUILD SECTION in IDEAS, and asked that it suggest what comes next as the chord suggestions do)
- **BUILD SECTION** (in IDEAS' header; also **Build a Section...** in the chord track's menu and the pads' PLAYER menu) writes a whole section onto tracks in one click, over the chords IDEAS is showing:
  - **DRUMS:** the beat for that section: your learned drummer's, or the style's rules.
  - **BASS:** locked to that beat's kick, on the chords' roots.
  - **GUITAR:** the riff you last played or used on the guitar tab, in your STYLE, tuning and RIFF SETTINGS.
  - **LEAD, PIANO:** the cards you last played or used on their tabs. **MELODY** too if you light it (off at first).
- **Each part goes onto its own track** (Drums, Bass, Guitar, Lead Guitar, Piano, Melody). The same tracks are used section after section, so the whole song lands on one band; a new Drums track gets the GM drum map.
- **Building the same chords again replaces what's there.** All the parts are one undo step.
- **NEXT: WHAT COULD FOLLOW.** Once a section is built, the panel suggests what comes next, scored, each with how it relates to what you've built:
  - after a verse: a **chorus** from the verse's riff opened up (fewer palm mutes, looser, a fill into it), or a chorus with a new riff for contrast;
  - after a chorus: back to the **verse** (its riff and settings exactly);
  - two choruses in: a **breakdown** (the same riff tightened into chugs, half time; metal styles) or a **bridge** (a new, looser riff);
  - after a bridge or breakdown: the **chorus** again, then an **ending**.
  - The drums keep the same family of grooves throughout.
- **One click on a suggestion builds it right after the last section.** It uses the chord track's chords there if you have some; otherwise it repeats these chords and writes them onto the chord track, so the song keeps its chords.
- What's been built is remembered while the song is open, and forgotten when another song is opened.

**What I can't check here:** how it sounds through your instruments. The order of sections and the riff changes are our own rules, not taken from a manual; tell me where they don't fit your songs.

## 0.56.0

**Learn a drummer** (you asked: beats trained on real drummers, from a folder of whole songs of drum MIDI with no section names)
- On IDEAS' DRUMS tab, **DRUMMER** (over the generated column) > **Learn a Drummer from My Songs...** opens **LEARN A DRUMMER**. **CHOOSE FOLDER...** reads every MIDI file in the folder and the folders under it.
- **Each song's sections are found from the drums alone:**
  - It looks for the places where the playing changes: where the kick and snare land, the cymbal (hats, ride, china...), how busy it is, half time.
  - It also looks at what drummers do at a change: a fill in the bar before, a crash on the first beat.
  - A fill and a crash every four bars inside a verse don't split it.
  - Sections that play alike are grouped, then named:
    - half time is a **breakdown** (a quiet one, a **bridge**);
    - a short first section is the **intro**, a short last one the **ending**;
    - of the groups played more than once, the bigger one is the **chorus**, the other the **verse**;
    - something played once later on is a **bridge**.
  - Any kit's notes are read by what they are (Toontrack's hat notes as hats, for example). If a file has other instruments, only its drum channel (10) is read.
- **It's a guess from the drums, so you check it.** Each song is a row of coloured blocks:
  - **Click a block:** change what it is, **Leave Out of Learning**, **Split Here** (at the bar you clicked), or **Join With the Next**.
  - **Drag a block's left edge** to move where it starts.
  - **Double-click** a block to hear it (through the selected track, so put a drum instrument there).
  - **The tick** on each row: learn from that song or not.
- **SAVE PROFILE** (after naming the drummer) learns, for each section:
  - the grooves they played most, exactly as played (notes, places, velocities);
  - their fills;
  - how likely a kick, snare or ghost note is on each sixteenth;
  - their cymbal, how often a phrase starts on a crash, and half time;
  - their feel: how far ahead of or behind the beat the kick, snare and cymbal sit.
- **DRUMMER > the name:** the six generated beats are now played as that drummer.
  - Each section uses one of their grooves, kept and repeated as a drummer does. The third bar of each phrase is another of their grooves, or a kick moved where they would put one.
  - Their fills, their crashes, their feel.
  - A section they never played takes the nearest one they did (the card says so).
  - **DRUM SETTINGS** still shape it; at 50% it's as learned.
  - **The Style's Rules** goes back to 0.55.0's generator.
- **Check ...'s Songs and Sections...** opens a saved drummer again: the songs are read again, with the sections as you left them, so you can fix and save again. **Delete** removes the profile; your songs stay as they are.
- Profiles are saved in Documents/Paragon PR7-S/Drummer Profiles (a `.pr7drummer` file each).
- **Next (0.57.0):** BUILD SECTION: a whole section onto tracks.

**What I can't check here:** your real drum songs. The section finder is tested on songs written for the tests: verses, choruses, breakdowns, bridges, fills, crashes. Real drummers vary much more, and some sections will need putting right on the review page. Tell me which kinds it gets wrong and I can tune it. I also can't hear the learned beats through your drum library.

## 0.55.0

**The beat generator** (you asked: beats made new, not only the written ones)
- The DRUMS tab's left column is now **GENERATED: ONE PER SECTION**: an **Intro, Verse, Chorus, Bridge, Breakdown** and **Ending** beat for the STYLE you pick, built new from rules each time.
- **MORE IDEAS** deals six new beats every time.
- **How a beat is built:**
  - Each style has its habits: where a kick is likely on each sixteenth, the snare's backbone (two and four, half time, or thrash's skank), the cymbal and how fast it's played, where ghost notes go, how much double kick.
  - Each section changes them: the intro sparser, the chorus bigger (crashes, ride or china), the bridge on the ride bell in half time, the breakdown in half time with kicks in chug bursts and the china, the ending with a fill and a last big hit.
  - A section's groove is drawn once and played again, as a drummer keeps a groove; the third bar of each phrase is slightly varied, and a crash marks where phrases begin.
- **DRUM SETTINGS** (the key beside STYLE):
  - **DENSITY:** fewer or more kicks.
  - **DOUBLE KICK:** how much the feet fill in; near 100% in a metal style, constant sixteenths.
  - **GHOST NOTES:** soft snare notes between the backbeats.
  - **FILLS:** off, or every 2, 4 or 8 bars, one or two beats long.
  - **CYMBAL:** each section's own, or hats, ride or china throughout.
  - **LOCK KICK TO RIFF:** the kick on every hit of the guitar riff you last played or used.
  - At 50% everything is the style's own.
- The written beats from 0.54.0 are still there: **WRITTEN BEATS** switches the column to them.
- **Next (0.56.0):** learning drummer profiles from your folder of song MIDI, finding each song's sections (intro, verse, chorus, bridge, breakdown, ending) for you to check, then driving this generator with what it learned.

**What I can't check here:** how the beats feel played through your drum library. The rules and the notes they make are tested, not heard.

## 0.54.0

**A DRUMS tab in IDEAS** (you asked: beats generated from scratch, and the grooves in your library)
- **GENERATED:** six beats for the STYLE you pick (the same STYLE box as the guitar tab; it now shows on the guitar, drums and bass tabs):
  - **Rock:** straight rock, four on the floor, half-time, ride groove, ghost-note groove.
  - **Thrash:** skank beat, double-kick gallop, sixteenth double kick, blast beat, half-time breakdown.
  - **Nu-metal:** bounce groove, syncopated stomp, hip-hop swing, stop-start, tom groove.
  - **Metalcore:** breakdown, double-time verse, gallop double kick, half-time chorus, blast into breakdown.
  - **Shred:** power metal double kick, galloping double kick, driving rock, neoclassical march, half-time ballad.
  - And in every style, **Locked to the riff**: the kick on every hit of the guitar riff you last played or used on the guitar tab (the kick and the chugs as one), the snare on the backbeat (on three in nu-metal and metalcore).
  - Each beat has a crash at the start of every four-bar phrase and a fill on its last beat, in the style: snare to toms, snare rolls, kick-and-snare, tom triplets, toms down.
  - Written for General MIDI drums (kick 36, snare 38, hats 42/46, ride 51, china 52, crash 49/57, toms), which most drum libraries follow.
- **FROM MY LIBRARY:** the MIDI grooves in your MediaBay folders (files with a drum word in their name or folder: drum, groove, beat, GGD, Toontrack, EZdrummer, Superior...), best first: the style's words in them, a tempo near the song's, fills last. Six at a time; **MORE GROOVES** shows the next six. Each groove is laid over your chords from the first bar and repeated.
- **USE IT** puts a beat on a new "Drums" track with the GM drum map (the MIDI editor shows the drums' names), or onto your selected track.

**Two more bass ideas** on the BASS tab
- **Locked to the kick:** the chord's root on every kick of the drum beat you last played or used.
- **Following the riff:** the chord's root on every hit of the guitar riff.

**What I can't check here:** how the beats feel through your drum library. If yours isn't laid out like General MIDI, tell me which it is and I'll add its map.

## 0.53.1

**Drag a part out of the arrangement as a file** (you asked, for PR7-D's GROOVES page)
- **How:** drag a part (one at a time) out of the arrangement onto another window: a plug-in's window (such as PR7-D's), File Explorer, the desktop or another program. It arrives there as a file, and the part stays where it was in your song.
  - Over a plug-in's window, or anywhere that isn't the studio's main window, the drag becomes a file drag by itself.
  - If Explorer (or another program) sits on top of the studio's window, hold **Alt** while dragging (a copy): the moment the part leaves the arrangement it becomes a file. (The studio can't tell another program's window from its own underneath it.)
  - Dropped back onto the studio, nothing happens.
- **A MIDI part** becomes `<track> - <part>.mid`:
  - the part's start is the file's beat 0;
  - the song's tempo there and any tempo changes inside the part, and the time signature;
  - the notes as you hear them (the part's Transpose and Velocity applied), on the track's MIDI channel, 480 ticks a beat.
- **An audio event** becomes `<track> - <part> <tempo> BPM.wav` (for example `Rhythm Gtr - Verse riff 140 BPM.wav`):
  - what the event plays: from its offset, for its length, through its warp markers, with its own volume and fades (not the track's fader or effects);
  - 32-bit float at the recording's rate, at most five minutes (what PR7-D reads);
  - the tempo also in the file's ACID tag, which loop software reads.
- The files go in a "Paragon PR7-S Drag Out" folder in Windows' temporary folder, emptied each time the studio starts.

**Releases are Windows and Linux only for now** (you asked): the Mac build is switched off, which also makes each release quicker. It can be switched back on whenever you want.

**To check on Windows:**
1. With PR7-D's window open, drag any .wav or .mid from File Explorer onto its GROOVES page. If PR7-D takes it, drops reach plug-in windows in the studio.
2. Then drag a part from the arrangement onto the same page.

## 0.53.0

**Guitar ideas in five styles** (you asked for better guitar ideas)
- IDEAS' GUITAR tab has a **STYLE** box: **ROCK** (the twelve ideas as before), **THRASH**, **NU-METAL**, **METALCORE** and **SHRED**. Each style has six rhythm parts and six leads, all on your chord track's chords, in your TUNING and in your guitar library's VELOCITIES (palm mutes, sustains, pinch harmonics).
- **Thrash:** downpicked gallop, tremolo pedal, chromatic riff, skank beat, open-string stabs, stop-time break. Leads: chromatic tremolo, harmonic minor sixes, diminished climb, screaming tremolo, pedal-point lick, twin-guitar thirds.
- **Nu-metal:** bounce riff, stop-start, tritone chug, groove and octave, half-step creep, dissonant ring. Leads: octave melody, siren, pinch pings, dissonant high line, tremolo swell, single-note hook.
- **Metalcore:** breakdown, chug and stop, melodic octave riff, squeal breakdown, triplet burst, open chorus chords. Leads: twin harmony lead, octave chorus melody, tapped arpeggio, melodic sixteenth run, pinch and hold, call and answer.
- **Shred:** power metal gallop, neoclassical pedal, driving eighths, double-time sixteenths, held chords, arpeggiated power chords under sweep arpeggios, legato runs, harmonic minor fours, diminished arpeggios, string skipping and pedal-tone tapping.
- The heavier styles chug on the key's low note on your lowest string (the pedal), with the chord's power chords above it, the way these riffs are played.

**RIFF SETTINGS** (the key beside STYLE; for every style's rhythm parts)
- **LENGTH:** a riff of 1, 2 or 4 bars before it repeats. Two bars play A then B; four bars play A B A and a turnaround.
- **PALM MUTES:** more palm mutes against open notes, or fewer (mutes let ring).
- **TIGHTNESS:** tighter mutes (lower velocity, shorter) or looser ones.
- **BUSYNESS:** from sparse (weak hits left out, more space) to busy (palm-muted chugs added in the gaps).
- **FILLS:** a fill on the last beat of each phrase, as the style plays it: a chromatic run into the next chord, a burst of triplet chugs, a pinch-harmonic squeal or a stop.
- At 50% everything is as written, so ROCK's ideas are exactly as before until you move a control.
- MORE IDEAS still deals other versions: in the new styles the leads turn the other way and some riffs change their first bar.

**What I can't check here:** how they sound through Shreddage. The riffs, rhythms and velocity layers are tested, but not heard.

## 0.52.3

**The studio's own icon** (you asked: for the taskbar and your Stream Deck)
- **The design:** a "7S" monogram on a pearl onyx tile edged with the family's red glow.
  - The 7 is in the family's pink-to-orange and the S in pearl white, both in the PR7 mark's slanted block letters with its two speed cuts.
  - At larger sizes the full PR7-S mark sits underneath, with the red-to-orange stripe between.
- **Where it shows:** the taskbar, the window's title bar, Alt+Tab and the .exe file itself. The Mac and Linux apps use it too.
  - Small sizes (16 and 32 pixels) show just the monogram, which stays readable there; 48 pixels and up add the full mark.
- **Stream Deck:** every download now has a **"Stream Deck icons"** folder beside the app:
  - `stream-deck-288.png`: the icon with the name, at the size the Stream Deck uses for sharp keys.
  - `stream-deck-144.png`: the same, smaller.
  - `stream-deck-7s-288.png`: the monogram alone.
  - In the Stream Deck app, click a key's icon and choose **Set from File** to use one.
- Windows remembers icons for programs it has seen. If the taskbar still shows the old one after updating, unpin and pin the studio again, or restart Explorer.

## 0.52.2

**Plug-in windows remember where you put them** (you asked)
- Move a plug-in's window and it opens there again next time, even after closing the studio. The place is remembered per plug-in: wherever you leave Kontakt, Kontakt opens there, on any track.
- A plug-in you haven't placed yet opens centred on the right-hand screen (0.52.1).
- If the remembered place is no longer on any screen (for example, a monitor unplugged), it opens on the right-hand screen instead.

**The PLUGINS window in the Hub's look** (your screenshot)
- The Hub's pearl header with the PR7-S mark, with how many plug-ins were found.
- The list sits in the Hub's red-edged panel:
  - Names in large Bebas.
  - Kind, maker and version dimmed.
  - The chosen row lit as in the Hub.
  - The column titles on a dark strip, the sorted one in orange.
- Everything works as before: SCAN / OPTIONS, the scan, Delete, the right-click menu, sorting by clicking a column.
- Every other table now has the same column titles: the MediaBay's results, the Markers window and the Drum Map Setup.

**The studio staying in Task Manager after closing**
- **What was wrong:** after the window had gone and everything was saved, Windows still had to unload each plug-in's file as the program ended. A plug-in that doesn't let go at that point keeps the process alive with no window. This happens often with big instruments.
- **Now:**
  - Once the song and settings are saved, every plug-in is unloaded and the log is closed, the studio ends its own process at once instead of waiting on Windows.
  - If closing itself gets stuck earlier (a plug-in that won't unload), 0.52.1's log writes what was being closed at 30 seconds. At 90 seconds the studio ends itself and the log says so. Next time you start, it offers to show you that log.
- I can't reproduce this here, since it needs your plug-ins on Windows. If it still happens, the log will now say which plug-in it was.

## 0.52.1

Two fixes from your reports, and two changes you asked for.

**The export window, bigger** (you asked: about twice the size)
- **Audio Mixdown and MIDI File** open with everything twice the size: text, boxes, keys.
- **Limited by your screen:** at its tallest (with the channels listed) the page is about 600 points high, and twice that won't fit a 1080-high screen. So it's as big as the screen it opens on allows: about 1.65 times on yours, twice on a taller screen.
- **It grows with its list** as before, still at the bigger size.

**Plug-in windows open centred on the right-hand screen** (you asked: your third monitor)
- Every instrument's and effect's window now opens in the middle of the screen furthest to the right. With one screen, that's the one.
- They open there every time (a window you move isn't remembered yet: say if you'd like that).

**Render in Place: Disable and Hide were greyed out while CYCLE was on**
- **What was wrong:** since 0.31.0, a whole track rendered with CYCLE on is rendered over the cycle only (as you asked then). But the studio then treated it as "a stretch of a track", which can only mute the parts it rendered. So "Mute and disable the track" and "Hide the track afterwards" were greyed out, and Render with the last settings (Alt+R) only ever muted.
- **Now:** a track you render (the track menu, the Inspector's RENDER, Alt+R on selected tracks) stays a whole-track render. It's still rendered over the cycle only, but the original is muted, disabled and hidden by default, as you wanted.
- **One thing to know:** if the track has parts outside the cycle, disabling it silences those too. The page now says so in a line above its note (for example "CYCLE is on: only bars 5 to 8 will be rendered. Bass has parts outside the cycle..."). Turn CYCLE off to render the whole track.
- A **range** selected with the Range tool still renders just that stretch and mutes the parts rendered, as before: there the stretch is what you chose.

**The session log: what the studio was doing when it hangs**
- **What was wrong:** when the studio froze, the log ended with something that had finished ("rendered", "disabled a track"), never what came next. There were three reasons:
  1. The freeze report itself could get stuck. Before writing a word, it asked Windows for the names and debugging information of every loaded module. A plug-in that hangs while it's loaded or unloaded (exactly what disabling a track or setting up a render does) holds a Windows lock those requests need. So the report waited forever and nothing was written.
  2. Steps were only written once they'd finished.
  3. A hang while closing wasn't watched at all, and neither was a render that got stuck on its own thread (the screen still answers then).
- **Now:**
  - **Every step that can hang is written as it starts** ("Starting: Unloading the instrument Kontakt 8") **and when it ends** ("done: ... (1250 ms)"). That covers loading, preparing, switching to offline and unloading each plug-in, a plug-in's window opening and closing, asking a plug-in for its settings, disabling or enabling a track, setting up and ending a render, the audio device, and closing.
  - **A FROZEN entry is written at once**, with the steps under way and for how long, before anything else is tried.
  - **Then what every thread is doing (Windows):** the studio's, the audio's, and every plug-in's and driver's own threads. For each, which module it's in (for example "Kontakt 8.vst3 + 0x1a2b3c") and the modules found on its stack. This is read from a list of modules the studio keeps up to date in advance, without asking Windows anything a stuck plug-in could be holding. Last of all come the calls by name. If that last part gets stuck too, everything above it is already saved.
  - **A render that stops moving for 30 seconds** writes a STUCK entry with the same report, even though the screen still answers.
  - **The watch stays on while closing:** a close that hangs for 30 seconds writes FROZEN "(while closing)" with the plug-in being unloaded.
- **What helps:** when it hangs, wait about 30 seconds before ending it in Task Manager, so the report has time to be written. Then send the log: it should name the plug-in or the step.
- I could only run the Windows parts through the build machines' tests (a deliberate freeze in the test program, which checks that the report lists every thread). I can't reproduce your hang here, so the next log is the real test.

## 0.52.0

**Auto fades and crossfades** (the last of your four; the manual's Auto Fades dialog). Until now, where two comped takes met, playback jumped straight from one take to the other. If the sound wasn't at the same point in both waves, that left a small click at every cut. Now the studio crossfades there as it plays.

**Crossfades where takes meet (on by default)**
- **At every comp cut,** and wherever one clip in front hides another, the take going out fades down while the take coming in fades up. The default is 10 ms.
- **Centred on the cut:** half before it, half after, using each recording's audio just past its own edge. If a take's recording starts exactly at the cut, so there's nothing of it before, the whole crossfade moves after the cut. Both takes agree on it, so the two fades always match.
- **Not between the two halves of one split recording:** that audio simply carries on, so nothing changes there.
- **Nothing is drawn on the events,** as the manual says: auto fades are made as the audio plays. Your own fade handles stay as they were.

**The Auto Fades dialog** (right-click a track > **Auto Fades Settings...** for an audio track, or **Song's Auto Fades Settings...**; the key command Project > Auto Fades Settings):
- **AUTO FADE IN / AUTO FADE OUT:** a short fade at every event's start and end. Off at first. An event with its own fade there keeps its own.
- **AUTO CROSSFADES:** the crossfades above. On at first.
- **LENGTH:** 1 to 500 ms.
- **EQUAL POWER or EQUAL GAIN:**
  - Equal Power keeps the loudness steady when the two takes are different performances. This is the usual choice and the default.
  - Equal Gain keeps the level steady when they're the same sound. With identical audio, Equal Power swells by up to 3 dB in the middle of the crossfade, which is how it's meant to work.
- **USE PROJECT SETTINGS** (a track's dialog only): untick it to give that track its own settings.
- **Saved with the song.** Changing them isn't an undo step (like the record modes).

**Bounce** (0.30.0) writes the crossfades into its new file, so the bounced take sounds exactly as the comp played.

**Honest limits:**
- I checked the crossfades by measuring the output: no jump bigger than a few thousandths at a cut, and steady levels either side. I can't listen to them here.
- **Not yet:**
  - The manual's curve type and shape buttons (spline / damped spline); our curves are a sine for Equal Power and a straight line for Equal Gain.
  - "As Default".
  - Event-based crossfades you draw and edit (the manual's Crossfade editor and the X key).
  - A cut between two warped clips still cuts directly, because a warped clip's stretched sound has nothing past its edges. With only one of them warped, the crossfade moves onto the other's side.

## 0.51.0

**Export, round two** (the third of your four): stems, cycle-marker ranges and MIDI files. EXPORT now opens a small menu: **Audio Mixdown...** or **MIDI File...**

**Audio Mixdown: CHANNELS**
- **"The main mix"** works as before: everything through the master.
- **"Channels: a file each (stems)":** tick any tracks, group channels (folder groups too) and FX channels. ALL and NONE tick or clear them all. You choose a folder (it starts in a "Mixdown" folder beside the song).
- **Each file is that channel's own sound,** as the manual describes: its effects, EQ, fader and pan.
  - A track's file doesn't go through its group.
  - A group's file holds what's routed into it.
  - An FX channel's file holds what every track sends to it, the return only.
  - Everything plays just as in the song while it's written, but only that channel reaches the file.
- **The master's effects, EQ and fader are left out,** unless you tick "Include the master's effects, EQ and fader".
- **Files are named** "Song - Channel.wav". If the name is taken, a number is added (Song - Bass 2.wav), so nothing is overwritten.

**Audio Mixdown: WHAT > Cycle markers (a file each)**
- **Tick cycle markers** (from 0.49.0's marker track) and each one's range is written to its own file, named after the marker ("Song - Chorus.wav").
- **Works with channels too:** every channel over every chosen marker.

**MIDI File...** (the manual's Export Options):
- **What's in the file:** every instrument track's parts as a standard MIDI file, each track named and on its MIDI channel, with the tempo (the tempo track's changes; a ramp written as steps every sixteenth, since a MIDI file has no ramps), the time signatures and the markers.
- **Notes as you hear them:** a part's Transpose and Velocity (0.47.0) are applied, and muted parts are left out.
- **Options:**
  - Export Markers.
  - Export as Type 0 (all on one track).
  - Resolution: 48 to 960 ticks per quarter note; 480 at first.
  - Export Locator Range: only between the locators, starting at 0.
  - The tracks' Volume/Pan as CC 7 and CC 10.
  - Your choices are kept for next time.
- **Checked by reading it back:** the tests export a song and import the file again (notes, tempo changes, signatures, markers).

**Also:** one older test checked a note recorded from the on-screen keyboard too tightly. On a slow machine JUCE can place that note up to one audio block later, which is what failed 0.50.0's first build. Its tolerance is now one block. Nothing about recording changed.

**Not yet:**
- **No export queue.** You make one export at a time.
- **No naming-scheme dialog.**
- **Audio files are WAV only** (no MP3 / FLAC / Ogg export).
- **MIDI export can't include your automation lanes as controllers**, and you can't drag a part out to the desktop as a file.

## 0.50.0

**Folder tracks** (the second of your four). It follows the manual's Folder Tracks.

**Making folders:**
- **+ ADD TRACK > Folder track** (or with its group channel, below it).
- **Select tracks, then the track menu's Track Folding > Move Selected Tracks to New Folder** (or "... with Group Channel"). The folder appears where the first of them was, and they go inside it.
- **Drag tracks** in the track list: drop one just under an open folder's row and it goes in; drop it above or outside the folder and it comes out. **Track Folding > Move into Folder / Move out of Its Folder** do the same from the menu.
- **Folders can hold folders.** Tracks inside are indented, with a faint line for each folder around them.

**Using them:**
- **The arrow beside a folder's name** folds its tracks away or shows them again. Folded tracks still play; they're also hidden in the mixer, as the manual keeps the two in step.
- **The folder's M and S** mute or solo every track in it.
- **The folder's row shows its tracks' parts** as blocks, a strip for each track. **Click a block** to select every part in it (Shift adds); **drag it** to move them all together (Alt copies). Right-click > Track Folding > Show Data on Folder Tracks: always, never, or hidden while the folder is open.
- **Enable Group Channel** (Track Folding menu): the folder becomes a group channel, so its tracks are summed into one fader, with inserts, sends and EQ, as any group. Every track in it is routed to it, and any track moved in later too. A track moved out goes back to the master. Switching the group channel off sends them all back to the master.
- **Removing a folder keeps its tracks.** They move to the folder it was in, or to the top level. This is our choice; the manual removes them too.

**DAWproject import:** folders from your other DAW's projects now come across as folder tracks. A group holding tracks becomes a folder with its group channel. Before, folders were flattened away.

**Undo** brings back what was in which folder. Folders are saved with the song.

**Not yet:**
- **Group Editing Mode** (editing a part edits the same place on every track in the folder).
- **Folder track colours applied to their tracks automatically.**
- **Double-clicking a folder block to open the editors.**
- **A folder's group channel inside another folder's** still goes straight to the master, not into the outer group.

## 0.49.0

**Markers** (the first of your four: then folder tracks, export round two, crossfades for comping). It follows the manual's Markers chapter.

**The marker track** (+ ADD TRACK > Marker track, or just press Insert):
- **Position markers** keep a place: an orange flag with their number and name.
- **Cycle markers** keep a range, such as a verse or a chorus: a pink bar, with its number in brackets.
- **The row's keys:**
  - **+ POS** adds a marker at the playhead.
  - **+ CYC** adds a cycle marker over the locators (Shift-click names it too).
  - **LOCK** stops changes; you can still go to the markers.
  - **GO TO** goes to a marker, sets the locators to a cycle marker, or zooms to one.
- **Marker lines** run faintly down the whole arrangement, so you can see where sections start. Switch them off in the right-click menu.

**On the marker track:**
- **Alt-click** adds a position marker (Shift+Alt: and type its name). **Ctrl-drag** draws a cycle marker (Shift+Ctrl: and name it).
- **Drag** a marker to move it (it snaps). Drag a cycle marker's edges to change its start or end.
- **Double-click a cycle marker:** the locators go to it, ready to play round. **Alt + double-click:** it zooms to it too.
- **Double-click a position marker:** type its name.
- **With the Range tool,** double-click between two markers to select that whole stretch on every track.
- **DRAW** adds and **ERASE** removes (Alt + ERASE: every marker from there on). **Delete** removes the selected.

**Keys (the manual's own):**
- **Insert:** a marker at the playhead.
- **Shift+N / Shift+B:** the next / previous marker.
- **Shift+1 to Shift+9** (and the number pad's 3 to 9): to marker 1 to 9.
- **Ctrl+1 to Ctrl+9:** set marker 1 to 9 at the playhead.
- **Ctrl+M:** the Markers window.
- All of them can be changed in KEYS (they're in its Transport and Window lists), so a Stream Deck can press them.

**The Markers window (Ctrl+M):**
- **The list:** every marker with its ID, type, position, end, length and description. An arrow marks the one at the playhead; click the arrow column to go to a marker.
- **Editing:** double-click any cell to type. Click a column's title to sort by it.
- **Keys in the list:** Up/Down move through it and Return goes to the chosen marker.
- **FUNCTIONS:** Move Markers to Cursor; Reassign Position / Cycle Marker IDs (numbers them again in time order).
- **Settings:** SHOW IDS; CYCLE FOLLOWS (going to a marker also sets the locators to it); LINES; AUTO-SCROLL.

**MIDI files:** markers in a MIDI file come onto the marker track when you import it.

**Each marker change is one undo step.** Markers are saved with the song.

**Not yet:**
- **One marker track:** the manual allows ten.
- **No marker lines in the MIDI editor.**
- **No markers on the info line.**
- **No WAV-file markers.**
- **No marker export:** it comes with MIDI file export in 0.51.0.

## 0.48.0

**The neon finishes get PR7-G 0.59.0's look: black keys in neon rings** (you asked; your design).

**On Pearl Black and Pearl White + Neon:**
- **Every key is black**, the same as on Pearl White. No more pink-to-orange keys.
- **The gradient moves to the rings round them.** Each key's surround is now pink to red to orange, lit along the top and darker at the front, as the chrome was.
- **Lettering on the keys is light, as on Pearl White's black keys.** A key that's on lights its lettering (or its LED stripe) orange. Before, on the neon finishes a key that was on turned black among the neon ones. Now every key is black, so "on" shows the way it always has on Pearl White.

**Pearl White doesn't change at all.** I checked the whole window pixel by pixel, with the MIDI editor open and with the mixer open: identical to 0.47.0.

**What PR7-G has that the studio doesn't:**
- **No footswitches, slot keys or expression pedal** here, so there are no bezels or ribs to see.
- **The big knob isn't used in the studio.** The mixer's pan controls are small arc dials, which look the same in every finish.
- **Both are updated anyway in the code the family shares:** the big bezel becomes the gradient and the big knob turns black with a gradient ring. They match PR7-G if the studio ever shows them.

**SETTINGS:** the FINISH box has a tooltip describing each finish.

## 0.47.0

**The info line for parts and events** (next on your list). The strip over the track list and the arrangement showed only automation points. Now it also shows the selected part or audio event, and you can type into it.

**What it shows:**
- **An audio event:** FILE, NAME, START, END, LENGTH, OFFSET, FADE-IN, FADE-OUT, VOLUME, MUTE.
- **A MIDI part:** NAME, START, END, LENGTH, TRANSPOSE, VELOCITY, MUTE.
- **Several selected:** the earliest one's values, in pink, with how many are selected.
- **Automation points still come first:** when points are selected, it shows them as before. A click on a part shows the part.

**How you change things (the manual's rules):**
- **Double-click a value and type**, then press Enter. Every selected part changes by the same amount as the first one. The manual's example: two events 1 and 2 bars long, LENGTH typed as 3 bars, become 3 and 4 bars.
- **Ctrl+Enter** sets them all to the value you typed: both become 3 bars.
- **Clicking MUTE** mutes or unmutes them all. **NAME** names them all.
- **Each change is one undo step.**
- **How to type values:** START and END as positions (5.1.1.0). LENGTH in bars.beats.16ths.ticks (3.0.0.0 is three bars). OFFSET and the fades in seconds ("1.5", or "250 ms"). VOLUME in dB ("-6", or "-inf" for silent). TRANSPOSE and VELOCITY as numbers ("+5", "-20").
- **Limits:** a part can't start before the song does. An event can't run past the end of its recording. Fades stay inside the event. A frozen track's parts are left alone.

**Three new things a part can hold**, set from the info line:
- **VOLUME on an audio event:** its own level before the track's fader, -INF to +6 dB. The waveform grows or shrinks with it, and bounces include it.
- **TRANSPOSE on a MIDI part:** semitones, -48 to +48.
- **VELOCITY on a MIDI part:** added to every note's velocity (kept within 1-127).
- **TRANSPOSE and VELOCITY are for playback only, as in the manual:** the notes in the MIDI editor stay as you wrote them. Glue writes them into the notes (the glued part starts from 0). Detect Chords names the transposed chords, since that's what you hear.

**Not yet:**
- **No TRANSPOSE for audio events:** it needs pitch shifting, which only VariAudio does here so far.
- **No Lock or Fine-Tune.**
- **No info line for chord, tempo or signature events.**
- **Nothing in the info line's right-click menu to choose which fields show.**

## 0.46.1

Two more automation fixes you asked for:

**A point anywhere you click, between points too.**
- **Before:** a click between two points added nothing. The manual drops a point that doesn't leave the line, so 0.45.1 still followed that rule.
- **Now:** a point is added on the line where you click, between points or not, and it's selected so you can drag it up or down. (It still won't add a second point exactly where one is.)

**Delete moves on to the next point.**
- **What happens now:** delete a point (or several) and the next point after them is selected, so pressing Delete again takes that one, and so on along the lane. At the end of the lane, the one before is selected.
- **Undo:** each Delete is its own undo step.

## 0.46.0

**The channel EQ, as four bands of the other DAW's Frequency 2** (you asked; you chose the core with the spectrum, in place of the old one). Every channel's EQ (the Inspector's EQUALIZERS and the EQ window) works like this now:

**Every band has the same shapes:**
- **Low Shelf, Peak, High Shelf, Notch.** A Notch is a very narrow Peak.
- **Band 1 can also be a low Cut** and band 4 a high Cut, each 6, 12, 24, 48 or 96 dB per octave (pick it from the band's type menu).
- **Q** is how wide a Peak or Notch is. On a shelf, Q above 0.71 adds the dip and bump at its corner. On a Cut, it adds a resonance at the frequency (there's none for Cut 6).
- **INVERT** beside each band's gain turns a boost into the same cut (Invert Gain).
- **OUTPUT** sets the EQ's level after the four bands.

**The EQ window:**
- **SPECTRUM:** the channel's sound after the EQ, live, behind the curve.
- **KEYS:** a keyboard under the curve with each band's mark on it. Drag a mark and the band's frequency follows; let go and it sits exactly on that key (A3 = 440 Hz).
- **AUTO LISTEN:** while you drag a band's point, the channel plays only what that band works on (around a Peak or Notch, under a low shelf or cut, over a high one). It stops when you let go.
- **The mouse wheel** over a point sets its Q. Ctrl-drag still moves only the gain, Alt-drag only the frequency, Shift-drag the Q, as the manual has it.
- **The Pre section** (gain, phase, its own cuts) stays as it was.

**Your songs:** EQs saved before open sounding the same. The old Parametric is the new Peak, and the old cuts were 12 dB per octave, which they stay.

**Also fixed:** an EQ edit made right after Undo could bring back what was undone. The EQ window edited from what it showed a moment before, not the song as it is now.

**Not here (your choice for now):** dynamic EQ, side-chain, Mid/Side or left/right per band, linear phase, eight bands, single-band view.

## 0.45.1

Two automation fixes you reported:

**A click on an automation lane puts the point on the line as it is.**
- **Before:** a click with the Object Selection tool took the height you clicked at. Four clicks along a flat line gave four different values.
- **Now:** a new point takes the line's value where you click, so the line stays where it was. On an empty lane it takes the control's current value (the fader's, for volume).
- **To set a different value:** drag the point up or down, type it on the info line, or draw with the DRAW tool, which still follows the mouse's height.
- **Between two points,** a click still adds nothing, since a point on the line changes nothing (as the manual has it).

**Ctrl+Enter on the info line works.**
- **What it does:** type a value and press Ctrl+Enter, and every selected point is set to that value, as the manual's info line rules say.
- **What was wrong:** the typing box only answered a plain Enter. With Ctrl held the key went past it, and nothing was set. My test had called the setting directly rather than pressing the keys, so it missed this.
- **Also fixed:** the MIDI editor's info line had the same bug.

## 0.45.0

**Tempo and signature** (the third of your four choices). Three parts, from the manual's tempo and signature chapters:

**Time signature changes along the song.** Until now a song had one signature. Now it can change at any bar: a bar of 7/8, a 3/4 bridge, a 6/8 outro.
- **The signature track** (Add Track > Signature track). Each change shows at its bar.
  - **Adding one:** with the DRAW tool, click where it goes. Or double-click an empty bar. Type the signature (7/8) and the bar.
  - **Editing:** drag a change along the bars. Double-click it to retype it. ERASE or Delete removes it.
  - **The first signature:** at bar 1, it's the song's own. You can change it but not move or delete it.
  - **LOCK** stops changes. Right-click the track for its menu.
- **The Tempo Track Editor** (Ctrl+T) shows every change in its signature lane. DRAW and ERASE work there too.
- **Insert Time Signature Event** puts one at the bar the cursor is in. It's on the transport's signature menu, and in KEYS with no key yet, as the manual has it.
- **What follows the bars:** the ruler, the grid, the click (the accent on each bar's first beat), the position screen, typed positions, the MIDI editor, and the bar and beat your plug-ins are told.
- **The transport's SIGNATURE screen** shows the signature where the playhead is.
- **What stays put:** parts, notes and automation stay where they are in the song. A change moves the bar lines, not your music, as the manual describes.
- **MIDI files** with signature changes bring them in when imported as a new song.

**Tap tempo.** A **TAP** key beside the tempo. Tap the beat on it, or press **Shift+Space** (the manual's key).
- **The tempo:** the average of your last eight taps, shown as TAP TEMPO on the screen while you tap. A two-second gap starts again.
- **Right-click TAP for the Tap Tempo Mode:**
  - **Automatic:** what's selected, else where playback started, else the cursor; with the tempo track off, the song's tempo.
  - **The selection's start, the last playback start, the cursor, or the project tempo.**
  - **Display only:** shows the tempo without changing anything.
- **Undo:** a run of taps is one undo step, so one Undo puts the tempo back as it was.

**Tempo detection.** Right-click an audio event or a MIDI part (7 seconds or more) > **Tempo Detection...**, then **ANALYZE**. The tempo track then follows the beats you played without a click, drift and all.
- **How it finds the beats:** it listens for where sounds start (for MIDI, the notes), finds the overall tempo, then tracks each beat. It follows a drummer pushing or pulling, not sudden jumps.
- **The result:** a tempo event on every beat. The first beat lands on a whole beat of the song.
- **Everything keeps its place in time:** other parts, notes, automation, chords and the locators move to the beats they now sound at. That's the manual's linear time base during analysis.
- **Corrections, as the manual's panel:**
  - **X 2 and / 2:** twice or half as many beats.
  - **X 4/3 and X 3/4:** for triplet or dotted feels.
  - **OFFBEAT:** half a beat on, when the offbeat was taken for the beat.
  - **SMOOTH TEMPO:** steadies an uneven result.
  - **RESET:** goes back to the tempo before the analysis. Undo works too.
- **Honestly:** it finds clear beats well; my tests have clicks drifting from 100 to 112 BPM found within 15 ms. Sparse or very rubato playing can need the corrections or a hand edit. I can't test it here on your recordings.

**Our choices:**
- The signature stays as it is after a detection (the manual sets 1/4).
- Removing the signature track keeps its changes: they're the song's bars, and the Tempo Track Editor still shows them.

**Not yet:**
- click patterns per signature;
- Process Bars (insert, delete, reinterpret bars);
- tempo recording;
- the Time Warp tool after a detection;
- the panel's reanalysis direction.

## 0.44.0

**The chord tool, round two** (you chose it). Five parts, from the manual's chord pads and chord track chapters:

**Recording chords onto the chord track.** The chord track's row has a **REC** key (Record Enable). While you record:
- **Pads:** each pad you press becomes a chord event at that beat.
- **Your keyboard:** with no pads pressed, each chord you play becomes one. Three or more different notes starting together count; single notes and two-note intervals don't.
- **Placement:** on the grid when SNAP is on. What was on the chord track where you recorded is replaced.
- **What's needed:** as the manual says, an instrument track armed or monitoring, so your keys get through.

**Sections mode for the pads** (MODE > Sections, or REMOTE). A pad's key picks the chord; the **section keys** play its notes one at a time.
- **Section keys:** C0 to E0 at first. Section 1 plays the lowest note (the bass), section 2 the next up, and so on.
- **Subsection keys:** F0 to A0 at first. They play the same notes an octave up. That's our reading of the manual's "transposed by an offset".

**REMOTE opens the pads' remote settings,** as the manual's Chord Pads Remote Settings. Click a box, then press the key on your MIDI keyboard (MIDI Learn):
- **The pads' range:** press the first key, then the last.
- **Latch Chords.**
- **Sections mode and the ten section keys.**
- **The chord modifiers:** next and previous voicing, more and fewer tensions, transpose up and down. ACTIVATE turns them on. They change the last pad you played and play it, so you hear the change.
  - Their keys are C2 to F2 at first, our choice. They're off until you activate them, so they don't take any of your playing keys.

**Your own patterns.** Right-click a MIDI part > **Make a Pattern from This Part**.
- **How it reads the part:** each different note becomes a voice, counted from the lowest. The lowest is the bass when it sits a fifth or more under the rest.
- **Where it appears:** under **MY PATTERNS** in IDEAS' PATTERNS tab, the pads' PERFORM, and the Inspector's PERFORM. Your patterns are kept between sessions.

**A track performing the chord track.** In the Inspector's CHORDS section, **PERFORM** picks a pattern. The instrument track then plays it over the chord track's chords as the song plays, beside its own parts.
- **Live:** change a chord and the performance follows.
- **Undo:** each choice is an undo step, and it's saved with the song.

**Also:** the EQ window's Pre gain bar now reads "GAIN +0.0 dB" from the start (it read "0.0" in 0.43.0).

**Not yet:**
- choosing which MIDI input the pads listen to (they take all);
- velocity from the pattern or from your keyboard;
- several players on several tracks;
- the pads' modifiers for all pads at once (pitchbend or controller).

## 0.43.0

**The channel EQ** (you chose it: "EQ later", now). Every channel has a built-in EQ and Pre section, as the manual's channel does: tracks, FX and group channels, and the master. No plug-in is needed.
- **Pre section:** input gain (±24 dB), phase invert, a low cut (20 Hz to 20 kHz) and a high cut (50 Hz to 20 kHz). Each cut is 6, 12, 24, 36 or 48 dB per octave (12 at first).
- **EQ:** four bands, each on or off, with gain (±24 dB), frequency (20 Hz to 20 kHz) and Q.
  - Bands 1 and 4 can be parametric, a shelf or a cut. Bands 2 and 3 are always parametric.
  - BYPASS takes all four bands out; the Pre section stays in.
- **Where it plays:** Pre first, then the inserts before the fader, then the EQ, then the fader, as the manual's channel. Pre-fader sends hear the EQ'd sound.
- **The curve:** it shows exactly what plays, the EQ and the Pre's cuts and gain together. A bypassed EQ is drawn dashed in grey.
  - **Click** an empty spot: the nearest band that's off comes on there.
  - **Drag** a point: frequency and gain. **Ctrl:** gain only. **Alt:** frequency only. **Shift:** its Q (up is narrower).
  - **Double-click** a point: that band off.
  - **Right-click:** Save Preset, Load Preset, Invert EQ Settings, Reset, Bypass.
  - **In the EQ window,** the mouse's frequency, note and level show at the top.
- **Typing a frequency:** Hz, kHz, or a note with cents, as the manual: "A3" is 440 Hz, "A5 -23", "C4 +49".
- **Where to find it:**
  - The Inspector's new **EQUALIZERS** section: the curve, edited right there, plus BYPASS and EDIT EQ. Right-click its header for presets.
  - The **EQ window**, with every control: from EDIT EQ, from a mixer channel's right-click (Channel EQ...), or a key command (Window > Channel EQ) for your Stream Deck.
- **It's kept:** saved with the song, undoable (one step per drag), carried by track presets (as the manual's "Loading Inserts and EQ from Track Presets"), and saved as EQ presets of its own (.pr7eq in Documents/Paragon PR7-S/EQ Presets).
- **Our choices:** the bands' starting points (a low shelf at 100 Hz, 500 Hz, 2 kHz, a high shelf at 8 kHz, all off) and the filters (the standard "audio EQ cookbook" ones; Butterworth cuts).
- **Not yet:** automating the EQ's knobs, the spectrum behind the curve, and comparing two channels' curves.

## 0.42.0

**Chord detection** (you asked, as your chord tool has: chords read from MIDI and from audio). Right-click a part (MIDI or audio, one or several selected) > **Detect Chords**:
- **Onto the Chord Track:** the chords it plays, from the part's start. What was on the chord track over those parts is replaced, as one undo step.
- **Onto the Chord Pads:** each chord once, in order (locked pads are skipped).
- **A chord at most every Beat / Half Bar / Bar:** how often a chord may change.
- **Plain Chords Only (major, minor):** on at first. Turn it off to get sevenths, sus chords and the rest.

**How it reads:** in each beat, half bar or bar, it measures how strongly each of the twelve notes sounds and which note is lowest. Every chord is scored against that: its notes heard, notes outside it, its root in the bass.
- **No flicker from melody notes:** a last pass changes the chord only where the notes clearly say so. Before, a melody note passing through could switch the chord for a beat.
- **Inversions:** when the lowest note is another note of the chord, it's written as one (C/E).
- **Silence:** carries the chord before it on.

**From audio:** the sound is split into how strong each of the twelve notes is, beat by beat, following your tempo track.
- **Overtones:** each note's overtones are partly taken out, so a C doesn't also read as G and E, and a minor chord doesn't turn major.
- **The bass:** read from 40 to 260 Hz.
- **What it's good at:** clear chordal parts, like a guitar or a piano, read well (in the tests, a played C Am F G comes back exactly at 120 and at 90 BPM).
- **What it's not:** a full mix with vocals and drums is a best guess, and tuning far from A = 440 isn't handled. That's why the menu says "a best guess" on audio tracks.

**The MIDI editor's info line names the chord** of the selected notes (CHORD Am7, beside VELOCITY), in the key of the chord track there.

## 0.41.0

**Better melodies** (you asked, as your chord tool has: melodies you can shape). IDEAS has a new **MELODY** tab: six melodies composed for your chord track's chords, each in a different form. The way they're composed and the form names are our own.
- **Song form (AABA):** a phrase, the same again, something new, then the first one home.
- **Question and answer (ABAB):** a phrase that asks, one that answers, and both again.
- **Hook (AAAB):** one catchy phrase three times, then a turn.
- **Two answers (ABAC):** the same question, answered differently each time.
- **Climbing motif:** one motif, each time higher in the key.
- **Always new:** every phrase different.

**How they're built:** each phrase's rhythm and shape (a motif) is made once. When its letter comes back, the motif is bent to the chords under it.
- Beats 1 and 3 land on chord tones. The notes between walk through the key, avoiding any note a half step against the chord.
- A leap is followed by a step back the other way, as singers do.
- Phrases rise, then fall.
- The melody ends on the last chord's root.

**MELODY SETTINGS** (the key at the right of the tabs; the six melodies change as you move a control):
- **DENSITY:** from a note or two a bar to busy runs.
- **LOWEST / HIGHEST:** the range, as note names (C3 to G4 at first, middle C = C3).
- **LEAPS:** from steps only (smooth and singable) to mostly leaps. Thirds and fourths at first; fifths and sixths past 60%.
- **PHRASE:** 1, 2 or 4 bars, which is how long the motif is.
- **REPEAT:** how closely a returning phrase copies the first time. At 100% the rhythm returns exactly; lower changes a few notes.
- **RESTS:** room to breathe. Weak notes are left out and the ends of phrases are shortened.
- **SYNCOPATION:** notes pushed off the beat.
- **DEFAULTS:** back to the starting settings.

Your settings are kept. HEAR, USE IT (onto the selected track or a new "Melody" track), MORE IDEAS and HUMANIZE work as on the other tabs. The PIANO tab's six melody styles are still there as before.

## 0.40.0

**The progression library** (you asked, as your chord tool has: progressions by genre and mood). A new PROGRESSIONS window holds 157 chord progressions in 14 genres and 10 moods. The progressions, their names, and how they're sorted are our own.
- **Genres:** pop, rock, metal (18, mostly minor, Phrygian and harmonic minor, for your 7-strings), blues, jazz, R&B & soul, gospel & worship, EDM, hip-hop & trap, lo-fi, film & game, folk & country, Latin, classical.
- **Moods:** happy, sad, uplifting, epic, dark, tense, dreamy, chill, romantic, nostalgic. A progression can have two.
- **Where to open it:** the PROGRESSIONS key on the chord pads (beside IDEAS), the chord track's right-click menu ("Progression Library..."), or a key command (Window > Progression Library) you can put on your Stream Deck.

**In any key:** pick the key at the top (it starts in your song's key; FROM THE SONG goes back to it). Every progression is spelled in that key, with its numerals under the chords.
- **The other mode's progressions:** a major progression in A minor is played in C major, and a minor one in D major is played in B minor. Every chord stays in the key's notes. KEY'S MODE ONLY hides these.
- **Chords written with a flat or sharp keep it:** the "Tritone dread" in A minor is Am Bb Eb Am, not D#.
- **Chord lengths:** a chord can last two bars or half a bar, and its box is drawn as wide as it lasts.

**Each row:**
- **HEAR:** plays it at the song's tempo, with the chord that's sounding lit.
- **TO TRACK:** puts it on the chord track from the playhead's bar (one undo step).
- **TO PADS:** puts it on the chord pads (locked pads are skipped).
- **IDEAS:** puts it on the chord track, then opens IDEAS (piano, guitar, bass and patterns) for it.
- **The mouse:** click the chords to hear it, double-click to put it on the chord track, or drag it onto the chord track's lane to drop it at that bar. Right-click for all of these.
- **The star:** marks a favourite. FAVORITES shows only those.

**Finding one:** pick a genre and a mood at the left (each shows how many it holds), and search by name, genre, mood, a chord ("Bb") or a numeral ("bVII").

**The chord pads' second row of keys fits on one screen:** when the pads sit beside the Inspector on a single screen, the keys now shrink to fit. Before, IDEAS ran off the right edge (and the new PROGRESSIONS key would have too). On your three screens they keep their full size.

## 0.39.0

**Performances** (you asked, as the chord tool you use has them): rhythm and arpeggio patterns that play any chords. There are 24 of them in four groups. The patterns and their names are our own design.
- **Arpeggios:** Up, Down, Up and down, Sixteenths, Broken thirds, Alberti.
- **Strums & pulses:** Held, Quarter pulse, Eighth pulse, Pop push, Off-beat chops, Strummed (down and up strokes spread like a guitar strum).
- **Ballad & broken:** Ballad, Oom-pah, Stride, Gospel, Rolled, Pad and bell.
- **Rhythmic riffs:** Tresillo, Synthwave, Gallop, Funk stabs, Driving octaves, Montuno (two bars long).

**IDEAS' new PATTERNS tab:** a box at the right picks the group, and its six patterns appear as cards, each playing the chord track's chords.
- Chords move as little as they can from one to the next, with the root in the bass.
- HEAR plays a card; USE IT writes it onto the selected track or a new one.
- In other time signatures the patterns fit the bar (in 3/4 a quarter pulse falls on 0, ¾, 1½ and 2¼ of a beat).

**PERFORM on the chord pads** (the PLAYER menu): pick a pattern, and a pad you hold plays its chord through it at the song's tempo.
- **Song playing:** it locks to the bars.
- **Song stopped:** it starts from your press.
- **Changing chords:** another pad switches chord without losing the beat.
- **Stopping:** letting go stops it. "Off" brings plain chords back.
- **The key's label:** it shows the pattern ("PERFORM: GALLOP").
- **Recording:** what the pads perform is recorded onto an armed track, as plain chords are.

## 0.38.0

**The MIDI editor's info line** (you asked: as the automation's, for notes). A strip along the top of the MIDI editor, above its ruler, shows the selected notes: START, END, LENGTH, PITCH and VELOCITY.
- **Which values it shows:** those of the first selected note, meaning the earliest, or the lowest if several start together. With several selected, the values are pink and it says how many.
- **Changing them:** double-click a value and type. Every selected note changes by what the first one changes, so the selection keeps its shape:
  - **Pitch:** your example works exactly so. D#-1 typed as D-2 takes every selected note 13 semitones down, an octave and a half step. Notes are named as the rest of the studio names them (middle C is C3), with sharps or flats ("Eb3"), or as a MIDI number. If a note would fall off the keyboard, the whole selection moves only as far as it can, so its shape is kept.
  - **Velocity:** all up or down by the same amount.
  - **Start:** all moved in time together.
  - **End:** each note's end moves by the same amount, so its length changes and its start stays.
  - **Length:** each note gets longer or shorter by the same amount. It's written bars.beats.16ths.ticks from zero: 0.1.0.0 is one beat.
- **Ctrl as you press Enter** sets them all to exactly the value you typed (the manual's modifier), as on the automation info line.
- **Undo:** each change is one undo step.

## 0.37.0

Two things you asked for: an info line for automation points, as in your screenshot of the other DAW, and the last two Follow Chord Track modes, Voicings and Single Voice.

**The info line** (the manual's Info Line). A strip over the track list and the arrangement now shows the automation points you've selected: TYPE (the lane), START, VALUE and TERMINATOR.
- **Selecting:** drag a box round the points, or click them; Shift or Ctrl adds more.
- **Several points selected:** the line shows the first one's values in pink, with how many are selected.
- **Changing VALUE:** double-click it and type a new value. Every selected point moves by the same amount the first one moves, in the control's own units: dB for volume, L/R for pan, % for plug-in knobs. Your examples work exactly as you described:
  - Four points at -3.0 dB, typed as 5.0: all become +5.0 (each +8).
  - Points at -5, -1, 0 and +1 dB, the first typed as 0.0: they become 0, +4, +5 and +6.
- **Ctrl as you press Enter** sets them all to the value you typed instead. That's the manual's modifier for absolute changes.
- **START** moves them all in time by the same amount.
- **A click on TERMINATOR** switches it for all of them.
- **Delete** removes every selected point at once, as before.
- **Hiding it:** right-click the line and choose Hide Info Line. It comes back with the key command "Show/Hide Info Line" in KEYS (no key at first; give it one there).

**Box-selecting points over a high curve** now works. Dragging a box from just above a curve near the top of its lane (-3 dB sits there) used to grab the quick-scaling handle and squash the curve instead of selecting. That handle is now a small spot over the middle of each segment, so a box can start almost anywhere.

**Follow Chord Track: Voicings and Single Voice** (the manual's last two modes).
- **Voicings:** chords you played take the chord track's voicing of each new chord, with your rhythm kept: your lowest note becomes the voicing's lowest, and so on. A single note moves to the matching voice of the new chord, keeping its octave.
- **Single Voice:** every note becomes one voice of the voicing: SOPRANO (the top), ALTO, TENOR or BASS (the lowest). Any part becomes a harmony line or a bass line in your rhythm.
- **The voicing libraries.** The manual names the libraries and their styles but doesn't publish the voicings, so these are ours:
  - **Piano:** the root in the left hand and the right hand close. Styles: Triads; Triads with 9 (no root); 4-Note (no root); 4-Note Open Jazz; 5-Note. Options: Add Root Note, Duplicate Root, Fatten Up.
  - **Guitar:** barre shapes with the root on the 6th or 5th string, 4-note shapes with the seventh, or 3-string triads.
  - **Basic:** close from C3, with an octave offset.
  - **Adaptive Voicings** (on at first): each chord moves as little as it can from the one before.
- **Where to set them:** the Inspector's CHORDS section has VOICE (Single Voice) and VOICINGS. VOICINGS sets the track's own library, or uses the chord track's, and it also sets the chord track's library for every track that follows it.

## 0.36.1

**Longer track names in the track list** (you asked): a name now runs right up to the level meter. The row kept a 180-pixel strip on the right from when MON and LANES sat there. They moved to the Inspector in 0.35.0, but the strip stayed, so names were cut short with "..." while the space beside them stood empty. The strip is now exactly as wide as the meter and the volume knob, and the name takes the rest.

## 0.36.0

Follow Chord Track: a MIDI track's notes follow the chord track. Change a chord and the part plays along with the new one, without being played again.

**Turning it on** (the Inspector's new CHORDS section, on instrument tracks)
- **FOLLOW** chooses how the notes follow: CHORDS & SCALES, CHORDS, SCALES or ROOT NOTES, or OFF.
- **The first time**, a dialog asks how the notes relate to the chord track. These are the manual's three choices:
  - **Follow Directly:** the notes already go with the chord track's chords (made from them, or played over them).
  - **Analyze Chords:** the notes have nothing to do with the chord track. Their own chords are found in them first, as Create Chord Events does.
  - **Apply a Known Chord:** the notes stay on one chord all the way; you say which.
- After that, switching modes needs no dialog. **Set Up Again...** in the same menu asks again.

**What each mode does.** The manual says what each mode is for, not its exact rules, so these rules are our own:
- **Root Notes:** every note moves by as much as the chord's root moved, the short way (up to 5 semitones up or 6 down). It's like a transpose track, and good for bass lines.
- **Scales:** the notes move by steps of the scale. C E G over C, followed to F in C major, becomes F A C, with no notes from outside the key. When the scale changes (C major to A minor), each note keeps its place in the scale.
- **Chords:** the notes move with the root, then each one goes onto the nearest note of the new chord.
- **Chords & Scales:** a chord note stays the same chord note. The third stays the third and the seventh stays the seventh, if the new chord has one. The other notes move by scale steps.
- **Doubles:** when two notes land on the same pitch at the same moment, the softer one isn't played. The manual warns that some notes may be muted.

**Your notes stay as you played them.** Following changes what you hear, not what's written. In the MIDI editor, a pearl outline shows where each note actually sounds, linked to the note it came from. The track's row says FOLLOWS and the mode. Mixdowns, Render in Place and Freeze all use what you hear.

**LIVE IN** (the manual's Live Input): the keys you play into the track go onto the chord track's chord (CHORDS) or scale (SCALES) at the playhead. They're recorded that way too. Each key's note-off goes to the same note its note-on went to, so nothing hangs.

**SHIFT** (the manual's Shift Chords; it's the chord track's own setting): a chord can take over a little early, so notes played just before it (negative ticks) still take it. It also works the other way for notes played late (positive ticks). There are 480 ticks in a beat.

**Map to Chord Track** (a MIDI part's menu): the part's notes are written moved onto the chord track, in the mode you pick. The part's own chords are found first; if none are found, C is assumed, as the manual has it. This is one undo step.

**Not in this release:** the Voicings and Single Voice modes (the manual's voicing libraries aren't published, so they would need our own), and audio tracks (VariAudio segments) following the chord track. If you play the chord pads into a track with LIVE IN on, the pads' notes are moved to the chord track's chord too.

## 0.35.0

VariAudio, part two: the rest of the manual's VariAudio, from editing the segments themselves to harmony voices. Also, as you asked, LANES and MON have moved into the Inspector.

**The Inspector: LANES and MON** are in a new row directly beneath RENDER and PRESET. An audio track shows LANES and MON side by side; an instrument track shows LANES across the row. They're no longer on the track rows, and MON has left the M S R W REC row, so it isn't shown twice.

**Editing the segments** (the manual's Segment Editing)
- **Split:** click the segment's bottom edge where you want it cut, or Alt-click anywhere on it.
- **Glue:** the small orange controls below a segment's corners glue it to the one before or after. With several neighbouring segments selected, they all become one.
- **Move a segment's start or end:** hold Alt and drag the control on the lower half of its left or right side. It stops at the next segment; segments never overlap.
- **Delete** (or Backspace) removes the selected segments, as the manual has it, for breaths and consonants that need no pitch editing.
- After each of these, the segment's average pitch is found again from its curve. As the manual warns, a changed segment can therefore move in pitch slightly.

**The pitch curve** (SMART CONTROLS: ALL, the manual's Show All Smart Controls)
- **Tilt:** drag the white triangles above the corners up or down to tilt the start or the end of the curve.
- **Rotate:** with Alt, the whole curve turns round its anchor.
- **The anchor:** the pink mark on the top edge, in the middle by default. Drag it to move it; Alt-click it to put it back.
- **Straighten a range:** the two thin marks on the top edge set where Straighten works. Inside the segment it eases in and out over 20 ms, so the move into the next note stays natural.

**Formants** (FORMANT, from -100 to +100 %, and the F control above a segment): the voice's colour, darker or brighter, with its pitch kept. 100 % moves the formants by 12 semitones; that scale is our choice.

**Timing** (Warp Start and Warp End): drag the control on the lower half of a segment's side to move its start or end in time. The segment and the one beside it stretch to fit, using warp markers on the clip, as the manual has it.

**The Functions menu**
- **Extract MIDI:** a note per segment at its pitch now. Pitchbend: none, one per segment, or following the curve, with a range of 1 to 24 to set on your instrument. Loudness: one velocity, each segment's own, or a controller curve (CC 7 unless you choose another). It goes onto the first selected instrument track, replacing that track's earlier extraction from the same clip, or onto a new track.
- **Generate Harmony Voices:** up to four new tracks named Soprano, Alto, Tenor and Bass. Each has its own copy of the clip and of its recording, so their edits stay their own. With chords on the chord track, the voices follow the chord at each note. Without, they're 3 semitones up and 3, 6 and 9 down, as the manual has it. They're also offered in an audio clip's menu.
- **Resets** for pitch, curve, formant, volume, warp, or all of them, on the selected segments or every one; and **Reanalyze Audio**.

**MIDI INPUT** (and STEP): play a key, and the selected segment moves to that note. With several selected, the rest move as far. With STEP, the next segment is then selected. The range is E0 to C5, as the manual gives.

**Display:** a **MIDI reference track**, whose notes show as lines to sing against (saved with the song), and the segment **colours**: Auto, the track's own colour, by pitch, or by whether each note fits the scale. All are in the family's colours.

**The panel** scrolls when the window is short, because it has grown.

**Honestly:**
- I can't hear the formant shifts or the harmony voices here. The tests check that the pitch is kept, that the sound changes where it should, and that each voice is heard at its note. Whether a formant shift sounds natural on your voice is for your ears.
- The harmony voicing over chords follows our own rules: the chord's next note at least a whole step above, the ones below, the chord's bass underneath.
- Not done: Note Expression extraction, the Project Clipboard as an extraction target, and a separate Show Default / Show All per segment.
- Fixed in passing: a VariAudio segment's times now come back from a saved song exactly. They came back a hair off before, too little to hear.

## 0.34.5

**Multi-core audio.** Until now every track, instrument and effect was processed one after another on a single core of your processor, however many it has. Now tracks are processed side by side on all of them, the way Cubase does it. Heavy instruments and effects (Kontakt, Superior Drummer, amp sims) get far more room before the CPU meter fills up and the sound breaks up.

- **How it works.** In each block of audio (a few milliseconds), every track's own work, its instrument or clips, its insert effects, its fader and pan, is shared among helper threads, one per core besides the audio thread's own. Group channels come next, then FX channels, because they need the tracks' sound first; then the master. Each track's sound is still added into its group, its sends and the master on one thread, in the same order as before.
- **The sound is identical, to the last bit.** Adding numbers in a different order can change the last digit of a sample. Keeping the adding in the old order means the output is exactly the same as on one core. The tests check this with a 24-track song (groups, pre- and post-fader sends, automation, fader moves, effects that remember what they played), comparing every sample. They also run the whole test suite with every studio on four cores.
- **How much faster:** on the 4-core machine here, that 24-track song took 708 ms on one core, 405 ms on two and 256 ms on four, so 2.8 times faster. Your PC's gain depends on its cores and your plug-ins. A song with one very heavy track gains least, because one track still runs on one core.
- **The audio thread never waits for a helper to start.** It takes work itself until none is left, then waits only for what helpers have already begun. A helper that Windows is slow to wake costs nothing but its help. On Windows the helpers use the system's Pro Audio scheduling (MMCSS), as audio threads do; nothing else in the studio is raised.
- **SETTINGS has a MULTI-CORE AUDIO switch (on).** It shows how many cores are in use. Switch it off if a plug-in misbehaves when run beside others; a few older ones assume they are alone. Everything then runs on one core, as before. The session log notes which way it was on each start.
- **Exports, Render in Place and Freeze** use the cores too.
- **Honestly:** I can't measure your PC from here. I can't promise every plug-in is happy on a helper thread either; running plug-ins this way is how every modern DAW does it, and it's the reason the switch exists. Not done: plug-in delay compensation, which is a separate thing; macOS's Apple-Silicon "audio workgroups" (the Mac build doesn't join them yet).

**Also in this release:** 0.34.4, which never published. Its new strip-by-strip drawing test failed on macOS by one pixel: a Mac shades the edge where a redraw cuts a line slightly differently. The test now draws with JUCE's own renderer everywhere. The app was fine; Windows and Linux had passed.

## 0.34.4 (released inside 0.34.5: its macOS test failed by one pixel)

Running better, the screen's second part. Nothing looks different. Every screenshot in all three finishes, and the arrangement and transport drawn strip by strip the way the playhead redraws them, came out the same as before, pixel for pixel.

- **Automation lanes draw only where the screen is being redrawn.** As the playhead moves, the studio redraws a thin strip of the arrangement 30 to 60 times a second. Each time, every automation lane rebuilt its curve over the whole song, every point and every bend, and drew it all, for the screen to keep a few pixels of it. Now each lane builds only the part of its curve in that strip, plus a margin either side, so the lines crossing into the strip are the same lines as before. The same goes for Trim's played curve, the dotted value lines and the tempo track's line. Lanes outside the strip altogether aren't drawn at all. On a long song with dense automation, this was the biggest cost of the playhead moving.
- **The arrangement works out its row layout once per redraw.** It used to work it out again for each track, each take lane and each part it drew, and building that list once means a song with many tracks doesn't cost many times over.
- **The transport's screens.** The position screen changes 30 times a second while playing, and each time all five screens (position, time, CPU, tempo, signature) were drawn again, each with its blurred shadow, though only one had changed. Now only the screen being redrawn is drawn.
- **Honestly:** I can't measure the gain on your PC from here, only the work removed. It matters most for you because your window spans three screens: a lane's curve is drawn across 5,760 pixels.
- Still to come in the speed work: reading back controllers on a jump (it scans from the song's start), and smaller items. After that, VariAudio part two, when you say.

## 0.34.3

DAWproject import fixes (your report from a Cubase song), and the first part of the screen work.

**DAWproject import**
- **A new track after an import no longer fails or turns up as the wrong instrument.** The import never told the song which track number came next, so the next new track got the same number as the first imported one. When the studio then looked for the new track, it found the old one: the new track could fail, or come in with that track's instrument (Superior Drummer, for example). New tracks are now numbered after the imported ones. As a safety net, any song that opens checks this too.
- **Rack instruments come across as instrument tracks.** Cubase writes a rack instrument as two tracks: a MIDI track holding the notes, and an audio channel holding the instrument. PR7-S made the channel an audio track and put the instrument (Superior Drummer) in its effect slots, while the MIDI track got PR7-K. Now they become one instrument track: your instrument with its settings, the MIDI track's parts, the MIDI track's name and place, and the instrument channel's own mix (its fader, pan and effects: what you heard). When several MIDI tracks play into one instrument (a multi-part Kontakt), their parts all go onto that one instrument track and the report says so: PR7-S has no MIDI tracks playing into another track's instrument yet. Each MIDI track's MIDI channel isn't kept, so a multitimbral set-up needs its parts moved by hand.
- **No second master.** A song's output came in as an ordinary track beside PR7-S's own master whenever the file didn't label it as the master. Now the channel the other tracks play into, which itself plays into nothing and has no clips on it, becomes the master: its level, effects and automation. If the file gives no routing at all, an empty channel named Stereo Out, Main Out, Master or Output is used.
- **Honestly:** I haven't seen a DAWproject file written by Cubase itself, only the format's specification and reports of how Cubase lays these out, and the tests use files built to that shape. If something still comes across wrong, send me the .dawproject (or the project.xml inside it; it's a zip) and I'll match the import to it exactly.

**The screen (the first part of the speed work's third step; nothing looks different, checked pixel for pixel in all three finishes)**
- **Moving a fader no longer redraws everything.** Each step of a fader, pan or send drag redrew the whole arrangement (across three screens on your set-up), the track list, the mixer and the transport. Now a change that only moves the mix is left to the meters and faders that show it.
- **Mixer and Inspector send slots** redraw only when what they show changes, not every slot on every frame.
- **A closed MIDI editor or mixer** stops following the playhead and the meters.
- Still to come: drawing only the visible part of automation lanes, and the transport's and arrangement's other redraws.

## 0.34.2

Running better, part two: the playback engine. As with 0.34.1, nothing you hear changes. The tests check the output is the same sample for sample, not just close.

- **Moving a fader no longer rebuilds the whole song.** Every change, including each mouse movement of a fader, a pan, a send, a knob or Touch automation writing, rebuilt every MIDI track's playback list from scratch: every note, every controller ramp written out every 1/128 beat, then all of it sorted again.
  - Now each track remembers exactly what its list was built from: its parts, MIDI channel, soloed lane and drum map. If none of those changed, the list is kept as it is.
  - On a heavy test song (16 tracks, 2,000 notes each, mod-wheel ramps), one update after a fader move went from **8.5 ms to 0.07 ms**. A fader drag makes about 60 a second, so that was about half a second of work every second on the screen's thread, and it's now almost nothing.
- **Audio clips mix faster.** Each audio clip was added in one sample at a time, with its fades and bounds checked on every sample, and its position worked out again from the tempo map for every clip in every block, even clips minutes away.
  - Positions are now worked out once per edit.
  - The middle of each clip, where no fade applies, is added in one fast block operation; the fade edges go a sample at a time as before.
  - The test renders a clip with an offset, fades ending between samples and a tempo ramp under it, in three different block sizes. It matches the old way exactly at every sample.
- **Automation is read more cheaply.** Every 32 samples, finding a track's volume, pan and mute read every lane on it, plug-in knobs and sends included, then threw those results away. Now it only reads the lanes that matter. The meters' readout at the end of each block skips the lanes entirely on tracks without volume, pan or mute automation.
- **Faders, the master and sends that aren't moving** are applied in one block operation instead of sample by sample (the same gain, so the same result).
- **Fewer spikes after an edit while playing.** After an edit during playback, the engine checks that every held note still has an ending ahead. That check walked the track's whole event list once per held note. It now walks once for all of them and stops as soon as every note is settled, so dense controller lanes no longer make an edit cost a spike.
- **Honestly:**
  - The 8.5 ms to 0.07 ms is measured here on that test song; the clip and automation gains I can't measure on your PC, only estimate from the work removed.
  - Not done (yet): reading back controllers on a jump still scans from the song's start (only on play, jump and cycle laps), and the screen still redraws more than it needs to after each change. That's next, in 0.34.3.

## 0.34.1

Running better, part one: the safe fixes from a review of the whole studio for speed (you asked for one before VariAudio part two). Nothing you hear or see changes. These remove wasted work, one possible cause of clicks, and memory that kept growing.

- **No more memory allocation while audio plays when Trim is on.** Reading a trimmed automation curve made a temporary copy of the trim's points, many times per audio block. Asking for memory on the audio thread can make it wait, and that is a classic cause of clicks and dropouts. It now reads the curve in place: the same numbers, worked out the same way, with no copy.
- **Quiet tails no longer cost extra processor time.** When a reverb tail, a fade or a filter decays towards silence, the numbers get so tiny (below about -760 dB) that a processor slows down working on them, often 10 to 100 times. That's the "CPU spikes when the song goes quiet or stops" effect. The studio now treats them as zero, as nearly every DAW does, while playing, rendering and stretching. It covers our own processing and any plug-in that relies on the host for it. Nothing that small can be heard.
- **Undo steps no longer copy every plug-in's settings.** Each undo step copied the whole song, every plug-in's saved settings included, then threw those settings away (undo never used them). After opening or saving a song, that could be tens of MB per edit with Kontakt or Superior Drummer. Now the settings are set aside while the copy is made. The drum maps and hand-edited hitpoints are left out of the copy too, because undo never put them back either.
- **Memory is freed when you change song.** The hitpoint, VariAudio pitch and edited-sound stores were never emptied. Every recording ever analysed stayed in memory, two copies of it, until you quit. They're now emptied with the recordings whenever a song is opened or created, the sample rate changes, or a recording is written again.
  - **This also fixes a bug:** hitpoints were stored by file name only, so a second song with a "Guitar 01.wav" of its own could show the first song's hitpoints.
- **The warped clips' store has a size limit.** Each marker drag or tempo change made a new copy of a whole warped clip, up to 64 of them (about 4 GB of three-minute clips). It's now limited by size, about 400 MB, like the stretches it's made from. Anything dropped is simply made again when it's needed.
- **The track list doesn't redraw on sideways scrolls.** With Auto-Scroll on Stationary Cursor, the arrangement scrolls every frame while playing. The track list was laid out and drawn again 30 times a second each time, although it only follows up and down scrolling.
- **Honestly:** I can't measure the gains on your PC from here. How much they help depends on your songs: Trim, plug-ins with long tails, how long you work in one session, and warped clips.
  - Tested: the trim values come out identical to the last digit, undo still works with a song holding 1 MB of plug-in settings (kept untouched), a same-named recording in a new song finds its own hitpoints, and the warp store counts what it holds. All 291 tests pass.
- **Next, 0.34.2:** the bigger changes from the review. Moving a fader will stop rebuilding the whole song's playback, audio clips will mix faster, and automation will be read more cheaply, each proven to give the same output sample for sample.

## 0.34.0

VariAudio, part one: the third of the four. It's pitch editing for a sung (or any one-note-at-a-time) recording. You can tune a flat note, take the wobble out of a held one, move a note to another pitch, or snap a whole line onto the song's scale. Part two (0.35.0) adds splitting and gluing segments, formants, tilting curves, timing per note and MIDI from the voice.

- **Open it:** double-click an audio clip (or its menu: **VariAudio...**). It opens in its own window; double-clicking another clip switches it to that one.
- **EDIT VARIAUDIO** finds the notes and splits the recording into **segments**, one block per note. Each block sits at the pitch it's sung at on the keyboard down the side, with its **pitch curve** drawn inside it. Breaths, rests and most consonants fall in the gaps between segments.
- **Moving a note:** drag a segment up or down, or use **Up / Down**. **PITCH SNAP** sets how it lands:
  - **ABSOLUTE:** exactly on a semitone.
  - **RELATIVE:** by whole semitones, keeping how sharp or flat it was.
  - **OFF:** anywhere.
  - Hold **Shift** for off, **Ctrl** for absolute or **Alt** for relative while dragging (the manual's keys). **Shift+Up/Down** moves a single cent.
- **Smart controls** on the note under the mouse, as in the manual's default set:
  - the white handle at the top **straightens the curve** (drag up: less vibrato and drift);
  - the red handle at the bottom **corrects the pitch** toward the nearest semitone.
- **The panel's sliders** do the same for the selected notes (all of them if none is selected): **CORRECT PITCH**, **STRAIGHTEN CURVE**, and **VOLUME** for each note's own level.
- **Scale:** use the **EDITOR SCALE** (chosen in the box, or from **SUGGEST**, which lists the scales that fit the notes best) or the **CHORD TRACK**'s scale at each note.
  - **SNAP TO SCALE:** moved notes land on the scale's notes.
  - **SCALE GUIDES:** notes outside the scale are shown darker.
  - **QUANTIZE PITCHES:** the selected notes onto the nearest scale note.
- **Selecting:** click, Shift or Ctrl-click to add, or drag a box. **Left / Right** step through the notes. **Ctrl-click a piano key** selects every note on it; **Shift+double-click** a note selects it and every later one on the same note.
- **Hearing it:** **AUDITION** plays the selected notes as changed. **BYPASS** plays the recording as it was, to compare. **RESET** removes it all.
- Every change is one undo step and is saved with the song. Playback, export, Render in Place, bounce, warping and Audio Alignment all hear the edited recording. Nothing in it changes the recording file itself.
- **Honestly:**
  - How it hears pitch: the YIN method, every 5 ms, 60 Hz to 1100 Hz. That covers a low bass voice to a high soprano, but it's for one note at a time: chords and distorted guitars won't analyse well, as the manual also warns.
  - A new note starts where the pitch settles somewhere else for 50 ms. A vibrato or a short scoop doesn't make one, but two notes on the same pitch sung legato stay as one segment until part two lets you split it.
  - The pitch is moved with the same stretcher as warping, **keeping the voice's formants** (no chipmunk effect). Small moves sound natural; the further a note moves, the more it sounds processed (the manual says the same).
  - Tested with sung-like notes made in code (each found within 0.12 semitones; moved notes analysed again land within 0.1; the stretches between the notes are the recording sample for sample), not by ear on your vocals.
  - Not yet (part two): splitting, gluing and resizing segments, formant shift, tilt and rotate, straightening only part of a note, timing per note (warp start/end), MIDI from the voice, Step / MIDI input, the color schemes, harmony voices.

## 0.33.0

(Includes 0.32.0, hitpoints and audio warping, if its own release didn't appear: its builds passed on Windows and Linux, but GitHub had no Mac machine free to build it. Its notes are in the changelog under 0.32.0.)

Audio Alignment: the second of the four (then VariAudio in two parts). It lines up a double, a harmony or a second guitar with the take it should follow, without you dragging each note by hand. The result is ordinary warp markers (0.32.0), so anything it gets wrong you fix with the WARP tool.

- **Open it:** right-click an audio clip or a range, **Audio Alignment...** (or give the command "Open/Close Audio Alignment Panel" a key in KEYS).
- **The reference** (the take to follow): select its clip, or a range on its track, then **SET REFERENCE**.
- **The targets** (what moves): select clips on other tracks, or a range across them, then **ADD TARGETS**. With several, the box beside it chooses the one shown.
- **The view:** the reference above, the target below, the stretch where they overlap lit.
  - **Drag from the reference down to the target:** a sync point. That moment of the target lands exactly there. It turns red when it can't (too far for MAX SHIFT, or out of order with another).
  - **Ctrl-drag on the target:** a protected range. That stretch is moved but never stretched (a held note, a breath you like).
  - **Shift-click** either one to remove it.
- **Settings** (kept between songs):
  - **MATCH WORDS** (the manual's): the sound's shape counts more than its loudness. Best when the words are the same.
  - **PREFER TIME SHIFTING** (the manual's): when a plain move is close enough, the audio is moved, not stretched, to the sample. This is for two microphones on one performance (a guitar's close and room mics: the phase lines up).
  - **PRECISION** (the manual's Alignment Precision): at 100 % every moment lands within 2 ms; lower keeps a looser, more natural feel with fewer markers.
  - **ONLY WHERE BOTH PLAY**, **FLEXIBILITY** (low, normal, high) and **MAX SHIFT** (10 to 500 ms) are our own, after the way a dedicated vocal-alignment tool works. They set where to match, how freely the pace may change, and how far any moment may move.
- **ALIGN AUDIO:** each target is split where it stops overlapping the reference (short 10 ms crossfades at the cuts, as the manual says) and only that piece is aligned. The report line says how far apart they were on average before and after. It's one undo step.
- **Honestly:**
  - How it matches: both are measured every 10 ms (loudness, attacks, and the spectrum's shape, which follows syllables). The best path between them is found within MAX SHIFT, then each marker is placed to the sample on the attack nearby. The "before / after" figures are measured on that 10 ms grid, so "3 ms after" can mean closer than that.
  - Tested with notes made in code (a different voice on the target, timing wandering by up to 60 ms: every note lands within 5 ms), not by ear on your vocals or guitars. Real doubles that differ a lot in their words or articulation may need a few sync points.
  - The stretcher softens attacks it stretches a little (about 10 % in the tests). Notes that didn't need stretching are copied untouched.
  - Not built:
    - pitch matching (making a double follow the lead's pitch): after VariAudio;
    - aligning to several references at once;
    - aligning clips that are already warped. Their markers are replaced, and the report says so.

## 0.32.0

Hitpoints and audio warping: the first of the four releases you asked for (then Audio Alignment, then VariAudio in two parts). This is the groundwork the others stand on, and it's useful by itself: fixing the timing inside a recording without cutting it up.

- **Hitpoints** (the manual's: "musically relevant positions in audio files"): where each note, hit or consonant starts, found in every recording automatically. They're drawn on the selected audio clip when you're zoomed in far enough. Right-click a clip, **Hitpoints and Warp > Hitpoint Settings...**:
  - **Threshold:** quieter ones dropped.
  - **Minimum Length:** none closer together than this.
  - **By hand, with WARP:** Alt-click adds a hitpoint, Shift-click one removes it. These edits are kept with the song for each recording.
- **Alt+N / Alt+B** on an audio track: the playhead to the next or previous hitpoint (the manual's keys). On other tracks they stay the MIDI editor's random velocities.
- **Warp markers and the WARP tool** (the manual's Free Warp in the arrangement):
  - Click on an audio clip where a beat is. The marker catches the hitpoint nearby (Ctrl: exactly where you clicked).
  - Drag it where the beat belongs: the audio before and after it is stretched or squeezed to fit, its pitch kept. The grid pulls it in when it's near (Ctrl: free).
  - Drag a marker to move it again. Hold a modifier key and click a marker to remove it.
  - Each marker shows how much the audio before it is stretched (over 1.00 stretched, under squeezed; plain 1.00 isn't shown).
- **Create Warp Markers from Hitpoints** (the clip's menu): a marker at every hitpoint, ready to drag.
- **AudioWarp Quantize** (the header's quantize menu, at the bottom): Q on an audio clip then stretches its markers to the quantize value. As the manual describes, each grid line takes the marker nearest it, and the markers in between keep their spacing. With it off, Q moves the clip's start to the grid. Q works on MIDI and audio clips selected together.
- **Reset Warp:** the clip at its own speed again.
- **Flatten:** the warped clip written as it sounds to a new 32-bit file, its markers gone. Your original recording is kept.
- **Warped clips stay right when edited:** cut, trimmed, resized or comped, the audio stays where it was in the song. Bounce and Render in Place play them warped. Glue refuses warped clips (Flatten them first).
- **Honestly:**
  - Hitpoints are found from sudden changes in the sound, the usual method. They're best on picked guitar, drums and clear consonants, as the manual says. Smooth legato or a heavily distorted sustain may need hand edits.
  - The stretching is done ahead of time, not while playing. Moving a marker remakes only the two stretches beside it, but a long clip with many stretched markers takes a moment the first time.
  - Not built:
    - the manual's Musical Mode (a clip following tempo changes by itself);
    - the Beats filter;
    - slices, regions, groove and MIDI notes from hitpoints;
    - "Sizing Applies Time Stretch".
  - Tested with recordings made in code (plucks at known times: found within 3 ms, a moved hit heard within 10 ms of where it was put, the pitch kept within 3 %), not by ear on your guitar.

## 0.31.0

Render in Place as you work, Q from anywhere, and the instrument from the editors (all four asked for).

- **Render in Place's new defaults:**
  - **32-bit float:** nothing over 0 dB is ever cut off, and you can turn it down later with nothing lost. Files are about a third bigger than 24-bit.
  - **The original track is muted, disabled (its plug-ins unloaded: no CPU) and hidden.** VISIBILITY shows it again; enable it to change it.
  - Your saved Render in Place settings were moved to these once, since what was saved were the old defaults rather than choices. Anything you pick in the Render in Place window from now on stays.
- **Only the cycle or the range:**
  - Rendering a whole track (the Inspector's RENDER, the track menu, Alt+R) with a range set renders the range: its tracks and its stretch.
  - Otherwise, with CYCLE on, it renders only the cycle's stretch.
  - Before, it always rendered the whole track.
  - A stretch never disables or hides the track, since that would silence the rest of it: only the parts rendered there are muted, and the rest plays on.
- **Alt+R: Render in Place, as last time.** It renders the range if there is one, else the selected parts, else the selected tracks (over the cycle while CYCLE is on). It's a key command (KEYS: Edit > Render in Place), so you can change it or put it on the Stream Deck. **Read All automation no longer has a key:** use the header's R, or give it one in KEYS.
- **Q quantizes from anywhere**, to the quantize value on the header (1/1, 1/2, 1/4, 1/8, 1/16, 1/32, 1/64), as the manual's Quantize does:
  - in the MIDI or drum editor: the selected notes, or all of them with none selected;
  - in the arrangement: every note of the selected MIDI parts.
  - Each note moves to the nearest grid line and keeps its length.
  - Before, Q only worked right after a click inside the editor, and used the editor's own grid. The editor's QUANTIZE key now shows the value it uses ("QUANTIZE 1/16").
- **INSTRUMENT** at the top of the MIDI and drum editors' left panel opens the track's instrument window, which stays above the studio while you edit.
- **Honestly:**
  - Q quantizes note starts only (lengths stay), with nothing like the manual's Quantize Panel options (swing, soft quantize, groove) or Reset Quantize.
  - The INSTRUMENT key was tested with a stand-in synth that has no window of its own: the test checks that the key asks for the right track's window, not the window itself. With PR7-K or your VST3 instruments it opens their window, as the Inspector's EDIT does.

## 0.30.0

Takes and comping, part two: the rest of the manual's Assembling Operations and Assembling a Perfect Take.

- **The COMP tool, all of it:**
  - **Ctrl-click and hold:** audition. Plays from there, only this track (on a lane: only that lane), until you let go; then back to where you were. The song isn't changed (the manual's Speaker tool).
  - **Drag a split** (where two takes meet) left or right: it moves on every take cut there, so your comp's boundary moves as one.
  - **Drag a take's edge:** every take with that start or end is resized together. It's held so it never runs into another take on its lane, shortens a take to nothing, or runs past the end of its recording.
  - **Alt-click:** every take on the track is cut there (the Comp tool works on all lanes at once).
  - **Drag on the track's own row:** the takes stacked there move together.
- **Slip Event** (Alt+Shift-drag a take, with SELECT or COMP): what plays inside the take slides earlier or later while the take stays put, for fixing the timing of a part-take. Audio stays within its recording.
- **The comp handle:** a small tab on the lower edge of any take that overlaps another. With LANES on, a click brings that take to the front (again: back). With lanes hidden, it opens the list of stacked takes to choose from (the manual's Handling Overlapping Audio).
- **When the comp is done** (right-click a take):
  - **Bounce Selection** (audio): what's heard of the selected takes becomes one new clip, written to a new file in the song's audio folder, fades included.
  - **Bounce MIDI:** the heard notes of the selected takes become one part.
  - **Delete Overlaps:** of the selected takes only what's heard stays, all on one lane.
  - **Merge MIDI in Loop:** the heard MIDI between the locators goes onto a new track (a copy of this one, same instrument).
- **Honestly:**
  - Our choices:
    - the edge and split drags snap to the grid (SNAP off: free);
    - Ctrl in COMP is audition, so it doesn't also turn snapping off;
    - the Slip drag snaps its amount to the grid;
    - a bounced clip is a 32-bit file.
  - Not built: gluing splits by double-clicking a range (bringing a range to the front glues already), auto fades and crossfades between comped takes (the manual suggests them after comping; not in PR7-S yet), Track Versions (you said you didn't want them).
  - Checked with test recordings and real mouse drags in code, not by ear with your guitar takes.

## 0.29.0

Takes and comping, part one (the owner's last item; the manual's Lanes, Takes, and Overlapping Events and Assembling a Perfect Take).

- **Takes on lanes:** a track's parts now sit on lanes. **LANES** on a track's row (or its right-click menu: Show Lanes) shows each lane under it, with an empty one at the bottom to drag a take onto. The track's own row then shows what's heard: the comp.
- **One clip at a time on an audio track** (the manual's rule): where audio clips overlap, only the one in front plays. Until now they all played together. **Songs with overlapping clips will sound different:** the clip added last is in front, and you can bring another forward with To Front.
- **To Front:** right-click a part. Audio: the clip comes to the front. MIDI (overlapping parts all play): the part is unmuted and the ones it overlaps on other lanes are muted.
- **The COMP tool** (in TOOLS, after SELECT):
  - Click a take on a lane: it comes to the front. Click it again: the take it hid comes back.
  - Drag across a lane: every take is cut there and that stretch of this lane comes to the front. Pieces of the same recording that meet are joined again.
  - Shift-click selects, Alt-click splits, and on the track's own row it moves parts as SELECT does.
- **Drag a take to another lane** (SELECT or COMP on the track's row).
- **Lane solo:** S on a lane's row. Only that lane is heard; solo the track too to hear it alone.
- **Record modes** (right-click REC):
  - Audio:
    - **Keep History** (the default, as the manual's): what's there stays, and each take goes on a lane.
    - **Cycle History + Replace:** the recording replaces what's there, and every lap of a cycle is kept.
    - **Replace:** only the last take is kept, in place of what was there.
  - In a cycle, **every lap is now a take of its own on its own lane**, the last one in front. Before, only the last complete lap was kept. A last lap stopped part-way is kept if a beat or more was played.
  - MIDI:
    - **New Parts:** the new part goes beside what's there.
    - **Merge:** the new notes go into the part that's there.
    - **Replace:** what was there in the recording's stretch goes.
  - MIDI in a cycle:
    - **Mix:** as before.
    - **Overwrite:** playing in a lap replaces what earlier laps left from that point on.
    - **Keep Last:** the last lap played through to its end.
    - **Stacked:** each lap a part on its own lane, all but the last muted.
    - **Mix-Stacked:** the same, none muted.
- **Clean Up Lanes** (track or part menu): what isn't heard is removed (audio: the hidden stretches; MIDI: muted parts under heard ones) and empty lanes go. **Create Tracks from Lanes** (track menu): each lane after the first becomes a track of its own.
- **Honestly:**
  - Not in this release, coming in the next:
    - auditioning with Ctrl in COMP (the manual's speaker);
    - the comp handle on a take's lower edge;
    - dragging a split between takes;
    - constrained resizing and Slip Event in COMP;
    - Bounce and Delete Overlaps.
  - Not built: Track Versions (you said you didn't want them).
  - Our choices, not the manual's:
    - Show Lanes turns itself on when a recording stacks takes (in the manual you click it);
    - the record modes are saved with the song;
    - each audio lap is a clip of its own (where the manual makes one event with regions);
    - clicking a heard audio take again brings back the one it hid.
  - Checked with test recordings rendered in code, not with a real guitar through your interface.

## 0.28.0

The Automation panel (F6), the rest of automation as the manual has it (the owner asked for all of it).

- **The panel** (F6, or the key command Open/Close Automation Panel): **READ** and **WRITE** for every track, **SUSPEND** (all reading and writing), the mode, **TRIM**, **FUNCTIONS**; then **FILL**, **SUSPEND READ**, **SUSPEND WRITE**, **SHOW**; and a **SETTINGS** tab. Everything in it is saved with the song.
- **The modes:** **Touch** (as before: it writes while you hold a control, and goes back to what was there when you let go), **Auto-Latch** (let go, and its last value goes on being written until you stop, the cycle comes round, or W goes off), **Cross-Over** (as Auto-Latch; touch it again and move it back across the old curve, and the pass ends where it crosses, with no jump). On/off switches (mute) always latch, as the manual says.
- **Fill** (what happens when a pass ends): **To Punch** (the value you ended on, from where you started: what you did while searching for it is gone), **To Start** (from the song's start), **To End** (to the end, no return), **Loop** (between the locators), **Gaps** (virgin territory's gaps filled). A click: once, for the next pass; a second click: locked, every pass; a third: off.
- **Suspend Read / Write** by kind: volume, pan, mute, sends, plug-ins (SET ALL): a suspended read leaves the control where you put it by hand; a suspended write keeps it out of a pass (the manual's example: mute your tracks to listen without the mutes being written).
- **Trim** (volume and send levels): with TRIM on, a pass (or editing the lane) writes a **trim curve** on top of the automation, up or down to 12 dB, keeping the automation as it was. The lane shows the automation light, what plays darker, and the trim curve. **Freeze Trim** (functions menu, a lane's menu, or by itself: on pass end, or on leaving trim mode) turns it into the automation.
- **Virgin territory** (SETTINGS): no curve before a lane's first point or after its last, and **gaps** (the control stays as you set it there). Deleting points makes a gap; a point can be a **terminator** (the lane's menu: a gap after it). Fill Gaps (the functions) fills them.
- **Functions:** Delete All Automation in Project, of the Selected Tracks, in Range (the locators); Fill Gaps on Selected Tracks (with its section's value, or the control's value now); Freeze All Trim / Freeze Trim of Selected Tracks; Copy and Paste Automation of All / Selected Tracks.
- **Show:** every track's VOLUME, PAN, MUTE, SENDS or PLUG-INS lanes (USED ONLY: only those with automation), SHOW USED, HIDE ALL.
- **Settings:** Use Virgin Territory, Continue Writing on Transport Jump (a jump starts a new pass instead of ending writing), Reveal Parameter on Write (the lane opens when it's written), Return Time (Touch's way back, 0 to 1000 ms), Reduction Level (how much a pass is thinned: 0% only repeats; the manual's default 50%), Freeze Trim.
- **Key commands** (KEYS, Automation): the three modes, Trim, Suspend All, Fill To End / To Punch / Loop: for the Stream Deck.
- **Honestly:** not built: Spike Detection Range, the Last Touched Parameter options, Show Data on Tracks, the panel in the right zone (a window here), drawing with Fill (fills act on passes, not on drawing), a mode key on the toolbar (the header has no room left at the smallest window: F6 and the key commands instead), the per-track automation mode. Trim's range (12 dB either way) is our choice. Checked with test passes written by the code, not with your hands on a controller.

## 0.27.0

Automation editing, the first part of automation as the manual has it (the owner asked: type a node's value, select several nodes, and everything else; the Automation panel's modes, Trim, Fill and Suspend come next, in 0.28.0).

- **Typing a value (the owner asked):** double-click a point on an automation lane: a box with its **VALUE** as its control reads it (volume and sends in dB: -6, +3 dB, -inf; pan L30 / C / R20; mute ON / OFF; a plug-in's knob in %) and **AT** where it is (bar.beat.16th.tick). Enter or SET. With several points selected, all of them take the value. Also in the lane's right-click menu: Type a Value.
- **Selecting several points (the owner asked):** Shift-click or **Ctrl-click** adds a point to the selection (or takes it out); drag a box round several (with Shift or Ctrl held, added to what's selected); the lane's menu has Select All Events.
- **The Automation Event Editor** (the manual's): two or more points selected on a ramp lane get a box with handles. The top edge moves them all up or down; the top's middle scales them; the top corners tilt the left or right end (Alt: compress it); the right edge's middle scales them round the lane's middle (Alt: round their own middle); the bottom edge stretches them along the song.
- **Curved ramps** (the manual's Bézier curves): hover over a ramp's middle and a handle appears; drag it up or down to bend the ramp into a curve; double-click the handle (or the menu's Straighten the Selected Ramps) to make it straight again. Playback follows the curve.
- **Quick vertical scaling** (the manual's): at the lane's top edge over a ramp, a small handle scales that ramp's two points.
- **The tools on a lane:** DRAW draws points, ERASE removes the points it's dragged across, and a new **LINE** tool (in the tools row, after DRAW; click it again for its shapes) draws a **Line** (a ramp), a **Parabola** (Ctrl: curved the other way), a **Sine**, **Triangle** or **Square** (one cycle per grid step, swinging round where you start, as far as you drag).
- **Copy and paste automation** (the manual's Copy Automation to Other Tracks; the lane's right-click menu): copy what's between the locators, of all tracks, the selected tracks, or this parameter, and paste it between the locators somewhere else: all tracks onto the same tracks, the selected tracks onto other selected tracks in order, a parameter onto another lane. What was there is replaced; a shorter range cuts it, a longer one holds the last value to the right locator; the curve either side carries on. One undo step.
- **Also in the lane's menu:** Show All Used Automation, Remove Unused Parameters.
- **Honestly:** the curves are our shape (a power curve between the two points), drawn and played the same, rather than a true Bézier; LINE has no key (the manual gives it none); the event editor works on one lane at a time (the manual's Ctrl for several tracks isn't built), and selecting points with the RANGE tool isn't either. On the wide layout the tools' keys are a little narrower so ten fit where nine did. A MediaBay test that depends on timing failed once here and passed on every rerun; I'm watching it. Next (0.28.0): the Automation panel (F6): Touch, Auto-Latch and Cross-Over, Trim, the Fill options, Suspend Read/Write, Show, its functions, virgin territory and its settings.

## 0.26.0

The drum editor, with drum maps (the owner asked: a drum editor with the map built in that says what drum each note plays; as the manual's Drum Editor and Drum Maps).

- **DRUMS** (in the MIDI editor's panel) turns the editor into the drum editor: the piano gives way to the **drum sound list**, a row per drum with its note and its **name** (BASS DRUM 1, ACOUSTIC SNARE, CLOSED HI-HAT...), in the map's order. Hits are drawn as **diamonds**; LENGTHS draws them as boxes as long as they are instead. The editor opens on the first drum the part plays.
- **The GM Map is built in:** the General MIDI drum kit's names (35 Acoustic Bass Drum to 81 Open Triangle, plus General MIDI 2's extra sounds). Choosing DRUMS on a track with no map gives it the GM Map; choosing a map for a track turns the drum editor on by itself (the manual's "Use Drum Editor when Drum Map is assigned").
- **Your kits' maps:** MAP (in the panel) and **DRUMS** in the Inspector's Routing choose the track's map: the GM Map, the song's maps, or any **.drm** drum map file in **Documents/Paragon PR7-S/Drum Maps** (Open the Drum Map Folder shows it). **Load a Drum Map (.drm)** reads the drum map files the other DAW uses, which drum instruments such as Superior Drummer, EZdrummer or Addictive Drums can export (check your instrument's mapping page); Save as a .drm writes one.
- **The drum list:** click a drum to hear it; **M** mutes it (its hits go hollow and silent); double-click its name to rename it; right-click for Select All Notes of This Sound, its I-note, O-note and channel, and which drums are listed (the named ones and those with hits, only those with hits, or all 128).
- **The drumstick** (DRAW in the drum editor): a click puts a hit on the grid step; dragging right puts a hit on every step (the manual's Inserting Multiple Drum Note Events). Moving hits up and down moves them from drum to drum along the list (Up and Down too).
- **What the map does when playing** (the manual's I-notes and O-notes): each drum is sent to the instrument as its **O-note** (so a pattern written for one kit plays the right drums on another: change the map, not the notes), on its own **channel** if it has one, and **muted** drums are silent. What you play in goes through the **I-notes**: the key set for a drum plays and records that drum.
- **Drum Map Setup** (from MAP, the drum list's menu or the Inspector): the song's maps (NEW MAP, NEW COPY, REMOVE, LOAD, SAVE, rename), each drum's name, I-note, O-note, channel and mute, the list's order (UP / DOWN), and FOR THE TRACK. Changes act at once on every track using the map and are saved with the song.
- **The piano roll** names the drums too, when its track has a map (in the panel's foot and on notes wide enough).
- **Honestly:** the .drm reader follows the format as we know it (the files are XML: a list of 128 drums with their I-note, O-note, channel, mute and name, and their order); it's checked with files we made in that layout, not with one exported from another program, so if one of your kit's files doesn't load, send it and I'll fix the reader. Not built: per-drum Snap and Insert Length (the editor's grid is used), the score settings (noteheads, voices, display notes), Create Drum Map from Instrument, O-Note Conversion, Solo Instrument, drum maps on MIDI outputs (instrument tracks only). Not checked by ear here: the mapping is checked to the note with a test instrument.

## 0.25.0

MIDI controller lanes in the MIDI editor (the owner asked; as the manual's Controller Display): modulation, pitchbend, expression, sustain, any of the 128 controllers, aftertouch, poly pressure and program changes, drawn, edited, played, recorded and imported.

- **Lanes under the notes:** the velocity lane is now one lane among several. **LANES** (in the editor's panel) adds one (Create Controller Lane: the most used first, Modulation, Pitchbend, Expression, Volume, Sustain, Pan, Cutoff..., then all 128 by number, Aftertouch, Program Change, Poly Pressure), shows a lane for every kind the part already has (Show Used Controllers), goes back to velocity alone (Show Velocity Lane Only) or hides them all. Each track keeps its own lanes, saved with the song. Drag the line above the lanes to make them taller.
- **Each lane's name** (at its left) opens its menu: what it shows, Select All Events on Lane, Remove This Lane, Cut / Copy / Paste / Paste at Origin, the selected events' curve (step or ramp), Type a Value. "(USED)" marks the kinds that already have events. Above the name: the value at the playhead.
- **Drawing:** DRAW clicks an event onto the grid step (Ctrl: anywhere), or draws a curve as you drag. ERASE clicks or drags across events. SELECT with Alt draws too.
- **LINE** (a new tool in the panel; click it again for its modes): **Line** (as a ramp, only its two ends), **Parabola** (Ctrl: curved the other way), **Sine**, **Triangle** and **Square** (one period a grid step, swinging round where you start the drag, as high as you drag; Ctrl: the other phase), **Paint** (freehand). On the velocity lane it sets the notes' velocities along the line (the selected notes, when some are).
- **Selecting and editing:** SELECT clicks an event (Shift or Ctrl: add or remove), drags a box round a group, drags events in time and value. Two or more selected get the same handles as the velocities: tilt either end, scale, move, squash towards their middle. Delete removes them; Ctrl+C / X / V copy, cut and paste them (at the playhead, onto the lane last clicked: another controller's lane takes them as its own).
- **Typing a value (the owner asked):** double-click an event: type its value as the lane shows it (64; pitchbend +4096 or in semitones, "2st"; pan L12 / C / R12; sustain ON / OFF), where it is (bar.beat.16th.tick) and whether it ramps. With several selected, all of them get the value. The panel's foot shows the selected event.
- **Steps or ramps:** new events ramp to the next by default (LANES > Type of New Controller Events: Ramp or Step). Bank select, sustain, the RPN/NRPN numbers, the mode messages and program changes are always steps (the manual's list).
- **Pitchbend's grid:** the pitchbend lane's menu shows a semitone grid and snaps to it (Snap Pitchbend Events), with its range up and down (1 to 96 semitones, 2 at first, kept per track). Set your instrument's bend range to match.
- **Playing:** each event at its beat on the track's MIDI channel, before a note at the same beat (so a note starts already bent). A ramp is sent as a run of values. **Chasing:** pressing PLAY, jumping, or the cycle coming round first sends each controller's value there, so a sound starts with the pedal, the bend and the controllers it has at that place. **Stopping** puts the bend back to the middle and lifts the sustain pedal (nothing rings on or stays out of tune).
- **Recording:** what you play on the mod wheel, the bend, the pedal and aftertouch goes into the part with the notes (a part with only controllers is kept too). In a cycle, each controller keeps the last pass you played it in.
- **MIDI files** bring their controllers in (CCs, pitchbend, aftertouch, poly pressure, program changes). **Split and Glue** carry them; a ramp cut in two still gets where it was going.
- **Honestly:** not built from the manual's chapter: SysEx, articulations and dynamics lanes, note-off velocity, velocity variance and play probability, Bézier curves (ramps are straight), Auto Select Controllers (moving notes doesn't move their controllers), lane presets, the MIDI Controller Setup dialog (every controller is offered instead), and automation tracks for MIDI controllers (the next releases' automation work). Moving notes with the keyboard doesn't move controllers. No default key for LINE (the manual gives it none we could find): give it one in KEYS if you like. Not checked by ear here: the playing and the chasing are checked to the sample with a test instrument, not with your Kontakt or Shreddage.

## 0.24.0

VST presets in the MediaBay and the Media rack (the third of the three additions the owner chose): your Shreddage, Kontakt or PR7 presets found, tagged and loaded like any other media.

- **VST PRESET** is a new kind of file in the MediaBay (`.vstpreset`, the VST3 preset files plug-ins save, usually in "VST3 Presets" folders). Scanned like the rest: tick the folder holding them in the FILE BROWSER. Each shows its own name (from inside the file), its plug-in (in FORMAT), and the tags it carries: many presets say their instrument (Guitar / Rhythm), style (Metal / Djent) and character, and those become its tags (yours always win, as before).
- **PRESETS** (the type key, and the Media rack's Presets page) now shows both kinds: track presets and VST presets.
- **Double-click or USE IT:** an instrument's preset makes a new instrument track with that plug-in and the preset loaded, named after the preset; an effect's preset makes a new FX channel with it.
- **Drag onto a track:** an instrument's preset onto an instrument track changes its instrument to that plug-in with the preset (or, when it's already that plug-in, just loads the preset into it); an effect's preset loads into that effect when the track has it, otherwise it's added to the track's inserts. Onto a track it can't go on: a new track, as a double-click.
- **The Media rack:** right-click a VST preset: Add a Track with It, or Load on the selected track (or on the master, for an effect's preset).
- **Its plug-in** is found among your scanned plug-ins by the preset's plug-in id (as the plug-in reports it), else by its name; when it isn't scanned, the message says which plug-in it needs (PLUGINS > SCAN / OPTIONS).
- **Honestly:** the preset is loaded as the plug-in's whole state, as the VST3 standard does; a few plug-ins keep their sounds outside their presets (some samplers ask for their library again). Not checked here with real plug-ins (none can run in the cloud tests): checked with made-up presets, read and matched exactly as the real ones are. No preview for presets yet (the manual plays a few notes through the instrument: a later step); no FX-chain or strip presets (the studio doesn't have them).

## 0.23.0

The MediaBay's previews in time with the song (the second of the three additions the owner chose), as the manual's Audio Files Previewer.

- **LINK TEMPO:** a loop is stretched to the song's tempo at the playhead, keeping its pitch: a 140 BPM riff previews at your song's 120. It needs the loop's tempo (from its name, its loop info or your tag); one-shots and files with no tempo play as they are.
- **WAIT FOR PLAY:** the preview starts and stops with the song. With LINK TEMPO too, a loop **locks to the song's bars** from the left locator (put the left locator on a bar's start, as the manual says), and keeps going round in time, the cycle included: pick loops one after another while the song plays and each one drops in on the beat. Waiting, the previewer says so.
- **TRANSPOSE:** up or down to 12 semitones. **TO KEY:** moves the preview to a root key, the short way (a loop in A minor to C: up three; to E: down five), when the file's key is known.
- **1/2X and 2X:** half or double speed, the pitch kept.
- **Where:** in the MediaBay window's previewer (LINK TEMPO, WAIT FOR PLAY, 1/2X, 2X, TRANSPOSE, TO KEY) and in the Media rack's (LINK, WAIT, and PITCH for the rest). They share one set of options, kept for next time. A sound being heard is heard again with a change at once.
- **MIDI files** take the transposition and the speed too (they always played at the song's tempo).
- **The stretching** is done by Signalsmith Stretch (an open-source library, MIT licence, now part of the build), on the whole sound before it plays, so nothing heavy runs while the audio does.
- **Honestly:** the stretch follows the tempo at the playhead when you press PLAY (a tempo track's later changes aren't followed while it plays); files longer than 90 seconds play unstretched; the beat lock assumes the loop is a whole number of beats (it rounds to the nearest when the length is that close); not built: Link to Transpose Track (the studio has no transpose track yet), tapemachine style, and putting a stretched loop into the song stretched (it goes in as the file is: that needs audio that follows the tempo, a later release).

## 0.22.2

Two things the owner asked for: the MediaBay opens where you left it, and it reads tempo and key from inside your files (the first of the three additions the owner chose: this one, then previews in time with the song, then plug-in presets).

- **The MediaBay opens where you left it** (the owner's report: every time it opened, the folder tree was back to the start). The folders you had open in the FILE BROWSER are open again, the folder you'd chosen is chosen again (scrolled to), and the results show its files. Kept in the settings, so it holds after closing the studio too.
- **Tempo and key from inside the files**, not only from their names:
  - **WAV loops with ACID info** (most commercial loop packs): the tempo, the length in beats and the root note. **AIFF Apple loops:** the beats, the root note, and whether it's major or minor. A loop without a tempo but with its beats gets its tempo worked out from its length. One-shots (a kick, a hit) show no tempo.
  - **What wins:** your own tempo and key first; then for tempo the file's loop info, then the name's; for key the name's (a name like "Riff_Em" says minor), then the file's root note (ACID doesn't say major or minor: the key shows as the plain letter, "A").
  - **Tags the other DAW's MediaBay wrote into WAV files** (in their iXML): category and sub category, style and sub style, character, tempo, key and comment become the file's tags here the first time it's read, so loops you tagged there arrive tagged. Yours always win: a tag you change stays as you set it.
  - **A WAV's description, genre, comments and keywords** are searched too (a pack's "Djent" genre finds its loops).
  - Files the MediaBay already knew are read again once, so your scanned library gets all this without anything to do (the scan runs in the background, as usual).
- **Honestly:** the other DAW doesn't publish the names of the tags it writes into files; ours reads any of its attributes whose names hold "Category", "Style", "Character", "Tempo", "Key" or "Comment", which is our best reading of them (checked against the layout its files use, not against your own files yet). MP3 and FLAC files' tags aren't read; nothing is ever written into your files.

## 0.22.1

The MediaBay's folder tree (the owner's screenshot of the other DAW's: the File Browser with its folders and subfolders, each with a box to scan it).

- **FILE BROWSER** takes LOCATIONS' place at the left of the MediaBay window: a tree of folders. Its roots: **SCANNED FOLDERS** (what you've ticked, at a glance: our addition), **FAVORITES** (the same favorites as the Media rack's), **THIS COMPUTER** (Home, Desktop, Documents and every drive) and **USER CONTENT** (the Paragon PR7-S folder). The arrow opens a folder (its subfolders are read then); double-clicking a folder opens it too.
- **The box beside each folder scans it**, as the manual's Scanning Folders: a **tick** means it and all its subfolders are scanned; a **square** means some of it is (a subfolder left out, or only a subfolder ticked); **empty** means none of it. Tick a folder deep in a drive (F:\Samples\GHOSTHACK) and only that folder is scanned; untick one subfolder inside a scanned folder and only that one is left out, its files leaving the results at once (their ratings and tags kept).
- **Click a folder** to see its files in the results (with SUBFOLDERS lit, its subfolders' files too); click a root heading for every scanned file. A folder that isn't scanned says so in the title line.
- **Folder colours:** pearl white when scanned, dim when not, the accent colour while a scan is running.
- **Right-click a folder:** Scan This Folder, Don't Scan This Folder, **Refresh Views** (its subfolders read again and a rescan, the manual's way to see files added while the studio was closed), Add Favorite.
- **ADD FOLDER...** (a folder picked from the system's chooser, for ones the tree can't reach easily) and **REFRESH** (the selected folder's Refresh Views) under the tree.
- A favorite added in the MediaBay window shows in the Media rack too.
- **Honestly:** our design where the manual leaves room: SCANNED FOLDERS is our root (the manual's has VST Sound and Factory Content instead; the studio has neither); left-out folders are remembered in MediaBay.xml; the arrow shows on every folder until it's opened (reading every folder's subfolders up front would be slow on big drives).

## 0.22.0

The Media rack (the owner asked for 0.22.0 as planned: the manual's Media Rack in the Right Zone), the last of the MediaBay's three parts: your sounds, instruments, effects and presets in a panel at the right of the arrangement, so you can see your tracks while you drag things into the song.

- **Ctrl+Alt+R** shows or hides it (the manual's Show/Hide Right Zone key; also IMPORT > Media Rack, and in KEYS as Show/Hide Right Zone). It runs the whole height on the right, as the Inspector does on the left; drag its left edge to make it wider or narrower. It stays shown (or hidden) for next time.
- **HOME** has the manual's tiles: **VST INSTRUMENTS** (the studio's synth and yours, by category or by maker), **VST EFFECTS**, **LOOPS & SAMPLES** (the audio and MIDI files in the MediaBay's folders), **PRESETS** (your track presets), **FAVORITES** and **FILE BROWSER**. BACK and HOME find your way back; the address line shows where you are.
- **Search** at the top looks through the page (on HOME: every file), by name or by your tags. **ALL** shows every result.
- **Results pages** have the type keys (AUDIO, MIDI, PRESETS, SONGS), SHUFFLE, and **FILTER**: two attribute filter columns (CATEGORY and STYLE at first; click a title for another), as in the MediaBay window. **CLEAR** lights up while a filter is set. Each file shows its type, tempo, key, category and style.
- **FAVORITES:** ADD FAVORITE picks a folder; it becomes a tile, and its files go into the MediaBay (as the manual's). Click a tile for its files; right-click to delete the favorite (the folder stays).
- **FILE BROWSER:** your favorites, your home folder, desktop and drives, and the Paragon PR7-S folder. Double-click folders to go in (UP to come out); only media files are listed. ADD FAVORITE takes the selected folder (or the one you're in); right-click a folder for it too.
- **The previewer** at the bottom: PLAY / STOP and AUTO PLAY, with the sound's shape and playhead (MIDI through the selected track's instrument).
- **Into the song:** double-click, or drag onto the track list or the arrangement. An **instrument** makes a new instrument track with it; an **effect** a new FX channel (right-click an effect to insert it on the selected track or the master instead; right-click an instrument to change the selected track's instrument). Audio and MIDI land as from the MediaBay window. A **track preset** dropped on a track of its kind is applied to it (the manual's Applying Track Presets); dropped anywhere else it makes a new track.
- **Honestly:** our version of the manual's rack. Only the MEDIA tab (no VSTi rack, control room or meter tabs), no plug-in pictures, collections or Plug-in Manager, no content sets, one Presets page for track presets (no strip, FX chain or pattern presets: the studio doesn't have them), and effects dropped on the Inspector's or mixer's insert slots aren't taken yet (right-click > Insert on... does it).

## 0.21.1

Tags for the MediaBay (the owner asked for 0.21.1 as planned: the manual's Attribute Inspector and Attribute Filter), so you can find a sound by what it is, not only by its name.

- **The attribute inspector** (at the right; INSPECTOR in the title row shows or hides it): the selected files' attributes in groups. MEDIA shows what the files are (name, type, length, format, size, date, folder). MUSICAL holds your tags: **Category** and **Sub Category** (Guitar / Riff, Drums / Kick...), **Style** and **Sub Style** (Metal / Djent...), **Character**, **Tempo** and **Key**. INFO holds the **Rating** and a **Comment**. YOUR ATTRIBUTES holds the ones you add.
- **Several files at once:** select them in the results (Shift- or Ctrl-click), then click a value: it's set on all of them. Where they differ the inspector says (MIXED). Right-click a value: Remove Attribute.
- **Clicking a value:** Category and Style open their lists; Sub Category and Sub Style list only the subs of the files' category or style (as the manual's: they're linked; a new category drops a sub that isn't its own). "Add a category..." puts your own value in the list (and a sub under it), then sets it. Character opens pairs of opposites (Clean / Distorted, Dark / Bright, Tight / Loose, Calm / Aggressive...): one side of each, or neither. Key opens the 24 keys; Tempo and Comment ask for text; the stars set the rating.
- **Your tempo and key** win over what the name says; remove them and the name's are back.
- **User attributes** (+ USER ATTRIBUTE): an attribute of your own, holding text, a number (with the decimals you choose) or yes/no ("Session", "Strings", "Used in a song"). Right-click its name in the inspector to delete it from every file.
- **DYNAMIC / DEFINED:** only the attributes the selected files have, or all of them.
- **The attribute filter** (above the results; FILTERS shows or hides it): four columns, CATEGORY, SUB CATEGORY, STYLE and CHARACTER at first; click a column's title for another attribute (key, tempo, rating, or one of yours). Each lists the values your files have with how many files have each. Click a value to see only those files, click it again for all; **Ctrl-click** another value in the same column for either one. Columns work together, and the sub category column shows only the chosen categories' subs. Character values always all apply (as the manual says). RESET clears them.
- **The results** have CATEGORY, STYLE and CHARACTER columns (sort by category or style), and the **search** looks in your tags too ("djent", "aggressive", a comment's words).
- **Honestly:** our design where it differs from the manual. Tags are kept in the MediaBay's own file (MediaBay.xml beside the settings), **not written into your audio files**: your samples stay exactly as they are, but the tags don't travel with a file copied to another computer. The lists of categories, styles and characters are our own words (add yours). Not here: the Defined attributes' configuration mode (which attributes show per media type), editing values directly in the results list, the logical filter, write protection.

## 0.21.0

The MediaBay (the owner asked: as the other DAW's MediaBay). The first part of three, as agreed: the MediaBay window now; tags and the attribute inspector next (0.21.1); the Media rack docked at the right of the project window after (0.22.0).

- **F5 opens it** (or IMPORT > MediaBay...). A window of its own, kept where you put it.
- **LOCATIONS:** the folders it scans for media, each with its subfolders. The first time, your Documents' Paragon PR7-S folder (your songs and track presets) is in; ADD FOLDER... for your sample libraries, REMOVE to stop scanning one. Click one to see only its files (SUBFOLDERS: with or without its subfolders), or ALL LOCATIONS. Scanning runs in the background and **waits while the song plays or records**, as the manual's does; RESCAN looks again for new, changed and removed files (unchanged files aren't read again). What it found, and your ratings, are kept in MediaBay.xml beside the settings, so it opens straight away next time.
- **The results:** audio files (WAV, AIFF, FLAC, Ogg, MP3), MIDI files, track presets and songs, with their rating, name, type, length (MIDI: bars), tempo, key, format (sample rate and mono/stereo; MIDI: its notes), folder, size and date. Click a heading to sort. Tempo and key come from the file's name ("Drop A Chug 140bpm", "Riff Am", "Pad F#m"; a MIDI file's own tempo if its name has none).
- **Finding things:** the search box looks in the name, the folder, the type, the tempo and the key, with the manual's boolean search: words all found (a space, "and" or +), either ("or" or a comma), none ("not" or a minus at a word's start), parentheses, and "a phrase" in quotation marks. For example: `drum (kick, snare) -808`. AUDIO, MIDI, PRESETS and SONGS show only those types (none lit: all). The rating filter shows files rated that or better. SHUFFLE mixes the list; RESET clears the filters.
- **Rating:** click a star in the first column (the same star again: none).
- **The previewer:** select a file and PLAY. Audio plays over the output whether the song plays or not, at the previewer's LEVEL, with its shape drawn and a playhead; CYCLE loops it; AUTO PLAY plays each file as you select it. MIDI files play through the selected track's instrument (your guitar VST if it's selected) at the song's tempo.
- **Into the song:** double-click (or USE IT): audio onto a new audio track at the playhead, a MIDI file onto a new instrument track, a track preset as a new track, a song opened (after asking about unsaved changes). Or **drag** files from the list onto the arrangement: they land as files dragged from Explorer do, snapped, on the track under them (a MIDI file onto an instrument track, lit in the gradient while you drag).
- **Honestly:** our own design where the manual leaves room: the locations are whole folders, not a tree of ticked subfolders; tempo and key come from names, not from listening to the audio. The previewer doesn't stretch audio to the song's tempo (Link to Project Tempo needs time stretching, which the studio doesn't have yet), nor follow a transpose track, nor play at half or double speed; the level applies to MIDI previews only through their velocities. Not yet: tags, categories and the attribute inspector (0.21.1), the logical and attribute filters, plug-in presets (.vstpreset), the docked Media rack (0.22.0), Wait for Project Play.

## 0.20.2

- **IDEAS from the chord pads** (the owner looked for the piano and guitar parts in the pads and couldn't find them). The pads' toolbar has an **IDEAS** key on its second row, after FROM CHORD TRACK: it opens the IDEAS window (piano, guitar and bass parts, VELOCITIES, TUNING, HUMANIZE) for the chord track's chords, those in the cycle when it's on, else all of them. The PLAYER menu's old "(Piano and guitar players: a later release)" line pointed the wrong way: it's now "Piano, Guitar and Bass Ideas..." and opens IDEAS too.
- **Where IDEAS works from:** the chords on the **chord track**. With chords only on the pads, put them on the chord track first: drag pads onto the chord lane, double-click a popular progression in the circle panel, or right-click a progression > Ideas for It (that does both at once).
- **Honestly:** the pads' PLAYER menu is still the basic close-chord player (the pads' own sound when you press them); the piano and guitar parts live in IDEAS as parts you add, not as a way the pads play.

## 0.20.1

A key for Humanize, and its settings in the Hub (the owner asked).

- **Alt+H humanizes.** Humanize is now a key command (KEYS, MIDI > Humanize), on Alt+H to start (H for humanize; plain H is still zoom). With notes selected in the MIDI editor it loosens them; otherwise it loosens **every note of the parts selected in the arrangement** (whole parts, which 0.20.0 couldn't do). One undo step either way. Like any command it can be put on a Stream Deck button or in a macro.
- **HUMANIZE in the Hub.** HUB SETTINGS has a HUMANIZE section: the key (SET KEY, then press the key you want, with Ctrl, Alt or Shift as you like; Escape cancels; CLEAR for none), AMOUNT (5-100%) and "Keep velocities in their layers". It's the same key as in KEYS (change it in either and the other shows it) and the same amount and layers as the MIDI editor's HUMANIZE SET (its key follows the amount).
- **Honestly:** a key set in the Hub that another command already had is taken from that command, as KEYS does; check KEYS if a key you used for something else stops working. The IDEAS window keeps its own HUMANIZE amount (it loosens the ideas before you add them), separate from this one.

## 0.20.0

Humanize, in the IDEAS window and the MIDI editor (the owner asked): small, controlled differences in timing, velocity and length so parts sound played rather than programmed.

- **How it loosens a part.**
  - **Timing:** each note lands up to 12 ms early or late at full amount. It's in milliseconds, as a player's timing is, not a fraction of the beat. Small moves are likely and big ones rare.
  - **Downbeats move least:** a bar's first beat moves least (a third as much), the other beats a little more, and the notes between them most. Players lock the "one", so it sounds played, not sloppy.
  - **Chords stay chords:** notes that start together (a chord, or a strum's six strings) move as one, and a strum's speed varies a little from strum to strum.
  - **Velocity:** up to 10 softer or harder, **always inside its layer.** With your Shreddage layout a palm mute stays a palm mute (1-59), a sustain stays a sustain (60-119), a rake stays a rake (120-126) and a pinch harmonic stays exactly 127.
  - **Length:** up to 12% longer or shorter (how soon a palm mute is choked, for instance).
- **In IDEAS:** HUMANIZE in the header (every tab) shows the amount ("HUMANIZE OFF" to start, so nothing changes until you turn it up) and opens a panel with AMOUNT (0-100%) and FEEL. FEEL gives each part a lean, growing with the amount: rhythm guitar and bass push slightly ahead of the beat (up to 3 ms), leads and melodies lay back slightly behind it (up to 5 ms), piano sits on it. Each idea is loosened its own way but always the same way, so what HEAR plays is exactly what USE IT adds; MORE IDEAS deals new performances too.
- **In the MIDI editor:** HUMANIZE 50% under the LOW/MID/HIGH velocity keys loosens the selected notes. It works on anything (parts you played in, imported or drew), one undo step each time, and the notes stay selected so you can press it again to loosen further. HUMANIZE SET (the arrow) chooses the amount (10/25/50/75/100%) and "Keep velocities in their layers" (on at first; turn it off for a piano or drums, where there are no layers to keep).
- **Honestly:** the rules are our own, from how players play; how much sounds right is for your ears (tight djent chugs want little, strums and leads more). Shreddage already varies its samples on repeated notes (round-robins); humanize adds timing and feel, which round-robins don't. Not yet: a groove taken from a recording, a key for HUMANIZE (it can be given one in KEYS once it's a command), or humanizing a whole part from the arrangement.

## 0.19.3

The guitar ideas' velocities, set by ear (the owner asked, to match them to Shreddage at home without waiting for a new version).

- **VELOCITIES.** The IDEAS window's GUITAR tab has a VELOCITIES key beside TUNING. It opens a panel with the eight velocities the guitar ideas use: palm mute tight / normal / loose, sustain soft / normal / hard, rake, and pinch harmonic, each with its own bar (drag it, or double-click to type a number) and the range Shreddage puts that articulation in beside it. Every change deals the guitar ideas again at once, so you can HEAR a card, move a bar and HEAR it again. RESET (SHREDDAGE) puts back 34 / 44 / 54, 80 / 96 / 110, 123 and 127. Your values are kept with your settings.
- **Nothing slips into another layer.** Where an idea plays a note a little softer or harder than the main sustain value (the notes between a lick's accents, say), it now stays between your SUSTAIN, SOFT and SUSTAIN, HARD, so a sustain range set narrow can't push a note into the palm-mute layer.
- **Honestly:** the panel changes the ideas you add from now on; parts already added keep their velocities (edit those in the MIDI editor's velocity lane). The ranges shown are Shreddage's, as you described them; with another guitar library, set the bars to its layers.

## 0.19.2

Rakes and pinch harmonics apart (the owner's layout for Shreddage: 120-126 rakes, 127 pinch harmonics).

- **Pinch harmonics at 127.** 0.19.1 sent its pinch harmonics at 124, which in this layout is a rake. They're now at 127: the Pedal-point riff's every second bar and the Pentatonic box's last held note.
- **Rakes (123), into the start of a phrase,** as a player rakes into a lick: the Pentatonic box and the Blues scale run rake into the first note of every second bar (bars 1, 3, 5...), the Repeating triplet lick into its very first note. Not in the chord parts (a rake goes into a single note) or the fast picking ideas (it would blur them).
- **Honestly:** 123 is the middle of the rake range; where in 120-126 the library gives its strongest rake is for your ears (say if it should move). Which notes get a rake is our choice; MORE IDEAS doesn't change it.

## 0.19.1

The guitar ideas' velocities in the layout of the owner's guitars (Shreddage Jupiter and Rogue: velocity chooses the articulation; 1-59 palm muting, tighter the lower; 60-119 sustain; 120-127 pinch harmonics and rakes).

- **Palm muting now mutes.** In 0.19.0 the "palm-muted" notes went out at velocity 70 (sustain on Shreddage), and the chugs' accents at 121, which fired a pinch harmonic or rake on every accent. Now: the Palm-muted chugs' chugs at 44 (eighths) or 34 (sixteenths: tighter, as fast chugging is played), their accents open at 110; the Gallop palm muted throughout (the eighth at 54, the two sixteenths at 44; MORE IDEAS' odd variations open each bar's first hit as a ringing chord); the Pedal-point riff's low pedal muted (54 on the bar's first, 34 after), its stabs open at 110.
- **Pinch harmonics where metal uses them.** The Pedal-point riff ends every second bar with a pinch harmonic (124) on the chord's root, and the Pentatonic box's last held note is a pinch-harmonic squeal.
- **Everything else sits in the sustain range:** power chords 96-110, octave chords 84-104, strums 80-96, leads 88-110. Nothing else reaches 120.
- **The preview.** Guitar ideas now preview alone, without the chords underneath: piano chord shapes played on a guitar library smear the riff (HEAR CHORDS still plays the chords). The chords under bass, piano and melody ideas now go out at 64 instead of 57, which was in the palm-mute layers if your guitar track was the selected one.
- **Honestly:** the numbers are chosen for the ranges you gave (each a little inside its range, so it lands in the right layer); I can't hear Shreddage here, so how tight 34 and 44 sound is for your ears; say if they should be tighter or looser. On a guitar library without velocity layers these are only louder and softer notes. The keyswitches still aren't written (the velocity layers do the articulations here); rakes aren't written either (a rake is the strings dragged into a note, and 120-127 on its own would only give the pinch or rake the library picks).

## 0.19.0

Piano and guitar ideas, apart (the owner asked: ideas "geared towards guitars in one category and piano in another", power chords and octave chords as in rock and metal, and leads from the tried and true ways of rock and metal solos; the owner plays Shreddage Jupiter and Rogue, 7-string guitars in drop A).

- **IDEAS, in three tabs.** BASS & MELODY is now IDEAS (the same places open it: the key on the chord track's row, "Piano, Guitar and Bass Ideas..." in the chord lane's menu, a popular progression's menu). Its tabs: **PIANO** (CHORDS and MELODY), **GUITAR** (RHYTHM and LEAD) and **BASS** (the six bass lines across). The tab you used last opens next time. MORE IDEAS deals new ones in every tab.
- **Piano chords (six).** Block chords (each chord voiced to move as little as it can from the last); Broken chords (the classical low-high-middle-high pattern); Ballad arpeggio (the root held low, the chord rising and falling above it on eighths); Stride (bass on one and three, the chord on two and four); Octaves and chords (left-hand octaves, the chord on every beat); Pop pulse (eighth-note chords over the root). Every note is in its chord, with its root at the bottom on each chord's first beat.
- **Guitar rhythm (six).** Power chords (root, fifth and octave: no third, so one shape fits major and minor; on a diminished chord its own flat fifth); Octave chords (root and octave on eighths, higher up the neck); Palm-muted chugs (short, quiet root-and-fifth chugs with the full power chord ringing on the strong beats); Gallop (an eighth and two sixteenths on every beat, the classic heavy metal rhythm); Pedal-point riff (the key's low note chugging under the chord's power chord, as in thrash, djent and metalcore); Open strummed shapes (full chord shapes as a guitar holds them on the top six strings, strummed down, down-up, up-down-up, each string a moment after the last).
- **Guitar lead (six).** Pentatonic box; Blues scale run (triplets through the "blue" note); Repeating triplet lick (a three-note cell a step lower every beat); Descending fours (groups of four sixteenths, each a step lower: a metal sequence); Neoclassical run (up the chord, down the harmonic minor scale, in sixteenths); Tremolo picking (one note picked on every sixteenth, the line moving through the chords). Every bar starts on a note of its chord and the last note lands on the last chord, so the licks resolve.
- **TUNING.** The guitar tab has the guitar's tuning: 7-string drop A (the default: A E A D G B E, lowest A0 with middle C = C3), 7-string standard, 6-string standard, drop D, drop C, 8-string standard and 8-string drop E. No guitar idea plays a note below the lowest string (guitar libraries like Shreddage keep their keyswitches down there, so a note below would switch articulations instead of sounding) or above the top string's 24th fret. Power chords and riffs sit on the lowest strings, as they're played. The tuning is kept with your settings.
- **USE IT onto your track.** When the selected track is an instrument track (your guitar VST, say), USE IT asks: onto that track, or onto a new one. New tracks are named for the part: Piano, Guitar, Lead Guitar, Bass, Melody. One undo step either way.
- **Honestly:** the rules are ours, from common rock, metal and piano practice, not taken from another product; they're starting points to pick from and edit. **No bends, slides or vibrato**: parts don't hold pitch bend yet, so leads are straight notes (a guitar VST's own legato and slide keyswitches still work on what you add). Palm muting is suggested by short, soft notes; whether it sounds muted depends on the guitar VST (Shreddage chooses articulations by velocity and keyswitches; we don't write keyswitches). The preview plays through the selected track's instrument, so select your guitar track to hear the guitar ideas on the guitar. Not yet: writing keyswitches, tablature, drop tunings for bass, drum ideas.

## 0.18.2

- **The drag highlight is stronger, and you set how strong.** The place a dragged-in MIDI file will land now lights at 60% by default (0.18.1's was 35%), with a thicker gradient edge, and the file's notes are drawn inside it in pearl white so you can see what's arriving. The strength is a setting: the Hub's HUB SETTINGS page has DRAG HIGHLIGHT, from 10% (a faint wash) to 100% (solid); the edge thickens with it. It's kept with your settings.

## 0.18.1

Dragging MIDI files onto tracks (the owner's report and asks).

- **A MIDI file dropped on an instrument track lands on that track.** Dragging a .mid from Explorer onto an instrument track made a new track instead: every MIDI drop went through the import that gives each of the file's tracks a new track of its own. Now the file goes onto the instrument track it's dropped on (one that isn't frozen or disabled). A file with several tracks: its first onto that track, the others onto new tracks below. Dropped on an audio track, a channel or below the tracks, it makes new tracks as before.
- **It follows snap.** Where it goes in now follows the snap setting, as moving a part does: with snap on and 1/1, it moves a whole bar at a time as you drag; with 1/4 a beat at a time; with snap off, exactly where you let go. (Before, it always went to the start of the bar under the mouse.) Dropped audio files follow snap the same way.
- **You see where it will land.** While you drag a MIDI file over an instrument track, the place it will land lights up on that track in the family's red, pink and orange gradient, as long as the file, with the file's name in it (and "+N more on new tracks" when the file has several tracks). It moves with the snap as you drag. Over anywhere else nothing lights (it would make new tracks).

## 0.18.0

Bass and melody ideas for your chords (the owner asked: "I select a chord progression and then I get suggestions for bass lines and also for melodies").

- **BASS & MELODY.** Put chords on the chord track (draw them, take a popular progression, or play them in from the pads), then open BASS & MELODY: the key on the chord track's row, "Bass and Melody Ideas..." in the chord lane's right-click menu, or a popular progression's right-click "Bass and Melody Ideas for It" (which puts it on the chord track first). It follows the chords you've selected on the chord track, else those in the cycle when it's on, else all of them, each in the key the chord track has there.
- **Six bass ideas.** Roots; Root and fifth; Driving eighths (the last one leading into the next chord); Octaves; Walking (a note on every beat, through the chord and the key, stepping a half step into each next chord's root); Syncopated (R&B and funk). Each chord starts on its root (or a slash chord's bass note), in a bass range, each root in the octave nearest the one before so the line doesn't jump around.
- **Six melody ideas.** Long tones (one held note a bar, moving as little as it can); Singable (steps through the key, chord notes on the strong beats, rising then falling); Hook (a short motif repeated every bar and bent to fit each chord); Arpeggio; Call and response; Syncopated pop (pushed off the beat, the next chord's note arriving early). Chord notes fall on each bar's first beat, the notes between come from the key, a key note that would rub a half step against the chord is left out (no G over E major in A minor), and the last note lands on the last chord.
- **Hear them, use them.** Each idea is drawn as a little piano roll over the chord names. Click it (or HEAR) to hear it with the chords played softly underneath, at the song's tempo, through the selected track's instrument; HEAR CHORDS plays the chords alone; STOP stops. USE IT puts the idea on a new track as a MIDI part under the chords (one undo step), ready to edit in the MIDI editor. MORE IDEAS deals six new ones of each (the same styles, other choices: up or down, which chord note, the hook's shape).
- **Honestly:** the rules are ours (common pop, rock, R&B and jazz practice), not taken from another product, and good-sounding is a matter of taste: these are starting points to pick from and edit, not finished parts. The preview plays everything through one instrument (the selected track's); the part you add plays through the new track's (the studio's synth, PR7-K). The ideas follow the chord track's key per chord; a progression like Am F C G is read as C major unless you set the scale to A minor on the chord track's scale strip. Not yet: drum ideas, counter-melodies, choosing a register, or ideas from audio.

## 0.17.5

- **The MIDI editor's playhead glides too** (the owner asked). As in the arrangement since 0.17.4: while stopped, a click in the editor's ruler puts the playhead on the grid and it slides there in about a tenth of a second instead of jumping; while playing or recording it stays exactly on the music, and a long jump (more than half the editor's width) goes straight there. The same speed as the arrangement's, so the two move together.

## 0.17.4

The playhead moves with some life (the owner asked: it felt static next to the other DAW's).

- **The playhead glides into place.** While the song is stopped, clicking or dragging in the ruler still puts the playhead on the nearest grid line (the quantize value, as before), but now it slides there quickly, easing in, in about a tenth of a second, instead of jumping. Dragging along the ruler, it steps from grid line to grid line with that same short slide, so you can feel the snapping. While playing or recording it stays exactly on the music (no glide: the timing matters more), and a long jump (Home, or more than half the screen) still goes straight there.
- **A marker shows where a click will land.** Hovering over the lower part of the ruler shows a small pink marker on the grid line where a click would put the playhead. It steps along the grid as the mouse moves. Hold Ctrl to place it freely (no snap), as before; with Ctrl or Alt held for the locators, the marker steps aside.
- Honestly: the glide's speed is our choice (a little under half the way each frame, 60 frames a second), and only the arrangement's playhead glides; the MIDI editor's stays as it was. How it feels can only be judged on your screen.

## 0.17.3

A fix for Change Instrument, a colour menu, and note ticks on the ruler.

- **Change Instrument works again.** Choosing one of your plug-in instruments from a track's menu (the Inspector's instrument key or the track list's right-click) did nothing; only PR7-K worked. The menu numbers its instruments from 100000 up, and the code that runs the choice first asked "is it over 30000?", the numbers it gives the Output choices, so an instrument was taken for an output to a group that doesn't exist and nothing changed. Track presets with another instrument worked because they take another road. The Output check now stops below the instruments; a test pins it down. (We can't load a real VST3 instrument in the cloud tests, so the last step is yours to try on Windows.)
- **A colour menu, only the family's colours.** A small palette key in the track list's header (beside M and S), beside DISABLE TRACK in the Inspector, and "Colour..." in the track's right-click menu open it. On top, the gradient's three: pink, red and orange. Under them, every tint of them: nine hues from the pink through the red to the orange, each in eight shades from deep to pale, and nothing else (no yellow, green, blue or violet; a test checks every swatch). A click colours the selected tracks (or the one you opened it from) and leaves the menu open to try another; the track's colour is outlined. SET TRACK COLOUR TO DEFAULT gives them their automatic colour back (red, pink, orange in turn by their place). Colouring is an undo step, and the tints are kept when the song is saved and opened (other colours still open as the nearest of the three).
- **Quarter, eighth and sixteenth note ticks on the ruler.** Along the foot of the ruler, between the bar lines: quarter notes tallest, then eighths, then sixteenths. Each only shows when you're zoomed in enough for them to be at least 5 pixels apart, so zoomed out the ruler stays clean.

## 0.17.2

Popular progressions beside the suggestions, in place of 0.17.1's single chords (what the owner meant).

- **The ten most popular progressions in the pads' key.** On the right screen, beside "What could come next", the column now lists ten well-known chord progressions, spelled in the key you've chosen, each chord with its numeral under it. In a major key: the pop anthem (I-V-vi-IV), the fifties (I-vi-IV-V), three chords (I-IV-V-I), sad pop (vi-IV-I-V), the jazz cadence (ii-V7-I), the turnaround (I-vi-ii-V), Pachelbel's Canon, mixolydian rock (I-bVII-IV-I), the ballad (I-IV-vi-V) and the minor plagal (I-IV-iv-I). In a minor key: epic minor (i-VI-III-VII), minor rock (i-VII-VI-VII), the natural and the harmonic minor cadences (i-iv-v-i, i-iv-V-i), the Andalusian (i-VII-VI-V), the minor ballad (i-VI-VII-i), the minor jazz cadence (ii°-V7-i), rising minor (i-III-VII-VI), dramatic (i-VI-iv-V) and the Dorian vamp (i-IV). Chords from outside the key are shown in orange.
- **Hear it, use it.** Click a progression to hear it, a chord every half bar at the song's tempo, each chord lit as it sounds (click again to stop). Double-click to put it on the chord track from the playhead's bar, one chord a bar, replacing what was there (the chord track appears if it was hidden; one undo step). Right-click for those and "Onto the Pads": the chords on the pads from the selected pad on (locked pads are skipped).
- Honestly: the list is ours, from common pop, rock, R&B, jazz and worship practice, not counted from a database of songs. It shows when there's room (the right screen).

## 0.17.1

The Inspector's keys as the owner asked, and the key's most used chords beside the suggestions.

- **RENDER in the Inspector, in FREEZE's place.** RENDER renders the whole track in place, with the settings you used last time (the same as the track menu's "Render in Place (as last time)"): a new audio track under it. It's greyed out when the track has no parts, or is disabled or frozen. Freeze isn't gone: it's still in the track's right-click menu (Freeze, its tail sizes, Unfreeze). For the full Render in Place page, use the track menu's "Render in Place...".
- **DISABLE / ENABLE TRACK always there.** The key at the top of the Inspector's first section now shows on every instrument and audio track: DISABLE TRACK on a track that's on, ENABLE TRACK (on red) on a disabled one. Before, it only appeared once a track was disabled. FX and group channels can't be disabled, so they don't show it. On a frozen track it's greyed out (its plugins are already unloaded: unfreeze it first).
- **The ten most used chords in the key.** On the right screen, beside "What could come next", a new column lists the ten chords most used in the pads' key, most used first, each with its numeral and a few words on its role. In C major: C, G, F, Am, Dm, G7, Em, then three favourite visitors from outside the key: Bb (bVII), Fm (the minor iv) and D (V of V). In a minor key: i, VI, VII, iv, the major V, III, the minor v, V7, ii° and the Dorian IV. Chords from outside the key are shown in orange. Click one to hear it (the suggestions then follow it), double-click to put it on the selected pad, or drag it onto a pad or the chord track. Honestly: the ranking is ours, from common pop, rock, R&B and worship practice, not counted from a database of songs. The column appears only when there's room (the right screen); with a single screen the circle and suggestions stay as they were.

## 0.17.0

The chord pads use the screens either side, and tracks can be linked.

### The chord pads on three screens
- **Every key on the left screen.** When the studio spans more than one screen, the part of the chord pads zone on the left screen now lists all 30 keys in large type. Each row is a key signature: the major key, its signature (for example "3 flats"), and its relative minor (the same notes). C comes first, then the sharp keys, then the flat keys. Click one and the pads take that key, as the KEY menu does (filling the pads with its chords, unless you chose transpose or rename there). The key in use is lit. It works whether the pads are docked or in their own maximized window.
- **The circle of fifths always on the right screen.** The circle and its scored list of what could come next now sit on the right screen whenever there is one, and their type grows with the room (up to about twice the size). The middle screen keeps the pads and the chord editor. The CIRCLE OF 5THS key is greyed out while the circle has its own screen. On a single screen everything works as before.

### Link groups (as the manual's Linking Channels)
- **Link Selected Channels.** Select two or more channels (click, Ctrl-click, Shift-click in the mixer or the track list), then click **LINK** in the mixer's bar or right-click and choose Link Selected Channels. A box asks for a name and which settings are linked: volume, pan, sends, inserts, mute/solo, automation read/write, routing, selection and monitoring. The manual's defaults are ticked: volume, sends, routing and selection.
- **What linking does.** A change to one channel goes to the others in its group, for the settings ticked. Volume, pan and send levels move by the same amount, so the channels keep their differences; with **ABS** on they are set to the same value. Selecting one channel selects the whole group (unless Selection is off). Inserts link slot by slot: adding, replacing, removing or bypassing an effect in slot 3 does the same in slot 3 on the others, and turning a knob in an effect's window turns the same knob of the same effect in that slot on the others.
- **Each on its own for a moment.** Hold **Alt** while you change something, or turn on **SUS**, and only that channel changes.
- **Q-Link.** With **Q-LINK** on (or while holding **Shift+Alt**), whatever you change on a selected channel happens on every selected channel, linked or not.
- **Seeing and changing groups.** A linked channel shows its group's number and name above its name in the mixer and the Inspector, and "LINKED: <name>" under its name in the track list. **EDIT LINK** (or the right-click menu) changes a group's name and settings. With a group's channels selected, LINK becomes **UNLINK**. Right-click a channel, "Included in Link Group", to move it into another group or out of all of them. A group left with one channel goes. Groups are saved with the song, and making, changing and removing them are undo steps.
- **Where it differs from the manual (our choices, honestly):** there is no EQ or Dynamics to link (the studio has no channel EQ or dynamics yet), and no VCA faders. Record Enable isn't linked because the studio records one track at a time; Monitor is. At the top or bottom of a fader's travel the other channels stop there, so a channel pushed to the end loses its difference from the others. When linked channels have W on and you move a linked fader while playing, every linked channel writes its automation. A duplicated track isn't in its original's group.

### Also
- The chord pads crash fix from 0.16.1 is included.

## 0.16.1

A fix for a crash in the chord pads.

- **The chord pads crashed the studio.** It happened when the suggestions were worked out after certain chords: a chord from outside the key, in a major key, that could be a "secondary dominant". The check for that read past the end of the key's scale into memory that wasn't there, and Windows stopped the studio. It now reads the scale properly. A new test asks for suggestions after every chord (all 12 roots, six chord types, plain and seventh) in all 30 keys, so this path is checked on every build. The crash only showed on Windows; Linux, where the tests ran, happened to read harmless memory instead.
- **Secondary dominants named correctly.** The same line named the chord it pulls to wrongly: in C, E pulls to vi (A minor), but the suggestion said "VI". It now names the key's own chord on that note.
- **The session log has one line per entry again.** Since 0.9.14 the log's entries after the header ran together on one long line (every entry was written without a line end), which made it hard to read. Each entry now has its own line; a test checks it.

## 0.16.0

**The chord track** (your choice after the circle of fifths; the manual's "Chord Functions"). It's a lane under the tempo track (Add Track > Chord track) holding your song's chords as a lead sheet does: each chord until the next one starts.

**On the lane:**
- **Each chord is a block** with its name and its numeral, both in the scale in force there. A chord from outside the key has its numeral in pink.
- **The scales sit in a strip underneath:** the key in force from each point on.
- **Adding a chord:** **double-click** an empty spot (or click with the DRAW tool, or Alt-click). It adds **the chord the one before suggests**, the best of the scored suggestions (the key's I if nothing comes before). Right-click an empty spot for "Add <the suggestion> Here" or any chord of the key.
- **Editing:**
  - Click a chord to select it and hear it (Shift adds more).
  - Drag to move (snapped; the selected ones together).
  - Delete removes it; the ERASE tool removes one.
  - Undo works for all of it.
- **The editor box (double-click a chord):**
  - its root, type, tension and bass, spelled in the key, each choice heard;
  - **after the chord before:** its six best suggestions with their scores, one click to take one;
  - DELETE.
  - Right-click a chord for **Replace with a Suggestion** and the rest.
- **Drop a chord pad** (or a chord from the circle of fifths) onto the lane: it lands at the bar.

**The scales follow the chords:**
- The key changes only when a chord no longer fits the key in force. G7 before E♭ is still C major's V7. Then the new key is the one holding that chord and the most of what follows.
- Right-click the strip to set the scale from a point on yourself. From then on the scales stay as you set them, until "Scales Follow the Chords" is turned back on (also AUTO SCALES on the chord track's row).

**To and from MIDI, and the pads:**
- **Chords to MIDI:** TO MIDI on the row, or the menus. All the chords (or the selected ones) become a MIDI part on the selected instrument track (or a new one if that's an audio track). Each chord lasts until the next, voiced so the voices move the least, as the pads do.
- **MIDI to chords:** right-click a MIDI part, "Create Chord Events". The chords it plays are written onto the chord track, replacing those over its span.
  - It listens beat by beat, weighing each note by how long and loud it sounds, and prefers plain chords. A passing note doesn't turn C into Cadd9; C with E in the bass reads C/E; a broken-chord (arpeggio) part still reads its chord. The tests check all three.
- **Assign from Chord Track:** TO PADS on the row, or FROM CHORD TRACK on the pads. The chord track's chords, each once, go onto the pads in order, and the pads take its key. It asks first, because the pads' chords are replaced (locked ones kept), as the manual warns.
- The chord row shows the chord and key at the playhead.

**Saved with the song.**

**Not yet:**
- **Follow Chord Track:** tracks whose notes follow the chords (root notes for bass, chords, scales). This is its own release.
- Recording onto the chord track from the pads; step input.
- **Chords from audio:** not promised; it's hard to make reliable.
- The scales are worked out from chords, not from what's played.

## 0.15.0

**Chords you can trust, in a real key** (you asked: the chords must be accurate, mostly plain major and minor; pick a key like E-flat minor or A major and get all its chords and voicings; the circle of fifths suggesting what comes next, scored).

**KEY** (it was ROOT) offers every key there is: 15 major and 15 minor, round the circle of fifths, each with its signature ("E-flat minor (6 flats)").
- **Choosing a key fills the pads with its chords.** On the keyboard layout:
  - **White keys**, the key's seven chords: I ii iii IV V vi vii° in major; i ii° III iv v VI VII in minor.
  - **Black keys:** in major, I7 ii7 IV7 V7 vi7. In minor, i7, IIImaj7, iv7, **the major V** (on the black key right beside the minor v, as you asked: both), and V7.
  - Locked pads keep their chords.
- The menu can make a key **transpose your pads** to it, or **only name them** in it, instead of filling them.
- **Spelled as the key spells them.** In E-flat minor the sixth chord is **C♭**, not B; in F-sharp major the seventh's chord is **E♯dim**, not F; B♭7 is **B♭ D F A♭**, never A♯.
  - Every chord of all 30 keys is checked by a test against the textbook spelling.
  - Roman numerals follow the key's own scale: minor keys read i ii° III iv v VI VII, and the harmonic minor's V and vii° (the raised seventh) carry no sign.
  - A chord from outside the key gets its flat or sharp (bVII, #iv°), and the plain name rather than F♭ or C♭.
- **Note names in Inter** wherever they appear (the chord editor's keys, the circle, the pads), because Bebas has no small letters and "Eb" would read "EB". The key's name on the toolbar is written out ("E-FLAT MINOR").

**Voicings by name**, on each pad's right-click menu under **Voicing**, with their notes spelled ("1st inversion: Gb3 Bb3 Eb4"):
- **Close position:** root position, then 1st, 2nd and (for sevenths) 3rd inversion, in two octaves.
- **Open (drop 2):** the second voice from the top an octave lower.
- **Spread:** the root low, then the fifth (or seventh), the third an octave up: a tenth, a pianist's two hands.
- Each one holds exactly the chord's notes, nothing added and nothing missing; a test checks that for every chord of every key.
- Adaptive voicing still picks among the close ones, so the voices move least.

**CIRCLE OF 5THS** (in the editor's place, at the right of the pads):
- **The circle:** the twelve major chords round the outside in fifths, their relative minors inside, the key's tonic at the top. The key's own chords are lit with their numerals, the tonic in orange.
- **Click a chord** to hear it and see what could come next. Double-click it, or drag it onto a pad, to use it.
- **What could come next:** after the chord clicked (or the selected pad's), up to a dozen chords, best first, each with a **score from 1 to 99**, a bar along the family's gradient, and why. Hover a row for the whole reason; double-click or drag it onto a pad.
- **The scoring is our own weighting of standard harmony:**
  - **Function:** V to I is the strongest, then IV or ii to V, vi to ii or IV, the deceptive V to vi, and the plagal IV to I.
  - **The circle:** down a fifth adds to the score.
  - **Shared notes:** each note in common adds to it.
  - **Outside the key:** borrowed chords (iv, bVII, bVI, bIII in major; IV and bII in minor) and secondary dominants score lower and are named as such.
  - **In a minor key the major V outscores the minor v.**
  - Scores of 80 and up are "strong", 60 to 79 "good", below 60 "adventurous". These are the rules a theory book gives, not the other DAW's formula (it isn't published), so we can tune them by ear.

**The pads on the middle screen.** When the studio spans your three screens, the chord pads' controls stay on the screen under the middle of the window, as the docked mixer leaves its empty width dark. On a screen we can't read, they're kept to one screen's width, centred.

## 0.14.0

**Chord pads** (you asked for them as the other DAW has them). They're laid out as the manual's "Using Chord Pads" chapter describes. **F4** opens them in the lower zone, beside the MIDI editor and the mixer (one docked at a time); WINDOW puts them in a window of their own. F4 is our choice: the manual gives the pads no key. "Show/Hide Chord Pads" and "Chord Pads Docked / Full Screen" are also in KEYS, for your Stream Deck.

**The pads:**
- **The layout.** Twelve pads laid out like an octave of a keyboard (DISPLAY: 24 pads, or a grid of 2x4 up to 4x4).
- **Playing them.** Click a pad, or press its key on your MIDI keyboard: **C1 to B1** at first, which REMOTE can move to another octave. The chord plays on the armed track's instrument, and records like anything you play. Each pad shows its key in its corner.
  - The trigger keys play the pads **only while the pads are open**, so a drum part's C1 is still a kick when they're put away. That's our choice: the manual has them work even with the pads hidden.
- **What a pad shows:** its chord (Dm7), the chord's function in the key (ii7), its voicing (V 3/5), whether adaptive voicing is on (A), a padlock if locked, and REF on the reference pad.
- **The keyboard underneath** shows the notes playing, the pads' trigger keys, and the key of the pad under the mouse.

**Changing chords:**
- **The chord editor** (EDITOR, a double-click, or Return): the selected pad's root, type (maj, min, dim, aug, sus2, sus4), tension (6, 7, maj7, dim7, add9, 9, maj9, 6/9, 11, 13, 7b9, 7#9, 7#11) and bass note. Each choice plays the chord.
- **FROM MIDI** (Assign from MIDI Input): play a chord on your keyboard, and the selected pad takes it, voicing and all. The next selected pad takes the next chord.
- **Modifiers**, on the selected pads:
  - TRANSPOSE - +, TENSIONS - + and VOICING < > (the first selected pad plays).
  - The mouse wheel over a pad: the voicing; with Shift it transposes; with Alt it changes the tensions.
  - LOCK (Ctrl+Shift+L) stops a pad being changed. REMOVE (Delete) asks first, because, as in the manual, it can't be undone.
- **Moving pads:** drag a pad onto another to swap them; Alt-drag copies.
- **Making parts:** drag a pad onto a track in the arrangement and it becomes a **one-bar MIDI part** at that bar.
- **Adaptive voicing:** each pad's voicing is chosen as it's played, so the voices move as little as they can from the chord before. Choosing a voicing by hand turns it off for that pad; ADAPTIVE turns it on again. **REFERENCE** keeps the other pads' voicings near one pad's.

**The toolbar:**
- **ROOT:** the key the chords' functions are named in. With "Transpose Pads", every chord moves to the new key. "Flats" spells Bb rather than A#.
- **PRESETS:** the seven scale presets in the root key (Major, Natural Minor, Dorian, Phrygian, Lydian, Mixolydian, Locrian), and your own, saved with **SAVE** and stepped through with < >. Choose to load the chords and the player, the chords only, or the player only.
  - On the keyboard layout we put the scale's chords on the white keys (C to B: I to vii) and its sevenths on the black keys between them. That arrangement is our choice.
- **PLAYER:** the Basic player (close chords) and its octave.
- **PLAIN CHORDS:** what happens when you play a chord while holding another: Hold First, Legato or Stop First.
- **DISPLAY:** chord symbols as note names, roman numerals or Nashville numbers (a first and a second way), the layout, the start note, and the voicing indicators.
- **REMOTE:** where the trigger keys sit, and Latch Chords (a pad plays until you press it again).

**The chords are kept with the song.** A new song starts with the major scale's chords in C.

**Honest notes:**
- **Voicings and voice leading are our own rules:** close chords, with the voices moving as little as possible. The other DAW's voicing libraries aren't published, so they won't match note for note.
- **Fonts:** chord symbols are drawn in Inter, because Bebas has no small letters, and "Dm" would have read as "DM".
- **Not yet, in later releases:**
  - the chord track (chord events, step input, Assign from Chord Track);
  - the Chord Assistant (List, Proximity, Circle of Fifths);
  - the piano and guitar players;
  - Pattern and Sections modes;
  - the remote settings dialog (MIDI Learn, the modifier keys, aftertouch, pitch bend);
  - recorded chords split across MIDI channels by voice.

## 0.13.1

**What you reported:**
- **Freeze and Render in Place put other tracks into the file.** A track frozen earlier plays its freeze file instead of its parts, and the render only cleared the other tracks' parts. So freezing tracks one after another put every earlier one into each new file, and Render in Place picked them up too. Now every track but the one rendered is fully silenced for the render: no parts, no freeze file, muted (which also silences an instrument that plays patterns of its own while the song runs). FX and group channels still carry the rendered track's sends and output.
- **The Hub opens centred on your middle screen:** the screen under the middle of the studio's window, which spans all three. Windows used to put it on the main display, your left one.
- **The POSITION screen no longer pulses or jumps.** Its value changed length as it counted (the ticks went from "0" to "119", and the bar number grew), so it moved sideways, and when it got too wide the font shrank to fit. Each field now has a fixed number of figure-wide cells, so it stays still, as TIME does.
- **Group channels sit at the right of the mixer, next to the master.** The other tracks still start from the left.
- **Question boxes (Delete track and the rest) look like the progress box:** the deep black body, the red glow along the edge, the PR7-S mark with a large title, the message under it. The keys are still placed in the middle by the box itself.

**Fixes from a review of the whole code, before chord pads.** Four reviewers read the code in four parts (the engine, the song and saving, the screen, the imports and newer windows). Every finding was checked against the code before anything was changed, and each fix has a test that failed before it.

**Sound and renders:**
- **A note no longer hangs after an edit during playback.** If you deleted, muted, moved or transposed a note (or its part) while it was sounding, its note-off went with it, and the note rang until you stopped. Now the studio ends any sounding note the song no longer ends. A note started on one MIDI channel also ends on that channel if you change the track's channel meanwhile.
- **Renders start clean.** A note left sounding by the playback, or by the previous stretch of a Render in Place or a Freeze of several tracks, could carry into the next file. Every render now starts with all notes ended.
- **Export Mixdown's CANCEL is safe.** The export had its own progress window. Its CANCEL waited for the render on the screen's thread, so an instrument loading samples (Kontakt) could hang the studio, and after 10 seconds the render was killed in the middle of its work. The export now runs like Render in Place: on its own thread, in the studio's progress box. CANCEL there (or Escape) stops it at the next block and deletes the unfinished file. **Render in Place and Freeze have the CANCEL key too.**
- **Nothing changes a render while it runs.** Turning a knob in a plug-in's window during a render, with W on, used to swap the live song back into the engine halfway through the file.
- **Plug-ins' own meters no longer make the audio thread post messages.** Gain reduction and other output meters are reported from the audio thread, and the studio was posting a message (which takes memory) for each one. It also deletes its listener only after the engine has let go of the plug-in.

**Your work:**
- **A new song from a template keeps the template's recordings.** They stayed in the template's folder: the song couldn't find them after reopening, and a frozen track went silent.
- **Save As copies the recordings that undo can bring back.** Delete a clip, Save As somewhere new, undo: the clip now has its file.
- **Save As over a song whose folder already has a file of the same name** copies ours beside it under a new name (and the song points to it), instead of keeping the other song's file.
- **Duplicating a frozen track** makes a live copy (instrument and effects loaded, parts editable). The copy used to share the original's freeze file, so unfreezing it with "delete the file" silenced the original.
- **Parts can't be moved or pasted onto a frozen track** (they used to vanish), **or moved off one** (they used to be copied instead). Its parts are locked until you unfreeze it. Audio imported onto a frozen track goes onto a new track.
- **Undo no longer brings back the solo of a hidden or disabled track** (it silenced every other track).
- **Parts shorter than a sixteenth keep their length** when the song is saved and opened (they grew to a sixteenth).
- **Removing a send removes its automation and Quick Control,** so a send put in that slot later doesn't play the old send's lane.
- **"Match the file's tempo" works when the song follows its tempo track** (the file's tempo goes onto the tempo track).

**The screen:**
- **While a mouse button is held, only Space works.** A key pressed during a drag could delete or undo the part being dragged (a crash, or the wrong part changed), a MIDI editor drag undid the key's change on release, and Down during an Inspector fader drag moved the next track's fader.
- **The selected part is kept by itself, not by its place in the list.** After an undo, the arrangement could show one part selected while Delete acted on another.
- **Saving from a "Save the song?" box** (closing the studio, or opening a song from the Hub) now opens the file chooser after the box has gone. On Windows it used to close together with the box.
- **The track menu's instruments:** with more than 100 VST3 instruments, choosing the 101st or later changed the audio input instead.
- **The CPU meter's tooltip** no longer resets the peak the meter shows.
- **The Hub:** Rename and Delete are off for the song that's open. Rename refuses a name whose song or recordings folder exists (it could pick up a deleted song's recordings), and puts the song back if its recordings folder can't move.
- **The Tempo Track Editor:** the selection stays on its events when one before them is deleted or undone (it used to slide onto others). **Process Tempo's PROCESS** takes a value just typed (it used to ignore it unless you pressed Return first).

**Imports and keys:**
- **DAWproject:** a clip that contains itself used to crash the studio, and references nested in each other could hang it. A damaged .vstpreset could crash it too. Plug-ins are matched by name, then vendor, then kind (instrument or effect), so a same-named plug-in from another maker or of the other kind is no longer taken first. A file referenced outside the DAWproject must be an ordinary file of a sane size. A missing audio file's name is never given to a real one.
- **MIDI files whose first tempo comes after the start** play at MIDI's own 120 until then (they took the later tempo from the start).
- **Key commands:** a key on the comma (Ctrl+,) is kept when saved. Macros that call each other stop after 1000 steps. On a Mac, the Ctrl key is kept apart from Cmd (shown as MacCtrl). A key you took away from an arrangement command still works in the MIDI editor after a click there.

**Left as they are (honestly):**
- If the studio crashes from a stack overflow on Windows, the crash log may not be written. The handler itself runs short of room.
- Moving the playhead in the very instant after Stop can occasionally be undone by the last audio block.
- An effect that sends MIDI out has room for 4096 bytes of it per block before memory is taken on the audio thread.

## 0.13.0

**The Tempo Track Editor.** It's laid out as the manual describes Cubase's: a window of its own for the tempo track, opened with **Ctrl+T**. It's also in the tempo track's right-click menu and the transport tempo's, and in KEYS. Ctrl+T again closes it, and it reopens where you left it (the three screens included).

**The toolbar:**
- **ACTIVATE:** Activate Tempo Track (the song follows the curve, or its fixed tempo).
- **AUTO-SCROLL:** the view follows the playhead.
- **The tools:** SELECT (1), DRAW (8), ERASE (5) and ZOOM (6). A ZOOM click zooms in, an Alt-click zooms out.
- **RAMP / STEP / AUTO:** the Type of New Tempo Points.
- **CURRENT TEMPO:** the fixed tempo. As in the manual, you change it here only while the tempo track is off: double-click it and type.
- **SNAP:** the studio's own snap.
- **PROCESS TEMPO...**
- **INFO:** shows or hides the info line.

**The info line:** the selected event's **Position**, **Value** (BPM) and **Type** (Step or Ramp). Double-click Position or Value to type a new one. The first event's position can't move, as in the manual.

**The editor itself, as the manual describes it:**
- **The ruler:** click or drag to move the playhead.
- **The time signature display.**
- **The tempo scale:** BPM down the left.
- **The curve display:** edited just as on the tempo track in the arrangement.
  - Click the curve to add an event.
  - Select events (Shift-click, or drag a box round them) and drag them. Ctrl keeps a drag to one direction.
  - Draw and erase events with those tools.
  - **Delete** removes the selected events (never the first).
  - Double-click an event to type its tempo.
- **Zoom:** H and G, or Ctrl+wheel. The scroll bar or the wheel moves along the song.

**The tempo events as a list,** beside the curve: each event's position, BPM and type. Click to select (Ctrl/Shift for several). The manual puts this list in the tempo track's Inspector; here it's beside the curve, so everything about the tempo is in one window (our choice).

**Process Tempo** (the manual's dialog): set the left and right locators around a stretch of the song, then fit it to a new length or end time. The dialog shows:
- the bar range (from the locators);
- that range in seconds or minutes:seconds;
- **New End Position** and **New Length** (type either one);
- the **Equivalent Tempo Scaling**;
- **PROCESS**.

The tempo inside the range is scaled, ramps included, so it lasts exactly the new length. Before and after the range the tempo stays as it was. It's one undo step.

**Not yet:**
- **Time signature changes:** the signature display shows the song's one signature.
- **Tap tempo, tempo recording and tempo detection.**
- **Process Bars.**
- **The tempo event editor's smart controls** (tilt, compress, scale).

## 0.12.1

**Render in Place and Freeze no longer leave the studio stuck.** You found that Render in Place and Freeze could make PR7-S stop answering until you forced it to quit, while the log showed everything going normally.

**What was wrong:** the export always rendered on a thread of its own. Render in Place and Freeze rendered on the studio's screen thread, the one that runs the windows, so nothing else could happen while they ran. That isn't safe with big instruments like Kontakt. Rendering offline, they wait for their own background threads to load samples, and those threads can wait for the screen thread to answer. On the screen thread itself, that wait never ends.

**What changed:**
- Render in Place and Freeze now render on a thread of their own, as the export always did. The screen thread carries on meanwhile.
- The progress box takes the clicks and keys while they work, so nothing can change the song mid-render.
- Closing the studio waits until the render is done.
- The sound is the same: a test renders the same part both ways and checks every sample matches.

**Honest notes:**
- **A strong lead, not proof:** Kontakt's inner workings can't be seen from here. If it ever sticks again, send me the newest log in `%APPDATA%\Paragon PR7-S\Logs`. A **FROZEN** entry in it shows exactly what the screen thread was waiting for.
- **No cancel yet:** you can't cancel a Render in Place or Freeze partway. The export still has CANCEL.

## 0.12.0

**The Hub: a start window.** It works like the Hub you know, in the PR7 family's look: the pearl unit across the top with the PR7-S mark, and your songs below. It opens when the studio starts, and any time from the new **HUB** key in the header (or a key you give it in KEYS).

**Audio, at the top:** the audio driver (your AXE I/O's ASIO driver, for example), the stereo output pair, **DRIVER PANEL** (the driver's own panel) and **SETTINGS** for the rest.

**PROJECTS:**
- **+ CREATE EMPTY:** asks for a name, then makes a new song in a folder of its own at your project location, and saves it straight away. Its recordings go into that folder from the very first take.
- **The project location**, on the page:
  - **Use Default Location:** off, Create Empty just starts a new song, and saving asks where.
  - **The folder:** Documents\Paragon PR7-S\Projects at first; CHOOSE... picks another.
  - **Folder Name:** what a new song is called at first ("Untitled").
- **Your songs**, in sections (click a title to fold it):
  - **RECENT:** the songs you've opened or saved lately, newest first.
  - **TEMPLATES:** songs saved as starting points. Use **Save as Template...**, a command in KEYS under File.
  - **IN PROJECTS** (and each other folder you add): every song in that folder, including those in their own folders, newest first.

  Each song shows its name and when it was last changed.
- **Search** narrows every section as you type.
- **Opening:** double-click a song (or choose it and press **OPEN**) to open it. Double-click a template to start a new song from it. **CHOOSE FILE...** opens any song.
- **Right-click a song:** Open, Remove from the List, Show in Explorer, Rename... (its recordings folder is renamed with it), Delete... (to the Recycle Bin) and Clear the List.
- If the song you have open has unsaved changes, you're asked first (Save, Don't save or Cancel). Once a song is open, the Hub closes.

**HUB SETTINGS:** the project location and folder name, **user locations** (more folders whose songs the Hub lists: ADD A FOLDER..., REMOVE THE FOLDER), show the songs' file paths, show the project location on the projects page, and open the Hub when the studio starts.

**Not included:** the parts of the other Hub that link to its maker's website (deals, tutorials, account), the project previews, and the test tone.

**Also in this release: four more of your requests** (they were to be 0.11.1, which didn't go out: one of its new tests failed on the Mac build, the test's fault, not the studio's).

**A progress window for long jobs.** Render in Place and Freeze used to show nothing until they were finished. Now a box over the studio shows:
- what's being done, for example "Rendering KEYS (2 of 3)";
- a bar drawn as one of the studio's horizontal meters, lit orange to pink-red as it goes;
- the percentage.

Opening a song shows it too while its plug-ins load ("Loading Kontakt 8 (Keys)"), since big instruments take a while. The export window's bar is drawn as a meter now too, and so is any other progress bar in the studio (scanning plug-ins, for example).

While a render runs, Windows no longer greys the studio out as "Not Responding". The crash log doesn't mistake a long render for a freeze, either.

**The select box scrolls.** Drag the select box past the edge of the arrangement (left, right, above the tracks or below them) and the view keeps scrolling that way. The further past the edge, the faster it goes, and it carries on while you hold the mouse still. The box stays anchored where you started, so it can take in parts that were off the screen.

**SAVE lights up.** When the song has been saved (Ctrl+S, SAVE or SAVE AS), the SAVE key turns orange and reads SAVED for a moment. It lights once the song is actually on the disk, not when you press the key.

**Bigger inserts and sends in the mixer's own window.** In its window (Alt+F3) the insert and send slots are twice as tall, with names twice as big, and the channels are wider (140 instead of 100) so the names fit. Docked, the mixer is as before.

**Honest notes:**
- **Cancelling:** you can't cancel a Render in Place or Freeze partway yet. The export still has its CANCEL.
- **Part look:** parts keep today's look, as you chose.

## 0.11.0

**Key commands and macros: your own shortcuts, and your Stream Deck.** The last of the five requests: any action in the studio can now have a key, or several, and you can chain actions into macros. Everything is set in a new **KEYS** window (the key is in the header, beside PLUGINS), laid out as Cubase's Key Commands dialog.

**Using it with an Elgato Stream Deck**, as you do with Cubase:
1. In KEYS, choose a command (or a macro).
2. Click **CLICK HERE, THEN PRESS A KEY**, and press a combination nothing else uses, such as Ctrl+Alt+F13.
3. In the Stream Deck app, add a **Hotkey** action to a button, set to the same combination.

That button then runs the command. It works while a plug-in window is in front too, because those windows pass their keys to the studio.

**The KEYS window:**
- **The commands, by category:** Transport, File, Edit, Range, MIDI, Tool, Zoom, Project, Window, and your macros last. Each shows its keys, and a pink dot marks the ones you've changed. Actions that had no key before have a command now too: Play, Stop, Export, the imports, adding each kind of track, Add Tempo Track, Activate Tempo Track, Insert Tempo Event at Cursor, Plug-ins, Settings and KEYS itself.
- **Search** by name, or **PRESS KEY** and press a key to see what it does.
- **Filters:** All, Assigned, Customized or Unassigned.
- **For the chosen command:**
  - Its keys, each with **REMOVE**.
  - **CLICK HERE, THEN PRESS A KEY** adds another key, and the other keys stay. If another command had that key, it moves to this one and the window says which command lost it.
  - **RESET** puts its keys back to the defaults.
- **DEFAULTS** sets every command back to its defaults (your macros stay). **CLEAR ALL** takes every key away. Both ask first.
- **PRESETS:** save your set of keys and macros under a name, load one, or open the presets folder. Presets are XML files in Documents\Paragon PR7-S\Key Commands.
- **EXPORT LIST** writes a page listing every command and its keys, to print or keep next to your Stream Deck's layout.

**Macros:**
- **NEW**, **DUPLICATE**, **DELETE** and **RENAME** (a double-click renames too).
- **ADD COMMAND** puts the command chosen on the left into the macro, after the step chosen in the macro.
- **REMOVE**, **UP** and **DOWN** edit the steps.
- Choose a macro, then give it a key just like a command. Pressing that key runs its commands one after another. For example: Locators to Selection, Cycle, Click, Start.

**What stays the same:** every key you already use works exactly as before, including the keys that depend on where you last clicked (the MIDI editor, ranges, parts). A key you give to a command runs it first. A default key you take away does nothing until you give it to something else. Your keys and macros are kept between sessions.

**Honest notes:**
- **Not tried with a real Stream Deck.** It's built on the Stream Deck's Hotkey action pressing keys, which works with any program. I couldn't try it with a real one here, and which keys your Stream Deck app can send (F13 and above, for example) depends on its version. If a combination doesn't arrive, pick another.
- **Commands only:** macros run commands; they can't pause or wait between steps (Cubase's can't either).
- **Not in KEYS:** keys inside the MIDI editor (its tools and Q, for example) are still its own.

## 0.10.0

**The tempo track.** Songs can now change tempo as they go: a jump at a bar, or a gradual speed-up or slow-down, as Cubase's tempo track does it.

**Adding it:** right-click the track list, **Add Track > Tempo track** (there's one per song, as in Cubase), or right-click the transport's tempo, **Add the Tempo Track**. It appears under the master's row with:
- **ON (Activate Tempo Track):** on, the song follows the tempo track's curve; off, the song plays at its fixed tempo (the transport's), and the curve is greyed out with the fixed tempo as a dotted line. The transport's right-click has the same switch.
- **LOCK:** the tempo events can't be changed.
- **RAMP / STEP / AUTO, the Type of New Tempo Points:** **Ramp** changes gradually from the point before; **Step** jumps there; **Auto** takes the type of the point before. Click the key to go round them.
- **The tempo where the cursor is.** Double-click it to type a tempo: the event in effect at the cursor changes.

**Editing the curve** (in the arrangement, on the tempo track's row):
- **Select tool:** click the curve to add an event there (it snaps when SNAP is on, at the tempo you clicked). Click an event to select it, Shift-click to select more, or drag a rectangle round several. Drag selected events along the song and up or down; Ctrl keeps to one direction. The first event always stays at the song's start.
- **Draw tool:** click or drag to draw events.
- **Erase tool:** click an event to remove it.
- **Delete** removes the selected events. As in Cubase, the first one can't be removed.
- **Double-click an event** to type its tempo and choose Step or Ramp.
- **Right-click the row** for: Activate, Lock, the type of new points, **Insert Tempo Event at Cursor**, Select All Events, Remove Selected Events, the **visible tempo range** (60 to 180 BPM at first) and Remove Tempo Track.
- Every edit can be undone.

**Everything follows it:** notes, audio clips, the click, the cycle, recording (MIDI and audio), automation, renders, Render in Place and Freeze. Your plug-ins are told the tempo where the song is, so tempo-synced delays follow. The transport shows the tempo at the playhead (labelled TEMPO TRACK), and TIME is worked out through every change. A ramp's timing is exact, not a staircase of small steps. Audio clips keep their place in the bars and play at their own speed (nothing is stretched, as before).

**Imports bring tempo changes in:**
- **MIDI files:** a file's tempo changes go onto the tempo track. As a new song, always. Into the song you have open, when you choose **Match** (the question now also comes up when the file's tempo changes partway, even if it starts at the song's tempo): its changes go on from where it's dropped, and the song's tempo before that stays.
- **DAWproject** (songs from Cubase): tempo changes come across as the tempo track, ramps included. Clips timed in seconds land in the right place after a tempo change.

**Not yet** (say which you'd like next):
- The separate **Tempo Track Editor** window (Ctrl+T) with its info line.
- The tempo track's Inspector **event list**.
- **Process Tempo**, tempo recording, tap tempo and tempo detection.
- The tempo event editor's **smart controls** (tilt, compress, scale).
- **Time signature changes:** a signature track; songs keep one signature.
- **Musical-mode audio** that stretches with the tempo.

**Our choices** (the manual doesn't say):
- The tempo track sits under the master's row.
- Adding it turns it on, with one event at the song's start at its current tempo.
- New points are Ramp at first.
- Removing the track keeps its events, so adding it again brings them back.

## 0.9.14

Three of your requests. The tempo track and key commands with macros are bigger jobs and come next, each in a release of its own.

**The mixer's own window shows everything.** In its window (WINDOW, or Alt+F3), every channel now shows its inserts and, under a line marked SENDS, its eight sends, all the time. There's room for both, so INSERTS and SENDS leave the bar there. Docked under the arrangement it's still your choice, and it now starts with only the faders.

**MIDI files and the song's tempo.** When you import a MIDI file into the song you have open and its tempo isn't the song's, you're asked:
- **Match to (the file's tempo):** the song changes to the file's tempo, so the notes play at the speed they were written at. It's an undo step of its own. Audio already in the song doesn't stretch with it.
- **Keep (the song's tempo):** the notes go on the same beats, played at the song's speed (as before).
- **Cancel:** nothing is imported.

A file at the song's tempo isn't asked about, and importing as a new song always takes the file's tempo. The time signature stays the song's.

**A log you can read, for when PR7-S shuts down on its own.** PR7-S now writes a plain text file as it runs (Notepad opens it), in `%APPDATA%\Paragon PR7-S\Logs` (the newest 30 are kept). It records:
- **The set-up:** the version, your computer (Windows version, processor, memory) and your audio device (driver, sample rate, buffer size, latency, and every change).
- **What it did:** a line for each song opened, saved or imported, each plug-in loaded (name, maker, version, file) and given its settings, each plug-in window opened, PLUGINS, renders, freezes and RELOAD DRIVER. Each line goes onto the disk at once, so a crash right after it can't lose it.
- **A crash:** what went wrong (for example "access violation: it tried to read address 0x0, a pointer that was empty"), on which thread (the screen's or the audio's), in which file, and the chain of calls that led there. The file is the useful part: if it's a plug-in's `.vst3`, that plug-in crashed. The studio's own code is named down to the source file and line, from `Paragon PR7-S.pdb`, which now comes in the Windows zip: keep it beside the .exe.
- **A freeze:** if the screen stops answering for 10 seconds, a FROZEN entry records what it was doing, and later how long until it answered again. A freeze that you end in Task Manager still leaves this behind.

The next time PR7-S starts after a crash, a freeze that was ended, or the computer going off, it says so and offers **Show the log**. Send me the file and I can find the cause.

**Honest notes:**
- **Not tried on Windows yet.** The crash entry's Windows part (the calls and their names) can't be tried here: it's built and checked by the Windows build, but a real crash on your computer is its first real test.
- **Hidden crashes.** A plug-in that catches crashes itself (a few do) can keep one from reaching the log. The lines before it still show what was going on.
- **macOS and Linux** write the log too, with fewer names in a crash entry.
- **Size:** the Windows zip is larger by the .pdb.

## 0.9.13

**Import DAWproject: your Cubase songs in PR7-S.** Cubase can't hand its .cpr files to other programs, but since version 14 it exports **DAWproject**, an open format made for moving songs between studios.

**How:**
1. In Cubase: **File > Export > DAWproject**, and save the file.
2. In PR7-S: **IMPORT > DAWproject as a new song...**, or drop the `.dawproject` file on the studio.

It opens as a new song, not saved yet. If the song you have open has unsaved changes, you're asked first. A box then lists anything that didn't come across.

**What comes across:**
- **Song settings:** the tempo and time signature.
- **Tracks:** instrument, audio, FX and group tracks, with their names. Colours become the nearest of the family's three.
- **Mix:** volume, pan, mute and solo. Outputs to groups, and sends to FX channels (pre or post, level, on or off).
- **Plug-ins:** your VST3 instruments (Kontakt and so on) and insert effects, with their settings, as long as they're installed and found by PLUGINS > SCAN. A plug-in that was switched off comes across bypassed.
- **Parts:** MIDI parts with their notes (looped parts are written out in full), and audio clips with their start point in the file and their fades. The audio files are copied into the song's audio folder.
- **The master:** its volume and its effects.
- **Automation:** volume, pan, mute, sends and plug-in knobs.

**What doesn't come across yet** (the box lists it for each song):
- **Tempo and time signature changes:** the song keeps the first tempo and signature.
- **Cubase's built-in channel strip** (its EQ and dynamics): they aren't VST3 plug-ins, so PR7-S has nothing to load for them.
- **Other plug-in kinds:** VST2, AU and CLAP plug-ins, and MIDI effects.
- **Folders:** their tracks come across, flattened. A folder that's a group channel becomes a group.
- **Markers, note expressions, MIDI controller automation, the clip launcher.**
- **Time-stretched audio** plays at its own speed, so it may not line up.
- **A missing plug-in:** a plug-in that isn't on this computer keeps its place and its settings, but stays silent until it's installed and scanned.

**Honest note:** this was built from the format's published specification and tested with DAWproject files made to it, including the shapes the format's own examples use. I don't have Cubase here to export a real file, so please try one of your songs. If something comes across wrong, send me the `.dawproject` (or tell me what's off) and I'll fix it.

## 0.9.12

Your six tweaks.

**Plug-in windows stay open.** Clicking the studio didn't close an instrument's window: it went behind the studio's window, which spans your three screens, so it looked closed.
- Plug-in windows now float above the studio while it's the program in front, and stay until you close them, as Cubase's do.
- When you switch to another program, they stop floating, so they don't sit over your browser.
- The studio's keys (Space, R, F2...) work while a plug-in window is in front, unless the plug-in uses that key itself.

**The master at the very top.** The MASTER row is the first row, above every track, with its automation lanes under it.
- **Click it to show the master in the Inspector:** its R and W, its volume (type a value as on a track), its 16 insert slots and its fader with the output level.
- MIDI, routing, sends and Quick Controls don't apply to the master, so they're not shown.
- Clicking any track goes back to that track.

**Only the gradient's three colours.** Track colours are exactly the gradient's red `#D42E2A`, pink `#DE0639` and orange `#CD6619`, in turn. Songs saved earlier open with each track's colour moved to the nearest of the three.
- An honest note: the gradient's pink is a deep crimson-pink, so next to its red the two look close. If you'd like a lighter pink to tell them apart, say so (it would then not be exactly the gradient's).

**MIDI notes coloured by velocity.**
- **Orange:** velocities below MID's range (below 70 by default), which covers the LOW range and anything under it.
- **Pink:** MID's range (70 to 99).
- **Red:** HIGH's range (100 and up).
- The velocity bars use the same colours. If you change the ranges (RANGES), the colours follow.

**The play bar** is pearl white with a pink glow, in the arrangement and in the MIDI editor. It's still red while recording.

**The track's right-click menu is in alphabetical order** (A to Z, no dividers). An audio track's inputs moved into a **Record From** submenu, so they stay together.

## 0.9.11

Your seven tweaks.

**PR7-K is the studio's synth.** The Paragon Synth is gone from the menus; new tracks play PR7-K.
- **How it gets there:** PR7-K comes in the download: `Paragon PR7-K.vst3`, beside the app. Keep them in the same folder. If you've installed PR7-K in your VST3 folder too, the newer of the two is used, so updating PR7-K updates the studio.
- **Old songs:** "built-in synth" tracks open on PR7-K. They'll sound different (PR7-K's own patch) until you pick a PR7-K sound.
- **If PR7-K can't be found,** the old synth stands in, so a track never comes up silent. The add-track menu says so ("PR7-K not found").
- **Why not built into the program itself:** PR7-K is a whole plugin with its own screens, presets and releases, and it's still changing. Shipping its VST3 keeps the studio on the latest PR7-K without the two drifting apart.

**The cycle bar** has the keys' pink-red-orange gradient instead of a flat orange.

**SPLIT's ghost lines are gone.** The cut line is drawn on the grid, but the screen cleaned up only round the mouse pointer. Since 0.9.10 the grid is the quantize value, so the line was often further from the pointer than that, and the old lines stayed behind. Now the cleaning follows the line.

**Alt+F2 / Alt+F3: across all three screens.** The MIDI editor's and the mixer's own window now spans all the screens, as SPAN ALL SCREENS does the studio.

**SAVE no longer stops the screen.** Saving asks every plugin for its settings, then writes the song.
- Writing turned out to be the slow part: about 19 ms per megabyte of plugin settings, and Kontakt's can be large. Your second-long hang was that.
- Now the writing happens on a thread of its own and the studio carries on. The song is written to a temporary file and swapped in at the end, so it's never half-saved.
- **Still on the screen's time:** each plugin packing up its settings, which VST3 requires. Kontakt takes what it takes there.

**Quieter parts.** A part's body is about 15% as bright as before, with a thin edge in the track's colour. The title strip, the notes and the waveforms are as bright as they were, so they stand out.

**No + ADD TRACK key.** Right-click a track for **Add Track** at the foot of its menu (after Hide Track), or right-click the empty space under the tracks. Double-click there still adds one like the selected track.

## 0.9.10

Your six tweaks.

**Question boxes in the family's look.** The boxes that ask before something happens (Delete track, New song, and so on) are black pearl with the family's red glow round the edge. The text is white Bebas, and the PR7-S mark takes the place of the round question mark.

**Two main screens: POSITION and TIME.** The middle screen is split into two identical screens: bars and beats on the left, minutes and seconds on the right. Both are in Bebas, larger than the other screens since they're the main values. Each figure has a cell of its own width, so the numbers don't jiggle as they count.

**F1, F2, F3.** The INSPECTOR, KEY EDITOR and MIXER keys are gone from the header.
- **F1:** the Inspector.
- **F2:** the MIDI editor (the key editor's new name), opened or closed where it was last.
- **F3:** the mixer, the same way.
- **Alt+F2 / Alt+F3:** move the MIDI editor or the mixer between docked and its own window. The window fills the screen the studio is on (the middle one of your three).
- **Ctrl+E:** still opens the MIDI editor.
- **Changed:** F3 used to open the mixer's window and Alt+F3 the docked mixer (the manual's keys). They now follow your scheme.

**SNAP and the quantize value, on the header** (as the manual's Snap and Quantize Presets on its toolbar).
- **SNAP (J):** when lit, parts, ranges, the playhead and automation points snap to the quantize value. Off, nothing snaps.
- **The value key (1/16 ▾):** 1/1, 1/2, 1/4, 1/8, 1/16, 1/32 or 1/64. Both are saved with the song.
- **Changed:** the arrangement's grid used to follow the zoom (beats when zoomed in, bars when out). It's now the quantize value, like the manual's "Use Quantize" grid type. Ctrl while dragging still turns snapping off for that drag.
- The MIDI editor keeps its own grid, as the manual's editor has its own.

**The MIDI editor's panel: half as wide, one column.**
- Every key is the same size, in one line: WINDOW, CLOSE, SELECT, DRAW, SPLIT, ERASE, the grid, QUANTIZE, AUTO-SCROLL, SCROLL MODE, the size, LOW, MID, HIGH, RANGES. The selected notes' details are at the foot.
- When the editor is shorter than the column (docked at 200%), the column scrolls with the mouse wheel.

**Velocity handles** (the manual's Controller Event Editor). Select two or more notes and a box appears round their velocity bars, with five handles:
- **The top edge:** drag up or down to move them all together.
- **The middle of the top edge:** scale them, so the loud ones change more than the quiet ones.
- **A top corner:** tilt that end, for a crescendo or a fade. The other end stays.
- **The middle of the right edge:** squash them towards their middle, or spread them out.
- Each drag is one undo step. Velocities stop at 127 and at 1.
- **Not done:** the manual's Alt variants (compress left/right, scale around the relative centre) and Stretch (that one moves notes in time).

## 0.9.9

Fixes for the sticking, slow renders and silent tracks you reported, plus two changes you asked for.

**Clicks in the ruler and the cycle key stuck for about a second.** Two causes, both fixed:
- **The main one:** after every change (moving the playhead, the cycle, any edit), the Inspector asked the selected instrument whether it has a window of its own, to light its EDIT key. For a VST3, the only way to answer is for the plugin to build its editor's view, and Kontakt is slow at that. Now each plugin is asked once and the answer is remembered. My tests use the built-in synth, which answers at once, so they never showed this.
- **The second:** the screen read every track's level and every effect slot through the same lock the audio thread holds while it plays a block. With your 2048-sample buffer and heavy plugins, each read could wait for the block to finish. The screen now reads them without the lock. That's safe because those values are made to be read while the audio plays. A test with a heavy plugin playing on its own thread: a click took 10.6 ms before, 0.2 ms now.

**A render hung before it started.** Before rendering, plugins are switched to offline mode, which needs each one set up again (0.8.6's fix for Kontakt rendering silence). It was doing that to **every** plugin in the song, then setting up **everything** again, twice per render and for every stretch of a Render in Place. Now:
- Only the plugins that will be heard in the render are switched: the tracks being rendered, the FX and group channels they reach, and the master's.
- Only the plugins that switched are set up again.
- Render in Place and freezing several tracks switch the plugins once for the whole batch, not once per stretch.

**A track not soloed acted as if muted.** A soloed track silences every track that isn't soloed, which is what solo does. The bug was solos you couldn't see:
- When you rendered a soloed track in place and the original was hidden or disabled, it stayed soloed, out of sight, and silenced everything, including the new rendered track.
- **Now:** hiding or disabling a track clears its solo, and a disabled track's solo doesn't count (for songs saved before this). When Render in Place mutes, hides, disables or removes a soloed source, the solo moves to the rendered track.
- **New, from the manual:** **M** and **S** keys in the track list's header (Deactivate All Mute States / Deactivate All Solo States). They light while any track is muted or soloed, hidden ones included. Click to turn them all off.
- **Ctrl-click S** in the Inspector or the mixer: exclusive solo, which solos that track and turns every other solo off (the manual's).

**The track rows: no M, S, REC, R, W** (you asked; they're in the Inspector and the mixer).
- The row keeps its name, level, volume knob and automation arrow, plus MON on audio tracks (it wasn't on your list).
- Under the name, the row says what's on: SOLO, MUTED, REC, READ or WRITE, FROZEN.
- The MASTER row keeps its R and W, since the master has no Inspector.

**Typing a value:** double-click a fader or a pan knob, type, and press Enter.
- **Where:** in the mixer (the master's fader too), in the Inspector, and the track's volume knob. Also on the numbers: the one under each mixer fader and pan, and the Inspector's VOL and PAN readouts.
- **Volume:** -6, +3 dB, -12.5, or -inf.
- **Pan:** L30, R15 or C, or a number (-30 is left, 30 is right).
- A value it can't read shows "?" so you can try again. Esc or a click elsewhere leaves it as it was. Each typed value is one undo step.
- **Changed:** double-click no longer resets to 0 dB or the centre. **Ctrl-click** does, as before.

Not checked here: your machine. I found the slow plugin question by reading JUCE's code, not by running Kontakt (there are no real plugins in the cloud). So please check that clicks in the ruler and the cycle key no longer stick, and how long a Render in Place takes to start.

## 0.9.8

Freeze and track presets (the two extras you chose for the Inspector).

**Freeze** (as the manual's Freeze Channel): it turns a heavy instrument track into a plain audio file, so the computer doesn't have to run the instrument and its effects any more.
- **How:** the Inspector's new **FREEZE** key, or right-click the track > **Freeze Track** (with several tracks selected: **Freeze Selected Tracks**). You choose the **tail**: none, 2, 5, 10 or 30 seconds of sound left ringing after the last part (a reverb's or a long release's).
- **What happens:**
  - The instrument and its insert effects are rendered from the song's start to the last part's end (plus the tail), into a **Freeze** folder beside the song's recordings.
  - Then the instrument and the effects are unloaded, freeing their memory and CPU. Their settings are kept.
  - The track plays the file instead. The fader, pan, mute, solo and sends still work live, and so does their automation.
- **While frozen:**
  - FREEZE is lit, and the track says FROZEN.
  - Its parts are veiled and stamped FROZEN. They can't be edited: any change to them is put back.
  - The instrument and the effects can't be changed, and the track can't be armed.
- **Unfreeze:** click FREEZE again (or right-click > **Unfreeze Track**). You choose to **keep** or **delete** the freeze file, as the manual has it. The instrument and effects load again with their settings.
- Saved with the song: a frozen track opens frozen, without loading its plugins. Save As copies the freeze files to the new place.
- Audio tracks can be frozen too (their effects rendered in).

**Track presets** (as the manual's Track Presets): a track's sound saved to a file and used again.
- **What's in one:**
  - The instrument and every insert effect, with their settings as they are now (a Kontakt patch, an amp's knobs).
  - The fader and pan, the colour and the Quick Controls.
  - The MIDI channel, or an audio track's input.
- **What isn't in one:** the parts, the automation, the sends and the output. Those belong to the song.
- **Save:** right-click a track > **Save Track Preset...**, or the Inspector's **PRESET** key. Presets go in Documents/Paragon PR7-S/Track Presets (`.pr7track` files).
- **Load:** right-click > **Load Track Preset...** (or PRESET). It replaces the track's instrument, effects and mix, and keeps its parts and name (as the manual has it).
  - It only goes onto a track of the same kind: an instrument preset onto an instrument track, an audio one onto an audio track.
  - It isn't an undo step, as in the manual.
- **New track:** + ADD TRACK > **Track from a preset...**. The new track goes under the selected one, with the preset's name.

**Also fixed:** after a render (Export, Render in Place, Freeze), the first playback no longer glides from the render's fader levels to the song's.

**Our choices, where the manual differs or says nothing:**
- Freeze always takes the inserts in and always unloads the instrument. The manual makes both of these options.
- Freeze renders all the effects before the live fader, including those after the fader.
- Change the tempo after freezing and the frozen file won't follow it: unfreeze and freeze again.
- No multi-track presets and no MediaBay browser: a file chooser instead.

Not checked here: how much CPU freezing saves with your own plugins (Kontakt, SD3), so please freeze one of them and watch the CPU screen.

## 0.9.7

Importing into a song that already has something in it: "This song" did nothing.

- **Why:** IMPORT asked a question ("New song" or "This song"), and the file chooser opened from inside that question's answer. On Windows the chooser opened as the question box closed and went with it, so nothing happened.
- **Now:** there's no question box. The IMPORT menu has every choice in it, and the file chooser opens after the menu has gone:
  - **MIDI files into this song...**: each track of each file becomes a new track, starting at bar 1.
  - **MIDI files as a new song...**: the first file's tempo and time signature.
  - **Audio files, a track each...**: each file on its own track, all starting at the playhead.
  - **Audio files, one after another on one track...**: on the selected audio track (else a new one), from the playhead.
- Several audio files dropped on the arrangement give a small menu where they're dropped: **A track each** or **One after another on one track**.
- Not checked here: Windows' own file chooser (there's no Windows in the cloud), so please try IMPORT > MIDI files into this song twice in a row.

## 0.9.6

Quick Controls: 8 per track, in the Inspector (as the manual's Track Quick Controls).

- **A new Inspector section, QUICK CONTROLS**, at the bottom: 8 slots per track, QC 1 to QC 8.
- **Click a slot's name** to choose what it controls: any of the track's controls, the same list the automation lanes offer.
  - The track's volume, pan and mute, and its sends.
  - Every knob of its instrument (Kontakt's, for example).
  - Every knob of each of its effects.
  - **None** empties the slot.
- **Drag its bar** to move that control, the same as moving it in the mixer or in the plugin's own window. Shift-drag moves it finely. The bar follows the control when the automation or the plugin's window moves it.
- **Automation:** with the track's **W** on while playing, moving a Quick Control writes automation, as moving the control itself does. R plays it back.
- **Right-click the QUICK CONTROLS title** for:
  - **Show Automated QC Assignments** (the manual's): opens the automation lanes of the slots' controls that have automation.
  - **The instrument's first 8 knobs**: fills the slots with them.
  - **Clear all**.
- Saved with the song. Choosing a slot's control is an undo step. Removing an effect empties the slots that controlled it.
- **Different from the manual:**
  - It fills an instrument track's slots with the instrument's main parameters automatically. Here that's a menu item, because many instruments' first knobs aren't their main ones.
  - Assigning from a plugin's own window (right-click a knob) isn't possible here: that menu is the plugin's.
  - Remote controllers and QC presets aren't here yet.

## 0.9.5

Importing several files (you could only import one MIDI file at a time).

- **Why:** IMPORT > MIDI file's file chooser only let you pick **one** file. And several audio files always went onto one track, one after another, never onto separate tracks.
- **MIDI files:** IMPORT > MIDI file now lets you pick as many as you like (Ctrl-click or Shift-click in the file chooser). Each track in each file becomes a new track, as before.
  - Into a new song or this one: asked once, as before. For a new song, the first file sets its tempo and signature, and the rest go into it.
  - Dropping several .mid files on the arrangement imports them all, at the bar they're dropped on.
- **Audio files:** with several picked (or dropped), PR7-S asks, as the manual's import options do (Import Files on One Track):
  - **A track each:** every file on a track of its own, named after the file, all starting at the playhead (or the bar dropped on).
  - **One track:** one after another, as before.
  - One file goes on the selected audio track at the playhead (else a new track), as the manual has it.
- The manual's File > Import > MIDI File takes one file per import. Picking several at once is our addition, because you asked for it.
- Not checked here: Windows' own file chooser. The tests import five MIDI files in a row and three audio files a track each.

## 0.9.4

Random velocities in the key editor (your idea): three ranges, three keys.

- **Select some notes, then press:**
  - **Alt+B (LOW)**, **Alt+N (MID)** or **Alt+M (HIGH)**.
  - Or click LOW, MID or HIGH in the key editor's panel.
- Each selected note gets its own velocity, picked at random within that range.
- **The ranges start at** 40-70, 70-100 and 100-127. Each key shows its range.
- **Changing a range:** click the arrow beside HIGH. Each range has a slider with two handles (low and high, 1 to 127). PR7-S remembers your ranges for every song.
- **With no notes selected, nothing changes** (as you chose).
- The notes stay selected, so pressing the key again gives a new roll. Each roll is one undo step.
- Not in the manual: this is our design, from your description.

## 0.9.3

The key editor: twice the size, a pencil, a split tool, and whole and half note grids (as you asked).

- **Everything in the key editor is twice the size:** the text, the piano keys, the notes, the velocities, the ruler and the buttons.
  - A new **SIZE** box in the editor (100%, 150%, 200%) changes it; it starts at 200% and PR7-S remembers your choice.
  - **The trade-off:** docked, it shows fewer notes at once. Zoom out with G (Shift+G for shorter rows), give it more room by dragging the line above it, use its own WINDOW, or choose 150%.
- **DRAW shows a pencil** as the pointer instead of crosshairs. SPLIT shows scissors, as the arrangement's tools do.
- **SPLIT (3)** in the key editor, as the manual has it:
  - Click a note to cut it in two there, on the grid (hold Ctrl to cut anywhere).
  - If it's one of several selected notes, all the selected ones that cross that point are cut.
  - Each cut is one undo step.
- **GRID** now has **1/1** (whole note) and **1/2** (half note) as well as 1/4 down to 1/32. QUANTIZE uses whatever grid is chosen.

## 0.9.2

The lag fixed, several parts selected at once, and your Inspector and track list tweaks.

- **Fixed: everything lagged by seconds** (editing notes, moving the playhead, clicking anything).
  - **Why:** the arrangement redrew itself whole 30 times a second, all the time, even with nothing moving. So did the key editor. On a window across three screens, with a song full of parts, that kept the main thread (the part of the program that answers your mouse and keys) busy almost all the time, so every click waited in a queue.
  - **Now:** only the thin strip where the playhead was and where it is goes, when it moves; nothing when it doesn't. Redrawing also skips the parts and notes outside that strip.
  - **Measured here** on a 12-track song (40 parts a track) at three screens' width: 18.5 ms per frame before, 0.18 ms after, 30 times a second.
  - **Also:** the transport's position and CPU screens redraw only when what they show changes. The Inspector no longer asks Windows for the MIDI devices on every change (it was doing so on every playhead move); it asks when you open MIDI IN.
  - Not measured here: your computer (Windows, your song). Tell me if anything still lags, and what you were doing.
- **Select several parts** (as the manual's Object Selection tool):
  - Drag over empty space to draw a rectangle: every part it touches is selected. With Shift, they're added to the selection.
  - **Shift-click** adds a part or takes it away. **Ctrl+A** selects all.
  - **Drag one and they all move together**, keeping their places relative to each other, across tracks too. Alt-drag copies them; a part can only go to a track of the same kind, as the manual has it.
  - **Delete** deletes them all. **Ctrl+D** duplicates them as one block straight after.
  - **Ctrl+X / Ctrl+C** cut or copy them. **Ctrl+V** pastes at the playhead, from the selected track down. **Alt+V** pastes where they came from (the manual's Paste at Origin).
  - The right-click menu (Duplicate, Cut, Copy, Paste, Delete, Mute, Render in Place) works on all of them too.
  - Each of these is one undo step.
- **The Inspector:**
  - Drag its right edge to make it wider or narrower; PR7-S remembers the width.
  - **INSERTS shows 5 slots**; scroll for the other 11.
- **The track list:** the track's name is 1.7 times bigger, and the instrument's name is gone (it's in the Inspector). Double-click the name to rename it, as before. Right-click a track for its menu (instrument, Output, disable, hide...).
- **Not yet:** Quick Controls (next).

## 0.9.1

Disable and hide tracks, the Visibility tab, and Render in Place that disables and hides the original (as you asked, from the Cubase 15 manual).

- **Disable a track** (right-click it, or its instrument key: **Disable Track**, or **Disable Selected Tracks** for several):
  - It goes silent, and its instrument and effects are unloaded, so it uses no CPU and no memory.
  - Their settings are kept.
  - In the track list and arrangement it turns grey and its key says **DISABLED**. Its mixer strip goes away (as the manual has it), and it can't be armed.
- **Enable it again** with **Enable Track** in the same menu, or the **ENABLE TRACK** key in its Inspector. Its instrument and effects load again with their settings.
- Audio and instrument tracks can be disabled. FX and group channels can't, as in the manual.
- **Hide a track** (right-click: **Hide Track** / **Hide Selected Tracks**, or the Visibility tab):
  - It leaves the track list, the arrangement and the mixer, but it's still heard unless it's disabled.
  - Up and Down skip it, and pastes and ranges go past it.
- **The left zone's tabs: INSPECTOR | VISIBILITY.**
  - VISIBILITY lists every track with a box: ticked means shown, unticked means hidden.
  - Disabled tracks are marked DISABLED. **SHOW ALL** brings every hidden track back.
  - PR7-S remembers which tab was open.
- **Render in Place**, as the manual's Render dialog has it, for whole tracks:
  - **The original:** a new choice, **Disable the track**.
  - A new option, **Hide the track afterwards**.
  - So: render, then the original is disabled and hidden, and only the render shows. To change it: VISIBILITY, tick it, Enable Track, edit it, render again.
- Disabled and hidden are saved with the song, but they aren't undo steps.
- **Our choices:**
  - Hidden tracks also leave the mixer. The manual makes that a setting (Sync Visibility of Project and MixConsole); here it's always on.
  - A copy of a disabled track is enabled and shown.
- **Quick Controls:** 0.9.2 (after these).

## 0.9.0

The Inspector: the selected track's settings, left of the track list (as you asked, after the left zone in Cubase 15).

- **Where:** a panel on the left, the whole height of the window (beside the mixer too, when it's docked). It shows the track you last clicked.
- **Show or hide it:** the header's new **INSPECTOR** key, or **Ctrl+Alt+L** (the manual's Show/Hide Left Zone). PR7-S remembers whether it was open.
- **Sections:** click a section's title to fold it; folded sections stay folded next time.
  - **The track** (its name, in its colour): M, S, R, W and REC; MON on an audio track. Volume and pan (Ctrl-click or double-click resets them; Shift-drag for fine moves). The instrument: click it for the same menu as in the track list (open its window, change it, Output, delete); **EDIT** opens its window straight away.
  - **ROUTING:** for an instrument track, **MIDI IN** and **CHANNEL** (new, below); for an audio track, its **INPUT** (IN 1, IN 1+2...). **OUT:** the master or a group channel.
  - **INSERTS:** the track's 16 effect slots, the same as the mixer's; those below the orange line come after the fader.
  - **SENDS:** its 8 sends, the same as the mixer's (FX channels have none).
  - **FADER:** its mixer strip, with fader, pan, M S R W and its level meter.
- **New: MIDI IN.** Choose **ALL MIDI INPUTS** (as before) or one keyboard. Only that keyboard then plays, and records, when the track is armed or selected. A keyboard the song asks for but that isn't plugged in stays listed, marked NOT CONNECTED.
- **New: CHANNEL.** This is the MIDI channel (1 to 16) the track's notes go to its instrument on, for an instrument that listens on one channel only, such as each part of a Kontakt multi. What you play live goes out on that channel too. It's 1 unless you change it, as before.
  - In my question I described it as a filter on what comes in. Cubase's Routing channel is what the instrument receives, so I built it that way.
- Both are saved with the song, and Undo covers them.
- **Not in this version:**
  - Quick Controls (0.9.1).
  - Track presets and Freeze (0.9.2).
  - The Equalizer (later, as you said).
  - Track Versions and MIDI Inserts (you crossed them out).
- Not checked here: real MIDI keyboards (there are none in the cloud). The tests drive the filter with device names.

## 0.8.6

Render in Place (and EXPORT) with Kontakt, Superior Drummer and other plug-ins.

- **Fixed: plug-in instruments rendered silence.** A render runs faster than real time. PR7-S tells every plug-in so ("offline"), so it can take its time, for example to load samples from disk.
  - A plug-in reads that only when it's set up, and PR7-S didn't set them up again. So Kontakt and Superior Drummer were told "offline" while still set up for real time, and they played nothing.
  - Paragon Synth doesn't care about the difference, which is why its tracks rendered fine.
  - Now each plug-in is set up again for the render, and again for playing afterwards.
- Not checked here: Kontakt and Superior Drummer themselves (they aren't in the cloud). A test instrument that behaves the way they did (silent unless set up for the mode it's told) renders silence without the fix and sound with it.

## 0.8.5

The buffer size: how to get 2048 samples with your interface.

- **Why the buffer was stuck small:** a program can only offer the buffer sizes the driver gives it.
  - **Windows Audio** (what PR7-S chose the first time) runs at the one size Windows sets, about 10 ms (480 samples), and it can't be changed.
  - An **ASIO** driver gives its own list. Many, the AXE I/O's among them, give only the size set in their own control panel.
- **ASIO the first time:** on a first start, PR7-S now picks **ASIO** when an ASIO driver is installed. If you already chose a driver, it stays: pick ASIO in SETTINGS > Audio device type.
- **SETTINGS says what the buffer is and how to raise it:**
  - The size now, in samples and milliseconds, and what your driver type allows.
  - For ASIO: **CONTROL PANEL** opens the driver's own panel. Choose 2048 there and close it.
  - **RELOAD DRIVER** (new) opens the device again, so the new size is read even if the driver doesn't say it changed.
  - Changing the size in the interface's own app while PR7-S is open may not work, because the driver is in use.
- **SETTINGS' device choices scroll** inside the page, so the CONTROL PANEL key at their foot can't end up under the FINISH row with many inputs on.
- Not checked here: a real AXE I/O on Windows (there's no Windows or audio interface in the cloud). The tests use a stand-in ASIO driver that reports only its panel's size, as the AXE I/O's is said to.

ASIO is a trademark and software of Steinberg Media Technologies GmbH.

## 0.8.4

Render in Place, tool icons, and the transport rearranged as you asked.

- **Render in Place** (as the Cubase 15 manual's Rendering Audio and MIDI): right-click a part, a range or a track for **Render in Place...** (or **as last time**, without the page). What's chosen becomes audio on a **new audio track straight under its track**, the clips where the parts were (the files in the song's audio folder).
  - **Clips:** a clip for each part, parts end to end joined into blocks, or one clip over them all.
  - **What's in it:** **Dry** (the instrument alone; the new track gets its effects, fader, pan and sends), **Channel settings** (through its effects and sends; the new track gets the fader and pan), **Complete signal path** (fader and pan too), or that **plus the master's** effects and fader.
  - **Tail:** none, 1 to 4 bars or 1 to 10 seconds, so reverbs and delays ring out (it stops early once silent). **Bits:** 16, 24 or 32-bit float.
  - **The original:** kept, muted (the parts rendered, or the track), or removed (a track rendered whole). Your choices are kept for next time.
- **Fixed: an export started at the levels as set.** If a fader (or a send, or the master) had just moved, the first moments of an exported file still glided from where it was. Now everything is at its setting from the first sample.
- **Tool icons:** each tool's key has its picture (an arrow, a range, scissors, glue, an eraser, a magnifier, an X, a pencil, a speaker), and over the tracks the **mouse pointer becomes the tool's icon**, so you always see which tool you're using.
- **Keys that are on turn black** on the black and neon finishes (they used to keep their red and light pale gold, which was hard to see). On the white finish the keys are black already: a lit one has orange lettering.
- **The transport:** **AUTO-SCROLL** (and its arrow) moved onto it, next to HOME, with F stamped under it. The **CPU meter** is now a small screen like TEMPO, between CLICK and the position screen: the average load in big figures, the peak under it, **OVER** lit red after a dropout (click to reset).
- **+ ADD TRACK** moved to the top of the track list.
- **Ctrl-click / Alt-click anywhere in the ruler** set the left / right locator (before, only the ruler's top strip did; lower down, the playhead moved).
- **Spanning your screens** now opens the **mixer docked, as short as it goes, its inserts and sends hidden**. Change it as you like; it's only set as the window goes wide.
- **Drop-down lists, menus and text boxes** (the export page, right-click menus) are in the family's colours now (they were a blue-grey).
- **Not there yet** (from Render in Place): disabling or hiding the source tracks, a folder of your choice for the files, and mixing several tracks down to one file.

## 0.8.3

Audio file import, a CPU meter, and a layout made for a window spanning three screens.

- **Import audio files:** **IMPORT** now asks **MIDI file** or **Audio files**. Choose one or more **WAV, AIFF, FLAC, Ogg or MP3** files: they go in at the playhead on the selected audio track (or a new one, stereo if the file is), one after another. Or **drag them from Explorer** onto the arrangement: onto an audio track, at the bar you drop them on (anywhere else: a new audio track).
  - Each file is **copied into the song's audio folder** ("<song> Audio", as your recordings are), so the song keeps working if the original moves. FLAC, Ogg and MP3 are written there as WAV files.
  - A file at another sample rate than your interface's plays at the right speed (converted as it plays, as recordings are).
  - **Not there yet:** imported audio doesn't follow tempo changes (no time-stretching), and a stereo file isn't split into two mono tracks. WMA isn't read.
- **CPU meter** (in the transport, beside OUT, as the manual's Audio Performance meter): how much of each audio block's time the processing takes. The left column is the **average**, the right one the **peak**; at the top, all the time there is. The light above them turns **red for an overload** (a block that took longer than it lasts: a dropout, a click or gap in the sound) and stays lit until you click the meter. Hover over it for the numbers. If it goes red: a bigger buffer in SETTINGS, or fewer effects and instruments playing at once.
- **Spanning three screens:** from 2400 pixels wide (SPAN ALL SCREENS), the window lays itself out for it:
  - The **position screen** stops stretching (540 pixels), with the **transport keys** on its left and the **tempo, signature and the TOOLS** on its right (the tools row under the transport goes, giving the tracks its room). They sit together in the middle, so on three 1920-pixel screens they're all on the middle one, none cut by a screen's edge.
  - The **header's keys** (NEW to R/W) are in the middle too. The PR7-S mark stays on the left, PLUGINS and SETTINGS on the right, OUT and CPU at the right end of the transport.
  - On one screen it's as before.

## 0.8.2

Moving tracks around, setting the cycle with the Cubase 15 manual's clicks and keys, and the studio's window across all your screens.

- **The cycle (the left and right locators):**
  - **Ctrl-click** in the top strip of the ruler sets the left locator there; **Alt-click** sets the right one; **Ctrl+Alt-click** sets both round the grid step you click in. (Past each other, they swap.)
  - **Each locator has a handle** (a small white flag at each end of the cycle): drag one to move just that end. Dragging inside the cycle still moves the whole thing.
  - **P** sets the locators round the selected part or range; **Alt+P** does that and plays it round and round.
  - **Number pad 1 / 2** go to the left / right locator; **Ctrl + number pad 1 / 2** set it to the playhead.
- **Tracks:**
  - **Drag a track up or down** in the track list (by its name or an empty spot): an orange line shows where it will go. The mixer's strips follow. **Ctrl+Z** puts the order back.
  - **Select several:** Ctrl-click adds or removes one, Shift-click selects a run (Shift-click a selected one to drop it). Dragging one of them moves them all, keeping their order.
  - **Up / Down arrows** step through the tracks (and, if a part was selected, select the first part on the track).
  - **The track's right-click menu:** Duplicate track (straight under it, with its parts, instrument, effects and their settings, sends, automation and mix), Move track (to the top, up one, down one, to the bottom), Delete the selected tracks, Remove empty tracks.
  - **Shift+Delete** deletes the selected tracks (it asks first if any has something on it: deleting tracks can't be undone yet).
  - **Double-click the empty space under the tracks** for a new track like the selected one (an audio track mono or stereo as it is, a group or FX channel), else one on the Paragon Synth.
- **Your window across all your screens:** SETTINGS > **SPAN ALL SCREENS** stretches the studio across every monitor (Windows' maximize only fills one), as tall as they all are; click it again (it then reads **BACK TO ONE SCREEN**) to put it back. And the window now opens where you left it, on one screen or across three.
- **Our choices:** a duplicated track is named "<name> copy"; Ctrl+Alt-click's range is one grid step.
- **Not there yet** (from the same chapters): typing the locator positions (Shift+L / Shift+R / Shift+D), Fill Loop, cycle markers, folder tracks, a track's own height (dragging its bottom edge), disabling tracks, Find Track. Ask when you want any of them.

## 0.8.1

The Range Selection tool: select a stretch of time across tracks, whatever the parts, and cut, copy, move or delete what's in it, as the Cubase 15 manual's Range Editing chapter describes.

- **RANGE (2)** in the TOOLS row. **Drag** across the tracks to select a range: a stretch of time on the tracks you drag over (snapped to the grid; Ctrl for anywhere). It's shaded, with orange edges.
  - **Double-click a part** for a range over it, or **between parts** for the gap.
  - **Drag its edges** to change it; **Shift-drag** outside it to stretch it there (and to that track).
  - **Drag inside it** to move what's in it somewhere else, on these tracks or others (**Alt-drag** copies it). The range goes with it.
  - **Right-click it** for its menu. **Esc**, or a click elsewhere with RANGE, clears it. Choosing another tool keeps it.
- **What you can do with it** (the manual's keys):
  - **Shift+X:** split the parts at its edges.
  - **Delete:** remove what's in it, leaving the gap. **Shift+Backspace (Delete Time):** remove it and close the gap (everything after moves back).
  - **Ctrl+X / Ctrl+C:** cut / copy what's in it. **Ctrl+V:** paste at the playhead, on the selected track and the ones below it. **Ctrl+Shift+X (Cut Time)** closes the gap; **Ctrl+Shift+V (Paste Time)** makes room first.
  - **Ctrl+D:** duplicate it straight after itself. **Ctrl+Shift+E (Insert Silence):** everything from its start moves on by its length.
  - **Crop** (in its menu): parts crossing its edges are cut down to it.
- **Parts crossing its edges** are cut there first, so only what's inside is touched (a note across an edge is split in two, as SPLIT does).
- **Ctrl+C / X / V** go to the range, or to the key editor's notes after a click in the editor; Ctrl+V pastes whichever you copied last.
- **Each edit is one undo step.**
- **Not there yet:** automation points in a range (Delete Time and Insert Silence move the parts, not the automation under them); adding or leaving out single tracks with Ctrl-click; the Range Start / End boxes of the manual's info line; snapping to zero crossings. Ask when you want them.

## 0.8.0

Editing tools for the arrangement, with the Cubase 15 manual's keys: cut, join, mute, erase and draw parts.

- **A TOOLS row over the arrangement:** click a tool, or press its number key (as the manual has them). **F9 / F10** go to the previous / next tool. What a click on a track does depends on the tool chosen; the ruler, automation lanes and right-click menus work as before.
  - **SELECT (1):** as before (select, move, Alt-drag to copy, resize). New: **Alt-click** a part to split it there; **Alt-drag** on an empty stretch of an instrument track to draw a new part.
  - **SPLIT (3):** click a part to cut it in two there (on the grid; hold **Ctrl** for anywhere). A line shows where it will cut. **Alt-click:** into equal pieces that long, all the way along.
  - **GLUE (4):** click a part to join it to the next one on its track. **Alt-click:** to all the parts after it. The gaps between them stay silent.
  - **ERASE (5):** click a part to delete it. **Alt-click:** it and every part after it on its track.
  - **ZOOM (6):** click to zoom in there (Alt-click to zoom out), or drag across a stretch to fill the view with it.
  - **MUTE (7):** click a part to mute it (click again to unmute), or drag a rectangle over several. Muted parts stay in the song, greyed out and marked MUTED, but aren't played (or exported). They're saved with the song.
  - **DRAW (8):** drag on an instrument track to draw a new empty part (whole grid steps).
  - **PLAY (9):** hold the mouse down on the tracks to play from there; let go to stop, and the playhead goes back where it was.
- **Alt+X (Split at Cursor):** splits every part the playhead is in, on all tracks, or only the selected part if one is selected.
- **The part's right-click menu** has Mute / Unmute, Split at the playhead and Glue to the next part.
- **Splitting through a note** cuts the note in two, so nothing is lost or left hanging past the end of its part (the manual's "Split MIDI Events" option, which we've chosen to always use). **Audio clips** split cleanly: the second half carries on exactly where the first stops, and the fade-in stays with the first half and the fade-out with the second.
- **Gluing audio:** a clip glues to the one cut from the same recording right after it (a split glued back together). Gluing different recordings would need an audio part that holds several clips, which PR7-S doesn't have yet, so it says so instead.
- **The docked mixer** opens tall enough for its inserts and a full fader at first (the new tools row took some height); drag the line above it as before.
- **Not there yet:** the **Range Selection** tool (2), with Split Range and cutting or deleting a stretch across tracks; selecting several parts at once (Shift-click, a rectangle) for the other tools and Edit menu commands; the right-click toolbox. Ask when you want them: Range Selection would be the natural next step.

## 0.7.3

The rest of the Cubase 15 manual's zoom and Auto-Scroll options.

- **Taller or shorter rows: Shift+H and Shift+G** (or **Ctrl+Shift+mouse wheel**), as the manual has them. In the arrangement, every row grows or shrinks together, so tracks with automation lanes open keep their proportions. They go from half height to three times. In the key editor (after a click in it), the note rows get taller or shorter, the note in the middle staying put.
- **Short tracks show one line:** below full height, a track's row in the track list keeps its name, M, S and REC, and puts away its instrument, R/W and level until you zoom back in.
- **Auto-Scroll's settings:** the small **arrow** beside each **AUTO-SCROLL** key (over the track list, and in the key editor) opens the manual's menu:
  - **Page Scroll** (as before): the page turns when the playhead reaches the right edge.
  - **Stationary Cursor:** while playing, the playhead stays in the middle and the song moves under it.
  - **Suspend Auto-Scroll when Editing:** a click in the tracks (or the notes) while playing stops the view following, so it doesn't move while you edit. It carries on when playback stops, or when you click AUTO-SCROLL (or press F). Meanwhile the key reads **SUSPENDED** (and lights pink on the white finish).
  - The arrangement and the key editor each have their own settings, and both are remembered.
- **Our choices:** the row heights' range, and the zoom steps (a quarter taller each Shift+H). The zooms aren't saved with the song yet.

## 0.7.2

Getting around the song: zooming and following the playhead with the Cubase 15 manual's keys, scroll bars, and a lower zone you can resize.

- **Zoom with H and G** (the manual's keys: **H zooms in, G zooms out**), a step at a time, centred on the playhead. **Shift+F** zooms out to show the whole song. They work in the arrangement, or in the key editor after you've clicked in it (each has its own zoom). Ctrl+mouse wheel still zooms round the mouse.
- **F turns Auto-Scroll on and off:** while it's on, the view turns the page when the playhead reaches the right edge (the manual's Page Scroll), and follows the playhead when it jumps somewhere out of sight (Home, for example). The arrangement and the key editor each have their own, as in the manual, with an **AUTO-SCROLL** key that's lit while it's on (over the track list, and in the key editor's panel). Both start on, as before, and are remembered.
- **Scroll bars** under and beside the arrangement and the key editor: drag them to go left and right along the song, and up and down the tracks (or the notes). The mouse wheel still scrolls too (Shift+wheel across). The bar goes 8 bars past the last part (at least 32 bars; our choice, as there's no project length to set yet).
- **Resize the lower zone:** drag the line above the docked mixer or key editor up or down. Each remembers its own height. The arrangement always keeps some room.
- **Hide the mixer's racks:** click the lit **INSERTS** (or **SENDS**) key in the mixer's bar to hide them. Then only the faders, pan and M/S/R/W show, and you can drag the docked mixer much shorter. Click **INSERTS** or **SENDS** to show them again (remembered). This is our design: the manual sets this up in a Window Layout pane.
- **Fixed:** the mixer's scroll bar was JUCE's default blue. Scroll bars are now in the family's orange.
- **Not there yet** (from the same chapters): vertical zoom (Shift+H / Shift+G: taller or shorter tracks), the Stationary Cursor mode (the playhead stays in the middle and the song scrolls under it), and Suspend Auto-Scroll When Editing. Ask when you want any of these.

## 0.7.1

MIDI file import: bring in a song, a drum groove or a bass line from a .mid file, as the Cubase 15 manual's File > Import > MIDI File does.

- **IMPORT** (in the header, after SAVE AS): choose a .mid file. If your song already has something in it, it asks first: **New song** (with the file's tempo and time signature) or **This song** (at bar 1, keeping your tempo).
- **Or drag a .mid file** from Explorer onto the arrangement: it goes into this song at the bar you drop it on.
- **Each track in the file becomes an instrument track** on the Paragon Synth (switch it to any of your VST3 instruments from its button), named as in the file, its notes in one part over the bars they're in. Timing, pitch and velocity come across as they are.
- **A file with everything on one track** (a type-0 file) is split into a track per MIDI channel (as the manual's "Auto Dissolve Format 0"), so the drums (channel 10) get a track of their own.
- **Our choices** (the manual leaves these to preferences):
  - Into this song, your tempo is kept and the notes land on its beats (the manual's "Ignore Master Track Events on Merge").
  - Into a new song, it takes the file's first tempo and time signature.
  - A dropped file makes a track for each of its tracks, at the bar it's dropped on.
- **Not there yet:** controllers (mod wheel, sustain, volume: PR7-S has no MIDI controller lanes yet), tempo changes partway through (a song has one tempo), program changes, markers and lyrics. MIDI export is not there either. Ask when you want any of these.

## 0.7.0

Sends, FX channels and group channels: one reverb (or delay) that every track can send some of its sound to, and submixes with one fader, as the Cubase 15 manual describes.

- **FX channels:** **+ ADD TRACK** > **FX channel** (empty, or **FX channel with** one of your effects, which goes in its first insert). It's named as the manual's are: "FX 1-<effect>". It takes what the tracks' sends give it, through its inserts, then its own fader (the effect's return) into the master.
- **Sends:** in the mixer, **SENDS** (next to **INSERTS** in its bar) shows each channel's 8 sends instead of its inserts.
  - Click an empty send to choose an FX channel, or **Add FX Channel to Send** to make a new one and send to it in one go.
  - The **dot** turns a send on or off. **Drag** across it for its level (**Shift** for fine moves). **Ctrl-click** sets 0 dB.
  - Right-click for its FX channel, **Move to Pre-Fader** or **Move to Post-Fader**, **Remove**, and **Bypass All Sends of This Channel**. **PRE** marks one before the fader.
  - After the fader (the default), turning the track down turns its send down too. Before the fader, the send stays as it is, which is handy for a reverb you want to keep while the dry track fades.
  - A new send starts on, after the fader, at 0 dB. The manual leaves these to a preference, so they're our choice.
  - Send levels can be automated and written like faders: each one has a lane ("Send 1: FX 1-...").
- **Group channels:** **+ ADD TRACK** > **Group channel**. Route tracks to it with **OUT** under their name in the mixer, or **Output** in their menu in the track list. They go through the group's effects and fader together (a drum bus, the backing vocals). A group can send to FX channels too.
- **Solo:** soloing a track doesn't silence the FX and group channels it goes through, so you still hear its reverb.
- FX and group channels have no parts and record nothing (no REC). Their rows show what they are. An FX channel's button opens its effect's window.
- **Export** includes everything.
- **Not there yet:** sends' own pan, FX channels feeding a group (they go to the master), groups feeding other groups, and side-chains. The number of sends (8) is our choice: the manual doesn't give one.

## 0.6.0

Automation: volume, pan, mute and any plugin knob moving on their own as the song plays, written by hand or drawn, as the Cubase 15 manual's automation chapter describes.

- **R and W** on every track (in the track list and the mixer) and on the master:
  - **R (read)** plays its automation back. The fader, pan and mute move with it.
  - **W (write)** records what you do to its controls while playing. W turns R on too.
  - **R and W in the header** turn them on or off for every track (**Alt+R**, **Alt+W**). They're lit while any track's are on.
  - Lit colours: R pink, W red, W orange while it's writing.
  - Record-arm on the track list is now **REC** (R is automation's, as in the manual).
- **Writing (Touch):** with W on, play and move a fader, a pan knob, or a knob in a plugin's own window (the PR7 plugins too). It's written while you hold it. Let go and the control returns to what it was (over 0.1 s: our choice, the manual gives no default).
  - **Mute** is an on/off switch: a click on M is written from there until you stop (as the manual's Auto-Latch).
  - Writing also stops when you stop, turn W off, the cycle comes round, or you click in the ruler.
  - Each pass is one undo step.
- **Automation lanes** open under their track:
  - The small arrow at a track's lower left shows and hides them; right-click a track for **Show/Hide Automation** and **Show All Used Automation**.
  - Each lane shows one control: click its name for any other (volume, pan, mute, the instrument's knobs, each insert's knobs). The control it showed keeps its points, hidden (marked * in the list). **Remove Parameter** and **Remove Unused Parameters** are there too.
  - **M** mutes a lane (Mute Automation). **+** at a lane's lower left adds a lane for the next control.
  - The lane shows its value at the playhead.
- **Drawing and editing**, in the arrangement:
  - **Click** a lane to add a point (R comes on). A click on the line between two points adds nothing.
  - **Alt-drag** draws several points.
  - **Drag from an empty spot** to select points in a rectangle; **Shift-click** adds or removes one.
  - **Drag** selected points to move them (snapped to the grid). **Ctrl:** one direction only. **Ctrl and another key:** no snapping. **Alt-drag** copies them.
  - **Delete** removes the selected points. **Esc** while dragging puts them back. Right-click: **Select All Events**.
  - A lane with no points shows a dotted line at the control's setting. With R off, or the lane muted, its curve is grey.
  - Volume, pan and plugin knobs ramp in straight lines between points; mute jumps.
- **The master** has a row at the bottom of the track list: its R, W and lanes (its volume, its effects' knobs), for a fade-out at the end of the song, for example.
- **Export** includes the automation.
- **Not there yet:** curved (Bézier) lines between points, the Line tool's shapes (parabola, sine...), Trim, Fill, Suspend, copying automation between tracks, Auto-Latch and Cross-Over for faders (Touch only for now), and the Automation Panel (F6). Ask for any of these when you want them.

## 0.5.1

Checked against the Cubase Pro 15 manual (the owner's request), and the family's colours only.

- **Colours:** tracks now take only the Paragon family's colours: shades of red, pink and orange (red, hot pink, orange, rose, red-orange, deep pink, peach, crimson). No more blue, lime, violet or aqua. Songs saved with those colours open with their new ones.
- **Mixer: 16 insert slots** (was 8), each effect in a slot of its own: removing one leaves its slot empty, and the others stay where they are. At least 8 are shown, more as you fill them.
- **Inserts after the fader:** click an effect > **Set as Last Pre-Fader Slot**, and the slots below it come after the fader and pan (below an orange line, tinted). Use it for a limiter on the master, for example. **All Slots Before the Fader** puts it back. By default, every slot is before the fader.
- **Faders and pan:** **Ctrl-click** resets them (0 dB, centre); **Shift-drag** moves them finely. Double-click still resets.
- **Arrangement:**
  - **Ctrl-drag** keeps a part to one direction (along the song, or to another track). Only **Alt-drag** copies now.
  - **Ctrl** turns snapping off while resizing, trimming or fading (**Ctrl+Shift** while moving). Shift no longer picks a finer grid.
  - In the ruler's top strip, **click inside the cycle's range** to turn CYCLE on or off, and **drag inside it** to move it.
  - **Double-click between the locators** for an empty part from the left locator to the right.
  - The last track can no longer hide under + ADD TRACK: scrolling goes far enough.
- **Key editor:**
  - **Ctrl** (not Shift) turns snapping off. Ctrl while moving notes keeps them to one direction (in time, or in pitch).
  - **Double-click a note** to delete it.
  - **Ctrl+V** always pastes at the playhead; if that's outside the part, the part grows to hold the notes.
  - **Ctrl+D** duplicates the selected notes straight after themselves (what pasting again and again used to do).
  - **Quantize** keeps every note: two of the same pitch that land together both stay.
- **Recording audio in a cycle** keeps the **last** complete pass (we kept the first). Stop during the first pass and you get what there is of it. The earlier passes stay in the file for takes and comping later.
- **Export:**
  - **32-bit float** WAV is offered (best for more work in a DAW).
  - The whole song now rings out after its end **until the sound has died away** (reverb and delay tails, a held note's release), up to 30 seconds, then stops. The 2-second box is gone.
  - Exporting the cycle stops at its end, as the manual's locator export does.
- **Not changed (your choice):** the keys stay as they are (R records, / cycles, Home goes to the start).

## 0.5.0

Export: your mix as a WAV file, to send, upload or master.

- **EXPORT** (in the header, after SAVE AS) asks what to export, then where to save it, then writes it behind a progress bar (**CANCEL** stops it and leaves no half-written file).
- **What:** the whole song (from bar 1 to the end of its last part), or the cycle. It opens on the cycle when CYCLE is on.
- **Everything you hear goes in:** every track through its effects, fader and pan, then the master's effects and fader. Mute and solo count, as they do when playing. The cycle doesn't repeat in the export: it's played once, straight through.
- **Sample rate:** your interface's, or 44.1, 48, 88.2 or 96 kHz. Recordings are converted to the rate you pick.
- **16 or 24 bit.** 24-bit is best for mastering or more work; 16-bit is CD quality.
- **The click** is left out unless you tick it.
- **Let effects ring out:** two more seconds after the end, so reverb and delay tails aren't cut off. Nothing new starts in them: notes and clips stop at the end, and only what's already sounding carries on.
- **Faster than real time:** a song is written in a fraction of its length. The interface is quiet while it writes, and everything (where you were, the sample rate) is as it was afterwards. Instruments and effects are told it's an offline render, as other DAWs do, so samplers wait for their samples instead of dropping notes.
- **Not there yet:** dithering for 16-bit (it's rounded, which is fine for most mixes but not quite mastering-grade), exporting each track to its own file (stems), MP3 or FLAC, and a note held from before the start of the cycle isn't heard in a cycle export (only notes that start inside it). Ask for any of these when you want them.

## 0.4.0

Audio tracks: record your guitar (or anything) through your interface, and ASIO on Windows.

- **Audio tracks:** + ADD TRACK > **Audio track (mono)** for a guitar or a voice, or **(stereo)** for a pair of inputs. Where an instrument track shows its instrument, an audio track shows its **input** (IN 1, or IN 1+2): click it to choose another (or to delete the track).
- **MON** (on audio tracks): hear what comes in, through the track's effects and fader. Put PR7-G in its inserts and play through it.
- **Recording:** arm the audio track (R, or just select it) and press RECORD. What comes in becomes a **clip** on the track, shown as it records. It lands **exactly where you played it**: the studio places it at the sample recording started, and moves it earlier by your interface's own delay (in and out, as the driver reports it), so it lines up with what you were hearing. In a cycle, the first pass is kept (takes and comping come later).
- **The recordings** are WAV files (24-bit, at your interface's sample rate). Until a song is saved they go in Documents > Paragon PR7-S > Unsaved Recordings; **saving** puts them in a folder beside the song, "<song name> Audio" (Save As copies them to the new place). A song whose recordings are missing still opens and says which; their clips stay, silent, until the files are back.
- **Clips** show their waveform. Move them (onto another audio track too), Alt-drag to copy, Ctrl+D to duplicate, Delete. Drag a clip's **left edge** to trim its start (the audio stays where it is in the song), its **right edge** to trim its end (no further than the recording goes). Drag the small **handles** at its top corners to **fade** it in and out. Each edit is one undo step.
- **ASIO on Windows:** SETTINGS > **ASIO**, then your interface's ASIO driver (for the AXE I/O: IK Multimedia's, installed from IK's site), for the lowest delay between playing and hearing. Windows Audio is still there.
- **SETTINGS:** switch on the inputs you record from (up to 8). Audio tracks count them IN 1, IN 2... in the order they're on.
- **Fixed:** stopping, moving the position and pressing play straight away could carry on from where it stopped instead.
- **Not there yet:** takes and comping (a cycle keeps the first pass), splitting clips, clip volume, time-stretching (a clip plays at its own speed if you change the tempo), and very long recordings are held in memory whole (fine for songs; an hour of stereo takes about 1 GB). Ask for any of these when you want them.

## 0.3.2

The mixer in its own window with F3, as in Cubase; and PR7-C's meters.

- **F3** opens the mixer in a **window of its own**, full height, so the faders are long. Press F3 again to close it. The first time, it fills the screen the studio is on; after that it opens where you left it (another monitor, maximized, stretched).
- **Alt+F3**, or **MIXER** in the header, opens it **docked** under the arrangement, as before. Pressed again, it closes.
- Either key moves it if it's open the other way: F3 on the docked mixer moves it into its window, and Alt+F3 on the window brings it back under the arrangement. The WINDOW / DOCK button still works too.
- **PR7-C's meters**, everywhere in the studio: the mixer's channels and master, the track list and the transport's OUT. Fine LED segments on black glass, orange at the bottom shading to pink-red at the top (left to right in the track list), and the highest recent peak held lit for a moment. They read from -60 to +6 dB (digital full scale is 0), the same range as the faders. PR7-C's own meter reads like a console (0 there is 20 dB below full scale); the studio's is plain digital, so a meter near the top means near clipping.
- They keep their fine segments however tall the mixer is.

## 0.3.1

A new look for the lettering.

- **Bebas Neue everywhere:** the studio's text is now in Bebas Neue (tall, narrow capitals), from the buttons and track names to the note names, the menus and the GRID list. It's drawn a little larger than the old font so it reads at the same size. It's built into the app (free, under the SIL Open Font License), so it looks the same on every computer.
- Because Bebas has only capitals, names show in capitals: a track called "Synth 1" reads SYNTH 1. They're saved as you typed them.
- What stays as it was: the LED screens (position, tempo, signature), so they match their digits; and the tooltips.
- **White text** in the track list and the mixer, where it was orange: the instrument names, the effects in the inserts, the mixer's title and WINDOW button. Bypassed effects stay grey.

## 0.3.0

The mixer, and more room: the on-screen keyboard at the bottom of the window has gone, so the lower zone (the key editor, and now the mixer) reaches the bottom.

- **The mixer** (MIXER in the header, or **F3**), inspired by Cubase's MixConsole, in the PR7 look. It opens under the arrangement, where the key editor goes; one of the two is there at a time (opening one puts the other away). Its **WINDOW** button puts it in a window of its own (maximize it, or move it to another screen; it remembers where), and **DOCK** brings it back, as the key editor's does.
- **A channel strip for every track:** its colour and name, **8 inserts**, pan, **M** and **S**, the volume **fader** and its level. Click a strip to select its track. Double-click a fader for 0 dB, or the pan for the centre. A fader drag is one undo step, and you hear it as you move it.
- **The MASTER strip** on the right: every track goes into it, through its own 8 inserts, then its fader, to your speakers. Its level shows both sides.
- **Inserts are your VST3 effects**, including our PR7 plugins. Click an empty slot (the one with +) and pick an effect. Click one that's there to open its window, **Bypass** it, **Replace** it with another, or **Remove** it. The sound goes through a channel's inserts from top to bottom, and **then** its fader and pan, as on a mixing desk. A bypassed effect shows grey.
- **PLUGINS** (SCAN / OPTIONS) now finds your VST3 effects as well as instruments. If an effect's menu says none were found, scan first.
- **Mono effects** (some guitar plugins are) get both sides of the track mixed into their one input, and their output goes to both sides.
- **Saved with the song:** each effect and all its settings, whether it's bypassed, and the master's volume. A song opened on a computer that doesn't have one of its effects still opens and says which. The effect keeps its place (shown grey) with its settings, ready for when it's there, and the sound goes past it meanwhile. Songs from 0.2 open with the master at 0 dB and no effects.
- **The click** goes straight to your speakers, not through the master's effects, so a limiter there never squashes it.
- **Undo:** faders, pan, mute, solo and the master's volume. Adding, replacing, removing and bypassing effects aren't undone (as with instruments).
- **Fixed:** after adding a track, the first change to it (its volume, say) couldn't be undone (since 0.1.0).
- **The on-screen keyboard has gone**, as asked. To hear a note without a MIDI keyboard, click the key editor's piano keys. Recording needs a MIDI keyboard now.
- **Not there yet:** sends and effect (FX) channels, groups, a channel's EQ and dynamics built in, delay compensation for effects that delay the sound (lookahead limiters, linear-phase EQs: they'd be slightly late against the rest, by their own delay, usually a few milliseconds), and moving inserts by dragging. Ask for any of these when you want them.

## 0.2.2

Two additions to the key editor: its own window (as big as your screens), and copy and paste. (0.2.1 was never released: one of its tests failed on macOS, so everything is here.)

### The key editor in a window of its own

- **WINDOW** (next to CLOSE in the key editor) moves the editor out from under the arrangement into its own window, with the usual minimize, maximize and close buttons. Maximize it, or drag its edges across all your screens. The arrangement gets its full height back meanwhile.
- **DOCK** (the same button, in the window) puts it back under the arrangement.
- It remembers: where the window was and how big (or that it was maximized), and whether you last used it in its window. Close it while it's in its window, and next time you open the editor (double-click a part, KEY EDITOR, Ctrl+E) it opens in its window again, in the same place.
- Its title shows the part: "Key Editor: Clean Guitar".
- The studio's keys work in it as in the main window (Space to play and stop, R to record, and the editor's own: Delete, Up and Down, Q, 1 / 8 / 5). Escape closes it.
- When it moves to or from its window, it zooms to show the whole part across the new width.
- On Windows, the maximize button fills one screen (the one the window is on). To cover all three monitors, drag the window's edges across them once; it opens that size from then on. (If your graphics card joins the screens into one wide display, as NVIDIA Surround or AMD Eyefinity do, maximize covers all of them.)

### Copy and paste

- **Ctrl+C** copies the selected notes, **Ctrl+X** cuts them (copies, then removes), **Ctrl+V** pastes. The pasted notes keep their pitches, lengths, velocities and their timing against one another, and are selected afterwards, so you can move them straight away.
- **Where they go:** at the playhead, if it's inside the part (as in Cubase; click the editor's ruler to put it there). If it isn't, they go on the beat after the notes you copied, so pressing Ctrl+V again and again repeats a phrase in time. Notes that would land past the part's end aren't pasted (they wouldn't be heard).
- **Into another part:** copy, select another part in the arrangement (on any track), Ctrl+V: the notes go in at the playhead, or at that part's start.
- **Shift+A** selects all the notes (as Ctrl+A does).
- While the key editor is open, these four keys always go to it, even after a click in the arrangement (which has no copy and paste of its own yet).
- Each paste or cut is one undo step.

## 0.2.0

The piano roll: the **key editor**, for drawing and editing a part's notes, inspired by Cubase's key editor in its lower zone, in the PR7 look.

- **Opening it:** double-click a part (or right-click it, **Edit notes**), or press **KEY EDITOR** in the header (Ctrl+E). It opens below the arrangement and shows the part you last selected there; select another part and it follows. **CLOSE** or Escape closes it.
- **The piano down the side:** click a key to hear it. Keys light up while a note sounds (from the editor, the on-screen keyboard or your MIDI keyboard). Notes are named with middle C as **C3**, as Cubase counts.
- **Three tools** (on the left, or keys 1, 8 and 5):
  - **SELECT:** click a note to select it (Shift or Ctrl adds or removes); drag a box round several. Drag notes to move them in time and pitch; **Alt-drag** to copy them; drag a note's right end to make it longer or shorter (every selected note changes by the same amount). Double-click empty space for a new note.
  - **DRAW:** click for a new note, one grid step long; drag right as you click to make it longer. Click a note to remove it.
  - **ERASE:** click a note, or drag across several, to remove them.
  - You hear each note as you click or move it, through the track's instrument.
- **The grid:** 1/4, 1/8, 1/16, 1/32, 1/8 triplet or 1/16 triplet. Notes snap to it, a new note is one step long, and QUANTIZE uses it. Hold **Shift** while dragging for no snapping.
- **The velocity lane** under the notes: a bar for each note, as tall as it's played (0 to 127; a new note is 100). Click a bar, or drag across several, to set them. If any of the notes under the mouse are selected, only the selected ones change (so you can set one note of a chord). Notes are drawn brighter the harder they're played.
- **QUANTIZE** (or Q) moves the starts of the selected notes (all of them, with none selected) to the grid. It lines up with the song's bars, even in a part that doesn't start on a bar. Lengths stay as they were. Two notes of the same pitch that land on the same spot become one (the longer one).
- **Keys** after a click in the editor: Delete removes the selected notes, Up and Down move them a semitone (Shift: an octave), Ctrl+A selects them all, Q quantizes. After a click in the editor, Delete never removes the part (click the arrangement first for that).
- **Undo:** each edit (a drag, a click, a quantize) is one undo step.
- The editor has its own zoom and scroll: the wheel scrolls up and down the notes, Shift+wheel along the song, Ctrl+wheel zooms. Click its ruler to move the playhead; it turns the page while playing, like the arrangement.
- Notes outside the part are shaded and aren't heard (as in 0.1.0). A note can't be dragged out of its part.
- **Not there yet:** quantizing note lengths or ends, quantize strength or swing, controller lanes (pitch bend, modulation, sustain), the drum editor, and step entry from a MIDI keyboard. Ask for any of these when you want them. Songs from 0.1.0 open unchanged (the file format is the same).

## 0.1.0

The first Paragon PR7-S: the PR7 family's recording studio, a program of its own (Windows, macOS and Linux) with a workflow inspired by Cubase, in the PR7 look. This first stage records and plays MIDI with instruments.

- **Instrument tracks:** each plays the **Paragon Synth** (built in: a warm polyphonic synth, so there's sound before you install anything) or one of your **VST3 instruments**. **PLUGINS** finds them (SCAN / OPTIONS), and the instrument's own window opens from the track. Each track has its colour, name (double-click to rename), **M** mute, **S** solo, **R** record-arm, a volume knob and a level light.
- **Recording:** arm a track (selecting it arms it), press **RECORD** (or R) and play your MIDI keyboard or the on-screen one. What you play becomes a part on the track, from the bar you started in to the end of the bar you stopped in. In a cycle, every pass goes into one part. Press RECORD again while recording to stop recording and keep playing.
- **The arrangement:** parts show their notes. Move them (to another track too), Alt-drag to copy, drag the right edge to resize, double-click an empty lane for a new empty part, Delete to delete, Ctrl+D to duplicate. They snap to the beat, or the bar when zoomed out; Shift for sixteenths. Ctrl+wheel zooms, Shift+wheel scrolls along the song.
- **The transport:** a pearl PR7 unit with START, STOP, PLAY, RECORD, CYCLE and CLICK keys, and LED screens for the position (bars, beats, sixteenths and ticks, and minutes and seconds), the tempo (drag it, or double-click to type) and the time signature (click for the list). Click the ruler to move the playhead; drag across its top strip to set the cycle. Stop twice to go back to where playing started.
- **The click:** on every beat, higher on the first of the bar.
- **Songs** save and open as `.pr7s` files, with each instrument's settings. A song whose VST3 instrument isn't on this computer still opens, and says which tracks are silent.
- **Undo and redo** for part edits, recordings and the song's settings (adding and deleting tracks aren't undoable yet; deleting asks first).
- **Shortcuts** (each transport key shows its own under it): Space play/stop, R record, Home to the start, / cycle, C click, Delete, Ctrl+D duplicate, Ctrl+Z / Ctrl+Shift+Z undo / redo, Ctrl+N / O / S / Shift+S.
- **SETTINGS:** your audio interface, its sample rate and buffer size, the MIDI inputs (all on to start with) and the finish (Pearl White, White + Neon, Pearl Black).
- **Not there yet** (the next stages): the piano roll (0.2.0), the mixer with effects (0.3.0), audio tracks for recording guitar (0.4.0), and automation and exporting a mixdown (0.5.0). On Windows the audio goes through Windows Audio (WASAPI) for now; ASIO comes later.
