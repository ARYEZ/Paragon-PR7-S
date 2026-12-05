#include "engine/OptionFeel.h"
#include "ui/SectionEditor.h"
// The arrangement's SECTIONS row (0.90.0, the owner's song engine): the song as blocks, each a section's name and
// its length in bars, end to end from bar 1. Clicked, dragged to another place in the order (the music in it goes
// with it: Studio::moveSongSection), double-clicked to open the composer on it, right-clicked for its menu.

#include "ArrangeView.h"
#include "engine/SectionTypes.h"

#include "ui/ParagonLookAndFeel.h"
#include "ui/ChordUi.h"
#include "ui/InfoEntry.h"

namespace
{
    const juce::Colour pearl { 0xfff4eeea };
    constexpr float dragStart = 6.0f;   // px before a press becomes a drag
    // (0.297.1) The block menu's Type items: STANDARD, then each type from + 1. They were 4000 / 4001 + i and
    // read only below 4100, so a type past the 99th couldn't be picked (and past the 199th ran into Into the Next's 4200).
    constexpr int typeItems = 10000;
    const int lengthChoices[] { 1, 2, 4, 6, 8, 12, 16, 24, 32 };

    // A block's colour by its kind (the family's tints only): verses orange, choruses pink, bridges and breakdowns
    // red, intros and endings pale, solos a deep pink.
    juce::Colour sectionColour (const juce::String& name)
    {
        switch (pr7s::composerSectionFor (name))
        {
            case 0: return pr7s::FamilyColours::paletteColour (4, 6);   // intro
            case 1: return pr7s::FamilyColours::orange;                 // verse (pre-chorus, riff)
            case 2: return pr7s::FamilyColours::pink;                   // chorus (and its kin)
            case 3: return pr7s::FamilyColours::red;                    // bridge
            case 4: return pr7s::FamilyColours::paletteColour (4, 1);   // breakdown
            case 5: return pr7s::FamilyColours::paletteColour (6, 6);   // ending
            case 6: return pr7s::FamilyColours::paletteColour (1, 3);   // solo
            default: return pr7s::FamilyColours::orange;
        }
    }
}

std::vector<int> ArrangeView::shownSectionStarts() const
{
    const auto& blocks = studio.getSongSections().blocks;
    std::vector<int> starts;
    for (const auto& b : blocks)
        starts.push_back (b.firstBar);
    const auto count = (int) blocks.size();
    if (drag == Drag::sectionMove && dragMoved && juce::isPositiveAndBelow (sectionDragFrom, count) && sectionDragTo >= 0)
    {
        // (0.283.0) As it would be let go: the others from where it lands pushed as far as it needs.
        std::vector<pr7s::SongSection> others;
        for (int i = 0; i < count; ++i)
            if (i != sectionDragFrom)
                others.push_back (blocks[(size_t) i]);
        const auto drop = pr7s::Studio::dropAmong (others, blocks[(size_t) sectionDragFrom].bars, sectionDragTo);
        for (int i = 0, k = 0; i < count; ++i)
            if (i != sectionDragFrom)
                starts[(size_t) i] = drop.starts[(size_t) k++];
        starts[(size_t) sectionDragFrom] = drop.start;
    }
    else if (isSectionResizing() && dragMoved && sectionResizePreview.size() == blocks.size())
    {
        // (0.311.0) Its edge on the way: the blocks as they'd be let go.
        for (int i = 0; i < count; ++i)
            starts[(size_t) i] = sectionResizePreview[(size_t) i].firstBar;
    }
    return starts;
}

std::vector<int> ArrangeView::shownSectionOrder() const
{
    const auto starts = shownSectionStarts();
    std::vector<int> order;
    for (int i = 0; i < (int) starts.size(); ++i)
        order.push_back (i);
    std::stable_sort (order.begin(), order.end(), [&starts] (int x, int y) { return starts[(size_t) x] < starts[(size_t) y]; });
    return order;
}

int ArrangeView::sectionBarAt (float x) const
{
    return studio.getSignatureMap().barAt (juce::jmax (0.0, timeline.beatForX (x)));
}

juce::Rectangle<float> ArrangeView::getSectionArea() const
{
    std::vector<Timeline::Row> made;
    for (const auto& row : rowsNow (made))
        if (row.kind == Timeline::Row::Kind::sections)
            return juce::Rectangle<float> (0.0f, rowTop (row), (float) getWidth(), (float) row.height).reduced (0.0f, 3.0f);
    return {};
}

juce::Rectangle<float> ArrangeView::getSectionBounds (int index) const
{
    const auto area = getSectionArea();
    const auto& blocks = studio.getSongSections().blocks;
    if (area.isEmpty() || ! juce::isPositiveAndBelow (index, (int) blocks.size()))
        return {};
    const auto& signatures = studio.getSignatureMap();   // (0.229.0: the kept map, not a new one per block)
    const auto bar = shownSectionStarts()[(size_t) index];
    const auto bars = isSectionResizing() && dragMoved && sectionResizePreview.size() == blocks.size() ? sectionResizePreview[(size_t) index].bars : blocks[(size_t) index].bars;
    const auto x1 = timeline.xForBeat (signatures.beatOfBar (bar));
    const auto x2 = timeline.xForBeat (signatures.beatOfBar (bar + bars));
    return { x1 + 1.0f, area.getY(), juce::jmax (3.0f, x2 - x1 - 2.0f), area.getHeight() };
}

std::vector<ArrangeView::SectionPlaceShown> ArrangeView::sectionPlacesShown() const
{
    // (0.229.0) Every block's bounds and number in one walk (the row's paint asked for each block from the start:
    // with 30 blocks, 90 walks and 60 signature maps a frame).
    const auto area = getSectionArea();
    const auto& blocks = studio.getSongSections().blocks;
    std::vector<SectionPlaceShown> out (blocks.size());
    if (area.isEmpty())
        return out;
    const auto& signatures = studio.getSignatureMap();
    const auto starts = shownSectionStarts();
    auto number = 1;
    for (const auto i : shownSectionOrder())
    {
        const auto& b = blocks[(size_t) i];
        const auto bar = starts[(size_t) i];
        const auto bars = isSectionResizing() && dragMoved && sectionResizePreview.size() == blocks.size() ? sectionResizePreview[(size_t) i].bars : b.bars;
        const auto x1 = timeline.xForBeat (signatures.beatOfBar (bar));
        const auto x2 = timeline.xForBeat (signatures.beatOfBar (bar + bars));
        out[(size_t) i] = { { x1 + 1.0f, area.getY(), juce::jmax (3.0f, x2 - x1 - 2.0f), area.getHeight() }, number++ };
    }
    return out;
}

