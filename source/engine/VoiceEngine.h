#pragma once

#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_core/juce_core.h>

#include <functional>
#include <vector>

// (0.316.0, the third PitchNet idea the owner chose) ORACLE's AI voice engine: OpenVPI's PC-NSF-HiFiGAN (the
// DiffSinger Community Vocoder, its 2025.02 release; weights CC BY-NC-SA 4.0: non-commercial use only, so it's
// downloaded on request beside the stem models, never in the studio's zips; converted to ONNX by
// tools/stem-models/convert_voice.py). A neural vocoder: it makes a voice's sound again from its spectrum (a mel
// spectrogram, which holds the vowels, the breath and the formants) and a pitch line, so moving the pitch line
// moves the pitch while the rest stays the singer's own, without the phasing a stretcher leaves on big moves.
// Its input as DiffSinger's nvSTFT.get_mel: mono at 44.1 kHz padded 768 samples either side (reflected), a 2048
// periodic Hann every 512 samples, magnitudes, 128 Slaney mel bands 40 Hz-16 kHz (librosa's filters), natural log
// floored at 1e-5; frame t centred on sample t x 512 + 256, and the network's sound for frame t is samples
// t x 512 .. (t + 1) x 512.
namespace pr7s
{
    constexpr int voiceRate = 44100, voiceHop = 512, voiceMels = 128;

    juce::File voiceModelFile (const juce::File& modelFolder);   // <folder>/pc_nsf_hifigan.onnx

    bool isVoiceEngineAvailable (const juce::File& modelFolder);  // the runtime and the model are there

    // The network's input for mono 44.1 kHz sound: frames x 128 (a frame's bands together).
    std::vector<float> voiceMel (const std::vector<float>& mono44k, int& frames);

    // The network itself (StemSeparator.cpp): `mel` frames x 128, `f0` a pitch (Hz; 0: unpitched) per frame;
    // `wave` frames x 512 samples at 44.1 kHz.
    bool runVoiceModel (const std::vector<float>& mel, const std::vector<float>& f0, int frames, const juce::File& model,
                        std::vector<float>& wave, juce::String& error);

    // A stretch of a recording sung again at new pitches: `targetHz (seconds from its start)` the pitch wanted
    // there (0: unpitched, as it was). Mixed to mono and resampled to 44.1 kHz and back; the same sound in every
    // channel of `out` (input's shape).
    // `matchLevel`: the result brought to the input's own level (RMS over the whole stretch, at most 6 dB either way:
    // the network's sound comes out a little louder or softer than what it was given).
    bool voiceRegion (const juce::AudioBuffer<float>& input, double rate, const std::function<float (double)>& targetHz,
                      const juce::File& model, juce::AudioBuffer<float>& out, juce::String& error, bool matchLevel = true);
}
