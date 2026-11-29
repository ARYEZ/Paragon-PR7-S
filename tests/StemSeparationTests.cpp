// 0.277.0 (the owner asked: the cleanest stems a stereo mix can give, for ORACLE's MIDI): stem separation.
// The models themselves are too big for the tests (1.2 GB): tests/data/stems holds stand-ins of a few hundred
// bytes with the real models' inputs and outputs (vocals: a mask of 0.5; Demucs and SCNet: each source a quarter
// of what came in), so every STFT, piece, weight and sum the real chain goes through is checked exactly.
// With the real models: "[.stemsreal]" (PARAGON_STEM_MODELS, PARAGON_STEM_SONG, PARAGON_STEM_REF: a folder of
// the Python reference's stems, tools/stem-models/reference_chain.py) prints how close the two are.

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include "engine/StemSeparator.h"
#include "engine/Studio.h"
#include "ui/Finish.h"
#include "ui/ParagonLookAndFeel.h"
#include "ui/StemsPage.h"

#include <cmath>
#include <random>

using Catch::Matchers::WithinAbs;
using namespace pr7s;

namespace
{
    juce::File stubModels() { return juce::File (PR7S_TEST_DATA).getChildFile ("stems"); }

    void useTestRuntime() { StemRuntime::setLibraryForTests (juce::File (PR7S_ORT_LIBRARY)); }

    // A stereo test sound: tones and a little noise, the sides different (`clean`: tones only, no DC: the
    // vocal model's DC bin is always zeroed, as its own code does, so a mix with DC wouldn't come back half).
    juce::AudioBuffer<float> testSound (int samples, bool clean = false)
    {
        juce::AudioBuffer<float> b (2, samples);
        std::mt19937 random (7);
        std::normal_distribution<float> noise (0.0f, 0.02f);
        for (int i = 0; i < samples; ++i)
        {
            const auto t = i / 44100.0;
            const auto n0 = noise (random), n1 = noise (random);
            b.setSample (0, i, (float) (0.3 * std::sin (2 * juce::MathConstants<double>::pi * 220.0 * t)) + (clean ? 0.0f : n0));
            b.setSample (1, i, (float) (0.2 * std::sin (2 * juce::MathConstants<double>::pi * 331.0 * t + 1.0)) + (clean ? 0.0f : n1 + 0.05f));
        }
        return b;
    }

    double rmsDifference (const float* a, const float* b, int n)
    {
        double sum = 0.0;
        for (int i = 0; i < n; ++i)
            sum += ((double) a[i] - b[i]) * ((double) a[i] - b[i]);
        return std::sqrt (sum / juce::jmax (1, n));
    }
}

TEST_CASE ("0.277.0: the STFT gives back what went in, as torch.stft / torch.istft", "[stems]")
{
    const auto sound = testSound (44100);
    for (const auto& [nfft, hop, normalized, hann] : { std::tuple { 2048, 441, false, true }, std::tuple { 4096, 1024, true, true },
                                                       std::tuple { 4096, 1024, true, false } })
    {
        const auto s = stft (sound.getReadPointer (0), sound.getNumSamples(), nfft, hop, normalized, hann);
        CHECK (s.bins == nfft / 2 + 1);
        CHECK (s.frames == 1 + sound.getNumSamples() / hop);
        const auto back = istft (s, nfft, hop, normalized, sound.getNumSamples(), hann);
        CHECK (rmsDifference (back.data(), sound.getReadPointer (0), sound.getNumSamples()) < 1.0e-5);
    }
    // One bin against the DFT written out: frame 10 (centred: samples 10 x hop - nfft/2 on), bin 5.
    const int nfft = 2048, hop = 441, frame = 10, bin = 5;
    const auto s = stft (sound.getReadPointer (0), sound.getNumSamples(), nfft, hop, true);
    double re = 0.0, im = 0.0;
    for (int i = 0; i < nfft; ++i)
    {
        const auto w = 0.5 - 0.5 * std::cos (2.0 * juce::MathConstants<double>::pi * i / nfft);
        const auto x = sound.getSample (0, frame * hop - nfft / 2 + i) * w;
        re += x * std::cos (2.0 * juce::MathConstants<double>::pi * bin * i / nfft);
        im -= x * std::sin (2.0 * juce::MathConstants<double>::pi * bin * i / nfft);
    }
    CHECK_THAT (s.at (frame, bin)[0], WithinAbs (re / std::sqrt ((double) nfft), 1.0e-4));
    CHECK_THAT (s.at (frame, bin)[1], WithinAbs (im / std::sqrt ((double) nfft), 1.0e-4));
}

