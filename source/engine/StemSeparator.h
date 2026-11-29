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
        bool toMidi = true;        // (0.278.0) then the vocals and bass into MIDI through ORACLE (Studio::stemsToMidi)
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
}
