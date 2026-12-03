#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include "TestHelpers.h"
#include "engine/Studio.h"

using Catch::Matchers::WithinAbs;
using namespace pr7s;

namespace
{
    constexpr int beat = 24000;   // samples at 48 kHz, 120 BPM

    AutomationLane lane (AutomationLane::Target target, std::vector<AutomationPoint> points)
    {
        AutomationLane l;
        l.target = target;
        l.points = std::move (points);
        return l;
    }

    // A plugin's knob, as a hosted plugin's are.
    struct Knob final : juce::AudioPluginInstance::HostedParameter
    {
        float get() const { return value.load(); }
        float getValue() const override { return value.load(); }
        void setValue (float v) override { value = v; ++sets; }
        float getDefaultValue() const override { return 1.0f; }
        int sets = 0;   // (0.57.1: how often the engine set it)
        juce::String getName (int) const override { return "Level"; }
        juce::String getLabel() const override { return {}; }
        float getValueForText (const juce::String& text) const override { return text.getFloatValue(); }
        juce::String getParameterID() const override { return "level"; }
        std::atomic<float> value { 1.0f };
    };

    // An effect with one knob: it multiplies the sound by it (0 to 1).
    struct KnobEffect final : TestPlugin
    {
        KnobEffect() : TestPlugin (BusesProperties().withInput ("Input", juce::AudioChannelSet::stereo(), true)
                                                    .withOutput ("Output", juce::AudioChannelSet::stereo(), true))
        {
            name = "Knob";
            auto owned = std::make_unique<Knob>();
            knob = owned.get();
            addHostedParameter (std::move (owned));
        }
        void processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&) override
        {
            for (int c = 0; c < buffer.getNumChannels(); ++c)
                juce::FloatVectorOperations::multiply (buffer.getWritePointer (c), knob->get(), buffer.getNumSamples());
        }
        Knob* knob;
    };

    // An engine with one track playing a steady 1.0 on both sides.
    struct Desk
    {
        Engine engine;
        Project project;
        Desk()
        {
            engine.prepare (48000.0, 512);
            Track track;
            track.id = 1;
            track.automationRead = true;
            project.tracks.push_back (track);
            project.masterRead = true;
            engine.setInstrument (1, std::make_unique<SteadyTone> (1.0f, 1.0f));
            engine.update (project);
        }
        Track& track() { return project.tracks[0]; }
        std::vector<float> play (int samples, std::vector<float>* right = nullptr)
        {
            engine.update (project);
            engine.setPosition (0.0);
            engine.play();
            auto left = renderSamples (engine, samples, 512, right);
            engine.stop();
            return left;
        }
    };
}

TEST_CASE ("Automation lanes: the value between points, before and after them; mute jumps", "[automation]")
{
    auto volume = lane (AutomationLane::Target::volume, { { 1.0, 0.2f }, { 3.0, 0.6f }, { 3.0, 0.9f } });
    CHECK_FALSE (lane (AutomationLane::Target::volume, {}).valueAt (1.0).has_value());
    CHECK (*volume.valueAt (0.0) == 0.2f);                         // before the first: its value
    CHECK_THAT (*volume.valueAt (2.0), WithinAbs (0.4, 1.0e-6));   // half way: half way
    CHECK (*volume.valueAt (3.0) == 0.9f);                         // two at one beat: a jump, the last from there
    CHECK (*volume.valueAt (10.0) == 0.9f);                        // after the last: its value
    auto mute = lane (AutomationLane::Target::mute, { { 0.0, 0.0f }, { 2.0, 1.0f } });
    CHECK (*mute.valueAt (1.99) == 0.0f);   // no ramp: off until the point
    CHECK (*mute.valueAt (2.0) == 1.0f);

    // The fader's travel: -60 dB at the bottom, -12 half way, +6 at the top (as the mixer's fader).
    CHECK (volumeToTravel (-60.0f) == 0.0f);
    CHECK_THAT (volumeToTravel (-12.0f), WithinAbs (0.5, 1.0e-5));
    CHECK (volumeToTravel (6.0f) == 1.0f);
    CHECK_THAT (travelToVolume (volumeToTravel (-3.5f)), WithinAbs (-3.5, 1.0e-4));
    CHECK (panToTravel (-1.0f) == 0.0f);
    CHECK (travelToPan (0.75f) == 0.5f);
}

