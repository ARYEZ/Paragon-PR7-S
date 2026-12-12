#include <catch2/catch_test_macros.hpp>

#include <cstring>

#include "engine/MediaBay.h"
#include "engine/Studio.h"
#include "ui/Finish.h"
#include "ui/MainView.h"
#include "ui/MediaBayPage.h"
#include "ui/MediaRack.h"
#include "ui/TrackActions.h"

using namespace pr7s;

namespace
{
    // A folder of media to scan: audio (stereo, tempo and key in its name; a mono one in a
    // subfolder), a MIDI file, a track preset, a song and a file that isn't media.
    struct MediaFolder
    {
        // Letters only: the search reads folder names, and a random hex name once held "808". (0.311.0) Only q x z j
        // v w: no word a test searches for can be made of them (a random "big" once matched every file).
        juce::File root = lettersOnlyFolder();

        static juce::File lettersOnlyFolder()
        {
            juce::Random random;
            for (;;)
            {
                juce::String name ("pr7s-mediabay-");
                for (int i = 0; i < 10; ++i)
                    name << (juce::juce_wchar) juce::String ("qxzjvw")[random.nextInt (6)];
                auto f = juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile (name);
                if (! f.exists())
                    return f;
            }
        }

        MediaFolder()
        {
            root.createDirectory();
            writeWav (root.getChildFile ("Drums_120bpm_Am.wav"), 44100.0, 2, 22050);
            writeWav (root.getChildFile ("Kicks").getChildFile ("Kick 808.wav"), 48000.0, 1, 4800);
            writeMidi (root.getChildFile ("Bass Line 95bpm.mid"));
            root.getChildFile ("Lead Guitar.pr7track").replaceWithText ("<PR7S trackPreset=\"1\"/>");
            root.getChildFile ("My Song.pr7s").replaceWithText ("<PR7S/>");
            root.getChildFile ("notes.txt").replaceWithText ("not media");
        }
        ~MediaFolder() { root.deleteRecursively(); }

        static void writeWav (const juce::File& file, double rate, int channels, int samples)
        {
            file.getParentDirectory().createDirectory();
            juce::AudioBuffer<float> sound (channels, samples);
            for (int c = 0; c < channels; ++c)
                for (int i = 0; i < samples; ++i)
                    sound.setSample (c, i, 0.5f * std::sin ((float) i * 0.05f));
            juce::WavAudioFormat wav;
            auto stream = std::make_unique<juce::FileOutputStream> (file);
            stream->setPosition (0);
            stream->truncate();
            std::unique_ptr<juce::AudioFormatWriter> writer (wav.createWriterFor (stream.get(), rate, (unsigned int) channels, 24, {}, 0));
            REQUIRE (writer != nullptr);
            stream.release();
            writer->writeFromAudioSampleBuffer (sound, 0, samples);
        }

        static void writeMidi (const juce::File& file)
        {
            juce::MidiMessageSequence sequence;
            sequence.addEvent (juce::MidiMessage::tempoMetaEvent (60000000 / 95));
            for (int i = 0; i < 8; ++i)
            {
                sequence.addEvent (juce::MidiMessage::noteOn (1, 36 + i, (juce::uint8) 100), i * 480.0);
                sequence.addEvent (juce::MidiMessage::noteOff (1, 36 + i), i * 480.0 + 240.0);
            }
            sequence.updateMatchedPairs();
            juce::MidiFile midi;
            midi.setTicksPerQuarterNote (480);
            midi.addTrack (sequence);
            juce::FileOutputStream out (file);
            out.setPosition (0);
            out.truncate();
            midi.writeTo (out);
        }
    };

    std::vector<juce::String> names (const MediaDatabase& db, const std::vector<int>& found)
    {
        std::vector<juce::String> out;
        for (const auto i : found)
            out.push_back (db.getItems()[(size_t) i].name);
        return out;
    }

    bool has (const std::vector<juce::String>& list, const juce::String& name)
    {
        return std::find (list.begin(), list.end(), name) != list.end();
    }
}

TEST_CASE ("MediaBay text search: and, or, not, parentheses, phrases (0.21.0)", "[mediabay]")
{
    const juce::String drumloop = "drumloop 01 audio", snareDrum = "snare drum heavy audio", kick808 = "kick 808 audio", hihat = "hi-hat open audio";
    CHECK (TextSearch ("drum").matches (drumloop));
    CHECK (TextSearch ("DRUM").matches (snareDrum));                 // (any case)
    CHECK_FALSE (TextSearch ("drum").matches (kick808));
    CHECK (TextSearch ("snare drum").matches (snareDrum));            // both words
    CHECK (TextSearch ("snare + heavy").matches (snareDrum));
    CHECK (TextSearch ("snare and heavy").matches (snareDrum));
    CHECK_FALSE (TextSearch ("snare kick").matches (snareDrum));
    CHECK (TextSearch ("snare, kick").matches (kick808));             // either
    CHECK (TextSearch ("snare or kick").matches (snareDrum));
    CHECK_FALSE (TextSearch ("-808").matches (kick808));              // not
    CHECK (TextSearch ("not 808").matches (snareDrum));
    CHECK (TextSearch ("(kick or snare) -heavy").matches (kick808));
    CHECK_FALSE (TextSearch ("(kick or snare) -heavy").matches (snareDrum));
    CHECK (TextSearch ("\"snare drum\"").matches (snareDrum));       // a phrase
    CHECK_FALSE (TextSearch ("\"drum snare\"").matches (snareDrum));
    CHECK (TextSearch ("hi-hat").matches (hihat));                    // (a minus inside a word: the word)
    CHECK (TextSearch ("").isEmpty());
    CHECK (TextSearch ("").matches (kick808));
}

TEST_CASE ("MediaBay names: tempo and key read from a file's name (0.21.0)", "[mediabay]")
{
    CHECK (MediaDatabase::bpmFromName ("Drums_120bpm_Am") == 120.0);
    CHECK (MediaDatabase::bpmFromName ("Loop 95 BPM") == 95.0);
    CHECK (MediaDatabase::bpmFromName ("bpm_128 house") == 128.0);
    CHECK (MediaDatabase::bpmFromName ("Kick 808") == 0.0);
    CHECK (MediaDatabase::bpmFromName ("take 7bpm") == 0.0);   // (one digit: not a tempo)
    CHECK (MediaDatabase::keyFromName ("Drums_120bpm_Am") == "Am");
    CHECK (MediaDatabase::keyFromName ("Pad F#m 90") == "F#m");
    CHECK (MediaDatabase::keyFromName ("Bass_Bbmin") == "Bbm");
    CHECK (MediaDatabase::keyFromName ("Chords C maj") == "C");
    CHECK (MediaDatabase::keyFromName ("Bass Line 95bpm") == "");   // ("Bass" isn't B-flat)
    CHECK (MediaDatabase::keyFromName ("kick a 808") == "");        // (a lower-case "a" isn't a key)
    CHECK (MediaDatabase::keyFromName ("Drop A Chug Loop 140bpm") == "");   // (a guitar's tuning, not the key)
    CHECK (MediaDatabase::keyFromName ("Riff Drop C Em") == "Em");
    // 0.225.0: a bare letter earlier in the name gives way to a part that says more.
    CHECK (MediaDatabase::keyFromName ("Ghosthack-A_Kit 01_Chug Guitar_Am 70BPM (Wet)") == "Am");
    CHECK (MediaDatabase::keyFromName ("Ghosthack-A_Kit 01_Crash Cymbals_AM 70BPM") == "Am");
    CHECK (MediaDatabase::keyFromName ("Pack-B_Kit 02_Lead_F# 120") == "F#");
    CHECK (MediaDatabase::keyFromName ("Loop D 90") == "D");
}

