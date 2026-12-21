#include "MainView.h"
#include "engine/Updates.h"
#include "engine/PluginUpdates.h"
#include "engine/SessionLog.h"
#include "ui/DrumMapPage.h"
#include "ui/AutomationPanel.h"
#include "ui/AudioAlignmentPanel.h"
#include "ui/TempoDetectionPanel.h"
#include "ui/MarkersPage.h"
#include "ui/ExportPages.h"
#include "ui/ScaledHolder.h"
#include "ui/VariAudioEditor.h"
#include "ui/StemsPage.h"
#include "ui/TrackActions.h"
#include "engine/MidiImport.h"
#include "ui/KeyCommandsPage.h"
#include "ui/Hub.h"
#include "ui/TempoEditor.h"
#include "ui/TrackImportPage.h"
#include "ui/KeyMovePage.h"
#include "ui/AudioImportPage.h"
#include "ui/ChordUi.h"

#include <thread>

#include "ui/AutomationKeys.h"
#include "ui/HistoryPage.h"
#include "ui/Logo.h"
#include "ui/ParagonLookAndFeel.h"
#include "ui/Pearl.h"

namespace
{
    juce::FontOptions font (float height, int style = juce::Font::bold) { return ParagonLookAndFeel::textFont (height, style); }
}

MainView::MainView (pr7s::Studio& studioToUse)
    : studio (studioToUse),
      transport (studioToUse),
      trackList (studioToUse, timeline),
      arrange (studioToUse, timeline),
      keyEditor (studioToUse, arrange),
      mixer (studioToUse),
      chordPads (studioToUse),
      inspector (studioToUse)
{
    askMidiTempo = [this] (const juce::File& file, double fileBpm, std::function<void (int)> answer)
    {
        const auto bpm = [] (double v) { return juce::String (v, std::abs (v - std::round (v)) < 0.005 ? 0 : 2) + " BPM"; };
        const auto songBpm = studio.getProject().bpm;
        juce::AlertWindow::showYesNoCancelBox (juce::MessageBoxIconType::QuestionIcon, "The MIDI file's tempo",
            file.getFileName() + " was written at " + bpm (fileBpm) + "; this song is at " + bpm (songBpm) + ".\n\n"
            "(If the file's tempo changes as it goes, matching puts its changes on the tempo track from where it goes in.)\n\n"
            "Match the song to the file: the song changes to " + bpm (fileBpm) + ", so the notes play at the speed they were written at "
            "(audio already in the song doesn't stretch with it). Keep the song's tempo: the notes go on the same beats, played at "
            + bpm (songBpm) + ".",
            "Match to " + bpm (fileBpm), "Keep " + bpm (songBpm), "Cancel", nullptr,
            juce::ModalCallbackFunction::create ([answer] (int result) { answer (result); }));
    };
    for (auto* button : { &newButton, &openButton, &saveButton, &saveAsButton, &importButton, &exportButton, &undoButton, &redoButton, &editorButton, &mixerButton,
                          &inspectorButton, &pluginsButton, &settingsButton })
    {
        button->setColour (juce::TextButton::buttonColourId, juce::Colour (0xff151217));
        button->setColour (juce::TextButton::textColourOffId, ParagonColours::text);
        button->setWantsKeyboardFocus (false);
        // (0.9.10: the editor's, mixer's and Inspector's keys are kept for their lit state but not shown: F1, F2, F3.)
        if (button == &editorButton || button == &mixerButton || button == &inspectorButton)
            addChildComponent (*button);
        else
            addAndMakeVisible (*button);
    }
    newButton.setTooltip ("A new song (Ctrl+N)");
    openButton.setTooltip ("Open a song (Ctrl+O)");
    saveButton.setTooltip ("Save the song (Ctrl+S)");
    saveAsButton.setTooltip ("Save the song under a new name (Ctrl+Shift+S)");
    exportButton.setTooltip ("Export: the mix or its channels (stems) as WAV files, or the MIDI tracks as a MIDI file");
    importButton.setTooltip ("Import a MIDI file (a track for each of its tracks), audio files (WAV, AIFF, FLAC, Ogg, MP3: clips at the playhead), "
                             "or a DAWproject (a song from Cubase or another studio). Or drop them on the arrangement, at a bar");
    importButton.onClick = [this]
    {
        // Every choice here (0.9.7): no question box afterwards. (A file chooser opened from
        // inside a question box's answer closed with it on Windows: "This song" did nothing.)
        juce::PopupMenu menu;
        menu.addItem (1, "MIDI files into this song...");
        menu.addItem (2, "MIDI files as a new song...");
        menu.addSeparator();
        menu.addItem (3, "Audio files, a track each... (WAV, AIFF, FLAC, Ogg, MP3)");
        menu.addItem (4, "Audio files, one after another on one track...");
        menu.addSeparator();
        menu.addItem (5, "DAWproject as a new song... (from Cubase: File > Export > DAWproject)");
        menu.addItem (8, "Tracks from Project... (tracks of another PR7-S song into this one)");
        menu.addSeparator();
        menu.addItem (6, "MediaBay... (F5: browse, hear and drag in your samples, loops, MIDI files and presets)");
        menu.addItem (7, "Media Rack (Ctrl+Alt+R: the MediaBay at the right of the arrangement)", true, rightZoneShown);
        menu.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&importButton), [safe = juce::Component::SafePointer<MainView> (this)] (int chosen)
        {
            if (safe == nullptr || chosen == 0)
                return;
            // After the menu has gone.
            juce::MessageManager::callAsync ([safe, chosen]
            {
                if (safe == nullptr)
                    return;
                if (chosen == 1 || chosen == 2)
                    safe->importMidiFile (chosen == 2);
                else if (chosen == 5)
                    safe->importDawProjectFile();
                else if (chosen == 8)
                    safe->importTracksFromProject();
                else if (chosen == 6)
                    safe->toggleMediaBay();
                else if (chosen == 7)
                    safe->toggleRightZone();
                else
                    safe->importAudioFiles (chosen == 4);
            });
        });
    };
    undoButton.setTooltip ("Undo (Ctrl+Z); right-click: the Edit History");
    redoButton.setTooltip ("Redo (Ctrl+Shift+Z); right-click: the Edit History");
    editorButton.setTooltip ("The MIDI editor: the selected part's notes (F2 or Ctrl+E; or double-click a part)");
    editorButton.setColour (juce::TextButton::textColourOnId, ParagonColours::accent);
    mixerButton.setTooltip ("The mixer (F3; Alt+F3: docked or full screen)");
    mixerButton.setColour (juce::TextButton::textColourOnId, ParagonColours::accent);
    pluginsButton.setTooltip ("Find your VST3 instruments and effects");
    settingsButton.setTooltip ("Audio interface, MIDI inputs and the finish");
    newButton.onClick = [this] { newProject(); };
    openButton.onClick = [this] { openProject(); };
    saveButton.onClick = [this] { saveProject(); };
    saveAsButton.onClick = [this] { saveProjectAs(); };
    exportButton.onClick = [this]
    {
        // (0.51.0) Audio Mixdown (the mix or channels) or a MIDI file.
        juce::PopupMenu menu;
        menu.addItem (1, "Audio Mixdown... (the mix, or its channels a file each)");
        menu.addItem (2, "MIDI File...");
        menu.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&exportButton),
                            [safe = juce::Component::SafePointer<MainView> (this)] (int chosen)
        {
            if (safe == nullptr)
                return;
            if (chosen == 1)
                safe->exportMix();
            else if (chosen == 2)
                safe->exportMidiFile();
        });
    };
    undoButton.onClick = [this] { if (! std::exchange (historyRightClick, false)) studio.undo(); };
    redoButton.onClick = [this] { if (! std::exchange (historyRightClick, false)) studio.redo(); };
    {
        // (0.83.0) A right-click on UNDO or REDO opens the Edit History.
        struct Opener final : juce::MouseListener
        {
            explicit Opener (MainView& v) : view (v) {}
            void mouseDown (const juce::MouseEvent& e) override
            {
                view.historyRightClick = e.mods.isPopupMenu();   // (the key's click that follows doesn't undo)
                if (view.historyRightClick)
                    view.toggleEditHistory (true);
            }
            MainView& view;
        };
        historyOpener = std::make_unique<Opener> (*this);
        undoButton.addMouseListener (historyOpener.get(), false);
        redoButton.addMouseListener (historyOpener.get(), false);
    }
    editorButton.onClick = [this] { isKeyEditorOpen() ? closeKeyEditor() : openKeyEditor(); };
    mixerButton.onClick = [this] { toggleMixerDocked(); };
    inspectorButton.setTooltip ("The Inspector: the selected track's settings, left of the track list (Ctrl+Alt+L)");
    inspectorButton.setColour (juce::TextButton::textColourOnId, ParagonColours::accent);
    inspectorButton.onClick = [this] { toggleInspector(); };
    if (auto* settings = studio.getSettings())
        inspectorShown = settings->getBoolValue ("inspectorShown", true);
    inspectorButton.setToggleState (inspectorShown, juce::dontSendNotification);
    addAndMakeVisible (inspector);
    inspector.setVisible (inspectorShown);
    if (auto* settings = studio.getSettings())
        inspectorWidth = juce::jlimit (minimumInspectorWidth, maximumInspectorWidth, settings->getIntValue ("inspectorWidth", Inspector::width));
    inspectorEdge = std::make_unique<InspectorEdge> (*this);
    addAndMakeVisible (*inspectorEdge);
    rightZoneEdge = std::make_unique<RightZoneEdge> (*this);
    addChildComponent (*rightZoneEdge);
    if (auto* settings = studio.getSettings())
    {
        rightZoneWidth = juce::jlimit (MediaRack::minimumWidth, MediaRack::maximumWidth, settings->getIntValue ("rightZoneWidth", MediaRack::defaultWidth));
        if (settings->getBoolValue ("rightZoneShown", false))
        {
            // (As last time; laid out with everything else.)
            rightZoneShown = true;
            mediaRack = std::make_unique<MediaRack> (studio);
            mediaRack->onUseFile = [this] (const juce::File& file) { useMedia (file); };
            addAndMakeVisible (*mediaRack);
        }
    }
    inspector.onTrackMenu = [this] (int trackId) { trackList.showInstrumentMenu (trackId); };
    inspector.onOpenInstrument = [this] (int trackId) { openInstrumentWindow (trackId); };
    keyEditor.onOpenInstrument = [this] (int trackId) { openInstrumentWindow (trackId); };   // (0.31.0: the editors' INSTRUMENT)
    inspector.onOpenEffect = [this] (int busId, int slot) { openEffectWindow (busId, slot); };
    inspector.onOpenEq = [this] (int busId) { openEq (busId); };
    inspector.onOpenStrip = [this] (int busId) { openStrip (busId); };   // (0.248.0)
    inspector.onFindPlugins = [this] { openPlugins(); };
    // RENDER (0.17.1): the whole track, Render in Place as last time (the track menu's "as last time").
    inspector.onRender = [this] (int trackId)
    {
        const auto* t = studio.getProject().findTrack (trackId);
        if (t == nullptr || t->isChannel() || t->parts.empty())
            return;
        auto end = 0.0;
        for (const auto& part : t->parts)
            end = juce::jmax (end, part.end());
        renderInPlace ({ { trackId, 0.0, end, true } }, false);
    };
    pluginsButton.onClick = [this] { openPlugins(); };
    keysButton.onClick = [this] { openKeyCommands(); };
    keysButton.setTooltip ("Key Commands: give any action or macro a key (a Stream Deck's Hotkey buttons press them)");
    hubButton.onClick = [this] { openHub(); };
    padsButton.onClick = [this] { toggleChordPads(); };
    padsButton.setTooltip ("The chord pads: chords to play with, their voicings and tensions; played by clicking or from your MIDI keyboard's C1 to B1");
    padsButton.setColour (juce::TextButton::textColourOnId, ParagonColours::accent);
    hubButton.setTooltip ("The Hub: your songs (recent, templates, the projects folder), a new one, the audio driver");
    addChildComponent (padsButton);   // (kept for its lit state, as the editor's and mixer's: F4 opens the pads)
    for (auto* key : { &keysButton, &hubButton })
    {
        key->setColour (juce::TextButton::buttonColourId, juce::Colour (0xff151217));
        key->setColour (juce::TextButton::textColourOffId, ParagonColours::text);
        key->setWantsKeyboardFocus (false);
        addAndMakeVisible (*key);
    }
    registerCommands();
    // A long job's progress (Render in Place, Freeze): the box over the studio while it lasts.
    // Holding Alt changes a linked channel on its own; Shift+Alt is Q-Link for the moment (0.17.0, the manual's).
    studio.isSuspendHeld = [] { const auto m = juce::ModifierKeys::currentModifiers; return m.isAltDown() && ! m.isShiftDown(); };
    studio.isQLinkHeld = [] { const auto m = juce::ModifierKeys::currentModifiers; return m.isAltDown() && m.isShiftDown(); };
    studio.onProgress = [this] (double progress, const juce::String& what)
    {
        if (progress < 0.0)
        {
            progressBox = nullptr;
            return;
        }
        if (progressBox == nullptr)
            progressBox = std::make_unique<ProgressBox>();
        progressBox->set (progress, what, this);
    };
    // Renders (Render in Place, Freeze) on a thread of their own while this
    // one carries on (0.12.1: an instrument rendering offline can wait for
    // its loading threads, which can wait for this thread; rendered here, the
    // studio never came back). The progress box takes the clicks and keys
    // meanwhile, so nothing changes the song mid-render. (Only in the app:
    // the tests render where they are.)
    if (juce::JUCEApplicationBase::getInstance() != nullptr)
        studio.setAsyncWarp (true);   // (0.308.0: warped clips stretched on a thread of their own while playing)
    if (juce::JUCEApplicationBase::getInstance() != nullptr)
        studio.renderRunner = [this] (std::function<bool()> work)
        {
            std::atomic<bool> done { false };
            auto result = false;
            std::thread worker ([&] { result = work(); done = true; });
            if (progressBox != nullptr && ! progressBox->isCurrentlyModal())
                progressBox->enterModalState (false);
            if (progressBox != nullptr)
                progressBox->setOnCancel ([this] { studio.cancelRender(); });
            while (! done.load())
            {
                juce::MessageManager::getInstance()->runDispatchLoopUntil (30);
                studio.reportRenderProgress();
            }
            worker.join();
            return result;
        };
    settingsButton.onClick = [this] { openSettings(); };
    // Read and write automation for all tracks (the manual's toolbar buttons).
    for (auto* key : { &readAllButton, &writeAllButton })
    {
        key->getProperties().set (ParagonLookAndFeel::pedalButtonProperty, true);
        key->setWantsKeyboardFocus (false);
        addAndMakeVisible (*key);
    }
    readAllButton.getProperties().set (ParagonLookAndFeel::litColourProperty, (juce::int64) AutomationKeys::readColour.getARGB());
    writeAllButton.getProperties().set (ParagonLookAndFeel::litColourProperty, (juce::int64) AutomationKeys::writeColour.getARGB());
    readAllButton.setTooltip ("Read automation for all tracks on or off (no key by default: Alt+R renders in place; give it one in KEYS): lit while any track's R is on. F6: the Automation panel (modes, Trim, Fill, Suspend)");
    writeAllButton.setTooltip ("Write automation for all tracks on or off (Alt+W): lit while any track's W is on");
    // Snap on/off and the quantize value (0.9.10: the manual's Snap and Quantize Presets on the toolbar).
    for (auto* key : { &snapButton, &quantizeButton })
    {
        key->getProperties().set (ParagonLookAndFeel::pedalButtonProperty, true);
        key->setWantsKeyboardFocus (false);
        addAndMakeVisible (*key);
    }
    quantizeButton.getProperties().set (ParagonLookAndFeel::menuArrowProperty, true);
    snapButton.setTooltip ("Snap (J): parts, ranges, notes' positions and the playhead snap to the quantize value (lit: on)");
    quantizeButton.setTooltip ("The quantize value: what Snap snaps to (1/1 to 1/64)");
    snapButton.onClick = [this] { studio.setSnap (! studio.getProject().snapOn); };
    quantizeButton.onClick = [this] { showQuantizeMenu(); };
    // (0.73.0) TAP, and the all-tracks M / S (from the track list's header), after the quantize value.
    for (auto* key : std::initializer_list<juce::TextButton*> { &tapButton, &muteAllButton, &soloAllButton })
    {
        key->getProperties().set (ParagonLookAndFeel::pedalButtonProperty, true);
        key->setWantsKeyboardFocus (false);
        addAndMakeVisible (*key);
    }
    tapButton.setTooltip ("TAP: tap the beat (or Shift+Space) to set the tempo; the TEMPO screen shows the tapped tempo. "
                          "Right-click: where it goes (the Tap Tempo Mode)");
    tapButton.onClick = [this]
    {
        if (std::exchange (tapButton.popup, false))
            transport.showTapModes (&tapButton);
        else
            transport.tap();
    };
    muteAllButton.setTooltip ("Deactivate All Mute States: lit while any track is muted; click to unmute them all");
    soloAllButton.setTooltip ("Deactivate All Solo States: lit while any track is soloed; click to turn every solo off");
    muteAllButton.onClick = [this] { studio.deactivateAllMute(); };
    soloAllButton.onClick = [this] { studio.deactivateAllSolo(); };
    readAllButton.onClick = [this] { studio.setAutomationReadAll (! studio.anyAutomationRead()); };
    writeAllButton.onClick = [this] { studio.setAutomationWriteAll (! studio.anyAutomationWrite()); };

    addAndMakeVisible (transport);
    addAndMakeVisible (trackList);
    addAndMakeVisible (arrange);
    addAndMakeVisible (infoLine);
    infoLine.onHide = [this] { toggleInfoLine(); };
    if (auto* settings = studio.getSettings())
        infoLineShown = settings->getBoolValue ("infoLineShown", true);
    addAndMakeVisible (tools);
    arrange.onToolChange = [this] { tools.refresh(); };
    addChildComponent (keyEditorHolder);
    addChildComponent (mixer);
    keyEditor.onSizeChange = [this] (int percent) { setKeyEditorSize (percent); };
    {
        // (Only the frame here: the window isn't laid out yet.)
        const auto size = studio.getSettings() != nullptr ? studio.getSettings()->getIntValue ("keyEditorSize", 200) : 200;
        const auto percent = size <= 100 ? 100 : size <= 150 ? 150 : 200;
        keyEditorHolder.setScale ((float) percent / 100.0f);
        keyEditor.setSizeShown (percent);
    }
    keyEditor.onClose = [this] { closeKeyEditor(); };
    keyEditor.onDrumMapSetup = [this] { openDrumMapSetup(); };
    inspector.onDrumMapSetup = [this] { openDrumMapSetup(); };
    mixer.onClose = [this] { closeMixer(); };
    chordPads.onClose = [this] { closeZone (padsZone); };
    chordPads.onWindowToggle = [safe = juce::Component::SafePointer<MainView> (this)]
    {
        juce::MessageManager::callAsync ([safe] { if (safe != nullptr) safe->setZoneInWindow (safe->padsZone, ! safe->padsZone.inWindow); });
    };
    // Not straight away: the click that asked is still going on in the window.
    keyEditor.onWindowToggle = [safe = juce::Component::SafePointer<MainView> (this)]
    {
        juce::MessageManager::callAsync ([safe] { if (safe != nullptr) safe->setKeyEditorInWindow (! safe->isKeyEditorInWindow()); });
    };
    mixer.onWindowToggle = [safe = juce::Component::SafePointer<MainView> (this)]
    {
        juce::MessageManager::callAsync ([safe] { if (safe != nullptr) safe->setMixerInWindow (! safe->isMixerInWindow()); });
    };
    mixer.onOpenEffect = [this] (int busId, int slot) { openEffectWindow (busId, slot); };
    mixer.onOpenEq = [this] (int busId) { openEq (busId); };
    mixer.onOpenStrip = [this] (int busId) { openStrip (busId); };   // (0.248.0)
    mixer.onFindPlugins = [this] { openPlugins(); };
    if (auto* settings = studio.getSettings())
    {
        editorZone.inWindow = settings->getBoolValue ("keyEditorInWindow", false);
        mixerZone.inWindow = settings->getBoolValue ("mixerInWindow", false);
        editorZone.dockedHeight = settings->getIntValue ("keyEditorHeight", 0);
        mixerZone.dockedHeight = settings->getIntValue ("mixerHeight", 0);
        padsZone.inWindow = settings->getBoolValue ("chordPadsInWindow", false);
        padsZone.dockedHeight = settings->getIntValue ("chordPadsHeight", 0);
        // (0.71.0, the owner's) Once: every zone back to the new default (five tracks above it).
        if (! settings->getBoolValue ("dockHeights071", false))
        {
            settings->setValue ("dockHeights071", true);
            for (auto* zone : { &editorZone, &mixerZone, &padsZone })
            {
                zone->dockedHeight = 0;
                settings->removeValue (zone->settingsKey + "Height");
            }
        }
    }
    // Each view's Auto-Scroll and its settings, kept for next time.
    timeline.autoScroll.load (studio.getSettings(), "arrange");
    keyEditor.getAutoScrollSettings().load (studio.getSettings(), "keyEditor");
    keyEditor.autoScrollChanged();
    keyEditor.onAutoScrollChange = [this] { keyEditor.getAutoScrollSettings().save (studio.getSettings(), "keyEditor"); };
    timeline.onAutoScrollChange = [this]
    {
        timeline.autoScroll.refreshKey (autoScrollKey);
        timeline.autoScroll.save (studio.getSettings(), "arrange");
    };
    // AUTO-SCROLL and its settings arrow: on the transport, by HOME (the owner's choice).
    autoScrollKey.getProperties().set (ParagonLookAndFeel::pedalButtonProperty, true);
    autoScrollKey.setWantsKeyboardFocus (false);
    autoScrollKey.onClick = [this] { toggleArrangeAutoScroll(); };
    autoScrollMenu.getProperties().set (ParagonLookAndFeel::pedalButtonProperty, true);
    autoScrollMenu.getProperties().set (ParagonLookAndFeel::menuArrowProperty, true);
    autoScrollMenu.setWantsKeyboardFocus (false);
    autoScrollMenu.setTooltip ("Auto-Scroll's settings: Page Scroll or Stationary Cursor; Suspend Auto-Scroll when Editing");
    autoScrollMenu.onClick = [this] { timeline.autoScroll.showMenu (autoScrollMenu, [this] { timeline.onAutoScrollChange(); }); };
    addAndMakeVisible (autoScrollKey);
    addAndMakeVisible (autoScrollMenu);
    timeline.autoScroll.refreshKey (autoScrollKey);
    zoneDivider = std::make_unique<ZoneDivider> (*this);
    addChildComponent (*zoneDivider);
    mixer.onMinimumHeightChange = [this] { resized(); };   // (after the divider: resized() places it)
    for (auto* bar : { &arrangeAcross, &arrangeDown })
    {
        bar->setAutoHide (false);
        bar->setWantsKeyboardFocus (false);
        bar->addListener (this);
        addAndMakeVisible (*bar);
    }
    keyEditor.setInWindow (editorZone.inWindow);
    mixer.setInWindow (mixerZone.inWindow);
    chordPads.setInWindow (padsZone.inWindow);
    arrange.onEditNotes = [this] { openKeyEditor(); };
    arrange.onPartsCopied = [this] { copiedLast = Copied::parts; rangeCopiedLast = false; };
    arrange.onRenderInPlace = [this] (std::vector<pr7s::Studio::RenderSource> sources, bool ask) { renderInPlace (std::move (sources), ask); };
    trackList.onRenderInPlace = [this] (std::vector<pr7s::Studio::RenderSource> sources, bool ask) { renderInPlace (std::move (sources), ask); };
    trackList.onLineIdeas = [this] (std::vector<int> events) { openLineIdeas (std::move (events)); };
    arrange.onLineIdeas = [this] (std::vector<int> events) { openLineIdeas (std::move (events)); };
    chordPads.onLineIdeas = [this] (std::vector<int> events) { openLineIdeas (std::move (events)); };
    arrange.onBuildSection = [this] (std::vector<int> events) { openLineIdeas (std::move (events), true); };
    chordPads.onBuildSection = [this] { openLineIdeas ({}, true); };
    chordPads.onProgressions = [this] { openProgressions(); };
    chordPads.onComposer = [this] { openComposer(); };
    arrange.onProgressions = [this] { openProgressions(); };
    // Told of clicks in the work areas, to know where the keys go.
    arrange.addMouseListener (this, true);
    trackList.addMouseListener (this, true);
    keyEditor.addMouseListener (this, true);

    trackList.onOpenInstrument = [this] (int trackId) { openInstrumentWindow (trackId); };
    trackList.onFindPlugins = [this] { openPlugins(); };
    trackList.onTempoMenu = [this] { arrange.showTempoMenu(); };
    arrange.onOpenTempoEditor = [this] { if (tempoEditorWindow == nullptr) toggleTempoEditor(); else tempoEditorWindow->toFront (true); };
    transport.onOpenTempoEditor = arrange.onOpenTempoEditor;
    arrange.onEditAudio = [this] (int partId) { openVariAudio (partId); };
    arrange.onHarmonyVoices = [this] (int partId)
    {
        HarmonyVoicesPage::show (studio, partId, arrange, [safe = juce::Component::SafePointer<MainView> (this)] (int firstPart, juce::String error)
        {
            if (error.isNotEmpty())
                juce::AlertWindow::showMessageBoxAsync (juce::MessageBoxIconType::InfoIcon, "Generate Harmony Voices", error);
            else if (safe != nullptr && firstPart > 0)
                safe->openVariAudio (firstPart);
        });
    };
    arrange.onSeparateStems = [this] (int partId) { openSeparateStems (partId); };
    arrange.onAudioToMidi = [this] (int partId, int kind)
    {
        studio.setProgressStage (0.0, 1.0, kind == 3 ? "Reading the drums" : kind == 2 ? "Reading the notes (several at once)" : "ORACLE: finding the notes");
        juce::String error;
        const auto made = kind == 3 ? studio.drumsToMidi (partId, error)
                        : kind == 2 ? studio.polyphonicToMidi (partId, false, error)
                                    : studio.audioToMidi (partId, kind == 1 ? pr7s::Studio::NoteRange::bass : pr7s::Studio::NoteRange::voice, error);
        studio.endProgress();
        if (made == 0)
            juce::AlertWindow::showMessageBoxAsync (juce::MessageBoxIconType::InfoIcon, "Notes to MIDI", "Not made: " + error);
    };
    arrange.onOpenAudioAlignment = [this] { if (alignmentWindow == nullptr) toggleAudioAlignment(); else alignmentWindow->toFront (true); };
    // (0.45.0) Signatures, tap tempo, tempo detection.
    arrange.onTempoDetection = [this] (int partId) { openTempoDetection (partId); };
    arrange.onKeyCheck = [this] { openKeyCheck(); };
    arrange.onBlueprints = [this] { openBlueprints(); };
    arrange.onOpenMarkers = [this] { toggleMarkersWindow (true); };
    trackList.onMarkerMenu = [this] { arrange.showMarkerMenu (-1); };
    // (0.90.0) The SECTIONS row: a block double-clicked opens the composer on it.
    trackList.onSectionsMenu = [this] { arrange.showSectionMenu (-1); };
    trackList.onBlueprints = [this] { openBlueprints(); };
    // (0.338.0, the owner) The whole song to another key: what moves confirmed first, the audio too.
    trackList.onMoveSongKey = [this] (const pr7s::Key& key)
    {
        KeyMovePage::show (*this, studio, key, [this] (const pr7s::Studio::KeyMovePlan& plan, juce::String& error)
        {
            studio.setProgressStage (0.0, 1.0, "Moving the song to " + ChordUi::spokenKey (plan.to));
            const auto moved = studio.moveSongToKey (plan, error);
            studio.endProgress();
            return moved;
        });
    };
    trackList.onFindSections = [this] { findSections(); };
    trackList.onAcceptSections = [this] { acceptSections(); };
    arrange.onFindSections = [this] { findSections(); };
    arrange.onAcceptSections = [this] { acceptSections(); };
    trackList.onAddSection = [this] { arrange.showAddSectionMenu (-1); };
    arrange.onOpenSection = [this] (int index) { openSectionInComposer (index); };
    trackList.onMarkerZoom = [this] (int index)
    {
        const auto& markers = studio.getMarkerTrack().markers;
        if (juce::isPositiveAndBelow (index, (int) markers.size()))
            arrange.zoomTo (markers[(size_t) index].start, markers[(size_t) index].end);
    };
    trackList.onSignatureMenu = [this] { arrange.showSignatureMenu(); };
    trackList.onInsertSignature = [this] { insertSignatureAtCursor(); };
    transport.onInsertSignature = [this] { insertSignatureAtCursor(); };
    transport.getSelectionStart = [this]() -> std::optional<double>
    {
        if (const auto range = arrange.getRange())
            return range->start;
        std::optional<double> first;
        for (const auto id : arrange.getSelectedParts())
            if (const auto where = studio.findPart (id))
                if (const auto* track = studio.getProject().findTrack (where->first))
                {
                    const auto start = track->parts[(size_t) where->second].start;
                    first = first ? juce::jmin (*first, start) : start;
                }
        return first;
    };
    trackList.onOpenEffect = [this] (int busId, int slot) { openEffectWindow (busId, slot); };
    timeline.onScrollOrZoom = [this]
    {
        // (0.34.1) The track list follows only the vertical: a sideways scroll (Stationary Cursor
        // moves the view every frame while playing) left it laid out and drawn again 30 times a second.
        if (timeline.scrollY != trackListScrollY || ! juce::approximatelyEqual (timeline.rowZoom, trackListRowZoom))
        {
            trackListScrollY = timeline.scrollY;
            trackListRowZoom = timeline.rowZoom;
            trackList.resized();
            trackList.repaint();
        }
        arrange.repaint();
        refreshScrollBars();
    };

    // An instrument's window closes before the instrument goes.
    studio.onInstrumentGoing = [this] (int trackId)
    {
        if (trackId == 0)
            instrumentWindows.clear();
        else
            instrumentWindows.erase (trackId);
    };
    // And an effect's before the effect (nullptr: all of them).
    studio.onEffectGoing = [this] (juce::AudioProcessor* effect)
    {
        if (effect == nullptr)
            effectWindows.clear();
        else
            effectWindows.erase (effect);
    };

    studio.addChangeListener (this);
    Finish::changes().addChangeListener (this);
    setWantsKeyboardFocus (true);
    refreshHeader();
}

