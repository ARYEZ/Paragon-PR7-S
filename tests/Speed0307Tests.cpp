#include <catch2/catch_test_macros.hpp>

#include "engine/Studio.h"
#include "engine/SectionTypes.h"

// (0.307.0) The speed pass: what each change keeps the same.

using namespace pr7s;

TEST_CASE ("0.307.0: the section-type lookup by name gives what the list says, any case and spacing", "[speed307]")
{
    const auto verses = sectionTypesFor ("Verse");
    auto checked = 0;
    for (const auto& type : verses)
        if (isRound3Type (type.name))
        {
            const auto guitar = round3Approaches (type.name, ComposerLayer::guitar);
            CHECK (round3Approaches ("  " + type.name.toLowerCase() + " ", ComposerLayer::guitar) == guitar);
            CHECK (isRound3Type (type.name.toLowerCase()));
            ++checked;
        }
    CHECK (checked > 50);
    CHECK_FALSE (isRound3Type ("NOT A TYPE AT ALL"));
    CHECK (round3Approaches ("NOT A TYPE AT ALL", ComposerLayer::drums).isEmpty());
}

TEST_CASE ("0.307.0: a block's key changed leaves a track with nothing in it uncopied", "[speed307]")
{
    Studio studio (false);
    const auto early = studio.getProject().tracks[0].id;
    const auto late = studio.addTrack (Instrument {});
    studio.appendSongSection ("Verse", 4);
    studio.appendSongSection ("Chorus", 4);
    studio.addPart (early, { 0.0, 16.0, "Verse", { { 0.0, 1.0, 57, 0.8f } } });
    studio.addPart (late, { 16.0, 16.0, "Chorus", { { 0.0, 1.0, 57, 0.8f } } });
    studio.setOneKey (false);
    const auto kept = studio.getProject().findTrack (late)->parts;   // (a copy: shares the list)
    REQUIRE (kept.sharesWith (studio.getProject().findTrack (late)->parts));
    studio.setSongSectionKey (0, Key::fromPitchClass (2, true));     // (the verse: only the early track has notes there)
    CHECK (kept.sharesWith (studio.getProject().findTrack (late)->parts));
    CHECK (studio.getProject().findTrack (early)->parts[0].notes[0].pitch != 57);   // (the early one moved)
}

TEST_CASE ("0.307.0: tracks added and removed are still found by the engine", "[speed307]")
{
    Studio studio (false);
    std::vector<int> ids { studio.getProject().tracks[0].id };
    for (int i = 0; i < 5; ++i)
        ids.push_back (studio.addTrack (Instrument {}));
    studio.removeTrack (ids[2]);
    CHECK (studio.getEngine().getInstrument (ids[2]) == nullptr);
    for (const auto id : { ids[0], ids[1], ids[3], ids[4], ids[5] })
        CHECK (studio.getEngine().getInstrument (id) != nullptr);
}
