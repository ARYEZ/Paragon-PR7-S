#include "KeyEditor.h"
#include "engine/KeyCheck.h"

#include "ui/ParagonLookAndFeel.h"
#include "ui/Finish.h"
#include "ui/ToolIcons.h"
#include "ui/TempoEditor.h"
#include "ui/ChordUi.h"
#include "engine/ChordDetect.h"
#include "engine/Controllers.h"

#include <limits>
#include <optional>
#include <numeric>

namespace
{
    constexpr float edgeGrab = 6.0f;          // the right end of a note, for lengthening it
    constexpr double finest = 1.0 / 64.0;     // the shortest note (in beats) when not snapping
    const juce::Colour whiteRow { 0xff120e13 }, blackRow { 0xff0b090c }, gridBar { 0xff2e252c }, gridBeat { 0xff1d171c },
                       gridStep { 0xff161216 }, octaveLine { 0xff2a2229 };

    juce::FontOptions font (float height, int style = juce::Font::bold) { return ParagonLookAndFeel::textFont (height, style); }

    bool isBlackKey (int pitch) noexcept
    {
        const auto inOctave = pitch % 12;
        return inOctave == 1 || inOctave == 3 || inOctave == 6 || inOctave == 8 || inOctave == 10;
    }

    // A length as a musician reads it: "1 sixteenth", "3 sixteenths", or in beats.
    juce::String describeLength (double beats)
    {
        const auto sixteenths = beats * 4.0;
        if (std::abs (sixteenths - std::round (sixteenths)) < 1.0e-6)
        {
            const auto count = (int) std::round (sixteenths);
            return juce::String (count) + (count == 1 ? " sixteenth" : " sixteenths");
        }
        return juce::String (beats, 3) + " beats";
    }
}

KeyEditor::KeyEditor (pr7s::Studio& studioToUse, ArrangeView& arrangeToUse)
    : studio (studioToUse), arrange (arrangeToUse)
{
    // (0.77.3) The tools' keys: the arrangement's, with its icons.
    const std::pair<ToolKey*, std::pair<ArrangeView::Tool, const char*>> toolKeys[] = {
        { &selectTool, { ArrangeView::Tool::select, "SELECT" } }, { &drawTool, { ArrangeView::Tool::draw, "DRAW" } },
        { &splitTool, { ArrangeView::Tool::split, "SPLIT" } },    { &eraseTool, { ArrangeView::Tool::erase, "ERASE" } },
        { &muteTool, { ArrangeView::Tool::mute, "MUTE" } },       { &lineTool, { ArrangeView::Tool::line, "LINE" } } };
    for (const auto& [key, what] : toolKeys)
    {
        key->tool = what.first;
        key->setButtonText (what.second);
    }
    for (auto* button : std::initializer_list<juce::TextButton*> { &selectTool, &drawTool, &splitTool, &eraseTool, &muteTool, &quantizeButton })
    {
        button->getProperties().set (ParagonLookAndFeel::pedalButtonProperty, true);
        button->setWantsKeyboardFocus (false);
        panelColumn.addAndMakeVisible (*button);
    }
    selectTool.setTooltip ("SELECT (1): select, move, copy (Alt) and lengthen notes; double-click for a new one");
    drawTool.setTooltip ("DRAW (8): click for a new note (drag right to make it longer); click a note to remove it");
    eraseTool.setTooltip ("ERASE (5): click or drag across notes to remove them");
    splitTool.setTooltip ("SPLIT (3): click a note to cut it in two there (on the grid; Ctrl: anywhere); several selected: all of them that cross it");
    splitTool.onClick = [this] { setTool (Tool::split); };
    // (0.77.1, the owner: the arrangement's MUTE tool in the MIDI editor too)
    muteTool.setTooltip ("MUTE (7): click a note to mute it (again to unmute), or drag a box: all it touches are muted, or unmuted "
                         "when they all were; muted notes stay in the part, drawn faded, and aren't played");
    muteTool.onClick = [this] { setTool (Tool::mute); };
    penCursor = ToolIcons::cursor (ArrangeView::Tool::draw);
    scissorsCursor = ToolIcons::cursor (ArrangeView::Tool::split);
    eraserCursor = ToolIcons::cursor (ArrangeView::Tool::erase);
    muteCursor = ToolIcons::cursor (ArrangeView::Tool::mute);
    quantizeButton.setTooltip ("QUANTIZE (Q): moves the selected notes' starts (all the notes, with none selected) to the nearest step of "
                               "the quantize value on the header (1/1 to 1/64); their lengths stay");
    // (0.31.0) INSTRUMENT: the track's instrument window, to play with its sounds while editing (the manual's Edit Instrument).
    instrumentKey.getProperties().set (ParagonLookAndFeel::pedalButtonProperty, true);
    instrumentKey.setWantsKeyboardFocus (false);
    instrumentKey.setTooltip ("INSTRUMENT: opens this track's instrument window (it stays above the studio while you edit)");
    instrumentKey.onClick = [this] { if (onOpenInstrument && getPart() != nullptr) onOpenInstrument (getTrackId()); };
    panelColumn.addAndMakeVisible (instrumentKey);
    soloKey.getProperties().set (ParagonLookAndFeel::pedalButtonProperty, true);
    soloKey.setWantsKeyboardFocus (false);
    soloKey.setTooltip ("SOLO EDITOR: while lit, only this part's track is heard (what it's routed into too). It follows the part "
                        "you edit, goes off when the editor closes, and never changes the tracks' own S keys or a render");
    soloKey.onClick = [this] { setSoloEditor (! soloOn); };
    panelColumn.addAndMakeVisible (soloKey);
    // (0.81.0, the owner asked) SNAP: lit, notes snap to the grid; off, they go where they're put.
    snapKey.getProperties().set (ParagonLookAndFeel::pedalButtonProperty, true);
    snapKey.setWantsKeyboardFocus (false);
    snapKey.setTooltip ("SNAP (J): lit, notes moved, drawn, resized and split snap to the grid; off, they go exactly where you put "
                        "them (with SNAP lit, hold Ctrl for one free drag). The editor's own: the header's SNAP is the arrangement's");
    snapKey.onClick = [this] { setSnap (! snapOn); };
    panelColumn.addAndMakeVisible (snapKey);
    if (auto* settings = studio.getSettings())
        snapOn = settings->getBoolValue ("midiEditorSnap", true);
    snapKey.setToggleState (snapOn, juce::dontSendNotification);
    // (0.121.0, the owner asked) CHORD GUIDES: the chord track's notes lit behind the notes.
    chordGuidesKey.getProperties().set (ParagonLookAndFeel::pedalButtonProperty, true);
    chordGuidesKey.setWantsKeyboardFocus (false);
    chordGuidesKey.setTooltip ("CHORD GUIDES: under each chord on the chord track, its notes' rows lit in every octave (the root "
                               "strongest, then the 3rd and 5th, then added notes like a 7th or 9th) and the key's other notes "
                               "faintly; the piano keys light for the chord at the playhead. Nothing where there's no chord");
    chordGuidesKey.onClick = [this] { setChordGuides (! chordGuidesOn); };
    panelColumn.addAndMakeVisible (chordGuidesKey);
    if (auto* settings = studio.getSettings())
        chordGuidesOn = settings->getBoolValue ("midiEditorChordGuides", true);
    chordGuidesKey.setToggleState (chordGuidesOn, juce::dontSendNotification);
    selectTool.onClick = [this] { setTool (Tool::select); };
    drawTool.onClick = [this] { setTool (Tool::draw); };
    eraseTool.onClick = [this] { setTool (Tool::erase); };
    quantizeButton.onClick = [this] { quantizeSelected(); };
    // (0.25.0) LINE, its modes (click it again), and LANES (the controller lanes' menu).
    for (auto* button : std::initializer_list<juce::TextButton*> { &lineTool, &lanesKey })
    {
        button->getProperties().set (ParagonLookAndFeel::pedalButtonProperty, true);
        button->setWantsKeyboardFocus (false);
        panelColumn.addAndMakeVisible (*button);
    }
    lanesKey.getProperties().set (ParagonLookAndFeel::menuArrowProperty, true);
    lineTool.setTooltip ("LINE: drag in a controller lane (or the velocities) for a line of events; click LINE again for its modes "
                         "(Line, Parabola, Sine, Triangle, Square, Paint; Ctrl: the other way round)");
    lineTool.onClick = [this] { if (tool == Tool::line) showLineModeMenu(); else setTool (Tool::line); };
    lanesKey.setTooltip ("The controller lanes under the notes: add one (modulation, pitchbend, expression, sustain, any CC...), "
                         "show the used ones, velocity only, hide them; new events as ramps or steps");
    lanesKey.onClick = [this] { showLanesMenu(); };
    // (0.26.0) DRUMS (the drum view), MAP (the track's drum map), LENGTHS (hits as boxes).
    for (auto* button : { &drumKey, &mapKey, &lengthsKey })
    {
        button->getProperties().set (ParagonLookAndFeel::pedalButtonProperty, true);
        button->setWantsKeyboardFocus (false);
        panelColumn.addAndMakeVisible (*button);
    }
    mapKey.getProperties().set (ParagonLookAndFeel::menuArrowProperty, true);
    drumKey.setTooltip ("DRUMS: the drum editor: a row per drum, named by the track's drum map, hits as diamonds (it chooses the GM Map if the track has none)");
    mapKey.setTooltip ("The track's drum map: none, the GM Map (built in), the song's, those in the drum map folder; load a .drm; Drum Map Setup");
    lengthsKey.setTooltip ("LENGTHS: drum hits drawn as boxes as long as they are (and lengthened by their end), not diamonds");
    drumKey.onClick = [this] { setDrumView (! drumViewOn); };
    mapKey.onClick = [this] { showDrumMapMenu(); };
    lengthsKey.onClick = [this] { setShowDrumLengths (! showDrumLengths); };
    if (auto* settings = studio.getSettings())
    {
        drumRowsShown = (DrumRowsShown) juce::jlimit (0, 2, settings->getIntValue ("drumRowsShown", 0));
        showDrumLengths = settings->getBoolValue ("drumLengths", false);
    }
    if (auto* settings = studio.getSettings())
    {
        laneHeight = juce::jlimit (40, 400, settings->getIntValue ("midiEditorLaneHeight", velocityHeight));
        lineMode = (LineMode) juce::jlimit (0, 5, settings->getIntValue ("midiEditorLineMode", 0));
    }
    setLineMode (lineMode);

    // (0.9.10: the same keys as the rest of the column.)
    closeButton.getProperties().set (ParagonLookAndFeel::pedalButtonProperty, true);
    windowButton.getProperties().set (ParagonLookAndFeel::pedalButtonProperty, true);
    closeButton.setWantsKeyboardFocus (false);
    closeButton.setTooltip ("Close the MIDI editor (Escape or F2)");
    closeButton.onClick = [this] { if (onClose) onClose(); };
    panelColumn.addAndMakeVisible (closeButton);

    windowButton.setWantsKeyboardFocus (false);
    windowButton.onClick = [this] { if (onWindowToggle) onWindowToggle(); };
    panelColumn.addAndMakeVisible (windowButton);
    setInWindow (false);

    for (int i = 0; i < (int) std::size (grids); ++i)
        gridBox.addItem (grids[i].name, i + 1);
    gridBox.setTooltip ("The grid: where notes snap to, a new note's length, and what QUANTIZE moves notes to");
    gridBox.setWantsKeyboardFocus (false);
    gridBox.setColour (juce::ComboBox::backgroundColourId, juce::Colour (0xff151217));
    gridBox.setColour (juce::ComboBox::outlineColourId, ParagonColours::panelEdge);
    gridBox.setColour (juce::ComboBox::textColourId, ParagonColours::text);
    gridBox.setColour (juce::ComboBox::arrowColourId, ParagonColours::accent);
    gridBox.onChange = [this] { setGrid (grids[(size_t) juce::jlimit (0, (int) std::size (grids) - 1, gridBox.getSelectedId() - 1)].beats); };
    panelColumn.addAndMakeVisible (gridBox);

    for (const auto percent : { 100, 150, 200 })
        sizeBox.addItem (juce::String (percent) + "%", percent);
    sizeBox.setTooltip ("The editor's size: everything in it (text, keys, notes, buttons) drawn bigger");
    sizeBox.setWantsKeyboardFocus (false);
    sizeBox.setColour (juce::ComboBox::backgroundColourId, juce::Colour (0xff151217));
    sizeBox.setColour (juce::ComboBox::outlineColourId, ParagonColours::panelEdge);
    sizeBox.setColour (juce::ComboBox::textColourId, ParagonColours::text);
    sizeBox.setColour (juce::ComboBox::arrowColourId, ParagonColours::accent);
    sizeBox.onChange = [this] { if (onSizeChange) onSizeChange (sizeBox.getSelectedId()); };
    panelColumn.addAndMakeVisible (sizeBox);

    // Random velocities: LOW / MID / HIGH, and the arrow for their ranges.
    if (auto* settings = studio.getSettings())
        for (int i = 0; i < numVelocityRanges; ++i)
            velocityRanges[(size_t) i] = { settings->getIntValue ("velocityRange" + juce::String (i) + "Low", velocityRanges[(size_t) i].first),
                                           settings->getIntValue ("velocityRange" + juce::String (i) + "High", velocityRanges[(size_t) i].second) };
    static constexpr const char* rangeKeys[] = { "Alt+B", "Alt+N", "Alt+M" };
    for (int i = 0; i < numVelocityRanges; ++i)
    {
        auto& key = velocityKeys[(size_t) i];
        key.getProperties().set (ParagonLookAndFeel::pedalButtonProperty, true);
        key.setWantsKeyboardFocus (false);
        key.onClick = [this, i] { randomizeVelocities (i); };
        key.setTooltip (juce::String ("Random velocities (") + rangeKeys[i] + "): the selected notes get velocities at random within this range (set it with RANGES)");
        panelColumn.addAndMakeVisible (key);
    }
    velocityRangesKey.getProperties().set (ParagonLookAndFeel::pedalButtonProperty, true);
    velocityRangesKey.getProperties().set (ParagonLookAndFeel::menuArrowProperty, true);
    velocityRangesKey.setWantsKeyboardFocus (false);
    velocityRangesKey.setTooltip ("Set the three random velocity ranges (low and high of each)");
    velocityRangesKey.onClick = [this] { showVelocityRanges(); };
    panelColumn.addAndMakeVisible (velocityRangesKey);
    refreshVelocityKeys();
    humanizeKey.getProperties().set (ParagonLookAndFeel::pedalButtonProperty, true);
    humanizeKey.setWantsKeyboardFocus (false);
    humanizeKey.setTooltip ("Humanize the selected notes (Alt+H; the key can be changed in KEYS or the Hub): small differences in timing, velocity and length so they sound played (Ctrl+Z takes it back)");
    humanizeKey.onClick = [this] { humanizeSelected(); };
    panelColumn.addAndMakeVisible (humanizeKey);
    convertKey.getProperties().set (ParagonLookAndFeel::pedalButtonProperty, true);
    convertKey.getProperties().set (ParagonLookAndFeel::menuArrowProperty, true);
    convertKey.setWantsKeyboardFocus (false);
    convertKey.setTooltip ("CONVERT: the selected notes (all the notes, with none selected) chopped into repeated notes of a value, "
                           "set to that length, or snapped to its grid with whole lengths (eighths, quarters, sixteenths, 32nds, dotted, triplets)");
    convertKey.onClick = [this] { showConvertMenu(); };
    panelColumn.addAndMakeVisible (convertKey);
    humanizeMenuKey.getProperties().set (ParagonLookAndFeel::pedalButtonProperty, true);
    humanizeMenuKey.getProperties().set (ParagonLookAndFeel::menuArrowProperty, true);
    humanizeMenuKey.setWantsKeyboardFocus (false);
    humanizeMenuKey.setTooltip ("How much HUMANIZE loosens, and whether velocities keep to a guitar library's layers");
    humanizeMenuKey.onClick = [this] { showHumanizeMenu(); };
    panelColumn.addAndMakeVisible (humanizeMenuKey);
    refreshHumanizeKey();

    autoScrollButton.getProperties().set (ParagonLookAndFeel::pedalButtonProperty, true);
    autoScrollButton.setWantsKeyboardFocus (false);
    autoScrollButton.onClick = [this] { autoScroll.toggle(); autoScrollChanged(); };
    autoScroll.refreshKey (autoScrollButton);
    panelColumn.addAndMakeVisible (autoScrollButton);
    autoScrollMenu.getProperties().set (ParagonLookAndFeel::pedalButtonProperty, true);
    autoScrollMenu.getProperties().set (ParagonLookAndFeel::menuArrowProperty, true);
    autoScrollMenu.setWantsKeyboardFocus (false);
    autoScrollMenu.setTooltip ("Auto-Scroll's settings: Page Scroll or Stationary Cursor; Suspend Auto-Scroll when Editing");
    autoScrollMenu.onClick = [this] { autoScroll.showMenu (autoScrollMenu, [this] { autoScrollChanged(); }); };
    panelColumn.addAndMakeVisible (autoScrollMenu);

    velocityRangesKey.setButtonText ("RANGES");
    autoScrollMenu.setButtonText ("SCROLL MODE");
    panelColumn.addAndMakeVisible (infoView);
    panelView.setViewedComponent (&panelColumn, false);
    panelView.setScrollBarsShown (true, false);
    panelView.setScrollBarThickness (6);
    panelView.setWantsKeyboardFocus (false);
    addAndMakeVisible (panelView);

    for (auto* bar : { &across, &down })
    {
        bar->setAutoHide (false);
        bar->setWantsKeyboardFocus (false);
        bar->addListener (this);
        addAndMakeVisible (*bar);
    }

    setWantsKeyboardFocus (false);
    setGrid (0.25);
    setTool (Tool::select);
    studio.addChangeListener (this);
    startTimerHz (30);
}

KeyEditor::~KeyEditor()
{
    stopAudition();
    studio.removeChangeListener (this);
}

//==============================================================================
void KeyEditor::setSizeShown (int percent)
{
    sizeBox.setSelectedId (percent, juce::dontSendNotification);
}

void KeyEditor::setTool (Tool newTool)
{
    tool = newTool;
    selectTool.setToggleState (tool == Tool::select, juce::dontSendNotification);
    drawTool.setToggleState (tool == Tool::draw, juce::dontSendNotification);
    eraseTool.setToggleState (tool == Tool::erase, juce::dontSendNotification);
    muteTool.setToggleState (tool == Tool::mute, juce::dontSendNotification);
    splitTool.setToggleState (tool == Tool::split, juce::dontSendNotification);
    lineTool.setToggleState (tool == Tool::line, juce::dontSendNotification);
    // The tool as the pointer (0.9.3: the pencil, not crosshairs; the scissors; 0.77.3: the eraser, MUTE's).
    setMouseCursor (toolCursor());
    repaint();
}

juce::MouseCursor KeyEditor::toolCursor() const
{
    switch (tool)
    {
        case Tool::draw:   return penCursor;
        case Tool::split:  return scissorsCursor;
        case Tool::erase:  return eraserCursor;
        case Tool::mute:   return muteCursor;
        case Tool::line:   return juce::MouseCursor::CrosshairCursor;
        case Tool::select: break;
    }
    return juce::MouseCursor::NormalCursor;
}

void KeyEditor::setInWindow (bool shouldBeInWindow)
{
    inWindow = shouldBeInWindow;
    windowButton.setButtonText (inWindow ? "DOCK" : "WINDOW");
    windowButton.setTooltip (inWindow ? "Back under the arrangement"
                                      : "Into a window of its own: maximize it, or stretch it across your screens (it remembers where it was)");
}

void KeyEditor::setGrid (double beats)
{
    grid = beats;
    for (int i = 0; i < (int) std::size (grids); ++i)
        if (std::abs (grids[i].beats - beats) < 1.0e-9)
            gridBox.setSelectedId (i + 1, juce::dontSendNotification);
    repaint();
}

const pr7s::Track* KeyEditor::findShownTrack() const
{
    // (0.191.0) The kept place first, checked by the part's id (const access: a shared PartList isn't copied);
    // looked for again only when the part has moved (a part removed or added before it, an undo, another song).
    if (partId == 0)
        return nullptr;
    const auto& tracks = studio.getProject().tracks;
    if (juce::isPositiveAndBelow (foundTrack, (int) tracks.size()))
    {
        const auto& parts = tracks[(size_t) foundTrack].parts;
        if (juce::isPositiveAndBelow (foundPart, (int) parts.size()) && parts[(size_t) foundPart].id == partId)
            return &tracks[(size_t) foundTrack];
    }
    for (int t = 0; t < (int) tracks.size(); ++t)
    {
        const auto& parts = tracks[(size_t) t].parts;
        for (int i = 0; i < (int) parts.size(); ++i)
            if (parts[(size_t) i].id == partId)
            {
                foundTrack = t;
                foundPart = i;
                return &tracks[(size_t) t];
            }
    }
    foundTrack = foundPart = -1;
    return nullptr;
}

const pr7s::Part* KeyEditor::getPart() const
{
    if (const auto* track = findShownTrack())
        return &track->parts[(size_t) foundPart];
    return nullptr;
}

int KeyEditor::getTrackId() const
{
    const auto* track = findShownTrack();
    return track != nullptr ? track->id : 0;
}

const std::vector<pr7s::Note>& KeyEditor::notes() const
{
    static const std::vector<pr7s::Note> none;
    if (editing())
        return working;
    const auto* part = getPart();
    return part != nullptr ? part->notes : none;
}

