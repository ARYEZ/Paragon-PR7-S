#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include "TestHelpers.h"
#include "engine/Studio.h"
#include "engine/EditHistory.h"

#include <set>

using Catch::Matchers::WithinAbs;
using namespace pr7s;

// (0.248.0) The CHANNEL STRIP: PR7-C's modules on the studio's channels.

namespace
{
    // An instrument playing a sine on each side (its own phase per side), so levels and harmonics can be read.
    struct Sine final : TestPlugin
    {
        Sine (float hzToUse, float levelToUse, float rightLevel = -1.0f)
            : TestPlugin (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
              hz (hzToUse), left (levelToUse), right (rightLevel < 0.0f ? levelToUse : rightLevel)
        {
            instrument = true;
            name = "Sine";
        }
        void prepareToPlay (double rate, int) override { sampleRate = rate; phase = 0.0; }
        void processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&) override
        {
            for (int i = 0; i < buffer.getNumSamples(); ++i)
            {
                const auto v = (float) std::sin (phase);
                phase += juce::MathConstants<double>::twoPi * hz / sampleRate;
                buffer.setSample (0, i, v * left);
                if (buffer.getNumChannels() > 1)
                    buffer.setSample (1, i, v * right);
            }
        }
        double hz, sampleRate = 48000.0, phase = 0.0;
        float left, right;
    };

    struct Desk
    {
        Engine engine;
        Project project;
        Desk() { engine.prepare (48000.0, 512); }
        Track& addTrack (int id, std::unique_ptr<juce::AudioPluginInstance> plugin)
        {
            Track track;
            track.id = id;
            project.tracks.push_back (track);
            engine.setInstrument (id, std::move (plugin));
            engine.update (project);
            return project.tracks.back();
        }
        Track& track (int id) { return *project.findTrack (id); }
        std::pair<std::vector<float>, std::vector<float>> render (int samples)
        {
            engine.update (project);
            std::vector<float> right;
            auto left = renderSamples (engine, samples, 512, &right);
            return { left, right };
        }
    };

    float rmsDb (const std::vector<float>& s, size_t from) { return juce::Decibels::gainToDecibels (rmsOf (s, from), -200.0f); }
}

TEST_CASE ("Channel strip: off it changes nothing; any module on delays the sound its constant 7 samples, told to the compensation", "[engine][strip]")
{
    // Off: exactly the tone.
    Desk plain;
    plain.addTrack (1, std::make_unique<Sine> (440.0, 0.5f));
    const auto clean = plain.render (4096).first;

    Desk off;
    off.addTrack (1, std::make_unique<Sine> (440.0, 0.5f));
    CHECK_FALSE (off.track (1).strip.inUse());
    CHECK (off.render (4096).first == clean);
    CHECK (off.engine.getTotalLatency() == 0);

    // A module on that changes nothing at its settings (STEREO WIDTH at 100 %): the sound 7 samples late.
    Desk on;
    on.addTrack (1, std::make_unique<Sine> (440.0, 0.5f));
    on.track (1).strip.stereo.widthOn = true;
    const auto late = on.render (4096).first;
    CHECK (on.engine.getTotalLatency() == ChannelStrip::latencySamples);
    CHECK (on.engine.getTrackLatency (1).first == ChannelStrip::latencySamples);
    for (size_t i = 2000; i < 4000; ++i)
        CHECK_THAT (late[i], WithinAbs (clean[i - 7], 1.0e-5));
}

TEST_CASE ("Channel strip: two tracks, one through its strip, still meet (the delay compensation lines them up)", "[engine][strip]")
{
    // Track 1 through its strip (7 samples), track 2 without: track 2 held back 7, the sum one tone.
    Desk desk;
    desk.addTrack (1, std::make_unique<Sine> (440.0, 0.25f));
    desk.addTrack (2, std::make_unique<Sine> (440.0, 0.25f));
    desk.track (1).strip.stereo.widthOn = true;
    const auto together = desk.render (8192).first;
    CHECK (desk.engine.getTrackLatency (2).second == ChannelStrip::latencySamples);
    // The two sum to one tone at 0.5: its peak is 0.5, not the lower peak of two out of step.
    float peak = 0.0f;
    for (size_t i = 6000; i < 8000; ++i)
        peak = juce::jmax (peak, std::abs (together[i]));
    CHECK_THAT (peak, WithinAbs (0.5, 2.0e-3));
}

