#include "PluginHost.h"

#include <set>
#include "SessionLog.h"
#include "KeepLoaded.h"

#include "ParagonSynth.h"
#include "TuneEffect.h"

namespace pr7s
{
    namespace
    {
        const juce::String knownPluginsKey { "knownPlugins" };
    }

    PluginHost::PluginHost (juce::PropertiesFile* settingsToUse, bool findSynth) : settings (settingsToUse), findStudioSynth (findSynth)
    {
        // VST3 only, for now (AU on macOS and others can come later).
        formats.addFormat (std::make_unique<juce::VST3PluginFormat>());

        if (settings != nullptr)
            if (auto xml = settings->getXmlValue (knownPluginsKey))
                known.recreateFromXml (*xml);
        known.addChangeListener (this);
    }

    PluginHost::~PluginHost()
    {
        known.removeChangeListener (this);
    }

    void PluginHost::changeListenerCallback (juce::ChangeBroadcaster*)
    {
        if (settings == nullptr)
            return;
        if (auto xml = known.createXml())
        {
            settings->setValue (knownPluginsKey, xml.get());
            settings->saveIfNeeded();
        }
    }

    namespace
    {
        juce::Array<juce::PluginDescription> sortedByMaker (juce::Array<juce::PluginDescription> list)
        {
            std::sort (list.begin(), list.end(), [] (const auto& a, const auto& b)
            {
                return a.manufacturerName == b.manufacturerName ? a.name.compareNatural (b.name) < 0
                                                                : a.manufacturerName.compareNatural (b.manufacturerName) < 0;
            });
            return list;
        }
    }

    juce::Array<juce::PluginDescription> PluginHost::getInstruments() const
    {
        juce::Array<juce::PluginDescription> instruments;
        for (const auto& type : known.getTypes())
            if (type.isInstrument)
                instruments.add (type);
        return sortedByMaker (instruments);
    }

    juce::Array<juce::PluginDescription> PluginHost::getEffects() const
    {
        juce::Array<juce::PluginDescription> effects;
        for (const auto& type : known.getTypes())
            if (! type.isInstrument)
                effects.add (type);
        // (0.336.0) The studio's own effects first: PR7 TUNE.
        auto sorted = sortedByMaker (effects);
        sorted.insert (0, TuneEffect::description());
        return sorted;
    }

    std::unique_ptr<juce::AudioPluginInstance> PluginHost::createEffect (const Insert& insert, double sampleRate, int blockSize,
                                                                          juce::String& error)
    {
        // (0.73.3) Each part of a load is a marked step, so a freeze report says which one it stopped in
        // (the owner's Kontakt 8 freeze said "nothing marked": these were plain notes).
        std::unique_ptr<juce::AudioPluginInstance> instance;
        if (TuneEffect::isTune (insert.plugin))
        {
            // (0.336.0) The studio's own: nothing to load from a file.
            instance = std::make_unique<TuneEffect>();
            if (insert.state.getSize() > 0)
                instance->setStateInformation (insert.state.getData(), (int) insert.state.getSize());
            juce::ignoreUnused (sampleRate, blockSize);
            return instance;
        }
        auto plugin = insert.plugin;
        relocate (plugin);   // (0.310.0: moved since the song was saved)
        {
            SessionLog::Step step ("Loading the effect " + describe (plugin));
            instance = formats.createPluginInstance (plugin, sampleRate, blockSize, error);
        }
        if (instance == nullptr)
        {
            if (error.isEmpty())
                error = "Couldn't load " + insert.plugin.name;
            SessionLog::note ("  It didn't load: " + error);
            return nullptr;
        }
        keepPluginLoaded (plugin.fileOrIdentifier);   // (0.80.1: never freed mid-session)
        if (insert.state.getSize() > 0)
        {
            SessionLog::Step step ("Giving " + insert.plugin.name + " its settings (" + juce::String ((int) insert.state.getSize()) + " bytes)");
            instance->setStateInformation (insert.state.getData(), (int) insert.state.getSize());
        }
        return instance;
    }

    juce::String PluginHost::studioSynthName() { return "PR7-K"; }

    juce::String PluginHost::describe (const juce::PluginDescription& d)
    {
        // "Kontakt 8 (Native Instruments, 8.2.0, C:\Program Files\Common Files\VST3\Kontakt 8.vst3)"
        return d.name + " (" + d.manufacturerName + (d.version.isNotEmpty() ? ", " + d.version : juce::String()) + ", " + d.fileOrIdentifier + ")";
    }