TEST_CASE ("0.277.0: the chain through stand-in models: every piece, STFT and sum as the real chain's", "[stems]")
{
    useTestRuntime();
    REQUIRE (StemRuntime::isAvailable());
    CHECK (StemRuntime::describe().contains ("1.24"));
    // Over two of every model's pieces (the longest is SCNet's 11 s), and not a whole number of them.
    const auto sound = testSound (44100 * 20 + 1234, true);
    for (const auto best : { false, true })
    {
        StemOptions options;
        options.best = best;
        StemResult result;
        double last = -1.0;
        auto rising = true;
        REQUIRE (separateStems (sound, stubModels(), options, [&] (double done, const juce::String&)
        {
            rising = rising && done >= last;
            last = done;
            return true;
        }, result));
        CHECK (rising);
        CHECK_THAT (last, WithinAbs (1.0, 1.0e-9));
        const auto n = sound.getNumSamples();
        for (int c = 0; c < 2; ++c)
        {
            const auto* mix = sound.getReadPointer (c);
            std::vector<float> half ((size_t) n), quarterPlus ((size_t) n), bassWanted ((size_t) n), sum ((size_t) n);
            double mean = 0.0;   // Demucs normalises by the mono rest's mean: its stand-in gives back a quarter round it
            for (int i = 0; i < n; ++i)
                mean += 0.25 * ((double) sound.getSample (0, i) + sound.getSample (1, i));
            mean /= n;
            for (int i = 0; i < n; ++i)
            {
                half[(size_t) i] = 0.5f * mix[i];
                // drums = 0.7 x SCNet's (a quarter of the rest) + 0.3 x Demucs's (a quarter round the mean)
                quarterPlus[(size_t) i] = (float) (0.25 * half[(size_t) i] + 0.3 * 0.75 * mean);
                bassWanted[(size_t) i] = (float) (0.25 * half[(size_t) i] + 0.5 * 0.75 * mean);   // bass: half each
                sum[(size_t) i] = result.stems[0].getSample (c, i) + result.stems[1].getSample (c, i)
                                  + result.stems[2].getSample (c, i) + result.stems[3].getSample (c, i);
            }
            // (Within 3e-4, 60 dB under the tones: the vocal model's DC bin, zeroed as its own code does, takes a
            // sliver of every tone through the window and of the sound's two ends. A mix-up of pieces, bins or
            // channels comes out near 0.1.)
            CHECK (rmsDifference (result.stems[(size_t) Stem::vocals].getReadPointer (c), half.data(), n) < 3.0e-4);
            CHECK (rmsDifference (result.stems[(size_t) Stem::drums].getReadPointer (c), quarterPlus.data(), n) < 3.0e-4);
            CHECK (rmsDifference (result.stems[(size_t) Stem::bass].getReadPointer (c), bassWanted.data(), n) < 3.0e-4);
            // The four add up to the mix, exactly as far as floats go.
            CHECK (rmsDifference (sum.data(), mix, n) < 1.0e-6);
        }
    }

    // Cancelled: stops, says so.
    StemResult stopped;
    CHECK_FALSE (separateStems (sound, stubModels(), {}, [] (double done, const juce::String&) { return done < 0.3; }, stopped));
    CHECK (stopped.error == "Cancelled.");
    // A folder without the models: says which.
    StemResult none;
    CHECK_FALSE (separateStems (sound, juce::File::getSpecialLocation (juce::File::tempDirectory), {}, [] (double, const juce::String&) { return true; }, none));
    CHECK (none.error.contains ("bs_roformer_vocals.onnx"));
    CHECK (missingStemModels (stubModels()).empty());
}

