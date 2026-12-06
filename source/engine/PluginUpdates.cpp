#include "engine/PluginUpdates.h"
#include "engine/KeepLoaded.h"
#include "engine/SessionLog.h"

#include <algorithm>
#include <cstring>
#include <map>

namespace pr7s
{
    namespace
    {
        constexpr const char* familyPrefix = "Paragon PR7-";

        bool isVst3Path (const juce::String& path)
        {
            return path.endsWithIgnoreCase (".vst3");
        }

        juce::String moduleInfoText (const juce::File& bundle)
        {
            const auto info = bundle.getChildFile ("Contents").getChildFile ("Resources").getChildFile ("moduleinfo.json");
            return info.existsAsFile() ? info.loadFileAsString() : juce::String();
        }
    }

    juce::String familyMemberOf (const juce::String& pluginName)
    {
        auto name = pluginName.trim();
        if (name.endsWithIgnoreCase (".vst3"))
            name = name.dropLastCharacters (5);
        if (! name.startsWithIgnoreCase (familyPrefix))
            return {};
        const auto rest = name.substring ((int) std::strlen (familyPrefix)).trim();
        if (rest.isEmpty() || rest.length() > 3 || ! rest.containsOnly ("ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz"))
            return {};
        return rest.toUpperCase();
    }

    juce::String familyDescription (const juce::String& member)
    {
        static const std::map<juce::String, juce::String> lines {
            { "S", "The recording studio" },
            { "K", "Synth: the studio's own" },
            { "D", "The drums: the studio's drum kit" },
            { "G", "Guitar effects and tones" },
            { "B", "Bass effects" },
            { "V", "Vocal effects" },
            { "C", "Console channel strip" },
            { "I", "Guitar instrument" },
            { "O", "Orchestra instrument" },
            { "X", "Utility processor" } };
        const auto found = lines.find (member.toUpperCase());
        return found != lines.end() ? found->second : juce::String ("Paragon plug-in");
    }

    juce::File vst3BundleOf (const juce::String& fileOrIdentifier)
    {
        if (fileOrIdentifier.isEmpty() || ! juce::File::isAbsolutePath (fileOrIdentifier))
            return {};
        const juce::File file (fileOrIdentifier);
        // The outermost .vst3 on the way up (Paragon PR7-K.vst3/Contents/x86_64-win/Paragon PR7-K.vst3: the folder).
        juce::File bundle;
        for (auto f = file; f.getFullPathName().isNotEmpty() && f != f.getParentDirectory(); f = f.getParentDirectory())
            if (isVst3Path (f.getFileName()))
                bundle = f;
        return bundle != juce::File() ? bundle : file;
    }

    juce::String bundleVersion (const juce::File& bundle)
    {
        // (moduleinfo.json has trailing commas, which JUCE's JSON reader refuses: the first "Version" read by hand.
        // The top-level one comes before the classes'.)
        const auto text = moduleInfoText (bundle);
        const auto key = text.indexOf ("\"Version\"");
        if (key < 0)
            return {};
        const auto colon = text.indexOfChar (key, ':');
        const auto open = colon < 0 ? -1 : text.indexOfChar (colon, '"');
        const auto close = open < 0 ? -1 : text.indexOfChar (open + 1, '"');
        if (close < 0)
            return {};
        return text.substring (open + 1, close).trim();
    }

    bool bundleIsInstrument (const juce::File& bundle)
    {
        const auto text = moduleInfoText (bundle);
        return text.contains ("\"Instrument\"");
    }

    paragon::updates::UpdateSource pluginUpdateSource (const juce::String& member, const juce::String& installed,
                                                       const juce::File& downloadRoot)
    {
        paragon::updates::UpdateSource source;
        source.repository = "ARYEZ/Paragon-PR7-" + member;
        source.product = familyPrefix + member;
        source.currentVersion = installed.isNotEmpty() ? installed : juce::String ("0");
        source.windowsAsset = "-Windows-VST3.zip";
        source.linuxAsset = "-Linux-VST3.zip";
        source.macAsset = "-macOS-VST3.zip";
        source.downloadFolder = downloadRoot.getChildFile (source.product);
        source.userAgent = "Paragon-PR7-S updater";
        return source;
    }

    std::vector<paragon::updates::Copy> studioUpdateCopies (const juce::File& unpackedRoot, const juce::File& appFolder,
                                                            const juce::Array<juce::File>& bundlesElsewhere,
                                                            juce::StringArray& leftOut)
    {
        std::vector<paragon::updates::Copy> copies;
        auto foundElsewhere = [&] (const juce::String& name)
        {
            for (const auto& b : bundlesElsewhere)
                if (b.getFileName().equalsIgnoreCase (name) && b.exists()
                    && ! (b == appFolder || b.isAChildOf (appFolder)))
                    return true;
            return false;
        };
        auto children = unpackedRoot.findChildFiles (juce::File::findFilesAndDirectories, false, "*");
        children.sort();
        for (const auto& child : children)
        {
            const auto name = child.getFileName();
            if (isVst3Path (name) && familyMemberOf (name).isNotEmpty() && foundElsewhere (name))
            {
                leftOut.add (name);
                continue;
            }
            copies.push_back ({ child, appFolder.getChildFile (name) });
        }
        return copies;
    }

