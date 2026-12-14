// 0.338.0 (the owner: "the song is in D#m but I want to convert the song to be in C#m or Bm ... use the oracle system to
// tune the audio (vocals) and also edit the midi"): the whole song into another key: MIDI and chords as before, vocals
// shifted note by note through ORACLE, other audio through the time-stretcher, one undo step.

#include <catch2/catch_test_macros.hpp>

#include "engine/Studio.h"
#include "engine/VariAudio.h"
#include "ui/KeyMovePage.h"
#include "ui/ParagonLookAndFeel.h"

#include <cmath>
#include <utility>
#include <algorithm>

using namespace pr7s;

namespace
{
    constexpr double rate = 48000.0;

    Key keyOf (int pitchClass, bool minor)
    {
        for (const auto& k : Key::all())
            if (k.pitchClass() == pitchClass && k.minor == minor)
                return k;
        return Key::all().front();
    }

    // A tone at a fixed pitch with a few harmonics, softly started and ended.
    juce::AudioBuffer<float> tone (double midi, double seconds)
    {
        juce::AudioBuffer<float> b (1, (int) (seconds * rate));
        b.clear();
        const auto hz = 440.0 * std::pow (2.0, (midi - 69.0) / 12.0);
        for (int i = 0; i < b.getNumSamples(); ++i)
        {
            const auto t = i / rate;
            auto v = 0.0;
            for (int k = 1; k <= 4; ++k)
                v += std::sin (2.0 * juce::MathConstants<double>::pi * hz * k * t) / k;
            const auto edge = juce::jmin (1.0, juce::jmin ((t - 0.05) / 0.02, (seconds - 0.05 - t) / 0.02));
            b.setSample (0, i, (float) (0.3 * v * juce::jmax (0.0, edge)));
        }
        return b;
    }

    void writeWav (const juce::File& file, const juce::AudioBuffer<float>& sound)
    {
        file.getParentDirectory().createDirectory();
        file.deleteFile();
        std::unique_ptr<juce::OutputStream> stream (file.createOutputStream());
        auto writer = juce::WavAudioFormat().createWriterFor (stream, juce::AudioFormatWriterOptions{}.withSampleRate (rate).withNumChannels (1)
                                                                           .withBitsPerSample (32)
                                                                           .withSampleFormat (juce::AudioFormatWriterOptions::SampleFormat::floatingPoint));
        writer->writeFromAudioSampleBuffer (sound, 0, sound.getNumSamples());
    }

    float medianPitch (const juce::AudioBuffer<float>& sound, double from, double to)
    {
        const auto a = analysePitch (sound, rate);
        std::vector<float> v;
        for (auto t = from; t < to; t += a.hopSeconds)
            if (const auto m = a.pitchAt (t); m > 0.0f)
                v.push_back (m);
        if (v.empty())
            return 0.0f;
        std::sort (v.begin(), v.end());
        return v[v.size() / 2];
    }

    int addClip (Studio& studio, const juce::String& name, const juce::String& file)
    {
        const auto track = studio.addAudioTrack (false);
        studio.renameTrack (track, name);
        Part clip;
        clip.length = 4.0;
        clip.audioFile = file;
        studio.addPart (track, clip);
        return track;
    }
}

TEST_CASE ("0.338.0: the audio's shift and the vocal tracks' names", "[songkey338]")
{
    const auto dsm = keyOf (3, true);
    CHECK (Studio::audioShiftFor (dsm, keyOf (1, true)) == -2);    // D#m to C#m
    CHECK (Studio::audioShiftFor (dsm, keyOf (11, true)) == -4);   // D#m to Bm
    CHECK (Studio::audioShiftFor (dsm, keyOf (6, false)) == 0);    // its relative major: the same notes
    CHECK (Studio::audioShiftFor (keyOf (0, false), keyOf (2, true)) == 5);   // C to Dm (its relative major F)

    for (const auto* name : { "Lead Vox", "Vocals", "BV 2", "Backing Vocal L", "Choir", "Harmonies", "LeadVocal", "Adlibs" })
        CHECK (Studio::looksLikeVocalTrack (name));
    for (const auto* name : { "Guitar L", "Bass DI", "Drums", "Rhythm Guitar Right", "Pad", "Loop 1" })
        CHECK_FALSE (Studio::looksLikeVocalTrack (name));
}

