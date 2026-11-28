#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

#include "engine/Studio.h"

// (0.271.0) The Import Options dialog of Import Tracks from Project (the manual's Import Options Dialog for Tracks):
// at the left the source song's tracks, each ticked to import and given a destination here (NEW TRACK, or one of
// this song's tracks of its kind), with SELECT ALL / DESELECT ALL / EXPAND ALL / COLLAPSE ALL (folders) / SELECT
// MATCHING / RESET and a search; at the right TRACK DATA TO BE IMPORTED (events and parts, on existing tracks
// replace or add, the import position, a range, channel and Inspector settings, automation), IMPORT POSITION
// FOR NEW TRACKS, PROJECT SETTINGS (both songs) and MEDIA FILES (copy, convert the sample rate). OK imports.
// "Selected" in the manual's buttons is the tick.
class TrackImportPage final : public juce::Component
{
public:
    TrackImportPage (pr7s::Studio&, pr7s::Studio::ImportSource);
    ~TrackImportPage() override;
    void paint (juce::Graphics&) override;
    void resized() override;

    // The rows: the source's tempo / signature / chord / marker tracks and SECTIONS row (those it has), then its tracks.
    struct Item
    {
        int source = 0;          // a track's id, or Studio::importTempoTrack...
        juce::String name, kind;
        int depth = 0;           // folders round it
        bool folder = false, open = true;
        bool ticked = false;
        int destination = 0;     // 0: a new track (global tracks: this song's)
    };
    const std::vector<Item>& getItems() const noexcept { return items; }
    const Item* findItem (int source) const;
    bool isShown (int source) const;   // not folded away or filtered out by the search

    // The buttons and fields (tests drive these).
    void setTicked (int source, bool);
    void setDestination (int source, int destination);
    void selectAll();
    void deselectAll();
    void expandAll();
    void collapseAll();
    void setFolderOpen (int source, bool);
    void selectMatching();
    void resetDestinations();
    void setSearch (const juce::String&);
    void useLocators();
    void setRange (double fromBeat, double toBeat);

    std::vector<pr7s::Studio::TrackImportChoice> getChoices() const;
    pr7s::Studio::TrackImportOptions getOptions() const;
    bool isCursorAllowed() const;   // (the manual: not with the signature track chosen)
    bool isConvertAllowed() const;  // (the manual: the rates differ and the media are copied)
    bool apply (juce::String& report);   // OK
    std::function<void (bool imported, const juce::String& report)> onClose;

    static void show (juce::Component& around, pr7s::Studio&, pr7s::Studio::ImportSource);

    juce::TextButton selectAllKey { "SELECT ALL" }, deselectAllKey { "DESELECT ALL" }, expandAllKey { "EXPAND ALL" },
                     collapseAllKey { "COLLAPSE ALL" }, matchingKey { "SELECT MATCHING" }, resetKey { "RESET" },
                     locatorsKey { "USE LOCATORS" }, okKey { "OK" }, cancelKey { "CANCEL" };
    juce::ToggleButton events { "EVENTS AND PARTS" }, replace { "REPLACE ALL EVENTS AND PARTS" }, add { "ADD EVENTS AND PARTS" },
                       absolute { "ABSOLUTE POSITION" }, relative { "RELATIVE POSITION" }, cursor { "CURSOR POSITION" },
                       range { "RANGE" }, settings { "CHANNEL AND INSPECTOR SETTINGS" }, automation { "AUTOMATION" },
                       belowSelected { "BELOW SELECTED TRACK" }, bottom { "BOTTOM OF TRACK LIST" },
                       copyMedia { "COPY TO ACTIVE PROJECT FOLDER" }, convertRate { "CONVERT SAMPLE RATE" };
    juce::TextEditor search, rangeFrom, rangeTo;

private:
    class List;
    void rebuildItems();
    void refreshList();
    void refreshEnabled();
    std::vector<juce::String> destinationNames (const Item&) const;
    juce::String describe (const pr7s::Track&) const;

    pr7s::Studio& studio;
    pr7s::Studio::ImportSource source;
    std::vector<Item> items;
    juce::String filter;
    double rangeStart = 0.0, rangeEnd = 0.0;
    std::unique_ptr<List> list;
    juce::Viewport view;
    juce::Label sourceInfo, activeInfo, note;
    std::vector<std::pair<juce::String, juce::Rectangle<int>>> headings;   // placed by resized()
};
