#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

// Colours taken from the mockup: near-black panels with an
// orange accent.
namespace ParagonColours
{
    inline const juce::Colour background { 0xff060407 };   // measured off the mockup: near black, faintly purple
    inline const juce::Colour panel      { 0xff0c0a0d };
    inline const juce::Colour panelEdge  { 0xff27222a };
    inline const juce::Colour accent     { 0xffff7a1a };
    inline const juce::Colour accentDim  { 0xff5a2a0a };
    inline const juce::Colour meterRed   { 0xffff3b2f };
    // The meters' colour from the bottom (0) to the top (1): orange to
    // pink-red, as on PR7-C's meters.
    inline juce::Colour meterColour (float t)
    {
        return juce::Colour (0xffff7a1a).interpolatedWith (juce::Colour (0xffff1f5a), juce::jlimit (0.0f, 1.0f, t));
    }
    inline const juce::Colour text       { 0xffe8e8ea };
    inline const juce::Colour textDim    { 0xff8a8a92 };
    inline const juce::Colour pearlWhite { 0xfff4eeea };   // (0.189.0) where the accent can't be a gradient

    // The silver pedal unit, and dark "ink" for text printed on it.
    inline const juce::Colour metalLight { 0xfff1edef };
    inline const juce::Colour metalMid   { 0xffd5cfd2 };
    inline const juce::Colour metalDark  { 0xffa59ea2 };
    inline const juce::Colour ink        { 0xff26252a };
    inline const juce::Colour inkDim     { 0xff6b6569 };
    inline const juce::Colour glow       { 0xffff4a3a };   // the red-orange edge light

    // (PR7-G's signal-chain block colours aren't here: PR7-S keeps to the
    // family's red, pink and orange, pearl white and pearl onyx.)
}

// (0.57.4) A question box with see-through corners, as the progress box (the owner: the boxes'
// corners showed squared-off ends). JUCE makes an AlertWindow a solid square desktop window, so
// the rounded box drawAlertBox paints left the square's corners filled in; this one is made
// see-through and put on the desktop again before it's shown. Every box the studio makes is one
// (ParagonLookAndFeel::createAlertWindow makes JUCE's own boxes see-through too).
class FamilyAlertWindow final : public juce::AlertWindow
{
public:
    FamilyAlertWindow (const juce::String& title, const juce::String& message,
                       juce::MessageBoxIconType icon = juce::MessageBoxIconType::NoIcon, juce::Component* associated = nullptr)
        : juce::AlertWindow (title, message, icon, associated)
    {
        makeSeeThrough (*this);
    }

    static void makeSeeThrough (juce::AlertWindow& box)
    {
        // (JUCE's own shadow is drawn round the window's square: off, as the progress box has none.)
        box.setDropShadowEnabled (false);
        box.setOpaque (false);
        // (0.331.0) Over every window of the studio's, plug-in windows too: a question hidden under one made a close
        // look frozen (the owner's log: the Save question waiting, nothing to click).
        box.setAlwaysOnTop (true);
        box.addToDesktop();   // (again: a window's see-through is set as it goes on the desktop)
        useChosenDrawing (box);
    }

    // (0.73.4) DRAW WITHOUT THE GRAPHICS CARD: JUCE makes every new window with the graphics card's renderer, and the
    // studio's timer switched windows over up to a second later, so a menu opened drawn one way and was drawn again the
    // other way (the owner's "mini glitches"). Menus and boxes are switched here as they're made, before they're seen.
    static inline bool softwareDrawing = false;
    // (0.334.0) A window with this property is always drawn with the processor (the progress box: see ProgressBox::set).
    static constexpr const char* keepsSoftwareDrawingProperty = "paragonKeepsSoftwareDrawing";
    static bool useDrawing (juce::ComponentPeer& peer, bool software)
    {
        const auto engines = peer.getAvailableRenderingEngines();
        if (engines.size() < 2)
            return false;
        const auto softwareIndex = engines.indexOf ("Software Renderer");
        auto wanted = softwareIndex;
        if (! software)
            for (int e = 0; e < engines.size(); ++e)
                if (e != softwareIndex)
                    wanted = e;
        if (wanted < 0 || peer.getCurrentRenderingEngine() == wanted)
            return false;
        peer.setCurrentRenderingEngine (wanted);
        return true;
    }
    static void useChosenDrawing (juce::Component& window)
    {
        if (auto* peer = window.getPeer())
            useDrawing (*peer, softwareDrawing);
    }
};

