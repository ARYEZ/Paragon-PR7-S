#include "LevelMeter.h"

#include <juce_audio_basics/juce_audio_basics.h>

#include "ParagonLookAndFeel.h"

namespace
{
    constexpr int refreshHz = 30;
    constexpr float fallDbPerSecond = 24.0f;   // how fast the meter drops after a peak
    constexpr int holdFrames = refreshHz * 3 / 2;   // a peak stays lit for 1.5 s
}

LevelMeter::LevelMeter (LevelMeterSource& sourceToUse) : source (sourceToUse)
{
    startTimerHz (refreshHz);
}

float LevelMeter::proportionForDb (float db) noexcept
{
    return juce::jlimit (0.0f, 1.0f, (db - minDb) / (maxDb - minDb));
}

bool LevelMeter::Ballistics::push (float peakGain)
{
    const auto peakDb = juce::Decibels::gainToDecibels (peakGain, minDb);
    const auto newDb = juce::jmax (peakDb, db - fallDbPerSecond / (float) refreshHz, minDb);
    auto newHeld = heldDb;
    if (peakDb >= heldDb)
    {
        newHeld = peakDb;
        heldFor = holdFrames;
    }
    else if (heldFor > 0)
    {
        --heldFor;
    }
    else
    {
        newHeld = newDb;   // the hold's over: it falls with the meter
    }
    const auto changed = ! juce::approximatelyEqual (newDb, db) || ! juce::approximatelyEqual (newHeld, heldDb);
    db = newDb;
    heldDb = newHeld;
    return changed;
}

int LevelMeter::Ballistics::shown (float length, float pitch) const
{
    // The same arithmetic as paintSegments.
    const auto lit = proportionForDb (db);
    const auto held = heldDb > minDb ? proportionForDb (heldDb) : -1.0f;
    const auto count = juce::jmax (1, (int) (length / pitch));
    const auto heldSegment = held > 0.0f ? juce::jlimit (0, count - 1, (int) (held * (float) count)) : -1;
    auto litCount = 0;
    for (int i = 0; i < count; ++i)
        if (((float) i + 0.5f) / (float) count <= lit)
            ++litCount;
    return litCount * 4096 + heldSegment + 1;
}

void LevelMeter::timerCallback()
{
    if (reading.push (source.takePeak()))
        repaint();
}

namespace
{
    struct MeterPicture
    {
        float width, height, fracX, fracY, pitch, scale;
        bool vertical;
        juce::Rectangle<int> box;   // relative to the area's whole-pixel corner
        juce::Image off, on;
        juce::uint64 used;
    };
    std::vector<MeterPicture> meterPictures;   // (message thread only)
    juce::uint64 meterTick = 0;
    int meterPicturesMade = 0;
}

int LevelMeter::getPicturesMade() noexcept { return meterPicturesMade; }

