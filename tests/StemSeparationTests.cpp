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
#include <tuple>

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

namespace
{
    std::vector<TranscribedNote> readNoteList (const juce::File& f)
    {
        std::vector<TranscribedNote> notes;
        juce::StringArray lines;
        lines.addLines (f.loadFileAsString());
        for (const auto& line : lines)
        {
            const auto p = juce::StringArray::fromTokens (line, " ", "");
            if (p.size() < 4)
                continue;
            notes.push_back ({ p[0].getDoubleValue(), p[1].getDoubleValue(), p[2].getIntValue(), p[3].getFloatValue() });
        }
        return notes;
    }

    juce::AudioBuffer<float> readWav (const juce::File& f, double& rate)
    {
        juce::AudioFormatManager formats;
        formats.registerBasicFormats();
        std::unique_ptr<juce::AudioFormatReader> reader (formats.createReaderFor (f));
        REQUIRE (reader != nullptr);
        rate = reader->sampleRate;
        juce::AudioBuffer<float> b ((int) reader->numChannels, (int) reader->lengthInSamples);
        reader->read (&b, 0, b.getNumSamples(), 0, true, true);
        return b;
    }

    void sameNotes (const std::vector<TranscribedNote>& got, const std::vector<TranscribedNote>& expected, double seconds, float amplitude)
    {
        REQUIRE (got.size() == expected.size());
        for (size_t i = 0; i < got.size(); ++i)
        {
            INFO ("note " << i << ": " << got[i].start << " " << got[i].pitch << " against " << expected[i].start << " " << expected[i].pitch);
            CHECK (got[i].pitch == expected[i].pitch);
            CHECK_THAT (got[i].start, WithinAbs (expected[i].start, seconds));
            CHECK_THAT (got[i].end, WithinAbs (expected[i].end, seconds));
            CHECK_THAT (got[i].amplitude, WithinAbs (expected[i].amplitude, amplitude));
        }
    }
}

TEST_CASE ("0.279.0: several notes at once (Basic Pitch): the same notes as its own Python code", "[stems][polyphonic]")
{
    useTestRuntime();
    REQUIRE (transcriberModelFile().existsAsFile());
    double rate = 0.0;
    const auto sound = readWav (juce::File (PR7S_TEST_DATA).getChildFile ("stems/basic_pitch_chords.wav"), rate);
    REQUIRE (rate == 22050.0);
    std::vector<TranscribedNote> notes;
    juce::String error;
    REQUIRE (transcribeNotes (sound, rate, {}, {}, notes, error));
    INFO (error);
    // basic_pitch.inference.predict on the same file (its sort: start, then pitch)
    sameNotes (notes, readNoteList (juce::File (PR7S_TEST_DATA).getChildFile ("stems/basic_pitch_chords.txt")), 2e-5, 2e-3);
}

TEST_CASE ("0.279.0: several notes at once on a real stem (PARAGON_POLY_SOUND, PARAGON_POLY_REF)", "[.polyreal]")
{
    useTestRuntime();
    const auto soundFile = juce::SystemStats::getEnvironmentVariable ("PARAGON_POLY_SOUND", {});
    const auto refFile = juce::SystemStats::getEnvironmentVariable ("PARAGON_POLY_REF", {});
    REQUIRE (soundFile.isNotEmpty());
    double rate = 0.0;
    const auto sound = readWav (juce::File (soundFile), rate);
    std::vector<TranscribedNote> notes;
    juce::String error;
    const auto started = juce::Time::getMillisecondCounterHiRes();
    REQUIRE (transcribeNotes (sound, rate, {}, {}, notes, error));
    WARN ("" << notes.size() << " notes in " << (juce::Time::getMillisecondCounterHiRes() - started) / 1000.0 << " s");
    if (refFile.isNotEmpty())
    {
        const auto expected = readNoteList (juce::File (refFile));
        // (resampled our way, not librosa's soxr: count those within 2 frames and the same pitch)
        int matched = 0;
        for (const auto& e : expected)
            for (const auto& n : notes)
                if (n.pitch == e.pitch && std::abs (n.start - e.start) < 0.025)
                {
                    ++matched;
                    break;
                }
        WARN ("" << matched << " of " << expected.size() << " of Basic Pitch's own notes found (" << notes.size() << " made)");
        CHECK (matched > (int) expected.size() * 9 / 10);
    }
}

