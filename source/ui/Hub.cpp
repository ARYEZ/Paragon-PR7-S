#include "Hub.h"
#include "ui/InstrumentsPage.h"
#include "ui/TrackTypeColours.h"
#include "ui/ComposerTracksPage.h"
#include "ui/GrooveFoldersPage.h"
#include "engine/DrumMaps.h"
#include "engine/SessionLog.h"
#include "ui/ProgressBox.h"

#include "ui/Finish.h"
#include "ui/Logo.h"
#include "ui/ParagonLookAndFeel.h"
#include "ui/Pearl.h"

namespace
{
    const auto onyx = juce::Colour (0xff0c0a0d);
    const auto panelColour = juce::Colour (0xff120e13);
    juce::Font font (float size) { return ParagonLookAndFeel::textFont (size); }

    void styleKey (juce::TextButton& b)
    {
        b.setColour (juce::TextButton::buttonColourId, juce::Colour (0xff1c1c20));
        b.setColour (juce::TextButton::textColourOffId, ParagonColours::text);
        b.setColour (juce::TextButton::textColourOnId, ParagonColours::accent);
        b.setWantsKeyboardFocus (false);
    }

    void styleToggle (juce::ToggleButton& t)
    {
        t.setColour (juce::ToggleButton::textColourId, ParagonColours::text);
        t.setColour (juce::ToggleButton::tickColourId, ParagonColours::accent);
        t.setColour (juce::ToggleButton::tickDisabledColourId, ParagonColours::textDim);
        t.setWantsKeyboardFocus (false);
    }

    // A small page with a folded corner (a song file), as the list's icon.
    void drawSongIcon (juce::Graphics& g, juce::Rectangle<float> area, juce::Colour colour)
    {
        const auto box = area.withSizeKeepingCentre (area.getHeight() * 0.72f, area.getHeight());
        const auto fold = box.getWidth() * 0.35f;
        juce::Path page;
        page.startNewSubPath (box.getX(), box.getY());
        page.lineTo (box.getRight() - fold, box.getY());
        page.lineTo (box.getRight(), box.getY() + fold);
        page.lineTo (box.getRight(), box.getBottom());
        page.lineTo (box.getX(), box.getBottom());
        page.closeSubPath();
        g.setColour (colour);
        g.fillPath (page);
        g.setColour (onyx);
        g.fillRect (juce::Rectangle<float> (box.getRight() - fold, box.getY(), fold, fold).reduced (0.5f));
        g.setColour (colour.darker (0.3f));
        juce::Path corner;
        corner.addTriangle (box.getRight() - fold, box.getY(), box.getRight() - fold, box.getY() + fold, box.getRight(), box.getY() + fold);
        g.fillPath (corner);
    }
}

//==============================================================================
class Hub::SongList final : public juce::Component,
                            private juce::ListBoxModel
{
public:
    explicit SongList (Hub& h) : hub (h)
    {
        list.setModel (this);
        list.setRowHeight (40);
        list.setColour (juce::ListBox::backgroundColourId, panelColour);
        list.setWantsKeyboardFocus (true);
        addAndMakeVisible (list);
    }

    int getNumRows() override { return (int) hub.items.size(); }

    void paintListBoxItem (int row, juce::Graphics& g, int width, int height, bool selected) override
    {
        if (! juce::isPositiveAndBelow (row, getNumRows()))
            return;
        const auto& item = hub.items[(size_t) row];
        auto area = juce::Rectangle<float> (0.0f, 0.0f, (float) width, (float) height);
        if (item.header)
        {
            g.setColour (juce::Colour (0xff1b1419));
            g.fillRect (area.reduced (0.0f, 2.0f));
            const auto isFolded = hub.folded.contains (item.section);
            juce::Path arrow;
            const auto c = juce::Point<float> (16.0f, area.getCentreY());
            if (isFolded)
                arrow.addTriangle (c.x - 3.0f, c.y - 5.0f, c.x - 3.0f, c.y + 5.0f, c.x + 4.0f, c.y);
            else
                arrow.addTriangle (c.x - 5.0f, c.y - 3.0f, c.x + 5.0f, c.y - 3.0f, c.x, c.y + 4.0f);
            ParagonColours::setFill (g, ParagonColours::accent, arrow.getBounds());
            g.fillPath (arrow);
            g.setFont (ParagonLookAndFeel::titleFont (15.0f));
            ParagonColours::setTextFill (g, ParagonColours::accent, item.section, area.withTrimmedLeft (32.0f), juce::Justification::centredLeft);
            g.drawText (item.section, area.withTrimmedLeft (32.0f), juce::Justification::centredLeft, true);
            return;
        }
        if (selected)
        {
            ParagonColours::setFill (g, ParagonColours::accent.withAlpha (0.22f), area);
            g.fillRect (area);
            ParagonColours::setFill (g, ParagonColours::accent.withAlpha (0.7f), area.withWidth (3.0f), true);
            g.fillRect (area.withWidth (3.0f));
        }
        drawSongIcon (g, area.withX (22.0f).withWidth (20.0f).reduced (0.0f, 10.0f), ParagonColours::text);
        auto text = area.withTrimmedLeft (54.0f).withTrimmedRight (16.0f);
        const auto date = item.file.getLastModificationTime().formatted ("%m/%d/%Y  %I:%M %p");
        g.setColour (ParagonColours::textDim);
        g.setFont (font (13.0f));
        g.drawText (date, text.removeFromRight (170.0f), juce::Justification::centredRight, false);
        const auto paths = hub.studio.getLibrary().showsPaths();
        g.setColour (ParagonColours::text);
        g.setFont (ParagonLookAndFeel::titleFont (17.0f));
        const auto name = item.file.getFileNameWithoutExtension();
        if (paths)
        {
            g.drawText (name, text.removeFromTop (text.getHeight() * 0.58f), juce::Justification::bottomLeft, true);
            g.setColour (ParagonColours::textDim);
            g.setFont (font (11.0f));
            g.drawText (item.file.getParentDirectory().getFullPathName(), text, juce::Justification::topLeft, true);
        }
        else
            g.drawText (name, text, juce::Justification::centredLeft, true);
    }

    void listBoxItemClicked (int row, const juce::MouseEvent& e) override
    {
        if (! juce::isPositiveAndBelow (row, getNumRows()))
            return;
        const auto& item = hub.items[(size_t) row];
        if (item.header)
        {
            // Its title folds or unfolds the section.
            hub.folded.contains (item.section) ? hub.folded.removeString (item.section) : hub.folded.add (item.section);
            hub.refresh();
            return;
        }
        if (e.mods.isPopupMenu())
            hub.showMenu (row);
    }

    void listBoxItemDoubleClicked (int row, const juce::MouseEvent&) override { hub.openItem (row); }
    void returnKeyPressed (int row) override { hub.openItem (row); }
    void selectedRowsChanged (int) override { hub.open.setEnabled (getSelected() >= 0); }

    int getSelected() const
    {
        const auto row = list.getSelectedRow();
        return juce::isPositiveAndBelow (row, (int) hub.items.size()) && ! hub.items[(size_t) row].header ? row : -1;
    }

    void resized() override { list.setBounds (getLocalBounds()); }

    Hub& hub;
    juce::ListBox list;
};