TEST_CASE ("0.338.0: the whole song to another key: MIDI, vocals by ORACLE, guitar by the time-stretcher, one undo step", "[songkey338]")
{
    Studio studio (false);
    REQUIRE (juce::approximatelyEqual (studio.getEngine().getSampleRate(), rate));
    const auto dsm = keyOf (3, true), csm = keyOf (1, true);
    studio.setSongKey (dsm, false);
    REQUIRE (studio.getSongKey() == dsm);

    // A synth part (D#3 = 63 at middle C = C3? the note as written), a vocal on D#4, a guitar on D#3.
    const auto synth = studio.addTrack (Instrument {});
    studio.renameTrack (synth, "Keys");
    Part notes;
    notes.length = 4.0;
    notes.notes.push_back ({ 0.0, 1.0, 63, 0.8f });
    notes.notes.push_back ({ 1.0, 1.0, 70, 0.8f });
    studio.addPart (synth, notes);
    writeWav (studio.getAudioFolder().getChildFile ("vocal.wav"), tone (63.0, 1.5));
    writeWav (studio.getAudioFolder().getChildFile ("guitar.wav"), tone (51.0, 1.5));
    const auto vocal = addClip (studio, "Lead Vocal", "vocal.wav");
    const auto guitar = addClip (studio, "Guitar DI", "guitar.wav");

    auto plan = studio.planSongKeyMove (csm);
    CHECK (plan.semitones == -2);
    CHECK (plan.midiTracks == 1);
    REQUIRE (plan.audio.size() == 2);
    const auto wayOf = [&plan] (int id)
    {
        for (const auto& t : plan.audio)
            if (t.trackId == id)
                return t.way;
        return Studio::KeyMoveWay::leave;
    };
    CHECK (wayOf (vocal) == Studio::KeyMoveWay::oracle);
    CHECK (wayOf (guitar) == Studio::KeyMoveWay::stretch);

    juce::String error;
    REQUIRE (studio.moveSongToKey (plan, error));
    CHECK (studio.getSongKey() == csm);

    // The MIDI: down 2.
    const auto& moved = studio.getProject().findTrack (synth)->parts.front().notes;
    CHECK (moved[0].pitch == 61);
    CHECK (moved[1].pitch == 68);

    // (0.339.0) The vocal: the whole recording moved in one pass onto a copy (no notes cut, no seams), its
    // pitch two semitones down everywhere; the original untouched and no ORACLE notes made for it.
    const auto movedVocal = studio.getProject().findTrack (vocal)->parts.front().audioFile;
    CHECK (movedVocal != "vocal.wav");
    CHECK (studio.getVariAudio ("vocal.wav") == nullptr);
    const auto vocalCopy = studio.getAudio (movedVocal);
    REQUIRE (vocalCopy != nullptr);
    CHECK (vocalCopy->sound.getNumSamples() == studio.getAudio ("vocal.wav")->sound.getNumSamples());
    CHECK (std::abs (medianPitch (vocalCopy->sound, 0.3, 1.2) - 61.0f) < 0.15f);
    CHECK (std::abs (medianPitch (studio.getAudio ("vocal.wav")->sound, 0.3, 1.2) - 63.0f) < 0.15f);

    // The guitar: its clip on a moved copy two semitones down, as long as the original; the original kept.
    const auto movedFile = studio.getProject().findTrack (guitar)->parts.front().audioFile;
    CHECK (movedFile != "guitar.wav");
    CHECK (movedFile.containsIgnoreCase ("guitar"));
    REQUIRE (studio.getAudioFolder().getChildFile (movedFile).existsAsFile());
    CHECK (studio.getAudioFolder().getChildFile ("guitar.wav").existsAsFile());
    const auto copy = studio.getAudio (movedFile);
    REQUIRE (copy != nullptr);
    CHECK (copy->sound.getNumSamples() == studio.getAudio ("guitar.wav")->sound.getNumSamples());
    CHECK (std::abs (medianPitch (copy->sound, 0.3, 1.2) - 49.0f) < 0.2f);

    // One undo step puts it all back.
    studio.undo();
    CHECK (studio.getSongKey() == dsm);
    CHECK (studio.getProject().findTrack (synth)->parts.front().notes[0].pitch == 63);
    CHECK (studio.getProject().findTrack (guitar)->parts.front().audioFile == "guitar.wav");
    CHECK (studio.getProject().findTrack (vocal)->parts.front().audioFile == "vocal.wav");
    studio.redo();
    CHECK (studio.getSongKey() == csm);
    CHECK (studio.getProject().findTrack (guitar)->parts.front().audioFile == movedFile);
}