bool KeyEditor::editing() const noexcept
{
    return gesture == Gesture::move || gesture == Gesture::resize || gesture == Gesture::resizeStart || gesture == Gesture::draw
        || gesture == Gesture::erase || gesture == Gesture::velocity || gesture == Gesture::velocityHandle;
}

//==============================================================================
void KeyEditor::repaintCycleChange()
{
    const auto& project = studio.getProject();
    const auto start = project.loopStart, end = project.loopEnd;
    const auto on = project.loopOn;
    const auto known = shownCycleStart >= 0.0 && on == shownCycleOn;
    const auto oldStart = shownCycleStart, oldEnd = shownCycleEnd;
    shownCycleStart = start;
    shownCycleEnd = end;
    shownCycleOn = on;
    if (! known)
    {
        repaint();
        return;
    }
    // The wash down the view changes only where the old and the new range differ; the strip along the
    // ruler is a gradient over the whole range, so all of it (the old and the new) along the ruler.
    const auto xOf = [this] (double beat) { return xForBeat (beat); };
    const auto pad = 10.0f;
    auto spanOf = [&] (double a, double b, float top, float bottom)
    {
        auto x1 = xOf (juce::jmin (a, b)), x2 = xOf (juce::jmax (a, b));
        if (x1 > x2) std::swap (x1, x2);
        repaint (juce::Rectangle<float> (x1 - pad, top, x2 - x1 + 2.0f * pad, bottom - top).getSmallestIntegerContainer().getIntersection (getLocalBounds()));
    };
    const auto height = (float) getHeight();
    spanOf (oldStart, start, 0.0f, height);
    spanOf (oldEnd, end, 0.0f, height);
    spanOf (juce::jmin (oldStart, start), juce::jmax (oldEnd, end), 0.0f, notesTop());
}

void KeyEditor::changeListenerCallback (juce::ChangeBroadcaster*)
{
    if (studio.getCycleVersion() != seenCycle)
    {
        seenCycle = studio.getCycleVersion();
        repaintCycleChange();
    }
    // (0.57.1) Only the mix moved (a fader, a pan, a send level): nothing here shows it. The docked
    // editor at 200% across three screens repainted whole on every step of a fader drag.
    if (studio.getChangeVersion() == seenChange)
        return;
    seenChange = studio.getChangeVersion();
    const auto content = studio.getContentVersion(), layout = studio.getLayoutVersion();
    const auto partsOnly = content != seenEditorContent && layout == seenEditorLayout;
    seenEditorContent = content;
    seenEditorLayout = layout;
    if (partsOnly && shownPartsTrack != 0 && shownPartsTrack == getTrackId())
        if (const auto* track = studio.getProject().findTrack (shownPartsTrack); track != nullptr && track->parts.sharesWith (shownParts))
        {
            ++refreshesSkipped;
            return;
        }
    refresh();   // (a selection too: a part chosen in the arrangement selects its track, and the editor follows it here)
    shownPartsTrack = getTrackId();
    if (const auto* track = studio.getProject().findTrack (shownPartsTrack))
        shownParts = track->parts;
    else
        shownParts = {};
}

void KeyEditor::setSoloEditor (bool on)
{
    soloOn = on;
    refreshSolo();
}

void KeyEditor::refreshSolo()
{
    // The editor's track soloed while the key is on and the editor shows (the part may have changed).
    const auto wanted = soloOn && isShowing() && getPart() != nullptr ? getTrackId() : 0;
    if (studio.getEditorSolo() != wanted)
        studio.setEditorSolo (wanted);
    soloKey.setToggleState (soloOn, juce::dontSendNotification);
}

void KeyEditor::setSnap (bool on)
{
    snapOn = on;
    snapKey.setToggleState (snapOn, juce::dontSendNotification);
    if (auto* settings = studio.getSettings())
        settings->setValue ("midiEditorSnap", snapOn);
}

bool KeyEditor::locatorsToSelection()
{
    const auto* part = getPart();
    if (part == nullptr)
        return false;
    auto from = part->start, to = part->end();
    if (! selected.empty())
    {
        from = std::numeric_limits<double>::max();
        to = std::numeric_limits<double>::lowest();
        for (const auto i : selected)
            if (juce::isPositiveAndBelow (i, (int) part->notes.size()))
            {
                const auto& n = part->notes[(size_t) i];
                from = juce::jmin (from, part->start + n.start);
                to = juce::jmax (to, part->start + n.start + n.length);
            }
        if (to <= from)
            return false;
        // Round out to the grid so the loop lands on the beat (the notes inside it).
        from = std::floor (from / grid + 1.0e-9) * grid;
        to = std::ceil (to / grid - 1.0e-9) * grid;
    }
    studio.setCycle (juce::jmax (0.0, from), to);
    return true;
}

juce::Rectangle<float> KeyEditor::getCycleStrip() const
{
    return rulerArea().withHeight ((float) cycleStripHeight);
}

void KeyEditor::visibilityChanged()
{
    // Closed (or moved between its window and the dock): off when it's gone, back when it shows again.
    refreshSolo();   // (hidden: nothing soloed; shown again: as the key says)
}

void KeyEditor::refresh()
{
    // A different part selected in the arrangement: show that one. (The
    // editor keeps its part when the arrangement's selection is cleared.)
    const auto selection = arrange.getSelection();
    if (selection.trackId != lastArrangeTrack || selection.index != lastArrangeIndex)
    {
        lastArrangeTrack = selection.trackId;
        lastArrangeIndex = selection.index;
        if (const auto* track = studio.getProject().findTrack (selection.trackId);
            track != nullptr && juce::isPositiveAndBelow (selection.index, (int) track->parts.size())
            && track->parts[(size_t) selection.index].id != partId
            && ! track->parts[(size_t) selection.index].isAudio())   // an audio clip has no notes: the editor stays on its part
        {
            partId = track->parts[(size_t) selection.index].id;
            selected.clear();
            selectedControllers.clear();
            knownControllers = track->parts[(size_t) selection.index].controllers;
            gesture = Gesture::none;
            stopAudition();
            knownNotes = track->parts[(size_t) selection.index].notes;
            fitToPart();
        }
    }

    const auto* part = getPart();
    if (part == nullptr)
    {
        // Gone (deleted, or undone): the editor stays on it, in case undo brings it back.
        selected.clear();
        if (editing())
            gesture = Gesture::none;
    }
    else if (part->notes != knownNotes)
    {
        // Changed from elsewhere (undo, redo, recording into it): keep the
        // selection only if it still means the same notes.
        if (part->notes.size() != knownNotes.size())
            selected.clear();
        knownNotes = part->notes;
    }
    if (part != nullptr && part->controllers != knownControllers && ! editingControllers())
    {
        if (part->controllers.size() != knownControllers.size())
            selectedControllers.clear();
        knownControllers = part->controllers;
    }
    if (part == nullptr)
        selectedControllers.clear();
    refreshDrumRows();   // (0.26.0)
    // (The lanes may differ from the last part's: the notes' room follows.)
    if (const auto top = lanesTop(); std::abs (top - lastLanesTop) > 0.5f)
    {
        lastLanesTop = top;
        resized();
    }
    refreshPanel();
    refreshSolo();   // (0.78.0: SOLO EDITOR follows the part)
    repaint();
}

void KeyEditor::fitToPart()
{
    const auto* part = getPart();
    if (part == nullptr)
        return;
    const auto area = getNotesArea();
    const auto width = juce::jmax (100.0f, area.getWidth() - 20.0f);
    pixelsPerBeat = juce::jlimit (leastPixelsPerBeat(), 400.0, (double) width / juce::jmax (1.0, part->length));
    firstBeat = juce::jmax (earliestFirstBeat(), part->start - (drumViewOn ? (double) rowHeight / pixelsPerBeat : 0.0));   // (drums: the first hit's whole diamond)

    // The notes in the middle, up and down (or round middle C for an empty part).
    auto lowest = 127, highest = 0;
    for (const auto& note : part->notes)
    {
        lowest = juce::jmin (lowest, note.pitch);
        highest = juce::jmax (highest, note.pitch);
    }
    const auto middle = part->notes.empty() ? 60.0f : (float) (lowest + highest) * 0.5f;
    scrollY = (127.0f - middle) * rowHeight - area.getHeight() * 0.5f + rowHeight * 0.5f;
    if (drumViewOn)
    {
        // (the drums from the first one the part plays, a row above it showing)
        auto firstRow = numRows();
        for (const auto& note : part->notes)
            if (const auto row = juce::isPositiveAndBelow (note.pitch, 128) ? drumRowOf[(size_t) note.pitch] : -1; row >= 0)
                firstRow = juce::jmin (firstRow, row);
        scrollY = firstRow < numRows() ? juce::jmax (0.0f, ((float) firstRow - 1.0f) * rowHeight) : 0.0f;
    }
    clampScroll();
}

void KeyEditor::clampScroll()
{
    const auto room = juce::jmax (0.0f, (float) numRows() * rowHeight - getNotesArea().getHeight());
    scrollY = juce::jlimit (0.0f, room, scrollY);
}

void KeyEditor::timerCallback()
{
    // HUMANIZE's amount, set in the Hub as well (0.20.1).
    if (humanizeKey.getButtonText() != "HUMANIZE " + juce::String (juce::roundToInt (studio.getHumanizeAmount() * 100.0f)) + "%")
        refreshHumanizeKey();
    // A part selected by the arrangement since the last change message.
    const auto selection = arrange.getSelection();
    if (selection.trackId != lastArrangeTrack || selection.index != lastArrangeIndex)
        refresh();
    // (0.34.3) Closed (its zone put away): no playhead, scroll bars or strips to keep up.
    for (auto* c = static_cast<juce::Component*> (this); c != nullptr; c = c->getParentComponent())
        if (! c->isVisible())
            return;

    followPlayhead();
    refreshScrollBars();
    advancePlayhead();
    // The playhead's old and new strips (not the whole editor, 30 times a second: 0.9.2).
    if (const auto x = xForBeat (shownBeat); std::abs (x - playheadX) >= 0.05f)
    {
        const auto strip = [this] (float at) { return juce::Rectangle<float> (at - 7.0f, 0.0f, 15.0f, (float) getHeight()).toNearestIntEdges(); };
        Component::repaint (strip (playheadX));   // (0.166.0: the playhead isn't in the scrolling picture)
        Component::repaint (strip (x));
        playheadX = x;
    }
    // (0.121.0) CHORD GUIDES: the keys show the chord at the playhead; repainted when that chord changes.
    {
        const auto chordNow = guidesApply() ? studio.getProject().chordTrack.indexAt (shownBeat) : -2;
        if (chordNow != shownGuideChord)
        {
            shownGuideChord = chordNow;
            repaint (keysArea().getSmallestIntegerContainer());
        }
    }
    // 60 frames a second while it glides, else 30.
    const auto playing = studio.getEngine().isPlaying() || studio.getEngine().isRecording();   // (0.78.3)
    // (0.85.2) Not with Stationary Cursor: the play bar stands still and the whole view moves under it,
    // so every frame redraws all of it (at 5760 wide); 30 a second as before 0.78.3.
    const auto stationary = playing && autoScroll.on && autoScroll.stationary && ! autoScroll.suspended;
    // (0.166.0) With the picture kept, a frame is a copy and a thin strip: 60 a second.
    const auto rate = gliding || (playing && ! stationary) || (stationary && isScrollCacheActive() && scrollStep() > 0.0 && wholeFramesInARow < 3) ? 60 : 30;
    if (getTimerInterval() != 1000 / rate)
        startTimerHz (rate);
}

void KeyEditor::advancePlayhead()
{
    // As the arrangement's (ArrangeView::advancePlayhead): exact while playing or recording;
    // stopped, a new place (a click in the ruler, snapped) glides in; a long jump goes straight there.
    auto& engine = studio.getEngine();
    if (engine.isPlaying() || engine.isRecording())   // (0.78.3: smooth between audio blocks)
    {
        shownBeat = ArrangeView::playingBeat (shownBeat, engine.getShownPosition());
        gliding = false;
        return;
    }
    const auto target = engine.getPosition();
    const auto pixels = std::abs (xForBeat (target) - xForBeat (shownBeat));
    if (engine.isPlaying() || engine.isRecording() || pixels < 0.5f || pixels > getNotesArea().getWidth() * 0.5f)
    {
        shownBeat = target;
        gliding = false;
        return;
    }
    shownBeat += (target - shownBeat) * ArrangeView::glideStep;
    gliding = true;
}

void KeyEditor::followPlayhead()
{
    // Auto-Scroll (see AutoScroll): playing, or moved while stopped.
    auto& engine = studio.getEngine();
    const auto position = engine.getPosition();
    const auto jumped = position != lastPosition;
    lastPosition = position;
    if (autoScroll.suspended && ! engine.isPlaying())   // suspended until playback stops
    {
        autoScroll.suspended = false;
        autoScrollChanged();
    }
    if (gesture != Gesture::none)
        return;
    // (0.166.0) Stationary Cursor follows the play bar where it's drawn (smooth), not the audio block's position.
    const auto playing = engine.isPlaying() || engine.isRecording();
    const auto stationary = playing && autoScroll.on && autoScroll.stationary && ! autoScroll.suspended;
    const auto followed = stationary ? ArrangeView::playingBeat (shownBeat, engine.getShownPosition()) : position;
    if (auto first = autoScroll.follow (followed, firstBeat, pixelsPerBeat, getNotesArea().getWidth(), engine.isPlaying(), jumped))
    {
        if (isScrollCacheActive())
            if (const auto step = scrollStep(); step > 0.0)
                first = std::round (*first / step) * step;   // (whole screen pixels: the picture is copied, never resampled)
        if (std::abs (*first - firstBeat) < 1.0e-12)
            return;
        firstBeat = *first;
        const juce::ScopedValueSetter<bool> ownScroll (playheadScroll, stationary);
        repaint();   // (the page turned: the timer no longer redraws everything; with the picture: only what's uncovered)
    }
}

void KeyEditor::zoomRows (bool in)
{
    const auto area = getNotesArea();
    const auto middle = (scrollY + area.getHeight() * 0.5f) / rowHeight;   // in rows from the top (pitch 127)
    rowHeight = juce::jlimit (minRowHeight, maxRowHeight, in ? rowHeight * (float) Timeline::rowZoomStep : rowHeight / (float) Timeline::rowZoomStep);
    scrollY = middle * rowHeight - area.getHeight() * 0.5f;
    clampScroll();
    refreshScrollBars();
    repaint();
}

double KeyEditor::leastPixelsPerBeat() const
{
    // (0.300.0, the owner: G "doesn't let me see much at all") Out until the whole song fits across the notes,
    // never past 0.25 px a beat; 12 (the old floor) when the song already fits at it.
    const auto width = (double) juce::jmax (100.0f, getNotesArea().getWidth());
    return juce::jlimit (0.25, 12.0, width / juce::jmax (1.0, Timeline::scrollLength (studio)));
}

void KeyEditor::zoom (bool in)
{
    const auto cursor = studio.getEngine().getPosition();
    pixelsPerBeat = juce::jlimit (leastPixelsPerBeat(), 600.0, in ? pixelsPerBeat * Timeline::zoomStep : pixelsPerBeat / Timeline::zoomStep);
    firstBeat = juce::jmax (earliestFirstBeat(), cursor - (double) getNotesArea().getWidth() * 0.5 / pixelsPerBeat);
    refreshScrollBars();
    repaint();
}

void KeyEditor::setAutoScroll (bool shouldScroll)
{
    autoScroll.on = shouldScroll;
    autoScroll.suspended = false;
    autoScrollChanged();
}

void KeyEditor::autoScrollChanged()
{
    autoScroll.refreshKey (autoScrollButton);
    if (onAutoScrollChange)
        onAutoScrollChange();
}

void KeyEditor::refreshScrollBars()
{
    // Across: the song from its start (as far as the arrangement's goes); down: the 128 notes.
    const auto area = getNotesArea();
    const auto visibleBeats = (double) area.getWidth() / pixelsPerBeat;
    // (0.77.3) Always half a screen past what's in view, so the handle always shows (when the whole song fit,
    // the bar had no handle and looked missing) and there's room to work on to the right.
    across.setRangeLimits (0.0, juce::jmax (Timeline::scrollLength (studio), firstBeat + visibleBeats) + visibleBeats * 0.5, juce::dontSendNotification);
    across.setCurrentRange (firstBeat, visibleBeats, juce::dontSendNotification);
    down.setRangeLimits (0.0, juce::jmax ((double) area.getHeight(), (double) numRows() * rowHeight), juce::dontSendNotification);
    down.setCurrentRange (scrollY, area.getHeight(), juce::dontSendNotification);
}

void KeyEditor::scrollBarMoved (juce::ScrollBar* bar, double newRangeStart)
{
    if (bar == &across)
        firstBeat = juce::jmax (earliestFirstBeat(), newRangeStart);
    else
    {
        scrollY = (float) newRangeStart;
        clampScroll();
    }
    repaint();
}

//==============================================================================
juce::Rectangle<float> KeyEditor::rulerArea() const
{
    return { (float) (sideWidth + listWidth()), (float) infoHeight, (float) (getWidth() - sideWidth - listWidth()), (float) rulerHeight };
}

juce::Rectangle<float> KeyEditor::keysArea() const
{
    return { (float) sideWidth, notesTop(), (float) listWidth(), juce::jmax (0.0f, acrossTop() - notesTop()) };
}

juce::Rectangle<float> KeyEditor::getNotesArea() const
{
    // Room on the right for the scroll bar down, and under the notes (0.77.4: above the lanes) for the one across.
    return { (float) (sideWidth + listWidth()), notesTop(), (float) (getWidth() - sideWidth - listWidth() - scrollBarSize),
             juce::jmax (0.0f, acrossTop() - notesTop()) };
}

juce::Rectangle<float> KeyEditor::getVelocityArea() const
{
    // (0.25.0) The velocity lane, wherever it is among the lanes (none shown: nothing).
    if (const auto lane = laneOf (pr7s::ControllerKinds::velocity); lane >= 0)
        return getLaneArea (lane);
    return { (float) (sideWidth + listWidth()), (float) getHeight(), (float) (getWidth() - sideWidth - listWidth()), 0.0f };
}

float KeyEditor::xForBeat (double songBeat) const noexcept
{
    return (float) (sideWidth + listWidth()) + (float) ((songBeat - firstBeat) * pixelsPerBeat);
}

double KeyEditor::beatForX (float x) const noexcept
{
    return firstBeat + (x - (float) (sideWidth + listWidth())) / pixelsPerBeat;
}

float KeyEditor::yForPitch (int pitch) const noexcept
{
    if (drumViewOn)
    {
        // (0.26.0) Its drum's row; a pitch with no row far out of sight.
        const auto row = juce::isPositiveAndBelow (pitch, 128) ? drumRowOf[(size_t) pitch] : -1;
        return row < 0 ? -1.0e6f : notesTop() + (float) row * rowHeight - scrollY;
    }
    return notesTop() + (float) (127 - pitch) * rowHeight - scrollY;
}

int KeyEditor::rowForY (float y) const noexcept
{
    return juce::jlimit (0, juce::jmax (0, numRows() - 1), (int) std::floor ((y - notesTop() + scrollY) / rowHeight));
}

int KeyEditor::pitchForY (float y) const noexcept
{
    if (drumViewOn)
        return drumRows.empty() ? 60 : drumRows[(size_t) rowForY (y)];
    return juce::jlimit (0, 127, 127 - (int) std::floor ((y - notesTop() + scrollY) / rowHeight));
}

int KeyEditor::pitchMovedBy (int pitch, int rows) const noexcept
{
    if (! drumViewOn)
        return juce::jlimit (0, 127, pitch + rows);
    const auto row = juce::isPositiveAndBelow (pitch, 128) ? drumRowOf[(size_t) pitch] : -1;
    if (row < 0 || drumRows.empty())
        return pitch;   // (a sound not listed stays as it is)
    return drumRows[(size_t) juce::jlimit (0, (int) drumRows.size() - 1, row - rows)];   // (up the list: rows > 0)
}

juce::Rectangle<float> KeyEditor::getNoteBounds (int index) const
{
    const auto* part = getPart();
    const auto& list = notes();
    if (part == nullptr || ! juce::isPositiveAndBelow (index, (int) list.size()))
        return {};
    const auto& note = list[(size_t) index];
    const auto x = xForBeat (part->start + note.start);
    if (drumViewOn && ! showDrumLengths)
        return { x - rowHeight * 0.5f, yForPitch (note.pitch) + 1.0f, rowHeight - 1.0f, rowHeight - 1.0f };   // (a diamond's square, centred on its start)
    return { x, yForPitch (note.pitch) + 1.0f, juce::jmax (3.0f, (float) (note.length * pixelsPerBeat)), rowHeight - 1.0f };
}

int KeyEditor::noteAt (juce::Point<float> point) const
{
    // The one drawn on top (the last) first. (0.191.0: the part looked up once, not twice a note: this runs
    // on every mouse move; getNoteBounds' rectangle.)
    const auto* part = getPart();
    if (part == nullptr)
        return -1;
    const auto& list = notes();
    const auto diamonds = drumViewOn && ! showDrumLengths;
    for (int i = (int) list.size() - 1; i >= 0; --i)
    {
        const auto& note = list[(size_t) i];
        const auto x = xForBeat (part->start + note.start);
        const auto bounds = diamonds ? juce::Rectangle<float> (x - rowHeight * 0.5f, yForPitch (note.pitch) + 1.0f, rowHeight - 1.0f, rowHeight - 1.0f)
                                     : juce::Rectangle<float> (x, yForPitch (note.pitch) + 1.0f, juce::jmax (3.0f, (float) (note.length * pixelsPerBeat)), rowHeight - 1.0f);
        if (bounds.contains (point))
            return i;
    }
    return -1;
}