juce::Rectangle<float> ArrangeView::numberBoxIn (juce::Rectangle<float> bounds, int number)
{
    if (bounds.getWidth() < 60.0f || bounds.getHeight() < 20.0f)
        return {};
    const auto h = juce::jmin (18.0f, bounds.getHeight() - 8.0f);
    const auto digits = juce::String (number).length();
    return { bounds.getX() + 5.0f, bounds.getY() + 4.0f, h * 0.62f * (float) juce::jmax (2, digits) + 6.0f, h };
}

juce::Rectangle<float> ArrangeView::getSectionNumberBox (int index) const
{
    return numberBoxIn (getSectionBounds (index), sectionNumberOf (index));
}

int ArrangeView::sectionNumberOf (int index) const
{
    const auto order = shownSectionOrder();
    const auto at = std::find (order.begin(), order.end(), index);
    return at == order.end() ? -1 : (int) (at - order.begin()) + 1;
}

bool ArrangeView::moveSectionToNumber (int index, int number)
{
    const auto count = (int) studio.getSongSections().blocks.size();
    if (! juce::isPositiveAndBelow (index, count) || number < 1)
        return false;
    const auto to = juce::jmin (number, count) - 1;
    if (to == index)
        return false;
    const auto moved = studio.moveSongSection (index, to);   // (the selection is by id: it stays on the moved block)
    repaint();
    return moved;
}

void ArrangeView::editSectionNumber (int index)
{
    closeSectionNumber();
    const auto box = getSectionNumberBox (index);
    if (box.isEmpty())
        return;
    sectionNumberId = studio.getSongSections().blocks[(size_t) index].id;
    auto entry = std::make_unique<InfoEntry>();
    entry->setFont (ParagonLookAndFeel::titleFont (box.getHeight() * 0.95f));
    entry->setJustification (juce::Justification::centred);
    entry->setInputRestrictions (3, "0123456789");
    entry->setColour (juce::TextEditor::backgroundColourId, juce::Colours::black);
    entry->setColour (juce::TextEditor::outlineColourId, juce::Colour (pr7s::FamilyColours::red));
    entry->setColour (juce::TextEditor::focusedOutlineColourId, juce::Colour (pr7s::FamilyColours::pink));
    entry->setText (juce::String (sectionNumberOf (index)), false);
    entry->setBounds (box.expanded (6.0f, 2.0f).withWidth (juce::jmax (box.getWidth() + 12.0f, 40.0f)).toNearestInt());
    juce::Component::SafePointer<ArrangeView> self (this);
    entry->onEnter = [self] (bool) { if (self) self->commitSectionNumber(); };
    entry->onReturnKey = [self] { if (self) self->commitSectionNumber(); };
    entry->onEscapeKey = [self] { if (self) juce::MessageManager::callAsync ([self] { if (self) self->closeSectionNumber(); }); };
    entry->onFocusLost = [self] { if (self) self->commitSectionNumber(); };   // (as the track list's numbers: leaving it applies it)
    addAndMakeVisible (*entry);
    entry->selectAll();
    entry->grabKeyboardFocus();
    sectionNumberEntry = std::move (entry);
}

void ArrangeView::commitSectionNumber()
{
    if (sectionNumberEntry == nullptr)
        return;
    const auto text = sectionNumberEntry->getText().trim();
    const auto id = sectionNumberId;
    sectionNumberEntry->onFocusLost = nullptr;
    sectionNumberEntry->setVisible (false);
    // The box goes after its own callback has returned (a component mustn't be deleted inside it).
    juce::Component::SafePointer<ArrangeView> self (this);
    juce::MessageManager::callAsync ([self] { if (self) self->closeSectionNumber(); });
    sectionNumberId = 0;
    const auto index = studio.getSongSections().indexOf (id);
    if (index >= 0 && text.containsOnly ("0123456789") && text.isNotEmpty())
        moveSectionToNumber (index, text.getIntValue());
}

void ArrangeView::closeSectionNumber()
{
    if (sectionNumberEntry == nullptr)
        return;
    sectionNumberEntry->onFocusLost = nullptr;
    sectionNumberEntry.reset();
    sectionNumberId = 0;
}

int ArrangeView::sectionBarLineAt (float x) const
{
    const auto& signatures = studio.getSignatureMap();
    const auto beat = juce::jmax (0.0, timeline.beatForX (x));
    const auto bar = signatures.barAt (beat);
    const auto from = signatures.beatOfBar (bar), to = signatures.beatOfBar (bar + 1);
    return beat - from > (to - from) * 0.5 ? bar + 1 : bar;
}

int ArrangeView::sectionEdgeAt (juce::Point<float> at, bool& atStart) const
{
    // (0.284.0) Within 8 px (0.311.0; was 5) of a block's edge, inside or outside it, on blocks wide enough to keep their middle for moving; two blocks
    // end to end: the nearer edge.
    const auto shown = sectionPlacesShown();
    auto best = -1;
    auto nearest = sectionEdgeGrab + 0.001f;
    for (int i = 0; i < (int) shown.size(); ++i)
    {
        const auto bounds = shown[(size_t) i].bounds;
        if (bounds.getWidth() < 10.0f || at.y < bounds.getY() || at.y > bounds.getBottom())
            continue;
        if (const auto d = std::abs (at.x - bounds.getRight()); d < nearest)
        {
            nearest = d;
            best = i;
            atStart = false;
        }
        if (const auto d = std::abs (at.x - bounds.getX()); d < nearest)
        {
            nearest = d;
            best = i;
            atStart = true;
        }
    }
    return best;
}

int ArrangeView::sectionBlockAt (juce::Point<float> at) const
{
    const auto shown = sectionPlacesShown();
    for (int i = 0; i < (int) shown.size(); ++i)
        if (shown[(size_t) i].bounds.expanded (1.0f, 0.0f).contains (at))
            return i;
    return -1;
}