TEST_CASE ("0.338.0: a track left out, a relative key, the confirm page", "[songkey338]")
{
    Studio studio (false);
    const auto dsm = keyOf (3, true);
    studio.setSongKey (dsm, false);
    writeWav (studio.getAudioFolder().getChildFile ("gtr.wav"), tone (51.0, 1.0));
    const auto guitar = addClip (studio, "Guitar", "gtr.wav");

    // DON'T MOVE IT: the clip stays on its recording, the key still changes.
    {
        auto plan = studio.planSongKeyMove (keyOf (11, true));
        REQUIRE (plan.audio.size() == 1);
        plan.audio[0].way = Studio::KeyMoveWay::leave;
        juce::String error;
        REQUIRE (studio.moveSongToKey (plan, error));
        CHECK (studio.getSongKey() == keyOf (11, true));
        CHECK (studio.getProject().findTrack (guitar)->parts.front().audioFile == "gtr.wav");
        studio.undo();
    }
    // The relative major: no shift, no copy.
    {
        const auto plan = studio.planSongKeyMove (keyOf (6, false));
        CHECK (plan.semitones == 0);
        CHECK (plan.modeChange);
        juce::String error;
        REQUIRE (studio.moveSongToKey (plan, error));
        CHECK (studio.getProject().findTrack (guitar)->parts.front().audioFile == "gtr.wav");
        studio.undo();
    }
    // The same key: refused.
    {
        juce::String error;
        CHECK_FALSE (studio.moveSongToKey (studio.planSongKeyMove (dsm), error));
        CHECK (error.isNotEmpty());
    }

    // The page: a box per audio track, MOVE THE SONG through the hook.
    ParagonLookAndFeel lookAndFeel;
    juce::LookAndFeel::setDefaultLookAndFeel (&lookAndFeel);
    {
        KeyMovePage page (studio, keyOf (1, true));
        REQUIRE (page.getWayBox (guitar) != nullptr);
        CHECK (page.getWayBox (guitar)->getSelectedId() == 2);
        page.setWay (guitar, Studio::KeyMoveWay::leave);
        CHECK (page.getWayBox (guitar)->getSelectedId() == 3);
        bool ran = false;
        page.runMove = [&] (const Studio::KeyMovePlan& plan, juce::String& error)
        {
            ran = true;
            return studio.moveSongToKey (plan, error);
        };
        bool closed = false;
        page.onClose = [&] (bool moved, const juce::String&) { closed = moved; };
        page.moveKey.onClick();
        CHECK (ran);
        CHECK (closed);
        CHECK (studio.getSongKey() == keyOf (1, true));
        CHECK (studio.getProject().findTrack (guitar)->parts.front().audioFile == "gtr.wav");
    }
    juce::LookAndFeel::setDefaultLookAndFeel (nullptr);
}

