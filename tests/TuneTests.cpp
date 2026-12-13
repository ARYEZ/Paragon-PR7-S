// 0.336.0 (the owner: ML Studio's vocal tuning): PR7 TUNE, SnapTune 2.4.0's engine as one of the studio's insert
// effects, and ORACLE's third sound engine through its TD-PSOLA.

#include <catch2/catch_test_macros.hpp>

#include "engine/PluginHost.h"
#include "engine/Studio.h"
#include "engine/TuneEffect.h"
#include "engine/VariAudio.h"

#include <cmath>

using namespace pr7s;

namespace
{
    // The frequency of a steady tone between two samples, by its rising zero crossings.
    double frequencyOf (const float* x, int from, int to, double rate)
    {
        int first = -1, last = -1, count = 0;
        for (int i = juce::jmax (1, from); i < to; ++i)
            if (x[i - 1] < 0.0f && x[i] >= 0.0f)
            {
                if (first < 0) first = i;
                last = i;
                ++count;
            }
        return count > 1 ? (count - 1) * rate / (last - first) : 0.0;
    }

    // A voice-like tone (harmonics falling away) at `hz`.
    juce::AudioBuffer<float> toneAt (double hz, double rate, double seconds, int channels = 1)
    {
        juce::AudioBuffer<float> b (channels, (int) (rate * seconds));
        for (int i = 0; i < b.getNumSamples(); ++i)
        {
            double v = 0.0;
            for (int h = 1; h <= 6; ++h)
                v += 0.25 / h * std::sin (2.0 * juce::MathConstants<double>::pi * hz * h * i / rate);
            for (int c = 0; c < channels; ++c)
                b.setSample (c, i, (float) v);
        }
        return b;
    }
}

TEST_CASE ("0.336.0: PR7 TUNE pulls a sharp note onto the scale, and says how far behind it runs", "[tune]")
{
    constexpr double rate = 48000.0;
    TuneEffect tune;
    tune.setPlayConfigDetails (1, 1, rate, 512);
    tune.prepareToPlay (rate, 512);
    const auto studioLatency = tune.getLatencySamples();
    CHECK (studioLatency > (int) (0.03 * rate));   // (Studio: about 62 ms)
    CHECK (studioLatency < (int) (0.1 * rate));
    // A3 40 cents sharp, hard tune on the chromatic scale.
    if (auto* p = tune.getState().getParameter ("retune")) p->setValueNotifyingHost (0.0f);
    auto sound = toneAt (220.0 * std::pow (2.0, 0.4 / 12.0), rate, 3.0);
    juce::MidiBuffer midi;
    for (int at = 0; at < sound.getNumSamples(); at += 512)
    {
        const auto n = juce::jmin (512, sound.getNumSamples() - at);
        juce::AudioBuffer<float> view (sound.getArrayOfWritePointers(), 1, at, n);
        tune.processBlock (view, midi);
    }
    const auto heard = frequencyOf (sound.getReadPointer (0), (int) (1.5 * rate), (int) (2.9 * rate), rate);
    INFO ("heard " << heard << " Hz");
    CHECK (std::abs (heard - 220.0) < 1.0);   // (in, not 225.1)

    // LIVE mode runs only a few milliseconds behind (reported from the message thread, as SnapTune does).
    if (auto* p = tune.getState().getParameter ("mode")) p->setValueNotifyingHost (1.0f);
    juce::AudioBuffer<float> block (1, 512);
    block.clear();
    tune.processBlock (block, midi);
    tune.prepareToPlay (rate, 512);   // (the host's next set-up reads it; the studio's delay compensation asks every block)
    CHECK (tune.getLatencySamples() < (int) (0.01 * rate));
}

TEST_CASE ("0.336.0: PR7 TUNE's settings come back; its presets are its programs", "[tune]")
{
    TuneEffect a;
    a.setKey (9, snaptune::Scale::minor);
    a.setCurrentProgram (2);   // Natural
    CHECK (a.getProgramName (2) == "Natural");
    CHECK (a.getNumPrograms() == 8);
    juce::MemoryBlock state;
    a.getStateInformation (state);
    TuneEffect b;
    b.setStateInformation (state.getData(), (int) state.getSize());
    const auto s = b.readSettings();
    CHECK (s.key == 9);
    CHECK (s.scale == snaptune::Scale::minor);
    CHECK (std::abs (s.retuneMs - 40.0f) < 0.2f);
    CHECK (s.keepVibrato);
}