void LevelMeter::paintSegments (juce::Graphics& g, juce::Rectangle<float> area, float lit, float held, bool vertical, float pitch)
{
    const auto scale = g.getInternalContext().getPhysicalPixelScaleFactor();
    if (area.isEmpty() || scale <= 0.0f)
        return;
    const auto originX = std::floor (area.getX()), originY = std::floor (area.getY());
    const auto fracX = area.getX() - originX, fracY = area.getY() - originY;
    // The pictures reach a pixel past the meter across it (the lit segments' glow).
    const auto box = juce::Rectangle<float> (fracX, fracY, area.getWidth(), area.getHeight()).expanded (1.0f).getSmallestIntegerContainer();
    auto found = std::find_if (meterPictures.begin(), meterPictures.end(), [&] (const MeterPicture& p)
    {
        return p.width == area.getWidth() && p.height == area.getHeight() && p.fracX == fracX && p.fracY == fracY && p.pitch == pitch
            && p.scale == scale && p.vertical == vertical;
    });
    if (found == meterPictures.end())
    {
        if (meterPictures.size() >= 48)
            meterPictures.erase (std::min_element (meterPictures.begin(), meterPictures.end(),
                                                   [] (const MeterPicture& a, const MeterPicture& b) { return a.used < b.used; }));
        const auto w = juce::jmax (1, juce::roundToInt ((float) box.getWidth() * scale)), h = juce::jmax (1, juce::roundToInt ((float) box.getHeight() * scale));
        const auto make = [&] (float litTo)
        {
            juce::Image image (juce::Image::ARGB, w, h, true, juce::SoftwareImageType());
            juce::Graphics into (image);
            into.addTransform (juce::AffineTransform::translation ((float) -box.getX(), (float) -box.getY()).scaled (scale));
            paintSegmentsDirect (into, { fracX, fracY, area.getWidth(), area.getHeight() }, litTo, -1.0f, vertical, pitch);
            return image;
        };
        meterPictures.push_back ({ area.getWidth(), area.getHeight(), fracX, fracY, pitch, scale, vertical, box, make (-1.0f), make (2.0f), 0 });
        ++meterPicturesMade;
        found = std::prev (meterPictures.end());
    }
    found->used = ++meterTick;
    const auto at = juce::AffineTransform::scale (1.0f / scale).translated (originX + (float) box.getX(), originY + (float) box.getY());
    g.drawImageTransformed (found->off, at);
    // The lit segments (from the bottom, or the left) and the held one: the lit picture over them, clipped on
    // whole screen pixels (a segment's glow reaches exactly to the next one's edge, which starts with a gap).
    const auto length = vertical ? area.getHeight() : area.getWidth();
    const auto count = juce::jmax (1, (int) (length / pitch));
    const auto step = length / (float) count;
    const auto heldSegment = held > 0.0f ? juce::jlimit (0, count - 1, (int) (held * (float) count)) : -1;
    auto litCount = 0;
    while (litCount < count && ((float) litCount + 0.5f) / (float) count <= lit)
        ++litCount;
    const auto drawLit = [&] (int from, int to)   // segments [from, to)
    {
        if (to <= from)
            return;
        juce::Rectangle<float> band;
        const auto across = juce::Rectangle<float> (originX + (float) box.getX(), originY + (float) box.getY(), (float) box.getWidth(), (float) box.getHeight());
        if (vertical)
            band = across.withTop (area.getBottom() - (float) to * step).withBottom (area.getBottom() - (float) from * step);
        else
            band = across.withLeft (area.getX() + (float) from * step).withRight (area.getX() + (float) to * step);
        const auto device = juce::Rectangle<int>::leftTopRightBottom (juce::roundToInt (band.getX() * scale), juce::roundToInt (band.getY() * scale),
                                                                     juce::roundToInt (band.getRight() * scale), juce::roundToInt (band.getBottom() * scale));
        if (device.isEmpty())
            return;
        juce::Graphics::ScopedSaveState state (g);
        g.addTransform (juce::AffineTransform::scale (1.0f / scale));
        g.reduceClipRegion (device);
        g.drawImageTransformed (found->on, juce::AffineTransform::translation ((originX + (float) box.getX()) * scale, (originY + (float) box.getY()) * scale));
    };
    drawLit (0, litCount);
    if (heldSegment >= litCount)
        drawLit (heldSegment, heldSegment + 1);
}

void LevelMeter::paintSegmentsDirect (juce::Graphics& g, juce::Rectangle<float> area, float lit, float held, bool vertical, float pitch)
{
    g.setColour (juce::Colour (0xff050405));   // the glass
    g.fillRect (area);
    const auto length = vertical ? area.getHeight() : area.getWidth();
    const auto count = juce::jmax (1, (int) (length / pitch));
    const auto step = length / (float) count;
    const auto heldSegment = held > 0.0f ? juce::jlimit (0, count - 1, (int) (held * (float) count)) : -1;
    for (int i = 0; i < count; ++i)
    {
        const auto proportion = ((float) i + 0.5f) / (float) count;
        const auto colour = ParagonColours::meterColour (proportion);
        const auto on = proportion <= lit || i == heldSegment;
        const auto segment = vertical ? juce::Rectangle<float> (area.getX(), area.getBottom() - (float) (i + 1) * step + 0.6f, area.getWidth(), step - 1.2f)
                                      : juce::Rectangle<float> (area.getX() + (float) i * step + 0.6f, area.getY(), step - 1.2f, area.getHeight());
        if (on)
        {
            g.setColour (colour.withAlpha (0.25f));
            g.fillRect (vertical ? segment.expanded (1.0f, 0.6f) : segment.expanded (0.6f, 1.0f));
        }
        g.setColour (on ? colour : colour.withAlpha (0.1f));
        g.fillRect (segment);
    }
}

void LevelMeter::paint (juce::Graphics& g)
{
    const auto held = reading.heldDb > minDb ? proportionForDb (reading.heldDb) : -1.0f;
    paintSegments (g, getLocalBounds().toFloat().reduced (0.0f, 2.0f), proportionForDb (reading.db), held);
}