double KeyEditor::snapped (double songBeat, bool free) const noexcept
{
    return free || ! snapOn ? songBeat : pr7s::snap (songBeat, grid);
}

//==============================================================================
void KeyEditor::selectNotes (std::vector<int> indices)
{
    std::sort (indices.begin(), indices.end());
    indices.erase (std::unique (indices.begin(), indices.end()), indices.end());
    const auto count = (int) notes().size();
    indices.erase (std::remove_if (indices.begin(), indices.end(), [count] (int i) { return ! juce::isPositiveAndBelow (i, count); }),
                   indices.end());
    selected = std::move (indices);
    refreshPanel();
    repaint();
}

void KeyEditor::selectAll()
{
    std::vector<int> all ((size_t) notes().size());
    std::iota (all.begin(), all.end(), 0);
    selectNotes (std::move (all));
}

void KeyEditor::setNotesMuted (const std::vector<int>& indices, bool muted)
{
    const auto* part = getPart();
    if (part == nullptr)
        return;
    auto edited = part->notes;
    auto any = false;
    for (const auto i : indices)
        if (juce::isPositiveAndBelow (i, (int) edited.size()) && edited[(size_t) i].muted != muted)
        {
            edited[(size_t) i].muted = muted;
            any = true;
        }
    if (any)
        commit (edited);   // (one undo step)
    repaint();
}

void KeyEditor::begin()
{
    working = notes();
    original = working;
    moved = false;
}

void KeyEditor::commit (std::vector<pr7s::Note> edited)
{
    const auto where = studio.findPart (partId);
    if (! where)
        return;
    studio.setNotes (where->first, where->second, std::move (edited));
    if (const auto* part = getPart())
        knownNotes = part->notes;
    refreshPanel();
    repaint();
}

void KeyEditor::deleteSelected()
{
    if (selected.empty() || getPart() == nullptr)
        return;
    auto edited = getPart()->notes;
    for (auto it = selected.rbegin(); it != selected.rend(); ++it)
        if (juce::isPositiveAndBelow (*it, (int) edited.size()))
            edited.erase (edited.begin() + *it);
    selected.clear();
    commit (std::move (edited));
}

void KeyEditor::transposeSelected (int semitones)
{
    const auto* part = getPart();
    if (selected.empty() || part == nullptr)
        return;
    auto edited = part->notes;
    if (drumViewOn)
    {
        // (0.26.0) Up or down the drum list, a row (Shift: as far as it goes).
        for (const auto i : selected)
            edited[(size_t) i].pitch = pitchMovedBy (edited[(size_t) i].pitch, semitones > 0 ? juce::jmin (semitones, 128) : juce::jmax (semitones, -128));
        commit (std::move (edited));
        return;
    }
    // As far as it goes while every selected note stays on the keyboard.
    auto lowest = 127, highest = 0;
    for (const auto i : selected)
    {
        lowest = juce::jmin (lowest, edited[(size_t) i].pitch);
        highest = juce::jmax (highest, edited[(size_t) i].pitch);
    }
    semitones = juce::jlimit (-lowest, 127 - highest, semitones);
    for (const auto i : selected)
        edited[(size_t) i].pitch += semitones;
    commit (std::move (edited));
    if (selected.size() == 1)
    {
        startAudition (part->notes[(size_t) selected.front()].pitch, part->notes[(size_t) selected.front()].velocity);
        juce::Timer::callAfterDelay (250, [safe = juce::Component::SafePointer<KeyEditor> (this)] { if (safe != nullptr) safe->stopAudition(); });
    }
}

bool KeyEditor::randomizeVelocities (int range)
{
    const auto* part = getPart();
    if (part == nullptr || selected.empty() || ! juce::isPositiveAndBelow (range, numVelocityRanges))
        return false;
    const auto [low, high] = velocityRanges[(size_t) range];
    auto edited = part->notes;
    for (const auto i : selected)
        if (juce::isPositiveAndBelow (i, (int) edited.size()))
            edited[(size_t) i].velocity = (float) (low + random.nextInt (high - low + 1)) / 127.0f;
    const auto keep = selected;
    commit (std::move (edited));
    selectNotes (keep);   // (still selected: press again for another roll)
    return true;
}

bool KeyEditor::humanizeSelected (float amount)
{
    const auto* part = getPart();
    if (part == nullptr || selected.empty())
        return false;
    if (amount < 0.0f)
        amount = studio.getHumanizeAmount();
    // The selected notes in time order, loosened, and written back into the same places.
    auto slots = selected;
    std::sort (slots.begin(), slots.end(), [part] (int a, int b) { return part->notes[(size_t) a].start < part->notes[(size_t) b].start; });
    std::vector<pr7s::LineNote> notes;
    for (const auto i : slots)
    {
        const auto& n = part->notes[(size_t) i];
        notes.push_back ({ n.start, n.length, n.pitch, n.velocity });
    }
    pr7s::HumanizeOptions o;
    o.amount = amount;
    o.bpm = studio.getProject().bpmAt (part->start + notes.front().beat);
    o.beatsPerBar = studio.getProject().beatsPerBar();
    o.originBeat = part->start;
    if (studio.getHumanizeKeepsLayers())
        o.layers = pr7s::guitarLayers();
    o.seed = (juce::uint32) random.nextInt();
    notes = pr7s::humanize (std::move (notes), o);
    auto edited = part->notes;
    for (size_t k = 0; k < slots.size(); ++k)
        edited[(size_t) slots[k]] = { notes[k].beat, notes[k].length, notes[k].pitch, notes[k].velocity, edited[(size_t) slots[k]].muted };
    const auto keep = selected;
    commit (std::move (edited));
    selectNotes (keep);
    return true;
}

void KeyEditor::refreshHumanizeKey()
{
    humanizeKey.setButtonText ("HUMANIZE " + juce::String (juce::roundToInt (studio.getHumanizeAmount() * 100.0f)) + "%");
}

void KeyEditor::showHumanizeMenu()
{
    juce::PopupMenu menu;
    const auto now = juce::roundToInt (studio.getHumanizeAmount() * 100.0f);
    for (const auto percent : { 10, 25, 50, 75, 100 })
        menu.addItem (percent, "Amount " + juce::String (percent) + "%", true, now == percent);
    menu.addSeparator();
    menu.addItem (1000, "Keep velocities in their layers (1-59 / 60-119 / 120-126 / 127)", true, studio.getHumanizeKeepsLayers());
    menu.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (humanizeMenuKey),
                        [safe = juce::Component::SafePointer<KeyEditor> (this)] (int chosen)
                        {
                            if (safe == nullptr || chosen == 0)
                                return;
                            if (chosen == 1000)
                                safe->studio.setHumanizeKeepsLayers (! safe->studio.getHumanizeKeepsLayers());
                            else
                                safe->studio.setHumanizeAmount ((float) chosen / 100.0f);
                            safe->refreshHumanizeKey();
                        });
}

void KeyEditor::setVelocityRange (int range, int low, int high)
{
    if (! juce::isPositiveAndBelow (range, numVelocityRanges))
        return;
    low = juce::jlimit (1, 127, low);
    high = juce::jlimit (1, 127, high);
    if (low > high)
        std::swap (low, high);
    velocityRanges[(size_t) range] = { low, high };
    if (auto* settings = studio.getSettings())
    {
        settings->setValue ("velocityRange" + juce::String (range) + "Low", low);
        settings->setValue ("velocityRange" + juce::String (range) + "High", high);
    }
    refreshVelocityKeys();
}

std::pair<int, int> KeyEditor::getVelocityRange (int range) const
{
    return velocityRanges[(size_t) juce::jlimit (0, numVelocityRanges - 1, range)];
}

void KeyEditor::refreshVelocityKeys()
{
    static constexpr const char* names[] = { "LOW", "MID", "HIGH" };
    for (int i = 0; i < numVelocityRanges; ++i)
        velocityKeys[(size_t) i].setButtonText (juce::String (names[i]) + " " + juce::String (velocityRanges[(size_t) i].first)
                                                + "-" + juce::String (velocityRanges[(size_t) i].second));
}

void KeyEditor::showVelocityRanges()
{
    // A small panel by the arrow: each range's low and high on one slider with two handles.
    struct Ranges final : juce::Component
    {
        explicit Ranges (KeyEditor& e) : editor (e)
        {
            static constexpr const char* names[] = { "LOW (ALT+B)", "MID (ALT+N)", "HIGH (ALT+M)" };
            for (int i = 0; i < numVelocityRanges; ++i)
            {
                auto& label = labels[(size_t) i];
                label.setText (names[i], juce::dontSendNotification);
                label.setFont (ParagonLookAndFeel::textFont (12.0f, juce::Font::bold));
                label.setColour (juce::Label::textColourId, ParagonColours::text);
                addAndMakeVisible (label);
                auto& slider = sliders[(size_t) i];
                slider.setSliderStyle (juce::Slider::TwoValueHorizontal);
                slider.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
                slider.setRange (1.0, 127.0, 1.0);
                const auto [low, high] = editor.getVelocityRange (i);
                slider.setMinAndMaxValues (low, high, juce::dontSendNotification);
                slider.setPopupDisplayEnabled (true, true, nullptr);
                slider.onValueChange = [this, i]
                {
                    auto& s = sliders[(size_t) i];
                    editor.setVelocityRange (i, juce::roundToInt (s.getMinValue()), juce::roundToInt (s.getMaxValue()));
                    readouts[(size_t) i].setText (juce::String (juce::roundToInt (s.getMinValue())) + " - " + juce::String (juce::roundToInt (s.getMaxValue())),
                                                  juce::dontSendNotification);
                };
                addAndMakeVisible (slider);
                auto& readout = readouts[(size_t) i];
                readout.setText (juce::String (low) + " - " + juce::String (high), juce::dontSendNotification);
                readout.setFont (ParagonLookAndFeel::textFont (12.0f, juce::Font::bold));
                readout.setColour (juce::Label::textColourId, ParagonColours::accent);
                readout.setJustificationType (juce::Justification::centredRight);
                addAndMakeVisible (readout);
            }
            setSize (360, 30 + numVelocityRanges * 34);
        }
        void paint (juce::Graphics& g) override
        {
            g.setColour (ParagonColours::textDim);
            g.setFont (ParagonLookAndFeel::textFont (11.0f, juce::Font::plain));
            g.drawText ("RANDOM VELOCITIES: THE RANGE EACH KEY PICKS FROM (1 TO 127)", getLocalBounds().removeFromTop (24).reduced (8, 0),
                        juce::Justification::centredLeft, true);
        }
        void resized() override
        {
            auto area = getLocalBounds().reduced (8, 0).withTrimmedTop (28);
            for (int i = 0; i < numVelocityRanges; ++i)
            {
                auto row = area.removeFromTop (34).reduced (0, 4);
                labels[(size_t) i].setBounds (row.removeFromLeft (100));
                readouts[(size_t) i].setBounds (row.removeFromRight (64));
                sliders[(size_t) i].setBounds (row);
            }
        }
        KeyEditor& editor;
        std::array<juce::Label, numVelocityRanges> labels, readouts;
        std::array<juce::Slider, numVelocityRanges> sliders;
    };
    juce::CallOutBox::launchAsynchronously (std::make_unique<Ranges> (*this), velocityRangesKey.getScreenBounds(), nullptr);
}

bool KeyEditor::splitAt (int noteIndex, double beat)
{
    const auto* part = getPart();
    if (part == nullptr || ! juce::isPositiveAndBelow (noteIndex, (int) part->notes.size()))
        return false;
    // The clicked note; or, if it's selected with others, all the selected ones.
    std::vector<int> which { noteIndex };
    if (std::find (selected.begin(), selected.end(), noteIndex) != selected.end() && selected.size() > 1)
        which = selected;
    const auto at = beat - part->start;   // in the part
    auto edited = part->notes;
    std::vector<pr7s::Note> added;
    for (const auto i : which)
    {
        auto& note = edited[(size_t) i];
        if (at <= note.start + 1.0e-9 || at >= note.start + note.length - 1.0e-9)
            continue;   // the cut isn't inside this one
        auto second = note;
        second.start = at;
        second.length = note.start + note.length - at;
        note.length = at - note.start;
        added.push_back (second);
    }
    if (added.empty())
        return false;
    edited.insert (edited.end(), added.begin(), added.end());
    selected.clear();
    commit (std::move (edited));
    return true;
}

juce::String KeyEditor::quantizeText (double beats)
{
    // 4 beats: 1/1, 2: 1/2, 1: 1/4 ... 1/16 beat: 1/64.
    return "1/" + juce::String (juce::roundToInt (4.0 / juce::jmax (1.0 / 16.0, beats)));
}

void KeyEditor::quantizeSelected()
{
    const auto* part = getPart();
    if (part == nullptr)
        return;
    auto edited = *part;
    // (0.31.0) The song's quantize value, as the manual's Quantize ("You have set up a quantize grid on the
    // Quantize Presets pop-up menu on the Project window toolbar"): the header's 1/1 to 1/64.
    pr7s::quantize (edited, studio.getProject().quantizeBeats, selected);
    commit (std::move (edited.notes));
}

bool KeyEditor::convertSelected (pr7s::NoteConvert mode, double beats)
{
    const auto* part = getPart();
    if (part == nullptr || part->notes.empty() || beats <= 0.0)
        return false;
    auto result = pr7s::convertNotes (part->notes, selected, part->start, beats, mode);
    if (result.notes == part->notes)
        return false;
    commit (std::move (result.notes));
    selectNotes (result.selected);
    return true;
}

bool KeyEditor::changeSpeed (double factor)
{
    if (getPart() == nullptr)
        return false;
    std::vector<int> nowSelected;
    if (! studio.changeNoteSpeed (partId, selected, factor, nowSelected))
        return false;
    if (const auto* part = getPart())
        knownNotes = part->notes;
    selectNotes (selected.empty() ? std::vector<int> {} : nowSelected);
    refreshPanel();
    repaint();
    return true;
}

void KeyEditor::showConvertMenu()
{
    const auto& values = pr7s::noteValues();
    juce::PopupMenu menu;
    menu.addSectionHeader (selected.empty() ? "ALL THE PART'S NOTES (NONE SELECTED)"
                                            : juce::String (selected.size()) + (selected.size() == 1 ? " SELECTED NOTE" : " SELECTED NOTES"));
    const char* kinds[] = { "", "DOTTED", "TRIPLETS" };
    for (const auto mode : { pr7s::NoteConvert::chop, pr7s::NoteConvert::setLength, pr7s::NoteConvert::snap })
    {
        juce::PopupMenu sub;
        int lastKind = 0;
        for (size_t v = 0; v < values.size(); ++v)
        {
            if (values[v].kind != lastKind)
            {
                sub.addSectionHeader (kinds[values[v].kind]);
                lastKind = values[v].kind;
            }
            sub.addItem (convertItems * ((int) mode + 1) + (int) v, values[v].name);
        }
        const juce::String names[] = { "Chop Into Repeated Notes", "Set Every Length To", "Snap Starts and Lengths To" };
        menu.addSubMenu (names[(int) mode], sub, getPart() != nullptr);
    }
    {
        juce::PopupMenu speed;
        speed.addItem (speedItems, "Double Speed (Half as Long)");
        speed.addItem (speedItems + 1, "Half Speed (Twice as Long)");
        menu.addSubMenu ("Speed", speed, getPart() != nullptr && ! getPart()->notes.empty());
    }
    menu.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (convertKey),
                        [safe = juce::Component::SafePointer<KeyEditor> (this)] (int chosen)
                        {
                            if (safe != nullptr && (chosen == speedItems || chosen == speedItems + 1))
                            {
                                safe->changeSpeed (chosen == speedItems ? 0.5 : 2.0);
                                return;
                            }
                            if (safe == nullptr || chosen < convertItems)
                                return;
                            const auto mode = chosen / convertItems - 1, v = chosen % convertItems;
                            const auto& all = pr7s::noteValues();
                            if (mode < 0 || mode > 2 || v >= (int) all.size())
                                return;
                            safe->convertSelected ((pr7s::NoteConvert) mode, all[(size_t) v].beats);
                        });
}

void KeyEditor::copySelected()
{
    if (lanesFocused && ! selectedControllers.empty())
    {
        copySelectedControllers();   // (0.25.0) the lane's events
        return;
    }
    const auto* part = getPart();
    if (selected.empty() || part == nullptr)
        return;
    auto first = std::numeric_limits<double>::max();
    for (const auto i : selected)
        first = juce::jmin (first, part->notes[(size_t) i].start);
    clipboard.clear();
    for (const auto i : selected)
    {
        auto note = part->notes[(size_t) i];
        note.start -= first;
        clipboard.push_back (note);
    }
}

void KeyEditor::cutSelected()
{
    if (lanesFocused && ! selectedControllers.empty())
    {
        copySelectedControllers();
        deleteSelectedControllers();
        return;
    }
    copySelected();
    deleteSelected();
}

void KeyEditor::paste()
{
    // At the playhead (as in Cubase). If that's outside the part, the part
    // grows (to whole bars) to hold them.
    if (lanesFocused && ! controllerClipboard.empty())
    {
        pasteControllers();
        return;
    }
    if (clipboard.empty() || getPart() == nullptr)
        return;
    insertNotes (clipboard, studio.getEngine().getPosition());
}

void KeyEditor::duplicateSelected()
{
    // Ctrl+D: a copy of the selected notes straight after them, on the next
    // beat (or grid step, if that's coarser), so doing it again and again
    // repeats the phrase in time.
    const auto* part = getPart();
    if (selected.empty() || part == nullptr)
        return;
    auto first = std::numeric_limits<double>::max(), last = 0.0;
    std::vector<pr7s::Note> copies;
    for (const auto i : selected)
    {
        const auto& note = part->notes[(size_t) i];
        first = juce::jmin (first, note.start);
        last = juce::jmax (last, note.start + note.length);
    }
    for (const auto i : selected)
    {
        auto note = part->notes[(size_t) i];
        note.start -= first;
        copies.push_back (note);
    }
    const auto step = juce::jmax (grid, 4.0 / studio.getProject().denominator);
    insertNotes (copies, part->start + first + juce::jmax (step, std::ceil ((last - first) / step - 1.0e-9) * step));
}

void KeyEditor::insertNotes (const std::vector<pr7s::Note>& notesToAdd, double at)
{
    const auto* part = getPart();
    const auto where = studio.findPart (partId);
    if (part == nullptr || ! where || notesToAdd.empty())
        return;
    // Where they go in the song; the part grown to whole bars to hold them.
    auto first = std::numeric_limits<double>::max(), last = 0.0;
    for (const auto& note : notesToAdd)
    {
        first = juce::jmin (first, at + note.start);
        last = juce::jmax (last, at + note.start + note.length);
    }
    // (Bars by the signature track, 0.45.0.)
    const auto map = studio.getProject().signatures();
    auto grown = *part;
    if (first < part->start)
        grown.start = juce::jmax (0.0, map.barStart (first));
    if (last > part->end())
        grown.length = (map.isBarLine (last) ? last : map.nextBarStart (last)) - grown.start;
    grown.length += part->start - grown.start;
    for (auto& note : grown.notes)
        note.start += part->start - grown.start;
    std::vector<int> added;
    for (auto note : notesToAdd)
    {
        note.start += at - grown.start;
        if (note.start < 0.0)
            continue;   // before the song's start
        grown.notes.push_back (note);
        added.push_back ((int) grown.notes.size() - 1);
    }
    if (added.empty())
        return;
    if (! juce::approximatelyEqual (grown.start, part->start) || ! juce::approximatelyEqual (grown.length, part->length))
        studio.updatePart (where->first, where->second, grown);   // the part and its notes: one undo step
    else
        studio.setNotes (where->first, where->second, grown.notes);
    if (const auto* now = getPart())
        knownNotes = now->notes;
    selectNotes (added);
    refreshPanel();
    repaint();
}

void KeyEditor::eraseAt (juce::Point<float> point)
{
    const auto hit = noteAt (point);
    if (hit < 0)
        return;
    working.erase (working.begin() + hit);
    moved = true;
    repaint();
}

void KeyEditor::setVelocities (float fromX, float toX, float y)
{
    const auto* part = getPart();
    if (part == nullptr)
        return;
    const auto area = getVelocityArea().reduced (0.0f, 6.0f);
    const auto value = juce::jlimit (1.0f / 127.0f, 1.0f, (area.getBottom() - y) / area.getHeight());
    // (0.345.0) By where each stem stands, 5 px either side: a stem's notes (a chord) all together.
    const auto left = juce::jmin (fromX, toX) - 5.0f, right = juce::jmax (fromX, toX) + 5.0f;

    // The bars swept across; only the selected ones if any of those are among them.
    std::vector<int> under;
    auto anySelected = false;
    for (const auto& group : velocityGroups (working, part->start, left, right))
        for (const auto i : group.members)
        {
            under.push_back (i);
            anySelected = anySelected || std::binary_search (selected.begin(), selected.end(), i);
        }
    auto lo = juce::jmin (left, lastVelocityX) - 4.0f, hi = juce::jmax (right, lastVelocityX) + 50.0f;   // (the readout beside the mouse)
    for (const auto i : under)
        if (! anySelected || std::binary_search (selected.begin(), selected.end(), i))
        {
            const auto& n = working[(size_t) i];
            if (n.velocity != value)
            {
                working[(size_t) i].velocity = value;
                lo = juce::jmin (lo, xForBeat (part->start + n.start));
                hi = juce::jmax (hi, xForBeat (part->start + n.start + n.length));
            }
            moved = true;
        }
    shownVelocity = under.empty() ? -1.0f : value;
    repaintVelocityChange (lo, hi);
}

