// CHECK FOR UPDATES (0.296.0): the pieces of engine/Updates.h without a network, and the Hub's page
// with an answer handed in. `[.updates-live]` really asks GitHub (hidden: run it by hand).
#include <catch2/catch_test_macros.hpp>

#include "engine/Updates.h"
#include <thread>
#include "engine/Studio.h"
#include "ui/Hub.h"

using namespace paragon::updates;

namespace
{
    // Shaped like GitHub's answer (fields we don't read left out): newest first as GitHub gives them,
    // a draft and a prerelease that mustn't count, one release with no Linux zip yet.
    const char* releasesJson = R"([
      { "tag_name": "v0.300.0", "name": "Paragon PR7-S v0.300.0", "draft": true, "prerelease": false,
        "body": "a draft", "html_url": "https://example.com/draft", "assets": [] },
      { "tag_name": "v0.299.0-beta", "name": "beta", "draft": false, "prerelease": true,
        "body": "a prerelease", "html_url": "https://example.com/beta", "assets": [] },
      { "tag_name": "v0.298.0", "name": "Paragon PR7-S v0.298.0", "draft": false, "prerelease": false,
        "html_url": "https://github.com/ARYEZ/Paragon-PR7-S/releases/tag/v0.298.0",
        "body": "\n**Bold news.** The `code` and [a link](https://example.com).\n\n* one\n* two\n\n\n## Installing\n\nDownload the zip.",
        "assets": [
          { "name": "ParagonPR7-S-v0.298.0-Linux.zip", "size": 54139773,
            "browser_download_url": "https://github.com/ARYEZ/Paragon-PR7-S/releases/download/v0.298.0/ParagonPR7-S-v0.298.0-Linux.zip" },
          { "name": "ParagonPR7-S-v0.298.0-Windows.zip", "size": 108371478,
            "browser_download_url": "https://github.com/ARYEZ/Paragon-PR7-S/releases/download/v0.298.0/ParagonPR7-S-v0.298.0-Windows.zip" } ] },
      { "tag_name": "v0.297.0", "name": "Paragon PR7-S v0.297.0", "draft": false, "prerelease": false,
        "body": "## 0.297.0\n- **Seven** things.\n\n## Installing\nnot this", "html_url": "x",
        "assets": [ { "name": "ParagonPR7-S-v0.297.0-Windows.zip", "size": 10, "browser_download_url": "w" } ] },
      { "tag_name": "v0.296.0", "name": "Paragon PR7-S v0.296.0", "draft": false, "prerelease": false,
        "body": "ours", "html_url": "y", "assets": [] },
      { "tag_name": "v0.295.0", "name": "old", "draft": false, "prerelease": false, "body": "older", "html_url": "z", "assets": [] }
    ])";

    UpdateSource sourceAt (const juce::String& version)
    {
        UpdateSource s;
        s.repository = "ARYEZ/Paragon-PR7-S";
        s.product = "Paragon PR7-S";
        s.currentVersion = version;
        return s;
    }
}

TEST_CASE ("0.296.0: versions compare number by number", "[updates]")
{
    CHECK (compareVersions ("0.296.0", "0.300.0") < 0);
    CHECK (compareVersions ("0.300.0", "1.0.0") < 0);
    CHECK (compareVersions ("0.9.10", "0.9.9") > 0);      // (not as text)
    CHECK (compareVersions ("v0.296.0", "0.296.0") == 0);
    CHECK (compareVersions ("1.2", "1.2.0") == 0);
    CHECK (compareVersions ("1.2.3-beta", "1.2.3") == 0);
    CHECK (versionOfTag ("v0.296.0") == "0.296.0");
    CHECK (versionNumbers ("garbage").empty());
    CHECK (Hub::studioUpdateSource().currentVersion == PR7S_VERSION);
    CHECK (Hub::studioUpdateSource().releasesUrl() == "https://api.github.com/repos/ARYEZ/Paragon-PR7-S/releases?per_page=30");
}