TEST_CASE ("Automation is saved and opened with the song: each track's lanes and the master's", "[automation][project]")
{
    Project project;
    Track track;
    track.id = 1;
    track.automationOpen = true;
    track.automationWrite = true;
    track.automation.push_back (lane (AutomationLane::Target::volume, { { 0.0, 0.7f }, { 4.0, 0.2f } }));
    auto knob = lane (AutomationLane::Target::insert, { { 2.0, 0.25f } });
    knob.slot = 3;
    knob.parameter = 7;
    knob.parameterName = "Drive";
    knob.muted = true;
    knob.shown = false;
    track.automation.push_back (knob);
    project.tracks.push_back (track);
    project.masterAutomation.push_back (lane (AutomationLane::Target::volume, { { 60.0, 0.8f }, { 64.0, 0.0f } }));

    const auto opened = Project::fromXml (*project.toXml());
    REQUIRE (opened.has_value());
    CHECK (opened->tracks[0].automationOpen);
    CHECK (opened->tracks[0].automationWrite);
    CHECK_FALSE (opened->tracks[0].automationRead);
    CHECK (opened->masterRead == project.masterRead);
    CHECK (opened->tracks[0].automation == project.tracks[0].automation);
    CHECK (opened->masterAutomation == project.masterAutomation);
}

TEST_CASE ("Volume, pan and mute automation play as the song goes, to within 32 samples; R off or the lane muted: not heard", "[automation][engine]")
{
    Desk desk;
    // The volume down from 0 dB at beat 0 to silent at beat 2 (the fader's travel in a straight line).
    desk.track().automation.push_back (lane (AutomationLane::Target::volume, { { 0.0, volumeToTravel (0.0f) }, { 2.0, 0.0f } }));
    auto heard = desk.play (beat * 3);
    CHECK_THAT (heard[0], WithinAbs (1.0, 1.0e-4));
    const auto halfWay = juce::Decibels::decibelsToGain (travelToVolume (volumeToTravel (0.0f) * 0.5f));
    CHECK_THAT (heard[(size_t) beat], WithinAbs (halfWay, 1.0e-3));
    CHECK (heard[(size_t) beat * 2 + 32] == 0.0f);
    CHECK (desk.engine.getMixNow (1).volumeDb == -60.0f);   // what the fader shows

    // R off, or the lane muted: the fader's own level (0 dB) all through.
    desk.track().automationRead = false;
    heard = desk.play (beat * 3);
    CHECK_THAT (heard[(size_t) beat * 2 + 100], WithinAbs (1.0, 1.0e-4));
    desk.track().automationRead = true;
    desk.track().automation[0].muted = true;
    heard = desk.play (beat * 3);
    CHECK_THAT (heard[(size_t) beat * 2 + 100], WithinAbs (1.0, 1.0e-4));

    // Mute from beat 1: silent from then (within the 32-sample step), heard before.
    desk.track().automation = { lane (AutomationLane::Target::mute, { { 0.0, 0.0f }, { 1.0, 1.0f } }) };
    heard = desk.play (beat * 2);
    CHECK_THAT (heard[(size_t) beat - 33], WithinAbs (1.0, 1.0e-4));
    CHECK (heard[(size_t) beat + 1] == 0.0f);
    CHECK (desk.engine.getMixNow (1).mute);

    // Pan hard right at beat 1: the left side goes.
    desk.track().automation = { lane (AutomationLane::Target::pan, { { 0.0, 0.5f }, { 1.0, 1.0f } }) };
    std::vector<float> right;
    heard = desk.play (beat * 2, &right);
    CHECK_THAT (heard[(size_t) beat / 2], WithinAbs (0.5, 1.0e-3));   // half way to the right: the left at half
    CHECK (heard[(size_t) beat + 100] == 0.0f);
    CHECK_THAT (right[(size_t) beat + 100], WithinAbs (1.0, 1.0e-4));
}

TEST_CASE ("Automation follows the playhead when stopped, and round the cycle", "[automation][engine]")
{
    Desk desk;
    desk.track().automation.push_back (lane (AutomationLane::Target::volume, { { 0.0, volumeToTravel (0.0f) }, { 4.0, volumeToTravel (-20.0f) } }));
    desk.engine.update (desk.project);
    desk.engine.setPosition (4.0);
    const auto stopped = renderSamples (desk.engine, 512);
    (void) stopped;
    CHECK_THAT (desk.engine.getMixNow (1).volumeDb, WithinAbs (-20.0, 1.0e-3));

    // A cycle over beats 0 to 2: back at the start, back to 0 dB.
    desk.project.loopOn = true;
    desk.project.loopStart = 0.0;
    desk.project.loopEnd = 2.0;
    const auto heard = desk.play (beat * 3);
    CHECK_THAT (heard[(size_t) beat * 2 + 10], WithinAbs (1.0, 1.0e-3));
}

