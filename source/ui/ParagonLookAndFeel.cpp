#include "ParagonLookAndFeel.h"
#include "LevelMeter.h"

#include "Finish.h"
#include "Logo.h"

#include <ParagonFonts.h>
#include <mutex>
#include <unordered_map>

namespace juce { extern int paragonAlertTopSpace; }   // (PatchJuce.cmake: juce_AlertWindow.cpp)

//==============================================================================
namespace ParagonColours
{
    juce::ColourGradient accentGradient (juce::Rectangle<float> area, bool vertical, float alpha, float brightness)
    {
        // PR7-S's FamilyColours (pink, red, orange) with the two in-betweens Finish::neonGradient uses.
        const auto shade = [&] (juce::uint32 argb)
        {
            const juce::Colour c (argb);
            return juce::Colour::fromFloatRGBA (juce::jmin (1.0f, c.getFloatRed() * brightness), juce::jmin (1.0f, c.getFloatGreen() * brightness),
                                                juce::jmin (1.0f, c.getFloatBlue() * brightness), juce::jlimit (0.0f, 1.0f, alpha));
        };
        auto from = vertical ? area.getTopLeft() : area.getTopLeft();
        auto to = vertical ? area.getBottomLeft() : area.getTopRight();
        if (from.getDistanceFrom (to) < 1.0f)
            to = from + (vertical ? juce::Point<float> (0.0f, 1.0f) : juce::Point<float> (1.0f, 0.0f));
        juce::ColourGradient gradient (shade (0xffde0639), from, shade (0xffcd6619), to, false);
        gradient.addColour (0.25, shade (0xffd90738));
        gradient.addColour (0.5, shade (0xffd42e2a));
        gradient.addColour (0.75, shade (0xffcf5c1c));
        return gradient;
    }

    void setFill (juce::Graphics& g, juce::Colour colour, juce::Rectangle<float> area, bool vertical)
    {
        vertical = vertical || area.getHeight() > area.getWidth() * 3.0f;   // (a thin upright line: down its length)
        if (isAccent (colour))
            g.setGradientFill (accentGradient (area, vertical, colour.getFloatAlpha(), litBrightness));
        else if (isAccentDim (colour))
            g.setGradientFill (accentGradient (area, vertical, colour.getFloatAlpha(), dimBrightness));
        else
            g.setColour (colour);
    }

    float measuredWidth (const juce::Font& font, const juce::String& text)
    {
        // (0.229.0) Kept: every lit word's span was laid out afresh on each paint (JUCE's own drawText keeps its
        // layouts; this didn't), twice per word. Keyed by the typeface it resolves to, its size and the text.
        struct Key
        {
            const void* typeface; float height, scale, kerning; juce::String text;
            bool operator== (const Key& o) const { return typeface == o.typeface && height == o.height && scale == o.scale && kerning == o.kerning && text == o.text; }
        };
        struct Hash { size_t operator() (const Key& k) const { return (size_t) k.text.hashCode64() ^ std::hash<const void*>() (k.typeface) ^ std::hash<float>() (k.height); } };
        static std::mutex lock;
        static std::unordered_map<Key, float, Hash> kept;
        const auto typeface = font.getTypefacePtr();
        Key key { typeface.get(), font.getHeight(), font.getHorizontalScale(), font.getExtraKerningFactor(), text };
        const std::lock_guard<std::mutex> hold (lock);
        if (const auto found = kept.find (key); found != kept.end())
            return found->second;
        juce::GlyphArrangement glyphs;
        glyphs.addLineOfText (font, text, 0.0f, 0.0f);
        const auto width = glyphs.getBoundingBox (0, -1, true).getWidth();
        if (kept.size() >= 2048)
            kept.clear();   // (a long session: started again rather than grown without end)
        kept.emplace (std::move (key), width);
        return width;
    }

    juce::Rectangle<float> textSpan (const juce::Font& font, const juce::String& text, juce::Rectangle<float> box, juce::Justification justification)
    {
        if (text.containsChar ('\n'))
            return box;
        const auto width = juce::jmin (box.getWidth(), measuredWidth (font, text));
        if (justification.testFlags (juce::Justification::right))
            return box.withLeft (box.getRight() - width);
        if (justification.testFlags (juce::Justification::horizontallyCentred))
            return box.withSizeKeepingCentre (width, box.getHeight());
        return box.withWidth (width);
    }

    void setTextFill (juce::Graphics& g, juce::Colour colour, const juce::String& text, juce::Rectangle<float> box, juce::Justification justification)
    {
        if (isAccent (colour) || isAccentDim (colour))
            setFill (g, colour, textSpan (g.getCurrentFont(), text, box, justification));
        else
            g.setColour (colour);
    }
}

ParagonLookAndFeel::ParagonLookAndFeel()
    : regular (juce::Typeface::createSystemTypefaceFor (ParagonFonts::InterRegular_ttf, ParagonFonts::InterRegular_ttfSize)),
      semiBold (juce::Typeface::createSystemTypefaceFor (ParagonFonts::InterSemiBold_ttf, ParagonFonts::InterSemiBold_ttfSize)),
      blackItalic (juce::Typeface::createSystemTypefaceFor (ParagonFonts::InterDisplayBlackItalic_ttf,
                                                           ParagonFonts::InterDisplayBlackItalic_ttfSize)),
      bebas (juce::Typeface::createSystemTypefaceFor (ParagonFonts::BebasNeueRegular_ttf, ParagonFonts::BebasNeueRegular_ttfSize))
{
    juce::paragonAlertTopSpace = alertTopSpace;   // (0.273.0: every question box with the mark centred on top)
    setColour (juce::ResizableWindow::backgroundColourId, ParagonColours::background);
    setColour (juce::Label::textColourId, ParagonColours::text);
    setColour (juce::Slider::textBoxTextColourId, ParagonColours::accent);
    setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    setColour (juce::Slider::textBoxBackgroundColourId, juce::Colours::transparentBlack);
    setColour (juce::Slider::textBoxHighlightColourId, ParagonColours::accentDim);
    setColour (juce::TextEditor::textColourId, ParagonColours::pearlWhite);   // (0.189.0: JUCE draws it: no gradient)
    setColour (juce::CaretComponent::caretColourId, ParagonColours::pearlWhite);
    setColour (juce::TextButton::textColourOffId, ParagonColours::text);
    setColour (juce::ToggleButton::textColourId, ParagonColours::text);
    setColour (juce::TooltipWindow::backgroundColourId, ParagonColours::panel);
    setColour (juce::TooltipWindow::textColourId, ParagonColours::text);
    setColour (juce::TooltipWindow::outlineColourId, ParagonColours::panelEdge);
    // Drop-down lists, menus, text boxes and message windows in the family's
    // colours (JUCE's own are a blue-grey).
    const juce::Colour onyx { 0xff151217 };
    setColour (juce::ComboBox::backgroundColourId, onyx);
    setColour (juce::ComboBox::outlineColourId, ParagonColours::panelEdge);
    setColour (juce::ComboBox::textColourId, ParagonColours::text);
    setColour (juce::ComboBox::arrowColourId, ParagonColours::accent);
    setColour (juce::ComboBox::buttonColourId, onyx);
    setColour (juce::ComboBox::focusedOutlineColourId, ParagonColours::accent);
    setColour (juce::PopupMenu::backgroundColourId, onyx);
    setColour (juce::PopupMenu::textColourId, ParagonColours::text);
    setColour (juce::PopupMenu::headerTextColourId, ParagonColours::accent);
    setColour (juce::PopupMenu::highlightedBackgroundColourId, ParagonColours::accentDim);
    setColour (juce::PopupMenu::highlightedTextColourId, juce::Colours::white);
    setColour (juce::TextEditor::backgroundColourId, onyx);
    setColour (juce::TextEditor::outlineColourId, ParagonColours::panelEdge);
    setColour (juce::TextEditor::focusedOutlineColourId, ParagonColours::accent);
    setColour (juce::TextEditor::highlightColourId, ParagonColours::accentDim);
    setColour (juce::AlertWindow::backgroundColourId, juce::Colour (0xff1c181b));   // pearl black (drawn as the black pearl in drawAlertBox)
    setColour (juce::AlertWindow::textColourId, juce::Colours::white);
    setColour (juce::AlertWindow::outlineColourId, ParagonColours::panelEdge);
    setColour (juce::ListBox::backgroundColourId, onyx);
    setColour (juce::ListBox::outlineColourId, ParagonColours::panelEdge);
    setColour (juce::ListBox::textColourId, ParagonColours::text);
}

void ParagonLookAndFeel::drawToggleButton (juce::Graphics& g, juce::ToggleButton& button, bool highlighted, bool)
{
    auto bounds = button.getLocalBounds().toFloat();
    const auto ledSize = juce::jmin (12.0f, bounds.getHeight() - 4.0f);
    const auto led = bounds.removeFromLeft (bounds.getHeight()).withSizeKeepingCentre (ledSize, ledSize);
    const auto on = button.getToggleState();

    // (0.71.0, the owner's) A lit LED in the cycle strip's gradient, with its soft glow.
    const auto lit = familyGradient (led.getTopLeft(), led.getBottomRight());
    if (on)
    {
        g.setGradientFill (lit);
        g.setOpacity (0.25f);
        g.fillEllipse (led.expanded (3.0f));
        g.setOpacity (1.0f);
        g.fillEllipse (led);
    }
    else
    {
        g.setGradientFill (ParagonColours::accentGradient (led, false, 1.0f, 0.22f));
        g.fillEllipse (led);
    }
    g.setColour (highlighted ? ParagonColours::text : juce::Colours::black);
    g.drawEllipse (led, 1.0f);

    if (button.getButtonText().isNotEmpty())
    {
        // The button's own text colour, so the same switch works on the dark
        // panels (light text) and printed on the silver pedal (dark text).
        const auto textColour = button.findColour (juce::ToggleButton::textColourId);
        g.setFont (textFont (13.0f));
        ParagonColours::setTextFill (g, on ? textColour : textColour.withMultipliedAlpha (0.6f), button.getButtonText(),
                                     bounds.withTrimmedLeft (2.0f), juce::Justification::centredLeft);
        g.drawText (button.getButtonText(), bounds.withTrimmedLeft (2.0f), juce::Justification::centredLeft, true);
    }
}