int ArrangeView::getSelectedSection() const noexcept
{
    return sectionSelectedId > 0 ? studio.getSongSections().indexOf (sectionSelectedId) : -1;
}

void ArrangeView::selectSection (int index)
{
    const auto& blocks = studio.getSongSections().blocks;
    sectionSelectedId = juce::isPositiveAndBelow (index, (int) blocks.size()) ? blocks[(size_t) index].id : 0;
    repaint();
}

void ArrangeView::paintSections (juce::Graphics& g, const Timeline::Row& row)
{
    const auto area = juce::Rectangle<float> (0.0f, rowTop (row), (float) getWidth(), (float) row.height).reduced (0.0f, 3.0f);
    const auto& blocks = studio.getSongSections().blocks;
    const auto clip = g.getClipBounds().toFloat();
    const auto selected = getSelectedSection();
    if (blocks.empty())
    {
        // (0.165.0: its words in paintPinned: they stay put on the screen)
        return;
    }
    const auto shown = sectionPlacesShown();
    for (int i = 0; i < (int) blocks.size(); ++i)
    {
        const auto bounds = shown[(size_t) i].bounds;
        if (bounds.getRight() < clip.getX() || bounds.getX() > clip.getRight())
            continue;
        const auto& b = blocks[(size_t) i];
        const auto tint = sectionColour (b.name);
        const auto dragged = (drag == Drag::sectionMove || isSectionResizing()) && i == sectionDragFrom;
        const auto isSelected = i == selected;
        const auto draft = studio.isSectionsDraft();
        g.setColour (tint.withAlpha (isSelected || dragged ? 0.62f : (draft ? 0.18f : 0.32f)));
        g.fillRoundedRectangle (bounds, 4.0f);
        g.setColour (dragged ? pearl : tint.withAlpha (isSelected ? 1.0f : 0.85f));
        if (draft && ! dragged && ! isSelected)
        {
            // (0.306.0) A draft from FIND THE SECTIONS: a dashed edge (a guess, waiting for ACCEPT).
            juce::Path edge, dashed;
            edge.addRoundedRectangle (bounds.reduced (0.5f), 4.0f);
            const float dashes[] { 6.0f, 4.0f };
            juce::PathStrokeType (1.4f).createDashedStroke (dashed, edge, dashes, 2);
            g.fillPath (dashed);
        }
        else
            g.drawRoundedRectangle (bounds.reduced (0.5f), 4.0f, dragged || isSelected ? 2.0f : 1.0f);
        auto text = bounds.reduced (8.0f, 2.0f);
        // (0.229.0) Its place in a box at its top left; double-click it to type another.
        const auto numberBox = numberBoxIn (bounds, shown[(size_t) i].number);
        if (! numberBox.isEmpty())
        {
            g.setColour (juce::Colour (0xff141116).withAlpha (0.78f));
            g.fillRoundedRectangle (numberBox, 3.0f);
            g.setColour (tint.withAlpha (isSelected || dragged ? 1.0f : 0.7f));
            g.drawRoundedRectangle (numberBox.reduced (0.5f), 3.0f, 1.0f);
            g.setColour (juce::Colours::white);
            // (0.246.0, the owner: the numbers stood out of their boxes) titleFont draws Bebas 1.3x the asked height:
            // asked for 0.6 of the box, the figures fill about three quarters of it, and shrink to fit its width.
            juce::Font font (ParagonLookAndFeel::titleFont (numberBox.getHeight() * 0.6f));
            const auto number = juce::String (shown[(size_t) i].number);
            const auto wide = juce::GlyphArrangement::getStringWidth (font, number);
            if (wide > numberBox.getWidth() - 4.0f && wide > 0.0f)
                font = font.withHeight (font.getHeight() * (numberBox.getWidth() - 4.0f) / wide);
            g.setFont (font);
            g.drawText (number, numberBox, juce::Justification::centred, false);
            text.setLeft (numberBox.getRight() + 6.0f);
        }
        if (text.getWidth() < 14.0f)
            continue;
        // (0.91.0) A linked copy: two links of a chain at its top right.
        if (b.link > 0 && text.getWidth() > 60.0f)
        {
            const auto h = juce::jmin (10.0f, bounds.getHeight() * 0.28f);
            const auto at = juce::Point<float> (bounds.getRight() - 8.0f - h * 1.6f, bounds.getY() + 4.0f);
            g.setColour (pearl.withAlpha (0.9f));
            g.drawRoundedRectangle ({ at.x, at.y, h * 1.0f, h * 0.62f }, h * 0.3f, 1.4f);
            g.drawRoundedRectangle ({ at.x + h * 0.6f, at.y + h * 0.3f, h * 1.0f, h * 0.62f }, h * 0.3f, 1.4f);
            text.removeFromRight (h * 1.8f);
        }
        g.setColour (isSelected || dragged ? juce::Colours::white : ParagonColours::text);
        g.setFont (ParagonLookAndFeel::titleFont (juce::jmin (18.0f, bounds.getHeight() * 0.55f)));
        auto label = pr7s::sectionLabel (blocks, i).toUpperCase();
        // (0.94.0) Its type on a line of its own under the name, where the block is tall enough.
        if (b.type.isNotEmpty() && text.getHeight() >= 26.0f)
        {
            auto typeLine = text.removeFromBottom (text.getHeight() * 0.38f);
            g.setFont (ParagonLookAndFeel::titleFont (juce::jmin (12.0f, typeLine.getHeight() + 1.0f)));
            ParagonColours::setTextFill (g, isSelected || dragged ? juce::Colours::white.withAlpha (0.85f) : ParagonColours::accent, b.type, typeLine, juce::Justification::centredLeft);
            g.drawText (b.type, typeLine, juce::Justification::centredLeft, true);
            g.setColour (isSelected || dragged ? juce::Colours::white : ParagonColours::text);
            g.setFont (ParagonLookAndFeel::titleFont (juce::jmin (16.0f, text.getHeight())));
        }
        else if (b.type.isNotEmpty())
            label << " - " << b.type;
        // (0.104.0) Its transition: a pink edge at its end and the name after the bars.
        if (b.transition.isNotEmpty())
        {
            g.setColour (juce::Colour (pr7s::FamilyColours::pink).withAlpha (0.9f));
            g.fillRoundedRectangle (bounds.withLeft (bounds.getRight() - 4.0f).reduced (0.0f, 2.0f), 2.0f);
        }
        // (0.114.0) Its own key, when the song's sections aren't all in one key.
        const auto ownKey = ! studio.isOneKey() && juce::isPositiveAndBelow (b.key, (int) pr7s::Key::all().size())
                              ? " - " + ChordUi::spokenKey (pr7s::Key::all()[(size_t) b.key]).toUpperCase() : juce::String();
        const auto bars = juce::String (b.bars) + (b.bars == 1 ? " BAR" : " BARS") + ownKey + (b.riff > 0 ? juce::String (" - RIFF") : juce::String())   // (0.226.0: built around its own riff)
                        + (b.transition.isNotEmpty() ? " - " + b.transition : juce::String());
        const auto barsWidth = juce::GlyphArrangement::getStringWidth (juce::Font (ParagonLookAndFeel::titleFont (12.0f)), bars) + 6.0f;
        if (text.getWidth() > barsWidth * 2.5f)
        {
            g.drawText (label, text.withTrimmedRight (barsWidth), juce::Justification::centredLeft, true);
            g.setColour (ParagonColours::textDim);
            g.setFont (ParagonLookAndFeel::titleFont (12.0f));
            g.drawText (bars, text, juce::Justification::centredRight, false);
        }
        else
            g.drawText (label, text, juce::Justification::centredLeft, true);
    }
}