MainView::~MainView()
{
    undoButton.removeMouseListener (historyOpener.get());
    redoButton.removeMouseListener (historyOpener.get());
    studio.renderRunner = nullptr;
    studio.setAsyncWarp (false);
    studio.onProgress = nullptr;
    studio.isSuspendHeld = nullptr;
    studio.isQLinkHeld = nullptr;
    arrangeAcross.removeListener (this);
    arrangeDown.removeListener (this);
    mixer.onMinimumHeightChange = nullptr;
    timeline.onAutoScrollChange = nullptr;
    keyEditor.onAutoScrollChange = nullptr;
    editorZone.window.reset();
    mixerZone.window.reset();
    padsZone.window.reset();
    studio.setPadsActive (false);
    studio.onEffectGoing = nullptr;
    effectWindows.clear();
    arrange.removeMouseListener (this);
    trackList.removeMouseListener (this);
    keyEditor.removeMouseListener (this);
    studio.onInstrumentGoing = nullptr;
    instrumentWindows.clear();
    Finish::changes().removeChangeListener (this);
    studio.removeChangeListener (this);
}

void MainView::changeListenerCallback (juce::ChangeBroadcaster* source)
{
    if (source == &Finish::changes())
    {
        resized();
        repaint();
        return;
    }
    if (studio.getChangeVersion() == seenChange)
        return;   // (0.34.3: only the mix moved)
    seenChange = studio.getChangeVersion();
    refreshHeader();
    refreshScrollBars();
    // (0.70.0) A newly selected track shown in the track list and the mixer, wherever it was chosen.
    if (const auto selected = studio.getSelectedTrack(); selected != shownSelection)
    {
        shownSelection = selected;
        if (selected != 0 && ! studio.isMasterSelected())
            revealTrack (selected);
    }
}

void MainView::revealTrack (int trackId)
{
    const auto lanes = juce::jmax (0, arrange.getHeight() - Timeline::rulerHeight);
    for (const auto& row : timeline.layout (studio))
        if (row.kind == Timeline::Row::Kind::track && row.busId == trackId)
        {
            auto y = timeline.scrollY;
            if (row.top < y)
                y = row.top;
            else if (lanes > 0 && row.top + row.height > y + lanes)
                y = row.top + row.height - lanes;
            if (y != timeline.scrollY)
            {
                timeline.scrollY = juce::jmax (0, y);
                if (timeline.onScrollOrZoom)
                    timeline.onScrollOrZoom();
                refreshScrollBars();
            }
            break;
        }
    mixer.revealStrip (trackId);
}

void MainView::selectTopTrack()
{
    const auto shown = studio.getShownTracks();
    if (! shown.empty())
        studio.selectTrack (shown.front());
}

bool MainView::changeSpeed (double factor)
{
    if (isKeyEditorOpen() && ! keyEditor.getSelectedNotes().empty())
        return keyEditor.changeSpeed (factor);
    if (const auto parts = arrange.getSelectedParts(); ! parts.empty())
        return studio.changePartSpeed (parts, factor, false);
    return isKeyEditorOpen() && keyEditor.changeSpeed (factor);
}

void MainView::selectBottomTrack()
{
    const auto shown = studio.getShownTracks();
    if (! shown.empty())
        studio.selectTrack (shown.back());
}

void MainView::refreshScrollBars()
{
    // Across: from the song's start to past its end (or to what's in view); down: the rows and the room under them.
    const auto visibleBeats = (double) arrange.getWidth() / timeline.pixelsPerBeat;
    // (0.77.3) Always half a screen past what's in view: the handle always shows.
    arrangeAcross.setRangeLimits (0.0, juce::jmax (Timeline::scrollLength (studio), timeline.firstBeat + visibleBeats) + visibleBeats * 0.5, juce::dontSendNotification);
    arrangeAcross.setCurrentRange (timeline.firstBeat, visibleBeats, juce::dontSendNotification);
    const auto lanes = (double) juce::jmax (0, arrange.getHeight() - Timeline::rulerHeight);
    arrangeDown.setRangeLimits (0.0, juce::jmax (lanes, (double) (timeline.contentHeight (studio) + Timeline::bottomRoom)), juce::dontSendNotification);
    arrangeDown.setCurrentRange (timeline.scrollY, lanes, juce::dontSendNotification);
}

void MainView::scrollBarMoved (juce::ScrollBar* bar, double newRangeStart)
{
    if (bar == &arrangeAcross)
        timeline.firstBeat = juce::jmax (0.0, newRangeStart);
    else
        timeline.scrollY = juce::jmax (0, juce::roundToInt (newRangeStart));
    if (timeline.onScrollOrZoom)
        timeline.onScrollOrZoom();
}

void MainView::toggleArrangeAutoScroll()
{
    timeline.autoScroll.toggle();
    timeline.onAutoScrollChange();
}

void MainView::setArrangeAutoScroll (bool on)
{
    timeline.autoScroll.on = on;
    timeline.autoScroll.suspended = false;
    timeline.onAutoScrollChange();
}

void MainView::refreshHeader()
{
    if (editorZone.window != nullptr)
    {
        const auto* part = keyEditor.getPart();
        editorZone.window->setName ("MIDI Editor: " + (part != nullptr && part->name.isNotEmpty() ? part->name : juce::String ("no part")));
    }
    undoButton.setEnabled (studio.canUndo());
    redoButton.setEnabled (studio.canRedo());
    readAllButton.setToggleState (studio.anyAutomationRead(), juce::dontSendNotification);
    writeAllButton.setToggleState (studio.anyAutomationWrite(), juce::dontSendNotification);
    snapButton.setToggleState (studio.getProject().snapOn, juce::dontSendNotification);
    muteAllButton.setToggleState (studio.anyMute(), juce::dontSendNotification);
    soloAllButton.setToggleState (studio.anySolo(), juce::dontSendNotification);
    quantizeButton.setButtonText (quantizeName (studio.getProject().quantizeBeats));
    const auto file = studio.getFile();
    const auto title = "Paragon PR7-S - " + (file == juce::File() ? juce::String ("Untitled") : file.getFileNameWithoutExtension())
                     + (studio.isModified() ? " *" : "");
    if (title != lastTitle)
    {
        lastTitle = title;
        if (onTitleChange)
            onTitleChange (title);
    }
}

