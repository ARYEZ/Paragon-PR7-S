#include "TuneEffect.h"

// The parameters and the factory presets are SnapTune 2.4.0's (Source/Parameters.h, Source/Presets.h; AGPL-3.0),
// with the same ids, ranges and defaults, so its settings read the same.
namespace
{
    using namespace snaptune;

    namespace ids
    {
        constexpr const char* key = "key";
        constexpr const char* scale = "scale";
        constexpr const char* retune = "retune";
        constexpr const char* humanize = "humanize";
        constexpr const char* amount = "amount";
        constexpr const char* formant = "formant";
        constexpr const char* tracking = "tracking";
        constexpr const char* mix = "mix";
        constexpr const char* voice = "voice";
        constexpr const char* midi = "midi";
        constexpr const char* mode = "mode";
        constexpr const char* transition = "transition";
        constexpr const char* vibrato = "vibrato";
        constexpr const char* vibratoDepth = "vibratoDepth";
        constexpr const char* vibratoAdd = "vibratoAdd";
        constexpr const char* vibratoRate = "vibratoRate";
        constexpr const char* vibratoDelay = "vibratoDelay";
        juce::String note (int pitchClass) { return "note" + juce::String (pitchClass); }
    }

    const juce::StringArray voiceTypeNames { "Soprano", "Alto / Tenor", "Low Male", "Instrument" };
    const juce::StringArray modeNames { "Studio", "Live" };

    juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout()
    {
        using namespace juce;
        AudioProcessorValueTreeState::ParameterLayout layout;
        StringArray keys, scales;
        for (auto* name : noteNames)
            keys.add (name);
        for (auto* name : scaleNames)
            scales.add (name);
        auto percent = AudioParameterFloatAttributes().withLabel ("%").withStringFromValueFunction ([] (float v, int) { return String (roundToInt (v)) + " %"; });

        layout.add (std::make_unique<AudioParameterChoice> (ParameterID { ids::key, 1 }, "Key", keys, 0));
        layout.add (std::make_unique<AudioParameterChoice> (ParameterID { ids::scale, 1 }, "Scale", scales, 0));
        layout.add (std::make_unique<AudioParameterFloat> (
            ParameterID { ids::retune, 1 }, "Retune Speed", NormalisableRange<float> (0.0f, 400.0f, 0.1f, 0.4f), 20.0f,
            AudioParameterFloatAttributes().withLabel ("ms").withStringFromValueFunction ([] (float v, int) { return v < 0.5f ? String ("Hard") : String (roundToInt (v)) + " ms"; })));
        layout.add (std::make_unique<AudioParameterFloat> (ParameterID { ids::humanize, 1 }, "Humanize", NormalisableRange<float> (0.0f, 100.0f, 0.1f), 0.0f, percent));
        layout.add (std::make_unique<AudioParameterFloat> (ParameterID { ids::amount, 1 }, "Amount", NormalisableRange<float> (0.0f, 100.0f, 0.1f), 100.0f, percent));
        layout.add (std::make_unique<AudioParameterFloat> (
            ParameterID { ids::formant, 1 }, "Formant", NormalisableRange<float> (-5.0f, 5.0f, 0.01f), 0.0f,
            AudioParameterFloatAttributes().withLabel ("st").withStringFromValueFunction ([] (float v, int)
            {
                const float rounded = std::round (v * 10.0f) / 10.0f;
                return (rounded > 0.0f ? "+" : "") + String (rounded == 0.0f ? 0.0f : rounded, 1) + " st";
            })));
        layout.add (std::make_unique<AudioParameterFloat> (ParameterID { ids::tracking, 1 }, "Tracking", NormalisableRange<float> (0.0f, 100.0f, 0.1f), 50.0f, percent));
        layout.add (std::make_unique<AudioParameterFloat> (ParameterID { ids::mix, 1 }, "Mix", NormalisableRange<float> (0.0f, 100.0f, 0.1f), 100.0f, percent));
        layout.add (std::make_unique<AudioParameterChoice> (ParameterID { ids::voice, 1 }, "Voice", voiceTypeNames, 1));
        layout.add (std::make_unique<AudioParameterBool> (ParameterID { ids::midi, 1 }, "MIDI Target Notes", false));
        layout.add (std::make_unique<AudioParameterChoice> (ParameterID { ids::mode, 1 }, "Latency Mode", modeNames, 0));
        for (int pc = 0; pc < 12; ++pc)
            layout.add (std::make_unique<AudioParameterBool> (ParameterID { ids::note (pc), 1 }, String ("Custom ") + noteNames[(size_t) pc], true));
        layout.add (std::make_unique<AudioParameterFloat> (
            ParameterID { ids::transition, 2 }, "Note Transition", NormalisableRange<float> (0.0f, 500.0f, 0.1f, 0.4f), 0.0f,
            AudioParameterFloatAttributes().withLabel ("ms").withStringFromValueFunction ([] (float v, int) { return v < 0.5f ? String ("Auto") : String (roundToInt (v)) + " ms"; })));
        layout.add (std::make_unique<AudioParameterBool> (ParameterID { ids::vibrato, 2 }, "Keep Vibrato", false));
        layout.add (std::make_unique<AudioParameterFloat> (ParameterID { ids::vibratoDepth, 2 }, "Vibrato Depth", NormalisableRange<float> (0.0f, 200.0f, 0.1f), 100.0f, percent));
        layout.add (std::make_unique<AudioParameterFloat> (
            ParameterID { ids::vibratoAdd, 2 }, "Add Vibrato", NormalisableRange<float> (0.0f, 100.0f, 0.1f, 0.6f), 0.0f,
            AudioParameterFloatAttributes().withLabel ("ct").withStringFromValueFunction ([] (float v, int) { return v < 0.5f ? String ("Off") : String (roundToInt (v)) + " ct"; })));
        layout.add (std::make_unique<AudioParameterFloat> (
            ParameterID { ids::vibratoRate, 2 }, "Vibrato Rate", NormalisableRange<float> (3.0f, 9.0f, 0.01f), 5.5f,
            AudioParameterFloatAttributes().withLabel ("Hz").withStringFromValueFunction ([] (float v, int) { return String (v, 1) + " Hz"; })));
        layout.add (std::make_unique<AudioParameterFloat> (
            ParameterID { ids::vibratoDelay, 2 }, "Vibrato Delay", NormalisableRange<float> (0.0f, 1000.0f, 1.0f, 0.6f), 200.0f,
            AudioParameterFloatAttributes().withLabel ("ms").withStringFromValueFunction ([] (float v, int) { return String (roundToInt (v)) + " ms"; })));
        return layout;
    }

