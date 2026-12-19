#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

#include "engine/Studio.h"

// (0.346.0) The Import Options box for audio files (the other DAW's Import Options dialog and
// its On Import Audio Files settings; AudioImport.h says what each does): opened on every import
// of files from outside the MediaBay while "ask" is on, with DON'T ASK AGAIN; also opened from
// HUB SETTINGS (`forSettings`: no files, OPEN THIS BOX ON EVERY IMPORT, SAVE).
class AudioImportPage final : public juce::Component
{
public:
    AudioImportPage (pr7s::Studio&, const juce::Array<juce::File>& files, bool forSettings = false);
    void paint (juce::Graphics&) override;
    void resized() override;

    pr7s::AudioImportOptions getOptions() const;
    void setOptions (const pr7s::AudioImportOptions&);
    juce::String getInfoText() const { return info; }
    void accept();   // IMPORT / SAVE: the choices kept as the settings (and DON'T ASK AGAIN taken)

    std::function<void (const pr7s::AudioImportOptions&)> onImport;   // (not in settings mode)
    std::function<void()> onClose;

    static void show (juce::Component& around, pr7s::Studio&, const juce::Array<juce::File>& files,
                      std::function<void (const pr7s::AudioImportOptions&)> onImport);
    static void showSettings (juce::Component& around, pr7s::Studio&);

    juce::ToggleButton copyKey { "COPY THE FILE INTO THE SONG'S AUDIO FOLDER" },
                       rateKey { "CONVERT TO THE SONG'S SAMPLE RATE" },
                       bitsKey { "CONVERT TO THE SONG'S BIT DEPTH (24-BIT)" },
                       splitKey { "SPLIT CHANNELS (A MONO TRACK PER SIDE)" },
                       followKey { "A LOOP WITH ITS TEMPO INSIDE FOLLOWS THE SONG'S TEMPO" },
                       guessKey { "ALSO LOOPS WITH A TEMPO IN THEIR NAME, OR FOUND BY LISTENING" },
                       askKey { "DON'T ASK AGAIN" };
    juce::ComboBox nameBox;
    // (0.347.0) THIS FILE'S TEMPO: typed BPM fits the file(s) to the song from it (empty: as recorded).
    juce::TextEditor tempoBox;
    void setFileTempo (double bpm);   // (tests)
    juce::TextButton okKey { "IMPORT" }, cancelKey { "CANCEL" };

private:
    void refreshEnabled();
    pr7s::Studio& studio;
    const bool settingsMode;
    juce::String info;   // what the files are, against the song
    int fileCount = 0;
};