TEST_CASE ("Channel strip: the compressor turns a loud tone down by its ratio over the threshold; MAKE UP adds", "[engine][strip]")
{
    // A tone peaking at 0.707 (-3 dBFS; RMS -6 dB), VCA 4:1 at -26 dB.
    Desk desk;
    desk.addTrack (1, std::make_unique<Sine> (1000.0, 0.70710678f));
    auto& c = desk.track (1).strip.comp;
    c.on = true;
    c.thresholdDb = -26.0f;
    c.ratio = 4.0f;
    c.character = 0;
    c.attackMs = 1.0f;
    c.releaseMs = 100.0f;
    const auto out = desk.render (48000).first;
    const auto level = rmsDb (out, 24000);
    INFO ("level " << level);
    // PR7-C reads a sine as its peak (-3 dBFS here): 23 dB over, 4:1 takes 17.25 dB off the -6 dB RMS.
    CHECK_THAT (level, WithinAbs (-6.0 - 23.0 * 0.75, 1.0));
    CHECK (desk.engine.getStripReduction (1, true) > 10.0f);
    // MAKE UP 6 dB: 6 dB louder.
    desk.track (1).strip.comp.makeUpDb = 6.0f;
    const auto louder = rmsDb (desk.render (48000).first, 24000);
    CHECK_THAT (louder - level, WithinAbs (6.0, 0.5));
}

TEST_CASE ("Channel strip: the gate shuts a quiet tone down by its range, leaves a loud one alone", "[engine][strip]")
{
    Desk quiet;
    quiet.addTrack (1, std::make_unique<Sine> (1000.0, 0.01f));   // about -43 dBFS
    auto& g = quiet.track (1).strip.gate;
    g.on = true;
    g.thresholdDb = -20.0f;
    g.rangeDb = 40.0f;
    const auto shut = rmsDb (quiet.render (48000).first, 24000);
    CHECK (shut < -43.0f - 35.0f);

    Desk loud;
    loud.addTrack (1, std::make_unique<Sine> (1000.0, 0.5f));
    loud.track (1).strip.gate = g;
    const auto open = rmsDb (loud.render (48000).first, 24000);
    CHECK_THAT (open, WithinAbs (juce::Decibels::gainToDecibels (0.5f / std::sqrt (2.0f)), 0.2));
}

TEST_CASE ("Channel strip: saturation adds harmonics; stereo width 0 makes it mono; the console colour's noise is there", "[engine][strip]")
{
    // SATURATION pushed: a 500 Hz tone gains its 2nd and 3rd harmonics.
    Desk sat;
    sat.addTrack (1, std::make_unique<Sine> (500.0, 0.5f));
    sat.track (1).strip.sat = { true, 24.0f, 50.0f, false, 100.0f };
    const auto driven = sat.render (24000).first;
    const auto fundamental = levelAt (driven, 500.0, 48000.0, 8000, 24000);
    CHECK (levelAt (driven, 1000.0, 48000.0, 8000, 24000) / fundamental > 0.01f);
    CHECK (levelAt (driven, 1500.0, 48000.0, 8000, 24000) / fundamental > 0.01f);

    // STEREO WIDTH 0: the sides gone, left = right.
    Desk wide;
    wide.addTrack (1, std::make_unique<Sine> (300.0, 0.6f, 0.1f));
    wide.track (1).strip.stereo.widthOn = true;
    wide.track (1).strip.stereo.width = 0.0f;
    const auto [l, r] = wide.render (24000);
    for (size_t i = 12000; i < 24000; i += 97)
        CHECK_THAT (l[i], WithinAbs (r[i], 1.0e-4));

    // V GAIN: the noise floor on a silent track (an instrument playing nothing).
    Desk noise;
    noise.addTrack (1, std::make_unique<Sine> (300.0, 0.0f));
    noise.track (1).strip.colour = { true, 0.0f, 100.0f, 9, false };
    const auto hiss = rmsDb (noise.render (48000).first, 24000);
    INFO ("hiss " << hiss);
    CHECK (hiss > -75.0f);
    CHECK (hiss < -55.0f);
}