    struct FactoryPreset
    {
        const char* name;
        float retune, humanize, amount, formant, tracking, mix;
        float transition = 0.0f;
        bool keepVibrato = false;
        float vibratoDepth = 100.0f, vibratoAdd = 0.0f, vibratoRate = 5.5f, vibratoDelay = 200.0f;
    };

    constexpr FactoryPreset factoryPresets[] = {
        { "Hard Tune", 0.0f, 0.0f, 100.0f, 0.0f, 50.0f, 100.0f },
        { "Melodic Trap", 8.0f, 10.0f, 100.0f, 0.0f, 50.0f, 100.0f },
        { "Natural", 40.0f, 35.0f, 100.0f, 0.0f, 50.0f, 100.0f, 120.0f, true },
        { "Subtle Polish", 90.0f, 50.0f, 75.0f, 0.0f, 50.0f, 100.0f, 150.0f, true },
        { "Deep Robot", 0.0f, 0.0f, 100.0f, -4.0f, 50.0f, 100.0f },
        { "Bright Pop", 15.0f, 15.0f, 100.0f, 1.5f, 50.0f, 100.0f, 60.0f, true },
        { "Hard Tune Vibrato", 0.0f, 0.0f, 100.0f, 0.0f, 50.0f, 100.0f, 0.0f, false, 100.0f, 35.0f, 5.5f, 250.0f },
        { "Smooth Glide", 10.0f, 0.0f, 100.0f, 0.0f, 50.0f, 100.0f, 90.0f, true, 100.0f },
    };
    constexpr int numFactoryPresets = (int) (sizeof (factoryPresets) / sizeof (factoryPresets[0]));
}