TEST_CASE ("0.296.0: GitHub's releases read, drafts and prereleases left out", "[updates]")
{
    juce::String error;
    const auto releases = parseReleases (releasesJson, error);
    CHECK (error.isEmpty());
    REQUIRE (releases.size() == 4);
    CHECK (releases[0].version == "0.298.0");
    CHECK (releases[3].version == "0.295.0");
    REQUIRE (releases[0].assets.size() == 2);
    CHECK (releases[0].assets[1].size == 108371478);
    CHECK (releases[0].assetEndingWith ("-Windows.zip")->name == "ParagonPR7-S-v0.298.0-Windows.zip");
    CHECK (releases[0].assetEndingWith ("-macOS.zip") == nullptr);

    // An error object (rate limit) and rubbish say why.
    juce::String limited;
    CHECK (parseReleases (R"({ "message": "API rate limit exceeded" })", limited).empty());
    CHECK (limited.contains ("rate limit"));
    juce::String bad;
    CHECK (parseReleases ("<html>", bad).empty());
    CHECK (bad.isNotEmpty());
}

TEST_CASE ("0.296.0: the answer: newer or not, the notes since ours, the zip for this computer", "[updates]")
{
    juce::String error;
    const auto releases = parseReleases (releasesJson, error);

    const auto ours = answerFrom (sourceAt ("0.296.0"), releases, Platform::windows);
    CHECK (ours.reached);
    CHECK (ours.newer);
    CHECK (ours.newest == "0.298.0");
    REQUIRE (ours.since.size() == 2);   // 0.298.0 and 0.297.0, not ours or older
    CHECK (ours.since[0].version == "0.298.0");
    REQUIRE (ours.asset.has_value());
    CHECK (ours.asset->name.endsWith ("-Windows.zip"));
    CHECK (answerFrom (sourceAt ("0.296.0"), releases, Platform::linux).asset->name.endsWith ("-Linux.zip"));
    const auto mac = answerFrom (sourceAt ("0.296.0"), releases, Platform::mac);
    CHECK (! mac.asset.has_value());
    CHECK (mac.noAsset.contains ("macOS"));

    const auto notes = ours.notesText ("## Installing");
    CHECK (notes.startsWith ("0.298.0\nBold news. The code and a link."));
    CHECK (notes.contains ("- one\n- two"));
    CHECK (notes.contains ("0.297.0\n0.297.0\n- Seven things."));
    CHECK (! notes.contains ("Download the zip"));
    CHECK (! notes.contains ("not this"));
    CHECK (! notes.contains ("**"));

    const auto upToDate = answerFrom (sourceAt ("0.298.0"), releases, Platform::windows);
    CHECK (! upToDate.newer);
    CHECK (upToDate.since.empty());
    CHECK (! upToDate.asset.has_value());
    CHECK (! answerFrom (sourceAt ("0.300.0"), releases, Platform::windows).newer);   // (ahead of the releases: a build here)
}

TEST_CASE ("0.296.0: the helper scripts quote every path and wait for the process", "[updates]")
{
    HelperPlan plan;
    plan.copies.push_back ({ juce::File ("C:\\Users\\Me\\Documents\\Paragon PR7-S\\Updates\\0.298.0"), juce::File ("C:\\Apps\\Paragon PR7-S 100%") });
    plan.waitForPid = 4321;
    plan.thenStart = juce::File ("C:\\Apps\\Paragon PR7-S 100%\\Paragon PR7-S.exe");
    plan.log = juce::File ("C:\\Users\\Me\\Documents\\Paragon PR7-S\\Updates\\update log.txt");
   #if JUCE_WINDOWS
    const auto windows = helperScript (plan, Platform::windows);
    CHECK (windows.contains ("tasklist /FI \"PID eq 4321\""));
    CHECK (windows.contains ("robocopy \"C:\\Users\\Me\\Documents\\Paragon PR7-S\\Updates\\0.298.0\" \"C:\\Apps\\Paragon PR7-S 100%%\" /E"));
    CHECK (windows.contains ("start \"\" \"C:\\Apps\\Paragon PR7-S 100%%\\Paragon PR7-S.exe\""));
    CHECK (windows.contains (">> \"C:\\Users\\Me\\Documents\\Paragon PR7-S\\Updates\\update log.txt\""));
    CHECK (windows.contains ("GEQ 60"));
   #endif
   #if ! JUCE_WINDOWS   // (0.297.1: juce::File turns these paths into Windows ones there, so the text can't match)
    // Linux, with Linux paths (a quote in one).
    HelperPlan linux;
    linux.copies.push_back ({ juce::File ("/home/me/Paragon PR7-S/Updates/0.298.0"), juce::File ("/opt/it's here") });
    linux.waitForPid = 4321;
    linux.thenStart = juce::File ("/opt/it's here/Paragon PR7-S");
    linux.log = juce::File ("/home/me/update log.txt");
    const auto sh = helperScript (linux, Platform::linux);
    CHECK (sh.startsWith ("#!/bin/sh"));
    CHECK (sh.contains ("while kill -0 4321"));
    CHECK (sh.contains ("cp -a '/home/me/Paragon PR7-S/Updates/0.298.0'/. '/opt/it'\\''s here'/"));
    CHECK (sh.contains ("nohup '/opt/it'\\''s here/Paragon PR7-S'"));
    CHECK (sh.contains (">> '/home/me/update log.txt'"));
   #endif
    CHECK (helperScript ({}, Platform::linux).contains ("kill -0") == false);   // (no process: no wait; a plug-in's case)
}

