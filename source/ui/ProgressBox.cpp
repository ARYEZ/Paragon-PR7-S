#if defined (_WIN32)
 #ifndef NOMINMAX
  #define NOMINMAX
 #endif
 #ifndef WIN32_LEAN_AND_MEAN
  #define WIN32_LEAN_AND_MEAN
 #endif
 #include <windows.h>
#endif

#include "ProgressBox.h"

#include "engine/SessionLog.h"
#include "ui/LevelMeter.h"
#include "ui/Logo.h"
#include "ui/ParagonLookAndFeel.h"

namespace
{
    // Windows calls a window "Not Responding" (and greys it) when its thread
    // hasn't looked at its messages for 5 seconds. Looking without taking any
    // (PM_NOREMOVE) is enough, and runs nothing else meanwhile.
    void stayResponsive()
    {
       #if defined (_WIN32)
        MSG message;
        PeekMessageW (&message, nullptr, 0, 0, PM_NOREMOVE);
       #endif
    }
}

ProgressBox::ProgressBox()
{
    setSize (520, 176);   // (0.272.0: wider, the mark large across the top, no line under the bar)
    setOpaque (false);
    cancelKey.setWantsKeyboardFocus (false);
    cancelKey.onClick = [this]
    {
        cancelKey.setEnabled (false);
        cancelKey.setButtonText ("CANCELLING");
        if (onCancel)
            onCancel();
    };
    addChildComponent (cancelKey);
}

void ProgressBox::setOnCancel (std::function<void()> cancel)
{
    onCancel = std::move (cancel);
    cancelKey.setVisible (onCancel != nullptr);
    resized();
    cancelKey.setEnabled (true);
    cancelKey.setButtonText ("CANCEL");
}

ProgressBox::Areas ProgressBox::areas() const
{
    Areas a;
    auto area = getLocalBounds().toFloat().reduced (1.0f).reduced (22.0f, 18.0f);
    // The bar's row at the foot: the bar, its percentage, then CANCEL (a render) at the right.
    auto barRow = area.removeFromBottom (28.0f);
    if (cancelKey.isVisible())
    {
        a.cancel = barRow.removeFromRight (110.0f).withSizeKeepingCentre (110.0f, 26.0f).toNearestInt();
        barRow.removeFromRight (12.0f);
    }
    a.percent = barRow.removeFromRight (56.0f);
    barRow.removeFromRight (8.0f);
    a.bar = barRow.withSizeKeepingCentre (barRow.getWidth(), 24.0f);
    area.removeFromBottom (12.0f);
    // (0.272.0, the owner chose it) The PR7-S mark large across the top, what's being done under it.
    a.mark = area.removeFromTop (44.0f);
    area.removeFromTop (8.0f);
    a.text = area;
    return a;
}

void ProgressBox::resized()
{
    cancelKey.setBounds (areas().cancel);
}

bool ProgressBox::keyPressed (const juce::KeyPress& key)
{
    if (key == juce::KeyPress::escapeKey && cancelKey.isVisible() && cancelKey.isEnabled())
        cancelKey.onClick();
    return true;
}

void ProgressBox::set (double newProgress, const juce::String& newWhat, juce::Component* over)
{
    progress = juce::jlimit (0.0, 1.0, newProgress);
    what = newWhat;
    pr7s::SessionLog::beat();   // (busy, not frozen)
    setWantsKeyboardFocus (true);   // (modal while a render runs: the keys come here, and go nowhere)
    if (! isOnDesktop())
    {
        addToDesktop (juce::ComponentPeer::windowIsTemporary | juce::ComponentPeer::windowHasDropShadow);
        setAlwaysOnTop (true);
        if (auto* top = over != nullptr ? over->getTopLevelComponent() : nullptr)
            setCentrePosition (top->getScreenBounds().getCentre());
        else
            centreWithSize (getWidth(), getHeight());
        setVisible (true);
    }
    // (0.334.0, the owner: the bar never moved while a song closed or opened) The box is drawn while the studio's
    // thread is busy (no messages, no frames), with performAnyPendingRepaintsNow. JUCE's graphics-card drawing on
    // Windows does nothing there (it waits for the next frame, which never comes while the thread is busy), so the
    // box showed its first state until the job ended. It always draws with the processor, which paints at once.
    getProperties().set (FamilyAlertWindow::keepsSoftwareDrawingProperty, true);
    if (auto* peer = getPeer())
        FamilyAlertWindow::useDrawing (*peer, true);
    // Drawn now, at most 30 times a second.
    const auto now = juce::Time::getMillisecondCounter();
    if (now - lastDrawn < 33 && progress < 1.0)
        return;
    lastDrawn = now;
    repaint();
    // (Only in the app: the tests' virtual screen can't be drawn to this way.)
    if (juce::JUCEApplicationBase::getInstance() != nullptr)
        if (auto* peer = getPeer())
            peer->performAnyPendingRepaintsNow();
    stayResponsive();
}

void ProgressBox::paintBar (juce::Graphics& g, juce::Rectangle<float> area, double value)
{
    LevelMeter::paintSegments (g, area, (float) juce::jlimit (0.0, 1.0, value), -1.0f, false, 4.0f);
}

void ProgressBox::paint (juce::Graphics& g)
{
    // The question boxes' look (0.9.10): black pearl, a red glow along the edge.
    const auto bounds = getLocalBounds().toFloat().reduced (1.0f);
    g.setColour (juce::Colour (0xff0c0a0d));
    g.fillRoundedRectangle (bounds, 8.0f);
    g.setColour (ParagonColours::glow.withAlpha (0.35f));
    g.drawRoundedRectangle (bounds.reduced (1.5f), 7.0f, 3.0f);
    g.setColour (ParagonColours::glow);
    g.drawRoundedRectangle (bounds, 8.0f, 1.2f);

    const auto a = areas();
    const Logo::Style mark { juce::Colours::white, ParagonColours::glow, {}, {}, 1.0f, true };
    Logo::drawMark (g, a.mark, juce::Justification::centred, mark);
    g.setColour (ParagonColours::text);
    g.setFont (ParagonLookAndFeel::titleFont (20.0f));
    // What's being done, on two lines when it's long (it was cut off on one).
    g.drawFittedText (what.toUpperCase(), a.text.toNearestInt(), juce::Justification::centred, 2, 0.9f);

    paintBar (g, a.bar, progress);
    g.setColour (ParagonColours::text);
    g.setFont (ParagonLookAndFeel::titleFont (20.0f));
    g.drawText (juce::String (juce::roundToInt (progress * 100.0)) + "%", a.percent, juce::Justification::centredRight, false);
}