namespace pr7s
{
    TuneEffect::TuneEffect()
        : AudioPluginInstance (BusesProperties().withInput ("Input", juce::AudioChannelSet::stereo(), true)
                                                .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
          state (*this, nullptr, "SnapTune", createParameterLayout())
    {
        key = state.getRawParameterValue (ids::key);
        scale = state.getRawParameterValue (ids::scale);
        retune = state.getRawParameterValue (ids::retune);
        humanize = state.getRawParameterValue (ids::humanize);
        amount = state.getRawParameterValue (ids::amount);
        formant = state.getRawParameterValue (ids::formant);
        tracking = state.getRawParameterValue (ids::tracking);
        mix = state.getRawParameterValue (ids::mix);
        voice = state.getRawParameterValue (ids::voice);
        midi = state.getRawParameterValue (ids::midi);
        mode = state.getRawParameterValue (ids::mode);
        transition = state.getRawParameterValue (ids::transition);
        keepVibrato = state.getRawParameterValue (ids::vibrato);
        vibratoDepth = state.getRawParameterValue (ids::vibratoDepth);
        vibratoAdd = state.getRawParameterValue (ids::vibratoAdd);
        vibratoRate = state.getRawParameterValue (ids::vibratoRate);
        vibratoDelay = state.getRawParameterValue (ids::vibratoDelay);
        for (int pc = 0; pc < 12; ++pc)
            notes[(size_t) pc] = state.getRawParameterValue (ids::note (pc));
    }

    TuneEffect::~TuneEffect() { cancelPendingUpdate(); }

    juce::String TuneEffect::effectName() { return "PR7 TUNE"; }
    juce::String TuneEffect::identifier() { return "pr7s:tune"; }

    juce::PluginDescription TuneEffect::description()
    {
        juce::PluginDescription d;
        d.name = d.descriptiveName = effectName();
        d.pluginFormatName = "PR7-S";
        d.category = "Pitch Correction";
        d.manufacturerName = "Paragon (SnapTune's engine)";
        d.version = "2.4.0";
        d.fileOrIdentifier = identifier();
        d.uniqueId = d.deprecatedUid = 0x50374e54;   // "P7NT"
        d.isInstrument = false;
        d.numInputChannels = d.numOutputChannels = 2;
        return d;
    }

    bool TuneEffect::isTune (const juce::PluginDescription& d) { return d.fileOrIdentifier == identifier(); }

    void TuneEffect::fillInPluginDescription (juce::PluginDescription& d) const { d = description(); }

    bool TuneEffect::isBusesLayoutSupported (const BusesLayout& layouts) const
    {
        const auto& in = layouts.getMainInputChannelSet();
        const auto& out = layouts.getMainOutputChannelSet();
        if (out != juce::AudioChannelSet::mono() && out != juce::AudioChannelSet::stereo())
            return false;
        return in == out;
    }

    void TuneEffect::prepareToPlay (double sampleRate, int)
    {
        engine.setSettings (readSettings());
        engine.prepare (sampleRate, std::max (getTotalNumInputChannels(), getTotalNumOutputChannels()));
        latencyToReport = engine.getLatencySamples();
        setLatencySamples (engine.getLatencySamples());
    }

    snaptune::EngineSettings TuneEffect::readSettings() const
    {
        snaptune::EngineSettings s;
        s.key = juce::jlimit (0, 11, (int) key->load());
        s.scale = (snaptune::Scale) juce::jlimit (0, (int) snaptune::Scale::numScales - 1, (int) scale->load());
        s.retuneMs = retune->load();
        s.humanize = humanize->load() * 0.01f;
        s.amount = amount->load() * 0.01f;
        s.formantSemitones = formant->load();
        s.tracking = tracking->load() * 0.01f;
        s.mix = mix->load() * 0.01f;
        s.voice = (snaptune::VoiceType) juce::jlimit (0, (int) snaptune::VoiceType::numTypes - 1, (int) voice->load());
        s.midiTargets = midi->load() > 0.5f;
        s.mode = mode->load() > 0.5f ? snaptune::LatencyMode::live : snaptune::LatencyMode::studio;
        s.transitionMs = transition->load();
        s.keepVibrato = keepVibrato->load() > 0.5f;
        s.vibratoDepth = vibratoDepth->load() * 0.01f;
        s.vibratoAddCents = vibratoAdd->load();
        s.vibratoRateHz = vibratoRate->load();
        s.vibratoDelayMs = vibratoDelay->load();
        uint16_t custom = 0;
        for (int pc = 0; pc < 12; ++pc)
            if (notes[(size_t) pc]->load() > 0.5f)
                custom = (uint16_t) (custom | (1u << pc));
        s.customMask = custom;
        return s;
    }

    void TuneEffect::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages) { run (buffer, midiMessages, false); }

    void TuneEffect::processBlockBypassed (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages)
    {
        // (as SnapTune: it keeps running, so a bypassed tuner stays lined up and comes back in without a gap)
        run (buffer, midiMessages, true);
    }

    void TuneEffect::run (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages, bool bypassed)
    {
        juce::ScopedNoDenormals noDenormals;
        const int numSamples = buffer.getNumSamples();
        const int numIn = getTotalNumInputChannels();
        for (int ch = numIn; ch < getTotalNumOutputChannels(); ++ch)
            buffer.clear (ch, 0, numSamples);
        engine.setSettings (readSettings());
        const int numChannels = std::min (numIn, buffer.getNumChannels());
        if (numChannels == 0)
            return;
        auto* const* channels = buffer.getArrayOfWritePointers();
        int position = 0;
        for (const auto metadata : midiMessages)
        {
            const int eventPosition = juce::jlimit (0, numSamples, metadata.samplePosition);
            if (eventPosition > position)
            {
                engine.process (channels, numChannels, position, eventPosition - position, bypassed);
                position = eventPosition;
            }
            const auto message = metadata.getMessage();
            if (message.isNoteOn())
                engine.noteOn (message.getNoteNumber());
            else if (message.isNoteOff())
                engine.noteOff (message.getNoteNumber());
            else if (message.isAllNotesOff() || message.isAllSoundOff())
                engine.allNotesOff();
        }
        if (position < numSamples)
            engine.process (channels, numChannels, position, numSamples - position, bypassed);
        midiMessages.clear();
        if (engine.getLatencySamples() != latencyToReport.load())
        {
            latencyToReport = engine.getLatencySamples();
            triggerAsyncUpdate();
        }
    }

