#include <catch2/catch_test_macros.hpp>

#include "engine/KeepLoaded.h"
#include "engine/PluginUpdates.h"
#include "engine/Studio.h"
#include "ui/UpdatesPage.h"

// THE UPDATES PAGE (0.323.0): the studio and every Paragon plug-in found, each updated in its own folder.

namespace
{
    struct Folder
    {
        juce::File root = juce::File::getSpecialLocation (juce::File::tempDirectory)
                              .getNonexistentChildFile ("PR7S-test-plugin-updates", "", false);
        Folder() { root.createDirectory(); }
        ~Folder() { root.deleteRecursively(); }
    };

    // A .vst3 folder as the family's zips hold it: moduleinfo.json with the version, and the plug-in's file.
    juce::File makeBundle (const juce::File& folder, const juce::String& member, const juce::String& version,
                           bool instrument = false, const juce::String& binary = "old")
    {
        const auto bundle = folder.getChildFile ("Paragon PR7-" + member + ".vst3");
        const auto resources = bundle.getChildFile ("Contents").getChildFile ("Resources");
        resources.createDirectory();
        // (trailing commas, as the build writes them)
        resources.getChildFile ("moduleinfo.json").replaceWithText (
            "{\n  \"Name\": \"Paragon PR7-" + member + "\",\n  \"Version\": \"" + version + "\",\n  \"Classes\": [\n    {\n"
            "      \"Version\": \"9.9.9\",\n      \"Sub Categories\": [\n        \"" + juce::String (instrument ? "Instrument" : "Fx")
            + "\",\n      ],\n    },\n  ],\n}\n");
        const auto lib = bundle.getChildFile ("Contents").getChildFile ("x86_64-linux");
        lib.createDirectory();
        lib.getChildFile ("Paragon PR7-" + member + ".so").replaceWithText (binary);
        return bundle;
    }

    paragon::updates::Answer newer (const pr7s::FamilyApp& app, const juce::String& version)
    {
        paragon::updates::Release release;
        release.version = version;
        release.notes = "**New in " + app.name + ".**\n\n## Installing\nNot this.";
        for (const auto* ending : { "-Windows-VST3.zip", "-Linux-VST3.zip", "-Windows.zip", "-Linux.zip" })
            release.assets.push_back ({ "x" + juce::String (ending), "https://example.com/x.zip", 100 });
        return paragon::updates::answerFrom (app.source, { release });
    }
}

TEST_CASE ("0.323.0: which plug-ins are the family's, and where they come from", "[updates][pluginupdates]")
{
    CHECK (pr7s::familyMemberOf ("Paragon PR7-K") == "K");
    CHECK (pr7s::familyMemberOf ("Paragon PR7-G.vst3") == "G");
    CHECK (pr7s::familyMemberOf ("paragon pr7-c") == "C");
    CHECK (pr7s::familyMemberOf ("Paragon Synth").isEmpty());
    CHECK (pr7s::familyMemberOf ("Kontakt 8").isEmpty());
    CHECK (pr7s::familyMemberOf ("Paragon PR7-K Extra").isEmpty());
    CHECK (pr7s::familyDescription ("D").containsIgnoreCase ("drums"));
    CHECK (pr7s::familyDescription ("Q") == "Paragon plug-in");

    const auto source = pr7s::pluginUpdateSource ("K", "1.36.0", juce::File ("/tmp/u"));
    CHECK (source.repository == "ARYEZ/Paragon-PR7-K");
    CHECK (source.product == "Paragon PR7-K");
    CHECK (source.currentVersion == "1.36.0");
    CHECK (source.windowsAsset == "-Windows-VST3.zip");
    CHECK (source.linuxAsset == "-Linux-VST3.zip");
    CHECK (source.downloadFolder == juce::File ("/tmp/u").getChildFile ("Paragon PR7-K"));
    // The release's VST3 zip is the one for this computer (not the studio's own -Windows.zip).
    pr7s::FamilyApp app;
    app.name = "Paragon PR7-K";
    app.source = source;
    const auto answer = newer (app, "1.36.2");
    REQUIRE (answer.asset.has_value());
    CHECK (answer.asset->name.endsWith ("-VST3.zip"));
    CHECK (answer.newer);
}

