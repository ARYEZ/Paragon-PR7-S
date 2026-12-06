#include "ui/UpdatesPage.h"
#include "ui/Logo.h"
#include "ui/ParagonLookAndFeel.h"
#include "engine/SessionLog.h"

namespace up = paragon::updates;

namespace
{
    constexpr int rowHeight = 70;
    const juce::Colour rowColour { 0xff0d0a0e }, rowSelected { 0xff1a1418 };

    juce::Font text (float h) { return ParagonLookAndFeel::textFont (h); }
    juce::Font title (float h) { return ParagonLookAndFeel::titleFont (h); }

    void styleKey (juce::TextButton& b)
    {
        b.setColour (juce::TextButton::buttonColourId, juce::Colour (0xff1c1c20));
        b.setColour (juce::TextButton::textColourOffId, ParagonColours::text);
        b.setWantsKeyboardFocus (false);
    }

    // The family's tile: the studio's own icon, else the plug-in's letters in the gradient on onyx with the red edge.
    void drawTile (juce::Graphics& g, juce::Rectangle<float> area, const pr7s::FamilyApp& app)
    {
        if (app.isStudio)
        {
            Logo::drawAppIcon (g, area, false);
            return;
        }
        g.setColour (juce::Colour (0xff141016));
        g.fillRoundedRectangle (area, area.getWidth() * 0.2f);
        g.setColour (pr7s::FamilyColours::red.withAlpha (0.85f));
        g.drawRoundedRectangle (area.reduced (0.75f), area.getWidth() * 0.2f, 1.5f);
        const auto letters = "7" + app.member;
        g.setFont (title (area.getHeight() * 0.62f));
        ParagonColours::setTextFill (g, ParagonColours::accent, letters, area, juce::Justification::centred);
        g.drawText (letters, area, juce::Justification::centred, false);
    }
}

//==============================================================================
class UpdatesPage::RowView final : public juce::Component
{
public:
    RowView (UpdatesPage& p, int i) : page (p), index (i)
    {
        styleKey (updateKey);
        styleKey (menuKey);
        updateKey.onClick = [this] { page.update (index); };
        menuKey.onClick = [this] { page.showRowMenu (index); };
        menuKey.setTooltip ("What's new, the folder it's in, the release page, the zip only");
        addAndMakeVisible (updateKey);
        addAndMakeVisible (menuKey);
    }

    void refresh()
    {
        const auto& row = page.rows[(size_t) index];
        const auto newer = row.answer.has_value() && row.answer->reached && row.answer->newer;
        updateKey.setVisible (newer && (row.state == RowState::ready || row.state == RowState::notUpdated));
        updateKey.setEnabled (! page.isBusy() && row.answer.has_value() && row.answer->asset.has_value());
        updateKey.setTooltip (row.app.isStudio ? "Downloads it, quits the studio (asking about unsaved changes first), puts the new files in place and starts it again"
                                               : "Downloads it and puts it in " + row.app.bundle.getParentDirectory().getFullPathName()
                                                 + " (now, or once the studio closes when it's in use)");
        repaint();
    }

    void resized() override
    {
        auto r = getLocalBounds().reduced (10, 0);
        menuKey.setBounds (r.removeFromRight (34).withSizeKeepingCentre (34, 34));
        r.removeFromRight (8);
        updateKey.setBounds (r.removeFromRight (96).withSizeKeepingCentre (96, 34));
        r.removeFromRight (10);
        pillArea = r.removeFromRight (184).withSizeKeepingCentre (184, 28);
    }