    void TuneEffect::handleAsyncUpdate() { setLatencySamples (latencyToReport.load()); }

    juce::AudioProcessorEditor* TuneEffect::createEditor() { return new juce::GenericAudioProcessorEditor (*this); }

    int TuneEffect::getNumPrograms() { return numFactoryPresets; }

    const juce::String TuneEffect::getProgramName (int index)
    {
        return juce::isPositiveAndBelow (index, numFactoryPresets) ? juce::String (factoryPresets[index].name) : juce::String();
    }

    void TuneEffect::setValue (const char* id, float value)
    {
        if (auto* p = state.getParameter (id))
            p->setValueNotifyingHost (p->convertTo0to1 (value));
    }

    void TuneEffect::setCurrentProgram (int index)
    {
        if (! juce::isPositiveAndBelow (index, numFactoryPresets))
            return;
        program = index;
        const auto& p = factoryPresets[index];
        setValue (ids::retune, p.retune);
        setValue (ids::humanize, p.humanize);
        setValue (ids::amount, p.amount);
        setValue (ids::formant, p.formant);
        setValue (ids::tracking, p.tracking);
        setValue (ids::mix, p.mix);
        setValue (ids::transition, p.transition);
        setValue (ids::vibrato, p.keepVibrato ? 1.0f : 0.0f);
        setValue (ids::vibratoDepth, p.vibratoDepth);
        setValue (ids::vibratoAdd, p.vibratoAdd);
        setValue (ids::vibratoRate, p.vibratoRate);
        setValue (ids::vibratoDelay, p.vibratoDelay);
    }

    void TuneEffect::setKey (int pitchClass, snaptune::Scale s)
    {
        setValue (ids::key, (float) juce::jlimit (0, 11, pitchClass));
        setValue (ids::scale, (float) (int) s);
    }

    void TuneEffect::getStateInformation (juce::MemoryBlock& destData)
    {
        if (auto xml = state.copyState().createXml())
            copyXmlToBinary (*xml, destData);
    }

    void TuneEffect::setStateInformation (const void* data, int sizeInBytes)
    {
        if (auto xml = getXmlFromBinary (data, sizeInBytes))
            if (xml->hasTagName (state.state.getType()))
            {
                for (auto* parameter : getParameters())
                    if (auto* ranged = dynamic_cast<juce::RangedAudioParameter*> (parameter))
                        if (xml->getChildByAttribute ("id", ranged->paramID) == nullptr)
                        {
                            auto* child = xml->createNewChildElement ("PARAM");
                            child->setAttribute ("id", ranged->paramID);
                            child->setAttribute ("value", ranged->convertFrom0to1 (ranged->getDefaultValue()));
                        }
                state.replaceState (juce::ValueTree::fromXml (*xml));
            }
    }
}

namespace pr7s
{
    bool tuneShiftAlong (const juce::AudioBuffer<float>& input, double sampleRate, const std::function<float (double)>& shiftAt,
                         juce::AudioBuffer<float>& out)
    {
        const auto channels = juce::jlimit (1, 2, input.getNumChannels());
        const auto n = input.getNumSamples();
        if (n <= 0 || ! shiftAt)
            return false;
        juce::ScopedNoDenormals noDenormals;
        snaptune::AutoTuneEngine engine;
        snaptune::EngineSettings s;
        s.mode = snaptune::LatencyMode::studio;
        s.scale = snaptune::Scale::chromatic;
        s.amount = 1.0f;
        s.mix = 1.0f;
        s.retuneMs = 0.0f;
        engine.setSettings (s);
        engine.externalCorrection = shiftAt;
        engine.prepare (sampleRate, channels);
        const auto latency = engine.getLatencySamples();
        juce::AudioBuffer<float> work (channels, n + latency);
        work.clear();
        for (int c = 0; c < channels; ++c)
            work.copyFrom (c, 0, input, c, 0, n);
        auto* const* p = work.getArrayOfWritePointers();
        for (int at = 0; at < n + latency; at += 512)
            engine.process (p, channels, at, juce::jmin (512, n + latency - at));
        out.setSize (input.getNumChannels(), n);
        for (int c = 0; c < input.getNumChannels(); ++c)
            out.copyFrom (c, 0, work, juce::jmin (c, channels - 1), latency, n);
        return true;
    }
}