TEST_CASE ("Channel strip: saved with the song, undone, in the history, in track presets; RANDOM CH gives each its own", "[strip]")
{
    Studio studio (false);
    const auto id = studio.getProject().tracks[0].id;
    auto strip = *studio.getChannelStrip (id);
    strip.comp.on = true;
    strip.comp.character = 3;
    strip.comp.thresholdDb = -22.0f;
    strip.colour.on = true;
    strip.colour.channel = 14;
    studio.setChannelStrip (id, strip);
    CHECK (studio.getChannelStrip (id)->comp.character == 3);
    CHECK (studio.getHistory()[(size_t) studio.getHistoryPosition()].action == "Channel Strip");

    // The song's file: there and back.
    const auto xml = studio.getProject().toXml();
    const auto back = Project::fromXml (*xml);
    REQUIRE (back.has_value());
    CHECK (back->findTrack (id)->strip == strip.limited());

    // Undo.
    studio.undo();
    CHECK (studio.getChannelStrip (id)->isDefault());
    studio.redo();
    CHECK (studio.getChannelStrip (id)->comp.on);

    // A track preset carries it.
    const auto preset = studio.makeTrackPreset (id);
    REQUIRE (preset != nullptr);
    const auto other = studio.addTrack ({});
    juce::String error;
    REQUIRE (studio.applyTrackPreset (other, *preset, error));
    CHECK (studio.getChannelStrip (other)->comp.character == 3);

    // The master has one; a folder none.
    CHECK (studio.getChannelStrip (Engine::masterBus) != nullptr);

    // RANDOM CH: every strip with its colour on gets a channel of its own (and the next, ANALOG).
    for (int n = 0; n < 6; ++n)
    {
        const auto t = studio.addTrack ({});
        studio.setChannelStrip (t, strip);
    }
    studio.randomiseConsoleChannels (std::nullopt);
    std::set<int> used;
    auto clashes = 0;
    for (const auto& t : studio.getProject().tracks)
        if (t.strip.colour.on)
            for (const auto c : { t.strip.colour.channel, t.strip.colour.channel % ChannelStrip::consoleChannels + 1 })
                clashes += used.insert (c).second ? 0 : 1;
    CHECK (clashes == 0);
    CHECK (used.size() >= 14u);
}

#include "ui/StripEditor.h"

TEST_CASE ("Channel strip: the window's knobs and keys are the studio's settings, a knob let go one undo step", "[strip][ui]")
{
    Studio studio (false);
    const auto id = studio.getProject().tracks[0].id;
    StripEditor editor (studio, id);
    editor.setSize (StripEditor::preferredWidth, StripEditor::preferredHeight);
    for (int m = 0; m < StripEditor::numModules; ++m)
        CHECK_FALSE (editor.getModuleArea (m).isEmpty());

    editor.clickKey ("comp.on");
    CHECK (studio.getChannelStrip (id)->comp.on);
    CHECK (editor.isKeyLit ("comp.on"));
    editor.clickKey ("comp.fet");
    CHECK (studio.getChannelStrip (id)->comp.character == 2);
    CHECK_FALSE (editor.findControl ("comp.distortion1")->isEnabled());   // (MODERN only)
    editor.clickKey ("comp.modern");
    CHECK (editor.findControl ("comp.distortion1")->isEnabled());

    const auto before = studio.getHistoryPosition();
    editor.setKnob ("comp.threshold", -31.4);
    CHECK_THAT (studio.getChannelStrip (id)->comp.thresholdDb, WithinAbs (-31.4, 1.0e-4));
    CHECK (studio.getHistoryPosition() == before + 1);
    editor.setKnob ("colour.channel", 40.0);
    CHECK (studio.getChannelStrip (id)->colour.channel == 40);

    // An undo shows in the window.
    studio.undo();
    editor.setBus (id);
    CHECK (editor.getKnob ("colour.channel") == 1.0);

    // Every control has a tooltip.
    for (const auto* control : { "gate.on", "gate.threshold", "sc.listen", "comp.ratio", "sat.drive", "colour.random", "stereo.amount" })
    {
        INFO (control);
        auto* c = dynamic_cast<juce::SettableTooltipClient*> (editor.findControl (control));
        REQUIRE (c != nullptr);
        CHECK (c->getTooltip().isNotEmpty());
    }
}

namespace
{
    const StripPreset* factoryNamed (const juce::String& name)
    {
        for (const auto& p : factoryStripPresets())
            if (p.name == name)
                return &p;
        return nullptr;
    }
}

