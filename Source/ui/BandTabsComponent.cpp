#include "BandTabsComponent.h"

using namespace Gravitas;

BandTabsComponent::BandTabsComponent(GravitasLookAndFeel& l) : lnf(l) {}

void BandTabsComponent::setSelectedBand(int index)
{
    if (index == selected) return;
    selected = index;
    repaint();
}

juce::Rectangle<float> BandTabsComponent::tabBounds(int index) const
{
    auto r = getLocalBounds().toFloat().reduced(2.0f, 4.0f);
    const float gap = 6.0f;
    const float w = (r.getWidth() - gap * (numTabs - 1)) / (float) numTabs;
    return { r.getX() + (w + gap) * (float) index, r.getY(), w, r.getHeight() };
}

int BandTabsComponent::tabAtX(float x) const
{
    for (int i = 0; i < numTabs; ++i)
        if (tabBounds(i).getHorizontalRange().contains(x))
            return i;
    return -1;
}

void BandTabsComponent::mouseUp(const juce::MouseEvent& e)
{
    const int t = tabAtX((float) e.x);
    if (t < 0) return;
    setSelectedBand(t);
    if (onBandSelected) onBandSelected(t);
}

void BandTabsComponent::paint(juce::Graphics& g)
{
    const float s = (float) getHeight() / 40.0f;

    for (int i = 0; i < numTabs; ++i)
    {
        const bool isMaster = (i == masterIndex);
        const bool sel = (i == selected);
        const auto accent = isMaster ? GravitasColours::amber() : bandColour(i);
        auto r = tabBounds(i);

        // Body.
        if (sel)
        {
            g.setColour(accent.withAlpha(0.18f));
            g.fillRoundedRectangle(r, 4.0f * s);
            g.setColour(accent);
            g.drawRoundedRectangle(r.reduced(0.6f * s), 4.0f * s, 1.6f * s);
        }
        else
        {
            GravitasLookAndFeel::fillVerticalGradient(g, r,
                GravitasColours::faceTop(), GravitasColours::faceBottom());
            g.setColour(GravitasColours::border().withAlpha(0.8f));
            g.drawRoundedRectangle(r.reduced(0.6f * s), 4.0f * s, 1.0f * s);
        }

        // Accent chip (a colour swatch on the left of each tab).
        auto chip = r.reduced(7.0f * s, 0.0f).removeFromLeft(8.0f * s)
                     .withSizeKeepingCentre(8.0f * s, 8.0f * s);
        g.setColour(accent.withAlpha(sel ? 1.0f : 0.7f));
        if (isMaster) g.fillRect(chip);        // square = global
        else          g.fillEllipse(chip);

        GravitasLookAndFeel::drawTrackedText(g, bandName(i),
            r.withTrimmedLeft(14.0f * s), sel ? GravitasColours::textBright()
                                              : GravitasColours::textDim(),
            12.0f * s, 1.2f * s, juce::Justification::centred);
    }
}