bool ArrangeView::sectionDown (const juce::MouseEvent& event)
{
    const auto hit = sectionBlockAt (event.position);
    if (event.mods.isPopupMenu())
    {
        // (0.306.0) A draft from FIND THE SECTIONS: its own menu (nothing in it moves music).
        if (hit >= 0 && studio.isSectionsDraft())
        {
            selectSection (hit);
            showDraftSectionMenu (hit, sectionBarAt (event.position.x));
            return true;
        }
        // (0.103.0, the owner) A block: its editor; the empty row: the row's menu.
        if (hit >= 0)
        {
            selectSection (hit);
            showSectionEditor (hit);
        }
        else
            showSectionMenu (hit);
        return true;
    }
    if (isChoosingKeep())
    {
        // (0.286.0) On the block being shortened: the window to keep dragged along it (a click outside it: the
        // window centred there). Anywhere else on the row: the choice dropped.
        if (const auto index = keepIndex(); hit == index && index >= 0)
        {
            const auto& b = studio.getSongSections().blocks[(size_t) index];
            const auto bar = sectionBarAt (event.position.x) - b.firstBar;
            if (bar < keepFrom || bar >= keepFrom + keepBars)
                setKeepFrom (bar - keepBars / 2);
            keepGrab = juce::jlimit (0, keepBars - 1, bar - keepFrom);
            drag = Drag::sectionKeep;
            dragMoved = false;
            sectionDownX = event.position.x;
            return true;
        }
        cancelKeep();
    }
    // (0.284.0, the owner) An edge: dragged, the block longer or shorter. (0.311.0) Looked for before the block under
    // the mouse: a press just outside a block's edge (in a gap) grabs it too.
    auto atStart = false;
    if (const auto edge = sectionEdgeAt (event.position, atStart); edge >= 0)
    {
        selectSection (edge);
        drag = atStart ? Drag::sectionStart : Drag::sectionEnd;
        dragMoved = false;
        sectionDragFrom = edge;
        sectionEdgeDelta = 0;
        sectionResizePreview.clear();
        sectionDownX = event.position.x;
        return true;
    }
    if (hit < 0)
    {
        selectSection (-1);
        return true;
    }
    selectSection (hit);
    if (const auto place = studio.getSongSectionPlace (hit))
        studio.setPosition (place->start);   // (a click goes to the part's start, as a marker's does)
    drag = Drag::sectionMove;
    dragMoved = false;
    sectionDragFrom = hit;
    sectionDragTo = studio.getSongSections().blocks[(size_t) hit].firstBar;
    sectionGrabBars = juce::jmax (0, sectionBarAt (event.position.x) - sectionDragTo);
    sectionDownX = event.position.x;
    return true;
}

void ArrangeView::sectionDrag (const juce::MouseEvent& event)
{
    // (0.311.0) An edge follows from the first pixels (a block's move still waits for 6 px: a click goes to it).
    if (! dragMoved && std::abs (event.position.x - sectionDownX) < (isSectionResizing() ? 2.0f : dragStart))
        return;
    dragMoved = true;
    if (drag == Drag::sectionKeep)
    {
        if (const auto index = keepIndex(); index >= 0)
            setKeepFrom (sectionBarAt (event.position.x) - studio.getSongSections().blocks[(size_t) index].firstBar - keepGrab);
        return;
    }
    if (isSectionResizing())
    {
        // (0.311.0) The edge follows the mouse to the nearest bar line; the blocks shown as they'd be let go
        // (Studio::edgeMoveOf: only windows change, one run into gives up its bars).
        const auto& all = studio.getSongSections().blocks;
        if (! juce::isPositiveAndBelow (sectionDragFrom, (int) all.size()))
            return;
        const auto& b = all[(size_t) sectionDragFrom];
        const auto atStart = drag == Drag::sectionStart;
        const auto delta = sectionBarLineAt (event.position.x) - (atStart ? b.firstBar : b.firstBar + b.bars);
        if (delta != sectionEdgeDelta || sectionResizePreview.empty())
        {
            sectionEdgeDelta = delta;
            sectionResizePreview = studio.edgeMoveOf (sectionDragFrom, atStart, delta);
            repaint();
        }
        return;
    }
    // (0.283.0, the owner: "drag it wherever i want") The bar its start lands on: the bar under the mouse less the
    // bar it was grabbed by; dropped inside another block, before or after it (Studio::dropAmong).
    const auto& blocks = studio.getSongSections().blocks;
    if (! juce::isPositiveAndBelow (sectionDragFrom, (int) blocks.size()))
        return;
    const auto wanted = juce::jmax (0, sectionBarAt (event.position.x) - sectionGrabBars);
    const auto target = studio.sectionDropBar (blocks[(size_t) sectionDragFrom].bars, wanted, sectionDragFrom);
    if (target != sectionDragTo)
    {
        sectionDragTo = target;
        repaint();
    }
}