void KeyEditor::repaintVelocityChange (float lo, float hi)
{
    // (0.340.0) A velocity drag's step redrew the whole editor (5760 wide at 200 %) on every mouse event: now the
    // stretch it changed, top to bottom (the notes' colours follow their velocity), the step before's and, with a
    // box round two or more selected bars, the box's whole width (its top follows the loudest).
    if (const auto box = getVelocityBox(); ! box.isEmpty())
    {
        lo = juce::jmin (lo, box.getX());
        hi = juce::jmax (hi, box.getRight());
    }
    const auto margin = 24.0f + glowReach + 8.0f;   // (a selected bar's glow, the box's round handles)
    const auto left = (int) std::floor (lo - margin), right = (int) std::ceil (hi + margin);
    const juce::Rectangle<int> band (left, 0, juce::jmax (1, right - left), getHeight());
    repaint (velocityBand.isEmpty() ? band : band.getUnion (velocityBand));
    velocityBand = band;
    repaint (0, 0, getWidth(), infoHeight);
}

void KeyEditor::repaintNotesBand (const pr7s::Part& part, bool keysToo)
{
    // (0.307.0) A note drag's step: only the stretch across the editor the dragged notes cover, before and after
    // (top to bottom: their rows, their velocity bars and lanes), the stretch the step before covered, and the
    // info line. It redrew the whole editor (5760 wide at 200 %) on every mouse event.
    auto lo = std::numeric_limits<float>::max(), hi = std::numeric_limits<float>::lowest();
    const auto take = [&] (const pr7s::Note& n)
    {
        lo = juce::jmin (lo, xForBeat (part.start + n.start));
        hi = juce::jmax (hi, xForBeat (part.start + n.start + n.length));
    };
    for (const auto i : dragging)
    {
        if (juce::isPositiveAndBelow (i, (int) working.size())) take (working[(size_t) i]);
        if (juce::isPositiveAndBelow (i, (int) original.size())) take (original[(size_t) i]);
    }
    if (lo > hi)
    {
        repaint();
        return;
    }
    const auto margin = 24.0f + glowReach;   // (a drum diamond's half width, the guides' glow)
    const auto left = (int) std::floor (lo - margin), right = (int) std::ceil (hi + margin);
    const juce::Rectangle<int> band (left, 0, juce::jmax (1, right - left), getHeight());
    repaint (notesBand.isEmpty() ? band : band.getUnion (notesBand));
    notesBand = band;
    repaint (0, 0, getWidth(), infoHeight);
    if (keysToo)
        repaint (0, 0, sideWidth + listWidth(), getHeight());
}

void KeyEditor::startAudition (int pitch, float velocity)
{
    // Heard through the track's instrument, as the on-screen keyboard is
    // (not while recording, or it would be recorded).
    stopAudition();
    if (studio.getEngine().isRecording())
        return;
    auditioning = pitch;
    // (0.26.0) With a drum map the keyboard plays I-notes: the sound's own.
    const auto* map = studio.getDrumMapOf (getTrackId());
    auditionKey = map != nullptr ? map->sounds[(size_t) juce::jlimit (0, 127, pitch)].inNote : pitch;
    studio.getEngine().getKeyboardState().noteOn (1, auditionKey, juce::jlimit (0.05f, 1.0f, velocity));
}

void KeyEditor::stopAudition()
{
    if (auditioning >= 0)
        studio.getEngine().getKeyboardState().noteOff (1, auditionKey >= 0 ? auditionKey : auditioning, 0.0f);
    auditioning = auditionKey = -1;
}

//==============================================================================
bool KeyEditor::keyPressed (const juce::KeyPress& key)
{
    const auto mods = key.getModifiers();
    const auto code = key.getKeyCode();   // a letter only if it is one (see MainView::keyPressed)
    const auto letter = (code >= 'a' && code <= 'z') || (code >= 'A' && code <= 'Z')
                          ? juce::CharacterFunctions::toUpperCase ((juce::juce_wchar) code) : (juce::juce_wchar) 0;
    if (mods.isCommandDown() && letter == 'A' && lanesFocused && activeLane >= 0) { selectAllOnLane (activeLane); return true; }
    if (mods.isCommandDown() && letter == 'A')                                   { selectAll(); return true; }
    if (mods.isCommandDown() && letter == 'C')                                   { copySelected(); return true; }
    if (mods.isCommandDown() && letter == 'X')                                   { cutSelected(); return true; }
    if (mods.isCommandDown() && letter == 'V')                                   { paste(); return true; }
    if (mods.isCommandDown() && letter == 'D')                                   { duplicateSelected(); return true; }
    if (mods.isCommandDown())
        return false;
    if (mods.isShiftDown() && letter == 'A')                                     { selectAll(); return true; }
    if ((key == juce::KeyPress::deleteKey || key == juce::KeyPress::backspaceKey) && lanesFocused && ! selectedControllers.empty())
    {
        deleteSelectedControllers();
        return true;
    }
    if (key == juce::KeyPress::deleteKey || key == juce::KeyPress::backspaceKey) { deleteSelected(); return true; }
    if (key.getKeyCode() == juce::KeyPress::upKey)                               { transposeSelected (mods.isShiftDown() ? 12 : 1); return true; }
    if (key.getKeyCode() == juce::KeyPress::downKey)                             { transposeSelected (mods.isShiftDown() ? -12 : -1); return true; }
    if (letter == 'Q' && ! mods.isAltDown())                                     { quantizeSelected(); return true; }
    if (letter == 'J' && ! mods.isAltDown() && ! mods.isShiftDown())             { setSnap (! snapOn); return true; }   // (0.81.0)
    if (letter == 'P' && ! mods.isShiftDown())                                   // (0.81.0) locators round the selection
    {
        if (locatorsToSelection() && mods.isAltDown())
        {
            studio.setCycleOn (true);
            studio.setPosition (studio.getProject().loopStart);
            if (! studio.getEngine().isPlaying())
                studio.play();
        }
        return true;
    }
    // Random velocities: Alt+B / N / M (LOW / MID / HIGH).
    if (mods.isAltDown() && ! mods.isCommandDown() && letter == 'H' && ! selected.empty())   // Humanize (0.20.1)
        return humanizeSelected();
    if (mods.isAltDown() && (letter == 'B' || letter == 'N' || letter == 'M'))
    {
        randomizeVelocities (letter == 'B' ? 0 : letter == 'N' ? 1 : 2);
        return true;
    }
    // Zoom and Auto-Scroll (the manual's keys).
    if (! mods.isAltDown() && (letter == 'H' || letter == 'G'))
    {
        mods.isShiftDown() ? zoomRows (letter == 'H') : zoom (letter == 'H');
        return true;
    }
    if (! mods.isAltDown() && letter == 'F')
    {
        if (mods.isShiftDown())
            fitToPart();
        else
        {
            autoScroll.toggle();
            autoScrollChanged();
        }
        repaint();
        return true;
    }
    if (key.getTextCharacter() == '1')                                           { setTool (Tool::select); return true; }
    if (key.getTextCharacter() == '8')                                           { setTool (Tool::draw); return true; }
    if (key.getTextCharacter() == '5')                                           { setTool (Tool::erase); return true; }
    if (key.getTextCharacter() == '3')                                           { setTool (Tool::split); return true; }
    if (key.getTextCharacter() == '7')                                           { setTool (Tool::mute); return true; }
    return false;
}

//==============================================================================
float KeyEditor::velocityBarWidth (double noteLength) const
{
    // (0.344.0) The cap's width: a small fader cap, at most 10 px (the owner: 0.340.0's bars were too wide).
    return juce::jmax (6.0f, juce::jmin (10.0f, (float) (noteLength * pixelsPerBeat) - 2.0f));
}

std::vector<KeyEditor::VelocityGroup> KeyEditor::velocityGroups (const std::vector<pr7s::Note>& list, double partStart, float fromX, float toX) const
{
    // (0.345.0) Notes starting within `velocityGroupBeats` of a group's first note (by start) join it: a
    // strum, a chord, kick and hats. The group's stem stands where its first note's would.
    std::vector<int> order;
    order.reserve (list.size());
    for (int i = 0; i < (int) list.size(); ++i)
        order.push_back (i);
    std::stable_sort (order.begin(), order.end(), [&] (int a, int b) { return list[(size_t) a].start < list[(size_t) b].start; });
    std::vector<VelocityGroup> groups;
    auto firstStart = 0.0;
    for (const auto i : order)
    {
        const auto& note = list[(size_t) i];
        if (! groups.empty() && note.start - firstStart <= velocityGroupBeats)
        {
            groups.back().members.push_back (i);
            continue;
        }
        const auto x = velocityCentreX (partStart + note.start, note.length);
        if (x > toX)
            break;
        firstStart = note.start;
        groups.push_back ({ x, { i }, false });
    }
    groups.erase (std::remove_if (groups.begin(), groups.end(), [&] (const VelocityGroup& g) { return g.x < fromX; }), groups.end());
    return groups;
}

float KeyEditor::velocityCentreX (double songBeat, double noteLength) const
{
    // (0.345.0) Where a note's velocity stem stands: under a drum diamond's centre (on its beat), else half
    // a cap into the note.
    const auto x = xForBeat (songBeat);
    return drumViewOn && ! showDrumLengths ? x : x + velocityBarWidth (noteLength) * 0.5f;
}

juce::Rectangle<float> KeyEditor::getVelocityBox() const
{
    const auto* part = getPart();
    const auto& list = notes();
    if (part == nullptr || selected.size() < 2)
        return {};
    const auto inner = getVelocityArea().reduced (0.0f, 6.0f);
    auto left = std::numeric_limits<float>::max(), right = std::numeric_limits<float>::lowest();
    auto loudest = 0.0f;
    for (const auto i : selected)
        if (juce::isPositiveAndBelow (i, (int) list.size()))
        {
            const auto x = velocityCentreX (part->start + list[(size_t) i].start, list[(size_t) i].length);
            const auto half = velocityBarWidth (list[(size_t) i].length) * 0.5f;
            left = juce::jmin (left, x - half);
            right = juce::jmax (right, x + half);
            loudest = juce::jmax (loudest, list[(size_t) i].velocity);
        }
    if (right < left)
        return {};
    const auto top = juce::jmin (inner.getBottom() - 8.0f, inner.getBottom() - inner.getHeight() * loudest);
    // Within the lane (its handles must be there to be grabbed).
    const auto x1 = juce::jmax (inner.getX() + 4.0f, left - 6.0f), x2 = juce::jmin (inner.getRight() - 4.0f, right + 6.0f);
    return x2 > x1 ? juce::Rectangle<float> (x1, top, x2 - x1, inner.getBottom() - top) : juce::Rectangle<float>();
}

KeyEditor::VelocityHandle KeyEditor::velocityHandleAt (juce::Point<float> p) const
{
    const auto box = getVelocityBox();
    if (box.isEmpty() || ! getVelocityArea().expanded (0.0f, 2.0f).contains (p))
        return VelocityHandle::none;
    constexpr auto grab = 6.0f, corner = 10.0f;
    if (std::abs (p.x - box.getRight()) <= grab && std::abs (p.y - box.getCentreY()) <= corner)
        return VelocityHandle::scaleCentre;
    if (std::abs (p.y - box.getY()) > grab || p.x < box.getX() - grab || p.x > box.getRight() + grab)
        return VelocityHandle::none;
    if (p.x <= box.getX() + corner)
        return VelocityHandle::tiltLeft;
    if (p.x >= box.getRight() - corner)
        return VelocityHandle::tiltRight;
    if (std::abs (p.x - box.getCentreX()) <= corner)
        return VelocityHandle::scale;
    return VelocityHandle::move;
}

void KeyEditor::dragVelocityHandle (float dy)
{
    // From the velocities as they were when the drag began (`original`), so the drag can go back.
    const auto* part = getPart();
    if (part == nullptr)
        return;
    const auto inner = getVelocityArea().reduced (0.0f, 6.0f);
    const auto delta = -dy / inner.getHeight();   // up: louder
    auto loudest = 0.0f, quietest = 1.0f;
    for (const auto i : selected)
        if (juce::isPositiveAndBelow (i, (int) original.size()))
        {
            loudest = juce::jmax (loudest, original[(size_t) i].velocity);
            quietest = juce::jmin (quietest, original[(size_t) i].velocity);
        }
    const auto middle = (loudest + quietest) * 0.5f;
    for (const auto i : selected)
    {
        if (! juce::isPositiveAndBelow (i, (int) original.size()))
            continue;
        const auto was = original[(size_t) i].velocity;
        const auto x = xForBeat (part->start + original[(size_t) i].start) + 2.0f;
        const auto t = juce::jlimit (0.0f, 1.0f, (x - boxAtDown.getX()) / juce::jmax (1.0f, boxAtDown.getWidth()));
        auto now = was;
        switch (handle)
        {
            case VelocityHandle::move:        now = was + delta; break;
            case VelocityHandle::scale:       now = loudest > 0.0f ? was * juce::jmax (0.0f, (loudest + delta) / loudest) : was; break;
            case VelocityHandle::tiltLeft:    now = was + delta * (1.0f - t); break;
            case VelocityHandle::tiltRight:   now = was + delta * t; break;
            case VelocityHandle::scaleCentre: now = middle + (was - middle) * juce::jmax (0.0f, 1.0f + delta * 2.0f); break;
            case VelocityHandle::none:        break;
        }
        working[(size_t) i].velocity = juce::jlimit (1.0f / 127.0f, 1.0f, now);
    }
    moved = true;
    // The loudest now, shown by the box.
    auto shown = 0.0f;
    for (const auto i : selected)
        if (juce::isPositiveAndBelow (i, (int) working.size()))
            shown = juce::jmax (shown, working[(size_t) i].velocity);
    shownVelocity = shown;
    lastVelocityX = boxAtDown.getRight();
    repaint (getVelocityArea().expanded (2.0f).getSmallestIntegerContainer());
}

void KeyEditor::mouseMove (const juce::MouseEvent& event)
{
    if (laneMouseMove (event))
        return;
    switch (velocityHandleAt (event.position))
    {
        case VelocityHandle::move:
        case VelocityHandle::scale:
        case VelocityHandle::tiltLeft:
        case VelocityHandle::tiltRight:   setMouseCursor (juce::MouseCursor::UpDownResizeCursor); return;
        case VelocityHandle::scaleCentre: setMouseCursor (juce::MouseCursor::UpDownLeftRightResizeCursor); return;
        case VelocityHandle::none:        break;
    }
    if (tool != Tool::select)
        setMouseCursor (getVelocityArea().contains (event.position) ? juce::MouseCursor::NormalCursor : toolCursor());   // (back to the tool's after the velocities)
    if (tool == Tool::select)
    {
        const auto hit = noteAt (event.position);
        const auto grab = hit >= 0 ? juce::jmin (edgeGrab, getNoteBounds (hit).getWidth() / 3.0f) : 0.0f;
        const auto atEnd = hit >= 0 && ! (drumViewOn && ! showDrumLengths)
                           && (event.position.x > getNoteBounds (hit).getRight() - grab || event.position.x < getNoteBounds (hit).getX() + grab);
        setMouseCursor (atEnd ? juce::MouseCursor::LeftRightResizeCursor : juce::MouseCursor::NormalCursor);
    }
}

void KeyEditor::mouseDown (const juce::MouseEvent& event)
{
    notesBand = {};   // (0.307.0)
    velocityBand = {};
    if (event.position.y < (float) infoHeight && event.position.x >= (float) sideWidth)
        return;   // (0.38.0) the info line: its values are typed with a double-click
    const auto point = event.position;
    downAt = point;
    moved = false;
    gesture = Gesture::none;
    // Suspend Auto-Scroll when Editing: a click in the notes or the velocities while playing.
    if (autoScroll.on && autoScroll.suspendWhenEditing && ! autoScroll.suspended && studio.getEngine().isPlaying()
        && (getNotesArea().contains (point) || getVelocityArea().contains (point)))
    {
        autoScroll.suspended = true;
        autoScrollChanged();
    }

    if (rulerArea().contains (point))
    {
        // (0.81.0) The locators, as the arrangement's ruler: Ctrl/Alt anywhere in it, the top strip's drags.
        const auto& project = studio.getProject();
        const auto at = juce::jmax (0.0, pr7s::snap (beatForX (point.x), grid));
        const auto ctrl = event.mods.isCommandDown(), alt = event.mods.isAltDown();
        if (ctrl || alt)
        {
            if (ctrl && alt)
            {
                const auto from = juce::jmax (0.0, std::floor (beatForX (point.x) / grid + 1.0e-9) * grid);
                studio.setCycle (from, from + grid);
            }
            else if (ctrl)
                studio.setCycle (juce::jmin (at, project.loopEnd), juce::jmax (at, project.loopEnd));
            else
                studio.setCycle (juce::jmin (project.loopStart, at), juce::jmax (project.loopStart, at));
            return;
        }
        if (getCycleStrip().contains (point))
        {
            cycleMoved = false;
            cycleOriginalStart = project.loopStart;
            cycleOriginalLength = project.loopEnd - project.loopStart;
            const auto x1 = xForBeat (project.loopStart), x2 = xForBeat (project.loopEnd);
            if (std::abs (point.x - x1) <= 6.0f || std::abs (point.x - x2) <= 6.0f)
            {
                gesture = std::abs (point.x - x1) <= std::abs (point.x - x2) ? Gesture::cycleLeft : Gesture::cycleRight;
                return;
            }
            const auto beat = beatForX (point.x);
            gesture = beat >= project.loopStart && beat <= project.loopEnd ? Gesture::cycleMove : Gesture::cycle;
            cycleDownBeat = gesture == Gesture::cycleMove ? beat : at;
            return;
        }
        gesture = Gesture::position;
        studio.setPosition (juce::jmax (0.0, pr7s::snap (beatForX (point.x), grid)));
        rulerZooming = false;
        rulerZoomBeat = beatForX (point.x);
        rulerZoomFrom = pixelsPerBeat;
        return;
    }
    if (laneMouseDown (event))   // (0.25.0) the controller lanes: their headers, events, the LINE tool, the divider
        return;
    const auto* part = getPart();
    if (part == nullptr)
        return;
    if (keysArea().contains (point))
    {
        if (drumViewOn)
        {
            // (0.26.0) The drum list: M mutes the sound, a right-click its menu, else hear it.
            const auto pitch = pitchForY (point.y);
            if (event.mods.isPopupMenu())
            {
                showDrumSoundMenu (pitch);
                return;
            }
            if (getDrumMuteBox (pitch).contains (point))
            {
                toggleDrumMute (pitch);
                return;
            }
        }
        gesture = Gesture::audition;
        startAudition (pitchForY (point.y), newVelocity);
        return;
    }
    if (const auto h = velocityHandleAt (point); h != VelocityHandle::none)
    {
        begin();
        gesture = Gesture::velocityHandle;
        handle = h;
        boxAtDown = getVelocityBox();
        return;
    }
    if (getVelocityArea().contains (point))
    {
        begin();
        gesture = Gesture::velocity;
        lastVelocityX = point.x;
        setVelocities (point.x, point.x, point.y);
        return;
    }
    if (! getNotesArea().contains (point))
        return;

    const auto hit = noteAt (point);
    const auto free = event.mods.isCommandDown() || ! snapOn;   // Ctrl (or SNAP off): no snapping
    switch (tool)
    {
        case Tool::erase:
            begin();
            selected.clear();
            gesture = Gesture::erase;
            eraseAt (point);
            return;

        case Tool::line:
            return;   // (in the lanes only)

        case Tool::mute:
            if (hit >= 0)
            {
                // A note clicked: muted, or unmuted if it was (with the others selected, if it's one of them).
                const auto targets = std::binary_search (selected.begin(), selected.end(), hit) ? selected : std::vector<int> { hit };
                setNotesMuted (targets, ! part->notes[(size_t) hit].muted);
                return;
            }
            gesture = Gesture::muteBand;
            band = { point, point };
            return;

        case Tool::split:
            if (hit >= 0)
                splitAt (hit, free ? beatForX (point.x) : pr7s::snap (beatForX (point.x), grid));
            return;

        case Tool::draw:
        {
            if (hit >= 0)
            {
                // The pencil on a note removes it.
                auto edited = part->notes;
                edited.erase (edited.begin() + hit);
                selected.clear();
                commit (std::move (edited));
                return;
            }
            // A new note from the grid step clicked in, a step long; only inside the part (outside it wouldn't be heard).
            const auto at = beatForX (point.x);
            const auto start = free ? at : std::floor (at / grid + 1.0e-9) * grid;
            if (start < part->start - 1.0e-9 || start >= part->end())
                return;
            begin();
            gesture = Gesture::draw;
            working.push_back ({ start - part->start, free ? juce::jmax (finest, grid) : grid, pitchForY (point.y), newVelocity });
            anchor = (int) working.size() - 1;
            drumDrawStart = start;
            selected = { anchor };
            moved = true;
            startAudition (working.back().pitch, newVelocity);
            repaint();
            return;
        }

        case Tool::select:
            break;
    }

    if (hit < 0)
    {
        // A group, by dragging a box round it (Shift or Ctrl: added to what's selected).
        gesture = Gesture::band;
        selectionBefore = event.mods.isShiftDown() || event.mods.isCommandDown() ? selected : std::vector<int>();
        selected = selectionBefore;
        band = { point, point };
        refreshPanel();
        repaint();
        return;
    }
    if (event.mods.isShiftDown() || event.mods.isCommandDown())
    {
        auto now = selected;
        if (const auto it = std::find (now.begin(), now.end(), hit); it != now.end())
            now.erase (it);
        else
            now.push_back (hit);
        selectNotes (now);
        return;
    }
    if (! std::binary_search (selected.begin(), selected.end(), hit))
        selected = { hit };

    begin();
    clicked = anchor = hit;
    const auto bounds = getNoteBounds (hit);
    const auto grab = juce::jmin (edgeGrab, bounds.getWidth() / 3.0f);
    const auto lengths = ! (drumViewOn && ! showDrumLengths);
    // (0.77.1, the owner) The left end too: the start moves, the end stays.
    gesture = lengths && point.x > bounds.getRight() - grab ? Gesture::resize
            : lengths && point.x < bounds.getX() + grab ? Gesture::resizeStart
                                                        : Gesture::move;
    dragging = selected;
    if (gesture == Gesture::move && event.mods.isAltDown())
    {
        // Alt: the copies move; the originals stay.
        std::vector<int> copies;
        for (const auto i : selected)
        {
            working.push_back (working[(size_t) i]);
            copies.push_back ((int) working.size() - 1);
            if (i == hit)
                anchor = copies.back();
        }
        original = working;
        dragging = copies;
        selected = copies;
    }
    startAudition (working[(size_t) anchor].pitch, working[(size_t) anchor].velocity);
    refreshPanel();
    repaint();
}

