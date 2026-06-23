#include "BandReadoutStrip.h"

using namespace Gravitas;

BandReadoutStrip::BandReadoutStrip(GravitasLookAndFeel& l) : lnf(l) {}

void BandReadoutStrip::setSelectedBand(int index)
{
    if (index == selected) return;
    selected = index;
    repaint();
}

void BandReadoutStrip::setBandTable(const Gravitas::BandTable& t)
{
    table = t;
    repaint();
}

void BandReadoutStrip::setGlobal(float grDb, float mix01)
{
    globalGr = grDb;
    globalMix = mix01;
    repaint();
}

juce::Rectangle<float> BandReadoutStrip::cellBounds(int index) const
{
    auto r = getLocalBounds().toFloat().reduced(2.0f, 3.0f);
    const float gap = 6.0f;
    const float w = (r.getWidth() - gap * (numCells - 1)) / (float) numCells;
    return { r.getX() + (w + gap) * (float) index, r.getY(), w, r.getHeight() };
}

void BandReadoutStrip::mouseUp(const juce::MouseEvent& e)
{
    for (int i = 0; i < numCells; ++i)
    {
        if (cellBounds(i).contains((float) e.x, (float) e.y))
        {
            setSelectedBand(i);
            if (onBandSelected) onBandSelected(i);
            return;
        }
    }
}

void BandReadoutStrip::paint(juce::Graphics& g)
{
    const float s = (float) getHeight() / 56.0f;

    for (int i = 0; i < numCells; ++i)
    {
        const bool isMaster = (i == masterIndex);
        const bool sel = (i == selected);
        const auto accent = isMaster ? GravitasColours::amber() : bandColour(i);

        const float grDb  = isMaster ? globalGr  : table[(size_t) i].grDb;
        const float mix   = isMaster ? globalMix : table[(size_t) i].mix;

        auto r = cellBounds(i);

        // Cell background.
        GravitasLookAndFeel::fillVerticalGradient(g, r,
            GravitasColours::faceTop(), GravitasColours::faceBottom());
        g.setColour(sel ? accent : GravitasColours::border().withAlpha(0.8f));
        g.drawRoundedRectangle(r.reduced(0.6f * s), 4.0f * s, sel ? 1.6f * s : 1.0f * s);
        if (sel)
        {
            g.setColour(accent.withAlpha(0.12f));
            g.fillRoundedRectangle(r.reduced(1.2f * s), 4.0f * s);
        }

        // Header row: chip + band name.
        auto top = r.reduced(8.0f * s, 6.0f * s).removeFromTop(13.0f * s);
        auto chip = top.removeFromLeft(8.0f * s).withSizeKeepingCentre(7.0f * s, 7.0f * s);
        g.setColour(accent.withAlpha(sel ? 1.0f : 0.75f));
        if (isMaster) g.fillRect(chip); else g.fillEllipse(chip);

        GravitasLookAndFeel::drawTrackedText(g, bandName(i), top.withTrimmedLeft(6.0f * s),
            sel ? GravitasColours::textBright() : GravitasColours::textLabel(),
            10.5f * s, 0.8f * s, juce::Justification::centredLeft);

        // Readout row: GR (left) and MIX (right).
        auto vals = r.reduced(8.0f * s, 6.0f * s).removeFromBottom(20.0f * s);
        auto grCell = vals.removeFromLeft(vals.getWidth() * 0.5f);

        GravitasLookAndFeel::drawTrackedText(g, "GR", grCell.removeFromTop(8.0f * s),
            GravitasColours::textFaint(), 8.0f * s, 0.5f * s, juce::Justification::centredLeft);
        GravitasLookAndFeel::drawTrackedText(g, juce::String(grDb, 1),
            grCell, accent.brighter(0.15f), 14.0f * s, 0.0f, juce::Justification::centredLeft);

        GravitasLookAndFeel::drawTrackedText(g, "MIX", vals.removeFromTop(8.0f * s),
            GravitasColours::textFaint(), 8.0f * s, 0.5f * s, juce::Justification::centredRight);
        GravitasLookAndFeel::drawTrackedText(g, juce::String(juce::roundToInt(mix * 100.0f)) + "%",
            vals, GravitasColours::textBright(), 14.0f * s, 0.0f, juce::Justification::centredRight);
    }
}