void MainView::paint (juce::Graphics& g)
{
    g.fillAll (ParagonColours::background);

    // The header: the emblem, PARAGON and the PR7-S mark. (0.191.0: only when the redraw reaches them: the
    // whole window's children repainting through here drew the mark's paths each time.)
    auto header = getLocalBounds().removeFromTop (headerHeight).toFloat();
    if (g.getClipBounds().getY() < headerHeight)
    {
    const juce::Rectangle<float> emblem { 16.0f, 12.0f, 30.0f, 28.0f };
    juce::Path triangle;
    triangle.addTriangle (emblem.getTopLeft(), emblem.getTopRight(), { emblem.getCentreX(), emblem.getBottom() });
    g.setColour (ParagonColours::glow.withAlpha (0.3f));
    g.strokePath (triangle, juce::PathStrokeType (4.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    g.setColour (ParagonColours::glow);
    g.strokePath (triangle, juce::PathStrokeType (1.8f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    g.setColour (ParagonColours::text);
    g.setFont (font (18.0f, juce::Font::plain));
    g.drawText ("PARAGON", juce::Rectangle<float> (56.0f, 0.0f, 110.0f, header.getHeight()), juce::Justification::centredLeft, false);
    Logo::drawMark (g, juce::Rectangle<float> (150.0f, 18.0f, 110.0f, 16.0f), juce::Justification::centredLeft,
                    { ParagonColours::glow, ParagonColours::glow, {}, {}, 1.0f, true });
    g.setColour (ParagonColours::panelEdge);
    g.fillRect (header.withY (header.getBottom() - 1.0f).withHeight (1.0f));
    }

    // The work area's frame.
    const auto middle = getLocalBounds().withTrimmedTop (headerHeight + transportHeight + (isWide() ? 0 : toolbarHeight)).toFloat().reduced (6.0f, 2.0f);
    g.setColour (ParagonColours::panelEdge);
    g.drawRect (middle, 1.0f);
}

void MainView::resized()
{
    // Turning wide (spanning screens, at start-up or by SPAN ALL SCREENS): the
    // mixer docked under the arrangement, its racks hidden, as short as it
    // goes (the owner's choice). Only as it turns wide: what's changed after stays.
    if (isWide() && ! wasWide)
    {
        wasWide = true;
        mixer.setRackShown (false);
        mixerZone.dockedHeight = 0;   // (0.71.0: the default, five tracks above it; was its least)
        if (mixerZone.inWindow)
            setMixerInWindow (false);
        if (! isMixerOpen())
            openMixer();   // (lays out again)
        return resized();
    }
    wasWide = isWide();

    auto area = getLocalBounds();
    auto header = area.removeFromTop (headerHeight).reduced (8, 10);
    header.removeFromLeft (280);
    for (auto* button : { &newButton, &openButton, &saveButton, &saveAsButton, &importButton, &exportButton })
    {
        button->setBounds (header.removeFromLeft (button == &saveAsButton ? 84 : button == &exportButton || button == &importButton ? 76 : 66));
        header.removeFromLeft (6);
    }
    header.removeFromLeft (18);
    for (auto* button : { &undoButton, &redoButton })
    {
        button->setBounds (header.removeFromLeft (66));
        header.removeFromLeft (6);
    }
    header.removeFromLeft (18);
    // (0.9.10: no INSPECTOR, KEY EDITOR or MIXER keys, the owner asked: F1, F2, F3.)
    readAllButton.setBounds (header.removeFromLeft (34));
    header.removeFromLeft (4);
    writeAllButton.setBounds (header.removeFromLeft (34));
    header.removeFromLeft (18);
    snapButton.setBounds (header.removeFromLeft (56));
    header.removeFromLeft (4);
    quantizeButton.setBounds (header.removeFromLeft (66));
    header.removeFromLeft (18);
    tapButton.setBounds (header.removeFromLeft (50));
    header.removeFromLeft (18);
    muteAllButton.setBounds (header.removeFromLeft (34));
    header.removeFromLeft (4);
    soloAllButton.setBounds (header.removeFromLeft (34));
    settingsButton.setBounds (header.removeFromRight (92));
    header.removeFromRight (6);
    pluginsButton.setBounds (header.removeFromRight (86));
    header.removeFromRight (6);
    keysButton.setBounds (header.removeFromRight (66));
    header.removeFromRight (6);
    hubButton.setBounds (header.removeFromRight (60));
    // Wide: the header's keys (NEW to W) in the middle of the window.
    if (isWide())
    {
        const auto first = newButton.getX(), last = soloAllButton.getRight();
        const auto shift = juce::jmax (0, (getWidth() - (last - first)) / 2 - first);
        for (juce::Component* key : std::initializer_list<juce::Component*> { &newButton, &openButton, &saveButton, &saveAsButton, &importButton, &exportButton, &undoButton, &redoButton,
                           &readAllButton, &writeAllButton, &snapButton, &quantizeButton, &tapButton, &muteAllButton, &soloAllButton })
            key->setTopLeftPosition (key->getX() + shift, key->getY());
    }

    transport.setToolsWidth (isWide() ? ArrangeTools::unitWidth() : 0);
    transport.setBounds (area.removeFromTop (transportHeight).reduced (2, 0));
    tools.setOnUnit (isWide());
    {
        auto autoArea = transport.getAutoScrollArea() + transport.getPosition();
        autoScrollMenu.setBounds (autoArea.removeFromRight (20));
        autoArea.removeFromRight (3);
        autoScrollKey.setBounds (autoArea);
    }
    if (isWide())
        tools.setBounds (transport.getToolsArea() + transport.getPosition());   // on the transport, right of its screens
    else
        tools.setBounds (area.removeFromTop (toolbarHeight).reduced (7, 3).withTrimmedTop (2));

    auto middle = area.reduced (7, 3);
    // The Inspector: the whole height on the left, beside the lower zone too (as the manual's left zone).
    inspector.setVisible (inspectorShown);
    inspectorEdge->setVisible (inspectorShown);
    if (inspectorShown)
    {
        inspector.setBounds (middle.removeFromLeft (inspectorWidth));
        inspectorEdge->setBounds (middle.removeFromLeft (5));
    }
    // The right zone (0.22.0): the Media rack, the whole height on the right, as the Inspector on the left.
    rightZoneEdge->setVisible (rightZoneShown && mediaRack != nullptr);
    if (rightZoneShown && mediaRack != nullptr)
    {
        mediaRack->setBounds (middle.removeFromRight (juce::jmin (rightZoneWidth, juce::jmax (MediaRack::minimumWidth, middle.getWidth() / 2))));
        rightZoneEdge->setBounds (middle.removeFromRight (5));
    }
    // (0.37.0) The info line, over the track list and the arrangement (first: the docked zone's
    // height is worked out from what's left, so the arrangement keeps its least).
    infoLine.setVisible (infoLineShown);
    if (infoLineShown)
    {
        infoLine.setBounds (middle.removeFromTop (InfoLine::height));
        middle.removeFromTop (2);
    }
    zoneDivider->setVisible (false);
    if (auto* zone = dockedZone())
    {
        zone->content.setBounds (middle.removeFromBottom (heightFor (*zone, middle.getHeight())));
        zoneDivider->setBounds (middle.removeFromBottom (dividerHeight));
        zoneDivider->setVisible (true);
    }
    // The scroll bars: across under the arrangement, down beside its rows.
    auto acrossRow = middle.removeFromBottom (scrollBarSize);
    trackList.setBounds (middle.removeFromLeft (trackListWidth));
    middle.removeFromLeft (2);
    acrossRow.removeFromLeft (trackListWidth + 2);
    arrangeDown.setBounds (middle.removeFromRight (scrollBarSize).withTrimmedTop (Timeline::rulerHeight));
    arrange.setBounds (middle);
    arrangeAcross.setBounds (acrossRow.withTrimmedRight (scrollBarSize));
    refreshScrollBars();
}

MainView::Zone* MainView::dockedZone() noexcept
{
    for (auto* zone : zones())
        if (zone->open && ! zone->inWindow)
            return zone;
    return nullptr;
}

int MainView::minimumHeight (Zone& zone) const
{
    if (&zone == &padsZone)
        return chordPads.getMinimumHeight();
    return &zone == &mixerZone ? mixer.getMinimumHeight() : juce::roundToInt ((float) KeyEditor::minimumHeight * keyEditorHolder.getScale());
}

int MainView::heightFor (Zone& zone, int middleHeight) const
{
    // As dragged (at first a little over half), between its least and what
    // leaves the arrangement its room (its least wins if there isn't enough).
    const auto least = juce::jmin (minimumHeight (zone), middleHeight);
    const auto most = juce::jlimit (least, middleHeight, middleHeight - minimumArrangeHeight - dividerHeight);
    // (0.71.0, the owner's) Not dragged yet: what leaves the ruler, the master's row and five whole
    // tracks' rows (at the vertical zoom now) above it, for the mixer, the MIDI editor and the pads alike.
    auto wanted = zone.dockedHeight > 0 ? zone.dockedHeight : middleHeight - arrangeHeightForTracks (defaultTracksShown);
    return juce::jlimit (least, most, wanted);
}

int MainView::arrangeHeightForTracks (int count) const
{
    // The ruler, the master's row, `count` tracks' rows, the scroll bar under them and the divider.
    return Timeline::rulerHeight + timeline.masterRowHeight() + count * timeline.trackRowHeight() + scrollBarSize + dividerHeight;
}

void MainView::setDockedHeight (int height)
{
    auto* zone = dockedZone();
    if (zone == nullptr)
        return;
    const auto middleHeight = getHeight() - headerHeight - transportHeight - (isWide() ? 0 : toolbarHeight) - 6
                            - (infoLineShown ? InfoLine::height + 2 : 0);
    zone->dockedHeight = juce::jmax (1, height);   // (0 would mean the default)
    zone->dockedHeight = heightFor (*zone, middleHeight);   // kept to what it can be
    if (auto* settings = studio.getSettings())
        settings->setValue (zone->settingsKey + "Height", zone->dockedHeight);
    resized();
}

//==============================================================================
MainView::InspectorEdge::InspectorEdge (MainView& ownerToUse) : owner (ownerToUse)
{
    setMouseCursor (juce::MouseCursor::LeftRightResizeCursor);
    setRepaintsOnMouseActivity (true);
    setTooltip ("Drag to make the Inspector wider or narrower");
}

void MainView::InspectorEdge::paint (juce::Graphics& g)
{
    const auto bounds = getLocalBounds().toFloat();
    const auto lit = isMouseOverOrDragging();
    ParagonColours::setFill (g, lit ? ParagonColours::accent : ParagonColours::panelEdge, bounds.withSizeKeepingCentre (lit ? 2.0f : 1.0f, bounds.getHeight()));
    g.fillRect (bounds.withSizeKeepingCentre (lit ? 2.0f : 1.0f, bounds.getHeight()));
}

void MainView::InspectorEdge::mouseDown (const juce::MouseEvent&)
{
    widthAtDown = owner.getInspectorWidth();
}

void MainView::InspectorEdge::mouseDrag (const juce::MouseEvent& event)
{
    owner.setInspectorWidth (widthAtDown + event.getDistanceFromDragStartX());
}

void MainView::setInspectorWidth (int newWidth)
{
    inspectorWidth = juce::jlimit (minimumInspectorWidth, maximumInspectorWidth, newWidth);
    if (auto* settings = studio.getSettings())
        settings->setValue ("inspectorWidth", inspectorWidth);
    resized();
}

MainView::ZoneDivider::ZoneDivider (MainView& ownerToUse) : owner (ownerToUse)
{
    setMouseCursor (juce::MouseCursor::UpDownResizeCursor);
    setRepaintsOnMouseActivity (true);
    setTooltip ("Drag to make the lower zone taller or shorter");
}

void MainView::ZoneDivider::paint (juce::Graphics& g)
{
    const auto bounds = getLocalBounds().toFloat();
    g.setColour (juce::Colour (0xff0b090c));
    g.fillRect (bounds);
    const auto lit = isMouseOverOrDragging();
    ParagonColours::setFill (g, lit ? ParagonColours::accent : ParagonColours::panelEdge, bounds.withSizeKeepingCentre (bounds.getWidth(), 1.0f));
    g.fillRect (bounds.withSizeKeepingCentre (bounds.getWidth(), 1.0f));
    // The grip: three short lines in the middle.
    ParagonColours::setFill (g, lit ? ParagonColours::accent : ParagonColours::textDim, bounds.withSizeKeepingCentre (36.0f, 6.5f));
    for (int i = -1; i <= 1; ++i)
        g.fillRoundedRectangle (bounds.withSizeKeepingCentre (36.0f, 1.5f).translated (0.0f, (float) i * 2.5f), 0.75f);
}

void MainView::ZoneDivider::mouseDown (const juce::MouseEvent&)
{
    auto* zone = owner.dockedZone();
    heightAtDown = zone != nullptr ? zone->content.getHeight() : 0;
}

void MainView::ZoneDivider::mouseDrag (const juce::MouseEvent& event)
{
    owner.setDockedHeight (heightAtDown - event.getDistanceFromDragStartY());
}

void MainView::ZoneDivider::mouseUp (const juce::MouseEvent&)
{
    repaint();
}

//==============================================================================
bool MainView::keyPressed (const juce::KeyPress& key)
{
    // While a mouse button is held (a part, note, fader or point being dragged),
    // only Space: an edit by key mid-drag pulled the song from under the drag
    // (a part deleted or undone while its edge moved; a note's change undone by
    // the drag's release; a fader's drag going on to the next track).
    if (juce::ModifierKeys::getCurrentModifiersRealtime().isAnyMouseButtonDown() && key != juce::KeyPress::spaceKey)
        return true;
    // The owner's key commands and macros first (KEYS), then the built-in keys.
    auto swallowed = false;
    if (keyMap.handle (key, swallowed))
        return true;
    if (swallowed && ! (isKeyEditorOpen() && keysToEditor))
        return true;   // a default key the owner took away from its command (the MIDI editor's own keys stay its own)
    return handleKey (key);
}

bool MainView::handleKey (const juce::KeyPress& key)
{
    const auto mods = key.getModifiers();
    const auto code = key.getKeyCode();
    // A letter only if the key is one (on Windows an F-key's or the number
    // pad's code, upper-cased, would come out as a letter: F3 as R).
    const auto letter = (code >= 'a' && code <= 'z') || (code >= 'A' && code <= 'Z')
                          ? juce::CharacterFunctions::toUpperCase ((juce::juce_wchar) code) : (juce::juce_wchar) 0;

    // Ctrl+Alt+R: the Media rack (the manual's Show/Hide Right Zone; before Alt+R and R).
    if (mods.isCommandDown() && mods.isAltDown() && letter == 'R')
    {
        toggleRightZone();
        return true;
    }
    // Ctrl+Alt+L: the Inspector (the manual's Show/Hide Left Zone).
    if (mods.isCommandDown() && mods.isAltDown() && letter == 'L')
    {
        toggleInspector();
        return true;
    }
    // Escape clears the arrangement's Range Selection first, whatever has the keys
    // (0.343.0, the owner: with the MIDI editor open it took Escape and the range stayed).
    if (code == juce::KeyPress::escapeKey && ! mods.isAnyModifierKeyDown() && arrange.hasRange())
    {
        arrange.setRange (std::nullopt);
        return true;
    }
    if (isKeyEditorOpen() && keysToEditor && keyEditor.keyPressed (key))
        return true;
    // Alt+R: Render in Place as last time (0.31.0, the owner's key; Read All moved to the header's R and KEYS).
    // Alt+W: Write All for all tracks (before R, which records); Esc puts dragged points back.
    if (mods.isAltDown() && ! mods.isCommandDown() && ! mods.isShiftDown() && letter == 'R')
    {
        renderInPlaceNow();
        return true;
    }
    if (mods.isAltDown() && ! mods.isCommandDown() && letter == 'W')
    {
        studio.setAutomationWriteAll (! studio.anyAutomationWrite());
        return true;
    }
    // Q: Quantize (0.31.0, the manual's: to the quantize value on the header). After a click in the MIDI or
    // drum editor its notes (the selected ones, else all); else the selected MIDI parts; else the editor's part.
    if (letter == 'Q' && ! mods.isCommandDown() && ! mods.isAltDown() && ! mods.isShiftDown())
    {
        if (isKeyEditorOpen() && keysToEditor && keyEditor.getPart() != nullptr)
            keyEditor.quantizeSelected();
        else if (! arrange.getSelectedParts().empty())
        {
            studio.quantizeParts (arrange.getSelectedParts(), studio.getProject().quantizeBeats);
            studio.quantizeAudio (arrange.getSelectedParts(), studio.getProject().quantizeBeats);   // (0.32.0: audio clips too)
        }
        else if (isKeyEditorOpen() && keyEditor.getPart() != nullptr)
            keyEditor.quantizeSelected();
        return true;
    }
    if (arrange.isChoosingKeep() && ! mods.isAnyModifierKeyDown())   // (0.286.0) a shorter block's bars being chosen
    {
        if (key == juce::KeyPress::escapeKey) { arrange.cancelKeep(); return true; }
        if (key == juce::KeyPress::returnKey) { arrange.applyKeep(); return true; }
    }
    if (key == juce::KeyPress::escapeKey && arrange.cancelDrag())
        return true;
    // Range Selection's keys (the manual's), unless the last click was in the key editor.
    if (! (isKeyEditorOpen() && keysToEditor))
    {
        using C = ArrangeView::RangeCommand;
        const auto cmd = mods.isCommandDown(), shift = mods.isShiftDown();
        const auto code = key.getKeyCode();
        std::optional<C> command;
        if (arrange.hasRange())
        {
            if (code == juce::KeyPress::escapeKey && ! mods.isAnyModifierKeyDown())
            {
                arrange.setRange (std::nullopt);
                return true;
            }
            if (! cmd && shift && ! mods.isAltDown() && letter == 'X')                    command = C::split;
            else if (cmd && letter == 'X')                                                command = shift ? C::cutTime : C::cut;
            else if (cmd && ! shift && letter == 'C')                                     command = C::copy;
            else if (cmd && letter == 'D')                                                command = C::duplicate;
            else if (cmd && shift && letter == 'E')                                       command = C::insertSilence;
            else if (! cmd && (code == juce::KeyPress::deleteKey || code == juce::KeyPress::backspaceKey))
                command = shift ? C::deleteTime : C::deleteContents;
        }
        if (cmd && letter == 'V' && rangeCopiedLast && arrange.hasRangeClip())
            command = shift ? C::pasteTime : C::paste;
        if (command)
        {
            if (*command == C::cut || *command == C::cutTime || *command == C::copy)
            {
                rangeCopiedLast = true;
                copiedLast = Copied::range;
            }
            arrange.rangeCommand (*command);
            return true;
        }
    }
    // (0.85.3) Chords selected on the chord track: Ctrl+C / X / D on them, Ctrl+V pastes them at the playhead
    // when they were copied last.
    if (! (isKeyEditorOpen() && keysToEditor))
    {
        const auto cmd = mods.isCommandDown();
        if (cmd && ! mods.isShiftDown() && (letter == 'C' || letter == 'X') && arrange.hasSelectedChordEvents())
        {
            arrange.copySelectedChords (letter == 'X');
            copiedLast = Copied::chords;
            rangeCopiedLast = false;
            return true;
        }
        if (cmd && ! mods.isShiftDown() && letter == 'D' && arrange.hasSelectedChordEvents())
        {
            arrange.duplicateSelectedChords();
            return true;
        }
        if (cmd && ! mods.isShiftDown() && letter == 'V' && copiedLast == Copied::chords && arrange.hasChordClip())
            return arrange.pasteChords();
    }
    // Parts (0.9.2): Ctrl+C / X with parts selected (unless the last click was
    // in the key editor) copies or cuts them; Ctrl+V pastes what was copied
    // last (parts at the playhead on the selected track), Alt+V at its origin.
    if (! (isKeyEditorOpen() && keysToEditor))
    {
        const auto cmd = mods.isCommandDown();
        if (cmd && ! mods.isShiftDown() && (letter == 'C' || letter == 'X') && ! arrange.getSelectedParts().empty())
        {
            arrange.copySelected (letter == 'X');
            copiedLast = Copied::parts;
            rangeCopiedLast = false;
            return true;
        }
        if (cmd && ! mods.isShiftDown() && letter == 'V' && copiedLast == Copied::parts && arrange.hasPartsClip())
        {
            arrange.pasteParts (false);
            return true;
        }
        if (! cmd && mods.isAltDown() && letter == 'V' && arrange.hasPartsClip())
        {
            arrange.pasteParts (true);   // Paste at Origin
            return true;
        }
    }
    // Humanize (Alt+H, 0.20.1): the notes selected in the MIDI editor, else every note of the
    // parts selected in the arrangement. One undo step.
    if (! mods.isCommandDown() && mods.isAltDown() && ! mods.isShiftDown() && letter == 'H')
    {
        if (isKeyEditorOpen() && ! keyEditor.getSelectedNotes().empty())
            return keyEditor.humanizeSelected();
        return studio.humanizeParts (arrange.getSelectedParts());
    }
    // (0.32.0) Alt+N / Alt+B on an audio track: to the next / previous hitpoint (the manual's Locating to
    // Hitpoints). On other tracks they stay the MIDI editor's random velocities.
    if (mods.isAltDown() && ! mods.isCommandDown() && ! mods.isShiftDown() && (letter == 'N' || letter == 'B')
        && ! (isKeyEditorOpen() && keysToEditor))
        if (const auto* track = studio.getProject().findTrack (studio.getSelectedTrack()); track != nullptr && track->isAudio())
        {
            if (const auto to = studio.nextHitpoint (track->id, studio.getEngine().getPosition(), letter == 'N'))
                studio.setPosition (*to);
            return true;
        }
    // Otherwise copy, cut, paste and select all are the editor's wherever the
    // last click was, so notes copied in one part paste into another just
    // selected in the arrangement.
    const auto editorsAnyway = (mods.isCommandDown() && (letter == 'C' || letter == 'X' || letter == 'V'))
                            || (! mods.isCommandDown() && mods.isShiftDown() && letter == 'A')
                            || (! mods.isCommandDown() && mods.isAltDown() && (letter == 'B' || letter == 'N' || letter == 'M'));   // random velocities
    if (isKeyEditorOpen() && editorsAnyway && keyEditor.keyPressed (key))
    {
        if (letter == 'C' || letter == 'X')
        {
            rangeCopiedLast = false;   // notes copied: Ctrl+V pastes them
            copiedLast = Copied::notes;
        }
        return true;
    }
    // Ctrl+D duplicates the notes after a click in the editor, the part otherwise.
    if (isKeyEditorOpen() && keysToEditor && mods.isCommandDown() && letter == 'D' && keyEditor.keyPressed (key))
        return true;

    // The locators (the manual's keys): number pad 1 / 2 to the left / right locator (Ctrl: set it to the
    // playhead); P to the selection (below). Before the Ctrl keys and the tool keys (the pad types 1 and 2 too).
    if (code == juce::KeyPress::numberPad1 || code == juce::KeyPress::numberPad2)
    {
        const auto& project = studio.getProject();
        const auto left = code == juce::KeyPress::numberPad1;
        const auto at = studio.getEngine().getPosition();
        if (mods.isCommandDown())
            left ? studio.setCycle (juce::jmin (at, project.loopEnd), juce::jmax (at, project.loopEnd))
                 : studio.setCycle (juce::jmin (project.loopStart, at), juce::jmax (project.loopStart, at));
        else
            studio.setPosition (left ? project.loopStart : project.loopEnd);
        return true;
    }
    // Markers (0.49.0, the manual's keys): Insert adds one at the playhead; Shift+N / Shift+B go to the
    // next / previous; Shift+1..9 (and the number pad's 3 to 9) to marker 1..9; Ctrl+1..9 set marker
    // 1..9 at the playhead. Before the Ctrl keys, the tool digits and * (Shift+8 types it).
    {
        auto digit = code >= '1' && code <= '9' ? (int) (code - '0') : 0;
        if (digit == 0 && mods.isShiftDown())
        {
            // (Where Shift+digit comes as its shifted character: a US keyboard's !@#$%^&*(.)
            const auto shifted = juce::String ("!@#$%^&*(").indexOfChar (key.getTextCharacter());
            if (shifted >= 0)
                digit = shifted + 1;
        }
        for (int n = 3; n <= 9; ++n)
            if (code == juce::KeyPress::numberPad0 + n && ! mods.isAnyModifierKeyDown())
                return studio.locateMarkerId (n) || true;
        if (code == juce::KeyPress::insertKey && ! mods.isAnyModifierKeyDown())
        {
            studio.addPositionMarkerAtCursor();
            return true;
        }
        if (mods.isShiftDown() && ! mods.isCommandDown() && ! mods.isAltDown() && (letter == 'N' || letter == 'B'))
        {
            studio.locateNextMarker (letter == 'N');
            return true;
        }
        if (digit > 0 && mods.isShiftDown() && ! mods.isCommandDown() && ! mods.isAltDown())
        {
            studio.locateMarkerId (digit);
            return true;
        }
        if (digit > 0 && mods.isCommandDown() && ! mods.isShiftDown() && ! mods.isAltDown())
        {
            studio.setMarkerIdAtCursor (digit);
            return true;
        }
        if (letter == 'M' && mods.isCommandDown() && ! mods.isShiftDown() && ! mods.isAltDown())
        {
            toggleMarkersWindow();   // (the manual's Markers window key)
            return true;
        }
    }
    if (mods.isCommandDown())
    {
        switch (letter)
        {
            case 'Z': mods.isShiftDown() ? studio.redo() : studio.undo(); return true;
            case 'Y': studio.redo(); return true;
            case 'S': mods.isShiftDown() ? saveProjectAs() : saveProject(); return true;
            case 'O': openProject(); return true;
            case 'N': newProject(); return true;
            case 'D': arrange.duplicateSelected(); return true;
            case 'A': arrange.selectAllParts(); return true;   // (in the key editor after a click there: its notes, above)
            case 'E': isKeyEditorOpen() ? closeKeyEditor() : openKeyEditor(); return true;
            case 'T': toggleTempoEditor(); return true;   // (the manual's Open Tempo Track Editor)
            default: return false;
        }
    }

    // F1 the Inspector, F2 the MIDI editor, F3 the mixer (0.9.10, the owner's
    // keys); Alt+F2 / Alt+F3 move the editor / mixer between docked and full screen.
    if (key.getKeyCode() == juce::KeyPress::F1Key)      { toggleInspector(); return true; }
    if (key.getKeyCode() == juce::KeyPress::F2Key)      { mods.isAltDown() ? toggleZonePlace (editorZone) : toggleZone (editorZone); return true; }
    if (key.getKeyCode() == juce::KeyPress::F3Key)      { mods.isAltDown() ? toggleZonePlace (mixerZone) : toggleZone (mixerZone); return true; }
    // F4: the chord pads (0.14.0, our choice: the manual gives them no key; never Alt+F4, which closes the window).
    if (key.getKeyCode() == juce::KeyPress::F4Key && ! mods.isAltDown()) { toggleZone (padsZone); return true; }
    if (key.getKeyCode() == juce::KeyPress::F5Key && ! mods.isAltDown()) { toggleMediaBay(); return true; }   // (the manual's MediaBay key)
    if (key.getKeyCode() == juce::KeyPress::F6Key && ! mods.isAltDown()) { toggleAutomationPanel(); return true; }   // (the manual's: 0.28.0)
    if (key.getKeyCode() == juce::KeyPress::F7Key && ! mods.isAltDown()) { openComposer(); return true; }   // (0.152.1, the owner: F7 straight into ARCHITECT)
    if (isKeyEditorOpen() && key == juce::KeyPress::escapeKey) { closeKeyEditor(); return true; }
    if (isMixerOpen() && key == juce::KeyPress::escapeKey)     { closeMixer(); return true; }
    if (key.getKeyCode() == juce::KeyPress::spaceKey && mods.isShiftDown() && ! mods.isCommandDown() && ! mods.isAltDown())
    {
        transport.tap();   // (0.45.0, the manual's: Shift+Space taps the tempo)
        return true;
    }
    if (key == juce::KeyPress::spaceKey)                { studio.togglePlay(); return true; }
    if (key == juce::KeyPress::homeKey)                 { studio.goToStart(); return true; }
    if (key == juce::KeyPress::deleteKey || key == juce::KeyPress::backspaceKey)
    {
        if (arrange.hasSelectedMarkers())
            arrange.deleteSelectedMarkers();
        else if (arrange.hasSelectedTempoEvents())
            arrange.deleteSelectedTempoEvents();
        else if (arrange.hasSelectedSignatures())
            arrange.deleteSelectedSignatures();
        else if (arrange.hasSelectedChordEvents())
            arrange.deleteSelectedChordEvents();
        else
            arrange.hasSelectedPoints() ? arrange.deleteSelectedPoints() : arrange.deleteSelected();
        return true;
    }
    // Shift+Delete: the selected tracks (Remove Selected Tracks); Up / Down: the track above / below
    // (and, if a part was selected, the first part on it), as the manual has them.
    if (code == juce::KeyPress::deleteKey && mods.isShiftDown() && ! mods.isCommandDown())
    {
        trackList.removeSelectedTracks();
        return true;
    }
    if ((code == juce::KeyPress::upKey || code == juce::KeyPress::downKey) && ! mods.isAnyModifierKeyDown())
    {
        const auto shown = studio.getShownTracks();   // (the tracks shown: hidden ones are skipped)
        int at = -1;
        for (int i = 0; i < (int) shown.size(); ++i)
            if (shown[(size_t) i] == studio.getSelectedTrack())
                at = i;
        const auto next = juce::jlimit (0, (int) shown.size() - 1, at + (code == juce::KeyPress::upKey ? -1 : 1));
        if (shown.empty() || next == at)
            return true;
        const auto& track = *studio.getProject().findTrack (shown[(size_t) next]);
        const auto partWasSelected = arrange.getSelection().isValid();
        studio.selectTrack (track.id);
        if (partWasSelected)
        {
            int first = -1;
            for (int i = 0; i < (int) track.parts.size(); ++i)
                if (first < 0 || track.parts[(size_t) i].start < track.parts[(size_t) first].start)
                    first = i;
            first >= 0 ? arrange.select (track.id, first) : arrange.select (track.id, -1);
        }
        return true;
    }
    // P: the locators to the selection (Alt+P: and play it round).
    if (letter == 'P' && ! mods.isCommandDown() && ! mods.isShiftDown())
    {
        if (arrange.locatorsToSelection() && mods.isAltDown())
        {
            // Loop Selection: round and round it.
            studio.setCycleOn (true);
            studio.setPosition (studio.getProject().loopStart);
            if (! studio.getEngine().isPlaying())
                studio.play();
        }
        return true;
    }
    // The arrangement's tools: 1 and 3 to 9 (not after a click in the key editor: it has its own), F9 / F10, Alt+X.
    if (! mods.isAnyModifierKeyDown() && ! (isKeyEditorOpen() && keysToEditor))
        for (const auto t : ArrangeView::tools)
            if (ArrangeView::toolKey (t) > 0 && key.getTextCharacter() == (juce::juce_wchar) ('0' + ArrangeView::toolKey (t)))
            {
                arrange.pressToolKey (t);   // (0.187.0: 1 again cycles SELECT's sizings)
                return true;
            }
    if (key.getKeyCode() == juce::KeyPress::F9Key || key.getKeyCode() == juce::KeyPress::F10Key)
    {
        arrange.nextTool (key.getKeyCode() == juce::KeyPress::F10Key);
        return true;
    }
    if (mods.isAltDown() && ! mods.isCommandDown() && letter == 'X')
    {
        if (arrange.hasSelectedChordEvents())   // (0.85.3) the selected chords, at the playhead
            arrange.splitChordsAt (studio.getEngine().getPosition());
        else
            arrange.splitAtCursor();
        return true;
    }
    // Zoom and Auto-Scroll (the manual's keys: H in, G out, Shift+F the whole song, F Auto-Scroll).
    if (! mods.isAltDown() && (letter == 'H' || letter == 'G'))
    {
        mods.isShiftDown() ? arrange.zoomRows (letter == 'H') : arrange.zoom (letter == 'H');   // Shift: taller or shorter rows
        return true;
    }
    if (! mods.isAltDown() && letter == 'F')
    {
        if (mods.isShiftDown())
            arrange.zoomFull();
        else
            toggleArrangeAutoScroll();   // (a suspended one carries on)
        return true;
    }
    if (letter == 'R' || key.getTextCharacter() == '*') { studio.record(); return true; }
    if (key.getTextCharacter() == '/')                  { studio.setCycleOn (! studio.getProject().loopOn); return true; }
    if (letter == 'C')                                  { studio.setClick (! studio.getProject().click); return true; }
    if (letter == 'J')                                  { studio.setSnap (! studio.getProject().snapOn); return true; }   // the manual's Snap On/Off
    return false;
}

void MainView::mouseDown (const juce::MouseEvent& event)
{
    keysToEditor = event.eventComponent == &keyEditor || keyEditor.isParentOf (event.eventComponent);
}

//==============================================================================
void MainView::openZone (Zone& zone)
{
    zone.open = true;
    if (&zone == &editorZone)
        keysToEditor = true;
    placeZone (zone);
}

void MainView::closeZone (Zone& zone)
{
    zone.open = false;
    if (&zone == &editorZone)
        keysToEditor = false;
    placeZone (zone);
}

void MainView::setZoneInWindow (Zone& zone, bool inWindow)
{
    zone.inWindow = inWindow;
    if (&zone == &editorZone)
        keyEditor.setInWindow (inWindow);
    else if (&zone == &mixerZone)
        mixer.setInWindow (inWindow);
    else
        chordPads.setInWindow (inWindow);
    if (auto* settings = studio.getSettings())
        settings->setValue (zone.settingsKey + "InWindow", inWindow);
    placeZone (zone);
    if (&zone == &editorZone)
        keyEditor.fitToPart();   // its size changed a lot: the whole part again
}

void MainView::placeZone (Zone& zone)
{
    zone.button.setToggleState (zone.open, juce::dontSendNotification);
    if (zone.open && zone.inWindow)
    {
        if (zone.window == nullptr)
        {
            zone.window = std::make_unique<Windows::ZoneWindow> (zone.title, zone.content, studio.getSettings(),
                                                                 zone.settingsKey + "Window", getScreenBounds());
            const auto isEditor = &zone == &editorZone;
            zone.window->onKey = [this, isEditor] (const juce::KeyPress& key)
            {
                keysToEditor = isEditor;
                return keyPressed (key);
            };
            zone.window->onClose = [safe = juce::Component::SafePointer<MainView> (this), which = &zone]
            {
                juce::MessageManager::callAsync ([safe, which]
                {
                    if (safe != nullptr)
                        safe->closeZone (*which);
                });
            };
            refreshHeader();
        }
        zone.window->toFront (true);
    }
    else
    {
        // Back here (hidden if closed). The window gives it up as it goes.
        zone.window.reset();
        if (zone.content.getParentComponent() != this)
            addChildComponent (zone.content);
        zone.content.setVisible (zone.open);
        // One docked at a time: another, if it's docked, is put away.
        for (auto* other : zones())
            if (other != &zone && zone.open && other->open && ! other->inWindow)
            {
                other->open = false;
                if (other == &editorZone)
                    keysToEditor = false;
                other->button.setToggleState (false, juce::dontSendNotification);
                other->content.setVisible (false);
            }
    }
    // The pads' trigger keys play them only while they're open (docked or in their window).
    studio.setPadsActive (padsZone.open);
    resized();
    // (0.78.0) SOLO EDITOR holds only while the editor shows (its key stays as set for when it's back).
    keyEditor.setSoloEditor (keyEditor.isSoloEditorOn());
    repaint();
}

juce::String MainView::quantizeName (double beats)
{
    // In notes: 4 beats is 1/1, a beat 1/4, a quarter beat 1/16.
    const auto denominator = juce::roundToInt (4.0 / beats);
    return "1/" + juce::String (denominator);
}

void MainView::showQuantizeMenu()
{
    juce::PopupMenu menu;
    menu.addSectionHeader ("QUANTIZE (WHAT SNAP SNAPS TO)");
    for (const auto denominator : { 1, 2, 4, 8, 16, 32, 64 })
    {
        const auto beats = 4.0 / denominator;
        menu.addItem (denominator, "1/" + juce::String (denominator), true, std::abs (studio.getProject().quantizeBeats - beats) < 1.0e-9);
    }
    // (0.32.0) The manual's AudioWarp Quantize On/Off: Q on audio clips stretches them to the grid.
    menu.addSeparator();
    menu.addItem (1000, "AudioWarp Quantize (Q on audio: stretched to the grid, not moved)", true, studio.isAudioWarpQuantize());
    menu.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&quantizeButton),
                        [safe = juce::Component::SafePointer<MainView> (this)] (int chosen)
                        {
                            if (safe == nullptr || chosen <= 0)
                                return;
                            if (chosen == 1000)
                                safe->studio.setAudioWarpQuantize (! safe->studio.isAudioWarpQuantize());
                            else
                                safe->studio.setQuantizeBeats (4.0 / chosen);
                        });
}

void MainView::toggleZone (Zone& zone)
{
    zone.open ? closeZone (zone) : openZone (zone);
}

void MainView::toggleZonePlace (Zone& zone)
{
    // Docked <-> its own window, full screen; open either way.
    const auto toWindow = ! zone.inWindow;
    if (! zone.open)
        zone.open = true;
    setZoneInWindow (zone, toWindow);
    if (&zone == &editorZone)
        keysToEditor = true;
    if (toWindow && zone.window != nullptr)
    {
        // Across all the screens (0.9.11: the owner's three), as SPAN ALL SCREENS does the studio.
        zone.window->setBounds (Windows::allScreensArea());
    }
}

void MainView::toggleMixerWindow()
{
    if (isMixerOpen() && isMixerInWindow())
    {
        closeMixer();
        return;
    }
    if (! isMixerInWindow())
        setMixerInWindow (true);   // docked and open: it moves into its window
    openMixer();
}

void MainView::setKeyEditorSize (int percent)
{
    percent = percent <= 100 ? 100 : percent <= 150 ? 150 : 200;
    keyEditorHolder.setScale ((float) percent / 100.0f);
    keyEditor.setSizeShown (percent);
    if (auto* settings = studio.getSettings())
        settings->setValue ("keyEditorSize", percent);
    resized();
    keyEditor.fitToPart();
}

void MainView::toggleInspector()
{
    inspectorShown = ! inspectorShown;
    inspectorButton.setToggleState (inspectorShown, juce::dontSendNotification);
    if (auto* settings = studio.getSettings())
        settings->setValue ("inspectorShown", inspectorShown);
    resized();
}

void MainView::toggleMixerDocked()
{
    if (isMixerOpen() && ! isMixerInWindow())
    {
        closeMixer();
        return;
    }
    if (isMixerInWindow())
        setMixerInWindow (false);   // in its window: it comes back under the arrangement
    openMixer();
}

void MainView::openEffectWindow (int busId, int slot)
{
    auto* instance = studio.getEngine().getEffect (busId, slot);
    if (instance == nullptr || ! studio.hasEditor (instance))
        return;
    if (auto existing = effectWindows.find (instance); existing != effectWindows.end())
    {
        existing->second->toFront (true);
        return;
    }
    const auto* track = studio.getProject().findTrack (busId);
    auto window = std::make_unique<Windows::Instrument> (track != nullptr ? track->name : juce::String ("Master"), *instance, studio.getSettings());
    window->onKey = [this] (const juce::KeyPress& key) { return keyPressed (key); };   // (the studio's keys work there too)
    window->onClose = [safe = juce::Component::SafePointer<MainView> (this), instance]
    {
        juce::MessageManager::callAsync ([safe, instance] { if (safe != nullptr) safe->effectWindows.erase (instance); });
    };
    // (0.130.0) Auto-save asks a plug-in for its settings again once its window has been open.
    studio.notePluginWindow (instance, true);
    window->onGone = [this, instance] { studio.notePluginWindow (instance, false); };
    effectWindows[instance] = std::move (window);
}

//==============================================================================
void MainView::newProject()
{
    if (studio.isModified())
    {
        juce::AlertWindow::showOkCancelBox (juce::MessageBoxIconType::QuestionIcon, "New song",
                                            "Start a new song? Changes to this one that aren't saved will be lost.",
                                            "New song", "Cancel", nullptr,
                                            juce::ModalCallbackFunction::create ([this] (int result)
                                            {
                                                if (result == 1)
                                                    startNewSong();
                                            }));
        return;
    }
    startNewSong();
}

void MainView::startNewSong()
{
    // (0.78.2) From HUB SETTINGS' DEFAULT TEMPLATE when one is chosen.
    juce::String problems;
    if (! studio.startNewSong (problems))
        juce::AlertWindow::showMessageBoxAsync (juce::MessageBoxIconType::WarningIcon, "The default template", problems);
}

void MainView::openProject()
{
    chooser = std::make_unique<juce::FileChooser> ("Open a song", studio.getFile().getParentDirectory(),
                                                   juce::String ("*") + pr7s::Project::fileExtension);
    chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles, [this] (const juce::FileChooser& fc)
    {
        const auto file = fc.getResult();
        if (file == juce::File())
            return;
        juce::String problems;
        if (! studio.open (file, problems))
            juce::AlertWindow::showMessageBoxAsync (juce::MessageBoxIconType::WarningIcon, "Couldn't open the song",
                                                    file.getFullPathName() + " isn't a Paragon PR7-S song (or is from a newer version).");
        else if (problems.isNotEmpty())
            reportMissing (problems);
    });
}

void MainView::saveProject (std::function<void (bool)> then)
{
    if (studio.getFile() == juce::File())
    {
        saveProjectAs (std::move (then));
        return;
    }
    // Written on a thread of its own (0.9.11): the screen carries on.
    const auto where = studio.getFile();
    studio.saveInBackground (where, [then, where, safe = juce::Component::SafePointer<MainView> (this)] (bool saved)
    {
        if (saved && safe != nullptr)
            safe->flashSaved();
        if (! saved)
            juce::AlertWindow::showMessageBoxAsync (juce::MessageBoxIconType::WarningIcon, "Couldn't save", where.getFullPathName());
        if (then)
            then (saved);
    });
}

void MainView::flashSaved()
{
    // SAVE lights up and says SAVED for a moment once the song is on the disk
    // (0.11.1, the owner asked: Ctrl+S had nothing to show for it).
    saveButton.getProperties().set ("lit", true);
    saveButton.setColour (juce::TextButton::textColourOffId, juce::Colours::black);
    saveButton.setButtonText ("SAVED");
    ++saveFlashes;
    juce::Timer::callAfterDelay (1200, [safe = juce::Component::SafePointer<MainView> (this), flash = saveFlashes]
    {
        if (safe == nullptr || safe->saveFlashes != flash)
            return;   // (saved again meanwhile: that one puts it back)
        safe->saveButton.getProperties().remove ("lit");
        safe->saveButton.setColour (juce::TextButton::textColourOffId, ParagonColours::text);
        safe->saveButton.setButtonText ("SAVE");
    });
}

void MainView::saveProjectAs (std::function<void (bool)> then)
{
    const auto start = studio.getFile() != juce::File() ? studio.getFile()
                     : juce::File::getSpecialLocation (juce::File::userDocumentsDirectory).getChildFile (juce::String ("Song") + pr7s::Project::fileExtension);
    chooser = std::make_unique<juce::FileChooser> ("Save the song", start, juce::String ("*") + pr7s::Project::fileExtension);
    chooser->launchAsync (juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::warnAboutOverwriting,
                          [this, then] (const juce::FileChooser& fc)
                          {
                              auto file = fc.getResult();
                              if (file == juce::File())
                              {
                                  if (then)
                                      then (false);
                                  return;
                              }
                              file = file.withFileExtension (pr7s::Project::fileExtension);
                              studio.saveInBackground (file, [then, file, safe = juce::Component::SafePointer<MainView> (this)] (bool saved)
                              {
                                  if (saved && safe != nullptr)
                                      safe->flashSaved();
                                  if (! saved)
                                      juce::AlertWindow::showMessageBoxAsync (juce::MessageBoxIconType::WarningIcon, "Couldn't save", file.getFullPathName());
                                  if (then)
                                      then (saved);
                              });
                          });
}

//==============================================================================
void MainView::importMidiFile (bool newSong)
{
    // Several at once: each file's tracks become new tracks (into this song at bar 1, or the first file as a new song).
    chooser = std::make_unique<juce::FileChooser> (newSong ? "Import MIDI files as a new song" : "Import MIDI files into this song",
                                                   studio.getFile().getParentDirectory(), "*.mid;*.midi");
    chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles
                              | juce::FileBrowserComponent::canSelectMultipleItems,
                          [this, newSong] (const juce::FileChooser& fc)
                          {
                              importMidiFiles (fc.getResults(), newSong, 0.0);
                          });
}