void ParagonLookAndFeel::drawButtonBackground (juce::Graphics& g, juce::Button& button, const juce::Colour&,
                                               bool highlighted, bool down)
{
    if (button.getProperties().contains (plainTextProperty))
    {
        if (highlighted || down)
        {
            g.setColour (juce::Colours::white.withAlpha (down ? 0.08f : 0.04f));
            g.fillRoundedRectangle (button.getLocalBounds().toFloat(), 4.0f);
        }
        return;
    }

    if (button.getProperties()[outlinedButtonProperty])
    {
        auto box = button.getLocalBounds().toFloat().reduced (0.5f);
        const auto on = button.getToggleState();
        g.setColour (juce::Colours::white.withAlpha (down ? 0.35f : highlighted ? 0.75f : 0.55f));
        g.fillRoundedRectangle (box, 3.0f);
        g.setColour (juce::Colours::white.withAlpha (0.9f));
        g.drawRoundedRectangle (box.translated (0.0f, 1.0f), 3.0f, 1.0f);
        g.setColour (on ? ParagonColours::glow : ParagonColours::ink.withAlpha (0.35f));
        g.drawRoundedRectangle (box, 3.0f, on ? 1.5f : 1.0f);
        return;
    }

    if (button.getProperties()[pedalButtonProperty])
    {
        // A small piano-black key, in a recessed chrome surround on the metal:
        // a dark well round the key, a lit lower lip, and a chrome rim.
        const auto surround = button.getLocalBounds().toFloat().reduced (0.5f);
        if (Finish::neonRings())
        {
            // (0.48.0) On the neon finishes the surround is the gradient, with the chrome's lighting.
            g.setGradientFill (Finish::neonGradient (surround.getX(), surround.getRight()));
            g.fillRoundedRectangle (surround, 5.0f);
            g.setGradientFill (juce::ColourGradient (juce::Colours::black.withAlpha (0.3f), 0.0f, surround.getY(),
                                                     juce::Colours::white.withAlpha (0.25f), 0.0f, surround.getBottom(), false));
        }
        else
            g.setGradientFill (juce::ColourGradient (juce::Colour (0xff6e5f67), 0.0f, surround.getY(),
                                                     juce::Colour (0xffe9dde3), 0.0f, surround.getBottom(), false));
        g.fillRoundedRectangle (surround, 5.0f);
        g.setColour (juce::Colour (0xff1a1216));
        g.fillRoundedRectangle (surround.reduced (1.5f), 4.0f);
        g.setColour (juce::Colours::black.withAlpha (0.55f));
        g.drawRoundedRectangle (surround, 5.0f, 0.8f);
        // Black in every finish (0.48.0: the neon finishes' colour is in the surround).
        drawPianoKey (g, surround.reduced (2.2f, 2.0f).withTrimmedBottom (0.6f), 3.0f, 2.2f, down, highlighted);
        return;
    }

    const auto bounds = button.getLocalBounds().toFloat().reduced (0.5f);
    auto fill = juce::Colour (0xff1c1c20);
    if (down)
        fill = ParagonColours::accentDim;
    else if (highlighted)
        fill = fill.brighter (0.1f);

    if (button.getProperties()["lit"])
        fill = ParagonColours::accent;   // lit for a moment (SAVE once the song is saved, 0.11.1)
    ParagonColours::setFill (g, button.isEnabled() ? fill : fill.withAlpha (0.4f), bounds);
    g.fillRoundedRectangle (bounds, 4.0f);
    g.setColour (ParagonColours::panelEdge);
    g.drawRoundedRectangle (bounds, 4.0f, 1.0f);
}

void ParagonLookAndFeel::drawButtonText (juce::Graphics& g, juce::TextButton& button, bool highlighted, bool down)
{
    if (const auto* size = button.getProperties().getVarPointer (plainTextProperty))
    {
        g.setFont (textFont ((float) *size));
        ParagonColours::setTextFill (g, button.findColour (juce::TextButton::textColourOffId), button.getButtonText(),
                                     button.getLocalBounds().reduced (4, 0), juce::Justification::centred);
        g.drawFittedText (button.getButtonText(), button.getLocalBounds().reduced (4, 0), juce::Justification::centred, 1, 0.8f);
        return;
    }

    if (button.getProperties()[outlinedButtonProperty])
    {
        g.setFont (textFont (10.5f));
        g.setColour (button.getToggleState() ? ParagonColours::glow.darker (0.1f) : ParagonColours::ink);
        g.drawFittedText (button.getButtonText(), button.getLocalBounds().reduced (3, 1), juce::Justification::centred, 1);
        return;
    }

    if (! button.getProperties()[pedalButtonProperty])
    {
        // JUCE's own (LookAndFeel_V2's) layout, its colour through setTextFill (0.189.0).
        const juce::Font font (getTextButtonFont (button, button.getHeight()));
        g.setFont (font);
        const auto colour = button.findColour (button.getToggleState() ? juce::TextButton::textColourOnId : juce::TextButton::textColourOffId)
                              .withMultipliedAlpha (button.isEnabled() ? 1.0f : 0.5f);
        const int yIndent = juce::jmin (4, button.proportionOfHeight (0.3f));
        const int cornerSize = juce::jmin (button.getHeight(), button.getWidth()) / 2;
        const int fontHeight = juce::roundToInt (font.getHeight() * 0.6f);
        const int leftIndent = juce::jmin (fontHeight, 2 + cornerSize / (button.isConnectedOnLeft() ? 4 : 2));
        const int rightIndent = juce::jmin (fontHeight, 2 + cornerSize / (button.isConnectedOnRight() ? 4 : 2));
        const int textWidth = button.getWidth() - leftIndent - rightIndent;
        const juce::Rectangle<int> textArea (leftIndent, yIndent, textWidth, button.getHeight() - yIndent * 2);
        ParagonColours::setTextFill (g, colour, button.getButtonText(), textArea, juce::Justification::centred);
        if (textWidth > 0)
            g.drawFittedText (button.getButtonText(), textArea, juce::Justification::centred, 2);
        juce::ignoreUnused (highlighted, down);
        return;
    }

    auto area = button.getLocalBounds().toFloat().reduced (4.0f, 2.0f);
    const auto on = button.getToggleState();

    if (button.getProperties().contains (menuArrowProperty))
    {
        // A small down arrow, in the lettering's colour: alone, or at the
        // right of the key's name (0.9.10: "1/16", "RANGES").
        g.setColour (! button.isEnabled() ? ParagonColours::textDim : ParagonColours::text);
        const auto withText = button.getButtonText().isNotEmpty();
        const auto c = (withText ? area.withLeft (area.getRight() - 14.0f) : area).getCentre().translated (0.0f, down ? 0.5f : 0.0f);
        juce::Path arrow;
        arrow.addTriangle (c.x - 4.5f, c.y - 2.5f, c.x + 4.5f, c.y - 2.5f, c.x, c.y + 3.0f);
        g.fillPath (arrow);
        if (! withText)
            return;
        area.removeFromRight (16.0f);
    }

    if (button.getButtonText().isEmpty())
    {
        // Just the LED stripe, like the mockup's EXIT / MODE / BYPASS caps.
        const auto stripe = area.withSizeKeepingCentre (area.getWidth() * 0.6f, 4.0f).translated (0.0f, down ? 0.5f : -0.5f);
        drawNeonBar (g, stripe, on);
        return;
    }

    g.setFont (titleFont (juce::jmin (12.0f, area.getHeight() * 0.7f)));
    // Light lettering on the black key, lit in the accent orange (or its own colour).
    const auto* lit = button.getProperties().getVarPointer (litColourProperty);
    const auto litColour = lit != nullptr ? juce::Colour ((juce::uint32) (juce::int64) *lit) : ParagonColours::accent;
    ParagonColours::setTextFill (g, button.isEnabled() ? (on ? litColour : ParagonColours::text) : ParagonColours::textDim,
                                 button.getButtonText(), area.toNearestInt(), juce::Justification::centred);
    g.drawFittedText (button.getButtonText(), area.toNearestInt(), juce::Justification::centred, 1);
}

