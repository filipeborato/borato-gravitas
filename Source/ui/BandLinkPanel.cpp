#include "BandLinkPanel.h"
#include "../PluginParameters.h"

using namespace Gravitas;

BandLinkPanel::BandLinkPanel(GravitasLookAndFeel& l, juce::AudioProcessorValueTreeState& s)
    : lnf(l), apvts(s) {}

juce::Rectangle<float> BandLinkPanel::cellBounds(int row, int band) const
{
    const float s = (float) getHeight() / 90.0f;
    auto c = getLocalBounds().toFloat().reduced(6.0f * s).withTrimmedTop(28.0f * s);
    auto labelCol = c.removeFromLeft(34.0f * s);
    juce::ignoreUnused(labelCol);
    const float gap = 3.0f * s;
    const float w = (c.getWidth() - gap * (numBands - 1)) / (float) numBands;
    const float rowH = (c.getHeight() - gap) * 0.5f;
    return { c.getX() + (w + gap) * (float) band,
             c.getY() + (rowH + gap) * (float) row, w, rowH };
}

void BandLinkPanel::mouseUp(const juce::MouseEvent& e)
{
    for (int band = 0; band < numBands; ++band)
    {
        // SOLO row.
        if (cellBounds(0, band).contains(e.position))
        {
            solo[(size_t) band] = ! solo[(size_t) band];
            // Apply solo: mute all non-soloed bands when any solo is active.
            const bool anySolo = std::any_of(solo.begin(), solo.end(), [](bool b){ return b; });
            for (int i = 0; i < numBands; ++i)
                if (auto* p = apvts.getParameter(GravitasParams::bandIds[(size_t) i].on))
                {
                    const bool on = anySolo ? solo[(size_t) i] : true;
                    p->setValueNotifyingHost(on ? 1.0f : 0.0f);
                }
            repaint();
            return;
        }
        // MUTE row -> toggles the band 'on' param directly.
        if (cellBounds(1, band).contains(e.position))
        {
            if (auto* p = apvts.getParameter(GravitasParams::bandIds[(size_t) band].on))
            {
                const bool nowOn = p->getValue() >= 0.5f;
                p->setValueNotifyingHost(nowOn ? 0.0f : 1.0f);
            }
            repaint();
            return;
        }
    }
}

void BandLinkPanel::resized() {}

void BandLinkPanel::paint(juce::Graphics& g)
{
    const float s = (float) getHeight() / 90.0f;
    auto r = getLocalBounds().toFloat();

    GravitasLookAndFeel::fillVerticalGradient(g, r,
        GravitasColours::panelBg(), GravitasColours::faceBottom());
    g.setColour(GravitasColours::border().withAlpha(0.8f));
    g.drawRoundedRectangle(r.reduced(1.0f), 4.0f * s, 1.0f);

    GravitasLookAndFeel::drawTrackedText(g, "BAND LINK",
        r.withHeight(15.0f * s).translated(0.0f, 3.0f * s),
        GravitasColours::textDim(), 9.5f * s, 2.0f * s, juce::Justification::centred);

    // Row labels.
    const char* shortNames[numBands] = { "L", "LM", "HM", "H" };
    auto labelArea = getLocalBounds().toFloat().reduced(6.0f * s).withTrimmedTop(28.0f * s)
                        .removeFromLeft(34.0f * s);
    GravitasLookAndFeel::drawTrackedText(g, "SOLO",
        labelArea.withHeight(labelArea.getHeight() * 0.5f),
        GravitasColours::textDim(), 8.0f * s, 0.5f * s, juce::Justification::centredLeft);
    GravitasLookAndFeel::drawTrackedText(g, "MUTE",
        labelArea.withTrimmedTop(labelArea.getHeight() * 0.5f),
        GravitasColours::textDim(), 8.0f * s, 0.5f * s, juce::Justification::centredLeft);

    for (int band = 0; band < numBands; ++band)
    {
        const auto col = bandColour(band);

        // SOLO cell.
        {
            auto cell = cellBounds(0, band);
            const bool on = solo[(size_t) band];
            g.setColour(on ? col.withAlpha(0.85f) : GravitasColours::panelBg());
            g.fillRoundedRectangle(cell, 2.5f * s);
            g.setColour(on ? col : GravitasColours::border());
            g.drawRoundedRectangle(cell, 2.5f * s, 1.0f * s);
            GravitasLookAndFeel::drawTrackedText(g, shortNames[band], cell,
                on ? juce::Colours::black : GravitasColours::textDim(),
                8.5f * s, 0.0f, juce::Justification::centred);
        }
        // MUTE cell (lit = muted, i.e. band off).
        {
            auto cell = cellBounds(1, band);
            bool muted = false;
            if (auto* p = apvts.getParameter(GravitasParams::bandIds[(size_t) band].on))
                muted = p->getValue() < 0.5f;
            g.setColour(muted ? GravitasColours::amber().withAlpha(0.8f) : GravitasColours::panelBg());
            g.fillRoundedRectangle(cell, 2.5f * s);
            g.setColour(muted ? GravitasColours::amber() : GravitasColours::border());
            g.drawRoundedRectangle(cell, 2.5f * s, 1.0f * s);
            GravitasLookAndFeel::drawTrackedText(g, shortNames[band], cell,
                muted ? juce::Colours::black : GravitasColours::textDim(),
                8.5f * s, 0.0f, juce::Justification::centred);
        }
    }
}
