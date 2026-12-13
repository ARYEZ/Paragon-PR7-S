#include "Logo.h"

#include "ui/Finish.h"
#include "ui/ParagonLookAndFeel.h"

namespace Logo
{
    namespace
    {
        // The letters are designed 1 unit tall, upright, then slanted. Stems
        // are 0.24 wide and bars 0.2 tall: chunky, for a bold silhouette.
        constexpr float slant = 0.3f;     // how far the top leans right, per unit of height
        constexpr float spacing = 0.1f;
        constexpr float letterWidths[] = { 0.8f, 0.84f, 0.8f, 0.4f, 0.8f };   // P, R, 7, dash, S
        constexpr float totalWidth = 0.8f + 0.84f + 0.8f + 0.4f + 0.8f + 4.0f * spacing + slant;

        // The two speed cuts, as fractions of the height from the top.
        constexpr std::pair<float, float> cuts[] = { { 0.63f, 0.68f }, { 0.79f, 0.83f } };

        void addPolygon (juce::Path& path, std::initializer_list<juce::Point<float>> points, float x)
        {
            auto first = true;
            for (auto point : points)
            {
                point.x += x;
                if (first)
                    path.startNewSubPath (point);
                else
                    path.lineTo (point);
                first = false;
            }
            path.closeSubPath();
        }

        // P's body (R shares it): bevelled corners on the bowl, and its counter.
        void addBowl (juce::Path& path, float x)
        {
            addPolygon (path, { { 0.0f, 0.0f }, { 0.64f, 0.0f }, { 0.8f, 0.15f }, { 0.8f, 0.45f }, { 0.64f, 0.6f },
                                { 0.24f, 0.6f }, { 0.24f, 1.0f }, { 0.0f, 1.0f } }, x);
            addPolygon (path, { { 0.24f, 0.2f }, { 0.56f, 0.2f }, { 0.56f, 0.4f }, { 0.24f, 0.4f } }, x);
        }

        // The letters, 1 unit tall, upright: [0] is P, R and "-S", [1] is the 7.
        std::pair<juce::Path, juce::Path> letterPaths()
        {
            juce::Path pr, seven;
            pr.setUsingNonZeroWinding (false);   // so the bowls' counters are holes

            auto x = 0.0f;
            addBowl (pr, x);
            x += letterWidths[0] + spacing;

            addBowl (pr, x);
            addPolygon (pr, { { 0.4f, 0.6f }, { 0.64f, 0.6f }, { 0.84f, 1.0f }, { 0.6f, 1.0f } }, x);   // R's leg
            x += letterWidths[1] + spacing;

            addPolygon (seven, { { 0.0f, 0.0f }, { 0.8f, 0.0f }, { 0.8f, 0.2f }, { 0.44f, 1.0f }, { 0.18f, 1.0f },
                                 { 0.5f, 0.2f }, { 0.0f, 0.2f } }, x);
            x += letterWidths[2] + spacing;

            // "-S" (the studio): a dash at mid height, clear of the speed
            // cuts, and an S with the same bevelled corners as the P and R.
            addPolygon (pr, { { 0.0f, 0.42f }, { 0.4f, 0.42f }, { 0.4f, 0.6f }, { 0.0f, 0.6f } }, x);
            x += letterWidths[3] + spacing;

            addPolygon (pr, { { 0.16f, 0.0f }, { 0.8f, 0.0f }, { 0.8f, 0.2f }, { 0.24f, 0.2f }, { 0.24f, 0.4f },
                              { 0.64f, 0.4f }, { 0.8f, 0.55f }, { 0.8f, 0.85f }, { 0.64f, 1.0f }, { 0.0f, 1.0f },
                              { 0.0f, 0.8f }, { 0.56f, 0.8f }, { 0.56f, 0.6f }, { 0.16f, 0.6f }, { 0.0f, 0.45f }, { 0.0f, 0.15f } }, x);

            // Lean them forward: the top moves right, the baseline stays put.
            const auto lean = juce::AffineTransform (1.0f, -slant, slant, 0.0f, 1.0f, 0.0f);
            pr.applyTransform (lean);
            seven.applyTransform (lean);
            return { pr, seven };
        }
    }

    float widthFor (float height) noexcept
    {
        return height * totalWidth;
    }

