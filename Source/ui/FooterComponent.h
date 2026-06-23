#pragma once

#include <JuceHeader.h>
#include "GravitasLookAndFeel.h"

// Footer slogan strip: WEIGHT • DENSITY • MOVEMENT.
class FooterComponent final : public juce::Component
{
public:
    explicit FooterComponent(GravitasLookAndFeel& lnf) : lnf(lnf) {}

    void paint(juce::Graphics& g) override
    {
        const float s = (float) getHeight() / 28.0f;
        GravitasLookAndFeel::drawTrackedText(g, "WEIGHT   \xe2\x80\xa2   DENSITY   \xe2\x80\xa2   MOVEMENT",
            getLocalBounds().toFloat(), GravitasColours::dryLine().withAlpha(0.75f),
            12.0f * s, 4.0f * s, juce::Justification::centred);
    }

private:
    GravitasLookAndFeel& lnf;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(FooterComponent)
};
