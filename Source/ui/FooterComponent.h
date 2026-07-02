#pragma once

#include <JuceHeader.h>
#include "GravitasLookAndFeel.h"

// Footer slogan strip: WEIGHT - DENSITY - MOVEMENT.
class FooterComponent final : public juce::Component
{
public:
    explicit FooterComponent(GravitasLookAndFeel& lnf) : lnf(lnf) {}

    void paint(juce::Graphics& g) override
    {
        const float s = (float) getHeight() / 28.0f;
        // ASCII hyphen, not the Unicode bullet: the monospace fallback font on
        // some Windows setups lacks a glyph for U+2022, which trips the JUCE
        // text-shaping assertion in debug builds.
        GravitasLookAndFeel::drawTrackedText(g, "WEIGHT   -   DENSITY   -   MOVEMENT",
            getLocalBounds().toFloat(), GravitasColours::dryLine().withAlpha(0.75f),
            12.0f * s, 4.0f * s, juce::Justification::centred);
    }

private:
    GravitasLookAndFeel& lnf;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(FooterComponent)
};