class ParagonLookAndFeel final : public juce::LookAndFeel_V4
{
public:
    ParagonLookAndFeel();

    // Set this property on a slider to draw it as one of the big black
    // knobs on the pedal face (RIG LEVEL, PRESENCE) instead of the
    // small ringed knob.
    static constexpr const char* pedalKnobProperty = "pedalKnob";

    // Set this on a TextButton to draw it as one of the pedal's small black
    // buttons with an LED stripe (SAVE, BYPASS...). The stripe lights when
    // the button's toggle state is on.
    static constexpr const char* pedalButtonProperty = "pedalButton";
    // On a pedal key: the colour its lettering lights in (an ARGB int), instead of the orange.
    static constexpr const char* litColourProperty = "litColour";
    // A key that opens a menu: a small down arrow drawn instead of its text (the fonts have none).
    static constexpr const char* menuArrowProperty = "menuArrow";
    static constexpr const char* barFromCentreProperty = "barFromCentre";   // a LinearBar lit from its centre (pan)

    // Set this on a TextButton to draw it as the mockup's light outlined
    // buttons printed on the metal (VOLUME, WAH / FILTER, MORPH / FX). Its
    // outline and text turn red when its toggle state is on.
    static constexpr const char* outlinedButtonProperty = "outlinedButton";

    // Set this (to a font size) on a TextButton to draw just its text, no
    // box: the header's rig name and tempo, which sit in framed groups.
    static constexpr const char* plainTextProperty = "plainText";

    // Set this on a vertical slider to draw it as a graphic-EQ fader: a thin
    // groove lit from its centre (0 dB) to the cap, and a small black cap.
    static constexpr const char* eqFaderProperty = "eqFader";
    // With eqFader: lit from the bottom to the cap (a volume fader), not from the centre.
    static constexpr const char* faderFromBottomProperty = "faderFromBottom";
    static constexpr int eqFaderThumbRadius = 7;
    // (0.78.0, from PR7-C) The BOOSTER's channel fader: a dark slot and a brushed chrome cap
    // with a red line at its centre (PR7-C's output fader, a size smaller for the Inspector).
    static constexpr const char* channelFaderProperty = "channelFader";
    static constexpr int channelFaderThumbRadius = 22;   // half the cap's height
    static constexpr float channelFaderCapWidth = 30.0f;

    // Every font in the plugin is Inter, built in: semibold for bold text,
    // and the heavy display italic for bold italic (the PARAGON badge).
    juce::Typeface::Ptr getTypefaceForFont (const juce::Font&) override;