TEST_CASE ("MediaBay database: a scanned folder's files, their attributes, filters, ratings, kept (0.21.0)", "[mediabay]")
{
    MediaFolder folder;
    const auto store = folder.root.getSiblingFile (folder.root.getFileName() + "-store.xml");
    {
        MediaDatabase db (store);
        CHECK_FALSE (db.hadStore());
        CHECK (db.addLocation (folder.root));
        CHECK_FALSE (db.addLocation (folder.root));   // (in already)
        db.scanNow();
        REQUIRE (db.getItems().size() == 5);           // (notes.txt isn't media)

        const auto& items = db.getItems();
        const auto itemNamed = [&] (const juce::String& name) -> const MediaItem&
        {
            for (const auto& item : items)
                if (item.name == name)
                    return item;
            FAIL ("no " << name);
            return items.front();
        };
        const auto& drums = itemNamed ("Drums_120bpm_Am");
        CHECK (drums.type == MediaType::audio);
        CHECK (std::abs (drums.seconds - 0.5) < 0.001);
        CHECK (drums.sampleRate == 44100.0);
        CHECK (drums.channels == 2);
        CHECK (drums.bpm == 120.0);
        CHECK (drums.key == "Am");
        const auto& kick = itemNamed ("Kick 808");
        CHECK (kick.channels == 1);
        CHECK (std::abs (kick.seconds - 0.1) < 0.001);
        const auto& bass = itemNamed ("Bass Line 95bpm");
        CHECK (bass.type == MediaType::midi);
        CHECK (bass.notes == 8);
        CHECK (std::abs (bass.beats - 7.5) < 0.01);
        CHECK (std::abs (bass.bpm - 95.0) < 0.5);
        CHECK (itemNamed ("Lead Guitar").type == MediaType::trackPreset);
        CHECK (itemNamed ("My Song").type == MediaType::song);

        // Filters: types, text (name, folder, type, tempo, key), folder and its subfolders.
        MediaQuery q;
        q.types = { MediaType::audio };
        CHECK (db.find (q).size() == 2);
        q.types = { MediaType::midi, MediaType::trackPreset };
        CHECK (db.find (q).size() == 2);
        q = {};
        q.text = "kick";
        CHECK (names (db, db.find (q)) == std::vector<juce::String> { "Kick 808" });
        q.text = "kicks";                                          // (its folder's name)
        CHECK (db.find (q).size() == 1);
        q.text = "120 bpm";
        CHECK (names (db, db.find (q)) == std::vector<juce::String> { "Drums_120bpm_Am" });
        q.text = "midi, preset";
        CHECK (db.find (q).size() == 2);
        q.text = "audio -808";
        CHECK (names (db, db.find (q)) == std::vector<juce::String> { "Drums_120bpm_Am" });
        q = {};
        q.folder = folder.root;
        q.subfolders = false;
        CHECK (db.find (q).size() == 4);                          // (not Kicks/Kick 808)
        q.subfolders = true;
        CHECK (db.find (q).size() == 5);

        // Ratings: filter, kept by path.
        db.setRating (drums.file, 4);
        db.setRating (kick.file, 2);
        q = {};
        q.minimumRating = 3;
        CHECK (names (db, db.find (q)) == std::vector<juce::String> { "Drums_120bpm_Am" });
        db.setRating (kick.file, 9);
        CHECK (db.getRating (kick.file) == 5);                    // (at most five)

        // Sorting and shuffling.
        auto all = db.find ({});
        db.sort (all, MediaColumn::length, false);
        CHECK (db.getItems()[(size_t) all.front()].name == "Bass Line 95bpm");   // 7.5 beats at 95 bpm: the longest
        db.sort (all, MediaColumn::rating, false);
        CHECK (db.getItems()[(size_t) all.front()].name == "Kick 808");
        auto a = db.find ({}), b = db.find ({});
        MediaDatabase::shuffle (a, 7);
        MediaDatabase::shuffle (b, 7);
        CHECK (a == b);                                            // (repeatable by seed)
    }

    // Kept: a new database reads the locations, the files and the ratings back.
    {
        MediaDatabase db (store);
        CHECK (db.hadStore());
        CHECK (db.getLocations().size() == 1);
        REQUIRE (db.getItems().size() == 5);
        CHECK (db.getRating (folder.root.getChildFile ("Drums_120bpm_Am.wav")) == 4);

        // A file changed and one removed: the next scan sees both.
        MediaFolder::writeWav (folder.root.getChildFile ("Drums_120bpm_Am.wav"), 44100.0, 2, 44100);
        folder.root.getChildFile ("My Song.pr7s").deleteFile();
        juce::Thread::sleep (20);
        db.rescan();   // (in the background)
        for (int i = 0; i < 500 && ! db.takeScanResults(); ++i)
            juce::Thread::sleep (10);
        REQUIRE (db.getItems().size() == 4);
        for (const auto& item : db.getItems())
            if (item.name == "Drums_120bpm_Am")
            {
                CHECK (std::abs (item.seconds - 1.0) < 0.001);    // (read again: it changed)
                CHECK (item.rating == 4);                          // (its rating kept)
            }

        // A location removed: its files leave the results.
        db.removeLocation (folder.root);
        CHECK (db.getItems().empty());
        CHECK (db.getRating (folder.root.getChildFile ("Drums_120bpm_Am.wav")) == 4);   // (still known)
    }
    store.deleteFile();
}

TEST_CASE ("MediaBay scan waits while the song plays (the manual's MediaBay doesn't scan then) (0.21.0)", "[mediabay]")
{
    MediaFolder folder;
    MediaDatabase db;
    db.addLocation (folder.root);
    std::atomic<bool> playing { true };
    db.shouldPause = [&] { return playing.load(); };
    db.rescan();
    juce::Thread::sleep (300);
    CHECK_FALSE (db.takeScanResults());   // (still waiting)
    CHECK (db.isScanning());
    playing = false;
    auto done = false;
    for (int i = 0; i < 500 && ! done; ++i)
    {
        done = db.takeScanResults();
        juce::Thread::sleep (10);
    }
    CHECK (done);
    CHECK (db.getItems().size() == 5);
}

TEST_CASE ("MediaBay preview: audio over the output, at its level, looping or not; MIDI through the live track (0.21.0)", "[mediabay][studio]")
{
    MediaFolder folder;
    Studio studio (false);
    const auto file = folder.root.getChildFile ("Drums_120bpm_Am.wav");
    REQUIRE (studio.previewMedia (file, false));
    CHECK (studio.isMediaPreviewing());
    REQUIRE (studio.getMediaPreviewSound() != nullptr);
    const auto rate = studio.getEngine().getSampleRate();
    CHECK (std::abs (studio.getMediaPreviewSound()->sound.getNumSamples() - (int) (0.5 * rate)) < 4);   // (at the engine's rate)

    // Heard while stopped, at the preview level; to its end, then silent.
    studio.setMediaPreviewLevel (0.5f);
    juce::AudioBuffer<float> out (2, 512);
    studio.getEngine().render (out, 512);
    CHECK (out.getMagnitude (0, 0, 512) > 0.1f);
    CHECK (out.getMagnitude (0, 0, 512) < 0.26f);   // (0.5 at 0.5)
    CHECK (studio.getMediaPreviewProgress() > 0.0);
    juce::AudioBuffer<float> rest (2, (int) rate);
    studio.getEngine().render (rest, (int) rate);
    CHECK_FALSE (studio.isMediaPreviewing());
    studio.getEngine().render (out, 512);
    CHECK (out.getMagnitude (0, 0, 512) == 0.0f);

    // Looping: round and round.
    REQUIRE (studio.previewMedia (file, true));
    studio.getEngine().render (rest, (int) rate);
    CHECK (studio.isMediaPreviewing());
    studio.stopMediaPreview();
    CHECK_FALSE (studio.isMediaPreviewing());

    // MIDI: through the live track (the IDEAS previews' way).
    REQUIRE (studio.previewMedia (folder.root.getChildFile ("Bass Line 95bpm.mid"), false));
    CHECK (studio.isMediaPreviewing());
    studio.stopMediaPreview();
    CHECK_FALSE (studio.isMediaPreviewing());
    // Not for presets and songs.
    CHECK_FALSE (studio.previewMedia (folder.root.getChildFile ("Lead Guitar.pr7track"), false));
}

TEST_CASE ("The MediaBay window: F5, filters, ratings, the previewer, double-click and drag into the song (0.21.0)", "[mediabay][ui]")
{
    Finish::set (Finish::Type::pearlWhite, false);
    MediaFolder folder;
    Studio studio (false);
    MainView view (studio);
    view.setSize (1500, 900);
    studio.getMediaBay().addLocation (folder.root);
    studio.getMediaBay().scanNow();

    // F5 opens it, F5 again closes it.
    CHECK (view.keyPressed (juce::KeyPress (juce::KeyPress::F5Key)));
    REQUIRE (view.getMediaBayWindow() != nullptr);
    auto& page = view.getMediaBayWindow()->getPage();
    page.setAutoPlay (false);
    page.resetFilters();
    CHECK (page.getNumResults() == 5);
    CHECK (page.getStatusText().startsWith ("5 FILES"));

    // The type keys, the search, the rating filter, a location without its subfolders.
    page.setTypeShown (MediaType::audio, true);
    CHECK (page.getNumResults() == 2);
    page.setSearch ("808");
    CHECK (page.getNumResults() == 1);
    CHECK (page.getStatusText().startsWith ("1 FILE OF 5"));
    page.resetFilters();
    CHECK (page.getNumResults() == 5);
    page.sortBy (MediaColumn::name, true);
    CHECK (page.getResult (0)->name == "Bass Line 95bpm");
    page.setRating (0, 3);
    CHECK (studio.getMediaBay().getRating (page.getResult (0)->file) == 3);
    page.setMinimumRating (3);
    CHECK (page.getNumResults() == 1);
    page.setMinimumRating (0);
    page.selectLocation (0);
    page.setSubfolders (false);
    CHECK (page.getNumResults() == 4);
    page.setSubfolders (true);
    page.selectLocation (-1);

    // The previewer: the selected file played; auto play plays on selection.
    page.selectRow (1);   // (Drums_120bpm_Am, sorted by name)
    REQUIRE (page.getResult (1)->name == "Drums_120bpm_Am");
    CHECK (page.play());
    CHECK (studio.isMediaPreviewing());
    page.stop();
    CHECK_FALSE (studio.isMediaPreviewing());
    page.setAutoPlay (true);
    page.selectRow (2);   // (Kick 808)
    CHECK (studio.isMediaPreviewing());
    page.stop();
    page.setAutoPlay (false);

    // Double-click (USE IT): audio on a new audio track at the playhead; MIDI on a new
    // instrument track; a track preset as a new track.
    const auto tracksBefore = studio.getProject().tracks.size();
    studio.setPosition (4.0);
    page.use (1);
    REQUIRE (studio.getProject().tracks.size() == tracksBefore + 1);
    const auto& audioTrack = studio.getProject().tracks.back();
    CHECK (audioTrack.isAudio());
    REQUIRE (audioTrack.parts.size() == 1);
    CHECK (audioTrack.parts[0].start == 4.0);
    page.use (0);   // (Bass Line 95bpm.mid)
    REQUIRE (studio.getProject().tracks.size() == tracksBefore + 2);
    CHECK (! studio.getProject().tracks.back().isAudio());
    CHECK (studio.getProject().tracks.back().parts.size() == 1);

    // Dragged: the description carries the paths; dropped on the first (instrument) track there.
    const auto description = MediaBayPage::dragDescriptionFor ({ folder.root.getChildFile ("Bass Line 95bpm.mid").getFullPathName() });
    CHECK (MediaBayPage::filesFromDragDescription (description).size() == 1);
    CHECK (MediaBayPage::filesFromDragDescription ("chordpad:3").isEmpty());
    const auto synth = studio.getProject().tracks[0].id;
    auto& arrange = view.getArrangeView();
    const auto at = view.getLocalPoint (&arrange, juce::Point<float> (view.getTimeline().xForBeat (8.0), arrange.trackTop (synth) + 10.0f).toInt());
    const auto partsBefore = studio.getProject().findTrack (synth)->parts.size();
    // (Its 95 bpm differs from the song's: asked, as a dragged-in file is; "keep the song's".)
    auto asked = 0;
    view.askMidiTempo = [&] (const juce::File&, double, std::function<void (int)> answer) { ++asked; answer (2); };   // (2: keep the song's tempo; 0 would cancel)
    view.mediaDropped (MediaBayPage::filesFromDragDescription (description), at.x, at.y);
    CHECK (studio.getProject().findTrack (synth)->parts.size() == partsBefore + 1);
    CHECK (asked == 1);
    CHECK (studio.getProject().tracks.size() == tracksBefore + 2);   // (on that track: no new one)

    // (0.332.0) Its close button hides it, kept with its search; F5 brings the same window back.
    page.setSearch ("groove");
    auto* window = view.getMediaBayWindow();
    window->closeButtonPressed();
    CHECK_FALSE (view.isMediaBayShown());
    CHECK (view.getMediaBayWindow() == window);
    CHECK (view.keyPressed (juce::KeyPress (juce::KeyPress::F5Key)));
    CHECK (view.isMediaBayShown());
    CHECK (view.getMediaBayWindow() == window);
    CHECK (view.getMediaBayWindow()->getPage().getSearchText() == "groove");
}

