#include "KeyMovePage.h"

#include "ui/ChordUi.h"
#include "ui/ParagonLookAndFeel.h"

namespace
{
    constexpr int oracleId = 1, stretchId = 2, leaveId = 3;
    const juce::Colour panel (0xff0c0a0d);
}

KeyMovePage::KeyMovePage (pr7s::Studio& s, const pr7s::Key& to) : studio (s), plan (s.planSongKeyMove (to))
{
    for (auto* k : { &moveKey, &cancelKey })
    {
        k->getProperties().set (ParagonLookAndFeel::pedalButtonProperty, true);
        k->setWantsKeyboardFocus (false);
        addAndMakeVisible (*k);
    }
    moveKey.getProperties().set ("lit", true);
    moveKey.onClick = [this]
    {
        juce::String error;
        const auto moved = move (error);
        if (onClose)
            onClose (moved, error);
    };
    cancelKey.onClick = [this] { if (onClose) onClose (false, {}); };

    for (const auto& t : plan.audio)
    {
        auto* box = boxes.add (new juce::ComboBox());
        box->addItem ("ORACLE (A VOCAL: THE VOICE KEPT)", oracleId);
        if (! t.oracleEdits)
            box->addItem ("TIME-STRETCHER (GUITARS, LOOPS, ANYTHING)", stretchId);
        box->addItem ("DON'T MOVE IT", leaveId);
        box->setSelectedId (t.way == pr7s::Studio::KeyMoveWay::oracle ? oracleId : stretchId, juce::dontSendNotification);
        box->setEnabled (plan.semitones != 0);
        const auto id = t.trackId;
        box->onChange = [this, box, id]
        {
            const auto chosen = box->getSelectedId();
            setWay (id, chosen == oracleId ? pr7s::Studio::KeyMoveWay::oracle
                      : chosen == stretchId ? pr7s::Studio::KeyMoveWay::stretch : pr7s::Studio::KeyMoveWay::leave);
        };
        list.addAndMakeVisible (*box);
    }
    view.setViewedComponent (&list, false);
    view.setScrollBarsShown (true, false);
    addAndMakeVisible (view);
    const auto rows = juce::jmin (8, (int) plan.audio.size());
    setSize (width, headerHeight() + rows * rowHeight + (rows > 0 ? 10 : 0) + footHeight);
}

juce::StringArray KeyMovePage::lines() const
{
    juce::StringArray out;
    const auto semis = plan.semitones;
    if (plan.from == plan.to)
        out.add ("THE SONG IS ALREADY IN THIS KEY.");
    {
        juce::StringArray what;
        if (plan.midiTracks > 0)
            what.add (juce::String (plan.midiTracks) + (plan.midiTracks == 1 ? " MIDI TRACK" : " MIDI TRACKS"));
        if (plan.chords > 0)
            what.add (juce::String (plan.chords) + (plan.chords == 1 ? " CHORD" : " CHORDS"));
        out.add (what.isEmpty() ? juce::String ("NO MIDI OR CHORDS TO MOVE (DRUM TRACKS STAY AS THEY ARE).")
                                : what.joinIntoString (" AND ") + (plan.midiTracks + plan.chords == 1 ? " MOVES" : " MOVE")
                                      + " INTO THE NEW KEY (DRUM TRACKS STAY AS THEY ARE).");
    }
    if (plan.audio.empty())
        out.add ("NO AUDIO TO MOVE.");
    else if (semis == 0)
        out.add ("THE AUDIO STAYS: THE NEW KEY USES THE SAME NOTES (ITS RELATIVE KEY).");
    else
    {
        out.add ("THE AUDIO MOVES " + juce::String (std::abs (semis)) + (std::abs (semis) == 1 ? " SEMITONE " : " SEMITONES ")
                 + (semis < 0 ? "DOWN" : "UP") + ". THE ORIGINAL RECORDINGS ARE KEPT: UNDO PUTS IT ALL BACK.");
        if (plan.modeChange)
            out.add ("AUDIO CAN'T CHANGE MODE: IT MOVES TO THE NEW KEY'S RELATIVE "
                     + juce::String (plan.from.minor ? "MINOR" : "MAJOR") + ".");
    }
    return out;
}

int KeyMovePage::headerHeight() const
{
    return 66 + lines().size() * 22 + (plan.audio.empty() ? 0 : 30);
}