void MainView::importTracksFromProject()
{
    // (0.271.0) The manual's File > Import > Tracks from Project: a song chosen, then its Import Options dialog.
    chooser = std::make_unique<juce::FileChooser> ("Import tracks from a song", studio.getFile().getParentDirectory(), "*.pr7s");
    chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
                          [safe = juce::Component::SafePointer<MainView> (this)] (const juce::FileChooser& fc)
                          {
                              if (safe == nullptr || fc.getResult() == juce::File())
                                  return;
                              juce::String error;
                              auto source = pr7s::Studio::readImportSource (fc.getResult(), error);
                              if (! source)
                              {
                                  juce::AlertWindow::showMessageBoxAsync (juce::MessageBoxIconType::WarningIcon, "Couldn't import", error);
                                  return;
                              }
                              TrackImportPage::show (*safe, safe->studio, std::move (*source));
                          });
}

void MainView::importDawProjectFile()
{
    chooser = std::make_unique<juce::FileChooser> ("Import a DAWproject as a new song", studio.getFile().getParentDirectory(), "*.dawproject");
    chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
                          [this] (const juce::FileChooser& fc)
                          {
                              if (fc.getResult() != juce::File())
                                  importDawProject (fc.getResult());
                          });
}

void MainView::importDawProject (const juce::File& file)
{
    // A new song: unsaved changes to this one asked about first (after the chooser, never before it: 0.9.7).
    const auto go = [safe = juce::Component::SafePointer<MainView> (this), file]
    {
        if (safe == nullptr)
            return;
        juce::MouseCursor::showWaitCursor();
        juce::String report;
        const auto done = safe->studio.importDawProject (file, report);
        juce::MouseCursor::hideWaitCursor();
        if (! done)
        {
            juce::AlertWindow::showMessageBoxAsync (juce::MessageBoxIconType::WarningIcon, "Couldn't import", report);
            return;
        }
        safe->arrange.zoomFull();
        auto lines = juce::StringArray::fromLines (report);
        lines.removeEmptyStrings();
        if (lines.size() > 24)
        {
            const auto more = lines.size() - 24;
            lines.removeRange (24, lines.size());
            lines.add ("...and " + juce::String (more) + " more.");
        }
        juce::AlertWindow::showMessageBoxAsync (juce::MessageBoxIconType::InfoIcon, "Imported " + file.getFileNameWithoutExtension(),
                                                lines.isEmpty() ? juce::String ("Everything came across.")
                                                                : "Brought across, except:\n\n- " + lines.joinIntoString ("\n- ")
                                                                  + "\n\nIt's a new song: SAVE it to keep it.");
    };
    if (! studio.isModified())
    {
        go();
        return;
    }
    juce::AlertWindow::showOkCancelBox (juce::MessageBoxIconType::QuestionIcon, "Import a DAWproject",
                                        "Open " + file.getFileName() + " as a new song? Changes to this one that aren't saved will be lost.",
                                        "Import", "Cancel", nullptr,
                                        juce::ModalCallbackFunction::create ([go] (int result) { if (result == 1) go(); }));
}

