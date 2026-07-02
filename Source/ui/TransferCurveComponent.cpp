#include "TransferCurveComponent.h"
#include "../PluginParameters.h"

using namespace Gravitas;

namespace
{
    // Design reference width; gutters / fonts scale from this.
    constexpr float refW = 1000.0f;
    constexpr float handleR = 7.0f; // px hit radius at refW scale (scaled below)

    juce::String formatDb(float db, int decimals = 0)
    {
        const float r = (decimals == 0) ? std::round(db) : db;
        juce::String s = (decimals == 0) ? juce::String((int) r)
                                         : juce::String(r, decimals);
        if (r > 0.5f) s = "+" + s;
        return s;
    }
}

TransferCurveComponent::TransferCurveComponent(GravitasLookAndFeel& l,
                                               juce::AudioProcessorValueTreeState& s)
    : lnf(l), apvts(s)
{
    // Accept mouse events so the threshold handle can be dragged. Children
    // (none) should not steal clicks.
    setInterceptsMouseClicks(true, false);
}

void TransferCurveComponent::setSelectedBand(int bandIndex)
{
    if (bandIndex == selectedBand)
        return;
    selectedBand = bandIndex;
    repaint();
}

void TransferCurveComponent::setBandTable(const BandTable& t)
{
    table = t;
    repaint();
}

// ----------------------------------------------------------------------------
//  Coordinate helpers
// ----------------------------------------------------------------------------
juce::Rectangle<float> TransferCurveComponent::plotArea() const
{
    const float s = (float) getWidth() / refW;
    auto r = getLocalBounds().toFloat();
    return r.withTrimmedLeft(54.0f * s)
            .withTrimmedRight(16.0f * s)
            .withTrimmedTop(14.0f * s)
            .withTrimmedBottom(30.0f * s);
}

float TransferCurveComponent::dbToX(float db, juce::Rectangle<float> plot) const
{
    return plot.getX() + (db - dbMin) / (dbMax - dbMin) * plot.getWidth();
}

float TransferCurveComponent::dbToY(float db, juce::Rectangle<float> plot) const
{
    return plot.getBottom() - (db - dbMin) / (dbMax - dbMin) * plot.getHeight();
}

float TransferCurveComponent::xToDb(float x, juce::Rectangle<float> plot) const
{
    return dbMin + (x - plot.getX()) / plot.getWidth() * (dbMax - dbMin);
}

float TransferCurveComponent::yToDb(float y, juce::Rectangle<float> plot) const
{
    return dbMin + (plot.getBottom() - y) / plot.getHeight() * (dbMax - dbMin);
}

juce::Point<float> TransferCurveComponent::thresholdHandle(juce::Rectangle<float> plot, int index) const
{
    const auto& b = table[(size_t) index];
    return { dbToX(b.thresholdDb, plot), dbToY(wetDb(b.thresholdDb, b), plot) };
}

bool TransferCurveComponent::overHandle(juce::Point<float> p) const
{
    if (selectedBand < 0 || selectedBand >= numBands)
        return false;
    const float s = (float) getWidth() / refW;
    const auto h = thresholdHandle(plotArea(), selectedBand);
    return h.getDistanceFrom(p) <= handleR * 2.2f * s;
}

juce::Path TransferCurveComponent::curvePath(juce::Rectangle<float> plot,
                                             const std::function<float(float)>& fn) const
{
    juce::Path p;
    constexpr int steps = 200;
    for (int i = 0; i <= steps; ++i)
    {
        const float in = dbMin + (dbMax - dbMin) * (float) i / (float) steps;
        const float out = fn(in);
        const juce::Point<float> pt { dbToX(in, plot), dbToY(out, plot) };
        if (i == 0) p.startNewSubPath(pt);
        else        p.lineTo(pt);
    }
    return p;
}

// ----------------------------------------------------------------------------
//  Drawing
// ----------------------------------------------------------------------------
void TransferCurveComponent::drawGrid(juce::Graphics& g, juce::Rectangle<float> plot) const
{
    const float s = (float) getWidth() / refW;

    GravitasLookAndFeel::fillVerticalGradient(g, plot, GravitasColours::plotTop(),
                                              GravitasColours::plotBottom());

    juce::Graphics::ScopedSaveState clip(g);
    g.reduceClipRegion(plot.toNearestInt());

    for (int db = -60; db <= 12; db += 6)
    {
        const bool major = (db % 12 == 0);
        const bool zero  = (db == 0);

        g.setColour(zero ? GravitasColours::gridZero()
                         : (major ? GravitasColours::gridMajor()
                                  : GravitasColours::gridMinor()));
        const float lw = (zero ? 1.4f : (major ? 1.0f : 0.75f)) * s;

        const float x = dbToX((float) db, plot);
        g.fillRect(juce::Rectangle<float>(x - lw * 0.5f, plot.getY(), lw, plot.getHeight()));

        const float y = dbToY((float) db, plot);
        g.fillRect(juce::Rectangle<float>(plot.getX(), y - lw * 0.5f, plot.getWidth(), lw));
    }

    g.setColour(GravitasColours::border());
    g.drawRect(plot, 1.2f * s);
}

