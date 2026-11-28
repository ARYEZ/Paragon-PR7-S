#include "ui/TrackImportPage.h"

#include "ui/ParagonLookAndFeel.h"
#include "ui/TempoEditor.h"

namespace
{
    juce::FontOptions font (float height, int style = juce::Font::bold) { return ParagonLookAndFeel::textFont (height, style); }
    constexpr int onExistingGroup = 7101, positionGroup = 7102, placeGroup = 7103;
    constexpr int rowHeight = 30, indentWidth = 16;
    using Studio = pr7s::Studio;
}

// The track list: a row per shown item (its tick, folder arrow, name and kind, destination box).
class TrackImportPage::List final : public juce::Component
{
public:
    explicit List (TrackImportPage& p) : page (p) {}

    struct Row final : public juce::Component
    {
        Row (TrackImportPage& p, const Item& item) : page (p), source (item.source)
        {
            tick.setToggleState (item.ticked, juce::dontSendNotification);
            tick.setColour (juce::ToggleButton::tickColourId, ParagonColours::accent);
            tick.setWantsKeyboardFocus (false);
            tick.onClick = [this] { const auto s = source; const auto on = tick.getToggleState(); juce::MessageManager::callAsync ([safe = juce::Component::SafePointer<TrackImportPage> (&page), s, on] { if (safe != nullptr) safe->setTicked (s, on); }); };
            addAndMakeVisible (tick);
            if (item.folder)
            {
                arrow.setButtonText (item.open ? "-" : "+");
                arrow.setWantsKeyboardFocus (false);
                arrow.onClick = [this] { const auto s = source; const auto open = arrow.getButtonText() == "+"; juce::MessageManager::callAsync ([safe = juce::Component::SafePointer<TrackImportPage> (&page), s, open] { if (safe != nullptr) safe->setFolderOpen (s, open); }); };
                addAndMakeVisible (arrow);
            }
            depth = item.depth;
            name = item.name;
            kind = item.kind;
            const auto names = page.destinationNames (item);
            if (item.source < 0)
            {
                fixed = names.empty() ? juce::String() : names.front();
            }
            else
            {
                int index = 1;
                for (const auto& n : names)
                    destination.addItem (n, index++);
                ids.push_back (0);
                for (const auto id : page.studio.importDestinationsFor (page.source.project, item.source))
                    ids.push_back (id);
                const auto at = std::find (ids.begin(), ids.end(), item.destination);
                destination.setSelectedId (at == ids.end() ? 1 : (int) std::distance (ids.begin(), at) + 1, juce::dontSendNotification);
                destination.onChange = [this]
                {
                    const auto chosen = destination.getSelectedId() - 1;
                    if (juce::isPositiveAndBelow (chosen, (int) ids.size()))
                        page.setDestination (source, ids[(size_t) chosen]);
                };
                addAndMakeVisible (destination);
            }
        }
        void paint (juce::Graphics& g) override
        {
            g.setColour (juce::Colour (0xff121014));
            g.fillRect (getLocalBounds().reduced (0, 1));
            auto area = getLocalBounds().withTrimmedLeft (60 + depth * indentWidth).withRight (getWidth() / 2 + 40);
            g.setColour (ParagonColours::text);
            g.setFont (font (14.0f));
            g.drawFittedText (name, area.removeFromLeft (area.getWidth() - 96), juce::Justification::centredLeft, 1);
            g.setColour (ParagonColours::textDim);
            g.setFont (font (11.0f, juce::Font::plain));
            g.drawFittedText (kind, area, juce::Justification::centredRight, 1);
            if (fixed.isNotEmpty())
            {
                g.setColour (ParagonColours::textDim);
                g.drawFittedText (fixed, getLocalBounds().withTrimmedLeft (getWidth() / 2 + 52).reduced (6, 0), juce::Justification::centredLeft, 1);
            }
        }
        void resized() override
        {
            tick.setBounds (6 + depth * indentWidth, 3, 26, getHeight() - 6);
            arrow.setBounds (32 + depth * indentWidth, 5, 22, getHeight() - 10);
            destination.setBounds (getLocalBounds().withTrimmedLeft (getWidth() / 2 + 52).reduced (4, 3));
        }
        TrackImportPage& page;
        const int source;
        int depth = 0;
        juce::String name, kind, fixed;
        juce::ToggleButton tick;
        juce::TextButton arrow;
        juce::ComboBox destination;
        std::vector<int> ids;
    };