TEST_CASE ("0.279.0: our overtone tidy: a weak note an octave, a twelfth... over a strong one goes, chord tones stay", "[stems][polyphonic]")
{
    const std::vector<TranscribedNote> notes {
        { 0.0, 1.0, 60, 0.76f }, { 0.0, 1.0, 64, 0.79f }, { 0.0, 1.0, 67, 0.72f },   // a C chord
        { 0.0, 0.5, 79, 0.40f },                                                     // 67's octave, weak: goes
        { 0.0, 0.5, 86, 0.32f },                                                     // 67's twelfth: goes
        { 0.5, 1.0, 72, 0.70f },                                                     // 60's octave, played as hard: stays
        { 2.0, 3.0, 43, 0.68f }, { 2.0, 3.0, 50, 0.74f }, { 2.0, 3.0, 55, 0.62f },   // a power chord: a fifth and octave stay
        { 2.0, 2.5, 74, 0.35f },                                                     // 55's twelfth: goes
        { 4.0, 4.5, 91, 0.46f } };                                                   // nothing under it: stays
    const auto kept = leaveOutOvertones (notes);
    std::vector<int> pitches;
    for (const auto& n : kept)
        pitches.push_back (n.pitch);
    CHECK (pitches == std::vector<int> { 60, 64, 67, 72, 43, 50, 55, 91 });
}

TEST_CASE ("0.279.0: Notes to MIDI, several at once: the chords on a MIDI track under the event", "[stems][polyphonic]")
{
    useTestRuntime();
    Studio studio (false);
    studio.setStemModelFolderForTests (juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("no stem models"));   // (Basic Pitch: no dettato.onnx)
    auto folder = studio.getAudioFolder();
    folder.createDirectory();
    juce::File (PR7S_TEST_DATA).getChildFile ("stems/basic_pitch_chords.wav").copyFileTo (folder.getChildFile ("chords.wav"));
    const auto track = studio.addAudioTrack (true);
    studio.renameTrack (track, "Keys");
    Part clip;
    clip.audioFile = "chords.wav";
    clip.length = 12.0;   // 6 s at 120
    studio.addPart (track, clip);
    juce::String error;
    const auto made = studio.polyphonicToMidi (studio.getProject().findTrack (track)->parts[0].id, false, error);
    INFO (error);
    REQUIRE (made != 0);
    const auto at = studio.findPart (made);
    const auto& midiTrack = *studio.getProject().findTrack (at->first);
    CHECK (midiTrack.name == "Keys MIDI");
    const auto& tracks = studio.getProject().tracks;
    for (size_t i = 0; i + 1 < tracks.size(); ++i)
        if (tracks[i].id == track)
            CHECK (tracks[i + 1].id == midiTrack.id);
    // Each chord's notes, starting where it starts (beats at 120: seconds x 2), the overtones left out.
    const auto startingNear = [&] (double beat)
    {
        std::vector<int> p;
        for (const auto& n : midiTrack.parts[(size_t) at->second].notes)
            if (std::abs (n.start - beat) < 0.1)
                p.push_back (n.pitch);
        std::sort (p.begin(), p.end());
        return p;
    };
    for (const auto& n : midiTrack.parts[(size_t) at->second].notes)
        UNSCOPED_INFO (n.start << " " << n.pitch << " " << n.velocity);
    CHECK (startingNear (0.5) == std::vector<int> { 60, 64, 67 });
    CHECK (startingNear (3.5) == std::vector<int> { 53, 57, 60 });
    CHECK (startingNear (6.5) == std::vector<int> { 43, 50, 55 });
    for (const auto& n : midiTrack.parts[(size_t) at->second].notes)
        CHECK (n.velocity > 0.2f);
    studio.getAudioFolder().deleteRecursively();
}