    std::vector<FamilyApp> findFamilyPlugins (const juce::Array<juce::PluginDescription>& types,
                                              const juce::StringArray& folders, const juce::File& downloadRoot)
    {
        std::vector<FamilyApp> found;
        std::map<juce::String, size_t> byPath;   // (lower case)
        auto addBundle = [&] (const juce::File& bundle, const juce::String& scannedVersion, std::optional<bool> instrument)
        {
            if (bundle == juce::File() || ! bundle.exists() || ! isVst3Path (bundle.getFileName()))
                return;
            if (downloadRoot != juce::File() && (bundle.isAChildOf (downloadRoot) || bundle == downloadRoot))
                return;
            const auto member = familyMemberOf (bundle.getFileName());
            if (member.isEmpty() || member == "S")
                return;
            const auto key = bundle.getFullPathName().toLowerCase();
            if (const auto at = byPath.find (key); at != byPath.end())
            {
                if (instrument.has_value() && *instrument)
                    found[at->second].instrument = true;
                return;
            }
            FamilyApp app;
            app.name = familyPrefix + member;
            app.member = member;
            app.description = familyDescription (member);
            app.bundle = bundle;
            app.installed = bundleVersion (bundle);
            if (app.installed.isEmpty())
                app.installed = scannedVersion;
            app.instrument = instrument.has_value() ? *instrument : bundleIsInstrument (bundle);
            app.source = pluginUpdateSource (member, app.installed, downloadRoot);
            byPath[key] = found.size();
            found.push_back (app);
        };
        for (const auto& t : types)
            if (t.pluginFormatName == "VST3" && familyMemberOf (t.name).isNotEmpty())
                addBundle (vst3BundleOf (t.fileOrIdentifier), t.version, t.isInstrument);
        for (const auto& folder : folders)
        {
            const juce::File dir (folder);
            if (! dir.isDirectory())
                continue;
            for (const auto& child : dir.findChildFiles (juce::File::findFilesAndDirectories, false, "Paragon PR7-*.vst3"))
                addBundle (child, {}, std::nullopt);
        }
        std::stable_sort (found.begin(), found.end(), [] (const FamilyApp& a, const FamilyApp& b)
        {
            if (a.name != b.name)
                return a.name.compareNatural (b.name) < 0;
            return a.bundle.getFullPathName().compareIgnoreCase (b.bundle.getFullPathName()) < 0;
        });
        return found;
    }

    juce::File findBundleIn (const juce::File& unpacked, const juce::String& bundleName)
    {
        if (unpacked.getChildFile (bundleName).exists())
            return unpacked.getChildFile (bundleName);
        for (const auto& entry : juce::RangedDirectoryIterator (unpacked, true, "*", juce::File::findFilesAndDirectories))
            if (entry.getFile().getFileName().equalsIgnoreCase (bundleName))
                return entry.getFile();
        return {};
    }

    bool bundleMatches (const juce::File& bundle, const juce::File& staged)
    {
        if (staged.existsAsFile())
            return bundle.existsAsFile() && bundle.hasIdenticalContentTo (staged);
        if (! staged.isDirectory() || ! bundle.isDirectory())
            return false;
        bool any = false;
        for (const auto& entry : juce::RangedDirectoryIterator (staged, true, "*", juce::File::findFiles))
        {
            any = true;
            const auto there = bundle.getChildFile (entry.getFile().getRelativePathFrom (staged));
            if (! there.existsAsFile() || ! there.hasIdenticalContentTo (entry.getFile()))
                return false;
        }
        return any;
    }

    void removeOldBundles (const juce::File& bundle)
    {
        const auto old = bundle.getSiblingFile (bundle.getFileName() + ".old");
        if (old.exists())
            old.deleteRecursively();
    }

    InstallOutcome installBundleNow (const juce::File& staged, const juce::File& bundle, juce::String& error)
    {
        if (! staged.exists())
        {
            error = "the new " + bundle.getFileName() + " isn't in the download";
            return InstallOutcome::failed;
        }
        removeOldBundles (bundle);
        const auto old = bundle.getSiblingFile (bundle.getFileName() + ".old");
        if (old.exists())
        {
            // (an older swap's leftover, still held: this one waits too)
            error = old.getFileName() + " is still held by another program";
            return InstallOutcome::inUse;
        }
        const bool hadOne = bundle.exists();
        // The rename is the test: Windows refuses to move a folder holding a loaded plug-in.
        if (hadOne && ! bundle.moveFileTo (old))
        {
            error = bundle.getFileName() + " is in use (a program has it loaded)";
            return InstallOutcome::inUse;
        }
        const bool copied = staged.isDirectory() ? staged.copyDirectoryTo (bundle) : staged.copyFileTo (bundle);
        if (! copied || ! bundleMatches (bundle, staged))
        {
            bundle.deleteRecursively();
            if (hadOne)
                old.moveFileTo (bundle);
            error = "the new files couldn't be copied into " + bundle.getParentDirectory().getFullPathName();
            return InstallOutcome::failed;
        }
        if (hadOne && ! old.deleteRecursively())
            SessionLog::note ("Update: " + old.getFullPathName() + " couldn't be deleted yet (it's deleted next time)");
        return InstallOutcome::done;
    }