void TransferCurveComponent::drawAxisLabels(juce::Graphics& g, juce::Rectangle<float> plot) const
{
    const float s = (float) getWidth() / refW;
    const float tick = 11.0f * s;

    for (int db = -60; db <= 12; db += 12)
    {
        const float y = dbToY((float) db, plot);
        GravitasLookAndFeel::drawTrackedText(g, formatDb((float) db),
            juce::Rectangle<float>(plot.getX() - 50.0f * s, y - tick, 44.0f * s, tick * 2.0f),
            GravitasColours::textDim(), tick, 0.0f, juce::Justification::centredRight);

        const float x = dbToX((float) db, plot);
        GravitasLookAndFeel::drawTrackedText(g, formatDb((float) db),
            juce::Rectangle<float>(x - 24.0f * s, plot.getBottom() + 4.0f * s, 48.0f * s, tick * 1.6f),
            GravitasColours::textDim(), tick, 0.0f, juce::Justification::centred);
    }

    GravitasLookAndFeel::drawTrackedText(g, "OUTPUT LEVEL (dB)",
        juce::Rectangle<float>(plot.getX() + 8.0f * s, plot.getY() + 6.0f * s, 220.0f * s, 16.0f * s),
        GravitasColours::textFaint(), 10.5f * s, 2.0f * s, juce::Justification::centredLeft);

    GravitasLookAndFeel::drawTrackedText(g, "INPUT LEVEL (dB)",
        juce::Rectangle<float>(plot.getX(), plot.getBottom() + 14.0f * s, plot.getWidth(), 16.0f * s),
        GravitasColours::textFaint(), 10.5f * s, 2.0f * s, juce::Justification::centred);
}

void TransferCurveComponent::drawDryReference(juce::Graphics& g, juce::Rectangle<float> plot) const
{
    const float s = (float) getWidth() / refW;
    juce::Graphics::ScopedSaveState clip(g);
    g.reduceClipRegion(plot.toNearestInt());

    juce::Path dry;
    dry.startNewSubPath(dbToX(dbMin, plot), dbToY(dbMin, plot));
    dry.lineTo(dbToX(dbMax, plot), dbToY(dbMax, plot));

    g.setColour(GravitasColours::dryLine().withAlpha(0.75f));
    GravitasLookAndFeel::strokeDashed(g, dry, 1.4f * s, 7.0f * s, 5.0f * s);
}

