#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include "TestHelpers.h"
#include "engine/Studio.h"
#include "engine/AudioImport.h"
#include "ui/AudioImportPage.h"
#include "ui/ParagonLookAndFeel.h"

using Catch::Matchers::WithinAbs;
using namespace pr7s;

namespace
{
    // A sine at `hz` (left) and half as loud (right), with what the file says about itself.
    juce::File writeTone (const juce::File& file, double rate, int channels, double seconds, double hz, int bits = 16,
                          const juce::StringPairArray& metadata = {})
    {
        file.deleteFile();
        std::unique_ptr<juce::OutputStream> stream (file.createOutputStream());
        std::unordered_map<juce::String, juce::String> values;
        for (const auto& key : metadata.getAllKeys())
            values[key] = metadata[key];
        auto options = juce::AudioFormatWriterOptions{}.withSampleRate (rate).withNumChannels (channels).withBitsPerSample (bits)
                                                         .withMetadataValues (values);
        if (bits == 32)
            options = options.withSampleFormat (juce::AudioFormatWriterOptions::SampleFormat::floatingPoint);
        auto writer = juce::WavAudioFormat().createWriterFor (stream, options);
        REQUIRE (writer != nullptr);
        const auto samples = (int) (rate * seconds);
        juce::AudioBuffer<float> buffer (channels, samples);
        for (int c = 0; c < channels; ++c)
            for (int i = 0; i < samples; ++i)
                buffer.setSample (c, i, (c == 0 ? 0.5f : 0.25f) * (float) std::sin (juce::MathConstants<double>::twoPi * hz * i / rate));
        writer->writeFromAudioSampleBuffer (buffer, 0, samples);
        return file;
    }

    struct Read { double rate = 0.0; int bits = 0; int channels = 0; juce::AudioBuffer<float> sound; };
    Read readBack (const juce::File& file)
    {
        juce::AudioFormatManager formats;
        formats.registerBasicFormats();
        std::unique_ptr<juce::AudioFormatReader> reader (formats.createReaderFor (file));
        REQUIRE (reader != nullptr);
        Read r;
        r.rate = reader->sampleRate;
        r.bits = bitsOf (*reader);
        r.channels = (int) reader->numChannels;
        r.sound.setSize ((int) reader->numChannels, (int) reader->lengthInSamples);
        reader->read (&r.sound, 0, (int) reader->lengthInSamples, 0, true, true);
        return r;
    }

    double frequencyOf (const juce::AudioBuffer<float>& sound, double rate)
    {
        // Upward zero crossings over the middle, away from the edges.
        const auto from = sound.getNumSamples() / 4, to = sound.getNumSamples() * 3 / 4;
        int crossings = 0, first = -1, last = -1;
        for (int i = from + 1; i < to; ++i)
            if (sound.getSample (0, i - 1) < 0.0f && sound.getSample (0, i) >= 0.0f)
            {
                if (first < 0)
                    first = i;
                last = i;
                ++crossings;
            }
        return crossings > 1 ? (crossings - 1) * rate / (last - first) : 0.0;
    }
}

TEST_CASE ("0.346.0: the sample-rate converter keeps the pitch, the length and the level", "[audioimport]")
{
    for (const auto [from, to] : { std::pair { 48000.0, 44100.0 }, std::pair { 44100.0, 48000.0 }, std::pair { 96000.0, 44100.0 } })
    {
        const auto seconds = 1.0;
        juce::AudioBuffer<float> sound (1, (int) (from * seconds));
        for (int i = 0; i < sound.getNumSamples(); ++i)
            sound.setSample (0, i, 0.5f * (float) std::sin (juce::MathConstants<double>::twoPi * 1000.0 * i / from));
        const auto out = convertRate (sound, from, to);
        CHECK (out.getNumSamples() == (int) std::llround (to * seconds));
        CHECK_THAT (frequencyOf (out, to), WithinAbs (1000.0, 1.0));
        auto peak = 0.0f;
        for (int i = out.getNumSamples() / 4; i < out.getNumSamples() * 3 / 4; ++i)
            peak = juce::jmax (peak, std::abs (out.getSample (0, i)));
        CHECK_THAT (peak, WithinAbs (0.5f, 0.005f));
    }
    // Something over the new Nyquist (21 kHz from 48 to 44.1 kHz) is taken out, not folded back.
    juce::AudioBuffer<float> high (1, 48000);
    for (int i = 0; i < 48000; ++i)
        high.setSample (0, i, 0.5f * (float) std::sin (juce::MathConstants<double>::twoPi * 23000.0 * i / 48000.0));
    const auto out = convertRate (high, 48000.0, 44100.0);
    auto peak = 0.0f;
    for (int i = 11025; i < 33075; ++i)
        peak = juce::jmax (peak, std::abs (out.getSample (0, i)));
    CHECK (peak < 0.01f);
}