void ArrangeView::sectionUp()
{
    if (drag == Drag::sectionKeep)
    {
        drag = Drag::none;
        dragMoved = false;
        return;
    }
    if (isSectionResizing())
    {
        const auto atStart = drag == Drag::sectionStart;
        const auto index = sectionDragFrom, delta = sectionEdgeDelta;
        const auto moved = dragMoved;
        drag = Drag::none;
        dragMoved = false;
        sectionDragFrom = sectionDragTo = -1;
        sectionResizePreview.clear();
        if (moved && index >= 0 && delta != 0)
            studio.moveSongSectionEdge (index, atStart, delta);
        repaint();
        return;
    }
    const auto from = sectionDragFrom, to = sectionDragTo;
    const auto moved = dragMoved;
    drag = Drag::none;
    dragMoved = false;
    sectionDragFrom = sectionDragTo = -1;
    if (moved && from >= 0 && to >= 0)
        studio.moveSongSectionTo (from, to);
    repaint();
}

bool ArrangeView::sectionDoubleClick (const juce::MouseEvent& event)
{
    const auto row = rowAt (event.position.y);
    if (! row || row->kind != Timeline::Row::Kind::sections)
        return false;
    const auto hit = sectionBlockAt (event.position);
    if (isChoosingKeep() && hit >= 0 && hit == keepIndex())
    {
        applyKeep();   // (0.286.0) a double-click on the block being shortened keeps the bars chosen
        return true;
    }
    if (hit >= 0 && getSectionNumberBox (hit).expanded (2.0f).contains (event.position))
    {
        editSectionNumber (hit);   // (0.229.0)
        return true;
    }
    if (hit >= 0)
    {
        if (onOpenSection && ! studio.isArrangeOnly())   // (0.320.0) arrange only: the blocks are labels
            onOpenSection (hit);
        return true;
    }
    showAddSectionMenu (-1, event.getScreenPosition(), sectionBarAt (event.position.x));   // (0.283.0: at that bar)
    return true;
}

void ArrangeView::showDraftSectionMenu (int index, int bar)
{
    const auto& blocks = studio.getSongSections().blocks;
    if (! juce::isPositiveAndBelow (index, (int) blocks.size()))
        return;
    const auto& b = blocks[(size_t) index];
    const auto& names = pr7s::songSectionNames();
    juce::PopupMenu menu, rename;
    menu.addSectionHeader ("DRAFT: " + pr7s::sectionLabel (blocks, index).toUpperCase() + ", " + juce::String (b.bars) + " BARS");
    for (int i = 0; i < names.size(); ++i)
        rename.addItem (100 + i, names[i], true, names[i] == b.name);
    menu.addSubMenu ("Section", rename);
    const auto into = bar - b.firstBar;
    menu.addItem (1, "Split Here (at bar " + juce::String (bar + 1) + ")", into > 0 && into < b.bars);
    menu.addItem (2, "Join With the Next", index + 1 < (int) blocks.size());
    menu.addItem (3, "Delete This Block (the music stays)");
    menu.addSeparator();
    menu.addItem (4, "Accept the Sections...", onAcceptSections != nullptr);
    menu.addItem (5, "Find Them Again");
    menu.addItem (6, "Cancel (the sections as they were)");
    menu.showMenuAsync (juce::PopupMenu::Options(), [safe = juce::Component::SafePointer<ArrangeView> (this), index, bar] (int chosen)
    {
        if (safe == nullptr || chosen <= 0)
            return;
        auto& studio = safe->studio;
        const auto& names = pr7s::songSectionNames();
        if (chosen >= 100 && chosen < 100 + names.size())
            studio.renameSongSection (index, names[chosen - 100]);
        else if (chosen == 1)
            studio.splitDraftSection (index, bar);
        else if (chosen == 2)
            studio.joinDraftSection (index);
        else if (chosen == 3)
            studio.removeSongSection (index);
        else if (chosen == 4 && safe->onAcceptSections)
            safe->onAcceptSections();
        else if (chosen == 5 && safe->onFindSections)
            safe->onFindSections();
        else if (chosen == 6)
            studio.cancelSongSectionsDraft();
    });
}

SectionEditor* ArrangeView::getSectionEditor() const
{
    return dynamic_cast<SectionEditor*> (sectionEditor.getComponent());
}

void ArrangeView::showSectionEditor (int index)
{
    const auto& blocks = studio.getSongSections().blocks;
    if (! juce::isPositiveAndBelow (index, (int) blocks.size()))
        return;
    auto editor = std::make_unique<SectionEditor> (studio, blocks[(size_t) index].id);
    juce::Component::SafePointer<ArrangeView> safe (this);
    editor->onType = [safe] (int i, const juce::String& type) { if (safe != nullptr) safe->changeSectionType (i, type); };
    editor->onOpen = [safe] (int i) { if (safe != nullptr && safe->onOpenSection) safe->onOpenSection (i); };
    editor->onMore = [safe] (int i) { if (safe != nullptr) safe->showSectionMenu (i); };
    editor->onShorten = [safe] (int i, int bars) { if (safe != nullptr) safe->chooseSectionBars (i, bars); };   // (0.286.0)
    sectionEditor = editor.get();
    auto area = getSectionBounds (index).toNearestInt();
    if (area.isEmpty())
        area = { getWidth() / 2, 0, 1, 1 };
    if (getPeer() == nullptr || ! isShowing())
        return;   // (no window to call out from: tests make the editor themselves)
    juce::CallOutBox::launchAsynchronously (std::move (editor), localAreaToGlobal (area), nullptr);
}

