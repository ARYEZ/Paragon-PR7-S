#pragma once

#include <atomic>
#include <set>
#include <condition_variable>
#include <deque>
#include <thread>
#include <unordered_map>

#include <juce_audio_utils/juce_audio_utils.h>

#include "ProjectLibrary.h"
#include "Engine.h"
#include "PluginHost.h"
#include "Project.h"
#include "EditHistory.h"
#include "Warp.h"
#include "Sizing.h"
#include "Align.h"
#include "BreathFinder.h"
#include "VariAudio.h"
#include "VoiceEngine.h"
#include "Lines.h"
#include "Riffs.h"
#include "DragOut.h"
#include "DrumGenerator.h"
#include "DrumLearning.h"
#include "SectionPlan.h"
#include "RiffPaste.h"
#include "Patterns.h"
#include "Progressions.h"
#include "Melody.h"
#include "ChordDetect.h"
#include "KeyCheck.h"
#include "TempoDetect.h"
#include "MediaBay.h"
#include "Composer.h"
#include "SoloEngine.h"
#include "Blueprints.h"
#include "OptionFeel.h"
#include "Mp3Writer.h"
#include "AudioImport.h"
#include "StripPresets.h"
#include "StemSeparator.h"

#include <optional>
#include <mutex>

namespace pr7s
{
    struct MidiImport;   // (MidiImport.h)