TEST_CASE ("0.277.0: Separate Stems on an event: four stem tracks in a folder under it, the event muted", "[stems]")
{
    useTestRuntime();
    Studio studio (false);
    studio.setStemModelFolderForTests (stubModels());
    const auto trackId = studio.addAudioTrack (true);
    studio.renameTrack (trackId, "Song");
    auto folder = studio.getAudioFolder();
    folder.createDirectory();
    const auto file = folder.getChildFile ("song mix.wav");
    {
        const auto sound = testSound (44100 * 12);
        std::unique_ptr<juce::OutputStream> stream (file.createOutputStream());
        auto writer = juce::WavAudioFormat().createWriterFor (stream, juce::AudioFormatWriterOptions{}.withSampleRate (44100.0).withNumChannels (2)
                                                                           .withBitsPerSample (32)
                                                                           .withSampleFormat (juce::AudioFormatWriterOptions::SampleFormat::floatingPoint));
        REQUIRE (writer != nullptr);
        writer->writeFromAudioSampleBuffer (sound, 0, sound.getNumSamples());
    }
    Part clip;
    clip.name = "Song mix";
    clip.audioFile = file.getFileName();
    clip.start = 4.0;
    clip.length = 16.0;   // 8 s at 120
    studio.addPart (trackId, clip);
    const auto partId = studio.getProject().findTrack (trackId)->parts[0].id;

    juce::String error;
    const auto ids = studio.separateStems (partId, {}, error);
    INFO (error);
    REQUIRE (ids.size() == 5);
    const auto& tracks = studio.getProject().tracks;
    // Straight under the event's track: the folder, then Vocals, Drums, Bass, Other in it.
    int at = -1;
    for (int i = 0; i < (int) tracks.size(); ++i)
        if (tracks[(size_t) i].id == trackId)
            at = i;
    REQUIRE (at >= 0);
    REQUIRE ((int) tracks.size() >= at + 6);
    CHECK (tracks[(size_t) at + 1].id == ids[0]);
    CHECK (tracks[(size_t) at + 1].isFolder());
    CHECK (tracks[(size_t) at + 1].name == "Song mix STEMS");
    const char* names[] { "Vocals", "Drums", "Bass", "Other" };
    for (int s = 0; s < 4; ++s)
    {
        const auto& t = tracks[(size_t) at + 2 + (size_t) s];
        CHECK (t.id == ids[(size_t) s + 1]);
        CHECK (t.name == names[s]);
        CHECK (t.folder == ids[0]);
        CHECK (t.isAudio());
        REQUIRE (t.parts.size() == 1);
        CHECK (t.parts[0].start == 4.0);
        CHECK (t.parts[0].length == 16.0);
        CHECK (folder.getChildFile (t.parts[0].audioFile).existsAsFile());
        CHECK (t.parts[0].audioFile.startsWith (juce::String ("Song mix ") + names[s]));
        // 8 s at 44.1 kHz, the vocals stand-in half the event.
        const auto data = studio.getHeardAudio (t.parts[0].audioFile);
        REQUIRE (data != nullptr);
        CHECK (std::abs (data->seconds() - 8.0) < 0.01);
    }
    CHECK (studio.getProject().findTrack (trackId)->parts[0].muted);

    // A MIDI part, or one gone: refused, nothing made.
    const auto count = tracks.size();
    CHECK (studio.separateStems (987654, {}, error).empty());
    CHECK (studio.getProject().tracks.size() == count);
    folder.deleteRecursively();
}