void ArrangeView::showAddSectionMenu (int insertAt, juce::Point<int> where, int atBar)
{
    juce::PopupMenu menu;
    const auto& names = pr7s::songSectionNames();
    static const int lengths[] { 1, 2, 4, 8, 12, 16, 24, 32 };
    constexpr auto barItems = 1000;   // (0.283.0) 1000 + name x 10 + length
    if (atBar >= 0)
    {
        // (0.283.0, the owner: "create a section and drag it wherever i want") A block at the bar double-clicked:
        // its name, then its length.
        menu.addSectionHeader ("ADD A SECTION AT BAR " + juce::String (atBar + 1));
        for (int i = 0; i < names.size(); ++i)
        {
            juce::PopupMenu sizes;
            for (int l = 0; l < (int) std::size (lengths); ++l)
                sizes.addItem (barItems + i * 10 + l, juce::String (lengths[l]) + (lengths[l] == 1 ? " bar" : " bars"));
            menu.addSubMenu (names[i], sizes);
        }
    }
    else
    {
        menu.addSectionHeader (insertAt < 0 ? "ADD A SECTION AT THE END" : "INSERT A SECTION");
        for (int i = 0; i < names.size(); ++i)
            menu.addItem (1 + i, names[i]);
    }
    auto options = juce::PopupMenu::Options();
    if (where != juce::Point<int>())
        options = options.withTargetScreenArea ({ where.x, where.y, 1, 1 });
    menu.showMenuAsync (options, [safe = juce::Component::SafePointer<ArrangeView> (this), insertAt, atBar] (int chosen)
    {
        if (safe == nullptr || chosen <= 0)
            return;
        auto& studio = safe->studio;
        if (chosen >= barItems)
        {
            const auto i = (chosen - barItems) / 10, l = (chosen - barItems) % 10;
            if (! juce::isPositiveAndBelow (i, pr7s::songSectionNames().size()) || ! juce::isPositiveAndBelow (l, (int) std::size (lengths)))
                return;
            safe->selectSection (studio.placeSongSection (pr7s::songSectionNames()[i], lengths[l], atBar, false));
            safe->repaint();
            return;
        }
        if (chosen > pr7s::songSectionNames().size())
            return;
        const auto name = pr7s::songSectionNames()[chosen - 1];
        if (insertAt < 0)
            safe->selectSection (studio.appendSongSection (name, 8));
        else if (studio.insertSongSection (insertAt, name, 8, false))
            safe->selectSection (insertAt);
        safe->repaint();
    });
}