void ParagonLookAndFeel::drawPedalKnob (juce::Graphics& g, juce::Rectangle<float> bounds, float angle)
{
    // The mockup's big knobs, drawn as a real object seen slightly from
    // above: a black cylinder with a spun-metal top, standing in a thin neon
    // ring that's open at the front, with red light pooling on the metal and
    // reflecting up the cylinder's sides. Proportions measured off the mockup.
    using MathConstants = juce::MathConstants<float>;
    const auto size = juce::jmin (bounds.getWidth(), bounds.getHeight());
    const auto box = bounds.withSizeKeepingCentre (size, size);
    const auto cx = box.getCentreX();
    const auto topY = box.getY() + size * 0.37f;     // centre of the top face
    const auto baseY = box.getY() + size * 0.58f;    // where the cylinder meets the metal
    const auto rx = size * 0.24f, ry = size * 0.19f;
    const auto ringRx = size * 0.29f, ringRy = size * 0.26f;
    const auto ringY = baseY - size * 0.03f;         // the ring's centre, a little above the base
    const juce::Colour neon { 0xffff2e3a }, neonCore { 0xffffd6d6 };
    // (0.48.0) Black in every finish; on the neon finishes the ring runs through the gradient
    // (brightened a little: it's a light).
    const auto ringGradient = [&] (float alpha)
    {
        auto gradient = Finish::neonGradient (cx - ringRx, cx + ringRx);
        for (int i = 0; i < gradient.getNumColours(); ++i)
            gradient.setColour (i, gradient.getColour (i).brighter (0.35f).withAlpha (alpha));
        return gradient;
    };

    // 1. Light pooling on the metal round the ring (kept tight, so it reads
    //    as a glow rather than a wash of pink), and the knob's contact shadow.
    {
        juce::ColourGradient pool (neon.withAlpha (0.35f), cx, baseY, neon.withAlpha (0.0f), cx + ringRx * 1.25f, baseY, true);
        pool.addColour (0.75, neon.withAlpha (0.18f));
        g.setGradientFill (pool);
        g.fillEllipse (juce::Rectangle<float> (ringRx * 2.5f, ringRy * 2.5f).withCentre ({ cx, baseY }));
        g.setGradientFill (juce::ColourGradient (juce::Colours::black.withAlpha (0.55f), cx, baseY + ry * 0.2f,
                                                 juce::Colours::black.withAlpha (0.0f), cx + rx * 1.25f, baseY + ry * 0.2f, true));
        g.fillEllipse (juce::Rectangle<float> (rx * 2.5f, ry * 2.1f).withCentre ({ cx, baseY + ry * 0.25f }));
    }

    // The neon ring as arcs (JUCE angles: clockwise from 12 o'clock). It's
    // open at the front (6 o'clock), like the mockup's.
    constexpr auto gap = 0.62f;   // half the opening, in radians
    const auto ringArc = [&] (float from, float to)
    {
        juce::Path arc;
        arc.addCentredArc (cx, ringY, ringRx, ringRy, 0.0f, from, to, true);
        return arc;
    };
    const auto strokeNeon = [&] (const juce::Path& arc)
    {
        const auto ringColour = [&] (float alpha)
        {
            if (Finish::neonRings())
                g.setGradientFill (ringGradient (alpha));
            else
                g.setColour (neon.withAlpha (alpha));
        };
        ringColour (0.18f);
        g.strokePath (arc, juce::PathStrokeType (size * 0.075f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        ringColour (0.45f);
        g.strokePath (arc, juce::PathStrokeType (size * 0.032f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        ringColour (1.0f);
        g.strokePath (arc, juce::PathStrokeType (size * 0.016f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        g.setColour (neonCore);
        g.strokePath (arc, juce::PathStrokeType (size * 0.006f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    };

    // 2. The back of the ring (the knob hides most of it).
    strokeNeon (ringArc (MathConstants::pi * 1.5f, MathConstants::pi * 2.5f));

    // A chrome collar where the knob meets the face, like the nut and washer
    // a real pot is mounted with: lit along its back, dark at the front.
    {
        const auto collar = juce::Rectangle<float> (rx * 2.3f, ry * 2.3f).withCentre ({ cx, baseY });
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xfff6eef2), collar.getX(), collar.getY(),
                                                 juce::Colour (0xff3e3238), collar.getRight(), collar.getBottom(), false));
        g.fillEllipse (collar);
        g.setColour (juce::Colours::black.withAlpha (0.6f));
        g.drawEllipse (collar, 0.8f);
        g.setColour (juce::Colours::white.withAlpha (0.7f));
        g.drawEllipse (collar.reduced (1.2f), 0.6f);
    }

    // 3. The cylinder: glossy black, with the red glow reflected up its
    //    sides and a faint highlight where it faces the light.
    juce::Path side;
    side.startNewSubPath (cx - rx, topY);
    side.lineTo (cx - rx, baseY);
    side.addCentredArc (cx, baseY, rx, ry, 0.0f, MathConstants::pi * 1.5f, MathConstants::pi * 0.5f);
    side.lineTo (cx + rx, topY);
    side.closeSubPath();
    {
        juce::ColourGradient wall (juce::Colour (0xff030304), cx - rx, 0.0f, juce::Colour (0xff030304), cx + rx, 0.0f, false);
        wall.addColour (0.3, juce::Colour (0xff1b1a1e));
        wall.addColour (0.55, juce::Colour (0xff0c0c0e));
        g.setGradientFill (wall);
        g.fillPath (side);

        juce::Graphics::ScopedSaveState state (g);
        g.reduceClipRegion (side);

        // Knurled grip: fine vertical ridges round the cylinder, closer
        // together towards its sides as they turn away, each with a lit
        // edge and a dark one.
        constexpr int ridges = 36;
        for (int i = 1; i < ridges; ++i)
        {
            const auto theta = MathConstants::pi * (float) i / (float) ridges;
            const auto x = cx - rx * std::cos (theta);
            const auto facing = std::sin (theta);
            g.setColour (juce::Colours::white.withAlpha (0.11f * facing));
            g.fillRect (juce::Rectangle<float> (x, topY, 0.7f, (baseY + ry) - topY));
            g.setColour (juce::Colours::black.withAlpha (0.5f * facing));
            g.fillRect (juce::Rectangle<float> (x + 0.7f, topY, 0.7f, (baseY + ry) - topY));
        }

        for (auto x : { cx - rx * 0.78f, cx + rx * 0.82f, cx - rx * 0.35f })
        {
            const auto strong = std::abs (x - cx) > rx * 0.5f;
            if (! strong)
            {
                g.setGradientFill (juce::ColourGradient (neon.withAlpha (0.0f), 0.0f, topY, neon.withAlpha (0.14f), 0.0f, baseY + ry, false));
                g.fillRect (juce::Rectangle<float> (size * 0.015f, (baseY + ry) - topY).withCentre ({ x, (topY + baseY + ry) * 0.5f }));
                continue;
            }
            const auto streak = juce::Rectangle<float> (size * (strong ? 0.035f : 0.02f), (baseY + ry) - topY).withCentre ({ x, (topY + baseY + ry) * 0.5f });
            g.setGradientFill (juce::ColourGradient (neon.withAlpha (0.0f), 0.0f, topY,
                                                     neon.withAlpha (strong ? 0.75f : 0.3f), 0.0f, baseY + ry, false));
            g.fillRect (streak);
        }
    }

    // 4. The top: spun metal. Light catches it in two broad opposite fans
    //    (anisotropic reflection), drawn as thin wedges whose brightness
    //    follows the angle, plus fine concentric machining rings.
    const auto top = juce::Rectangle<float> (rx * 2.0f, ry * 2.0f).withCentre ({ cx, topY });
    juce::Path topFace;
    topFace.addEllipse (top);
    {
        juce::Graphics::ScopedSaveState state (g);
        g.reduceClipRegion (topFace);
        g.setColour (juce::Colour (0xff09090b));
        g.fillPath (topFace);

        constexpr int wedges = 144;
        for (int i = 0; i < wedges; ++i)
        {
            const auto a0 = (float) i / (float) wedges * MathConstants::twoPi;
            const auto a1 = (float) (i + 1) / (float) wedges * MathConstants::twoPi;
            const auto fan = std::pow (0.5f + 0.5f * std::cos (2.0f * (a0 + 0.55f)), 3.0f);
            juce::Path wedge;
            wedge.startNewSubPath (cx, topY);
            wedge.lineTo (cx + std::sin (a0) * rx * 1.1f, topY - std::cos (a0) * ry * 1.1f);
            wedge.lineTo (cx + std::sin (a1) * rx * 1.1f, topY - std::cos (a1) * ry * 1.1f);
            wedge.closeSubPath();
            g.setColour (juce::Colour (0xff6a6970).withAlpha (0.06f + 0.7f * fan));
            g.fillPath (wedge);
        }

        g.setColour (juce::Colours::white.withAlpha (0.012f));
        for (int ring = 1; ring <= 10; ++ring)
            g.drawEllipse (top.withSizeKeepingCentre (top.getWidth() * (float) ring / 10.0f, top.getHeight() * (float) ring / 10.0f), 0.8f);

        // Darker towards the rim, so the top reads as slightly domed.
        g.setGradientFill (juce::ColourGradient (juce::Colours::black.withAlpha (0.0f), cx, topY,
                                                 juce::Colours::black.withAlpha (0.5f), cx + rx, topY, true));
        g.fillPath (topFace);

        // The pointer: a fine engraved line, turning with the value.
        const auto at = [&] (float fraction)
        {
            return juce::Point<float> (cx + std::sin (angle) * rx * fraction, topY - std::cos (angle) * ry * fraction);
        };
        g.setColour (juce::Colours::black.withAlpha (0.7f));
        g.drawLine ({ at (0.4f).translated (0.0f, 1.0f), at (0.9f).translated (0.0f, 1.0f) }, size * 0.02f);
        g.setColour (juce::Colours::white.withAlpha (0.9f));
        g.drawLine ({ at (0.4f), at (0.9f) }, size * 0.013f);
    }

    // The top's chamfered rim: a crisp bright edge along the back, where it
    // faces the light, and a fine bright ring just inside it.
    {
        juce::Path backEdge;
        backEdge.addCentredArc (cx, topY, rx - 0.5f, ry - 0.5f, 0.0f, -MathConstants::pi * 0.5f, MathConstants::pi * 0.5f, true);
        g.setColour (juce::Colours::white.withAlpha (0.55f));
        g.strokePath (backEdge, juce::PathStrokeType (1.1f));
        g.setColour (juce::Colours::white.withAlpha (0.12f));
        g.drawEllipse (top.reduced (rx * 0.12f, ry * 0.12f), 0.7f);
    }
    g.setColour (juce::Colours::black);
    {
        juce::Path frontEdge;
        frontEdge.addCentredArc (cx, topY, rx, ry, 0.0f, MathConstants::pi * 0.55f, MathConstants::pi * 1.45f, true);
        g.strokePath (frontEdge, juce::PathStrokeType (1.2f));
    }

    // 5. The front of the ring passes in front of the cylinder, with small
    //    hooks curling outwards at the opening and marks at the sides.
    const auto leftFront = ringArc (MathConstants::pi + gap, MathConstants::pi * 1.5f);
    const auto rightFront = ringArc (MathConstants::pi * 0.5f, MathConstants::pi - gap);
    strokeNeon (leftFront);
    strokeNeon (rightFront);

    const auto pointOnRing = [&] (float a, float scale)
    {
        return juce::Point<float> (cx + std::sin (a) * ringRx * scale, ringY - std::cos (a) * ringRy * scale);
    };
    for (auto end : { MathConstants::pi - gap, MathConstants::pi + gap })
    {
        juce::Path hook;
        hook.startNewSubPath (pointOnRing (end, 1.0f));
        hook.lineTo (pointOnRing (end + (end < MathConstants::pi ? -0.08f : 0.08f), 1.12f));
        strokeNeon (hook);
    }
    for (auto a : { MathConstants::halfPi, MathConstants::pi * 1.5f })
    {
        const auto mark = juce::Rectangle<float> (size * 0.018f, size * 0.018f).withCentre (pointOnRing (a, 1.1f));
        g.setColour (neon.withAlpha (0.35f));
        g.fillEllipse (mark.expanded (size * 0.012f));
        g.setColour (neonCore);
        g.fillEllipse (mark);
    }
}

juce::ColourGradient ParagonLookAndFeel::familyGradient (juce::Point<float> from, juce::Point<float> to)
{
    // (0.71.0, the owner's) The cycle strip's red / pink / orange (Finish::neonGradient) along any line.
    auto gradient = Finish::neonGradient (0.0f, 1.0f);
    gradient.point1 = from;
    gradient.point2 = to;
    return gradient;
}

void ParagonLookAndFeel::drawPlayhead (juce::Graphics& g, float x, float lineTop, float bottom, float markerSize, bool recording)
{
    const auto centre = x + 0.7f;   // (where the old 1.4 px line's middle was)
    const auto lit = juce::Rectangle<float>::leftTopRightBottom (centre - 1.5f, lineTop, centre + 1.5f, bottom);
    const auto markerTop = lineTop - markerSize * 0.5f;
    juce::Path marker;
    marker.addTriangle (centre - markerSize * 0.5f, markerTop, centre + markerSize * 0.5f, markerTop, centre, lineTop + 4.0f);
    if (recording)
    {
        g.setColour (juce::Colour (0xffff3b2f).withAlpha (0.3f));
        g.fillRect (lit.expanded (2.5f, 0.0f));
        g.setColour (juce::Colour (0xffff3b2f));
        g.fillRect (lit);
        g.fillPath (marker);
        return;
    }
    // (0.132.0, the owner chose it from a mock-up) A black bar outlined in the family gradient (pink at the
    // top, orange at the foot), the fader's soft halo of the gradient round it; the marker black, outlined.
    const auto travel = familyGradient ({ centre, lineTop }, { centre, bottom });
    const auto bar = lit.expanded (0.5f, 0.0f);   // (4 px: the black shows over dark lanes too)
    g.setGradientFill (travel);
    g.setOpacity (0.3f);
    g.fillRoundedRectangle (lit.expanded (2.5f, 0.0f), 2.0f);
    g.setOpacity (1.0f);
    g.fillRect (bar);
    g.setColour (juce::Colour (0xff050405));
    g.fillRect (bar.reduced (1.2f, 0.0f));
    g.fillPath (marker);
    g.setGradientFill (travel);
    g.strokePath (marker, juce::PathStrokeType (1.2f));
}

void ParagonLookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height,
                                           float sliderPos, float startAngle, float endAngle,
                                           juce::Slider& slider)
{
    if (slider.getProperties()[pedalKnobProperty])
    {
        drawPedalKnob (g, juce::Rectangle<int> (x, y, width, height).toFloat(), startAngle + sliderPos * (endAngle - startAngle));
        return;
    }

    const auto bounds = juce::Rectangle<int> (x, y, width, height).toFloat().reduced (4.0f);
    const auto radius = juce::jmin (bounds.getWidth(), bounds.getHeight()) / 2.0f;
    const auto centre = bounds.getCentre();
    const auto arcRadius = radius - 3.0f;
    const auto angle = startAngle + sliderPos * (endAngle - startAngle);

    // Track and value arc, like the orange ring on the mockup's knobs.
    juce::Path track;
    track.addCentredArc (centre.x, centre.y, arcRadius, arcRadius, 0.0f, startAngle, endAngle, true);
    g.setColour (ParagonColours::panelEdge);
    g.strokePath (track, juce::PathStrokeType (3.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    juce::Path value;
    value.addCentredArc (centre.x, centre.y, arcRadius, arcRadius, 0.0f, startAngle, angle, true);
    g.setGradientFill (familyGradient ({ bounds.getX(), centre.y }, { bounds.getRight(), centre.y }));
    g.strokePath (value, juce::PathStrokeType (3.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    // Knob body.
    const auto knobRadius = arcRadius - 6.0f;
    const auto knob = juce::Rectangle<float> (knobRadius * 2.0f, knobRadius * 2.0f).withCentre (centre);
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xff3a3a40), knob.getTopLeft(),
                                             juce::Colour (0xff101012), knob.getBottomRight(), false));
    g.fillEllipse (knob);
    g.setColour (juce::Colours::black);
    g.drawEllipse (knob, 1.0f);

    // Pointer.
    juce::Path pointer;
    pointer.addRoundedRectangle (-1.5f, -knobRadius + 3.0f, 3.0f, knobRadius * 0.45f, 1.5f);
    g.setColour (ParagonColours::text);
    g.fillPath (pointer, juce::AffineTransform::rotation (angle).translated (centre));
}

void ParagonLookAndFeel::drawLinearSlider (juce::Graphics& g, int x, int y, int width, int height,
                                          float sliderPos, float minSliderPos, float maxSliderPos,
                                          juce::Slider::SliderStyle style, juce::Slider& slider)
{
    // (0.78.0) PR7-C's channel fader (the BOOSTER): the slot, then the chrome cap.
    if (style == juce::Slider::LinearVertical && slider.getProperties()[channelFaderProperty])
    {
        const auto centreX = (float) x + (float) width * 0.5f;
        const auto top = (float) y, bottom = (float) (y + height);   // the cap's centre at either end
        const auto slot = juce::Rectangle<float>::leftTopRightBottom (centreX - 4.5f, top - 10.0f, centreX + 4.5f, bottom + 10.0f);
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xff1e1c20), slot.getX(), 0.0f, juce::Colour (0xff000000), slot.getRight(), 0.0f, false));
        g.fillRoundedRectangle (slot, 4.5f);
        g.setColour (juce::Colours::white.withAlpha (0.35f));
        g.drawRoundedRectangle (slot.translated (0.0f, 1.0f), 4.5f, 0.8f);
        g.setColour (juce::Colours::black);
        g.drawRoundedRectangle (slot, 4.5f, 1.0f);

        const auto cap = juce::Rectangle<float> (channelFaderCapWidth, (float) channelFaderThumbRadius * 2.0f).withCentre ({ centreX, sliderPos });
        juce::Path outline;
        outline.addRoundedRectangle (cap, 3.5f);
        drawRoundedShadow (g, cap, 3.5f, juce::Colours::black.withAlpha (0.6f), 8, { 0, 4 });
        juce::ColourGradient chrome (juce::Colour (0xfffdfcfd), 0.0f, cap.getY(), juce::Colour (0xff5e5b60), 0.0f, cap.getBottom(), false);
        chrome.addColour (0.08, juce::Colour (0xffe6e3e7));
        chrome.addColour (0.4, juce::Colour (0xffb1aeb3));
        chrome.addColour (0.5, juce::Colour (0xff8a878c));
        chrome.addColour (0.56, juce::Colour (0xffeeecef));
        chrome.addColour (0.85, juce::Colour (0xffb5b2b7));
        g.setGradientFill (chrome);
        g.fillPath (outline);
        juce::ColourGradient sides (juce::Colours::black.withAlpha (0.3f), cap.getX(), 0.0f, juce::Colours::black.withAlpha (0.3f), cap.getRight(), 0.0f, false);
        sides.addColour (0.2, juce::Colours::transparentBlack);
        sides.addColour (0.8, juce::Colours::transparentBlack);
        g.setGradientFill (sides);
        g.fillPath (outline);
        g.setColour (juce::Colours::black.withAlpha (0.12f));
        for (auto ridge = cap.getY() + 5.0f; ridge < cap.getBottom() - 3.0f; ridge += 3.5f)
            if (std::abs (ridge - sliderPos) > 4.0f)
                g.drawHorizontalLine (juce::roundToInt (ridge), cap.getX() + 3.0f, cap.getRight() - 3.0f);
        g.setColour (juce::Colours::black.withAlpha (0.7f));
        g.strokePath (outline, juce::PathStrokeType (1.0f));
        const auto line = juce::Rectangle<float> (cap.getWidth() - 5.0f, 2.0f).withCentre ({ centreX, sliderPos });
        g.setColour (ParagonColours::meterRed.withAlpha (0.35f));
        g.fillRect (line.expanded (0.0f, 1.5f));
        g.setColour (ParagonColours::meterRed);
        g.fillRect (line);
        juce::ignoreUnused (minSliderPos, maxSliderPos);
        return;
    }

    // A bar lit from its centre (the Inspector's pan): a mark at the centre, lit to the value.
    if (style == juce::Slider::LinearBar && slider.getProperties()[barFromCentreProperty])
    {
        const auto area = juce::Rectangle<float> ((float) x, (float) y, (float) width, (float) height);
        g.setColour (slider.findColour (juce::Slider::backgroundColourId));
        g.fillRect (area);
        const auto centre = area.getCentreX();
        g.setGradientFill (familyGradient ({ area.getX(), 0.0f }, { area.getRight(), 0.0f }));
        g.setOpacity (barOpacity);
        g.fillRect (juce::Rectangle<float>::leftTopRightBottom (juce::jmin (centre, sliderPos), area.getY(), juce::jmax (centre, sliderPos), area.getBottom()));
        g.setOpacity (1.0f);
        g.setColour (ParagonColours::text.withAlpha (0.6f));
        g.fillRect (juce::Rectangle<float> (1.0f, area.getHeight()).withCentre (area.getCentre()));
        return;
    }
    // (0.71.0) Every other bar: lit from the left to the value in the family's gradient.
    if (style == juce::Slider::LinearBar)
    {
        const auto area = juce::Rectangle<float> ((float) x, (float) y, (float) width, (float) height);
        g.setColour (slider.findColour (juce::Slider::backgroundColourId));
        g.fillRect (area);
        g.setGradientFill (familyGradient ({ area.getX(), 0.0f }, { area.getRight(), 0.0f }));
        g.setOpacity (barOpacity);
        g.fillRect (area.withRight (juce::jlimit (area.getX(), area.getRight(), sliderPos)));
        g.setOpacity (1.0f);
        return;
    }
    if (style == juce::Slider::LinearVertical && slider.getProperties()[eqFaderProperty])
    {
        const auto centreX = (float) x + (float) width * 0.5f;
        const auto top = (float) y, bottom = (float) (y + height);   // already inset by the thumb radius
        const auto middle = (top + bottom) * 0.5f;
        const auto colour = slider.findColour (juce::Slider::trackColourId);

        // Groove, then the lit part from 0 dB to the cap.
        g.setColour (juce::Colour (0xff050406));
        g.fillRoundedRectangle (juce::Rectangle<float> (4.0f, bottom - top).withCentre ({ centreX, middle }), 2.0f);
        g.setColour (ParagonColours::panelEdge.brighter (0.2f));
        g.drawRoundedRectangle (juce::Rectangle<float> (4.0f, bottom - top).withCentre ({ centreX, middle }), 2.0f, 0.8f);
        const auto from = slider.getProperties()[faderFromBottomProperty] ? bottom : middle;
        const auto lit = juce::Rectangle<float>::leftTopRightBottom (centreX - 1.5f, juce::jmin (sliderPos, from), centreX + 1.5f, juce::jmax (sliderPos, from));
        // (0.71.0) The cycle strip's gradient up the fader's whole travel (orange at the foot, pink at the top).
        const auto travel = familyGradient ({ centreX, top }, { centreX, bottom });
        g.setGradientFill (travel);
        g.setOpacity (0.3f);
        g.fillRoundedRectangle (lit.expanded (2.5f, 0.0f), 2.0f);
        g.setOpacity (1.0f);
        g.fillRoundedRectangle (lit, 1.5f);
        juce::ignoreUnused (colour);

        // The cap: a small piano-black key. (0.272.0, the owner: lit as PR7-G's graphic EQ) its light is the
        // unit's lit key stripe, the neon tube with its glow and white-hot core, not a thin line.
        const auto pressed = slider.isMouseButtonDown();
        const auto cap = juce::Rectangle<float> (juce::jmin (26.0f, (float) width - 4.0f), 14.0f).withCentre ({ centreX, sliderPos });
        drawPianoKey (g, cap, 3.0f, 2.0f, pressed, slider.isMouseOver());
        drawNeonBar (g, cap.withSizeKeepingCentre (cap.getWidth() * 0.6f, 4.0f).translated (0.0f, pressed ? 0.5f : -0.5f), true);
        return;
    }

    if (style != juce::Slider::TwoValueHorizontal)
    {
        LookAndFeel_V4::drawLinearSlider (g, x, y, width, height, sliderPos, minSliderPos, maxSliderPos, style, slider);
        return;
    }

    const auto centreY = (float) y + (float) height * 0.5f;
    const auto left = (float) x + 8.0f, right = (float) (x + width) - 8.0f;

    g.setColour (ParagonColours::panelEdge);
    g.fillRoundedRectangle (left, centreY - 2.0f, right - left, 4.0f, 2.0f);
    g.setGradientFill (familyGradient ({ left, centreY }, { right, centreY }));
    g.fillRoundedRectangle (minSliderPos, centreY - 2.0f, maxSliderPos - minSliderPos, 4.0f, 2.0f);

    for (auto position : { minSliderPos, maxSliderPos })
    {
        const auto thumb = juce::Rectangle<float> (14.0f, 14.0f).withCentre ({ position, centreY });
        ParagonColours::setFill (g, ParagonColours::accent.withAlpha (0.25f), thumb.expanded (4.0f));
        g.fillEllipse (thumb.expanded (4.0f));
        ParagonColours::setFill (g, ParagonColours::accent, thumb);
        g.fillEllipse (thumb);
        g.setColour (ParagonColours::background);
        g.fillEllipse (thumb.reduced (4.5f));
    }
}

namespace
{
    const juce::String bebasName { "Paragon Bebas" };
    const juce::String interName { "Paragon Inter" };
}

juce::Typeface::Ptr ParagonLookAndFeel::getTypefaceForFont (const juce::Font& font)
{
    if (font.getTypefaceName() == bebasName)
        return bebas;
    if (font.getTypefaceName() == interName)   // (0.71.1: Inter only where it's asked for by name)
        return font.isBold() ? semiBold : regular;
    if (font.getTypefaceName() != juce::Font::getDefaultSansSerifFontName())
        return LookAndFeel_V4::getTypefaceForFont (font);

    if (font.isBold() && font.isItalic())
        return blackItalic;
    // (0.71.1, the owner: Bebas Neue everywhere unless lowercase is needed) Any plain font, JUCE's own
    // boxes and lists included, is Bebas; what needs small letters asks for `lowercaseFont`.
    if (getDisplayFont() == DisplayFont::bebasEverywhere)
        return bebas;
    return font.isBold() ? semiBold : regular;
}

juce::FontOptions ParagonLookAndFeel::lowercaseFont (float height, int style)
{
    return juce::FontOptions (interName, height, style & juce::Font::bold);
}

juce::Font ParagonLookAndFeel::getLabelFont (juce::Label& label)
{
    // A label in the plain font is drawn in Bebas, as large as the studio's own text (`bebasScale`).
    const auto font = label.getFont();
    if (getDisplayFont() == DisplayFont::bebasEverywhere && font.getTypefaceName() == juce::Font::getDefaultSansSerifFontName()
        && ! (font.isBold() && font.isItalic()))
        return juce::Font (textFont (font.getHeight()));
    return font;
}

juce::Rectangle<int> ParagonLookAndFeel::getTooltipBounds (const juce::String& text, juce::Point<int> at, juce::Rectangle<int> parentArea)
{
    juce::TextLayout layout;
    layout.createLayoutWithBalancedLineLengths (tooltipText (text), 400.0f);
    const auto w = (int) (layout.getWidth() + 18.0f), h = (int) (layout.getHeight() + 10.0f);
    return juce::Rectangle<int> (at.x > parentArea.getCentreX() ? at.x - (w + 12) : at.x + 24,
                                 at.y > parentArea.getCentreY() ? at.y - (h + 6) : at.y + 6, w, h).constrainedWithin (parentArea);
}

void ParagonLookAndFeel::drawTooltip (juce::Graphics& g, const juce::String& text, int width, int height)
{
    const juce::Rectangle<float> area ((float) width, (float) height);
    g.setColour (findColour (juce::TooltipWindow::backgroundColourId));
    g.fillRoundedRectangle (area, 4.0f);
    g.setColour (findColour (juce::TooltipWindow::outlineColourId));
    g.drawRoundedRectangle (area.reduced (0.5f), 4.0f, 1.0f);
    juce::TextLayout layout;
    layout.createLayoutWithBalancedLineLengths (tooltipText (text), (float) width - 18.0f);
    layout.draw (g, area.reduced (9.0f, 5.0f));
}

juce::AttributedString ParagonLookAndFeel::tooltipText (const juce::String& text)
{
    juce::AttributedString s;
    s.setJustification (juce::Justification::centredLeft);
    s.append (text, juce::Font (textFont (13.0f)), findColour (juce::TooltipWindow::textColourId));
    return s;
}

namespace
{
    std::atomic<ParagonLookAndFeel::DisplayFont> displayFont { ParagonLookAndFeel::DisplayFont::bebasEverywhere };
}

void ParagonLookAndFeel::setDisplayFont (DisplayFont font)
{
    displayFont = font;
    juce::Typeface::clearTypefaceCache();
}

ParagonLookAndFeel::DisplayFont ParagonLookAndFeel::getDisplayFont()
{
    return displayFont.load();
}

juce::FontOptions ParagonLookAndFeel::textFont (float height, int style)
{
    if (getDisplayFont() == DisplayFont::bebasEverywhere)
        return juce::FontOptions (bebasName, height * bebasScale, juce::Font::plain);
    return juce::FontOptions (height, style);
}

juce::FontOptions ParagonLookAndFeel::titleFont (float height)
{
    if (getDisplayFont() != DisplayFont::inter)
        return juce::FontOptions (bebasName, height * bebasScale, juce::Font::plain);
    return juce::FontOptions (height, juce::Font::bold);
}

void ParagonLookAndFeel::drawPopupMenuBackground (juce::Graphics& g, int width, int height)
{
    const auto area = juce::Rectangle<float> ((float) width, (float) height);
    g.fillAll (findColour (juce::PopupMenu::backgroundColourId));
    g.setColour (ParagonColours::glow.withAlpha (0.25f));
    g.drawRect (area.reduced (1.5f), 2.0f);
    g.setColour (ParagonColours::glow);
    g.drawRect (area, 1.0f);
}

void ParagonLookAndFeel::drawPopupMenuItem (juce::Graphics& g, const juce::Rectangle<int>& area, bool isSeparator, bool isActive, bool isHighlighted,
                                            bool isTicked, bool hasSubMenu, const juce::String& text, const juce::String& shortcutKeyText,
                                            const juce::Drawable* icon, const juce::Colour* textColour)
{
    if (isHighlighted && isActive && ! isSeparator)
    {
        const auto lit = area.toFloat().reduced (3.0f, 1.0f);
        g.setGradientFill (familyGradient ({ lit.getX(), 0.0f }, { lit.getRight(), 0.0f }));
        g.fillRoundedRectangle (lit, 3.0f);
        const auto white = juce::Colours::white;
        LookAndFeel_V4::drawPopupMenuItem (g, area, isSeparator, isActive, false, isTicked, hasSubMenu, text, shortcutKeyText, icon, &white);
        return;
    }
    LookAndFeel_V4::drawPopupMenuItem (g, area, isSeparator, isActive, false, isTicked, hasSubMenu, text, shortcutKeyText, icon, textColour);
}

juce::Font ParagonLookAndFeel::getPopupMenuFont()
{
    if (getDisplayFont() != DisplayFont::bebasEverywhere)
        return LookAndFeel_V4::getPopupMenuFont();
    return juce::Font (textFont (15.0f, juce::Font::plain));
}

juce::Font ParagonLookAndFeel::getComboBoxFont (juce::ComboBox& box)
{
    if (getDisplayFont() != DisplayFont::bebasEverywhere)
        return LookAndFeel_V4::getComboBoxFont (box);
    return juce::Font (textFont (juce::jmin (13.0f, (float) box.getHeight() * 0.6f), juce::Font::plain));
}

juce::Font ParagonLookAndFeel::getTextButtonFont (juce::TextButton& button, int buttonHeight)
{
    // Buttons are titles: in Bebas when it's chosen.
    if (getDisplayFont() == DisplayFont::inter)
        return LookAndFeel_V4::getTextButtonFont (button, buttonHeight);
    return juce::Font (titleFont (juce::jmin (16.0f, (float) buttonHeight * 0.6f)));
}

SharedParagonLookAndFeel::SharedParagonLookAndFeel()
{
    juce::LookAndFeel::setDefaultLookAndFeel (&lookAndFeel);
    juce::Typeface::clearTypefaceCache();   // fonts looked up before now used the system font
}

SharedParagonLookAndFeel::~SharedParagonLookAndFeel()
{
    if (&juce::LookAndFeel::getDefaultLookAndFeel() == &lookAndFeel)
        juce::LookAndFeel::setDefaultLookAndFeel (nullptr);
    juce::Typeface::clearTypefaceCache();
}

namespace
{
    int shadowsMade = 0;
}

int ParagonLookAndFeel::getShadowsMade() noexcept { return shadowsMade; }

void ParagonLookAndFeel::drawRoundedShadow (juce::Graphics& g, juce::Rectangle<float> shape, float corner, juce::Colour colour,
                                            int blur, juce::Point<int> offset)
{
    // As juce::DropShadow::drawForPath (the path filled white into a one-channel image round its bounds
    // expanded by the blur + 1, box-blurred, drawn in the colour), made once and kept. drawForPath makes
    // only the part near what's redrawn; the blur reaches only its radius, so what shows is the same.
    struct Kept
    {
        float width, height, cornerRadius, fracX, fracY;
        int blur, offsetX, offsetY, typeId;
        juce::Rectangle<int> area;   // relative to the shape's whole-pixel corner
        juce::Image image;
        juce::uint64 used;
    };
    static std::vector<Kept> kept;   // (message thread only)
    static juce::uint64 tick = 0;
    jassert (blur > 0);
    juce::Path outline;
    outline.addRoundedRectangle (shape, corner);
    const auto full = (outline.getBounds().getSmallestIntegerContainer() + offset).expanded (blur + 1);
    if (full.getWidth() <= 2 || full.getHeight() <= 2)
        return;
    const auto originX = (int) std::floor (shape.getX()), originY = (int) std::floor (shape.getY());
    const auto fracX = shape.getX() - (float) originX, fracY = shape.getY() - (float) originY;
    const auto type = g.getInternalContext().getPreferredImageTypeForTemporaryImages();
    const auto typeId = type->getTypeID();
    const auto relative = full.translated (-originX, -originY);
    auto found = std::find_if (kept.begin(), kept.end(), [&] (const Kept& k)
    {
        return k.width == shape.getWidth() && k.height == shape.getHeight() && k.cornerRadius == corner && k.fracX == fracX && k.fracY == fracY
            && k.blur == blur && k.offsetX == offset.x && k.offsetY == offset.y && k.typeId == typeId && k.area == relative;
    });
    if (found == kept.end())
    {
        if (kept.size() >= 64)
            kept.erase (std::min_element (kept.begin(), kept.end(), [] (const Kept& a, const Kept& b) { return a.used < b.used; }));
        juce::Image image (juce::Image::SingleChannel, full.getWidth(), full.getHeight(), true, *type);
        image.setBackupEnabled (false);
        {
            juce::Graphics g2 (image);
            g2.setColour (juce::Colours::white);
            g2.fillPath (outline, juce::AffineTransform::translation ((float) (offset.x - full.getX()), (float) (offset.y - full.getY())));
        }
        image.getPixelData()->applySingleChannelBoxBlurEffect (blur);
        ++shadowsMade;
        kept.push_back ({ shape.getWidth(), shape.getHeight(), corner, fracX, fracY, blur, offset.x, offset.y, typeId, relative, image, 0 });
        found = std::prev (kept.end());
    }
    found->used = ++tick;
    g.setColour (colour);
    g.drawImageAt (found->image, originX + found->area.getX(), originY + found->area.getY(), true);
}

void ParagonLookAndFeel::drawPianoKey (juce::Graphics& g, juce::Rectangle<float> area, float radius, float bevel,
                                       bool pressed, bool highlighted)
{
    if (pressed)
        area = area.translated (0.0f, 1.0f);

    juce::Path outline;
    outline.addRoundedRectangle (area, radius);
    drawRoundedShadow (g, area, radius, juce::Colours::black.withAlpha (pressed ? 0.45f : 0.6f), juce::roundToInt (bevel * 3.0f),
                       { 0, juce::roundToInt (bevel * (pressed ? 0.6f : 1.4f)) });

    const auto top = area.withTrimmedLeft (bevel).withTrimmedRight (bevel)
                         .withTrimmedTop (bevel * 0.7f).withTrimmedBottom (bevel * (pressed ? 1.1f : 1.6f));
    const auto topRadius = juce::jmax (1.0f, radius - bevel * 0.5f);


    // The chamfer: lit along the top, mid grey down the sides, near black
    // along the front (the edge facing you).
    juce::ColourGradient chamfer (juce::Colour (0xff57565c), 0.0f, area.getY(), juce::Colour (0xff020203), 0.0f, area.getBottom(), false);
    chamfer.addColour (0.18, juce::Colour (0xff2a292e));
    chamfer.addColour (0.7, juce::Colour (0xff111113));
    g.setGradientFill (chamfer);
    g.fillPath (outline);

    // Red glow reflected in the side chamfers near the bottom, as in the mockup.
    {
        juce::Graphics::ScopedSaveState state (g);
        g.reduceClipRegion (outline);
        for (auto x : { area.getX(), area.getRight() - bevel })
        {
            g.setGradientFill (juce::ColourGradient (ParagonColours::glow.withAlpha (0.0f), 0.0f, area.getCentreY(),
                                                     ParagonColours::glow.withAlpha (0.75f), 0.0f, area.getBottom(), false));
            g.fillRect (juce::Rectangle<float> (x, area.getY(), bevel, area.getHeight()));
        }
    }

    // The top: deep glossy black, with a soft reflection of the room across
    // its upper half and a crisp highlight where it meets the top chamfer.
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xff1c1b20), 0.0f, top.getY(), juce::Colour (0xff060607), 0.0f, top.getBottom(), false));
    g.fillRoundedRectangle (top, topRadius);
    {
        juce::ColourGradient gloss (juce::Colours::white.withAlpha (0.13f), 0.0f, top.getY(),
                                    juce::Colours::white.withAlpha (0.0f), 0.0f, top.getY() + top.getHeight() * 0.55f, false);
        g.setGradientFill (gloss);
        g.fillRoundedRectangle (top.reduced (top.getWidth() * 0.03f, 1.0f).withHeight (top.getHeight() * 0.55f), topRadius);
    }
    g.setColour (juce::Colours::white.withAlpha (0.45f));
    g.drawHorizontalLine (juce::roundToInt (top.getY()), top.getX() + topRadius, top.getRight() - topRadius);
    g.setColour (juce::Colours::black.withAlpha (0.6f));
    g.drawRoundedRectangle (top, topRadius, 0.8f);

    g.setColour (highlighted ? ParagonColours::glow.withAlpha (0.8f) : juce::Colours::black);
    g.drawRoundedRectangle (area, radius, 1.0f);
}