    namespace
    {
        // "0.47.0" against "0.24.0", part by part.
        bool newer (const juce::String& a, const juce::String& b)
        {
            auto pa = juce::StringArray::fromTokens (a, ".", {}), pb = juce::StringArray::fromTokens (b, ".", {});
            for (int i = 0; i < juce::jmax (pa.size(), pb.size()); ++i)
            {
                const auto x = pa[i].getIntValue(), y = pb[i].getIntValue();
                if (x != y)
                    return x > y;
            }
            return false;
        }
    }

    std::optional<juce::PluginDescription> PluginHost::findBackline (const char* file, bool instrument) const
    {
        std::optional<juce::PluginDescription> best;
        juce::VST3PluginFormat vst3;
        // Beside the app (the release ships it there; on macOS beside the .app), then the plug-in folders
        // (0.310.0: the VST3 folders, PLUGINS' scan folders and where the scanned plug-ins live).
        juce::Array<juce::File> places;
        const auto app = juce::File::getSpecialLocation (juce::File::currentApplicationFile);
        places.add (app.getParentDirectory().getChildFile (file));
        for (const auto& folder : pluginFolders())
            places.addIfNotAlreadyThere (juce::File (folder).getChildFile (file));
        for (const auto& place : places)
        {
            if (place == juce::File() || ! place.exists())
                continue;
            juce::OwnedArray<juce::PluginDescription> found;
            vst3.findAllTypesForFile (found, place.getFullPathName());
            for (auto* description : found)
                if (description->isInstrument == instrument && (! best || newer (description->version, best->version)))
                    best = *description;
        }
        return best;
    }

    juce::Array<juce::PluginDescription> PluginHost::getFoundBackline() const
    {
        juce::Array<juce::PluginDescription> found;
        for (const auto* d : { &studioSynth, &studioDrums, &studioGuitar })
            if (d->has_value())
                found.add (**d);
        return found;
    }

    const juce::PluginDescription* PluginHost::getStudioSynth()
    {
        if (! findStudioSynth)
            return nullptr;
        if (! studioSynthLooked)
        {
            studioSynthLooked = true;
            studioSynth = findBackline (studioSynthFile);
        }
        return studioSynth ? &*studioSynth : nullptr;
    }

    const juce::PluginDescription* PluginHost::getStudioDrums()
    {
        if (! findStudioSynth)
            return nullptr;
        if (! studioDrumsLooked)
        {
            studioDrumsLooked = true;
            studioDrums = findBackline (studioDrumsFile);
            if (studioDrums)
                SessionLog::note ("The studio's drums: " + describe (*studioDrums));
        }
        return studioDrums ? &*studioDrums : nullptr;
    }

    const juce::PluginDescription* PluginHost::getStudioGuitar()
    {
        if (! findStudioSynth)
            return nullptr;
        if (! studioGuitarLooked)
        {
            studioGuitarLooked = true;
            studioGuitar = findBackline (studioGuitarFile, false);
            if (studioGuitar)
                SessionLog::note ("The studio's guitar effects: " + describe (*studioGuitar));
        }
        return studioGuitar ? &*studioGuitar : nullptr;
    }

    std::unique_ptr<juce::AudioPluginInstance> PluginHost::create (const Instrument& instrument, double sampleRate, int blockSize,
                                                                    juce::String& error)
    {
        std::unique_ptr<juce::AudioPluginInstance> instance;
        if (instrument.kind == Instrument::Kind::paragonSynth)
        {
            // The studio's synth: PR7-K (0.9.11); the old Paragon Synth if it isn't found or won't load.
            if (const auto* synth = getStudioSynth())
            {
                juce::String problem;
                {
                    SessionLog::Step step ("Loading the studio's synth " + describe (*synth));
                    instance = formats.createPluginInstance (*synth, sampleRate, blockSize, problem);
                }
                if (instance == nullptr)
                    SessionLog::note ("  It didn't load (" + problem + "): the built-in Paragon Synth instead");
                else
                    keepPluginLoaded (synth->fileOrIdentifier);   // (0.80.1)
            }
            if (instance == nullptr)
                instance = std::make_unique<ParagonSynth>();
        }
        else
        {
            auto plugin = instrument.plugin;
            relocate (plugin);   // (0.310.0: moved since the song was saved)
            {
                SessionLog::Step step ("Loading the instrument " + describe (plugin));
                instance = formats.createPluginInstance (plugin, sampleRate, blockSize, error);
            }
            if (instance != nullptr)
                keepPluginLoaded (plugin.fileOrIdentifier);   // (0.80.1: never freed mid-session)
        }

        if (instance == nullptr)
        {
            if (error.isEmpty())
                error = "Couldn't load " + instrument.getName();
            SessionLog::note ("  It didn't load: " + error);
            return nullptr;
        }
        if (instrument.state.getSize() > 0)
        {
            SessionLog::Step step ("Giving " + instrument.getName() + " its settings (" + juce::String ((int) instrument.state.getSize()) + " bytes)");
            instance->setStateInformation (instrument.state.getData(), (int) instrument.state.getSize());
        }
        return instance;
    }