    void paint (juce::Graphics& g) override
    {
        const auto& row = page.rows[(size_t) index];
        const auto chosen = page.selected == index;
        g.setColour (chosen ? rowSelected : rowColour);
        g.fillRoundedRectangle (getLocalBounds().toFloat().reduced (0.0f, 3.0f), 6.0f);
        if (chosen)
        {
            g.setColour (pr7s::FamilyColours::red.withAlpha (0.6f));
            g.drawRoundedRectangle (getLocalBounds().toFloat().reduced (0.5f, 3.5f), 6.0f, 1.0f);
        }
        auto r = getLocalBounds().reduced (12, 0);
        drawTile (g, r.removeFromLeft (46).withSizeKeepingCentre (46, 46).toFloat(), row.app);
        r.removeFromLeft (14);
        r.setRight (pillArea.getX() - 10);
        auto lines = r.withSizeKeepingCentre (r.getWidth(), 56);
        g.setColour (ParagonColours::text);
        g.setFont (title (22.0f));
        g.drawText (row.app.name.fromFirstOccurrenceOf ("Paragon ", false, true).toUpperCase(), lines.removeFromTop (24), juce::Justification::centredLeft, true);
        g.setColour (ParagonColours::textDim);
        g.setFont (text (15.0f));
        g.drawText (row.app.description.toUpperCase(), lines.removeFromTop (17), juce::Justification::centredLeft, true);
        g.setFont (text (12.0f));
        const auto where = row.note.isNotEmpty() ? row.note.toUpperCase()
                                                 : (row.app.isStudio ? juce::String ("THIS PROGRAM") : row.app.bundle.getParentDirectory().getFullPathName());
        g.setColour (row.note.isNotEmpty() ? ParagonColours::text : ParagonColours::textDim);
        g.drawText (where, lines, juce::Justification::centredLeft, true);

        const auto pill = page.getPillText (index);
        const auto lit = row.state == RowState::ready || row.state == RowState::updated;
        const auto area = pillArea.toFloat();
        if (lit)
        {
            ParagonColours::setFill (g, ParagonColours::accent, area, false);
            g.fillRoundedRectangle (area, area.getHeight() * 0.5f);
            g.setColour (juce::Colours::black);
        }
        else
        {
            g.setColour (ParagonColours::panelEdge);
            g.drawRoundedRectangle (area.reduced (0.5f), area.getHeight() * 0.5f, 1.0f);
            g.setColour (row.state == RowState::failed || row.state == RowState::notUpdated ? ParagonColours::meterRed
                                                                                            : ParagonColours::textDim);
        }
        g.setFont (text (15.0f));
        g.drawText (pill, pillArea.reduced (10, 0), juce::Justification::centred, true);
    }

    void mouseDown (const juce::MouseEvent& e) override
    {
        page.select (index);
        if (e.mods.isPopupMenu())
            page.showRowMenu (index);
    }

    juce::TextButton updateKey { "UPDATE" }, menuKey { juce::CharPointer_UTF8 ("\xe2\x8b\xae") };
    juce::Rectangle<int> pillArea;

private:
    UpdatesPage& page;
    int index;
};

class UpdatesPage::List final : public juce::Component
{
public:
    explicit List (UpdatesPage& p) : page (p) {}
    void resized() override
    {
        for (size_t i = 0; i < page.views.size(); ++i)
            page.views[i]->setBounds (0, (int) i * rowHeight, getWidth(), rowHeight);
    }
private:
    UpdatesPage& page;
};

//==============================================================================
UpdatesPage::UpdatesPage (pr7s::Studio& s) : studio (s)
{
    list = std::make_unique<List> (*this);
    viewport.setViewedComponent (list.get(), false);
    viewport.setScrollBarsShown (true, false);
    addAndMakeVisible (viewport);

    notes.setMultiLine (true, true);
    notes.setReadOnly (true);
    notes.setScrollbarsShown (true);
    notes.setCaretVisible (false);
    notes.setFont (juce::Font (ParagonLookAndFeel::lowercaseFont (15.0f, juce::Font::plain)));   // (the notes have small letters: Inter)
    notes.setColour (juce::TextEditor::backgroundColourId, rowColour);
    notes.setColour (juce::TextEditor::textColourId, ParagonColours::text);
    notes.setColour (juce::TextEditor::outlineColourId, ParagonColours::panelEdge);
    notes.setColour (juce::TextEditor::focusedOutlineColourId, ParagonColours::panelEdge);
    notes.setIndents (12, 10);
    addAndMakeVisible (notes);

    for (auto* b : { &checkKey, &updateAllKey, &restartKey })
    {
        styleKey (*b);
        addAndMakeVisible (*b);
    }
    checkKey.setTooltip ("Asks GitHub for the newest version of the studio and of every Paragon plug-in listed");
    updateAllKey.setTooltip ("Updates every row with a newer version: the plug-ins first, the studio last (it quits and starts again)");
    restartKey.setTooltip ("Closes the studio (asking about unsaved changes first), copies the plug-in updates that were waiting, "
                           "and starts it again. Close any other program using those plug-ins first.");
    checkKey.onClick = [this] { checkNow (false); };
    updateAllKey.onClick = [this] { updateAll(); };
    restartKey.onClick = [this] { if (onRestart) onRestart(); };
    refreshApps (false);
}

void UpdatesPage::visibilityChanged()
{
    if (isVisible() && ! pluginsListed)
        refreshApps();
}

UpdatesPage::~UpdatesPage()
{
    stopTimer();
    checkJob.reset();
    downloadJob.reset();
}