void ParagonLookAndFeel::drawNeonBar (juce::Graphics& g, juce::Rectangle<float> bar, bool lit)
{
    const auto radius = bar.getHeight() * 0.5f;
    const juce::Colour neon { 0xffff3a2a };
    if (! lit)
    {
        g.setColour (neon.withAlpha (0.2f));
        g.fillRoundedRectangle (bar.expanded (1.5f), radius + 1.5f);
        g.setColour (juce::Colour (0xffcf3324));
        g.fillRoundedRectangle (bar, radius);
        return;
    }

    // Glow round the tube, the red-orange outline, then the white-hot core.
    g.setColour (neon.withAlpha (0.18f));
    g.fillRoundedRectangle (bar.expanded (bar.getHeight() * 1.6f, bar.getHeight() * 1.3f), radius * 3.0f);
    g.setColour (neon.withAlpha (0.4f));
    g.fillRoundedRectangle (bar.expanded (bar.getHeight() * 0.6f), radius * 1.6f);
    g.setColour (neon);
    g.fillRoundedRectangle (bar.expanded (1.0f), radius + 1.0f);
    g.setColour (juce::Colour (0xfffff2ee));
    g.fillRoundedRectangle (bar.reduced (bar.getHeight() * 0.18f, bar.getHeight() * 0.22f), radius * 0.6f);
}