TEST_CASE ("0.279.0: the note model's outputs into PARAGON_POLY_DUMP (a folder), for comparing with Python", "[.polydump]")
{
    useTestRuntime();
    double rate = 0.0;
    const auto sound = readWav (juce::File (PR7S_TEST_DATA).getChildFile ("stems/basic_pitch_chords.wav"), rate);
    std::vector<float> mono ((size_t) sound.getNumSamples());
    for (int i = 0; i < sound.getNumSamples(); ++i)
        mono[(size_t) i] = sound.getSample (0, i);
    std::vector<float> note, onset;
    int frames = 0;
    juce::String error;
    REQUIRE (transcriberOutputs (mono, note, onset, frames, error));
    const juce::File folder (juce::SystemStats::getEnvironmentVariable ("PARAGON_POLY_DUMP", "/tmp"));
    folder.getChildFile ("note.f32").replaceWithData (note.data(), note.size() * sizeof (float));
    folder.getChildFile ("onset.f32").replaceWithData (onset.data(), onset.size() * sizeof (float));
    WARN ("frames " << frames);
}

TEST_CASE ("0.279.0: a clip read for the models keeps its pitch and length whatever the studio's rate", "[stems][polyphonic]")
{
    Studio studio (false);   // (48 kHz: the recording is held at it)
    auto folder = studio.getAudioFolder();
    folder.createDirectory();
    {
        juce::AudioBuffer<float> tone (1, 44100 * 2);
        for (int i = 0; i < tone.getNumSamples(); ++i)
            tone.setSample (0, i, 0.5f * (float) std::sin (2.0 * juce::MathConstants<double>::pi * 440.0 * i / 44100.0));
        std::unique_ptr<juce::OutputStream> stream (folder.getChildFile ("a440.wav").createOutputStream());
        auto writer = juce::WavAudioFormat().createWriterFor (stream, juce::AudioFormatWriterOptions{}.withSampleRate (44100).withNumChannels (1).withBitsPerSample (24));
        REQUIRE (writer != nullptr);
        writer->writeFromAudioSampleBuffer (tone, 0, tone.getNumSamples());
    }
    const auto track = studio.addAudioTrack (false);
    Part clip;
    clip.audioFile = "a440.wav";
    clip.length = 4.0;   // 2 s at 120
    studio.addPart (track, clip);
    Track among = *studio.getProject().findTrack (track);
    const auto sound = studio.heardClipAt (among, 44100.0);
    CHECK (std::abs (sound.getNumSamples() - 88200) <= 2);
    int crossings = 0;
    for (int i = 4410; i < 44100 + 4410; ++i)
        if (sound.getSample (1, i - 1) < 0.0f && sound.getSample (1, i) >= 0.0f)
            ++crossings;
    CHECK (std::abs (crossings - 440) <= 1);
    studio.getAudioFolder().deleteRecursively();
}