    // Which text is in Bebas Neue (capitals only, tall and narrow): none
    // (all Inter, as the other PR7s), the titles and buttons, or everything
    // the studio draws (not the LED screens or tooltips). The owner chose
    // everything (0.3.1); the others stay for comparing renders.
    enum class DisplayFont { inter, bebasTitles, bebasEverywhere };
    static void setDisplayFont (DisplayFont);
    static DisplayFont getDisplayFont();
    // The fonts to draw with: `textFont` for ordinary text, `titleFont` for
    // titles and buttons. Bebas is drawn larger (bebasScale) so its narrow
    // capitals look the size Inter's text does.
    static juce::FontOptions textFont (float height, int style = juce::Font::bold);
    static juce::FontOptions titleFont (float height);
    // (0.71.1) Inter, for what needs small letters (chord names "Cm7" / numerals "ii", the LED screens' figures).
    static juce::FontOptions lowercaseFont (float height, int style = juce::Font::bold);
    juce::Font getLabelFont (juce::Label&) override;
    juce::Rectangle<int> getTooltipBounds (const juce::String&, juce::Point<int>, juce::Rectangle<int>) override;
    void drawTooltip (juce::Graphics&, const juce::String&, int width, int height) override;
    juce::AttributedString tooltipText (const juce::String&);
    static constexpr float bebasScale = 1.3f;
    juce::Font getTextButtonFont (juce::TextButton&, int buttonHeight) override;
    juce::Font getPopupMenuFont() override;
    // (0.71.0, the owner asked) Menus in the studio's look: the question boxes' dark panel and red
    // edge, the item under the mouse lit in the cycle strip's gradient (JUCE's: a flat block).
    void drawPopupMenuBackground (juce::Graphics&, int width, int height) override;
    void drawPopupMenuItem (juce::Graphics&, const juce::Rectangle<int>& area, bool isSeparator, bool isActive, bool isHighlighted,
                            bool isTicked, bool hasSubMenu, const juce::String& text, const juce::String& shortcutKeyText,
                            const juce::Drawable* icon, const juce::Colour* textColour) override;
    juce::Font getComboBoxFont (juce::ComboBox&) override;

    void drawRotarySlider (juce::Graphics&, int x, int y, int width, int height,
                           float sliderPosProportional, float rotaryStartAngle,
                           float rotaryEndAngle, juce::Slider&) override;

    // Toggle buttons are drawn as the mockup's red/orange status LEDs.
    // EQ faders: travel inset by half the cap's height, so the cap's centre
    // reaches exactly the top and bottom of the scale.
    int getSliderThumbRadius (juce::Slider&) override;
    // Drop-down lists: a long choice ("Multi-Tap", "1/8 triplet") squeezes to
    // fit a narrow box rather than being cut off with "...".
    void positionComboBoxText (juce::ComboBox&, juce::Label&) override;

    // The two-thumb MIN / MAX slider: a thin track with round glowing thumbs.
    void drawLinearSlider (juce::Graphics&, int x, int y, int width, int height,
                           float sliderPos, float minSliderPos, float maxSliderPos,
                           juce::Slider::SliderStyle, juce::Slider&) override;

    void drawToggleButton (juce::Graphics&, juce::ToggleButton&, bool highlighted, bool down) override;

    // (0.71.0, the owner's) The cycle strip's red / pink / orange along a line: faders, pan, bars, lights.
    static juce::ColourGradient familyGradient (juce::Point<float> from, juce::Point<float> to);
    // (0.132.0, the owner chose it) The playhead: a 4 px black bar outlined in the family gradient (pink at
    // the top, orange at the foot) over `lineTop`..`bottom`, a soft halo of the gradient, and its marker
    // (a black triangle `markerSize` wide, its point at `lineTop` + 4) outlined in the gradient.
    // Recording: plain red, as before. Drawn within x - 4 .. x + 5 (the views repaint that strip).
    static void drawPlayhead (juce::Graphics&, float x, float lineTop, float bottom, float markerSize, bool recording);
    static constexpr float barOpacity = 0.8f;   // (bars: their text stays readable over it)

    void drawButtonBackground (juce::Graphics&, juce::Button&, const juce::Colour& background,
                               bool highlighted, bool down) override;

