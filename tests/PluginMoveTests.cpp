// (0.310.0) Plug-ins moved since a song was saved (the owner moved them all to one folder so they can
// update themselves): found again by their ID, the song pointed at the new place.

#include <catch2/catch_test_macros.hpp>

#include "engine/Studio.h"

using namespace pr7s;

namespace
{
    juce::PluginDescription fake (const juce::String& file, int id, const juce::String& name, bool instrument = true)
    {
        juce::PluginDescription d;
        d.name = name;
        d.manufacturerName = "Paragon";
        d.pluginFormatName = "VST3";
        d.fileOrIdentifier = file;
        d.uniqueId = id;
        d.isInstrument = instrument;
        return d;
    }

    juce::File newPlace (const juce::String& name)
    {
        auto folder = juce::File::getSpecialLocation (juce::File::tempDirectory)
                          .getChildFile ("PR7S-test-moved-" + juce::String (juce::Random::getSystemRandom().nextInt (1 << 30)));
        auto bundle = folder.getChildFile ("Paragon Studio").getChildFile ("Plugins").getChildFile (name + ".vst3");
        bundle.createDirectory();
        return bundle;
    }

    juce::String gone (const juce::String& name)
    {
        return juce::File::getSpecialLocation (juce::File::tempDirectory)
            .getChildFile ("PR7S-nowhere-" + juce::String (juce::Random::getSystemRandom().nextInt (1 << 30)))
            .getChildFile (name + ".vst3").getFullPathName();
    }
}

TEST_CASE ("0.310.0: a moved plug-in is found again by its ID", "[pluginmove]")
{
    Studio studio (false);
    auto& host = studio.getPluginHost();
    const auto there = newPlace ("Big Synth");
    host.getKnownPlugins().addType (fake (there.getFullPathName(), 4242, "Big Synth"));

    // Its ID: found, whatever it's called now.
    auto old = fake (gone ("Big Synth"), 4242, "Big Synth (old name)");
    CHECK (host.relocate (old));
    CHECK (old.fileOrIdentifier == there.getFullPathName());

    // No ID kept: the same name and maker.
    auto byName = fake (gone ("Big Synth"), 0, "Big Synth");
    CHECK (host.relocate (byName));
    CHECK (byName.fileOrIdentifier == there.getFullPathName());

    // Never another kind or an unknown one; a file that's there is left alone.
    auto effect = fake (gone ("Big Synth"), 4242, "Big Synth", false);
    CHECK_FALSE (host.relocate (effect));
    auto other = fake (gone ("Nothing"), 777, "Nothing");
    CHECK_FALSE (host.relocate (other));
    auto present = fake (there.getFullPathName(), 1, "Something Else");
    CHECK_FALSE (host.relocate (present));
    there.getParentDirectory().getParentDirectory().getParentDirectory().deleteRecursively();
}

TEST_CASE ("0.310.0: a song opens with its moved plug-ins pointed at their new place", "[pluginmove]")
{
    const auto there = newPlace ("Kit Player");
    const auto missing = gone ("Kit Player");
    juce::File song;
    {
        Studio writer (false);
        Project p = writer.getProject();
        auto& track = p.tracks.front();
        track.instrument.kind = Instrument::Kind::plugin;
        track.instrument.plugin = fake (missing, 9001, "Kit Player");
        Insert insert;
        insert.plugin = fake (missing, 9002, "Kit Player FX", false);
        track.inserts.push_back (insert);
        song = there.getParentDirectory().getParentDirectory().getParentDirectory().getChildFile ("Song").getChildFile ("Song.pr7s");
        song.getParentDirectory().createDirectory();
        REQUIRE (p.toXml()->writeTo (song));
    }
    Studio studio (false);
    studio.getPluginHost().getKnownPlugins().addType (fake (there.getFullPathName(), 9001, "Kit Player"));
    juce::String problems;
    studio.open (song, problems);   // (the fake plug-in itself won't load: that's reported, the path still follows)
    const auto& track = studio.getProject().tracks.front();
    CHECK (track.instrument.plugin.fileOrIdentifier == there.getFullPathName());
    CHECK (track.inserts.front().plugin.fileOrIdentifier == missing);   // (no plug-in with its ID anywhere: kept as it was)
    CHECK (studio.getPluginHost().getRelocations() >= 1);
    there.getParentDirectory().getParentDirectory().getParentDirectory().deleteRecursively();
}
