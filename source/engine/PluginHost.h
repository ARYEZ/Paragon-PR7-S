#pragma once

#include <juce_audio_processors/juce_audio_processors.h>

#include "Project.h"

#include <map>
#include <optional>

namespace pr7s
{
    // Finding and loading instruments. The VST3 instruments found by a scan
    // are remembered in the studio's settings file, so the scan isn't needed
    // every time; the PLUGINS window (Windows.h) runs scans.
    class PluginHost final : private juce::ChangeListener
    {
    public:
        // `settings`: where the plugin list is kept (none: not kept, for tests).
        // `findStudioSynth`: look for PR7-K (off for tests, so they hear the same synth everywhere).
        explicit PluginHost (juce::PropertiesFile* settings, bool findStudioSynth = true);
        ~PluginHost();

        juce::AudioPluginFormatManager& getFormats() noexcept { return formats; }
        juce::KnownPluginList& getKnownPlugins() noexcept { return known; }
        // (0.323.1) A plug-in updated in place: the scanned list's entries from that .vst3 take the new version, so
        // PLUGINS shows it without a rescan. Nothing is loaded. Returns how many entries changed.
        int noteBundleVersion (const juce::File& bundle, const juce::String& version);

        // The VST3 instruments found so far, sorted by maker then name; and the effects.
        juce::Array<juce::PluginDescription> getInstruments() const;
        juce::Array<juce::PluginDescription> getEffects() const;

        // Makes a track's instrument, with its saved settings put back (the
        // Paragon Synth, or the VST3 plugin; none, with `error` set, if it
        // can't be loaded, such as a project from a computer without it).
        // Message thread only.
        std::unique_ptr<juce::AudioPluginInstance> create (const Instrument&, double sampleRate, int blockSize,
                                                           juce::String& error);

        // Makes an insert's effect, with its saved settings put back (none,
        // with `error` set, if it can't be loaded). Message thread only.
        std::unique_ptr<juce::AudioPluginInstance> createEffect (const Insert&, double sampleRate, int blockSize, juce::String& error);

        // Where a crashing plugin is noted during a scan, so it's skipped next time.
        static juce::File deadMansPedalFile();

        // The studio's synth (0.9.11, the owner asked): Paragon PR7-K, the
        // family's synth, from beside the app (it ships with it) or the VST3
        // folders, the newest found. A new track plays it; a song's "built
        // in" tracks open on it. Not found (or not looked for: tests), the
        // old Paragon Synth stands in so a track never comes up silent.
        const juce::PluginDescription* getStudioSynth();
        bool isStudioSynthFound() { return getStudioSynth() != nullptr; }
        static juce::String studioSynthName();   // what the menus call it
        static juce::String describe (const juce::PluginDescription&);   // name, maker, version, file (for the session log)
        static constexpr const char* studioSynthFile = "Paragon PR7-K.vst3";

        // THE BACKLINE (0.107.0, the owner: the family's instruments ship with the studio): the studio's drums,
        // Paragon PR7-D, found the same way (beside the app, then the VST3 folders, the newest). New drum tracks play
        // it (Studio::drumsInstrument); none found: the studio's synth as before. Not looked for in tests.
        const juce::PluginDescription* getStudioDrums();
        bool isStudioDrumsFound() { return getStudioDrums() != nullptr; }
        static constexpr const char* studioDrumsFile = "Paragon PR7-D.vst3";
        // (0.204.0) And the studio's guitar effects, Paragon PR7-G (a VST3 effect): ARCHITECT puts it on the
        // inserts of the lead, clean and acoustic guitar lanes' tracks with a suggested tone (GuitarTones.h).
        const juce::PluginDescription* getStudioGuitar();
        bool isStudioGuitarFound() { return getStudioGuitar() != nullptr; }
        static constexpr const char* studioGuitarFile = "Paragon PR7-G.vst3";

        // (0.310.0, the owner moved every plug-in to G:\Paragon Studio\Plugins so they can update themselves):
        // a plug-in whose saved file isn't there any more is found again by its ID (the VST3 class id JUCE keeps
        // as uniqueId / deprecatedUid; else the same name and maker): first among the scanned plug-ins whose file
        // is there, then by its file's name in the plug-in folders (the VST3 folders, PLUGINS' scan folders, the
        // folders the scanned plug-ins live in). `d` is changed to the found one (true); the scanned list follows
        // (the old place taken off, the new one added). Each missing path is looked for once a session.
        bool relocate (juce::PluginDescription& d);
        juce::StringArray pluginFolders() const;   // where plug-ins are looked for (no repeats)
        int getRelocations() const noexcept { return relocations; }
        // (0.323.0, the UPDATES page) The Backline plug-ins already found (none looked for here: nothing is loaded).
        juce::Array<juce::PluginDescription> getFoundBackline() const;

    private:
        void changeListenerCallback (juce::ChangeBroadcaster*) override;   // the list changed: keep it

        juce::AudioPluginFormatManager formats;
        juce::KnownPluginList known;
        juce::PropertiesFile* settings = nullptr;
        bool findStudioSynth = true, studioSynthLooked = false, studioDrumsLooked = false, studioGuitarLooked = false;
        std::optional<juce::PluginDescription> studioSynth, studioDrums, studioGuitar;
        // The newest instrument (or, `instrument` false, effect) in `file` beside the app or in the VST3 folders (the Backline's search).
        // (0.310.0: the plug-in folders too, so a Backline moved with the others is found.)
        std::optional<juce::PluginDescription> findBackline (const char* file, bool instrument = true) const;
        std::map<juce::String, std::optional<juce::PluginDescription>> moved;   // (missing path, kind, ID, name -> what was found)
        int relocations = 0;
        // (0.324.0) The folder list kept by what it's made from (the scan folders' text and the scanned files'
        // paths, hashed: no file asked); and the folders' files by name (lower case), made once for that list:
        // a walk that doesn't go into .vst3 bundles or into a folder inside another listed one.
        mutable std::size_t foldersKey = 0;
        mutable juce::StringArray foldersKept;
        mutable bool foldersMade = false;
        mutable std::size_t indexKey = 0;
        mutable bool indexMade = false;
        mutable std::map<juce::String, juce::StringArray> filesByName;
        mutable int folderWalks = 0;
        std::size_t foldersInputKey() const;
    public:
        int getFolderWalks() const noexcept { return folderWalks; }   // (tests)
    };
}