TEST_CASE ("0.323.0: the plug-ins found: scanned, in the folders by name, one per place", "[updates][pluginupdates]")
{
    Folder f;
    const auto plugins = f.root.getChildFile ("Plugins");
    const auto k = makeBundle (plugins, "K", "1.36.0", true);
    const auto c = makeBundle (plugins, "C", "0.5.1");
    makeBundle (f.root.getChildFile ("Elsewhere"), "G", "0.92.0");
    const auto other = f.root.getChildFile ("Other");
    const auto c2 = makeBundle (other, "C", "0.4.0");
    plugins.getChildFile ("Not Ours.vst3").createDirectory();
    const auto downloads = f.root.getChildFile ("Updates");
    makeBundle (downloads.getChildFile ("Paragon PR7-C").getChildFile ("0.5.3"), "C", "0.5.3");   // (a waiting copy: not listed)

    CHECK (pr7s::bundleVersion (k) == "1.36.0");   // (the top one, not a class's)
    CHECK (pr7s::bundleIsInstrument (k));
    CHECK (! pr7s::bundleIsInstrument (c));
    CHECK (pr7s::vst3BundleOf (k.getChildFile ("Contents/x86_64-win/Paragon PR7-K.vst3").getFullPathName()) == k);

    // A scanned plug-in (PR7-G, elsewhere) with its file inside the bundle; a scanned one not ours; the folders by name.
    juce::Array<juce::PluginDescription> types;
    juce::PluginDescription g;
    g.name = "Paragon PR7-G";
    g.pluginFormatName = "VST3";
    g.fileOrIdentifier = f.root.getChildFile ("Elsewhere/Paragon PR7-G.vst3/Contents/x86_64-linux/Paragon PR7-G.so").getFullPathName();
    g.version = "0.1.0";
    types.add (g);
    juce::PluginDescription kontakt;
    kontakt.name = "Kontakt 8";
    kontakt.pluginFormatName = "VST3";
    kontakt.fileOrIdentifier = plugins.getChildFile ("Kontakt 8.vst3").getFullPathName();
    types.add (kontakt);
    juce::PluginDescription kAgain;   // (the scanned PR7-K is the one in the folder: one row)
    kAgain.name = "Paragon PR7-K";
    kAgain.pluginFormatName = "VST3";
    kAgain.fileOrIdentifier = k.getFullPathName();
    kAgain.isInstrument = true;
    types.add (kAgain);

    const auto found = pr7s::findFamilyPlugins (types, { plugins.getFullPathName(), other.getFullPathName(), downloads.getFullPathName() }, downloads);
    REQUIRE (found.size() == 4);
    CHECK (found[0].name == "Paragon PR7-C");
    CHECK (found[1].name == "Paragon PR7-C");
    CHECK (found[0].bundle != found[1].bundle);   // (two places: two rows)
    CHECK ((found[0].bundle == c || found[0].bundle == c2));
    CHECK (found[2].name == "Paragon PR7-G");
    CHECK (found[2].installed == "0.92.0");   // (its own moduleinfo.json over the scan's 0.1.0)
    CHECK (found[3].name == "Paragon PR7-K");
    CHECK (found[3].instrument);
    CHECK (found[3].source.repository == "ARYEZ/Paragon-PR7-K");
}

TEST_CASE ("0.323.0: a plug-in swapped in its own folder", "[updates][pluginupdates]")
{
    Folder f;
    const auto bundle = makeBundle (f.root.getChildFile ("Plugins"), "C", "0.5.1", false, "old");
    bundle.getChildFile ("Contents/leftover.txt").replaceWithText ("x");
    const auto staged = makeBundle (f.root.getChildFile ("Unpacked/inner"), "C", "0.5.3", false, "new one");
    CHECK (pr7s::findBundleIn (f.root.getChildFile ("Unpacked"), "Paragon PR7-C.vst3") == staged);
    CHECK (! pr7s::bundleMatches (bundle, staged));

    juce::String error;
    CHECK (pr7s::installBundleNow (staged, bundle, error) == pr7s::InstallOutcome::done);
    INFO (error);
    CHECK (pr7s::bundleVersion (bundle) == "0.5.3");
    CHECK (bundle.getChildFile ("Contents/x86_64-linux/Paragon PR7-C.so").loadFileAsString() == "new one");
    CHECK (! bundle.getChildFile ("Contents/leftover.txt").exists());   // (the whole folder replaced)
    CHECK (! bundle.getSiblingFile ("Paragon PR7-C.vst3.old").exists());
    CHECK (pr7s::bundleMatches (bundle, staged));

    // Nothing to put there: refused, the old one kept.
    CHECK (pr7s::installBundleNow (f.root.getChildFile ("missing.vst3"), bundle, error) == pr7s::InstallOutcome::failed);
    CHECK (pr7s::bundleVersion (bundle) == "0.5.3");
    // An old one still held (a leftover .old that won't go): this one waits.
    const auto old = bundle.getSiblingFile ("Paragon PR7-C.vst3.old");
    old.createDirectory();
    pr7s::removeOldBundles (bundle);
    CHECK (! old.exists());
}

