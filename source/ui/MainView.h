#pragma once

#include "ui/LinesPage.h"
#include "ui/ProgressionsPage.h"
#include "ui/KeyCheckPage.h"
#include "ui/BlueprintsPage.h"
#include "ui/ComposerPage.h"
#include "ui/BandRecordPage.h"
#include "ui/MediaBayPage.h"
#include "ui/MediaRack.h"
#include "ui/KeyCommands.h"
#include "ui/ProgressBox.h"
#include "engine/Updates.h"
#include <juce_audio_utils/juce_audio_utils.h>
#include <array>

#include "engine/Studio.h"
#include "ui/ArrangeView.h"
#include "ui/ChordPadsView.h"
#include "ui/KeyEditor.h"
#include "ui/Inspector.h"
#include "ui/StripEditor.h"
#include "ui/InfoLine.h"
#include "ui/ScaledHolder.h"
#include "ui/MixerView.h"
#include "ui/TrackList.h"
#include "ui/TransportBar.h"
#include "ui/Windows.h"

// The studio's window, top to bottom:
//
//   header       the PR7-S mark; NEW, OPEN, SAVE, SAVE AS, IMPORT, EXPORT; UNDO, REDO;
//                KEY EDITOR, MIXER; R and W (read and write automation for
//                all tracks, lit while any track's are on); PLUGINS and SETTINGS
//   transport    the pearl unit: keys, position, tempo, signature, meters
//   tools        the arrangement's editing tools (see ArrangeView)
//   middle       the track list | the arrangement, and below them, in the
//                lower zone, the key editor or the mixer (one at a time;
//                either can go into a window of its own instead)
//
// Keys (inspired by Cubase's workflow): Space play / stop, R (or * on the number pad) record,
// Home to the start, / cycle, C click, Delete the selected part, Ctrl+D
// duplicate it, Ctrl+Z / Ctrl+Shift+Z undo / redo, Ctrl+N / O / S new, open
// and save (Ctrl+Shift+S save as), Ctrl+E the key editor (Escape closes it),
// F3 the mixer in a window of its own, Alt+F3 (or MIXER) the mixer docked
// (as Cubase's F3 and Alt+F3 do), Alt+W writes automation for (Alt+R: Render in Place since 0.31.0; Read All has no default key)
// all tracks (the manual's keys). Delete removes the selected automation
// points if there are any (else the selected part); Esc while dragging
// points puts them back. H / G zoom in / out (a step, centred on the
// playhead), Shift+H / Shift+G taller or shorter rows, Shift+F the whole
// song, F Auto-Scroll on or off (or carry on, if suspended): in the
// arrangement, or in the key editor after a click in it (the manual's keys;
// each has its own Auto-Scroll, as in the manual). The arrangement's tools:
// 1 and 3 to 9 (the key editor's own 1, 5 and 8 after a click in it), F9 /
// F10 the previous / next; Alt+X splits at the playhead. With a range (RANGE,
// 2): Shift+X, Delete, Shift+Backspace, Ctrl+X / C, Ctrl+Shift+X, Ctrl+D,
// Ctrl+Shift+E, Esc; Ctrl+V / Ctrl+Shift+V paste a range's contents if that
// was copied last (else the key editor's notes).
// Scroll bars across and down the arrangement. Drag the line above the
// lower zone to make it taller or shorter (remembered for each of the two).
// After a click in the key editor its keys go to it (Delete removes notes,
// not the part); after a click elsewhere, to the arrangement. Ctrl+C / X / V
// and Shift+A go to the editor whenever it's open.
class MainView final : public juce::Component,
                       public juce::FileDragAndDropTarget,
                       public juce::DragAndDropTarget,
                       private juce::ChangeListener,
                       private juce::ScrollBar::Listener
{
public:
    explicit MainView (pr7s::Studio&);
    ~MainView() override;

    void paint (juce::Graphics&) override;
    void resized() override;
    // Keys (0.11.0): one given to a command in KEYS runs it; a default key
    // taken away does nothing; the rest are the studio's built-in keys (handleKey).
    bool keyPressed (const juce::KeyPress&) override;
    bool handleKey (const juce::KeyPress&);
    KeyCommands::Map& getKeyMap() noexcept { return keyMap; }
    void openKeyCommands();   // the Key Commands window (KEYS)
    // The Hub (0.12.0): the start window, HUB in the header. What it asks for
    // is done here, after the unsaved-changes question; it closes once a song is open.
    void openHub();
    // (0.85.3, the owner) The studio window's X: the song closes (after the unsaved-changes question)
    // and the Hub shows on its own; the Hub's X then quits. A song opened from the Hub brings the
    // studio back. `showHubAlone` is the same without closing the song (at start).
    void closeToHub();
    void showHubAlone();
    // CHECK FOR UPDATES (0.296.0): the Hub opened (if need be) on its updates page, asking GitHub now.
    void checkForUpdates();
    // UPDATE NOW's last step: the unpacked version checked, the studio's folder checked writable, the
    // unsaved-changes question, then a helper script started that swaps the files once we've quit,
    // and the studio quits (onQuit). Not writable (Program Files): said, and the files shown to copy by hand.
    void installUpdate (const juce::File& unpacked, const juce::String& version);
    // (0.323.0) RESTART TO FINISH: plug-in updates waiting for the studio to close handed to a helper that copies them
    // once we've quit and starts the studio again; then the studio quits (after the unsaved-changes question).
    void restartForUpdates();
    bool isAtHub() const noexcept { return atHub; }
    std::function<void()> onQuit;   // (Main: the program ends)
    // The Tempo Track Editor (0.13.0, Ctrl+T as the manual has it): opened, or closed if it's open.
    void toggleTempoEditor();
    // The Drum Map Setup (0.26.0): its window (the MIDI editor's MAP menu, the drum list's menu, the Inspector's DRUM MAP).
    void openDrumMapSetup();
    // The Automation panel (0.28.0, F6): its window.
    void toggleAutomationPanel();
    juce::DocumentWindow* getAutomationPanelWindow() noexcept { return automationWindow.get(); }
    // The Audio Alignment panel (0.33.0): opened from the part's and range's menus (and a command).
    void toggleAudioAlignment();
    void openTempoDetection (int partId);   // (0.45.0) the Tempo Detection panel
    void insertSignatureAtCursor();         // (0.45.0) the Insert Time Signature box at the cursor's bar
    juce::DocumentWindow* getTempoDetectionWindow() noexcept { return tempoDetectionWindow.get(); }
    // The Markers window (0.49.0, Ctrl+M): opened, or closed if open (`openOnly`: brought to the front).
    void toggleMarkersWindow (bool openOnly = false);
    // (0.83.0) The Edit History window (the manual's Edit > History; also a right-click on UNDO / REDO).
    void toggleEditHistory (bool openOnly = false);
    juce::DocumentWindow* getHistoryWindow() noexcept { return historyWindow.get(); }
    juce::DocumentWindow* getMarkersWindow() noexcept { return markersWindow.get(); }
    // The VariAudio editor (0.34.0) for an audio clip: one window, switched to the clip.
    void openVariAudio (int partId);
    juce::DocumentWindow* getVariAudioWindow() noexcept { return variAudioWindow.get(); }
    juce::DocumentWindow* getAudioAlignmentWindow() noexcept { return alignmentWindow.get(); }
    juce::DocumentWindow* getDrumMapWindow() noexcept { return drumMapWindow.get(); }
    // BASS & MELODY (0.18.0): ideas for these chord events (none: the cycle's, else all), in a window of its own.
    void openLineIdeas (std::vector<int> chordEvents = {}, bool buildSection = false);   // (0.57.0: with BUILD SECTION open)
    void openProgressions();
    void openBlueprints();   // (0.152.0) BLUEPRINTS: song layouts as presets
    // (0.306.0) FIND THE SECTIONS: the row replaced by a draft found from the drum MIDI and the riffs (asks first when
    // the row has blocks); ACCEPT asks whether the song's own tracks keep their notes when chords change (given: no box).
    void findSections();
    void acceptSections (std::optional<bool> keepOwnNotes = std::nullopt);
    BlueprintsWindow* getBlueprintsWindow() noexcept { return blueprintsWindow.get(); }
    void openKeyCheck();   // (0.84.0) KEY CHECK: notes and chords outside the key
    KeyCheckWindow* getKeyCheckWindow() noexcept { return keyCheckWindow.get(); }
    void openEq (int busId);
    void openStrip (int busId);   // (0.248.0) the CHANNEL STRIP window on a channel (one window)
    StripWindow* getStripWindow() noexcept { return stripWindow.get(); }   // (0.43.0) the EQ window on a channel (one window: moved to another channel)
    EqWindow* getEqWindow() noexcept { return eqWindow.get(); }   // the progression library (0.40.0): opened, or brought to the front
    ProgressionsWindow* getProgressionsWindow() noexcept { return progressionsWindow.get(); }
    void openComposer();   // (0.58.0) THE COMPOSER
    void openSectionInComposer (int index);   // (0.90.0) the SECTIONS row's block double-clicked: the composer on it
    void aimComposerAtArrangement();   // (0.263.0) ARCHITECT opened: on the block at the playhead (else the one chosen)
    void openBandRecord();   // (0.82.0) LEARN MY BAND
    BandRecordWindow* getBandRecordWindow() noexcept { return bandRecordWindow.get(); }
    ComposerWindow* getComposerWindow() noexcept { return composerWindow.get(); }
    // The MediaBay (0.21.0): its window (F5 opens and closes it), and a file from it into the
    // song: audio or MIDI on a new track at the playhead, a track preset as a new track, a song
    // opened (after the unsaved-changes question). Its drags land as files dragged from the system do.
    void toggleMediaBay();
    MediaBayWindow* getMediaBayWindow() noexcept { return mediaBayWindow.get(); }
    bool isMediaBayShown() const noexcept;   // (0.332.0: the window is kept while hidden)
    void useMedia (const juce::File&);
    void mediaDropped (const juce::StringArray& files, int x, int y);
    // The right zone (0.22.0): the Media rack at the right, the whole height (Ctrl+Alt+R, the
    // manual's Show/Hide Right Zone). Made the first time it's shown. Its drags: instruments a new
    // instrument track, effects a new FX channel, files as the MediaBay's (a track preset onto a
    // track of its kind is applied to it).
    void toggleRightZone();
    void setRightZoneShown (bool);
    // The info line (0.37.0): over the track list and the arrangement (settings `infoLineShown`,
    // on at first; command Window.InfoLine, its own right-click hides it).
    void toggleInfoLine();
    bool isInfoLineShown() const noexcept { return infoLineShown; }
    InfoLine& getInfoLine() noexcept { return infoLine; }
    bool isRightZoneShown() const noexcept { return rightZoneShown; }
    MediaRack* getMediaRack() noexcept { return mediaRack.get(); }
    class RightZoneEdge;
    void setRightZoneWidth (int);
    int getRightZoneWidth() const noexcept { return rightZoneWidth; }
    bool rackDropped (const juce::String& description, int x, int y);
    int trackUnder (int x, int y) const;   // the track under a point of the track list or the arrangement (0: none)
    bool isInterestedInDragSource (const SourceDetails&) override;
    void itemDragEnter (const SourceDetails&) override;
    void itemDragMove (const SourceDetails&) override;
    void itemDragExit (const SourceDetails&) override;
    void itemDropped (const SourceDetails&) override;
    juce::DocumentWindow* getTempoEditorWindow() noexcept { return tempoEditorWindow.get(); }
    juce::DocumentWindow* getHubWindow() noexcept { return hubWindow.get(); }
    void openSong (const juce::File&);
    // (0.71.0) The box listing what a song opened without, with REMOVE THEM / KEEP THEM.
    void reportMissing (const juce::String& problems);
    // (0.348.0, the owner asked) FIND THEM: a folder chosen, the missing recordings looked for in it and every
    // folder inside it (on a thread of its own; a box with CANCEL meanwhile), then what was found and what wasn't.
    void findMissingRecordings();
    void searchForMissing (const juce::File& folder);
    void showFoundRecordings (const pr7s::Studio::FoundRecordings&);
    bool isSearchingForMissing() const noexcept { return missingSearch != nullptr; }
    // (0.71.0, the owner's) The docked zone's height when not dragged: the master and this many tracks above it.
    static constexpr int defaultTracksShown = 5;
    int arrangeHeightForTracks (int count) const;
    void saveAsTemplate();
    void startNewSong();   // (0.78.2: NEW and CREATE EMPTY: the default template, if chosen)
    // Changes not saved: asks first (Save / Don't save / Cancel), then `then`.
    void whenSongCanGo (std::function<void()> then);
    juce::DocumentWindow* getKeyCommandsWindow() noexcept { return keysWindow.get(); }
    void mouseDown (const juce::MouseEvent&) override;   // also hears clicks in the arrangement, track list and editor

    // File actions (the window's close asks about unsaved changes through these).
    void newProject();
    void openProject();
    void saveProject (std::function<void (bool saved)> then = {});
    void saveProjectAs (std::function<void (bool saved)> then = {});
    void flashSaved();          // SAVE lit, reading SAVED, for a moment
    bool isSaveLit() const { return saveButton.getButtonText() == "SAVED"; }
    ProgressBox* getProgressBox() noexcept { return progressBox.get(); }
    // EXPORT: the mix to a WAV. Asks what (the export page), then where,
    // then writes it behind a progress bar (CANCEL stops it, leaving no file).
    void exportMix();
    void exportMidiFile();   // (0.51.0) the MIDI export's options, then where
    void chooseExportFolder (const pr7s::Studio::ExportBatch&);
    void writeExportBatch (const juce::File& folder, const pr7s::Studio::ExportBatch&);
    // RENDER IN PLACE: the sources (a part, a range, selected tracks) rendered
    // to audio; `ask`: the render page first (else as last time).
    void renderInPlaceNow (bool ask = false);   // (0.31.0) Alt+R: as last time, of the range, the selected parts or the selected tracks
    std::vector<pr7s::Studio::RenderSource> narrowedSources (std::vector<pr7s::Studio::RenderSource>) const;   // to the range, or the cycle
    juce::String renderWarning (const std::vector<pr7s::Studio::RenderSource>&) const;   // (0.52.1) a whole track rendered over the cycle only
    void renderInPlace (std::vector<pr7s::Studio::RenderSource>, bool ask);
    // (0.277.0) Separate Stems on an audio event: the page, then the separation behind the progress box.
    void openSeparateStems (int partId);
    std::vector<int> separateStemsNow (int partId, const pr7s::StemOptions&, juce::String& error);
    Windows::RenderPage* getRenderPage() noexcept { return renderPage.getComponent(); }
    Windows::ExportPage* getExportPage() noexcept { return exportPage.getComponent(); }

    // IMPORT: a standard MIDI file (as the manual's File > Import > MIDI
    // File): asks whether into a new song (if this one has anything in it),
    // then which file. A .mid file dropped on the window goes into this song
    // at the bar it's dropped on (bar 1 if not over the arrangement).
    void importMidiFile (bool newSong);   // IMPORT's MIDI items: the file chooser (several files)
    void importDawProjectFile();                  // IMPORT > DAWproject: the chooser (0.9.13)
    void importTracksFromProject();               // (0.271.0) IMPORT > Tracks from Project: the chooser, then the Import Options dialog
    void importDawProject (const juce::File&);    // as a new song (asks about unsaved changes); what didn't come, shown
    // IMPORT > Audio files: WAV, AIFF, FLAC, Ogg or MP3, as clips at the
    // playhead on the selected audio track (else a new one); dropped on the
    // arrangement, on the audio track under them (else a new one) at the bar.
    void importAudioFiles (bool oneTrack);
    void importAudio (const juce::Array<juce::File>&, int trackId, double atBeat, bool oneTrack, bool fromMediaBay = false);
    bool droppingFromMediaBay = false;   // (0.333.0) filesDropped called by mediaDropped: LINK TEMPO applies
    // Into this song: if the (first) file's tempo isn't the song's, asks whether
    // the song takes the file's tempo (0.9.14), then importMidiFilesNow.
    void importMidiFiles (const juce::Array<juce::File>&, bool newSong, double atBeat, int ontoTrackId = 0);
    void importMidiFilesNow (const juce::Array<juce::File>&, bool newSong, double atBeat, bool matchTempo, int ontoTrackId = 0);
    // The question itself (a box; tests answer it): `answer` 1 match, 2 keep, 0 cancel.
    std::function<void (const juce::File&, double fileBpm, std::function<void (int)> answer)> askMidiTempo;
    bool isInterestedInFileDrag (const juce::StringArray&) override;
    void fileDragEnter (const juce::StringArray&, int x, int y) override;
    void fileDragMove (const juce::StringArray&, int x, int y) override;
    void fileDragExit (const juce::StringArray&) override;
    // Where a dropped file lands (0.18.1): the track under (x, y) in this view's coordinates
    // (0: none) and the beat, snapped as the arrangement snaps (off: where it is).
    std::pair<int, double> dropPlace (int x, int y) const;
    void filesDropped (const juce::StringArray&, int x, int y) override;

    void openInstrumentWindow (int trackId);
    bool isInstrumentWindowOpen (int trackId) const { return instrumentWindows.count (trackId) > 0; }   // (tests)
    void openSettings();
    // SPAN ALL SCREENS (in SETTINGS): the window across every screen (Windows'
    // maximize fills only one); again, back where it was. The window opens
    // where it was left next time (Main.cpp keeps its place).
    void toggleSpanAllScreens();
    bool isSpanningAllScreens() const;
    void openPlugins();

    void openEffectWindow (int busId, int slot);

    // The lower zone's two: the key editor (for the arrangement's selected
    // part) and the mixer. Each is under the arrangement (DOCK) or in a
    // window of its own (WINDOW), remembered for next time, as is where the
    // window was. Only one is docked at a time: opening one docked puts away
    // the other if it's docked too.
    void openKeyEditor()                       { openZone (editorZone); }
    void closeKeyEditor()                      { closeZone (editorZone); }
    bool isKeyEditorOpen() const noexcept      { return editorZone.open; }
    void setKeyEditorInWindow (bool inWindow)  { setZoneInWindow (editorZone, inWindow); }
    bool isKeyEditorInWindow() const noexcept  { return editorZone.inWindow; }
    Windows::ZoneWindow* getKeyEditorWindow() noexcept { return editorZone.window.get(); }
    void openMixer()                           { openZone (mixerZone); }
    void closeMixer()                          { closeZone (mixerZone); }
    bool isMixerOpen() const noexcept          { return mixerZone.open; }
    void setMixerInWindow (bool inWindow)      { setZoneInWindow (mixerZone, inWindow); }
    bool isMixerInWindow() const noexcept      { return mixerZone.inWindow; }
    Windows::ZoneWindow* getMixerWindow() noexcept { return mixerZone.window.get(); }
    // The chord pads (0.14.0): the PADS key, or a command of your own.
    void toggleChordPads()                     { toggleZone (padsZone); }
    void toggleChordPadsPlace()                { toggleZonePlace (padsZone); }
    void openChordPads()                       { openZone (padsZone); }
    bool isChordPadsOpen() const noexcept      { return padsZone.open; }
    bool isChordPadsInWindow() const noexcept  { return padsZone.inWindow; }
    ChordPadsView& getChordPads() noexcept     { return chordPads; }
    // F3: the mixer in its own window (closed if it's there already);
    // Alt+F3 and MIXER: docked under the arrangement (likewise).
    void toggleMixerWindow();
    void toggleMixerDocked();
    // The Inspector (the header's INSPECTOR, Ctrl+Alt+L: the manual's Show/Hide Left Zone). Kept for next time.
    void toggleInspector();
    bool isInspectorShown() const noexcept { return inspectorShown; }
    Inspector& getInspector() noexcept { return inspector; }
    // The key editor's SIZE (100, 150 or 200%; kept for next time).
    void setKeyEditorSize (int percent);
    int getKeyEditorSize() const noexcept { return juce::roundToInt (keyEditorHolder.getScale() * 100.0f); }
    juce::Component& getKeyEditorFrame() noexcept { return keyEditorHolder; }   // what's docked or in the window (the editor scaled in it)

    // The line between the arrangement and the docked lower zone: drag it
    // up or down. Each of the two remembers its height (in the settings file).
    class ZoneDivider;
    ZoneDivider& getZoneDivider() noexcept { return *zoneDivider; }
    // The Inspector's width (0.9.2): drag its right edge; kept for next time.
    class InspectorEdge;
    void setInspectorWidth (int);
    int getInspectorWidth() const noexcept { return inspectorWidth; }
    static constexpr int minimumInspectorWidth = 180, maximumInspectorWidth = 560;
    void setDockedHeight (int);   // the docked one's (kept between its least and what leaves the arrangement room)
    static constexpr int dividerHeight = 7, minimumArrangeHeight = 170;

    // The arrangement's Auto-Scroll (F, or AUTO-SCROLL over the track list), remembered for next time.
    void setArrangeAutoScroll (bool);
    juce::TextButton& getAutoScrollButton() noexcept { return autoScrollKey; }   // (on the transport, by HOME)
    juce::ScrollBar& getArrangeScrollBarAcross() noexcept { return arrangeAcross; }
    juce::ScrollBar& getArrangeScrollBarDown() noexcept { return arrangeDown; }
    static constexpr int scrollBarSize = 12;

    // The window's title: the project's name, * when changed.
    std::function<void (const juce::String&)> onTitleChange;

    ArrangeView& getArrangeView() noexcept { return arrange; }
    Timeline& getTimeline() noexcept { return timeline; }
    TrackList& getTrackList() noexcept { return trackList; }
    TransportBar& getTransport() noexcept { return transport; }
    KeyEditor& getKeyEditor() noexcept { return keyEditor; }
    MixerView& getMixer() noexcept { return mixer; }
    // (0.70.0, the owner asked) Brings a track's row into view in the track list and arrangement (and its strip
    // in the mixer). A track chosen anywhere (the mixer, the track list, Up/Down, Top/Bottom) is shown in both.
    void revealTrack (int trackId);
    // (0.70.0, the manual's Navigate > Top / Bottom: the first / last shown track selected and shown. No default
    // keys: Home is the owner's Go to Start; set them in KEYS.)
    void selectTopTrack();
    void selectBottomTrack();
    // (0.329.0) Double / Half Speed: the MIDI editor's selected notes, else the arrangement's selected parts.
    bool changeSpeed (double factor);
    juce::TextButton& getSnapButton() noexcept { return snapButton; }
    juce::TextButton& getQuantizeButton() noexcept { return quantizeButton; }

    static constexpr int headerHeight = 52, transportHeight = 112, toolbarHeight = 32, trackListWidth = 300;
    // From this wide (spanning screens), the wide layout: the header's keys and the transport's position
    // screen in the middle, the tools on the transport (no row of their own).
    static constexpr int wideWidth = 2400;
    bool isWide() const noexcept { return getWidth() >= wideWidth; }
    ArrangeTools& getTools() noexcept { return tools; }

private:
    KeyCommands::Map keyMap;
    juce::TextButton keysButton { "KEYS" };
    int saveFlashes = 0;
    std::unique_ptr<ProgressBox> progressBox;   // a long job's progress (0.11.1)
    std::unique_ptr<juce::DocumentWindow> keysWindow, hubWindow, tempoEditorWindow, drumMapWindow, automationWindow, alignmentWindow, variAudioWindow, tempoDetectionWindow,
                                          markersWindow, historyWindow;
    std::unique_ptr<juce::MouseListener> historyOpener;   // (0.83.0) right-click on UNDO / REDO
    bool atHub = false;   // (0.85.3) the studio window hidden, the Hub alone
    void showStudioAgain();
public:
    bool historyRightClick = false;
private:
    int trackListScrollY = 0;          // (0.34.1) what the track list was last laid out for
    double trackListRowZoom = 1.0;
    std::unique_ptr<ProgressionsWindow> progressionsWindow;
    std::unique_ptr<KeyCheckWindow> keyCheckWindow;
    std::unique_ptr<BlueprintsWindow> blueprintsWindow;
    std::unique_ptr<ComposerWindow> composerWindow;
    std::unique_ptr<BandRecordWindow> bandRecordWindow;
    std::unique_ptr<EqWindow> eqWindow;
    std::unique_ptr<StripWindow> stripWindow;
    std::unique_ptr<MediaBayWindow> mediaBayWindow;
    std::unique_ptr<MediaRack> mediaRack;
    std::unique_ptr<RightZoneEdge> rightZoneEdge;
    bool rightZoneShown = false;
    int rightZoneWidth = MediaRack::defaultWidth;
    // The MIDI file being dragged in: read once when it enters (its length in beats, its tracks).
    struct DraggedMidi { juce::String path, name; double length = 0.0; int tracks = 0; std::vector<pr7s::Note> notes; };
    std::optional<DraggedMidi> draggedMidi;
    juce::TextButton hubButton { "HUB" };
    juce::TextButton padsButton { "PADS" };   // the chord pads (0.14.0), lit while open
    void registerCommands();
    void saveKeyCommands();
    void changeListenerCallback (juce::ChangeBroadcaster*) override;
    void scrollBarMoved (juce::ScrollBar*, double newRangeStart) override;
    void refreshHeader();
    void refreshScrollBars();

    struct Zone
    {
        juce::Component& content;
        juce::TextButton& button;           // its key in the header (lit while open)
        juce::String title, settingsKey;    // the window's title; settingsKey + "InWindow" and + "Window" in the settings file
        bool open = false, inWindow = false;
        std::unique_ptr<Windows::ZoneWindow> window;
        int dockedHeight = 0;   // dragged to (0: the default, a little over half); settingsKey + "Height"
    };
    Zone* dockedZone() noexcept;   // the one open under the arrangement, if any
    int heightFor (Zone&, int middleHeight) const;
    int minimumHeight (Zone&) const;
    void openZone (Zone&);
    void closeZone (Zone&);
    void setZoneInWindow (Zone&, bool);
    void placeZone (Zone&);
    void showQuantizeMenu();
    static juce::String quantizeName (double beats);
    void toggleZone (Zone&);        // F2 / F3: open or closed, where it was
    void toggleZonePlace (Zone&);   // Alt+F2 / Alt+F3: docked or full screen

    pr7s::Studio& studio;

    juce::uint64 seenChange = 0;   // (0.34.3) the studio's change version last acted on
    int shownSelection = -1;       // (0.70.0) the selected track last brought into view
    Timeline timeline;
    TransportBar transport;
    TrackList trackList;
    ArrangeView arrange;
    ArrangeTools tools { arrange };
    InfoLine infoLine { studio, arrange };
    bool infoLineShown = true;
    juce::TextButton autoScrollKey { "AUTO-SCROLL" }, autoScrollMenu;   // the arrangement's Auto-Scroll, on the transport
    void toggleArrangeAutoScroll();
    KeyEditor keyEditor;
    ScaledHolder keyEditorHolder { keyEditor };   // the editor at its SIZE (0.9.3: 200% unless changed)
    MixerView mixer;
    ChordPadsView chordPads;          // the chord pads zone (0.14.0)
    Inspector inspector;             // left of the track list (0.9.0)
    bool inspectorShown = true;
    bool keysToEditor = false;
    bool rangeCopiedLast = false;
    enum class Copied { none, range, notes, parts, chords };
    Copied copiedLast = Copied::none;   // what Ctrl+V pastes in the arrangement
    bool wasWide = false;            // the last layout's: turning wide opens the mixer, short, racks hidden   // Ctrl+V: a range's contents (in the arrangement), else notes (the key editor)
    juce::ScrollBar arrangeAcross { false }, arrangeDown { true };
    std::unique_ptr<ZoneDivider> zoneDivider;
    std::unique_ptr<InspectorEdge> inspectorEdge;
    int inspectorWidth = Inspector::width;

    juce::TextButton newButton { "NEW" }, openButton { "OPEN" }, saveButton { "SAVE" }, saveAsButton { "SAVE AS" }, importButton { "IMPORT" }, exportButton { "EXPORT" },
                     undoButton { "UNDO" }, redoButton { "REDO" }, editorButton { "KEY EDITOR" }, mixerButton { "MIXER" }, inspectorButton { "INSPECTOR" },
                     pluginsButton { "PLUGINS" }, settingsButton { "SETTINGS" }, readAllButton { "R" }, writeAllButton { "W" },
                     snapButton { "SNAP" }, quantizeButton { "1/16" };   // (0.9.10)
    // (0.73.0, the owner's) TAP and the all-tracks M / S in the header's row, after the quantize value.
    struct PopupKey final : juce::TextButton
    {
        using juce::TextButton::TextButton;
        bool popup = false;
        void clicked (const juce::ModifierKeys& mods) override { popup = mods.isPopupMenu(); }
    };
    PopupKey tapButton { "TAP" };
    juce::TextButton muteAllButton { "M" }, soloAllButton { "S" };
public:
    juce::TextButton& getTapButton() noexcept { return tapButton; }
    juce::TextButton& getMuteAllButton() noexcept { return muteAllButton; }
    juce::TextButton& getSoloAllButton() noexcept { return soloAllButton; }
private:
    // After the editor and the mixer: their windows go first.
    Zone editorZone { keyEditorHolder, editorButton, "MIDI Editor", "keyEditor", false, false, {} },
         mixerZone { mixer, mixerButton, "Mixer", "mixer", false, false, {} },
         padsZone { chordPads, padsButton, "Chord Pads", "chordPads", false, false, {} };
    std::array<Zone*, 3> zones() noexcept { return { &editorZone, &mixerZone, &padsZone }; }
    std::map<int, std::unique_ptr<Windows::Instrument>> instrumentWindows;
    std::map<juce::AudioProcessor*, std::unique_ptr<Windows::Instrument>> effectWindows;
    std::unique_ptr<Windows::Settings> settingsWindow;
    std::unique_ptr<Windows::Plugins> pluginsWindow;
    std::unique_ptr<juce::FileChooser> chooser;
    std::unique_ptr<paragon::updates::Job<pr7s::Studio::FoundFiles>> missingSearch;   // (0.348.0)
    juce::Component::SafePointer<juce::AlertWindow> missingSearchBox;
    juce::Component::SafePointer<Windows::ExportPage> exportPage;
    juce::Component::SafePointer<Windows::RenderPage> renderPage;
    void render (const std::vector<pr7s::Studio::RenderSource>&, const pr7s::Studio::RenderOptions&);
    void chooseExportFile (const pr7s::Studio::ExportOptions&);
    void writeExport (const juce::File&, const pr7s::Studio::ExportOptions&);
    juce::String lastTitle;
};

// The Inspector's right edge: drag it to make the Inspector wider or narrower.
class MainView::InspectorEdge final : public juce::Component,
                                     public juce::SettableTooltipClient
{
public:
    explicit InspectorEdge (MainView&);
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;

private:
    MainView& owner;
    int widthAtDown = 0;
};

// The right zone's left edge: drag it to make the Media rack wider or narrower.
class MainView::RightZoneEdge final : public juce::Component,
                                     public juce::SettableTooltipClient
{
public:
    explicit RightZoneEdge (MainView&);
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;

private:
    MainView& owner;
    int widthAtDown = 0;
};

// The line above the docked lower zone (a grip in the middle): drag it.
class MainView::ZoneDivider final : public juce::Component,
                                   public juce::SettableTooltipClient
{
public:
    explicit ZoneDivider (MainView&);
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;

private:
    MainView& owner;
    int heightAtDown = 0;
};