TEST_CASE ("0.296.0: a folder tried for writing, a zip unpacked and the program found in it", "[updates]")
{
    const juce::TemporaryFile temp;
    const auto folder = temp.getFile();
    REQUIRE (folder.createDirectory());
    CHECK (canWriteTo (folder));
    CHECK (folder.getNumberOfChildFiles (juce::File::findFilesAndDirectories) == 0);   // (the probe removed)
    CHECK (! canWriteTo (folder.getChildFile ("missing")));

    // A zip shaped as a release's: the program, a .vst3 folder, the icons.
    const auto source = folder.getChildFile ("source");
    source.getChildFile ("Paragon PR7-S.exe").create();
    source.getChildFile ("Paragon PR7-S.exe").replaceWithText ("the program");
    source.getChildFile ("Paragon PR7-K.vst3").getChildFile ("Contents").getChildFile ("x86_64-win").createDirectory();
    source.getChildFile ("Paragon PR7-K.vst3").getChildFile ("Contents").getChildFile ("x86_64-win").getChildFile ("Paragon PR7-K.vst3").replaceWithText ("synth");
    juce::ZipFile::Builder builder;
    for (const auto& entry : juce::RangedDirectoryIterator (source, true, "*", juce::File::findFiles))
        builder.addFile (entry.getFile(), 6, entry.getFile().getRelativePathFrom (source).replaceCharacter ('\\', '/'));
    const auto zip = folder.getChildFile ("ParagonPR7-S-v0.298.0-Windows.zip");
    {
        juce::FileOutputStream out (zip);
        REQUIRE (builder.writeToStream (out, nullptr));
    }
    const auto into = folder.getChildFile ("0.298.0");
    into.getChildFile ("leftover.txt").create();   // (emptied first)
    juce::String error;
    REQUIRE (extractZip (zip, into, error));
    CHECK (error.isEmpty());
    CHECK (! into.getChildFile ("leftover.txt").exists());
    CHECK (into.getChildFile ("Paragon PR7-S.exe").loadFileAsString() == "the program");
    CHECK (findFileNamed (into, "Paragon PR7-K.vst3").loadFileAsString() == "synth");   // (the file inside the bundle)
    CHECK (findFileNamed (into, "Paragon PR7-S.exe") == into.getChildFile ("Paragon PR7-S.exe"));
    CHECK (findFileNamed (into, "nothing") == juce::File());

    // A broken zip says so.
    const auto broken = folder.getChildFile ("broken.zip");
    broken.replaceWithText ("not a zip");
    juce::String brokenError;
    CHECK (! extractZip (broken, folder.getChildFile ("b"), brokenError));
    CHECK (brokenError.isNotEmpty());
}