TEST_CASE ("0.277.0: the real models against the Python reference (set PARAGON_STEM_MODELS, _SONG, _REF)", "[.stemsreal]")
{
    useTestRuntime();
    const auto models = juce::SystemStats::getEnvironmentVariable ("PARAGON_STEM_MODELS", {});
    const auto song = juce::SystemStats::getEnvironmentVariable ("PARAGON_STEM_SONG", {});
    const auto ref = juce::SystemStats::getEnvironmentVariable ("PARAGON_STEM_REF", {});
    REQUIRE (models.isNotEmpty());
    juce::AudioFormatManager formats;
    formats.registerBasicFormats();
    const auto read = [&] (const juce::File& f)
    {
        std::unique_ptr<juce::AudioFormatReader> r (formats.createReaderFor (f));
        juce::AudioBuffer<float> b ((int) r->numChannels, (int) r->lengthInSamples);
        r->read (&b, 0, b.getNumSamples(), 0, true, true);
        return b;
    };
    const auto mix = read (juce::File (song));
    StemOptions options;
    options.best = juce::SystemStats::getEnvironmentVariable ("PARAGON_STEM_BEST", "0") == "1";
    StemResult result;
    const auto start = juce::Time::getMillisecondCounterHiRes();
    const auto separated = separateStems (mix, juce::File (models), options, [] (double d, const juce::String& what)
    {
        std::printf ("  %3d%% %s\r", (int) (d * 100), what.toRawUTF8());
        std::fflush (stdout);
        return true;
    }, result);
    INFO (result.error);
    REQUIRE (separated);
    std::printf ("\nseparated in %.1f s on %s\n", (juce::Time::getMillisecondCounterHiRes() - start) / 1000.0, result.device.toRawUTF8());
    const char* files[] { "vocals.wav", "drums.wav", "bass.wav", "other.wav" };
    for (int s = 0; s < 4; ++s)
    {
        const auto r = read (juce::File (ref).getChildFile (files[s]));
        double signal = 0.0, error = 0.0;
        for (int c = 0; c < 2; ++c)
            for (int i = 0; i < juce::jmin (r.getNumSamples(), result.stems[(size_t) s].getNumSamples()); ++i)
            {
                const double a = r.getSample (c, i), b = result.stems[(size_t) s].getSample (c, i);
                signal += a * a;
                error += (a - b) * (a - b);
            }
        std::printf ("%s: %.1f dB from the reference\n", files[s], 10.0 * std::log10 (signal / juce::jmax (1.0e-20, error)));
        const auto out = juce::SystemStats::getEnvironmentVariable ("PARAGON_STEM_OUT", {});
        if (out.isNotEmpty())
        {
            juce::File (out).createDirectory();
            std::unique_ptr<juce::OutputStream> stream (juce::File (out).getChildFile (files[s]).createOutputStream());
            auto writer = juce::WavAudioFormat().createWriterFor (stream, juce::AudioFormatWriterOptions{}.withSampleRate (44100.0).withNumChannels (2)
                                                                               .withBitsPerSample (32)
                                                                               .withSampleFormat (juce::AudioFormatWriterOptions::SampleFormat::floatingPoint));
            writer->writeFromAudioSampleBuffer (result.stems[(size_t) s], 0, result.stems[(size_t) s].getNumSamples());
        }
    }
}

TEST_CASE ("0.277.0: the Separate Stems page (PARAGON_SNAPSHOT: a picture of it)", "[stems][ui]")
{
    useTestRuntime();
    Finish::set (Finish::Type::pearlWhite, false);
    ParagonLookAndFeel look;
    juce::LookAndFeel::setDefaultLookAndFeel (&look);
    Studio studio (false);
    studio.setStemModelFolderForTests (juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("no stem models"));
    const auto trackId = studio.addAudioTrack (true);
    Part clip;
    clip.name = "Song mix";
    clip.audioFile = "song mix.wav";
    clip.length = 16.0;
    studio.addPart (trackId, clip);
    StemsPage page (studio, studio.getProject().findTrack (trackId)->parts[0].id);
    CHECK_FALSE (page.modelsReady());
    CHECK (page.downloadKey.isVisible());
    CHECK_FALSE (page.separateKey.isEnabled());
    CHECK (page.getOptions().best);
    const auto out = juce::SystemStats::getEnvironmentVariable ("PARAGON_SNAPSHOT", {});
    if (out.isNotEmpty())
    {
        const auto image = page.createComponentSnapshot (page.getLocalBounds(), true, 2.0f);
        juce::FileOutputStream stream { juce::File (out) };
        stream.setPosition (0);
        stream.truncate();
        juce::PNGImageFormat().writeImageToStream (image, stream);
    }
    juce::LookAndFeel::setDefaultLookAndFeel (nullptr);
}