    juce::Rectangle<float> drawMark (juce::Graphics& g, juce::Rectangle<float> area, juce::Justification justification, const Style& style)
    {
        const auto height = juce::jmin (area.getHeight(), area.getWidth() / totalWidth);
        const auto bounds = justification.appliedToRectangle (juce::Rectangle<float> (widthFor (height), height), area);

        static const auto letters = letterPaths();
        const auto place = juce::AffineTransform::scale (height).translated (bounds.getX(), bounds.getY());
        auto pr = letters.first, seven = letters.second;
        pr.applyTransform (place);
        seven.applyTransform (place);

        if (style.glow)
        {
            // A soft neon halo behind the 7, wider and fainter outwards.
            for (int ring = 3; ring >= 1; --ring)
            {
                g.setColour (style.seven.withAlpha (0.1f * (float) (4 - ring)));
                g.strokePath (seven, juce::PathStrokeType (height * 0.07f * (float) ring, juce::PathStrokeType::curved));
            }
        }

        juce::Graphics::ScopedSaveState saved (g);
        for (const auto& [top, bottom] : cuts)
            g.excludeClipRegion (juce::Rectangle<float> (bounds.getX() - height, bounds.getY() + height * top,
                                                         bounds.getWidth() + 2.0f * height, height * (bottom - top))
                                     .getSmallestIntegerContainer());

        if (! style.highlight.isTransparent())
        {
            const auto down = juce::AffineTransform::translation (0.0f, juce::jmax (1.0f, height * 0.04f));
            g.setColour (style.highlight);
            g.fillPath (pr, down);
            g.fillPath (seven, down);
        }

        g.setColour (style.letters);
        g.fillPath (pr);
        g.setColour (style.seven);
        g.fillPath (seven);

        if (! style.outline.isTransparent())
        {
            g.setColour (style.outline);
            const juce::PathStrokeType stroke (style.outlineWidth, juce::PathStrokeType::mitered);
            g.strokePath (pr, stroke);
            g.strokePath (seven, stroke);
        }
        return bounds;
    }