TEST_CASE ("Plugin knobs and the master's volume are automated too", "[automation][engine]")
{
    Desk desk;
    auto effect = std::make_unique<KnobEffect>();
    auto* knob = effect->knob;
    desk.engine.insertEffect (1, 0, std::move (effect));
    desk.track().inserts.resize (1);
    auto level = lane (AutomationLane::Target::insert, { { 0.0, 1.0f }, { 1.0, 1.0f }, { 1.0, 0.25f } });
    level.slot = 0;
    desk.track().automation.push_back (level);
    auto heard = desk.play (beat * 2);
    CHECK_THAT (heard[100], WithinAbs (1.0, 1.0e-5));
    CHECK_THAT (heard[(size_t) beat + 512], WithinAbs (0.25, 1.0e-5));   // from the block after beat 1
    CHECK_THAT (knob->get(), WithinAbs (0.25, 1.0e-5));

    // The master fading out over beats 0 to 1.
    desk.track().automation.clear();
    knob->setValueNotifyingHost (1.0f);
    desk.project.masterAutomation.push_back (lane (AutomationLane::Target::volume, { { 0.0, volumeToTravel (0.0f) }, { 1.0, 0.0f } }));
    heard = desk.play (beat * 2);
    CHECK_THAT (heard[0], WithinAbs (1.0, 1.0e-4));
    CHECK (heard[(size_t) beat + 32] == 0.0f);
    CHECK (desk.engine.getMixNow (Engine::masterBus).volumeDb == -60.0f);
}

TEST_CASE ("The studio's automation: show/hide, append, a lane switched to another control keeps its points, remove, mute, R and W", "[automation][studio]")
{
    using T = AutomationLane::Target;
    Studio studio (false);
    const auto track = studio.getProject().tracks[0].id;
    CHECK (studio.getAutomation (track)->empty());

    // Show Automation the first time: a lane for the first control (volume).
    studio.setAutomationOpen (track, true);
    REQUIRE (studio.getAutomation (track)->size() == 1);
    CHECK (studio.getAutomation (track)->at (0).target == T::volume);
    CHECK (studio.isAutomationOpen (track));
    CHECK_THAT (studio.getControlValue (track, studio.getAutomation (track)->at (0)), WithinAbs (volumeToTravel (0.0f), 1.0e-6));

    // + : the next control (pan), then mute.
    studio.appendAutomationLane (track, 0);
    studio.appendAutomationLane (track, 1);
    REQUIRE (studio.getAutomation (track)->size() == 3);
    CHECK (studio.getAutomation (track)->at (1).target == T::pan);
    CHECK (studio.getAutomation (track)->at (2).target == T::mute);

    // Points: R comes on; undoable.
    CHECK_FALSE (studio.getAutomationRead (track));
    studio.setAutomationPoints (track, 0, { { 4.0, 0.2f }, { 0.0, 0.8f } });
    CHECK (studio.getAutomationRead (track));
    CHECK (studio.getAutomation (track)->at (0).points.front().beat == 0.0);   // in order
    studio.undo();
    CHECK (studio.getAutomation (track)->at (0).points.empty());
    studio.redo();
    CHECK (studio.getAutomation (track)->at (0).points.size() == 2);

    // The volume lane switched to mute: mute's lane comes here, volume's points are kept, hidden.
    const auto controls = studio.getAutomationControls (track);
    REQUIRE (controls.size() >= 3);
    studio.setLaneControl (track, 0, controls[2]);
    const auto* lanes = studio.getAutomation (track);
    REQUIRE (lanes->size() == 3);
    CHECK (lanes->at (0).target == T::mute);
    CHECK (lanes->at (1).target == T::pan);
    CHECK (lanes->at (2).target == T::volume);
    CHECK_FALSE (lanes->at (2).shown);
    CHECK (lanes->at (2).points.size() == 2);
    // And back: volume's lane, with its points, shown again in place.
    studio.setLaneControl (track, 0, controls[0]);
    lanes = studio.getAutomation (track);
    CHECK (lanes->at (0).target == T::volume);
    CHECK (lanes->at (0).shown);
    CHECK (lanes->at (0).points.size() == 2);

    // Mute Automation; Remove Unused Parameters; Remove Parameter.
    studio.setLaneMuted (track, 0, true);
    CHECK (studio.getAutomation (track)->at (0).muted);
    studio.removeUnusedAutomation (track);
    CHECK (studio.getAutomation (track)->size() == 1);
    studio.removeAutomationParameter (track, 0);
    CHECK (studio.getAutomation (track)->empty());
    CHECK_FALSE (studio.isAutomationOpen (track));

    // W turns R on; R and W for all (the master too).
    studio.setAutomationRead (track, false);
    studio.setAutomationWrite (track, true);
    CHECK (studio.getAutomationRead (track));
    CHECK (studio.anyAutomationWrite());
    studio.setAutomationWriteAll (false);
    CHECK_FALSE (studio.anyAutomationWrite());
    CHECK (studio.anyAutomationRead());
    studio.setAutomationReadAll (false);
    CHECK_FALSE (studio.anyAutomationRead());
    studio.setAutomationWriteAll (true);
    CHECK (studio.getAutomationRead (Engine::masterBus));

    // Show All Used Automation opens every track's lanes with points.
    studio.setAutomationPoints (Engine::masterBus, 0, {});   // no lane yet: nothing happens
    studio.setAutomationOpen (Engine::masterBus, true);
    studio.setAutomationPoints (Engine::masterBus, 0, { { 8.0, 0.5f } });
    studio.setAutomationOpen (Engine::masterBus, false);
    studio.showAllUsedAutomation();
    CHECK (studio.isAutomationOpen (Engine::masterBus));
    CHECK (studio.getAutomationControls (Engine::masterBus).size() == 1);   // the master: volume (no effects)
}