#if ! JUCE_WINDOWS
TEST_CASE ("0.296.0: the Linux helper waits for the process, copies, starts the program", "[updates]")
{
    const juce::TemporaryFile temp;
    const auto folder = temp.getFile();
    const auto from = folder.getChildFile ("new version"), to = folder.getChildFile ("app's folder");
    from.getChildFile ("sub").createDirectory();
    from.getChildFile ("prog").replaceWithText ("#!/bin/sh\ntouch \"$(dirname \"$0\")/started\"\n", false, false, "\n");
    from.getChildFile ("sub").getChildFile ("lib.so").replaceWithText ("new");
    to.createDirectory();
    to.getChildFile ("prog").replaceWithText ("old");
    to.getChildFile ("keep.txt").replaceWithText ("mine");

    juce::ChildProcess sleeper;   // (a process the helper must wait for: it says its own id first, then sleeps)
    REQUIRE (sleeper.start (juce::StringArray { "/bin/sh", "-c", "echo $$; exec sleep 1" }));
    HelperPlan plan;
    plan.copies.push_back ({ from, to });
    // (0.298.0: read from the sleeper itself. pgrep on its parent found nothing on CI's Linux runner.)
    juce::String said;
    char buffer[1];   // (one byte at a time: JUCE reads the pipe with fread, which waits for the whole buffer or the end)
    for (int i = 0; i < 100 && ! said.containsChar ('\n'); ++i)
    {
        const auto got = sleeper.readProcessOutput (buffer, (int) sizeof (buffer));
        if (got > 0)
            said += juce::String::fromUTF8 (buffer, got);
        else
            juce::Thread::sleep (10);
    }
    const auto sleeperId = said.trim().getIntValue();
    REQUIRE (sleeperId > 0);
    plan.waitForPid = sleeperId;
    plan.thenStart = to.getChildFile ("prog");
    plan.log = folder.getChildFile ("update log.txt");
    const auto script = folder.getChildFile ("update.sh");
    script.replaceWithText (helperScript (plan, Platform::linux), false, false, "\n");   // (JUCE writes \r\n unless told: sh reads it as part of the names)
    // (reaped as it ends: a finished child nobody has waited for is a zombie, and kill -0 still finds it)
    std::thread reaper ([&sleeper] { sleeper.waitForProcessToFinish (10000); });
    const auto started = juce::Time::getMillisecondCounterHiRes();
    juce::ChildProcess helper;
    REQUIRE (helper.start (juce::StringArray { "/bin/sh", script.getFullPathName() }));
    helper.waitForProcessToFinish (20000);
    reaper.join();
    INFO (script.loadFileAsString() + "\n---\n" + plan.log.loadFileAsString());
    CHECK (juce::Time::getMillisecondCounterHiRes() - started > 500.0);   // (it waited for the sleeper)
    CHECK (helper.getExitCode() == 0);
    CHECK (to.getChildFile ("sub").getChildFile ("lib.so").loadFileAsString() == "new");
    CHECK (to.getChildFile ("keep.txt").loadFileAsString() == "mine");
    for (int i = 0; i < 50 && ! to.getChildFile ("started").exists(); ++i)
        juce::Thread::sleep (50);
    CHECK (to.getChildFile ("started").exists());
    CHECK (plan.log.loadFileAsString().contains ("Copied."));
}
#endif

TEST_CASE ("0.296.0: the Hub's updates page and key, with the answer handed in", "[updates][hub]")
{
    pr7s::Studio studio (false);
    Hub hub (studio);
    hub.setSize (Hub::preferredWidth, Hub::preferredHeight);
    CHECK (hub.getCheckUpdatesKey().getButtonText() == "CHECK FOR UPDATES");
    CHECK (! hub.checkForUpdatesIfDue());   // (never in tests: no settings file, no application)
    CHECK (! hub.isCheckingForUpdates());

    juce::String error;
    const auto releases = parseReleases (releasesJson, error);
    auto source = Hub::studioUpdateSource();

    // A quiet check finding nothing: nothing shown, nothing lit.
    source.currentVersion = "0.298.0";
    hub.showUpdateAnswer (answerFrom (source, releases), true);
    CHECK (! hub.isShowingUpdates());
    CHECK (! hub.isUpdateKeyLit());

    // A quiet check finding a newer one: the key lit, no page.
    source.currentVersion = "0.296.0";
    hub.showUpdateAnswer (answerFrom (source, releases), true);
    CHECK (! hub.isShowingUpdates());
    CHECK (hub.isUpdateKeyLit());
    CHECK (hub.getCheckUpdatesKey().getButtonText() == "UPDATE READY");

    // Asked: the page with the notes and the three keys.
    hub.showUpdateAnswer (answerFrom (source, releases), false);
    CHECK (hub.isShowingUpdates());
    auto& panel = hub.getUpdatePanel();
    CHECK (panel.isVisible());
    CHECK (panel.getState() == UpdatePanel::State::ready);
    CHECK (panel.getTitle() == "0.298.0 IS READY");
    CHECK (panel.getNotes().contains ("Bold news."));
    CHECK (panel.getUpdateNowKey().isVisible());
    CHECK (panel.getDownloadKey().isVisible());
    CHECK (panel.getLaterKey().isVisible());
    // LATER: back to the projects.
    panel.getLaterKey().onClick();
    CHECK (! hub.isShowingUpdates());

    // Up to date, failed.
    source.currentVersion = "0.298.0";
    hub.showUpdateAnswer (answerFrom (source, releases), false);
    CHECK (panel.getState() == UpdatePanel::State::upToDate);
    CHECK (panel.getTitle() == "UP TO DATE: " + juce::String (PR7S_VERSION));   // (the version running)
    CHECK (! panel.getUpdateNowKey().isVisible());
    CHECK (panel.getCheckAgainKey().isVisible());
    CHECK (! hub.isUpdateKeyLit());
    Answer failed;
    failed.error = "Couldn't reach GitHub";
    hub.showUpdateAnswer (failed, false);
    CHECK (panel.getState() == UpdatePanel::State::failed);
    CHECK (panel.getSubtitle().contains ("COULDN'T REACH GITHUB"));

    // Another tab hides the page; the auto toggle sits on HUB SETTINGS (on by default).
    hub.showSettingsPage (true);
    CHECK (! panel.isVisible());
    CHECK (hub.getAutoUpdatesToggle().isVisible());
    CHECK (hub.getAutoUpdatesToggle().getToggleState());
    hub.getAutoUpdatesToggle().setToggleState (false, juce::sendNotification);
    hub.getAutoUpdatesToggle().onClick();
    CHECK (! hub.getAutoUpdates());
}

