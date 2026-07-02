#include "MeterComponent.h"

MeterComponent::MeterComponent(GravitasLookAndFeel& l, juce::String c)
    : lnf(l), caption(std::move(c)) {}

bool MeterComponent::PeakHold::update(float levelDb, double nowMs, double dtMs)
{
    const float before = db;
    if (levelDb >= db)
    {
        db          = levelDb;
        holdUntilMs = nowMs + holdMs;
    }
    else if (nowMs > holdUntilMs)
    {
        db = juce::jmax(-100.0f, db - fallDbPerS * (float) (dtMs * 0.001));
    }
    return std::abs(db - before) > 0.05f;
}

void MeterComponent::setLevels(float dbL, float dbR)
{
    const double nowMs = juce::Time::getMillisecondCounterHiRes();
    const double dtMs  = (lastUpdateMs > 0.0) ? nowMs - lastUpdateMs : 0.0;
    lastUpdateMs = nowMs;

    bool changed = peakL.update(dbL, nowMs, dtMs);
    changed      = peakR.update(dbR, nowMs, dtMs) || changed;

    if (! changed
        && juce::approximatelyEqual(dbL, levelL)
        && juce::approximatelyEqual(dbR, levelR))
        return;
    levelL = dbL;
    levelR = dbR;
    repaint();
}

void MeterComponent::drawColumn(juce::Graphics& g, juce::Rectangle<float> col,
                                float dbLevel, float peakDb) const
{
    const float segGap = juce::jmax(1.0f, col.getHeight() / (float) segments * 0.18f);
    const float segH   = (col.getHeight() - segGap * (segments - 1)) / (float) segments;

    for (int i = 0; i < segments; ++i)
    {
        // Segment i spans this dB window (i=0 at top = dbTop).
        const float frac = (float) i / (float) (segments - 1);
        const float segDb = dbTop + frac * (dbBot - dbTop);
        auto seg = juce::Rectangle<float>(col.getX(), col.getY() + (segH + segGap) * (float) i,
                                          col.getWidth(), segH);

        const bool lit = dbLevel >= segDb;
        juce::Colour c;
        if (! lit)
            c = GravitasColours::meterIdle().withAlpha(0.5f);
        else if (segDb > -3.0f)
            c = GravitasColours::amberBright();          // hot top
        else if (segDb > -18.0f)
            c = GravitasColours::amber();                // active band
        else
            c = GravitasColours::gridZero().brighter(0.2f); // lower active = blue-grey

        g.setColour(c);
        g.fillRect(seg);
    }

    // Falling peak-hold tick.
    if (peakDb > dbBot)
    {
        const float frac = juce::jlimit(0.0f, 1.0f, (peakDb - dbTop) / (dbBot - dbTop));
        const float y    = col.getY() + frac * col.getHeight();
        const float h    = juce::jmax(1.5f, segH * 0.45f);
        g.setColour(peakDb > -3.0f ? GravitasColours::amberBright()
                                   : GravitasColours::textBright().withAlpha(0.85f));
        g.fillRect(juce::Rectangle<float>(col.getX(), y - h * 0.5f, col.getWidth(), h));
    }
}

void MeterComponent::paint(juce::Graphics& g)
{
    const float s = (float) getWidth() / 110.0f;
    auto r = getLocalBounds().toFloat();

    // Panel.
    GravitasLookAndFeel::fillVerticalGradient(g, r,
        GravitasColours::panelBg(), GravitasColours::faceBottom());
    g.setColour(GravitasColours::border().withAlpha(0.8f));
    g.drawRoundedRectangle(r.reduced(1.0f), 4.0f * s, 1.0f);

    auto inner = r.reduced(8.0f * s, 8.0f * s);

    // Caption (top).
    auto cap = inner.removeFromTop(16.0f * s);
    GravitasLookAndFeel::drawTrackedText(g, caption, cap, GravitasColours::textLabel(),
        11.0f * s, 1.6f * s, juce::Justification::centred);

    // L / R footers.
    auto foot = inner.removeFromBottom(14.0f * s);

    // Scale gutter on the left.
    auto scale = inner.removeFromLeft(26.0f * s);

    auto cols = inner.reduced(2.0f * s, 2.0f * s);
    const float colGap = 6.0f * s;
    const float colW = (cols.getWidth() - colGap) * 0.5f;
    auto colL = cols.removeFromLeft(colW);
    cols.removeFromLeft(colGap);
    auto colR = cols.removeFromLeft(colW);

    // dB scale labels aligned to the meter column height.
    auto dbToY = [&cols](float db)
    {
        const float frac = (db - dbTop) / (dbBot - dbTop);
        return cols.getY() + frac * cols.getHeight();
    };
    for (int db = 12; db >= -60; db -= 6)
    {
        const float y = dbToY((float) db);
        const bool major = (db % 12 == 0) || db == 0;
        juce::String lbl = (db > 0 ? "+" : "") + juce::String(db);
        GravitasLookAndFeel::drawTrackedText(g, major ? lbl : juce::String(),
            juce::Rectangle<float>(scale.getX(), y - 7.0f * s, scale.getWidth(), 14.0f * s),
            GravitasColours::textDim(), 8.5f * s, 0.0f, juce::Justification::centredRight);
    }

    drawColumn(g, colL, levelL, peakL.db);
    drawColumn(g, colR, levelR, peakR.db);

    // L / R labels.
    GravitasLookAndFeel::drawTrackedText(g, "L",
        juce::Rectangle<float>(colL.getX(), foot.getY(), colL.getWidth(), foot.getHeight()),
        GravitasColours::textDim(), 10.0f * s, 0.0f, juce::Justification::centred);
    GravitasLookAndFeel::drawTrackedText(g, "R",
        juce::Rectangle<float>(colR.getX(), foot.getY(), colR.getWidth(), foot.getHeight()),
        GravitasColours::textDim(), 10.0f * s, 0.0f, juce::Justification::centred);
}