TEST_CASE ("An insert's automation goes with it; the others stay in their slots, with theirs", "[automation][studio]")
{
    Studio studio (false);
    const auto track = studio.getProject().tracks[0].id;
    for (const auto* name : { "One", "Two" })
    {
        Insert insert;
        insert.plugin.name = name;
        studio.addInsert (track, insert, timesEffect (1.0f, name));
    }
    studio.setAutomationOpen (track, true);
    auto lane = [&] (int slot)
    {
        Studio::AutomationControl control;
        control.target = AutomationLane::Target::insert;
        control.slot = slot;
        return control;
    };
    studio.appendAutomationLane (track, 0);   // pan
    studio.setLaneControl (track, 1, lane (0));
    studio.appendAutomationLane (track, 1);   // mute
    studio.setLaneControl (track, 2, lane (1));
    studio.setAutomationPoints (track, 1, { { 0.0, 0.5f } });
    studio.setAutomationPoints (track, 2, { { 0.0, 0.25f } });
    REQUIRE (studio.getAutomation (track)->size() == 3);

    studio.removeInsert (track, 0);
    const auto* lanes = studio.getAutomation (track);
    REQUIRE (lanes->size() == 2);
    CHECK (lanes->at (1).target == AutomationLane::Target::insert);
    CHECK (lanes->at (1).slot == 1);   // "Two", still in the second slot
    CHECK (lanes->at (1).points.front().value == 0.25f);
    studio.undo();   // the points' undo doesn't bring the removed effect's lane back
    CHECK (studio.getAutomation (track)->size() == 2);
}

TEST_CASE ("Writing automation: with W on while playing, moving the fader writes it (Touch); let go, it returns; one undo step", "[automation][studio]")
{
    using T = AutomationLane::Target;
    Studio studio (false);
    const auto track = studio.getProject().tracks[0].id;
    const auto volume = Studio::control (T::volume);
    const auto playTo = [&] (double beatNow)
    {
        while (studio.getEngine().getPosition() < beatNow - 1.0e-9)
            renderSamples (studio.getEngine(), juce::jmin (512, (int) std::ceil ((beatNow - studio.getEngine().getPosition()) * beat)));
    };

    // W off, or stopped: the fader just moves.
    studio.grabControl (track, volume);
    studio.setVolume (track, -6.0f);
    studio.releaseControl (track, volume);
    CHECK (studio.getAutomation (track)->empty());
    studio.setVolume (track, 0.0f);

    studio.setAutomationWrite (track, true);
    CHECK (studio.getAutomationRead (track));
    studio.play();
    playTo (1.0);
    studio.grabControl (track, volume);
    CHECK (studio.isWritingAutomation (track));
    studio.setVolume (track, -12.0f, false);
    playTo (2.0);
    studio.setVolume (track, -6.0f, false);
    playTo (3.0);
    // While held, the hand is heard (not a lane): the fader's level.
    CHECK_THAT (studio.getEngine().getMixNow (track).volumeDb, WithinAbs (-6.0, 1.0e-4));
    studio.setVolume (track, -6.0f, true);   // the drag's end, as the fader sends it
    studio.releaseControl (track, volume);
    CHECK_FALSE (studio.isWritingAutomation (track));
    studio.stop();

    const auto* lanes = studio.getAutomation (track);
    REQUIRE (lanes->size() == 1);
    const auto& lane = lanes->front();
    CHECK (lane.target == T::volume);
    REQUIRE (lane.points.size() >= 4);
    const auto valueAt = [&] (double b) { return travelToVolume (*lane.valueAt (b)); };
    CHECK_THAT (valueAt (0.5), WithinAbs (0.0, 1.0e-3));     // before the pass: as it was
    CHECK_THAT (valueAt (1.01), WithinAbs (-12.0, 0.6));     // the hand's -12, from where it was grabbed
    CHECK_THAT (valueAt (2.5), WithinAbs (-6.0, 1.0e-3));
    CHECK_THAT (valueAt (3.5), WithinAbs (0.0, 1.0e-3));     // let go: back to what it was (after the return time)
    CHECK_THAT (studio.getProject().tracks[0].volumeDb, WithinAbs (0.0, 1.0e-4));  // the fader's own setting, back (within rounding: macOS)
    CHECK (studio.getAutomationRead (track));

    // Played back: the fader follows the curve.
    studio.setPosition (2.5);
    renderSamples (studio.getEngine(), 512);
    CHECK_THAT (studio.getEngine().getMixNow (track).volumeDb, WithinAbs (-6.0, 1.0e-3));

    // The pass is one undo step.
    studio.undo();
    CHECK ((studio.getAutomation (track)->empty() || studio.getAutomation (track)->front().points.empty()));
}