TEST_CASE ("MediaBay tags: set on several files, linked subs, characters, tempo and key over the name's, kept by path (0.21.1)", "[mediabay]")
{
    using A = MediaAttribute;
    MediaFolder folder;
    const auto store = juce::File::createTempFile ("pr7s-mediabay-tags.xml");
    const auto drums = folder.root.getChildFile ("Drums_120bpm_Am.wav");
    const auto kick = folder.root.getChildFile ("Kicks").getChildFile ("Kick 808.wav");
    const auto bass = folder.root.getChildFile ("Bass Line 95bpm.mid");
    {
        MediaDatabase database (store);
        database.addLocation (folder.root);
        database.scanNow();
        const auto item = [&] (const juce::File& f) -> const MediaItem&
        {
            for (const auto& i : database.getItems())
                if (i.file == f)
                    return i;
            FAIL ("not found");
            return database.getItems().front();
        };

        // Two files at once (the manual's Editing Attributes of Multiple Files).
        database.setAttribute ({ drums, kick }, { A::category, {} }, "Drums");
        database.setAttribute ({ kick }, { A::subCategory, {} }, "Kick");
        CHECK (item (drums).tags.category == "Drums");
        CHECK (item (kick).tags.subCategory == "Kick");
        // A new category drops a sub category that isn't one of its own.
        database.setAttribute ({ kick }, { A::category, {} }, "Bass");
        CHECK (item (kick).tags.subCategory.isEmpty());
        database.setAttribute ({ kick }, { A::category, {} }, "Drums");
        database.setAttribute ({ kick }, { A::subCategory, {} }, "Kick");
        // Removing a category takes its sub with it.
        database.removeAttribute ({ drums }, { A::category, {} });
        CHECK (item (drums).tags.isEmpty());

        // Character: one side of a pair; the other side goes; in the pairs' order.
        database.setCharacter ({ drums }, 2, 1);                              // Bright
        database.setAttribute ({ drums }, { A::character, {} }, "Distorted");
        CHECK (item (drums).tags.character.joinIntoString (",") == "Distorted,Bright");
        database.setCharacter ({ drums }, 2, -1);                             // Dark instead
        CHECK (item (drums).tags.character.joinIntoString (",") == "Distorted,Dark");
        database.setCharacter ({ drums }, 0, 0);                              // neither Clean nor Distorted
        CHECK (item (drums).tags.character.joinIntoString (",") == "Dark");

        // Your tempo and key win over the name's; removed, the name's is back.
        CHECK (item (drums).tempo() == 120.0);
        database.setAttribute ({ drums }, { A::tempo, {} }, "140");
        database.setAttribute ({ drums }, { A::key, {} }, "F#m");
        CHECK (item (drums).tempo() == 140.0);
        CHECK (item (drums).keyName() == "F#m");
        CHECK (MediaDatabase::attributeValues (item (drums), { A::tempo, {} }) == juce::StringArray ("140"));
        database.setAttribute ({ drums }, { A::tempo, {} }, "5");             // (not a tempo: left)
        CHECK (item (drums).tempo() == 140.0);
        database.removeAttribute ({ drums }, { A::key, {} });
        CHECK (item (drums).keyName() == "Am");

        // Rating and comment through the same calls; the search finds tags too.
        database.setAttribute ({ drums, bass }, { A::rating, {} }, "4");
        CHECK (item (bass).rating == 4);
        database.setAttribute ({ bass }, { A::comment, {} }, "verse groove");
        database.setAttribute ({ bass }, { A::style, {} }, "Metal");
        database.setAttribute ({ bass }, { A::subStyle, {} }, "Djent");
        MediaQuery query;
        query.text = "djent groove";
        CHECK (database.find (query).size() == 1);
        query.text = "kick";
        CHECK (database.find (query).size() == 1);   // (the name "Kick 808" and its sub category: one file)

        // Your own values (the manual's Adding User Attribute Values).
        CHECK (database.addCategory ("Guitar", "Seven String"));
        CHECK_FALSE (database.addCategory ("guitar", "Seven String"));   // (already there)
        CHECK (database.addStyle ("Gothic", ""));
        CHECK (database.subsOf ({ A::category, {} }, "Guitar").contains ("Seven String"));
        CHECK (database.subsOf ({ A::category, {} }, "Guitar").contains ("Riff"));

        // User attributes (the manual's Defining User Attributes).
        CHECK (database.addUserAttribute ({ "Session", UserAttributeType::text, 0 }));
        CHECK (database.addUserAttribute ({ "Strings", UserAttributeType::number, 0 }));
        CHECK (database.addUserAttribute ({ "Used", UserAttributeType::yesNo, 0 }));
        CHECK_FALSE (database.addUserAttribute ({ "session", UserAttributeType::text, 0 }));
        CHECK_FALSE (database.addUserAttribute ({ "Category", UserAttributeType::text, 0 }));
        database.setAttribute ({ kick }, { A::user, "Strings" }, "7.4");
        database.setAttribute ({ kick }, { A::user, "Used" }, "yes");
        database.setAttribute ({ kick }, { A::user, "Session" }, "Album demos");
        CHECK (item (kick).tags.user.at ("Strings") == "7");
        CHECK (item (kick).tags.user.at ("Used") == "1");
    }

    // Kept: reopened from the store (and kept for a file the scan no longer sees).
    {
        MediaDatabase database (store);
        const auto tags = database.getTags (kick);
        CHECK (tags.category == "Drums");
        CHECK (tags.subCategory == "Kick");
        CHECK (tags.user.at ("Session") == "Album demos");
        CHECK (database.getTags (drums).bpm == 140.0);
        CHECK (database.getTags (drums).character.joinIntoString (",") == "Dark");
        CHECK (database.getTags (bass).subStyle == "Djent");
        CHECK (database.getUserAttributes().size() == 3);
        CHECK (database.findUserAttribute ("used")->type == UserAttributeType::yesNo);
        CHECK (database.subsOf ({ A::category, {} }, "Guitar").contains ("Seven String"));
        bool gothic = false;
        for (const auto& style : database.getStyles())
            gothic = gothic || style.name == "Gothic";
        CHECK (gothic);
        // A user attribute deleted: its values go from every file.
        database.removeUserAttribute ("Session");
        CHECK (database.getTags (kick).user.count ("Session") == 0);
        CHECK (database.getTags (kick).user.count ("Strings") == 1);
    }
    store.deleteFile();
}

TEST_CASE ("MediaBay attribute filter: values with counts, either within a column, Character all, linked subs (0.21.1)", "[mediabay]")
{
    using A = MediaAttribute;
    MediaFolder folder;
    MediaDatabase database;
    database.addLocation (folder.root);
    database.scanNow();
    const auto drums = folder.root.getChildFile ("Drums_120bpm_Am.wav");
    const auto kick = folder.root.getChildFile ("Kicks").getChildFile ("Kick 808.wav");
    const auto bass = folder.root.getChildFile ("Bass Line 95bpm.mid");
    database.setAttribute ({ drums, kick }, { A::category, {} }, "Drums");
    database.setAttribute ({ drums }, { A::subCategory, {} }, "Kit");
    database.setAttribute ({ kick }, { A::subCategory, {} }, "Kick");
    database.setAttribute ({ bass }, { A::category, {} }, "Bass");
    database.setAttribute ({ bass }, { A::subCategory, {} }, "Synth");
    database.setCharacter ({ drums, kick }, 0, 1);    // Distorted
    database.setCharacter ({ drums }, 2, -1);          // Dark

    MediaQuery query;
    query.attributes = { { { A::category, {} }, {} }, { { A::subCategory, {} }, {} }, { { A::character, {} }, {} } };
    using Counts = std::vector<std::pair<juce::String, int>>;
    CHECK (database.valueCounts (query, { A::category, {} }) == Counts { { "Bass", 1 }, { "Drums", 2 } });
    CHECK (database.valueCounts (query, { A::subCategory, {} }) == Counts { { "Kick", 1 }, { "Kit", 1 }, { "Synth", 1 } });

    // A category chosen: only its files, and the sub category column shows only its subs
    // (the manual: "some attributes are linked"); its own column still shows every category.
    query.attributes[0].values = { "Drums" };
    CHECK (database.find (query).size() == 2);
    CHECK (database.valueCounts (query, { A::subCategory, {} }) == Counts { { "Kick", 1 }, { "Kit", 1 } });
    CHECK (database.valueCounts (query, { A::category, {} }).size() == 2);
    // Either of two values (Ctrl-click in the manual).
    query.attributes[0].values = { "Drums", "Bass" };
    CHECK (database.find (query).size() == 3);
    // Character values always all (the manual's AND).
    query.attributes[0].values = {};
    query.attributes[2].values = { "Distorted" };
    CHECK (database.find (query).size() == 2);
    query.attributes[2].values = { "Distorted", "Dark" };
    CHECK (database.find (query).size() == 1);
    // Tempo and key: the name's or yours.
    query.attributes[2].values = {};
    CHECK (database.valueCounts (query, { A::tempo, {} }) == Counts { { "95", 1 }, { "120", 1 } });
    CHECK (database.valueCounts (query, { A::key, {} }) == Counts { { "Am", 1 } });
    // Sorting by category, then sub category.
    auto all = database.find (MediaQuery {});
    database.sort (all, MediaColumn::category, true);
    CHECK (database.getItems()[(size_t) all[all.size() - 1]].file == drums);   // (Drums / Kit after Drums / Kick)
    CHECK (database.getItems()[(size_t) all[all.size() - 2]].file == kick);
}