TEST_CASE ("0.323.0: plug-in updates waiting for the studio to close", "[updates][pluginupdates]")
{
    pr7s::PendingUpdates::clearForTests();
    Folder f;
    const auto bundle = makeBundle (f.root.getChildFile ("Plugins"), "K", "1.36.0", true, "old");
    const auto staged = makeBundle (f.root.getChildFile ("Staged"), "K", "1.36.2", true, "new");
    pr7s::PendingUpdates pending (nullptr);
    pending.add ({ "Paragon PR7-K", "1.36.2", staged, bundle, false });
    pending.add ({ "Paragon PR7-K", "1.36.2", staged, bundle, false });   // (the same bundle: replaced)
    CHECK (pending.get().size() == 1);
    CHECK (pending.countWaiting() == 1);

    // Handed to a helper: marked; nothing waiting.
    const auto copies = pending.takeForHelper();
    REQUIRE (copies.size() == 1);
    CHECK (copies[0].from == staged);
    CHECK (copies[0].to == bundle);
    CHECK (pending.countWaiting() == 0);
    CHECK (pending.takeForHelper().empty());

    // The next start: the copy didn't happen (another program had it): said, and taken off.
    auto outcome = pending.takeFinished();
    CHECK (outcome.done.empty());
    REQUIRE (outcome.failed.size() == 1);
    CHECK (pending.get().empty());

    // Again, and this time the helper copied it.
    pending.add ({ "Paragon PR7-K", "1.36.2", staged, bundle, false });
    pending.takeForHelper();
    staged.copyDirectoryTo (bundle);
    outcome = pending.takeFinished();
    REQUIRE (outcome.done.size() == 1);
    CHECK (outcome.failed.empty());
    CHECK (! staged.exists());   // (the waiting copy deleted)

    // In the settings file the same.
    const juce::TemporaryFile temp (".settings");
    juce::PropertiesFile::Options options;
    juce::PropertiesFile settings (temp.getFile(), options);
    pr7s::PendingUpdates kept (&settings);
    kept.add ({ "Paragon PR7-K", "1.36.3", f.root.getChildFile ("S2"), bundle, false });
    CHECK (settings.getValue ("pluginUpdatesPending").contains ("1.36.3"));
    CHECK (pr7s::PendingUpdates (&settings).countWaiting() == 1);
    kept.remove (bundle);
    CHECK (pr7s::PendingUpdates (&settings).get().empty());
}

