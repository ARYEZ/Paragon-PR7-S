#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

// The PR7-S mark (the family's PR7-G mark with an S, for the studio): heavy, wide, forward-slanted block letters with two "speed"
// cuts through their lower half, in the spirit of late-'90s floor
// processors. Drawn from vector outlines (not a font), so it's the same
// shape everywhere.
namespace Logo
{
    struct Style
    {
        juce::Colour letters;                              // P, R and "-C"
        juce::Colour seven;                                // the 7, usually the accent colour
        juce::Colour highlight = juce::Colours::transparentBlack;   // a light edge underneath, to look stamped into metal
        juce::Colour outline = juce::Colours::transparentBlack;     // an engraved outline
        float outlineWidth = 1.0f;
        bool glow = false;                                 // a soft neon glow behind the 7
    };

    // Width of the mark for a given letter height.
    float widthFor (float height) noexcept;

    // Draws the mark as large as fits in `area`, placed by `justification`.
    // Returns where it was drawn.
    juce::Rectangle<float> drawMark (juce::Graphics&, juce::Rectangle<float> area, juce::Justification justification, const Style&);

    // (0.52.3, the owner asked: the taskbar and the Stream Deck) The app's icon, filling `area` (a square):
    // a pearl onyx tile with the family's red glow edge, the "7S" monogram (the 7 in the family's
    // gradient, the S pearl white, the mark's slant and speed cuts) and, with `withName`, the whole
    // PR7-S mark under it. Without the name for the small sizes (16 and 32 px), where it can't be read.
    void drawAppIcon (juce::Graphics&, juce::Rectangle<float> area, bool withName);

    // (0.337.0, the owner: the mark on the Hub and the transport made to pop) The mark on the pearl
    // unit: `look` 0 as drawMark always drew it, 1 NEON (the owner's choice), 2 CHROME, 3 FIRE.
    // NEON and the others draw a speed streak under the letters, reaching 0.16 x their height below.
    // `ink` the finish's lettering colour. Returns where the letters were drawn.
    juce::Rectangle<float> drawHeroMark (juce::Graphics&, juce::Rectangle<float> area, juce::Justification, juce::Colour ink, int look);

    // (0.337.0, the owner) Words in the FIRE look: the family's gradient across the letters, a pearl rim,
    // a glowing halo. For the mark's subtitle ("RECORDING STUDIO").
    void drawFireText (juce::Graphics&, const juce::String& text, const juce::Font&, juce::Rectangle<float> area, juce::Justification);
    juce::Image makeAppIcon (int size, bool withName);
}