juce::File UpdatesPage::downloadRoot()
{
    return juce::File::getSpecialLocation (juce::File::userDocumentsDirectory).getChildFile ("Paragon PR7-S").getChildFile ("Updates");
}

up::UpdateSource UpdatesPage::studioSource()
{
    up::UpdateSource source;
    source.repository = "ARYEZ/Paragon-PR7-S";
    source.product = "Paragon PR7-S";
    source.currentVersion = PR7S_VERSION;
    source.userAgent = "Paragon-PR7-S updater";
    source.downloadFolder = downloadRoot();
    return source;
}

void UpdatesPage::setPluginFoldersForTests (const juce::StringArray& folders)
{
    foldersForTests = folders;
    refreshApps();
}

juce::String UpdatesPage::keyOf (const Row& row)
{
    return row.app.isStudio ? juce::String ("studio") : row.app.bundle.getFullPathName().toLowerCase();
}

int UpdatesPage::rowOfKey (const juce::String& key) const
{
    for (size_t i = 0; i < rows.size(); ++i)
        if (keyOf (rows[i]) == key)
            return (int) i;
    return -1;
}

int UpdatesPage::findRow (const juce::String& name) const
{
    for (size_t i = 0; i < rows.size(); ++i)
        if (rows[i].app.name.equalsIgnoreCase (name))
            return (int) i;
    return -1;
}

void UpdatesPage::refreshApps (bool withPlugins)
{
    pluginsListed = pluginsListed || withPlugins;
    std::vector<Row> made;
    Row studioRow;
    studioRow.app.isStudio = true;
    studioRow.app.name = "Paragon PR7-S";
    studioRow.app.member = "S";
    studioRow.app.description = pr7s::familyDescription ("S");
    studioRow.app.bundle = juce::File::getSpecialLocation (juce::File::currentExecutableFile);
    studioRow.app.installed = PR7S_VERSION;
    studioRow.app.source = studioSource();
    made.push_back (studioRow);

    auto& host = studio.getPluginHost();
    auto types = host.getKnownPlugins().getTypes();
    types.addArray (host.getFoundBackline());
    juce::StringArray folders;
    if (! withPlugins)
        types.clear();
    else if (foldersForTests.has_value())
        folders = *foldersForTests;
    else
    {
        folders = host.pluginFolders();
        folders.addIfNotAlreadyThere (juce::File::getSpecialLocation (juce::File::currentApplicationFile).getParentDirectory().getFullPathName());
    }
    for (const auto& app : pr7s::findFamilyPlugins (types, folders, downloadRoot()))
    {
        Row row;
        row.app = app;
        made.push_back (row);
    }
    // What was known of a row stays with it (by its place).
    for (auto& row : made)
        if (const auto old = rowOfKey (keyOf (row)); old >= 0)
        {
            const auto& was = rows[(size_t) old];
            row.state = was.state;
            row.note = was.note;
            row.answer = was.answer;
            if (row.answer.has_value() && row.state != RowState::updated)
                row.answer->newer = up::compareVersions (row.answer->newest, row.app.installed) > 0;
        }
    // A plug-in update waiting for the studio to close (from this session or an earlier one) shows on its row.
    for (const auto& p : pr7s::PendingUpdates (studio.getSettings()).get())
        for (auto& row : made)
            if (! p.handed && ! row.app.isStudio && row.app.bundle == p.bundle && row.state != RowState::waiting)
            {
                row.state = RowState::waiting;
                row.note = "Downloaded (" + p.version + "): it's put in place when the studio closes";
            }
    const auto selectedKey = selected >= 0 && selected < (int) rows.size() ? keyOf (rows[(size_t) selected]) : juce::String();
    rows = std::move (made);
    selected = juce::jmax (0, rowOfKey (selectedKey));
    views.clear();
    for (size_t i = 0; i < rows.size(); ++i)
    {
        views.push_back (std::make_unique<RowView> (*this, (int) i));
        list->addAndMakeVisible (*views.back());
    }
    resized();
    refreshKeys();
    refreshNotes();
}