bool MainView::isInterestedInFileDrag (const juce::StringArray& files)
{
    // (0.53.1) A part dragged out and back onto the studio: nothing (the drag is cancelled).
    if (std::all_of (files.begin(), files.end(), [] (const juce::String& f) { return juce::File (f).isAChildOf (pr7s::dragOutFolder()); }))
        return false;
    return std::any_of (files.begin(), files.end(), [] (const juce::String& f)
    {
        return f.endsWithIgnoreCase (".dawproject") || f.endsWithIgnoreCase (".mid") || f.endsWithIgnoreCase (".midi") || pr7s::Studio::isAudioFile (juce::File (f));
    });
}

void MainView::importAudioFiles (bool oneTrack)
{
    chooser = std::make_unique<juce::FileChooser> ("Import audio files", studio.getFile().getParentDirectory(), "*.wav;*.wave;*.aif;*.aiff;*.flac;*.ogg;*.mp3");
    chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles
                              | juce::FileBrowserComponent::canSelectMultipleItems,
                          [this, oneTrack] (const juce::FileChooser& fc)
                          {
                              const auto files = fc.getResults();
                              if (! files.isEmpty())
                                  importAudio (files, studio.getSelectedTrack(), studio.getEngine().getPosition(), oneTrack);
                          });
}

std::pair<int, double> MainView::dropPlace (int x, int y) const
{
    const auto inArrange = arrange.getLocalPoint (this, juce::Point<int> (x, y));
    if (! arrange.getLocalBounds().contains (inArrange) || inArrange.y < Timeline::rulerHeight)
        return { 0, studio.getEngine().getPosition() };
    const auto beat = juce::jmax (0.0, pr7s::snap (timeline.beatForX ((float) inArrange.x), timeline.snapGrid (studio.getProject())));
    return { arrange.trackAtY ((float) inArrange.y), beat };
}

void MainView::fileDragEnter (const juce::StringArray& files, int x, int y)
{
    // A MIDI file: read now, so its place can be shown as it's dragged.
    draggedMidi.reset();
    for (const auto& path : files)
        if (path.endsWithIgnoreCase (".mid") || path.endsWithIgnoreCase (".midi"))
        {
            juce::String error;
            if (const auto midi = pr7s::readMidiFile (juce::File (path), error))
            {
                auto first = std::numeric_limits<double>::max(), last = 0.0;
                for (const auto& t : midi->tracks)
                    for (const auto& n : t.notes)
                    {
                        first = juce::jmin (first, n.start);
                        last = juce::jmax (last, n.start + n.length);
                    }
                const auto bar = studio.getProject().beatsPerBar();
                const auto length = juce::jmax (bar, std::ceil (last / bar - 1.0e-9) * bar - std::floor (first / bar + 1.0e-9) * bar);
                std::vector<pr7s::Note> notes;   // (the first track's, from its first bar: as the part will hold them)
                if (! midi->tracks.empty())
                    for (auto n : midi->tracks.front().notes)
                    {
                        n.start -= std::floor (first / bar + 1.0e-9) * bar;
                        notes.push_back (n);
                    }
                draggedMidi = DraggedMidi { path, juce::File (path).getFileNameWithoutExtension(), length, (int) midi->tracks.size(), std::move (notes) };
            }
            break;
        }
    fileDragMove (files, x, y);
}

void MainView::fileDragMove (const juce::StringArray&, int x, int y)
{
    if (! draggedMidi)
        return;
    const auto [trackId, beat] = dropPlace (x, y);
    if (! studio.canTakeMidi (trackId))
    {
        arrange.setDropPreview (std::nullopt);   // (not over an instrument track: new tracks, as before)
        return;
    }
    arrange.setDropPreview (ArrangeView::DropPreview { trackId, beat, draggedMidi->length, draggedMidi->name, draggedMidi->tracks - 1, draggedMidi->notes });
}

void MainView::fileDragExit (const juce::StringArray&)
{
    draggedMidi.reset();
    arrange.setDropPreview (std::nullopt);
}

void MainView::importMidiFiles (const juce::Array<juce::File>& files, bool newSong, double atBeat, int ontoTrackId)
{
    // Into this song: the file's tempo, or the song's? (Only asked when they differ;
    // a new song always takes the file's.)
    if (! newSong && ! files.isEmpty())
    {
        juce::String error;
        if (const auto midi = pr7s::readMidiFile (files.getFirst(), error);
            midi && (std::abs (midi->bpm - studio.getProject().bpm) > 0.005 || midi->tempoChanges.size() > 1))
        {
            askMidiTempo (files.getFirst(), midi->bpm, [safe = juce::Component::SafePointer<MainView> (this), files, atBeat, ontoTrackId] (int result)
            {
                // (1: match, 2: keep, 0: cancel)
                if (safe != nullptr && result != 0)
                    safe->importMidiFilesNow (files, false, atBeat, result == 1, ontoTrackId);
            });
            return;
        }
    }
    importMidiFilesNow (files, newSong, atBeat, false, ontoTrackId);
}

void MainView::importMidiFilesNow (const juce::Array<juce::File>& files, bool newSong, double atBeat, bool matchTempo, int ontoTrackId)
{
    // The first into a new song if asked (its tempo and signature); the others into the song, every track of each a new track.
    juce::StringArray problems;
    auto first = true;
    for (const auto& file : files)
    {
        juce::String error;
        if (studio.importMidi (file, newSong && first, atBeat, error, matchTempo && first, first ? ontoTrackId : 0) == 0)
            problems.add (file.getFileName() + ": " + error);
        else
            first = false;
    }
    if (! problems.isEmpty())
        juce::AlertWindow::showMessageBoxAsync (juce::MessageBoxIconType::WarningIcon,
                                                problems.size() == 1 ? "Couldn't import the MIDI file" : "Couldn't import every MIDI file",
                                                problems.joinIntoString ("\n"));
}

void MainView::importAudio (const juce::Array<juce::File>& files, int trackId, double atBeat, bool oneTrack, bool fromMediaBay)
{
    const auto now = [safe = juce::Component::SafePointer<MainView> (this), files, trackId, atBeat, oneTrack, fromMediaBay]
                     (const pr7s::AudioImportOptions& options)
    {
        if (safe == nullptr)
            return;
        juce::String error;
        // (0.333.0) From the MediaBay or the rack with LINK TEMPO on: loops placed in time with the song.
        safe->studio.importAudio (files, trackId, atBeat, error, oneTrack,
                                  fromMediaBay && safe->studio.getMediaPreviewOptions().linkTempo, &options);
        if (error.isNotEmpty())
            juce::AlertWindow::showMessageBoxAsync (juce::MessageBoxIconType::WarningIcon, "Couldn't import every file", error);
    };
    // (0.346.0) From outside the MediaBay with "ask" on: the Import Options box first (a running app only).
    if (! fromMediaBay && studio.getAskOnAudioImport() && juce::JUCEApplicationBase::getInstance() != nullptr)
    {
        AudioImportPage::show (*this, studio, files, now);
        return;
    }
    now (studio.getAudioImportOptions());
}

void MainView::filesDropped (const juce::StringArray& files, int x, int y)
{
    // A DAWproject: a new song (0.9.13).
    for (const auto& path : files)
        if (path.endsWithIgnoreCase (".dawproject"))
        {
            importDawProject (juce::File (path));
            return;
        }
    // Audio files: on the audio track dropped on (else a new one), at the bar dropped on (else at the playhead).
    juce::Array<juce::File> audio;
    for (const auto& path : files)
        if (pr7s::Studio::isAudioFile (juce::File (path)))
            audio.add (juce::File (path));
    if (! audio.isEmpty())
    {
        // (Snapped as the arrangement snaps, 0.18.1: it was always the bar.)
        const auto place = dropPlace (x, y);
        const auto trackId = place.first;
        const auto at = place.second;
        const auto linked = droppingFromMediaBay;
        if (audio.size() == 1)
            importAudio (audio, trackId, at, true, linked);
        else
        {
            // Several: a track each, or one after another (a menu where they were dropped, not a question box).
            juce::PopupMenu menu;
            menu.addSectionHeader ("IMPORT " + juce::String (audio.size()) + " AUDIO FILES");
            menu.addItem (1, "A track each");
            menu.addItem (2, "One after another on one track");
            menu.showMenuAsync (juce::PopupMenu::Options().withTargetScreenArea (juce::Rectangle<int> (x, y, 1, 1) + getScreenPosition()),
                                [safe = juce::Component::SafePointer<MainView> (this), audio, trackId, at, linked] (int chosen)
                                {
                                    if (safe != nullptr && chosen != 0)
                                        safe->importAudio (audio, trackId, at, chosen == 2, linked);
                                });
        }
    }

    // MIDI (0.18.1): onto the instrument track it's dropped on, where it was shown while dragged
    // (snapped as the arrangement snaps); not over one: new tracks, at that place (else bar 1).
    draggedMidi.reset();
    arrange.setDropPreview (std::nullopt);
    const auto inArrange = arrange.getLocalPoint (this, juce::Point<int> (x, y));
    auto [trackId, atBeat] = dropPlace (x, y);
    if (! arrange.getLocalBounds().contains (inArrange))
        atBeat = 0.0;
    juce::Array<juce::File> midi;
    for (const auto& path : files)
        if (path.endsWithIgnoreCase (".mid") || path.endsWithIgnoreCase (".midi"))
            midi.add (juce::File (path));
    if (! midi.isEmpty())
        importMidiFiles (midi, false, atBeat, studio.canTakeMidi (trackId) ? trackId : 0);
}

//==============================================================================
void MainView::exportMix()
{
    if (studio.isExporting() || studio.getEngine().isRecording() || exportPage != nullptr)
        return;
    auto* page = new Windows::ExportPage (studio);
    exportPage = page;
    juce::DialogWindow::LaunchOptions options;
    // (0.52.1, the owner asked) Twice the size, or as big as the screen allows (the page at its tallest: ~600 px).
    options.content.setOwned (new ScaledPage (std::unique_ptr<juce::Component> (page), ScaledPage::scaleFor (*this, page->getWidth(), 760)));
    options.dialogTitle = "Paragon PR7-S: Export the mix";
    options.dialogBackgroundColour = juce::Colour (0xff0c0a0d);
    options.useNativeTitleBar = true;
    options.resizable = false;
    options.componentToCentreAround = this;
    options.launchAsync();

    auto close = [page]
    {
        if (auto* dialog = page->findParentComponentOfClass<juce::DialogWindow>())
            dialog->exitModalState (0);   // deleted once its click is over
    };
    page->onCancel = close;
    page->onExport = [this, close] (const pr7s::Studio::ExportOptions& chosen)
    {
        close();
        // The chooser after the page has gone (never opened inside a closing box's click: 0.9.7).
        juce::MessageManager::callAsync ([safe = juce::Component::SafePointer<MainView> (this), chosen]
        {
            if (safe != nullptr)
                safe->chooseExportFile (chosen);
        });
    };
    page->onExportBatch = [this, close] (const pr7s::Studio::ExportBatch& batch)
    {
        close();
        juce::MessageManager::callAsync ([safe = juce::Component::SafePointer<MainView> (this), batch]
        {
            if (safe != nullptr)
                safe->chooseExportFolder (batch);
        });
    };
}

void MainView::chooseExportFolder (const pr7s::Studio::ExportBatch& batch)
{
    // (0.51.0) Several files: a folder (beside the song: its Mixdown folder, as the manual's).
    const auto song = studio.getFile();
    const auto start = song != juce::File() ? song.getParentDirectory().getChildFile ("Mixdown")
                                            : juce::File::getSpecialLocation (juce::File::userDocumentsDirectory);
    start.createDirectory();
    chooser = std::make_unique<juce::FileChooser> ("Export the channels into...", start);
    chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectDirectories,
                          [safe = juce::Component::SafePointer<MainView> (this), batch] (const juce::FileChooser& fc)
                          {
                              const auto folder = fc.getResult();
                              if (folder != juce::File())
                                  juce::MessageManager::callAsync ([safe, batch, folder]
                                  {
                                      if (safe != nullptr)
                                          safe->writeExportBatch (folder, batch);
                                  });
                          });
}

void MainView::writeExportBatch (const juce::File& folder, const pr7s::Studio::ExportBatch& batch)
{
    const auto song = studio.getFile();
    const auto base = song != juce::File() ? song.getFileNameWithoutExtension() : juce::String ("Mix");
    juce::String error;
    std::vector<juce::File> written;
    const auto ok = studio.exportBatch (folder, base, batch, error, &written);
    const auto cancelled = studio.wasRenderCancelled();
    studio.endProgress();
    if (! ok && ! cancelled)
        juce::AlertWindow::showMessageBoxAsync (juce::MessageBoxIconType::WarningIcon, "Couldn't export",
                                                error.isNotEmpty() ? error : "Couldn't write into " + folder.getFullPathName());
    else if (ok)
        juce::AlertWindow::showMessageBoxAsync (juce::MessageBoxIconType::NoIcon, "Exported",
                                                juce::String ((int) written.size()) + (written.size() == 1 ? " file" : " files") + " in " + folder.getFullPathName());
}

void MainView::exportMidiFile()
{
    if (studio.isExporting() || exportPage != nullptr)
        return;
    auto* page = new MidiExportPage (studio);
    juce::DialogWindow::LaunchOptions options;
    options.content.setOwned (new ScaledPage (std::unique_ptr<juce::Component> (page), ScaledPage::scaleFor (*this, page->getWidth(), page->getHeight())));
    options.dialogTitle = "Paragon PR7-S: Export a MIDI file";
    options.dialogBackgroundColour = juce::Colour (0xff0c0a0d);
    options.useNativeTitleBar = true;
    options.resizable = false;
    options.componentToCentreAround = this;
    options.launchAsync();
    auto close = [page]
    {
        if (auto* dialog = page->findParentComponentOfClass<juce::DialogWindow>())
            dialog->exitModalState (0);
    };
    page->onCancel = close;
    page->onExport = [this, close] (const pr7s::MidiExportOptions& chosen)
    {
        close();
        juce::MessageManager::callAsync ([safe = juce::Component::SafePointer<MainView> (this), chosen]
        {
            if (safe == nullptr)
                return;
            const auto song = safe->studio.getFile();
            const auto start = song != juce::File() ? song.withFileExtension (".mid")
                                                    : juce::File::getSpecialLocation (juce::File::userDocumentsDirectory).getChildFile ("Song.mid");
            safe->chooser = std::make_unique<juce::FileChooser> ("Export a MIDI file", start, "*.mid");
            safe->chooser->launchAsync (juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::warnAboutOverwriting,
                                        [safe, chosen] (const juce::FileChooser& fc)
                                        {
                                            const auto file = fc.getResult();
                                            if (safe == nullptr || file == juce::File())
                                                return;
                                            juce::String error;
                                            if (! pr7s::writeMidiFile (safe->studio.getProject(), chosen, file.withFileExtension (".mid"), error))
                                                juce::AlertWindow::showMessageBoxAsync (juce::MessageBoxIconType::WarningIcon, "Couldn't export", error);
                                        });
        });
    };
}

void MainView::chooseExportFile (const pr7s::Studio::ExportOptions& chosen)
{
    {
        // Where: beside the song, named after it.
        const auto song = studio.getFile();
        // (0.200.0) The extension the file type's: .wav, .flac or .mp3.
        const auto extension = chosen.extension();
        const auto start = song != juce::File() ? song.withFileExtension (extension)
                         : juce::File::getSpecialLocation (juce::File::userDocumentsDirectory).getChildFile ("Mix" + extension);
        chooser = std::make_unique<juce::FileChooser> ("Export the mix", start, "*" + extension);
        chooser->launchAsync (juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::warnAboutOverwriting,
                              [safe = juce::Component::SafePointer<MainView> (this), chosen] (const juce::FileChooser& fc)
                              {
                                  const auto file = fc.getResult();
                                  // (After the chooser has gone: the render's loop isn't run inside its callback.)
                                  if (file != juce::File())
                                      juce::MessageManager::callAsync ([safe, chosen, file]
                                      {
                                          if (safe != nullptr)
                                              safe->writeExport (file.withFileExtension (chosen.extension()), chosen);
                                      });
                              });
    }
}

void MainView::renderInPlaceNow (bool ask)
{
    // Alt+R (0.31.0): as last time, of the range if there is one, else the selected parts, else the
    // selected tracks (only the cycle's stretch while CYCLE is on: renderInPlace narrows them).
    std::vector<pr7s::Studio::RenderSource> sources;
    if (arrange.getSelectedParts().empty() || (arrange.getRange() && ! arrange.getRange()->isEmpty()))
    {
        for (const auto id : studio.getSelectedTracks())
            if (const auto* t = studio.getProject().findTrack (id); t != nullptr && ! t->isChannel() && ! t->parts.empty())
            {
                auto end = 0.0;
                for (const auto& part : t->parts)
                    end = juce::jmax (end, part.end());
                sources.push_back ({ id, 0.0, end, true });
            }
    }
    else
    {
        for (const auto id : arrange.getSelectedParts())
            if (const auto at = studio.findPart (id))
            {
                const auto& p = studio.getProject().findTrack (at->first)->parts[(size_t) at->second];
                sources.push_back ({ at->first, p.start, p.end(), false });
            }
    }
    renderInPlace (sources, ask);
}