    void rebuild()
    {
        rows.clear();
        for (const auto& item : page.items)
            if (page.isShown (item.source))
            {
                auto row = std::make_unique<Row> (page, item);
                addAndMakeVisible (*row);
                rows.push_back (std::move (row));
            }
        setSize (getWidth(), juce::jmax (1, (int) rows.size() * rowHeight));
        resized();
    }
    void resized() override
    {
        for (size_t i = 0; i < rows.size(); ++i)
            rows[i]->setBounds (0, (int) i * rowHeight, getWidth(), rowHeight);
    }
    TrackImportPage& page;
    std::vector<std::unique_ptr<Row>> rows;
};

TrackImportPage::TrackImportPage (pr7s::Studio& s, pr7s::Studio::ImportSource from) : studio (s), source (std::move (from))
{
    list = std::make_unique<List> (*this);
    view.setViewedComponent (list.get(), false);
    view.setScrollBarsShown (true, false);
    addAndMakeVisible (view);

    for (auto* key : { &selectAllKey, &deselectAllKey, &expandAllKey, &collapseAllKey, &matchingKey, &resetKey, &locatorsKey, &okKey, &cancelKey })
    {
        key->setColour (juce::TextButton::buttonColourId, juce::Colour (0xff151217));
        key->setColour (juce::TextButton::textColourOffId, ParagonColours::text);
        key->setWantsKeyboardFocus (false);
        addAndMakeVisible (*key);
    }
    okKey.setColour (juce::TextButton::textColourOffId, ParagonColours::accent);
    selectAllKey.onClick = [this] { selectAll(); };
    deselectAllKey.onClick = [this] { deselectAll(); };
    expandAllKey.onClick = [this] { expandAll(); };
    collapseAllKey.onClick = [this] { collapseAll(); };
    matchingKey.onClick = [this] { selectMatching(); };
    resetKey.onClick = [this] { resetDestinations(); };
    locatorsKey.onClick = [this] { useLocators(); };
    selectAllKey.setTooltip ("Tick every track");
    matchingKey.setTooltip ("The ticked tracks onto this song's tracks of the same name");
    resetKey.setTooltip ("The ticked tracks onto NEW TRACK");

    for (auto* box : { &events, &replace, &add, &absolute, &relative, &cursor, &range, &settings, &automation, &belowSelected, &bottom, &copyMedia, &convertRate })
    {
        box->setColour (juce::ToggleButton::textColourId, ParagonColours::text);
        box->setColour (juce::ToggleButton::tickColourId, ParagonColours::accent);
        box->setWantsKeyboardFocus (false);
        box->onClick = [this] { refreshEnabled(); };
        addAndMakeVisible (*box);
    }
    replace.setRadioGroupId (onExistingGroup);
    add.setRadioGroupId (onExistingGroup);
    absolute.setRadioGroupId (positionGroup);
    relative.setRadioGroupId (positionGroup);
    cursor.setRadioGroupId (positionGroup);
    belowSelected.setRadioGroupId (placeGroup);
    bottom.setRadioGroupId (placeGroup);
    for (auto* on : { &events, &replace, &absolute, &settings, &automation, &belowSelected, &copyMedia })
        on->setToggleState (true, juce::dontSendNotification);
    relative.setTooltip ("A song starts at bar 1: the same as ABSOLUTE POSITION");
    cursor.setTooltip ("The source song's start at this song's playhead (not with its signature track)");

    search.setTextToShowWhenEmpty ("SEARCH", ParagonColours::textDim);
    search.onTextChange = [this] { setSearch (search.getText()); };
    for (auto* editor : { &search, &rangeFrom, &rangeTo })
    {
        editor->setColour (juce::TextEditor::backgroundColourId, juce::Colour (0xff151217));
        editor->setColour (juce::TextEditor::outlineColourId, ParagonColours::panelEdge);
        editor->setFont (font (14.0f, juce::Font::plain));
        addAndMakeVisible (*editor);
    }
    const auto takeRange = [this]
    {
        if (const auto a = TempoEditor::parsePosition (rangeFrom.getText(), source.project))
            rangeStart = *a;
        if (const auto b = TempoEditor::parsePosition (rangeTo.getText(), source.project))
            rangeEnd = *b;
        setRange (rangeStart, rangeEnd);
    };
    rangeFrom.onReturnKey = takeRange;
    rangeTo.onReturnKey = takeRange;
    rangeFrom.onFocusLost = takeRange;
    rangeTo.onFocusLost = takeRange;
    // The range starts as the source's whole song.
    auto end = 0.0;
    for (const auto& t : source.project.tracks)
        for (const auto& p : std::as_const (t.parts))
            end = juce::jmax (end, p.end());
    setRange (0.0, juce::jmax (source.project.beatsPerBar(), end));

    for (auto* label : { &sourceInfo, &activeInfo, &note })
    {
        label->setFont (font (12.5f, juce::Font::plain));
        label->setColour (juce::Label::textColourId, ParagonColours::textDim);
        label->setJustificationType (juce::Justification::topLeft);
        addAndMakeVisible (*label);
    }
    const auto rateText = [] (double rate) { return rate > 0.0 ? juce::String (rate / 1000.0, 1) + " KHZ" : juce::String ("NO RECORDINGS"); };
    sourceInfo.setText ("SOURCE: " + source.file.getFileName().toUpperCase() + "\n" + rateText (source.sampleRate)
                        + ", " + juce::String (source.project.bpm, 1) + " BPM, " + juce::String (source.project.numerator) + "/" + juce::String (source.project.denominator),
                        juce::dontSendNotification);
    activeInfo.setText ("ACTIVE: " + (studio.getFile() == juce::File() ? juce::String ("(NOT SAVED YET)") : studio.getFile().getFileName().toUpperCase()) + "\n"
                        + rateText (studio.getEngine().getSampleRate()) + ", " + juce::String (studio.getProject().bpm, 1) + " BPM, "
                        + juce::String (studio.getProject().numerator) + "/" + juce::String (studio.getProject().denominator), juce::dontSendNotification);
    note.setText ("Never imported: R / W, record enable, monitor, mute, solo and visibility. "
                  "The studio has no track versions: on existing tracks the imported events replace theirs, or are added to them.",
                  juce::dontSendNotification);

    okKey.onClick = [this]
    {
        juce::String report;
        const auto imported = apply (report);
        if (onClose)
            onClose (imported, report);
    };
    cancelKey.onClick = [this] { if (onClose) onClose (false, {}); };

    rebuildItems();
    refreshEnabled();
    setSize (1180, 720);
}