    void drawButtonText (juce::Graphics&, juce::TextButton&, bool highlighted, bool down) override;
    // Question and message boxes (0.9.10, the owner asked): pearl black, white text, the PR7-S mark for the icon.
    void drawAlertBox (juce::Graphics&, juce::AlertWindow&, const juce::Rectangle<int>& textArea, juce::TextLayout&) override;
    // (0.73.4) Every menu and submenu: drawn the chosen way from its first paint.
    void preparePopupMenuWindow (juce::Component& window) override { FamilyAlertWindow::useChosenDrawing (window); }
    juce::AlertWindow* createAlertWindow (const juce::String& title, const juce::String& message, const juce::String& button1,
                                          const juce::String& button2, const juce::String& button3, juce::MessageBoxIconType,
                                          int numButtons, juce::Component* associatedComponent) override;
    // Progress bars (the export's, scanning plug-ins): one of the studio's horizontal meters (0.11.1).
    void drawProgressBar (juce::Graphics&, juce::ProgressBar&, int width, int height, double progress, const juce::String& textToShow) override;
    juce::Font getAlertWindowTitleFont() override;
    juce::Font getAlertWindowMessageFont() override;
    juce::Font getAlertWindowFont() override;
    int getAlertWindowButtonHeight() override;
    // (0.273.0) The question boxes' mark, large and centred across the top as the progress box's; JUCE's
    // layout leaves `alertTopSpace` over the text for it (PatchJuce.cmake's `paragonAlertTopSpace`).
    static constexpr int alertMarkHeight = 44, alertMarkGap = 10, alertTopSpace = 50;
    static juce::Rectangle<float> alertMarkArea (juce::Rectangle<float> bounds);
    // Scroll bars: a dark track and an orange thumb (JUCE's own is blue: not the family's).
    // (0.52.2) Table headers in the family's look (JUCE's are light grey): the Hub's dark panel,
    // Bebas titles dimmed, the sorted column's arrow in the accent.
    void drawTableHeaderBackground (juce::Graphics&, juce::TableHeaderComponent&) override;
    void drawTableHeaderColumn (juce::Graphics&, juce::TableHeaderComponent&, const juce::String& columnName, int columnId,
                                int width, int height, bool isMouseOver, bool isMouseDown, int columnFlags) override;
    // (0.189.0, the owner: no flat orange) JUCE's own labels, buttons, outlines, arrows and menu
    // headings in the accent are drawn in the family gradient (see ParagonColours::setFill).
    void drawLabel (juce::Graphics&, juce::Label&) override;
    void drawTextEditorOutline (juce::Graphics&, int width, int height, juce::TextEditor&) override;
    void drawComboBox (juce::Graphics&, int width, int height, bool isButtonDown, int buttonX, int buttonY, int buttonW, int buttonH,
                       juce::ComboBox&) override;
    void drawPopupMenuSectionHeader (juce::Graphics&, const juce::Rectangle<int>& area, const juce::String& sectionName) override;
    void drawScrollbar (juce::Graphics&, juce::ScrollBar&, int x, int y, int width, int height, bool isScrollbarVertical,
                        int thumbStartPosition, int thumbSize, bool isMouseOver, bool isMouseDown) override;
    int getDefaultScrollbarWidth() override { return 12; }

private:
    juce::Typeface::Ptr regular, semiBold, blackItalic, bebas;

    static void drawPedalKnob (juce::Graphics&, juce::Rectangle<float> bounds, float angle);

public:
    // The mockup's piano-black keys (footswitches, slot blocks, small
    // buttons): a glossy black top set in chamfered edges, the top bevel
    // catching the light, the side bevels reflecting the red glow, and a
    // soft shadow on the metal. `bevel` is the chamfer's width. Black in
    // every finish (0.48.0: the neon finishes' gradient is in the rings round it).
    static void drawPianoKey (juce::Graphics&, juce::Rectangle<float> area, float radius, float bevel,
                              bool pressed, bool highlighted);
    // (0.191.0) juce::DropShadow (colour, blur, offset).drawForPath for a rounded rectangle, the blurred
    // shape kept and drawn again at its place (it was filled and blurred again on every redraw: a panel of
    // keys repainting with its parent). Kept by size, corner, blur, offset, the place's fraction of a pixel
    // and the context's image type, the 64 last used. The same pixels: the blur works in the component's own
    // units whatever the screen's scale, and a whole-pixel move moves the same image.
    static void drawRoundedShadow (juce::Graphics&, juce::Rectangle<float> shape, float corner, juce::Colour,
                                   int blur, juce::Point<int> offset);
    static int getShadowsMade() noexcept;   // (tests) shadow images made so far

