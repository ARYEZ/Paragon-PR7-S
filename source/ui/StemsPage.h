#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

#include "engine/Studio.h"

#include <atomic>

// (0.277.0) SEPARATE STEMS: what an audio event will be split into, the models (downloaded the first time:
// about 1.2 GB from our repo's stem-models release into Documents/Paragon PR7-S/Stem Models), the quality
// (BEST: Demucs's pieces half overlapping and two passes, a little cleaner, slower; FASTER) and where it
// runs (THE GRAPHICS CARD through DirectML, or THE PROCESSOR). SEPARATE closes the page and calls `onSeparate`
// (MainView runs Studio::separateStems with the progress box). Settings keys `stemBest`, `stemGraphicsCard`.
class StemsPage final : public juce::Component, private juce::Timer
{
public:
    StemsPage (pr7s::Studio&, int partId);
    ~StemsPage() override;
    void paint (juce::Graphics&) override;
    void resized() override;

    pr7s::StemOptions getOptions() const;
    bool modelsReady() const;          // what this separation needs
    bool allModelsThere() const;       // (0.335.0) and the note models
    void startDownload();              // DOWNLOAD THE MODELS
    bool isDownloading() const noexcept { return downloader != nullptr; }
    std::function<void (const pr7s::StemOptions&)> onSeparate;
    std::function<void()> onClose;

    static void show (juce::Component& around, pr7s::Studio&, int partId, std::function<void (const pr7s::StemOptions&)> separate);

    juce::ToggleButton best { "BEST (A LITTLE CLEANER, SLOWER)" }, faster { "FASTER" },
                       card { "THE GRAPHICS CARD" }, processor { "THE PROCESSOR" },
                       toMidi { "THEN EVERY STEM TO MIDI (THE DRUMS ONTO PR7-D'S MAP)" },
                       sixStems { "SIX STEMS: THE GUITAR AND PIANO ON TRACKS OF THEIR OWN TOO" };
    juce::TextButton downloadKey { "DOWNLOAD THE MODELS (1.2 GB)" }, separateKey { "SEPARATE" }, cancelKey { "CANCEL" };

private:
    struct Download;
    void timerCallback() override;
    void refresh();
    pr7s::Studio& studio;
    const int partId;
    juce::String eventText, runtimeText;
    std::unique_ptr<Download> downloader;
    juce::String downloadText;
    double downloadProgress = -1.0;
};
