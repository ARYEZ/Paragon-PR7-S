#pragma once

#include "engine/PluginUpdates.h"
#include "engine/Studio.h"

#include <juce_gui_basics/juce_gui_basics.h>

// THE UPDATES PAGE (0.323.0, the owner: CHECK FOR UPDATES grown into a page like PR7-U's): a row per app, the
// studio first, then every Paragon plug-in found on this computer (engine/PluginUpdates.h says which and how
// they're replaced). A row: the app's tile, its name and what it is, the folder it's in, a pill (INSTALLED x /
// UPDATE x / CHECKING / DOWNLOADING n% / AFTER THE STUDIO CLOSES / UPDATED TO x), UPDATE, and a menu (what's new,
// show in its folder, the release page, the zip only). The selected row's notes at the right. At the foot: how
// many updates, CHECK NOW, UPDATE ALL, and RESTART TO FINISH when plug-in copies wait for the studio to close.
//
// The work runs on threads of its own (paragon::updates::Job): one check asks GitHub for every app's releases;
// updates download and unpack one at a time; the studio's own last (it quits the studio). The Hub owns the page.
class UpdatesPage final : public juce::Component,
                          private juce::Timer
{
public:
    enum class RowState { unchecked, checking, upToDate, ready, failed, queued, downloading, waiting, updated, notUpdated };

    struct Row
    {
        pr7s::FamilyApp app;
        RowState state = RowState::unchecked;
        std::optional<paragon::updates::Answer> answer;
        juce::String note;            // why (a failed check, a copy that waits, a copy that didn't take)
    };

    explicit UpdatesPage (pr7s::Studio&);
    ~UpdatesPage() override;

    // The rows made again from the studio and the plug-ins found (answers kept by place).
    // `withPlugins` false: the studio's row alone (the Hub's start: the plug-in folders are looked through only when
    // the page is shown or a check runs, 0.324.0).
    void refreshApps (bool withPlugins = true);
    bool hasListedPlugins() const noexcept { return pluginsListed; }
    // Asks GitHub for every row's releases. Quiet: nothing shown but the answers (the Hub lights its key).
    void checkNow (bool quiet = false);
    void showAnswers (const std::vector<paragon::updates::Answer>&);   // (in row order; the check's answer; tests inject)
    bool hasChecked() const noexcept { return checked; }

    void update (int row);
    void updateAll();
    // A row's download's last step: `unpacked` holds the new version (tests call it with no network).
    void finishDownload (int row, const juce::File& unpacked, const juce::String& error, const juce::String& version);
    // Only the zip (the menu's Download the Zip Only): shown in its folder.
    void downloadOnly (int row);

    // At start: plug-in copies made after the last close checked, the studio's own update (`updateJustInstalled`).
    // True when there's something to say (the Hub shows the page).
    bool reportFinished();

    int getUpdateCount() const;     // rows with a newer version
    int getWaitingCount() const;    // plug-in updates waiting for the studio to close
    bool isChecking() const noexcept { return checkJob != nullptr; }
    bool isBusy() const noexcept { return downloadJob != nullptr || ! queue.empty(); }

    const std::vector<Row>& getRows() const noexcept { return rows; }
    int findRow (const juce::String& name) const;   // the first row of that name, else -1
    void select (int row);
    int getSelected() const noexcept { return selected; }
    juce::String getNotes() const { return notes.getText(); }
    juce::String getStatus() const { return status; }
    juce::String getPillText (int row) const;
    juce::String getFootText() const;
    juce::TextButton& getCheckNowKey() noexcept { return checkKey; }
    juce::TextButton& getUpdateAllKey() noexcept { return updateAllKey; }
    juce::TextButton& getRestartKey() noexcept { return restartKey; }
    juce::TextButton* getUpdateKey (int row);

    // The Hub: a check came back (its key's count); the studio's own new version is unpacked (MainView::installUpdate);
    // RESTART TO FINISH (MainView::restartForUpdates).
    std::function<void()> onChecked;
    std::function<void()> onCountChanged;   // (the Hub's key follows: a row updated, waiting, failed)
    std::function<void (const juce::File& unpacked, const juce::String& version)> onInstallStudio;
    std::function<void()> onRestart;

    static paragon::updates::UpdateSource studioSource();
    static juce::File downloadRoot();   // Documents/Paragon PR7-S/Updates
    void setPluginFoldersForTests (const juce::StringArray& folders);

    void paint (juce::Graphics&) override;
    void resized() override;
    void visibilityChanged() override;

private:
    class RowView;
    class List;
    pr7s::Studio& studio;
    std::vector<Row> rows;
    std::vector<std::unique_ptr<RowView>> views;
    std::unique_ptr<List> list;
    juce::Viewport viewport;
    juce::TextEditor notes;
    juce::TextButton checkKey { "CHECK NOW" }, updateAllKey { "UPDATE ALL" }, restartKey { "RESTART TO FINISH" };
    juce::String status, notesTitle;
    int selected = 0;
    bool checked = false, quietCheck = false, pluginsListed = false;
    std::optional<juce::StringArray> foldersForTests;
    juce::Rectangle<int> titleArea, notesTitleArea, footArea, statusArea;

    std::unique_ptr<paragon::updates::Job<std::vector<paragon::updates::Answer>>> checkJob;
    struct Downloaded { juce::File zip, unpacked; juce::String error; };
    std::unique_ptr<paragon::updates::Job<Downloaded>> downloadJob;
    std::vector<juce::String> queue;          // rows to update, by their key (the bundle's path)
    juce::String downloadingKey;
    std::shared_ptr<std::atomic<double>> progress;
    int shownProgress = -1;

    static juce::String keyOf (const Row&);
    int rowOfKey (const juce::String&) const;
    void startNextDownload();
    void startDownload (int row, bool install);
    void downloadDone (const juce::String& key, const Downloaded&, bool install, const juce::String& version);
    void showRowMenu (int row);
    void refreshNotes();
    void refreshKeys();
    void timerCallback() override;
};