TrackImportPage::~TrackImportPage()
{
    view.setViewedComponent (nullptr, false);
}

juce::String TrackImportPage::describe (const pr7s::Track& t) const
{
    switch (t.kind)
    {
        case pr7s::Track::Kind::instrument: return "INSTRUMENT";
        case pr7s::Track::Kind::audio: return "AUDIO";
        case pr7s::Track::Kind::fx: return "FX CHANNEL";
        case pr7s::Track::Kind::group: return "GROUP CHANNEL";
        case pr7s::Track::Kind::folder: return t.folderGroup ? "FOLDER + GROUP" : "FOLDER";
    }
    return {};
}

void TrackImportPage::rebuildItems()
{
    items.clear();
    const auto& p = source.project;
    const auto global = [this] (int id, const juce::String& name) { Item i; i.source = id; i.name = name; i.kind = "GLOBAL TRACK"; items.push_back (i); };
    if (p.tempoTrackOn || p.tempoTrackShown)
        global (Studio::importTempoTrack, "TEMPO TRACK");
    if (p.signatureTrackShown || ! p.signatureChanges.empty())
        global (Studio::importSignatureTrack, "SIGNATURE TRACK");
    if (p.chordTrack.shown || ! p.chordTrack.events.empty())
        global (Studio::importChordTrack, "CHORD TRACK");
    if (p.markerTrack.shown || ! p.markerTrack.markers.empty())
        global (Studio::importMarkerTrack, "MARKER TRACK");
    if (! p.songSections.blocks.empty())
        global (Studio::importSectionsRow, "SECTIONS ROW");
    for (const auto& t : p.tracks)
    {
        Item i;
        i.source = t.id;
        i.name = t.name;
        i.kind = describe (t);
        i.depth = p.folderDepth (t.id);
        i.folder = t.isFolder();
        i.open = true;
        items.push_back (i);
    }
    refreshList();
}