TEST_CASE ("0.346.0: the options round trip, and the split names", "[audioimport]")
{
    AudioImportOptions o;
    o.copyToFolder = false;
    o.convertBits = false;
    o.splitChannels = true;
    o.nameFormat = 3;
    o.guessTempo = true;
    CHECK (AudioImportOptions::fromString (o.toString()) == o);
    CHECK (AudioImportOptions::fromString ({}) == AudioImportOptions {});
    CHECK (splitName ("Vocal", 0, false) == "Vocal-L");
    CHECK (splitName ("Vocal", 1, true) == "Vocal_R");
    CHECK (splitName ("Vocal", 4, true) == "Vocal Right");
}

TEST_CASE ("0.346.0: audio from outside the MediaBay goes in at the song's sample rate and bit depth; only a loop with its tempo inside follows the song", "[audioimport][import][audio]")
{
    Studio studio (false);
    const auto songRate = studio.getImportSampleRate();
    const auto otherRate = juce::approximatelyEqual (songRate, 48000.0) ? 44100.0 : 48000.0;
    const auto from = juce::File::createTempFile ("pr7s-import346");
    from.createDirectory();
    const auto vocal = writeTone (from.getChildFile ("Vocal.wav"), otherRate, 2, 2.0, 440.0, 16);
    juce::StringPairArray acid;
    acid.set (juce::WavAudioFormat::acidTempo, "120");
    acid.set (juce::WavAudioFormat::acidBeats, "8");
    acid.set (juce::WavAudioFormat::acidOneShot, "0");
    const auto loop = writeTone (from.getChildFile ("Loop 120.wav"), songRate, 2, 4.0, 220.0, 24, acid);
    const auto floatFile = writeTone (from.getChildFile ("Float.wav"), songRate, 1, 1.0, 330.0, 32);
    studio.setTempo (100.0);
    const auto spb = 60.0 / 100.0;

    AudioImportOptions cubaseLike;   // (the defaults: copied, converted, loops with a tempo inside follow)
    juce::String error;

    SECTION ("Converted to the song's rate and 24-bit; the pitch and the length kept; a vocal keeps its own speed")
    {
        const auto track = studio.importAudio ({ vocal }, 0, 0.0, error, true, false, &cubaseLike);
        REQUIRE (track != 0);
        const auto& clip = studio.getProject().findTrack (track)->parts.at (0);
        CHECK (! clip.isWarped());
        CHECK_THAT (clip.length * spb, WithinAbs (2.0, 0.001));
        const auto copy = readBack (studio.getAudioFolder().getChildFile (clip.audioFile));
        CHECK (copy.rate == songRate);
        CHECK (copy.bits == 24);
        CHECK (copy.channels == 2);
        CHECK_THAT (copy.sound.getNumSamples() / copy.rate, WithinAbs (2.0, 0.001));
        CHECK_THAT (frequencyOf (copy.sound, copy.rate), WithinAbs (440.0, 0.5));
        CHECK (vocal.existsAsFile());   // (the original left where it was)
    }

    SECTION ("Converting off: copied as it is")
    {
        auto keep = cubaseLike;
        keep.convertRate = keep.convertBits = false;
        const auto track = studio.importAudio ({ vocal }, 0, 0.0, error, true, false, &keep);
        const auto& clip = studio.getProject().findTrack (track)->parts.at (0);
        const auto copy = studio.getAudioFolder().getChildFile (clip.audioFile);
        CHECK (copy.hasIdenticalContentTo (vocal));
    }

    SECTION ("Only the bit depth: a 32-bit float file at the song's rate becomes 24-bit")
    {
        const auto track = studio.importAudio ({ floatFile }, 0, 0.0, error, true, false, &cubaseLike);
        const auto& clip = studio.getProject().findTrack (track)->parts.at (0);
        const auto copy = readBack (studio.getAudioFolder().getChildFile (clip.audioFile));
        CHECK (copy.bits == 24);
        CHECK (copy.rate == songRate);
    }

    SECTION ("Not copied: the clip plays the file where it is")
    {
        auto external = cubaseLike;
        external.copyToFolder = false;
        external.convertRate = external.convertBits = false;
        const auto track = studio.importAudio ({ vocal }, 0, 0.0, error, true, false, &external);
        const auto& clip = studio.getProject().findTrack (track)->parts.at (0);
        CHECK (clip.audioFile == vocal.getFullPathName());
        REQUIRE (studio.getAudio (clip.audioFile) != nullptr);
        CHECK_THAT (studio.getAudio (clip.audioFile)->seconds(), WithinAbs (2.0, 0.01));
    }

    SECTION ("A loop with ACID tempo inside: 8 beats over the song's 100 BPM, warped; with the switch off, its own speed")
    {
        const auto track = studio.importAudio ({ loop }, 0, 0.0, error, true, false, &cubaseLike);
        const auto& clip = studio.getProject().findTrack (track)->parts.at (0);
        CHECK (clip.isWarped());
        CHECK_THAT (clip.length, WithinAbs (8.0, 1.0e-9));
        auto off = cubaseLike;
        off.followTempo = false;
        const auto plain = studio.importAudio ({ loop }, 0, 0.0, error, true, false, &off);
        const auto& asIs = studio.getProject().findTrack (plain)->parts.at (0);
        CHECK (! asIs.isWarped());
        CHECK_THAT (asIs.length * spb, WithinAbs (4.0, 0.001));
    }

    SECTION ("Split channels: a mono file and a mono track per side, named by the name format")
    {
        auto split = cubaseLike;
        split.splitChannels = true;
        split.nameFormat = 0;
        const auto before = studio.getProject().tracks.size();
        studio.importAudio ({ vocal }, 0, 0.0, error, true, false, &split);
        REQUIRE (studio.getProject().tracks.size() == before + 2);
        const auto& left = studio.getProject().tracks[before];
        const auto& right = studio.getProject().tracks[before + 1];
        CHECK (left.name == "Vocal-L");
        CHECK (right.name == "Vocal-R");
        CHECK (! left.stereoInput);
        const auto l = readBack (studio.getAudioFolder().getChildFile (left.parts.at (0).audioFile));
        const auto r = readBack (studio.getAudioFolder().getChildFile (right.parts.at (0).audioFile));
        CHECK (l.channels == 1);
        CHECK (r.channels == 1);
        auto lp = 0.0f, rp = 0.0f;
        for (int i = 1000; i < 20000; ++i)
            lp = juce::jmax (lp, std::abs (l.sound.getSample (0, i))), rp = juce::jmax (rp, std::abs (r.sound.getSample (0, i)));
        CHECK_THAT (lp, WithinAbs (0.5f, 0.01f));
        CHECK_THAT (rp, WithinAbs (0.25f, 0.01f));
    }

    from.deleteRecursively();
}