    // The mockup's LED bars: when lit, a neon tube (white-hot core inside a
    // red-orange outline, with a soft glow); when off, a dimmer solid red.
    static void drawNeonBar (juce::Graphics&, juce::Rectangle<float> bar, bool lit);
    // A raised chrome bezel on the metal with a dark well inside it, the way a
    // real unit's footswitches and big keys are mounted. Returns the well,
    // for the key to be drawn in.
    static juce::Rectangle<float> drawChromeBezel (juce::Graphics&, juce::Rectangle<float> bezel, float radius);
    // Text stamped into the metal, with a fine edge underneath (a light
    // catch on pearl white, a shadow on pearl black: Finish::stampEdge).
    static void drawStampedText (juce::Graphics&, const juce::String& text, juce::Rectangle<float> area,
                                 juce::Justification, juce::Colour colour);
};

// JUCE finds fonts through the *default* look-and-feel, so while any plugin
// window is open ours is made the default. Shared by every open window, and
// the default is restored when the last one closes. (The default is per
// plugin binary, so other plugins in the DAW aren't affected.)
struct SharedParagonLookAndFeel
{
    SharedParagonLookAndFeel();
    ~SharedParagonLookAndFeel();

    ParagonLookAndFeel lookAndFeel;
};

// (0.189.0, the owner: "the flat orange needs to be replaced with the family gradient") The studio's
// accent is drawn as the family's pink -> red -> orange (PR7-S's FamilyColours, lit a little for
// the dark panels), across whatever it fills: a shape's own width (or height), or the letters of a
// word. `accent` and `accentDim` stay the names code asks for; every paint goes through these.
// Never `g.setColour (accent)` for drawing: use setFill / setTextFill.
namespace ParagonColours
{
    inline bool isAccent (juce::Colour c)    { return (c.getARGB() & 0xffffffu) == (accent.getARGB() & 0xffffffu); }
    inline bool isAccentDim (juce::Colour c) { return (c.getARGB() & 0xffffffu) == (accentDim.getARGB() & 0xffffffu); }
    inline constexpr float litBrightness = 1.2f, dimBrightness = 0.42f;
    // The gradient across `area` (left to right, or top to bottom) at `alpha`, each colour times `brightness`.
    juce::ColourGradient accentGradient (juce::Rectangle<float> area, bool vertical = false, float alpha = 1.0f, float brightness = litBrightness);
    // The accent (at its alpha) as the lit gradient across `area`; accentDim as the dark one; any
    // other colour as it is.
    void setFill (juce::Graphics&, juce::Colour, juce::Rectangle<float> area, bool vertical = false);
    inline void setFill (juce::Graphics& g, juce::Colour c, juce::Rectangle<int> area, bool vertical = false)
    {
        setFill (g, c, area.toFloat(), vertical);
    }
    // Where `text` in `font` lands inside `box` with `justification` (one line; clipped to the box).
    float measuredWidth (const juce::Font&, const juce::String& text);   // (0.229.0) the line's ink width, kept
    juce::Rectangle<float> textSpan (const juce::Font&, const juce::String& text, juce::Rectangle<float> box, juce::Justification);
    // setFill across the letters of `text`, drawn next in the Graphics' current font in `box`.
    void setTextFill (juce::Graphics&, juce::Colour, const juce::String& text, juce::Rectangle<float> box, juce::Justification);
    inline void setTextFill (juce::Graphics& g, juce::Colour c, const juce::String& text, juce::Rectangle<int> box, juce::Justification j)
    {
        setTextFill (g, c, text, box.toFloat(), j);
    }
}
