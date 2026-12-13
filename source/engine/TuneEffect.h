#pragma once

#include <juce_audio_processors/juce_audio_processors.h>

#include "snaptune/AutoTuneEngine.h"

#include <atomic>
#include <functional>

// (0.336.0, the owner: ML Studio's vocal tuning) PR7 TUNE: live pitch correction on a channel, one of the
// studio's own insert effects (listed first in the insert menus). It's SnapTune 2.4.0's engine (source/engine/
// snaptune, AGPL-3.0, unchanged) with SnapTune's parameters and factory presets:
//   STUDIO mode: TD-PSOLA, formant-preserving, ~62 ms behind (the studio's delay compensation lines it up);
//   LIVE mode: a delay line read at the corrected speed, ~3 ms, to hear yourself tuned while recording.
// It reports its latency as it changes (the mode), as SnapTune does, from the message thread.
// ORACLE corrects a take already recorded; PR7 TUNE corrects whatever plays through the channel, live.
namespace pr7s
{
    // (0.336.0) ORACLE's third sound engine: `input` shifted moment by moment by `shiftAt` (semitones at a moment,
    // seconds from the input's start) through SnapTune's Studio mode (TD-PSOLA: the formants stay), offline; the
    // engine's own delay taken off, so `out` lines up with `input`. False when there's nothing to shift.
    bool tuneShiftAlong (const juce::AudioBuffer<float>& input, double sampleRate, const std::function<float (double)>& shiftAt,
                         juce::AudioBuffer<float>& out);

    class TuneEffect final : public juce::AudioPluginInstance, private juce::AsyncUpdater
    {
    public:
        TuneEffect();
        ~TuneEffect() override;

        static juce::String effectName();               // "PR7 TUNE"
        static juce::String identifier();               // "pr7s:tune" (the description's fileOrIdentifier)
        static juce::PluginDescription description();   // how the insert menus list it and songs save it
        static bool isTune (const juce::PluginDescription&);

        const juce::String getName() const override { return effectName(); }
        void fillInPluginDescription (juce::PluginDescription&) const override;

        void prepareToPlay (double sampleRate, int maximumExpectedSamplesPerBlock) override;
        void releaseResources() override {}
        bool isBusesLayoutSupported (const BusesLayout&) const override;
        void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
        void processBlockBypassed (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
        using AudioPluginInstance::processBlock;

        double getTailLengthSeconds() const override { return 0.0; }
        bool acceptsMidi() const override { return true; }   // (MIDI target notes)
        bool producesMidi() const override { return false; }
        juce::AudioProcessorEditor* createEditor() override;
        bool hasEditor() const override { return true; }

        // SnapTune's factory presets as programs (key, scale and voice left as they are).
        int getNumPrograms() override;
        int getCurrentProgram() override { return program; }
        void setCurrentProgram (int) override;
        const juce::String getProgramName (int) override;
        void changeProgramName (int, const juce::String&) override {}

        void getStateInformation (juce::MemoryBlock&) override;
        void setStateInformation (const void*, int) override;

        juce::AudioProcessorValueTreeState& getState() noexcept { return state; }
        // The key (0 = C .. 11) and scale (snaptune::Scale) at once (the studio sets the song's key when it's added).
        void setKey (int pitchClass, snaptune::Scale);
        snaptune::EngineSettings readSettings() const;

    private:
        void run (juce::AudioBuffer<float>&, juce::MidiBuffer&, bool bypassed);
        void handleAsyncUpdate() override;
        void setValue (const char* id, float value);

        juce::AudioProcessorValueTreeState state;
        snaptune::AutoTuneEngine engine;
        std::atomic<int> latencyToReport { 0 };
        int program = 0;
        std::atomic<float>* key = nullptr, * scale = nullptr, * retune = nullptr, * humanize = nullptr, * amount = nullptr,
                          * formant = nullptr, * tracking = nullptr, * mix = nullptr, * voice = nullptr, * midi = nullptr,
                          * mode = nullptr, * transition = nullptr, * keepVibrato = nullptr, * vibratoDepth = nullptr,
                          * vibratoAdd = nullptr, * vibratoRate = nullptr, * vibratoDelay = nullptr;
        std::array<std::atomic<float>*, 12> notes {};
    };
}
