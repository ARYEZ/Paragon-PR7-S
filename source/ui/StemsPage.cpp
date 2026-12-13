#include "ui/StemsPage.h"

#include "ui/ParagonLookAndFeel.h"

namespace
{
    juce::FontOptions font (float height, int style = juce::Font::bold) { return ParagonLookAndFeel::textFont (height, style); }
    constexpr int qualityGroup = 5301, deviceGroup = 5302;
}

// The models fetched one after another on a thread of its own: each into "<file>.part", renamed when whole.
struct StemsPage::Download final : public juce::Thread
{
    explicit Download (juce::File f) : juce::Thread ("PR7-S stem models"), folder (std::move (f)) { startThread(); }
    ~Download() override { stopThread (10000); }

    void run() override
    {
        folder.createDirectory();
        juce::int64 total = 0, done = 0;
        for (const auto& m : pr7s::stemModelFiles())
            if (! folder.getChildFile (m.file).existsAsFile())
                total += m.bytes;
        for (const auto& m : pr7s::stemModelFiles())
        {
            const auto target = folder.getChildFile (m.file);
            if (target.existsAsFile())
                continue;
            {
                const juce::ScopedLock hold (lock);
                what = juce::String ("Downloading ") + m.what;
            }
            const auto part = folder.getChildFile (juce::String (m.file) + ".part");
            part.deleteFile();
            auto stream = juce::URL (pr7s::stemModelUrl (m.file))
                              .createInputStream (juce::URL::InputStreamOptions (juce::URL::ParameterHandling::inAddress)
                                                      .withConnectionTimeoutMs (30000)
                                                      .withNumRedirectsToFollow (8));
            if (stream == nullptr)
            {
                fail ("Couldn't reach " + pr7s::stemModelUrl (m.file) + " (is the computer online?)");
                return;
            }
            const auto told = stream->getTotalLength();
            std::unique_ptr<juce::FileOutputStream> out (part.createOutputStream());
            if (out == nullptr || ! out->openedOk())
            {
                fail ("Couldn't write in " + folder.getFullPathName());
                return;
            }
            juce::HeapBlock<char> buffer (1 << 20);
            juce::int64 got = 0;
            while (! threadShouldExit())
            {
                const auto n = stream->read (buffer, 1 << 20);
                if (n <= 0)
                    break;
                if (! out->write (buffer, (size_t) n))
                {
                    fail ("The disk is full? Couldn't write " + part.getFullPathName());
                    return;
                }
                got += n;
                progress = total > 0 ? (double) (done + got) / (double) total : 0.0;
            }
            out.reset();
            if (threadShouldExit())
            {
                part.deleteFile();
                return;
            }
            // (0.280.0) Whole when it's what the server said it sends (the listed size only drives the bar: a
            // model converted again may differ by a few bytes, and 0.278.0 refused the right file for that).
            const auto expected = told > 0 ? told : m.bytes;
            if (got != expected)
            {
                part.deleteFile();
                fail ("The download of " + juce::String (m.file) + " stopped short (" + juce::String (got) + " of " + juce::String (expected) + " bytes): try again.");
                return;
            }
            part.moveFileTo (target);
            done += got;
        }
        finished = true;
    }

    void fail (const juce::String& why)
    {
        const juce::ScopedLock hold (lock);
        error = why;
        failed = true;
    }

    juce::String getWhat() const { const juce::ScopedLock hold (lock); return failed ? error : what; }

    const juce::File folder;
    juce::CriticalSection lock;
    juce::String what, error;
    std::atomic<double> progress { 0.0 };
    std::atomic<bool> finished { false }, failed { false };
};