TEST_CASE ("The MediaBay window's attribute inspector and filter: several files at once, the filter's clicks (0.21.1)", "[mediabay][ui]")
{
    using A = MediaAttribute;
    Finish::set (Finish::Type::pearlWhite, false);
    MediaFolder folder;
    Studio studio (false);
    studio.getMediaBay().addLocation (folder.root);
    studio.getMediaBay().scanNow();
    MediaBayPage page (studio);
    page.setAutoPlay (false);
    page.resetFilters();
    page.sortBy (MediaColumn::name, true);
    REQUIRE (page.getNumResults() == 5);
    REQUIRE (page.getResult (1)->name == "Drums_120bpm_Am");
    REQUIRE (page.getResult (2)->name == "Kick 808");
    CHECK (page.isInspectorShown());
    CHECK (page.areFiltersShown());

    // Two files selected: the inspector sets both; their differing values read (MIXED).
    page.selectRows ({ 1, 2 });
    CHECK (page.getSelectedFiles().size() == 2);
    page.setAttribute ({ A::category, {} }, "Drums");
    CHECK (page.getAttributeText ({ A::category, {} }) == "Drums");
    CHECK (page.getAttributeText ({ A::tempo, {} }) == "(MIXED)");   // (120 from a name, none)
    page.setCharacter (0, 1);
    CHECK (page.getAttributeText ({ A::character, {} }) == "Distorted");
    // The selection survives an edit (and AUTO PLAY doesn't start again: it's off here anyway).
    CHECK (page.getSelectedFiles().size() == 2);

    page.selectRows ({ 2 });
    page.setAttribute ({ A::subCategory, {} }, "Kick");
    page.addListValue (true, "metal", "Djent");   // (the list's spelling: Metal)
    CHECK (page.getAttributeText ({ A::style, {} }) == "Metal");
    CHECK (page.getAttributeText ({ A::subStyle, {} }) == "Djent");
    page.removeAttribute ({ A::subStyle, {} });
    CHECK (page.getAttributeText ({ A::subStyle, {} }).isEmpty());

    // DYNAMIC: only the attributes it has; DEFINED: all of them.
    page.setInspectorDynamic (true);
    auto rows = page.getInspectorRows();
    CHECK (rows.contains ("CATEGORY"));
    CHECK (rows.contains ("SUB CATEGORY"));
    CHECK_FALSE (rows.contains ("COMMENT"));
    page.setInspectorDynamic (false);
    CHECK (page.getInspectorRows().contains ("COMMENT"));
    CHECK (page.addUserAttribute ({ "Session", UserAttributeType::text, 0 }));
    CHECK (page.getInspectorRows().contains ("SESSION"));

    // The filter: CATEGORY, SUB CATEGORY, STYLE, CHARACTER at first; a click chooses one value,
    // a second click none; Ctrl-click another.
    CHECK (page.getFilterColumn (0) == AttributeId { A::category, {} });
    CHECK (page.getFilterColumn (3) == AttributeId { A::character, {} });
    using Counts = std::vector<std::pair<juce::String, int>>;
    // (0.225.0: "Bass Line 95bpm.mid" has BASS guessed from its name.)
    CHECK (page.getFilterValues (0) == Counts { { "Bass", 1 }, { "Drums", 2 } });
    page.clickFilterValue (0, "Drums", false);
    CHECK (page.getNumResults() == 2);
    page.clickFilterValue (1, "Kick", false);
    CHECK (page.getNumResults() == 1);
    page.clickFilterValue (1, "Kick", false);
    CHECK (page.getNumResults() == 2);
    page.clickFilterValue (0, "Drums", false);
    CHECK (page.getNumResults() == 5);
    // A column on another attribute (a user attribute too).
    page.setFilterColumn (2, { A::user, "Session" });
    page.selectRows ({ 0 });
    page.setAttribute ({ A::user, "Session" }, "Demos");
    CHECK (page.getFilterValues (2) == Counts { { "Demos", 1 } });
    page.clickFilterValue (2, "Demos", false);
    CHECK (page.getNumResults() == 1);
    // Deleting the attribute puts the column back on CATEGORY, its filter gone.
    page.deleteUserAttribute ("Session");
    CHECK (page.getFilterColumn (2) == AttributeId { A::category, {} });
    CHECK (page.getNumResults() == 5);
    // RESET clears the filter's choices.
    page.clickFilterValue (3, "Distorted", false);
    CHECK (page.getNumResults() == 2);
    page.resetFilters();
    CHECK (page.getNumResults() == 5);

    // FILTERS and INSPECTOR hide them (the results get the room).
    page.setSize (1600, 900);
    const auto before = page.getWidth();
    page.setInspectorShown (false);
    page.setFiltersShown (false);
    CHECK_FALSE (page.isInspectorShown());
    CHECK (page.getWidth() == before);
}

TEST_CASE ("The Media rack: home tiles, pages, search, types, filter, favorites, the file browser (0.22.0)", "[mediabay][ui]")
{
    using A = MediaAttribute;
    using Page = MediaRack::Page;
    Finish::set (Finish::Type::pearlWhite, false);
    MediaFolder folder;
    Studio studio (false);
    studio.getMediaBay().addLocation (folder.root);
    studio.getMediaBay().scanNow();
    MediaRack rack (studio);
    rack.setSize (360, 900);
    rack.setAutoPlay (false);

    // HOME: the manual's tiles (ours: no User Presets, one preset folder).
    CHECK (rack.getPage() == Page::home);
    CHECK (rack.getTileNames() == juce::StringArray { "VST INSTRUMENTS", "VST EFFECTS", "LOOPS & SAMPLES", "PRESETS", "FAVORITES", "FILE BROWSER" });
    CHECK (rack.getAddress() == "HOME");

    // VST INSTRUMENTS: the studio's synth first; a double-click makes an instrument track with it.
    rack.clickTile (0);
    CHECK (rack.getPage() == Page::instruments);
    CHECK (rack.getAddress() == "HOME  /  VST INSTRUMENTS");
    const auto synth = rack.findRow ("Paragon Synth");
    REQUIRE (synth >= 0);
    CHECK (rack.getRow (synth)->studioSynth);
    CHECK (rack.getDragDescription (synth) == "mediarack:instrument:studio");
    CHECK (MediaRack::instrumentFor (studio, "mediarack:instrument:studio").has_value());
    const auto tracks = studio.getProject().tracks.size();
    rack.use (synth);
    CHECK (studio.getProject().tracks.size() == tracks + 1);
    CHECK (studio.getProject().tracks.back().kind == Track::Kind::instrument);
    rack.setSearch ("nothing like it");
    CHECK (rack.findRow ("Paragon Synth") < 0);
    rack.setSearch ({});

    // BACK and HOME.
    rack.back();
    CHECK (rack.getPage() == Page::home);
    rack.openPage (Page::loops);

    // LOOPS & SAMPLES: the audio and MIDI files; the type keys narrow them; search; shuffle.
    CHECK (rack.getNumRows() == 3);
    CHECK (rack.getDragDescription (0).startsWith ("mediabay:"));
    rack.setTypeShown (MediaType::audio, true);
    CHECK (rack.getNumRows() == 2);
    rack.setTypeShown (MediaType::audio, false);
    rack.setSearch ("808");
    CHECK (rack.getNumRows() == 1);
    rack.setSearch ({});
    rack.shuffle (7);
    CHECK (rack.getNumRows() == 3);
    // The attribute filter (two columns: CATEGORY, STYLE at first); CLEAR lights while one's set.
    studio.getMediaBay().setAttribute ({ folder.root.getChildFile ("Drums_120bpm_Am.wav") }, { A::category, {} }, "Drums");
    rack.refresh();
    rack.setFiltersShown (true);
    CHECK (rack.getFilterColumn (0) == AttributeId { A::category, {} });
    using Counts = std::vector<std::pair<juce::String, int>>;
    // (0.225.0: "Kick 808" is DRUMS and "Bass Line" BASS, guessed from their names.)
    CHECK (rack.getFilterValues (0) == Counts { { "Bass", 1 }, { "Drums", 2 } });
    rack.clickFilterValue (0, "Drums", false);
    CHECK (rack.isAttributeFilterSet());
    CHECK (rack.getNumRows() == 2);
    rack.resetAttributeFilter();
    CHECK (rack.getNumRows() == 3);

    // PRESETS: the track presets; ALL: every file.
    rack.openPage (Page::presets);
    CHECK (rack.getNumRows() == 1);
    rack.openPage (Page::results);
    CHECK (rack.getNumRows() == 5);
    // A search on HOME looks through every file.
    rack.home();
    rack.setSearch ("bass");
    CHECK (rack.getPage() == Page::results);
    CHECK (rack.getNumRows() == 1);
    rack.setSearch ({});

    // FAVORITES: a folder (already in a location: not added again), its files as results.
    rack.openPage (Page::favorites);
    CHECK (rack.getTileNames().isEmpty());
    CHECK (rack.addFavorite (folder.root.getChildFile ("Kicks")));
    CHECK_FALSE (rack.addFavorite (folder.root.getChildFile ("Kicks")));
    CHECK (studio.getMediaBay().getLocations().size() == 1);
    CHECK (rack.getTileNames() == juce::StringArray { "KICKS" });
    rack.clickTile (0);
    CHECK (rack.getPage() == Page::favorites);
    CHECK (rack.getAddress().endsWith ("KICKS"));
    CHECK (rack.getNumRows() == 1);
    CHECK (rack.getRow (0)->text == "Kick 808");

    // FILE BROWSER: its roots (the favorites first), then a folder's folders and media files.
    rack.openFolder ({});
    CHECK (rack.getPage() == Page::fileBrowser);
    CHECK (rack.findRow ("FAVORITES") == 0);
    CHECK (rack.findRow ("Kicks") == 1);
    rack.openFolder (folder.root);
    REQUIRE (rack.getRow (0)->kind == MediaRack::Row::Kind::up);
    CHECK (rack.findRow ("Kicks") == 1);
    CHECK (rack.findRow ("Drums_120bpm_Am") > 1);
    CHECK (rack.findRow ("Lead Guitar") > 1);
    CHECK (rack.findRow ("notes") < 0);   // (not media)
    rack.use (rack.findRow ("Kicks"));
    CHECK (rack.getFolder() == folder.root.getChildFile ("Kicks"));
    CHECK (rack.findRow ("Kick 808") >= 0);
    rack.use (0);   // (up)
    CHECK (rack.getFolder() == folder.root);
    rack.back();
    CHECK (rack.getFolder() == folder.root.getChildFile ("Kicks"));
    rack.openPage (Page::favorites);
    rack.removeFavorite (0);
    CHECK (rack.getFavorites().isEmpty());
}