const TrackImportPage::Item* TrackImportPage::findItem (int s) const
{
    for (const auto& i : items)
        if (i.source == s)
            return &i;
    return nullptr;
}

bool TrackImportPage::isShown (int s) const
{
    const auto* item = findItem (s);
    if (item == nullptr)
        return false;
    if (filter.isNotEmpty() && ! item->name.containsIgnoreCase (filter))
        return false;
    if (s > 0)
        for (auto folder = source.project.findTrack (s) != nullptr ? source.project.findTrack (s)->folder : 0; folder != 0;)
        {
            const auto* f = findItem (folder);
            if (f != nullptr && ! f->open && filter.isEmpty())
                return false;
            const auto* t = source.project.findTrack (folder);
            folder = t != nullptr ? t->folder : 0;
        }
    return true;
}

std::vector<juce::String> TrackImportPage::destinationNames (const Item& item) const
{
    if (item.source == Studio::importMarkerTrack || item.source == Studio::importChordTrack || item.source == Studio::importTempoTrack
        || item.source == Studio::importSignatureTrack || item.source == Studio::importSectionsRow)
        return { "REPLACES THIS SONG'S " + item.name };
    std::vector<juce::String> names { "NEW TRACK" };
    for (const auto id : studio.importDestinationsFor (source.project, item.source))
        if (const auto* t = studio.getProject().findTrack (id))
            names.push_back (t->name);
    return names;
}

void TrackImportPage::refreshList()
{
    list->setSize (juce::jmax (1, view.getMaximumVisibleWidth()), list->getHeight());
    list->rebuild();
}

void TrackImportPage::setTicked (int s, bool on)
{
    for (auto& i : items)
        if (i.source == s)
            i.ticked = on;
    // A folder takes what's in it with it.
    if (s > 0)
        for (const auto member : source.project.folderMembers (s, true))
            for (auto& i : items)
                if (i.source == member)
                    i.ticked = on;
    refreshList();
    refreshEnabled();
}

void TrackImportPage::setDestination (int s, int destination)
{
    for (auto& i : items)
        if (i.source == s)
        {
            const auto allowed = studio.importDestinationsFor (source.project, s);
            i.destination = destination == 0 || std::find (allowed.begin(), allowed.end(), destination) != allowed.end() ? destination : 0;
        }
}

void TrackImportPage::selectAll()
{
    for (auto& i : items)
        i.ticked = true;
    refreshList();
    refreshEnabled();
}

void TrackImportPage::deselectAll()
{
    for (auto& i : items)
        i.ticked = false;
    refreshList();
    refreshEnabled();
}

void TrackImportPage::expandAll()
{
    for (auto& i : items)
        i.open = true;
    refreshList();
}

void TrackImportPage::collapseAll()
{
    for (auto& i : items)
        if (i.folder)
            i.open = false;
    refreshList();
}

void TrackImportPage::setFolderOpen (int s, bool open)
{
    for (auto& i : items)
        if (i.source == s && i.folder)
            i.open = open;
    refreshList();
}

void TrackImportPage::selectMatching()
{
    for (auto& i : items)
        if (i.ticked && i.source > 0)
            i.destination = studio.matchingDestination (source.project, i.source);
    refreshList();
}

void TrackImportPage::resetDestinations()
{
    for (auto& i : items)
        if (i.ticked)
            i.destination = 0;
    refreshList();
}

void TrackImportPage::setSearch (const juce::String& text)
{
    filter = text.trim();
    if (search.getText() != text)
        search.setText (text, juce::dontSendNotification);
    refreshList();
}