void KeyEditor::mouseDrag (const juce::MouseEvent& event)
{
    const auto point = event.position;
    // Ctrl: no snapping (while moving notes, Ctrl+Shift: Ctrl alone keeps them to one direction).
    const auto free = (event.mods.isCommandDown() && (gesture != Gesture::move || event.mods.isShiftDown())) || ! snapOn;
    const auto* part = getPart();
    switch (gesture)
    {
        case Gesture::position:
        {
            // (0.78.0) Dragged up or down: a zoom (down out, up in), the clicked beat kept under the mouse.
            const auto dy = point.y - downAt.y;
            if (! rulerZooming && std::abs (dy) >= ArrangeView::rulerZoomStart && std::abs (dy) > std::abs (point.x - downAt.x))
                rulerZooming = true;
            if (rulerZooming)
            {
                pixelsPerBeat = juce::jlimit (leastPixelsPerBeat(), 600.0, rulerZoomFrom * std::pow (2.0, (double) dy / ArrangeView::rulerZoomPixelsPerDouble)   /* (0.78.1: down zooms in) */);
                firstBeat = juce::jmax (earliestFirstBeat(), rulerZoomBeat - (double) (downAt.x - (float) (sideWidth + listWidth())) / pixelsPerBeat);
                setMouseCursor (juce::MouseCursor::UpDownResizeCursor);
                refreshScrollBars();
                repaint();
                return;
            }
            studio.setPosition (juce::jmax (0.0, pr7s::snap (beatForX (point.x), grid)));
            return;
        }

        case Gesture::cycle:
        {
            const auto now = juce::jmax (0.0, pr7s::snap (beatForX (point.x), grid));
            if (std::abs (now - cycleDownBeat) >= juce::jmax (grid, 1.0 / 16.0) * 0.5)
            {
                cycleMoved = true;
                studio.setCycle (juce::jmin (cycleDownBeat, now), juce::jmax (cycleDownBeat, now), false);
            }
            return;
        }
        case Gesture::cycleLeft:
        case Gesture::cycleRight:
        {
            // One locator; past the other, they swap.
            cycleMoved = true;
            const auto now = juce::jmax (0.0, pr7s::snap (beatForX (point.x), grid));
            const auto other = gesture == Gesture::cycleLeft ? cycleOriginalStart + cycleOriginalLength : cycleOriginalStart;
            if (std::abs (now - other) > 1.0e-9)
                studio.setCycle (juce::jmin (now, other), juce::jmax (now, other), false);
            return;
        }
        case Gesture::cycleMove:
            if (event.getDistanceFromDragStart() > 3)
            {
                cycleMoved = true;
                const auto start = juce::jmax (0.0, pr7s::snap (cycleOriginalStart + beatForX (point.x) - cycleDownBeat, grid));
                studio.setCycle (start, start + cycleOriginalLength, false);
            }
            return;

        case Gesture::velocityHandle:
            dragVelocityHandle (point.y - downAt.y);
            return;

        case Gesture::audition:
            if (const auto pitch = pitchForY (point.y); pitch != auditioning)
                startAudition (pitch, newVelocity);
            return;

        case Gesture::muteBand:
            band = juce::Rectangle<float> (downAt, point);
            repaint();
            return;

        case Gesture::band:
        {
            band = juce::Rectangle<float> (downAt, point);
            auto now = selectionBefore;
            for (int i = 0; i < (int) notes().size(); ++i)
                if (getNoteBounds (i).intersects (band))
                    now.push_back (i);
            selectNotes (now);
            return;
        }

        case Gesture::move:
        {
            if (part == nullptr || (! moved && event.getDistanceFromDragStart() < 3))
                return;
            moved = true;
            const auto& a = original[(size_t) anchor];
            const auto from = part->start + a.start;
            auto shift = snapped (from + beatForX (point.x) - beatForX (downAt.x), free) - from;
            auto semitones = pitchForY (point.y) - pitchForY (downAt.y);
            if (event.mods.isCommandDown() && ! event.mods.isShiftDown())
            {
                // Ctrl: only along the song, or only up or down, whichever the mouse has gone further.
                const auto offset = point - downAt;
                if (std::abs (offset.x) >= std::abs (offset.y))
                    semitones = 0;
                else
                    shift = 0.0;
            }
            // Kept inside the part and on the keyboard, all together.
            auto earliest = part->length, latest = 0.0;
            auto lowest = 127, highest = 0;
            for (const auto i : dragging)
            {
                const auto& n = original[(size_t) i];
                earliest = juce::jmin (earliest, n.start);
                latest = juce::jmax (latest, n.start);
                lowest = juce::jmin (lowest, n.pitch);
                highest = juce::jmax (highest, n.pitch);
            }
            shift = juce::jmax (-earliest, juce::jmin (shift, part->length - finest - latest));
            semitones = juce::jlimit (-lowest, 127 - highest, semitones);
            // (0.26.0) In the drum view, rows of the drum list.
            const auto rows = rowForY (downAt.y) - rowForY (point.y);
            for (const auto i : dragging)
            {
                working[(size_t) i] = original[(size_t) i];
                working[(size_t) i].start += shift;
                if (drumViewOn)
                    working[(size_t) i].pitch = event.mods.isCommandDown() && ! event.mods.isShiftDown() && semitones == 0
                                                    ? working[(size_t) i].pitch : pitchMovedBy (working[(size_t) i].pitch, rows);
                else
                    working[(size_t) i].pitch += semitones;
            }
            const auto pitchMoved = working[(size_t) anchor].pitch != auditioning;
            if (pitchMoved)
                startAudition (working[(size_t) anchor].pitch, working[(size_t) anchor].velocity);
            refreshPanel();
            repaintNotesBand (*part, pitchMoved);
            return;
        }

        case Gesture::resize:
        {
            if (part == nullptr)
                return;
            moved = true;
            const auto& a = original[(size_t) anchor];
            const auto end = part->start + a.start + a.length;
            const auto change = snapped (end + beatForX (point.x) - beatForX (downAt.x), free) - end;
            const auto shortest = free ? finest : grid;
            for (const auto i : dragging)
                working[(size_t) i].length = juce::jmax (shortest, original[(size_t) i].length + change);
            refreshPanel();
            repaintNotesBand (*part, false);
            return;
        }

        case Gesture::resizeStart:
        {
            if (part == nullptr)
                return;
            moved = true;
            const auto& a = original[(size_t) anchor];
            const auto start = part->start + a.start;
            auto change = snapped (start + beatForX (point.x) - beatForX (downAt.x), free) - start;
            const auto shortest = free ? finest : grid;
            // Not before the part's start, and each note keeps at least the shortest length.
            for (const auto i : dragging)
            {
                const auto& o = original[(size_t) i];
                change = juce::jmax (change, -o.start);
                change = juce::jmin (change, o.length - shortest);
            }
            for (const auto i : dragging)
            {
                const auto& o = original[(size_t) i];
                working[(size_t) i].start = o.start + change;
                working[(size_t) i].length = o.length - change;
            }
            refreshPanel();
            repaintNotesBand (*part, false);
            return;
        }

        case Gesture::draw:
        {
            if (part == nullptr)
                return;
            if (drumViewOn && ! showDrumLengths)
            {
                // (0.26.0, the manual's Inserting Multiple Drum Note Events) The drumstick dragged right: a hit on every grid step.
                const auto pitch = working[(size_t) anchor].pitch;
                working.resize ((size_t) anchor + 1);
                const auto step = free ? juce::jmax (finest, grid) : grid;
                for (auto beat = drumDrawStart + step; beat <= beatForX (point.x) + 1.0e-9 && beat < part->end(); beat += step)
                    working.push_back ({ beat - part->start, step, pitch, newVelocity });
                selected.clear();
                for (int i = anchor; i < (int) working.size(); ++i)
                    selected.push_back (i);
                refreshPanel();
                repaint();
                return;
            }
            auto& n = working[(size_t) anchor];
            const auto start = part->start + n.start;
            const auto end = free ? beatForX (point.x) : std::ceil (beatForX (point.x) / grid - 1.0e-9) * grid;
            n.length = juce::jmax (free ? finest : grid, end - start);
            refreshPanel();
            {
                // (0.330.0) Only the stretch the drawn note covers (now and the step before) and the info line:
                // it redrew the whole editor on every mouse move.
                const auto margin = 24.0f + glowReach;
                const auto left = (int) std::floor (xForBeat (start) - margin), right = (int) std::ceil (xForBeat (start + n.length) + margin);
                const juce::Rectangle<int> band (left, 0, juce::jmax (1, right - left), getHeight());
                repaint (notesBand.isEmpty() ? band : band.getUnion (notesBand));
                notesBand = band;
                repaint (0, 0, getWidth(), infoHeight);
            }
            return;
        }

        case Gesture::erase:
            eraseAt (point);
            return;

        case Gesture::velocity:
            setVelocities (lastVelocityX, point.x, point.y);
            lastVelocityX = point.x;
            return;

        case Gesture::controllerDraw:
        case Gesture::controllerErase:
        case Gesture::controllerBand:
        case Gesture::controllerMove:
        case Gesture::controllerHandle:
        case Gesture::controllerLine:
        case Gesture::laneResize:
            laneMouseDrag (event);
            return;

        case Gesture::none:
            return;
    }
}

void KeyEditor::mouseUp (const juce::MouseEvent&)
{
    if (gesture == Gesture::controllerDraw || gesture == Gesture::controllerErase || gesture == Gesture::controllerBand
        || gesture == Gesture::controllerMove || gesture == Gesture::controllerHandle || gesture == Gesture::controllerLine
        || gesture == Gesture::laneResize)
    {
        laneMouseUp();
        return;
    }
    if (std::exchange (rulerZooming, false))
        setMouseCursor (toolCursor());
    const auto finished = gesture;
    const auto finishedBand = band;   // (the MUTE box reads it below)
    gesture = Gesture::none;
    stopAudition();
    shownVelocity = -1.0f;
    band = {};

    switch (finished)
    {
        case Gesture::cycle:   // (0.81.0) a new range: cycle on
            if (cycleMoved)
                studio.setCycleOn (true);
            return;
        case Gesture::cycleMove:   // a click in the range: cycle on or off
            if (! cycleMoved)
                studio.setCycleOn (! studio.getProject().loopOn);
            else
                studio.finishCycleDrag();   // (0.123.0: the drag's steps made one change, one undo step)
            return;
        case Gesture::cycleLeft:
        case Gesture::cycleRight:
            studio.finishCycleDrag();
            return;
        case Gesture::move:
            if (! moved)
            {
                // A click on a note in a group (no drag): just that note.
                selected = { clicked };
                break;
            }
            selected = dragging;
            commit (working);
            break;
        case Gesture::resize:
        case Gesture::resizeStart:
        case Gesture::draw:
        case Gesture::erase:
        case Gesture::velocity:
        case Gesture::velocityHandle:
            if (moved)
                commit (working);
            if (finished == Gesture::draw && getPart() != nullptr && selected.size() <= 1)
                selected = { anchor };
            break;
        case Gesture::muteBand:
        {
            // (0.77.1) The box: every note it touches muted, or unmuted when they all were (as the arrangement's MUTE).
            std::vector<int> touched;
            for (int i = 0; i < (int) notes().size(); ++i)
                if (getNoteBounds (i).intersects (finishedBand))
                    touched.push_back (i);
            if (! touched.empty())
            {
                const auto allMuted = std::all_of (touched.begin(), touched.end(), [this] (int i) { return notes()[(size_t) i].muted; });
                setNotesMuted (touched, ! allMuted);
            }
            band = {};
            repaint();
            break;
        }
        case Gesture::position:
        case Gesture::audition:
        case Gesture::band:
        case Gesture::none:
        case Gesture::controllerDraw:
        case Gesture::controllerErase:
        case Gesture::controllerBand:
        case Gesture::controllerMove:
        case Gesture::controllerHandle:
        case Gesture::controllerLine:
        case Gesture::laneResize:
            break;
    }
    selectNotes (selected);
}

void KeyEditor::mouseDoubleClick (const juce::MouseEvent& event)
{
    if (event.position.y < (float) infoHeight && event.position.x >= (float) sideWidth)
    {
        for (const auto& [name, area] : infoAreas())
            if (area.contains (event.position) && getInfoField (name).isNotEmpty())
                beginInfoEdit (name);
        return;
    }
    if (laneDoubleClick (event))   // (0.25.0) an event's value typed in, or a new event
        return;
    if (drumViewOn && keysArea().contains (event.position))
    {
        // (0.26.0) A drum's name typed in.
        const auto pitch = pitchForY (event.position.y);
        auto* box = new FamilyAlertWindow ("RENAME " + pr7s::noteName (pitch), "The drum's name in this map (all the tracks using it):", juce::MessageBoxIconType::NoIcon);
        box->addTextEditor ("name", drumNameOf (pitch));
        box->addButton ("RENAME", 1, juce::KeyPress (juce::KeyPress::returnKey));
        box->addButton ("CANCEL", 0, juce::KeyPress (juce::KeyPress::escapeKey));
        juce::Component::SafePointer<KeyEditor> safe (this);
        box->enterModalState (true, juce::ModalCallbackFunction::create ([safe, box, pitch] (int result)
        {
            if (result == 1 && safe != nullptr)
                safe->renameDrumSound (pitch, box->getTextEditorContents ("name"));
        }), true);
        return;
    }
    // SELECT: a double-click on a note deletes it; on empty space, draws a note there.
    const auto* part = getPart();
    if (tool != Tool::select || part == nullptr || ! getNotesArea().contains (event.position))
        return;
    if (const auto hit = noteAt (event.position); hit >= 0)
    {
        auto edited = part->notes;
        edited.erase (edited.begin() + hit);
        selected.clear();
        commit (std::move (edited));
        return;
    }
    const auto at = std::floor (beatForX (event.position.x) / grid + 1.0e-9) * grid;
    if (at < part->start - 1.0e-9 || at >= part->end())
        return;
    auto edited = part->notes;
    edited.push_back ({ at - part->start, grid, pitchForY (event.position.y), newVelocity });
    commit (std::move (edited));
    selectNotes ({ (int) getPart()->notes.size() - 1 });
}

void KeyEditor::mouseWheelMove (const juce::MouseEvent& event, const juce::MouseWheelDetails& wheel)
{
    if ((event.mods.isCommandDown() || event.mods.isCtrlDown()) && event.mods.isShiftDown())
    {
        zoomRows (wheel.deltaY > 0.0f);   // Ctrl+Shift+wheel: taller or shorter rows (the manual's)
        return;
    }
    if (event.mods.isCommandDown() || event.mods.isCtrlDown())
    {
        // Zoom round the mouse: the beat under it stays put.
        const auto x = juce::jmax (getNotesArea().getX(), event.position.x);
        const auto beat = beatForX (x);
        pixelsPerBeat = juce::jlimit (leastPixelsPerBeat(), 600.0, pixelsPerBeat * (wheel.deltaY > 0.0f ? 1.25 : 0.8));
        firstBeat = juce::jmax (earliestFirstBeat(), beat - (x - getNotesArea().getX()) / pixelsPerBeat);
    }
    else if (event.mods.isShiftDown() || std::abs (wheel.deltaX) > std::abs (wheel.deltaY))
    {
        const auto delta = std::abs (wheel.deltaX) > std::abs (wheel.deltaY) ? wheel.deltaX : wheel.deltaY;
        firstBeat = juce::jmax (earliestFirstBeat(), firstBeat - delta * 400.0 / pixelsPerBeat);
    }
    else
    {
        scrollY -= wheel.deltaY * 300.0f;
        clampScroll();
    }
    refreshScrollBars();
    repaint();
}

//==============================================================================
void KeyEditor::refreshPanel()
{
    const auto hasPart = getPart() != nullptr;
    for (auto* button : std::initializer_list<juce::TextButton*> { &selectTool, &drawTool, &eraseTool, &quantizeButton })
        button->setEnabled (hasPart);
    // (0.31.0) The quantize value on QUANTIZE; INSTRUMENT for an instrument track's part.
    quantizeButton.setButtonText ("QUANTIZE " + quantizeText (studio.getProject().quantizeBeats));
    if (const auto* track = studio.getProject().findTrack (getTrackId()))
        instrumentKey.setEnabled (hasPart && ! track->isAudio() && ! track->disabled && ! track->frozen);
    else
        instrumentKey.setEnabled (false);
    gridBox.setEnabled (hasPart);
    // (0.26.0) The drum keys follow the track.
    const auto* map = studio.getDrumMapOf (getTrackId());
    drumKey.setEnabled (hasPart);
    drumKey.setToggleState (drumViewOn, juce::dontSendNotification);
    mapKey.setEnabled (hasPart);
    mapKey.setButtonText (map != nullptr ? "MAP: " + map->name.toUpperCase() : juce::String ("MAP: NONE"));
    lengthsKey.setEnabled (drumViewOn);
    lengthsKey.setToggleState (showDrumLengths, juce::dontSendNotification);
    drawTool.setButtonText (drumViewOn ? "DRUMSTICK" : "DRAW");
    repaint (0, 0, sideWidth, getHeight());
}

void KeyEditor::resized()
{
    // The panel: its name at the top, then one column of keys all one size (0.9.10).
    panelView.setBounds (juce::Rectangle<int> (0, panelHeaderHeight, sideWidth - 2, getHeight() - panelHeaderHeight).withTrimmedLeft (12).withTrimmedRight (4).withTrimmedBottom (6));
    layoutColumn();

    const auto notesArea = getNotesArea().toNearestInt();
    down.setBounds (notesArea.getRight(), notesArea.getY(), scrollBarSize, notesArea.getHeight());
    // (0.77.4, the owner: at the bottom it was under the velocities and, in a tall window, off the screen)
    across.setBounds (notesArea.getX() - listWidth(), juce::roundToInt (acrossTop()), getWidth() - sideWidth, scrollBarSize);
    clampScroll();
    refreshScrollBars();
}

void KeyEditor::layoutColumn()
{
    const auto width = panelView.getWidth() - (panelView.getHeight() < 15 * (columnKeyHeight + columnGap) + 60 ? panelView.getScrollBarThickness() + 3 : 0);
    auto y = 0;
    const auto place = [&] (juce::Component& c)
    {
        c.setBounds (0, y, width, columnKeyHeight);
        y += columnKeyHeight + columnGap;
    };
    const auto gap = [&] { y += 6; };
    place (windowButton);
    place (closeButton);
    gap();
    place (instrumentKey);
    place (soloKey);
    gap();
    for (auto* key : std::initializer_list<juce::Component*> { &selectTool, &drawTool, &splitTool, &eraseTool, &muteTool, &lineTool })
        place (*key);
    gap();
    place (gridBox);
    place (snapKey);
    place (chordGuidesKey);
    place (quantizeButton);
    place (convertKey);
    place (lanesKey);
    gap();
    place (drumKey);
    place (mapKey);
    place (lengthsKey);
    gap();
    place (autoScrollButton);
    place (autoScrollMenu);
    place (sizeBox);
    gap();
    for (auto& key : velocityKeys)
        place (key);
    place (velocityRangesKey);
    place (humanizeKey);
    place (humanizeMenuKey);
    gap();
    infoView.setBounds (0, y, width, 40);
    y += 40;
    panelColumn.setSize (width, y);
}

void KeyEditor::paintBody (juce::Graphics& g)
{
    g.fillAll (juce::Colour (0xff0d0a0e));
    paintPanel (g);
    {
        juce::Graphics::ScopedSaveState state (g);
        g.reduceClipRegion (notesPaintArea().getSmallestIntegerContainer());
        paintNotes (g);
        // (0.81.0) The cycle range down the notes, faintly (as the arrangement's).
        const auto& project = studio.getProject();
        const auto x1 = xForBeat (project.loopStart), x2 = xForBeat (project.loopEnd);
        // (0.229.0) One colour, as the arrangement's (0.189.0): a gradient blended over the whole height every paint,
        // where at 2-6 % nobody can see it is one.
        g.setColour (juce::Colour (pr7s::FamilyColours::red).withAlpha (project.loopOn ? 0.06f : 0.02f));
        g.fillRect (juce::Rectangle<float> (x1, notesTop(), x2 - x1, (float) getHeight()));
    }
    const auto redrawn = g.getClipBounds();   // (0.83.1: the keys and the ruler only when they're redrawn)
    if (redrawn.intersects (keysArea().getSmallestIntegerContainer()))
    {
        juce::Graphics::ScopedSaveState state (g);
        g.reduceClipRegion (keysArea().getSmallestIntegerContainer());
        if (drumViewOn)
            paintDrumList (g);
        else
            paintKeys (g);
    }
    paintLanes (g);   // (0.25.0: the velocity lane among them)
    if (redrawn.getY() < juce::roundToInt (notesTop()) + 1)
        paintRuler (g);
}