std::vector<pr7s::Studio::RenderSource> MainView::narrowedSources (std::vector<pr7s::Studio::RenderSource> sources) const
{
    // (0.31.0, the owner asked) Whole tracks asked for, with a range set: the range (its tracks, its stretch);
    // else with CYCLE on: only the cycle's stretch of each. Parts asked for stay as they are.
    const auto anyWhole = std::any_of (sources.begin(), sources.end(), [] (const auto& s) { return s.wholeTrack; });
    if (! anyWhole)
        return sources;
    const auto& project = studio.getProject();
    if (const auto& range = arrange.getRange(); range && ! range->isEmpty())
    {
        std::vector<pr7s::Studio::RenderSource> ranged;
        for (const auto id : range->trackIds)
            if (const auto* t = project.findTrack (id); t != nullptr && ! t->isChannel() && ! t->parts.empty())
                ranged.push_back ({ id, range->start, range->end, false });
        return ranged;
    }
    // (0.52.1, the owner's report) Still a whole track, only rendered over the cycle: the choices for the
    // original (disable, hide, remove) stay offered. They were greyed out while CYCLE was on.
    if (project.loopOn && project.loopEnd > project.loopStart)
        for (auto& s : sources)
            if (s.wholeTrack)
                s = { s.trackId, project.loopStart, project.loopEnd, true };
    return sources;
}

juce::String MainView::renderWarning (const std::vector<pr7s::Studio::RenderSource>& sources) const
{
    // A whole track rendered over the cycle only, with parts outside it: disabling or removing it silences those.
    const auto& project = studio.getProject();
    for (const auto& s : sources)
        if (s.wholeTrack)
            if (const auto* t = project.findTrack (s.trackId))
                for (const auto& p : t->parts)
                    if (! p.muted && (p.start < s.start - 1.0e-9 || p.end() > s.end + 1.0e-9))
                    {
                        // Bars as they're numbered on the ruler (from 1); the cycle's end bar is the last one in it.
                        const auto map = project.signatures();
                        const auto first = map.barAt (s.start) + 1, last = juce::jmax (first, map.barAt (s.end - 0.01) + 1);
                        return "CYCLE is on: only bar" + (first == last ? " " + juce::String (first) : "s " + juce::String (first) + " to " + juce::String (last))
                             + " will be rendered. " + t->name + " has parts outside the cycle: disabling or removing the track silences them too. "
                               "Turn CYCLE off to render all of it.";
                    }
    // (0.77.0) A stretch (a range, parts): the track is disabled and hidden after all, so what's outside goes silent too.
    for (const auto& s : sources)
        if (! s.wholeTrack)
            if (const auto* t = project.findTrack (s.trackId))
                for (const auto& p : t->parts)
                {
                    if (p.muted)
                        continue;
                    const auto covered = std::any_of (sources.begin(), sources.end(), [&] (const auto& o)
                    {
                        return o.trackId == t->id && p.start >= o.start - 1.0e-9 && p.end() <= o.end + 1.0e-9;
                    });
                    if (! covered)
                        return t->name + " has parts outside what's rendered: the track is muted, disabled and hidden afterwards, "
                                         "so they go silent too (VISIBILITY and ENABLE TRACK bring it back).";
                }
    return {};
}

void MainView::renderInPlace (std::vector<pr7s::Studio::RenderSource> sources, bool ask)
{
    sources = narrowedSources (std::move (sources));
    if (sources.empty() || studio.isExporting() || studio.getEngine().isRecording() || renderPage != nullptr)
        return;
    if (! ask)
    {
        render (sources, Windows::RenderPage::keptOptions (studio.getSettings()));
        return;
    }
    auto* page = new Windows::RenderPage (studio, sources.front().wholeTrack);
    page->setWarning (renderWarning (sources));
    renderPage = page;
    juce::DialogWindow::LaunchOptions options;
    options.content.setOwned (page);
    options.dialogTitle = "Paragon PR7-S: Render in Place";
    options.dialogBackgroundColour = juce::Colour (0xff0c0a0d);
    options.useNativeTitleBar = true;
    options.resizable = false;
    options.componentToCentreAround = this;
    options.launchAsync();
    auto close = [page]
    {
        if (auto* dialog = page->findParentComponentOfClass<juce::DialogWindow>())
            dialog->exitModalState (0);   // deleted once its click is over
    };
    page->onCancel = close;
    page->onRender = [this, close, sources] (const pr7s::Studio::RenderOptions& chosen)
    {
        close();
        // After the page has gone (its click is over).
        juce::MessageManager::callAsync ([safe = juce::Component::SafePointer<MainView> (this), sources, chosen]
        {
            if (safe != nullptr)
                safe->render (sources, chosen);
        });
    };
}

void MainView::render (const std::vector<pr7s::Studio::RenderSource>& sources, const pr7s::Studio::RenderOptions& options)
{
    juce::MouseCursor::showWaitCursor();
    juce::String error;
    const auto made = studio.renderInPlace (sources, options, error);
    juce::MouseCursor::hideWaitCursor();
    if (error.isNotEmpty())
        juce::AlertWindow::showMessageBoxAsync (juce::MessageBoxIconType::WarningIcon,
                                                made.empty() ? "Nothing rendered" : "Not everything was rendered", error);
}

void MainView::openSeparateStems (int partId)
{
    StemsPage::show (*this, studio, partId, [safe = juce::Component::SafePointer<MainView> (this), partId] (const pr7s::StemOptions& options)
    {
        // (After the page's window has gone: the separation holds the screen's thread in the progress box.)
        juce::MessageManager::callAsync ([safe, partId, options]
        {
            if (safe == nullptr)
                return;
            juce::String error;
            const auto ids = safe->separateStemsNow (partId, options, error);
            if (ids.empty() && error != "Cancelled.")
                juce::AlertWindow::showMessageBoxAsync (juce::MessageBoxIconType::InfoIcon, "Separate Stems", "Not separated: " + error);
        });
    });
}

std::vector<int> MainView::separateStemsNow (int partId, const pr7s::StemOptions& options, juce::String& error)
{
    studio.setProgressStage (0.0, 1.0, "Separating the stems (the vocals take the longest)");
    const auto ids = studio.separateStems (partId, options, error);
    studio.endProgress();
    // (0.278.0) Then the vocals and bass through ORACLE onto MIDI tracks under their stems.
    if (! ids.empty() && options.toMidi)
    {
        studio.setProgressStage (0.0, 1.0, "The stems to MIDI");
        juce::String problem;
        studio.stemsToMidi (ids[0], problem);
        studio.endProgress();
    }
    return ids;
}

void MainView::writeExport (const juce::File& file, const pr7s::Studio::ExportOptions& options)
{
    // As Render in Place (0.13.1): on a thread of its own behind the progress
    // box, the screen carrying on; CANCEL stops it at its next block. (It had
    // a window of its own whose CANCEL waited for the thread on the screen's
    // thread: an instrument rendering offline that waited for the screen
    // never let it stop, and after 10 s the thread was killed mid-block.)
    studio.setProgressStage (0.0, 1.0, "Exporting the mix");
    juce::String error;
    const auto written = studio.exportMix (file, options, error);
    const auto cancelled = studio.wasRenderCancelled();
    studio.endProgress();
    if (! written && ! cancelled)
        juce::AlertWindow::showMessageBoxAsync (juce::MessageBoxIconType::WarningIcon, "Couldn't export",
                                                error.isNotEmpty() ? error : "Couldn't write " + file.getFullPathName() + " (is the disk full?)");
}

//==============================================================================
void MainView::openInstrumentWindow (int trackId)
{
    if (auto existing = instrumentWindows.find (trackId); existing != instrumentWindows.end())
    {
        existing->second->toFront (true);
        return;
    }
    auto* instance = studio.getEngine().getInstrument (trackId);
    const auto* track = studio.getProject().findTrack (trackId);
    if (instance == nullptr || track == nullptr || ! studio.hasEditor (instance))
        return;
    auto window = std::make_unique<Windows::Instrument> (track->name, *instance, studio.getSettings());
    window->onKey = [this] (const juce::KeyPress& key) { return keyPressed (key); };   // (the studio's keys work there too)
    // Closed after its own click has finished (a window can't delete itself mid-click).
    window->onClose = [safe = juce::Component::SafePointer<MainView> (this), trackId]
    {
        juce::MessageManager::callAsync ([safe, trackId] { if (safe != nullptr) safe->instrumentWindows.erase (trackId); });
    };
    // (0.130.0) Auto-save asks a plug-in for its settings again once its window has been open.
    studio.notePluginWindow (instance, true);
    window->onGone = [this, instance] { studio.notePluginWindow (instance, false); };
    instrumentWindows[trackId] = std::move (window);
}

void MainView::openSettings()
{
    if (settingsWindow != nullptr)
    {
        settingsWindow->toFront (true);
        return;
    }
    settingsWindow = std::make_unique<Windows::Settings> (studio, [this] { toggleSpanAllScreens(); },
                                                          [this] { return isSpanningAllScreens(); });
    settingsWindow->onClose = [safe = juce::Component::SafePointer<MainView> (this)]
    {
        juce::MessageManager::callAsync ([safe] { if (safe != nullptr) safe->settingsWindow.reset(); });
    };
}

void MainView::whenSongCanGo (std::function<void()> then)
{
    if (! studio.isModified())
    {
        then();
        return;
    }
    juce::AlertWindow::showYesNoCancelBox (juce::MessageBoxIconType::QuestionIcon, "Save the song?",
                                           "This song has changes that aren't saved.", "Save", "Don't save", "Cancel", nullptr,
                                           juce::ModalCallbackFunction::create ([safe = juce::Component::SafePointer<MainView> (this), then] (int result)
    {
        if (safe == nullptr || result == 0)
            return;
        if (result == 2)
        {
            then();
            return;
        }
        // (After the box has gone: a chooser opened inside its answer closes with it on Windows, 0.9.7.)
        juce::MessageManager::callAsync ([safe, then]
        {
            if (safe != nullptr)
                safe->saveProject ([then] (bool saved) { if (saved) then(); });
        });
    }));
}

void MainView::openSong (const juce::File& file)
{
    juce::String problems;
    if (! studio.open (file, problems))
        juce::AlertWindow::showMessageBoxAsync (juce::MessageBoxIconType::WarningIcon, "Couldn't open the song",
                                                file.getFullPathName() + " isn't a Paragon PR7-S song (or is from a newer version).");
    else if (problems.isNotEmpty())
        reportMissing (problems);
}

void MainView::reportMissing (const juce::String& problems)
{
    // (0.71.0, the owner asked) What's missing listed, with the choice to take it out of the song.
    // (0.348.0) FIND THEM... when recordings are missing: a folder chosen and searched for them.
    const auto canRemove = ! studio.getMissing().empty();
    const auto canFind = ! studio.getMissingRecordingNames().isEmpty();
    const auto message = "These aren't on this computer. Tracks without their instrument and clips without their "
                         "recording are silent, and the sound goes past missing effects, until they're found:\n\n" + problems
                         + (canFind ? "\n\nFIND THEM... asks for a folder and looks for the recordings in it and every folder inside it, by their file names." : "")
                         + (canRemove ? "\n\nREMOVE THEM takes them out of the song: the missing effects' slots emptied, the clips "
                                        "without their recording deleted, and a track without its instrument given the studio's synth "
                                        "(its parts kept). KEEP THEM leaves the song as it is (for when they're installed)." : "");
    const auto title = "Some instruments, effects or recordings are missing";
    if (! canRemove)
    {
        juce::AlertWindow::showMessageBoxAsync (juce::MessageBoxIconType::WarningIcon, title, message);
        return;
    }
    auto* box = new FamilyAlertWindow (title, message, juce::MessageBoxIconType::WarningIcon);
    if (canFind)
        box->addButton ("Find them...", 2, juce::KeyPress (juce::KeyPress::returnKey));
    box->addButton ("Remove them", 1);
    box->addButton ("Keep them", 0, juce::KeyPress (juce::KeyPress::escapeKey));
    box->enterModalState (true, juce::ModalCallbackFunction::create ([safe = juce::Component::SafePointer<MainView> (this)] (int result)
    {
        if (safe == nullptr)
            return;
        if (result == 1)
            safe->studio.removeMissing();
        else if (result == 2)   // (never a chooser from inside the box's own answer: 0.9.7)
            juce::MessageManager::callAsync ([safe] { if (safe != nullptr) safe->findMissingRecordings(); });
    }), true);
}

void MainView::findMissingRecordings()
{
    if (studio.getMissingRecordingNames().isEmpty())
    {
        juce::AlertWindow::showMessageBoxAsync (juce::MessageBoxIconType::InfoIcon, "No missing recordings",
                                                "Every recording this song plays is where it should be.");
        return;
    }
    const auto song = studio.getFile();
    const auto start = song != juce::File() ? song.getParentDirectory()
                                            : juce::File::getSpecialLocation (juce::File::userDocumentsDirectory);
    chooser = std::make_unique<juce::FileChooser> ("The folder to look in for the missing recordings", start);
    chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectDirectories,
                          [safe = juce::Component::SafePointer<MainView> (this)] (const juce::FileChooser& fc)
                          {
                              const auto folder = fc.getResult();
                              if (folder != juce::File())
                                  juce::MessageManager::callAsync ([safe, folder]
                                  {
                                      if (safe != nullptr)
                                          safe->searchForMissing (folder);
                                  });
                          });
}

void MainView::searchForMissing (const juce::File& folder)
{
    // The folders walked on a thread of their own (a whole drive can take a while); a box with CANCEL meanwhile.
    const auto names = studio.getMissingRecordingNames();
    if (names.isEmpty() || ! folder.isDirectory())
        return;
    missingSearch.reset();
    auto* box = new FamilyAlertWindow ("Looking for the recordings",
                                       "Looking in " + folder.getFullPathName() + " and every folder inside it for "
                                       + juce::String (names.size()) + (names.size() == 1 ? " recording..." : " recordings..."),
                                       juce::MessageBoxIconType::NoIcon);
    box->addButton ("Cancel", 0, juce::KeyPress (juce::KeyPress::escapeKey));
    missingSearchBox = box;
    box->enterModalState (true, juce::ModalCallbackFunction::create ([safe = juce::Component::SafePointer<MainView> (this)] (int)
    {
        if (safe != nullptr)
            safe->missingSearch.reset();   // (cancelled, or done: the job's answer already taken)
    }), true);
    missingSearch = std::make_unique<paragon::updates::Job<pr7s::Studio::FoundFiles>> (
        [folder, names] (const std::atomic<bool>& cancelled) { return pr7s::Studio::lookForRecordings (folder, names, &cancelled); },
        [safe = juce::Component::SafePointer<MainView> (this)] (pr7s::Studio::FoundFiles found)
        {
            if (safe == nullptr)
                return;
            if (auto* box = safe->missingSearchBox.getComponent())
                box->exitModalState (1);
            const auto result = safe->studio.useFoundRecordings (found);
            juce::MessageManager::callAsync ([safe, result] { if (safe != nullptr) safe->showFoundRecordings (result); });
        });
}

void MainView::showFoundRecordings (const pr7s::Studio::FoundRecordings& result)
{
    juce::String message;
    if (result.found > 0)
        message << "Found " << result.found << (result.found == 1 ? " recording" : " recordings") << ":\n" << result.notes.joinIntoString ("\n");
    if (! result.stillMissing.isEmpty())
        message << (message.isNotEmpty() ? "\n\n" : "") << "Still missing:\n" << result.stillMissing.joinIntoString ("\n");
    if (result.stillMissing.isEmpty())
    {
        juce::AlertWindow::showMessageBoxAsync (juce::MessageBoxIconType::InfoIcon, "Every recording found", message);
        return;
    }
    auto* box = new FamilyAlertWindow (result.found > 0 ? "Some recordings found" : "The recordings weren't in that folder", message,
                                       juce::MessageBoxIconType::WarningIcon);
    box->addButton ("Look in another folder...", 2, juce::KeyPress (juce::KeyPress::returnKey));
    box->addButton ("Remove the rest", 1);
    box->addButton ("Keep them", 0, juce::KeyPress (juce::KeyPress::escapeKey));
    box->enterModalState (true, juce::ModalCallbackFunction::create ([safe = juce::Component::SafePointer<MainView> (this)] (int answer)
    {
        if (safe == nullptr)
            return;
        if (answer == 1)
            safe->studio.removeMissing();
        else if (answer == 2)
            juce::MessageManager::callAsync ([safe] { if (safe != nullptr) safe->findMissingRecordings(); });
    }), true);
}

void MainView::toggleMediaBay()
{
    // (0.332.0, the owner: clicking back to the studio and opening the MediaBay again lost the search) The window is
    // kept for the song's life and only hidden: its search, filters, results and selection stay. F5 hides it when
    // it's the window in front, else brings it to the front.
    const auto keepPlace = [this]
    {
        if (auto* settings = studio.getSettings(); settings != nullptr && mediaBayWindow != nullptr)
            settings->setValue ("mediaBayWindow", mediaBayWindow->getWindowStateAsString());
    };
    if (mediaBayWindow != nullptr)
    {
        if (mediaBayWindow->isVisible() && mediaBayWindow->isActiveWindow())
        {
            mediaBayWindow->getPage().stop();
            keepPlace();
            mediaBayWindow->setVisible (false);
        }
        else
        {
            mediaBayWindow->setVisible (true);
            mediaBayWindow->toFront (true);
        }
        return;
    }
    mediaBayWindow = std::make_unique<MediaBayWindow> (studio);
    mediaBayWindow->onClose = [this, keepPlace]
    {
        if (mediaBayWindow == nullptr)
            return;
        mediaBayWindow->getPage().stop();
        keepPlace();
        mediaBayWindow->setVisible (false);
    };
    mediaBayWindow->getPage().onUse = [this] (const juce::File& file) { useMedia (file); };
    // Where it was last time, else centred on the studio.
    auto* settings = studio.getSettings();
    if (settings != nullptr && settings->containsKey ("mediaBayWindow"))
        mediaBayWindow->restoreWindowStateFromString (settings->getValue ("mediaBayWindow"));
    else
        mediaBayWindow->centreAroundComponent (this, mediaBayWindow->getWidth(), mediaBayWindow->getHeight());
    mediaBayWindow->setVisible (true);
}

bool MainView::isMediaBayShown() const noexcept
{
    return mediaBayWindow != nullptr && mediaBayWindow->isVisible();
}

void MainView::useMedia (const juce::File& file)
{
    const auto type = pr7s::mediaTypeOf (file);
    if (! type)
        return;
    const auto at = studio.getEngine().getPosition();
    switch (*type)
    {
        case pr7s::MediaType::audio: importAudio ({ file }, 0, at, true, true); break;
        case pr7s::MediaType::midi: importMidiFilesNow ({ file }, false, at, false, 0); break;
        case pr7s::MediaType::trackPreset:
        {
            juce::String error;
            if (TrackActions::addTrackFrom (studio, file, error) == 0 || error.isNotEmpty())
                juce::AlertWindow::showMessageBoxAsync (juce::MessageBoxIconType::WarningIcon, "Track preset", error.isNotEmpty() ? error : "Couldn't read " + file.getFileName() + ".");
            break;
        }
        case pr7s::MediaType::pluginPreset:
        {
            // (0.24.0: a track with the plug-in and the preset: an instrument track, or an FX channel.)
            juce::String error;
            if (studio.addTrackFromPluginPreset (file, error) == 0)
                juce::AlertWindow::showMessageBoxAsync (juce::MessageBoxIconType::WarningIcon, "VST preset", error);
            break;
        }
        case pr7s::MediaType::song:
            whenSongCanGo ([safe = juce::Component::SafePointer<MainView> (this), file] { if (safe != nullptr) safe->openSong (file); });
            break;
    }
}