TEST_CASE ("0.336.0: PR7 TUNE first in the insert menus, on the song's key when added, saved with the song", "[tune]")
{
    Studio studio (false);
    const auto effects = studio.getPluginHost().getEffects();
    REQUIRE (! effects.isEmpty());
    CHECK (effects[0].name == "PR7 TUNE");
    const auto track = studio.addAudioTrack (false);
    juce::String error;
    REQUIRE (studio.addInsert (track, TuneEffect::description(), &error));
    auto* tune = dynamic_cast<TuneEffect*> (studio.getEngine().getEffect (track, 0));
    REQUIRE (tune != nullptr);
    const auto key = studio.chordTrackKeyAt (0.0);
    CHECK (tune->readSettings().key == key.pitchClass());
    CHECK (tune->readSettings().scale == (key.minor ? snaptune::Scale::minor : snaptune::Scale::major));
    CHECK (studio.hasEditor (tune));

    // Saved and opened again: still PR7 TUNE, with its settings.
    tune->setCurrentProgram (0);   // Hard Tune
    const auto file = juce::File::createTempFile (".pr7s");
    REQUIRE (studio.save (file));
    Studio again (false);
    juce::String problems;
    REQUIRE (again.open (file, problems));
    const auto* t = again.getProject().findTrack (track);
    REQUIRE (t != nullptr);
    REQUIRE (! t->inserts.empty());
    CHECK (TuneEffect::isTune (t->inserts[0].plugin));
    auto* back = dynamic_cast<TuneEffect*> (again.getEngine().getEffect (track, 0));
    REQUIRE (back != nullptr);
    CHECK (back->readSettings().retuneMs < 0.5f);
    file.deleteFile();
}

TEST_CASE ("0.336.0: ORACLE through PR7 TUNE's PSOLA: a note moved up lands where asked, the same length", "[tune]")
{
    constexpr double rate = 48000.0;
    const auto input = toneAt (220.0, rate, 1.5);
    juce::AudioBuffer<float> out;
    REQUIRE (tuneShiftAlong (input, rate, [] (double) { return 2.0f; }, out));
    CHECK (out.getNumSamples() == input.getNumSamples());
    const auto heard = frequencyOf (out.getReadPointer (0), (int) (0.5 * rate), (int) (1.4 * rate), rate);
    INFO ("heard " << heard);
    CHECK (std::abs (heard - 246.94) < 1.5);   // B3

    // In renderVariAudio: the shifter takes regions without a formant change, the stretcher the others.
    PitchAnalysis analysis;
    analysis.frames.resize ((size_t) (2.0 / analysis.hopSeconds) + 1);
    for (auto& f : analysis.frames)
        f.midi = 57.0f;
    std::vector<VariSegment> segments (2);
    segments[0].start = 0.2; segments[0].end = 0.6; segments[0].pitch = 57.0f; segments[0].shift = 2.0f;
    segments[1].start = 1.2; segments[1].end = 1.6; segments[1].pitch = 57.0f; segments[1].formant = 40.0f;
    const auto recording = toneAt (220.0, rate, 2.0);
    auto calls = 0;
    float asked = 0.0f;
    const RegionShift shifter = [&] (const juce::AudioBuffer<float>& in, double, const std::function<float (double)>& shiftAt,
                                     juce::AudioBuffer<float>& o)
    {
        ++calls;
        asked = shiftAt (0.25 + 0.2);
        o.setSize (in.getNumChannels(), in.getNumSamples());
        for (int i = 0; i < o.getNumSamples(); ++i)
            o.setSample (0, i, 0.123f);
        return true;
    };
    const auto made = renderVariAudio (recording, rate, analysis, segments, {}, nullptr, shifter);
    CHECK (calls == 1);
    CHECK (std::abs (asked - 2.0f) < 1.0e-4f);
    CHECK (made.getSample (0, (int) (0.4 * rate)) == 0.123f);
    CHECK (made.getSample (0, (int) (1.4 * rate)) != 0.123f);
}

TEST_CASE ("0.336.0: the studio's ORACLE engine choice: PR7 TUNE, the stretcher", "[tune]")
{
    Studio studio (false);
    CHECK_FALSE (studio.getTuneEngine());
    studio.setTuneEngine (true);
    CHECK (studio.usesTuneEngine());
    studio.setTuneEngine (false);
    CHECK_FALSE (studio.usesTuneEngine());
}