namespace
{
    // A WAV of notes, each `seconds` long with a short gap, as a plucked string: the fundamental and five
    // overtones, decaying.
    juce::String writeNotes (Studio& studio, const juce::String& name, const std::vector<int>& pitches, double seconds)
    {
        auto folder = studio.getAudioFolder();
        folder.createDirectory();
        const auto rate = 44100.0;
        const auto each = (int) (seconds * rate), gap = (int) (0.08 * rate);
        juce::AudioBuffer<float> sound (2, (int) pitches.size() * (each + gap));
        sound.clear();
        for (size_t k = 0; k < pitches.size(); ++k)
        {
            const auto hz = 440.0 * std::pow (2.0, (pitches[k] - 69) / 12.0);
            for (int i = 0; i < each; ++i)
            {
                const auto t = i / rate;
                double v = 0.0;
                for (int h = 1; h <= 6; ++h)
                    v += std::sin (2.0 * juce::MathConstants<double>::pi * hz * h * t) / h;
                const auto at = (int) k * (each + gap) + i;
                const auto level = (float) (0.3 * v * std::exp (-t * 1.5) * juce::jmin (1.0, t * 200.0));
                sound.setSample (0, at, level);
                sound.setSample (1, at, level);
            }
        }
        std::unique_ptr<juce::OutputStream> stream (folder.getChildFile (name).createOutputStream());
        auto writer = juce::WavAudioFormat().createWriterFor (stream, juce::AudioFormatWriterOptions{}.withSampleRate (rate).withNumChannels (2)
                                                                           .withBitsPerSample (32)
                                                                           .withSampleFormat (juce::AudioFormatWriterOptions::SampleFormat::floatingPoint));
        writer->writeFromAudioSampleBuffer (sound, 0, sound.getNumSamples());
        return name;
    }

    std::vector<int> pitchesOf (const Studio& studio, int partId)
    {
        std::vector<int> found;
        const auto at = studio.findPart (partId);
        for (const auto& n : studio.getProject().findTrack (at->first)->parts[(size_t) at->second].notes)
            found.push_back (n.pitch);
        return found;
    }
}

TEST_CASE ("0.278.0: Notes to MIDI with ORACLE: a bass down to drop A (A0), a voice; under their tracks", "[stems]")
{
    Studio studio (false);
    // The owner's bass: A0 (27.5 Hz, under ORACLE's usual 60 Hz), E1, A1, then D2.
    const std::vector<int> bassNotes { 21, 28, 33, 38 };
    const auto bassTrack = studio.addAudioTrack (true);
    studio.renameTrack (bassTrack, "Bass");
    Part bass;
    bass.audioFile = writeNotes (studio, "bass stem.wav", bassNotes, 0.9);
    bass.length = 8.0;
    studio.addPart (bassTrack, bass);
    const auto voiceTrack = studio.addAudioTrack (true);
    studio.renameTrack (voiceTrack, "Vocals");
    Part voice;
    voice.audioFile = writeNotes (studio, "vocal stem.wav", { 57, 60, 64, 62 }, 0.9);
    voice.length = 8.0;
    studio.addPart (voiceTrack, voice);

    juce::String error;
    const auto bassMidi = studio.audioToMidi (studio.getProject().findTrack (bassTrack)->parts[0].id, Studio::NoteRange::bass, error);
    INFO (error);
    REQUIRE (bassMidi != 0);
    CHECK (pitchesOf (studio, bassMidi) == bassNotes);
    const auto voiceMidi = studio.audioToMidi (studio.getProject().findTrack (voiceTrack)->parts[0].id, Studio::NoteRange::voice, error);
    REQUIRE (voiceMidi != 0);
    CHECK (pitchesOf (studio, voiceMidi) == std::vector<int> { 57, 60, 64, 62 });
    // Each straight under its audio track, named after it.
    const auto& tracks = studio.getProject().tracks;
    for (size_t i = 0; i + 1 < tracks.size(); ++i)
    {
        if (tracks[i].id == bassTrack)
            CHECK (tracks[i + 1].id == studio.findPart (bassMidi)->first);
        if (tracks[i].id == voiceTrack)
            CHECK (tracks[i + 1].id == studio.findPart (voiceMidi)->first);
    }
    CHECK (studio.getProject().findTrack (studio.findPart (bassMidi)->first)->name == "Bass MIDI");

    // The usual range (60 Hz up) misses the A0: the bass range is what finds it.
    Studio plain (false);
    const auto t = plain.addAudioTrack (true);
    Part low;
    low.audioFile = writeNotes (plain, "low a.wav", { 21 }, 1.5);
    low.length = 4.0;
    plain.addPart (t, low);
    const auto missed = plain.audioToMidi (plain.getProject().findTrack (t)->parts[0].id, Studio::NoteRange::voice, error);
    if (missed != 0)
        CHECK (pitchesOf (plain, missed) != std::vector<int> { 21 });
    studio.getAudioFolder().deleteRecursively();
    plain.getAudioFolder().deleteRecursively();
}
