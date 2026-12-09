// 0.329.0 (the owner: "i have a song at 100 bpm but one of the musicians did his stuff at 200 bpm how do i
// convert his midi from 200 to 100 without changing it"): Double Speed / Half Speed for MIDI parts and notes.

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include "engine/NoteValues.h"
#include "engine/Studio.h"
#include "ui/Finish.h"
#include "ui/MainView.h"

using Catch::Matchers::WithinAbs;
using namespace pr7s;

TEST_CASE ("0.329.0: speedNotes scales the chosen notes from the earliest one", "[speed329]")
{
    const std::vector<Note> notes { { 2.0, 1.0, 40, 0.8f }, { 4.0, 0.5, 43, 0.7f }, { 8.0, 2.0, 45, 0.6f } };
    const auto twice = speedNotes (notes, { 1, 2 }, 0.5);
    CHECK (twice.notes[0] == notes[0]);                       // not chosen: untouched
    CHECK_THAT (twice.notes[1].start, WithinAbs (4.0, 1e-12)); // the earliest chosen stays
    CHECK_THAT (twice.notes[2].start, WithinAbs (6.0, 1e-12)); // 4 + (8 - 4) / 2
    CHECK_THAT (twice.notes[2].length, WithinAbs (1.0, 1e-12));
    CHECK (twice.notes[2].pitch == 45);
    CHECK (twice.notes[2].velocity == 0.6f);
    CHECK (twice.selected == std::vector<int> { 1, 2 });

    const auto all = speedNotes (notes, {}, 2.0);
    CHECK_THAT (all.notes[1].start, WithinAbs (6.0, 1e-12));   // 2 + (4 - 2) x 2
    CHECK_THAT (all.notes[1].length, WithinAbs (1.0, 1e-12));
    CHECK (all.selected.size() == 3);
}

TEST_CASE ("0.329.0: Double Speed from bar 1 turns a part recorded at 200 BPM into one for a song at 100", "[speed329]")
{
    Studio studio (false);
    const auto track = studio.getProject().tracks[0].id;
    // As it lands from a 200 BPM file: an 8-bar part from bar 9, eighths in his beats, a pitch bend at beat 4.
    Part part { 32.0, 32.0, "His riff", { { 0.0, 1.0, 40, 0.8f }, { 4.0, 2.0, 43, 0.9f }, { 30.0, 2.0, 45, 0.7f } } };
    part.controllers.push_back ({ Controller::Type::pitchbend, 0, 4.0, 10000, false });
    studio.addPart (track, part);
    // A second part on another track later on, and an audio-free check that both move together.
    const auto second = studio.addTrack ({});
    studio.addPart (second, { 64.0, 16.0, "Answer", { { 0.0, 1.0, 50, 0.8f } } });
    const auto first = studio.getProject().findTrack (track)->parts[0].id;
    const auto other = studio.getProject().findTrack (second)->parts[0].id;

    REQUIRE (studio.changePartSpeed ({ first, other }, 0.5, true));
    const auto& a = studio.getProject().findTrack (track)->parts[0];
    CHECK_THAT (a.start, WithinAbs (16.0, 1e-9));    // bar 9 of his song -> bar 5 of ours
    CHECK_THAT (a.length, WithinAbs (16.0, 1e-9));
    CHECK_THAT (a.notes[1].start, WithinAbs (2.0, 1e-9));
    CHECK_THAT (a.notes[1].length, WithinAbs (1.0, 1e-9));
    CHECK (a.notes[1].pitch == 43);
    CHECK (a.notes[1].velocity == 0.9f);
    CHECK_THAT (a.controllers[0].start, WithinAbs (2.0, 1e-9));
    CHECK (a.controllers[0].value == 10000);
    const auto& b = studio.getProject().findTrack (second)->parts[0];
    CHECK_THAT (b.start, WithinAbs (32.0, 1e-9));
    CHECK_THAT (b.length, WithinAbs (8.0, 1e-9));

    // One undo step puts both back.
    studio.undo();
    CHECK_THAT (studio.getProject().findTrack (track)->parts[0].start, WithinAbs (32.0, 1e-9));
    CHECK_THAT (studio.getProject().findTrack (second)->parts[0].length, WithinAbs (16.0, 1e-9));

    // Without "from bar 1": the earliest part stays where it starts, the other keeps its distance halved.
    REQUIRE (studio.changePartSpeed ({ first, other }, 2.0, false));
    CHECK_THAT (studio.getProject().findTrack (track)->parts[0].start, WithinAbs (32.0, 1e-9));
    CHECK_THAT (studio.getProject().findTrack (track)->parts[0].length, WithinAbs (64.0, 1e-9));
    CHECK_THAT (studio.getProject().findTrack (second)->parts[0].start, WithinAbs (96.0, 1e-9));   // 32 + 32 x 2
}

TEST_CASE ("0.329.0: audio clips and frozen tracks are left alone", "[speed329]")
{
    Studio studio (false);
    CHECK_FALSE (studio.changePartSpeed ({}, 0.5, false));
    CHECK_FALSE (studio.changePartSpeed ({ 12345 }, 0.5, false));
}

TEST_CASE ("0.329.0: the MIDI editor's Speed on the selected notes grows the part when they run past it", "[speed329][ui]")
{
    Finish::set (Finish::Type::pearlWhite, false);
    Studio studio (false);
    MainView view (studio);
    view.setSize (1500, 1300);
    const auto track = studio.getProject().tracks[0].id;
    studio.addPart (track, { 0.0, 4.0, "Riff", { { 0.0, 1.0, 40, 0.8f }, { 2.0, 1.0, 43, 0.8f } } });
    studio.dispatchPendingMessages();
    auto& arrange = view.getArrangeView();
    const auto area = arrange.getPartBounds (track, 0);
    arrange.mouseDoubleClick (juce::MouseEvent (juce::Desktop::getInstance().getMainMouseSource(), area.getCentre(),
                                                juce::ModifierKeys::leftButtonModifier, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, &arrange, &arrange,
                                                juce::Time::getCurrentTime(), area.getCentre(), juce::Time::getCurrentTime(), 2, false));
    studio.dispatchPendingMessages();
    REQUIRE (view.isKeyEditorOpen());
    auto& editor = view.getKeyEditor();

    editor.selectNotes ({ 0, 1 });
    REQUIRE (editor.changeSpeed (2.0));
    const auto* part = editor.getPart();
    CHECK_THAT (part->notes[1].start, WithinAbs (4.0, 1e-9));
    CHECK_THAT (part->notes[1].length, WithinAbs (2.0, 1e-9));
    CHECK_THAT (part->length, WithinAbs (8.0, 1e-9));   // grew to the bar line after the last note
    CHECK (editor.getSelectedNotes().size() == 2);
    studio.undo();
    CHECK_THAT (editor.getPart()->length, WithinAbs (4.0, 1e-9));

    // Nothing selected: the whole part, its length too.
    editor.selectNotes ({});
    REQUIRE (editor.changeSpeed (0.5));
    CHECK_THAT (editor.getPart()->length, WithinAbs (2.0, 1e-9));
    CHECK_THAT (editor.getPart()->notes[1].start, WithinAbs (1.0, 1e-9));

    // The commands in KEYS.
    CHECK (view.getKeyMap().find ("MIDI.DoubleSpeed") != nullptr);
    CHECK (view.getKeyMap().find ("MIDI.HalfSpeed") != nullptr);
    view.getKeyMap().run ("MIDI.HalfSpeed");
    CHECK_THAT (editor.getPart()->length, WithinAbs (4.0, 1e-9));
}