TEST_CASE ("0.346.0: the Import Options box shows what the files are and keeps its choices", "[audioimport][ui]")
{
    Studio studio (false);
    const auto from = juce::File::createTempFile ("pr7s-import346ui");
    from.createDirectory();
    juce::StringPairArray acid;
    acid.set (juce::WavAudioFormat::acidTempo, "120");
    acid.set (juce::WavAudioFormat::acidBeats, "8");
    const auto loop = writeTone (from.getChildFile ("Loop.wav"), 48000.0, 2, 4.0, 220.0, 24, acid);
    const auto vocal = writeTone (from.getChildFile ("Vocal.wav"), 48000.0, 1, 1.0, 440.0, 16);
    studio.setAskOnAudioImport (true);

    AudioImportPage page (studio, { loop, vocal });
    CHECK (page.getInfoText().contains ("A LOOP: 8 BEATS AT 120.0 BPM"));
    CHECK (page.getInfoText().contains ("VOCAL.WAV: 48 KHZ, 16-BIT, MONO, NO TEMPO INSIDE IT"));
    auto o = page.getOptions();
    o.splitChannels = true;
    o.convertBits = false;
    page.setOptions (o);
    CHECK (page.nameBox.isEnabled());
    page.askKey.setToggleState (true, juce::dontSendNotification);   // DON'T ASK AGAIN
    std::optional<AudioImportOptions> imported;
    page.onImport = [&imported] (const AudioImportOptions& chosen) { imported = chosen; };
    page.okKey.onClick();
    REQUIRE (imported);
    CHECK (*imported == o);
    CHECK (studio.getAudioImportOptions() == o);
    CHECK (! studio.getAskOnAudioImport());

    AudioImportPage settingsPage (studio, {}, true);
    CHECK (settingsPage.okKey.getButtonText() == "SAVE");
    CHECK (! settingsPage.askKey.getToggleState());
    settingsPage.askKey.setToggleState (true, juce::dontSendNotification);
    settingsPage.accept();
    CHECK (studio.getAskOnAudioImport());
    from.deleteRecursively();
}