//==============================================================================
Hub::Hub (pr7s::Studio& s) : studio (s)
{
    list = std::make_unique<SongList> (*this);
    addAndMakeVisible (*list);
    for (auto* b : { &projectsTab, &settingsTab, &instrumentsTab, &coloursTab, &composerTracksTab, &grooveFoldersTab, &createEmpty, &chooseFile, &open, &driverPanel, &audioSettings, &checkUpdates, &chooseLocation, &addLocation, &removeLocation })
    {
        styleKey (*b);
        addAndMakeVisible (*b);
    }
    for (auto* t : { &useDefault, &showPaths, &showLocation, &atStart, &autoUpdates })
    {
        styleToggle (*t);
        addAndMakeVisible (*t);
    }
    // DRAG HIGHLIGHT (0.18.2, the owner asked): how strongly a file dragged in lights where it lands.
    dropLabel.setText ("DRAG HIGHLIGHT: how strongly a dragged-in file lights where it will land", juce::dontSendNotification);
    dropLabel.setColour (juce::Label::textColourId, ParagonColours::text);
    dropLabel.setFont (ParagonLookAndFeel::textFont (13.0f));
    addAndMakeVisible (dropLabel);
    dropStrength.setSliderStyle (juce::Slider::LinearBar);
    dropStrength.setRange (10.0, 100.0, 1.0);
    dropStrength.setTextValueSuffix ("%");
    dropStrength.setColour (juce::Slider::trackColourId, ParagonColours::accent);
    dropStrength.setColour (juce::Slider::textBoxTextColourId, ParagonColours::text);
    dropStrength.setColour (juce::Slider::backgroundColourId, juce::Colour (0xff1b171c));   // (the bar's whole length shows)
    dropStrength.setColour (juce::Slider::textBoxOutlineColourId, ParagonColours::panelEdge);
    dropStrength.setValue (studio.getDropHighlight() * 100.0, juce::dontSendNotification);
    dropStrength.onValueChange = [this] { studio.setDropHighlight ((float) dropStrength.getValue() / 100.0f); };
    dropStrength.setTooltip ("10%: a faint wash; 100%: solid. The edge thickens with it");
    addAndMakeVisible (dropStrength);

    // AUTO-SAVE (0.72.0, the owner asked: the choices here).
    drumMapLabel.setText ("DEFAULT DRUM MAP: the one drum tracks get (new drum tracks, the drum editor, songs as they open)", juce::dontSendNotification);
    drumMapLabel.setColour (juce::Label::textColourId, ParagonColours::text);
    drumMapLabel.setFont (ParagonLookAndFeel::textFont (13.0f));
    addAndMakeVisible (drumMapLabel);
    drumMapBox.setTooltip ("AUTOMATIC: the GM Map, or the PR7-D Map on tracks playing PR7-D. Or one map for every song: the GM Map, "
                           "the PR7-D Map, or one in your Drum Maps folder (Documents/Paragon PR7-S/Drum Maps). A track on a map "
                           "of your own keeps it.");
    drumMapBox.onChange = [this]
    {
        const auto i = drumMapBox.getSelectedId() - 1;
        if (juce::isPositiveAndBelow (i, drumMapNames.size()))
            studio.setDefaultDrumMap (drumMapNames[i]);
    };
    refreshDrumMaps();
    addAndMakeVisible (drumMapBox);

    // DEFAULT TEMPLATE (0.78.2, the owner asked): NEW and CREATE EMPTY start from it.
    templateLabel.setText ("DEFAULT TEMPLATE: every new song starts from it (NEW, CREATE EMPTY)", juce::dontSendNotification);
    templateLabel.setColour (juce::Label::textColourId, ParagonColours::text);
    templateLabel.setFont (ParagonLookAndFeel::textFont (13.0f));
    addAndMakeVisible (templateLabel);
    templateBox.setTooltip ("NONE: an empty song, as before. Or one of your templates (Documents/Paragon PR7-S/Templates): its tracks, "
                            "instruments, effects, mixer and settings in every new song, which is still a new song of its own");
    templateBox.onChange = [this]
    {
        const auto i = templateBox.getSelectedId() - 1;
        if (juce::isPositiveAndBelow (i, templateFiles.size()))
            studio.getLibrary().setDefaultTemplate (templateFiles[i]);
    };
    addAndMakeVisible (templateBox);
    saveTemplate.setTooltip ("Saves the song that's open as a template (you name it), ready to choose here");
    saveTemplate.onClick = [this] { if (onSaveTemplate) onSaveTemplate(); };
    addAndMakeVisible (saveTemplate);
    refreshTemplates();

    autoSaveTitle.setText ("AUTO-SAVE", juce::dontSendNotification);
    autoSaveTitle.setFont (ParagonLookAndFeel::titleFont (18.0f));
    autoSaveTitle.setColour (juce::Label::textColourId, ParagonColours::text);
    addAndMakeVisible (autoSaveTitle);
    for (const auto minutes : autoSaveChoices)
        autoSaveBox.addItem (minutes == 0 ? juce::String ("OFF") : "EVERY " + juce::String (minutes) + (minutes == 1 ? " MINUTE" : " MINUTES"), minutes + 1);
    autoSaveBox.setSelectedId (studio.getAutoSaveMinutes() + 1, juce::dontSendNotification);
    if (autoSaveBox.getSelectedId() == 0)
        autoSaveBox.addItem ("EVERY " + juce::String (studio.getAutoSaveMinutes()) + " MINUTES", studio.getAutoSaveMinutes() + 1), autoSaveBox.setSelectedId (studio.getAutoSaveMinutes() + 1, juce::dontSendNotification);
    autoSaveBox.onChange = [this] { studio.setAutoSaveMinutes (autoSaveBox.getSelectedId() - 1); };
    autoSaveBox.setTooltip ("How often a backup copy of the song is written while it has unsaved changes (OFF: never)");
    addAndMakeVisible (autoSaveBox);
    for (const auto copies : keepChoices)
        keepBox.addItem ("KEEP THE NEWEST " + juce::String (copies), copies);
    keepBox.setSelectedId (studio.getAutoSaveKeep(), juce::dontSendNotification);
    if (keepBox.getSelectedId() == 0)
        keepBox.addItem ("KEEP THE NEWEST " + juce::String (studio.getAutoSaveKeep()), studio.getAutoSaveKeep()), keepBox.setSelectedId (studio.getAutoSaveKeep(), juce::dontSendNotification);
    keepBox.onChange = [this] { studio.setAutoSaveKeep (keepBox.getSelectedId()); };
    keepBox.setTooltip ("How many backup copies of each song are kept; older ones are deleted");
    addAndMakeVisible (keepBox);
    showBackups.setTooltip ("Opens the folder the current song's backups go into");
    showBackups.onClick = [this]
    {
        const auto folder = studio.backupFolder();
        folder.createDirectory();
        folder.startAsProcess();
    };
    addAndMakeVisible (showBackups);
    autoSaveNote.setText ("Backups are copies: your song's own file changes only when you SAVE. They go into a Backups folder beside "
                          "the song (Documents/Paragon PR7-S/Backups for a song not saved yet), only while there are unsaved changes, "
                          "never while recording. To go back to one: OPEN it, then SAVE AS.", juce::dontSendNotification);
    autoSaveNote.setColour (juce::Label::textColourId, ParagonColours::textDim);
    autoSaveNote.setJustificationType (juce::Justification::topLeft);
    autoSaveNote.setFont (juce::Font (ParagonLookAndFeel::textFont (12.0f)));
    addAndMakeVisible (autoSaveNote);
    askTypeChange.setToggleState (studio.getAskBeforeTypeChange(), juce::dontSendNotification);
    askTypeChange.setTooltip ("Off: changing the TYPE of a section already built (a chorus from DRIVING to DRONING) builds it again at once, "
                              "keeping the lanes you changed by hand. On: you're asked first");
    askTypeChange.onClick = [this] { studio.setAskBeforeTypeChange (askTypeChange.getToggleState()); };
    addAndMakeVisible (askTypeChange);

    // HUMANIZE (0.20.1).
    for (auto* l : { &humanizeTitle, &humanizeKeyLabel, &humanizeAmountLabel, &humanizeNote })
    {
        l->setColour (juce::Label::textColourId, l == &humanizeNote ? ParagonColours::textDim : ParagonColours::text);
        addAndMakeVisible (*l);
    }
    humanizeTitle.setText ("HUMANIZE", juce::dontSendNotification);
    humanizeTitle.setFont (ParagonLookAndFeel::titleFont (18.0f));
    humanizeAmountLabel.setText ("AMOUNT", juce::dontSendNotification);
    humanizeNote.setText ("The key humanizes the notes selected in the MIDI editor, or every note of the parts selected in "
                          "the arrangement (one undo step). It's the same key as KEYS' MIDI > Humanize; a Stream Deck button can press it.",
                          juce::dontSendNotification);
    humanizeNote.setJustificationType (juce::Justification::topLeft);
    humanizeNote.setFont (juce::Font (ParagonLookAndFeel::textFont (12.0f)));
    for (auto* b : { &humanizeSetKey, &humanizeClearKey })
    {
        b->getProperties().set (ParagonLookAndFeel::pedalButtonProperty, true);
        b->setWantsKeyboardFocus (false);
        addAndMakeVisible (*b);
    }
    humanizeSetKey.setTooltip ("Press SET KEY, then the key (with Ctrl, Alt, Shift as you like). Escape cancels. A key another command had is taken from it");
    humanizeSetKey.onClick = [this] { listenForHumanizeKey(); };
    humanizeClearKey.setTooltip ("No key for Humanize (the MIDI editor's HUMANIZE key still works)");
    humanizeClearKey.onClick = [this] { clearHumanizeKey(); };
    humanizeAmount.setSliderStyle (juce::Slider::LinearBar);
    humanizeAmount.setRange (5.0, 100.0, 1.0);
    humanizeAmount.setTextValueSuffix ("%");
    humanizeAmount.setColour (juce::Slider::trackColourId, ParagonColours::accent);
    humanizeAmount.setColour (juce::Slider::textBoxTextColourId, ParagonColours::text);
    humanizeAmount.setColour (juce::Slider::backgroundColourId, juce::Colour (0xff1b171c));
    humanizeAmount.setColour (juce::Slider::textBoxOutlineColourId, ParagonColours::panelEdge);
    humanizeAmount.setTooltip ("How much the key (and the MIDI editor's HUMANIZE) loosens: 100% is up to 12 ms, 10 velocity and 12% length");
    humanizeAmount.onValueChange = [this] { studio.setHumanizeAmount ((float) humanizeAmount.getValue() / 100.0f); };
    addAndMakeVisible (humanizeAmount);
    humanizeLayers.setTooltip ("On: a palm mute stays a palm mute, a pinch harmonic stays 127 (guitar libraries). Off: for piano or drums");
    humanizeLayers.onClick = [this] { studio.setHumanizeKeepsLayers (humanizeLayers.getToggleState()); };
    addAndMakeVisible (humanizeLayers);
    refreshHumanize();
    projectsTab.setClickingTogglesState (false);
    settingsTab.setClickingTogglesState (false);
    instrumentsTab.setClickingTogglesState (false);
    projectsTab.onClick = [this] { showSettingsPage (false); };
    settingsTab.onClick = [this] { showSettingsPage (true); };
    instrumentsTab.setTooltip ("Each instrument's range, tuning, velocity layers and keyswitches (the Architect writes for them)");
    instrumentsTab.onClick = [this] { showInstrumentsPage(); };
    coloursTab.setClickingTogglesState (false);
    coloursTab.setTooltip ("The colour each type of new track starts with, and its colour in the track list");
    coloursTab.onClick = [this] { showColoursPage(); };
    composerTracksTab.setClickingTogglesState (false);
    composerTracksTab.setTooltip ("The tracks each Architect lane plays on: their names, and a lane on every matching track (guitar left and right)");
    composerTracksTab.onClick = [this] { showComposerTracksPage(); };
    grooveFoldersTab.setClickingTogglesState (false);
    grooveFoldersTab.setTooltip ("Mark groove folders as favourites: a quarter of each section's library grooves come from them, and Automatic picks them first");
    grooveFoldersTab.onClick = [this] { showGrooveFoldersPage(); };
    createEmpty.setTooltip ("Create Empty: a new song, in a folder of its own at the project location");
    createEmpty.onClick = [this]
    {
        auto& library = studio.getLibrary();
        if (! library.usesDefaultLocation())
        {
            if (onCreate)
                onCreate ({});   // (no location: a new song; saving asks where)
            return;
        }
        auto* box = new FamilyAlertWindow ("Create Empty", "Its name (its folder goes in " + library.getDefaultLocation().getFullPathName() + "):",
                                           juce::MessageBoxIconType::NoIcon);
        box->addTextEditor ("name", library.getFolderName());
        box->addButton ("Create", 1, juce::KeyPress (juce::KeyPress::returnKey));
        box->addButton ("Cancel", 0, juce::KeyPress (juce::KeyPress::escapeKey));
        box->enterModalState (true, juce::ModalCallbackFunction::create ([box, safe = juce::Component::SafePointer<Hub> (this)] (int result)
        {
            if (safe != nullptr && result == 1 && safe->onCreate)
                safe->onCreate (box->getTextEditorContents ("name"));
        }), true);
    };
    chooseFile.onClick = [this] { if (onChooseFile) onChooseFile(); };
    open.setTooltip ("Open the song chosen (a template: a new song from it)");
    open.onClick = [this] { openItem (list->getSelected()); };
    open.setEnabled (false);
    audioSettings.setTooltip ("All the audio settings (inputs, buffer size, MIDI)");
    audioSettings.onClick = [this] { if (onSettings) onSettings(); };
    driverPanel.setTooltip ("The driver's own control panel (its buffer size, for example)");
    driverPanel.onClick = [this]
    {
        if (auto* device = studio.getDeviceManager().getCurrentAudioDevice(); device != nullptr && device->hasControlPanel())
            device->showControlPanel();
    };

    search.setTextToShowWhenEmpty ("Search", ParagonColours::textDim);
    search.onTextChange = [this] { refresh(); };
    addAndMakeVisible (search);
    folderName.setTooltip ("Project Folder Name: what a new song's folder is called at first");
    folderName.onTextChange = [this] { studio.getLibrary().setFolderName (folderName.getText()); };
    addAndMakeVisible (folderName);
    locationLabel.setColour (juce::Label::textColourId, ParagonColours::text);
    locationLabel.setFont (font (13.0f));
    addAndMakeVisible (locationLabel);
    useDefault.onClick = [this] { studio.getLibrary().setUseDefaultLocation (useDefault.getToggleState()); refreshSettings(); };
    showPaths.onClick = [this] { studio.getLibrary().setShowsPaths (showPaths.getToggleState()); list->list.setRowHeight (showPaths.getToggleState() ? 48 : 40); refresh(); };
    showLocation.onClick = [this] { studio.getLibrary().setShowsLocation (showLocation.getToggleState()); resized(); repaint(); };
    atStart.onClick = [this] { studio.getLibrary().setOpensAtStart (atStart.getToggleState()); };
    chooseLocation.onClick = [this]
    {
        chooser = std::make_unique<juce::FileChooser> ("The project location: where new songs go", studio.getLibrary().getDefaultLocation());
        chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectDirectories, [this] (const juce::FileChooser& fc)
        {
            if (fc.getResult().isDirectory())
            {
                studio.getLibrary().setDefaultLocation (fc.getResult());
                refreshSettings();
                refresh();
            }
        });
    };
    addLocation.onClick = [this]
    {
        chooser = std::make_unique<juce::FileChooser> ("Another folder of songs to list", studio.getLibrary().getDefaultLocation());
        chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectDirectories, [this] (const juce::FileChooser& fc)
        {
            if (fc.getResult().isDirectory())
            {
                studio.getLibrary().addUserLocation (fc.getResult());
                refreshSettings();
                refresh();
            }
        });
    };
    removeLocation.onClick = [this]
    {
        const auto folders = studio.getLibrary().getUserLocations();
        if (juce::isPositiveAndBelow (locationsBox.getSelectedItemIndex(), folders.size()))
            studio.getLibrary().removeUserLocation (folders[locationsBox.getSelectedItemIndex()]);
        refreshSettings();
        refresh();
    };
    locationsBox.setTextWhenNothingSelected ("No other folders");
    addAndMakeVisible (locationsBox);

    driverBox.setTooltip ("Audio Driver: the audio device the studio plays through");
    driverBox.onChange = [this]
    {
        // "TYPE: device": that type, then that device.
        const auto text = driverBox.getText();
        const auto type = text.upToFirstOccurrenceOf (": ", false, false), name = text.fromFirstOccurrenceOf (": ", false, false);
        auto& devices = studio.getDeviceManager();
        if (devices.getCurrentAudioDeviceType() != type)
            devices.setCurrentAudioDeviceType (type, true);
        auto setup = devices.getAudioDeviceSetup();
        setup.outputDeviceName = name;
        if (type.containsIgnoreCase ("ASIO"))
            setup.inputDeviceName = name;
        devices.setAudioDeviceSetup (setup, true);
        refreshAudio();
    };
    outputBox.setTooltip ("Select Stereo Output: the pair of outputs the studio plays on");
    outputBox.onChange = [this]
    {
        auto& devices = studio.getDeviceManager();
        auto setup = devices.getAudioDeviceSetup();
        setup.useDefaultOutputChannels = false;
        setup.outputChannels.clear();
        setup.outputChannels.setRange ((outputBox.getSelectedId() - 1) * 2, 2, true);
        devices.setAudioDeviceSetup (setup, true);
    };
    addAndMakeVisible (driverBox);
    addAndMakeVisible (outputBox);
    studio.getDeviceManager().addChangeListener (this);

    // CHECK FOR UPDATES (0.296.0)
    checkUpdates.setTooltip ("Asks GitHub whether a newer Paragon PR7-S is out, and shows what's new in it");
    checkUpdates.onClick = [this] { if (lastAnswer.has_value() && lastAnswer->newer && updateKeyLit) showUpdateAnswer (*lastAnswer, false); else checkForUpdates (false); };
    autoUpdates.setTooltip ("When the Hub opens, at most once a day: nothing is shown unless a newer version is out, "
                            "and then CHECK FOR UPDATES lights up as UPDATE READY");
    autoUpdates.setToggleState (getAutoUpdates(), juce::dontSendNotification);
    autoUpdates.onClick = [this] { setAutoUpdates (autoUpdates.getToggleState()); };
    addChildComponent (updatePanel);
    updatePanel.onCheckAgain = [this] { checkForUpdates (false); };
    updatePanel.onLater = [this] { showSettingsPage (false); };
    updatePanel.onDownloadOnly = [this] { downloadUpdate (false); };
    updatePanel.onUpdateNow = [this] { downloadUpdate (true); };

    setSize (preferredWidth, preferredHeight);
    refreshAudio();
    refreshSettings();
    refresh();
}