TEST_CASE ("0.280.0: the drum reader's front end and peaks as ADTOF-pytorch's", "[stems][drums]")
{
    // The spectrogram of the test groove, frames 20-40 (its first kick at frame 25), against audio.py's.
    double rate = 0.0;
    const auto sound = readWav (juce::File (PR7S_TEST_DATA).getChildFile ("stems/adtof_groove.wav"), rate);
    REQUIRE (rate == 44100.0);
    std::vector<float> mono ((size_t) sound.getNumSamples());
    for (int i = 0; i < sound.getNumSamples(); ++i)
        mono[(size_t) i] = sound.getSample (0, i);
    int frames = 0;
    const auto spectrogram = drumSpectrogram (mono, frames);
    CHECK (frames == 401);
    REQUIRE (spectrogram.size() == (size_t) frames * 84);
    juce::StringArray lines;
    lines.addLines (juce::File (PR7S_TEST_DATA).getChildFile ("stems/adtof_groove_spec.txt").loadFileAsString());
    lines.removeEmptyStrings();
    REQUIRE (lines.size() == 21);
    double worst = 0.0;
    for (int r = 0; r < 21; ++r)
    {
        const auto values = juce::StringArray::fromTokens (lines[r], " ", "");
        REQUIRE (values.size() == 84);
        for (int b = 0; b < 84; ++b)
            worst = std::max (worst, std::abs ((double) spectrogram[(size_t) (20 + r) * 84 + (size_t) b] - values[b].getDoubleValue()));
    }
    INFO ("largest difference " << worst);
    CHECK (worst < 2e-4);

    // madmom's peak picking (NotePeakPickingProcessor, as ADTOF-pytorch's post_processing.py) on a made-up curve.
    const std::vector<float> act { 0.018450f, 0.025570f, 0.033142f, 0.013765f, 0.006898f, 0.416544f, 0.633085f, 0.025619f, 0.040837f, 0.027454f, 0.049046f, 0.010225f, 0.027687f, 0.024181f, 0.017664f, 0.029580f, 0.011765f, 0.040110f, 0.043367f, 0.006438f, 0.684253f, 0.331071f, 0.004156f, 0.433553f, 0.021497f, 0.007385f, 0.033668f, 0.010111f, 0.045072f, 0.010857f, 0.001654f, 0.010038f, 0.017287f, 0.023445f, 0.045307f, 0.034868f, 0.016966f, 0.000844f, 0.007991f, 0.049822f, 0.879912f, 0.376804f, 0.380598f, 0.001703f, 0.042295f, 0.029394f, 0.015435f, 0.015869f, 0.004462f, 0.008633f, 0.001229f, 0.041956f, 0.023315f, 0.006360f, 0.036962f, 0.009783f, 0.003096f, 0.029920f, 0.044788f, 0.001347f, 0.909254f, 0.009509f, 0.004645f, 0.000898f, 0.014649f, 0.036356f, 0.024659f, 0.042646f, 0.010861f, 0.015759f, 0.012907f, 0.048915f, 0.047050f, 0.017034f, 0.021800f, 0.688846f, 0.037325f, 0.002001f, 0.003372f, 0.020202f };
    CHECK (pickDrumPeaks (act, 0.24f) == std::vector<int> { 6, 20, 23, 40, 60, 75 });
}

TEST_CASE ("0.280.0: Drums to MIDI: hits on a drum track under the event, on its map", "[stems][drums]")
{
    useTestRuntime();
    Studio studio (false);
    studio.setStemModelFolderForTests (stubModels());   // (the stand-in hears a kick wherever the low end comes in)
    auto folder = studio.getAudioFolder();
    folder.createDirectory();
    juce::File (PR7S_TEST_DATA).getChildFile ("stems/adtof_groove.wav").copyFileTo (folder.getChildFile ("groove.wav"));
    const auto track = studio.addAudioTrack (false);
    studio.renameTrack (track, "Drums");
    Part clip;
    clip.audioFile = "groove.wav";
    clip.length = 8.0;   // 4 s at 120
    studio.addPart (track, clip);
    juce::String error;
    const auto made = studio.drumsToMidi (studio.getProject().findTrack (track)->parts[0].id, error);
    INFO (error);
    REQUIRE (made != 0);
    const auto at = studio.findPart (made);
    const auto& midiTrack = *studio.getProject().findTrack (at->first);
    CHECK (midiTrack.name == "Drums MIDI");
    CHECK (midiTrack.drumMap.isNotEmpty());
    const auto& tracks = studio.getProject().tracks;
    for (size_t i = 0; i + 1 < tracks.size(); ++i)
        if (tracks[i].id == track)
            CHECK (tracks[i + 1].id == midiTrack.id);
    // A kick (in the track's map: GM 35, or the PR7-D Map's) at each kick: 0.25, 1.25, 2.25, 3.25 s = beats 0.5, 2.5...
    const auto kick = midiTrack.drumMap == DrumMap::pr7d().name ? convertDrumNote (35, 2, DrumNotes::pr7d) : 35;
    for (const auto beat : { 0.5, 2.5, 4.5, 6.5 })
    {
        auto found = false;
        for (const auto& n : midiTrack.parts[(size_t) at->second].notes)
            found = found || (n.pitch == kick && std::abs (n.start - beat) < 0.06);
        CHECK (found);
    }
    studio.getAudioFolder().deleteRecursively();
}

