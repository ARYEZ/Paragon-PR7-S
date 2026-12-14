#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

#include "engine/Studio.h"

// (0.338.0, the owner: "push a button ... once it confirms we want to change the key it would automatically use the
// oracle system to tune the audio (vocals) and also edit the midi") The confirm page of the SECTIONS row's KEY menu:
// what moves (the MIDI tracks and chords; every audio track with a way of its own: ORACLE for vocals, the time-stretcher
// for the rest, or not moved), then MOVE THE SONG (Studio::moveSongToKey: one undo step) or CANCEL.
class KeyMovePage final : public juce::Component
{
public:
    KeyMovePage (pr7s::Studio&, const pr7s::Key& to);
    void paint (juce::Graphics&) override;
    void resized() override;

    const pr7s::Studio::KeyMovePlan& getPlan() const noexcept { return plan; }
    void setWay (int trackId, pr7s::Studio::KeyMoveWay);
    bool move (juce::String& error);      // MOVE THE SONG (the work; onClose is the key's)
    std::function<void (bool moved, const juce::String& error)> onClose;
    // The work behind the progress box (MainView: a stage round it); none: Studio::moveSongToKey alone.
    std::function<bool (const pr7s::Studio::KeyMovePlan&, juce::String& error)> runMove;

    static void show (juce::Component& around, pr7s::Studio&, const pr7s::Key& to,
                      std::function<bool (const pr7s::Studio::KeyMovePlan&, juce::String&)> runMove);

    juce::TextButton moveKey { "MOVE THE SONG" }, cancelKey { "CANCEL" };
    juce::ComboBox* getWayBox (int trackId);
    static constexpr int width = 620;

private:
    pr7s::Studio& studio;
    pr7s::Studio::KeyMovePlan plan;
    juce::OwnedArray<juce::ComboBox> boxes;
    juce::Viewport view;
    juce::Component list;
    int headerHeight() const;
    juce::StringArray lines() const;
    static constexpr int rowHeight = 34, footHeight = 58;
};