void ArrangeView::showSectionMenu (int index)
{
    const auto& blocks = studio.getSongSections().blocks;
    const auto valid = juce::isPositiveAndBelow (index, (int) blocks.size());
    const auto& names = pr7s::songSectionNames();
    juce::PopupMenu menu;
    if (valid)
    {
        const auto& b = blocks[(size_t) index];
        menu.addSectionHeader (pr7s::sectionLabel (blocks, index).toUpperCase() + ": " + juce::String (b.bars) + " BARS");
        const auto labels = studio.isArrangeOnly();   // (0.320.0) blocks are only labels over the music
        menu.addItem (1, "Open in the Architect (double-click)", onOpenSection != nullptr && ! labels);
        // (0.94.0, the owner's section types) What kind of section it is: sets what every instrument does.
        juce::PopupMenu types;
        types.addItem (typeItems, juce::String (pr7s::standardSectionType) + "  (every lane its own styles)", true, b.type.isEmpty());
        const auto kinds = pr7s::sectionTypesFor (b.name);
        // (0.157.0) In groups, a submenu each (the lists had grown past fifty).
        for (const auto& group : pr7s::typeGroupOrder())
        {
            juce::PopupMenu sub;
            auto count = 0;
            auto holds = false;
            for (int i = 0; i < (int) kinds.size(); ++i)
                if (pr7s::typeGroupOf (kinds[(size_t) i]) == group)
                {
                    sub.addItem (typeItems + 1 + i, kinds[(size_t) i].name + "  (" + kinds[(size_t) i].description + ")", true, kinds[(size_t) i].name == b.type);
                    ++count;
                    holds = holds || kinds[(size_t) i].name == b.type;
                }
            if (count > 0)
                types.addSubMenu (group + " (" + juce::String (count) + ")", sub, true, nullptr, holds);
        }
        menu.addSubMenu ("Type: " + (b.type.isNotEmpty() ? b.type : juce::String (pr7s::standardSectionType)), types, ! kinds.empty() && ! labels);
        // (0.104.0) How it hands over to the next block.
        juce::PopupMenu transitions;
        {
            const auto& list = pr7s::sectionTransitions();
            transitions.addItem (4200, list.front().name + "  (" + list.front().description + ")", true, b.transition.isEmpty());
            // (0.157.0) In groups, a submenu each.
            for (const auto& group : pr7s::transitionGroupOrder())
            {
                juce::PopupMenu sub;
                auto count = 0;
                auto holds = false;
                for (int i = 1; i < (int) list.size(); ++i)
                    if (pr7s::transitionGroupOf (list[(size_t) i].name) == group)
                    {
                        sub.addItem (4200 + i, list[(size_t) i].name + "  (" + list[(size_t) i].description + ")", true, list[(size_t) i].name == b.transition);
                        ++count;
                        holds = holds || list[(size_t) i].name == b.transition;
                    }
                if (count > 0)
                    transitions.addSubMenu (group + " (" + juce::String (count) + ")", sub, true, nullptr, holds);
            }
        }
        menu.addSubMenu ("Into the Next: " + (b.transition.isNotEmpty() ? b.transition : juce::String (pr7s::noTransition)), transitions, ! labels);
        juce::PopupMenu rename, length, before, after;
        for (int i = 0; i < names.size(); ++i)
        {
            rename.addItem (100 + i, names[i], true, names[i] == b.name);
            before.addItem (1000 + i, names[i]);
            after.addItem (2000 + i, names[i]);
        }
        for (const auto bars : lengthChoices)
            length.addItem (500 + bars, juce::String (bars) + (bars == 1 ? " bar" : " bars"), true, bars == b.bars);
        if (std::find (std::begin (lengthChoices), std::end (lengthChoices), b.bars) == std::end (lengthChoices))
            length.addItem (500 + b.bars, juce::String (b.bars) + " bars", true, true);
        length.addItem (4, "Other...");
        menu.addSubMenu ("Section", rename);
        menu.addSubMenu (labels ? "Length (only its end moves; the music stays)" : "Length (shorter: choose the bars to keep; longer: what follows moves)", length);
        menu.addSubMenu ("Insert an Empty Section Before", before);
        menu.addSubMenu ("Insert an Empty Section After", after);
        menu.addItem (2, "Duplicate (a linked copy after it: edit one, both change)");
        menu.addItem (7, "Duplicate as Its Own Copy (not linked)");
        menu.addItem (8, "Unlink (its own from now on; its music stays)", b.link > 0);
        menu.addItem (3, "Set the Locators to It");
        menu.addItem (5, labels ? "Delete (only the block; the music stays)" : "Delete (and its music; what follows moves up)");
        menu.addSeparator();
    }
    juce::PopupMenu atEnd;
    for (int i = 0; i < names.size(); ++i)
        atEnd.addItem (3000 + i, names[i]);
    menu.addSubMenu ("Add a Section at the End", atEnd);
    menu.addItem (9, "Blueprints... (a song's layout to start from)", onBlueprints != nullptr);
    menu.addItem (10, "Find the Sections in This Song... (from its drum MIDI and riffs)", onFindSections != nullptr);
    menu.addItem (11, "Arrange Only (blocks are labels: chords and notes never rewritten)", true, studio.isArrangeOnly());
    menu.addItem (6, "Hide the Sections Row (its blocks stay)");
    menu.showMenuAsync (juce::PopupMenu::Options(), [safe = juce::Component::SafePointer<ArrangeView> (this), index] (int chosen)
    {
        if (safe == nullptr || chosen <= 0)
            return;
        auto& studio = safe->studio;
        const auto& names = pr7s::songSectionNames();
        if (chosen == 1 && safe->onOpenSection)
            safe->onOpenSection (index);
        else if (chosen == 9 && safe->onBlueprints)
            safe->onBlueprints();
        else if (chosen == 10 && safe->onFindSections)
            safe->onFindSections();
        else if (chosen == 11)
            studio.setArrangeOnly (! studio.isArrangeOnly());
        else if (chosen == 2)
        {
            if (studio.duplicateSongSection (index))
                safe->selectSection (index + 1);
        }
        else if (chosen == 7)
        {
            if (studio.duplicateSongSection (index, false))
                safe->selectSection (index + 1);
        }
        else if (chosen == 8)
            studio.unlinkSongSection (index);
        else if (chosen == 3)
        {
            if (const auto place = studio.getSongSectionPlace (index))
                studio.setCycle (place->start, place->end);
        }
        else if (chosen == 4)
        {
            auto* box = new FamilyAlertWindow ("Section Length", studio.isArrangeOnly() ? "Its length in bars (1 to 64). Only its end moves." : "Its length in bars (1 to 64). What follows it moves.", juce::MessageBoxIconType::NoIcon);
            box->addTextEditor ("bars", juce::String (studio.getSongSections().blocks[(size_t) index].bars), "BARS");
            box->addButton ("OK", 1, juce::KeyPress (juce::KeyPress::returnKey));
            box->addButton ("Cancel", 0, juce::KeyPress (juce::KeyPress::escapeKey));
            box->enterModalState (true, juce::ModalCallbackFunction::create ([box, index, safe] (int result)
            {
                if (safe != nullptr && result == 1)
                    if (const auto bars = box->getTextEditorContents ("bars").getIntValue(); bars > 0)
                        safe->chooseSectionBars (index, bars);
            }), true);
        }
        else if (chosen == 5)
        {
            studio.removeSongSection (index);
            safe->selectSection (-1);
        }
        else if (chosen == 6)
            studio.removeSongSectionTrack();
        else if (chosen >= 100 && chosen < 100 + names.size())
            studio.renameSongSection (index, names[chosen - 100]);
        else if (chosen > 500 && chosen <= 500 + pr7s::mostSectionBars)
            safe->chooseSectionBars (index, chosen - 500);   // (0.286.0: shorter, the bars to keep chosen first)
        else if (chosen >= 1000 && chosen < 1000 + names.size())
        {
            if (studio.insertSongSection (index, names[chosen - 1000], 8, false))
                safe->selectSection (index);
        }
        else if (chosen >= 2000 && chosen < 2000 + names.size())
        {
            if (studio.insertSongSection (index + 1, names[chosen - 2000], 8, false))
                safe->selectSection (index + 1);
        }
        else if (chosen >= 3000 && chosen < 3000 + names.size())
            safe->selectSection (studio.appendSongSection (names[chosen - 3000], 8));
        else if (chosen >= typeItems && chosen < typeItems + 10000 && juce::isPositiveAndBelow (index, (int) studio.getSongSections().blocks.size()))
        {
            const auto kinds = pr7s::sectionTypesFor (studio.getSongSections().blocks[(size_t) index].name);
            const auto pick = chosen - (typeItems + 1);
            safe->changeSectionType (index, juce::isPositiveAndBelow (pick, (int) kinds.size()) ? kinds[(size_t) pick].name : juce::String());
        }
        else if (chosen >= 4200 && chosen < 4200 + (int) pr7s::sectionTransitions().size())
            studio.setSongSectionTransition (index, pr7s::sectionTransitions()[(size_t) chosen - 4200].name);
        safe->repaint();
    });
}

void ArrangeView::changeSectionType (int index, const juce::String& type)
{
    // (0.94.0) A built block is built again for its new type at once; HUB SETTINGS can ask first (off by default).
    if (! studio.isSongSectionBuilt (index) || ! studio.getAskBeforeTypeChange())
    {
        studio.setSongSectionType (index, type);
        repaint();
        return;
    }
    const auto shown = type.isEmpty() ? juce::String (pr7s::standardSectionType) : type;
    const auto question = "Build " + pr7s::sectionLabel (studio.getSongSections().blocks, index) + " again as " + shown
                        + "? The lanes you haven't changed by hand are written again.";
    juce::AlertWindow::showOkCancelBox (juce::MessageBoxIconType::QuestionIcon, "CHANGE THE TYPE", question, "REBUILD", "CANCEL", this,
                                        juce::ModalCallbackFunction::create ([safe = juce::Component::SafePointer<ArrangeView> (this), index, type] (int ok)
                                        {
                                            if (safe != nullptr && ok == 1)
                                            {
                                                safe->studio.setSongSectionType (index, type);
                                                safe->repaint();
                                            }
                                        }));
}