TEST_CASE ("The Media rack in the right zone: Ctrl+Alt+R, drops of instruments and track presets (0.22.0)", "[mediabay][ui]")
{
    Finish::set (Finish::Type::pearlWhite, false);
    MediaFolder folder;
    Studio studio (false);
    MainView view (studio);
    view.setSize (1600, 900);
    studio.getMediaBay().addLocation (folder.root);
    studio.getMediaBay().scanNow();

    CHECK_FALSE (view.isRightZoneShown());
    CHECK (view.keyPressed (juce::KeyPress ('r', juce::ModifierKeys::commandModifier | juce::ModifierKeys::altModifier, 0)));
    CHECK (view.isRightZoneShown());
    REQUIRE (view.getMediaRack() != nullptr);
    CHECK (view.getMediaRack()->isVisible());
    CHECK (view.getMediaRack()->getWidth() == MediaRack::defaultWidth);
    CHECK (view.getMediaRack()->getRight() <= view.getWidth());
    view.setRightZoneWidth (5000);
    CHECK (view.getRightZoneWidth() == MediaRack::maximumWidth);
    view.setRightZoneWidth (MediaRack::defaultWidth);

    // An instrument dropped: a new instrument track.
    const auto tracks = studio.getProject().tracks.size();
    CHECK (view.rackDropped ("mediarack:instrument:studio", view.getWidth() / 2, 400));
    CHECK (studio.getProject().tracks.size() == tracks + 1);
    CHECK_FALSE (view.rackDropped ("mediabay:/x.wav", 0, 0));

    // A track preset dropped on an instrument track is applied to it (no new track); dropped
    // where there's no track, a new track.
    const auto target = studio.getProject().tracks.front().id;
    studio.setVolume (target, -6.0f);
    const auto preset = folder.root.getChildFile ("Quiet.pr7track");
    REQUIRE (TrackActions::savePresetTo (studio, target, preset));
    studio.setVolume (target, 0.0f);
    const auto x = view.getWidth() / 2;
    int y = -1;
    for (int yy = 0; yy < view.getHeight() && y < 0; ++yy)
        if (view.trackUnder (x, yy) == target)
            y = yy;
    REQUIRE (y >= 0);
    const auto before = studio.getProject().tracks.size();
    view.mediaDropped ({ preset.getFullPathName() }, x, y);
    CHECK (studio.getProject().tracks.size() == before);
    CHECK (std::abs (studio.getProject().findTrack (target)->volumeDb - (-6.0f)) < 0.01f);
    view.mediaDropped ({ preset.getFullPathName() }, x, view.getHeight() - 5);
    CHECK (studio.getProject().tracks.size() == before + 1);

    // Ctrl+Alt+R again hides it.
    CHECK (view.keyPressed (juce::KeyPress ('r', juce::ModifierKeys::commandModifier | juce::ModifierKeys::altModifier, 0)));
    CHECK_FALSE (view.isRightZoneShown());
}

TEST_CASE ("MediaBay folders scanned or left out: a tick, a square, an empty box (0.22.1)", "[mediabay]")
{
    using State = MediaDatabase::ScanState;
    MediaFolder folder;
    const auto kicks = folder.root.getChildFile ("Kicks");
    const auto store = juce::File::createTempFile ("pr7s-mediabay-scan.xml");
    {
        MediaDatabase db (store);
        db.setIncluded (folder.root, true);
        db.scanNow();
        CHECK (db.getItems().size() == 5);
        CHECK (db.scanState (folder.root) == State::all);
        CHECK (db.scanState (kicks) == State::all);

        // A subfolder left out: its files go at once, the folder above gets a square.
        db.setIncluded (kicks, false);
        CHECK (db.getItems().size() == 4);
        CHECK (db.scanState (folder.root) == State::some);
        CHECK (db.scanState (kicks) == State::none);
        CHECK_FALSE (db.isIncluded (kicks.getChildFile ("Kick 808.wav")));
        CHECK (db.isIncluded (folder.root.getChildFile ("Drums_120bpm_Am.wav")));
        db.scanNow();
        CHECK (db.getItems().size() == 4);   // (a scan skips it)
    }
    {
        // Kept: the left-out folder too.
        MediaDatabase db (store);
        CHECK (db.getExclusions().size() == 1);
        CHECK (db.scanState (folder.root) == State::some);
        // Ticked again: whole again, nothing left out.
        db.setIncluded (kicks, true);
        CHECK (db.getExclusions().isEmpty());
        CHECK (db.getLocations().size() == 1);
        CHECK (db.scanState (folder.root) == State::all);
        db.scanNow();
        CHECK (db.getItems().size() == 5);
        // The whole folder left out: what was decided inside it goes too.
        db.setIncluded (kicks, false);
        db.setIncluded (folder.root, false);
        CHECK (db.getLocations().isEmpty());
        CHECK (db.getExclusions().isEmpty());
        CHECK (db.getItems().empty());
    }
    {
        // Only a subfolder scanned: the folder above has a square, its own files aren't scanned.
        MediaDatabase db;
        db.setIncluded (kicks, true);
        db.scanNow();
        CHECK (db.getItems().size() == 1);
        CHECK (db.scanState (folder.root) == State::some);
        CHECK (db.scanState (kicks) == State::all);
        CHECK_FALSE (db.isIncluded (folder.root.getChildFile ("Drums_120bpm_Am.wav")));
    }
    store.deleteFile();
}

TEST_CASE ("The MediaBay window's file browser: the tree, its boxes, a folder's files, favorites (0.22.1)", "[mediabay][ui]")
{
    Finish::set (Finish::Type::pearlWhite, false);
    MediaFolder folder;
    const auto kicks = folder.root.getChildFile ("Kicks");
    Studio studio (false);
    studio.getMediaBay().addLocation (folder.root);
    studio.getMediaBay().scanNow();
    MediaBayPage page (studio);
    page.setAutoPlay (false);
    page.resetFilters();
    REQUIRE (page.getNumResults() == 5);

    // The tree: the scanned folder (under SCANNED FOLDERS), opened: its subfolder.
    CHECK (page.revealFolder (folder.root));
    CHECK (page.getFolderChildren (folder.root) == juce::StringArray { "Kicks" });
    CHECK (page.revealFolder (kicks));
    CHECK_FALSE (page.revealFolder (juce::File ("/no/such/folder/here")));

    // A click on a folder: its files (with SUBFOLDERS, its subfolders' too).
    page.selectFolder (kicks);
    CHECK (page.getNumResults() == 1);
    page.selectFolder (folder.root);
    CHECK (page.getNumResults() == 5);
    page.setSubfolders (false);
    CHECK (page.getNumResults() == 4);
    page.setSubfolders (true);

    // Its box: left out, its files go; the status says so when it's the one chosen.
    page.setFolderScanned (kicks, false);
    CHECK (page.getNumResults() == 4);
    page.selectFolder (kicks);
    CHECK (page.getNumResults() == 0);
    CHECK (page.getStatusText().contains ("ISN'T SCANNED"));
    page.setFolderScanned (kicks, true);
    studio.getMediaBay().scanNow();
    page.refresh();
    CHECK (page.getNumResults() == 1);
    page.selectFolder ({});
    CHECK (page.getNumResults() == 5);

    // A favorite (the Media rack's list too), scanned if it wasn't.
    CHECK (page.addFavorite (kicks));
    CHECK_FALSE (page.addFavorite (kicks));
    CHECK (page.getFavorites() == juce::StringArray { kicks.getFullPathName() });

    // ADD FOLDER... (as the chooser's answer): a folder of its own, chosen.
    page.removeSelectedLocation();   // (none chosen: nothing)
    CHECK (studio.getMediaBay().getLocations().size() == 1);
}

namespace
{
    // A WAV with metadata (JUCE writes ACID and INFO from these), and an iXML chunk added after.
    void writeTaggedWav (const juce::File& file, const juce::StringPairArray& metadata, double seconds = 2.0)
    {
        file.getParentDirectory().createDirectory();
        file.deleteFile();
        const auto rate = 44100.0;
        const auto samples = (int) (seconds * rate);
        juce::AudioBuffer<float> sound (1, samples);
        for (int i = 0; i < samples; ++i)
            sound.setSample (0, i, 0.3f * std::sin ((float) i * 0.03f));
        juce::WavAudioFormat wav;
        auto stream = std::make_unique<juce::FileOutputStream> (file);
        std::unique_ptr<juce::AudioFormatWriter> writer (wav.createWriterFor (stream.get(), rate, 1, 16, metadata, 0));
        REQUIRE (writer != nullptr);
        stream.release();
        writer->writeFromAudioSampleBuffer (sound, 0, samples);
    }

    void appendIXml (const juce::File& file, const juce::String& xml)
    {
        juce::MemoryBlock data;
        file.loadFileAsData (data);
        juce::MemoryOutputStream out (data, true);
        const auto text = xml.toRawUTF8();
        const auto size = (int) std::strlen (text);
        out.write ("iXML", 4);
        out.writeInt (size);
        out.write (text, (size_t) size);
        if (size & 1)
            out.writeByte (0);
        out.flush();
        auto bytes = static_cast<char*> (data.getData());
        const auto riffSize = (juce::uint32) data.getSize() - 8;
        std::memcpy (bytes + 4, &riffSize, 4);   // (little-endian, as here)
        file.replaceWithData (data.getData(), data.getSize());
    }
}