    namespace
    {
        bool isThere (const juce::String& fileOrIdentifier)
        {
            return ! juce::File::isAbsolutePath (fileOrIdentifier) || juce::File (fileOrIdentifier).exists();
        }

        // How well `found` stands for the missing `wanted`: 3 the same ID and name, 2 the same ID, 1 the same name
        // and maker, 0 not it. Always the same format and the same kind (instrument or effect).
        int likeness (const juce::PluginDescription& wanted, const juce::PluginDescription& found)
        {
            if (found.pluginFormatName != wanted.pluginFormatName || found.isInstrument != wanted.isInstrument)
                return 0;
            const auto sameName = found.name.equalsIgnoreCase (wanted.name);
            const auto sameId = (wanted.uniqueId != 0 && (found.uniqueId == wanted.uniqueId || found.deprecatedUid == wanted.uniqueId))
                                || (wanted.deprecatedUid != 0 && found.deprecatedUid == wanted.deprecatedUid);
            if (sameId)
                return sameName ? 3 : 2;
            return sameName && found.manufacturerName.equalsIgnoreCase (wanted.manufacturerName) ? 1 : 0;
        }
    }

    std::size_t PluginHost::foldersInputKey() const
    {
        std::size_t h = 1469598103934665603ull;
        const auto mix = [&h] (const juce::String& text)
        {
            h ^= std::hash<std::string>() (text.toStdString());
            h *= 1099511628211ull;
        };
        juce::VST3PluginFormat vst3;
        if (settings != nullptr)
            mix (settings->getValue ("lastPluginScanPath_" + vst3.getName()));
        for (const auto& type : known.getTypes())
            mix (type.fileOrIdentifier);
        return h;
    }

    juce::StringArray PluginHost::pluginFolders() const
    {
        // (0.324.0) Kept while the scan folders and the scanned files stay the same; repeats dropped by name
        // before any folder is asked whether it's there (it stat-ed every scanned plug-in's folder).
        const auto key = foldersInputKey();
        if (foldersMade && key == foldersKey)
            return foldersKept;
        juce::StringArray folders;
        std::set<juce::String> seen;
        const auto add = [&] (const juce::String& raw)
        {
            const auto path = raw.trim();
            if (path.isEmpty() || ! juce::File::isAbsolutePath (path))
                return;
            const auto full = juce::File (path).getFullPathName();
            if (! seen.insert (full.toLowerCase()).second)
                return;
            if (juce::File (full).isDirectory())
                folders.add (full);
        };
        juce::VST3PluginFormat vst3;
        const auto defaults = vst3.getDefaultLocationsToSearch();
        for (int i = 0; i < defaults.getNumPaths(); ++i)
            add (defaults.getRawString (i));
        if (settings != nullptr)   // (the PLUGINS window's own scan folders: JUCE keeps them under this key)
            for (const auto& path : juce::StringArray::fromTokens (settings->getValue ("lastPluginScanPath_" + vst3.getName()), ";", {}))
                add (path);
        for (const auto& type : known.getTypes())
            if (juce::File::isAbsolutePath (type.fileOrIdentifier))
                add (juce::File (type.fileOrIdentifier).getParentDirectory().getFullPathName());
        foldersKept = folders;
        foldersKey = key;
        foldersMade = true;
        return folders;
    }