StemsPage::StemsPage (pr7s::Studio& s, int part) : studio (s), partId (part)
{
    const auto at = studio.findPart (partId);
    if (const auto* t = at ? studio.getProject().findTrack (at->first) : nullptr)
    {
        const auto& p = t->parts[(size_t) at->second];
        eventText = (p.name.isNotEmpty() ? p.name : t->name)
                    + ": " + juce::String (studio.getProject().tempoMap().secondsBetween (p.start, p.end()), 1) + " S";
    }
    runtimeText = pr7s::StemRuntime::describe();
    auto* settings = studio.getSettings();
    const auto wantsBest = settings == nullptr || settings->getBoolValue ("stemBest", true);
    const auto wantsCard = settings == nullptr || settings->getBoolValue ("stemGraphicsCard", true);
    best.setRadioGroupId (qualityGroup);
    faster.setRadioGroupId (qualityGroup);
    card.setRadioGroupId (deviceGroup);
    processor.setRadioGroupId (deviceGroup);
    best.setToggleState (wantsBest, juce::dontSendNotification);
    faster.setToggleState (! wantsBest, juce::dontSendNotification);
    const auto hasCard = pr7s::StemRuntime::canUseGraphicsCard();
    card.setToggleState (wantsCard && hasCard, juce::dontSendNotification);
    processor.setToggleState (! (wantsCard && hasCard), juce::dontSendNotification);
    card.setEnabled (hasCard);
    toMidi.setToggleState (settings == nullptr || settings->getBoolValue ("stemMidi", true), juce::dontSendNotification);
    sixStems.setToggleState (settings != nullptr && settings->getBoolValue ("stemSix", false), juce::dontSendNotification);
    sixStems.onClick = [this] { refresh(); repaint(); };
    for (auto* box : { &best, &faster, &card, &processor, &toMidi, &sixStems })
    {
        box->setColour (juce::ToggleButton::textColourId, ParagonColours::text);
        box->setColour (juce::ToggleButton::tickColourId, ParagonColours::accent);
        box->setWantsKeyboardFocus (false);
        addAndMakeVisible (*box);
    }
    for (auto* key : { &downloadKey, &separateKey, &cancelKey })
    {
        key->setColour (juce::TextButton::buttonColourId, juce::Colour (0xff151217));
        key->setColour (juce::TextButton::textColourOffId, ParagonColours::text);
        addAndMakeVisible (*key);
    }
    separateKey.setColour (juce::TextButton::textColourOffId, ParagonColours::accent);
    downloadKey.onClick = [this] { startDownload(); };
    separateKey.onClick = [this]
    {
        if (! modelsReady())
            return;
        if (auto* st = studio.getSettings())
        {
            st->setValue ("stemBest", best.getToggleState());
            st->setValue ("stemGraphicsCard", card.getToggleState());
            st->setValue ("stemMidi", toMidi.getToggleState());
            st->setValue ("stemSix", sixStems.getToggleState());
        }
        const auto options = getOptions();
        auto separate = onSeparate;
        auto close = onClose;
        if (close)
            close();   // (this page goes with its window)
        if (separate)
            separate (options);
    };
    cancelKey.onClick = [this] { if (onClose) onClose(); };
    refresh();
    setSize (560, 480);
}

StemsPage::~StemsPage()
{
    stopTimer();
    downloader.reset();
}

pr7s::StemOptions StemsPage::getOptions() const
{
    pr7s::StemOptions o;
    o.best = best.getToggleState();
    o.graphicsCard = card.getToggleState();
    o.toMidi = toMidi.getToggleState();
    o.sixStems = sixStems.getToggleState();
    return o;
}

bool StemsPage::modelsReady() const
{
    // (0.335.0) What this separation needs (the six-stem model only when SIX STEMS is ticked); the others
    // (the note models) still offered by DOWNLOAD.
    for (const auto& missing : pr7s::missingStemModels (studio.getStemModelFolder()))
        if (missing.startsWith ("bs_roformer") || missing.startsWith ("htdemucs_ft") || missing.startsWith ("scnet")
            || (missing == "htdemucs_6s.onnx" && sixStems.getToggleState()))
            return false;
    return true;
}

bool StemsPage::allModelsThere() const
{
    return pr7s::missingStemModels (studio.getStemModelFolder()).empty();
}

void StemsPage::startDownload()
{
    if (downloader != nullptr || allModelsThere())
        return;
    downloader = std::make_unique<Download> (studio.getStemModelFolder());
    downloadProgress = 0.0;
    downloadText = "Starting the download";
    startTimerHz (10);
    refresh();
}

void StemsPage::timerCallback()
{
    if (downloader == nullptr)
    {
        stopTimer();
        return;
    }
    downloadProgress = downloader->progress.load();
    downloadText = downloader->getWhat();
    if (downloader->finished || downloader->failed)
    {
        const auto failed = downloader->failed.load();
        downloader.reset();
        stopTimer();
        if (! failed)
            downloadText = {};
        downloadProgress = -1.0;
    }
    refresh();
    repaint();
}

void StemsPage::refresh()
{
    const auto ready = modelsReady();
    juce::int64 missingBytes = 0;
    for (const auto& m : pr7s::stemModelFiles())
        if (! studio.getStemModelFolder().getChildFile (m.file).existsAsFile())
            missingBytes += m.bytes;
    downloadKey.setButtonText (ready ? "DOWNLOAD THE NEW MODELS (" + juce::String ((double) missingBytes / 1.0e6, 0) + " MB)"
                                     : "DOWNLOAD THE MODELS (" + juce::String ((double) missingBytes / 1.0e9, 1) + " GB)");
    downloadKey.setVisible (missingBytes > 0);
    downloadKey.setEnabled (downloader == nullptr);
    separateKey.setEnabled (ready && downloader == nullptr && pr7s::StemRuntime::isAvailable());
}