Hub::~Hub()
{
    checkJob.reset();
    downloadJob.reset();
    studio.getDeviceManager().removeChangeListener (this);
}

void Hub::changeListenerCallback (juce::ChangeBroadcaster*)
{
    refreshAudio();
}

void Hub::refreshAudio()
{
    auto& devices = studio.getDeviceManager();
    driverBox.clear (juce::dontSendNotification);
    int id = 1, chosen = 0;
    const auto current = devices.getCurrentAudioDevice();
    for (auto* type : devices.getAvailableDeviceTypes())
    {
        type->scanForDevices();
        for (const auto& name : type->getDeviceNames (false))
        {
            driverBox.addItem (type->getTypeName() + ": " + name, id);
            if (current != nullptr && current->getTypeName() == type->getTypeName() && current->getName() == name)
                chosen = id;
            ++id;
        }
    }
    if (chosen != 0)
        driverBox.setSelectedId (chosen, juce::dontSendNotification);
    else
        driverBox.setTextWhenNothingSelected (current == nullptr ? "No audio device" : current->getName());

    outputBox.clear (juce::dontSendNotification);
    if (current != nullptr)
    {
        const auto names = current->getOutputChannelNames();
        const auto active = current->getActiveOutputChannels();
        for (int pair = 0; pair * 2 + 1 < names.size(); ++pair)
            outputBox.addItem ("Out " + juce::String (pair * 2 + 1) + " + " + juce::String (pair * 2 + 2), pair + 1);
        const auto first = active.findNextSetBit (0);
        if (first >= 0)
            outputBox.setSelectedId (first / 2 + 1, juce::dontSendNotification);
        driverPanel.setEnabled (current->hasControlPanel());
    }
    else
        driverPanel.setEnabled (false);
}

