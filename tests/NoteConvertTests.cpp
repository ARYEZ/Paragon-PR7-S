// 0.274.0 (the owner: "highlight a section of midi and say convert selection to eighth notes, quarter notes,
// sixteenth notes, 32nd notes"; their answer: all three ways in one menu): the MIDI editor's CONVERT.

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include "engine/NoteValues.h"
#include "engine/Studio.h"
#include "ui/Finish.h"
#include "ui/MainView.h"

using Catch::Matchers::WithinAbs;
using namespace pr7s;

namespace
{
    double valueOf (const char* name)
    {
        for (const auto& v : noteValues())
            if (juce::String (v.name) == name)
                return v.beats;
        FAIL ("no value " << name);
        return 0.0;
    }
}

TEST_CASE ("0.274.0: the note values", "[convert]")
{
    CHECK (valueOf ("1/1") == 4.0);
    CHECK (valueOf ("1/8") == 0.5);
    CHECK (valueOf ("1/32") == 0.125);
    CHECK (valueOf ("1/8 DOTTED") == 0.75);
    CHECK_THAT (valueOf ("1/8 TRIPLET"), WithinAbs (1.0 / 3.0, 1e-12));
    CHECK_THAT (valueOf ("1/32 TRIPLET"), WithinAbs (1.0 / 12.0, 1e-12));
}

TEST_CASE ("0.274.0: CHOP INTO turns a held note into repeated notes of the value", "[convert]")
{
    // A held two-beat power chord (A1 + E2) and a short note left alone.
    const std::vector<Note> notes { { 0.0, 2.0, 33, 0.9f }, { 0.0, 2.0, 40, 0.9f }, { 3.0, 0.25, 45, 0.7f } };
    const auto r = convertNotes (notes, { 0, 1 }, 4.0, 0.5, NoteConvert::chop);
    REQUIRE (r.notes.size() == 9);   // four hits each, the third note untouched
    int a = 0;
    for (const auto& n : r.notes)
        if (n.pitch == 33)
        {
            CHECK_THAT (n.start, WithinAbs (0.5 * a, 1e-9));
            CHECK_THAT (n.length, WithinAbs (0.5, 1e-9));
            CHECK (n.velocity == 0.9f);
            ++a;
        }
    CHECK (a == 4);
    CHECK (r.selected.size() == 8);
    CHECK (r.notes.back().start == 3.0);   // the other note where it was
    CHECK (r.notes.back().length == 0.25);

    // A note a hair over three eighths: three hits, no click of a fourth.
    const auto hair = convertNotes ({ { 0.0, 1.52, 40, 0.8f } }, {}, 0.0, 0.5, NoteConvert::chop);
    CHECK (hair.notes.size() == 3);
    // A note 1.3 beats long in eighths: three hits, the last one cut to the note's end.
    const auto cut = convertNotes ({ { 0.0, 1.3, 40, 0.8f } }, {}, 0.0, 0.5, NoteConvert::chop);
    REQUIRE (cut.notes.size() == 3);
    CHECK_THAT (cut.notes[2].length, WithinAbs (0.3, 1e-9));
    // Shorter than the value: left as it is.
    const auto shortOne = convertNotes ({ { 1.0, 0.2, 40, 0.8f } }, {}, 0.0, 0.5, NoteConvert::chop);
    REQUIRE (shortOne.notes.size() == 1);
    CHECK (shortOne.notes[0].length == 0.2);
}

TEST_CASE ("0.274.0: SET LENGTHS TO keeps starts and pitches, and never runs into the next note of the pitch", "[convert]")
{
    const std::vector<Note> notes { { 0.0, 0.1, 60, 0.8f }, { 1.0, 3.0, 64, 0.8f }, { 0.25, 0.1, 60, 0.8f } };
    const auto r = convertNotes (notes, {}, 0.0, 1.0, NoteConvert::setLength);
    REQUIRE (r.notes.size() == 3);
    CHECK (r.notes[0].start == 0.0);
    CHECK_THAT (r.notes[0].length, WithinAbs (0.25, 1e-9));   // a quarter, but the next C starts at 0.25
    CHECK (r.notes[1].length == 1.0);
    CHECK (r.notes[1].pitch == 64);
    CHECK (r.notes[2].length == 1.0);
}

TEST_CASE ("0.274.0: SNAP STARTS AND LENGTHS TO puts starts on the song's grid and lengths in whole values", "[convert]")
{
    // A part starting at beat 4.1 (not on the grid): starts snap in song beats.
    const std::vector<Note> notes { { 0.32, 0.43, 60, 0.8f }, { 0.95, 1.1, 62, 0.8f }, { 2.4, 0.05, 64, 0.8f } };
    const auto r = convertNotes (notes, {}, 4.1, 0.5, NoteConvert::snap);
    REQUIRE (r.notes.size() == 3);
    CHECK_THAT (4.1 + r.notes[0].start, WithinAbs (4.5, 1e-9));   // 4.42 to 4.5
    CHECK_THAT (r.notes[0].length, WithinAbs (0.5, 1e-9));
    CHECK_THAT (4.1 + r.notes[1].start, WithinAbs (5.0, 1e-9));   // 5.05 to 5.0
    CHECK_THAT (r.notes[1].length, WithinAbs (1.0, 1e-9));
    CHECK_THAT (r.notes[2].length, WithinAbs (0.5, 1e-9));        // at least one value
    // Never before the part's start (as QUANTIZE): 4.15 would snap to 4.0, before the part at 4.1.
    const auto early = convertNotes ({ { 0.05, 0.5, 60, 0.8f } }, {}, 4.1, 0.5, NoteConvert::snap);
    CHECK (early.notes[0].start == 0.0);

    // Two of one pitch snapping onto one start: the louder stays.
    const auto twins = convertNotes ({ { 0.9, 0.5, 60, 0.5f }, { 1.1, 0.5, 60, 0.9f } }, {}, 0.0, 1.0, NoteConvert::snap);
    REQUIRE (twins.notes.size() == 1);
    CHECK (twins.notes[0].velocity == 0.9f);
    // A converted note landing on an untouched one of its pitch goes; the untouched one stays.
    const auto onto = convertNotes ({ { 0.9, 0.5, 60, 0.9f }, { 1.0, 0.5, 60, 0.4f } }, { 0 }, 0.0, 1.0, NoteConvert::snap);
    REQUIRE (onto.notes.size() == 1);
    CHECK (onto.notes[0].velocity == 0.4f);
    CHECK (onto.selected.empty());
}