//==============================================================================
void UpdatesPage::checkNow (bool quiet)
{
    if (checkJob != nullptr)
        return;
    refreshApps();
    quietCheck = quiet;
    std::vector<up::UpdateSource> sources;
    std::vector<juce::String> keys;
    for (auto& row : rows)
    {
        if (row.state != RowState::waiting && row.state != RowState::downloading && row.state != RowState::queued)
            row.state = RowState::checking;
        sources.push_back (row.app.source);
        keys.push_back (keyOf (row));
    }
    if (! quiet)
        status = "ASKING GITHUB FOR " + juce::String ((int) sources.size()) + (sources.size() == 1 ? " APP'S" : " APPS'") + " RELEASES...";
    refreshKeys();
    checkJob = std::make_unique<up::Job<std::vector<up::Answer>>> (
        [sources] (const std::atomic<bool>& cancelled)
        {
            std::vector<up::Answer> answers;
            for (const auto& source : sources)
            {
                if (cancelled)
                    break;
                answers.push_back (up::checkReleases (source, &cancelled));
            }
            return answers;
        },
        [this, keys] (std::vector<up::Answer> answers)
        {
            juce::MessageManager::callAsync ([safe = juce::Component::SafePointer<UpdatesPage> (this)] { if (safe != nullptr) safe->checkJob.reset(); });
            // (rows made again meanwhile: the answers go to their rows by key)
            std::vector<up::Answer> inOrder (rows.size());
            std::vector<bool> got (rows.size(), false);
            for (size_t i = 0; i < keys.size() && i < answers.size(); ++i)
                if (const auto r = rowOfKey (keys[i]); r >= 0)
                {
                    inOrder[(size_t) r] = answers[i];
                    got[(size_t) r] = true;
                }
            for (size_t i = 0; i < rows.size(); ++i)
                if (! got[i])
                {
                    inOrder[i].error = "not asked";
                    inOrder[i].reached = false;
                }
            showAnswers (inOrder);
        });
}

void UpdatesPage::showAnswers (const std::vector<up::Answer>& answers)
{
    checked = true;
    int newer = 0, failed = 0;
    for (size_t i = 0; i < rows.size() && i < answers.size(); ++i)
    {
        auto& row = rows[i];
        if (answers[i].error == "not asked")
        {
            if (row.state == RowState::checking)
                row.state = RowState::unchecked;
            continue;
        }
        row.answer = answers[i];
        if (row.state == RowState::waiting || row.state == RowState::downloading || row.state == RowState::queued)
            continue;
        row.note.clear();
        if (! answers[i].reached)
        {
            row.state = RowState::failed;
            row.note = "Couldn't check: " + answers[i].error;
            ++failed;
        }
        else if (answers[i].newer)
        {
            row.state = RowState::ready;
            if (! answers[i].asset.has_value())
                row.note = answers[i].noAsset;
            ++newer;
        }
        else
            row.state = RowState::upToDate;
    }
    pr7s::SessionLog::note ("Update: checked " + juce::String ((int) rows.size()) + " app(s): " + juce::String (newer) + " newer, "
                            + juce::String (failed) + " not reached");
    if (! quietCheck || status.startsWith ("ASKING"))
        status = failed > 0 && newer == 0 ? "COULDN'T REACH GITHUB FOR " + juce::String (failed) + " OF THEM (SEE EACH ROW)"
                                          : juce::String();
    quietCheck = false;
    // The first row with something new is the one shown.
    for (size_t i = 0; i < rows.size(); ++i)
        if (rows[i].state == RowState::ready)
        {
            selected = (int) i;
            break;
        }
    refreshKeys();
    refreshNotes();
    if (onChecked)
        onChecked();
}

int UpdatesPage::getUpdateCount() const
{
    int n = 0;
    for (const auto& row : rows)
        n += row.state == RowState::ready || row.state == RowState::queued || row.state == RowState::downloading ? 1 : 0;
    return n;
}

int UpdatesPage::getWaitingCount() const
{
    return pr7s::PendingUpdates (studio.getSettings()).countWaiting();
}

//==============================================================================
void UpdatesPage::update (int row)
{
    if (row < 0 || row >= (int) rows.size() || ! rows[(size_t) row].answer.has_value() || ! rows[(size_t) row].answer->asset.has_value())
        return;
    const auto key = keyOf (rows[(size_t) row]);
    if (std::find (queue.begin(), queue.end(), key) != queue.end() || key == downloadingKey)
        return;
    rows[(size_t) row].state = RowState::queued;
    // (the studio last: installing it quits)
    if (! queue.empty() && queue.back() == "studio" && key != "studio")
        queue.insert (queue.end() - 1, key);
    else
        queue.push_back (key);
    startNextDownload();
    refreshKeys();
}

void UpdatesPage::updateAll()
{
    for (size_t i = 1; i < rows.size(); ++i)
        if (rows[i].state == RowState::ready)
            update ((int) i);
    if (! rows.empty() && rows[0].state == RowState::ready)
        update (0);
}