    void drawAppIcon (juce::Graphics& g, juce::Rectangle<float> area, bool withName)
    {
        const auto size = juce::jmin (area.getWidth(), area.getHeight());
        const auto tile = area.withSizeKeepingCentre (size, size).reduced (size * 0.02f);
        const auto corner = size * 0.2f;

        // The tile: pearl onyx, a touch lighter at the top, the family's red glow round its edge.
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xff1d171c), tile.getCentreX(), tile.getY(),
                                                 juce::Colour (0xff070508), tile.getCentreX(), tile.getBottom(), false));
        g.fillRoundedRectangle (tile, corner);
        if (size >= 24.0f)
        {
            g.setColour (ParagonColours::glow.withAlpha (0.28f));
            g.drawRoundedRectangle (tile.reduced (size * 0.025f), corner * 0.9f, size * 0.035f);
        }
        g.setColour (ParagonColours::glow);
        g.drawRoundedRectangle (tile.reduced (size * 0.008f), corner, juce::jmax (1.0f, size * 0.012f));

        // The monogram: the mark's 7 and S, side by side, 1 unit tall, slanted as the mark.
        juce::Path seven, ess;
        ess.setUsingNonZeroWinding (false);
        addPolygon (seven, { { 0.0f, 0.0f }, { 0.8f, 0.0f }, { 0.8f, 0.2f }, { 0.44f, 1.0f }, { 0.18f, 1.0f },
                             { 0.5f, 0.2f }, { 0.0f, 0.2f } }, 0.0f);
        addPolygon (ess, { { 0.16f, 0.0f }, { 0.8f, 0.0f }, { 0.8f, 0.2f }, { 0.24f, 0.2f }, { 0.24f, 0.4f },
                           { 0.64f, 0.4f }, { 0.8f, 0.55f }, { 0.8f, 0.85f }, { 0.64f, 1.0f }, { 0.0f, 1.0f },
                           { 0.0f, 0.8f }, { 0.56f, 0.8f }, { 0.56f, 0.6f }, { 0.16f, 0.6f }, { 0.0f, 0.45f }, { 0.0f, 0.15f } },
                    0.8f + spacing * 1.5f);
        const auto lean = juce::AffineTransform (1.0f, -slant, slant, 0.0f, 1.0f, 0.0f);
        seven.applyTransform (lean);
        ess.applyTransform (lean);
        auto inner = tile.reduced (size * 0.13f);
        auto nameArea = withName ? inner.removeFromBottom (inner.getHeight() * 0.24f) : juce::Rectangle<float>();

        // Fitted by the letters' own outline (the slant included), centred in what's left.
        juce::Path both (seven);
        both.addPath (ess);
        const auto shape = both.getBounds();
        const auto fit = juce::jmin (inner.getWidth() * 0.9f / shape.getWidth(), inner.getHeight() * (withName ? 0.86f : 0.78f) / shape.getHeight());
        const auto place = juce::AffineTransform::translation (-shape.getCentreX(), -shape.getCentreY())
                               .scaled (fit).translated (inner.getCentreX(), inner.getCentreY());
        seven.applyTransform (place);
        ess.applyTransform (place);
        const auto box = seven.getBounds().getUnion (ess.getBounds());
        const auto height = box.getHeight();

        // The letters (crisp: no halo), the speed cuts through them when big enough to see. The 7 in the
        // family's colours, pink at the top to orange at its foot; the S pearl white.
        {
            juce::Graphics::ScopedSaveState saved (g);
            if (size >= 48.0f)
                for (const auto& [top, bottom] : cuts)
                    g.excludeClipRegion (juce::Rectangle<float> (tile.getX(), box.getY() + height * top, tile.getWidth(), height * (bottom - top))
                                             .getSmallestIntegerContainer());
            const auto sevenBox = seven.getBounds();
            g.setGradientFill (juce::ColourGradient (juce::Colour (0xffde0639), sevenBox.getCentreX(), sevenBox.getY(),
                                                     juce::Colour (0xffcd6619), sevenBox.getCentreX(), sevenBox.getBottom(), false));
            g.fillPath (seven);
            g.setColour (juce::Colour (0xfff4eeea));   // pearl white
            g.fillPath (ess);
        }

        // The whole mark under it, and the family's neon stripe between.
        if (withName)
        {
            const auto stripe = nameArea.removeFromTop (nameArea.getHeight() * 0.22f).withSizeKeepingCentre (inner.getWidth() * 0.82f, juce::jmax (1.0f, size * 0.012f));
            g.setGradientFill (Finish::neonGradient (stripe.getX(), stripe.getRight()));
            g.fillRect (stripe);
            drawMark (g, nameArea.reduced (0.0f, nameArea.getHeight() * 0.08f), juce::Justification::centred,
                      { juce::Colour (0xfff4eeea), juce::Colour (0xffe0103c), {}, {}, 1.0f, false });
        }
    }

    juce::Rectangle<float> drawHeroMark (juce::Graphics& g, juce::Rectangle<float> area, juce::Justification justification,
                                         juce::Colour ink, int look)
    {
        if (look <= 0)
            return drawMark (g, area, justification, { ink, juce::Colour (0xffe0103c), Finish::stampEdge(), {}, 1.0f, false });

        const auto height = juce::jmin (area.getHeight(), area.getWidth() / totalWidth);
        const auto bounds = justification.appliedToRectangle (juce::Rectangle<float> (widthFor (height), height), area);
        static const auto letters = letterPaths();
        const auto place = juce::AffineTransform::scale (height).translated (bounds.getX(), bounds.getY());
        auto pr = letters.first, seven = letters.second;
        pr.applyTransform (place);
        seven.applyTransform (place);
        juce::Path all (pr);
        all.addPath (seven);

        const auto pink = juce::Colour (0xffde0639), red = juce::Colour (0xffd42e2a), orange = juce::Colour (0xffcd6619);
        const auto pearl = juce::Colour (0xfff4eeea);
        const auto across = [&] (float alpha)
        {
            juce::ColourGradient gr (pink.withAlpha (alpha), bounds.getX(), bounds.getY(), orange.withAlpha (alpha), bounds.getRight(), bounds.getBottom(), false);
            gr.addColour (0.5, red.withAlpha (alpha));
            return gr;
        };
        const auto down = [&] (const juce::Path& p, juce::Colour top, juce::Colour bottom)
        {
            const auto b = p.getBounds();
            return juce::ColourGradient (top, b.getCentreX(), b.getY(), bottom, b.getCentreX(), b.getBottom(), false);
        };

        // Behind: a drop shadow that lifts the letters off the unit, and the neon glow.
        {
            juce::DropShadow (juce::Colours::black.withAlpha (0.75f), juce::roundToInt (height * 0.16f),
                              { juce::roundToInt (height * 0.05f), juce::roundToInt (height * 0.08f) }).drawForPath (g, all);
            const auto& glowOf = look == 1 ? seven : all;
            for (int ring = 5; ring >= 1; --ring)
            {
                if (look == 2)
                    g.setGradientFill (across (0.05f * (float) (6 - ring)));
                else
                    g.setGradientFill (look == 3 ? across (0.07f * (float) (6 - ring)) : down (seven, pink.withAlpha (0.08f * (float) (6 - ring)), orange.withAlpha (0.08f * (float) (6 - ring))));
                g.strokePath (glowOf, juce::PathStrokeType (height * 0.06f * (float) ring, juce::PathStrokeType::curved));
            }
        }

        // A speed streak under the letters, trailing back from the 7.
        {
            const auto streak = juce::Rectangle<float> (bounds.getX() - height * 0.2f, bounds.getBottom() + height * 0.1f,
                                                        bounds.getWidth() * 0.92f, juce::jmax (2.0f, height * 0.06f));
            juce::ColourGradient gr (pink.withAlpha (0.0f), streak.getX(), 0.0f, orange, streak.getRight(), 0.0f, false);
            gr.addColour (0.55, red);
            g.setGradientFill (gr);
            g.fillRect (streak);
            g.setColour (pearl.withAlpha (0.5f));
            g.fillRect (streak.withTrimmedLeft (streak.getWidth() * 0.6f).withHeight (juce::jmax (1.0f, streak.getHeight() * 0.3f)));
        }

        juce::Graphics::ScopedSaveState saved (g);
        for (const auto& [top, bottom] : cuts)
            g.excludeClipRegion (juce::Rectangle<float> (bounds.getX() - height, bounds.getY() + height * top,
                                                         bounds.getWidth() + 2.0f * height, height * (bottom - top))
                                     .getSmallestIntegerContainer());
        const auto sevenFill = down (seven, pink, orange);
        if (look == 1)
        {
            // NEON: the letters in the finish's ink, the 7 a lit tube.
            g.setColour (ink);
            g.fillPath (pr);
            g.setGradientFill (sevenFill);
            g.fillPath (seven);
            g.setColour (pearl.withAlpha (0.7f));
            g.strokePath (seven, juce::PathStrokeType (juce::jmax (1.0f, height * 0.025f)));
        }
        else if (look == 2)
        {
            // CHROME: polished letters (bright, a dark band at the middle, bright again), a dark edge; the 7 lit.
            juce::ColourGradient chrome (juce::Colours::white, 0.0f, bounds.getY(), juce::Colour (0xff8d8590), 0.0f, bounds.getBottom(), false);
            chrome.addColour (0.42, juce::Colour (0xffd9d2d6));
            chrome.addColour (0.5, juce::Colour (0xff3a3238));
            chrome.addColour (0.62, juce::Colour (0xffb7aeb4));
            g.setGradientFill (chrome);
            g.fillPath (pr);
            g.setGradientFill (sevenFill);
            g.fillPath (seven);
            g.setColour (juce::Colours::black.withAlpha (0.8f));
            g.strokePath (all, juce::PathStrokeType (juce::jmax (1.0f, height * 0.02f), juce::PathStrokeType::mitered));
        }
        else
        {
            // FIRE: every letter in the family gradient, a pearl rim, a light along the tops.
            g.setGradientFill (across (1.0f));
            g.fillPath (all);
            g.setGradientFill (juce::ColourGradient (pearl.withAlpha (0.45f), 0.0f, bounds.getY(), pearl.withAlpha (0.0f), 0.0f, bounds.getY() + height * 0.45f, false));
            g.fillPath (all);
            g.setColour (pearl.withAlpha (0.85f));
            g.strokePath (all, juce::PathStrokeType (juce::jmax (1.0f, height * 0.022f), juce::PathStrokeType::mitered));
        }
        return bounds;
    }

    void drawFireText (juce::Graphics& g, const juce::String& text, const juce::Font& font, juce::Rectangle<float> area, juce::Justification justification)
    {
        juce::GlyphArrangement glyphs;
        glyphs.addLineOfText (font, text, 0.0f, 0.0f);
        juce::Path path;
        glyphs.createPath (path);
        if (path.isEmpty())
            return;
        const auto shape = path.getBounds();
        const auto placed = justification.appliedToRectangle (shape, area);
        path.applyTransform (juce::AffineTransform::translation (placed.getX() - shape.getX(), placed.getY() - shape.getY()));
        const auto b = path.getBounds();
        const auto across = [&] (float alpha)
        {
            juce::ColourGradient gr (juce::Colour (0xffde0639).withAlpha (alpha), b.getX(), b.getY(),
                                     juce::Colour (0xffcd6619).withAlpha (alpha), b.getRight(), b.getBottom(), false);
            gr.addColour (0.5, juce::Colour (0xffd42e2a).withAlpha (alpha));
            return gr;
        };
        const auto h = b.getHeight();
        for (int ring = 3; ring >= 1; --ring)
        {
            g.setGradientFill (across (0.09f * (float) (4 - ring)));
            g.strokePath (path, juce::PathStrokeType (h * 0.09f * (float) ring, juce::PathStrokeType::curved));
        }
        g.setGradientFill (across (1.0f));
        g.fillPath (path);
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xfff4eeea).withAlpha (0.4f), 0.0f, b.getY(),
                                                 juce::Colour (0xfff4eeea).withAlpha (0.0f), 0.0f, b.getY() + h * 0.5f, false));
        g.fillPath (path);
        g.setColour (juce::Colour (0xfff4eeea).withAlpha (0.55f));
        g.strokePath (path, juce::PathStrokeType (juce::jmax (0.6f, h * 0.035f)));
    }

    juce::Image makeAppIcon (int size, bool withName)
    {
        juce::Image image (juce::Image::ARGB, size, size, true, juce::SoftwareImageType());
        juce::Graphics g (image);
        drawAppIcon (g, image.getBounds().toFloat(), withName);
        return image;
    }
}