TEST_CASE ("MediaBay reads what files say about themselves: ACID loops, INFO, the other DAW's iXML tags (0.22.2)", "[mediabay]")
{
    const auto root = juce::File::createTempFile ("pr7s-mediabay-meta");
    root.createDirectory();
    juce::StringPairArray loop;
    loop.set (juce::WavAudioFormat::acidTempo, "128");
    loop.set (juce::WavAudioFormat::acidBeats, "8");
    loop.set (juce::WavAudioFormat::acidRootSet, "1");
    loop.set (juce::WavAudioFormat::acidRootNote, "57");   // A
    loop.set (juce::WavAudioFormat::acidOneShot, "0");
    loop.set (juce::WavAudioFormat::acidNumerator, "4");
    loop.set (juce::WavAudioFormat::acidDenominator, "4");
    loop.set (juce::WavAudioFormat::riffInfoGenre, "Djent");
    writeTaggedWav (root.getChildFile ("Loop 01.wav"), loop, 3.75);
    writeTaggedWav (root.getChildFile ("Riff_Em.wav"), loop);           // (the name's key wins: it says minor)
    auto shot = loop;
    shot.set (juce::WavAudioFormat::acidOneShot, "1");
    writeTaggedWav (root.getChildFile ("Kick.wav"), shot);               // (a one-shot has no tempo)
    writeTaggedWav (root.getChildFile ("Tagged.wav"), {});
    appendIXml (root.getChildFile ("Tagged.wav"),
                "<?xml version=\"1.0\"?><BWFXML><STEINBERG><ATTR_LIST>"
                "<ATTR><TYPE>string</TYPE><NAME>MusicalCategory</NAME><VALUE>Drums</VALUE></ATTR>"
                "<ATTR><TYPE>string</TYPE><NAME>MusicalSubCategory</NAME><VALUE>Drums | Kick</VALUE></ATTR>"
                "<ATTR><TYPE>string</TYPE><NAME>MusicalStyle</NAME><VALUE>Metal</VALUE></ATTR>"
                "<ATTR><TYPE>string</TYPE><NAME>MusicalCharacter</NAME><VALUE>Distorted, Dark</VALUE></ATTR>"
                "<ATTR><TYPE>float</TYPE><NAME>MediaTempo</NAME><VALUE>140</VALUE></ATTR>"
                "<ATTR><TYPE>string</TYPE><NAME>MusicalKey</NAME><VALUE>F# minor</VALUE></ATTR>"
                "<ATTR><TYPE>string</TYPE><NAME>MediaComment</NAME><VALUE>from the other DAW</VALUE></ATTR>"
                "</ATTR_LIST></STEINBERG></BWFXML>");

    const auto store = juce::File::createTempFile ("pr7s-mediabay-meta.xml");
    const auto item = [] (MediaDatabase& db, const char* name) -> const MediaItem&
    {
        for (const auto& i : db.getItems())
            if (i.name == name)
                return i;
        FAIL (name);
        return db.getItems().front();
    };
    {
        MediaDatabase db (store);
        db.addLocation (root);
        db.scanNow();
        REQUIRE (db.getItems().size() == 4);
        // ACID: the tempo, the beats, the root note (a plain letter: ACID doesn't say minor or major).
        CHECK (std::abs (item (db, "Loop 01").tempo() - 128.0) < 0.01);
        CHECK (item (db, "Loop 01").beats == 8.0);
        CHECK (item (db, "Loop 01").keyName() == "A");
        CHECK (item (db, "Riff_Em").keyName() == "Em");
        CHECK (item (db, "Kick").tempo() == 0.0);
        // INFO: searched.
        MediaQuery query;
        query.text = "djent";
        CHECK (db.find (query).size() == 3);
        // iXML: the other DAW's tags become its tags; tempo and key read.
        const auto tagged = root.getChildFile ("Tagged.wav");
        const auto tags = db.getTags (tagged);
        CHECK (tags.category == "Drums");
        CHECK (tags.subCategory == "Kick");
        CHECK (tags.style == "Metal");
        CHECK (tags.character.joinIntoString (",") == "Distorted,Dark");
        CHECK (tags.comment == "from the other DAW");
        CHECK (item (db, "Tagged").tempo() == 140.0);
        CHECK (item (db, "Tagged").keyName() == "F#m");
        // Yours win: changed, a scan doesn't put the file's back.
        db.setAttribute ({ tagged }, { MediaAttribute::category, {} }, "Guitar");
        db.scanNow();
        CHECK (db.getTags (tagged).category == "Guitar");
    }
    {
        // Files read by an older version are read again (once).
        auto xml = juce::parseXML (store);
        REQUIRE (xml != nullptr);
        for (auto* e : xml->getChildWithTagNameIterator ("Item"))
        {
            e->setAttribute ("read", 1);
            e->removeAttribute ("bpm");
        }
        xml->writeTo (store);
        MediaDatabase db (store);
        CHECK (item (db, "Loop 01").tempo() == 0.0);
        db.scanNow();
        CHECK (std::abs (item (db, "Loop 01").tempo() - 128.0) < 0.01);
        CHECK (item (db, "Loop 01").readVersion == MediaItem::currentReadVersion);
        CHECK (db.getTags (root.getChildFile ("Tagged.wav")).category == "Guitar");   // (still yours)
    }
    store.deleteFile();
    root.deleteRecursively();

    // The key from a root note: minor when told so.
    CHECK (MediaDatabase::keyFromRootNote (57, 1) == "Am");
    CHECK (MediaDatabase::keyFromRootNote (66, 0) == "F#");
    CHECK (MediaDatabase::keyFromRootNote (63, -1) == "Eb");
}

TEST_CASE ("MediaBay 0.224.0: the other DAW's tags by the names it writes, Apple Loops' tags, and the filters list them", "[mediabay][filetags]")
{
    auto root = juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("pr7s-filetags-" + juce::String (juce::Random::getSystemRandom().nextInt()));
    root.createDirectory();
    writeTaggedWav (root.getChildFile ("Kick 01.wav"), {});
    appendIXml (root.getChildFile ("Kick 01.wav"),
                "<?xml version=\"1.0\"?><BWFXML><STEINBERG><ATTR_LIST>"
                "<ATTR><NAME>MusicalInstrument</NAME><TYPE>string</TYPE><VALUE>Drum&amp;Perc|Kick</VALUE></ATTR>"
                "<ATTR><NAME>MusicalStyle</NAME><TYPE>string</TYPE><VALUE>Rock/Metal|Metalcore</VALUE></ATTR>"
                "<ATTR><NAME>MusicalCharacter</NAME><TYPE>string</TYPE><VALUE>Hard Dark</VALUE></ATTR>"
                "<ATTR><NAME>MusicalTempo</NAME><TYPE>string</TYPE><VALUE>170</VALUE></ATTR>"
                "<ATTR><NAME>MediaLibraryName</NAME><TYPE>string</TYPE><VALUE>Heavy Pack</VALUE></ATTR>"
                "<ATTR><NAME>MediaComment</NAME><TYPE>string</TYPE><VALUE>tight</VALUE></ATTR>"
                "</ATTR_LIST></STEINBERG></BWFXML>");
    writeTaggedWav (root.getChildFile ("Snare 01.wav"), {});
    appendIXml (root.getChildFile ("Snare 01.wav"),
                "<?xml version=\"1.0\"?><BWFXML><STEINBERG><ATTR_LIST>"
                "<ATTR><NAME>MediaCategoryPost</NAME><TYPE>string</TYPE><VALUE>Drum&amp;Perc|Snare</VALUE></ATTR>"
                "<ATTR><NAME>MediaGenre</NAME><TYPE>string</TYPE><VALUE>Rock/Metal</VALUE></ATTR>"
                "</ATTR_LIST></STEINBERG></BWFXML>");
    juce::StringPairArray info;
    info.set (juce::WavAudioFormat::riffInfoGenre, "Djent");
    writeTaggedWav (root.getChildFile ("Riff.wav"), info);

    const auto store = juce::File::createTempFile ("pr7s-filetags.xml");
    {
        MediaDatabase db (store);
        db.addLocation (root);
        db.scanNow();
        const auto kick = db.getTags (root.getChildFile ("Kick 01.wav"));
        CHECK (kick.category == "Drum&Perc");
        CHECK (kick.subCategory == "Kick");
        CHECK (kick.style == "Rock/Metal");
        CHECK (kick.subStyle == "Metalcore");
        CHECK (kick.character.joinIntoString (",") == "Hard,Dark");
        CHECK (kick.comment == "tight");
        const auto snare = db.getTags (root.getChildFile ("Snare 01.wav"));
        CHECK (snare.category == "Drum&Perc");
        CHECK (snare.subCategory == "Snare");
        CHECK (snare.style == "Rock/Metal");
        CHECK (db.getTags (root.getChildFile ("Riff.wav")).style == "Djent");
        for (const auto& i : db.getItems())
            if (i.name == "Kick 01")
                CHECK (i.tempo() == 170.0);
        MediaQuery search;
        search.text = "heavy pack";
        CHECK (db.find (search).size() == 1);

        // The filter columns list them, with their counts.
        const auto categories = db.valueCounts ({}, { MediaAttribute::category, {} });
        bool found = false;
        for (const auto& [value, count] : categories)
            if (value == "Drum&Perc")
            {
                found = true;
                CHECK (count == 2);
            }
        CHECK (found);
        const auto styles = db.valueCounts ({}, { MediaAttribute::style, {} });
        int rockMetal = 0, djent = 0;
        for (const auto& [value, count] : styles)
        {
            if (value == "Rock/Metal") rockMetal = count;
            if (value == "Djent") djent = count;
        }
        CHECK (rockMetal == 2);
        CHECK (djent == 1);
    }
    store.deleteFile();
    root.deleteRecursively();

    // Apple Loops (an AIFF's tags, as JUCE reads them).
    juce::StringArray more;
    const auto apple = MediaDatabase::tagsFromAppleLoop ("Rock/Blues;Guitars;Electric Guitar;Electric;Distorted;Ensemble;Grooving", &more);
    CHECK (apple.style == "Rock/Blues");
    CHECK (apple.category == "Guitars");
    CHECK (apple.subCategory == "Electric Guitar");
    CHECK (apple.character.joinIntoString (",") == "Electric,Distorted");
    CHECK (more.contains ("Ensemble"));
    CHECK (more.contains ("Grooving"));
}