void UpdatesPage::startNextDownload()
{
    if (downloadJob != nullptr || queue.empty())
        return;
    const auto key = queue.front();
    queue.erase (queue.begin());
    const auto row = rowOfKey (key);
    if (row < 0)
    {
        startNextDownload();
        return;
    }
    startDownload (row, true);
}

void UpdatesPage::downloadOnly (int row)
{
    if (isBusy() || row < 0 || row >= (int) rows.size() || ! rows[(size_t) row].answer.has_value() || ! rows[(size_t) row].answer->asset.has_value())
        return;
    startDownload (row, false);
}

void UpdatesPage::startDownload (int row, bool install)
{
    auto& r = rows[(size_t) row];
    const auto source = r.app.source;
    const auto asset = *r.answer->asset;
    const auto version = r.answer->newest;
    const auto key = keyOf (r);
    downloadingKey = key;
    r.state = RowState::downloading;
    r.note.clear();
    progress = std::make_shared<std::atomic<double>> (0.0);
    shownProgress = -1;
    status = "DOWNLOADING " + r.app.name.toUpperCase() + " " + version + "...";
    pr7s::SessionLog::note ("Update: downloading " + asset.name + " (" + juce::String (asset.size) + " bytes)");
    startTimerHz (15);
    auto p = progress;
    downloadJob = std::make_unique<up::Job<Downloaded>> (
        [source, asset, version, install, p] (const std::atomic<bool>& cancelled)
        {
            Downloaded result;
            result.zip = up::downloadAsset (asset, source.downloadFolder, source, result.error, &cancelled,
                                            [p] (double v) { p->store (v); });
            if (result.error.isEmpty() && install && ! cancelled)
            {
                const auto into = source.downloadFolder.getChildFile (version);
                if (up::extractZip (result.zip, into, result.error))
                    result.unpacked = into;
            }
            return result;
        },
        [this, key, install, version] (Downloaded result) { downloadDone (key, result, install, version); });
    refreshKeys();
}

void UpdatesPage::downloadDone (const juce::String& key, const Downloaded& result, bool install, const juce::String& version)
{
    juce::MessageManager::callAsync ([safe = juce::Component::SafePointer<UpdatesPage> (this)]
    {
        if (safe == nullptr)
            return;
        safe->downloadJob.reset();
        safe->downloadingKey.clear();
        safe->stopTimer();
        safe->startNextDownload();
        safe->refreshKeys();
    });
    const auto row = rowOfKey (key);
    if (row < 0)
        return;
    if (! install)
    {
        auto& r = rows[(size_t) row];
        r.state = r.answer.has_value() && r.answer->newer ? RowState::ready : RowState::upToDate;
        if (result.error.isNotEmpty())
            status = "THE DOWNLOAD DIDN'T FINISH: " + result.error.toUpperCase();
        else
        {
            status = "DOWNLOADED: " + result.zip.getFullPathName();
            result.zip.revealToUser();
        }
        refreshKeys();
        return;
    }
    finishDownload (row, result.unpacked, result.error, version);
}