void Hub::refreshSettings()
{
    auto& library = studio.getLibrary();
    useDefault.setToggleState (library.usesDefaultLocation(), juce::dontSendNotification);
    showPaths.setToggleState (library.showsPaths(), juce::dontSendNotification);
    showLocation.setToggleState (library.showsLocation(), juce::dontSendNotification);
    atStart.setToggleState (library.opensAtStart(), juce::dontSendNotification);
    locationLabel.setText (library.getDefaultLocation().getFullPathName(), juce::dontSendNotification);
    if (! folderName.hasKeyboardFocus (true))
        folderName.setText (library.getFolderName(), juce::dontSendNotification);
    for (auto* c : std::initializer_list<juce::Component*> { &locationLabel, &folderName, &chooseLocation })
        c->setEnabled (library.usesDefaultLocation());
    locationsBox.clear (juce::dontSendNotification);
    const auto folders = library.getUserLocations();
    for (int i = 0; i < folders.size(); ++i)
        locationsBox.addItem (folders[i].getFullPathName(), i + 1);
    if (! folders.isEmpty())
        locationsBox.setSelectedItemIndex (0, juce::dontSendNotification);
    removeLocation.setEnabled (! folders.isEmpty());
    resized();
    repaint();
}

void Hub::refresh()
{
    // The sections: RECENT, TEMPLATES, then each folder's songs; the search narrows them all.
    auto& library = studio.getLibrary();
    const auto query = search.getText().trim();
    const auto keep = [&] (const juce::File& f) { return query.isEmpty() || f.getFileNameWithoutExtension().containsIgnoreCase (query); };
    items.clear();
    const auto section = [&] (const juce::String& title, const juce::Array<juce::File>& files)
    {
        juce::Array<juce::File> shown;
        for (const auto& f : files)
            if (keep (f))
                shown.add (f);
        if (shown.isEmpty() && query.isNotEmpty())
            return;
        items.push_back ({ true, title, {} });
        if (folded.contains (title))
            return;
        for (const auto& f : shown)
            items.push_back ({ false, title, f });
    };
    section ("RECENT", library.getRecent());
    section ("TEMPLATES", library.getTemplates());
    section ("IN " + library.getDefaultLocation().getFileName().toUpperCase(), pr7s::ProjectLibrary::findSongs (library.getDefaultLocation()));
    for (const auto& folder : library.getUserLocations())
        section ("IN " + folder.getFileName().toUpperCase(), pr7s::ProjectLibrary::findSongs (folder));
    list->list.updateContent();
    list->list.repaint();
    open.setEnabled (list->getSelected() >= 0);
}

void Hub::setSearch (const juce::String& text)
{
    search.setText (text, false);
    refresh();
}

void Hub::openItem (int index)
{
    if (! juce::isPositiveAndBelow (index, (int) items.size()) || items[(size_t) index].header)
        return;
    const auto& item = items[(size_t) index];
    if (item.section == "TEMPLATES")
    {
        if (onTemplate)
            onTemplate (item.file);
    }
    else if (onOpen)
        onOpen (item.file);
}

void Hub::showSettingsPage (bool on)
{
    settingsPage = on;
    updatesPage = false;
    if (on)
    {
        refreshDrumMaps();   // (the folder's maps as they are now)
        refreshTemplates();
    }
    instrumentsPage = false;
    coloursPage = false;
    composerTracksPage = false;
    grooveFoldersPage = false;
    resized();
    repaint();
}

void Hub::showColoursPage()
{
    if (colours == nullptr)
    {
        colours = std::make_unique<TrackTypeColoursPage> (studio);
        addChildComponent (*colours);
    }
    colours->refresh();
    settingsPage = false;
    updatesPage = false;
    instrumentsPage = false;
    composerTracksPage = false;
    grooveFoldersPage = false;
    coloursPage = true;
    resized();
    repaint();
}

void Hub::showComposerTracksPage()
{
    if (composerTracks == nullptr)
    {
        composerTracks = std::make_unique<ComposerTracksPage> (studio);
        addChildComponent (*composerTracks);
    }
    composerTracks->refresh();
    settingsPage = false;
    updatesPage = false;
    instrumentsPage = false;
    coloursPage = false;
    composerTracksPage = true;
    grooveFoldersPage = false;
    resized();
    repaint();
}

void Hub::showGrooveFoldersPage()
{
    if (grooveFolders == nullptr)
    {
        grooveFolders = std::make_unique<GrooveFoldersPage> (studio);
        addChildComponent (*grooveFolders);
    }
    else
        grooveFolders->refresh();
    settingsPage = false;
    updatesPage = false;
    instrumentsPage = false;
    coloursPage = false;
    composerTracksPage = false;
    grooveFoldersPage = true;
    resized();
    repaint();
}