TEST_CASE ("Snapshot: the whole-song key change's confirm page (0.338.0)", "[.][snapshot-keymove]")
{
    const auto path = juce::SystemStats::getEnvironmentVariable ("PARAGON_SNAPSHOT", "keymove.png");
    ParagonLookAndFeel lookAndFeel;
    juce::LookAndFeel::setDefaultLookAndFeel (&lookAndFeel);
    {
        Studio studio (false);
        studio.setSongKey (keyOf (3, true), false);
        const auto synth = studio.addTrack (Instrument {});
        studio.renameTrack (synth, "Keys");
        Part notes;
        notes.length = 4.0;
        notes.notes.push_back ({ 0.0, 1.0, 63, 0.8f });
        studio.addPart (synth, notes);
        writeWav (studio.getAudioFolder().getChildFile ("v.wav"), tone (63.0, 1.0));
        writeWav (studio.getAudioFolder().getChildFile ("g.wav"), tone (51.0, 1.0));
        addClip (studio, "Lead Vocal", "v.wav");
        addClip (studio, "Backing Vox", "v.wav");
        addClip (studio, "Guitar DI", "g.wav");
        addClip (studio, "Bass DI", "g.wav");
        KeyMovePage page (studio, keyOf (1, true));
        const juce::File file (path);
        file.deleteFile();
        juce::FileOutputStream out (file);
        juce::PNGImageFormat().writeImageToStream (page.createComponentSnapshot (page.getLocalBounds(), true, 2.0f), out);
    }
    juce::LookAndFeel::setDefaultLookAndFeel (nullptr);
}

TEST_CASE ("0.339.0: ORACLE's own edits go with a vocal onto its moved copy", "[songkey338]")
{
    Studio studio (false);
    const auto dsm = keyOf (3, true);
    studio.setSongKey (dsm, false);
    writeWav (studio.getAudioFolder().getChildFile ("lead.wav"), tone (63.0, 1.5));
    const auto vocal = addClip (studio, "Lead Vox", "lead.wav");
    REQUIRE (studio.editVariAudio ("lead.wav"));
    auto segments = studio.getVariAudio ("lead.wav")->segments;
    REQUIRE (! segments.empty());
    const auto measured = segments.front().pitch;
    for (auto& seg : segments)
        seg.shift = 1.0f;   // a hand edit: a semitone up
    studio.setVariSegments ("lead.wav", segments);
    REQUIRE (std::abs (medianPitch (studio.getHeardAudio ("lead.wav")->sound, 0.3, 1.2) - 64.0f) < 0.2f);

    const auto plan = studio.planSongKeyMove (keyOf (1, true));
    REQUIRE (plan.audio.size() == 1);
    CHECK (plan.audio[0].oracleEdits);
    juce::String error;
    REQUIRE (studio.moveSongToKey (plan, error));
    const auto moved = studio.getProject().findTrack (vocal)->parts.front().audioFile;
    REQUIRE (moved != "lead.wav");
    const auto* carried = studio.getVariAudio (moved);
    REQUIRE (carried != nullptr);
    REQUIRE (carried->segments.size() == segments.size());
    CHECK (std::abs (carried->segments.front().pitch - (measured - 2.0f)) < 1.0e-4f);
    CHECK (std::abs (carried->segments.front().shift - 1.0f) < 1.0e-4f);
    // Heard: the song's move and the hand edit together, a semitone under the old key's edit.
    CHECK (std::abs (medianPitch (studio.getHeardAudio (moved)->sound, 0.3, 1.2) - 62.0f) < 0.25f);
    // The original recording's own edits as they were (undo points back at them).
    CHECK (std::abs (studio.getVariAudio ("lead.wav")->segments.front().shift - 1.0f) < 1.0e-4f);
}

TEST_CASE ("0.339.0: Hide All Automation folds every lane away", "[songkey338][automation]")
{
    Studio studio (false);
    const auto track = studio.getProject().tracks[0].id;
    studio.setAutomationOpen (track, true);
    REQUIRE (studio.isAutomationOpen (track));
    studio.hideAllAutomation();
    CHECK_FALSE (studio.isAutomationOpen (track));
    CHECK_FALSE (studio.getProject().masterAutomationOpen);
}