TEST_CASE ("0.274.0: the MIDI editor's CONVERT: the selection converted in one undo step, the result selected", "[convert][ui]")
{
    Finish::set (Finish::Type::pearlWhite, false);
    Studio studio (false);
    MainView view (studio);
    view.setSize (1500, 1300);
    const auto track = studio.getProject().tracks[0].id;
    studio.addPart (track, { 0.0, 4.0, "Riff", { { 0.0, 2.0, 40, 0.8f }, { 2.0, 1.0, 52, 0.8f } } });
    studio.dispatchPendingMessages();
    auto& arrange = view.getArrangeView();
    const auto area = arrange.getPartBounds (track, 0);
    arrange.mouseDoubleClick (juce::MouseEvent (juce::Desktop::getInstance().getMainMouseSource(), area.getCentre(),
                                                juce::ModifierKeys::leftButtonModifier, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, &arrange, &arrange,
                                                juce::Time::getCurrentTime(), area.getCentre(), juce::Time::getCurrentTime(), 2, false));
    studio.dispatchPendingMessages();
    REQUIRE (view.isKeyEditorOpen());
    auto& editor = view.getKeyEditor();
    CHECK (editor.getConvertKey().isVisible());
    CHECK (editor.getConvertKey().getHeight() > 0);

    editor.selectNotes ({ 0 });
    REQUIRE (editor.convertSelected (NoteConvert::chop, 0.25));
    const auto notes = editor.getPart()->notes;
    CHECK (notes.size() == 9);   // eight sixteenths and the other note
    CHECK (editor.getSelectedNotes().size() == 8);
    for (const auto i : editor.getSelectedNotes())
        CHECK (notes[(size_t) i].pitch == 40);
    studio.undo();
    CHECK (editor.getPart()->notes.size() == 2);

    // Nothing selected: the whole part, as QUANTIZE.
    editor.selectNotes ({});
    REQUIRE (editor.convertSelected (NoteConvert::setLength, 0.125));
    for (const auto& n : editor.getPart()->notes)
        CHECK (n.length == 0.125);
    // Again: nothing changes, nothing written.
    CHECK_FALSE (editor.convertSelected (NoteConvert::setLength, 0.125));
}

TEST_CASE ("0.275.0: every CONVERT choice is a command in KEYS, acting only while the MIDI editor is open", "[convert][ui]")
{
    Finish::set (Finish::Type::pearlWhite, false);
    Studio studio (false);
    MainView view (studio);
    view.setSize (1500, 1300);
    auto& keys = view.getKeyMap();
    // Three ways x fifteen values.
    for (const auto* way : { "Chop", "Length", "Snap" })
        for (const auto* value : { "1_1", "1_8", "1_32", "1_8_Dotted", "1_16_Triplet", "1_32_Triplet" })
            CHECK (keys.find (juce::String ("MIDI.Convert.") + way + "." + value) != nullptr);
    const auto* chop = keys.find ("MIDI.Convert.Chop.1_8");
    REQUIRE (chop != nullptr);
    CHECK (chop->name == "Convert: Chop Into 1/8");
    CHECK (chop->category == "MIDI");
    CHECK (keys.find ("MIDI.Convert.Snap.1_4_Dotted")->name == "Convert: Snap Starts and Lengths To 1/4 Dotted");

    const auto track = studio.getProject().tracks[0].id;
    studio.addPart (track, { 0.0, 4.0, "Riff", { { 0.0, 2.0, 40, 0.8f } } });
    studio.dispatchPendingMessages();
    // The editor closed: nothing happens.
    keys.run ("MIDI.Convert.Chop.1_8");
    CHECK (studio.getProject().tracks[0].parts[0].notes.size() == 1);

    auto& arrange = view.getArrangeView();
    const auto area = arrange.getPartBounds (track, 0);
    arrange.mouseDoubleClick (juce::MouseEvent (juce::Desktop::getInstance().getMainMouseSource(), area.getCentre(),
                                                juce::ModifierKeys::leftButtonModifier, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, &arrange, &arrange,
                                                juce::Time::getCurrentTime(), area.getCentre(), juce::Time::getCurrentTime(), 2, false));
    studio.dispatchPendingMessages();
    REQUIRE (view.isKeyEditorOpen());
    keys.run ("MIDI.Convert.Chop.1_8");
    CHECK (view.getKeyEditor().getPart()->notes.size() == 4);
    // A key given to it in KEYS runs it.
    const juce::KeyPress f13 (juce::KeyPress::F13Key);
    keys.assign ("MIDI.Convert.Length.1_16", f13);
    bool swallowed = false;
    CHECK (keys.handle (f13, swallowed));
    for (const auto& n : view.getKeyEditor().getPart()->notes)
        CHECK (n.length == 0.25);
}
