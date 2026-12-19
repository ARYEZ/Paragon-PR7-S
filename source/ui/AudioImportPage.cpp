#include "ui/AudioImportPage.h"

#include "ui/ParagonLookAndFeel.h"

namespace
{
    juce::FontOptions font (float height, int style = juce::Font::bold) { return ParagonLookAndFeel::textFont (height, style); }

    juce::String rateText (double rate)
    {
        return juce::String (rate / 1000.0, juce::approximatelyEqual (std::fmod (rate, 1000.0), 0.0) ? 0 : 1) + " KHZ";
    }
}

AudioImportPage::AudioImportPage (pr7s::Studio& s, const juce::Array<juce::File>& files, bool forSettings)
    : studio (s), settingsMode (forSettings)
{
    const auto songRate = studio.getImportSampleRate();
    rateKey.setButtonText ("CONVERT TO THE SONG'S SAMPLE RATE (" + rateText (songRate) + ")");
    for (auto* box : { &copyKey, &rateKey, &bitsKey, &splitKey, &followKey, &guessKey, &askKey })
    {
        box->setColour (juce::ToggleButton::textColourId, ParagonColours::text);
        box->setColour (juce::ToggleButton::tickColourId, ParagonColours::accent);
        box->setWantsKeyboardFocus (false);
        addAndMakeVisible (*box);
    }
    if (settingsMode)
        askKey.setButtonText ("OPEN THIS BOX ON EVERY IMPORT");
    for (int i = 0; i < pr7s::splitNameFormats().size(); ++i)
        nameBox.addItem (pr7s::splitNameFormats()[i], i + 1);
    addAndMakeVisible (nameBox);
    fileCount = files.size();
    tempoBox.setInputRestrictions (6, "0123456789.");
    tempoBox.setTextToShowWhenEmpty ("AS RECORDED", ParagonColours::textDim);
    tempoBox.setJustification (juce::Justification::centredLeft);
    tempoBox.setTooltip ("The tempo the file was recorded at. Typed, it's stretched to the song's tempo "
                         "(pitch kept); empty, it keeps its own speed");
    tempoBox.setVisible (! settingsMode);
    addChildComponent (tempoBox);
    for (auto* box : { &splitKey, &followKey })
        box->onClick = [this] { refreshEnabled(); };

    // What the files are, against the song.
    juce::AudioFormatManager formats;
    formats.registerBasicFormats();
    juce::StringArray lines;
    for (const auto& file : files)
    {
        if (lines.size() >= 4)
        {
            lines.add ("AND " + juce::String (files.size() - 4) + " MORE");
            break;
        }
        std::unique_ptr<juce::AudioFormatReader> reader (formats.createReaderFor (file));
        if (reader == nullptr)
        {
            lines.add (file.getFileName().toUpperCase() + ": NOT READABLE");
            continue;
        }
        const auto bits = pr7s::bitsOf (*reader);
        const auto loop = pr7s::loopInfoOf (*reader);
        auto line = file.getFileName().toUpperCase() + ": " + rateText (reader->sampleRate) + ", "
                    + (bits == 32 ? juce::String ("32-BIT FLOAT") : juce::String (bits) + "-BIT") + ", "
                    + (reader->numChannels > 1 ? "STEREO" : "MONO");
        line << (loop.beats > 0.0 ? ", A LOOP: " + juce::String (juce::roundToInt (loop.beats)) + " BEATS AT "
                                         + juce::String (loop.bpm, 1) + " BPM INSIDE IT"
                                  : ", NO TEMPO INSIDE IT");
        lines.add (line);
    }
    info = settingsMode ? juce::String ("USED FOR AUDIO FILES IMPORTED FROM OUTSIDE THE MEDIABAY (IMPORT, OR DRAGGED IN).")
                        : lines.joinIntoString ("\n");
    info << "\nTHE SONG: " << rateText (songRate) << ", 24-BIT. ITS TEMPO: "
         << juce::String (studio.getProject().bpmAt (studio.getEngine().getPosition()), 1) << " BPM.";

    setOptions (studio.getAudioImportOptions());
    askKey.setToggleState (settingsMode && studio.getAskOnAudioImport(), juce::dontSendNotification);

    for (auto* key : { &okKey, &cancelKey })
    {
        key->setColour (juce::TextButton::buttonColourId, juce::Colour (0xff151217));
        key->setColour (juce::TextButton::textColourOffId, ParagonColours::text);
        addAndMakeVisible (*key);
    }
    okKey.setButtonText (settingsMode ? "SAVE" : "IMPORT");
    okKey.setColour (juce::TextButton::textColourOffId, ParagonColours::accent);
    okKey.onClick = [this]
    {
        accept();
        const auto chosen = getOptions();
        if (! settingsMode && onImport)
            onImport (chosen);
        if (onClose)
            onClose();
    };
    cancelKey.onClick = [this] { if (onClose) onClose(); };
    setSize (620, 400 + (settingsMode ? 0 : 40) + 18 * juce::jmin (5, juce::jmax (1, files.size())));
}

void AudioImportPage::refreshEnabled()
{
    nameBox.setEnabled (splitKey.getToggleState());
    guessKey.setEnabled (followKey.getToggleState());
}

pr7s::AudioImportOptions AudioImportPage::getOptions() const
{
    pr7s::AudioImportOptions o;
    o.copyToFolder = copyKey.getToggleState();
    o.convertRate = rateKey.getToggleState();
    o.convertBits = bitsKey.getToggleState();
    o.splitChannels = splitKey.getToggleState();
    o.nameFormat = juce::jmax (0, nameBox.getSelectedId() - 1);
    o.followTempo = followKey.getToggleState();
    o.guessTempo = guessKey.getToggleState();
    const auto bpm = tempoBox.getText().getDoubleValue();
    o.fileBpm = tempoBox.isVisible() && bpm >= 20.0 && bpm <= 400.0 ? bpm : 0.0;
    return o;
}