void UpdatesPage::finishDownload (int row, const juce::File& unpacked, const juce::String& error, const juce::String& version)
{
    if (row < 0 || row >= (int) rows.size())
        return;
    auto& r = rows[(size_t) row];
    const auto name = r.app.name.toUpperCase();
    if (error.isNotEmpty() || ! unpacked.isDirectory())
    {
        r.state = r.answer.has_value() && r.answer->newer ? RowState::ready : RowState::upToDate;
        r.note = "The download didn't finish: " + (error.isNotEmpty() ? error : juce::String ("nothing unpacked")) + ". Nothing was changed.";
        pr7s::SessionLog::note ("Update: " + r.app.name + " download failed (" + error + ")");
        status = name + " WASN'T UPDATED";
        refreshKeys();
        refreshNotes();
        return;
    }
    if (r.app.isStudio)
    {
        r.state = RowState::ready;
        r.note = "Downloaded and unpacked: installing";
        status = "INSTALLING PARAGON PR7-S " + version + ": THE STUDIO CLOSES AND STARTS AGAIN";
        refreshKeys();
        if (onInstallStudio)
            onInstallStudio (unpacked, version);
        return;
    }
    const auto staged = pr7s::findBundleIn (unpacked, r.app.bundle.getFileName());
    if (! staged.exists())
    {
        r.state = RowState::ready;
        r.note = "The zip has no " + r.app.bundle.getFileName() + ". Nothing was changed.";
        pr7s::SessionLog::note ("Update: " + unpacked.getFullPathName() + " has no " + r.app.bundle.getFileName());
        refreshKeys();
        return;
    }
    auto wait = [&] (const juce::String& why)
    {
        pr7s::PendingUpdates (studio.getSettings()).add ({ r.app.name, version, staged, r.app.bundle, false });
        r.state = RowState::waiting;
        r.note = why;
        pr7s::SessionLog::note ("Update: " + r.app.name + " " + version + " waits for the studio to close (" + why + ")");
    };
    if (! up::canWriteTo (r.app.bundle.getParentDirectory()))
    {
        r.state = RowState::ready;
        r.note = "The studio can't change files in " + r.app.bundle.getParentDirectory().getFullPathName()
               + ": copy the new " + r.app.bundle.getFileName() + " there by hand (its folder is open now)";
        staged.getParentDirectory().revealToUser();
        pr7s::SessionLog::note ("Update: can't write in " + r.app.bundle.getParentDirectory().getFullPathName());
    }
    else if (pr7s::wasPluginLoaded (r.app.bundle))
        wait ("The studio has it loaded: it's put in place when the studio closes");
    else
    {
        juce::String why;
        switch (pr7s::installBundleNow (staged, r.app.bundle, why))
        {
            case pr7s::InstallOutcome::done:
            {
                pr7s::PendingUpdates (studio.getSettings()).remove (r.app.bundle);
                const auto now = pr7s::bundleVersion (r.app.bundle);
                r.app.installed = now.isNotEmpty() ? now : version;
                r.app.source.currentVersion = r.app.installed;
                r.state = RowState::updated;
                r.note = "Updated: the studio uses the new version the next time it loads it";
                studio.getPluginHost().noteBundleVersion (r.app.bundle, r.app.installed);
                staged.getParentDirectory().deleteRecursively();
                pr7s::SessionLog::note ("Update: " + r.app.name + " updated to " + version + " in " + r.app.bundle.getFullPathName());
                break;
            }
            case pr7s::InstallOutcome::inUse:
                wait ("Another program has it open: it's put in place when the studio closes; close that program first");
                break;
            case pr7s::InstallOutcome::failed:
                r.state = RowState::ready;
                r.note = "It couldn't be put in place: " + why;
                pr7s::SessionLog::note ("Update: " + r.app.name + " failed (" + why + ")");
                break;
        }
    }
    status.clear();
    refreshKeys();
    refreshNotes();
}

//==============================================================================
bool UpdatesPage::reportFinished()
{
    juce::StringArray said;
    // The studio's own update (0.296.0's "UPDATED TO x").
    if (auto* settings = studio.getSettings())
    {
        const auto version = settings->getValue ("updateJustInstalled");
        if (version.isNotEmpty())
        {
            settings->removeValue ("updateJustInstalled");
            if (up::compareVersions (version, PR7S_VERSION) == 0)
            {
                pr7s::SessionLog::note ("Update: now running " + version);
                said.add ("UPDATED TO " + version);
                rows[0].state = RowState::updated;
                rows[0].note = "The new version is running. Your settings, songs and plug-ins are as they were.";
            }
            else
            {
                said.add ("THE STUDIO'S UPDATE TO " + version + " DIDN'T FINISH (THIS IS STILL " + juce::String (PR7S_VERSION) + ")");
                rows[0].state = RowState::notUpdated;
                rows[0].note = "What happened is in " + downloadRoot().getChildFile ("update log.txt").getFullPathName();
            }
        }
    }
    const auto outcome = pr7s::PendingUpdates (studio.getSettings()).takeFinished();
    if (! outcome.done.empty() || ! outcome.failed.empty())
        refreshApps();   // (the versions read again from the plug-ins' folders)
    for (const auto& done : outcome.done)
    {
        said.add (done.name.toUpperCase() + " UPDATED TO " + done.version);
        pr7s::SessionLog::note ("Update: " + done.name + " is now " + done.version + " (" + done.bundle.getFullPathName() + ")");
        const auto now = pr7s::bundleVersion (done.bundle);
        studio.getPluginHost().noteBundleVersion (done.bundle, now.isNotEmpty() ? now : done.version);
        for (auto& row : rows)
            if (row.app.bundle == done.bundle)
            {
                row.state = RowState::updated;
                row.note = "Updated when the studio closed: this is the new version";
            }
    }
    for (const auto& failed : outcome.failed)
    {
        said.add (failed.name.toUpperCase() + " WASN'T UPDATED");
        pr7s::SessionLog::note ("Update: " + failed.name + " " + failed.version + " didn't take (" + failed.bundle.getFullPathName() + ")");
        for (auto& row : rows)
            if (row.app.bundle == failed.bundle)
            {
                row.state = RowState::notUpdated;
                row.note = "Another program had it open: close it, then press UPDATE again";
            }
        failed.staged.getParentDirectory().deleteRecursively();
    }
    if (said.isEmpty())
        return false;
    status = said.joinIntoString (". ") + (outcome.failed.empty() ? juce::String() : ". WHAT HAPPENED IS IN "
                                                                     + downloadRoot().getChildFile ("update log.txt").getFullPathName().toUpperCase());
    refreshKeys();
    refreshNotes();
    return true;
}