void KeyMovePage::setWay (int trackId, pr7s::Studio::KeyMoveWay way)
{
    for (auto& t : plan.audio)
        if (t.trackId == trackId)
            t.way = (way == pr7s::Studio::KeyMoveWay::stretch && t.oracleEdits) ? pr7s::Studio::KeyMoveWay::oracle : way;
    for (int i = 0; i < (int) plan.audio.size(); ++i)
        if (plan.audio[(size_t) i].trackId == trackId)
        {
            const auto w = plan.audio[(size_t) i].way;
            boxes[i]->setSelectedId (w == pr7s::Studio::KeyMoveWay::oracle ? oracleId : w == pr7s::Studio::KeyMoveWay::stretch ? stretchId : leaveId,
                                     juce::dontSendNotification);
        }
}

juce::ComboBox* KeyMovePage::getWayBox (int trackId)
{
    for (int i = 0; i < (int) plan.audio.size(); ++i)
        if (plan.audio[(size_t) i].trackId == trackId)
            return boxes[i];
    return nullptr;
}

bool KeyMovePage::move (juce::String& error)
{
    return runMove ? runMove (plan, error) : studio.moveSongToKey (plan, error);
}

void KeyMovePage::resized()
{
    auto area = getLocalBounds().reduced (20, 0);
    area.removeFromTop (headerHeight());
    auto foot = area.removeFromBottom (footHeight).withSizeKeepingCentre (area.getWidth(), 36);
    cancelKey.setBounds (foot.removeFromRight (120));
    foot.removeFromRight (10);
    moveKey.setBounds (foot.removeFromRight (170));
    view.setBounds (area);
    list.setSize (area.getWidth() - 10, (int) plan.audio.size() * rowHeight);
    for (int i = 0; i < boxes.size(); ++i)
        boxes[i]->setBounds (list.getWidth() - 300, i * rowHeight + 4, 300, rowHeight - 8);
}

void KeyMovePage::paint (juce::Graphics& g)
{
    g.fillAll (panel);
    auto area = getLocalBounds().reduced (20, 14);
    const auto title = "MOVE THE SONG FROM " + ChordUi::spokenKey (plan.from).toUpperCase() + " TO " + ChordUi::spokenKey (plan.to).toUpperCase();
    g.setFont (ParagonLookAndFeel::titleFont (26.0f));
    const auto titleArea = area.removeFromTop (36).toFloat();
    ParagonColours::setTextFill (g, ParagonColours::accent, title, titleArea, juce::Justification::centredLeft);
    g.drawText (title, titleArea, juce::Justification::centredLeft, false);
    area.removeFromTop (8);
    g.setFont (ParagonLookAndFeel::textFont (15.0f));
    g.setColour (ParagonColours::pearlWhite);
    for (const auto& line : lines())
        g.drawText (line, area.removeFromTop (22), juce::Justification::centredLeft, true);
    if (! plan.audio.empty())
    {
        g.setColour (ParagonColours::textDim);
        g.drawText ("AUDIO TRACKS: HOW EACH ONE MOVES", area.removeFromTop (30).withTrimmedTop (8), juce::Justification::centredLeft, false);
        const auto top = view.getY() - view.getViewPositionY();
        g.reduceClipRegion (view.getBounds());
        g.setFont (ParagonLookAndFeel::textFont (16.0f));
        for (int i = 0; i < (int) plan.audio.size(); ++i)
        {
            const auto& t = plan.audio[(size_t) i];
            const auto row = juce::Rectangle<int> (view.getX(), top + i * rowHeight, view.getWidth() - 320, rowHeight);
            g.setColour (ParagonColours::pearlWhite);
            g.drawText (t.name.toUpperCase() + "  (" + juce::String (t.clips) + (t.clips == 1 ? " CLIP)" : " CLIPS)"), row, juce::Justification::centredLeft, true);
        }
    }
}

void KeyMovePage::show (juce::Component& around, pr7s::Studio& studio, const pr7s::Key& to,
                        std::function<bool (const pr7s::Studio::KeyMovePlan&, juce::String&)> runMove)
{
    auto* page = new KeyMovePage (studio, to);
    page->runMove = std::move (runMove);
    juce::DialogWindow::LaunchOptions options;
    options.content.setOwned (page);
    options.dialogTitle = "Paragon PR7-S: Move the Song to Another Key";
    options.dialogBackgroundColour = panel;
    options.useNativeTitleBar = true;
    options.resizable = false;
    options.componentToCentreAround = &around;
    options.launchAsync();
    page->onClose = [page] (bool moved, const juce::String& error)
    {
        if (! moved && error.isNotEmpty())
            juce::AlertWindow::showMessageBoxAsync (juce::MessageBoxIconType::WarningIcon, "The key didn't change", error);
        if (auto* dialog = page->findParentComponentOfClass<juce::DialogWindow>())
            dialog->exitModalState (0);
    };
}