TEST_CASE ("STRIP PRESETS 0.249.0: PR7-C's factory presets as strips, what the strip hasn't named, EQ-only ones left out", "[strip][strippresets]")
{
    const auto& presets = factoryStripPresets();
    CHECK (presets.size() > 100);
    for (const auto& p : presets)
    {
        CHECK (p.strip.inUse());
        CHECK (p.strip == p.strip.limited());
        CHECK (stripPresetGroups().contains (p.group));
        CHECK (p.slot.length() == 3);
    }

    // A01 Kick Punch: hpf (30) + gate (-30, 30, fast, 50, 150) + comp (fet, -14, 4, 15, 200, 2) + three EQ bells.
    const auto* kick = factoryNamed ("Kick Punch");
    REQUIRE (kick != nullptr);
    CHECK (kick->slot == "A01");
    CHECK (kick->group == "Drums");
    CHECK (kick->strip.gate.on);
    CHECK (kick->strip.gate.thresholdDb == -30.0f);
    CHECK (kick->strip.gate.rangeDb == 30.0f);
    CHECK (kick->strip.gate.attack == 0);
    CHECK (kick->strip.gate.holdMs == 50.0f);
    CHECK (kick->strip.gate.releaseMs == 150.0f);
    CHECK (kick->strip.comp.on);
    CHECK (kick->strip.comp.character == 2);
    CHECK (kick->strip.comp.thresholdDb == -14.0f);
    CHECK (kick->strip.comp.ratio == 4.0f);
    CHECK (kick->strip.comp.attackMs == 15.0f);
    CHECK (kick->strip.comp.releaseMs == 200.0f);
    CHECK (kick->strip.comp.makeUpDb == 2.0f);
    CHECK_FALSE (kick->strip.sat.on);
    CHECK_FALSE (kick->strip.colour.on);
    CHECK (kick->leftOut == "EQ, HPF");

    // A09 Drum Bus Glue: the HPF on SC becomes the SC FILTER; saturation and colour carried.
    const auto* glue = factoryNamed ("Drum Bus Glue");
    REQUIRE (glue != nullptr);
    CHECK (glue->strip.sc.on);
    CHECK (glue->strip.sc.hpf == 60.0f);
    CHECK (glue->strip.comp.autoRelease);
    CHECK (glue->strip.sat.on);
    CHECK (glue->strip.sat.driveDb == 6.0f);
    CHECK (glue->strip.sat.harmonics == 50.0f);
    CHECK (glue->strip.sat.mix == 70.0f);
    CHECK (glue->strip.colour.on);
    CHECK (glue->strip.colour.thd == 30.0f);
    CHECK (glue->leftOut.isEmpty());

    // Width and mono maker; the limiter named.
    const auto* wide = factoryNamed ("Master Wide");
    REQUIRE (wide != nullptr);
    CHECK (wide->strip.stereo.monoOn);
    CHECK (wide->strip.stereo.monoHz == 120.0f);
    CHECK (wide->strip.stereo.widthOn);
    CHECK (wide->strip.stereo.width == 120.0f);
    CHECK (wide->leftOut == "LIMITER");

    // Only a limiter: nothing the strip has, not listed. Filters, EQ and saturation: the saturation and width.
    CHECK (factoryNamed ("Master Transparent Limit") == nullptr);
    const auto* phone = factoryNamed ("Telephone Vocal");
    REQUIRE (phone != nullptr);
    CHECK (phone->strip.sat.vcaClip);
    CHECK (phone->strip.stereo.widthOn);
    CHECK (phone->strip.stereo.width == 0.0f);
    CHECK (phone->leftOut == "EQ, HPF, LPF");
    // Every name once.
    std::set<juce::String> names;
    for (const auto& p : presets)
        CHECK (names.insert (p.name).second);
}