juce::Rectangle<float> ParagonLookAndFeel::drawChromeBezel (juce::Graphics& g, juce::Rectangle<float> bezel, float radius)
{
    juce::Path outline;
    outline.addRoundedRectangle (bezel, radius);
    drawRoundedShadow (g, bezel, radius, juce::Colours::black.withAlpha (0.45f), 10, { 0, 4 });

    // Chrome: lit along the top, darker towards the front, with the bright
    // and dark bands of its curved sides.
    if (Finish::neonRings())
    {
        // (0.48.0) The neon finishes: the gradient, keeping the chrome's lighting.
        g.setGradientFill (Finish::neonGradient (bezel.getX(), bezel.getRight()));
        g.fillPath (outline);
        juce::ColourGradient light (juce::Colours::white.withAlpha (0.45f), 0.0f, bezel.getY(), juce::Colours::black.withAlpha (0.45f), 0.0f, bezel.getBottom(), false);
        light.addColour (0.12, juce::Colours::white.withAlpha (0.12f));
        light.addColour (0.6, juce::Colours::transparentBlack);
        g.setGradientFill (light);
        g.fillPath (outline);
    }
    else
    {
        juce::ColourGradient chrome (juce::Colour (0xfffbf5f8), 0.0f, bezel.getY(), juce::Colour (0xff4a3c43), 0.0f, bezel.getBottom(), false);
        chrome.addColour (0.1, juce::Colour (0xffd6c6ce));
        chrome.addColour (0.55, juce::Colour (0xff998792));
        chrome.addColour (0.82, juce::Colour (0xffc2b0b9));
        g.setGradientFill (chrome);
        g.fillPath (outline);
    }
    juce::ColourGradient sides (juce::Colours::white.withAlpha (0.35f), bezel.getX(), 0.0f,
                                juce::Colours::white.withAlpha (0.35f), bezel.getRight(), 0.0f, false);
    sides.addColour (0.04, juce::Colours::black.withAlpha (0.12f));
    sides.addColour (0.5, juce::Colours::white.withAlpha (0.0f));
    sides.addColour (0.96, juce::Colours::black.withAlpha (0.12f));
    g.setGradientFill (sides);
    g.fillPath (outline);
    g.setColour (juce::Colours::black.withAlpha (0.6f));
    g.strokePath (outline, juce::PathStrokeType (1.0f));

    // The well the key sits down in, its lower edge catching a little light.
    const auto well = bezel.reduced (4.5f);
    const auto wellRadius = juce::jmax (1.0f, radius - 3.5f);
    g.setColour (juce::Colour (0xff120b0e));
    g.fillRoundedRectangle (well, wellRadius);
    g.setGradientFill (juce::ColourGradient (juce::Colours::white.withAlpha (0.0f), 0.0f, well.getCentreY(),
                                             juce::Colours::white.withAlpha (0.25f), 0.0f, well.getBottom(), false));
    g.drawRoundedRectangle (well, wellRadius, 1.0f);
    return well;
}