void MainView::mediaDropped (const juce::StringArray& files, int x, int y)
{
    // Audio and MIDI land as files dragged in from the system do (on the track under them,
    // snapped); presets and songs are used as a double-click would.
    juce::StringArray soundAndMidi;
    for (const auto& path : files)
    {
        const auto type = pr7s::mediaTypeOf (juce::File (path));
        if (type == pr7s::MediaType::audio || type == pr7s::MediaType::midi)
            soundAndMidi.add (path);
        else if (type == pr7s::MediaType::trackPreset && trackUnder (x, y) != 0)
        {
            // (0.22.0, the manual's Applying Track Presets: onto a track of its kind, applied to it;
            // a track of another kind: a new track, as below the track list.)
            juce::String error;
            if (! TrackActions::loadPresetFrom (studio, trackUnder (x, y), juce::File (path), error))
                useMedia (juce::File (path));
        }
        else if (type == pr7s::MediaType::pluginPreset && trackUnder (x, y) != 0)
        {
            // (0.24.0: onto a track: its instrument, or its effects; refused (another kind of track): a new track.)
            juce::String error;
            if (! studio.applyPluginPreset (trackUnder (x, y), juce::File (path), error))
                useMedia (juce::File (path));
        }
        else if (type)
            useMedia (juce::File (path));
    }
    if (! soundAndMidi.isEmpty())
    {
        const juce::ScopedValueSetter<bool> fromMediaBay (droppingFromMediaBay, true);
        filesDropped (soundAndMidi, x, y);
    }
}

bool MainView::isInterestedInDragSource (const SourceDetails& details)
{
    const auto description = details.description.toString();
    return description.startsWith ("mediabay:") || MediaRack::isRackDescription (description);
}

void MainView::itemDragEnter (const SourceDetails& details)
{
    fileDragEnter (MediaBayPage::filesFromDragDescription (details.description.toString()), details.localPosition.x, details.localPosition.y);
}

void MainView::itemDragMove (const SourceDetails& details)
{
    fileDragMove (MediaBayPage::filesFromDragDescription (details.description.toString()), details.localPosition.x, details.localPosition.y);
}

void MainView::itemDragExit (const SourceDetails& details)
{
    fileDragExit (MediaBayPage::filesFromDragDescription (details.description.toString()));
}

void MainView::itemDropped (const SourceDetails& details)
{
    if (rackDropped (details.description.toString(), details.localPosition.x, details.localPosition.y))
        return;
    mediaDropped (MediaBayPage::filesFromDragDescription (details.description.toString()), details.localPosition.x, details.localPosition.y);
}

//==============================================================================
int MainView::trackUnder (int x, int y) const
{
    // The track list's rows line up with the arrangement's, so either's x will do.
    const auto inArrange = arrange.getLocalPoint (this, juce::Point<int> (x, y));
    const auto inList = trackList.getLocalPoint (this, juce::Point<int> (x, y));
    const auto overList = trackList.getLocalBounds().contains (inList);
    if ((! arrange.getLocalBounds().contains (inArrange) && ! overList) || inArrange.y < Timeline::rulerHeight
        || inArrange.y < 0 || inArrange.y >= arrange.getHeight())
        return 0;
    return arrange.trackAtY ((float) inArrange.y);
}

bool MainView::rackDropped (const juce::String& description, int x, int y)
{
    juce::ignoreUnused (x, y);
    if (! MediaRack::isRackDescription (description))
        return false;
    // An instrument: a new instrument track; an effect: a new FX channel (the manual's
    // Adding VST Instruments / Effects to Projects, dragged onto the track list or event display).
    juce::String error;
    if (const auto instrument = MediaRack::instrumentFor (studio, description))
    {
        if (studio.addTrack (*instrument, &error) == 0 || error.isNotEmpty())
            juce::AlertWindow::showMessageBoxAsync (juce::MessageBoxIconType::WarningIcon, "Couldn't load the instrument", error);
    }
    else if (const auto effect = MediaRack::effectFor (studio, description))
    {
        if (studio.addFxChannel (&*effect, &error) == 0)
            juce::AlertWindow::showMessageBoxAsync (juce::MessageBoxIconType::WarningIcon, "Couldn't load the effect", error);
    }
    return true;
}

void MainView::toggleRightZone()
{
    setRightZoneShown (! rightZoneShown);
}

void MainView::setRightZoneShown (bool shown)
{
    rightZoneShown = shown;
    if (shown && mediaRack == nullptr)
    {
        mediaRack = std::make_unique<MediaRack> (studio);
        mediaRack->onUseFile = [this] (const juce::File& file) { useMedia (file); };
        addChildComponent (*mediaRack);
    }
    if (mediaRack != nullptr)
    {
        if (! shown)
            mediaRack->stop();
        mediaRack->setVisible (shown);
    }
    if (auto* settings = studio.getSettings())
        settings->setValue ("rightZoneShown", shown);
    resized();
}

void MainView::setRightZoneWidth (int width)
{
    rightZoneWidth = juce::jlimit (MediaRack::minimumWidth, MediaRack::maximumWidth, width);
    if (auto* settings = studio.getSettings())
        settings->setValue ("rightZoneWidth", rightZoneWidth);
    resized();
}

MainView::RightZoneEdge::RightZoneEdge (MainView& ownerToUse) : owner (ownerToUse)
{
    setMouseCursor (juce::MouseCursor::LeftRightResizeCursor);
    setRepaintsOnMouseActivity (true);
    setTooltip ("Drag to make the Media rack wider or narrower");
}

void MainView::RightZoneEdge::paint (juce::Graphics& g)
{
    const auto bounds = getLocalBounds().toFloat();
    const auto lit = isMouseOverOrDragging();
    ParagonColours::setFill (g, lit ? ParagonColours::accent : ParagonColours::panelEdge, bounds.withSizeKeepingCentre (lit ? 2.0f : 1.0f, bounds.getHeight()));
    g.fillRect (bounds.withSizeKeepingCentre (lit ? 2.0f : 1.0f, bounds.getHeight()));
}

void MainView::RightZoneEdge::mouseDown (const juce::MouseEvent&)
{
    widthAtDown = owner.getRightZoneWidth();
}

void MainView::RightZoneEdge::mouseDrag (const juce::MouseEvent& event)
{
    owner.setRightZoneWidth (widthAtDown - event.getDistanceFromDragStartX());
}

void MainView::openLineIdeas (std::vector<int> chordEvents, bool buildSection)
{
    // (0.74.0) IDEAS is the composer's second tab. On the chord track's chords when it has some (the chosen
    // ones), else on the composer's own. BUILD SECTION: the composer's COMPOSE tab, where SECTION and BUILD are.
    auto spans = studio.getLineChords (chordEvents);
    openComposer();
    auto& suite = composerWindow->getSuite();
    if (buildSection)
    {
        if (! spans.empty())
            suite.getComposer().setFromChordTrack (true);
        suite.showTab (ComposerSuite::Tab::compose);
        return;
    }
    suite.showIdeas (std::move (spans));
}

void MainView::openStrip (int busId)
{
    // (0.248.0) The CHANNEL STRIP window: one, moved to another channel as the EQ's.
    if (stripWindow != nullptr)
    {
        stripWindow->getEditor().setBus (busId);
        stripWindow->toFront (true);
        return;
    }
    stripWindow = std::make_unique<StripWindow> (studio, busId);
    stripWindow->onClose = [this] { juce::MessageManager::callAsync ([safe = juce::Component::SafePointer<MainView> (this)] { if (safe != nullptr) safe->stripWindow.reset(); }); };
    stripWindow->centreAroundComponent (this, stripWindow->getWidth(), stripWindow->getHeight());
    stripWindow->setVisible (true);
}

void MainView::openEq (int busId)
{
    if (eqWindow != nullptr)
    {
        eqWindow->getEditor().setBus (busId);
        eqWindow->toFront (true);
        return;
    }
    eqWindow = std::make_unique<EqWindow> (studio, busId);
    eqWindow->onClose = [this] { juce::MessageManager::callAsync ([safe = juce::Component::SafePointer<MainView> (this)] { if (safe != nullptr) safe->eqWindow.reset(); }); };
    eqWindow->centreAroundComponent (this, eqWindow->getWidth(), eqWindow->getHeight());
    eqWindow->setVisible (true);
}

void MainView::openBlueprints()
{
    if (blueprintsWindow != nullptr)
    {
        blueprintsWindow->getPage().refreshList();
        blueprintsWindow->toFront (true);
        return;
    }
    blueprintsWindow = std::make_unique<BlueprintsWindow> (studio);
    blueprintsWindow->onClose = [this]
    {
        juce::MessageManager::callAsync ([safe = juce::Component::SafePointer<MainView> (this)]
        {
            if (safe != nullptr)
                safe->blueprintsWindow.reset();
        });
    };
    blueprintsWindow->centreAroundComponent (this, blueprintsWindow->getWidth(), blueprintsWindow->getHeight());
    blueprintsWindow->setVisible (true);
}

//==============================================================================
// FIND THE SECTIONS (0.306.0)
void MainView::findSections()
{
    const auto run = [safe = juce::Component::SafePointer<MainView> (this)]
    {
        if (safe == nullptr)
            return;
        juce::String report;
        const auto found = safe->studio.findSongSectionsDraft (report);
        juce::AlertWindow::showMessageBoxAsync (found > 0 ? juce::MessageBoxIconType::InfoIcon : juce::MessageBoxIconType::WarningIcon,
                                                found > 0 ? "Sections found" : "No sections found", report);
    };
    const auto& sections = studio.getSongSections();
    if (sections.blocks.empty() || sections.draft)
    {
        run();
        return;
    }
    juce::AlertWindow::showOkCancelBox (juce::MessageBoxIconType::QuestionIcon, "Find the sections",
                                        "The SECTIONS row's blocks are replaced by the ones found (a draft: CANCEL puts these back). The music isn't moved.",
                                        "Find them", "Cancel", nullptr,
                                        juce::ModalCallbackFunction::create ([run] (int result) { if (result != 0) run(); }));
}

void MainView::acceptSections (std::optional<bool> keepOwnNotes)
{
    if (! studio.isSectionsDraft())
        return;
    const auto accept = [safe = juce::Component::SafePointer<MainView> (this)] (bool keep)
    {
        if (safe == nullptr)
            return;
        juce::String report;
        if (safe->studio.acceptSongSections (keep, report) && safe->isShowing())
            juce::AlertWindow::showMessageBoxAsync (juce::MessageBoxIconType::InfoIcon, "Sections accepted", report);
    };
    if (keepOwnNotes.has_value())
    {
        accept (*keepOwnNotes);
        return;
    }
    auto* box = new FamilyAlertWindow ("Accept the sections",
                                       "The song's key and each section's chords are read from your riffs, repeats are linked, and each section keeps its riff for the Architect.\n\n"
                                       "When a section's chords change later, should your own tracks' notes follow them?",
                                       juce::MessageBoxIconType::NoIcon);
    box->addButton ("Accept: my tracks keep their notes", 1, juce::KeyPress (juce::KeyPress::returnKey));
    box->addButton ("Accept: my tracks follow the chords", 2);
    box->addButton ("Cancel", 0, juce::KeyPress (juce::KeyPress::escapeKey));
    box->enterModalState (true, juce::ModalCallbackFunction::create ([accept] (int result)
    {
        if (result != 0)
            accept (result == 1);
    }), true);
}

void MainView::openKeyCheck()
{
    if (keyCheckWindow != nullptr)
    {
        keyCheckWindow->toFront (true);
        return;
    }
    keyCheckWindow = std::make_unique<KeyCheckWindow> (studio);
    keyCheckWindow->onClose = [this]
    {
        juce::MessageManager::callAsync ([safe = juce::Component::SafePointer<MainView> (this)]
        {
            if (safe != nullptr)
            {
                safe->keyCheckWindow.reset();
                safe->keyEditor.setKeyMarks (nullptr);
            }
        });
    };
    // A row clicked: its part in the MIDI editor with the note selected (a chord: the playhead to it).
    keyCheckWindow->getPage().onShowIssue = [this] (const pr7s::KeyIssue& issue)
    {
        if (issue.kind == pr7s::KeyIssue::Kind::chord)
        {
            studio.setPosition (issue.beat);
            return;
        }
        const auto* track = studio.getProject().findTrack (issue.trackId);
        if (track == nullptr)
            return;
        for (int i = 0; i < (int) track->parts.size(); ++i)
            if (track->parts[(size_t) i].id == issue.partId)
            {
                arrange.select (issue.trackId, i);
                openKeyEditor();
                studio.dispatchPendingMessages();
                keyEditor.selectNotes ({ issue.noteIndex });
                studio.setPosition (issue.beat);
                return;
            }
    };
    // While it's open the MIDI editor rings the notes outside the key (its own colours are the velocities).
    // (Worked out once per change of the song or the key chosen: the guess reads every note.)
    keyEditor.setKeyMarks ([this, version = juce::uint64 (-1), chosen = std::optional<pr7s::Key>(), keys = pr7s::KeyAt()] () mutable
    {
        const auto now = keyCheckWindow != nullptr ? keyCheckWindow->getPage().getChosenKey() : std::nullopt;
        if (keys == nullptr || version != studio.getContentVersion() || chosen != now)
        {
            keys = studio.getKeyCheckKeys (now);   // (0.190.0: the guess shared, a track click doesn't redo it)
            version = studio.getContentVersion();
            chosen = now;
        }
        return keys;
    });
    keyCheckWindow->getPage().onKeyChange = [this] { keyEditor.repaint(); };
    keyCheckWindow->centreAroundComponent (this, keyCheckWindow->getWidth(), keyCheckWindow->getHeight());
    keyCheckWindow->setVisible (true);
}

void MainView::openProgressions()
{
    if (progressionsWindow != nullptr)
    {
        progressionsWindow->toFront (true);
        return;
    }
    progressionsWindow = std::make_unique<ProgressionsWindow> (studio);
    progressionsWindow->onClose = [this] { juce::MessageManager::callAsync ([safe = juce::Component::SafePointer<MainView> (this)] { if (safe != nullptr) safe->progressionsWindow.reset(); }); };
    progressionsWindow->getPage().onIdeas = [this] (std::vector<int> events) { openLineIdeas (std::move (events)); };
    progressionsWindow->centreAroundComponent (this, progressionsWindow->getWidth(), progressionsWindow->getHeight());
    progressionsWindow->setVisible (true);
}

void MainView::openComposer()
{
    if (composerWindow != nullptr)
    {
        // (0.176.0) Kept since it was last closed (hidden, its timers idle): shown again, not built again. Building it
        // and taking it down each time was the lag the owner felt opening and closing it.
        composerWindow->getPage().startOverIfNewSong();   // (0.206.0: another song since: its own ARCHITECT)
        if (! composerWindow->isVisible())
        {
            aimComposerAtArrangement();   // (0.263.0: the block chosen in the arrangement, else the one at the playhead)
            composerWindow->getPage().aimAtSectionsRow();   // (its block gone: the first not built, as a fresh one)
            composerWindow->setVisible (true);
        }
        composerWindow->toFront (true);
        return;
    }
    composerWindow = std::make_unique<ComposerWindow> (studio);
    composerWindow->getPage().getSelectedParts = [this] { return arrange.getSelectedParts(); };   // (0.75.0: + MY RIFF)
    composerWindow->getPage().onLearnMyBand = [this] { openBandRecord(); };   // (0.82.0)
    composerWindow->getPage().onOpenMixer = [this]   // (0.76.0) the mixer in its window, in front of the composer
    {
        if (! isMixerInWindow())
            setMixerInWindow (true);
        if (! isMixerOpen())
            openMixer();
        if (auto* w = getMixerWindow())
            w->toFront (true);
    };
    composerWindow->onClose = [this]
    {
        // (0.176.0) Hidden, kept for the next opening (showHubAlone still takes it down with the song's tools).
        juce::MessageManager::callAsync ([safe = juce::Component::SafePointer<MainView> (this)]
        {
            if (safe != nullptr && safe->composerWindow != nullptr)
                safe->composerWindow->setVisible (false);
        });
    };
    aimComposerAtArrangement();
    composerWindow->getPage().aimAtSectionsRow();   // (0.93.0: a song with a SECTIONS row: its first block not built yet)
    composerWindow->centreAroundComponent (this, composerWindow->getWidth(), composerWindow->getHeight());
    composerWindow->setVisible (true);
}

void MainView::aimComposerAtArrangement()
{
    // (0.263.0, the owner: working on the bridge, closing ARCHITECT and going to the verse opened it on the bridge
    // again) Opening ARCHITECT: the SECTIONS block the playhead is in (a click on a block puts it at its start), else
    // the block chosen. Neither: it stays where it was (or, the first time, the first block not built).
    if (composerWindow == nullptr)
        return;
    const auto& blocks = studio.getSongSections().blocks;
    if (blocks.empty() || studio.isArrangeOnly())   // (0.320.0) arrange only: the blocks are labels
        return;
    auto index = pr7s::sectionAt (studio.getSongSectionPlaces(), studio.getEngine().getPosition());
    if (! juce::isPositiveAndBelow (index, (int) blocks.size()))
        index = arrange.getSelectedSection();
    if (! juce::isPositiveAndBelow (index, (int) blocks.size()))
        return;
    auto& page = composerWindow->getPage();
    if (page.getTargetBlock() != blocks[(size_t) index].id)
        page.targetSection (blocks[(size_t) index].id);
}

void MainView::openSectionInComposer (int index)
{
    const auto& blocks = studio.getSongSections().blocks;
    if (! juce::isPositiveAndBelow (index, (int) blocks.size()) || studio.isArrangeOnly())
        return;
    openComposer();
    if (composerWindow == nullptr)
        return;
    composerWindow->getSuite().showTab (ComposerSuite::Tab::compose);
    composerWindow->getPage().targetSection (blocks[(size_t) index].id);
    composerWindow->toFront (true);
}

void MainView::openBandRecord()
{
    // (0.82.0) LEARN MY BAND: read the band's record into review songs; OPEN asks to save this song first.
    if (bandRecordWindow != nullptr)
    {
        bandRecordWindow->toFront (true);
        return;
    }
    bandRecordWindow = std::make_unique<BandRecordWindow> (studio);
    bandRecordWindow->getPage().onOpenSong = [this] (const juce::File& file)
    {
        whenSongCanGo ([safe = juce::Component::SafePointer<MainView> (this), file] { if (safe != nullptr) safe->openSong (file); });
    };
    bandRecordWindow->onClose = [this] { juce::MessageManager::callAsync ([safe = juce::Component::SafePointer<MainView> (this)] { if (safe != nullptr) safe->bandRecordWindow.reset(); }); };
    bandRecordWindow->centreWithSize (1400, 860);
    bandRecordWindow->setVisible (true);
}

void MainView::toggleTempoEditor()
{
    if (tempoEditorWindow != nullptr)
    {
        tempoEditorWindow = nullptr;
        return;
    }
    auto window = std::make_unique<TempoEditorWindow> (studio, studio.getSettings());
    window->onClose = [safe = juce::Component::SafePointer<MainView> (this)]
    {
        juce::MessageManager::callAsync ([safe] { if (safe != nullptr) safe->tempoEditorWindow = nullptr; });
    };
    // Keys it doesn't use are the studio's (Space plays, Ctrl+T closes it...).
    window->getEditor().onOtherKey = [safe = juce::Component::SafePointer<MainView> (this)] (const juce::KeyPress& key)
    {
        if (safe == nullptr)
            return false;
        if (key.getModifiers().isCommandDown() && (key.getKeyCode() == 'T' || key.getKeyCode() == 't'))
        {
            juce::MessageManager::callAsync ([safe] { if (safe != nullptr) safe->tempoEditorWindow = nullptr; });
            return true;
        }
        return safe->keyPressed (key);
    };
    window->getEditor().onEditSignature = [safe = juce::Component::SafePointer<MainView> (this)] (int bar, bool adding)
    {
        if (safe != nullptr)
            safe->arrange.editSignature (bar, adding);
    };
    tempoEditorWindow = std::move (window);
}

void MainView::toggleAutomationPanel()
{
    if (automationWindow != nullptr)
    {
        automationWindow = nullptr;
        return;
    }
    auto window = std::make_unique<AutomationPanelWindow> (studio);
    window->onClose = [safe = juce::Component::SafePointer<MainView> (this)]
    {
        juce::MessageManager::callAsync ([safe] { if (safe != nullptr) safe->automationWindow = nullptr; });
    };
    automationWindow = std::move (window);
}

void MainView::insertSignatureAtCursor()
{
    arrange.editSignature (studio.getProject().signatures().barAt (studio.getEngine().getPosition()), true);
}