void StemsPage::paint (juce::Graphics& g)
{
    g.fillAll (juce::Colour (0xff0c0a0d));
    ParagonColours::setFill (g, ParagonColours::accent, juce::Rectangle<float> (0.0f, 0.0f, (float) getWidth(), 3.0f));
    g.fillRect (0, 0, getWidth(), 3);
    auto area = getLocalBounds().reduced (18, 0);
    g.setColour (ParagonColours::text);
    g.setFont (ParagonLookAndFeel::titleFont (15.0f));
    g.drawText ("SEPARATE STEMS", area.withTrimmedTop (12).withHeight (24), juce::Justification::centredLeft, false);
    g.setFont (font (12.5f, juce::Font::plain));
    g.setColour (ParagonColours::textDim);
    g.drawText (eventText.toUpperCase() + (sixStems.getToggleState() ? " INTO VOCALS, DRUMS, BASS, GUITAR, PIANO AND OTHER"
                                                                     : " INTO VOCALS, DRUMS, BASS AND OTHER, ON TRACKS OF THEIR OWN"),
                area.withTrimmedTop (38).withHeight (18), juce::Justification::centredLeft, true);
    g.setFont (font (12.0f));
    g.drawText ("QUALITY", area.withTrimmedTop (122).withHeight (16), juce::Justification::centredLeft, false);
    g.drawText ("RUN ON", area.withTrimmedTop (206).withHeight (16), juce::Justification::centredLeft, false);
    // The models and the runtime.
    g.setFont (font (12.5f, juce::Font::plain));
    const auto ready = modelsReady();
    const auto modelsLine = ready ? juce::String ("MODELS: READY (") + studio.getStemModelFolder().getFullPathName() + ")"
                                  : juce::String ("MODELS: NOT ALL DOWNLOADED YET (ABOUT 1.2 GB, ONCE)");
    g.setColour (ready ? ParagonColours::text : ParagonColours::textDim);
    g.drawText (modelsLine, area.withTrimmedTop (62).withHeight (18), juce::Justification::centredLeft, true);
    g.setColour (pr7s::StemRuntime::isAvailable() ? ParagonColours::textDim : ParagonColours::accent);
    g.drawText (runtimeText.toUpperCase(), area.withTrimmedTop (288).withHeight (18), juce::Justification::centredLeft, true);
    if (downloadText.isNotEmpty())
    {
        g.setColour (ParagonColours::text);
        g.drawText (downloadText.toUpperCase(), area.withTrimmedTop (306).withHeight (18), juce::Justification::centredLeft, true);
    }
    if (downloadProgress >= 0.0)
    {
        const auto bar = area.withTrimmedTop (328).withHeight (8).toFloat();
        g.setColour (juce::Colour (0xff151217));
        g.fillRoundedRectangle (bar, 3.0f);
        const auto lit = bar.withWidth (bar.getWidth() * (float) juce::jlimit (0.0, 1.0, downloadProgress));
        ParagonColours::setFill (g, ParagonColours::accent, lit);
        g.fillRoundedRectangle (lit, 3.0f);
    }
}

void StemsPage::resized()
{
    auto area = getLocalBounds().reduced (18, 0);
    downloadKey.setBounds (area.withTrimmedTop (84).withHeight (28).withWidth (260));
    best.setBounds (area.withTrimmedTop (140).withHeight (28));
    faster.setBounds (area.withTrimmedTop (168).withHeight (28));
    card.setBounds (area.withTrimmedTop (224).withHeight (28));
    processor.setBounds (area.withTrimmedTop (252).withHeight (28));
    toMidi.setBounds (area.withTrimmedTop (350).withHeight (28));
    sixStems.setBounds (area.withTrimmedTop (378).withHeight (28));
    auto keys = getLocalBounds().reduced (18, 0).removeFromBottom (54).withTrimmedBottom (14);
    cancelKey.setBounds (keys.removeFromRight (110));
    keys.removeFromRight (10);
    separateKey.setBounds (keys.removeFromRight (140));
}

void StemsPage::show (juce::Component& around, pr7s::Studio& studio, int partId, std::function<void (const pr7s::StemOptions&)> separate)
{
    auto page = std::make_unique<StemsPage> (studio, partId);
    page->onSeparate = std::move (separate);
    juce::DialogWindow::LaunchOptions o;
    o.dialogTitle = "Paragon PR7-S: Separate Stems";
    o.dialogBackgroundColour = juce::Colour (0xff0c0a0d);
    o.escapeKeyTriggersCloseButton = true;
    o.useNativeTitleBar = true;
    o.resizable = false;
    o.componentToCentreAround = &around;
    auto* raw = page.get();
    o.content.setOwned (page.release());
    auto* window = o.launchAsync();
    juce::Component::SafePointer<juce::DialogWindow> safe (window);
    raw->onClose = [safe]
    {
        if (safe != nullptr)
            juce::MessageManager::callAsync ([safe] { if (safe != nullptr) delete safe.getComponent(); });
    };
}