void Hub::showInstrumentsPage()
{
    if (instruments == nullptr)
    {
        instruments = std::make_unique<InstrumentsPage> (studio);
        addChildComponent (*instruments);
    }
    settingsPage = false;
    updatesPage = false;
    coloursPage = false;
    composerTracksPage = false;
    grooveFoldersPage = false;
    instrumentsPage = true;
    resized();
    repaint();
}

void Hub::showMenu (int index)
{
    const auto item = items[(size_t) index];
    const auto isRecent = item.section == "RECENT";
    juce::PopupMenu menu;
    menu.addItem (1, item.section == "TEMPLATES" ? "New Song from This Template" : "Open");
    menu.addSeparator();
    if (isRecent)
        menu.addItem (2, "Remove from the List");
    menu.addItem (3, "Show in Explorer");
    // (Not the song that's open: the studio would go on saving it under its old name.)
    const auto isOpen = item.file == studio.getFile();
    menu.addItem (4, isOpen ? "Rename... (it's open)" : "Rename...", ! isOpen);
    menu.addItem (5, isOpen ? "Delete... (it's open)" : "Delete...", ! isOpen);
    if (isRecent)
    {
        menu.addSeparator();
        menu.addItem (6, "Clear the List");
    }
    menu.showMenuAsync (juce::PopupMenu::Options(), [safe = juce::Component::SafePointer<Hub> (this), item, index] (int chosen)
    {
        if (safe == nullptr)
            return;
        auto& library = safe->studio.getLibrary();
        switch (chosen)
        {
            case 1: safe->openItem (index); break;
            case 2: library.removeRecent (item.file); safe->refresh(); break;
            case 3: item.file.revealToUser(); break;
            case 4: safe->rename (item.file); break;
            case 5:
                juce::AlertWindow::showOkCancelBox (juce::MessageBoxIconType::WarningIcon, "Delete",
                    "Put " + item.file.getFileName() + " in the Recycle Bin? Its recordings folder stays where it is.", "Delete", "Cancel", nullptr,
                    juce::ModalCallbackFunction::create ([safe, item] (int result)
                    {
                        if (safe == nullptr || result != 1)
                            return;
                        item.file.moveToTrash();
                        safe->studio.getLibrary().removeRecent (item.file);
                        safe->refresh();
                    }));
                break;
            case 6: library.clearRecent(); safe->refresh(); break;
            default: break;
        }
    });
}

void Hub::rename (const juce::File& file)
{
    auto* box = new FamilyAlertWindow ("Rename", "Its new name:", juce::MessageBoxIconType::NoIcon);
    box->addTextEditor ("name", file.getFileNameWithoutExtension());
    box->addButton ("Rename", 1, juce::KeyPress (juce::KeyPress::returnKey));
    box->addButton ("Cancel", 0, juce::KeyPress (juce::KeyPress::escapeKey));
    box->enterModalState (true, juce::ModalCallbackFunction::create ([box, file, safe = juce::Component::SafePointer<Hub> (this)] (int result)
    {
        if (safe == nullptr || result != 1)
            return;
        const auto name = juce::File::createLegalFileName (box->getTextEditorContents ("name").trim());
        if (name.isEmpty())
            return;
        const auto renamed = file.getSiblingFile (name + file.getFileExtension());
        // Its recordings folder, "<song> Audio", goes with it: never onto another's
        // (a deleted song's folder stays behind), and the song goes back if it can't.
        const auto audio = file.getSiblingFile (file.getFileNameWithoutExtension() + " Audio");
        const auto renamedAudio = renamed.getSiblingFile (name + " Audio");
        if (renamed.exists() || (audio.isDirectory() && renamedAudio.exists()))
        {
            juce::AlertWindow::showMessageBoxAsync (juce::MessageBoxIconType::WarningIcon, "Rename",
                                                    "There's already a song or a recordings folder called " + name + " here.");
            return;
        }
        if (file.moveFileTo (renamed))
        {
            if (audio.isDirectory() && ! audio.moveFileTo (renamedAudio))
            {
                renamed.moveFileTo (file);
                juce::AlertWindow::showMessageBoxAsync (juce::MessageBoxIconType::WarningIcon, "Rename",
                                                        "Its recordings folder couldn't be renamed (is a file in it open?), so the song keeps its name.");
                safe->refresh();
                return;
            }
            auto& library = safe->studio.getLibrary();
            const auto wasRecent = library.getRecent().contains (file);
            library.removeRecent (file);
            if (wasRecent)
                library.addRecent (renamed);
        }
        safe->refresh();
    }), true);
}

//==============================================================================
void Hub::paint (juce::Graphics& g)
{
    g.fillAll (onyx);
    // The pearl unit across the top, the PR7-S mark and what this is.
    Pearl::paintUnit (g, header.toFloat().reduced (4.0f), satin);
    auto badge = header.toFloat().reduced (24.0f, 14.0f).withWidth (300.0f);
    Logo::drawMark (g, badge.removeFromTop (badge.getHeight() * 0.66f), juce::Justification::centredLeft,
                    { Finish::ink(), juce::Colour (0xffe0103c), Finish::stampEdge(), {}, 1.0f, false });
    // (0.189.0, the owner) The line under the mark in the family gradient across its letters.
    g.setFont (font (12.0f));
    const auto what = "HUB  -  RECORDING STUDIO " + juce::String (PR7S_VERSION);
    ParagonColours::setTextFill (g, ParagonColours::accent, what, badge, juce::Justification::topLeft);
    g.drawText (what, badge, juce::Justification::topLeft, false);
    g.setColour (Finish::ink());
    g.setFont (font (10.0f));
    g.drawText ("AUDIO DRIVER", driverBox.getBounds().translated (0, -14).withHeight (12).toFloat(), juce::Justification::bottomLeft, false);
    g.drawText ("STEREO OUTPUT", outputBox.getBounds().translated (0, -14).withHeight (12).toFloat(), juce::Justification::bottomLeft, false);

    // The page: a panel with the question boxes' red edge.
    const auto pageArea = page.toFloat();
    g.setColour (panelColour);
    g.fillRoundedRectangle (pageArea, 6.0f);
    g.setColour (ParagonColours::glow.withAlpha (0.3f));
    g.drawRoundedRectangle (pageArea.reduced (1.5f), 5.0f, 3.0f);
    g.setColour (ParagonColours::glow);
    g.drawRoundedRectangle (pageArea, 6.0f, 1.2f);

    g.setColour (ParagonColours::textDim);
    g.setFont (font (12.0f));
    if (instrumentsPage || coloursPage || composerTracksPage || grooveFoldersPage || updatesPage)
        return;
    if (! settingsPage && studio.getLibrary().showsLocation())
    {
        g.drawText ("PROJECT LOCATION", locationRow.withHeight (14).toFloat(), juce::Justification::topLeft, false);
        g.drawText ("FOLDER NAME", folderName.getBounds().translated (0, -16).withHeight (14).toFloat(), juce::Justification::bottomLeft, false);
    }
    if (settingsPage)
    {
        g.setColour (ParagonColours::text);
        g.setFont (ParagonLookAndFeel::titleFont (18.0f));
        auto top = page.reduced (24, 18);
        g.drawText ("HUB SETTINGS", top.removeFromTop (26).toFloat(), juce::Justification::centredLeft, false);
        g.setColour (ParagonColours::textDim);
        g.setFont (font (12.0f));
        g.drawText ("PROJECT LOCATION (NEW SONGS GO HERE, EACH IN A FOLDER OF ITS OWN)", locationRow.withHeight (14).toFloat(), juce::Justification::topLeft, false);
        g.drawText ("FOLDER NAME", folderName.getBounds().translated (0, -16).withHeight (14).toFloat(), juce::Justification::bottomLeft, false);
        g.drawText ("USER LOCATIONS (MORE FOLDERS WHOSE SONGS THE HUB LISTS)", locationsBox.getBounds().translated (0, -18).withHeight (14).toFloat(),
                    juce::Justification::bottomLeft, false);
    }
}