TEST_CASE ("STRIP PRESETS 0.249.0: applied as one undo step keeping the console channel; saved, listed, menu, deleted", "[strip][strippresets]")
{
    juce::TemporaryFile folderFile;
    const auto folder = folderFile.getFile();
    Studio studio (false);
    studio.setStripPresetFolderForTests (folder);
    const auto id = studio.getProject().tracks[0].id;

    auto strip = *studio.getChannelStrip (id);
    strip.colour.channel = 31;
    strip.colour.digital = true;
    studio.setChannelStrip (id, strip);
    const auto before = studio.getHistoryPosition();

    const auto* glue = factoryNamed ("Drum Bus Glue");
    REQUIRE (glue != nullptr);
    REQUIRE (studio.applyStripPreset (id, *glue));
    const auto& now = *studio.getChannelStrip (id);
    CHECK (now.comp.on);
    CHECK (now.colour.on);
    CHECK (now.colour.channel == 31);   // the channel's own
    CHECK (now.colour.digital);
    CHECK (studio.getHistoryPosition() == before + 1);
    studio.undo();
    CHECK_FALSE (studio.getChannelStrip (id)->comp.on);
    studio.redo();

    // Saved: a file in the folder, listed after ours, its settings back; a taken name gets " 2".
    const auto file = studio.saveStripPreset (id, "My Bus");
    REQUIRE (file.has_value());
    CHECK (file->getFileName() == "My Bus.pr7strip");
    CHECK (studio.saveStripPreset (id, "My Bus")->getFileName() == "My Bus 2.pr7strip");
    auto presets = studio.getStripPresets();
    CHECK (presets.size() == factoryStripPresets().size() + 2);
    const auto& mine = presets[factoryStripPresets().size()];
    CHECK_FALSE (mine.factory);
    CHECK (mine.name == "My Bus");
    CHECK (presets[factoryStripPresets().size() + 1].name == "My Bus 2");
    CHECK (mine.strip == *studio.getChannelStrip (id));

    // The menu: ours and yours chosen by their ids.
    auto menu = StripEditor::makeMenu (studio, presets);
    CHECK (menu.getNumItems() > 5);
    studio.setChannelStrip (id, {});
    const auto* kickIndex = factoryNamed ("Kick Punch");
    const auto kickAt = (int) (kickIndex - factoryStripPresets().data());
    StripEditor::menuChosen (studio, id, StripEditor::presetItems + kickAt, presets);
    CHECK (studio.getChannelStrip (id)->gate.on);
    CHECK (studio.getChannelStrip (id)->comp.character == 2);
    StripEditor::menuChosen (studio, id, StripEditor::presetItems + (int) factoryStripPresets().size(), presets);
    CHECK (studio.getChannelStrip (id)->sat.on);

    // Deleted (only yours, only in the folder).
    StripEditor::menuChosen (studio, id, StripEditor::deleteItems + (int) factoryStripPresets().size(), presets);
    CHECK_FALSE (file->exists());
    CHECK (studio.getStripPresets().size() == factoryStripPresets().size() + 1);
    CHECK_FALSE (studio.deleteStripPreset (juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("x.pr7strip")));
}

// (0.341.0) KEY: one track's strip listening to another (the bass ducking under the kick).
namespace
{
    // A "kick": a loud low sine for the first half of every `period` samples, silence the rest.
    struct Pulse final : TestPlugin
    {
        explicit Pulse (int periodToUse) : TestPlugin (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)), period (periodToUse)
        {
            instrument = true;
            name = "Pulse";
        }
        void prepareToPlay (double, int) override { at = 0; }
        void processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&) override
        {
            for (int i = 0; i < buffer.getNumSamples(); ++i, ++at)
            {
                const auto on = (at % period) < period / 2;
                const auto v = on ? 0.9f * (float) std::sin (juce::MathConstants<double>::twoPi * 60.0 * (double) at / 48000.0) : 0.0f;
                for (int c = 0; c < buffer.getNumChannels(); ++c)
                    buffer.setSample (c, i, v);
            }
        }
        int period;
        long long at = 0;
    };

    void duck (ChannelStrip& s, int keyTrack)
    {
        s.comp.on = true;
        s.comp.thresholdDb = -30.0f;
        s.comp.ratio = 10.0f;
        s.comp.character = 0;
        s.comp.attackMs = 1.0f;
        s.comp.releaseMs = 20.0f;
        s.sc.keyTrack = keyTrack;
    }

    // The level over the kick's halves and over its silent halves (period 24000, after the first second).
    std::pair<double, double> halves (const std::vector<float>& out)
    {
        std::vector<float> on, off;
        for (size_t i = 48000; i < out.size(); ++i)
        {
            const auto place = (int) (i % 24000);
            if (place > 2000 && place < 11000)
                on.push_back (out[i]);
            else if (place > 14000 && place < 23000)
                off.push_back (out[i]);
        }
        return { rmsDb (on, 0), rmsDb (off, 0) };
    }
}