void TrackImportPage::setRange (double fromBeat, double toBeat)
{
    rangeStart = juce::jmax (0.0, juce::jmin (fromBeat, toBeat));
    rangeEnd = juce::jmax (fromBeat, toBeat);
    rangeFrom.setText (pr7s::formatBarsBeats (rangeStart, source.project), juce::dontSendNotification);
    rangeTo.setText (pr7s::formatBarsBeats (rangeEnd, source.project), juce::dontSendNotification);
}

void TrackImportPage::useLocators()
{
    const auto& p = studio.getProject();
    setRange (p.loopStart, p.loopEnd);
    range.setToggleState (true, juce::dontSendNotification);
    refreshEnabled();
}

std::vector<pr7s::Studio::TrackImportChoice> TrackImportPage::getChoices() const
{
    std::vector<Studio::TrackImportChoice> choices;
    for (const auto& i : items)
        if (i.ticked)
            choices.push_back ({ i.source, i.source > 0 ? i.destination : 0 });
    return choices;
}

pr7s::Studio::TrackImportOptions TrackImportPage::getOptions() const
{
    Studio::TrackImportOptions o;
    using O = Studio::TrackImportOptions;
    o.events = events.getToggleState();
    o.onExisting = add.getToggleState() ? O::OnExisting::add : O::OnExisting::replace;
    o.position = cursor.getToggleState() && isCursorAllowed() ? O::Position::cursor : relative.getToggleState() ? O::Position::relative : O::Position::absolute;
    o.useRange = range.getToggleState();
    o.rangeStart = rangeStart;
    o.rangeEnd = rangeEnd;
    o.settings = settings.getToggleState();
    o.automation = automation.getToggleState();
    o.place = bottom.getToggleState() ? O::Place::bottom : O::Place::belowSelected;
    o.copyMedia = copyMedia.getToggleState();
    o.convertRate = convertRate.getToggleState() && isConvertAllowed();
    return o;
}

bool TrackImportPage::isCursorAllowed() const
{
    const auto* sig = findItem (Studio::importSignatureTrack);
    return sig == nullptr || ! sig->ticked;
}

bool TrackImportPage::isConvertAllowed() const
{
    const auto rate = studio.getEngine().getSampleRate();
    return copyMedia.getToggleState() && source.sampleRate > 0.0 && rate > 0.0 && ! juce::approximatelyEqual (source.sampleRate, rate);
}

void TrackImportPage::refreshEnabled()
{
    replace.setEnabled (events.getToggleState());
    add.setEnabled (events.getToggleState());
    cursor.setEnabled (isCursorAllowed());
    if (! isCursorAllowed() && cursor.getToggleState())
        absolute.setToggleState (true, juce::dontSendNotification);
    rangeFrom.setEnabled (range.getToggleState());
    rangeTo.setEnabled (range.getToggleState());
    convertRate.setEnabled (isConvertAllowed());
    okKey.setEnabled (! getChoices().empty());
}

bool TrackImportPage::apply (juce::String& report)
{
    return studio.importTracks (source, getChoices(), getOptions(), report);
}

void TrackImportPage::paint (juce::Graphics& g)
{
    g.fillAll (juce::Colour (0xff0c0a0d));
    ParagonColours::setFill (g, ParagonColours::accent, juce::Rectangle<float> (0.0f, 0.0f, (float) getWidth(), 3.0f));
    g.fillRect (0, 0, getWidth(), 3);
    g.setColour (ParagonColours::text);
    g.setFont (ParagonLookAndFeel::titleFont (15.0f));
    g.drawText ("IMPORT OPTIONS: TRACKS FROM " + source.file.getFileNameWithoutExtension().toUpperCase(),
                getLocalBounds().reduced (18, 0).withTrimmedTop (12).withHeight (24), juce::Justification::centredLeft, false);
    g.setColour (ParagonColours::textDim);
    g.setFont (font (12.0f));
    for (const auto& [text, at] : headings)
        g.drawText (text, at, juce::Justification::centredLeft, false);
}