    bool wasPluginLoaded (const juce::File& bundle)
    {
        return pluginLoadedThisSession (bundle.getFullPathName());
    }

    //==============================================================================
    namespace
    {
        constexpr const char* pendingKey = "pluginUpdatesPending";
        juce::String& pendingHere()
        {
            static juce::String text;   // (no settings file: kept for the run)
            return text;
        }

        juce::String toText (const std::vector<PendingUpdate>& list)
        {
            juce::StringArray lines;
            for (const auto& p : list)
                lines.add (juce::String (p.handed ? "1" : "0") + "|" + p.version + "|" + p.name + "|"
                           + p.staged.getFullPathName() + "|" + p.bundle.getFullPathName());
            return lines.joinIntoString ("\n");
        }

        std::vector<PendingUpdate> fromText (const juce::String& text)
        {
            std::vector<PendingUpdate> list;
            for (const auto& line : juce::StringArray::fromLines (text))
            {
                const auto parts = juce::StringArray::fromTokens (line, "|", {});
                if (parts.size() != 5 || ! juce::File::isAbsolutePath (parts[3]) || ! juce::File::isAbsolutePath (parts[4]))
                    continue;
                PendingUpdate p;
                p.handed = parts[0] == "1";
                p.version = parts[1];
                p.name = parts[2];
                p.staged = juce::File (parts[3]);
                p.bundle = juce::File (parts[4]);
                list.push_back (p);
            }
            return list;
        }
    }

    std::vector<PendingUpdate> PendingUpdates::get() const
    {
        return fromText (settings != nullptr ? settings->getValue (pendingKey) : pendingHere());
    }

    int PendingUpdates::countWaiting() const
    {
        int n = 0;
        for (const auto& p : get())
            n += p.handed ? 0 : 1;
        return n;
    }

    void PendingUpdates::store (const std::vector<PendingUpdate>& list)
    {
        const auto text = toText (list);
        if (settings != nullptr)
        {
            if (text.isEmpty())
                settings->removeValue (pendingKey);
            else
                settings->setValue (pendingKey, text);
            settings->saveIfNeeded();
        }
        else
            pendingHere() = text;
    }

    void PendingUpdates::add (const PendingUpdate& update)
    {
        auto list = get();
        list.erase (std::remove_if (list.begin(), list.end(), [&] (const PendingUpdate& p) { return p.bundle == update.bundle; }), list.end());
        list.push_back (update);
        store (list);
    }

    void PendingUpdates::remove (const juce::File& bundle)
    {
        auto list = get();
        list.erase (std::remove_if (list.begin(), list.end(), [&] (const PendingUpdate& p) { return p.bundle == bundle; }), list.end());
        store (list);
    }

    std::vector<paragon::updates::Copy> PendingUpdates::takeForHelper()
    {
        auto list = get();
        std::vector<paragon::updates::Copy> copies;
        for (auto& p : list)
            if (! p.handed && p.staged.exists())
            {
                copies.push_back ({ p.staged, p.bundle });
                p.handed = true;
            }
        store (list);
        return copies;
    }

    PendingUpdates::Outcome PendingUpdates::takeFinished()
    {
        Outcome outcome;
        std::vector<PendingUpdate> left;
        for (const auto& p : get())
        {
            if (! p.handed)
            {
                left.push_back (p);
                continue;
            }
            if (bundleMatches (p.bundle, p.staged))
            {
                outcome.done.push_back (p);
                p.staged.deleteRecursively();
            }
            else
                outcome.failed.push_back (p);
        }
        store (left);
        return outcome;
    }

    bool PendingUpdates::handToHelperOnQuit (const juce::File& folder, juce::String& error)
    {
        if (countWaiting() == 0)
            return false;
        paragon::updates::HelperPlan plan;
        plan.copies = takeForHelper();
        if (plan.copies.empty())
            return false;
        plan.waitForPid = paragon::updates::currentProcessId();
        plan.log = folder.getChildFile ("update log.txt");
        folder.createDirectory();
        juce::File script;
        if (! paragon::updates::startHelper (plan, folder, error, &script))
        {
            // (not handed after all: they wait for the next close)
            auto list = get();
            for (auto& p : list)
                p.handed = false;
            store (list);
            return false;
        }
        SessionLog::note ("Update: " + juce::String ((int) plan.copies.size()) + " plug-in update(s) handed to "
                          + script.getFullPathName() + " (copied once the studio has closed)");
        return true;
    }

    void PendingUpdates::clearForTests()
    {
        pendingHere().clear();
    }
}