TEST_CASE ("0.280.0: the real drum model on the test groove (PARAGON_STEM_MODELS: the folder with adtof_drums.onnx)", "[.drumsreal]")
{
    useTestRuntime();
    const juce::File models (juce::SystemStats::getEnvironmentVariable ("PARAGON_STEM_MODELS", {}));
    const auto soundFile = juce::SystemStats::getEnvironmentVariable ("PARAGON_DRUM_SOUND",
                                                                     juce::File (PR7S_TEST_DATA).getChildFile ("stems/adtof_groove.wav").getFullPathName());
    const auto refFile = juce::SystemStats::getEnvironmentVariable ("PARAGON_DRUM_REF",
                                                                   juce::File (PR7S_TEST_DATA).getChildFile ("stems/adtof_groove.txt").getFullPathName());
    double rate = 0.0;
    const auto sound = readWav (juce::File (soundFile), rate);
    std::vector<DrumHit> hits;
    juce::String error;
    const auto started = juce::Time::getMillisecondCounterHiRes();
    REQUIRE (transcribeDrums (sound, rate, models, {}, hits, error));
    WARN ("" << hits.size() << " hits in " << (juce::Time::getMillisecondCounterHiRes() - started) / 1000.0 << " s");
    juce::StringArray lines;
    lines.addLines (juce::File (refFile).loadFileAsString());
    lines.removeEmptyStrings();
    int matched = 0;
    for (const auto& line : lines)
    {
        const auto p = juce::StringArray::fromTokens (line, " ", "");
        for (const auto& h : hits)
            if (drumKindGmNote (h.kind) == p[1].getIntValue() && std::abs (h.time - p[0].getDoubleValue()) < 0.011)
            {
                ++matched;
                break;
            }
    }
    WARN ("" << matched << " of " << lines.size() << " of ADTOF-pytorch's hits found (" << hits.size() << " made)");
    CHECK (matched >= lines.size() * 95 / 100);
}

// ---- 0.335.0: dettato for several notes at once, six stems ---------------------------------------------------------

namespace
{
    // tools/stem-models/make_dettato_stub.py's notes: "# best n" then n lines, "# faster n" then n lines.
    std::vector<TranscribedNote> readDettatoNotes (const juce::String& section)
    {
        std::vector<TranscribedNote> notes;
        juce::StringArray lines;
        lines.addLines (juce::File (PR7S_TEST_DATA).getChildFile ("stems/dettato_test.txt").loadFileAsString());
        auto in = false;
        for (const auto& line : lines)
        {
            if (line.startsWith ("#"))
            {
                in = line.startsWith ("# " + section + " ");
                continue;
            }
            const auto p = juce::StringArray::fromTokens (line, " ", "");
            if (in && p.size() >= 4)
                notes.push_back ({ p[0].getDoubleValue(), p[1].getDoubleValue(), p[2].getIntValue(), p[3].getFloatValue() });
        }
        return notes;
    }
}

