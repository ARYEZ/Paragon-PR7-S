#pragma once

#include <juce_audio_utils/juce_audio_utils.h>

#include "engine/Studio.h"

// The studio's other windows. Each closes with its close button and is
// deleted by its owner (MainView) when it does.
namespace Windows
{
    // An instrument's own window (its editor, as its maker drew it).
    // A plugin's window (an instrument's or an effect's). It floats above the
    // studio while the studio is the program in front (0.9.12: it went
    // behind the studio's window, which spans three screens, and looked
    // closed), and stays open until closed (as the manual's plug-in windows).
    // The keys it doesn't use go to the studio (`onKey`: Space, R...).
    // (0.52.1) The right-hand screen's area (its usable part): where plug-in windows open.
    juce::Rectangle<int> rightmostScreenArea();
    // (0.60.0) Every open window drawn with the processor ("Software Renderer") or the graphics card (Direct2D on
    // Windows): those not already so are switched. Returns how many were. (Elsewhere there's one way: nothing to do.)
    int applyDrawing (bool software);

    class Instrument final : public juce::DocumentWindow,
                             private juce::Timer
    {
    public:
        // (0.52.2) `settings`: where each plug-in's window was left is kept there (by the plug-in's
        // name), and it opens there again; none kept (or off every screen now): the right-hand screen.
        Instrument (const juce::String& trackName, juce::AudioPluginInstance&, juce::PropertiesFile* settings = nullptr);
        ~Instrument() override;
        void closeButtonPressed() override;
        void moved() override;
        static juce::String placeKey (const juce::String& pluginName) { return "pluginWindow." + pluginName; }
        // (0.331.0, the owner's close that seemed to hang: the Save question sat under a plug-in window kept above
        // the studio) Above the studio only while the studio is in front and no box is waiting for an answer.
        static bool wantsOnTop (bool studioInFront, bool boxShown) { return studioInFront && ! boxShown; }
        bool keyPressed (const juce::KeyPress&) override;
        std::function<void()> onClose;
        std::function<bool (const juce::KeyPress&)> onKey;
        std::function<void()> onGone;   // (0.130.0: called as the window goes, however it goes)

    private:
        void timerCallback() override;
        void keepPlace();
        juce::String pluginName;
        juce::PropertiesFile* settings = nullptr;
        bool placed = false;   // (moves before it's shown aren't the owner's)
    };

    // The key editor or the mixer in a window of its own (their WINDOW
    // button): resizable, with a maximize button, so it can fill a screen or
    // be stretched across several. It shows its content but doesn't own it
    // (MainView does, and takes it back when this closes). Its keys go to the
    // studio's (onKey). Where it was (and whether maximized) is kept in the
    // settings file under `stateKey`, so it opens there again; the first time,
    // it fills the screen the studio is on.
    class ZoneWindow final : public juce::DocumentWindow
    {
    public:
        ZoneWindow (const juce::String& title, juce::Component& content, juce::PropertiesFile* settings, const juce::String& stateKey,
                    juce::Rectangle<int> studioOnScreen);
        ~ZoneWindow() override;
        void closeButtonPressed() override;
        bool keyPressed (const juce::KeyPress&) override;
        std::function<void()> onClose;
        std::function<bool (const juce::KeyPress&)> onKey;

    private:
        juce::PropertiesFile* settings;
        juce::String stateKey;
    };

    // RENDER IN PLACE (the manual's Render Selection / Render Tracks
    // dialog): how to render what's chosen. Its choices are kept for next time
    // (so Render with the last settings needs no page). It only asks: onRender
    // gets the choices, and MainView renders.
    class RenderPage final : public juce::Component
    {
    public:
        RenderPage (pr7s::Studio&, bool wholeTracks);
        void resized() override;
        void paint (juce::Graphics&) override;
        pr7s::Studio::RenderOptions getOptions() const;   // as chosen now
        void setWarning (const juce::String&);   // (0.52.1) a line in the accent colour over the note (none: hidden)
        juce::String getWarning() const { return warning.getText(); }
        static pr7s::Studio::RenderOptions keptOptions (juce::PropertiesFile*);   // the last ones chosen
        std::function<void (const pr7s::Studio::RenderOptions&)> onRender;
        std::function<void()> onCancel;
        juce::ComboBox mode, processing, tail, bits;
        juce::TextButton renderButton { "RENDER" }, cancelButton { "CANCEL" };

    private:
        pr7s::Studio& studio;
        bool wholeTracks = true;
        // (0.77.0, the owner) No choice for the original any more: it's always muted, disabled and hidden.
        juce::Label modeLabel, processingLabel, tailLabel, bitsLabel, sourceLabel, sourceText, note, warning;
    };

    // Where a window spanning all the screens goes: across them all, side by
    // side, as tall as the height they all share (so none of it is off a
    // shorter screen or under a taskbar). Screens stacked rather than side by
    // side: the box round them all. Given each screen's usable area.
    juce::Rectangle<int> spanOf (const juce::Array<juce::Rectangle<int>>& screens);
    juce::Rectangle<int> allScreensArea();   // the computer's screens, now