TEST_CASE ("0.323.0: the UPDATES page's rows, an update now, one that waits", "[updates][pluginupdates][hub]")
{
    pr7s::PendingUpdates::clearForTests();
    Folder f;
    const auto plugins = f.root.getChildFile ("Plugins");
    const auto c = makeBundle (plugins, "C", "0.5.1", false, "old c");
    const auto k = makeBundle (plugins, "K", "1.36.0", true, "old k");
    makeBundle (plugins, "X", "0.27.0");
    pr7s::Studio studio (false);
    UpdatesPage page (studio);
    page.setSize (1100, 600);
    page.setPluginFoldersForTests ({ plugins.getFullPathName() });
    REQUIRE (page.getRows().size() == 4);
    CHECK (page.getRows()[0].app.isStudio);
    CHECK (page.getRows()[1].app.name == "Paragon PR7-C");
    CHECK (page.getPillText (1) == "INSTALLED 0.5.1");
    CHECK (page.getFootText() == "NOT CHECKED YET");
    CHECK (! page.getUpdateAllKey().isEnabled());

    // The answers: C and K newer, X and the studio up to date.
    std::vector<paragon::updates::Answer> answers;
    for (const auto& row : page.getRows())
    {
        const auto version = row.app.member == "C" ? juce::String ("0.5.3") : row.app.member == "K" ? juce::String ("1.36.2") : row.app.installed;
        answers.push_back (newer (row.app, version));
    }
    int checks = 0;
    page.onChecked = [&] { ++checks; };
    page.showAnswers (answers);
    CHECK (checks == 1);
    CHECK (page.getUpdateCount() == 2);
    CHECK (page.getFootText() == "2 UPDATES");
    CHECK (page.getPillText (1) == "UPDATE 0.5.3");
    CHECK (page.getPillText (3) == "UP TO DATE 0.27.0");
    CHECK (page.getSelected() == 1);   // (the first with something new)
    CHECK (page.getNotes().contains ("New in Paragon PR7-C."));
    CHECK (page.getUpdateKey (1)->isVisible());
    CHECK (! page.getUpdateKey (3)->isVisible());
    CHECK (page.getUpdateAllKey().isEnabled());
    page.select (3);
    CHECK (page.getNotes().contains ("You have the newest version"));

    // (0.323.1) PLUGINS' list has PR7-C and PR7-K at their old versions: an update gives them the new ones.
    auto known = [&] (const juce::File& bundle, const juce::String& member, const juce::String& version)
    {
        juce::PluginDescription d;
        d.name = "Paragon PR7-" + member;
        d.pluginFormatName = "VST3";
        d.fileOrIdentifier = bundle.getFullPathName();
        d.version = version;
        d.uniqueId = member.hashCode();
        studio.getPluginHost().getKnownPlugins().addType (d);
    };
    auto knownVersion = [&] (const juce::File& bundle)
    {
        for (const auto& t : studio.getPluginHost().getKnownPlugins().getTypes())
            if (t.fileOrIdentifier == bundle.getFullPathName())
                return t.version;
        return juce::String();
    };
    known (c, "C", "0.5.1");
    known (k, "K", "1.36.0");

    // PR7-C's download unpacked: not loaded here, so it's swapped now.
    const auto unpackedC = f.root.getChildFile ("Unpacked C");
    makeBundle (unpackedC, "C", "0.5.3", false, "new c");
    page.finishDownload (1, unpackedC, {}, "0.5.3");
    CHECK (page.getRows()[1].state == UpdatesPage::RowState::updated);
    CHECK (page.getPillText (1) == "UPDATED TO 0.5.3");
    CHECK (pr7s::bundleVersion (c) == "0.5.3");
    CHECK (c.getChildFile ("Contents/x86_64-linux/Paragon PR7-C.so").loadFileAsString() == "new c");
    CHECK (page.getUpdateCount() == 1);
    CHECK (knownVersion (c) == "0.5.3");
    CHECK (! page.getRows()[1].note.containsIgnoreCase ("DAW"));
    CHECK (! page.getRows()[1].note.containsIgnoreCase ("rescan"));

    // PR7-K's: the studio loaded it this session, so it waits for the close, and RESTART TO FINISH shows.
    pr7s::keepPluginLoaded (k.getChildFile ("Contents/x86_64-linux/Paragon PR7-K.so").getFullPathName());
    CHECK (pr7s::wasPluginLoaded (k));
    CHECK (! pr7s::wasPluginLoaded (c));
    const auto unpackedK = f.root.getChildFile ("Unpacked K");
    makeBundle (unpackedK, "K", "1.36.2", true, "new k");
    page.finishDownload (2, unpackedK, {}, "1.36.2");
    CHECK (page.getRows()[2].state == UpdatesPage::RowState::waiting);
    CHECK (page.getPillText (2) == "AFTER THE STUDIO CLOSES");
    CHECK (pr7s::bundleVersion (k) == "1.36.0");   // (not yet)
    CHECK (page.getWaitingCount() == 1);
    CHECK (page.getRestartKey().isVisible());
    CHECK (page.getRestartKey().getButtonText() == "RESTART TO FINISH (1)");
    int restarts = 0;
    page.onRestart = [&] { ++restarts; };
    page.getRestartKey().onClick();
    CHECK (restarts == 1);

    // Made again (the Hub opened later): the row still says it waits.
    page.refreshApps();
    CHECK (page.getRows()[2].state == UpdatesPage::RowState::waiting);

    // The helper copied it after the close; the next start says so.
    for (const auto& copy : pr7s::PendingUpdates (nullptr).takeForHelper())
        copy.from.copyDirectoryTo (copy.to);
    UpdatesPage next (studio);
    next.setPluginFoldersForTests ({ plugins.getFullPathName() });
    CHECK (next.reportFinished());
    CHECK (next.getStatus().contains ("PARAGON PR7-K UPDATED TO 1.36.2"));
    CHECK (next.getRows()[2].state == UpdatesPage::RowState::updated);
    CHECK (next.getRows()[2].app.installed == "1.36.2");
    CHECK (pr7s::bundleVersion (k) == "1.36.2");
    CHECK (knownVersion (k) == "1.36.2");
    CHECK (! next.getRows()[2].note.containsIgnoreCase ("rescan"));
    CHECK (! next.reportFinished());   // (said once)

    // A download that didn't finish: the row says so and nothing changes.
    page.finishDownload (3, {}, "Cancelled", "0.28.0");
    CHECK (page.getRows()[3].note.contains ("Cancelled"));
    CHECK (pr7s::bundleVersion (plugins.getChildFile ("Paragon PR7-X.vst3")) == "0.27.0");

    // The studio's own download unpacked: handed on (MainView quits and swaps it).
    juce::File handed;
    page.onInstallStudio = [&] (const juce::File& unpacked, const juce::String&) { handed = unpacked; };
    const auto unpackedS = f.root.getChildFile ("Unpacked S");
    unpackedS.createDirectory();
    page.finishDownload (0, unpackedS, {}, "9.9.9");
    CHECK (handed == unpackedS);
    pr7s::PendingUpdates::clearForTests();
}