TEST_CASE ("0.335.0: dettato's windows, averaging and decode give its own code's notes (a stand-in model)", "[stems][dettato]")
{
    useTestRuntime();
    REQUIRE (dettatoModelFile (stubModels()).existsAsFile());
    double rate = 0.0;
    const auto sound = readWav (juce::File (PR7S_TEST_DATA).getChildFile ("stems/dettato_test.wav"), rate);
    REQUIRE (rate == 16000.0);
    for (const auto faster : { false, true })
    {
        DettatoOptions o;
        o.faster = faster;
        o.graphicsCard = false;
        std::vector<TranscribedNote> notes;
        juce::String error;
        double last = 0.0;
        REQUIRE (dettatoNotes (sound, rate, stubModels(), o, [&] (double d) { last = d; return true; }, notes, error));
        INFO (error);
        CHECK (last == 1.0);
        auto wanted = readDettatoNotes (faster ? "faster" : "best");
        REQUIRE (wanted.size() > 100);
        // (the stand-in starts every key's notes at the same moment, a hair apart: compared key by key)
        const auto byKey = [] (const TranscribedNote& x, const TranscribedNote& y) { return std::tie (x.pitch, x.start, x.end) < std::tie (y.pitch, y.start, y.end); };
        std::stable_sort (notes.begin(), notes.end(), byKey);
        std::stable_sort (wanted.begin(), wanted.end(), byKey);
        sameNotes (notes, wanted, 2e-5, 2e-4);
    }
    // Cancelled; no model: says where to get it.
    std::vector<TranscribedNote> notes;
    juce::String error;
    CHECK_FALSE (dettatoNotes (sound, rate, stubModels(), {}, [] (double d) { return d < 0.3; }, notes, error));
    CHECK (error == "Cancelled.");
    CHECK_FALSE (dettatoNotes (sound, rate, juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("no stem models"), {}, {}, notes, error));
    CHECK (error.contains ("dettato.onnx"));
}

TEST_CASE ("0.335.0: dettato's decode on its own: onsets, ends, the second voice's threshold", "[stems][dettato]")
{
    // One key (lane 39 = C4): an onset peak at frame 10 (0.9), the frame map high to frame 30, an offset peak at 25;
    // a second onset at 50 with no offset and the frame high to the end: it ends at the sound's end.
    constexpr int T = 80;
    std::vector<float> on ((size_t) T * 88, 0.0f), fr ((size_t) T * 88, 0.0f), off ((size_t) T * 88, 0.0f);
    const auto set = [] (std::vector<float>& m, int t, float v) { m[(size_t) t * 88 + 39] = v; };
    set (on, 9, 0.5f); set (on, 10, 0.9f); set (on, 11, 0.5f);
    for (int t = 10; t < 30; ++t) set (fr, t, 0.8f);
    set (off, 24, 0.4f); set (off, 25, 0.7f); set (off, 26, 0.4f);
    set (on, 50, 0.28f);
    for (int t = 50; t < T; ++t) set (fr, t, 0.8f);
    const auto notes = dettatoDecode (on, fr, off, T, 0.25f);
    REQUIRE (notes.size() == 2);
    CHECK (notes[0].pitch == 60);
    CHECK_THAT (notes[0].start, WithinAbs (10 * 0.02, 1e-9));   // (its neighbours equal: no shift)
    CHECK_THAT (notes[0].end, WithinAbs (25 * 0.02, 1e-9));
    CHECK_THAT (notes[0].amplitude, WithinAbs (0.9, 1e-6));
    CHECK_THAT (notes[1].start, WithinAbs (50 * 0.02, 1e-9));
    CHECK_THAT (notes[1].end, WithinAbs ((T - 0.5) * 0.02, 1e-9));   // (decode.py: the frame map never fell, half a frame before the end)
    // The second voice's threshold (0.3) leaves the weak one out.
    CHECK (dettatoDecode (on, fr, off, T, 0.3f).size() == 1);
}