// ---------------------------------------------------------------------------------------------------------------
// (0.286.0, the owner: "if I take a section down from 8 bars to 4 bars I would set the range that I want to keep")

int ArrangeView::keepIndex() const
{
    return keepId == 0 ? -1 : studio.getSongSections().indexOf (keepId);
}

void ArrangeView::chooseSectionBars (int index, int bars)
{
    const auto& blocks = studio.getSongSections().blocks;
    if (! juce::isPositiveAndBelow (index, (int) blocks.size()))
        return;
    bars = juce::jlimit (pr7s::leastSectionBars, pr7s::mostSectionBars, bars);
    const auto& b = blocks[(size_t) index];
    if (bars >= b.bars || studio.isArrangeOnly())   // (0.320.0) arrange only: just the end moves
    {
        cancelKeep();
        studio.setSongSectionBars (index, bars);
        return;
    }
    keepId = b.id;
    keepBars = bars;
    keepFrom = 0;
    selectSection (index);
    for (auto* key : { &keepKey, &keepCancelKey })
        key->setVisible (true);
    placeKeepKeys();
    repaint();
}

void ArrangeView::setKeepFrom (int barsIn)
{
    const auto index = keepIndex();
    if (index < 0)
        return;
    const auto most = juce::jmax (0, studio.getSongSections().blocks[(size_t) index].bars - keepBars);
    barsIn = juce::jlimit (0, most, barsIn);
    if (barsIn == keepFrom)
        return;
    keepFrom = barsIn;
    placeKeepKeys();
    repaint();
}

bool ArrangeView::applyKeep()
{
    const auto index = keepIndex();
    const auto bars = keepBars, from = keepFrom;
    cancelKeep();
    if (index < 0)
        return false;
    return studio.setSongSectionBars (index, bars, from);
}

void ArrangeView::cancelKeep()
{
    if (keepId == 0)
        return;
    keepId = 0;
    keepBars = keepFrom = keepGrab = 0;
    if (drag == Drag::sectionKeep)
        drag = Drag::none;
    for (auto* key : { &keepKey, &keepCancelKey })
        key->setVisible (false);
    repaint();
}

juce::Rectangle<float> ArrangeView::getKeepWindow() const
{
    const auto index = keepIndex();
    if (index < 0)
        return {};
    const auto block = getSectionBounds (index);
    if (block.isEmpty())
        return {};
    const auto& b = studio.getSongSections().blocks[(size_t) index];
    const auto& signatures = studio.getSignatureMap();
    const auto x1 = timeline.xForBeat (signatures.beatOfBar (b.firstBar + keepFrom));
    const auto x2 = timeline.xForBeat (signatures.beatOfBar (b.firstBar + keepFrom + keepBars));
    return { (float) x1, block.getY(), (float) (x2 - x1), block.getHeight() };
}

void ArrangeView::placeKeepKeys()
{
    const auto window = getKeepWindow();
    if (window.isEmpty())
    {
        for (auto* key : { &keepKey, &keepCancelKey })
            key->setBounds ({});
        return;
    }
    // Under the window, its right end: on the row below the sections (over the chords), out of the block's way.
    const auto h = 24, w = 70;
    auto x = juce::jlimit (0, juce::jmax (0, getWidth() - w * 2 - 4), (int) window.getRight() - w * 2 - 4);
    const auto y = juce::jmin ((int) window.getBottom() + 4, getHeight() - h);
    const juce::Rectangle<int> keep { x, y, w, h }, cancel { x + w + 4, y, w, h };
    if (keepKey.getBounds() != keep)
        keepKey.setBounds (keep);
    if (keepCancelKey.getBounds() != cancel)
        keepCancelKey.setBounds (cancel);
}

void ArrangeView::paintKeepShade (juce::Graphics& g)
{
    const auto index = keepIndex();
    if (index < 0)
        return;
    const auto block = getSectionBounds (index);
    const auto window = getKeepWindow();
    if (block.isEmpty() || window.isEmpty())
        return;
    // What would go: veiled from the ruler down, in the block's own bars outside the window.
    const auto top = (float) Timeline::rulerHeight, bottom = (float) getHeight();
    g.setColour (juce::Colours::black.withAlpha (0.45f));
    if (window.getX() > block.getX())
        g.fillRect (juce::Rectangle<float>::leftTopRightBottom (block.getX(), top, window.getX(), bottom));
    if (window.getRight() < block.getRight())
        g.fillRect (juce::Rectangle<float>::leftTopRightBottom (window.getRight(), top, block.getRight(), bottom));
    // The window: edges in the family's gradient down the arrangement, a band on the block.
    const auto lines = juce::Rectangle<float>::leftTopRightBottom (window.getX(), top, window.getRight(), bottom);
    ParagonColours::setFill (g, ParagonColours::accent, lines.withWidth (2.0f), true);
    g.fillRect (lines.withWidth (2.0f));
    ParagonColours::setFill (g, ParagonColours::accent, lines.withLeft (lines.getRight() - 2.0f), true);
    g.fillRect (lines.withLeft (lines.getRight() - 2.0f));
    ParagonColours::setFill (g, ParagonColours::accent, window, false);
    g.drawRoundedRectangle (window.reduced (1.0f), 4.0f, 2.5f);
    // Its words on the block.
    const auto& b = studio.getSongSections().blocks[(size_t) index];
    const auto words = "KEEP BARS " + juce::String (keepFrom + 1) + (keepBars > 1 ? "-" + juce::String (keepFrom + keepBars) : juce::String())
                     + " OF " + juce::String (b.bars);
    auto label = window.reduced (6.0f, 2.0f).withTrimmedTop (window.getHeight() * 0.5f);
    g.setFont (ParagonLookAndFeel::titleFont (juce::jmin (13.0f, label.getHeight())));
    g.setColour (juce::Colours::black.withAlpha (0.7f));
    const auto width = juce::GlyphArrangement::getStringWidth (g.getCurrentFont(), words) + 10.0f;
    if (label.getWidth() >= 30.0f)
    {
        g.fillRoundedRectangle (label.withWidth (juce::jmin (width, label.getWidth())), 3.0f);
        g.setColour (juce::Colours::white);
        g.drawText (words, label.reduced (5.0f, 0.0f), juce::Justification::centredLeft, true);
    }
}
