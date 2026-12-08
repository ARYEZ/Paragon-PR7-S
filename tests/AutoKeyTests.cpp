// 0.328.0 (the owner asked: "like Auto-Tune Pro: set the key, the vocal fits into it"): ORACLE's AUTO KEY. The take is
// pulled onto a key's notes as it plays (engine/VariAudio.h's autoKeyCurve), no segment moved by hand.

#include <catch2/catch_test_macros.hpp>

#include "engine/Studio.h"
#include "engine/VariAudio.h"
#include "ui/Finish.h"
#include "ui/ParagonLookAndFeel.h"
#include "ui/VariAudioEditor.h"

#include <cmath>

using namespace pr7s;

namespace
{
    constexpr double rate = 48000.0;

    // An analysis made by hand: runs of frames at given pitches (0: unpitched), 5 ms each.
    PitchAnalysis framesOf (std::initializer_list<std::pair<double, float>> runs)
    {
        PitchAnalysis a;
        for (const auto& [seconds, midi] : runs)
            for (int f = 0; f < (int) std::lround (seconds / a.hopSeconds); ++f)
            {
                PitchFrame frame;
                frame.midi = midi;
                frame.clarity = midi > 0.0f ? 0.9f : 0.0f;
                frame.levelDb = midi > 0.0f ? -12.0f : -90.0f;
                a.frames.push_back (frame);
            }
        return a;
    }

    AutoKeySettings inKey (const Key& key, float retune = 0.0f)
    {
        AutoKeySettings s;
        s.scale = key.scale();
        s.retuneMs = retune;
        return s;
    }

    float heardAt (const PitchAnalysis& a, const std::vector<float>& curve, double seconds)
    {
        const auto f = (size_t) std::lround (seconds / a.hopSeconds);
        return a.frames[f].midi + curve[f];
    }

