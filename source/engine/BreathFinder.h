#pragma once

#include <juce_audio_basics/juce_audio_basics.h>

#include <cstdint>
#include <vector>

// (0.315.0, the owner chose it after comparing ORACLE with PitchNet) Breaths and "s" sounds in a monophonic
// recording, so ORACLE can turn them up or down on their own. Ported from PitchNet's breath and sibilance
// detector (AGPLv3, github.com/SessionLoops/PitchNet, after HachiTune; the version in its Sonaria fork,
// BreathSibilanceDetector.cpp), which builds on the pitch finder's decision of what's pitched:
//   1. every frame's energy in three bands (80-900 Hz, 0.9-3.5 kHz, 3.5-16 kHz) and its centroid;
//   2. the take's own background (a quiet percentile per band) and its singing level, so the gain doesn't matter;
//   3. an unpitched frame with its energy up high is "s"-like; one centred between 1 and 4.5 kHz, not periodic,
//      is breath-like (a pitched frame mostly up high and hardly periodic still counts as "s": the pitch finder
//      leaks a frame now and then);
//   4. those frames joined across short gaps into noises, each decided by its surroundings: short and touching
//      singing, a consonant; 150 ms or more, a breath (but an "s" edge against singing stays an "s");
//      "s" sounds within 175 ms of singing, breaths within a second.
// Frames on ORACLE's grid: frame i centred on i x `hopSeconds` (PitchAnalysis's 5 ms).
namespace pr7s
{
    enum class NoiseKind : std::uint8_t { none = 0, sibilant = 1, breath = 2 };

    // `pitched`: whether each frame is pitched (the pitch analysis'); past its end, not. `sound` mono or several
    // channels (mixed).
    std::vector<NoiseKind> findNoises (const juce::AudioBuffer<float>& sound, double sampleRate, double hopSeconds,
                                       const std::vector<bool>& pitched);

    // A gain for every sample of a recording `length` long from each frame's kind: `breathDb` on breaths,
    // `sibilantDb` on "s" sounds, 1 elsewhere, eased over 5 ms at every change. Empty when both are 0 dB.
    // -60 dB or less: silent.
    std::vector<float> noiseGains (const std::vector<NoiseKind>&, double hopSeconds, double sampleRate, int length,
                                   float breathDb, float sibilantDb);
}