void Hub::resized()
{
    satin = Finish::makeSatinGrain (juce::jmax (1, getWidth() * 2), 220, 4242);
    auto area = getLocalBounds();
    header = area.removeFromTop (96);
    {
        auto h = header.reduced (24, 0).withTrimmedTop (36).withHeight (30);
        checkUpdates.setBounds (h.removeFromRight (170));   // (0.296.0, beside SETTINGS)
        h.removeFromRight (8);
        audioSettings.setBounds (h.removeFromRight (96));
        h.removeFromRight (8);
        driverPanel.setBounds (h.removeFromRight (120));
        h.removeFromRight (14);
        outputBox.setBounds (h.removeFromRight (150));
        h.removeFromRight (10);
        driverBox.setBounds (h.removeFromRight (juce::jlimit (160, 320, h.getWidth() - 310)));   // (the mark's 300 px kept clear)
    }
    area.reduce (18, 14);
    nav = area.removeFromLeft (200);
    {
        auto n = nav;
        projectsTab.setBounds (n.removeFromTop (34));
        n.removeFromTop (8);
        settingsTab.setBounds (n.removeFromTop (34));
        n.removeFromTop (8);
        instrumentsTab.setBounds (n.removeFromTop (34));
        n.removeFromTop (8);
        coloursTab.setBounds (n.removeFromTop (34));
        n.removeFromTop (8);
        composerTracksTab.setBounds (n.removeFromTop (34));
        composerTracksTab.setToggleState (composerTracksPage, juce::dontSendNotification);
        n.removeFromTop (8);
        grooveFoldersTab.setBounds (n.removeFromTop (34));
        grooveFoldersTab.setToggleState (grooveFoldersPage, juce::dontSendNotification);
        projectsTab.setToggleState (! settingsPage && ! instrumentsPage && ! coloursPage && ! composerTracksPage && ! grooveFoldersPage && ! updatesPage, juce::dontSendNotification);
        coloursTab.setToggleState (coloursPage, juce::dontSendNotification);
        settingsTab.setToggleState (settingsPage, juce::dontSendNotification);
        instrumentsTab.setToggleState (instrumentsPage, juce::dontSendNotification);
    }
    area.removeFromLeft (16);
    page = area;
    if (instruments != nullptr)
    {
        instruments->setVisible (instrumentsPage);
        instruments->setBounds (page.reduced (20, 16));
    }
    if (colours != nullptr)
    {
        colours->setVisible (coloursPage);
        colours->setBounds (page.reduced (24, 18));
    }
    if (composerTracks != nullptr)
    {
        composerTracks->setVisible (composerTracksPage);
        composerTracks->setBounds (page.reduced (24, 18));
    }
    if (grooveFolders != nullptr)
    {
        grooveFolders->setVisible (grooveFoldersPage);
        grooveFolders->setBounds (page.reduced (24, 18));
    }
    updatePanel.setVisible (updatesPage);
    updatePanel.setBounds (page.reduced (28, 22));
    if (instrumentsPage || coloursPage || composerTracksPage || grooveFoldersPage || updatesPage)
    {
        for (auto* c : std::initializer_list<juce::Component*> { list.get(), &search, &createEmpty, &chooseFile, &open, &showPaths, &showLocation, &atStart, &autoUpdates,
                                                                         &addLocation, &removeLocation, &locationsBox, &dropLabel, &dropStrength,
                                                                         &humanizeTitle, &humanizeKeyLabel, &humanizeSetKey, &humanizeClearKey,
                                                                         &humanizeAmountLabel, &humanizeAmount, &humanizeLayers, &humanizeNote,
                                                                         &autoSaveTitle, &autoSaveBox, &keepBox, &showBackups, &autoSaveNote, &askTypeChange,
                                                                         &drumMapLabel, &drumMapBox, &templateLabel, &templateBox, &saveTemplate,
                                                                         &useDefault, &locationLabel, &chooseLocation, &folderName })
            c->setVisible (false);
        return;
    }

    const auto showProjects = ! settingsPage;
    const auto& library = studio.getLibrary();
    const auto locationOnPage = showProjects && library.showsLocation();
    for (auto* c : std::initializer_list<juce::Component*> { list.get(), &search, &createEmpty, &chooseFile, &open })
        c->setVisible (showProjects);
    for (auto* c : std::initializer_list<juce::Component*> { &showPaths, &showLocation, &atStart, &autoUpdates, &addLocation, &removeLocation, &locationsBox, &dropLabel, &dropStrength,
                                                                     &humanizeTitle, &humanizeKeyLabel, &humanizeSetKey, &humanizeClearKey,
                                                                     &humanizeAmountLabel, &humanizeAmount, &humanizeLayers, &humanizeNote,
                                                                     &autoSaveTitle, &autoSaveBox, &keepBox, &showBackups, &autoSaveNote, &askTypeChange,
                                                                     &drumMapLabel, &drumMapBox, &templateLabel, &templateBox, &saveTemplate })
        c->setVisible (settingsPage);
    for (auto* c : std::initializer_list<juce::Component*> { &useDefault, &locationLabel, &chooseLocation, &folderName })
        c->setVisible (settingsPage || locationOnPage);

    auto p = page.reduced (20, 16);
    if (showProjects)
    {
        auto top = p.removeFromTop (40);
        createEmpty.setBounds (top.removeFromLeft (200));
        search.setBounds (top.removeFromRight (280).withSizeKeepingCentre (280, 30));
        p.removeFromTop (12);
        if (locationOnPage)
        {
            locationRow = p.removeFromTop (58);
            auto row = locationRow.withTrimmedTop (16);
            useDefault.setBounds (row.removeFromLeft (190).withHeight (28));
            folderName.setBounds (row.removeFromRight (200).withHeight (28));
            row.removeFromRight (16);
            chooseLocation.setBounds (row.removeFromRight (100).withHeight (28));
            row.removeFromRight (8);
            locationLabel.setBounds (row.withHeight (28));
            p.removeFromTop (10);
        }
        auto foot = p.removeFromBottom (36);
        chooseFile.setBounds (foot.removeFromLeft (180));
        open.setBounds (foot.removeFromRight (180));
        p.removeFromBottom (10);
        list->setBounds (p);
    }
    else
    {
        p.removeFromTop (44);
        locationRow = p.removeFromTop (60);
        auto row = locationRow.withTrimmedTop (18);
        useDefault.setBounds (row.removeFromLeft (190).withHeight (28));
        folderName.setBounds (row.removeFromRight (200).withHeight (28));
        row.removeFromRight (16);
        chooseLocation.setBounds (row.removeFromRight (100).withHeight (28));
        row.removeFromRight (8);
        locationLabel.setBounds (row.withHeight (28));
        p.removeFromTop (34);
        auto locations = p.removeFromTop (30);
        removeLocation.setBounds (locations.removeFromRight (170));
        locations.removeFromRight (8);
        addLocation.setBounds (locations.removeFromRight (150));
        locations.removeFromRight (8);
        locationsBox.setBounds (locations);
        p.removeFromTop (24);
        const auto leftWidth = juce::jmin (560, p.getWidth() / 2);   // (the toggles and DRAG HIGHLIGHT; HUMANIZE to their right)
        {
            // HUMANIZE (0.20.1): a column to the right of the toggles, so the page needn't be taller.
            auto column = p.withTrimmedLeft (leftWidth + 20).withWidth (juce::jmin (460, p.getWidth() - leftWidth - 20));
            humanizeTitle.setBounds (column.removeFromTop (26));
            column.removeFromTop (4);
            auto keyRow = column.removeFromTop (28);
            humanizeClearKey.setBounds (keyRow.removeFromRight (80));
            keyRow.removeFromRight (6);
            humanizeSetKey.setBounds (keyRow.removeFromRight (110));
            keyRow.removeFromRight (8);
            humanizeKeyLabel.setBounds (keyRow);
            column.removeFromTop (8);
            auto amountRow = column.removeFromTop (26);
            humanizeAmountLabel.setBounds (amountRow.removeFromLeft (80));
            humanizeAmount.setBounds (amountRow);
            column.removeFromTop (8);
            humanizeLayers.setBounds (column.removeFromTop (28));
            column.removeFromTop (6);
            humanizeNote.setBounds (column.removeFromTop (54));
            // AUTO-SAVE (0.72.0) under it.
            column.removeFromTop (14);
            autoSaveTitle.setBounds (column.removeFromTop (26));
            column.removeFromTop (4);
            auto saveRow = column.removeFromTop (28);
            autoSaveBox.setBounds (saveRow.removeFromLeft (juce::jmin (210, saveRow.getWidth() / 2 - 4)));
            saveRow.removeFromLeft (8);
            keepBox.setBounds (saveRow);
            column.removeFromTop (8);
            showBackups.setBounds (column.removeFromTop (28).withWidth (juce::jmin (220, column.getWidth())));
            column.removeFromTop (6);
            autoSaveNote.setBounds (column.removeFromTop (70));
            column.removeFromTop (4);
            askTypeChange.setBounds (column.removeFromTop (28));
        }
        for (auto* t : { &showPaths, &showLocation, &atStart, &autoUpdates })
        {
            t->setBounds (p.removeFromTop (28).withWidth (juce::jmin (520, leftWidth)));
            p.removeFromTop (6);
        }
        p.removeFromTop (18);
        dropLabel.setBounds (p.removeFromTop (24).withWidth (leftWidth));
        p.removeFromTop (4);
        dropStrength.setBounds (p.removeFromTop (26).withWidth (juce::jmin (360, leftWidth)));
        // DEFAULT DRUM MAP (0.77.3) under it.
        p.removeFromTop (18);
        drumMapLabel.setBounds (p.removeFromTop (24).withWidth (leftWidth));
        p.removeFromTop (4);
        drumMapBox.setBounds (p.removeFromTop (28).withWidth (juce::jmin (420, leftWidth)));
        // DEFAULT TEMPLATE (0.78.2) under it.
        p.removeFromTop (18);
        templateLabel.setBounds (p.removeFromTop (24).withWidth (leftWidth));
        p.removeFromTop (4);
        auto templateRow = p.removeFromTop (28).withWidth (leftWidth);
        templateBox.setBounds (templateRow.removeFromLeft (juce::jmin (420, templateRow.getWidth() / 2)));
        templateRow.removeFromLeft (8);
        saveTemplate.setBounds (templateRow.withWidth (juce::jmin (300, templateRow.getWidth())));
    }
}