void KeyEditor::paintOver (juce::Graphics& g)
{
    // The playhead, down the notes and the velocities (where it's drawn: it glides, 0.17.5).
    const auto x = xForBeat (shownBeat);
    if (x >= getNotesArea().getX() - 2.0f && x <= (float) getWidth() + 2.0f)
    {
        // (0.131.0, the owner asked) As the mixer's lit fader: the family gradient; red while recording.
        ParagonLookAndFeel::drawPlayhead (g, x, notesTop() - 6.0f, (float) getHeight(), 10.0f, studio.getEngine().isRecording());
    }

    // The editor's frame and the line between the notes and the velocities.
    g.setColour (ParagonColours::panelEdge);
    g.fillRect (juce::Rectangle<float> ((float) sideWidth, acrossTop() - 1.0f, (float) (getWidth() - sideWidth), 1.0f));
    g.fillRect (juce::Rectangle<float> (0.0f, 0.0f, (float) getWidth(), 1.0f));
}

juce::Rectangle<float> KeyEditor::notesPaintArea() const
{
    // (Into the picture the notes reach the editor's right edge: the strip under the scroll bar down the
    // right moves into view as it scrolls. On the screen the scroll bar covers it.)
    auto area = getNotesArea();
    if (paintingCache)
        area.setRight ((float) getWidth());
    return area;
}

void KeyEditor::paintFreshForTests (juce::Graphics& g)
{
    paintBody (g);
    paintOver (g);
}

void KeyEditor::repaint()
{
    dirtyCache (getLocalBounds());
    Component::repaint();
}

void KeyEditor::repaint (int x, int y, int width, int height)
{
    repaint (juce::Rectangle<int> (x, y, width, height));
}

void KeyEditor::repaint (juce::Rectangle<int> area)
{
    dirtyCache (area);
    Component::repaint (area);
}

bool KeyEditor::isScrollCacheActive() const
{
    if (scrollCacheForced)
        return *scrollCacheForced;
    const auto& engine = studio.getEngine();
    return (engine.isPlaying() || engine.isRecording()) && autoScroll.on && autoScroll.stationary && ! autoScroll.suspended
           && gesture == Gesture::none && isShowing();
}

double KeyEditor::scrollStep() const
{
    for (int logical = 1; logical <= 4; ++logical)
    {
        const auto screen = (double) logical * lastPaintScale;
        if (std::abs (screen - std::round (screen)) < 1.0e-3)
            return (double) logical / pixelsPerBeat;
    }
    return 0.0;
}

void KeyEditor::dirtyCache (juce::Rectangle<int> area)
{
    if (playheadScroll || ! cacheValid)
        return;
    const auto scale = cacheKey.scale;
    const auto x0 = cacheKey.left, w = cacheKey.width;
    // Only what lies over the part that scrolls (the keys, the panel, the info line aren't in the picture).
    const auto from = (float) x0 / scale, to = (float) (x0 + w) / scale;
    const auto top = (float) cacheKey.top / scale;
    const auto left = juce::jmax ((float) area.getX(), from), right = juce::jmin ((float) area.getRight(), to);
    if (right <= left || (float) area.getBottom() <= top)
        return;
    if ((right - left) * 2.0f >= to - from)
    {
        cacheValid = false;
        cacheDirty.clear();
        return;
    }
    const auto origin = (juce::int64) std::llround (firstBeat * pixelsPerBeat * scale);
    cacheDirty.emplace_back (origin + (juce::int64) std::floor (left * scale) - x0 - 2, origin + (juce::int64) std::ceil (right * scale) - x0 + 2);
}

void KeyEditor::paint (juce::Graphics& g)
{
    const auto scale = g.getInternalContext().getPhysicalPixelScaleFactor();
    lastPaintScale = scale;
    cacheColumnsDrawn = 0;
    const auto left = sideWidth + listWidth();
    const auto exact = firstBeat * pixelsPerBeat * scale;
    const auto origin = (juce::int64) std::llround (exact);
    CacheKey key;
    key.left = (int) std::floor ((float) left * scale + 1.0e-3f);
    key.top = (int) std::floor ((float) infoHeight * scale + 1.0e-3f);
    key.width = (int) std::floor ((float) getWidth() * scale + 1.0e-3f) - key.left;
    key.height = (int) std::floor ((float) getHeight() * scale + 1.0e-3f) - key.top;
    if (! isScrollCacheActive() || std::abs (exact - (double) origin) > 0.02 || key.width <= 0 || key.height <= 0)
    {
        // Not now: drawn as it always was, the picture let go.
        wholeFramesInARow = isScrollCacheActive() ? wholeFramesInARow + 1 : 0;   // (0.167.0: off whole pixels: no 60 a second)
        if (cacheImage.isValid())
            cacheImage = {};
        cacheValid = false;
        cacheDirty.clear();
        paintBody (g);
        paintOver (g);
        return;
    }
    key.scale = scale;
    key.scrollY = scrollY;
    key.rowHeight = rowHeight;
    key.lanesTop = lanesTop();
    key.list = listWidth();
    key.lanes = getNumLanes();
    key.pixelsPerBeat = pixelsPerBeat;
    key.barLength = studio.getSignatureMap().barLengthAt (firstBeat);
    key.drums = drumViewOn;
    key.finish = (int) Finish::get();
    if (! (key == cacheKey) || ! cacheImage.isValid())
    {
        cacheKey = key;
        cacheImage = juce::Image (juce::Image::RGB, key.width, key.height, false, juce::SoftwareImageType());
        cacheValid = false;
    }
    const auto ring = (juce::int64) key.width;
    const auto viewFrom = origin, viewTo = origin + ring;
    std::vector<std::pair<juce::int64, juce::int64>> draw;
    if (! cacheValid || cacheTo <= viewFrom || cacheFrom >= viewTo)
    {
        draw.emplace_back (viewFrom, viewTo);
        cacheBase = viewFrom;   // (all of it: in one piece from the ring's first column)
    }
    else
    {
        if (viewFrom < cacheFrom)
            draw.emplace_back (viewFrom, cacheFrom);
        if (cacheTo < viewTo)
            draw.emplace_back (cacheTo, viewTo);
        for (const auto& [a, b] : cacheDirty)
            if (b > viewFrom && a < viewTo)
                draw.emplace_back (juce::jmax (a, viewFrom), juce::jmin (b, viewTo));
    }
    cacheDirty.clear();
    {
        const auto ringOf = [ring, base = cacheBase] (juce::int64 p) { return (((p - base) % ring) + ring) % ring; };
        juce::Graphics into (cacheImage);
        const juce::ScopedValueSetter<bool> inPicture (paintingCache, true);
        for (const auto& [a, b] : draw)
            for (auto from = a; from < b;)
            {
                const auto column = ringOf (from);
                const auto to = juce::jmin (b, from + (ring - column));
                const auto base = from - column;
                juce::Graphics::ScopedSaveState saved (into);
                into.reduceClipRegion ((int) column, 0, (int) (to - from), key.height);
                into.addTransform (juce::AffineTransform::scale (scale).translated ((float) (origin - key.left - base), (float) -key.top));
                paintBody (into);
                cacheColumnsDrawn += (int) (to - from);
                from = to;
            }
    }
    cacheValid = true;
    cacheFrom = viewFrom;
    cacheTo = viewTo;
    // (0.167.0) A picture drawn whole frame after frame isn't saving anything: the timer drops back to 30.
    wholeFramesInARow = cacheColumnsDrawn * 4 >= key.width * 3 ? wholeFramesInARow + 1 : 0;

    // What stays put (the panel, the keys, the lane headers, the info line, the picture's edges): drawn as
    // always, round the picture.
    {
        juce::Graphics::ScopedSaveState saved (g);
        const auto inside = juce::Rectangle<float> ((float) key.left / scale, (float) key.top / scale, (float) key.width / scale,
                                                    (float) key.height / scale).reduced (1.0f).getSmallestIntegerContainer();
        g.excludeClipRegion (inside);
        paintBody (g);
    }
    // The picture, on whole screen pixels (copied, not resampled).
    const auto start = (int) ((((origin - cacheBase) % ring) + ring) % ring);
    const auto place = [&] (int fromColumn, int columns, int atScreen)
    {
        if (columns <= 0)
            return;
        g.drawImageTransformed (cacheImage.getClippedImage ({ fromColumn, 0, columns, key.height }),
                                juce::AffineTransform::translation ((float) atScreen, (float) key.top).scaled (1.0f / scale));
    };
    place (start, key.width - start, key.left);
    place (0, start, key.left + key.width - start);
    {
        // The strip under the scroll bar down the right: drawn as without the picture (the picture's notes
        // run under it, to scroll into view).
        juce::Graphics::ScopedSaveState saved (g);
        const auto notes = getNotesArea();
        const auto strip = juce::Rectangle<float> (notes.getRight(), notes.getY(), (float) getWidth() - notes.getRight(), notes.getHeight());
        if (g.reduceClipRegion (strip.getSmallestIntegerContainer()))
            paintBody (g);
    }
    {
        juce::Graphics::ScopedSaveState saved (g);
        g.reduceClipRegion (getNotesArea().getSmallestIntegerContainer());
        paintFollowStamp (g);
    }
    paintOver (g);
}

void KeyEditor::paintFollowStamp (juce::Graphics& g)
{
    const auto* track = studio.getProject().findTrack (getTrackId());
    if (track == nullptr || track->follow == pr7s::FollowMode::off || drumViewOn || studio.getProject().chordTrack.events.empty() || getPart() == nullptr)
        return;
    auto stamp = getNotesArea().withHeight (20.0f).withTrimmedLeft (8.0f).withTrimmedTop (4.0f);
    const auto text = "FOLLOWS THE CHORD TRACK: " + pr7s::followModeName (track->follow) + "   (OUTLINES: WHERE THE NOTES SOUND)";
    g.setFont (font (11.0f));
    const auto textWidth = juce::GlyphArrangement::getStringWidth (g.getCurrentFont(), text) + 14.0f;
    g.setColour (juce::Colour (0xff0d0a0e).withAlpha (0.85f));
    g.fillRoundedRectangle (stamp.withWidth (textWidth), 3.0f);
    g.setColour (juce::Colour (0xfff4eeea));
    g.drawText (text, stamp.withWidth (textWidth).withTrimmedLeft (7.0f), juce::Justification::centredLeft, false);
}

void KeyEditor::paintPanel (juce::Graphics& g)
{
    const auto panel = juce::Rectangle<float> (0.0f, 0.0f, (float) sideWidth - 2.0f, (float) getHeight());
    if (! g.clipRegionIntersects (panel.getSmallestIntegerContainer()))
        return;   // (0.229.0: the playhead's strips, 60 times a second, never reach it)
    g.setColour (juce::Colour (0xff100c11));
    g.fillRect (panel);
    const auto* part = getPart();
    const auto* track = studio.getProject().findTrack (getTrackId());
    const auto colour = track != nullptr ? track->colour : ParagonColours::textDim;
    g.setColour (colour);
    g.fillRect (panel.withWidth (6.0f).reduced (0.0f, 1.0f));

    auto area = panel.withTrimmedLeft (18.0f).reduced (0.0f, 8.0f).withTrimmedRight (6.0f);
    g.setFont (ParagonLookAndFeel::titleFont (9.5f));
    const auto heading = area.removeFromTop (12.0f);
    ParagonColours::setTextFill (g, ParagonColours::accent, "MIDI EDITOR", heading, juce::Justification::centredLeft);
    g.drawText ("MIDI EDITOR", heading, juce::Justification::centredLeft, false);
    g.setColour (ParagonColours::text);
    g.setFont (ParagonLookAndFeel::titleFont (15.0f));
    g.drawText (part != nullptr ? (part->name.isNotEmpty() ? part->name : juce::String ("Part")) : juce::String ("No part"),
                area.removeFromTop (20.0f), juce::Justification::centredLeft, true);
    g.setColour (ParagonColours::textDim);
    g.setFont (font (11.0f, juce::Font::plain));
    if (track != nullptr && part != nullptr)
        g.drawText (track->name + ", from bar " + juce::String (studio.getSignatureMap().barAt (part->start) + 1),
                    area.removeFromTop (14.0f), juce::Justification::centredLeft, true);

}

void KeyEditor::paintInfo (juce::Graphics& g, juce::Rectangle<float> info)
{
    // What's selected (at the column's foot).
    const auto* part = getPart();
    g.setColour (ParagonColours::panelEdge);
    g.fillRect (info.withHeight (1.0f));
    info.removeFromTop (6.0f);
    if (part == nullptr)
    {
        g.setColour (ParagonColours::textDim);
        g.setFont (font (12.0f, juce::Font::plain));
        g.drawFittedText ("Double-click a part to edit its notes.", info.toNearestInt(), juce::Justification::topLeft, 2);
        return;
    }
    const auto& list = notes();
    juce::String line1, line2;
    if (const auto& events = controllers(); lanesFocused && ! selectedControllers.empty()
        && juce::isPositiveAndBelow (selectedControllers.front(), (int) events.size()))
    {
        // (0.25.0) The selected controller events.
        const auto& c = events[(size_t) selectedControllers.front()];
        const auto code = pr7s::ControllerKinds::codeOf (c);
        if (selectedControllers.size() == 1)
        {
            line1 = pr7s::ControllerKinds::shortName (code) + "  " + pr7s::ControllerKinds::valueText (code, c.value) + (c.ramp ? "  RAMP" : "");
            line2 = "at " + pr7s::formatBarsBeats (part->start + c.start, studio.getProject()).replace ("  ", " ") + ",  double-click to type";
        }
        else
        {
            line1 = juce::String ((int) selectedControllers.size()) + " " + pr7s::ControllerKinds::shortName (code) + " events selected";
            line2 = "Double-click one to type their value";
        }
    }
    else if (selected.size() == 1 && juce::isPositiveAndBelow (selected.front(), (int) list.size()))
    {
        const auto& n = list[(size_t) selected.front()];
        const auto drum = drumNameOf (n.pitch);
        line1 = (drum.isNotEmpty() ? drum + " (" + pr7s::noteName (n.pitch) + ")" : pr7s::noteName (n.pitch))
              + "    velocity " + juce::String (juce::roundToInt (n.velocity * 127.0f));
        line2 = "at " + pr7s::formatBarsBeats (part->start + n.start, studio.getProject()).replace ("  ", " ")
              + ",  " + describeLength (n.length);
    }
    else if (! selected.empty())
    {
        line1 = juce::String ((int) selected.size()) + " notes selected";
        line2 = "of " + juce::String ((int) list.size());
    }
    else
    {
        line1 = list.empty() ? juce::String ("No notes yet") : juce::String ((int) list.size()) + (list.size() == 1 ? " note" : " notes");
        line2 = tool == Tool::draw ? "Click to draw a note" : tool == Tool::erase ? "Click or drag across notes to erase"
              : tool == Tool::mute ? "Click or box notes to mute them" : "Double-click for a new note";
    }
    g.setColour (ParagonColours::text);
    g.setFont (font (13.0f));
    g.drawText (line1, info.removeFromTop (18.0f), juce::Justification::centredLeft, true);
    g.setColour (ParagonColours::textDim);
    g.setFont (font (11.5f, juce::Font::plain));
    g.drawText (line2, info.removeFromTop (16.0f), juce::Justification::centredLeft, true);
}

juce::Colour KeyEditor::velocityColour (float velocity) const
{
    // Under MID's range: orange; under HIGH's: pink; else red (the family's three).
    const auto v = juce::roundToInt (velocity * 127.0f);
    return v < velocityRanges[1].first ? pr7s::FamilyColours::orange
         : v < velocityRanges[2].first ? pr7s::FamilyColours::pink
                                       : pr7s::FamilyColours::red;
}

void KeyEditor::setChordGuides (bool on)
{
    chordGuidesOn = on;
    chordGuidesKey.setToggleState (on, juce::dontSendNotification);
    if (auto* settings = studio.getSettings())
        settings->setValue ("midiEditorChordGuides", on);
    shownGuideChord = -2;
    repaint();
}

bool KeyEditor::guidesApply() const
{
    if (! chordGuidesOn || drumViewOn)
        return false;
    const auto* track = findShownTrack();
    return track != nullptr && pr7s::isPitchedTrack (*track);
}

int KeyEditor::chordGuideLevel (int writtenPitch, double songBeat) const
{
    const auto* part = getPart();
    if (part == nullptr)
        return 0;
    const auto& track = studio.getProject().chordTrack;
    const auto index = track.indexAt (songBeat);
    if (index < 0 || songBeat >= track.endOf (index, studio.getProject().beatsPerBarAt (track.events[(size_t) index].beat)) - 1.0e-9)
        return 0;   // (before the first chord, or in a gap after one: nothing)
    return chordGuideLevels (index)[(size_t) (((part->heardPitch (writtenPitch) % 12) + 12) % 12)];
}

std::array<int, 12> KeyEditor::chordGuideLevels (int chordIndex) const
{
    std::array<int, 12> levels {};
    const auto& track = studio.getProject().chordTrack;
    if (! juce::isPositiveAndBelow (chordIndex, (int) track.events.size()))
        return levels;
    const auto& chord = track.events[(size_t) chordIndex].chord;
    const auto key = studio.chordTrackKeyAt (track.events[(size_t) chordIndex].beat);
    auto triad = chord;   // (the triad's other two: its 3rd and 5th, or a sus chord's 2nd / 4th and 5th)
    triad.tension = pr7s::Chord::Tension::none;
    const auto triadIntervals = triad.intervals();
    const auto intervals = chord.intervals();
    for (int pc = 0; pc < 12; ++pc)
    {
        auto level = 0;
        if (pc == chord.root % 12)
            level = 4;
        if (level == 0)
            for (const auto i : triadIntervals)
                if ((chord.root + i) % 12 == pc)
                    level = 3;
        if (level == 0)
            for (const auto i : intervals)   // (then what's added: a 7th, 9th, 11th...)
                if ((chord.root + i) % 12 == pc)
                    level = 2;
        if (level == 0 && chord.bass >= 0 && chord.bass % 12 == pc)
            level = 3;
        if (level == 0)
            level = pr7s::isPitchClassInKey (pc, key) ? 1 : 0;
        levels[(size_t) pc] = level;
    }
    return levels;
}

void KeyEditor::paintChordGuides (juce::Graphics& g, juce::Rectangle<float> area)
{
    if (! guidesApply())
        return;
    const auto& project = studio.getProject();
    const auto& track = project.chordTrack;
    if (track.events.empty())
        return;
    const auto* part = getPart();
    const auto from = beatForX (area.getX()), to = beatForX (area.getRight());
    const auto top = pitchForY (area.getY()), bottom = pitchForY (area.getBottom());
    const auto lastLength = project.beatsPerBarAt (track.events.back().beat);
    for (const auto& e : pr7s::withLengths (track, lastLength))
    {
        if (e.beat + e.length <= from || e.beat >= to)
            continue;
        const auto x1 = juce::jmax (area.getX(), xForBeat (e.beat)), x2 = juce::jmin (area.getRight(), xForBeat (e.beat + e.length));
        if (x2 <= x1)
            continue;
        // (0.191.0) The chord's levels worked out once for it, not for every pitch (chordGuideLevel's rule).
        const auto at = e.beat + 1.0e-6;
        const auto index = track.indexAt (at);
        if (index < 0 || at >= track.endOf (index, project.beatsPerBarAt (track.events[(size_t) index].beat)) - 1.0e-9)
            continue;
        const auto levels = chordGuideLevels (index);
        for (int pitch = bottom; pitch <= top; ++pitch)
        {
            const auto level = levels[(size_t) (((part->heardPitch (pitch) % 12) + 12) % 12)];
            if (level == 0)
                continue;
            // (0.125.0, the owner: half as strong, so they're there but not prominent; no mark at the chord's start,
            // which looked exactly like a note) red the best notes (the chord's own: the root a shade stronger),
            // orange the next best (its added notes), pink the borderline passing notes (in the key, not the chord).
            const auto full = level >= 3 ? pr7s::FamilyColours::red : level == 2 ? pr7s::FamilyColours::orange : pr7s::FamilyColours::pink;
            const auto alpha = level == 4 ? 0.3f : level == 3 ? 0.22f : level == 2 ? 0.14f : 0.09f;
            // (0.191.0) Drawn solid, as the see-through colour over the row's own (one write a pixel, not a blend
            // over the row): the same colour. A C's row keeps the see-through one: its octave line is under it.
            const auto colour = full.withAlpha (alpha);
            const auto guide = juce::Rectangle<float> (x1, yForPitch (pitch) + 0.5f, x2 - x1, rowHeight - 1.0f);
            g.setColour (colour);
            if (pitch % 12 == 0)
            {
                g.fillRect (guide);
                continue;
            }
            // (Its whole pixels: over the row's colour alone, so solid; the part pixels round its edges, over the
            // next row's edge or the next chord's, see-through as before: the same pixels within a level.)
            const auto top = std::ceil (guide.getY()), bottomEdge = std::floor (guide.getBottom());
            const auto left = std::ceil (guide.getX()), rightEdge = std::floor (guide.getRight());
            if (bottomEdge <= top || rightEdge <= left)
            {
                g.fillRect (guide);
                continue;
            }
            g.fillRect (guide.withRight (left));
            g.fillRect (guide.withLeft (rightEdge));
            const auto middle = guide.withLeft (left).withRight (rightEdge);
            g.fillRect (middle.withBottom (top));
            g.fillRect (middle.withTop (bottomEdge));
            g.setColour ((isBlackKey (pitch) ? blackRow : whiteRow).overlaidWith (colour));
            g.fillRect (middle.withTop (top).withBottom (bottomEdge));
        }
    }
}