void TransferCurveComponent::drawBand(juce::Graphics& g, juce::Rectangle<float> plot,
                                      int index, bool selected, bool masterView) const
{
    const float s = (float) getWidth() / refW;
    const auto& b = table[(size_t) index];
    const auto colour = bandColour(index);

    // Live gain reduction makes the gravity field "breathe": the shaded
    // region between dry and wet brightens as the band pulls energy in.
    const float grBoost     = juce::jlimit(0.0f, 1.0f, std::abs(b.grDb) / 12.0f);
    const float fillAlpha   = (selected ? 0.26f : (masterView ? 0.085f : 0.06f))
                              + grBoost * (selected ? 0.22f : (masterView ? 0.12f : 0.05f));
    const float wetAlpha    = selected ? 1.00f : (masterView ? 0.80f  : 0.40f);
    const float blendAlpha  = selected ? 0.85f : (masterView ? 0.55f  : 0.28f);
    const float wetWidth    = (selected ? 2.4f : (masterView ? 1.8f : 1.4f)) * s;

    juce::Graphics::ScopedSaveState clip(g);
    g.reduceClipRegion(plot.toNearestInt());

    // --- Gain-reduction "gravity field": fill between dry (y=x) and wet. ---
    {
        juce::Path region;
        constexpr int steps = 200;
        region.startNewSubPath(dbToX(dbMin, plot), dbToY(dbMin, plot));
        for (int i = 0; i <= steps; ++i)
        {
            const float in = dbMin + (dbMax - dbMin) * (float) i / (float) steps;
            region.lineTo(dbToX(in, plot), dbToY(in, plot));
        }
        for (int i = steps; i >= 0; --i)
        {
            const float in = dbMin + (dbMax - dbMin) * (float) i / (float) steps;
            region.lineTo(dbToX(in, plot), dbToY(wetDb(in, b), plot));
        }
        region.closeSubPath();

        g.setColour(colour.withAlpha(fillAlpha));
        g.fillPath(region);
    }

    // --- Threshold marker (vertical dotted line up to the wet curve). ---
    {
        const float tx = dbToX(b.thresholdDb, plot);
        const float ty = dbToY(wetDb(b.thresholdDb, b), plot);
        juce::Path thr;
        thr.startNewSubPath(tx, plot.getBottom());
        thr.lineTo(tx, ty);
        g.setColour(colour.withAlpha(selected ? 0.55f : 0.22f));
        GravitasLookAndFeel::strokeDashed(g, thr, 1.1f * s, 2.5f * s, 3.0f * s);

        if (! selected)
        {
            g.setColour(colour.withAlpha(0.4f));
            g.fillEllipse(tx - 2.6f * s, ty - 2.6f * s, 5.2f * s, 5.2f * s);
        }
    }

    // --- Parallel blend (mix) curve: dotted. ---
    {
        auto blend = curvePath(plot, [&b](float in) { return parallelBlendDb(in, b); });
        g.setColour(colour.brighter(0.3f).withAlpha(blendAlpha));
        GravitasLookAndFeel::strokeDashed(g, blend, (selected ? 1.6f : 1.0f) * s, 2.0f * s, 3.0f * s);
    }

    // --- Wet (compressed) curve: solid, the dominant line. ---
    {
        auto wet = curvePath(plot, [&b](float in) { return wetDb(in, b); });
        if (selected)
        {
            g.setColour(colour.withAlpha(0.25f));
            g.strokePath(wet, juce::PathStrokeType(wetWidth + 4.0f * s,
                         juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        }
        g.setColour(colour.withAlpha(wetAlpha));
        g.strokePath(wet, juce::PathStrokeType(wetWidth, juce::PathStrokeType::curved,
                                               juce::PathStrokeType::rounded));
    }
}

void TransferCurveComponent::drawLegend(juce::Graphics& g, juce::Rectangle<float> plot) const
{
    const float s = (float) getWidth() / refW;
    const float fh = 10.5f * s;
    const float rowH = 17.0f * s;
    const float swW = 26.0f * s;
    const float pad = 12.0f * s;

    auto box = juce::Rectangle<float>(plot.getX() + pad, plot.getY() + 28.0f * s,
                                      188.0f * s, rowH * 4.0f + 12.0f * s);

    g.setColour(GravitasColours::panelBg().withAlpha(0.78f));
    g.fillRoundedRectangle(box, 4.0f * s);
    g.setColour(GravitasColours::border().withAlpha(0.7f));
    g.drawRoundedRectangle(box, 4.0f * s, 1.0f * s);

    const auto accent = bandColour(selectedBand >= numBands ? -1 : selectedBand);
    auto row = box.reduced(10.0f * s, 8.0f * s);

    struct Entry { juce::String label; int style; juce::Colour col; };
    const Entry entries[] = {
        { "Dry / Reference",       0, GravitasColours::dryLine() },
        { "Compressed (Wet)",      1, accent },
        { "Parallel Blend (Mix)",  2, accent.brighter(0.3f) },
        { "Gain Reduction",        3, accent }
    };

    for (const auto& e : entries)
    {
        auto r = row.removeFromTop(rowH);
        auto sw = r.removeFromLeft(swW).withSizeKeepingCentre(swW, 8.0f * s);
        const float cy = sw.getCentreY();

        if (e.style == 3)
        {
            g.setColour(e.col.withAlpha(0.30f));
            g.fillRect(sw);
            g.setColour(e.col.withAlpha(0.8f));
            g.drawRect(sw, 0.8f * s);
        }
        else
        {
            juce::Path line;
            line.startNewSubPath(sw.getX(), cy);
            line.lineTo(sw.getRight(), cy);
            g.setColour(e.col);
            if (e.style == 0)      GravitasLookAndFeel::strokeDashed(g, line, 1.6f * s, 6.0f * s, 4.0f * s);
            else if (e.style == 2) GravitasLookAndFeel::strokeDashed(g, line, 1.6f * s, 2.0f * s, 3.0f * s);
            else                   g.strokePath(line, juce::PathStrokeType(2.0f * s));
        }

        GravitasLookAndFeel::drawTrackedText(g, e.label,
            r.withTrimmedLeft(6.0f * s), GravitasColours::textLabel(),
            fh, 0.3f * s, juce::Justification::centredLeft);
    }
}

void TransferCurveComponent::paint(juce::Graphics& g)
{
    const float s = (float) getWidth() / refW;
    const auto plot = plotArea();
    const bool master = (selectedBand >= numBands);

    drawGrid(g, plot);
    drawDryReference(g, plot);

    for (int i = 0; i < numBands; ++i)
        if (master || i != selectedBand)
            drawBand(g, plot, i, false, master);

    if (! master && selectedBand >= 0 && selectedBand < numBands)
        drawBand(g, plot, selectedBand, true, false);

    // Draggable threshold handle + readout for the focused band.
    if (! master && selectedBand >= 0 && selectedBand < numBands)
    {
        juce::Graphics::ScopedSaveState clip(g);
        g.reduceClipRegion(plot.toNearestInt());

        const auto& b = table[(size_t) selectedBand];
        const auto colour = bandColour(selectedBand);
        const auto node = thresholdHandle(plot, selectedBand);
        const float glow = (dragging || hovering) ? 12.0f : 9.0f;

        g.setColour(colour.withAlpha((dragging || hovering) ? 0.35f : 0.22f));
        g.fillEllipse(node.x - glow * s, node.y - glow * s, glow * 2.0f * s, glow * 2.0f * s);
        g.setColour(GravitasColours::textBright());
        g.fillEllipse(node.x - 4.5f * s, node.y - 4.5f * s, 9.0f * s, 9.0f * s);
        g.setColour(colour);
        g.drawEllipse(node.x - 5.5f * s, node.y - 5.5f * s, 11.0f * s, 11.0f * s, 2.0f * s);

        juce::String readout = "THR " + formatDb(b.thresholdDb, 1) + " dB   "
                             + juce::String(b.ratio, 1) + ":1";
        if (b.grDb < -0.05f)
            readout << "   GR " << formatDb(b.grDb, 1) << " dB";
        GravitasLookAndFeel::drawTrackedText(g, readout,
            juce::Rectangle<float>(dbToX(b.thresholdDb, plot) - 105.0f * s,
                                   plot.getBottom() - 20.0f * s, 210.0f * s, 14.0f * s),
            colour.brighter(0.2f), 10.0f * s, 0.5f * s, juce::Justification::centred);
    }

    drawAxisLabels(g, plot);
    drawLegend(g, plot);
}

// ----------------------------------------------------------------------------
//  Interaction — drag the selected band's threshold handle.
//    horizontal -> threshold (dB), vertical -> ratio (:1)
// ----------------------------------------------------------------------------
void TransferCurveComponent::setBandParam(const char* paramId, float value)
{
    if (auto* p = apvts.getParameter(paramId))
    {
        const auto norm = p->getNormalisableRange().convertTo0to1(value);
        p->setValueNotifyingHost(norm);
    }
}

void TransferCurveComponent::mouseMove(const juce::MouseEvent& e)
{
    const bool over = overHandle(e.position);
    if (over != hovering)
    {
        hovering = over;
        setMouseCursor(over ? juce::MouseCursor::DraggingHandCursor
                            : juce::MouseCursor::NormalCursor);
        repaint();
    }
}

void TransferCurveComponent::mouseDown(const juce::MouseEvent& e)
{
    if (selectedBand < 0 || selectedBand >= numBands)
        return;
    if (! overHandle(e.position))
        return;

    dragging = true;
    gestureActive = true;
    const auto& ids = GravitasParams::bandIds[(size_t) selectedBand];
    if (auto* tp = apvts.getParameter(ids.threshold)) tp->beginChangeGesture();
    if (auto* rp = apvts.getParameter(ids.ratio))     rp->beginChangeGesture();
    repaint();
}

void TransferCurveComponent::mouseDrag(const juce::MouseEvent& e)
{
    if (! dragging || selectedBand < 0 || selectedBand >= numBands)
        return;

    const auto plot = plotArea();
    const auto& ids = GravitasParams::bandIds[(size_t) selectedBand];

    // Horizontal -> threshold (clamped to plot range, param clamps to its own).
    const float thr = juce::jlimit(-60.0f, 0.0f, xToDb(e.position.x, plot));
    setBandParam(ids.threshold, thr);

    // Vertical drag -> ratio. Lower the handle = more compression = higher
    // ratio. Map the vertical pixel travel onto the 1..20 ratio range.
    const float yNorm = juce::jlimit(0.0f, 1.0f,
        (e.position.y - plot.getY()) / juce::jmax(1.0f, plot.getHeight()));
    const float ratio = juce::jmap(yNorm, 1.0f, 20.0f); // top = soft, bottom = hard
    setBandParam(ids.ratio, juce::jlimit(1.0f, 20.0f, ratio));
}

void TransferCurveComponent::mouseUp(const juce::MouseEvent&)
{
    if (gestureActive && selectedBand >= 0 && selectedBand < numBands)
    {
        const auto& ids = GravitasParams::bandIds[(size_t) selectedBand];
        if (auto* tp = apvts.getParameter(ids.threshold)) tp->endChangeGesture();
        if (auto* rp = apvts.getParameter(ids.ratio))     rp->endChangeGesture();
    }
    dragging = false;
    gestureActive = false;
    repaint();
}