void Hub::refreshDrumMaps()
{
    // AUTOMATIC, the two built in, then the Drum Maps folder's (and the chosen one if it's gone from there).
    drumMapNames.clearQuick();
    drumMapBox.clear (juce::dontSendNotification);
    const auto add = [this] (const juce::String& name, const juce::String& text)
    {
        if (drumMapNames.contains (name))
            return;
        drumMapNames.add (name);
        drumMapBox.addItem (text, drumMapNames.size());
    };
    add ({}, "AUTOMATIC (GM MAP; PR7-D MAP ON PR7-D TRACKS)");
    add (pr7s::DrumMap::gm().name, "GM MAP");
    add (pr7s::DrumMap::pr7d().name, "PR7-D MAP");
    for (const auto& file : studio.getLibraryDrumMaps())
        add (file.getFileNameWithoutExtension(), file.getFileNameWithoutExtension().toUpperCase());
    const auto chosen = studio.getDefaultDrumMap();
    add (chosen, chosen.toUpperCase() + " (NOT FOUND)");
    drumMapBox.setSelectedId (drumMapNames.indexOf (chosen) + 1, juce::dontSendNotification);
}

void Hub::refreshTemplates()
{
    // NONE, the Templates folder's, and the chosen one if it's gone from there.
    templateFiles.clearQuick();
    templateBox.clear (juce::dontSendNotification);
    const auto add = [this] (const juce::File& file, const juce::String& text)
    {
        if (templateFiles.contains (file))
            return;
        templateFiles.add (file);
        templateBox.addItem (text, templateFiles.size());
    };
    add (juce::File(), "NONE (AN EMPTY SONG)");
    for (const auto& file : studio.getLibrary().getTemplates())
        add (file, file.getFileNameWithoutExtension().toUpperCase());
    const auto chosen = studio.getLibrary().getChosenDefaultTemplate();
    if (chosen != juce::File())
        add (chosen, chosen.getFileNameWithoutExtension().toUpperCase() + (chosen.existsAsFile() ? juce::String() : juce::String (" (NOT FOUND)")));
    templateBox.setSelectedId (templateFiles.indexOf (chosen) + 1, juce::dontSendNotification);
}

void Hub::setDefaultTemplate (const juce::File& file)
{
    studio.getLibrary().setDefaultTemplate (file);
    refreshTemplates();
}

void Hub::setDefaultDrumMap (const juce::String& name)
{
    studio.setDefaultDrumMap (name);
    refreshDrumMaps();
}

void Hub::setKeyCommands (KeyCommands::Map* map)
{
    keyMap = map;
    refreshHumanize();
}

juce::String Hub::getHumanizeKeyText() const
{
    if (keyMap == nullptr)
        return "ALT+H";
    juce::StringArray names;
    for (const auto& k : keyMap->keysFor (humanizeCommand))
        names.add (KeyCommands::describe (k).toUpperCase());
    return names.isEmpty() ? juce::String ("NONE") : names.joinIntoString (", ");
}

void Hub::refreshHumanize()
{
    if (listeningForKey)
    {
        humanizeKeyLabel.setText ("KEY: PRESS ONE NOW (ESCAPE CANCELS)", juce::dontSendNotification);
        humanizeSetKey.setButtonText ("LISTENING");
    }
    else
    {
        humanizeKeyLabel.setText ("KEY: " + getHumanizeKeyText(), juce::dontSendNotification);
        humanizeSetKey.setButtonText ("SET KEY");
    }
    humanizeSetKey.setToggleState (listeningForKey, juce::dontSendNotification);
    humanizeSetKey.setEnabled (keyMap != nullptr);
    humanizeClearKey.setEnabled (keyMap != nullptr && ! keyMap->keysFor (humanizeCommand).isEmpty());
    humanizeAmount.setValue (studio.getHumanizeAmount() * 100.0, juce::dontSendNotification);
    humanizeLayers.setToggleState (studio.getHumanizeKeepsLayers(), juce::dontSendNotification);
}

void Hub::listenForHumanizeKey()
{
    if (keyMap == nullptr)
        return;
    listeningForKey = true;
    setWantsKeyboardFocus (true);
    grabKeyboardFocus();
    refreshHumanize();
}

bool Hub::takeHumanizeKey (const juce::KeyPress& key)
{
    if (! listeningForKey || keyMap == nullptr)
        return false;
    // (A modifier alone isn't a key yet: wait for the rest.)
    const auto code = key.getKeyCode();
    if (code == 0)
        return true;
    listeningForKey = false;
    if (key != juce::KeyPress (juce::KeyPress::escapeKey))
    {
        for (const auto& old : keyMap->keysFor (humanizeCommand))
            keyMap->removeKey (humanizeCommand, old);
        keyMap->assign (humanizeCommand, key, false);
    }
    refreshHumanize();
    return true;
}

void Hub::clearHumanizeKey()
{
    if (keyMap == nullptr)
        return;
    listeningForKey = false;
    for (const auto& old : keyMap->keysFor (humanizeCommand))
        keyMap->removeKey (humanizeCommand, old);
    refreshHumanize();
}

bool Hub::keyPressed (const juce::KeyPress& key)
{
    return takeHumanizeKey (key);
}


//==============================================================================
// CHECK FOR UPDATES (0.296.0)
struct Hub::ProgressTimer final : public juce::Timer
{
    explicit ProgressTimer (std::function<void()> f) : tick (std::move (f)) { startTimerHz (15); }
    void timerCallback() override { tick(); }
    std::function<void()> tick;
};

paragon::updates::UpdateSource Hub::studioUpdateSource()
{
    paragon::updates::UpdateSource source;
    source.repository = "ARYEZ/Paragon-PR7-S";
    source.product = "Paragon PR7-S";
    source.currentVersion = PR7S_VERSION;
    source.userAgent = "Paragon-PR7-S updater";
    source.downloadFolder = juce::File::getSpecialLocation (juce::File::userDocumentsDirectory)
                                .getChildFile ("Paragon PR7-S").getChildFile ("Updates");
    return source;
}