void MainView::toggleMarkersWindow (bool openOnly)
{
    if (markersWindow != nullptr)
    {
        if (openOnly)
            markersWindow->toFront (true);
        else
            markersWindow = nullptr;
        return;
    }
    auto window = std::make_unique<MarkersWindow> (studio);
    window->onClose = [safe = juce::Component::SafePointer<MainView> (this)]
    {
        juce::MessageManager::callAsync ([safe] { if (safe != nullptr) safe->markersWindow = nullptr; });
    };
    window->getPage().onOtherKey = [this] (const juce::KeyPress& k) { return keyPressed (k); };
    markersWindow = std::move (window);
    markersWindow->toFront (true);
}

void MainView::toggleEditHistory (bool openOnly)
{
    if (historyWindow != nullptr)
    {
        if (openOnly)
            historyWindow->toFront (true);
        else
            historyWindow = nullptr;
        return;
    }
    auto window = std::make_unique<HistoryWindow> (studio);
    window->onClose = [safe = juce::Component::SafePointer<MainView> (this)]
    {
        juce::MessageManager::callAsync ([safe] { if (safe != nullptr) safe->historyWindow = nullptr; });
    };
    window->getPage().onOtherKey = [this] (const juce::KeyPress& k) { return keyPressed (k); };
    historyWindow = std::move (window);
    historyWindow->toFront (true);
}

void MainView::openTempoDetection (int partId)
{
    if (tempoDetectionWindow == nullptr)
    {
        auto window = std::make_unique<TempoDetectionWindow> (studio, [this] { return arrange.getSelectedParts(); });
        window->onClose = [safe = juce::Component::SafePointer<MainView> (this)]
        {
            juce::MessageManager::callAsync ([safe] { if (safe != nullptr) safe->tempoDetectionWindow = nullptr; });
        };
        tempoDetectionWindow = std::move (window);
    }
    tempoDetectionWindow->toFront (true);
    juce::ignoreUnused (partId);   // (the panel analyses the selected part when ANALYZE is clicked, as the manual's)
}

void MainView::toggleAudioAlignment()
{
    if (alignmentWindow != nullptr)
    {
        alignmentWindow = nullptr;
        return;
    }
    auto window = std::make_unique<AudioAlignmentWindow> (studio,
        [this] { return arrange.getSelectedParts(); },
        [this] { return arrange.getRange(); });
    window->onClose = [safe = juce::Component::SafePointer<MainView> (this)]
    {
        juce::MessageManager::callAsync ([safe] { if (safe != nullptr) safe->alignmentWindow = nullptr; });
    };
    alignmentWindow = std::move (window);
}

void MainView::openVariAudio (int partId)
{
    if (auto* open = dynamic_cast<VariAudioWindow*> (variAudioWindow.get()))
    {
        open->getEditor().setPart (partId);
        open->toFront (true);
        return;
    }
    auto window = std::make_unique<VariAudioWindow> (studio, partId);
    window->getEditor().onOtherKey = [safe = juce::Component::SafePointer<MainView> (this)] (const juce::KeyPress& key)
    {
        return safe != nullptr && safe->keyPressed (key);
    };
    window->onClose = [safe = juce::Component::SafePointer<MainView> (this)]
    {
        juce::MessageManager::callAsync ([safe] { if (safe != nullptr) safe->variAudioWindow = nullptr; });
    };
    // (0.35.0) After Generate Harmony Voices: the editor on the first voice.
    window->getEditor().onOpenPart = [safe = juce::Component::SafePointer<MainView> (this)] (int id) { if (safe != nullptr) safe->openVariAudio (id); };
    variAudioWindow = std::move (window);
}

void MainView::openDrumMapSetup()
{
    if (drumMapWindow != nullptr)
    {
        drumMapWindow->toFront (true);
        return;
    }
    // (Its maps are the song's: with none yet, the GM Map to start from, or the Hub's default when built in.)
    if (studio.getProject().drumMaps.empty())
    {
        const auto start = pr7s::DrumMap::builtIn (studio.getDefaultDrumMap());
        studio.addDrumMap (start ? *start : pr7s::DrumMap::gm());
    }
    auto window = std::make_unique<DrumMapWindow> (studio, [safe = juce::Component::SafePointer<MainView> (this)]
    {
        if (safe == nullptr)
            return 0;
        if (const auto id = safe->keyEditor.getTrackId(); id != 0)
            return id;
        return safe->studio.getSelectedTrack();
    });
    window->onClose = [safe = juce::Component::SafePointer<MainView> (this)]
    {
        juce::MessageManager::callAsync ([safe] { if (safe != nullptr) safe->drumMapWindow = nullptr; });
    };
    drumMapWindow = std::move (window);
}

void MainView::openHub()
{
    if (hubWindow != nullptr)
    {
        hubWindow->toFront (true);
        return;
    }
    auto window = std::make_unique<HubWindow> (studio);
    // Centred on the middle screen (the owner's three: Windows' own centring
    // put it on the main display, the left one): the screen under the studio
    // window's centre (it spans them all), else under the middle of all of them.
    {
        const auto* top = getTopLevelComponent();
        const auto centre = top != nullptr && top->isShowing() ? top->getScreenBounds().getCentre()
                                                               : Windows::allScreensArea().getCentre();
        if (const auto* display = juce::Desktop::getInstance().getDisplays().getDisplayForPoint (centre))
        {
            window->setCentrePosition (display->userArea.getCentre());
            // (0.325.0, the owner) It opens maximised on that screen. Its restore size stays the old centred one.
            // Not in the tests (no JUCEApplication): their windows keep sizes they can click in.
            if (juce::JUCEApplicationBase::getInstance() != nullptr)
                window->setFullScreen (true);
        }
    }
    auto& hub = window->getHub();
    hub.setKeyCommands (&keyMap);   // (HUMANIZE's key, 0.20.1)
    const auto closeHub = [safe = juce::Component::SafePointer<MainView> (this)]
    {
        juce::MessageManager::callAsync ([safe]
        {
            if (safe == nullptr)
                return;
            safe->hubWindow.reset();
            if (safe->atHub)   // (0.85.3) a song chosen in the Hub: the studio comes back with it
                safe->showStudioAgain();
        });
    };
    // (0.85.3) The Hub's X: with the studio hidden (its own X brought you here), the program ends;
    // opened over a song (HUB), it only closes.
    window->onClose = [safe = juce::Component::SafePointer<MainView> (this), closeHub]
    {
        if (safe != nullptr && safe->atHub && safe->onQuit)
            safe->whenSongCanGo ([safe] { if (safe != nullptr && safe->onQuit) safe->onQuit(); });
        else
            closeHub();
    };
    hub.onOpen = [this, closeHub] (const juce::File& file)
    {
        whenSongCanGo ([this, file, closeHub] { openSong (file); closeHub(); });
    };
    hub.onTemplate = [this, closeHub] (const juce::File& file)
    {
        whenSongCanGo ([this, file, closeHub]
        {
            juce::String problems;
            if (! studio.newFromTemplate (file, problems))
                juce::AlertWindow::showMessageBoxAsync (juce::MessageBoxIconType::WarningIcon, "Couldn't open the template", file.getFullPathName());
            closeHub();
        });
    };
    hub.onCreate = [this, closeHub] (const juce::String& name)
    {
        whenSongCanGo ([this, name, closeHub]
        {
            juce::String error;
            if (! studio.getLibrary().usesDefaultLocation())
                startNewSong();
            else if (! studio.createSong (name, error))
                juce::AlertWindow::showMessageBoxAsync (juce::MessageBoxIconType::WarningIcon, "Couldn't create the song", error);
            closeHub();
        });
    };
    hub.onChooseFile = [this, closeHub]
    {
        chooser = std::make_unique<juce::FileChooser> ("Open a song", studio.getLibrary().getDefaultLocation(),
                                                       juce::String ("*") + pr7s::Project::fileExtension);
        chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles, [this, closeHub] (const juce::FileChooser& fc)
        {
            if (fc.getResult().existsAsFile())
                whenSongCanGo ([this, file = fc.getResult(), closeHub] { openSong (file); closeHub(); });
        });
    };
    hub.onSettings = [this] { openSettings(); };
    hub.onSaveTemplate = [this] { saveAsTemplate(); };   // (0.78.2)
    // CHECK FOR UPDATES (0.296.0): after an update "UPDATED TO x" once; else a quiet check when it's due.
    hub.onInstallUpdate = [this] (const juce::File& unpacked, const juce::String& version) { installUpdate (unpacked, version); };
    hub.onRestartForUpdates = [this] { restartForUpdates(); };   // (0.323.0)
    hubWindow = std::move (window);
    hub.showJustInstalled();
    if (! hub.isShowingUpdates())
        hub.checkForUpdatesIfDue();
}

void MainView::checkForUpdates()
{
    openHub();
    if (auto* window = dynamic_cast<HubWindow*> (hubWindow.get()))
        window->getHub().checkForUpdates (false);
}

void MainView::installUpdate (const juce::File& unpacked, const juce::String& version)
{
    namespace up = paragon::updates;
    const auto app = juce::File::getSpecialLocation (juce::File::currentExecutableFile);
    const auto appFolder = app.getParentDirectory();
    const auto found = up::findFileNamed (unpacked, app.getFileName());
    if (! found.existsAsFile())
    {
        pr7s::SessionLog::note ("Update: " + unpacked.getFullPathName() + " has no " + app.getFileName());
        juce::AlertWindow::showMessageBoxAsync (juce::MessageBoxIconType::WarningIcon, "The update can't be installed",
                                                "The downloaded zip doesn't hold " + app.getFileName() + ". Nothing was changed.");
        unpacked.revealToUser();
        return;
    }
    if (! up::canWriteTo (appFolder))
    {
        // (Program Files, or another folder Windows guards: the studio can't change itself there.)
        pr7s::SessionLog::note ("Update: can't write in " + appFolder.getFullPathName() + "; the files shown to copy by hand");
        juce::AlertWindow::showMessageBoxAsync (juce::MessageBoxIconType::InfoIcon, "Copy the new version by hand",
            "The studio can't change files in its own folder (" + appFolder.getFullPathName() + "): Windows guards folders "
            "like Program Files. The new version " + version + " is unpacked in the folder that opens now: quit the studio, "
            "copy everything in it over the studio's folder, and start it again. (Unzipping it to your Desktop or Documents "
            "instead lets UPDATE NOW do this for you next time.)");
        found.getParentDirectory().revealToUser();
        return;
    }
    whenSongCanGo ([safe = juce::Component::SafePointer<MainView> (this), app, appFolder, found, version]
    {
        if (safe == nullptr)
            return;
        const auto folder = Hub::studioUpdateSource().downloadFolder;
        up::HelperPlan plan;
        // The unpacked zip over the studio's folder: the program, the libraries, the Backline's .vst3 folders.
        // They're free once we've quit (the helper waits for that); a DAW elsewhere holding PR7-K, PR7-D or
        // PR7-G open would keep those files: the helper's log names what it couldn't copy.
        // (0.326.0, the owner) A Backline plug-in the studio finds outside its own folder (their plug-in drive)
        // isn't copied beside the studio again: the UPDATES page updates that copy where it is.
        auto& host = safe->studio.getPluginHost();
        juce::Array<juce::File> elsewhere;
        for (const auto& t : host.getKnownPlugins().getTypes())
            if (t.pluginFormatName == "VST3")
                elsewhere.add (pr7s::vst3BundleOf (t.fileOrIdentifier));
        for (const auto& t : host.getFoundBackline())
            elsewhere.add (pr7s::vst3BundleOf (t.fileOrIdentifier));
        for (const auto& f : host.pluginFolders())
            if (juce::File::isAbsolutePath (f))
                for (const auto& child : juce::File (f).findChildFiles (juce::File::findFilesAndDirectories, false, "Paragon PR7-*.vst3"))
                elsewhere.add (child);
        juce::StringArray leftOut;
        plan.copies = pr7s::studioUpdateCopies (found.getParentDirectory(), appFolder, elsewhere, leftOut);
        if (! leftOut.isEmpty())
            pr7s::SessionLog::note ("Update: not copied beside the studio (found elsewhere): " + leftOut.joinIntoString (", "));
        // (0.323.0) Plug-in updates waiting for the studio to close go with it, after the studio's own files.
        for (const auto& copy : pr7s::PendingUpdates (safe->studio.getSettings()).takeForHelper())
            plan.copies.push_back (copy);
        plan.waitForPid = up::currentProcessId();
        plan.thenStart = app;
        plan.log = folder.getChildFile ("update log.txt");
        juce::String error;
        juce::File script;
        if (! up::startHelper (plan, folder, error, &script))
        {
            pr7s::SessionLog::note ("Update: the helper didn't start (" + error + ")");
            juce::AlertWindow::showMessageBoxAsync (juce::MessageBoxIconType::WarningIcon, "The update can't be installed", error);
            return;
        }
        pr7s::SessionLog::note ("Update: installing " + version + " from " + found.getParentDirectory().getFullPathName()
                                + " into " + appFolder.getFullPathName() + " (" + script.getFullPathName() + "); quitting");
        if (auto* settings = safe->studio.getSettings())
        {
            settings->setValue ("updateJustInstalled", version);
            settings->saveIfNeeded();
        }
        if (safe->onQuit)
            safe->onQuit();
    });
}

void MainView::restartForUpdates()
{
    namespace up = paragon::updates;
    whenSongCanGo ([safe = juce::Component::SafePointer<MainView> (this)]
    {
        if (safe == nullptr)
            return;
        pr7s::PendingUpdates pending (safe->studio.getSettings());
        up::HelperPlan plan;
        plan.copies = pending.takeForHelper();
        if (plan.copies.empty())
            return;
        const auto folder = Hub::studioUpdateSource().downloadFolder;
        folder.createDirectory();
        plan.waitForPid = up::currentProcessId();
        plan.thenStart = juce::File::getSpecialLocation (juce::File::currentExecutableFile);
        plan.log = folder.getChildFile ("update log.txt");
        juce::String error;
        juce::File script;
        if (! up::startHelper (plan, folder, error, &script))
        {
            auto list = pending.get();   // (not handed after all)
            for (auto& p : list)
                pending.add ({ p.name, p.version, p.staged, p.bundle, false });
            pr7s::SessionLog::note ("Update: the helper didn't start (" + error + ")");
            juce::AlertWindow::showMessageBoxAsync (juce::MessageBoxIconType::WarningIcon, "The updates can't be put in place", error);
            return;
        }
        pr7s::SessionLog::note ("Update: " + juce::String ((int) plan.copies.size()) + " plug-in update(s) handed to "
                                + script.getFullPathName() + "; restarting");
        if (safe->onQuit)
            safe->onQuit();
    });
}

void MainView::closeToHub()
{
    whenSongCanGo ([safe = juce::Component::SafePointer<MainView> (this)]
    {
        if (safe == nullptr)
            return;
        if (safe->studio.getEngine().isPlaying() || safe->studio.getEngine().isRecording())
            safe->studio.stop();
        safe->studio.newProject (false);   // (the song closes: what's left is empty, unchanged; no track loaded for nothing)
        safe->showHubAlone();
    });
}

void MainView::showHubAlone()
{
    // The song's tool windows close (they'd float over the Hub with nothing behind them); the
    // MIDI editor's, the mixer's and the pads' own windows hide and come back with the studio.
    for (auto* w : { &keysWindow, &tempoEditorWindow, &drumMapWindow, &automationWindow, &alignmentWindow, &variAudioWindow,
                     &tempoDetectionWindow, &markersWindow, &historyWindow })
        w->reset();
    progressionsWindow.reset();
    keyCheckWindow.reset();
    blueprintsWindow.reset();
    composerWindow.reset();
    bandRecordWindow.reset();
    eqWindow.reset();
    stripWindow.reset();
    mediaBayWindow.reset();
    for (auto* zone : zones())
        if (zone->window != nullptr)
            zone->window->setVisible (false);
    atHub = true;
    if (auto* top = getTopLevelComponent(); top != nullptr && top != this)
        top->setVisible (false);
    openHub();
}

void MainView::showStudioAgain()
{
    atHub = false;
    if (studio.getProject().tracks.empty() && studio.getFile() == juce::File())
        studio.newProject();   // (0.113.0: closed to the Hub with no track: back with the usual new song)
    if (auto* top = getTopLevelComponent(); top != nullptr && top != this)
    {
        top->setVisible (true);
        top->toFront (true);
    }
    for (auto* zone : zones())
        if (zone->window != nullptr && zone->open && zone->inWindow)
            zone->window->setVisible (true);
    grabKeyboardFocus();
}

void MainView::saveAsTemplate()
{
    auto* box = new FamilyAlertWindow ("Save as Template", "A name for the template (the Hub lists it under TEMPLATES):", juce::MessageBoxIconType::NoIcon);
    box->addTextEditor ("name", studio.getFile() != juce::File() ? studio.getFile().getFileNameWithoutExtension() : juce::String ("My template"));
    box->addButton ("Save", 1, juce::KeyPress (juce::KeyPress::returnKey));
    box->addButton ("Save as the default", 2);   // (0.78.2: every new song starts from it)
    box->addButton ("Cancel", 0, juce::KeyPress (juce::KeyPress::escapeKey));
    box->enterModalState (true, juce::ModalCallbackFunction::create ([box, safe = juce::Component::SafePointer<MainView> (this)] (int result)
    {
        if (safe == nullptr || result == 0)
            return;
        juce::String error;
        const auto name = box->getTextEditorContents ("name");
        if (! safe->studio.saveAsTemplate (name, error))
        {
            juce::AlertWindow::showMessageBoxAsync (juce::MessageBoxIconType::WarningIcon, "Couldn't save the template", error);
            return;
        }
        if (result == 2)
            safe->studio.getLibrary().setDefaultTemplate (pr7s::ProjectLibrary::templateFolder()
                                                              .getChildFile (juce::File::createLegalFileName (name.trim()) + pr7s::Project::fileExtension));
        if (auto* hubWindow = dynamic_cast<HubWindow*> (safe->hubWindow.get()))
            hubWindow->getHub().refreshTemplates();
    }), true);
}

void MainView::openKeyCommands()
{
    if (keysWindow != nullptr)
    {
        keysWindow->toFront (true);
        return;
    }
    auto window = std::make_unique<KeyCommandsWindow> (keyMap);
    window->onClose = [safe = juce::Component::SafePointer<MainView> (this)]
    {
        juce::MessageManager::callAsync ([safe] { if (safe != nullptr) safe->keysWindow.reset(); });
    };
    keysWindow = std::move (window);
}

void MainView::openPlugins()
{
    if (pluginsWindow != nullptr)
    {
        pluginsWindow->toFront (true);
        return;
    }
    pluginsWindow = std::make_unique<Windows::Plugins> (studio);
    pluginsWindow->onClose = [safe = juce::Component::SafePointer<MainView> (this)]
    {
        juce::MessageManager::callAsync ([safe] { if (safe != nullptr) safe->pluginsWindow.reset(); });
    };
}

//==============================================================================
bool MainView::isSpanningAllScreens() const
{
    // Wider than the widest screen: across more than one.
    auto widest = 0;
    for (const auto& display : juce::Desktop::getInstance().getDisplays().displays)
        widest = juce::jmax (widest, juce::roundToInt (display.userBounds.getWidth()));
    const auto* window = getTopLevelComponent();
    return window != nullptr && juce::Desktop::getInstance().getDisplays().displays.size() > 1 && window->getWidth() > widest + 50;
}

void MainView::toggleSpanAllScreens()
{
    auto* window = dynamic_cast<juce::ResizableWindow*> (getTopLevelComponent());
    if (window == nullptr)
        return;
    auto* settings = studio.getSettings();
    if (isSpanningAllScreens())
    {
        // Back where it was before (else the middle of the main screen).
        const auto before = settings != nullptr ? settings->getValue ("mainWindowOneScreen") : juce::String();
        if (before.isEmpty() || ! window->restoreWindowStateFromString (before))
            window->centreWithSize (1500, 900);
        return;
    }
    if (settings != nullptr)
        settings->setValue ("mainWindowOneScreen", window->getWindowStateAsString());
    window->setFullScreen (false);   // (maximized fills one screen only)
    auto area = Windows::allScreensArea();
    if (auto* peer = window->getPeer())
        if (const auto frame = peer->getFrameSizeIfPresent())
            area = frame->subtractedFrom (area);   // the title bar and edges inside it too
    window->setBounds (area);
}

void MainView::toggleInfoLine()
{
    infoLineShown = ! infoLineShown;
    if (auto* settings = studio.getSettings())
        settings->setValue ("infoLineShown", infoLineShown);
    resized();
}
