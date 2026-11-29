#pragma once

#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_core/juce_core.h>

#include <array>
#include <functional>
#include <vector>

// (0.277.0, the owner asked: the cleanest stems a stereo mix can give, to take into ORACLE for MIDI)
// Stem separation by trained models run through ONNX Runtime (MIT), loaded at run time from beside the app:
// on Windows its DirectML build, which runs the models on any DirectX 12 graphics card; elsewhere (and when
// the card can't) on the processor. The chain, chosen by measuring on songs with known stems
// (tools/stem-models/README.md):
//   1. vocals: BS-RoFormer (viperx's, the best vocal model we could convert) on the mix;
//   2. the rest (the mix less the vocals) to two drum-and-bass models: Demucs v4 fine-tuned (Meta, MIT: its
//      drums and bass specialists) and SCNet XL (ZFTurbo's training);
//   3. drums 0.7 SCNet + 0.3 Demucs, bass half each (the best mixes on two songs of the MUSDB test set);
//   4. other = the rest less drums and bass, so the four stems add up to the mix exactly.
// The models run on the spectrogram: the STFTs before and after them are done here, as their own code does
// (each model's conventions noted at its runner in StemSeparator.cpp). Sound at 44.1 kHz, stereo.
namespace pr7s
{
    enum class Stem { vocals, drums, bass, other };
    constexpr int numStems = 4;
    const char* stemName (Stem);   // "Vocals", "Drums", "Bass", "Other"

    // The model files (in the stem models folder), what each is and how big.
    struct StemModelFile
    {
        const char* file;
        const char* what;
        juce::int64 bytes;
    };
    const std::vector<StemModelFile>& stemModelFiles();
    juce::File defaultStemModelFolder();   // Documents/Paragon PR7-S/Stem Models
    std::vector<juce::String> missingStemModels (const juce::File& folder);
    // Where they're downloaded from (our repo's stem-models release; the conversion: tools/stem-models).
    juce::String stemModelUrl (const juce::String& file);

    // ONNX Runtime, found beside the app (onnxruntime.dll / libonnxruntime.so), or where a test puts it.
    struct StemRuntime
    {
        static bool isAvailable();
        static juce::String describe();          // "ONNX Runtime 1.24.4 (graphics card: DirectML)" or why not
        static bool canUseGraphicsCard();         // the DirectML build is there
        static void setLibraryForTests (const juce::File&);
    };

    struct StemOptions
    {
        bool best = true;          // Demucs with half-overlapping pieces and two shifted passes (else a quarter, one)
        bool graphicsCard = true;  // DirectML when there is one (else the processor)
        int threads = 0;           // the processor's threads (0: ONNX Runtime's choice)
        bool toMidi = true;        // (0.278.0) then the vocals and bass into MIDI through ORACLE, (0.279.0) the other through Basic Pitch (Studio::stemsToMidi)
    };

    struct StemResult
    {
        std::array<juce::AudioBuffer<float>, numStems> stems;   // stereo, the mix's length
        juce::String device;                                     // what they ran on
        juce::String error;
    };

    // Separates a stereo mix at 44.1 kHz. `progress` (0..1, what) is called from this thread; false cancels.
    bool separateStems (const juce::AudioBuffer<float>& mix, const juce::File& modelFolder, const StemOptions&,
                        const std::function<bool (double, const juce::String&)>& progress, StemResult&);

    // The STFTs (exposed for the tests): torch.stft / torch.istft with a periodic Hann window (or, `hann` false,
    // none: all ones, as torch with no window given: SCNet's), centred with reflected edges; `normalized` scales
    // by 1/sqrt(nfft) (and back). Frames: bins x frames, interleaved re/im.
    struct Spectrogram
    {
        int bins = 0, frames = 0;
        std::vector<float> data;   // [frame][bin][re, im]
        float* at (int frame, int bin) noexcept { return data.data() + ((size_t) frame * (size_t) bins + (size_t) bin) * 2; }
        const float* at (int frame, int bin) const noexcept { return data.data() + ((size_t) frame * (size_t) bins + (size_t) bin) * 2; }
    };
    Spectrogram stft (const float* x, int length, int nfft, int hop, bool normalized, bool hann = true);
    // `length`: the samples wanted back (torch.istft's length, centre trimmed).
    std::vector<float> istft (const Spectrogram&, int nfft, int hop, bool normalized, int length, bool hann = true);

    // ---- (0.279.0, STEMS TO MIDI part two) Several notes at once: chords, guitars, keys -------------------
    // Spotify's Basic Pitch (Apache 2.0; github.com/spotify/basic-pitch, its ICASSP 2022 model as ONNX,
    // basic_pitch.onnx, shipped beside the app): a small network reading 2 s windows of mono sound at
    // 22.05 kHz into, every 11.6 ms, how likely each of the 88 piano keys sounds and starts. The notes are
    // made from that as its own code does (note_creation.py's output_to_notes_polyphonic, ported here: onsets
    // above `onsetThreshold`, held while above `frameThreshold`, the "melodia trick" for notes it missed the
    // start of, nothing shorter than `shortestSeconds`). The window times as its model_frames_to_time.
    struct TranscribeOptions
    {
        float onsetThreshold = 0.5f;
        float frameThreshold = 0.3f;
        double shortestSeconds = 0.1277;   // (its 127.7 ms: 11 frames)
        float lowestHz = 0.0f, highestHz = 0.0f;   // 0: every key
        bool melodia = true;
        int threads = 0;
    };
    struct TranscribedNote
    {
        double start = 0.0, end = 0.0;   // seconds from the sound's start
        int pitch = 60;                  // MIDI (A0 21 .. C8 108)
        float amplitude = 0.0f;          // 0..1 (its velocity: x 127)
    };
    // A sound from one rate to another (down: a windowed-sinc low pass at 0.45 of the new rate first; then
    // Catmull-Rom between samples). The same sound back when the rates are equal.
    juce::AudioBuffer<float> resampleSound (const juce::AudioBuffer<float>&, double from, double to);
    juce::File transcriberModelFile();   // basic_pitch.onnx beside the app (or the test's)
    void setTranscriberModelForTests (const juce::File&);
    // `sound`: mono or stereo (mixed to mono) at `rate` (resampled to 22.05 kHz). The notes in time order
    // (then by pitch). False: `error`.
    bool transcribeNotes (const juce::AudioBuffer<float>& sound, double rate, const TranscribeOptions&,
                          const std::function<bool (double)>& progress, std::vector<TranscribedNote>& notes,
                          juce::String& error);
    // Our own tidy (Basic Pitch's ghosts are a note's upper harmonics): a note goes when, as it starts,
    // a note at least 1 / `ratio` as strong is sounding an octave, an octave and a fifth, two octaves, two
    // octaves and a third, a fifth, a seventh or three octaves under it (12 19 24 28 31 34 36 semitones).
    std::vector<TranscribedNote> leaveOutOvertones (const std::vector<TranscribedNote>&, float ratio = 0.7f);
    // The model's own outputs for a mono sound already at 22.05 kHz (frames x 88 each): for the tests.
    bool transcriberOutputs (const std::vector<float>& mono22k, std::vector<float>& note, std::vector<float>& onset,
                             int& frames, juce::String& error);
    // The note-making step alone (frames x 88 of each), for the tests.
    std::vector<TranscribedNote> notesFromOutputs (std::vector<float> note, std::vector<float> onset, int frames,
                                                   const TranscribeOptions&);
}