TEST_CASE ("Writing automation: mute latches until stop; a jump (the cycle going round) ends a pass", "[automation][studio]")
{
    using T = AutomationLane::Target;
    Studio studio (false);
    const auto track = studio.getProject().tracks[0].id;
    const auto playTo = [&] (double beatNow)
    {
        while (studio.getEngine().getPosition() < beatNow - 1.0e-9)
            renderSamples (studio.getEngine(), juce::jmin (512, (int) std::ceil ((beatNow - studio.getEngine().getPosition()) * beat)));
    };
    studio.setAutomationWrite (track, true);
    studio.play();
    playTo (1.0);
    studio.setMute (track, true);   // a click on M: written, and latched
    playTo (3.0);
    CHECK (studio.isWritingAutomation (track));
    studio.stop();
    CHECK_FALSE (studio.isWritingAutomation (track));
    const auto& lane = studio.getAutomation (track)->front();
    CHECK (lane.target == T::mute);
    CHECK (*lane.valueAt (0.5) == 0.0f);
    CHECK (*lane.valueAt (1.5) == 1.0f);
    CHECK (*lane.valueAt (2.9) == 1.0f);
    CHECK (*lane.valueAt (3.5) == 0.0f);   // back after the stop
    CHECK_FALSE (studio.getProject().tracks[0].mute);

    // A cycle over beats 4 to 6: grabbed at 4.5, the cycle comes round, the pass ends at its end.
    studio.setCycle (4.0, 6.0);
    studio.setCycleOn (true);
    studio.setPosition (4.0);
    studio.play();
    playTo (4.5);
    const auto pan = Studio::control (T::pan);
    studio.grabControl (track, pan);
    studio.setPan (track, 1.0f, false);
    // Round the cycle (to 4.25): the pass ends at the cycle's end (6).
    renderSamples (studio.getEngine(), beat * 7 / 4);
    studio.setPan (track, -1.0f, false);   // after it came round: not written
    CHECK_FALSE (studio.isWritingAutomation (track));
    studio.stop();
    const auto* lanes = studio.getAutomation (track);
    const auto panLane = std::find_if (lanes->begin(), lanes->end(), [] (const AutomationLane& l) { return l.target == AutomationLane::Target::pan; });
    REQUIRE (panLane != lanes->end());
    CHECK (*panLane->valueAt (5.0) == 1.0f);   // hard right, written
    CHECK (*panLane->valueAt (5.95) == 1.0f);  // to the cycle's end
    CHECK_THAT (*panLane->valueAt (4.2), WithinAbs (0.5, 1.0e-6));   // the centre before
}