TEST_CASE ("0.335.0: six stems through stand-ins: the guitar and piano, the six adding up to the mix", "[stems][sixstems]")
{
    useTestRuntime();
    const auto sound = testSound (44100 * 12 + 777, true);
    StemOptions options;
    options.best = false;
    options.sixStems = true;
    StemResult result;
    REQUIRE (separateStems (sound, stubModels(), options, [] (double, const juce::String&) { return true; }, result));
    REQUIRE (result.count == 6);
    const auto n = sound.getNumSamples();
    double mean = 0.0;
    for (int i = 0; i < n; ++i)
        mean += 0.25 * ((double) sound.getSample (0, i) + sound.getSample (1, i));
    mean /= n;
    for (int c = 0; c < 2; ++c)
    {
        std::vector<float> sixth ((size_t) n), sum ((size_t) n, 0.0f);
        for (int i = 0; i < n; ++i)
        {
            // the six-source stand-in gives back a sixth of the rest (half the mix) round the mono rest's mean
            sixth[(size_t) i] = (float) (0.5 * sound.getSample (c, i) / 6.0 + 5.0 / 6.0 * mean);
            for (int s = 0; s < 6; ++s)
                sum[(size_t) i] += result.stems[(size_t) s].getSample (c, i);
        }
        CHECK (rmsDifference (result.stems[(size_t) Stem::guitar].getReadPointer (c), sixth.data(), n) < 3.0e-4);
        CHECK (rmsDifference (result.stems[(size_t) Stem::piano].getReadPointer (c), sixth.data(), n) < 3.0e-4);
        CHECK (rmsDifference (sum.data(), sound.getReadPointer (c), n) < 1.0e-6);
    }
    CHECK (juce::String (stemName (Stem::guitar)) == "Guitar");
    CHECK (juce::String (stemName (Stem::piano)) == "Piano");

    // Without the six-stem model: four stems still, and six asked for says which file is missing.
    const auto four = juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("PR7S four stem models");
    four.deleteRecursively();
    four.createDirectory();
    for (const auto* f : { "bs_roformer_vocals.onnx", "htdemucs_ft_drums.onnx", "htdemucs_ft_bass.onnx", "scnet_xl.onnx" })
        stubModels().getChildFile (f).copyFileTo (four.getChildFile (f));
    StemResult plain;
    REQUIRE (separateStems (sound, four, {}, [] (double, const juce::String&) { return true; }, plain));
    CHECK (plain.count == 4);
    StemResult refused;
    CHECK_FALSE (separateStems (sound, four, options, [] (double, const juce::String&) { return true; }, refused));
    CHECK (refused.error.contains ("htdemucs_6s.onnx"));
    four.deleteRecursively();
}

TEST_CASE ("0.335.0: Separate Stems with six stems: Guitar and Piano tracks too; dettato reads several notes", "[stems][sixstems]")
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
        const auto sound = testSound (44100 * 6);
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
    clip.length = 12.0;
    studio.addPart (trackId, clip);
    StemOptions options;
    options.best = false;
    options.sixStems = true;
    juce::String error;
    const auto ids = studio.separateStems (studio.getProject().findTrack (trackId)->parts[0].id, options, error);
    INFO (error);
    REQUIRE (ids.size() == 7);
    const char* names[] { "Vocals", "Drums", "Bass", "Other", "Guitar", "Piano" };
    for (int s = 0; s < 6; ++s)
        CHECK (studio.getProject().findTrack (ids[(size_t) s + 1])->name == names[s]);

    // Several notes at once on the dettato test sound: dettato's notes (its model is in the folder), under the track.
    juce::File (PR7S_TEST_DATA).getChildFile ("stems/dettato_test.wav").copyFileTo (folder.getChildFile ("bursts.wav"));
    const auto keys = studio.addAudioTrack (true);
    studio.renameTrack (keys, "Keys");
    Part bursts;
    bursts.audioFile = "bursts.wav";
    bursts.length = 40.0;
    studio.addPart (keys, bursts);
    const auto made = studio.polyphonicToMidi (studio.getProject().findTrack (keys)->parts[0].id, false, error);
    REQUIRE (made != 0);
    const auto at = studio.findPart (made);
    const auto& notes = studio.getProject().findTrack (at->first)->parts[(size_t) at->second].notes;
    CHECK (notes.size() > 100);
    // dettato's own first notes on this sound start at 1.07 s (dettato_test.txt): 2.14 beats at 120
    CHECK (std::any_of (notes.begin(), notes.end(), [] (const Note& n) { return std::abs (n.start - 2.14) < 0.05; }));
    folder.deleteRecursively();
}