TEST_CASE ("KEY 0.341.0: a bass's compressor keyed by the kick ducks only while the kick plays; unkeyed it doesn't move", "[engine][strip][key]")
{
    for (const auto viaGroup : { false, true })
    {
        INFO ("the key " << (viaGroup ? "a group channel the kick plays into" : "the kick itself"));
        Desk desk;
        desk.addTrack (1, std::make_unique<Sine> (110.0, 0.5f));   // the bass
        desk.addTrack (2, std::make_unique<Pulse> (24000));       // the kick
        desk.track (2).mute = true;                               // (heard only by the key: before its fader)
        auto key = 2;
        if (viaGroup)
        {
            // The kick into a group: the bass, a track, must wait for the group (a later pass) to hear it.
            Track group;
            group.id = 3;
            group.kind = Track::Kind::group;
            desk.project.tracks.push_back (group);
            desk.engine.addChannel (3, true);
            desk.track (2).mute = false;
            desk.track (2).output = 3;
            desk.track (3).mute = true;
            key = 3;
        }
        const auto plain = halves (desk.render (48000 * 3).first);
        CHECK_THAT (plain.first, WithinAbs (plain.second, 0.5));   // the bass alone, steady
        duck (desk.track (1).strip, key);
        const auto ducked = halves (desk.render (48000 * 3).first);
        INFO ("on the kick " << ducked.first << " dB, between " << ducked.second << " dB");
        CHECK (ducked.first < ducked.second - 10.0);   // down while the kick plays
        CHECK_THAT (ducked.second, WithinAbs (plain.second, 1.5));   // back up between hits
        // Its own sound (no key): the steady bass is compressed steadily, no pumping.
        desk.track (1).strip.sc.keyTrack = 0;
        const auto own = halves (desk.render (48000 * 3).first);
        CHECK_THAT (own.first, WithinAbs (own.second, 0.5));
    }
}

TEST_CASE ("KEY 0.341.0: a key after its fader follows the key track's volume; a silent key never ducks", "[engine][strip][key]")
{
    Desk desk;
    desk.addTrack (1, std::make_unique<Sine> (110.0, 0.5f));
    desk.addTrack (2, std::make_unique<Pulse> (24000));
    desk.track (2).volumeDb = -60.0f;   // the kick turned all the way down
    duck (desk.track (1).strip, 2);
    const auto pre = halves (desk.render (48000 * 3).first);
    CHECK (pre.first < pre.second - 10.0);   // before its fader: still ducks
    desk.track (1).strip.sc.keyPostFader = true;
    const auto post = halves (desk.render (48000 * 3).first);
    CHECK_THAT (post.first, WithinAbs (post.second, 1.0));   // after its fader: too quiet to duck
}

TEST_CASE ("KEY 0.341.0: no loops, saved with the song, gone with its track, the window's KEY menu", "[strip][key]")
{
    Studio studio (false);
    const auto bass = studio.getProject().tracks[0].id;
    const auto kick = studio.addTrack (Instrument {});
    const auto group = studio.addGroupChannel();
    const auto& p = studio.getProject();
    CHECK_FALSE (p.canKeyFrom (bass, bass));
    CHECK (p.canKeyFrom (bass, kick));
    CHECK (p.canKeyFrom (0, kick));   // the master may be keyed by any track

    auto strip = *studio.getChannelStrip (bass);
    strip.comp.on = true;
    strip.sc.keyTrack = kick;
    studio.setChannelStrip (bass, strip, true);
    CHECK (studio.getChannelStrip (bass)->sc.keyTrack == kick);
    CHECK (studio.getChannelStrip (bass)->summary().contains ("KEYED"));
    // The kick can't now be keyed by the bass (round in a loop): refused, its own sound.
    auto kickStrip = *studio.getChannelStrip (kick);
    kickStrip.comp.on = true;
    kickStrip.sc.keyTrack = bass;
    studio.setChannelStrip (kick, kickStrip, true);
    CHECK (studio.getChannelStrip (kick)->sc.keyTrack == 0);
    // Keyed by the group: the bass can no longer go into that group (it would wait for itself).
    strip.sc.keyTrack = group;
    studio.setChannelStrip (bass, strip, true);
    CHECK (studio.getChannelStrip (bass)->sc.keyTrack == group);
    CHECK_FALSE (p.canRouteTo (bass, group));
    CHECK (p.canRouteTo (kick, group));

    // Saved and read back; a key to a track the song lacks goes.
    const auto xml = p.toXml();
    const auto back = Project::fromXml (*xml);
    REQUIRE (back.has_value());
    REQUIRE (back->findTrack (bass) != nullptr);
    CHECK (back->findTrack (bass)->strip.sc.keyTrack == group);

    // The window: KEY lists the others, not itself; choosing one keys it.
    StripEditor editor (studio, bass);
    editor.setSize (StripEditor::preferredWidth, StripEditor::preferredHeight);
    const auto choices = editor.getKeyChoices();
    CHECK (std::none_of (choices.begin(), choices.end(), [&] (const auto& c) { return c.first == bass; }));
    CHECK (std::any_of (choices.begin(), choices.end(), [&] (const auto& c) { return c.first == kick; }));
    editor.setKeyTrack (kick);
    CHECK (studio.getChannelStrip (bass)->sc.keyTrack == kick);
    CHECK (editor.keyText (*studio.getChannelStrip (bass)).startsWith ("KEY: "));
    editor.setKeyTrack (0);
    CHECK (studio.getChannelStrip (bass)->sc.keyTrack == 0);
    editor.setKeyTrack (kick);

    // The kick removed: the bass listens to its own sound again.
    studio.removeTrack (kick);
    CHECK (studio.getChannelStrip (bass)->sc.keyTrack == 0);
}

