// (0.309.0) The arrangement's part bodies drawn solid: the same colour the see-through fill gave.

#include <catch2/catch_test_macros.hpp>

#include "engine/Studio.h"
#include "ui/ArrangeView.h"
#include "ui/Finish.h"
#include "ui/MainView.h"

using namespace pr7s;

TEST_CASE ("0.309.0: a part's body is solid, its row's colour with the part's blended in", "[speed309][ui]")
{
    Studio studio { false };
    MainView view { studio };
    Finish::set (Finish::Type::pearlWhite, false);
    view.setSize (1500, 900);
    const auto id = studio.getProject().tracks[0].id;
    Part part;
    part.start = 4.0;
    part.length = 8.0;
    part.name = "Empty";
    studio.addPart (id, part);
    studio.dispatchPendingMessages();

    auto& arrange = view.getArrangeView();
    const auto before = arrange.getSolidBodiesDrawn();
    const auto image = arrange.createComponentSnapshot (arrange.getLocalBounds(), true, 1.0f);
    CHECK (arrange.getSolidBodiesDrawn() > before);

    const auto& track = *studio.getProject().findTrack (id);
    const auto& timeline = view.getTimeline();
    float top = -1.0f;
    for (const auto& row : timeline.layout (studio))
        if (row.kind == Timeline::Row::Kind::track && row.busId == id)
            top = arrange.rowTop (row);
    REQUIRE (top >= 0.0f);
    // A pixel low in the body (under the title strip), and the row beside the part at the same height.
    const auto y = (int) (top + (float) timeline.trackRowHeight() - 10.0f);
    const auto inside = (int) timeline.xForBeat (part.start + 1.3);
    const auto body = image.getPixelAt (inside, y);
    auto best = 1000;
    for (const auto beat : { 13.3, 13.7, 14.4, 15.6 })
    {
        const auto outside = image.getPixelAt ((int) timeline.xForBeat (beat), y);
        const auto expected = outside.overlaidWith (track.colour.withAlpha (0.05f));
        best = juce::jmin (best, juce::jmax (std::abs (body.getRed() - expected.getRed()), std::abs (body.getGreen() - expected.getGreen()),
                                             std::abs (body.getBlue() - expected.getBlue())));
    }
    CHECK (best <= 2);
}