TEST_CASE ("Writing automation: a plugin's knob turned by hand (W on, playing) is written to its lane", "[automation][studio]")
{
    Studio studio (false);
    const auto track = studio.getProject().tracks[0].id;
    auto effect = std::make_unique<KnobEffect>();
    auto* knob = effect->knob;
    Insert insert;
    insert.plugin.name = "Knob";
    REQUIRE (studio.addInsert (track, insert, std::move (effect), 2));
    studio.setAutomationWrite (track, true);
    studio.play();
    renderSamples (studio.getEngine(), beat);
    // As a plugin's window does: a gesture, the value, the end of the gesture.
    knob->beginChangeGesture();
    knob->setValueNotifyingHost (0.25f);
    CHECK (studio.isWritingAutomation (track));
    renderSamples (studio.getEngine(), beat);
    knob->setValueNotifyingHost (0.5f);
    knob->endChangeGesture();
    CHECK_FALSE (studio.isWritingAutomation (track));
    studio.stop();
    const auto* lanes = studio.getAutomation (track);
    REQUIRE (lanes->size() == 1);
    CHECK (lanes->front().target == AutomationLane::Target::insert);
    CHECK (lanes->front().slot == 2);
    CHECK (lanes->front().parameter == 0);
    CHECK (lanes->front().parameterName == "Level");
    CHECK_THAT (*lanes->front().valueAt (1.5), WithinAbs (0.375, 0.02));   // between the two values written
    CHECK_THAT (*lanes->front().valueAt (0.5), WithinAbs (1.0, 1.0e-6));   // before: as it was
    CHECK_THAT (knob->get(), WithinAbs (1.0, 1.0e-6));                     // the knob back where it was set
    // Removing the effect stops listening to it (and its lane goes).
    studio.removeInsert (track, 2);
    CHECK (studio.getAutomation (track)->empty());
}

TEST_CASE ("Quick Controls: 8 slots per track, each any control; moving one moves the control; saved, undone, gone with its effect; written as automation", "[automation][quick]")
{
    using T = AutomationLane::Target;
    Studio studio (false);
    const auto track = studio.getProject().tracks[0].id;
    // An effect with a knob in insert 1.
    Insert insert;
    insert.plugin.name = "Knob";
    insert.plugin.fileOrIdentifier = "knob";
    auto effect = std::make_unique<KnobEffect>();
    auto* knob = effect->knob;
    REQUIRE (studio.addInsert (track, insert, std::move (effect)));

    // The slots offer every control the lanes do; none assigned at first.
    for (int i = 0; i < Track::numQuickControls; ++i)
        CHECK_FALSE (studio.getQuickControl (track, i).has_value());
    const auto controls = studio.getAutomationControls (track);
    const auto find = [&] (T target) { return *std::find_if (controls.begin(), controls.end(), [target] (const auto& c) { return c.target == target; }); };
    studio.setQuickControl (track, 0, find (T::volume));
    studio.setQuickControl (track, 1, find (T::pan));
    studio.setQuickControl (track, 2, find (T::insert));
    CHECK (studio.getQuickControlName (track, 0) == studio.getLaneName (track, Studio::control (T::volume)));
    CHECK (studio.getQuickControlName (track, 3).isEmpty());

    // Moving them moves the controls.
    studio.setQuickControlValue (track, 0, volumeToTravel (-6.0f));
    CHECK_THAT (studio.getProject().findTrack (track)->volumeDb, WithinAbs (-6.0, 0.01));
    studio.setQuickControlValue (track, 1, panToTravel (-0.5f));
    CHECK_THAT (studio.getProject().findTrack (track)->pan, WithinAbs (-0.5, 0.01));
    studio.setQuickControlValue (track, 2, 0.3f);
    CHECK_THAT (knob->get(), WithinAbs (0.3, 1.0e-4));
    CHECK_THAT (studio.getQuickControlValue (track, 2), WithinAbs (0.3, 1.0e-4));
    CHECK_THAT (studio.getQuickControlValue (track, 0), WithinAbs (volumeToTravel (-6.0f), 1.0e-3));

    // Saved with the song.
    const auto copy = Project::fromXml (*studio.getProject().toXml());
    REQUIRE (copy.has_value());
    REQUIRE (copy->tracks[0].quickControls[2].has_value());
    CHECK (copy->tracks[0].quickControls[2]->target == T::insert);
    CHECK (copy->tracks[0].quickControls[1]->target == T::pan);
    CHECK_FALSE (copy->tracks[0].quickControls[5].has_value());

    // An assignment is an undo step.
    studio.setQuickControl (track, 1, std::nullopt);
    CHECK_FALSE (studio.getQuickControl (track, 1).has_value());
    studio.undo();
    CHECK (studio.getQuickControl (track, 1).has_value());

    // Written as automation: W on, playing, the volume slot moved and let go.
    const auto playTo = [&] (double beatNow)
    {
        while (studio.getEngine().getPosition() < beatNow - 1.0e-9)
            renderSamples (studio.getEngine(), juce::jmin (512, (int) std::ceil ((beatNow - studio.getEngine().getPosition()) * beat)));
    };
    studio.setAutomationWrite (track, true);
    studio.play();
    playTo (1.0);
    const auto qc = *studio.getQuickControl (track, 0);
    studio.grabControl (track, qc);
    studio.setQuickControlValue (track, 0, volumeToTravel (-12.0f), false);
    playTo (2.0);
    studio.setQuickControlValue (track, 0, volumeToTravel (-12.0f), true);
    studio.releaseControl (track, qc);
    studio.stop();
    const auto* lanes = studio.getAutomation (track);
    const auto written = std::find_if (lanes->begin(), lanes->end(), [] (const AutomationLane& l) { return l.target == T::volume; });
    REQUIRE (written != lanes->end());
    CHECK_THAT (travelToVolume (*written->valueAt (1.5)), WithinAbs (-12.0, 0.6));
    // Show Automated QC Assignments opens that lane.
    studio.setAutomationOpen (track, false);
    studio.showAutomatedQuickControls (track);
    CHECK (studio.isAutomationOpen (track));

    // The effect removed: its slot goes empty.
    studio.removeInsert (track, 0);
    CHECK_FALSE (studio.getQuickControl (track, 2).has_value());
    CHECK (studio.getQuickControl (track, 0).has_value());
}