TEST_CASE ("0.346.0 picture: the Import Options box", "[.][snapshot-audioimport]")
{
    Studio studio (false);
    ParagonLookAndFeel look;
    juce::LookAndFeel::setDefaultLookAndFeel (&look);
    const auto from = juce::File::createTempFile ("pr7s-import346pic");
    from.createDirectory();
    juce::StringPairArray acid;
    acid.set (juce::WavAudioFormat::acidTempo, "120");
    acid.set (juce::WavAudioFormat::acidBeats, "8");
    const auto loop = writeTone (from.getChildFile ("Drum Loop 120.wav"), 48000.0, 2, 4.0, 220.0, 24, acid);
    const auto vocal = writeTone (from.getChildFile ("Lead Vocal.wav"), 48000.0, 1, 1.0, 440.0, 16);
    const auto which = juce::SystemStats::getEnvironmentVariable ("PARAGON_SNAPSHOT_AUDIOIMPORT", {});
    const auto files = which == "tempo" ? juce::Array<juce::File> { vocal } : juce::Array<juce::File> { vocal, loop };
    AudioImportPage page (studio, files, which == "settings");
    page.setOptions ({});   // (as the studio starts: copied, converted, loops fitted)
    if (which == "tempo")
        page.setFileTempo (130.0);
    const auto image = page.createComponentSnapshot (page.getLocalBounds(), true, 2.0f);
    const auto out = juce::File (juce::SystemStats::getEnvironmentVariable ("PARAGON_SNAPSHOT", "audioimport.png"));
    out.deleteFile();
    juce::FileOutputStream stream (out);
    juce::PNGImageFormat().writeImageToStream (image, stream);
    juce::LookAndFeel::setDefaultLookAndFeel (nullptr);
    from.deleteRecursively();
}

TEST_CASE ("0.347.0: THIS FILE'S TEMPO fits a vocal recorded at 130 to a song at 120, pitch kept", "[audioimport][import][audio]")
{
    Studio studio (false);
    const auto songRate = studio.getImportSampleRate();
    const auto from = juce::File::createTempFile ("pr7s-import347");
    from.createDirectory();
    // Eight bars of 4/4 at 130 BPM: 32 beats in 14.77 s, no tempo inside the file.
    const auto seconds = 32.0 * 60.0 / 130.0;
    const auto vocal = writeTone (from.getChildFile ("Lead Vocal.wav"), songRate, 1, seconds, 440.0, 24);
    studio.setTempo (120.0);

    AudioImportOptions o;
    juce::String error;
    SECTION ("Typed: 32 beats long in the song, warped from its whole recording")
    {
        o.fileBpm = 130.0;
        const auto track = studio.importAudio ({ vocal }, 0, 0.0, error, true, false, &o);
        REQUIRE (track != 0);
        const auto& clip = studio.getProject().findTrack (track)->parts.at (0);
        CHECK (clip.isWarped());
        CHECK_THAT (clip.length, WithinAbs (32.0, 1.0e-4));
        REQUIRE (clip.warp.size() == 2);
        CHECK_THAT (clip.warp.back().seconds, WithinAbs (seconds, 1.0e-3));
        // At 120 it now lasts 16 s: the same eight bars as the song.
        CHECK_THAT (studio.getProject().tempoMap().secondsAt (clip.end()), WithinAbs (16.0, 1.0e-4));
        // What it plays is the same note (the stretcher keeps the pitch).
        if (const auto sound = studio.getWarpedSound (clip, studio.getProject().tempoMap()))
            CHECK_THAT (frequencyOf (*sound, studio.getAudio (clip.audioFile)->sampleRate), WithinAbs (440.0, 3.0));
    }
    SECTION ("Empty: as recorded, at its own speed")
    {
        const auto track = studio.importAudio ({ vocal }, 0, 0.0, error, true, false, &o);
        const auto& clip = studio.getProject().findTrack (track)->parts.at (0);
        CHECK (! clip.isWarped());
        CHECK_THAT (studio.getProject().tempoMap().secondsAt (clip.end()), WithinAbs (seconds, 1.0e-3));
    }
    SECTION ("The box reads it, and the tempo is never kept for the next import")
    {
        AudioImportPage page (studio, { vocal });
        CHECK (page.tempoBox.isVisible());
        CHECK (page.getOptions().fileBpm == 0.0);
        page.setFileTempo (130.0);
        CHECK (page.getOptions().fileBpm == 130.0);
        page.accept();
        CHECK (studio.getAudioImportOptions().fileBpm == 0.0);
        page.setFileTempo (5.0);   // (not a tempo: as recorded)
        CHECK (page.getOptions().fileBpm == 0.0);
        AudioImportPage settings (studio, {}, true);
        CHECK (! settings.tempoBox.isVisible());
    }
    from.deleteRecursively();
}