TEST_CASE ("0.326.0: a studio update leaves out the Backline plug-ins kept elsewhere", "[updates][pluginupdates]")
{
    const auto root = juce::File::createTempFile ("pr7s-studiocopies");
    root.createDirectory();
    const auto unpacked = root.getChildFile ("Unpacked");
    const auto app = root.getChildFile ("Studio");
    const auto drive = root.getChildFile ("Plugins");
    for (const auto* name : { "Paragon PR7-K.vst3", "Paragon PR7-D.vst3", "Paragon PR7-G.vst3", "Stream Deck icons" })
        unpacked.getChildFile (name).getChildFile ("Contents").createDirectory();
    for (const auto* name : { "Paragon PR7-S.exe", "onnxruntime.dll" })
        unpacked.getChildFile (name).replaceWithText ("x");
    app.createDirectory();
    drive.getChildFile ("Paragon PR7-K.vst3").createDirectory();
    drive.getChildFile ("Paragon PR7-D.vst3").createDirectory();
    app.getChildFile ("Paragon PR7-G.vst3").createDirectory();   // (beside the studio: still updated there)

    juce::Array<juce::File> elsewhere { drive.getChildFile ("Paragon PR7-K.vst3"), drive.getChildFile ("Paragon PR7-D.vst3"),
                                        app.getChildFile ("Paragon PR7-G.vst3"), drive.getChildFile ("Paragon PR7-Q.vst3") };
    juce::StringArray leftOut;
    const auto copies = pr7s::studioUpdateCopies (unpacked, app, elsewhere, leftOut);
    leftOut.sort (true);
    CHECK (leftOut == juce::StringArray { "Paragon PR7-D.vst3", "Paragon PR7-K.vst3" });
    juce::StringArray copied;
    for (const auto& c : copies)
    {
        CHECK (c.to == app.getChildFile (c.from.getFileName()));
        copied.add (c.from.getFileName());
    }
    copied.sort (true);
    CHECK (copied == juce::StringArray { "onnxruntime.dll", "Paragon PR7-G.vst3", "Paragon PR7-S.exe", "Stream Deck icons" });

    // Nothing elsewhere: everything as before.
    juce::StringArray none;
    CHECK (pr7s::studioUpdateCopies (unpacked, app, {}, none).size() == 6);
    CHECK (none.isEmpty());
    root.deleteRecursively();
}