void ParagonLookAndFeel::drawStampedText (juce::Graphics& g, const juce::String& text, juce::Rectangle<float> area,
                                          juce::Justification justification, juce::Colour colour)
{
    g.setColour (Finish::stampEdge());
    g.drawText (text, area.translated (0.0f, 1.0f), justification, false);
    g.setColour (colour);
    g.drawText (text, area, justification, false);
}

void ParagonLookAndFeel::positionComboBoxText (juce::ComboBox& box, juce::Label& label)
{
    LookAndFeel_V4::positionComboBoxText (box, label);
    label.setMinimumHorizontalScale (0.6f);
}

int ParagonLookAndFeel::getSliderThumbRadius (juce::Slider& slider)
{
    if (slider.getProperties()[eqFaderProperty])
        return eqFaderThumbRadius;
    if (slider.getProperties()[channelFaderProperty])
        return channelFaderThumbRadius;
    return LookAndFeel_V4::getSliderThumbRadius (slider);
}

void ParagonLookAndFeel::drawLabel (juce::Graphics& g, juce::Label& label)
{
    // LookAndFeel_V2's, the text's colour through setTextFill (0.189.0).
    g.fillAll (label.findColour (juce::Label::backgroundColourId));
    if (! label.isBeingEdited())
    {
        const auto alpha = label.isEnabled() ? 1.0f : 0.5f;
        const juce::Font font (getLabelFont (label));
        g.setFont (font);
        const auto textArea = getLabelBorderSize (label).subtractedFrom (label.getLocalBounds());
        ParagonColours::setTextFill (g, label.findColour (juce::Label::textColourId).withMultipliedAlpha (alpha), label.getText(), textArea,
                                     label.getJustificationType());
        g.drawFittedText (label.getText(), textArea, label.getJustificationType(),
                          juce::jmax (1, (int) ((float) textArea.getHeight() / font.getHeight())), label.getMinimumHorizontalScale());
        ParagonColours::setFill (g, label.findColour (juce::Label::outlineColourId).withMultipliedAlpha (alpha), label.getLocalBounds());
    }
    else if (label.isEnabled())
        ParagonColours::setFill (g, label.findColour (juce::Label::outlineColourId), label.getLocalBounds());
    g.drawRect (label.getLocalBounds());
}