//==============================================================================
juce::String UpdatesPage::getPillText (int index) const
{
    if (index < 0 || index >= (int) rows.size())
        return {};
    const auto& row = rows[(size_t) index];
    const auto installed = row.app.installed.isNotEmpty() ? row.app.installed : juce::String ("?");
    switch (row.state)
    {
        case RowState::unchecked:   return "INSTALLED " + installed;
        case RowState::checking:    return "CHECKING...";
        case RowState::upToDate:    return "UP TO DATE " + installed;
        case RowState::ready:       return "UPDATE " + (row.answer.has_value() ? row.answer->newest : juce::String());
        case RowState::failed:      return "INSTALLED " + installed;
        case RowState::queued:      return "WAITING TO DOWNLOAD";
        case RowState::downloading:
        {
            const auto p = progress != nullptr ? progress->load() : 0.0;
            return p >= 1.0 ? juce::String ("UNPACKING...") : p < 0.0 ? juce::String ("DOWNLOADING...")
                                                            : "DOWNLOADING " + juce::String (juce::roundToInt (p * 100.0)) + "%";
        }
        case RowState::waiting:     return "AFTER THE STUDIO CLOSES";
        case RowState::updated:     return "UPDATED TO " + installed;
        case RowState::notUpdated:  return "NOT UPDATED";
    }
    return {};
}

juce::String UpdatesPage::getFootText() const
{
    if (isChecking())
        return "CHECKING...";
    if (! checked)
        return "NOT CHECKED YET";
    const auto n = getUpdateCount();
    return n == 0 ? juce::String ("EVERYTHING IS UP TO DATE") : juce::String (n) + (n == 1 ? " UPDATE" : " UPDATES");
}

juce::TextButton* UpdatesPage::getUpdateKey (int row)
{
    return row >= 0 && row < (int) views.size() ? &views[(size_t) row]->updateKey : nullptr;
}

void UpdatesPage::select (int row)
{
    if (row < 0 || row >= (int) rows.size() || row == selected)
        return;
    const auto old = selected;
    selected = row;
    if (old >= 0 && old < (int) views.size())
        views[(size_t) old]->repaint();
    views[(size_t) row]->repaint();
    refreshNotes();
}

void UpdatesPage::refreshNotes()
{
    if (selected < 0 || selected >= (int) rows.size())
        return;
    const auto& row = rows[(size_t) selected];
    notesTitle = "WHAT'S NEW IN " + row.app.name.toUpperCase();
    juce::String body;
    if (row.answer.has_value() && row.answer->reached && row.answer->newer)
        body = row.answer->notesText (row.app.source.notesEndAt);
    else if (row.answer.has_value() && row.answer->reached)
        body = "You have the newest version (" + row.answer->newest + ").";
    else if (row.answer.has_value())
        body = "GitHub couldn't be asked: " + row.answer->error;
    else
        body = "Press CHECK NOW to ask GitHub for its newest version.";
    if (notes.getText() != body)
    {
        notes.setText (body, false);
        notes.moveCaretToTop (false);
    }
    repaint (notesTitleArea);
}

void UpdatesPage::refreshKeys()
{
    checkKey.setEnabled (! isChecking() && ! isBusy());
    updateAllKey.setEnabled (! isChecking() && ! isBusy() && getUpdateCount() > 0);
    const auto waiting = getWaitingCount();
    restartKey.setVisible (waiting > 0);
    restartKey.setEnabled (! isBusy());
    restartKey.setButtonText ("RESTART TO FINISH (" + juce::String (waiting) + ")");
    for (auto& v : views)
        v->refresh();
    resized();
    repaint();
    if (onCountChanged)
        onCountChanged();
}