    // SETTINGS: the audio interface (which, its sample rate and buffer
    // size), the MIDI inputs, the unit's finish, and SPAN ALL SCREENS (the
    // studio's window across every screen; again: back on one).
    class Settings final : public juce::DocumentWindow
    {
    public:
        Settings (pr7s::Studio&, std::function<void()> toggleSpan, std::function<bool()> isSpanning);
        void closeButtonPressed() override;
        std::function<void()> onClose;

        // For tests: the buffer's line, whether RELOAD DRIVER is shown, a click on it.
        juce::String getBufferText();
        bool isReloadShown();
        void clickReload();
    };

    // EXPORT: what to write the mix as (which stretch of the song, the
    // sample rate, 16, 24 or 32-bit float, the click). The whole song rings
    // out after its end until the sound has died away (up to 30 s); the
    // cycle stops at its end, as the manual's exports do. It only asks:
    // onExport gets the choices, and MainView asks where and writes it. Its
    // choices but the range are kept in the settings file for next time.
    class ExportPage final : public juce::Component
    {
    public:
        ExportPage (pr7s::Studio&);
        void resized() override;
        void paint (juce::Graphics&) override;

        enum class Range { song, cycle, cycleMarkers };   // (0.51.0: cycle markers, a file each)
        void setRange (Range);
        pr7s::Studio::ExportOptions getOptions() const;   // as chosen now
        bool canExport() const;                           // the chosen range isn't empty
        // (0.51.0, the manual's Channel Selection) The main mix, or channels: a file each (stems).
        void setChannelsMode (bool channels);
        bool isChannelsMode() const { return channelsMode.getSelectedId() == 2; }
        void setChannelChosen (int trackId, bool chosen);
        void setCycleMarkerChosen (int index, bool chosen);
        pr7s::Studio::ExportBatch getBatch() const;
        bool isBatch() const;   // several files (or a channel): a folder is asked for, not a file

        std::function<void (const pr7s::Studio::ExportOptions&)> onExport;
        std::function<void (const pr7s::Studio::ExportBatch&)> onExportBatch;
        std::function<void()> onCancel;

        // (0.200.0, the owner asked, after the manual's File Type) WAVE, FLAC or MP3, each with its own options.
        enum class FileType { wave = 1, flac, mp3 };
        void setFileType (FileType);
        FileType getFileType() const { return (FileType) juce::jlimit (1, 3, fileType.getSelectedId()); }
        void setMp3Settings (const pr7s::Mp3Settings&);   // (tests) every MP3 field as given
        // (0.313.0, the owner asked) ARTWORK: a picture for an MP3's or FLAC's front cover (none: no picture).
        void setArtwork (const juce::File&);
        juce::File getArtwork() const { return artworkFile; }
        juce::Label artworkName;
        juce::TextButton artworkChoose { "CHOOSE..." }, artworkClear { "CLEAR" };
        juce::ComboBox range, rate, bits, channelsMode;
        juce::ComboBox fileType, flacBits, flacLevel, mp3Rate, mp3BitRate, genre;
        juce::ToggleButton highQuality { "High-quality mode" };
        juce::ToggleButton id3 { "Insert an ID3 tag" };
        juce::TextEditor title, artist, album, year, track, comment;
        juce::ToggleButton click { "Include the click" };
        juce::ToggleButton mono { "Mono (left and right as one channel)" };   // (0.82.6, the owner asked)
        juce::ToggleButton includeMaster { "Include the master's effects, EQ and fader" };
        juce::TextButton exportButton { "EXPORT..." }, cancelButton { "CANCEL" }, allKey { "ALL" }, noneKey { "NONE" };

    private:
        void keep();
        void refreshLists();
        void refreshType();   // (0.200.0) the chosen file type's rows shown, the page sized to them
        pr7s::Studio& studio;
        juce::Label rangeLabel, rateLabel, bitsLabel, note, channelsLabel;
        juce::Label typeLabel, levelLabel, bitRateLabel;
        juce::Label titleLabel, artistLabel, albumLabel, yearLabel, genreLabel, trackLabel, commentLabel;
        juce::Label artworkLabel;
        juce::File artworkFile;
        juce::Image artworkThumb;
        juce::Rectangle<int> artworkThumbArea;
        std::unique_ptr<juce::FileChooser> artworkChooser;
        int listHeight = 0;
        juce::Viewport listView;
        juce::Component listContent;
        std::vector<std::unique_ptr<juce::ToggleButton>> channelBoxes, markerBoxes;
        std::vector<int> channelIds, markerIndices;
        double interfaceRate = 48000.0;
        static constexpr double rates[] = { 44100.0, 48000.0, 88200.0, 96000.0 };
    };

    // PLUGINS: finds the VST3 instruments and effects on this computer
    // (OPTIONS > Scan for new or updated VST3 plug-ins) and lists them.
    class Plugins final : public juce::DocumentWindow
    {
    public:
        explicit Plugins (pr7s::Studio&);
        void closeButtonPressed() override;
        std::function<void()> onClose;
    };
}