void ParagonLookAndFeel::drawTextEditorOutline (juce::Graphics& g, int width, int height, juce::TextEditor& editor)
{
    if (dynamic_cast<juce::AlertWindow*> (editor.getParentComponent()) != nullptr || ! editor.isEnabled())
        return;
    const juce::Rectangle<int> area (width, height);
    if (editor.hasKeyboardFocus (true) && ! editor.isReadOnly())
    {
        ParagonColours::setFill (g, editor.findColour (juce::TextEditor::focusedOutlineColourId), area);
        g.drawRect (area, 2);
    }
    else
    {
        ParagonColours::setFill (g, editor.findColour (juce::TextEditor::outlineColourId), area);
        g.drawRect (area);
    }
}

void ParagonLookAndFeel::drawComboBox (juce::Graphics& g, int width, int height, bool, int, int, int, int, juce::ComboBox& box)
{
    // LookAndFeel_V4's, the outline and arrow through setFill (0.189.0).
    const auto cornerSize = box.findParentComponentOfClass<juce::ChoicePropertyComponent>() != nullptr ? 0.0f : 3.0f;
    const juce::Rectangle<int> boxBounds (0, 0, width, height);
    g.setColour (box.findColour (juce::ComboBox::backgroundColourId));
    g.fillRoundedRectangle (boxBounds.toFloat(), cornerSize);
    const auto outline = box.findColour (box.hasKeyboardFocus (true) ? juce::ComboBox::focusedOutlineColourId : juce::ComboBox::outlineColourId);
    ParagonColours::setFill (g, box.hasKeyboardFocus (true) ? outline : box.findColour (juce::ComboBox::outlineColourId), boxBounds);
    g.drawRoundedRectangle (boxBounds.toFloat().reduced (0.5f, 0.5f), cornerSize, 1.0f);
    const juce::Rectangle<int> arrowZone (width - 30, 0, 20, height);
    juce::Path path;
    path.startNewSubPath ((float) arrowZone.getX() + 3.0f, (float) arrowZone.getCentreY() - 2.0f);
    path.lineTo ((float) arrowZone.getCentreX(), (float) arrowZone.getCentreY() + 3.0f);
    path.lineTo ((float) arrowZone.getRight() - 3.0f, (float) arrowZone.getCentreY() - 2.0f);
    ParagonColours::setFill (g, box.findColour (juce::ComboBox::arrowColourId).withAlpha (box.isEnabled() ? 0.9f : 0.2f), path.getBounds());
    g.strokePath (path, juce::PathStrokeType (2.0f));
}