void KeyEditor::paintKeys (juce::Graphics& g)
{
    // A piano on its side: white keys full width, black keys shorter, C's named.
    const auto area = keysArea();
    auto& keyboard = studio.getEngine().getKeyboardState();
    g.setColour (juce::Colour (0xffe9e4e7));
    g.fillRect (area);
    // (0.191.0) The chord at the playhead and its levels looked up once for the keys, not for every key.
    std::array<int, 12> guideLevels {};
    const auto* guidePart = guidesApply() ? getPart() : nullptr;
    if (guidePart != nullptr)
    {
        const auto& chords = studio.getProject().chordTrack;
        const auto index = chords.indexAt (shownBeat);
        if (index >= 0 && shownBeat < chords.endOf (index, studio.getProject().beatsPerBarAt (chords.events[(size_t) index].beat)) - 1.0e-9)
            guideLevels = chordGuideLevels (index);
        else
            guidePart = nullptr;
    }
    for (int pitch = pitchForY (area.getBottom()); pitch <= pitchForY (area.getY()); ++pitch)
    {
        const auto row = juce::Rectangle<float> (area.getX(), yForPitch (pitch), area.getWidth(), rowHeight);
        const auto lit = keyboard.isNoteOnForChannels (0xffff, pitch);
        // (0.121.0) CHORD GUIDES: the chord at the playhead's notes on the keys (a stripe at the keys' right end).
        const auto guide = guidePart != nullptr ? guideLevels[(size_t) (((guidePart->heardPitch (pitch) % 12) + 12) % 12)] : 0;
        const auto guideStripe = [&] (juce::Rectangle<float> key)
        {
            if (guide < 2 || lit)
                return;
            g.setColour (guide >= 3 ? pr7s::FamilyColours::red : pr7s::FamilyColours::orange);   // (0.125.0: as the guides)
            g.fillRect (key.withLeft (key.getRight() - juce::jmin (14.0f, key.getWidth() * 0.35f)).reduced (0.0f, 1.0f));
        };
        if (isBlackKey (pitch))
        {
            const auto key = row.withWidth (area.getWidth() * 0.6f).reduced (0.0f, 0.5f);
            ParagonColours::setFill (g, lit ? ParagonColours::accent : juce::Colour (0xff1a1519), key);
            g.fillRect (key);
            guideStripe (key);
            continue;
        }
        guideStripe (row.withTrimmedRight (1.0f));
        if (lit)
        {
            ParagonColours::setFill (g, ParagonColours::accent, row.reduced (0.0f, 0.5f));
            g.fillRect (row.reduced (0.0f, 0.5f));
        }
        const auto inOctave = pitch % 12;
        if (inOctave == 0 || inOctave == 5)   // the gap under C and F, between white keys with no black key between
        {
            g.setColour (juce::Colour (0xffa59ea2));
            g.fillRect (row.withY (row.getBottom() - 1.0f).withHeight (1.0f));
        }
        if (inOctave == 0)
        {
            g.setColour (ParagonColours::ink);
            g.setFont (font (9.0f));
            g.drawText (pr7s::noteName (pitch), row.withTrimmedRight (4.0f), juce::Justification::centredRight, false);
        }
    }
    g.setColour (juce::Colours::black.withAlpha (0.6f));
    g.fillRect (area.withX (area.getRight() - 1.0f).withWidth (1.0f));
}

void KeyEditor::paintNotes (juce::Graphics& g)
{
    // (0.83.1) Only what's being redrawn: while playing, the playhead's two thin strips 60 times a second
    // (every row, grid line and note in view was drawn for each, for JUCE to clip away).
    const auto full = notesPaintArea();
    const auto area = full.getIntersection (g.getClipBounds().toFloat());
    if (area.isEmpty())
        return;
    const auto& project = studio.getProject();

    // The rows: darker for the black keys, a line at every C (drums: a row each, every other darker).
    if (drumViewOn)
        for (int row = rowForY (area.getY()); row <= rowForY (area.getBottom()) && row < numRows(); ++row)
        {
            const auto y = notesTop() + (float) row * rowHeight - scrollY;
            g.setColour (row % 2 == 0 ? whiteRow : blackRow);
            g.fillRect (juce::Rectangle<float> (area.getX(), y, area.getWidth(), rowHeight));
            g.setColour (octaveLine.withAlpha (0.5f));
            g.fillRect (juce::Rectangle<float> (area.getX(), y + rowHeight - 1.0f, area.getWidth(), 1.0f));
        }
    else
    for (int pitch = pitchForY (area.getBottom()); pitch <= pitchForY (area.getY()); ++pitch)
    {
        const auto row = juce::Rectangle<float> (area.getX(), yForPitch (pitch), area.getWidth(), rowHeight);
        g.setColour (isBlackKey (pitch) ? blackRow : whiteRow);
        g.fillRect (row);
        if (pitch % 12 == 0)
        {
            g.setColour (octaveLine);
            g.fillRect (row.withY (row.getBottom() - 1.0f).withHeight (1.0f));
        }
    }

    paintChordGuides (g, area);   // (0.121.0: behind the grid and the notes)

    // Bars, beats and the grid's steps (each when there's room to see it).
    const auto& signatures = studio.getSignatureMap();   // (0.191.0: kept)
    const auto last = beatForX (area.getRight());
    if (grid * pixelsPerBeat >= 6.0)
        for (auto beat = std::floor (juce::jmax (firstBeat, beatForX (area.getX()) - grid) / grid) * grid; beat <= last; beat += grid)
        {
            g.setColour (gridStep);
            g.fillRect (juce::Rectangle<float> (xForBeat (beat), area.getY(), 1.0f, area.getHeight()));
        }
    // Bars and beats by the signature in force (0.45.0).
    // (0.300.0) Zoomed far out, every 2nd, 4th... bar line only, so they don't crowd into one colour.
    int barEvery = 1;
    while (signatures.barLengthAt (firstBeat) * barEvery * pixelsPerBeat < 6.0 && barEvery < 4096)
        barEvery *= 2;
    for (auto barIndex = signatures.barAt (juce::jmax (firstBeat, beatForX (area.getX()) - 1.0)); signatures.beatOfBar (barIndex) <= last; ++barIndex)
    {
        if (barIndex % barEvery != 0)
            continue;
        const auto& signature = signatures.segmentOfBar (barIndex).event;
        const auto start = signatures.beatOfBar (barIndex);
        const auto beats = signature.unit() * pixelsPerBeat >= 10.0 ? signature.numerator : 1;
        for (int b = 0; b < beats; ++b)
        {
            g.setColour (b == 0 ? gridBar : gridBeat);
            g.fillRect (juce::Rectangle<float> (xForBeat (start + b * signature.unit()), area.getY(), 1.0f, area.getHeight()));
        }
    }

    const auto* track = findShownTrack();
    const auto* part = getPart();
    if (part == nullptr || track == nullptr)
        return;
    // (0.191.0) A note's bounds as KeyEditor::getNoteBounds has them, with the part looked up once for the
    // paint (that looked for it through the whole song for every note); x tested before y is worked out.
    const auto partStart = part->start;
    const auto diamonds = drumViewOn && ! showDrumLengths;
    const auto boundsIfAcross = [&] (const pr7s::Note& note, float reach) -> std::optional<juce::Rectangle<float>>
    {
        const auto x = xForBeat (partStart + note.start);
        const auto left = diamonds ? x - rowHeight * 0.5f : x;
        const auto width = diamonds ? rowHeight - 1.0f : juce::jmax (3.0f, (float) (note.length * pixelsPerBeat));
        if (left + width + reach < area.getX() || left - reach > area.getRight())
            return std::nullopt;
        return juce::Rectangle<float> (left, yForPitch (note.pitch) + 1.0f, width, rowHeight - 1.0f);
    };
    const auto* drumMap = diamonds ? studio.getDrumMapOf (track->id) : nullptr;

    // Outside the part: shaded (notes there aren't heard).
    const auto partLeft = xForBeat (part->start), partRight = xForBeat (part->end());
    g.setColour (juce::Colours::black.withAlpha (0.5f));
    g.fillRect (juce::Rectangle<float> (area.getX(), area.getY(), juce::jmax (0.0f, partLeft - area.getX()), area.getHeight()));
    g.fillRect (juce::Rectangle<float> (partRight, area.getY(), juce::jmax (0.0f, area.getRight() - partRight), area.getHeight()));
    g.setColour (track->colour.withAlpha (0.7f));
    g.fillRect (juce::Rectangle<float> (partLeft, area.getY(), 1.5f, area.getHeight()));
    g.fillRect (juce::Rectangle<float> (partRight - 1.5f, area.getY(), 1.5f, area.getHeight()));

    // The notes: coloured by how hard they're played (0.9.12, the owner's
    // rule): the LOW range and under orange, MID pink, HIGH red (the ranges
    // of the random velocity keys); selected ones brighter and outlined.
    const auto& list = notes();
    const auto guidesShown = guidesApply() && ! project.chordTrack.events.empty();
    for (int i = 0; i < (int) list.size(); ++i)
    {
        const auto& note = list[(size_t) i];
        const auto across = boundsIfAcross (note, glowReach);
        if (! across)
            continue;
        const auto bounds = *across;
        // (0.166.0: with the glow's reach: a note just outside what's redrawn still lights its edge)
        if (const auto lit = bounds.expanded (glowReach);
            lit.getRight() < area.getX() || lit.getX() > area.getRight() || lit.getBottom() < area.getY() || lit.getY() > area.getBottom())
            continue;
        const auto isSelected = std::binary_search (selected.begin(), selected.end(), i);
        const auto fill = velocityColour (note.velocity);
        if (drumViewOn && ! showDrumLengths)
        {
            // (0.26.0) A drum hit: a diamond (muted sounds' hits hollow).
            const auto* map = drumMap;
            const auto muted = map != nullptr && map->sounds[(size_t) juce::jlimit (0, 127, note.pitch)].mute;
            juce::Path diamond;
            const auto c = bounds.getCentre();
            const auto r = bounds.getWidth() * 0.5f;
            diamond.addQuadrilateral (c.x, c.y - r, c.x + r, c.y, c.x, c.y + r, c.x - r, c.y);
            g.setColour ((isSelected ? fill.brighter (0.35f) : fill).withAlpha (muted || note.muted ? 0.25f : 1.0f));
            g.fillPath (diamond);
            g.setColour (isSelected ? juce::Colours::white : juce::Colours::black.withAlpha (0.55f));
            g.strokePath (diamond, juce::PathStrokeType (isSelected ? 1.5f : 1.0f));
            continue;
        }
        // (0.166.0, the owner: "make the notes glow a bit like we do with automation") A brighter body and a
        // hot line along its top. (0.167.0, the owner: the soft halos round every note made the editor lag:
        // three see-through rounded shapes a note, drawn every redraw. Gone; the body and line cost nothing.
        // 0.125.0's pearl glow with CHORD GUIDES on stays as it was before 0.166.0.)
        if (guidesShown && ! note.muted)
        {
            g.setColour (juce::Colour (0xfff4eeea).withAlpha (0.12f));
            g.fillRoundedRectangle (bounds.expanded (3.0f), 4.0f);
            g.setColour (juce::Colour (0xfff4eeea).withAlpha (0.28f));
            g.fillRoundedRectangle (bounds.expanded (1.5f), 3.0f);
        }
        // (0.77.1) A muted note: faded, with a pearl outline (still there, not played).
        g.setColour ((isSelected ? fill.brighter (0.35f) : fill.brighter (note.muted ? 0.0f : 0.12f)).withAlpha (note.muted ? 0.22f : 1.0f));
        g.fillRoundedRectangle (bounds, 2.0f);
        if (! note.muted && bounds.getHeight() >= 5.0f)
        {
            // The hot core along its top, nearer white (the automation line's pale core).
            g.setColour (fill.interpolatedWith (juce::Colour (0xfff4eeea), 0.6f).withAlpha (0.55f));
            g.fillRect (bounds.reduced (2.0f, 0.0f).withY (bounds.getY() + 1.0f).withHeight (1.0f));
        }
        g.setColour (isSelected ? juce::Colours::white : note.muted ? juce::Colour (0xfff4eeea).withAlpha (0.6f) : juce::Colours::black.withAlpha (0.55f));
        g.drawRoundedRectangle (bounds.reduced (0.5f), 2.0f, isSelected ? 1.5f : 1.0f);
        if (bounds.getWidth() > 30.0f)
        {
            g.setColour (juce::Colours::black.withAlpha (0.75f));
            g.setFont (font (9.0f));
            const auto drum = drumNameOf (note.pitch);   // (0.26.0: the drum it plays, with a map)
            g.drawText (drum.isNotEmpty() && bounds.getWidth() > 60.0f ? drum : pr7s::noteName (note.pitch), bounds.withTrimmedLeft (4.0f),
                        juce::Justification::centredLeft, false);
        }
    }

    // (0.84.0) KEY CHECK open: a pearl ring round every note outside the key, by the chord track's rule
    // (the notes' own colours are their velocities, so the mark can't be a colour). Drums aren't pitches.
    if (keyMarks != nullptr && ! drumViewOn && pr7s::isPitchedTrack (*track))
    {
        const auto keyAt = keyMarks();
        const juce::Colour pearl (0xfff4eeea);
        for (int i = 0; i < (int) list.size(); ++i)
        {
            const auto& note = list[(size_t) i];
            if (note.muted || part->muted)
                continue;
            const auto across = boundsIfAcross (note, 0.0f);
            if (! across)
                continue;
            const auto bounds = *across;
            if (bounds.getRight() < area.getX() || bounds.getX() > area.getRight() || bounds.getBottom() < area.getY() || bounds.getY() > area.getBottom())
                continue;
            if (pr7s::isPitchClassInKey (part->heardPitch (note.pitch) % 12, keyAt (part->start + note.start)))
                continue;
            g.setColour (pearl.withAlpha (0.95f));
            g.drawRoundedRectangle (bounds.expanded (2.0f), 3.0f, 2.0f);
        }
    }

    // (0.36.0) Following the chord track: the notes stay as played; where each one sounds is
    // drawn as a pearl outline on its row (a note dropped as a double: crossed through).
    if (track->follow != pr7s::FollowMode::off && ! drumViewOn && ! project.chordTrack.events.empty())
    {
        // (0.83.1) Worked out again only when the notes or the song changed (it ran on every redraw).
        if (followCache.version != studio.getContentVersion() || followCache.partId != partId || followCache.notes != list)
        {
            followCache.heard = pr7s::followNotes (list, part->start, track->follow, track->followReference, project.chordTrack,
                                                   project.chordTrack.shiftTicks, project.chordPads.key(),
                                                   track->followVoicing ? &*track->followVoicing : nullptr, track->followVoice);
            followCache.version = studio.getContentVersion();   // (0.190.0: a selection changes nothing it reads)
            followCache.partId = partId;
            followCache.notes = list;
        }
        const auto& heard = followCache.heard;
        const juce::Colour pearl (0xfff4eeea);
        for (int i = 0; i < (int) list.size(); ++i)
        {
            const auto across = boundsIfAcross (list[(size_t) i], 0.0f);
            if (! across)
                continue;
            const auto bounds = *across;
            if (heard[(size_t) i].dropped)
            {
                g.setColour (pearl.withAlpha (0.8f));
                g.drawLine (bounds.getX(), bounds.getCentreY(), bounds.getRight(), bounds.getCentreY(), 1.5f);
                continue;
            }
            if (heard[(size_t) i].pitch == list[(size_t) i].pitch)
                continue;
            const auto at = bounds.withY (yForPitch (heard[(size_t) i].pitch) + 1.0f);
            if (at.getBottom() < area.getY() || at.getY() > area.getBottom())
                continue;
            g.setColour (pearl.withAlpha (0.14f));
            g.fillRoundedRectangle (at, 2.0f);
            g.setColour (pearl.withAlpha (0.9f));
            g.drawRoundedRectangle (at.reduced (0.75f), 2.0f, 1.5f);
            g.setColour (pearl.withAlpha (0.35f));
            g.fillRect (juce::Rectangle<float> (bounds.getX() + 1.0f, juce::jmin (bounds.getCentreY(), at.getCentreY()),
                                                1.0f, std::abs (at.getCentreY() - bounds.getCentreY())));
        }
        if (! paintingCache)
            paintFollowStamp (g);   // (0.166.0: pinned to the corner, not in the scrolling picture)
    }

    if ((gesture == Gesture::band || gesture == Gesture::muteBand) && ! band.isEmpty())
    {
        ParagonColours::setFill (g, ParagonColours::accent.withAlpha (0.12f), band);
        g.fillRect (band);
        ParagonColours::setFill (g, ParagonColours::accent.withAlpha (0.8f), band);
        g.drawRect (band, 1.0f);
    }
}

void KeyEditor::paintVelocities (juce::Graphics& g)
{
    const auto area = getVelocityArea();
    g.setColour (juce::Colour (0xff0b090c));
    g.fillRect (area);
    const auto label = juce::Rectangle<float> ((float) sideWidth, area.getY(), (float) listWidth(), area.getHeight());
    g.setColour (juce::Colour (0xff100c11));
    g.fillRect (label);
    g.setFont (font (8.5f, juce::Font::plain));
    const auto inner = area.reduced (0.0f, 6.0f);
    for (const auto level : { 127, 64 })
    {
        const auto y = inner.getBottom() - inner.getHeight() * (float) level / 127.0f;
        g.setColour (ParagonColours::panelEdge.withAlpha (0.7f));
        g.fillRect (juce::Rectangle<float> (area.getX(), y, area.getWidth(), 1.0f));
        g.setColour (ParagonColours::textDim);
        g.drawText (juce::String (level), juce::Rectangle<float> (label.getX(), y - 6.0f, label.getWidth() - 6.0f, 12.0f),
                    juce::Justification::centredRight, false);
    }

    const auto* part = getPart();
    if (part == nullptr)
        return;
    juce::Graphics::ScopedSaveState state (g);
    g.reduceClipRegion (area.getSmallestIntegerContainer());
    const auto& list = notes();
    // (0.229.0) Only the notes in the redrawn strip (a cap is at most 10 px wide, a lit one's glow
    // reaches a few px further): a playhead strip drew every note in view twice.
    const auto clip = g.getClipBounds().toFloat();
    const auto fromX = juce::jmax (area.getX() - 20.0f, clip.getX() - 20.0f), toX = juce::jmin (area.getRight(), clip.getRight() + 8.0f);
    // (0.344.0, the owner) Each velocity drawn as the mixer's faders are: a thin stem lit in the family
    // gradient up the lane (orange at the foot, pink at the top) and a small black cap with its neon light
    // at the value. A selected one's stem is fully lit with the fader's soft edge and its cap's light on;
    // the others' stems are dimmer and their caps' light off. Selected ones are drawn last.
    const auto travel = ParagonLookAndFeel::familyGradient ({ 0.0f, inner.getY() }, { 0.0f, inner.getBottom() });
    // (0.345.0, the owner) Notes starting together (a chord, a strum, kick and hats) share one stem: the
    // loudest one's cap on it, a thin tick for each of the others at its value. A group is every note
    // starting within `velocityGroupBeats` of its first one (strums, flams). Caps shrink when the next stem is closer
    // than a cap's width (zoomed out), down to the stem's width.
    auto groups = velocityGroups (list, part->start, fromX - 12.0f, toX + 12.0f);
    const auto valueYOf = [&] (int i) { return inner.getBottom() - inner.getHeight() * list[(size_t) i].velocity; };
    const auto drawGroup = [&] (size_t gi)
    {
        const auto& group = groups[gi];
        auto loudest = group.members.front();
        for (const auto i : group.members)
            if (list[(size_t) i].velocity > list[(size_t) loudest].velocity)
                loudest = i;
        auto capWidth = velocityBarWidth (list[(size_t) loudest].length);
        const auto gapBefore = gi > 0 ? group.x - groups[gi - 1].x : 1.0e6f;
        const auto gapAfter = gi + 1 < groups.size() ? groups[gi + 1].x - group.x : 1.0e6f;
        // Crowded (zoomed out): the cap and the stem narrow so a clear 1.5 px stays between neighbours.
        const auto gap = juce::jmin (gapBefore, gapAfter);
        const auto room = gap - 1.5f;
        // Very tight (zoomed far out): a 1 px stem on a whole pixel and a cap no wider than leaves a clear
        // pixel each side; anything off the pixel grid blurs into the gap.
        const auto tight = gap < 6.0f;
        capWidth = tight ? juce::jmax (1.0f, std::floor (gap) - 2.0f) : juce::jmax (2.0f, juce::jmin (capWidth, room));
        const auto stemHalf = tight ? 0.5f : juce::jmin (1.5f, room * 0.5f);
        const auto centreX = tight ? std::floor (group.x) + 0.5f : group.x;
        const auto stem = juce::Rectangle<float>::leftTopRightBottom (centreX - stemHalf, valueYOf (loudest), centreX + stemHalf, inner.getBottom());
        g.setGradientFill (travel);
        if (group.anySelected)
        {
            g.setOpacity (0.3f);
            if (! tight)
                g.fillRect (stem.expanded (juce::jmin (2.5f, juce::jmax (0.0f, room * 0.5f - stemHalf)), 0.0f));
            g.setOpacity (1.0f);
        }
        else
        {
            g.setOpacity (0.55f);
        }
        g.fillRect (stem);
        g.setOpacity (1.0f);
        // The others' ticks: across the stem at their values, pearl, or the accent when selected.
        for (const auto i : group.members)
            if (i != loudest)
            {
                const auto isSelected = std::binary_search (selected.begin(), selected.end(), i);
                const auto tick = tight ? juce::Rectangle<float> (std::floor (centreX - capWidth * 0.5f + 0.5f), std::floor (valueYOf (i)), capWidth, 1.0f)
                                        : juce::Rectangle<float> (juce::jmax (5.0f, capWidth - 2.0f), 2.0f).withCentre ({ centreX, valueYOf (i) });
                if (isSelected)
                    ParagonColours::setFill (g, ParagonColours::accent, tick);
                else
                    g.setColour (ParagonColours::pearlWhite.withAlpha (0.55f));
                g.fillRect (tick);
            }
        const auto loudSelected = std::binary_search (selected.begin(), selected.end(), loudest);
        const auto cap = tight ? juce::Rectangle<float> (std::floor (centreX - capWidth * 0.5f + 0.5f), std::floor (valueYOf (loudest)) - 2.0f, capWidth, 4.0f)
                               : juce::Rectangle<float> (capWidth, capWidth < 6.0f ? 5.0f : 7.0f).withCentre ({ centreX, valueYOf (loudest) });
        if (tight)
        {
            // Just the cap's light: lit when selected, else a pearl dot.
            if (loudSelected)
                ParagonColours::setFill (g, ParagonColours::accent, cap);
            else
                g.setColour (ParagonColours::pearlWhite.withAlpha (0.7f));
            g.fillRect (cap);
            return;
        }
        g.setColour (juce::Colour (0xff0d0a0e));
        g.fillRoundedRectangle (cap, 1.5f);
        g.setColour (loudSelected ? ParagonColours::panelEdge.brighter (0.6f) : ParagonColours::panelEdge.brighter (0.2f));
        g.drawRoundedRectangle (cap, 1.5f, 0.8f);
        if (capWidth >= 6.0f)
            ParagonLookAndFeel::drawNeonBar (g, cap.withSizeKeepingCentre (juce::jmax (2.0f, capWidth - 4.0f), 2.0f), loudSelected);
        else
        {
            // A cap too narrow for the neon light: a thin line in its place.
            const auto light = cap.withSizeKeepingCentre (juce::jmax (1.0f, capWidth - 2.0f), 1.0f);
            if (loudSelected)
                ParagonColours::setFill (g, ParagonColours::accent, light);
            else
                g.setColour (ParagonColours::pearlWhite.withAlpha (0.45f));
            g.fillRect (light);
        }
    };
    // Groups with nothing selected first, then the ones holding a selected note (drawn over them).
    for (auto& group : groups)
        group.anySelected = std::any_of (group.members.begin(), group.members.end(),
                                         [&] (int i) { return std::binary_search (selected.begin(), selected.end(), i); });
    for (size_t gi = 0; gi < groups.size(); ++gi)
        if (! groups[gi].anySelected)
            drawGroup (gi);
    for (size_t gi = 0; gi < groups.size(); ++gi)
        if (groups[gi].anySelected)
            drawGroup (gi);
    // The handles' box round the selected notes' bars (two or more).
    if (const auto box = getVelocityBox(); ! box.isEmpty())
    {
        ParagonColours::setFill (g, ParagonColours::accent.withAlpha (0.08f), box);
        g.fillRect (box);
        ParagonColours::setFill (g, ParagonColours::accent.withAlpha (0.8f), box);
        g.drawRect (box, 1.0f);
        const auto square = [&] (juce::Point<float> c)
        {
            // (0.340.0, the owner) Round handles.
            const auto r = juce::Rectangle<float> (8.0f, 8.0f).withCentre (c);
            g.setColour (juce::Colour (0xff0b090c));
            g.fillEllipse (r);
            ParagonColours::setFill (g, ParagonColours::accent, r);
            g.drawEllipse (r, 1.2f);
        };
        square (box.getTopLeft());
        square ({ box.getCentreX(), box.getY() });
        square (box.getTopRight());
        square ({ box.getRight(), box.getCentreY() });
    }
    if (shownVelocity >= 0.0f)
    {
        g.setColour (ParagonColours::text);
        g.setFont (font (11.0f));
        g.drawText (juce::String (juce::roundToInt (shownVelocity * 127.0f)),
                    juce::Rectangle<float> (lastVelocityX + 8.0f, area.getY() + 4.0f, 40.0f, 14.0f), juce::Justification::centredLeft, false);
    }
}

