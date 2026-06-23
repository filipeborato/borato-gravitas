#pragma once

#include <JuceHeader.h>
#include "GravitasLookAndFeel.h"

// Title bar: global MIX (left), product title (centre), GLOBAL GR (right).
class HeaderBarComponent final : public juce::Component
{
public:
    explicit HeaderBarComponent(GravitasLookAndFeel& lnf);

    void setGlobalMix(float mix01);   // 0..1
    void setGlobalGr(float grDb);     // <= 0

    void paint(juce::Graphics&) override;

private:
    GravitasLookAndFeel& lnf;
    float globalMix { 0.62f };
    float globalGr  { -4.8f };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(HeaderBarComponent)
};