TEST_CASE ("KEY 0.342.0: a note on a drum track keys the strip: the kick's C1 ducks the bass, its snare doesn't", "[engine][strip][key]")
{
    Desk desk;
    desk.addTrack (1, std::make_unique<Sine> (110.0, 0.5f));   // the bass
    desk.addTrack (2, std::make_unique<Sine> (60.0, 0.0f));    // the kit (silent here: only its notes count)
    Part part;
    part.length = 64.0;
    for (int beat = 0; beat < 16; ++beat)
    {
        part.notes.push_back ({ (double) beat, 0.1, 36, 1.0f });         // C1: the kick, on every beat
        part.notes.push_back ({ (double) beat + 0.5, 0.1, 38, 1.0f });   // D1: the snare, between
    }
    desk.track (2).parts.push_back (part);
    duck (desk.track (1).strip, 2);
    desk.track (1).strip.sc.keyNote = 36;
    desk.engine.play();
    const auto out = desk.render (48000 * 4).first;   // (120 BPM: a beat every 24000 samples)
    std::vector<float> kick, snare, rest;
    for (size_t i = 48000; i < out.size(); ++i)
    {
        const auto place = (int) (i % 24000);
        if (place > 300 && place < 2600)
            kick.push_back (out[i]);
        else if (place > 12300 && place < 14600)
            snare.push_back (out[i]);
        else if ((place > 6000 && place < 11000) || place > 18000)
            rest.push_back (out[i]);
    }
    const auto k = rmsDb (kick, 0), s = rmsDb (snare, 0), r = rmsDb (rest, 0);
    INFO ("kick " << k << " dB, snare " << s << " dB, between " << r << " dB");
    CHECK (k < r - 10.0);                  // down on the kick
    CHECK_THAT (s, WithinAbs (r, 1.0));    // the snare's note leaves it alone
    // The window: a note on the kit track; its text names it.
    Studio studio (false);
    const auto bass = studio.getProject().tracks[0].id;
    const auto kit = studio.addTrack (Instrument {});
    StripEditor editor (studio, bass);
    editor.setKeyTrack (kit, 36);
    CHECK (studio.getChannelStrip (bass)->sc.keyNote == 36);
    CHECK (editor.keyText (*studio.getChannelStrip (bass)).contains ("C1"));
    // Its sound again: no note.
    editor.setKeyTrack (kit);
    CHECK (studio.getChannelStrip (bass)->sc.keyNote == -1);
    // A note on an audio track can't be: its sound.
    const auto audio = studio.addAudioTrack (false);
    auto strip = *studio.getChannelStrip (bass);
    strip.sc.keyTrack = audio;
    strip.sc.keyNote = 36;
    studio.setChannelStrip (bass, strip, true);
    CHECK (studio.getChannelStrip (bass)->sc.keyNote == -1);
    // Saved with the song.
    editor.setKeyTrack (kit, 36);
    const auto back = Project::fromXml (*studio.getProject().toXml());
    REQUIRE (back.has_value());
    CHECK (back->findTrack (bass)->strip.sc.keyNote == 36);
}