    // A sung note: a sawtooth-ish tone whose pitch follows `midiAt`.
    void addNote (juce::AudioBuffer<float>& b, double from, double to, std::function<double (double)> midiAt)
    {
        auto phase = 0.0;
        for (int i = (int) (from * rate); i < (int) (to * rate); ++i)
        {
            const auto t = i / rate - from;
            phase += 2.0 * juce::MathConstants<double>::pi * 440.0 * std::pow (2.0, (midiAt (t) - 69.0) / 12.0) / rate;
            auto v = 0.0;
            for (int k = 1; k <= 8; ++k)
                v += std::sin (k * phase) / k;
            const auto edge = juce::jmin (1.0, juce::jmin (t / 0.01, (to - from - t) / 0.01));
            b.addSample (0, i, (float) (0.3 * v * edge));
        }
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

    // A take sung a little off: 60.3 (C, sharp) for 0.6 s, then 63.4 (between Eb and E) for 0.6 s.
    juce::AudioBuffer<float> offTake()
    {
        juce::AudioBuffer<float> b (1, (int) (1.6 * rate));
        b.clear();
        addNote (b, 0.1, 0.7, [] (double) { return 60.3; });
        addNote (b, 0.8, 1.4, [] (double) { return 63.4; });
        return b;
    }

    float medianPitch (const PitchAnalysis& a, double from, double to)
    {
        std::vector<float> v;
        for (auto t = from; t < to; t += a.hopSeconds)
            if (const auto p = a.pitchAt (t); p > 0.0f)
                v.push_back (p);
        if (v.empty())
            return 0.0f;
        std::nth_element (v.begin(), v.begin() + (long) v.size() / 2, v.end());
        return v[v.size() / 2];
    }

    Key keyNamed (int pc, bool minor) { return Key::fromPitchClass (pc, minor); }
}

TEST_CASE ("0.328.0: AUTO KEY pulls each note onto the key's nearest note; chromatic onto the nearest semitone", "[autokey]")
{
    const auto a = framesOf ({ { 0.4, 60.3f }, { 0.1, 0.0f }, { 0.4, 63.4f } });
    const auto major = autoKeyCurve (a, {}, inKey (keyNamed (0, false)));
    REQUIRE (major.size() == a.frames.size());
    CHECK (std::abs (heardAt (a, major, 0.2) - 60.0f) < 0.01f);    // C
    CHECK (std::abs (heardAt (a, major, 0.7) - 64.0f) < 0.01f);    // E (Eb isn't in C major)
    CHECK (major[(size_t) std::lround (0.45 / a.hopSeconds)] == 0.0f);   // unpitched: untouched

    AutoKeySettings chromatic;
    for (int pc = 0; pc < 12; ++pc)
        chromatic.scale.push_back (pc);
    chromatic.retuneMs = 0.0f;
    const auto every = autoKeyCurve (a, {}, chromatic);
    CHECK (std::abs (heardAt (a, every, 0.7) - 63.0f) < 0.01f);    // Eb: the nearest semitone

    const auto minor = autoKeyCurve (a, {}, inKey (keyNamed (0, true)));
    CHECK (std::abs (heardAt (a, minor, 0.7) - 63.0f) < 0.01f);    // C minor holds Eb
}

TEST_CASE ("0.328.0: AUTO KEY's retune speed: at once at 0, gliding when slower; a note change switches at once", "[autokey]")
{
    // One run: 60.2 for 0.3 s, then a jump to 64.3.
    const auto a = framesOf ({ { 0.3, 60.2f }, { 0.4, 64.3f } });
    const auto hard = autoKeyCurve (a, {}, inKey (keyNamed (0, false), 0.0f));
    const auto soft = autoKeyCurve (a, {}, inKey (keyNamed (0, false), 200.0f));
    // Just after the jump: the hard setting is already on E, nothing of the old C left.
    CHECK (std::abs (heardAt (a, hard, 0.31) - 64.0f) < 0.01f);
    // The slow one is still on its way (its change from -0.2 to -0.3), and gets there.
    CHECK (std::abs (heardAt (a, soft, 0.31) - 64.0f) > 0.02f);
    CHECK (std::abs (heardAt (a, soft, 0.69) - 64.0f) < 0.02f);
}

TEST_CASE ("0.328.0: AUTO KEY's vibrato: kept by a slow retune, flattened by a fast one or NATURAL VIBRATO off; flex-tune leaves far notes", "[autokey]")
{
    // A held note at 62.0 (D) with a 5.5 Hz vibrato of 0.4 semitone.
    PitchAnalysis a;
    for (int f = 0; f < 200; ++f)
    {
        PitchFrame frame;
        frame.midi = 62.0f + 0.4f * (float) std::sin (2.0 * juce::MathConstants<double>::pi * 5.5 * f * a.hopSeconds);
        frame.clarity = 0.9f;
        a.frames.push_back (frame);
    }
    const auto swing = [&] (const std::vector<float>& curve)
    {
        auto low = 1.0e9f, high = -1.0e9f;
        for (size_t f = 60; f < 180; ++f)
            low = juce::jmin (low, a.frames[f].midi + curve[f]), high = juce::jmax (high, a.frames[f].midi + curve[f]);
        return high - low;
    };
    const auto key = keyNamed (0, false);
    CHECK (swing (autoKeyCurve (a, {}, inKey (key, 0.0f))) < 0.05f);   // hard: flat
    CHECK (swing (autoKeyCurve (a, {}, inKey (key, 400.0f))) > 0.5f);  // slow: the vibrato kept
    auto off = inKey (key, 400.0f);
    off.vibratoDb = -24.0f;
    CHECK (swing (autoKeyCurve (a, {}, off)) < 0.3f);
    auto wider = inKey (key, 400.0f);
    wider.vibratoDb = 6.0f;
    CHECK (swing (autoKeyCurve (a, {}, wider)) > swing (autoKeyCurve (a, {}, inKey (key, 400.0f))) + 0.2f);

    // FLEX-TUNE: a note held 0.45 off its key note is left alone at full flex, pulled at none.
    const auto bent = framesOf ({ { 0.4, 62.45f } });
    auto flexed = inKey (key, 0.0f);
    flexed.flexTune = 100.0f;
    CHECK (std::abs (heardAt (bent, autoKeyCurve (bent, {}, flexed), 0.2) - 62.45f) < 0.01f);
    CHECK (std::abs (heardAt (bent, autoKeyCurve (bent, {}, inKey (key, 0.0f)), 0.2) - 62.0f) < 0.01f);
}

TEST_CASE ("0.328.0: AUTO KEY tunes what the segments' edits leave", "[autokey]")
{
    const auto a = framesOf ({ { 0.4, 60.3f } });
    VariSegment s;
    s.start = 0.0;
    s.end = 0.4;
    s.pitch = 60.3f;
    s.shift = 1.8f;   // moved by hand to 62.1
    const auto curve = autoKeyCurve (a, { s }, inKey (keyNamed (0, false)));
    const auto edited = pitchChangeAt (s, a, 0.2);
    CHECK (std::abs (60.3f + edited + curve[40] - 62.0f) < 0.01f);   // onto D, from the moved note
}

TEST_CASE ("0.328.0: ORACLE's AUTO KEY heard: the song's key, its settings saved, undone, following a key change", "[autokey]")
{
    Studio studio (false);
    REQUIRE (juce::approximatelyEqual (studio.getEngine().getSampleRate(), rate));
    writeWav (studio.getAudioFolder().getChildFile ("off.wav"), offTake());
    const auto track = studio.addAudioTrack (false);
    Part clip;
    clip.length = 4.0;
    clip.audioFile = "off.wav";
    studio.addPart (track, clip);
    const auto partId = studio.getProject().findTrack (track)->parts.front().id;

    ParagonLookAndFeel lookAndFeel;
    juce::LookAndFeel::setDefaultLookAndFeel (&lookAndFeel);
    {
        VariAudioEditor editor (studio, partId);
        editor.setSize (1400, 900);
        CHECK (studio.getVariAudio ("off.wav") == nullptr);
        editor.setAutoKeyOn (true);   // (finds the notes first)
        REQUIRE (studio.getVariAudio ("off.wav") != nullptr);
        CHECK (studio.getVariAudio ("off.wav")->autoKey.on);
        CHECK (editor.getAutoKeyOnKey().getButtonText() == "AUTO KEY: ON");
        CHECK (editor.getAutoKeyBox().getText().startsWith ("SONG KEY ("));

        // The song's key (no chord track: the pads' C major): C and E heard.
        const auto heard = studio.getHeardAudio ("off.wav");
        REQUIRE (heard != nullptr);
        REQUIRE (heard != studio.getAudio ("off.wav"));
        const auto found = analysePitch (heard->sound, rate);
        CHECK (std::abs (medianPitch (found, 0.25, 0.6) - 60.0f) < 0.12f);
        CHECK (std::abs (medianPitch (found, 0.95, 1.3) - 64.0f) < 0.12f);

        // A key chosen in the box: C minor (Eb).
        editor.getAutoKeyBox().setSelectedId (10 + (int) (std::find (Key::all().begin(), Key::all().end(), keyNamed (0, true)) - Key::all().begin()), juce::sendNotificationSync);
        CHECK (studio.getVariAudio ("off.wav")->autoKey.key >= 0);
        const auto minor = analysePitch (studio.getHeardAudio ("off.wav")->sound, rate);
        CHECK (std::abs (medianPitch (minor, 0.95, 1.3) - 63.0f) < 0.12f);

        // A slider: one undo step on release.
        editor.getRetuneSpeed().setValue (100.0, juce::sendNotificationSync);
        CHECK (juce::approximatelyEqual (studio.getVariAudio ("off.wav")->autoKey.retuneMs, 100.0f));
        studio.undo();
        REQUIRE (studio.getVariAudio ("off.wav") != nullptr);
        CHECK (juce::approximatelyEqual (studio.getVariAudio ("off.wav")->autoKey.retuneMs, 20.0f));
        studio.undo();
        REQUIRE (studio.getVariAudio ("off.wav") != nullptr);
        CHECK (studio.getVariAudio ("off.wav")->autoKey.key == Project::VariAudio::AutoKey::autoKeySong);
        studio.redo();
        studio.redo();

        // Saved and opened again.
        const auto file = studio.getAudioFolder().getSiblingFile ("autokey.pr7s");
        REQUIRE (studio.save (file));
        Studio again (false);
        juce::String problems;
        REQUIRE (again.open (file, problems));
        REQUIRE (again.getVariAudio ("off.wav") != nullptr);
        CHECK (again.getVariAudio ("off.wav")->autoKey.on);
        CHECK (again.getVariAudio ("off.wav")->autoKey == studio.getVariAudio ("off.wav")->autoKey);
        file.deleteFile();

        // Off: the recording itself again.
        editor.setAutoKeyOn (false);
        CHECK (studio.getHeardAudio ("off.wav") == studio.getAudio ("off.wav"));
    }
    juce::LookAndFeel::setDefaultLookAndFeel (nullptr);
}

TEST_CASE ("0.328.0: AUTO KEY on the song's key follows the chord track's key", "[autokey]")
{
    Studio studio (false);
    writeWav (studio.getAudioFolder().getChildFile ("off.wav"), offTake());
    const auto track = studio.addAudioTrack (false);
    Part clip;
    clip.length = 4.0;
    clip.audioFile = "off.wav";
    studio.addPart (track, clip);
    REQUIRE (studio.editVariAudio ("off.wav"));
    auto k = studio.getVariAudio ("off.wav")->autoKey;
    k.on = true;
    k.retuneMs = 0.0f;
    studio.setVariAutoKey ("off.wav", k);
    CHECK (studio.autoKeyOf ("off.wav") == studio.chordTrackKeyAt (0.0));
    const auto before = studio.getHeardAudio ("off.wav");

    studio.addChordTrack();
    studio.setScaleEvents ({ ScaleEvent { 0.0, keyNamed (0, true) } });   // C minor from the start
    REQUIRE (studio.autoKeyOf ("off.wav").has_value());
    CHECK (*studio.autoKeyOf ("off.wav") == keyNamed (0, true));
    const auto after = studio.getHeardAudio ("off.wav");
    REQUIRE (after != before);
    CHECK (std::abs (medianPitch (analysePitch (after->sound, rate), 0.95, 1.3) - 63.0f) < 0.12f);
}

TEST_CASE ("Snapshot: ORACLE with AUTO KEY on", "[.][snapshot-autokey]")
{
    const auto path = juce::SystemStats::getEnvironmentVariable ("PARAGON_SNAPSHOT", "autokey.png");
    const auto finish = juce::SystemStats::getEnvironmentVariable ("PARAGON_SNAPSHOT_FINISH", {});
    Finish::set (finish == "black" ? Finish::Type::pearlBlack : finish == "neon" ? Finish::Type::pearlWhiteNeon : Finish::Type::pearlWhite, false);
    ParagonLookAndFeel lookAndFeel;
    juce::LookAndFeel::setDefaultLookAndFeel (&lookAndFeel);
    {
        Studio studio (false);
        juce::AudioBuffer<float> b (1, (int) (2.4 * rate));
        b.clear();
        addNote (b, 0.1, 0.9, [] (double t) { return 60.35 + 0.35 * std::sin (2.0 * juce::MathConstants<double>::pi * 5.5 * t); });
        addNote (b, 1.0, 1.6, [] (double t) { return 63.4 + 0.15 * t; });
        addNote (b, 1.7, 2.3, [] (double) { return 66.6; });
        writeWav (studio.getAudioFolder().getChildFile ("take.wav"), b);
        const auto track = studio.addAudioTrack (false);
        Part clip;
        clip.length = 5.0;
        clip.audioFile = "take.wav";
        studio.addPart (track, clip);
        const auto partId = studio.getProject().findTrack (track)->parts.front().id;
        VariAudioEditor editor (studio, partId);
        editor.setSize (1400, 900);
        editor.setAutoKeyOn (true);
        editor.fitView();
        const auto image = editor.createComponentSnapshot (editor.getLocalBounds(), true, 1.0f);
        juce::File (path).deleteFile();
        juce::FileOutputStream out { juce::File (path) };
        juce::PNGImageFormat().writeImageToStream (image, out);
    }
    juce::LookAndFeel::setDefaultLookAndFeel (nullptr);
}