    bool PluginHost::relocate (juce::PluginDescription& d)
    {
        if (d.fileOrIdentifier.isEmpty() || isThere (d.fileOrIdentifier))
            return false;
        const auto missing = d.fileOrIdentifier;
        // (One file can hold several plug-ins: an instrument and an effect, or several IDs.)
        const auto key = missing + "|" + (d.isInstrument ? "i" : "e") + "|" + juce::String (d.uniqueId) + "|" + juce::String (d.deprecatedUid)
                         + "|" + d.name;
        auto kept = moved.find (key);
        if (kept == moved.end())
        {
            std::optional<juce::PluginDescription> best;
            auto bestScore = 0;
            const auto consider = [&] (const juce::PluginDescription& found)
            {
                // (0.324.0) The likeness first: a file is asked whether it's there only when it would win.
                const auto score = likeness (d, found);
                if (score > bestScore && isThere (found.fileOrIdentifier))
                {
                    bestScore = score;
                    best = found;
                }
            };
            // The scanned plug-ins first (after a rescan of the new folder they're all here).
            for (const auto& type : known.getTypes())
                consider (type);
            // Then by the file's name in the plug-in folders (no rescan needed).
            if (bestScore < 2)
            {
                const auto fileName = juce::File (missing).getFileName();
                // (0.324.0) Every listed folder walked once into a name index (not into bundles, not a folder
                // inside another listed one); each missing name is then a look-up. It walked every folder
                // again for each missing plug-in, bundles' insides too.
                const auto folders = pluginFolders();
                if (! indexMade || indexKey != foldersKey)
                {
                    filesByName.clear();
                    ++folderWalks;
                    std::vector<juce::File> roots;
                    for (const auto& folder : folders)
                        roots.emplace_back (folder);
                    std::sort (roots.begin(), roots.end(), [] (const juce::File& a, const juce::File& b)
                               { return a.getFullPathName().length() < b.getFullPathName().length(); });
                    std::vector<juce::File> walked;
                    const std::function<void (const juce::File&, int)> walk = [&] (const juce::File& dir, int depth)
                    {
                        for (const auto& child : dir.findChildFiles (juce::File::findFilesAndDirectories, false))
                        {
                            filesByName[child.getFileName().toLowerCase()].add (child.getFullPathName());
                            if (child.isDirectory() && ! child.getFileName().endsWithIgnoreCase (".vst3") && depth < 12)
                                walk (child, depth + 1);
                        }
                    };
                    for (const auto& root : roots)
                    {
                        if (std::any_of (walked.begin(), walked.end(), [&root] (const juce::File& w) { return root == w || root.isAChildOf (w); }))
                            continue;
                        walked.push_back (root);
                        walk (root, 0);
                    }
                    indexKey = foldersKey;
                    indexMade = true;
                }
                if (const auto at = filesByName.find (fileName.toLowerCase()); at != filesByName.end())
                    for (const auto& path : at->second)
                    {
                        for (auto* format : formats.getFormats())
                        {
                            juce::OwnedArray<juce::PluginDescription> found;
                            format->findAllTypesForFile (found, path);
                            for (auto* type : found)
                                consider (*type);
                        }
                        if (bestScore >= 2)
                            break;
                    }
            }
            kept = moved.emplace (key, best).first;
            if (best)
            {
                // The scanned list follows: the old place off, the new one on (kept in the settings file).
                for (const auto& type : known.getTypes())
                    if (type.fileOrIdentifier == missing && type.isInstrument == d.isInstrument)
                        known.removeType (type);
                known.addType (*best);
                SessionLog::note ("Plug-in moved: " + d.name + " was at " + missing + ", found at " + best->fileOrIdentifier
                                  + (bestScore >= 2 ? " (by its ID)" : " (by its name and maker)"));
            }
            else
                SessionLog::note ("Plug-in not found: " + d.name + " (" + missing + "), not by its ID either");
        }
        if (! kept->second)
            return false;
        d = *kept->second;
        ++relocations;
        return true;
    }

    juce::File PluginHost::deadMansPedalFile()
    {
        return juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory)
            .getChildFile ("Paragon PR7-S").getChildFile ("ScanInProgress.txt");
    }
    int PluginHost::noteBundleVersion (const juce::File& bundle, const juce::String& version)
    {
        if (version.isEmpty())
            return 0;
        int changed = 0;
        for (auto type : known.getTypes())
        {
            const juce::File file (type.fileOrIdentifier);
            if (! juce::File::isAbsolutePath (type.fileOrIdentifier) || (file != bundle && ! file.isAChildOf (bundle))
                || type.version == version)
                continue;
            known.removeType (type);
            type.version = version;
            known.addType (type);
            ++changed;
        }
        return changed;
    }
}