void ParagonLookAndFeel::drawPopupMenuSectionHeader (juce::Graphics& g, const juce::Rectangle<int>& area, const juce::String& sectionName)
{
    g.setFont (getPopupMenuFont().boldened());
    const juce::Rectangle<int> textArea (area.getX() + 12, area.getY(), area.getWidth() - 16, (int) ((float) area.getHeight() * 0.8f));
    ParagonColours::setTextFill (g, findColour (juce::PopupMenu::headerTextColourId), sectionName, textArea, juce::Justification::bottomLeft);
    g.drawFittedText (sectionName, textArea, juce::Justification::bottomLeft, 1);
}

void ParagonLookAndFeel::drawScrollbar (juce::Graphics& g, juce::ScrollBar&, int x, int y, int width, int height, bool isScrollbarVertical,
                                        int thumbStartPosition, int thumbSize, bool isMouseOver, bool isMouseDown)
{
    const auto track = juce::Rectangle<int> (x, y, width, height).toFloat();
    g.setColour (juce::Colour (0xff0b090c));
    g.fillRect (track);
    g.setColour (ParagonColours::panelEdge);
    g.drawRect (track, 1.0f);
    if (thumbSize <= 0)
        return;
    const auto thumb = (isScrollbarVertical ? juce::Rectangle<float> ((float) x, (float) thumbStartPosition, (float) width, (float) thumbSize)
                                            : juce::Rectangle<float> ((float) thumbStartPosition, (float) y, (float) thumbSize, (float) height))
                         .reduced (3.0f);
    // (0.189.0) The thumb in the family gradient along its length.
    g.setGradientFill (ParagonColours::accentGradient (thumb, isScrollbarVertical, isMouseDown ? 1.0f : isMouseOver ? 0.9f : 0.75f));
    g.fillRoundedRectangle (thumb, juce::jmin (thumb.getWidth(), thumb.getHeight()) * 0.5f);
}

//==============================================================================
void ParagonLookAndFeel::drawAlertBox (juce::Graphics& g, juce::AlertWindow& alert, const juce::Rectangle<int>& textArea, juce::TextLayout& textLayout)
{
    // (0.273.0, the owner asked) Every question box as the progress box of 0.272.0: the deep
    // black body, the family's red glow along the edge, the PR7-S mark large and centred across
    // the top (`alertMarkHeight`: JUCE's layout leaves `alertTopSpace` for it, PatchJuce.cmake),
    // the title and message centred under it in the larger font, the fields and keys below.
    const auto bounds = alert.getLocalBounds().toFloat().reduced (1.0f);
    g.setColour (juce::Colour (0xff0c0a0d));
    g.fillRoundedRectangle (bounds, 8.0f);
    g.setColour (ParagonColours::glow.withAlpha (0.35f));
    g.drawRoundedRectangle (bounds.reduced (1.5f), 7.0f, 3.0f);
    g.setColour (ParagonColours::glow);
    g.drawRoundedRectangle (bounds, 8.0f, 1.2f);

    const auto mark = alertMarkArea (bounds);
    Logo::drawMark (g, mark, juce::Justification::centred,
                    { juce::Colours::white, ParagonColours::glow, {}, {}, 1.0f, true });

    // The text under the mark, down to the first field or key (centred: the layout is made centred).
    const auto textTop = mark.getBottom() + (float) alertMarkGap;
    auto lowest = (float) alert.getHeight() - 18.0f;
    for (auto* child : alert.getChildren())
        if (child->isVisible() && (float) child->getY() > textTop)
            lowest = juce::jmin (lowest, (float) child->getY() - 6.0f);
    textLayout.draw (g, juce::Rectangle<float> (bounds.getX() + 22.0f, textTop, juce::jmax (40.0f, bounds.getWidth() - 44.0f),
                                                juce::jmax (textLayout.getHeight(), lowest - textTop)));
    juce::ignoreUnused (textArea);
}

juce::Rectangle<float> ParagonLookAndFeel::alertMarkArea (juce::Rectangle<float> bounds)
{
    // As the progress box's: 22 px in from the sides, 18 down, 44 tall.
    return bounds.reduced (22.0f, 0.0f).withTop (bounds.getY() + 18.0f).withHeight ((float) alertMarkHeight);
}

juce::AlertWindow* ParagonLookAndFeel::createAlertWindow (const juce::String& title, const juce::String& message, const juce::String& button1,
                                                         const juce::String& button2, const juce::String& button3, juce::MessageBoxIconType icon,
                                                         int numButtons, juce::Component* associatedComponent)
{
    // (0.57.4) JUCE's own boxes (questions, notices) see-through at the corners too.
    auto* box = juce::LookAndFeel_V4::createAlertWindow (title, message, button1, button2, button3, icon, numButtons, associatedComponent);
    if (box != nullptr)
        FamilyAlertWindow::makeSeeThrough (*box);
    return box;
}

// (0.273.0) Larger, as the progress box's (its message is titleFont (20)): the title 26, the message 20.
juce::Font ParagonLookAndFeel::getAlertWindowTitleFont()   { return juce::Font (titleFont (26.0f)); }
juce::Font ParagonLookAndFeel::getAlertWindowMessageFont() { return juce::Font (textFont (20.0f, juce::Font::plain)); }
juce::Font ParagonLookAndFeel::getAlertWindowFont()        { return juce::Font (textFont (17.0f, juce::Font::plain)); }
int ParagonLookAndFeel::getAlertWindowButtonHeight()       { return 34; }

void ParagonLookAndFeel::drawProgressBar (juce::Graphics& g, juce::ProgressBar&, int width, int height, double progress, const juce::String& textToShow)
{
    // The bar as a horizontal meter, lit from the left as it goes (an unknown
    // amount: a lit stretch running along); the text over it at the right.
    const auto area = juce::Rectangle<float> (0.0f, 0.0f, (float) width, (float) height);
    const auto bar = area.withTrimmedRight (textToShow.isNotEmpty() ? 58.0f : 0.0f);
    if (progress >= 0.0 && progress <= 1.0)
        LevelMeter::paintSegments (g, bar, (float) progress, -1.0f, false, 4.0f);
    else
    {
        LevelMeter::paintSegments (g, bar, 0.0f, -1.0f, false, 4.0f);
        const auto phase = (float) std::fmod (juce::Time::getMillisecondCounterHiRes() / 1500.0, 1.0);
        g.setColour (ParagonColours::meterColour (phase).withAlpha (0.8f));
        g.fillRect (bar.withWidth (bar.getWidth() * 0.2f).withX (bar.getX() + bar.getWidth() * 0.8f * phase));
    }
    if (textToShow.isNotEmpty())
    {
        g.setColour (ParagonColours::text);
        g.setFont (titleFont (juce::jmin (18.0f, (float) height * 0.8f)));
        g.drawText (textToShow, area.withTrimmedLeft (bar.getWidth() + 6.0f), juce::Justification::centredRight, false);
    }
}

void ParagonLookAndFeel::drawTableHeaderBackground (juce::Graphics& g, juce::TableHeaderComponent& header)
{
    auto area = header.getLocalBounds();
    g.setColour (juce::Colour (0xff1b1419));   // (the Hub's section strips)
    g.fillRect (area);
    const auto line = area.removeFromBottom (1);
    ParagonColours::setFill (g, ParagonColours::accent.withAlpha (0.35f), line);
    g.fillRect (line);
    g.setColour (juce::Colours::black.withAlpha (0.5f));
    for (int i = header.getNumColumns (true); --i >= 0;)
        g.fillRect (header.getColumnPosition (i).removeFromRight (1).reduced (0, 6));
}

void ParagonLookAndFeel::drawTableHeaderColumn (juce::Graphics& g, juce::TableHeaderComponent&, const juce::String& columnName, int,
                                                int width, int height, bool isMouseOver, bool isMouseDown, int columnFlags)
{
    const auto highlight = isMouseDown ? 0.16f : isMouseOver ? 0.08f : 0.0f;
    if (highlight > 0.0f)
    {
        ParagonColours::setFill (g, ParagonColours::accent.withAlpha (highlight), juce::Rectangle<int> (width, height));
        g.fillRect (0, 0, width, height);
    }
    auto area = juce::Rectangle<int> (width, height).reduced (8, 0);
    const auto sorted = (columnFlags & (juce::TableHeaderComponent::sortedForwards | juce::TableHeaderComponent::sortedBackwards)) != 0;
    if (sorted)
    {
        auto arrowArea = area.removeFromRight (14).toFloat().withSizeKeepingCentre (8.0f, 6.0f);
        juce::Path arrow;
        const auto forwards = (columnFlags & juce::TableHeaderComponent::sortedForwards) != 0;
        arrow.addTriangle (arrowArea.getX(), forwards ? arrowArea.getBottom() : arrowArea.getY(),
                           arrowArea.getRight(), forwards ? arrowArea.getBottom() : arrowArea.getY(),
                           arrowArea.getCentreX(), forwards ? arrowArea.getY() : arrowArea.getBottom());
        ParagonColours::setFill (g, ParagonColours::accent, arrowArea);
        g.fillPath (arrow);
    }
    g.setFont (textFont (13.0f));
    ParagonColours::setTextFill (g, sorted ? ParagonColours::accent : ParagonColours::textDim, columnName.toUpperCase(), area,
                                 juce::Justification::centredLeft);
    g.drawFittedText (columnName.toUpperCase(), area, juce::Justification::centredLeft, 1);
}