TEST_CASE ("0.296.0: the Hub's updates settings in the settings file", "[updates][hub]")
{
    pr7s::Studio studio (false);
    const juce::TemporaryFile temp (".settings");
    juce::PropertiesFile::Options options;
    studio.setSettingsForTests (std::make_unique<juce::PropertiesFile> (temp.getFile(), options));
    Hub hub (studio);
    CHECK (hub.getAutoUpdates());
    hub.setAutoUpdates (false);
    CHECK (! studio.getSettings()->getBoolValue ("updateCheckAuto", true));
    // After an update: "UPDATED TO" once, the key removed.
    studio.getSettings()->setValue ("updateJustInstalled", PR7S_VERSION);
    hub.showJustInstalled();
    CHECK (hub.isShowingUpdates());
    CHECK (hub.getUpdatePanel().getState() == UpdatePanel::State::installed);
    CHECK (hub.getUpdatePanel().getTitle() == "UPDATED TO " + juce::String (PR7S_VERSION));
    CHECK (studio.getSettings()->getValue ("updateJustInstalled").isEmpty());
    // A version that isn't the one running: the copy didn't happen.
    studio.getSettings()->setValue ("updateJustInstalled", "9.9.9");
    hub.showJustInstalled();
    CHECK (hub.getUpdatePanel().getState() == UpdatePanel::State::notInstalled);
    CHECK (hub.getUpdatePanel().getSubtitle().contains ("UPDATE LOG.TXT"));
}

TEST_CASE ("0.296.0: GitHub really asked (needs the internet)", "[.updates-live]")
{
    auto source = Hub::studioUpdateSource();
    source.currentVersion = "0.1.0";
    const auto answer = checkReleases (source);
    INFO (answer.error);
    REQUIRE (answer.reached);
    CHECK (answer.newer);
    CHECK (compareVersions (answer.newest, "0.295.0") >= 0);
    REQUIRE (answer.asset.has_value());
    CHECK (answer.asset->size > 1000000);
    std::printf ("Newest: %s, %d newer releases, this computer's zip: %s (%lld bytes)\nNotes of the newest:\n%s\n",
                 answer.newest.toRawUTF8(), (int) answer.since.size(), answer.asset->name.toRawUTF8(), (long long) answer.asset->size,
                 plainNotes (answer.since.front().notes, source.notesEndAt).substring (0, 600).toRawUTF8());
}

TEST_CASE ("0.299.1: the Windows helper runs through cmd.exe, its path quoted twice", "[updates]")
{
    using namespace paragon::updates;
    // cmd /c takes away the outer pair of quotes, so a path with spaces needs two pairs.
    CHECK (helperCommandLine ("C:\\Users\\me\\Documents\\Paragon PR7-S\\Updates\\update.cmd")
           == "/d /c \"\"C:\\Users\\me\\Documents\\Paragon PR7-S\\Updates\\update.cmd\"\"");
}