    // The studio: the project, the engine that plays it, the instruments
    // and the audio and MIDI devices, and every action the screen offers
    // (tracks, parts, the transport, recording, undo, files). Message thread.
    // It tells its listeners (the screen) whenever anything changes.
    class Studio final : public juce::ChangeBroadcaster,
                         private juce::ChangeListener,
                         private juce::Timer
    {
    public:
        // `withDevices`: open the audio and MIDI devices and keep settings
        // (the app); off for tests, which call the engine's render themselves.
        explicit Studio (bool withDevices);
        ~Studio() override;

        const Project& getProject() const noexcept { return project; }
        // (0.34.3) Goes up with every change announced except a fader, pan or send level moved alone
        // (not writing automation): a view that saw this version already has only the mix to follow.
        juce::uint64 getChangeVersion() const noexcept { return changeVersion; }
        Engine& getEngine() noexcept { return engine; }
        PluginHost& getPluginHost() noexcept { return *host; }
        juce::AudioDeviceManager& getDeviceManager() noexcept { return devices; }
        juce::PropertiesFile* getSettings() noexcept { return settings.get(); }
        // (0.200.0, tests) A settings file of the test's own (a Studio made without devices has none).
        void setSettingsForTests (std::unique_ptr<juce::PropertiesFile> file) { settings = std::move (file); }
        // How strongly a file dragged in lights where it will land (0.18.2, the owner asked: a
        // setting in the Hub): 0.1 faint to 1 solid; settings key "dropHighlight", default 0.6.
        float getDropHighlight() const;
        void setDropHighlight (float);
        static constexpr float defaultDropHighlight = 0.6f;
        // (0.72.0, the owner asked) AUTO-SAVE: every so many minutes (0: off) while the song has
        // unsaved changes, a backup copy of it is written into `backupFolder()`: "Backups" beside the
        // song, or Documents/Paragon PR7-S/Backups for a song not saved yet. The song's own file is
        // never written by it (only SAVE does that). The newest `getAutoSaveKeep()` copies of a song are
        // kept, older ones deleted. Not while recording or rendering; not when nothing changed since
        // the last copy. A backup remembers where the song's recordings are, so it opens with them.
        // Settings keys "autoSaveMinutes" (default 5) and "autoSaveKeep" (default 10).
        // (0.80.0, the owner asked: the other DAW's Track Type Default Colors, one step further) What
        // a new track of each type starts with: a colour (none: AUTOMATIC, red, pink, orange in turn
        // by its place, as before) and its colour in the track list (on, 1-100 %). Settings key
        // "trackTypeLooks"; also SET TRACK COLOUR TO DEFAULT's colour. COLOUR IN ORDER still wins.
        struct TrackTypeLook
        {
            std::optional<juce::Colour> colour;
            bool listColour = false;
            int listAmount = Track::defaultListColourAmount;
            bool operator== (const TrackTypeLook&) const = default;
        };
        static constexpr int numTrackTypes = 5;   // (by Track::Kind: instrument, audio, fx, group, folder)
        static juce::String trackTypeName (Track::Kind);
        TrackTypeLook getTrackTypeLook (Track::Kind) const;
        void setTrackTypeLook (Track::Kind, TrackTypeLook);
        // The open song's tracks given their type's look now (one undo step).
        void applyTrackTypeLooks();
        int getAutoSaveMinutes() const;
        void setAutoSaveMinutes (int minutes);
        int getAutoSaveKeep() const;
        void setAutoSaveKeep (int copies);
        // (0.156.0) The option browser's favourites and recent picks, per list ("lane:drums"...), by name: settings
        // "optionFavourites" / "optionRecent" (lines "list|name"); without a settings file, kept for the run.
        OptionMemory getOptionMemory() const;
        void setOptionFavourite (const juce::String& list, const juce::String& name, bool on);
        void noteOptionUsed (const juce::String& list, const juce::String& name);
        // (0.94.0) HUB SETTINGS' ASK BEFORE CHANGING A BUILT SECTION'S TYPE (settings "askSectionTypeChange"; off).
        bool getAskBeforeTypeChange() const;
        void setAskBeforeTypeChange (bool ask);
        static constexpr int defaultAutoSaveMinutes = 5, defaultAutoSaveKeep = 10;
        juce::File backupFolder() const;
        // Writes a backup now (the timer calls it when due). False: nothing written (nothing changed
        // since the last one, or it couldn't be). `waitForSaves` waits for it (it's written on the save thread).
        bool writeBackup();
        // (0.130.0) Auto-save asks a plug-in for its settings only when something may have changed them:
        // a parameter moved, it said it changed, its window was opened (or is open), or the studio gave it
        // settings. Otherwise the settings it gave last time are used (four Kontakt instances took about a
        // second each, every five minutes, holding the screen). SAVE always asks every plug-in.
        // `notePluginWindow`: a plug-in's window opened (true) or closed (false). `notePluginChanged`: the
        // studio gave it settings. `getReusedStates`: how many times kept settings were used (tests).
        void notePluginWindow (juce::AudioProcessor*, bool open);
        void notePluginChanged (juce::AudioProcessor*);
        int getReusedStates() const noexcept { return reusedStates; }
        juce::File getLastBackup() const noexcept { return lastBackup; }
        // The Hub's songs (0.12.0): recent ones, the project location, templates.
        ProjectLibrary& getLibrary() noexcept { return *library; }
        // Create Empty (the Hub): a new song, saved at once in a folder of its
        // own at the project location (so its recordings go beside it).
        bool createSong (const juce::String& name, juce::String& error);
        // A new song from a template: the template's tracks, plug-ins and mix, not saved yet.
        bool newFromTemplate (const juce::File& templateFile, juce::String& problems);
        // (0.78.2) A new song: from HUB SETTINGS' DEFAULT TEMPLATE when one is chosen, else empty.
        // False (problems set) when the template couldn't be opened: an empty song then.
        bool startNewSong (juce::String& problems);
        // This song as a template (Templates folder); the song itself stays as it is.
        bool saveAsTemplate (const juce::String& name, juce::String& error);
        // SETTINGS' RELOAD DRIVER: the audio device closed and opened again, so
        // a buffer size set in the driver's own panel is read (for drivers that
        // don't say they changed).
        void reloadAudioDevice();
        // Multi-core audio (0.34.5): tracks processed side by side on the computer's cores (settings
        // `multiCoreAudio`, on; tests without devices: off). Off: everything on the audio thread, for a
        // plug-in that doesn't like being run beside others. The output is the same either way.
        // (0.247.0) Delay compensation (settings `delayCompensation`, default on): every path lined up by
        // the plug-ins' delays. Off: as before 0.247.0 (a plug-in's delay plays late).
        bool getDelayCompensation() const;
        // (0.314.0) ORACLE finds pitch with SwiftF0 joined with YIN (settings `oracleAiPitch`, default on; without
        // a settings file off unless set: the tests keep YIN), and whether that's possible here.
        bool getAiPitch() const;
        void setAiPitch (bool);
        bool canUseAiPitch() const;
        // (0.316.0) ORACLE sings edited notes again with the AI voice engine (VoiceEngine.h; settings
        // `oracleVoiceEngine`, default on; without a settings file off unless set) once it's downloaded into the stem
        // models folder; else the stretcher.
        bool getVoiceEngine() const;
        void setVoiceEngine (bool);
        bool isVoiceEngineDownloaded() const;
        bool usesVoiceEngine() const { return getVoiceEngine() && isVoiceEngineDownloaded(); }
        void noteVoiceEngineDownloaded() { voiceModelLookedAt = 0; forgetHeardCopies(); changed (false); }   // (ORACLE's download: heard again)
        // (0.336.0) ORACLE's edits through PR7 TUNE's TD-PSOLA (TuneEffect.h's tuneShiftAlong) when the AI voice isn't
        // singing them (settings `oracleTuneEngine`, default off): the third SOUND ENGINE.
        bool getTuneEngine() const;
        void setTuneEngine (bool);
        bool usesTuneEngine() const { return getTuneEngine() && ! usesVoiceEngine(); }
        int getVoiceRegionsSung() const noexcept { return voiceRegionsSung; }   // (for the tests: regions the network sang)
        int getVariRenders() const noexcept { return variRenders; }   // (0.324.0, tests: whole renders of pitch edits)
        // (0.248.0) The CHANNEL STRIP (PR7-C's modules) of a channel or the master (0); none for a folder.
        const ChannelStrip* getChannelStrip (int busId) const;
        void setChannelStrip (int busId, const ChannelStrip&, bool undoable = true);
        float getStripReductionDb (int busId, bool compressor) const;   // the gate's or compressor's, dB
        // RANDOM CH.: a bus's console channel to one no other strip uses, or (none) every strip whose colour is on.
        void randomiseConsoleChannels (std::optional<int> busId);
        // (0.249.0) STRIP PRESETS (engine/StripPresets.h): ours (PR7-C's, converted) then yours (A to Z).
        // Applying one is one undo step and keeps the strip's console channel and ANALOG / DIGITAL.
        std::vector<StripPreset> getStripPresets() const;
        juce::File getStripPresetFolder() const;
        bool applyStripPreset (int busId, const StripPreset&);
        std::optional<juce::File> saveStripPreset (int busId, const juce::String& name);
        bool deleteStripPreset (const juce::File&);
        void setStripPresetFolderForTests (const juce::File& f) { stripPresetFolder = f; }
        void setDelayCompensation (bool);
        bool getMultiCoreAudio() const;
        void setMultiCoreAudio (bool);
        // (0.190.0) How many helper threads beside the audio thread while multi-core audio is on: 0 automatic
        // (a core each but the audio thread's), else that many (at most `AudioWorkers::helpersForThisComputer`).
        // Settings key `audioHelpers`. Fewer leaves cores free for a plug-in's own threads (Kontakt's multiprocessing).
        int getAudioHelperChoice() const;
        void setAudioHelperChoice (int);
        static int helpersForChoice (int choice);
        // (0.60.0) Drawing the windows with the processor instead of the graphics card (settings key "softwareDrawing",
        // default off): the owner's NEW froze inside the graphics driver; this tells whether the driver is to blame.
        bool getSoftwareDrawing() const;
        void setSoftwareDrawing (bool);
        int getAudioHelperThreads() const noexcept { return engine.getHelperThreads(); }
        // (0.57.3) A spike report in words (the session log's line); how many were written.
        juce::String describeSpike (const Engine::SpikeReport&) const;
        int getSpikesNoted() const noexcept { return spikesNoted; }

        // Told just before a track's instrument is replaced or removed (0:
        // every track's, for a new or opened song), so its window can close
        // while the instrument still exists.
        std::function<void (int trackId)> onInstrumentGoing;

        //======================================================================
        // Tracks. A new track takes the next colour and is selected.
        // Returns its id (0, with `error` set, if the instrument didn't load).
        int addTrack (const Instrument&, juce::String* error = nullptr);
        // An audio track (mono: one input; stereo: a pair), recording from
        // the interface's first input(s). Returns its id.
        int addAudioTrack (bool stereo);
        void setTrackInput (int trackId, int input, bool stereo);
        void setMonitor (int trackId, bool);   // hear what comes in, through the track's effects
        // An instrument track's MIDI routing (the Inspector, 0.9.0): the input it
        // listens to when it's the live track (a device's name; empty: all
        // MIDI inputs), and the channel its notes go to its instrument on (1-16).
        void setMidiInput (int trackId, const juce::String& deviceName);
        void setMidiChannel (int trackId, int channel);
        void removeTrack (int trackId);   // (an FX or group channel: what was sent or routed to it goes back to the master)

        // FX and group channels (inspired by Cubase's workflow). An FX channel
        // takes what the tracks' sends give it, through its inserts (`effect`
        // goes in the first; none: empty); a group channel, the tracks whose
        // output is routed to it. Both go to the master. Returns its id (0, with
        // `error` set, if the effect didn't load).
        int addFxChannel (const juce::PluginDescription* effect, juce::String* error = nullptr);
        int addFxChannel (const Insert&, std::unique_ptr<juce::AudioPluginInstance>);   // one made elsewhere (tests)
        int addGroupChannel();
        // Where a track's sound goes: a group channel's id, or 0 for the master.
        void setOutput (int trackId, int groupId);
        // A track's (or group's) sends, by slot (0 to 7). The level can be
        // dragged (`undoable` off while dragging) and is written as automation
        // like a fader (grab and release Target::send with its slot).
        void setSend (int trackId, int slot, const Send&);
        void setSendLevel (int trackId, int slot, float db, bool undoable = true);
        void removeSend (int trackId, int slot);
        void setSendsBypass (int trackId, bool);
        bool changeInstrument (int trackId, const Instrument&, juce::String* error = nullptr);
        void renameTrack (int trackId, const juce::String&);
        // The colour menu (0.17.3): the tracks given in a family colour (one of the
        // palette's: FamilyColours), or with none, their automatic colour back (red,
        // pink, orange in turn by their place). One undo step.
        void setTracksColour (const std::vector<int>& trackIds, std::optional<juce::Colour>);
        // (0.73.0) The tracks' colour over their rows in the track list: on/off and 1-100 %. Not an undo step.
        void setTracksListColour (const std::vector<int>& trackIds, bool on, int amount);
        // (0.79.0, the owner asked) COLOUR IN ORDER (Project::AutoColour): set, then applied at
        // once and after every change while it's on. Not an undo step (as the list colour).
        void setAutoColour (AutoColour);
        // The colour number each track the rule covers takes now (track id -> 1-75), in order.
        std::vector<std::pair<int, int>> autoColourNumbers() const;
        // (0.73.0, the owner asked) The track moved to that slot of the track list (1 = the top, counted
        // over the tracks shown); the others move down (or up) a slot. A folder takes its tracks with it.
        // One undo step; false if nothing moved.
        bool moveTrackToSlot (int trackId, int slot);
        void setMute (int trackId, bool);
        void holdMuteClick (const Track& track, bool on, bool written);   // (0.312.0) a click heard over a mute lane being read
        void setSolo (int trackId, bool, bool exclusive = false);   // exclusive: every other solo off (Ctrl-click, the manual's)
        // The manual's Deactivate All Solo States / Mute States (0.9.9).
        bool anySolo() const;
        bool anyMute() const;
        void deactivateAllSolo();
        void deactivateAllMute();
        // `undoable` off: heard straight away but not an undo step yet (a
        // fader being dragged); the drag's last value, undoable, makes it one.
        void setVolume (int trackId, float db, bool undoable = true);
        void setPan (int trackId, float pan, bool undoable = true);
        // Record-arms one track (or none, with 0): recording goes there.
        // Inspired by Cubase's workflow (record follows the selected track), selecting arms too.
        void setArmed (int trackId);
        void selectTrack (int trackId);   // (it alone: the others are deselected)
        // (0.78.0, the owner: "solo the instrument I'm in the editor", the other DAW's Solo Editor) While set, only
        // that track is heard (and what it's routed into); the tracks' own solos are untouched and nothing is
        // saved or undone. 0: off. Renders and exports never hear it.
        void setEditorSolo (int trackId);
        int getEditorSolo() const noexcept { return editorSoloTrack; }
        // The master's row clicked (0.9.12): the Inspector shows the master until a track is chosen.
        void selectMaster();
        bool isMasterSelected() const noexcept { return masterSelected; }
        int getSelectedTrack() const noexcept { return selectedTrack; }   // the one clicked last (recording goes there)
        // Several selected (the manual's track selection): Ctrl-click adds or
        // removes one, Shift-click a run from the one clicked last (Shift-click
        // on a selected one deselects it). In the song's order.
        void toggleTrackSelected (int trackId);
        void selectTrackRun (int trackId);
        bool isTrackSelected (int trackId) const noexcept;
        std::vector<int> getSelectedTracks() const;

        // Link groups (0.17.0, the manual's Linking Channels). `linkTracks` makes
        // a group of the tracks given (two or more; FX and group channels too;
        // any already in a group leave it), with these settings (`name` empty:
        // "Link <n>"); its id, or 0. Unlinking a group: `removeLinkGroup`; one
        // channel in or out of a group: `setTrackLinkGroup` (0: none; a group
        // left with one channel goes). All undo steps; saved with the song.
        int linkTracks (const std::vector<int>& trackIds, const LinkGroup& settings);
        void removeLinkGroup (int groupId);
        void setTrackLinkGroup (int trackId, int groupId);
        void setLinkGroupSettings (int groupId, const LinkGroup& settings);   // (its id and channels kept)
        const LinkGroup* getLinkGroupOf (int trackId) const;
        // The mixer's link keys: SUS (links suspended: each channel on its own;
        // holding Alt does it for a moment), ABS (linked levels set the same
        // value, not moved by the same amount), Q-LINK (whatever is touched on a
        // selected channel goes to every selected channel; holding Shift+Alt does
        // it for a moment). Not saved (as the mixer's toolbar).
        void setLinksSuspended (bool on) { linksSuspended = on; sendChangeMessage(); }
        bool areLinksSuspended() const noexcept { return linksSuspended; }
        void setLinksAbsolute (bool on) { linksAbsolute = on; sendChangeMessage(); }
        bool areLinksAbsolute() const noexcept { return linksAbsolute; }
        void setQLink (bool on) { qLink = on; sendChangeMessage(); }
        bool isQLinkOn() const noexcept { return qLink; }
        // The keys held (the screen sets these; tests leave them unset).
        std::function<bool()> isSuspendHeld, isQLinkHeld;
        // The tracks a change of `what` on this one goes to as well: itself first,
        // then its group's (linking `what`, not suspended), then (Q-Link) the other
        // selected tracks when it's selected.
        std::vector<int> linkedTracks (int trackId, LinkGroup::What what) const;

        // The tracks' order (the track list's, the mixer's): the tracks given
        // (kept in their order) move to before the track now at `beforeIndex`
        // in the list (the list's size: the end). One undo step; undo puts the
        // order back too.
        void moveTracks (const std::vector<int>& trackIds, int beforeIndex);
        // A copy of a track, straight under it: its parts, instrument and
        // effects (with their settings as they are now), sends, automation and
        // mix (the manual's Duplicate Tracks). Returns its id (0 if the
        // instrument didn't load). Several: each under its own; all selected.
        int duplicateTrack (int trackId);
        void duplicateTracks (const std::vector<int>& trackIds);
        void removeTracks (const std::vector<int>& trackIds);
        bool isTrackEmpty (int trackId) const;   // no parts and no automation points
        // Disable / enable tracks (the manual's Disable Selected Tracks): a
        // disabled one is silent and its instrument and effects are unloaded
        // (their settings kept, loaded again on Enable). Audio and instrument
        // tracks only (as the manual has it). Not an undo step.
        void setTracksDisabled (const std::vector<int>& trackIds, bool disabled);
        // Hide / show tracks (the left zone's VISIBILITY): out of the track
        // list, the arrangement and the mixer; still heard unless disabled.
        void setTracksHidden (const std::vector<int>& trackIds, bool hidden);
        // Chord pads (0.14.0, the manual's "Using Chord Pads"). Kept with the song;
        // not undo steps (the manual: removing assignments can't be undone). A
        // locked pad takes no edits. `pads` are pad indices.
        const ChordPads& getChordPads() const noexcept { return project.chordPads; }
        void setChordPads (const ChordPads&);
        PadPlayer& getPadPlayer() noexcept { return padPlayer; }
        // The trigger keys (C1-B1) play the pads only while they're shown (our
        // choice: a drum part's C1 must stay a kick when the pads are put away).
        void setPadsActive (bool);
        bool arePadsActive() const noexcept { return padsActive; }
        void assignChord (int pad, const Chord&);
        void removeChords (const std::vector<int>& pads);
        void transposePads (const std::vector<int>& pads, int semitones);
        void changePadTensions (const std::vector<int>& pads, int direction);
        void changePadVoicings (const std::vector<int>& pads, int direction);
        void setPadsLocked (const std::vector<int>& pads, bool);
        void setPadsAdaptive (const std::vector<int>& pads, bool);
        void setAdaptiveReference (int pad);           // -1: none
        void swapPads (int a, int b);                  // the reference stays where it was (the manual)
        void copyPad (int from, int to);
        void setPadsRootKey (int key, bool transposePads);
        // A key for the pads (0.15.0): its chords onto them (locked pads keep theirs), or
        // the pads transposed to it, or just the names and numerals in it.
        enum class PadsKeyChange { fillWithChords, transposePads, renameOnly };
        void setPadsKey (const Key&, PadsKeyChange);
        void auditionChord (const Chord&);                 // played for a moment (the circle, the suggestions)
        void setPadVoicing (int pad, int voicing);        // an index into namedVoicings (adaptive off)
        bool assignFromNotes (int pad, const std::vector<int>& notes);   // recognised; false if no chord
        // Assign from MIDI Input: the keys played (outside the trigger range) go to these pads, one chord each.
        void setAssignFromInput (std::vector<int> pads);
        const std::vector<int>& getAssignFromInput() const noexcept { return assignTargets; }
        void padKeyPlayed (int note, bool on);          // (the message thread; from the devices, or tests)
        int getPadVoicing (int pad) const;              // the voicing it plays now (an index), -1: none
        int getPadVoicingCount (int pad) const;
        std::vector<int> getPadNotes (int pad) const;   // what it would play now
        void auditionPad (int pad);                     // played for a moment (acoustic feedback)
        // (0.44.0) The chord modifiers (the manual's Pad Remote Control): on the last pad played.
        void applyPadModifier (ChordPads::Modifier);
        int getLastPlayedPad() const noexcept { return lastPlayedPad.load(); }
        // MIDI Learn (the manual's Chord Pads Remote Settings): the next key pressed becomes this
        // (the range takes two keys: its start, then its end); `onLearned` when done (message thread).
        enum class PadLearn { none, range, modifier, section, subsection };
        void startPadLearn (PadLearn, int index = 0);
        void cancelPadLearn();
        PadLearn getPadLearn() const noexcept { return padLearn; }
        int getPadLearnIndex() const noexcept { return padLearnIndex; }
        std::function<void()> onLearned;
        void learnedKey (int note);                     // (the message thread; from the devices, or tests)
        // (0.44.0) Recording chord events (the manual's Recording Chord Events with a MIDI Keyboard and
        // Recording Chords on the Chord Track): the chord track's Record Enable; while recording,
        // each pad pressed is a chord event at that beat; with none pressed, the chords recognised
        // in what was played (three notes or more starting together). Snapped to the grid when
        // snapping. They replace the chord events where recording ran; with the take's undo step.
        void setChordTrackRecord (bool);
        bool isChordTrackRecording() const noexcept { return project.chordTrack.record; }
        std::vector<ChordEvent> chordsFromPlayed (const std::vector<HeardNote>&) const;   // (tests)
        // Drag a pad onto a track: a one-bar MIDI part there (the manual's Creating MIDI Parts from Chord Pads).
        int addPartFromPad (int pad, int trackId, double beat);
        enum class PadsPresetLoad { chordsAndPlayers, chordsOnly, playersOnly };
        void loadScalePreset (ChordPads::Scale, int key, PadsPresetLoad = PadsPresetLoad::chordsAndPlayers);
        bool saveChordPadsPreset (const juce::File&) const;
        bool loadChordPadsPreset (const juce::File&, PadsPresetLoad = PadsPresetLoad::chordsAndPlayers);
        static juce::File chordPadsPresetFolder();      // Documents/Paragon PR7-S/Chord Pads

        // The chord track (0.16.0, the manual's "Chord Functions"). Its chords and
        // scales are undo steps; its scales follow the chords until one is set by hand.
        const ChordTrack& getChordTrack() const noexcept { return project.chordTrack; }
        void addChordTrack();
        void removeChordTrack();                          // hidden; its chords kept
        int addChordEvent (double beat, const Chord&);    // its index (one at that beat replaced)
        void setChordEvents (std::vector<ChordEvent>);    // (a drag: one undo step)
        // A progression (0.17.2): one chord a bar from `atBeat` (the bar it's in), what was
        // there replaced; the chord track shown. One undo step.
        void addProgressionToChordTrack (const std::vector<Chord>&, double atBeat);
        // The progression library (0.40.0): its steps (each chord its own bars) from the bar
        // `atBeat` is in, what was over them replaced; the chord track shown. One undo step.
        void addProgressionToChordTrack (const std::vector<ProgressionStep>&, double atBeat);
        // The steps as chord spans from `startBeat` (the bars in the song's bars), in `key`: what
        // previewLine plays and IDEAS writes under.
        std::vector<ChordSpan> progressionSpans (const std::vector<ProgressionStep>&, double startBeat, const Key&) const;
        // The library's favourites by name (settings key "progressionFavorites", a name a line).
        juce::StringArray getProgressionFavorites() const;
        void setProgressionFavorite (const juce::String& name, bool);

        // Bass and melody ideas (0.18.0, the owner asked). The chords they follow: the chord
        // track's events given (the selection), else those in the cycle when it's on and
        // holds some, else all; each until the next (the last a bar), with the key there.
        std::vector<ChordSpan> getLineChords (const std::vector<int>& selectedEvents = {}, bool cycle = true) const;   // (0.212.0: cycle false: every chord, CYCLE on or off)
        // An idea as a part under its chords: onto `ontoTrackId` when it can take MIDI (0.19.0:
        // the selected track, the owner's guitar VST), else onto a new instrument track (the
        // studio's synth) named for the part (Bass, Melody, Piano, Guitar, Lead Guitar). The
        // track's id; one undo step.
        int addLinePart (const LineIdea&, const std::vector<ChordSpan>&, int ontoTrackId = 0);
        // (0.64.0) An idea as a part (from `start`, `length` beats long): its notes (keyswitches too), and
        // its notes' effects as controllers: vibrato as the mod wheel (CC 1) rising after the attack and
        // back to 0 as it ends, a bend as pitch bend up a whole step by the instrument's bend range (the
        // INSTRUMENTS profile on the idea's lane, else 2 semitones) and back to none as it ends.
        Part partFromIdea (const LineIdea&, double start, double length, const juce::String& name) const;
        static std::vector<Controller> effectControllers (const std::vector<LineNote>&, int bendRange, double bpm = 0.0,
                                                           int swellCc = 11, int vibratoCc = 1);   // (0.116.0: bends rise in about 0.19 s at bpm; 0: a quarter beat)
        // (0.238.0) `swellCc` / `vibratoCc`: the controllers for swells and vibrato (the instrument profile's; 0: none).
        // (0.238.0, the owner's report: a riff after one with swells or vibrato played on with the instrument turned
        // down) Every controller a part's notes moved, put back at rest just before `length` (the part's end): the
        // swell controller full (127), the vibrato controller 0, pitch bend centred. Nothing carries into what follows.
        static void restControllers (std::vector<Controller>&, double length, int swellCc = 11, int vibratoCc = 1);
        static void fitBends (std::vector<LineNote>&, int bendRange);   // (0.66.0) bends past the range made smaller
        // (0.57.0) BUILD SECTION: each idea onto the track named after its part (Drums, Bass, Guitar,
        // Lead Guitar, Piano, Melody: an instrument track of that name is reused, so section after
        // section lands on the same band; else a new one), each part over the chords' span, named
        // "<section>: <idea>". Parts lying wholly inside the span on those tracks are replaced
        // (building the same stretch again). One undo step for the parts. The tracks used, in order.
        // (0.58.0) `onto`: per idea, a track to write it on instead (when it can take MIDI; 0: as above).
        std::vector<int> buildSection (const std::vector<LineIdea>&, const std::vector<ChordSpan>&, const juce::String& sectionName,
                                       const std::vector<int>& onto = {});
        int findIdeaTrack (LineIdea::Part) const;   // (0.112.0) the first instrument track with one of the part's COMPOSER TRACKS names (0: none)
        // (0.112.0, the owner asked) COMPOSER TRACKS, a tab of the Hub: per composer lane (bass, guitar, lead,
        // chords, melody, drums) the track names it looks for (any of them, upper or lower case alike; the
        // first is what a new track is called), and whether it plays on EVERY track with one of those names
        // (the owner's guitar left and guitar right). The copies after the first can be played a little
        // looser (LOOSE COPIES: humanized again with a seed of their own, velocities kept in their layers),
        // as two takes would be. Kept in the settings ("composerTracks", "composerLooseCopies"; in memory
        // without a settings file).
        struct ComposerTracks { juce::StringArray names; bool every = false; bool operator== (const ComposerTracks&) const = default; };
        static constexpr int numComposerTrackLanes = 9;   // (0.317.0: SOLO GUITAR the ninth)   // (0.114.0: CLEAN GUITAR the seventh; 0.193.0: ACOUSTIC GUITAR the eighth)
        static LineIdea::Part composerTrackPart (int lane);   // bass, rhythm, lead, chords, tune, drums
        static int composerTrackLane (LineIdea::Part);        // (-1: not a composer lane's)
        ComposerTracks getComposerTracks (LineIdea::Part) const;
        void setComposerTracks (LineIdea::Part, ComposerTracks);
        void resetComposerTracks();
        bool getLooseCopies() const;
        void setLooseCopies (bool);
        // (0.228.0) FIND A RIFF's quality choice (0 EVERYTHING, 1 NORMAL, 2 STRICT; settings "riffQuality") and the
        // files you've hidden from it (full paths, sorted; settings "riffHidden", a path a line).
        int getRiffQualityLevel() const;
        void setRiffQualityLevel (int);
        // (0.231.0) How FIND A RIFF plays pads: 0 ringing power chords, 1 strummed chords (settings "riffPadStyle").
        int getRiffPadStyle() const;
        void setRiffPadStyle (int);
        std::vector<juce::String> getHiddenRiffs() const;
        void hideRiff (const juce::File&);
        void clearHiddenRiffs();
        // (0.233.0) The riffs FIND A RIFF showed lately (full paths, sorted; settings "riffRecent", the newest
        // `recentRiffsKept` a line each): the next search puts them behind the ones you haven't seen.
        std::vector<juce::String> getRecentRiffs() const;
        void noteRiffsShown (const std::vector<juce::File>&);
        static constexpr int recentRiffsKept = 600;
        // (0.201.0, the owner's levels) The fader level a track ARCHITECT itself makes for a lane starts at (by lane,
        // composerTrackPart's order; defaults chords -11.5, melody -9.5, bass -5.5 dB, the rest 0). Tracks found by
        // name keep their own fader. Settings "composerLaneLevels" (dB a line; in memory without a settings file),
        // -60 to +6. resetLaneLevels: the owner's numbers again (the page's ALL BACK TO THE USUAL key does both).
        static float defaultLaneLevel (int lane);
        std::array<float, 9> getLaneLevels() const;
        float getLaneLevel (LineIdea::Part) const;
        void setLaneLevel (int lane, float db);
        void resetLaneLevels();
        // (0.201.0) A new track for a lane (drums: PR7-D's, on the default map), named newIdeaTrackName and at its
        // lane's level. Every path ARCHITECT makes a track by goes through it. 0: none made.
        int addIdeaTrack (LineIdea::Part);
        // (0.204.0, the owner asked) GUITAR TONES: when BUILD writes a lead, clean or acoustic guitar lane onto a
        // track, PR7-G goes on its inserts with a tone (GuitarTones.h). Per part a choice: automatic (by the part's
        // style), off, one of our tones, or one of the owner's PR7-G rigs. Settings "guitarTones" (lines
        // "lead|auto", "clean|off", "acoustic|tone:ACOUSTIC AIR", "lead|rig:<path>"; in memory without a settings file).
        struct ToneChoice
        {
            enum class Kind { automatic, off, tone, rig } kind = Kind::automatic;
            juce::String value;   // a tone's name, or a rig file's full path
            bool operator== (const ToneChoice&) const = default;
        };
        ToneChoice getToneChoice (LineIdea::Part) const;
        void setToneChoice (LineIdea::Part, ToneChoice);
        static juce::String suggestedToneName (LineIdea::Part, const juce::String& style);
        // PR7-G on the track (one there already: `replaceExisting` false leaves it alone, the owner's own) with the
        // part's tone or rig; the owner's amp model and cab IR stay. False (with `error`): off, no PR7-G, or a part
        // without tones. `getLastTone`: the tone or rig last put on (its name).
        bool toneTrack (int trackId, const LineIdea&, bool replaceExisting, juce::String* error = nullptr);
        juce::String getLastTone() const { return lastTone; }
        // What the last buildSection put on ("LEAD: SOARING LEAD ON PR7-G", ...).
        juce::StringArray getLastTones() const { return lastTones; }
        // (0.220.0) The keys lane's CYBERPUNK parts' PR7-K patches (SynthPatches.h): written into the PR7-K playing the
        // track (`replaceExisting` false: only over a fresh sound (Init, none) or one of ours, never the owner's own).
        // False (with `error`): not a cyberpunk part, no PR7-K on the track, or the owner's own sound kept.
        // `getLastPatch`: the patch last written (its name).
        bool patchTrack (int trackId, const LineIdea&, bool replaceExisting, juce::String* error = nullptr);
        juce::String getLastPatch() const { return lastPatch; }
        // (tests) Makes the PR7-G instance toneTrack adds (none set: the host's PR7-G).
        std::function<std::unique_ptr<juce::AudioPluginInstance>()> makePr7gForTests;
        // (0.205.0, step 2 of the owner's PR7-G idea) THE TONES CHANGE WITH THE SECTIONS (GuitarTones.h's table): on,
        // BUILD writes PR7-G's mod mix, delay mix and feedback, reverb mix and size as automation over each block of
        // the SECTIONS row on the lanes it tones. Settings "sectionTones" (default on; in memory without a settings file).
        bool getSectionTones() const;
        void setSectionTones (bool);
        // The track's PR7-G (the last on its inserts): for every SECTIONS block a point at its start and one a 960th
        // of a beat before its end on the five knobs' lanes (made when missing, hidden; what was inside the row
        // replaced, points outside it kept), R on; one undo step. The baseline: the tone named by PR7-G's rig, else its
        // knobs as they are. False (with `error`): no track, no PR7-G, no SECTIONS blocks, or none of the knobs found.
        // `announce` false: no changed() (buildSection makes one for all its tracks).
        bool writeSectionTones (int trackId, juce::String* error = nullptr, bool announce = true);
        int getSectionToneBlocks() const noexcept { return sectionToneBlocks; }   // blocks the last write covered
        // (0.178.0, the owner) Groove folders marked as favourites (full paths, subfolders included): a quarter of a
        // section's library grooves come from them and AUTOMATIC prefers them. Settings "grooveFavouriteFolders" (a
        // path a line; in memory without a settings file). A change is announced (ARCHITECT composes again).
        juce::StringArray getGrooveFavouriteFolders() const;
        void setGrooveFavouriteFolders (const juce::StringArray&);
        void setGrooveFolderFavourite (const juce::File& folder, bool favourite);   // that folder itself
        bool isGrooveFolderFavourite (const juce::File& folder) const;              // marked itself (not by a folder over it)
        // The folders the library grooves come from (PR7-D's linked folders, else the MediaBay's locations).
        std::vector<juce::File> getGrooveFolderRoots() const;
        // (0.211.0) Where the groove library comes from, in words for the GROOVE FOLDERS page: PR7-D's library (its
        // folder, how many grooves, why any were left out), still being read, or the MediaBay standing in and why.
        juce::String describeGrooveSource() const;
        // Bumped each time PR7-D's library is read in (pages showing it make their lists again).
        int getPr7dGeneration() const { getPr7dLibrary(); return pr7dGeneration; }
        bool isReadingPr7dLibrary() const { return pr7dReading != nullptr && ! pr7dReading->done; }
        // A folder of grooves added to the MediaBay (scanned again); what the library reads when PR7-D has none.
        bool addGrooveFolder (const juce::File&);
        juce::String newIdeaTrackName (LineIdea::Part) const;      // the first name (a new track's)
        std::vector<int> findIdeaTracks (LineIdea::Part) const;    // every match when EVERY, else the first (none: empty)
        std::vector<int> findIdeaTracks (LineIdea::Part, bool every) const;
        static int trackNameScore (const juce::String& trackName, const juce::StringArray& names);   // (0.192.0) 1000 whole name, n words found, 0 none
        // The `copy`th copy of an idea (0: itself) for another of its tracks: humanized again when LOOSE COPIES.
        LineIdea doubledCopy (const LineIdea&, int copy, double originBeat, int copies = 1) const;   // (0.129.0) copies: how many tracks the lane is on (a twin lead's harmony onto the second)
        // THE COMPOSER (0.58.0): what its layers are made with (IDEAS' settings; the tempo and bar at `atBeat`).
        ComposerContext getComposerContext (double atBeat) const;
        // (0.206.0) The song's own (Project::architectState; empty: the defaults): saved with it, a template carries it.
        // Setting a different one marks the song modified (not an undo step) unless `marksModified` is false (ARCHITECT
        // writing back what it worked out when it loaded the song). The old settings key "composer" isn't read any more.
        juce::String getComposerState() const { return project.architectState; }
        void setComposerState (const juce::String&, bool marksModified = true);
        // (0.206.0) A counter bumped whenever the song is replaced (new, open, a template, an import as a new song):
        // ARCHITECT starts over from the new song's state when it sees it move.
        juce::uint64 getSongGeneration() const noexcept { return songGeneration; }
        // Hearing the composer: its layers played through the song's own tracks (each onto `trackId`), looped over
        // [start, end), those tracks alone (soloed), while the song itself stays as it is (the engine plays a copy,
        // as the comp tool's audition). Called again while it plays: the new layers from where it is. False when
        // there's nothing to play them on. It ends on stopComposerAudition, on the transport's stop, and on any
        // change to the song (the engine then plays the song again).
        bool auditionComposer (const std::vector<std::pair<int, LineIdea>>& layers, double start, double end);
        void stopComposerAudition();
        bool isComposerAuditioning() const noexcept { return composerAudition.has_value(); }
        std::optional<Project> getComposerAuditionCopyForTests() const { return composerAuditionCopy(); }   // (0.206.0)
        std::optional<Project> getComposerMixCopyForTests() const { return composerMixCopy(); }             // (0.229.0)
        double getComposerAuditionStart() const noexcept { return composerAudition.has_value() ? composerAudition->start : 0.0; }
        double getComposerAuditionEnd() const noexcept { return composerAudition.has_value() ? composerAudition->end : 0.0; }
        // The sections built so far in this song (for what comes next; forgotten with the song).
        const std::vector<BuiltSection>& getBuiltSections() const noexcept { return builtSections; }
        void noteBuiltSection (const BuiltSection&);   // (replaces one built over the same stretch)
        void clearBuiltSections() { builtSections.clear(); }
        // (0.75.0) Your own riff in the composer (engine/RiffPaste.h; forgotten with the song, as the sections).
        // (0.206.0) Saved in the song (Project::architectRiff), with whether the guitar plays it and the chords come from it.
        // (0.226.0) With a SECTIONS block chosen (setComposerRiffBlock: ARCHITECT's target), the riff in hand is that
        // block's (SongSection::riff; none: none), and setting it gives the block (and its linked copies) a riff of
        // its own; with none chosen (0, or a block gone) it's the song's loose riff, as before.
        const std::optional<ComposerRiff>& getComposerRiff() const noexcept { return composerRiff; }
        void setComposerRiff (std::optional<ComposerRiff>);
        bool isComposerRiffPlayed() const noexcept { const auto* r = riffInHand(); return r != nullptr && r->played; }
        bool areComposerChordsFromRiff() const noexcept { const auto* r = riffInHand(); return r != nullptr && r->chordsFrom; }
        void setComposerRiffUse (bool played, bool chordsFrom, bool marksModified = true);
        bool isComposerRiffFitted() const noexcept { const auto* r = riffInHand(); return r != nullptr && r->fit; }
        void setComposerRiffFit (bool fit, bool marksModified = true);   // (0.226.0) FIT MY RIFF TO THE CHORDS
        void setComposerRiffBlock (int blockId);
        int getComposerRiffBlock() const noexcept { return composerRiffBlock; }
        bool isComposerRiffOnBlock() const noexcept { return project.songSections.indexOf (composerRiffBlock) >= 0; }
        // The song's riffs a block can be given: every one a block names, and the loose riff (id 0) when there is one.
        struct SongRiff { int id = 0; juce::String name; int bars = 1; juce::StringArray blocks; };
        std::vector<SongRiff> getSongRiffs() const;
        // A block's riff (and its linked copies'): an id from getSongRiffs (0: the loose riff, copied for the
        // block), or -1: none. One undo step.
        bool setSongSectionRiff (int index, int riffId);
        bool setSongSectionRiff (const std::vector<int>& indices, int riffId);   // several blocks, one undo step
        std::optional<ComposerRiff> getSongSectionRiff (int index) const;   // (parsed; none: none)
        bool isSongSectionRiffPlayed (int index) const;
        // (0.327.0) Whether a block can be built: chords on the chord track inside it, or a riff of its own.
        bool canBuildSongSection (int index) const;
        // (0.327.0, the owner: ARCHITECT with an empty chord track, from MY RIFF alone) A block's chords for building:
        // the chord track's inside it, else (none there) its own riff's (riffChords, in the block's key, repeated
        // over it); nothing written onto the chord track. `fromRiff` says which.
        std::vector<ChordEvent> blockChords (int index, const SectionPlace&, bool* fromRiff = nullptr) const;
        // The chords for the section after `from`, as long as `spans`: the chord track's there when it
        // has a chord starting in that stretch; else `spans` again from `from`, written onto the
        // chord track (one undo step) so the song keeps its chords.
        std::vector<ChordSpan> chordsForNextSection (const std::vector<ChordSpan>& spans, double from);
        static juce::String linePartName (LineIdea::Part);
        // The guitar ideas' tuning (0.19.0; settings key "guitarTuning", default 7-string drop A).
        // The MELODY tab's settings (0.41.0; settings key "melodySettings").
        MelodySettings getMelodySettings() const;
        void setMelodySettings (const MelodySettings&);
        juce::String getGuitarTuning() const;
        void setGuitarTuning (const juce::String&);
        // The bass's tuning (0.61.0: the composer's LOW STRING and the bass's range; settings key
        // "bassTuning", default 4-string standard; engine/Takes.h's bassTunings).
        juce::String getBassTuning() const;
        void setBassTuning (const juce::String&);
        // The Hub's INSTRUMENTS (0.62.0; settings key "instrumentProfiles"; engine/Instruments.h). The first
        // time: Djinn Bass 2 (the owner's) for the bass. `profileFor`: the one marked for that lane.
        std::vector<InstrumentProfile> getInstrumentProfiles() const;
        void setInstrumentProfiles (const std::vector<InstrumentProfile>&);
        enum class ProfileUse { bass, guitar, lead };
        std::optional<InstrumentProfile> profileFor (ProfileUse) const;
        // The guitar ideas' velocities (0.19.3, the VELOCITIES panel; settings key "guitarVelocities").
        GuitarVelocities getGuitarVelocities() const;
        void setGuitarVelocities (const GuitarVelocities&);
        // The guitar tab's STYLE and RIFF SETTINGS (0.53.0; settings keys "guitarStyle", "riffSettings").
        GuitarStyle getGuitarStyle() const;
        void setGuitarStyle (GuitarStyle);
        // The guitar tab's SOLO STYLE (0.66.0; settings key "soloStyle"; automatic: by the STYLE).
        SoloStyle getSoloStyle() const;
        void setSoloStyle (SoloStyle);
        RiffSettings getRiffSettings() const;
        void setRiffSettings (const RiffSettings&);
        // The DRUMS tab's beat generator settings (0.55.0; settings key "drumSettings").
        DrumSettings getDrumSettings() const;
        void setDrumSettings (const DrumSettings&);
        // Drummer profiles (0.56.0): their folder (Documents/Paragon PR7-S/Drummer Profiles), the one
        // the DRUMS tab plays from (settings key "ideasDrummer"; empty: the style's rules).
        juce::File getDrummerFolder() const { return drummerFolderOverride != juce::File() ? drummerFolderOverride : defaultDrummerFolder(); }
        void setDrummerFolderForTests (const juce::File& f) { drummerFolderOverride = f; }
        // (0.107.0) PR7-D's groove library (Pr7dGrooves.h), read from its presets folder (tests: their own folder; no
        // settings file and no folder set: not read) and read again when its index changes. The composer's drums take
        // their grooves from it when it has any, else from the MediaBay.
        void setPr7dFolderForTests (const juce::File& f) { pr7dFolderOverride = f; keptPr7d = {}; }
        const Pr7dLibrary& getPr7dLibrary() const;
        // The drum notes the composer's library grooves go onto: the PR7-D Map's when the composer's drums track
        // (the "Drums" track, or the one a new one would be) plays PR7-D on that map, else General MIDI.
        DrumNotes composerDrumNotes() const;
        // (0.107.0, the Backline) A new drum track's instrument: the studio's drums (PR7-D) when found, else the
        // studio's synth; addDrumsTrack adds one with that name and its drum map (the default one).
        Instrument drumsInstrument() const;
        int addDrumsTrack (const juce::String& name = "Drums");
        // (0.108.0, THE STUDIO LINK: Pr7dLink.h) PR7-D plays the composer's drums from its own song track: on (the
        // default; settings `pr7dPlaysDrums`), a composer drum part put on a track playing PR7-D is a muted copy
        // (`Part::linkCopy`) and PR7-D gets the song. `linksToPr7d`: that track would.
        bool getPr7dPlaysDrums() const;
        void setPr7dPlaysDrums (bool);
        bool linksToPr7d (int trackId) const;
        // A track's copies written as PR7-D's song and PR7-D told to load it, when they changed since (changed() does
        // it; returns how many tracks were sent); PR7-D's edits read back into the copies (the timer: how many tracks
        // changed). `pr7dLinkFile`: a track's link file (none: no link yet).
        int syncPr7dLinks();
        int readPr7dEdits();
        juce::File pr7dLinkFile (int trackId) const;
        // Tests: the link folder, which tracks count as PR7-D's, and every link message sent (track, message).
        void setPr7dLinkFolderForTests (const juce::File& f) { linkFolderOverride = f; }
        std::function<bool (int)> treatAsPr7dForTests;
        std::function<void (int, const juce::MidiMessage&)> onPr7dMessage;
        std::vector<juce::String> getDrummerNames() const { return drummerNames (getDrummerFolder()); }
        std::optional<DrumProfile> loadDrummer (const juce::String& name) const;
        // (0.85.2) The last profile read, kept while its file's size and date are the same: the composer
        // asks for it on every change of the song, and read the whole file each time.
        struct KeptDrummer { juce::File file; juce::Time modified; juce::int64 size = -1; std::optional<DrumProfile> profile; };
        mutable KeptDrummer keptDrummer;
        bool saveDrummer (const DrumProfile&, juce::String& error);
        bool deleteDrummer (const juce::String& name);
        juce::String getIdeasDrummer() const;
        void setIdeasDrummer (const juce::String&);
        // Humanize (0.20.0). IDEAS: its amount (0-1, settings "ideasHumanize", default 0: on the
        // grid as before) and FEEL ("ideasFeel", default on). The MIDI editor: its amount
        // ("humanizeAmount", default 0.5) and whether velocities keep to the guitar library's
        // layers ("humanizeLayers", default on).
        float getIdeasHumanize() const;
        void setIdeasHumanize (float);
        bool getIdeasFeel() const;
        void setIdeasFeel (bool);
        float getHumanizeAmount() const;
        void setHumanizeAmount (float);
        bool getHumanizeKeepsLayers() const;
        void setHumanizeKeepsLayers (bool);
        // Every note of these MIDI parts humanized (0.20.1: the Humanize key with parts selected in
        // the arrangement): the MIDI editor's amount and keep-layers; each part its own way; audio
        // and frozen tracks' parts left alone. One undo step; false if nothing changed.
        bool humanizeParts (const std::vector<int>& partIds, float amount = -1.0f);
        // An idea heard with its chords (soft, underneath) through the live track's instrument,
        // at the song's tempo; the chords alone with no idea. Stopped by stopPreview (or the next).
        void previewLine (const LineIdea*, const std::vector<ChordSpan>&, bool withChords = true);
        void stopPreview();
        bool isPreviewing() const noexcept;
        double getPreviewBeat() const noexcept;   // beats from the first chord while previewing
        // A progression onto the pads from `firstPad` on (locked pads skipped); how many placed.
        int assignProgressionToPads (const std::vector<Chord>&, int firstPad);
        void setChordEventChord (int index, const Chord&);
        void removeChordEvents (std::vector<int> indices);   // (0.85.3: a gap left where they were, as clips)
        // (0.85.3, the owner) Chords edited like clips, each one undo step; every chord gets its own
        // length first (`withLengths`), so a chord moved away leaves a gap. What a chord is placed over
        // is cut out of the chords there. Each returns where the chords it placed are now.
        std::vector<int> moveChordEvents (const std::vector<int>& indices, double delta, bool copy);   // delta in beats
        int resizeChordEvent (int index, double newStart, double newEnd);
        std::vector<int> splitChordEvents (double beat, const std::vector<int>& indices);   // empty: every chord there
        int glueChordEvent (int index);                       // it takes over the next one's place
        struct ChordClip { std::vector<ChordEvent> events; double length = 0.0; };   // beats from the first's start
        ChordClip copyChordEvents (const std::vector<int>& indices) const;
        std::vector<int> pasteChordEvents (const ChordClip&, double atBeat);
        std::vector<int> duplicateChordEvents (const std::vector<int>& indices);       // right after them
        // `placed` laid over `others` (placeChords), the chord track set to the result.
        std::vector<int> placeChordEvents (const std::vector<ChordEvent>& placed, std::vector<ChordEvent> others);
        void setScaleEvents (std::vector<ScaleEvent>);    // by hand: the scales stop following the chords
        // (0.85.3) The key chosen (the composer's) on the key strip from `fromBeat` on: the strip set by hand
        // from there (what was worked out before it kept), so a chord moved out of that key shows it.
        void setChordTrackKey (double fromBeat, const Key&);
        void setAutoScales (bool);
        Key chordTrackKeyAt (double beat) const;          // the scale in force (else the pads' key)
        // (0.114.0, the owner: "in the sections lane I need to be able to set the key of the song and all parts need
        // to be in that key ... by default all sections must be synced to the same key", with a switch for key
        // changes) The song's key: chosen, everything moves into it (chords, every pitched track's notes, what the
        // composer built and its recipes), one undo step. With ALL SECTIONS IN ONE KEY (the default) every block is
        // in it; off, a block can have its own key (setSongSectionKey moves only that block's music, and its linked
        // copies'). The chord track's key strip follows (a scale at each block whose key differs from the one before).
        Key getSongKey() const;
        // (0.320.0) moveMusic false: the key only (the chord lane's chords and every note stay as written).
        void setSongKey (const Key&, bool moveMusic = true);
        bool isOneKey() const noexcept { return project.songSections.oneKey; }
        // (0.338.0, the owner: "convert the song from D#m to C#m ... use the oracle system to tune the audio (vocals) and
        // also edit the midi") The whole song into another key: MIDI, chords and recipes as setSongKey moves them, and the
        // audio too. `planSongKeyMove` says what would move: every audio track (not frozen) with clips, as vocals (ORACLE:
        // every note of its recordings shifted, the voice kept) when its name sounds like a vocal or its recordings already
        // have ORACLE edits, else through the time-stretcher (RUBBER BAND: a shifted copy of each recording written beside
        // it, the clips pointed at it; the original kept). `moveSongToKey` does it all as one undo step. Audio moves by one
        // shift for the whole song (`audioShiftFor`: a change of mode moves it to the new key's relative in its own mode,
        // since audio can't change mode); with keys of their own on some blocks, a clip moves when it starts where the
        // music moves. Run by the renderRunner (the stretching).
        enum class KeyMoveWay { oracle, stretch, leave };
        struct KeyMoveTrack
        {
            int trackId = 0;
            juce::String name;
            KeyMoveWay way = KeyMoveWay::stretch;
            bool oracleEdits = false;    // its recordings have ORACLE edits: only ORACLE (or leave)
            int clips = 0;               // clips that would move
        };
        struct KeyMovePlan
        {
            Key from, to;
            int semitones = 0;           // the audio's shift
            bool modeChange = false;
            int midiTracks = 0, chords = 0;
            std::vector<KeyMoveTrack> audio;
        };
        KeyMovePlan planSongKeyMove (const Key& to) const;
        bool moveSongToKey (const KeyMovePlan&, juce::String& error);   // false: nothing changed (`error` why)
        static int audioShiftFor (const Key& from, const Key& to) noexcept;
        static bool looksLikeVocalTrack (const juce::String& name);
        void setOneKey (bool);                             // on again: every block back in the song's key
        Key getSongSectionKey (int index) const;           // the block's key (the song's in one-key songs)
        void setSongSectionKey (int index, const Key&, bool moveMusic = true);    // one-key songs: the song's key
        // A new chord at `beat`: the best that could follow the chord before (else the key's I).
        Chord suggestChordAt (double beat) const;
        // The chords (or those at these indices) as a MIDI part, voiced with the least
        // movement: onto that track, or a new instrument track (0); the part's id.
        int chordsToMidi (int trackId, std::vector<int> indices = {});
        // The chords heard in these parts onto the chord track (replacing those over their span).
        int chordsFromParts (const std::vector<int>& partIds, double step = 1.0);
        // Chord detection (0.42.0): the chords of these parts, MIDI and audio together (each
        // source weighed alike), from the step grid at or before the first part's start.
        std::vector<ChordEvent> detectChords (const std::vector<int>& partIds, const DetectSettings&);
        // ... onto the chord track (what was over the parts' span replaced; one undo step) or the
        // pads (each chord once, in order, from the first unlocked pad). How many chords.
        int detectChordsToTrack (const std::vector<int>& partIds, const DetectSettings&);
        // (0.84.0) KEY CHECK: the notes and chords outside the key (KeyCheck.h); a chosen key, else the chord
        // track's keys, else the song's key guessed. The fix moves each listed note to its suggestion (as heard:
        // the part's transpose taken back off), all as one undo step; chords aren't changed (the chord track's own
        // menus swap them). False if nothing was moved (a note since edited or gone is left alone).
        std::vector<KeyIssue> checkSongKey (std::optional<Key> chosen = std::nullopt) const;
        // (0.190.0) The song's key guessed from its notes (`guessSongKey`), worked out once per content change
        // (a track click doesn't redo it) and shared by KEY CHECK, the MIDI editor's key marks and checkSongKey;
        // the tracks' parts are held, so an edit that didn't announce itself is still seen.
        std::optional<Key> getGuessedSongKey() const;
        KeyAt getKeyCheckKeys (std::optional<Key> chosen) const;   // (keyCheckKeys with that guess)
        bool fixOutOfKeyNotes (const std::vector<KeyIssue>&);
        int detectChordsToPads (const std::vector<int>& partIds, const DetectSettings&);
        // The settings last used (settings key "chordDetect").
        DetectSettings getDetectSettings() const;
        void setDetectSettings (const DetectSettings&);
        // The manual's Assign from Chord Track: its chords, each once, onto the pads in order.
        void assignPadsFromChordTrack();

        // Follow Chord Track (0.36.0, the manual's): a MIDI track's notes heard moved to the chord
        // track's chords (FollowChords.h has the rules). The first time (no reference yet) it
        // needs how to begin (the manual's dialog): Follow Directly (the chord track as it is now
        // is what the notes were played over), Analyze Chords (found in the track's notes) or
        // Apply a Known Chord. Later modes keep that reference. One undo step each.
        bool needsFollowSetup (int trackId) const;
        bool startFollowing (int trackId, FollowMode, FollowStart, const Chord& known = {});
        void setFollowMode (int trackId, FollowMode);          // (with a reference: else Follow Directly)
        void resetFollowing (int trackId);                     // off, the reference forgotten (the dialog again next time)
        // Live Input: the keys played into this track onto the chord or the scale in force.
        void setLiveFollow (int trackId, LiveFollow);
        // Performances (0.39.0): the chord pads play their chords through a pattern (Patterns.h;
        // -1: as chords, as before). Kept in the settings by name (settings key `padPattern`).
        void setPadPattern (int index);
        int getPadPattern() const;
        // (0.44.0) A track performing a pattern over the chord track (the Inspector's PERFORM; empty: none;
        // instrument tracks). One undo step.
        void setPerformPattern (int trackId, const juce::String& patternName);
        // A MIDI part as one of your patterns (MY PATTERNS; settings key "userPatterns"); its name
        // (made unique), empty if it's not a MIDI part with notes.
        juce::String addPatternFromPart (int partId, juce::String name = {});
        void removeUserPattern (const juce::String& name);
        PatternPerformer& getPerformer() { return *performer; }
        void setChordShift (int ticks);                        // Shift Chords (-480 to 480 ticks), an undo step
        // (0.38.0) Voicings and Single Voice: the voice, This Track's Voicings (none: the chord
        // track's), the chord track's voicing library; each an undo step. The chord track's chords
        // as voiced for a track (its voicings, else the chord track's).
        void setFollowVoice (int trackId, Voice);
        void setTrackVoicing (int trackId, std::optional<VoicingSettings>);
        void setChordTrackVoicing (const VoicingSettings&);
        std::vector<std::vector<int>> getChordTrackVoicings (int trackId) const;
        // A part's notes as they're heard (pitch, or -1: dropped as a double), for the MIDI editor.
        std::vector<int> followedPitches (int partId) const;
        // Map to Chord Track (the manual's): the chosen MIDI parts' notes written moved to the
        // chord track, each part's own chords found in it first ("C" if none); doubles removed.
        // One undo step; how many notes changed pitch (-1: nothing to map to).
        int mapToChordTrack (const std::vector<int>& partIds, FollowMode);

        // Freeze (0.9.8, the manual's Freeze Channel): the track's instrument and
        // inserts (not its fader, pan or sends) rendered from the song's start to
        // its last part's end plus `tailSeconds`, into "<audio folder>/Freeze";
        // then its plugins unloaded and the file played instead; its parts
        // locked (any edit to them is put back), its inserts and instrument
        // can't be changed. Instrument and audio tracks. Not an undo step.
        bool freezeTrack (int trackId, double tailSeconds, juce::String& error);
        // Unfreeze: the plugins loaded again; the freeze file kept or deleted.
        void unfreezeTrack (int trackId, bool deleteFile);
        bool isFrozen (int trackId) const;
        // Several renders in a row (Render in Place's stretches, freezing the
        // selected tracks): between beginBatch and endBatch the plugins stay
        // offline and the interface off, switched back once at the end (0.9.9).
        void beginBatch();
        void endBatch();
        // Whether a plugin has a window of its own: asked of it once, then remembered (0.9.9).
        bool hasEditor (const juce::AudioProcessor*);
        bool isTrackShown (int trackId) const;   // (not hidden)
        std::vector<int> getShownTracks() const;   // in order
        std::vector<int> getEmptyTracks() const;

        //======================================================================
        // Parts (by track and index in its list).
        void addPart (int trackId, const Part&);
        // (0.29.0) toLane: the lane it goes onto (-1: its own on the same track, else the first);
        // it lands in front of what it overlaps there.
        void movePart (int trackId, int index, int toTrackId, double newStart, int toLane = -1);
        void copyPart (int trackId, int index, int toTrackId, double newStart, int toLane = -1);
        void deletePart (int trackId, int index);
        // Several parts at once (0.9.2, the Object Selection tool's selection),
        // by part id; each one undo step. Moved (or, `copy`, copied) by beats
        // and by tracks among those shown, keeping where they are to each
        // other; one whose target track is of another kind (or a channel)
        // stays on its own track, as the manual has it.
        void deleteParts (const std::vector<int>& partIds);
        void moveParts (const std::vector<int>& partIds, double beatDelta, int trackDelta, bool copy);
        void resizePart (int trackId, int index, double newLength);
        // A part replaced as a whole (an audio clip trimmed or faded: start,
        // length, offset and fades together). One undo step.
        void updatePart (int trackId, int index, const Part&);
        // (0.187.0) The Object Selection tool's other two sizings (Sizing.h), for the parts with these ids
        // (frozen tracks left alone), led by `leadId`, which goes to [newStart, newStart + newLength): its start
        // moved = its left edge dragged (each part's end stays), else its right edge (each start stays).
        // movesContents: a left edge carries the content (each by the same beats); a right edge is Normal Sizing
        // (each by the same beats). timeStretch: each part stretched by the lead's new / old length about the
        // edge that stays; an audio clip not warped before is given `getDefaultStretchMode()`. One undo step;
        // false if nothing changed (or `normal`: the arrangement trims as it always did).
        bool sizeParts (const std::vector<int>& partIds, int leadId, double newStart, double newLength, Sizing);
        // (0.329.0, the owner asked) Half Speed / Double Speed: the MIDI parts with these ids (audio and frozen
        // tracks left alone) played `factor` times as long (0.5 = double speed, 2 = half speed): each part's
        // notes, controllers and length scaled (as Sizing Applies Time Stretch), and its start moved by
        // `factor` times its distance from the earliest chosen part's start, or from the song's start when
        // `fromSongStart` (a file played at 200 BPM into a song at 100: Double Speed from bar 1 puts every part
        // where it belongs). One undo step; false if nothing changed.
        bool changePartSpeed (const std::vector<int>& partIds, double factor, bool fromSongStart);
        // The same for some notes of one part (empty: all its notes, then the part itself as above): the notes
        // from the earliest chosen one's start. The part grows to the bar line after the last note when a
        // note would end past it. One undo step; `selection` gets the chosen notes' indices afterwards.
        bool changeNoteSpeed (int partId, const std::vector<int>& noteIndices, double factor, std::vector<int>& selection);
        // How the selected clips' audio is stretched (StretchModes); one undo step (none for clips already so).
        bool setStretchMode (const std::vector<int>& partIds, int mode);
        int getDefaultStretchMode() const;   // for clips stretched from now on (settings "stretchModeDefault")
        void setDefaultStretchMode (int);
        // Where the part with this id is now: its track and index (none if it's gone).
        std::optional<std::pair<int, int>> findPart (int partId) const;

        // The editing tools (as the manual's), each one undo step:
        // Split a part at a song beat inside it. MIDI notes across the split
        // are cut in two (the manual's Split MIDI Events: our choice, so no
        // note is lost or left hanging past its part's end); an audio clip's
        // second half carries on from where the first stops (its fade-in goes
        // with the first, its fade-out with the second). The first half keeps
        // the part's place in the list; returns the second's index (or -1).
        int splitPart (int trackId, int index, double atBeat);
        // The Split tool with Alt: into equal pieces, as long as from its
        // start to `atBeat`, as many as fit (the last one what's left).
        void splitPartRepeatedly (int trackId, int index, double atBeat);
        // Split at Cursor (Alt+X): every part the playhead is inside, on every
        // track (or only `onlyPartId`'s, if given: the selected part).
        void splitAtCursor (int onlyPartId = 0);
        // Glue a part to the next one on its track (by start), or to all after
        // it: one part from its start to the last one's end, with their notes
        // (what was heard: the gaps between stay silent), named and muted as
        // the first. Audio: only a clip and the next one cut from the same
        // recording straight after it (a split glued back) become one clip again;
        // any other clips (0.82.6) are written as heard into one new file
        // ("<track> glued NN.wav") and become one clip of it.
        bool glueParts (int trackId, int index, bool toAllFollowing);
        // Quantize (Q in the arrangement, 0.31.0: the manual's "In the Project window, select a MIDI part"):
        // every note of these MIDI parts to the nearest step of `grid` beats (the song's quantize value), its
        // length kept. Audio and frozen parts are passed over. One undo step; false if nothing was there.
        bool quantizeParts (const std::vector<int>& partIds, double grid);
        // The Mute tool (and the part's menu): muted parts stay, greyed, but aren't played.
        void setPartMuted (int trackId, int index, bool muted);
        void setPartsMuted (const std::vector<int>& partIds, bool muted);   // several at once (one step)
        // (0.47.0) The info line for parts and events (the manual's Info Line and its Value
        // Editing Rules): a field as a part has it (start/end/length in beats, offset and fades
        // in seconds, volume in dB, transpose in semitones, velocity added; none: not this part's
        // kind: offset, fades and volume are audio events', transpose and velocity MIDI parts').
        enum class PartField { start, end, length, offset, fadeIn, fadeOut, volume, transpose, velocity };
        std::optional<double> getPartField (int partId, PartField) const;
        // The parts' field moved by what the first one's (the first that has it) moves to `value`
        // (two events 1 and 2 bars long, LENGTH typed as 3 bars: 3 and 4); `absolute` (Ctrl): all
        // set to it. Each limited as it can go (not before the song's start, an event not past its
        // recording, fades within it); frozen tracks' parts left alone. One undo step; false: none moved.
        bool setPartsField (const std::vector<int>& partIds, PartField, double value, bool absolute);
        bool renameParts (const std::vector<int>& partIds, const juce::String& name);
        // The Erase tool with Alt: the part and all after it on its track.
        void deletePartsFrom (int trackId, int index);

        // Takes and comping (0.29.0, the manual's Lanes, Takes, and Overlapping Events and
        // Assembling a Perfect Take). A track's parts sit on lanes (Part::lane); where audio
        // clips overlap, the one in front plays (Part::order). Each edit one undo step but
        // Show Lanes and a lane's solo (as Hide, not steps).
        void setShowLanes (int trackId, bool shown);
        void setLaneSolo (int trackId, int lane);   // -1: none (the lane's S again: off)
        void setRecordModes (const Project::RecordModes&);
        // (0.52.0, the manual's Auto Fades dialog) The song's auto fades, and a track's own
        // (none: Use Project Settings). Not undo steps (as the record modes).
        void setAutoFades (const AutoFades&);
        void setTrackAutoFades (int trackId, std::optional<AutoFades>);
        // To Front (the part's menu, the Comp tool's click): audio, in front of every clip it
        // overlaps (and not muted); MIDI (all overlapping parts play), it's unmuted and the
        // parts it overlaps on other lanes are muted. `toggle` (a click on the take in front
        // already): audio, the one it hides comes back to the front; MIDI, it's muted.
        void bringToFront (int partId, bool toggle = false);
        // The Comp tool's drag on a lane: every part on the track crossing beats `start` or
        // `end` is cut there, and the lane's part in between brought to front (none there:
        // nothing). Adjacent pieces of one recording, played end to end, are glued back.
        void compRange (int trackId, int lane, double start, double end);
        // A part onto another lane of its track (a drag between lanes).
        void setPartLane (int partId, int lane);
        // The track's menu: Clean Up Lanes (what isn't heard is removed: audio, the hidden
        // stretches of clips; MIDI, muted parts under an unmuted one; then empty lanes go),
        // and Create Tracks from Lanes (each lane after the first a track of its own, a copy
        // of this one with that lane's parts). Returns the new tracks' ids.
        void cleanUpLanes (int trackId);
        std::vector<int> createTracksFromLanes (int trackId);
        // Every part on the lane, and the lane's parts that are heard at a beat.
        std::vector<int> partsOnLane (int trackId, int lane) const;
        // The part (id) heard at a beat on a track (audio: the clip in front; MIDI: the first
        // unmuted part there), 0: none.
        int frontPartAt (int trackId, double beat) const;

        // Hitpoints and warping (0.32.0, the manual's Hitpoints, Free Warp, AudioWarp Quantize and Flatten
        // Real Time Processing). Hitpoints are found in each recording once (kept while the song is open),
        // filtered by the song's settings and the hand edits per recording.
        std::vector<double> getHitpoints (const juce::String& file);        // seconds into the recording
        std::vector<double> getPartHitpoints (int partId);                  // beats from the clip's start, inside it
        const Project::HitpointSettings& getHitpointSettings() const noexcept { return project.hitpointSettings; }
        void setHitpointSettings (const Project::HitpointSettings&);        // (not undo steps, as hand edits)
        void addHitpoint (const juce::String& file, double seconds);        // the manual's Alt-click
        void removeHitpoint (const juce::String& file, double seconds);     // Shift-click: disabled
        void moveHitpoint (const juce::String& file, double from, double to);
        void resetHitpoints (const juce::String& file);                     // the hand edits gone
        // The next (or previous) hitpoint after `fromBeat` on a track's clips heard (Alt+N / Alt+B), a song beat.
        std::optional<double> nextHitpoint (int trackId, double fromBeat, bool forward);
        // Warp markers (each an undo step; frozen tracks left alone; markers keep their order, at least a
        // 256th of a beat and 5 ms apart, inside the recording):
        bool createWarpFromHitpoints (const std::vector<int>& partIds);     // a marker at each hitpoint
        bool addWarpMarker (int partId, double beat);                       // where the clip is heard at `beat` now
        bool moveWarpMarker (int partId, int index, double toBeat);         // the audio at it heard at `toBeat`
        bool removeWarpMarkers (int partId, std::vector<int> indices);      // (not its edges)
        void setWarpMarkers (int partId, std::vector<WarpMarker>);          // checked as above
        void resetWarp (const std::vector<int>& partIds);                   // the manual's Reset: at its own speed again
        // Flatten: each warped clip written as it sounds to a new 32-bit file (the original kept), its markers gone.
        int flattenWarp (const std::vector<int>& partIds, juce::String& error);
        // Q on audio clips (the manual's Quantizing Audio Event Starts, or with AudioWarp Quantize on, AudioWarp
        // Quantizing: markers from the hitpoints when it has none, then to the grid). One undo step.
        bool quantizeAudio (const std::vector<int>& partIds, double grid);
        void setAudioWarpQuantize (bool on);
        bool isAudioWarpQuantize() const noexcept { return project.audioWarpQuantize; }
        std::shared_ptr<const juce::AudioBuffer<float>> getWarpedSound (const Part&, const TempoMap&);

        // Audio Alignment (0.33.0, the manual's Audio Alignment Panel). The reference: what a track plays
        // over a stretch (an event's, or a range's); the targets: clips on other audio tracks, each limited
        // to a stretch if a range chose it. Each target is aligned where it overlaps the reference: split at
        // the overlap's edges first (short crossfades there, as the manual), then warp markers written (or,
        // when a plain move does, its audio moved). Sync points and protected ranges are in song beats.
        struct AlignReference { int trackId = 0; double start = 0.0, end = 0.0; };
        struct AlignTarget { int partId = 0; double start = -1.0, end = -1.0; };   // (-1: the whole clip)
        struct AlignSync { int partId = 0; double referenceBeat = 0.0, targetBeat = 0.0; };
        struct AlignReport
        {
            int aligned = 0, moved = 0, stretched = 0;
            std::vector<int> unmetSyncs;          // indices into the sync points given
            std::vector<int> alignedParts;        // per target: the clip aligned (the overlapping piece), 0: not aligned
            double before = 0.0, after = 0.0;     // average distance from the reference (seconds), all targets
            juce::StringArray notes;              // what couldn't be done and why
        };
        // One undo step. False when nothing was aligned (the notes say why).
        bool alignAudio (const AlignReference&, const std::vector<AlignTarget>&, const AlignSettings&,
                         const std::vector<AlignSync>&, const std::vector<juce::Range<double>>& protectedBeats, AlignReport&);
        // What a track plays (its heard clips, warped as heard, both sides mixed) from `from` to `to`
        // song seconds, at the recordings' rate (`rate` set; 0: nothing to hear).
        std::vector<float> heardMono (int trackId, double from, double to, double& rate, int skipPartId = 0);
        // A clip's recording as it's placed now, at its own speed (warps ignored), from `from` to `to`
        // song seconds, reading on past its edges where the recording goes on.
        std::vector<float> clipMono (const Part&, double from, double to, double& rate);
        // VariAudio (0.34.0, the manual's Pitch Editing and Time Correction with VariAudio). A recording's
        // pitch is found once (kept while the song is open); Edit VariAudio splits it into segments (an undo
        // step), kept in the song by file; each edit of the segments is one undo step. What plays (and is
        // bounced, rendered, warped, aligned) is the recording as edited, unless its bypass is on.
        bool editVariAudio (const juce::String& file);                         // false: the file can't be read
        const Project::VariAudio* getVariAudio (const juce::String& file) const;
        std::shared_ptr<const PitchAnalysis> getPitchAnalysis (const juce::String& file);
        // (0.315.0) The recording's breaths and "s" sounds, a kind per pitch frame (BreathFinder.h; kept with the
        // pitch analysis they're found from), and their levels in ORACLE (dB, -60 or less silent; a drag's steps
        // not undoable, its release one step).
        std::shared_ptr<const std::vector<NoiseKind>> getNoiseKinds (const juce::String& file);
        void setVariNoiseLevels (const juce::String& file, float breathDb, float sibilantDb, bool undoable = true);
        // (0.328.0) AUTO KEY (VariAudio.h's autoKeyCurve): its settings for a recording (a drag's steps not undoable, the
        // release one step); the key it works in (the song's where the recording's first clip plays, chromatic: none);
        // the change it makes, kept until anything it's made from changes.
        void setVariAutoKey (const juce::String& file, const Project::VariAudio::AutoKey&, bool undoable = true);
        std::optional<Key> autoKeyOf (const juce::String& file) const;
        std::shared_ptr<const std::vector<float>> getAutoKeyCurve (const juce::String& file);
        void setVariSegments (const juce::String& file, std::vector<VariSegment>);
        void editVariSegments (const juce::String& file, const std::vector<int>& indices, const std::function<void (VariSegment&)>&);
        void setVariAudioBypass (const juce::String& file, bool);              // (not an undo step)
        void removeVariAudio (const juce::String& file);                       // every segment and edit gone
        // Audition: what the recording plays (as edited) between two moments of it, through the preview.
        void auditionRecording (const juce::String& file, double fromSeconds, double toSeconds, bool loop = false);

        // VariAudio, part two (0.35.0). Segment editing, each one undo step (false: it couldn't).
        bool splitVariSegment (const juce::String& file, int index, double seconds);
        bool glueVariSegments (const juce::String& file, int first, int last);
        bool deleteVariSegments (const juce::String& file, std::vector<int> indices);
        bool setVariSegmentEdges (const juce::String& file, int index, double start, double end);
        // The Functions menu's resets (the given segments, or all when none) and Reanalyze Audio.
        enum class VariReset { pitch, curve, formant, volume, warp, all };
        void resetVariAudio (int partId, std::vector<int> indices, VariReset);
        bool reanalyseVariAudio (const juce::String& file);
        // Warp Start / Warp End: a segment's start (or end) heard at `songBeat`, the segment and the
        // one beside it stretched to fit (warp markers on the clip, as the manual has it).
        bool warpVariSegment (int partId, int index, bool atStart, double songBeat);
        // Extract MIDI: onto the first selected instrument track (its parts from earlier extractions
        // replaced) or a new one. The new part's id (0: none, `error` says why).
        enum class ExtractDestination { selectedTrack, newTrack };
        int extractMidi (int partId, const ExtractMidiOptions&, ExtractDestination, juce::String& error);
        // Generate Harmony Voices: up to four tracks (Soprano, Alto, Tenor, Bass), each with its own copy
        // of the clip and of its recording, VariAudio moving every segment to its voice (the chord
        // track's chord there, else +3, -3, -6, -9 semitones), straightened by `vibratoReduction` (0-1).
        std::vector<int> generateHarmonyVoices (int partId, int voices, float vibratoReduction, juce::String& error);
        // The MIDI reference track (its notes as lines in the editor; saved with the song).
        void setVariAudioReference (int trackId);
        // MIDI Input: the keys played (from any device) while asked for, taken on the message thread.
        void setCatchingNotes (bool);
        std::vector<int> takePlayedNotes();
        AlignSettings getAlignSettings() const;   // settings key "audioAlignment"
        void setAlignSettings (const AlignSettings&);

        // Comping, part two (0.30.0, the manual's Assembling Operations and Assembling a Perfect Take).
        // The takes on a part's track with its start and end (stacked: what the Comp tool moves together).
        std::vector<int> stackedWith (int partId) const;
        // Split (the Comp tool's Alt-click): every take on the track cut at the beat.
        void splitTakesAt (int trackId, double beat);
        // Adjust splits / Resize (the Comp tool): the edge at `beat` moved to `newBeat` on every take on
        // the track that starts or ends there (all takes with the same start and end), held so it never
        // passes another take on a lane, shortens one to nothing, or runs off the end of a recording.
        // Returns where it went (one undo step; `beat` when it couldn't move).
        double moveTakeEdge (int trackId, double beat, double newBeat);
        // Slip Event (Alt+Shift-drag): what plays inside the part slides by `beats` (later: positive),
        // the part staying put; audio held within its recording. One undo step.
        void slipPart (int partId, double beats);
        // Bounce (the manual's Bounce Selection for audio, Bounce MIDI): what's heard of the takes into
        // one new clip or part over them all, on the first of their lanes, in front; the takes go.
        // Audio: a new 32-bit file in the audio folder. Returns the new part's id (0: nothing, `error`).
        int bounceTakes (const std::vector<int>& partIds, juce::String& error);
        // (0.277.0, the owner asked) Separate Stems: an audio event's sound (as it plays: offset, warping,
        // ORACLE's edits, its volume and fades) into vocals, drums, bass and other (engine/StemSeparator.h),
        // at 44.1 kHz, each a 32-bit file in the audio folder ("<event> Vocals NN.wav"), on a new folder
        // track "<event> STEMS" under the event's track holding an audio track per stem, each with one event
        // where the original was; the original event muted. Run by the renderRunner (the app: a thread of its
        // own, CANCEL in the progress box). Returns the folder's id then the four tracks' (empty: `error`).
        std::vector<int> separateStems (int partId, const StemOptions&, juce::String& error);
        juce::File getStemModelFolder() const;
        // (0.278.0, STEMS TO MIDI) ORACLE on an audio event: its notes found (as FIND THE NOTES, over `range`:
        // a bass's from 25 Hz, under the owner's drop A, A0 at 27.5 Hz) and extracted (a note per segment, each
        // its own velocity) onto a new instrument track "<track> MIDI" right under the event's track (in its
        // folder). The new part's id (0: `error`).
        enum class NoteRange { voice, bass };
        int audioToMidi (int partId, NoteRange, juce::String& error);
        // (0.279.0, part two) Several notes at once (chords, guitars, keys): the event's sound as it plays,
        // read by Basic Pitch (engine/StemSeparator.h's transcribeNotes) onto a new instrument track
        // "<track> MIDI" right under it, a part over the event, each note its velocity. `overtones` false:
        // our own tidy (leaveOutOvertones) left out. Run by the renderRunner. The new part's id (0: `error`).
        int polyphonicToMidi (int partId, bool keepOvertones, juce::String& error);
        // (0.280.0, part three) Drums: the event's sound read by ADTOF (StemSeparator.h's transcribeDrums; its
        // model downloaded with the stem models) onto a new drum track "<track> MIDI" under it (addDrumsTrack:
        // PR7-D, on its map, when found), a part over the event; kick, snare, toms, hi-hat and cymbals as the
        // track's map has them (convertDrumNote from General MIDI). The new part's id (0: `error`).
        int drumsToMidi (int partId, juce::String& error);
        // A clip (among.parts[0]) as it plays, from its start, at `rate`, stereo (mono recordings on both sides).
        juce::AudioBuffer<float> heardClipAt (const Track& among, double rate);
        // A STEMS folder's Vocals and Bass through audioToMidi, (0.279.0) Other through polyphonicToMidi,
        // (0.280.0) Drums through drumsToMidi. The new parts' ids.
        std::vector<int> stemsToMidi (int folderId, juce::String& error);
        // The pitch range ORACLE reads a recording over (before it first reads it; again: read again).
        void setPitchRange (const juce::String& file, float lowestHz, float highestHz);
        void setStemModelFolderForTests (const juce::File& f) { stemModelFolderForTests = f; voiceModelLookedAt = 0; }
        // A part as a file for another program (0.53.1, drag out): a MIDI part as "<track> - <part>.mid"
        // (DragOut.h's makePartMidiFile), an audio event as "<track> - <part> <tempo> BPM.wav": what it
        // plays (offset, length, warping, its volume and fades, the auto fades; not the track's fader or
        // effects), 32-bit float at its recording's rate, at most five minutes, the tempo and beats in its
        // ACID chunk. In a folder of its own under dragOutFolder(). The song isn't changed. None: an empty File.
        juce::File writePartForDrag (int partId, juce::String& error);
        // (0.59.0) A composer lane as a MIDI file for a drag: the idea's notes as a part over `spans` (the tempo
        // and signature there), on `channel` (the drums: 10, General MIDI's), "<name>.mid" in the composer's
        // drag folder. The song untouched.
        juce::File writeLineForDrag (const LineIdea&, const std::vector<ChordSpan>& spans, int channel, const juce::String& name, juce::String& error);
        // Delete Overlaps: of these takes only what's heard stays, all on the first lane.
        void deleteOverlaps (const std::vector<int>& partIds);
        // Merge MIDI in Loop: what's heard of these tracks' MIDI between the locators, one part on a new
        // track (a copy of the first, its instrument and effects). Returns its id (0: nothing there).
        int mergeMidiInLoop (const std::vector<int>& trackIds);
        // Audition (the Comp tool with Ctrl: the manual's Speaker tool): the engine plays only this
        // track (and only `lane` when it's 0 or more) until stopAudition; the song isn't changed.
        void startAudition (int trackId, int lane);
        void stopAudition();
        bool isAuditioning() const noexcept { return auditioning; }

        // Range Selection (the manual's Range Editing): a stretch of time
        // across some tracks, independent of the parts. Whatever a range
        // edit touches is cut at its edges first (a note across an edge is
        // split, as Split does), so only what's inside is affected. Each one
        // undo step. FX and group channels (no parts) are passed over.
        struct Range
        {
            double start = 0.0, end = 0.0;   // beats
            std::vector<int> trackIds;       // top to bottom
            double length() const noexcept { return end - start; }
            bool isEmpty() const noexcept { return end <= start || trackIds.empty(); }
        };
        // What Copy or Cut keep: each track's slices, from the range's start.
        struct RangeClip
        {
            double length = 0.0, origin = 0.0;    // its length; where it came from (Paste at Origin)
            int originTrack = 0;                  // the first track it came from
            std::vector<std::vector<Part>> tracks;   // per track of the range, top to bottom
            bool isEmpty() const noexcept { return tracks.empty(); }
        };
        // Parts copied as a clip (rows: the shown tracks from the first part's
        // to the last's; origin: where the earliest starts), for pasteRange
        // (Ctrl+V at the playhead on the selected track; Paste at Origin).
        RangeClip copyParts (const std::vector<int>& partIds) const;
        void splitRange (const Range&);                        // Shift+X: parts split at its edges
        void cropRange (const Range&);                         // parts across its edges cut down to it
        void deleteRange (const Range&, bool closeGap);        // Delete; Delete Time (Shift+Backspace): what's after moves back
        RangeClip copyRange (const Range&) const;              // Ctrl+C
        RangeClip cutRange (const Range&, bool closeGap);      // Ctrl+X; Cut Time (Ctrl+Shift+X)
        void insertSilence (const Range&);                     // Ctrl+Shift+E: what's at or after its start moves on by its length
        // (0.119.0) A range over every track shown (channels aside) moves the whole song: every track's parts, the
        // chord track, markers, tempo, signatures (whole bars only), automation and the SECTIONS row.
        bool coversEveryTrack (const Range&) const;
        // Paste (Ctrl+V): at a beat, from a track down (a clip's tracks onto
        // the tracks below it in order; audio only onto audio tracks, MIDI
        // onto instrument tracks, else that track's slices are left out).
        // `insertTime` (Paste Time, Ctrl+Shift+V) makes room first.
        void pasteRange (const RangeClip&, double atBeat, int firstTrackId, bool insertTime);
        // Its contents dragged to a new start and first track (Alt: copied); Duplicate (Ctrl+D): copied straight after it.
        void moveRange (const Range&, double newStart, int newFirstTrackId, bool copy);
        void duplicateRange (const Range&);
        // A part's notes, replaced (the key editor's every edit: one undo step each).
        // Kept in the order given, so the editor's selection still points at the same notes.
        void setNotes (int trackId, int index, std::vector<Note>);
        // MIDI controller lanes (0.25.0, the manual's Controller Display): a part's controller
        // events replaced (one undo step; sorted by start, values kept in range), and the
        // track's lanes as shown (codes in ControllerKinds; saved, not undo steps), its
        // pitchbend grid (1-96 semitones up and down, SNAP, the grid shown), and whether new
        // events ramp (the manual's Type of New Controller Events; settings "controllerRamp",
        // on at first: our choice).
        void setControllers (int trackId, int index, std::vector<Controller>);
        // Drum maps (0.26.0, the manual's Drum Maps): a track's map (by name; "" none; "GM Map"
        // or a map from the drum map folder is added to the song when chosen), the song's maps
        // (edited, renamed (the tracks follow), removed (the tracks lose it)), loading a .drm
        // (or our own map XML), and the drum map folder (Documents/Paragon PR7-S/Drum Maps):
        // maps saved there are offered in every song. None of these are undo steps (as the
        // manual's Drum Map Setup); all are saved with the song.
        static constexpr const char* noDrumMap = "";
        const DrumMap* getDrumMapOf (int trackId) const;
        void setTrackDrumMap (int trackId, const juce::String& mapName);
        // (0.77.2) The map a track gets when one is chosen for it: the PR7-D Map on a track playing PR7-D
        // (unless PR7-D is set to GENERAL MIDI), else the GM Map.
        juce::String defaultDrumMapFor (int trackId) const;
        bool playsPr7d (int trackId) const;
        // A track on a built-in map switched to the one it should have (on open, on Change Instrument).
        void followDefaultDrumMap (int trackId);
        // (0.77.3) HUB SETTINGS' DEFAULT DRUM MAP: a map's name (GM Map, PR7-D Map or one in the drum map
        // folder), or "" for automatic (GM, PR7-D's on PR7-D tracks). Used wherever a map is chosen for you.
        juce::String getDefaultDrumMap() const;
        void setDefaultDrumMap (const juce::String& name);
        bool isDrumMapAvailable (const juce::String& name) const;   // in the song, built in, or in the folder
        void setTrackDrumEditor (int trackId, bool drums);   // the MIDI editor shows its parts as drums
        juce::String addDrumMap (DrumMap);                    // its name, made unique ("... 2")
        bool setDrumMap (const juce::String& name, DrumMap edited);
        void removeDrumMap (const juce::String& name);
        juce::String loadDrumMap (const juce::File&, juce::String& error);   // the name it has in the song ("": not read)
        static juce::File drumMapFolder();
        juce::Array<juce::File> getLibraryDrumMaps() const;   // .drm files in the folder (and its folders), by name
        void setDrumMapFolderForTests (const juce::File& f) { drumMapFolderOverride = f; }
        void setControllerLanes (int trackId, std::vector<int> lanes);
        void setPitchbendGrid (int trackId, int up, int down, bool snap, bool shown);
        bool getNewControllersRamp() const;
        void setNewControllersRamp (bool);

        //======================================================================
        // Recordings. They're files in the song's audio folder ("<song> Audio"
        // beside the song; before it's saved, a folder in Documents), loaded
        // whole, at the engine's sample rate.
        struct AudioData
        {
            juce::AudioBuffer<float> sound;
            std::vector<float> peaks;   // the loudest sample (either side) in each stretch of peakStep samples, for drawing
            // (0.81.0) The file had two sides (a mono file is kept on both): the arrangement draws each
            // side's peaks in its own half, as the other DAW does, so a stereo clip looks stereo.
            bool stereo = false;
            std::vector<float> leftPeaks, rightPeaks;
            void makePeaks();   // peaks, leftPeaks, rightPeaks from `sound`
            static constexpr int peakStep = 256;
            double seconds() const noexcept;
            double sampleRate = 48000.0;
        };
        std::shared_ptr<const AudioData> getAudio (const juce::String& file);   // none if it can't be read
        // A file read whole at the engine's rate, not kept (the MediaBay's previews, 0.21.0).
        std::shared_ptr<const AudioData> readAudio (const juce::File&);
        // (0.34.0) A recording as VariAudio edited it (else getAudio's): what plays.
        std::shared_ptr<const AudioData> getHeardAudio (const juce::String& file);   // as edited (else getAudio's)
        juce::File getAudioFolder() const;
        // The interface's delay, in and out: recordings are moved earlier by it,
        // so they land where they were played. Tests set it; else the device's.
        void setLatencyForTests (double seconds) { latencyOverride = seconds; }
        double getRecordingLatencyForTests() const { return recordingLatency(); }   // (0.247.0)

        //======================================================================
        // The mixer: each track's inserts and the master's (`busId`: a
        // track's id, or Engine::masterBus), 16 slots each, an effect in a
        // slot of its own (a slot can be empty). Adding, replacing and
        // removing effects isn't undoable (as with instruments); bypass isn't
        // either; the master's volume is.
        const std::vector<Insert>* getInserts (int busId) const;   // none if there's no such track
        // Into an empty slot (-1: the one after the last effect).
        bool addInsert (int busId, const juce::PluginDescription&, juce::String* error = nullptr, int slot = -1);
        bool addInsert (int busId, const Insert&, std::unique_ptr<juce::AudioPluginInstance>, int slot = -1);   // one made elsewhere (tests)
        // The slots up to this one (from 0) are before the fader, the rest after
        // it (as the manual's "Set as last Pre-Fader Slot"); -1: none before it.
        void setLastPreFaderSlot (int busId, int slot);
        int getPreFaderSlots (int busId) const;
        bool replaceInsert (int busId, int slot, const juce::PluginDescription&, juce::String* error = nullptr);
        void removeInsert (int busId, int slot);   // its slot left empty (the others stay where they are)
        void setInsertBypass (int busId, int slot, bool);
        void setMasterVolume (float db, bool undoable = true);
        // The channel EQ and Pre section (0.43.0; bus id 0 = the master). A drag sets it with
        // undoable false, then once more with true on release (one undo step).
        const ChannelEq* getChannelEq (int busId) const;
        void setChannelEq (int busId, const ChannelEq&, bool undoable = true);
        // (0.78.0) The BOOSTER after the EQ (0 = the master). Drags pass undoable = false and
        // the release true: one undo step.
        const Booster* getBooster (int busId) const;
        void setBooster (int busId, const Booster&, bool undoable = true);
        double getEqResponseDb (int busId, double frequency, bool withPre = true) const;   // the curve, as it plays
        static juce::File eqPresetFolder();   // Documents/Paragon PR7-S/EQ Presets (.pr7eq)
        bool saveEqPreset (int busId, const juce::File&) const;
        bool loadEqPreset (int busId, const juce::File&);   // its bands and Pre onto the channel (one undo step)
        // Told just before an effect is deleted (nullptr: every effect, for a
        // new or opened song), so its window closes while it still exists.
        std::function<void (juce::AudioProcessor*)> onEffectGoing;

        //======================================================================
        // Automation (inspired by Cubase's workflow). `busId`: a track's id, or
        // Engine::masterBus. A track's lanes ("automation tracks") are shown
        // under it while its automation is open; each lane shows one control.
        const std::vector<AutomationLane>* getAutomation (int busId) const;
        bool isAutomationOpen (int busId) const;
        bool getAutomationRead (int busId) const;
        bool getAutomationWrite (int busId) const;
        void setAutomationRead (int busId, bool);
        void setAutomationWrite (int busId, bool);   // turns R on too
        // The header's R and W: lit when any track's (or the master's) is; set them all.
        bool anyAutomationRead() const;
        bool anyAutomationWrite() const;
        void setAutomationReadAll (bool);
        void setAutomationWriteAll (bool);

        // A control that can be automated, as the lanes' menus list it.
        struct AutomationControl
        {
            AutomationLane::Target target = AutomationLane::Target::volume;
            int slot = 0, parameter = 0;
            juce::String name, group;   // group: "" for the mix, "Instrument: <name>", "Insert 2: <name>"
            AutomationLane asLane() const;
        };
        // Volume, pan and mute (the master: volume), then the instrument's knobs, then each insert's.
        std::vector<AutomationControl> getAutomationControls (int busId) const;
        juce::String getLaneName (int busId, const AutomationLane&) const;
        // The control's setting now (0 to 1), as the static value line shows it.
        float getControlValue (int busId, const AutomationLane&) const;

        // Show/Hide Automation. Opening shows the lanes that were open, or
        // those with points, or else a lane for the first control (volume).
        void setAutomationOpen (int busId, bool);
        void showAllUsedAutomation();          // every track's (and the master's) lanes with points
        // + (Append Automation Track): a lane for the next control not shown, after `laneIndex`.
        void appendAutomationLane (int busId, int laneIndex);
        // The lane at `laneIndex` shows another control instead. Non-destructive:
        // the control it showed keeps its points, hidden (shown again by choosing it).
        void setLaneControl (int busId, int laneIndex, const AutomationControl&);
        void removeAutomationParameter (int busId, int laneIndex);   // the lane and its points
        void removeUnusedAutomation (int busId);                      // lanes without points
        void setLaneMuted (int busId, int laneIndex, bool);           // Mute Automation
        // A lane's points replaced (an edit with the mouse: one undo step). Turns R on.
        void setAutomationPoints (int busId, int laneIndex, std::vector<AutomationPoint>);
        // Copy Automation to Other Tracks (0.27.0, the manual's): the automation between the
        // locators, of all tracks (and the master), the selected tracks, or one lane (a parameter);
        // pasted between the locators, there: all tracks to the same tracks and controls, the
        // selected tracks' in order onto the selected tracks, a lane's onto the lane given. What
        // was there is overwritten; a shorter target cuts it, a longer one keeps the last value to
        // the right locator (the manual's); the curve on either side carries on. One undo step.
        enum class AutomationScope { allTracks, selectedTracks, parameter };
        bool copyAutomation (AutomationScope, int busId = 0, int laneIndex = -1);   // false: nothing there
        bool pasteAutomation (AutomationScope, int busId = 0, int laneIndex = -1);
        bool hasAutomationClip() const noexcept { return ! automationClip.empty(); }

        // The Automation panel (0.28.0, the manual's): its settings (saved with the song; none
        // are undo steps) and functions.
        using AutomationSettings = Project::AutomationSettings;
        const AutomationSettings& getAutomationSettings() const noexcept { return project.automationSettings; }
        void setAutomationSettings (const AutomationSettings&);   // (Trim off with Freeze Trim "On Leaving Trim Mode": frozen)
        void setAutomationMode (AutomationSettings::Mode);
        // FILL's keys: off -> once (the next pass) -> locked (every pass) -> off (the manual's One Shot vs Continuous).
        enum class FillOption { toPunch, toStart, toEnd, loop, gaps };
        void stepFill (FillOption);
        AutomationSettings::Fill getFill (FillOption) const noexcept;
        void setSuspendRead (AutomationSettings::Group, bool);
        void setSuspendWrite (AutomationSettings::Group, bool);
        void setAllSuspended (bool read, bool on);   // SET ALL (on: all; off: none)
        bool isAllSuspended() const noexcept;          // Suspend All Read/Write (every group, both)
        void setAllSuspended (bool on);
        void setTrim (bool);
        // Functions.
        void deleteAllAutomation();
        void deleteAutomationOfSelectedTracks();
        void deleteAutomationInRange();                  // between the locators, every track and the master
        void fillGaps (bool withCurrentValue);           // the selected tracks' gaps (virgin territory)
        void freezeTrim (bool selectedTracksOnly);
        void freezeTrim (int busId, int laneIndex);
        void setTrimPoints (int busId, int laneIndex, std::vector<AutomationPoint>);   // one undo step
        // Show: a group's lanes on every track (`usedOnly`: only those with points), Show Used, Hide All.
        void showAutomationGroup (AutomationSettings::Group, bool usedOnly);
        void hideAllAutomation();

        // Writing automation (as the manual has it): with W on, while playing,
        // touching a control writes it. The screen says when a control is
        // grabbed and let go; its values come through setVolume, setPan,
        // setMute, setMasterVolume (and a plugin's knobs through setKnob).
        // Touch: writing stops when it's let go, and the control returns to
        // what it was (over `returnSeconds`). On/off switches (mute) are always
        // Auto-Latch: they write until playing stops. Every pass also stops on
        // stop, W off, a jump (the cycle going round, a click in the ruler).
        // Each pass is one undo step; its points are thinned out.
        static AutomationLane control (AutomationLane::Target, int slot = 0, int parameter = 0);
        void grabControl (int busId, const AutomationLane& control);
        void releaseControl (int busId, const AutomationLane& control);
        void setKnob (int busId, const AutomationLane& control, float value);   // a plugin's knob moved by hand
        bool isWritingAutomation (int busId) const;   // a pass going on it (its W shows it)

        // Quick Controls (0.9.6, the manual's Track Quick Controls): a track's
        // 8 slots, each one of its controls (getAutomationControls) or none
        // (an undo step). Their values are the controls' travel (0 to 1); moving
        // one moves the control itself, so R/W automation writes it as usual
        // (grabControl / releaseControl around a drag).
        void setQuickControl (int trackId, int index, std::optional<AutomationControl>);
        // Track presets (0.9.8, the manual's Track Presets): a track's sound and
        // channel settings (its kind, instrument and inserts with their
        // settings, volume, pan, colour, Quick Controls, MIDI channel, input) as
        // XML, without its parts, automation, sends or output. Applied only to a
        // track of the same kind (not an undo step, as the manual has it); or a
        // new track from one, under the selected track.
        std::unique_ptr<juce::XmlElement> makeTrackPreset (int trackId) const;
        bool applyTrackPreset (int trackId, const juce::XmlElement& preset, juce::String& error);
        int addTrackFromPreset (const juce::XmlElement& preset, juce::String& error);
        static juce::File trackPresetFolder();   // Documents/Paragon PR7-S/Track Presets
        static constexpr const char* trackPresetExtension = ".pr7track";
        std::optional<AutomationLane> getQuickControl (int trackId, int index) const;
        void setQuickControlValue (int trackId, int index, float travel, bool undoable = true);
        float getQuickControlValue (int trackId, int index) const;
        juce::String getQuickControlName (int trackId, int index) const;   // empty: none
        // The instrument's first 8 knobs into the slots (as the manual has an
        // instrument track's main parameters assigned; our way: a menu item).
        void assignInstrumentQuickControls (int trackId);
        // Show Automated QC Assignments: the lanes of the slots' controls that have points, opened.
        void showAutomatedQuickControls (int trackId);
        static constexpr double returnSeconds = 0.1;  // our choice: the manual gives Return Time no default

        //======================================================================
        // The song.
        void setTempo (double bpm);   // the fixed tempo (the tempo track off)
        void setSignature (int numerator, int denominator);   // the first (bar 1)

        //======================================================================
        // Signature changes (0.45.0, the manual's Time Signature Events and Signature Track).
        // Events sit at bars (from 0: bar 1 on screen) and hold until the next; the first, at
        // bar 1, is the song's own signature and can't be moved or removed. What's placed in
        // the song stays at its beats: the bar lines move (as the manual's, in musical time).
        // Each edit is an undo step; none while the signature track is locked (but the first,
        // the transport's).
        void addSignatureTrack();      // shown (it can be added once)
        void removeSignatureTrack();   // hidden; its events stay (they're the song's bars; the Tempo Track Editor shows them)
        void setSignatureLocked (bool);
        bool setSignatureAt (int bar, int numerator, int denominator);   // bar 0: the first; one already there changes
        bool removeSignatures (std::vector<int> bars);                    // never bar 0
        bool moveSignature (int fromBar, int toBar);                      // onto another: it replaces it
        bool insertSignatureAtCursor (int numerator, int denominator);    // at the bar the playhead is in
        SignatureEvent getSignatureNow() const;                           // at the playhead

        //======================================================================
        // Folder tracks (0.50.0, the manual's Folder Tracks and Organizing Tracks in Folder Tracks).
        // A folder holds tracks (folders too); they sit right after it. Its M and S act on all of
        // them; with its group channel enabled (`setFolderGroup`) it's a group channel: its tracks'
        // outputs go to it (and back to the master when it's switched off or they leave). Removing
        // a folder keeps its tracks (in the folder it was in: our choice). Tracks in a closed
        // folder aren't shown (`getShownTracks`) but play as usual.
        int addFolderTrack (const juce::String& name = {}, bool withGroup = false);
        int moveTracksToNewFolder (std::vector<int> trackIds, bool withGroup);   // the folder where the first was
        bool setTracksFolder (std::vector<int> trackIds, int folderId);          // 0: out of folders
        void setFolderOpen (int folderId, bool open);                            // not an undo step
        void setFolderGroup (int folderId, bool on);
        void setFolderData (int folderId, Track::FolderData);                    // not an undo step
        bool isFolderSoloed (int folderId) const;                                // every track in it soloed
        int folderGroupOf (int trackId) const;   // the nearest folder round it with its group channel on (0: none)

        //======================================================================
        // Markers (0.49.0, the manual's Markers chapter). One marker track (our choice: the manual
        // allows ten). Every edit is an undo step and is refused while the track is locked
        // (locating isn't an edit). Indices are into `getMarkerTrack().markers` (sorted by start).
        const MarkerTrack& getMarkerTrack() const noexcept { return project.markerTrack; }
        void addMarkerTrack();       // shown (added once)
        void removeMarkerTrack();    // hidden; its markers are kept (and come back with it)
        void setMarkerTrackLocked (bool);
        void renameMarkerTrack (const juce::String&);
        void setMarkerSettings (bool showLines, bool showIds, bool cycleFollows);   // not undo steps
        // Added markers show the track. Each returns the marker's index (-1: refused).
        int addPositionMarker (double beat, const juce::String& name = {});
        int addCycleMarker (double start, double end, const juce::String& name = {});
        int addPositionMarkerAtCursor();   // the manual's Insert Marker (Insert)
        int addCycleMarkerAtLocators();    // Insert Cycle Marker: the locators' range
        bool setMarkers (std::vector<Marker>);   // all of them (drags, the Markers window); sorted, IDs kept unique
        bool removeMarkers (std::vector<int> indices);
        bool removeMarkersFrom (double beat);    // the Erase tool's Alt-click: every marker starting there or later
        bool moveMarkersToCursor (const std::vector<int>& indices);   // a cycle marker keeps its length
        void reassignMarkerIds (bool cycle);
        // Locating: the playhead to the marker (a cycle marker's start); with Cycle Follows the
        // locators too (a cycle marker's range; a position marker's: to the next marker, else a bar on).
        bool locateMarker (int index);
        bool cycleToMarker (int index);    // the locators to a cycle marker (a double-click on it)
        bool locateMarkerId (int id);      // To Marker n (Shift+n, number pad 3-9): the position marker with ID n
        bool setMarkerIdAtCursor (int id); // Set Marker n (Ctrl+n): that position marker to the playhead (added if none)
        bool locateNextMarker (bool forward);   // Shift+N / Shift+B

        //======================================================================
        // The SECTIONS row (0.90.0, engine/SongSections.h). Since 0.283.0 (the owner: "i need to be able to create a
        // section and drag it wherever i want") blocks lie anywhere, with gaps, in order, never overlapping. Each action
        // is one undo step. A block that changes place carries its music with it: every part on every track (frozen
        // tracks stay as they are), the chords and scales, markers, automation, tempo and signature changes inside it;
        // the space it leaves stays empty. A block that lands on others pushes them (and the music in the gaps from
        // there on) later just as far as it needs. A block shortened loses what was past its new end and leaves a gap;
        // a block removed takes its music with it and leaves a gap.
        const SongSections& getSongSections() const noexcept { return project.songSections; }
        std::vector<SectionPlace> getSongSectionPlaces() const;
        void addSongSectionTrack();          // the row shown
        void removeSongSectionTrack();       // hidden, the blocks kept
        // A block after the last, over the bars that follow (nothing moves: it names what's there). Its index.
        // (0.91.0) A name already in the song: a linked copy of the last block of that name instead (its bars, its
        // music; what follows the row moves on), unless `linked` is false.
        int appendSongSection (const juce::String& name, int bars, bool linked = true);
        // A block at `index` (0 the first); everything from there on moves later by its length. (0.91.0) A name
        // already in the song: a linked copy of the last block of that name, unless `linked` is false.
        bool insertSongSection (int index, const juce::String& name, int bars, bool linked = true);
        bool moveSongSection (int from, int to);          // to: its index once moved (at that block's start, or after it moving later)
        // (0.283.0) A block (its name; a name already in the song: a linked copy, unless `linked` is false) starting
        // at `bar` (from 0). Dropped inside a block: before it (its first half) or after it. Its index, -1: none.
        int placeSongSection (const juce::String& name, int bars, int bar, bool linked = true);
        // (0.283.0) A block dragged to start at `bar`, its music with it; the space it leaves stays empty.
        bool moveSongSectionTo (int index, int bar);
        // (0.283.0) Where a block of `bars` bars dropped at `bar` would start (others left out: `moving`, -1 none).
        int sectionDropBar (int bars, int bar, int moving = -1) const;
        // (0.283.0) Where a block of `bars` dropped at `bar` among `others` (in order) starts, and where each of the
        // others starts then: from there on each pushed only as far as the one before it reaches.
        struct SectionDrop { int start = 0; std::vector<int> starts; };
        static SectionDrop dropAmong (const std::vector<SongSection>& others, int bars, int bar);
        bool setSongSectionBars (int index, int bars, int keepFrom = 0);   // (0.286.0) shorter: keeps `bars` bars from `keepFrom` bars in, moved to its start; the rest of its music goes
        bool setSongSectionStart (int index, int firstBar);
        // (0.311.0, the owner: edges "as Cubase does") A block's edge dragged by `delta` bars: only its window over the
        // song changes (and its linked copies' by the same bars), nothing in the song moves and no block is pushed; one
        // it runs into gives up those bars (its other edge kept, at least a bar left; unlinked from its copies). A
        // block ending on a SHORT BAR keeps its end. `edgeMoveOf` is the blocks as they'd be (the drag's preview).
        std::vector<SongSection> edgeMoveOf (int index, bool atStart, int delta) const;
        bool moveSongSectionEdge (int index, bool atStart, int delta);
        bool setSongSectionEnd (int index, int bars);   // (0.285.0) its right edge moved: shorter leaves its music in the song (in the gap), longer as setSongSectionBars   // (0.284.0) its left edge moved, its end kept; the music stays where it is in the song (a linked block: all of them by the same bars)    // what follows moves by the change (a linked block: all of them)
        bool renameSongSection (int index, const juce::String& name);   // (a linked block: all of them)
        bool duplicateSongSection (int index, bool linked = true);      // a copy after it, its music copied (0.91.0: linked)
        // (0.91.0) Linked copies: the blocks with the same `link` keep the same music (their parts on every track but
        // frozen ones, and their chords). After any change (but a fader's drag steps) the block whose music changed
        // since the last look is copied into the others, inside the same undo step; a change to two of them at once:
        // the first in the song wins. Unlinking keeps the block's music as it is, its own from then on.
        bool unlinkSongSection (int index);
        bool isSongSectionLinked (int index) const;
        // (0.92.0) The composer built into a block (its id): its settings and which lane went onto which track
        // (layer, track id), kept on the block (and its linked copies) with a mark of what each track holds there now.
        // When the block's chords change (not when it moves or its length changes), each lane whose track still holds
        // what was written is built again over the new chords from those settings; every other pitched track's notes
        // in the block (not drums, not frozen) move to fit the new chords (Follow Chord Track's Chords & Scales), their
        // rhythm kept. Inside the same undo step as the chords' change.
        void noteSectionBuilt (int blockId, const juce::String& composerState, const std::vector<std::pair<int, int>>& layerTracks);
        // (0.94.0, the owner's section types) A block's TYPE (engine/SectionTypes.h; empty or "STANDARD": none); linked
        // copies too. A built block is built again at once for the type (its recipe's flavour and approaches), the lanes
        // changed by hand since left as they are, in one undo step. False: not a type of that block's name.
        bool setSongSectionType (int index, const juce::String& type);
        // (0.104.0) A block's transition (engine/SectionTypes.h; empty or NONE: none). Linked copies share it. A SHORT
        // BAR changes the song's signature for the block's last bar (everything after it moves up); a built block is
        // built again (lanes changed by hand kept). One undo step.
        bool setSongSectionTransition (int index, const juce::String& name);
        bool isSongSectionBuilt (int index) const;
        bool removeSongSection (int index);               // and its music; the gap stays (0.283.0)
        // A block's place in beats (none: no such block).
        std::optional<SectionPlace> getSongSectionPlace (int index) const;
        // (0.103.0, the owner: "the scale that is set for the entire song, then for each block what chords from that
        // scale we're going to use, and the chance to edit and reorder them") A block's chords as the block editor
        // shows them: each chord on the chord track inside it (cut to the block) with how long it sounds there, in
        // order. Setting them replaces every chord inside the block with these, end to end from its start (any past its
        // end left out); chords before and after it are kept (one reaching into it ends at its start). One undo step;
        // linked copies follow, a built block's lanes are built again over them (0.92.0); the chord track is shown.
        struct SectionChord
        {
            Chord chord;
            double beats = 0.0;
            bool operator== (const SectionChord&) const = default;
        };
        std::vector<SectionChord> getSectionChords (int index) const;
        bool setSectionChords (int index, const std::vector<SectionChord>&);
        // (0.208.0, the owner: CHORD ROLL) A block's chords drawn anew in its key (engine/ChordRoll.h: chord to chord
        // by our progressions' weights, the block's name its feel; the block's own rhythm kept when it has two or more
        // chords filling it; toward the next block's first chord), through setSectionChords: one undo step, linked
        // copies follow, a built block's lanes are built again over them with their styles. The last rolls of each
        // block (not saved) aren't given again. False: no such block.
        bool rollSectionChords (int index, juce::uint32 seed);

        // BLUEPRINTS (0.152.0, engine/Blueprints.h): a song's section layout as a preset. Using one replaces the
        // SECTIONS row with its blocks (names, lengths, linked copies, types, transitions) from bar 1, sets the song's
        // key, and, each a choice, the chords inside the row (the chord track's events there replaced; off: the chord
        // track untouched) and the tempo (the fixed tempo, or a tempo track with one event). The music already in the
        // song stays where it is (nothing is moved). One undo step (a SHORT BAR transition adds one each).
        bool applyBlueprint (const Blueprint&, const Key&, bool withChords, bool withTempo);
        // (0.262.0, the owner: "when a blue print is loaded each section should be fully populated with riffs and beats
        // ... Then the user can hit roll to get more unique riffs and beats") Every block of the row built at once, as
        // BUILD INTO does for one: each block's type, its lanes and their options (a blueprint's `parts`: what played in
        // the song's section), the drums lane's library groove the one whose kick and snare sit nearest the song's
        // (a blueprint's `kick` / `snare`), each lane a take drawn from `seed`. Linked copies get the same music. The
        // tracks are found by ARCHITECT TRACKS' names (else made). One change (adding a track is a step of its own, as
        // BUILD's). The blocks built (0: no chords in the row).
        int buildSongSections (const Blueprint* = nullptr, juce::uint32 seed = 1);
        int labelSongSection (const juce::String& name, int bars, int bar);   // (0.320.0: ARRANGE ONLY's new block)
        // A block built again with a new take on every lane that's on (its recipe's types and options kept; the drums
        // a new library groove from the ones that fit), its linked copies too. An unbuilt block is built as
        // buildSongSections would. One undo step. False: no such block, or no chords in it.
        bool rollSongSection (int index, juce::uint32 seed);
        // FIND THE SECTIONS (0.306.0, the owner's old songs opened from a DAWproject; engine/SongFinder.h). Find: the
        // SECTIONS row replaced by blocks guessed from the drum MIDI and the riffs, as a DRAFT (SongSections::draft:
        // moved, resized, split, joined, renamed with nothing in the song moving). Accept: the song's key guessed from
        // its notes (one key), each block's chords read from the riffs onto the chord track, repeats linked (one name,
        // one length, the same chords), each block given the rhythm guitar's notes in it as its riff (linked copies
        // share it), every block STANDARD, and, the choice, the song's own pitched tracks keeping their notes when
        // chords or the key change (Track::keepsOwnNotes). One undo step each. Cancel: the row as it was before Find.
        int findSongSectionsDraft (juce::String& report);   // the blocks found (0: no MIDI)
        bool acceptSongSections (bool keepOwnNotes, juce::String& report);
        void cancelSongSectionsDraft();
        bool isSectionsDraft() const noexcept { return project.songSections.draft; }
        // (0.320.0) ARRANGE ONLY (SongSections::arrangeOnly): an undo step.
        void setArrangeOnly (bool on);
        bool isArrangeOnly() const noexcept { return project.songSections.arrangeOnly; }
        bool splitDraftSection (int index, int atBar);      // the block cut at that bar (a draft only)
        bool joinDraftSection (int index);                  // the block and the next one (a draft only; 64 bars at most)
        void setTracksKeepOwnNotes (const std::vector<int>& ids, bool keep);   // (an undo step)
        // This song's row as a blueprint (its chords from the chord track, in the song's key; the tempo at bar 1).
        Blueprint makeBlueprint (const juce::String& name) const;
        // Ours, then the owner's (from the folder, A to Z).
        std::vector<Blueprint> getBlueprints() const;
        juce::File getBlueprintFolder() const;
        void setBlueprintFolderForTests (const juce::File& f) { blueprintFolder = f; }
        // This song's row saved as the owner's own (a file named after it; a taken name gets " 2"...). Its file.
        juce::File saveSongAsBlueprint (const juce::String& name, juce::String& error);
        bool deleteBlueprint (const Blueprint&);   // the owner's only

        //======================================================================
        // Tap tempo (0.45.0, the manual's Tap Tempo Modes): each tap's time in seconds (the
        // transport's TAP, Shift+Space). From the second tap the tempo is the average step of
        // the last eight; a gap of 2 s starts again. Applied at each tap by the mode (not an
        // undo step each: one when the taps stop, so Undo goes back to before tapping).
        enum class TapMode { automatic, selectionStart, playbackStart, cursor, projectTempo, displayOnly };
        static juce::String tapModeName (TapMode);
        TapMode getTapMode() const noexcept { return tapMode; }
        void setTapMode (TapMode);   // (kept in the settings)
        struct TapResult
        {
            double bpm = 0.0;     // 0: not yet (one tap)
            int taps = 0;
            juce::String where;   // what it did ("Tempo event at 5. 1. 1.   0", "Project tempo", "Display only"...)
            double at = -1.0;     // the beat of the event it changed (-1: none)
        };
        // `selectionStart`: the start of what's selected (a range, parts), for Automatic and At Selection Start.
        TapResult tapTempo (double nowSeconds, std::optional<double> selectionStart = std::nullopt);
        const TapResult& getLastTap() const noexcept { return lastTap; }
        bool isTapping (double nowSeconds) const noexcept { return lastTap.taps > 0 && nowSeconds - tapTimes.back() < tapGapSeconds; }
        void endTapping();   // (Studio's timer: the taps stopped; the undo step)
        static constexpr double tapGapSeconds = 2.0;

        //======================================================================
        // Tempo detection (0.45.0, the manual's Tempo Detection panel): the beats of an audio clip
        // (as heard) or a MIDI part, at least 7 s long. `applyDetectedBeats` makes the tempo
        // track follow them from the part's start: a tempo event on each beat (the first on
        // the whole beat that keeps the tempo nearest; the stretch from the part's start to it
        // set so it lands), the tempo track on and shown, events from the part's start on
        // replaced. Everything in the song keeps its place in time (the manual's linear time
        // base while it analyses): parts, notes, controllers, automation, chords and the
        // locators move to the beats they now sound at. One undo step.
        bool analyseTempo (int partId, BeatAnalysis& result, juce::String& error);
        bool applyDetectedBeats (int partId, const std::vector<double>& beatSeconds, juce::String& report);
        // The tempo events put back (Reset): everything moved to where it sounds by those.
        void restoreTempo (bool on, std::vector<TempoEvent> events);
        // Every beat position moved so it sounds where it did under `before` (the song now follows `after`).
        void keepInTime (const TempoMap& before, const TempoMap& after);

        //======================================================================
        // The tempo track (0.10.0, the manual's Tempo Track): added once
        // (Add Track > Tempo), on (Activate Tempo Track: the song follows its
        // events) or off (the fixed tempo). Each edit is an undo step.
        // Adding it the first time: one event at the start with the fixed
        // tempo, and it's turned on (our choice: why add it otherwise).
        void addTempoTrack();
        void removeTempoTrack();   // hidden and off (its events kept: added again, they're back)
        void setTempoTrackOn (bool);
        // A new event (the Type of New Tempo Points decides ramp or step:
        // Automatic, as the event before it). At an event's beat: that one's tempo
        // changes. Returns its index. Not while the track is locked.
        int addTempoEvent (double beat, double bpm);
        // All of them at once (a drag, the list's edits: one undo step). Sorted,
        // the first kept at the start. Not while locked.
        void setTempoEvents (std::vector<TempoEvent>);
        // These (indices) removed; never the first (the manual's: it can't be).
        void removeTempoEvents (std::vector<int> indices);
        // The tempo where the cursor is: the tempo track on, the event in effect
        // there changes (the manual's Current Tempo); off, the fixed tempo.
        void setTempoAtCursor (double bpm);
        // The manual's Insert Tempo Event at Cursor.
        int insertTempoEventAtCursor (double bpm);
        void setTempoLocked (bool);
        void setNewTempoType (Project::NewTempoType);
        void setTempoView (double low, double high);   // the curve's shown range (not undo steps)
        // The tempo at the playhead (the transport shows it).
        double getTempoNow() const;
        // (0.191.0) The song's tempo map and signatures, kept and made again only when the tempo (the tempo
        // track's on and its events, or the fixed tempo) or the signatures changed: the screen's timers and
        // paints built them again many times a frame. Message thread only; Project::tempoMap() / signatures()
        // stay as they were for everything else. Hold no reference across an edit: ask again.
        const TempoMap& getTempoMap() const;
        const SignatureMap& getSignatureMap() const;
        // The manual's Process Tempo (0.13.0): the stretch from `start` to
        // `end` (beats; the locators) made to last `newSeconds`, by scaling the
        // tempo inside it (every event there, and its ramps, by one factor: the
        // time over a ramp scales exactly with it). Before and after, the tempo
        // stays as it was: events at the edges hold it (one just past the end
        // brings it back). The tempo track is turned on (and added if it isn't).
        // One undo step. False if the range is empty or the tempo would go
        // outside 20-300 BPM. `factor`: the Equivalent Tempo Scaling.
        bool processTempo (double start, double end, double newSeconds, double* factor = nullptr);
        static double tempoScaling (const TempoMap&, double start, double end, double newSeconds);
        // (0.123.0) `undoable` false: a drag's step (the locators only, to the engine and the two views'
        // cycle strips; no undo step, no rebuild). The drag's release calls `finishCycleDrag` for the one step.
        void setCycle (double start, double end, bool undoable = true);
        void finishCycleDrag();
        juce::uint64 getCycleVersion() const noexcept { return cycleVersion; }
        // (0.164.0) Bumped by every change but a selection (a track clicked): the arrangement and the MIDI editor show
        // nothing else of it, so they repaint only the rows it moved instead of everything.
        juce::uint64 getContentVersion() const noexcept { return contentVersion; }
        // (0.174.0) Bumped by every content change but those declared to change only some tracks' parts
        // (a part's notes, controllers, length, mute, an event's fields): the views then redraw only the rows
        // whose parts changed (found by PartList::sharesWith against what they drew).
        juce::uint64 getLayoutVersion() const noexcept { return layoutVersion; }
        // (0.173.0) While recording the take grows: this goes up (and a change message goes out) instead of the
        // change version, so only the arrangement's recording row is drawn again, not every view in full.
        juce::uint64 getRecordingVersion() const noexcept { return recordingVersion; }
        int getRecordTrackId() const noexcept { return recordTrack; }
        void setCycleOn (bool);
        // Snap on/off (J) and the quantize value in beats (4: 1/1 ... 1/16: 1/64), the toolbar's (0.9.10).
        void setSnap (bool);
        void setQuantizeBeats (double);
        void setClick (bool);

        //======================================================================
        // The transport.
        void play();
        void stop();      // a second stop goes back to where playing started, inspired by Cubase's workflow
        void record();    // records into the armed track (arming the selected one if none is)
        void togglePlay() { engine.isPlaying() ? stop() : play(); }
        void goToStart();
        void setPosition (double beats);

        // While recording: the part taking shape, for the screen (none otherwise).
        std::optional<std::pair<int, Part>> getRecordingPreview() const;

        //======================================================================
        // Undo covers the parts and the song's settings (tempo, signature,
        // cycle, click) and the tracks' names and mix; not adding or removing tracks.
        void undo();
        void redo();
        bool canUndo() const noexcept { return undoIndex > 0; }
        bool canRedo() const noexcept { return undoIndex + 1 < (int) undoStates.size(); }
        // (0.83.0) The Edit History (the manual's Edit History Dialog): every step kept, oldest first;
        // `getHistoryPosition` the one the song is at now (the separator under it: the ones after are
        // undone); `goToHistory` puts any step back (undo or redo as far as it takes, one engine update).
        // Step 0 is where the song started (opened, new, imported): it can't be undone.
        // (0.83.2) Each step's name is worked out here, when the history is looked at, not on every edit
        // (comparing the whole song with the step before cost more than the undo copy itself).
        const std::vector<HistoryStep>& getHistory() const;
        int getHistoryPosition() const noexcept { return undoIndex; }
        void goToHistory (int index);
        void setHistoryDetails (int index, const juce::String& text);   // the Details column: anything typed
        // The manual's Maximum Undo Steps (Preferences > General): 1-1000, default 100; settings `maxUndoSteps`.
        int getMaxUndoSteps() const;
        void setMaxUndoSteps (int steps);

        //======================================================================
        // Files.
        void newProject (bool starterTrack = true);   // (0.113.0: false = closed back to the Hub, no track)
        bool save (const juce::File&);
        // SAVE on screen (0.9.11): the file written on a thread of its own; `done` here after.
        void saveInBackground (const juce::File&, std::function<void (bool written)> done = {});
        bool isSaving() const noexcept { return savesRunning > 0; }
        bool waitForSaves (int milliseconds)   // (tests: the writing thread done)
        {
            for (int waited = 0; saver.getNumJobs() > 0 && waited < milliseconds; waited += 5)
                juce::Thread::sleep (5);
            return saver.getNumJobs() == 0;
        }
        // `problems`: instruments that couldn't be loaded (the project opens anyway).
        bool open (const juce::File&, juce::String& problems);
        // (0.71.0, the owner asked) What the song opened without: an instrument, an effect or a recording
        // not on this computer. `removeMissing` takes them out of the song: missing effects' slots emptied,
        // clips whose recording is missing deleted, and a missing instrument's track given the studio's synth
        // (its parts kept). One undo step; returns how many were taken out.
        struct MissingItem
        {
            enum class Kind { instrument, effect, recording };
            Kind kind = Kind::effect;
            int trackId = 0;     // (effects: 0 = the master)
            int slot = -1;       // (effects)
            juce::String file;   // (recordings)
        };
        const std::vector<MissingItem>& getMissing() const noexcept { return missingItems; }
        int removeMissing();
        // (0.348.0, the owner: "the option to find them ... choose a folder and the studio will search the folder for
        // the matching files") The missing recordings looked for by file name (any case) in a folder and every folder
        // inside it. `lookForRecordings` only reads the disk (any thread; `stop` ends it early): each name's matches.
        // `useFoundRecordings` (message thread): a recording the song kept in its audio folder is copied back there
        // under its own name (the song whole again); one the song played from elsewhere is pointed at where it was
        // found (its ORACLE edits and hitpoints with it). Of several matches: the one in a folder named as the
        // recording's old folder, else the shortest path. One `changed()`; the found ones leave `getMissing()`.
        struct FoundRecordings
        {
            int found = 0;
            juce::StringArray stillMissing;   // (the file names)
            juce::StringArray notes;          // (what was done, a line each)
        };
        using FoundFiles = std::map<juce::String, juce::Array<juce::File>>;   // (by lower-case file name)
        juce::StringArray getMissingRecordingNames() const;
        static FoundFiles lookForRecordings (const juce::File& folder, const juce::StringArray& names, const std::atomic<bool>* stop = nullptr);
        FoundRecordings useFoundRecordings (const FoundFiles& found);
        FoundRecordings findMissingRecordings (const juce::File& folder) { return useFoundRecordings (lookForRecordings (folder, getMissingRecordingNames())); }
        // A DAWproject (0.9.13: songs from Cubase, File > Export > DAWproject;
        // see DawProject.h) as a new song, not saved yet. `report`: what didn't
        // come across, or the error if it couldn't be read.
        bool importDawProject (const juce::File&, juce::String& report);
        // (0.271.0) Import Tracks from Project (the manual's File > Import > Tracks from Project and its Import
        // Options dialog): tracks of another PR7-S song brought into this one, each as a new track or onto an
        // existing one. Global tracks by the special ids below. What's taken (the manual's): Events and Parts (onto
        // an existing track: replacing all of its events, or added to them), Channel and Inspector Settings
        // (volume, pan, EQ, channel strip, booster, the instrument and inserts with their settings, sends, output,
        // MIDI input and channel, drum map, quick controls), Automation (off onto an existing track: its automation
        // reset). Never taken: R / W, record enable, monitor, mute / solo, visibility. Relations between the
        // imported tracks (outputs, sends, folders, link groups) are kept; a target that isn't imported is matched
        // by name to one of this song's channels, else the output goes to the master and the send is left out.
        // Not ours to have: track versions (the studio has none: the manual's Create a New Track Version), a project
        // start time and frame rate (a song starts at beat 0, so Relative Position is Absolute Position).
        struct TrackImportOptions
        {
            enum class OnExisting { replace, add };
            enum class Position { absolute, relative, cursor };
            enum class Place { belowSelected, bottom };
            bool events = true;
            OnExisting onExisting = OnExisting::replace;
            Position position = Position::absolute;
            bool useRange = false;
            double rangeStart = 0.0, rangeEnd = 0.0;   // beats, the source song's
            bool settings = true, automation = true;
            Place place = Place::belowSelected;
            bool copyMedia = true, convertRate = false;
        };
        static constexpr int importTempoTrack = -1, importSignatureTrack = -2, importChordTrack = -3,
                             importMarkerTrack = -4, importSectionsRow = -5;
        struct TrackImportChoice
        {
            int source = 0;        // the source song's track id (or one of the ids above)
            int destination = 0;   // this song's track id, or 0: a new track
        };
        // The source song read for the dialog (its file, and the folder its recordings are in).
        struct ImportSource
        {
            Project project;
            juce::File file, audioFolder;
            double sampleRate = 0.0;   // its recordings' (the first one's; 0: none)
        };
        static std::optional<ImportSource> readImportSource (const juce::File&, juce::String& error);
        // The tracks of this song a source track may go onto (its kind; a folder onto a folder; global tracks: none).
        std::vector<int> importDestinationsFor (const Project& source, int sourceId) const;
        // SELECT MATCHING: this song's track of the same name a source track may go onto (0: none).
        int matchingDestination (const Project& source, int sourceId) const;
        bool importTracks (const ImportSource&, const std::vector<TrackImportChoice>&, const TrackImportOptions&, juce::String& report);
        // A standard MIDI file: a track on the studio's synth (PR7-K) for each of its tracks
        // (a type-0 file: each channel), its notes in a part (whole bars).
        // `newSong`: a new song first, with the file's tempo and time
        // signature; else into this one at `atBeat` (its tempo kept, the
        // notes on its beats: the manual's "Ignore Master Track Events on
        // Merge"), unless `matchTempo` (0.9.14, the owner asked): then the
        // song takes the file's tempo first (one undo step of its own), so the
        // notes play at the speed they were written at. Returns how many
        // tracks it added (0, with `error` set, if none).
        // `ontoTrackId` (0.18.1): dropped on an instrument track, the file's first track goes onto it (the others: new tracks).
        int importMidi (const juce::File&, bool newSong, double atBeat, juce::String& error, bool matchTempo = false, int ontoTrackId = 0);
        // Audio file import (the manual's File > Import > Audio File): WAV,
        // AIFF, FLAC, Ogg Vorbis or MP3. Each file is copied into the song's
        // audio folder (the manual's Copy File to Project Folder: a WAV or AIFF
        // as it is, a compressed one written as a 24-bit WAV) and becomes a
        // clip at `atBeat`, on `trackId` if it's an audio track, else on a new
        // audio track (stereo if the first file is); several files one after
        // another on that track. Returns the track's id (0, with `error` set,
        // if none could be read; files that couldn't are listed in `error`).
        // The clips are one undo step.
        static bool isAudioFile (const juce::File&);
        // `oneTrack` (the manual's Import Files on One Track): one after another on
        // the track; else each file on a track of its own, all at `atBeat` (the
        // first on `trackId` if that's an audio track). Returns the (first) track.
        // (0.346.0) `options`: how each file goes in (AudioImport.h: copied or referenced, converted to the
        // song's sample rate and 24-bit, split into mono sides, a loop with its tempo inside following the
        // song); none: the saved choices (getAudioImportOptions).
        int importAudio (const juce::Array<juce::File>&, int trackId, double atBeat, juce::String& error, bool oneTrack = true,
                         bool linkTempo = false, const AudioImportOptions* options = nullptr);
        // (0.346.0) The other DAW's On Import Audio Files: the box on every import (ask), else the settings.
        // Without a settings file: the old ways (copied as it is, not converted, nothing fitted), never asked.
        bool getAskOnAudioImport() const;
        void setAskOnAudioImport (bool);
        AudioImportOptions getAudioImportOptions() const;
        void setAudioImportOptions (const AudioImportOptions&);
        double getImportSampleRate() const;   // the song's sample rate (the engine's, else 44.1 kHz)
        // (0.333.0, the owner: LINK TEMPO changed only the preview, the loop put in the song played at its own tempo)
        // With linkTempo, a loop whose tempo is known (the MediaBay's, its name's, or heard: as LINK TEMPO's preview)
        // is placed warped to the song: as many beats as it holds, its two ends pinned (warp markers).
        double importedLoopBeats (const juce::File&, double seconds);   // 0: no tempo known (played as it is)
        int importMidi (const MidiImport&, bool newSong, double atBeat, bool matchTempo = false, int ontoTrackId = 0);
        bool canTakeMidi (int trackId) const;   // an instrument track, not frozen or disabled
        juce::File getFile() const noexcept { return file; }
        bool isModified() const noexcept { return modified; }

        //======================================================================
        // Export: the song (or part of it) to a stereo WAV, through everything
        // that's heard (instruments, clips, effects, the master), faster than
        // real time. The interface is let go meanwhile, and everything is as
        // it was afterwards.
        struct ExportOptions
        {
            double start = 0.0, end = 0.0;   // beats
            double sampleRate = 0.0;         // 0: the interface's
            int bitsPerSample = 24;          // 16, 24, or 32 (32-bit float)
            bool click = false;
            // After the end, until what's sounding (reverbs, delays, a held
            // note's release) has died away, at most this long; nothing new starts.
            double tailSeconds = 30.0;
            // What's played can be changed first (Render in Place: only what's rendered, as it asks).
            std::function<void (Project&)> prepareSong;
            int channel = 0;   // (0.51.0) a channel export: only this track or channel reaches the file (0: the mix)
            bool mono = false; // (0.78.0) a one-channel file: the two sides averaged (Render in Place of a mono track)
            // (0.200.0, the owner asked: the manual's File Type) WAV as before, FLAC (lossless, about half the size;
            // 16 or 24-bit: a 32-bit float choice is written 24-bit) or MP3 (LAME, constant bit rate).
            enum class FileType { wave, flac, mp3 };
            FileType fileType = FileType::wave;
            int flacCompression = 5;   // FLAC's compression level 0 (fastest) to 8 (smallest): the size barely changes
            Mp3Settings mp3;
            // (0.313.0, the owner asked) A picture for the file's front cover: MP3's ID3 v2 tag, FLAC's PICTURE
            // block (JPEG or PNG; others and pictures over 3000 px written as a JPEG). None: no picture. Not WAV.
            juce::File artwork;
            static juce::String extensionOf (FileType type) { return type == FileType::flac ? ".flac" : type == FileType::mp3 ? ".mp3" : ".wav"; }
            juce::String extension() const { return extensionOf (fileType); }
        };
        // (0.51.0, the manual's Export Audio Mixdown: Channel Selection Multiple, Export Range Cycle
        // Markers) Several files in one go: each channel chosen (none: the main mix) over each cycle
        // marker chosen (none: the options' own range), named "<base> - <channel> - <marker>.wav" in
        // `folder` (an existing name: a number added). Channels' files leave out the master's inserts,
        // EQ and fader unless `includeMaster`. Plug-ins stay offline across them (one batch).
        struct ExportBatch
        {
            ExportOptions options;
            std::vector<int> channels;
            std::vector<int> cycleMarkers;   // indices into the marker track
            bool includeMaster = false;
        };
        bool exportBatch (const juce::File& folder, const juce::String& baseName, const ExportBatch&, juce::String& error,
                          std::vector<juce::File>* written = nullptr);
        std::vector<int> getExportableChannels() const;   // tracks and channels a file can be made of (not plain folders)
        // In three steps, so the middle one can run on another thread behind a
        // progress bar: begin (message thread), render (any thread; false:
        // cancelled, or the disk failed), end (message thread; a file not
        // finished is deleted).
        bool beginExport (const juce::File&, const ExportOptions&, juce::String& error);
        bool renderExport (std::function<bool (double progress)> keepGoing = {});
        // How far a long job done on the screen's own thread has got (0.11.1:
        // Render in Place, Freeze, a song's plug-ins loading): `progress` 0 to 1
        // and what it is; -1 when it's over (the progress box goes).
        std::function<void (double progress, const juce::String& what)> onProgress;
        // Who runs a render's work (0.12.1, the owner's renders and freezes
        // never came back): nobody set, here on this thread (the tests); the
        // app sets one that runs it on a thread of its own while the screen's
        // thread carries on (an instrument rendering offline may wait for its
        // own loading threads, and they for the screen's thread: on the
        // screen's thread itself, that wait never ended). It returns `work`'s answer.
        std::function<bool (std::function<bool()> work)> renderRunner;
        bool isRendering() const noexcept { return rendering; }
        // CANCEL (any thread): the render running stops at its next block; its file is deleted.
        void cancelRender() noexcept { renderCancelled = true; }
        bool wasRenderCancelled() const noexcept { return renderCancelled; }
        // How far the render running has got (the runner's loop shows it).
        void reportRenderProgress();
        // The stage a job is at: its share of the whole, from `base`, `span` long.
        void setProgressStage (double base, double span, const juce::String& what);
        void endProgress();
        void endExport();
        bool isExporting() const noexcept { return exportJob != nullptr; }
        // All three, here and now (tests; and short songs).
        bool exportMix (const juce::File&, const ExportOptions&, juce::String& error);

        // Render in Place (the manual's Rendering Audio and MIDI): stretches
        // of instrument or audio tracks rendered to audio files (in the song's
        // audio folder) as clips on a new audio track under each source track.
        struct RenderOptions
        {
            // As Separate Events (a clip for each part), As Block Events (parts
            // end to end joined), As One Event (one clip from the first part's
            // start to the last one's end).
            enum class Mode { separate, blocks, one };
            Mode mode = Mode::separate;
            // Dry: the instrument (or the clips) alone; the new track gets the
            // source's effects (with their settings), fader, pan, sends and
            // output. Channel Settings: through the inserts, sends (their FX
            // channels) and groups; the new track gets the fader and pan.
            // Complete Signal Path: all of it, fader and pan too; the new track
            // at 0 dB, in the middle, no effects. + Master FX: the master's
            // effects and fader too.
            enum class Processing { dry, channelSettings, completeSignalPath, completeWithMaster };
            Processing processing = Processing::channelSettings;
            // The tail after each stretch (for reverbs and delays to die away): off, in bars, or in seconds.
            enum class Tail { off, bars, seconds };
            Tail tail = Tail::bars;
            double tailSize = 1.0;
            int bitsPerSample = 32;   // 16, 24 or 32 (float: 0.31.0's default, the owner's: nothing over 0 dB is cut off)
            // The source: kept as it was, muted (the parts rendered; whole tracks: the track), or removed (whole tracks).
            // Or (whole tracks) disabled: muted and its plugins unloaded, as Freeze (0.9.1; muted too since 0.31.0).
            // A stretch of a track (a part, a range, the cycle): disable and remove mute the parts rendered there.
            enum class Source { keep, mute, remove, disable };
            Source source = Source::disable;   // (0.31.0's default, the owner's: muted, disabled, hidden)
            bool hideSource = true;   // whole tracks: hidden after (the manual's Hide Source Tracks)
        };
        struct RenderSource
        {
            int trackId = 0;
            double start = 0.0, end = 0.0;   // beats: the stretch (its parts are cut at its edges)
            bool wholeTrack = false;         // a track chosen as a whole (Source: the track muted or removed)
        };
        // Returns the new audio tracks' ids (none, and `error` set, if nothing could be rendered).
        std::vector<int> renderInPlace (const std::vector<RenderSource>&, const RenderOptions&, juce::String& error);

        //======================================================================
        // The MediaBay (0.21.0): the media files in the folders scanned, kept in "MediaBay.xml" beside
        // the settings (in memory without a settings file). The first time, your Documents' Paragon
        // PR7-S folder (songs, track presets) is a location. The scan waits while playing or recording.
        MediaDatabase& getMediaBay();
        // A file heard: audio through the engine's preview (over the output, at the preview level,
        // looping when `loop` is on); a MIDI file through the live track's instrument at the song's
        // tempo (as IDEAS' previews). False for files it can't play (presets, songs, unreadable).
        // The previewer's options (0.23.0, the manual's Audio Files Previewer): LINK TEMPO (a loop
        // stretched to the song's tempo at the playhead, its pitch kept; not one-shots or files
        // without a tempo), WAIT FOR PLAY (heard only while the song plays; linked loops locked to
        // the beat from the left locator), semitones or a root key to move to (the short way; a
        // root key needs the file's key), half or double speed. Kept in the settings (mediaBay*).
        struct MediaPreviewOptions
        {
            bool linkTempo = false, waitForPlay = false;
            int semitones = 0;        // -12 to 12
            int toKey = -1;           // a pitch class 0-11 (C = 0), or -1: off
            double speed = 1.0;       // 0.5, 1 or 2
            bool operator== (const MediaPreviewOptions&) const = default;
        };
        const MediaPreviewOptions& getMediaPreviewOptions();
        void setMediaPreviewOptions (const MediaPreviewOptions&);
        // What a preview of this file does with the options: the length factor (output / input),
        // the semitones, and the beats it's locked to (0: not locked). (Worked out, not played: tests.)
        struct MediaPreviewPlan { double lengthFactor = 1.0, semitones = 0.0, lockBeats = 0.0, songBpm = 120.0; };
        MediaPreviewPlan planMediaPreview (const juce::File&, double seconds, const AudioData* sound = nullptr);
        // (0.332.0, the owner: LINK TEMPO did nothing on a loop the MediaBay had no tempo for) A loop's tempo when
        // neither its tags nor a "120bpm" in its name give one: a number in its name its length fits whole beats
        // at, else heard (the onsets of the loop played round several times), as the whole beats its length holds.
        // 0: none (a one-shot, or longer than a minute). Kept by file and date.
        double loopTempo (const juce::File&, const AudioData&);
        struct MediaPreviewTempo { double fileBpm = 0.0, songBpm = 0.0; bool linked = false, guessed = false; };
        MediaPreviewTempo getMediaPreviewTempo() const noexcept { return mediaPreviewTempo; }   // (the last audio preview's)
        static int keyPitchClass (const juce::String& key);   // "F#m" -> 6; "" or unknown -> -1
        bool previewMedia (const juce::File&, bool loop);

        // VST presets (0.24.0): the plug-in a .vstpreset is for (among the scanned ones and the
        // studio's synth: by its class id as JUCE hashes it, else by name), and using it: a track
        // of its own (an instrument's: an instrument track named after the preset; an effect's:
        // an FX channel), or onto a track (an instrument's: that track's instrument, loaded into it
        // when it's the same plug-in; an effect's: loaded into that effect if the track has it,
        // else added to its inserts). The preset's settings go in as the plug-in's state.
        struct PluginPreset { juce::PluginDescription plugin; juce::MemoryBlock state; juce::String name; bool instrument = false; };
        std::optional<PluginPreset> readPluginPreset (const juce::File&, juce::String& error);
        int addTrackFromPluginPreset (const juce::File&, juce::String& error);
        bool applyPluginPreset (int trackId, const juce::File&, juce::String& error);   // trackId 0: the master (effects only)
        void stopMediaPreview();
        bool isMediaPreviewing() const;
        double getMediaPreviewProgress() const;                      // 0 to 1
        std::shared_ptr<const AudioData> getMediaPreviewSound() const noexcept { return mediaPreviewSound; }   // (audio, for drawing)
        void setMediaPreviewLoop (bool);
        float getMediaPreviewLevel() const;                          // 0 to 1 (settings "mediaBayLevel", default 0.7)
        void setMediaPreviewLevel (float);

    private:
        struct KeptTempo { bool valid = false, follows = false; double bpm = 0.0; std::vector<TempoEvent> events; TempoMap map; };
        struct KeptSignatures { bool valid = false; int numerator = 0, denominator = 0; std::vector<SignatureEvent> changes; SignatureMap map; };
        mutable KeptTempo keptTempo;            // (0.191.0) getTempoMap's
        mutable KeptSignatures keptSignatures;  // (0.191.0) getSignatureMap's
        // (0.90.0) The SECTIONS row's moves: the new blocks, each from an old block's index (its music carried, cut to
        // its new length) or -1 (new and empty: what was there moves on). One undo step.
        // (0.283.0) Each block's new place is its `block.firstBar`; the music in the gaps (and after the last block)
        // moves by the ripples at or before its old bar (a ripple: from that old bar on, that many bars later).
        struct SectionMove { int from = -1; SongSection block; int keepFrom = 0; };   // (0.286.0: keepFrom bars into the old block its kept music starts)
        struct SectionRipple { int fromBar = 0, bars = 0; };
        bool relayoutSections (const std::vector<SectionMove>&, const std::vector<SectionRipple>& ripples = {}, bool announce = true);   // (announce: changed())
        bool placeBlockAmong (const SongSection& block, int from, int bar, int leaveOut);
        void shiftSongTime (double at, double length, bool insert);   // (0.119.0: everything but the parts, which the caller moves)
        // (0.91.0) A block's music (relative to its start; part ids 0), by track id; its chords with their lengths.
        struct SectionContent
        {
            std::vector<std::pair<int, std::vector<Part>>> tracks;
            std::vector<ChordEvent> chords;
            bool operator== (const SectionContent&) const = default;
        };
        std::map<int, std::vector<juce::String>> rolledLately;   // (0.208.0) by block id: the last rolls' fingerprints
        // (0.308.0: `only`: just those tracks' music, the rest left out)
        SectionContent sectionContent (const SectionPlace&, const std::set<int>* only = nullptr) const;
        void writeSectionContent (const SectionPlace&, const SectionContent&);
        void syncLinkedSections();
        std::map<int, SectionContent> linkSnapshots;   // by block id: each linked block's music as last seen
        // (0.173.0) What linkSnapshots were made from: every track's parts (their shared lists: one pointer to compare),
        // the chord track, the tempo, the first signature and the blocks. All the same: nothing to look at again.
        struct LinkInputs
        {
            struct TrackIn { int id = 0; bool skipped = false; PartList parts; };
            std::vector<TrackIn> tracks;
            ChordTrack chords;
            double bpm = 0.0;
            bool tempoOn = false;
            std::vector<TempoEvent> tempo;
            int numerator = 0, denominator = 0;
            std::vector<std::tuple<int, int, int, double, double>> blocks;   // id, link, bars, start, end
        };
        std::optional<LinkInputs> linkInputs;
        LinkInputs currentLinkInputs() const;
        static bool sameLinkInputs (const LinkInputs&, const LinkInputs&);
        // (0.308.0) Everything but the parts the same (the same tracks in the same order): the tracks whose parts changed.
        static std::optional<std::set<int>> changedLinkTracks (const LinkInputs& before, const LinkInputs& now);
        mutable int linkTracksSliced = 0;   // (tests: the tracks sliced by the last look, over every linked block)
    public:
        int getLinkTracksSliced() const noexcept { return linkTracksSliced; }
    private:
        std::optional<SongSections> sectionsBeforeDraft;   // (0.306.0) the row before FIND THE SECTIONS (CANCEL puts it back)
        bool linksReset = false;   // the next look only notes what's there (undo, open, new)
        int linkedCopyOf (const juce::String& name) const;   // the last block of that name (-1: none)
        // (0.92.0) Each block's chords (relative, with lengths) and length as last seen, by block id.
        std::map<int, std::pair<int, std::vector<ChordEvent>>> chordSnapshots;
        bool chordsReset = false;
        juce::File blueprintFolder;   // (tests; else defaultBlueprintFolder())
        juce::File stripPresetFolder; // (tests; else defaultStripPresetFolder())
        std::vector<ChordEvent> sectionChords (const SectionPlace&) const;
        // The key a block's riff chords are read in: the block's or the song's when one is set, else the riff's own
        // (guessKey: with an empty chord track the song has no key of its own).
        Key blockRiffKey (int index) const;
        // (0.324.0) With the chord track's lengths worked out once for every block.
        static std::vector<ChordEvent> sectionChordsIn (const std::vector<ChordEvent>& lengths, const SectionPlace&);
        // (0.324.0) What the chord snapshots were taken from: the same chords and blocks in the same places, nothing to look at.
        struct ChordsLook { ChordTrack track; int beatsPerBar = 4; std::vector<std::tuple<int, int, double, double>> blocks; bool operator== (const ChordsLook&) const = default; };
        ChordsLook chordsLooked;
        bool chordsLookMade = false;
        int chordPasses = 0;   // (tests: rewrite / note passes that compared every block)
        ChordsLook chordsLookNow() const;
    public:
        int getChordPasses() const noexcept { return chordPasses; }
    private:
        // (0.262.0) What writeSongSection does to the drums lane's library groove.
        struct GroovePick { int kick = 0, snare = 0; bool roll = false; juce::uint32 seed = 1; };
        bool writeSongSection (int index, ComposerState, const GroovePick&, std::vector<std::pair<int, LineIdea>>& written);
        ComposerState blockState (int index, const Blueprint*, juce::uint32 seed) const;
        void toneWrittenTracks (const std::vector<std::pair<int, const LineIdea*>>&, bool everySectionTone = true);

        juce::int64 trackMark (const SectionPlace&, int trackId) const;
        void rewriteChangedSections();     // before syncLinkedSections in changed()
        void noteSectionChords();          // after it
        // (0.114.0) The music from `from` to `to` (beats) moved from one key to another (chords, pitched notes, built
        // recipes, their marks renewed so the lanes still count as the composer's), and the key strip laid out from
        // the blocks' keys. No changed(): the caller's.
        void moveMusicToKey (double from, double to, const Key& oldKey, const Key& newKey);
        void layOutSectionKeys();
        void rewriteSection (int index, const std::vector<ChordEvent>& before, const std::vector<ChordEvent>& after);
        std::vector<int> rebuildSectionLanes (int index, const std::vector<ChordEvent>& chords);   // the tracks rebuilt
        PadPlayer padPlayer;
        std::unique_ptr<PatternPerformer> performer;   // (0.39.0) the pads' performance
        class LinePreview;
        std::unique_ptr<LinePreview> linePreview;
        bool padsActive = false;
        std::vector<int> assignTargets;
        std::vector<int> assignHeld, assignNotes;
        void padsChanged();
        void chordTrackChanged();
        std::vector<int> unlocked (const std::vector<int>& pads) const;
        void changed (bool undoable = true);
        void numberParts();   // an id for every part that hasn't one
        std::vector<Insert>* insertsOf (int busId);
        LaneList* lanesOf (int busId);
        juce::AudioPluginInstance* pluginFor (int busId, const AutomationLane&) const;
        void insertGone (int busId, int slot, bool shiftUp);   // its lanes go, here and in the undo states

        // A pass of writing automation: the control, where it began, what was
        // set before, and the values written (song beats).
        struct WritePass
        {
            int busId = 0;
            AutomationLane control;
            double start = 0.0, lastBeat = 0.0;
            int cycleCount = 0;      // the engine's when it began: the cycle coming round ends it
            float before = 0.0f;
            std::vector<AutomationPoint> points;
            size_t pinned = 0;       // (0.230.0) points not to be replaced by a later move on their beat (a retouch's held value)
            bool released = false;   // let go (an on/off switch latches on until stop; Auto-Latch, Cross-Over: every control)
            bool retouched = false;  // Cross-Over: touched again after letting go (crossing the old curve punches out)
            std::optional<bool> aboveOld;   // Cross-Over: which side of the old curve the hand was on
        };
        std::vector<WritePass> passes;

        // Every plugin's knobs are listened to, so turning one in its window
        // (W on, playing) writes it. Stopped before a plugin is deleted.
        class KnobWatcher;
        std::map<juce::AudioProcessor*, std::unique_ptr<KnobWatcher>> watchers;
        std::shared_ptr<bool> alive = std::make_shared<bool> (true);   // for messages from plugins' threads
        void watchPlugins();
        void unwatch (juce::AudioProcessor*);
        void unwatchAll();
        bool writeValue (int busId, const AutomationLane& control, float value);   // false: no pass on it
        std::map<const juce::AudioProcessor*, bool> editorAnswers;   // hasEditor's
        void unloadPlugins (Track&);   // their settings kept first (disable, freeze)
        void loadPlugins (Track&);     // from the kept settings (enable, unfreeze)
        struct GuessedKey
        {
            bool valid = false;
            juce::uint64 version = 0;
            std::vector<PartList> parts;
            std::optional<Key> key;
        };
        mutable GuessedKey guessedKey;   // (0.190.0)
        std::map<int, PartList> frozenParts;   // the parts as they were frozen (locked; 0.175.0: shared with the song, so the check every change is one look)
        void punchOut (size_t pass, double endBeat, bool returnToOld = true);
        void startPass (int busId, const AutomationLane& control);
        static void freezeTrimOf (AutomationLane&);
        void punchOutAll();
        void setControlValue (int busId, const AutomationLane& control, float value);   // the static setting, without writing
        void effectGoing (int busId, int slot);
        void removeAllEffects();
        void unloadSongTracks();
        void recordUndoState();
    public:
        static inline bool guardUndoSharing = false;   // (0.165.0, the tests turn it on)
    private:
        Project copyWithoutPluginStates (bool forUndo) const;   // (0.83.1)
        std::optional<Project> composerMixCopy() const;   // (0.229.0) the hearing's levels and solos, no layers' parts
        bool hearingMix (Project&) const;                 // the lanes' levels and the hearing's solos on a copy; false: none play
        mutable juce::String laneLevelsText;              // (0.229.0) the lane levels as last parsed
        mutable std::array<float, 9> laneLevelsParsed {};
        mutable bool laneLevelsRead = false;
        mutable juce::String profilesText;                // (0.229.0) the instrument profiles as last parsed
        mutable std::vector<InstrumentProfile> profilesParsed;
        mutable bool profilesRead = false;
        juce::String lastComposerText, lastComposerStored;   // (0.229.0) setComposerState's last call
        bool applyAutoColour();   // (0.79.0) the rule's colours onto its tracks; true if any changed
        void restore (const Project&);
        void joinFolderGroup (Track&);    // (0.50.0)
        void leaveFolderGroup (Track&);
        static void restoreLanes (LaneList& lanes, const LaneList& then);
        void updateLiveTrack();
        void finishRecording();
        void finishAudioRecording();
        bool auditioning = false;   // (0.30.0) the engine plays a soloed copy
        struct ComposerAudition
        {
            double start = 0.0, end = 0.0, wasAt = 0.0;
            std::vector<std::pair<int, LineIdea>> layers;   // (0.76.0: kept, so a change to the mix plays on)
        };
        // (0.76.0) The song as the composer is heard: the layers as parts on their tracks, those alone (or the
        // ones among them you soloed), each track's own fader, pan, inserts and mute. Empty: none can play.
        std::optional<Project> composerAuditionCopy() const;
        std::optional<ComposerAudition> composerAudition;   // (0.58.0)
        juce::uint64 songGeneration = 0;                    // (0.206.0)
        const Project::ArchitectRiff* riffInHand() const noexcept;   // (0.226.0) the chosen block's, else the loose one
        Project::ArchitectRiff* riffInHand() noexcept;
        int riffOfName (const juce::String& name) const;   // the riff of the last block of that name (0: none)
        int composerRiffBlock = 0;
        std::pair<bool, int> loadedRiffFrom { false, -1 };
        void followRiffInHand();
        void giveOldRiffToBlocks();
        void loadComposerRiff();                            // (0.206.0) composerRiff from the song's
        bool levelEmptyTrack (int trackId, LineIdea::Part); // (0.206.0) an empty found track: the lane's Hub level
        void hearLaneLevels();                              // (0.206.0) the hearing's copy's mix again after a lane level
        void endComposerAudition (bool backToSong);
        std::map<juce::String, std::pair<std::shared_ptr<const AudioData>, std::vector<Hitpoint>>> hitpointCache;   // (0.32.0) every candidate, by recording and the data they came from
        void forgetAudio (const juce::String& name);   // (0.34.1) a recording and everything made from it
        void forgetAllAudio();
        WarpRenderer warpRenderer;
        // (0.308.0) While the studio plays for you (not a render, a bounce or a test), a warped clip not stretched
        // yet is stretched on a thread of its own: the engine plays the clip's last stretch (or nothing, the first
        // time) meanwhile, and gets the new one when it's done. It stretched on the screen's thread inside the
        // engine's update (a long whole-song DI held the studio for seconds after every marker moved).
        struct WarpJob
        {
            std::string key;
            Part part;
            std::shared_ptr<const AudioData> data;
            TempoMap tempo;
            std::shared_ptr<const juce::AudioBuffer<float>> result;
        };
        bool asyncWarp = false;
        std::mutex warpJobsLock;   // (the three below)
        std::deque<WarpJob> warpQueue;
        std::vector<WarpJob> warpDone;
        bool warpStop = false;
        std::condition_variable warpWake;
        std::thread warpThread;
        std::set<std::string> warpPending;   // (message thread: queued or being made)
        WarpRenderer warpJobRenderer;        // (the stretching thread's own)
        std::map<juce::String, std::shared_ptr<const AudioData>> warpJobData;   // (that thread's: each recording's sound its pieces came from)
        struct LastWarp { juce::String file; std::shared_ptr<const juce::AudioBuffer<float>> sound; };
        std::map<int, LastWarp> lastWarped;   // by part id: what the engine was last given (played until the new one is made)
        std::shared_ptr<const juce::AudioBuffer<float>> warpForEngine (const Part&, const TempoMap&);
        void stretchWarps();         // (the stretching thread)
        bool takeFinishedWarps();    // (message thread: true when a stretch came in)
        void stopWarpThread();
    public:
        void setAsyncWarp (bool on) { asyncWarp = on; }
        bool isAsyncWarp() const noexcept { return asyncWarp; }
        size_t getWarpsPending() const noexcept { return warpPending.size(); }
        bool waitForWarpsForTests (int timeoutMs = 30000);   // (stretches done and taken in)
    private:
        struct SoundStamp { juce::String signature; juce::uint64 stamp = 0; };
        std::map<juce::String, SoundStamp> soundStamps;   // (0.190.0)
        juce::uint64 lastSoundStamp = 0;
        juce::uint64 soundStampOf (const juce::String& file);
        // (0.34.0) VariAudio: each recording's pitch, and its sound as edited (by what was edited).
        void noteSpikes();                  // (0.57.3) the engine's spike report into the session log
        juce::uint32 lastSpikeNote = 0;
        int spikesNoted = 0;
        juce::String variSignature (const juce::String& file) const;
        // (0.57.2) Each recording's signature with the edits it was made from: written out again only
        // when they differ (it was written for every clip of the file on every change in the song).
        mutable std::map<juce::String, std::pair<Project::VariAudio, juce::String>> variSignatures;
        std::map<juce::String, std::pair<std::shared_ptr<const AudioData>, std::shared_ptr<const PitchAnalysis>>> pitchCache;
        bool aiPitchHere = false;   // (0.314.0) without a settings file
        bool voiceEngineHere = false;   // (0.316.0)
        bool tuneEngineHere = false;    // (0.336.0)
        std::map<std::size_t, std::shared_ptr<const juce::AudioBuffer<float>>> voiceRegionCache;   // (0.316.0) by what was sung
        int voiceRegionsSung = 0;
        int variRenders = 0;   // (0.324.0) whole renders of a take's pitch edits (tests)
        void forgetHeardCopies();
        std::map<juce::String, std::pair<std::shared_ptr<const PitchAnalysis>, std::shared_ptr<const std::vector<NoiseKind>>>> noiseCache;   // (0.315.0)
        struct AutoKeyKept { std::shared_ptr<const PitchAnalysis> analysis; juce::String made; std::shared_ptr<const std::vector<float>> curve; };
        std::map<juce::String, AutoKeyKept> autoKeyCache;   // (0.328.0)
        juce::String autoKeyText (const juce::String& file) const;   // what the curve is made from, as text ("" off)
        std::map<juce::String, std::pair<float, float>> pitchRanges;   // (0.278.0) by file; none: 60-1100 Hz
        // (0.324.0) `rendered` is the pitch-edited sound before the breath / "s" levels, kept with `pitchPart`
        // (the signature without them): a level slider's step multiplies it again, no new render.
        struct HeardSound { juce::String signature; std::shared_ptr<const AudioData> source, heard;
                            juce::String pitchPart; std::shared_ptr<const juce::AudioBuffer<float>> rendered; };
        std::map<juce::String, HeardSound> heardCache;
        std::map<juce::String, juce::String> warpedVariSignatures;
        std::pair<Track*, int> findPartById (int partId);
        bool editWarp (int partId, const std::function<bool (Part&)>&);
        void tidyWarp (Part&);   // markers in order, apart, inside the recording, edges at the clip's
        double recordingLatency() const;
        void buildRecordingNotes (std::vector<Note>& notes, double partStart, double endBeat, int onlyPass = -1) const;
        // (0.29.0) New takes onto the track by the record modes: each on the first lane it
        // fits without overlapping (or `lane` if given), in front, in order; `replace`:
        // what's there over [from, to) cut out first.
        void placeTakes (Track&, std::vector<Part> takes, double from, double to, bool replace, int lane = -1);
        void buildRecordingControllers (std::vector<Controller>&, double partStart) const;   // (0.25.0: each kind's last pass in a cycle)
        bool newControllersRamp = true;   // (without a settings file)
        bool askOnAudioImportHere = false;   // (0.346.0; without a settings file)
        std::optional<AudioImportOptions> audioImportOptionsHere;
        int defaultStretchModeHere = 0;   // (0.187.0; without a settings file)
        juce::File drumMapFolderOverride;
        juce::String defaultDrumMapHere;   // (0.77.3: without a settings file)
        int editorSoloTrack = 0;           // (0.78.0) setEditorSolo
        bool addDrumMapToSong (const juce::String& name);   // false: not found
        // Copied automation: each lane's control, its bus, and its points from the range's start.
        struct AutomationClipLane { int busId = 0; AutomationLane lane; };
        std::vector<AutomationClipLane> automationClip;
        double automationClipLength = 0.0;
        void timerCallback() override;
        void changeListenerCallback (juce::ChangeBroadcaster*) override;   // the device settings changed: keep them

        std::unique_ptr<juce::PropertiesFile> settings;
        std::unique_ptr<ProjectLibrary> library;
        std::unique_ptr<PluginHost> host;
        juce::AudioDeviceManager devices;
        bool withDevices = false;
        bool multiCoreAudio = false;   // (without a settings file)
        int audioHelperChoice = 0;     // (0.190.0; likewise)
        bool softwareDrawing = false;  // (without a settings file)
        void applyMultiCore();
        Engine engine;

        Project project;
        juce::File file;
        bool modified = false;
        bool masterSelected = false;
        bool prepareSave (const juce::File&);
        // The song's recordings and freeze files (and its undo history's) copied from one folder to another.
        bool copyAudioFiles (const juce::File& from, const juce::File& to);
        void sendGone (Track&, int slot);
        void mixHeardClip (juce::AudioBuffer<float>&, const Track& among, int index, double startSeconds, double rate);
        // (0.82.6) Clips of `track` (by index) as heard, written into one new file; `glued` becomes one clip of it.
        bool glueIntoFile (const Track&, const std::vector<int>& indices, Part& glued, juce::String& error);
        bool linksSuspended = false, linksAbsolute = false, qLink = false;
        bool mirroring = false;
        juce::StringArray progressionFavorites;   // (without a settings file)
        MelodySettings melodySettings;   // (without a settings file)
        std::atomic<int> lastPlayedPad { -1 };
        PadLearn padLearn = PadLearn::none;
        int padLearnIndex = 0, rangeFirst = -1;
        std::mutex chordLogLock;
        std::vector<ChordEvent> chordLog;   // pads pressed while recording (beats)
        std::atomic<bool> loggingChords { false };
        void takeRecordedChords (double from, double to, const std::vector<HeardNote>& played);
        DetectSettings detectSettings;
        juce::String guitarTuning;   // (without a settings file: the tests)
        juce::String bassTuning;
        std::optional<juce::String> instrumentProfiles;   // (without a settings file: the tests)
        GuitarVelocities guitarVelocities;
        GuitarStyle guitarStyle = GuitarStyle::rock;   // (without a settings file)
        SoloStyle soloStyle = SoloStyle::automatic;    // (without a settings file)
        RiffSettings riffSettings;
        DrumSettings drumSettings;
        juce::File drummerFolderOverride;
        std::vector<BuiltSection> builtSections;
        std::optional<ComposerRiff> composerRiff;
        juce::String ideasDrummer;
        float ideasHumanize = 0.0f, humanizeAmount = 0.5f;   // (without a settings file: the tests)
        bool ideasFeel = true, humanizeLayers = true;
        void announce (bool partsOnly = false);   // (0.34.3) sendChangeMessage, the version counted
        void mixOnly (bool onlyTheMix);
        juce::uint64 changeVersion = 1;
        juce::uint64 cycleVersion = 1;   // (0.123.0) the locators moved by a drag's step
        bool cycleStepped = false;
        std::vector<int> sectionPassTracks;   // (0.123.0) the tracks when the sections were last looked at
        bool mixOnlyAsked = false, mixOnlyBroken = false;
        bool selectionOnlyAsked = false;   // (0.164.0)
        juce::uint64 contentVersion = 1;
        bool partsOnlyAsked = false;   // (0.174.0) set just before changed() by an edit of parts alone
        juce::uint64 layoutVersion = 1;
        juce::uint64 recordingVersion = 0;   // (0.173.0)
        AlignSettings alignSettings;   // (without a settings file: the tests)
        float dropHighlight = defaultDropHighlight;   // (without a settings file: the tests)   // (a linked change being passed on: not passed on again)
        void pruneLinkGroups();
        // `action` for each channel linked to this one for `what` (not itself); the
        // changes they make are this change's (one undo step, one engine update).
        template <typename Action>
        bool passOn (int trackId, LinkGroup::What what, Action&& action)
        {
            if (mirroring)
                return false;
            const juce::ScopedValueSetter<bool> passing (mirroring, true);
            auto any = false;
            for (const auto id : linkedTracks (trackId, what))
                if (id != trackId)
                {
                    action (id);
                    any = true;
                }
            return any;
        }
        void grabOne (int busId, const AutomationLane&);
        void releaseOne (int busId, const AutomationLane&);
        static std::optional<LinkGroup::What> linkFor (const AutomationLane&);
        // A level moved on one channel, on a linked one: by the same amount, or the same (ABS).
        float linkedLevel (float now, float before, float after, float low, float high) const;
        static void silenceForRender (Track&);
        std::vector<MissingItem> missingItems;
        void openProject (Project&&, const juce::File& source, juce::String& problems);   // open's and importDawProject's   // the plugins' settings into the song; the recordings beside it
        juce::ThreadPool saver { juce::ThreadPoolOptions{}.withThreadName ("Paragon PR7-S save").withNumberOfThreads (1) };
        std::shared_ptr<std::atomic<bool>> saveAlive = std::make_shared<std::atomic<bool>> (true);   // (false once the studio goes)
        int savesRunning = 0;
        int selectedTrack = 0;
        std::vector<int> selectedTracks;   // with selectedTrack in it (when there is one)
        int nextPartId = 1;

        // Recording: where it started, into which track, and what's come in so far.
        bool wasRecording = false;
        double recordStart = 0.0, playStart = 0.0;
        TapMode tapMode = TapMode::automatic;
        std::vector<double> tapTimes;
        TapResult lastTap;
        bool tapUnrecorded = false;
        int recordTrack = 0;
        std::vector<RecordedEvent> recorded;
        int quietRecordingTicks = 0;

        // Recording audio: the file being written, and its writer.
        juce::AudioFormatManager formats;
        juce::TimeSliceThread writerThread { "Paragon PR7-S recorder" };
        std::unique_ptr<juce::AudioFormatWriter::ThreadedWriter> audioWriter;
        juce::File audioRecording;
        std::map<juce::String, std::shared_ptr<const AudioData>> audioCache;
        double audioCacheRate = 0.0;
        juce::File unsavedAudioFolder;
        juce::File audioFolderOverride;   // (0.72.0: a backup opened: its song's recordings, where they are)
        juce::File lastBackup;
        juce::int64 lastBackupHash = 0;
        juce::uint32 lastBackupTime = juce::Time::getMillisecondCounter();
        int autoSaveMinutesHere = 0, autoSaveKeepHere = defaultAutoSaveKeep;
        bool askTypeChangeHere = false;
        OptionMemory optionMemoryHere;   // (0.156.0; without a settings file)
        mutable OptionMemory optionMemoryKept;   // (0.263.0: getOptionMemory's parse, with the texts it came from)
        mutable juce::String optionFavouritesRead, optionRecentRead;
        mutable bool optionMemoryRead = false;
        mutable std::unordered_map<juce::uint64, std::vector<int>> ideaTracksKept;   // (0.263.0: findIdeaTracks by what it reads)
        std::vector<int> findIdeaTracksNow (LineIdea::Part, bool every) const;
        void saveOptionMemory (const OptionMemory&);
        std::array<TrackTypeLook, numTrackTypes> trackTypeLooksHere;   // (0.80.0; without a settings file)
        std::array<ComposerTracks, numComposerTrackLanes> readComposerTracks() const;
        std::array<ComposerTracks, numComposerTrackLanes> composerTracksHere {};   // (0.112.0; without a settings file; empty names: the default)
        bool looseCopiesHere = true;
        int riffQualityHere = 1;
        int riffPadStyleHere = 0;
        juce::StringArray hiddenRiffsHere;
        juce::StringArray recentRiffsHere;   // (0.233.0) newest last
        bool sectionTonesHere = true;   // (0.205.0, without a settings file)
        int sectionToneBlocks = 0;
        std::array<ToneChoice, 4> toneChoicesHere {};   // (0.204.0; lead, clean, acoustic, without a settings file)
        std::array<ToneChoice, 4> readToneChoices() const;
        juce::String lastTone;
        juce::String lastPatch;
        juce::StringArray lastTones;
        std::array<float, 9> laneLevelsHere { -5.5f, 0.0f, 0.0f, -11.5f, -9.5f, 0.0f, 0.0f, 0.0f, 0.0f };   // (0.201.0; without a settings file)
        juce::StringArray grooveFavouritesHere;   // (0.178.0; without a settings file)
        std::array<TrackTypeLook, numTrackTypes> readTrackTypeLooks() const;
        void giveTypeLook (Track&, int index) const;   // a new track's colour and list colour   // (without a settings file: the tests)
        void collectPluginStates (bool reuseUnchanged = false);
        juce::MemoryBlock pluginState (juce::AudioProcessor&, bool reuseUnchanged);
        void pluginStateInto (juce::AudioProcessor&, bool reuseUnchanged, juce::MemoryBlock& into);   // (0.190.0)
        int reusedStates = 0;
        void backupIfDue();
        juce::String loggedDevice;   // the audio device's last line in the session log
        double progressBase = 0.0, progressSpan = 1.0;
        bool rendering = false;
        std::atomic<double> renderDone { 0.0 };   // written by the render's thread
        std::atomic<bool> renderCancelled { false };
        juce::File stemModelFolderForTests;
        mutable std::atomic<juce::uint32> voiceModelLookedAt { 0 };   // (0.330.0) when the voice model was last looked for
        mutable std::atomic<bool> voiceModelThere { false };
        juce::String progressWhat;
        std::optional<double> latencyOverride;

        struct ExportJob
        {
            juce::File file;
            std::unique_ptr<juce::AudioFormatWriter> writer;
            juce::int64 total = 0, maxTail = 0;   // samples: the range, and the most ring-out after it
            double previousRate = 0.0, previousPosition = 0.0;
            int previousBlockSize = 512;
            bool finished = false;
            bool mono = false;   // (0.78.0) written as one channel
            Artwork flacArtwork;   // (0.313.0) put into the FLAC file once it's finished
        };
        std::unique_ptr<ExportJob> exportJob;
        static bool writeBlock (ExportJob&, juce::AudioBuffer<float>&, int start, int length);
        std::unique_ptr<MediaDatabase> mediaBay;   // (0.21.0; made when first asked for)
        // (0.106.0) The composer's library grooves, kept until the library, the style or the tempo changes.
        struct KeptGrooves { const void* items = nullptr; size_t count = 0; int style = -1; int bpm = 0; GrooveList grooves; };
        mutable KeptGrooves keptGrooves;
        juce::File pr7dFolderOverride;
        // (0.108.0) The studio link: the copies' fingerprint last sent or read per track, when we last wrote each file,
        // and the PR7-D tracks paused while the composer is heard.
        juce::File linkFolderOverride;
        std::map<int, juce::String> pr7dSent;
        std::map<int, PartList> pr7dLooked;   // (0.190.0) each PR7-D track's parts as last fingerprinted
        std::map<int, juce::Time> pr7dWritten;
        std::vector<int> pr7dPaused;
        bool pr7dPlaysDrumsHere = true;
        int pr7dLinkTicks = 0;
        void linkForPr7d (int trackId, const LineIdea&, Part&) const;
        void sendPr7d (int trackId, const juce::MidiMessage&);
        void pausePr7dSongs (bool pause);
        mutable Pr7dLibrary keptPr7d;
        mutable std::shared_ptr<const PreparedPr7dGrooves> keptPr7dPrepared;   // (0.176.0: labelled once per read)
        mutable juce::Time keptPr7dIndexDate;
        mutable bool keptPr7dRead = false;
        mutable int pr7dGeneration = 0;
        // (0.112.1) PR7-D's index read on a thread of its own in the app (the owner's 100,000 grooves held the screen
        // over a second): the library kept until it's read, then swapped in by the timer and announced.
        struct Pr7dReading { juce::File folder; juce::Time date; Pr7dLibrary result; std::shared_ptr<const PreparedPr7dGrooves> prepared; std::atomic<bool> done { false }; std::thread thread; };
        mutable std::unique_ptr<Pr7dReading> pr7dReading;
        bool takePr7dReading() const;   // true when a finished read was swapped in
        struct KeptPr7dGrooves { juce::Time date; int style = -1; int bpm = 0; int bar = 0; size_t count = 0; DrumNotes notes = DrumNotes::asWritten; GrooveList grooves; };
        mutable std::vector<KeptPr7dGrooves> keptPr7dGrooves;   // (0.190.0: the last few tempos)
        std::shared_ptr<const AudioData> mediaPreviewSound;
        MediaPreviewTempo mediaPreviewTempo;
        std::map<juce::String, std::pair<juce::Time, double>> loopTempos;   // (by path: the file's date, the tempo)
        double mediaPreviewBeats = 0.0;
        bool mediaPreviewMidi = false;
        float mediaPreviewLevel = 0.7f;
        MediaPreviewOptions mediaPreviewOptions;
        bool mediaPreviewOptionsLoaded = false;
        // Several renders in a row (Render in Place's stretches, Freeze's
        // tracks): the plugins stay offline and the interface off between
        // them, switched back once at the end (0.9.9).
        bool inBatch = false;

        std::vector<Project> undoStates;
        mutable std::vector<HistoryStep> undoInfo;   // (0.83.0) one per undo state: its name, time, details
        void dropOldestStep();
        // (0.165.0) The tests' guard on shared parts: each recent undo step's parts as a plain copy, checked
        // against the step itself on every new step, undo and redo (a write through a kept Part& would show).
        void checkUndoSharing();
        void noteUndoParts();
        std::vector<std::vector<std::vector<Part>>> undoParts;
        std::vector<std::vector<std::vector<AutomationLane>>> undoLanes;   // (0.308.0: the lanes likewise, the master's last)
        int undoIndex = -1;
        int maxUndoHere = 100;               // (without a settings file)
        void clearHistory();
    };
}