void KeyEditor::paintRuler (juce::Graphics& g)
{
    const auto& project = studio.getProject();
    const auto ruler = juce::Rectangle<float> ((float) sideWidth, (float) infoHeight, (float) (getWidth() - sideWidth), (float) rulerHeight);
    // (0.175.0) Only what the redraw reaches: the playhead's strips start at the top and came here
    // 60 times a second, laying out the whole info line and every bar across the width.
    const auto clip = g.getClipBounds();
    if (clip.getY() < infoHeight)
        paintInfoLine (g);   // (the info line over the ruler: 0.38.0)
    if (clip.getBottom() <= infoHeight)
        return;
    g.setColour (juce::Colour (0xff151116));
    g.fillRect (ruler);
    g.setColour (ParagonColours::panelEdge);
    g.fillRect (ruler.withY (ruler.getBottom() - 1.0f).withHeight (1.0f));

    juce::Graphics::ScopedSaveState state (g);
    g.reduceClipRegion (rulerArea().getSmallestIntegerContainer());
    const auto& signatures = studio.getSignatureMap();
    const auto last = beatForX ((float) juce::jmin (getWidth(), clip.getRight() + 50));
    const auto first = juce::jmax (firstBeat, beatForX ((float) clip.getX() - 50.0f));   // (a bar's number reaches 44 px right of it)
    for (auto b = signatures.barAt (first); signatures.beatOfBar (b) <= last; ++b)
    {
        const auto& signature = signatures.segmentOfBar (b).event;
        if (signature.unit() * pixelsPerBeat < 10.0)
            continue;
        for (int k = 1; k < signature.numerator; ++k)
        {
            g.setColour (ParagonColours::panelEdge);
            g.fillRect (juce::Rectangle<float> (xForBeat (signatures.beatOfBar (b) + k * signature.unit()), ruler.getBottom() - 6.0f, 1.0f, 6.0f));
        }
    }
    auto every = 1;
    while (signatures.barLengthAt (firstBeat) * every * pixelsPerBeat < 36.0 && every < 4096)
        every *= 2;
    g.setFont (font (11.0f));
    for (auto b = signatures.barAt (first); signatures.beatOfBar (b) <= last; ++b)
    {
        if (b % every != 0 && signatures.segmentOfBar (b).event.bar != b)
            continue;
        const auto x = xForBeat (signatures.beatOfBar (b));
        g.setColour (ParagonColours::textDim);
        g.fillRect (juce::Rectangle<float> (x, ruler.getY() + 8.0f, 1.0f, ruler.getHeight() - 8.0f));
        g.setColour (ParagonColours::text);
        g.drawText (juce::String (b + 1), juce::Rectangle<float> (x + 4.0f, ruler.getY() + 6.0f, 40.0f, 16.0f), juce::Justification::centredLeft, false);
    }

    // (0.81.0, the owner asked) The cycle strip along the top, as the arrangement's: the family's
    // gradient with a glow while CYCLE is on, grey while off, a flag at each locator.
    const auto x1 = xForBeat (project.loopStart), x2 = xForBeat (project.loopEnd);
    const auto top = ruler.getY();
    const auto strip = juce::Rectangle<float> (x1, top + 2.0f, x2 - x1, (float) cycleStripHeight - 4.0f);
    if (project.loopOn)
    {
        auto glow = Finish::neonGradient (x1, x2);
        glow.multiplyOpacity (0.3f);
        g.setGradientFill (glow);
        g.fillRoundedRectangle (strip.expanded (2.0f), 3.0f);
        g.setGradientFill (Finish::neonGradient (x1, x2));
    }
    else
        g.setColour (ParagonColours::textDim.withAlpha (0.45f));
    g.fillRoundedRectangle (strip, 2.0f);
    g.setColour (ParagonColours::metalLight);
    for (const auto [x, inward] : { std::pair<float, float> { x1, 1.0f }, std::pair<float, float> { x2, -1.0f } })
    {
        g.fillRect (juce::Rectangle<float> (x - 1.0f, top + 1.0f, 2.0f, (float) cycleStripHeight - 1.0f));
        juce::Path flag;
        flag.addTriangle (x, top + 1.0f, x + inward * 6.0f, top + 4.5f, x, top + 8.0f);
        g.fillPath (flag);
    }
}

//==============================================================================
// The info line (0.38.0, the owner asked: as the automation's in 0.37.0)
std::optional<int> KeyEditor::parseNoteName (const juce::String& typed)
{
    auto text = typed.trim().toUpperCase().replace ("\u266F", "#").replace ("\u266D", "B").removeCharacters (" ");
    if (text.isEmpty())
        return std::nullopt;
    if (text.containsOnly ("0123456789"))
        return juce::isPositiveAndNotGreaterThan (text.getIntValue(), 127) ? std::optional<int> (text.getIntValue()) : std::nullopt;
    static const int naturals[] = { 9, 11, 0, 2, 4, 5, 7 };   // A B C D E F G
    const auto letter = text[0];
    if (letter < 'A' || letter > 'G')
        return std::nullopt;
    auto pc = naturals[letter - 'A'];
    auto rest = text.substring (1);
    while (rest.startsWith ("#") || rest.startsWith ("B"))
    {
        pc += rest.startsWith ("#") ? 1 : -1;   // (a "b" after the letter is a flat)
        rest = rest.substring (1);
    }
    if (rest.isEmpty() || ! rest.containsOnly ("-0123456789") || ! rest.containsAnyOf ("0123456789") || rest.lastIndexOfChar ('-') > 0)
        return std::nullopt;
    const auto pitch = (rest.getIntValue() + 2) * 12 + pc;   // (middle C = C3 = 60)
    return juce::isPositiveAndNotGreaterThan (pitch, 127) ? std::optional<int> (pitch) : std::nullopt;
}

juce::String KeyEditor::lengthText (double beats, const pr7s::Project& project)
{
    const auto bar = project.beatsPerBar(), unit = 4.0 / project.denominator;
    auto ticks = juce::roundToInt (juce::jmax (0.0, beats) * 480.0);
    const auto barTicks = juce::roundToInt (bar * 480.0), unitTicks = juce::roundToInt (unit * 480.0);
    const auto bars = ticks / barTicks;
    ticks -= bars * barTicks;
    const auto units = ticks / unitTicks;
    ticks -= units * unitTicks;
    const auto sixteenths = ticks / 120;
    ticks -= sixteenths * 120;
    return juce::String (bars) + "." + juce::String (units) + "." + juce::String (sixteenths) + "." + juce::String (ticks);
}

std::optional<double> KeyEditor::parseLength (const juce::String& typed, const pr7s::Project& project)
{
    const auto parts = juce::StringArray::fromTokens (typed.trim(), ". :", "");
    if (parts.isEmpty() || parts.size() > 4)
        return std::nullopt;
    for (const auto& p : parts)
        if (p.isEmpty() || ! p.containsOnly ("0123456789"))
            return std::nullopt;
    // From the right: ticks are the fourth; a lone number is bars ("1" = a bar), as positions are read.
    const double scale[] = { project.beatsPerBar(), 4.0 / project.denominator, 0.25, 1.0 / 480.0 };
    auto beats = 0.0;
    for (int i = 0; i < parts.size(); ++i)
        beats += parts[i].getDoubleValue() * scale[i];
    return beats > 0.0 ? std::optional<double> (beats) : std::nullopt;
}

int KeyEditor::firstSelectedNote() const
{
    const auto& list = notes();
    auto first = -1;
    for (const auto i : selected)
        if (juce::isPositiveAndBelow (i, (int) list.size()))
            if (first < 0 || list[(size_t) i].start < list[(size_t) first].start - 1.0e-9
                || (std::abs (list[(size_t) i].start - list[(size_t) first].start) < 1.0e-9 && list[(size_t) i].pitch < list[(size_t) first].pitch))
                first = i;
    return first;
}

juce::String KeyEditor::getInfoField (const juce::String& name) const
{
    const auto* part = getPart();
    const auto first = firstSelectedNote();
    if (part == nullptr || first < 0)
        return {};
    const auto& n = notes()[(size_t) first];
    const auto& project = studio.getProject();
    if (name == "START")    return pr7s::formatBarsBeats (part->start + n.start, project).replace ("  ", " ").replace (" ", "");
    if (name == "END")      return pr7s::formatBarsBeats (part->start + n.start + n.length, project).replace ("  ", " ").replace (" ", "");
    if (name == "LENGTH")   return lengthText (n.length, project);
    if (name == "PITCH")    return pr7s::noteName (n.pitch);
    if (name == "VELOCITY") return juce::String (juce::roundToInt (n.velocity * 127.0f));
    if (name == "CHORD")
    {
        // (0.42.0) The chord the selected notes make together, named in the key there.
        std::vector<int> pitches;
        for (const auto i : selected)
            if (juce::isPositiveAndBelow (i, (int) notes().size()))
                pitches.push_back (notes()[(size_t) i].pitch);
        if (const auto chord = pr7s::chordOfNotes (pitches))
            return chord->name (studio.chordTrackKeyAt (part->start + n.start));
        return {};
    }
    return {};
}

std::vector<std::pair<juce::String, juce::Rectangle<float>>> KeyEditor::infoAreas() const
{
    // Each field as wide as its label and value (the editor is drawn at up to 200%: fixed widths ran off).
    std::vector<std::pair<juce::String, juce::Rectangle<float>>> areas;
    const juce::Font labelFont (font (10.5f, juce::Font::plain)), valueFont (font (13.0f));
    auto x = (float) sideWidth + 8.0f;
    for (const auto* name : { "START", "END", "LENGTH", "PITCH", "VELOCITY", "CHORD" })
    {
        const auto value = getInfoField (name);
        if (juce::String (name) == "CHORD" && value.isEmpty())
            continue;   // (only when the selection makes one)
        const auto width = juce::GlyphArrangement::getStringWidth (labelFont, name) + 6.0f
                         + juce::jmax (36.0f, juce::GlyphArrangement::getStringWidth (valueFont, value.isEmpty() ? "0.0.0.0" : value)) + 22.0f;
        areas.push_back ({ name, { x, 0.0f, width, (float) infoHeight } });
        x += width;
    }
    return areas;
}

void KeyEditor::paintInfoLine (juce::Graphics& g)
{
    const auto strip = juce::Rectangle<float> ((float) sideWidth, 0.0f, (float) (getWidth() - sideWidth), (float) infoHeight);
    g.setColour (juce::Colour (0xff0d0a0e));
    g.fillRect (strip);
    g.setColour (ParagonColours::panelEdge);
    g.fillRect (strip.withY (strip.getBottom() - 1.0f).withHeight (1.0f));
    const auto count = (int) selected.size();
    if (getInfoField ("PITCH").isEmpty())
    {
        g.setColour (ParagonColours::textDim);
        g.setFont (font (11.5f, juce::Font::plain));
        g.drawText ("INFO LINE: SELECT NOTES TO SEE AND CHANGE THEM HERE (DOUBLE-CLICK A VALUE TO TYPE)", strip.reduced (8.0f, 0.0f),
                    juce::Justification::centredLeft, true);
        return;
    }
    const auto valueColour = count > 1 ? ParagonColours::pearlWhite : ParagonColours::accent;   // (0.189.0: several in white, not pink)
    auto right = strip.getX();
    for (const auto& [name, area] : infoAreas())
    {
        auto a = area;
        g.setColour (ParagonColours::textDim);
        g.setFont (font (10.5f, juce::Font::plain));
        const auto labelWidth = juce::GlyphArrangement::getStringWidth (g.getCurrentFont(), name) + 6.0f;
        g.drawText (name, a.removeFromLeft (labelWidth), juce::Justification::centredLeft, false);
        if (name != infoEditing || infoEditor == nullptr)
        {
            g.setFont (name == "CHORD" ? ChordUi::chordFont (13.0f) : font (13.0f));   // (chord names in Inter: "Dm", not "DM")
            ParagonColours::setTextFill (g, valueColour, getInfoField (name), a.reduced (2.0f, 0.0f), juce::Justification::centredLeft);
            g.drawText (getInfoField (name), a.reduced (2.0f, 0.0f), juce::Justification::centredLeft, false);
        }
        g.setColour (ParagonColours::panelEdge);
        g.fillRect (area.getRight() - 6.0f, 6.0f, 1.0f, (float) infoHeight - 12.0f);
        right = area.getRight();
    }
    if (count > 1)
    {
        g.setColour (ParagonColours::pearlWhite);   // (0.189.0, the owner: white, not pink)
        g.setFont (font (11.5f));
        g.drawText (juce::String (count) + " NOTES: CHANGES MOVE THEM ALL BY THE SAME AMOUNT (CTRL+ENTER: ALL TO THE VALUE)",
                    juce::Rectangle<float> (right + 6.0f, 0.0f, juce::jmax (0.0f, strip.getRight() - right - 12.0f), (float) infoHeight),
                    juce::Justification::centredLeft, true);
    }
}

void KeyEditor::beginInfoEdit (const juce::String& field)
{
    if (field == "CHORD")
        return;   // (shown, not typed)
    infoEditing = field;
    infoEditor = std::make_unique<InfoEntry>();
    infoEditor->setFont (font (13.0f));
    infoEditor->setText (getInfoField (field), false);
    infoEditor->setSelectAllWhenFocused (true);
    auto finish = [this] (bool apply, bool absolute)   // (absolute: Ctrl+Enter, the manual's modifier)
    {
        if (infoEditor == nullptr)
            return;
        const auto text = infoEditor->getText();
        const auto field = infoEditing;
        juce::MessageManager::callAsync ([safe = juce::Component::SafePointer<KeyEditor> (this)]
        {
            if (safe != nullptr)
            {
                safe->infoEditor.reset();
                safe->infoEditing = {};
                safe->repaint();
            }
        });
        if (apply)
            enterInfo (field, text, absolute);
    };
    static_cast<InfoEntry&> (*infoEditor).onEnter = [finish] (bool absolute) { finish (true, absolute); };
    infoEditor->onEscapeKey = [finish] { finish (false, false); };
    infoEditor->onFocusLost = [finish] { finish (false, false); };
    for (const auto& [name, area] : infoAreas())
        if (name == field)
        {
            const auto label = juce::GlyphArrangement::getStringWidth (juce::Font (font (10.5f, juce::Font::plain)), name) + 6.0f;
            infoEditor->setBounds (area.withTrimmedLeft (label).withWidth (juce::jmax (70.0f, area.getWidth() - label)).reduced (0.0f, 3.0f).toNearestInt());
        }
    addAndMakeVisible (*infoEditor);
    infoEditor->grabKeyboardFocus();
    repaint();
}

bool KeyEditor::enterInfo (const juce::String& field, const juce::String& text, bool absolute)
{
    const auto* part = getPart();
    const auto first = firstSelectedNote();
    if (part == nullptr || first < 0)
        return false;
    const auto& project = studio.getProject();
    auto edited = part->notes;
    const auto& f = edited[(size_t) first];
    if (field == "PITCH")
    {
        const auto pitch = parseNoteName (text);
        if (! pitch)
            return false;
        if (absolute)
            for (const auto i : selected)
                edited[(size_t) i].pitch = *pitch;
        else
        {
            // All by what the first moves, as far as every one stays on the keyboard (the shape kept).
            auto delta = *pitch - f.pitch;
            auto lowest = 127, highest = 0;
            for (const auto i : selected)
                lowest = juce::jmin (lowest, edited[(size_t) i].pitch), highest = juce::jmax (highest, edited[(size_t) i].pitch);
            delta = juce::jlimit (-lowest, 127 - highest, delta);
            for (const auto i : selected)
                edited[(size_t) i].pitch += delta;
        }
    }
    else if (field == "VELOCITY")
    {
        const auto t = text.trim();
        if (t.isEmpty() || ! t.containsOnly ("0123456789"))
            return false;
        const auto velocity = juce::jlimit (1, 127, t.getIntValue());
        const auto delta = velocity - juce::roundToInt (f.velocity * 127.0f);
        for (const auto i : selected)
        {
            auto& n = edited[(size_t) i];
            const auto now = absolute ? velocity : juce::jlimit (1, 127, juce::roundToInt (n.velocity * 127.0f) + delta);
            n.velocity = (float) now / 127.0f;
        }
    }
    else if (field == "START" || field == "END")
    {
        const auto at = TempoEditor::parsePosition (text, project);
        if (! at)
            return false;
        const auto inPart = *at - part->start;
        if (field == "START")
        {
            const auto delta = inPart - f.start;
            for (const auto i : selected)
                edited[(size_t) i].start = juce::jmax (0.0, absolute ? inPart : edited[(size_t) i].start + delta);
        }
        else
        {
            // End: the lengths change (the starts stay), as the manual's info line.
            const auto delta = inPart - (f.start + f.length);
            for (const auto i : selected)
            {
                auto& n = edited[(size_t) i];
                n.length = absolute ? inPart - n.start : n.length + delta;
                if (n.length <= 1.0e-3)
                    return false;   // (an end before a start: not taken)
            }
        }
    }
    else if (field == "LENGTH")
    {
        const auto length = parseLength (text, project);
        if (! length)
            return false;
        const auto delta = *length - f.length;
        for (const auto i : selected)
        {
            auto& n = edited[(size_t) i];
            n.length = absolute ? *length : n.length + delta;
            if (n.length <= 1.0e-3)
                return false;
        }
    }
    else
        return false;
    commit (std::move (edited));
    return true;
}