void AudioImportPage::setFileTempo (double bpm)
{
    tempoBox.setText (bpm > 0.0 ? juce::String (bpm, 2).trimCharactersAtEnd ("0").trimCharactersAtEnd (".") : juce::String(),
                      juce::dontSendNotification);
}

void AudioImportPage::setOptions (const pr7s::AudioImportOptions& o)
{
    copyKey.setToggleState (o.copyToFolder, juce::dontSendNotification);
    rateKey.setToggleState (o.convertRate, juce::dontSendNotification);
    bitsKey.setToggleState (o.convertBits, juce::dontSendNotification);
    splitKey.setToggleState (o.splitChannels, juce::dontSendNotification);
    nameBox.setSelectedId (o.nameFormat + 1, juce::dontSendNotification);
    followKey.setToggleState (o.followTempo, juce::dontSendNotification);
    guessKey.setToggleState (o.guessTempo, juce::dontSendNotification);
    refreshEnabled();
}

void AudioImportPage::accept()
{
    studio.setAudioImportOptions (getOptions());
    if (settingsMode)
        studio.setAskOnAudioImport (askKey.getToggleState());
    else if (askKey.getToggleState())
        studio.setAskOnAudioImport (false);
}

void AudioImportPage::paint (juce::Graphics& g)
{
    g.fillAll (juce::Colour (0xff0c0a0d));
    ParagonColours::setFill (g, ParagonColours::accent, juce::Rectangle<float> (0.0f, 0.0f, (float) getWidth(), 3.0f));
    g.fillRect (0, 0, getWidth(), 3);
    auto area = getLocalBounds().reduced (18, 0);
    area.removeFromTop (12);
    g.setColour (ParagonColours::text);
    g.setFont (ParagonLookAndFeel::titleFont (15.0f));
    g.drawText (settingsMode ? "AUDIO IMPORT SETTINGS" : "IMPORT OPTIONS", area.removeFromTop (24), juce::Justification::centredLeft, false);
    g.setColour (ParagonColours::textDim);
    g.setFont (font (12.5f, juce::Font::plain));
    const auto lines = juce::StringArray::fromLines (info).size();
    g.drawFittedText (info, area.removeFromTop (18 * lines + 6), juce::Justification::topLeft, lines + 1);
    g.setFont (font (12.0f));
    const auto heading = [&g] (const juce::String& text, int y, int x, int w)
    {
        g.drawText (text, x, y, w, 16, juce::Justification::centredLeft, false);
    };
    heading ("THE FILE", copyKey.getY() - 20, 18, getWidth() - 36);
    heading ("TEMPO: A VOCAL OR SAMPLE KEEPS ITS OWN SPEED UNLESS YOU TYPE ITS TEMPO BELOW", followKey.getY() - 20, 18, getWidth() - 36);
    if (tempoBox.isVisible())
        heading (fileCount > 1 ? "THESE FILES' TEMPO (BPM)" : "THIS FILE'S TEMPO (BPM)", tempoBox.getY() + 6, 50, 230);
    if (nameBox.isVisible())
        heading ("NAMES", nameBox.getY(), nameBox.getX() - 70, 64);
}

void AudioImportPage::resized()
{
    auto area = getLocalBounds().reduced (18, 0);
    const auto lines = juce::StringArray::fromLines (info).size();
    area.removeFromTop (12 + 24 + 18 * lines + 6 + 22);
    copyKey.setBounds (area.removeFromTop (28));
    rateKey.setBounds (area.removeFromTop (28));
    bitsKey.setBounds (area.removeFromTop (28));
    splitKey.setBounds (area.removeFromTop (28));
    nameBox.setBounds (area.removeFromTop (28).withTrimmedLeft (110).withWidth (240));
    area.removeFromTop (28);
    followKey.setBounds (area.removeFromTop (28));
    guessKey.setBounds (area.removeFromTop (28));
    if (! settingsMode)
    {
        area.removeFromTop (8);
        tempoBox.setBounds (area.removeFromTop (28).withTrimmedLeft (270).withWidth (120));
        area.removeFromTop (4);
    }
    area.removeFromTop (10);
    askKey.setBounds (area.removeFromTop (28));
    auto keys = area.removeFromBottom (52).withSizeKeepingCentre (area.getWidth(), 32);
    cancelKey.setBounds (keys.removeFromRight (100));
    keys.removeFromRight (8);
    okKey.setBounds (keys.removeFromRight (100));
}

namespace
{
    void launch (juce::Component& around, AudioImportPage* page, const juce::String& title)
    {
        juce::DialogWindow::LaunchOptions options;
        options.content.setOwned (page);
        options.dialogTitle = "Paragon PR7-S: " + title;
        options.dialogBackgroundColour = juce::Colour (0xff0c0a0d);
        options.useNativeTitleBar = true;
        options.resizable = false;
        options.componentToCentreAround = &around;
        options.launchAsync();
        page->onClose = [page]
        {
            if (auto* dialog = page->findParentComponentOfClass<juce::DialogWindow>())
                dialog->exitModalState (0);   // deleted once its click is over
        };
    }
}

void AudioImportPage::show (juce::Component& around, pr7s::Studio& studio, const juce::Array<juce::File>& files,
                            std::function<void (const pr7s::AudioImportOptions&)> onImport)
{
    auto* page = new AudioImportPage (studio, files);
    page->onImport = std::move (onImport);
    launch (around, page, "Import Options");
}

void AudioImportPage::showSettings (juce::Component& around, pr7s::Studio& studio)
{
    launch (around, new AudioImportPage (studio, {}, true), "Audio Import Settings");
}
