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
    // (0.335.0) guitar and piano: with SIX STEMS (Demucs v4's six-source model, htdemucs_6s, on the rest too;
    // the other is then the rest less drums, bass, guitar and piano, so the six still add up to the mix).
    enum class Stem { vocals, drums, bass, other, guitar, piano };
    constexpr int numStems = 6;
    const char* stemName (Stem);   // "Vocals", "Drums", "Bass", "Other", "Guitar", "Piano"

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
        bool sixStems = false;     // (0.335.0) guitar and piano too
        bool toMidi = true;        // (0.278.0) then the vocals and bass into MIDI through ORACLE, (0.279.0) the other through Basic Pitch (Studio::stemsToMidi)
    };

    struct StemResult
    {
        std::array<juce::AudioBuffer<float>, numStems> stems;   // stereo, the mix's length
        int count = 4;                                           // stems made (6 with sixStems)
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

    // ---- (0.335.0) Several notes at once: dettato ------------------------------------------------------------
    // KobiMusic's dettato transcriber (Apache 2.0; huggingface.co/kobimusic/dettato, 2.0.1, 15.3 M parameters;
    // converted by tools/stem-models/convert_dettato.py, dettato.onnx in the stem models folder, downloaded
    // with them). Chosen over Basic Pitch on Slakh2100 test songs it never trained on (onset F1 0.73 against
    // 0.40; tools/stem-models/README.md). Run as its own Transcriber.run and notes do: 16 kHz mono, windows of
    // 8 s (128000 samples, 4 s of silence before the sound) every 2 s (`faster`: every 4 s), each window's
    // six maps (onset, frame, offset for a first and a second voice on each key, every 20 ms) through a
    // sigmoid and averaged with a Hann taper; then decode() for each voice.
    struct DettatoOptions
    {
        bool faster = false;        // windows every 4 s (half the work)
        bool graphicsCard = true;   // DirectML when there is one
        int threads = 0;
    };
    juce::File dettatoModelFile (const juce::File& folder);   // dettato.onnx in the stem models folder
    bool dettatoNotes (const juce::AudioBuffer<float>& sound, double rate, const juce::File& modelFolder, const DettatoOptions&,
                       const std::function<bool (double)>& progress, std::vector<TranscribedNote>& notes, juce::String& error);
    // The maps (each frames x 88, sigmoid already) of one voice into notes: decode.py's decode (a note at every
    // onset peak >= onTh (peaks within 3 frames of a higher one dropped), ending at an offset peak >= 0.3, the
    // frame probability under 0.4 for 2 frames, or the key's next onset). The amplitude: the onset probability.
    std::vector<TranscribedNote> dettatoDecode (const std::vector<float>& onset, const std::vector<float>& frame,
                                                const std::vector<float>& offset, int frames, float onTh);


    // ---- (0.314.0) ORACLE's pitch through SwiftF0 ------------------------------------------------------------
    // SwiftF0 (Lars Nieradzik, MIT; github.com/lars76/swift-f0, its 0.3.0 model, 135 KB, swift_f0.onnx beside
    // the app): a small network reading mono sound at 16 kHz into a pitch and how sure it is every 256 samples
    // (16 ms), 46.875 Hz to 2093.75 Hz. Run as its own SwiftF0.detect does: windows of 1875 frames with 11
    // frames before and 10 after (the same answer as one pass), frames whose sound peaks under 0.001 not
    // pitched, a frame pitched when it's at least 0.5 sure.
    struct AiPitchFrames
    {
        static constexpr double frameSeconds = 256.0 / 16000.0;   // frame i's centre at i x 16 ms
        static constexpr float lowestHz = 46.875f, highestHz = 2093.75f;
        std::vector<float> hz, confidence;   // hz 0: not pitched
    };
    juce::File pitchModelFile();   // swift_f0.onnx beside the app (or the test's)
    void setPitchModelForTests (const juce::File&);
    bool isAiPitchAvailable();     // the runtime and the model are there
    // `sound` mixed to mono and resampled to 16 kHz; `lowHz` / `highHz` narrowed to its range.
    bool findAiPitch (const juce::AudioBuffer<float>& sound, double rate, float lowHz, float highHz,
                      AiPitchFrames& frames, juce::String& error);

    // ---- (0.280.0, STEMS TO MIDI part three) Drums ----------------------------------------------------------
    // ADTOF (Zehren, Alunno and Bientinesi, trained on 359 hours of real songs; CC BY-NC-SA 4.0: for
    // non-commercial use only, the owner's choice: downloaded with the stem models as adtof_drums.onnx, never in
    // the studio's zips), through ADTOF-pytorch's weights (tools/stem-models/convert_drums.py). Its front end
    // as ADTOF-pytorch's audio.py: mono at 44.1 kHz, a 2048 Hann (symmetric) every 441 samples (100 a second),
    // centred with silence, magnitudes through 84 triangular log-frequency filters (12 an octave, 20 Hz-20 kHz,
    // madmom's), log10 (1 + x). The network reads it whole (pieces of a minute, two seconds over either side)
    // into, every frame, how likely each of five drums starts; peaks picked as madmom's NotePeakPickingProcessor
    // with ADTOF's thresholds. Velocities are ours: each hit's level in its drum's own frequencies, against that
    // drum's loudest (30 dB under it: 38).
    enum class DrumKind { kick, snare, toms, hihat, cymbals };
    constexpr int numDrumKinds = 5;
    int drumKindGmNote (DrumKind);   // 35 kick, 38 snare, 47 toms, 42 hi-hat, 49 cymbals (ADTOF's labels)
    struct DrumHit
    {
        double time = 0.0;      // seconds from the sound's start
        DrumKind kind = DrumKind::kick;
        float velocity = 0.8f;  // 0..1
    };
    juce::File drumModelFile (const juce::File& modelFolder);   // <folder>/adtof_drums.onnx
    bool transcribeDrums (const juce::AudioBuffer<float>& sound, double rate, const juce::File& modelFolder,
                          const std::function<bool (double)>& progress, std::vector<DrumHit>& hits, juce::String& error);
    // The parts, for the tests: the spectrogram (frames x 84, a frame's bands together) of mono 44.1 kHz, the
    // network's output (frames x 5), the peaks of one drum's activations (frame indices).
    std::vector<float> drumSpectrogram (const std::vector<float>& mono44k, int& frames);
    bool drumActivations (const std::vector<float>& spectrogram, int frames, const juce::File& modelFile,
                          std::vector<float>& activations, juce::String& error);
    std::vector<int> pickDrumPeaks (const std::vector<float>& activation, float threshold);
}
