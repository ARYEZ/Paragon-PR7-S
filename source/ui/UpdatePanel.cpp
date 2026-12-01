#include "ui/UpdatePanel.h"
#include "ui/ParagonLookAndFeel.h"

namespace
{
    juce::String sizeText (juce::int64 bytes)
    {
        return juce::String ((double) bytes / (1024.0 * 1024.0), 1) + " MB";
    }
}

UpdatePanel::UpdatePanel()
{
    notes.setMultiLine (true, true);
    notes.setReadOnly (true);
    notes.setScrollbarsShown (true);
    notes.setCaretVisible (false);
    notes.setFont (juce::Font (ParagonLookAndFeel::lowercaseFont (15.0f, juce::Font::plain)));   // (the notes have small letters: Inter)
    notes.setColour (juce::TextEditor::backgroundColourId, juce::Colour (0xff0d0a0e));
    notes.setColour (juce::TextEditor::textColourId, ParagonColours::text);
    notes.setColour (juce::TextEditor::outlineColourId, ParagonColours::panelEdge);
    notes.setColour (juce::TextEditor::focusedOutlineColourId, ParagonColours::panelEdge);
    notes.setIndents (12, 10);
    addAndMakeVisible (notes);
    for (auto* b : { &updateNow, &downloadOnly, &later, &checkAgain })
    {
        b->setColour (juce::TextButton::buttonColourId, juce::Colour (0xff1c1c20));
        b->setColour (juce::TextButton::textColourOffId, ParagonColours::text);
        b->setWantsKeyboardFocus (false);
        addAndMakeVisible (*b);
    }
    updateNow.setTooltip ("Downloads the new version, quits the studio (asking about unsaved changes first), puts the new files "
                          "in the studio's folder and starts it again");
    downloadOnly.setTooltip ("Downloads the zip into Documents/Paragon PR7-S/Updates and shows it: you unzip it yourself");
    later.setTooltip ("Nothing now; the key stays lit until you update");
    updateNow.onClick = [this] { if (onUpdateNow) onUpdateNow(); };
    downloadOnly.onClick = [this] { if (onDownloadOnly) onDownloadOnly(); };
    later.onClick = [this] { if (onLater) onLater(); };
    checkAgain.onClick = [this] { if (onCheckAgain) onCheckAgain(); };
    refreshKeys();
}

void UpdatePanel::showChecking()
{
    state = State::checking;
    title = "CHECKING FOR UPDATES...";
    subtitle = "ASKING GITHUB FOR THE RELEASES";
    status.clear();
    notes.clear();
    refreshKeys();
}

void UpdatePanel::showAnswer (const paragon::updates::Answer& answer, const juce::String& currentVersion, const juce::String& notesEndAt)
{
    if (! answer.reached)
    {
        showFailed (answer.error);
        return;
    }
    status.clear();
    if (! answer.newer)
    {
        state = State::upToDate;
        title = "UP TO DATE: " + currentVersion;
        subtitle = "THE NEWEST RELEASE IS " + answer.newest + ". NOTHING TO DO.";
        notes.clear();
    }
    else
    {
        state = State::ready;
        title = answer.newest + " IS READY";
        subtitle = "YOU HAVE " + currentVersion + ". " + juce::String ((int) answer.since.size())
                 + (answer.since.size() == 1 ? " NEW VERSION" : " NEW VERSIONS") + ", NEWEST FIRST"
                 + (answer.asset.has_value() ? " (THE ZIP: " + sizeText (answer.asset->size) + ")" : juce::String());
        notes.setText (answer.notesText (notesEndAt), false);
        notes.moveCaretToTop (false);
        if (! answer.asset.has_value())
            status = answer.noAsset;
    }
    refreshKeys();
    updateNow.setEnabled (state == State::ready && answer.asset.has_value());
    downloadOnly.setEnabled (state == State::ready && answer.asset.has_value());
}

void UpdatePanel::showFailed (const juce::String& why)
{
    state = State::failed;
    title = "COULDN'T CHECK FOR UPDATES";
    subtitle = why.toUpperCase();
    notes.clear();
    refreshKeys();
}

void UpdatePanel::showInstalled (const juce::String& version)
{
    state = State::installed;
    title = "UPDATED TO " + version;
    subtitle = "THE NEW VERSION IS RUNNING. YOUR SETTINGS, SONGS AND PLUG-INS ARE AS THEY WERE.";
    notes.clear();
    refreshKeys();
}

void UpdatePanel::showNotInstalled (const juce::String& version, const juce::String& why)
{
    state = State::notInstalled;
    title = "THE UPDATE TO " + version + " DIDN'T FINISH";
    subtitle = why.toUpperCase();
    notes.clear();
    refreshKeys();
}

void UpdatePanel::setStatus (const juce::String& text)
{
    status = text;
    repaint();
}

void UpdatePanel::setBusy (bool busy)
{
    for (auto* b : { &updateNow, &downloadOnly, &later, &checkAgain })
        b->setEnabled (! busy);
}

void UpdatePanel::refreshKeys()
{
    const auto ready = state == State::ready;
    updateNow.setVisible (ready);
    downloadOnly.setVisible (ready);
    later.setVisible (ready);
    checkAgain.setVisible (! ready && state != State::checking && state != State::idle);
    notes.setVisible (ready);
    for (auto* b : { &updateNow, &downloadOnly, &later, &checkAgain })
        b->setEnabled (true);
    resized();
    repaint();
}

void UpdatePanel::paint (juce::Graphics& g)
{
    g.setFont (ParagonLookAndFeel::titleFont (30.0f));
    const auto lit = state == State::ready || state == State::installed;
    if (lit)
        ParagonColours::setTextFill (g, ParagonColours::accent, title, titleArea.toFloat(), juce::Justification::centredLeft);
    else
        g.setColour (ParagonColours::text);
    g.drawText (title, titleArea, juce::Justification::centredLeft, false);
    g.setColour (ParagonColours::textDim);
    g.setFont (ParagonLookAndFeel::textFont (14.0f));
    g.drawFittedText (subtitle, subtitleArea, juce::Justification::topLeft, 2);
    if (status.isNotEmpty())
    {
        g.setColour (ParagonColours::text);
        g.setFont (ParagonLookAndFeel::textFont (14.0f));
        g.drawFittedText (status, statusArea, juce::Justification::centredLeft, 2);
    }
}

void UpdatePanel::resized()
{
    auto area = getLocalBounds();
    titleArea = area.removeFromTop (40);
    subtitleArea = area.removeFromTop (40);
    area.removeFromTop (8);
    statusArea = area.removeFromBottom (36);
    area.removeFromBottom (6);
    auto keys = area.removeFromBottom (36);
    if (state == State::ready)
    {
        updateNow.setBounds (keys.removeFromLeft (180));
        keys.removeFromLeft (10);
        downloadOnly.setBounds (keys.removeFromLeft (180));
        keys.removeFromLeft (10);
        later.setBounds (keys.removeFromLeft (120));
        area.removeFromBottom (12);
        notes.setBounds (area);
    }
    else
        checkAgain.setBounds (keys.removeFromLeft (180));
}