void UpdatesPage::showRowMenu (int row)
{
    if (row < 0 || row >= (int) rows.size())
        return;
    const auto& r = rows[(size_t) row];
    juce::PopupMenu menu;
    const auto hasRelease = r.answer.has_value() && r.answer->reached && ! r.answer->since.empty();
    menu.addItem (1, "What's New", r.answer.has_value() && r.answer->reached);
    menu.addItem (2, r.app.isStudio ? "Show the Studio's Folder" : "Show in Its Folder", r.app.bundle.exists());
    menu.addItem (3, "Open the Release Page", hasRelease || (r.answer.has_value() && r.answer->reached));
    menu.addItem (4, "Download the Zip Only", ! isBusy() && r.answer.has_value() && r.answer->asset.has_value());
    if (r.state == RowState::waiting)
    {
        menu.addSeparator();
        menu.addItem (5, "Don't Put It in Place When the Studio Closes");
    }
    menu.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (views[(size_t) row]->menuKey),
                        [safe = juce::Component::SafePointer<UpdatesPage> (this), row] (int chosen)
    {
        if (safe == nullptr || row >= (int) safe->rows.size())
            return;
        auto& r = safe->rows[(size_t) row];
        if (chosen == 1)
            safe->select (row);
        else if (chosen == 2)
            r.app.bundle.revealToUser();
        else if (chosen == 3)
        {
            const auto page = r.answer.has_value() && ! r.answer->since.empty() && r.answer->since.front().page.isNotEmpty()
                                  ? r.answer->since.front().page
                                  : "https://github.com/" + r.app.source.repository + "/releases/latest";
            juce::URL (page).launchInDefaultBrowser();
        }
        else if (chosen == 4)
            safe->downloadOnly (row);
        else if (chosen == 5)
        {
            pr7s::PendingUpdates (safe->studio.getSettings()).remove (r.app.bundle);
            r.state = RowState::ready;
            r.note.clear();
            safe->refreshKeys();
        }
    });
}

void UpdatesPage::timerCallback()
{
    const auto p = progress != nullptr ? juce::roundToInt (progress->load() * 100.0) : -1;
    if (p == shownProgress)
        return;
    shownProgress = p;
    if (const auto row = rowOfKey (downloadingKey); row >= 0 && row < (int) views.size())
        views[(size_t) row]->repaint (views[(size_t) row]->pillArea);
}

//==============================================================================
void UpdatesPage::paint (juce::Graphics& g)
{
    auto head = titleArea;
    g.setFont (title (30.0f));
    g.setColour (ParagonColours::text);
    g.drawText ("UPDATES", head.removeFromTop (34), juce::Justification::centredLeft, false);
    g.setColour (ParagonColours::textDim);
    g.setFont (text (14.0f));
    g.drawText ("THE STUDIO AND EVERY PARAGON PLUG-IN ON THIS COMPUTER, EACH UPDATED IN THE FOLDER IT'S IN", head, juce::Justification::topLeft, true);

    g.setColour (ParagonColours::text);
    g.setFont (title (20.0f));
    g.drawText (notesTitle, notesTitleArea, juce::Justification::centredLeft, true);

    const auto foot = getFootText();
    g.setFont (title (22.0f));
    if (checked && getUpdateCount() > 0)
        ParagonColours::setTextFill (g, ParagonColours::accent, foot, footArea.toFloat(), juce::Justification::centredLeft);
    else
        g.setColour (ParagonColours::text);
    g.drawText (foot, footArea, juce::Justification::centredLeft, true);
    if (status.isNotEmpty())
    {
        g.setColour (ParagonColours::text);
        g.setFont (text (14.0f));
        g.drawFittedText (status, statusArea, juce::Justification::centredLeft, 2);
    }
}

void UpdatesPage::resized()
{
    auto area = getLocalBounds();
    titleArea = area.removeFromTop (58);
    area.removeFromTop (6);
    statusArea = area.removeFromBottom (34);
    auto foot = area.removeFromBottom (44);
    area.removeFromBottom (10);
    checkKey.setBounds (foot.removeFromRight (150).withSizeKeepingCentre (150, 36));
    foot.removeFromRight (10);
    updateAllKey.setBounds (foot.removeFromRight (150).withSizeKeepingCentre (150, 36));
    foot.removeFromRight (10);
    if (restartKey.isVisible())
    {
        restartKey.setBounds (foot.removeFromRight (230).withSizeKeepingCentre (230, 36));
        foot.removeFromRight (10);
    }
    footArea = foot;
    auto right = area.removeFromRight (juce::jlimit (240, 360, area.getWidth() * 3 / 10));
    area.removeFromRight (16);
    notesTitleArea = right.removeFromTop (28);
    right.removeFromTop (4);
    notes.setBounds (right);
    viewport.setBounds (area);
    list->setSize (area.getWidth() - (rows.size() * rowHeight > (size_t) area.getHeight() ? viewport.getScrollBarThickness() : 0),
                   (int) rows.size() * rowHeight);
    list->resized();
}