TEST_CASE ("MediaBay 0.225.0: tags guessed from the file's name and folders", "[mediabay][filetags]")
{
    const juce::File root ("/Samples/Ghosthack/Anomaly");
    const auto tags = [&] (const char* name) { return MediaDatabase::tagsFromWords (root.getChildFile (name)); };
    auto t = tags ("Ghosthack-A_Kit 01_Chug Guitar_Am 70BPM (Wet).wav");
    CHECK (t.category == "Guitar");
    CHECK (t.subCategory == "Chug");
    CHECK (t.character.contains ("Processed"));
    t = tags ("Ghosthack-T2_Kit_40_Lead_Synth_FMaj_120BPM_WET.wav");
    CHECK (t.category == "Synth");
    CHECK (t.subCategory == "Lead");
    t = tags ("Ghosthack-HS3_Viper_Lead_Guitar_110bpm.wav");
    CHECK (t.category == "Guitar");
    CHECK (t.subCategory == "Lead");
    t = tags ("Ghosthack-T2_Kit_49_Cello_2_Cm_70BPM_WET.wav");
    CHECK (t.category == "Strings");
    CHECK (t.subCategory == "Solo");
    CHECK (tags ("Ghosthack-A_Kit 01_Crash Cymbals_AM 70BPM.wav").subCategory == "Cymbal");
    CHECK (tags ("Ghosthack-A_Kit 01_Gritty Bass Guitar_AM 70BPM.wav").category == "Bass");
    CHECK (tags ("Ghosthack-A_Kit 01_Dark Drone FX_AM 70BPM.wav").category == "Ambience");
    CHECK (tags ("Ghosthack-A_Kit 01_Granular Glass FX_AM 70BPM.wav").category == "Sound FX");
    CHECK (tags ("Ghosthack-A_Kit 01_Hats_AM 70BPM (Dry).wav").subCategory == "Hi-Hat");
    CHECK (tags ("Ghosthack-A_Kit 01_Distant Bells_AM 70BPM.wav").category.isEmpty());
    // A folder speaks when the name doesn't; a folder's "SFX" says nothing.
    const juce::File drums ("/Samples/SFX/Abstract Drums 2/Loops/Loop 07.wav");
    CHECK (MediaDatabase::tagsFromWords (drums).category == "Drums");
    CHECK (MediaDatabase::tagsFromWords (juce::File ("/Samples/SFX/Pack/Loop 07.wav")).category.isEmpty());
    CHECK (MediaDatabase::tagsFromWords (juce::File ("/Samples/Afro House Essentials/Loop 07.wav")).subStyle == "House");
}

TEST_CASE ("The MediaBay window opens where it was left: the open folders and the chosen one (0.22.2)", "[mediabay][ui]")
{
    Finish::set (Finish::Type::pearlWhite, false);
    MediaFolder folder;
    const auto kicks = folder.root.getChildFile ("Kicks");
    Studio studio (false);
    studio.getMediaBay().addLocation (folder.root);
    studio.getMediaBay().scanNow();
    {
        MediaBayPage page (studio);
        page.setAutoPlay (false);
        page.resetFilters();
        page.getFolderChildren (folder.root);   // (opened)
        page.selectFolder (kicks);
        CHECK (page.getNumResults() == 1);
        CHECK (page.isFolderOpenInTree (folder.root));
    }
    {
        // Closed and opened again: the same folder open, the same one chosen, its files shown.
        MediaBayPage page (studio);
        CHECK (page.getSelectedFolder() == kicks);
        CHECK (page.isFolderOpenInTree (folder.root));
        CHECK (page.getNumResults() == 1);
        page.selectFolder ({});   // (left as the other tests expect)
    }
}

#include "engine/Stretch.h"

namespace
{
    // Upward zero crossings per second (a plain tone's frequency).
    double frequencyOf (const juce::AudioBuffer<float>& sound, double rate, int from, int count)
    {
        int crossings = 0;
        const auto* x = sound.getReadPointer (0);
        for (int i = from + 1; i < from + count; ++i)
            if (x[i - 1] < 0.0f && x[i] >= 0.0f)
                ++crossings;
        return crossings * rate / count;
    }
}

TEST_CASE ("The stretcher: a sound made longer keeps its pitch; transposed, it moves (0.23.0)", "[mediabay]")
{
    const auto rate = 44100.0;
    juce::AudioBuffer<float> tone (2, (int) rate);
    for (int c = 0; c < 2; ++c)
        for (int i = 0; i < tone.getNumSamples(); ++i)
            tone.setSample (c, i, 0.5f * (float) std::sin (juce::MathConstants<double>::twoPi * 440.0 * i / rate));
    const auto longer = pr7s::stretchAudio (tone, rate, (int) (2 * rate), 0.0);
    REQUIRE (longer.getNumSamples() == (int) (2 * rate));
    CHECK (longer.getRMSLevel (0, 0, longer.getNumSamples()) > 0.2f);
    CHECK (std::abs (frequencyOf (longer, rate, 20000, 44100) - 440.0) < 15.0);
    const auto higher = pr7s::stretchAudio (tone, rate, (int) rate, 12.0);
    CHECK (higher.getNumSamples() == (int) rate);
    CHECK (std::abs (frequencyOf (higher, rate, 8000, 30000) - 880.0) < 30.0);
}

TEST_CASE ("MediaBay previews in time with the song: the plan, the stretch, the beat lock, waiting for play (0.23.0)", "[mediabay][studio]")
{
    MediaFolder folder;   // (Drums_120bpm_Am.wav: 22050 samples at 44.1 kHz, half a second: one beat at 120)
    Studio studio (false);
    studio.getMediaBay().addLocation (folder.root);
    studio.getMediaBay().scanNow();
    const auto drums = folder.root.getChildFile ("Drums_120bpm_Am.wav");
    studio.setTempo (100.0);

    // The plan: LINK TEMPO makes the one-beat loop a beat at 100 (0.6 s): 1.2 times as long.
    Studio::MediaPreviewOptions options;
    studio.setMediaPreviewOptions (options);
    auto plan = studio.planMediaPreview (drums, 0.5);
    CHECK (plan.lengthFactor == 1.0);
    CHECK (plan.lockBeats == 0.0);
    options.linkTempo = true;
    studio.setMediaPreviewOptions (options);
    plan = studio.planMediaPreview (drums, 0.5);
    CHECK (plan.lockBeats == 1.0);
    CHECK (std::abs (plan.lengthFactor - 1.2) < 1e-9);
    // Double speed: half a beat; to the key of C from A minor's root A: up three (the short way).
    options.speed = 2.0;
    options.toKey = 0;
    studio.setMediaPreviewOptions (options);
    plan = studio.planMediaPreview (drums, 0.5);
    CHECK (plan.lockBeats == 0.5);
    CHECK (plan.semitones == 3.0);
    options.toKey = 4;   // E: from A, down five, not up seven
    studio.setMediaPreviewOptions (options);
    CHECK (studio.planMediaPreview (drums, 0.5).semitones == -5.0);
    CHECK (Studio::keyPitchClass ("F#m") == 6);
    CHECK (Studio::keyPitchClass ("Bb") == 10);
    CHECK (Studio::keyPitchClass ("") == -1);

    // Played: the sound heard is the stretched one (a beat at 100, at the engine's rate).
    options = {};
    options.linkTempo = true;
    studio.setMediaPreviewOptions (options);
    REQUIRE (studio.previewMedia (drums, false));
    const auto rate = studio.getEngine().getSampleRate();
    REQUIRE (studio.getMediaPreviewSound() != nullptr);
    CHECK (std::abs (studio.getMediaPreviewSound()->sound.getNumSamples() - (int) std::llround (0.6 * rate)) <= 1);
    studio.stopMediaPreview();

    // The engine's lock: WAIT FOR PLAY silent while stopped; playing, the sound's place follows
    // the beat from the left locator.
    auto& engine = studio.getEngine();
    const auto length = (int) std::llround (4 * 60.0 / 100.0 * rate);   // four beats at 100
    auto ramp = std::make_shared<juce::AudioBuffer<float>> (2, length);
    for (int c = 0; c < 2; ++c)
        for (int i = 0; i < length; ++i)
            ramp->setSample (c, i, (float) i / (float) length);
    engine.setPreviewGain (1.0f);
    engine.setPreviewSync (true, 0.0, 4.0);
    engine.setPreview (ramp, true);
    juce::AudioBuffer<float> out (2, 256);
    engine.render (out, 256);
    CHECK (out.getMagnitude (0, 0, 256) == 0.0f);   // (waiting)
    CHECK (engine.isPreviewWaiting());
    engine.setPosition (1.0);   // a quarter of the way through the loop
    engine.play();
    engine.render (out, 256);
    CHECK (std::abs (out.getSample (0, 0) - 0.25f) < 0.002f);
    engine.render (out, 256);
    CHECK (std::abs (out.getSample (0, 0) - (0.25f + 256.0f / (float) length)) < 0.002f);
    engine.stop();
    engine.render (out, 256);
    CHECK (out.getMagnitude (0, 0, 256) == 0.0f);
    engine.setPreviewSync (false, 0.0, 0.0);
    engine.stopPreview();
}

namespace
{
    // A .vstpreset as the VST3 SDK writes one: header, the component's state ("Comp"), the
    // Info (XML), then the chunk list.
    void writeVstPreset (const juce::File& file, const juce::String& classId, const juce::String& infoXml, const juce::MemoryBlock& state)
    {
        juce::MemoryOutputStream out;
        out.write ("VST3", 4);
        out.writeInt (1);
        out.write (classId.toRawUTF8(), 32);
        const auto listOffsetAt = out.getPosition();
        out.writeInt64 (0);   // (filled in below)
        const auto compAt = (juce::int64) out.getPosition();
        out.write (state.getData(), state.getSize());
        const auto infoAt = (juce::int64) out.getPosition();
        out.write (infoXml.toRawUTF8(), infoXml.getNumBytesAsUTF8());
        const auto listAt = (juce::int64) out.getPosition();
        out.write ("List", 4);
        out.writeInt (2);
        out.write ("Comp", 4); out.writeInt64 (compAt); out.writeInt64 ((juce::int64) state.getSize());
        out.write ("Info", 4); out.writeInt64 (infoAt); out.writeInt64 ((juce::int64) infoXml.getNumBytesAsUTF8());
        juce::MemoryBlock data (out.getData(), out.getDataSize());
        std::memcpy (static_cast<char*> (data.getData()) + listOffsetAt, &listAt, 8);   // (little-endian, as here)
        file.getParentDirectory().createDirectory();
        file.replaceWithData (data.getData(), data.getSize());
    }
}