TEST_CASE ("0.57.1: an automated plug-in knob is set only when its value changes, not again after every update", "[automation][engine]")
{
    Desk desk;
    auto effect = std::make_unique<KnobEffect>();
    auto* knob = effect->knob;
    desk.engine.insertEffect (1, 0, std::move (effect));
    desk.track().inserts.resize (1);
    auto knobLane = lane (AutomationLane::Target::insert, { { 0.0, 0.5f } });
    knobLane.slot = 0;
    knobLane.parameter = 0;
    desk.track().automation.push_back (knobLane);
    desk.engine.update (desk.project);
    desk.engine.setPosition (0.0);
    desk.engine.play();
    juce::AudioBuffer<float> buffer (2, 512);
    desk.engine.render (buffer, 512);
    CHECK (knob->get() == 0.5f);
    CHECK (knob->sets == 1);
    // Faders moved, the song changed: no knob moved, so it isn't set again.
    for (int i = 0; i < 5; ++i)
    {
        desk.track().volumeDb = -1.0f * (float) i;
        desk.engine.update (desk.project);
        desk.engine.render (buffer, 512);
    }
    CHECK (knob->sets == 1);
    // A new effect in the slot is given the value.
    auto second = std::make_unique<KnobEffect>();
    auto* knob2 = second->knob;
    desk.engine.removeEffect (1, 0);
    desk.engine.insertEffect (1, 0, std::move (second));
    desk.engine.update (desk.project);
    desk.engine.render (buffer, 512);
    CHECK (knob2->get() == 0.5f);
    CHECK (knob2->sets == 1);
}

TEST_CASE ("0.230.0: a fader moved many times in one block writes one point there, not a stack", "[automation][studio][stacks]")
{
    using T = AutomationLane::Target;
    Studio studio (false);
    const auto track = studio.getProject().tracks[0].id;
    const auto volume = Studio::control (T::volume);
    studio.setAutomationWrite (track, true);
    studio.play();
    renderSamples (studio.getEngine(), 2048);
    studio.grabControl (track, volume);
    // Twenty moves before the next block (the mouse at 120 Hz, the buffer at 2048): one beat for them all.
    for (int i = 0; i < 20; ++i)
        studio.setVolume (track, -1.0f - (float) i, false);
    for (int block = 0; block < 6; ++block)
    {
        renderSamples (studio.getEngine(), 2048);
        for (int i = 0; i < 20; ++i)
            studio.setVolume (track, -20.0f + (float) (block * 3) - (float) i * 0.1f, false);
    }
    studio.releaseControl (track, volume);
    studio.stop();
    const auto* lanes = studio.getAutomation (track);
    REQUIRE (lanes->size() == 1);
    const auto& points = lanes->front().points;
    // At most two points on any one beat (the jump where the pass starts), one a block, and the pass's edges.
    for (size_t i = 0; i + 2 < points.size(); ++i)
        CHECK_FALSE ((std::abs (points[i].beat - points[i + 2].beat) < 1.0e-9));
    CHECK (points.size() <= 10);
    // The last value written in a block is the one kept there.
    CHECK_THAT (travelToVolume (*lanes->front().valueAt (studio.getEngine().getPosition() - 1.0e-3)), WithinAbs (-6.0, 1.0));
}