bool Hub::getAutoUpdates() const
{
    if (auto* settings = studio.getSettings())
        return settings->getBoolValue ("updateCheckAuto", true);
    return autoUpdatesHere;
}

void Hub::setAutoUpdates (bool on)
{
    if (auto* settings = studio.getSettings())
        settings->setValue ("updateCheckAuto", on);
    else
        autoUpdatesHere = on;
    autoUpdates.setToggleState (on, juce::dontSendNotification);
}

bool Hub::checkForUpdatesIfDue()
{
    // Only in the running program with its settings file (never in tests), when allowed, once a day.
    auto* settings = studio.getSettings();
    if (settings == nullptr || juce::JUCEApplicationBase::getInstance() == nullptr || ! getAutoUpdates() || checkJob != nullptr)
        return false;
    const auto now = juce::Time::currentTimeMillis();
    const auto last = (juce::int64) settings->getValue ("updateCheckLast", "0").getLargeIntValue();
    if (last > 0 && now - last < 24LL * 60 * 60 * 1000 && now >= last)
        return false;
    checkForUpdates (true);
    return true;
}

void Hub::checkForUpdates (bool quiet)
{
    if (auto* settings = studio.getSettings())
        settings->setValue ("updateCheckLast", juce::String (juce::Time::currentTimeMillis()));
    if (! quiet)
    {
        updatePanel.showChecking();
        showUpdatesPage();
    }
    checkJob.reset();
    const auto source = studioUpdateSource();
    checkJob = std::make_unique<paragon::updates::Job<paragon::updates::Answer>> (
        [source] (const std::atomic<bool>& cancelled) { return paragon::updates::checkReleases (source, &cancelled); },
        [this, quiet] (paragon::updates::Answer answer)
        {
            // (the job is done: drop it later, not inside its own call)
            juce::MessageManager::callAsync ([safe = juce::Component::SafePointer<Hub> (this)] { if (safe != nullptr) safe->checkJob.reset(); });
            showUpdateAnswer (answer, quiet);
        });
}

void Hub::showUpdateAnswer (const paragon::updates::Answer& answer, bool quiet)
{
    pr7s::SessionLog::note ("Update: checked (" + (answer.reached ? "newest " + answer.newest + (answer.newer ? ", newer than ours" : ", ours is up to date")
                                                                   : "not reached: " + answer.error) + ")");
    if (answer.reached)
        lastAnswer = answer;
    updateKeyLit = answer.reached && answer.newer;
    refreshUpdateKey();
    if (quiet)
        return;   // (a quiet check only lights the key)
    updatePanel.showAnswer (answer, PR7S_VERSION, studioUpdateSource().notesEndAt);
    showUpdatesPage();
}

void Hub::showUpdatesPage()
{
    settingsPage = instrumentsPage = coloursPage = composerTracksPage = grooveFoldersPage = false;
    updatesPage = true;
    resized();
    repaint();
}

void Hub::refreshUpdateKey()
{
    checkUpdates.setButtonText (updateKeyLit ? "UPDATE READY" : "CHECK FOR UPDATES");
    // (the plain key's lit fill and black letters, as SAVE's "SAVED")
    if (updateKeyLit)
        checkUpdates.getProperties().set ("lit", true);
    else
        checkUpdates.getProperties().remove ("lit");
    checkUpdates.setColour (juce::TextButton::textColourOffId, updateKeyLit ? juce::Colours::black : ParagonColours::text);
    checkUpdates.setTooltip (updateKeyLit && lastAnswer.has_value() ? lastAnswer->newest + " is out: click to see what's new and update"
                                                                     : "Asks GitHub whether a newer Paragon PR7-S is out, and shows what's new in it");
    checkUpdates.repaint();
}

void Hub::showJustInstalled()
{
    auto* settings = studio.getSettings();
    if (settings == nullptr)
        return;
    const auto version = settings->getValue ("updateJustInstalled");
    if (version.isEmpty())
        return;
    settings->removeValue ("updateJustInstalled");
    if (paragon::updates::compareVersions (version, PR7S_VERSION) == 0)
    {
        pr7s::SessionLog::note ("Update: now running " + version);
        updatePanel.showInstalled (version);
    }
    else
        updatePanel.showNotInstalled (version, "This is still " + juce::String (PR7S_VERSION) + ". What happened is in "
                                      + studioUpdateSource().downloadFolder.getChildFile ("update log.txt").getFullPathName());
    showUpdatesPage();
}

void Hub::downloadUpdate (bool install)
{
    if (! lastAnswer.has_value() || ! lastAnswer->asset.has_value() || downloadJob != nullptr)
        return;
    const auto source = studioUpdateSource();
    const auto asset = *lastAnswer->asset;
    const auto version = lastAnswer->newest;
    pr7s::SessionLog::note ("Update: downloading " + asset.name + " (" + juce::String (asset.size) + " bytes)");
    updatePanel.setBusy (true);
    updatePanel.setStatus ("DOWNLOADING " + asset.name.toUpperCase() + "...");
    downloadProgress = std::make_shared<std::atomic<double>> (0.0);
    auto progress = downloadProgress;
    progressBox = std::make_unique<ProgressBox>();
    progressBox->setOnCancel ([this]
    {
        if (downloadJob != nullptr)
            downloadJob->cancel();   // (the job's answer then never comes: finished here, after this click)
        juce::MessageManager::callAsync ([safe = juce::Component::SafePointer<Hub> (this)]
        {
            if (safe != nullptr)
                safe->downloadFinished ({ {}, {}, "Cancelled" }, false, {});
        });
    });
    const auto what = "Downloading Paragon PR7-S " + version;
    progressBox->set (0.0, what, this);
    progressTimer = std::make_unique<ProgressTimer> ([this, progress, what, install, version]
    {
        const auto p = progress->load();
        if (progressBox != nullptr)
            progressBox->set (juce::jmax (0.0, p), p >= 1.0 && install ? "Unpacking Paragon PR7-S " + version : what, this);
    });
    downloadJob = std::make_unique<paragon::updates::Job<Downloaded>> (
        [source, asset, version, install, progress] (const std::atomic<bool>& cancelled)
        {
            Downloaded result;
            result.zip = paragon::updates::downloadAsset (asset, source.downloadFolder, source, result.error, &cancelled,
                                                         [progress] (double p) { progress->store (p); });
            if (result.error.isEmpty() && install && ! cancelled)
            {
                const auto into = source.downloadFolder.getChildFile (version);
                if (paragon::updates::extractZip (result.zip, into, result.error))
                    result.unpacked = into;
            }
            return result;
        },
        [this, install, version] (Downloaded result) { downloadFinished (result, install, version); });
}

void Hub::downloadFinished (const Downloaded& result, bool install, const juce::String& version)
{
    progressTimer.reset();
    progressBox.reset();
    juce::MessageManager::callAsync ([safe = juce::Component::SafePointer<Hub> (this)] { if (safe != nullptr) safe->downloadJob.reset(); });
    updatePanel.setBusy (false);
    if (result.error.isNotEmpty())
    {
        pr7s::SessionLog::note ("Update: download failed (" + result.error + ")");
        updatePanel.setStatus ("THE DOWNLOAD DIDN'T FINISH: " + result.error.toUpperCase() + ". NOTHING WAS CHANGED.");
        return;
    }
    pr7s::SessionLog::note ("Update: downloaded " + result.zip.getFullPathName());
    if (! install)
    {
        updatePanel.setStatus ("DOWNLOADED: " + result.zip.getFullPathName());
        result.zip.revealToUser();
        return;
    }
    updatePanel.setStatus ("DOWNLOADED AND UNPACKED: " + result.unpacked.getFullPathName());
    if (onInstallUpdate)
        onInstallUpdate (result.unpacked, version);
}

//==============================================================================
HubWindow::HubWindow (pr7s::Studio& studio)
    : DocumentWindow ("Paragon PR7-S Hub", onyx, DocumentWindow::closeButton)
{
    setUsingNativeTitleBar (true);
    hub = new Hub (studio);
    setContentOwned (hub, true);
    setResizable (true, false);
    setResizeLimits (980, 620, 4000, 3000);
    centreWithSize (getWidth(), getHeight());
    setVisible (true);
}

void HubWindow::closeButtonPressed()
{
    if (onClose)
        onClose();
}