TEST_CASE ("VST presets in the MediaBay: read, tagged, matched to their plug-in (0.24.0)", "[mediabay][studio]")
{
    const auto root = juce::File::createTempFile ("pr7s-vstpresets");
    const auto classId = juce::String ("0123456789ABCDEF00112233AABBCCDD");
    const auto preset = root.getChildFile ("Shreddage Rogue").getChildFile ("Djent Rhythm.vstpreset");
    const juce::String info = "<?xml version=\"1.0\"?><MetaInfo>"
                              "<Attr id=\"MediaType\" value=\"VstPreset\" type=\"string\"/>"
                              "<Attr id=\"PlugInName\" value=\"Rogue\" type=\"string\"/>"
                              "<Attr id=\"PlugInCategory\" value=\"Instrument|Sampler\" type=\"string\"/>"
                              "<Attr id=\"Name\" value=\"Djent Rhythm DI\" type=\"string\"/>"
                              "<Attr id=\"MusicalInstrument\" value=\"Guitar|Rhythm\" type=\"string\"/>"
                              "<Attr id=\"MusicalStyle\" value=\"Metal|Djent\" type=\"string\"/>"
                              "<Attr id=\"MusicalCharacter\" value=\"Distorted, Tight\" type=\"string\"/>"
                              "</MetaInfo>";
    const juce::MemoryBlock state ("settings!", 9);
    writeVstPreset (preset, classId, info, state);

    // The header and the Info.
    juce::String readClass;
    juce::StringPairArray readInfo;
    REQUIRE (MediaDatabase::readVstPresetInfo (preset, readClass, readInfo));
    CHECK (readClass == classId);
    CHECK (readInfo.getValue ("PlugInName", {}) == "Rogue");
    CHECK_FALSE (MediaDatabase::readVstPresetInfo (root.getChildFile ("nothing.vstpreset"), readClass, readInfo));
    // JUCE's id for it: the four numbers hashed.
    const auto expected = (int) (((((juce::uint32) 0x01234567 * 31u) + 0x89ABCDEFu) * 31u + 0x00112233u) * 31u + 0xAABBCCDDu);
    CHECK (MediaDatabase::vst3UniqueIdFor (classId) == expected);
    CHECK (MediaDatabase::vst3UniqueIdFor ("not hex") == 0);

    // Scanned: a VST PRESET, named by its Info, its plug-in, an instrument's, tagged from its Info.
    Studio studio (false);
    auto& bay = studio.getMediaBay();
    bay.addLocation (root);
    bay.scanNow();
    REQUIRE (bay.getItems().size() == 1);
    const auto& item = bay.getItems().front();
    CHECK (item.type == MediaType::pluginPreset);
    CHECK (mediaTypeName (item.type) == "VST PRESET");
    CHECK (item.name == "Djent Rhythm DI");
    CHECK (item.presetPlugin == "Rogue");
    CHECK (item.presetInstrument);
    CHECK (item.tags.category == "Guitar");
    CHECK (item.tags.subCategory == "Rhythm");
    CHECK (item.tags.style == "Metal");
    CHECK (item.tags.character.joinIntoString (",") == "Distorted,Tight");
    MediaQuery query;
    query.text = "rogue";
    CHECK (bay.find (query).size() == 1);

    // Its plug-in: not scanned, so it says which.
    juce::String error;
    CHECK_FALSE (studio.readPluginPreset (preset, error).has_value());
    CHECK (error.contains ("Rogue"));
    CHECK (studio.addTrackFromPluginPreset (preset, error) == 0);
    // Scanned (a description as the scan would give it): found by its class id, the settings ready
    // for the plug-in (JUCE's VST3 state with the preset's component chunk).
    juce::PluginDescription rogue;
    rogue.name = "Rogue (renamed)";   // (the id matches, not the name)
    rogue.pluginFormatName = "VST3";
    rogue.manufacturerName = "Impact Soundworks";
    rogue.isInstrument = true;
    rogue.uniqueId = expected;
    rogue.fileOrIdentifier = "/nowhere/Rogue.vst3";
    studio.getPluginHost().getKnownPlugins().addType (rogue);
    error = {};
    const auto found = studio.readPluginPreset (preset, error);
    REQUIRE (found.has_value());
    CHECK (found->plugin.name == "Rogue (renamed)");
    CHECK (found->instrument);
    CHECK (found->name == "Djent Rhythm DI");
    const auto xml = juce::AudioProcessor::getXmlFromBinary (found->state.getData(), (int) found->state.getSize());
    REQUIRE (xml != nullptr);
    juce::MemoryBlock component;
    component.fromBase64Encoding (xml->getChildElementAllSubText ("IComponent", {}));
    CHECK (component == state);
    root.deleteRecursively();
}

TEST_CASE ("0.57.2: the search text is kept between searches and made again after a tag or rating edit", "[mediabay]")
{
    using A = MediaAttribute;
    MediaFolder folder;
    const auto store = juce::File::createTempFile ("pr7s-mediabay-cache.xml");
    const auto kick = folder.root.getChildFile ("Kicks").getChildFile ("Kick 808.wav");
    MediaDatabase database (store);
    database.addLocation (folder.root);
    database.scanNow();
    MediaQuery q;
    q.text = "thunderous";
    CHECK (database.find (q).empty());
    CHECK (database.find (q).empty());                    // (the kept text)
    database.setAttribute ({ kick }, { A::comment, {} }, "Thunderous low end");
    CHECK (names (database, database.find (q)) == std::vector<juce::String> { "Kick 808" });
    database.removeAttribute ({ kick }, { A::comment, {} });
    CHECK (database.find (q).empty());
    store.deleteFile();
}

TEST_CASE ("0.163.0: the quicker MediaBay finds, sorts and saves as before", "[mediabay]")
{
    // Made-up items over several folders (names out of order, numbers to sort naturally).
    std::vector<MediaItem> list;
    juce::Random random (163);
    const auto root = juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("pr7s-mb163");
    for (int i = 0; i < 600; ++i)
    {
        MediaItem item;
        const auto folder = root.getChildFile ("Pack " + juce::String (random.nextInt (5))).getChildFile ("Sub " + juce::String (random.nextInt (4)));
        item.name = (random.nextBool() ? "Kick " : "snare ") + juce::String (random.nextInt (200));
        item.file = folder.getChildFile (item.name + " " + juce::String (i) + ".wav");
        item.type = random.nextInt (3) == 0 ? MediaType::midi : MediaType::audio;
        item.tags.category = random.nextBool() ? "Drums" : (random.nextBool() ? "Bass" : "");
        item.bpm = 80 + random.nextInt (100);
        list.push_back (item);
    }
    const auto store = juce::File::createTempFile ("pr7s-mb163.xml");
    juce::File rated;
    {
        MediaDatabase database (store);
        database.setItemsForTests (list);
        const auto& items = database.getItems();

        // A folder with its subfolders, and without: as File::isAChildOf says.
        for (const bool subfolders : { true, false })
        {
            MediaQuery q;
            q.folder = root.getChildFile ("Pack 2");
            if (! subfolders)
                q.folder = q.folder.getChildFile ("Sub 1");
            q.subfolders = subfolders;
            std::vector<int> expected;
            for (int i = 0; i < (int) items.size(); ++i)
            {
                const auto parent = items[(size_t) i].file.getParentDirectory();
                if (subfolders ? (parent == q.folder || items[(size_t) i].file.isAChildOf (q.folder)) : parent == q.folder)
                    expected.push_back (i);
            }
            CHECK (database.find (q) == expected);
            CHECK (! expected.empty());
        }
        // "Pack 2" isn't "Pack 20".
        MediaQuery near;
        near.folder = root.getChildFile ("Pack");
        CHECK (database.find (near).empty());

        // Sorts by name, folder and category: the order a natural-order compare gives.
        auto all = database.find ({});
        const auto check = [&] (MediaColumn column, std::function<int (const MediaItem&, const MediaItem&)> compare)
        {
            for (const bool up : { true, false })
            {
                auto sorted = all;
                database.sort (sorted, column, up);
                for (size_t i = 1; i < sorted.size(); ++i)
                {
                    const auto c = compare (items[(size_t) sorted[i - 1]], items[(size_t) sorted[i]]);
                    CHECK ((up ? c <= 0 : c >= 0));
                }
            }
        };
        check (MediaColumn::name, [] (const MediaItem& a, const MediaItem& b) { return a.name.compareNatural (b.name); });
        check (MediaColumn::folder, [] (const MediaItem& a, const MediaItem& b)
               { return a.file.getParentDirectory().getFullPathName().compareNatural (b.file.getParentDirectory().getFullPathName()); });
        check (MediaColumn::category, [] (const MediaItem& a, const MediaItem& b) { return a.tags.category.compareNatural (b.tags.category); });

        // A rating, then saved and read back.
        rated = items[5].file;
        database.setRatings ({ rated }, 4);
        CHECK (database.indexOf (items[5].file) == 5);
        database.save();
    }
    MediaDatabase again (store);
    CHECK ((int) again.getItems().size() == 600);
    const auto i = again.indexOf (rated);
    REQUIRE (i >= 0);
    CHECK (again.getItems()[(size_t) i].rating == 4);
    store.deleteFile();
}

TEST_CASE ("0.163.0: a file renamed from the MediaBay keeps its rating and tags", "[mediabay]")
{
    using A = MediaAttribute;
    MediaFolder folder;
    const auto store = juce::File::createTempFile ("pr7s-mb163-rename.xml");
    const auto kick = folder.root.getChildFile ("Kicks").getChildFile ("Kick 808.wav");
    MediaDatabase database (store);
    database.addLocation (folder.root);
    database.scanNow();
    database.setRatings ({ kick }, 3);
    database.setAttribute ({ kick }, { A::comment, {} }, "Boomy");

    juce::String error;
    CHECK (database.renameFile (kick, "Big Kick", error));
    const auto renamed = kick.getSiblingFile ("Big Kick.wav");
    CHECK (renamed.existsAsFile());
    CHECK (! kick.exists());
    const auto i = database.indexOf (renamed);
    REQUIRE (i >= 0);
    CHECK (database.getItems()[(size_t) i].name == "Big Kick");
    CHECK (database.getItems()[(size_t) i].rating == 3);
    CHECK (database.getTags (renamed).comment == "Boomy");
    CHECK (database.indexOf (kick) < 0);
    MediaQuery q;
    q.text = "big";
    CHECK (names (database, database.find (q)) == std::vector<juce::String> { "Big Kick" });

    // Refused: an empty name, a name taken.
    CHECK (! database.renameFile (renamed, "  ", error));
    const auto other = renamed.getSiblingFile ("Taken.wav");
    other.replaceWithText ("x");
    CHECK (! database.renameFile (renamed, "Taken", error));
    CHECK (error.contains ("already"));
    store.deleteFile();
}