TEST_CASE ("0.230.0: stacked points in a saved song are cut down when it opens (a jump kept)", "[automation][stacks]")
{
    std::vector<AutomationPoint> points;
    points.push_back ({ 0.0, 0.5f });
    for (int i = 0; i < 15; ++i)
        points.push_back ({ 2.0, 0.1f + 0.05f * (float) i });   // fifteen on one beat
    points.push_back ({ 4.0, 0.3f });
    points.push_back ({ 4.0, 0.3f });                            // the same twice: one
    points.push_back ({ 6.0, 0.2f, 0.0f, true });
    CHECK (AutomationLane::collapseStacks (points) == 14);
    REQUIRE (points.size() == 5);
    CHECK (points[1].beat == 2.0);
    CHECK (points[1].value == 0.1f);                             // where the jump starts
    CHECK_THAT (points[2].value, Catch::Matchers::WithinAbs (0.1 + 0.05 * 14.0, 1.0e-6));   // and where it lands
    CHECK (points[3].beat == 4.0);
    CHECK (points[4].terminator);

    Studio studio (false);
    const auto track = studio.getProject().tracks[0].id;
    auto xml = studio.getProject().toXml();
    {
        Project p = studio.getProject();
        AutomationLane lane;
        lane.points.push_back ({ 1.0, 0.4f });
        for (int i = 0; i < 10; ++i)
            lane.points.push_back ({ 3.0, 0.2f + 0.01f * (float) i });
        p.findTrack (track)->automation.push_back (lane);
        xml = p.toXml();
    }
    const auto opened = Project::fromXml (*xml);
    REQUIRE (opened.has_value());
    CHECK (opened->findTrack (track)->automation.front().points.size() == 3);
}

TEST_CASE ("0.312.0: M clicked over a mute lane being read is heard until the lane's next point", "[automation][mutehold]")
{
    Desk desk;
    // The lane: playing until beat 2, muted from there (an imported vocal's, say); the M button lit.
    desk.track().automation = { lane (AutomationLane::Target::mute, { { 0.0, 0.0f }, { 2.0, 1.0f } }) };
    desk.track().mute = true;
    desk.engine.update (desk.project);
    desk.engine.setPosition (0.0);
    desk.engine.play();
    // Before: the lane wins, the click isn't heard.
    auto heard = renderSamples (desk.engine, beat / 2, 512);
    CHECK_THAT (heard[(size_t) beat / 4], WithinAbs (1.0, 1.0e-4));
    CHECK_FALSE (desk.engine.getMixNow (1).mute);
    // The click held from here to the lane's next point (beat 2): silent at once.
    desk.engine.holdMute (1, true, 0.5, 2.0);
    heard = renderSamples (desk.engine, beat * 3, 512);
    CHECK (heard[(size_t) beat / 2] == 0.0f);
    CHECK (desk.engine.getMixNow (1).mute);
    // Past beat 2 the lane again (muted there too); then unmuted by a hold the other way.
    desk.engine.holdMute (1, false, 2.5, 1.0e12);
    heard = renderSamples (desk.engine, beat, 512);
    CHECK_THAT (heard[(size_t) beat / 2], WithinAbs (1.0, 1.0e-4));
    // Stop: the hold goes, the lane decides.
    desk.engine.stop();
    desk.engine.setPosition (3.0);
    desk.engine.play();
    heard = renderSamples (desk.engine, beat / 2, 512);
    CHECK (heard[(size_t) beat / 4] == 0.0f);
    desk.engine.stop();
}

TEST_CASE ("0.312.0: Studio's M click over a mute lane holds until its next point", "[automation][mutehold]")
{
    Studio studio (false);
    studio.getEngine().prepare (48000.0, 512);
    auto& project = const_cast<Project&> (studio.getProject());
    auto& t = project.tracks.front();
    t.automationRead = true;
    t.mute = false;
    t.automation = { lane (AutomationLane::Target::mute, { { 0.0, 0.0f }, { 8.0, 1.0f }, { 12.0, 0.0f } }) };
    studio.setPosition (3.0);
    studio.setMute (t.id, true);
    // Read through a render: muted at the playhead (held to beat 8).
    renderSamples (studio.getEngine(), 512, 512);
    CHECK (studio.getEngine().getMixNow (t.id).mute);
    // R off: the click is the M button again, no hold.
    studio.setAutomationRead (t.id, false);
    studio.setMute (t.id, false);
    renderSamples (studio.getEngine(), 512, 512);
    CHECK_FALSE (studio.getEngine().getMixNow (t.id).mute);
}
