#pragma once

#include "engine/Updates.h"

#include <juce_audio_processors/juce_audio_processors.h>

#include <vector>

// THE UPDATES PAGE (0.323.0, the owner: CHECK FOR UPDATES grown into a page like PR7-U's, updating the studio
// and every Paragon plug-in it finds, each in the folder it's already in).
//
// Which plug-ins: every VST3 whose name is "Paragon PR7-<letters>": the scanned ones (PLUGINS), the Backline the
// studio found (PR7-K, PR7-D, PR7-G), and any "Paragon PR7-*.vst3" lying in the plug-in folders (found by name:
// nothing is loaded to list it). Each one's repository is ARYEZ/Paragon-PR7-<letters> and its zip ends
// "-<OS>-VST3.zip" (every family member's releases are made that way); its version is the one in its own
// Contents/Resources/moduleinfo.json (written by the build), else the scan's.
//
// Replacing one: a plug-in's .vst3 folder can't be replaced while a program has it loaded (Windows keeps the
// file; the studio keeps every plug-in it loaded in memory until it closes, since 0.80.1). So:
// - not loaded in this session: the old folder is renamed "<name>.vst3.old" (refused while another program,
//   a DAW, holds it: then it waits as below), the new one copied in its place, the old one deleted;
// - loaded here, or held elsewhere: the new folder waits (unpacked in the updates folder) and a helper copies
//   it in once the studio has closed (the same helper as the studio's own update); at the next start each
//   waiting copy is checked against the files it should have put there, and the Hub says which didn't take.
namespace pr7s
{
    // "Paragon PR7-K" -> "K"; "Paragon PR7-K.vst3" too. Not a family member: empty.
    juce::String familyMemberOf (const juce::String& pluginName);
    // A line saying what a member is (ours; unknown letters: a plain "Paragon plug-in").
    juce::String familyDescription (const juce::String& member);

    // The .vst3 holding a plug-in's file (the bundle folder, or a single .vst3 file); none: the file itself.
    juce::File vst3BundleOf (const juce::String& fileOrIdentifier);
    // The "Version" in a bundle's Contents/Resources/moduleinfo.json (empty when there's none).
    juce::String bundleVersion (const juce::File& bundle);
    // Whether a bundle's moduleinfo.json says it's an instrument.
    bool bundleIsInstrument (const juce::File& bundle);

    struct FamilyApp
    {
        bool isStudio = false;
        juce::String name, member, description;
        juce::File bundle;            // the plug-in's .vst3 (the studio: its program)
        juce::String installed;       // its version (empty: not known)
        bool instrument = false;
        paragon::updates::UpdateSource source;
    };

    // Where a plug-in's update is downloaded and unpacked: <root>/<name>.
    paragon::updates::UpdateSource pluginUpdateSource (const juce::String& member, const juce::String& installed,
                                                       const juce::File& downloadRoot);

    // Every family plug-in among `types` (VST3 only) and lying in `folders` (by name), one per bundle (the
    // same plug-in in two places: two), A to Z then by folder. Nothing under `downloadRoot` (the waiting copies).
    std::vector<FamilyApp> findFamilyPlugins (const juce::Array<juce::PluginDescription>& types,
                                              const juce::StringArray& folders, const juce::File& downloadRoot);

    // (0.326.0, the owner) What a studio update copies into the studio's folder: each top-level file and folder of
    // the unpacked zip on its own, except a family plug-in's .vst3 (the Backline: PR7-K, PR7-D, PR7-G) when a copy
    // of the same name already lies outside the studio's folder among `bundlesElsewhere` (the owner keeps them on
    // their own plug-in drive and deleted the ones beside the studio: an update put them back). Those left out are
    // named in `leftOut`. A fresh unzip still has all of them.
    std::vector<paragon::updates::Copy> studioUpdateCopies (const juce::File& unpackedRoot, const juce::File& appFolder,
                                                            const juce::Array<juce::File>& bundlesElsewhere,
                                                            juce::StringArray& leftOut);

    // In an unpacked zip: the child (file or folder) called `bundleName`, at the top or below.
    juce::File findBundleIn (const juce::File& unpacked, const juce::String& bundleName);
    // True when every file under `staged` is in `bundle` with the same contents (a copy that took).
    bool bundleMatches (const juce::File& bundle, const juce::File& staged);

    enum class InstallOutcome { done, inUse, failed };
    // The swap described above. `error` says why when not done.
    InstallOutcome installBundleNow (const juce::File& staged, const juce::File& bundle, juce::String& error);
    // "<name>.vst3.old" left by an earlier swap (the old one still held then): deleted when it can be.
    void removeOldBundles (const juce::File& bundle);

    // Did the studio load this plug-in in this session? (KeepLoaded's record.)
    bool wasPluginLoaded (const juce::File& bundle);

    // Plug-in updates waiting for the studio to close (settings `pluginUpdatesPending`; without a settings file
    // kept in memory for the run).
    struct PendingUpdate
    {
        juce::String name, version;
        juce::File staged, bundle;
        bool handed = false;   // a helper was started for it (checked at the next start)
    };

    class PendingUpdates
    {
    public:
        explicit PendingUpdates (juce::PropertiesFile* settings) : settings (settings) {}

        std::vector<PendingUpdate> get() const;
        int countWaiting() const;                 // not handed yet
        void add (const PendingUpdate&);          // replaces one for the same bundle
        void remove (const juce::File& bundle);
        // The waiting ones' copies (staged folder over the bundle), marked handed and saved.
        std::vector<paragon::updates::Copy> takeForHelper();

        struct Outcome { std::vector<PendingUpdate> done, failed; };
        // The handed ones checked (bundleMatches) and taken off the list; the done ones' staged folders deleted.
        Outcome takeFinished();

        // (Main's shutdown) Anything waiting: a helper that copies it once this process has ended. False: none, or
        // the helper didn't start (`error`).
        bool handToHelperOnQuit (const juce::File& folder, juce::String& error);

        static void clearForTests();

    private:
        juce::PropertiesFile* settings = nullptr;
        void store (const std::vector<PendingUpdate>&);
    };
}
