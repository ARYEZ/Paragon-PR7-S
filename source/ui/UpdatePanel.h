#pragma once

#include "engine/Updates.h"
#include <juce_gui_basics/juce_gui_basics.h>

// CHECK FOR UPDATES (0.296.0): the Hub's page with the answer, in the Hub's look.
// "CHECKING...", "UP TO DATE: 0.296.0", "0.297.0 IS READY" with every newer
// version's notes in a scrolling view and UPDATE NOW / DOWNLOAD ONLY / LATER,
// "UPDATED TO 0.297.0" once after an update, or what went wrong with TRY AGAIN.
// The Hub owns it and does the work (engine/Updates.h); the panel only shows.
class UpdatePanel final : public juce::Component
{
public:
    enum class State { idle, checking, upToDate, ready, failed, installed, notInstalled };

    UpdatePanel();

    void showChecking();
    void showAnswer (const paragon::updates::Answer&, const juce::String& currentVersion, const juce::String& notesEndAt);
    void showFailed (const juce::String& why);
    void showInstalled (const juce::String& version);
    void showNotInstalled (const juce::String& version, const juce::String& why);
    // A line under the keys (a download's outcome, "the files are in ...").
    void setStatus (const juce::String&);
    void setBusy (bool);   // (a download running: the keys off)

    State getState() const noexcept { return state; }
    juce::String getTitle() const { return title; }
    juce::String getSubtitle() const { return subtitle; }
    juce::String getNotes() const { return notes.getText(); }
    juce::String getStatus() const { return status; }
    juce::TextButton& getUpdateNowKey() noexcept { return updateNow; }
    juce::TextButton& getDownloadKey() noexcept { return downloadOnly; }
    juce::TextButton& getLaterKey() noexcept { return later; }
    juce::TextButton& getCheckAgainKey() noexcept { return checkAgain; }

    std::function<void()> onUpdateNow, onDownloadOnly, onLater, onCheckAgain;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    State state = State::idle;
    juce::String title, subtitle, status;
    juce::TextEditor notes;
    juce::TextButton updateNow { "UPDATE NOW" }, downloadOnly { "DOWNLOAD ONLY" }, later { "LATER" }, checkAgain { "CHECK AGAIN" };
    juce::Rectangle<int> titleArea, subtitleArea, statusArea;
    void refreshKeys();
};