void TrackImportPage::resized()
{
    headings.clear();
    const auto heading = [this] (const juce::String& text, juce::Rectangle<int>& area)
    {
        headings.push_back ({ text, area.removeFromTop (18) });
    };
    auto left = getLocalBounds().withRight (getWidth() - 400).reduced (18, 0);
    left.removeFromTop (44);
    heading ("TRACKS", left);
    auto keys = left.removeFromTop (28);
    search.setBounds (keys.removeFromRight (150));
    keys.removeFromRight (6);
    const auto keyWidth = keys.getWidth() / 6;
    for (auto* key : { &selectAllKey, &deselectAllKey, &expandAllKey, &collapseAllKey, &matchingKey, &resetKey })
        key->setBounds (keys.removeFromLeft (keyWidth).withTrimmedRight (4));
    left.removeFromTop (12);
    auto titles = left.removeFromTop (18);
    headings.push_back ({ "SOURCE TRACK", titles.withTrimmedLeft (60) });
    headings.push_back ({ "DESTINATION TRACK", titles.withTrimmedLeft (titles.getWidth() / 2 + 56) });
    left.removeFromTop (4);
    auto bottomRow = left.removeFromBottom (60);
    note.setBounds (bottomRow.withTrimmedTop (8));
    view.setBounds (left);
    refreshList();

    auto right = getLocalBounds().withTrimmedLeft (getWidth() - 400).reduced (18, 0);
    right.removeFromTop (44);
    heading ("TRACK DATA TO BE IMPORTED", right);
    events.setBounds (right.removeFromTop (26));
    right.removeFromTop (6);
    heading ("ON IMPORT ON EXISTING TRACKS", right);
    replace.setBounds (right.removeFromTop (24));
    add.setBounds (right.removeFromTop (24));
    right.removeFromTop (6);
    heading ("IMPORT POSITION", right);
    absolute.setBounds (right.removeFromTop (24));
    relative.setBounds (right.removeFromTop (24));
    cursor.setBounds (right.removeFromTop (24));
    right.removeFromTop (6);
    auto rangeRow = right.removeFromTop (26);
    range.setBounds (rangeRow.removeFromLeft (80));
    rangeFrom.setBounds (rangeRow.removeFromLeft (86).reduced (2, 1));
    rangeTo.setBounds (rangeRow.removeFromLeft (86).reduced (2, 1));
    locatorsKey.setBounds (rangeRow.reduced (2, 0));
    right.removeFromTop (6);
    settings.setBounds (right.removeFromTop (26));
    automation.setBounds (right.removeFromTop (26));
    right.removeFromTop (10);
    heading ("IMPORT POSITION FOR NEW TRACKS", right);
    belowSelected.setBounds (right.removeFromTop (24));
    bottom.setBounds (right.removeFromTop (24));
    right.removeFromTop (10);
    heading ("PROJECT SETTINGS", right);
    sourceInfo.setBounds (right.removeFromTop (36));
    activeInfo.setBounds (right.removeFromTop (36));
    right.removeFromTop (6);
    heading ("MEDIA FILES", right);
    copyMedia.setBounds (right.removeFromTop (24));
    convertRate.setBounds (right.removeFromTop (24));
    auto okRow = getLocalBounds().reduced (18, 14).removeFromBottom (32);
    cancelKey.setBounds (okRow.removeFromRight (96));
    okRow.removeFromRight (8);
    okKey.setBounds (okRow.removeFromRight (96));
    repaint();
}

void TrackImportPage::show (juce::Component& around, pr7s::Studio& studio, pr7s::Studio::ImportSource source)
{
    auto* page = new TrackImportPage (studio, std::move (source));
    juce::DialogWindow::LaunchOptions options;
    options.content.setOwned (page);
    options.dialogTitle = "Paragon PR7-S: Import Tracks from Project";
    options.dialogBackgroundColour = juce::Colour (0xff0c0a0d);
    options.useNativeTitleBar = true;
    options.resizable = false;
    options.componentToCentreAround = &around;
    options.launchAsync();
    page->onClose = [page] (bool imported, const juce::String& report)
    {
        if (imported || report.isNotEmpty())
            juce::AlertWindow::showMessageBoxAsync (imported ? juce::MessageBoxIconType::InfoIcon : juce::MessageBoxIconType::WarningIcon,
                                                    imported ? "Tracks imported" : "Nothing imported", report);
        if (auto* dialog = page->findParentComponentOfClass<juce::DialogWindow>())
            dialog->exitModalState (0);
    };
}
