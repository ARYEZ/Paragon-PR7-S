#pragma once

#include "engine/Studio.h"
#include "ui/KeyCommands.h"
#include "ui/UpdatePanel.h"

class ProgressBox;

class InstrumentsPage;
class TrackTypeColoursPage;
class ComposerTracksPage;
class GrooveFoldersPage;

// The Hub (0.12.0, the owner asked: a start window like the other DAW's Hub,
// opening on the folder where the songs are kept), in the PR7 family's look.
//
// Top: the pearl unit with the PR7-S mark; the audio driver and the stereo
// output (the manual's audio settings section), the driver's own panel, and
// SETTINGS for the rest. Left: PROJECTS and HUB SETTINGS. The projects page:
// CREATE EMPTY (a name, then the song in a folder of its own at the project
// location: the manual's Use Default Location / Default Location / Project
// Folder Name, shown on the page), a search, and the songs in sections (RECENT,
// TEMPLATES, IN <each project folder>), each folded by clicking its title;
// double-click a song to open it (a template: a new song from it); right-click
// for Remove from the List, Show in Explorer, Rename, Delete, Clear the List.
// Foot: CHOOSE FILE... and OPEN. The Hub's settings: the project location, user
// locations (more folders listed), show the paths, show the location on the
// page, open the Hub at start.
class Hub final : public juce::Component,
                  private juce::ChangeListener
{
public:
    explicit Hub (pr7s::Studio&);
    ~Hub() override;

    // What the main window does for it (with the unsaved-changes question first).
    std::function<void (const juce::File&)> onOpen;
    std::function<void (const juce::String& name)> onCreate;      // Create Empty (a name; empty: the folder name)
    std::function<void (const juce::File&)> onTemplate;
    std::function<void()> onChooseFile, onSettings;
    std::function<void()> onSaveTemplate;   // (0.78.2) SAVE THIS SONG AS A TEMPLATE... (MainView's box)

    // The list (tests): what's shown, by section; a search.
    struct Item { bool header = false; juce::String section; juce::File file; };
    const std::vector<Item>& getItems() const noexcept { return items; }
    void setSearch (const juce::String&);
    void openItem (int index);   // as a double-click
    void showSettingsPage (bool);
    bool isShowingSettings() const noexcept { return settingsPage; }
    // INSTRUMENTS (0.62.0): the third tab (ui/InstrumentsPage.h), made the first time it's shown.
    void showInstrumentsPage();
    bool isShowingInstruments() const noexcept { return instrumentsPage; }
    InstrumentsPage* getInstrumentsPage() noexcept { return instruments.get(); }
    // TRACK COLOURS (0.80.0): the fourth tab (ui/TrackTypeColours.h), made the first time it's shown.
    void showColoursPage();
    bool isShowingColours() const noexcept { return coloursPage; }
    TrackTypeColoursPage* getColoursPage() noexcept { return colours.get(); }
    // COMPOSER TRACKS (0.112.0): the fifth tab (ui/ComposerTracksPage.h), made the first time it's shown.
    void showComposerTracksPage();
    bool isShowingComposerTracks() const noexcept { return composerTracksPage; }
    ComposerTracksPage* getComposerTracksPage() noexcept { return composerTracks.get(); }
    // GROOVE FOLDERS (0.178.0): the sixth tab (ui/GrooveFoldersPage.h): favourite groove folders.
    void showGrooveFoldersPage();
    bool isShowingGrooveFolders() const noexcept { return grooveFoldersPage; }
    GrooveFoldersPage* getGrooveFoldersPage() noexcept { return grooveFolders.get(); }
    void refresh();

    // CHECK FOR UPDATES (0.296.0, the owner asked; engine/Updates.h does the work). The key beside SETTINGS asks
    // GitHub and shows the answer on its own page; a quiet check (the Hub opening, at most once a day, when
    // HUB SETTINGS allows it) shows nothing unless it finds a newer version, and then only lights the key.
    static paragon::updates::UpdateSource studioUpdateSource();
    void checkForUpdates (bool quiet);
    bool checkForUpdatesIfDue();                         // (MainView::openHub) true when a quiet check started
    void showUpdateAnswer (const paragon::updates::Answer&, bool quiet);   // (the check's answer; tests inject one)
    void showUpdatesPage();
    bool isShowingUpdates() const noexcept { return updatesPage; }
    UpdatePanel& getUpdatePanel() noexcept { return updatePanel; }
    juce::TextButton& getCheckUpdatesKey() noexcept { return checkUpdates; }
    juce::ToggleButton& getAutoUpdatesToggle() noexcept { return autoUpdates; }
    bool isUpdateKeyLit() const noexcept { return updateKeyLit; }
    bool isCheckingForUpdates() const noexcept { return checkJob != nullptr; }
    // After a restart from UPDATE NOW: "UPDATED TO x" once (settings `updateJustInstalled`).
    void showJustInstalled();
    // UPDATE NOW's last step (MainView: unsaved changes, the helper, quitting): the unpacked folder and its version.
    std::function<void (const juce::File& unpacked, const juce::String& version)> onInstallUpdate;
    // The download (DOWNLOAD ONLY: the zip shown in its folder; UPDATE NOW: unpacked, then onInstallUpdate).
    void downloadUpdate (bool install);
    // Settings (the studio's file, else for this run only).
    bool getAutoUpdates() const;
    void setAutoUpdates (bool);

    void paint (juce::Graphics&) override;
    void resized() override;

    static constexpr int preferredWidth = 1180, preferredHeight = 760;

private:
    class SongList;
    pr7s::Studio& studio;
    std::unique_ptr<SongList> list;
    std::vector<Item> items;
    juce::StringArray folded;
    bool settingsPage = false, instrumentsPage = false, coloursPage = false, composerTracksPage = false, grooveFoldersPage = false;
    std::unique_ptr<InstrumentsPage> instruments;
    std::unique_ptr<TrackTypeColoursPage> colours;
    std::unique_ptr<ComposerTracksPage> composerTracks;
    std::unique_ptr<GrooveFoldersPage> grooveFolders;
    juce::Image satin;

    // CHECK FOR UPDATES (0.296.0)
    juce::TextButton checkUpdates { "CHECK FOR UPDATES" };
    juce::ToggleButton autoUpdates { "Check for updates when the Hub opens (once a day at most)" };
    UpdatePanel updatePanel;
    bool updatesPage = false, updateKeyLit = false, autoUpdatesHere = true;
    std::optional<paragon::updates::Answer> lastAnswer;
    std::unique_ptr<paragon::updates::Job<paragon::updates::Answer>> checkJob;
    struct Downloaded { juce::File zip, unpacked; juce::String error; };
    std::unique_ptr<paragon::updates::Job<Downloaded>> downloadJob;
    std::shared_ptr<std::atomic<double>> downloadProgress;
    std::unique_ptr<ProgressBox> progressBox;
    struct ProgressTimer;
    std::unique_ptr<juce::Timer> progressTimer;
    void refreshUpdateKey();
    void downloadFinished (const Downloaded&, bool install, const juce::String& version);

    juce::TextButton projectsTab { "PROJECTS" }, settingsTab { "HUB SETTINGS" }, instrumentsTab { "INSTRUMENTS" }, coloursTab { "TRACK COLOURS" }, composerTracksTab { "ARCHITECT TRACKS" }, grooveFoldersTab { "GROOVE FOLDERS" },
                     createEmpty { "+  CREATE EMPTY" }, chooseFile { "CHOOSE FILE..." }, open { "OPEN" },
                     driverPanel { "DRIVER PANEL" }, audioSettings { "SETTINGS" },
                     chooseLocation { "CHOOSE..." }, addLocation { "ADD A FOLDER..." }, removeLocation { "REMOVE THE FOLDER" };
    juce::ComboBox driverBox, outputBox, locationsBox;
    juce::TextEditor search, folderName;
    juce::ToggleButton useDefault { "Use Default Location" }, showPaths { "Show File Paths" },
                       showLocation { "Show the Project Location on the Projects Page" }, atStart { "Open the Hub When the Studio Starts" };
    juce::Label locationLabel, dropLabel;
    juce::Slider dropStrength;   // DRAG HIGHLIGHT (0.18.2)
    juce::Label humanizeTitle, humanizeKeyLabel, humanizeAmountLabel, humanizeNote;
    juce::TextButton humanizeSetKey { "SET KEY" }, humanizeClearKey { "CLEAR" };
    juce::Slider humanizeAmount;
    juce::ToggleButton humanizeLayers { "Keep velocities in their layers (1-59 / 60-119 / 120-126 / 127)" };
    // AUTO-SAVE (0.72.0): how often, how many copies kept, the folder.
    // (0.77.3) DEFAULT DRUM MAP: the map chosen for you wherever one is needed.
    juce::Label drumMapLabel;
    juce::ComboBox drumMapBox;
    juce::StringArray drumMapNames;   // by item id - 1 ("" = automatic)
    void refreshDrumMaps();
    // (0.78.2, the owner asked) DEFAULT TEMPLATE: the template every new song starts from.
    juce::Label templateLabel;
    juce::ComboBox templateBox;
    juce::Array<juce::File> templateFiles;   // by item id - 1 (the first: none)
    juce::TextButton saveTemplate { "SAVE THIS SONG AS A TEMPLATE..." };
    juce::Label autoSaveTitle, autoSaveNote;
    juce::ComboBox autoSaveBox, keepBox;
    juce::TextButton showBackups { "SHOW BACKUPS" };
    // (0.94.0, the owner's) Section types: ask before a built section is built again for a new type (off).
    juce::ToggleButton askTypeChange { "Ask before changing a built section's type" };
    static constexpr int autoSaveChoices[] = { 0, 1, 2, 5, 10, 15, 30 };
    static constexpr int keepChoices[] = { 3, 5, 10, 20, 50 };
    KeyCommands::Map* keyMap = nullptr;
    bool listeningForKey = false;
    void refreshHumanize();
public:
    juce::Slider& getDropStrength() noexcept { return dropStrength; }
    juce::ComboBox& getAutoSaveBox() noexcept { return autoSaveBox; }   // (0.72.0: tests)
    juce::ComboBox& getKeepBox() noexcept { return keepBox; }
    juce::ComboBox& getDrumMapBox() noexcept { return drumMapBox; }   // (0.77.3: tests)
    void setDefaultDrumMap (const juce::String& name);                 // as choosing it in the box
    juce::ComboBox& getTemplateBox() noexcept { return templateBox; }   // (0.78.2: tests)
    void refreshTemplates();
    void setDefaultTemplate (const juce::File&);                        // as choosing it in the box

    // HUMANIZE (0.20.1, the owner asked: the key and the settings in the Hub). The key map the
    // studio uses (MainView's: the same assignments as KEYS); its command "MIDI.Humanize".
    void setKeyCommands (KeyCommands::Map*);
    void listenForHumanizeKey();                    // SET KEY: the next key pressed is the one
    bool isListeningForHumanizeKey() const noexcept { return listeningForKey; }
    bool takeHumanizeKey (const juce::KeyPress&);   // (as a key pressed while listening; Escape cancels)
    void clearHumanizeKey();
    juce::String getHumanizeKeyText() const;        // "ALT+H", "NONE"
    juce::Slider& getHumanizeAmount() noexcept { return humanizeAmount; }
    juce::ToggleButton& getHumanizeLayers() noexcept { return humanizeLayers; }
    juce::ToggleButton& getAskTypeChange() noexcept { return askTypeChange; }
    bool keyPressed (const juce::KeyPress&) override;
    static constexpr const char* humanizeCommand = "MIDI.Humanize";
private:
    std::unique_ptr<juce::FileChooser> chooser;
    juce::Rectangle<int> header, nav, page, locationRow;

    void changeListenerCallback (juce::ChangeBroadcaster*) override;
    void refreshAudio();
    void refreshSettings();
    void showMenu (int index);
    void rename (const juce::File&);
    friend class SongList;
};

class HubWindow final : public juce::DocumentWindow
{
public:
    explicit HubWindow (pr7s::Studio&);
    void closeButtonPressed() override;
    std::function<void()> onClose;
    Hub& getHub() { return *hub; }

private:
    Hub* hub = nullptr;
};
