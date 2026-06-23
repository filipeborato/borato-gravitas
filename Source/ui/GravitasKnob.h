#pragma once

#include <JuceHeader.h>
#include "GravitasLookAndFeel.h"

// ============================================================================
//  GravitasKnob
//
//  A single labelled rotary control. Owns its juce::Slider and can be (re)bound
//  to any APVTS parameter at runtime via attachTo() — this is how the knob row
//  follows the currently selected band. When detached (no parameter) the knob
//  greys out.
// ============================================================================
class GravitasKnob final : public juce::Component
{
public:
    GravitasKnob(GravitasLookAndFeel& lnf, juce::String caption);

    // Bind this knob to a parameter in the given APVTS. Pass an empty paramId to
    // detach (knob is greyed and disabled).
    void attachTo(juce::AudioProcessorValueTreeState& apvts, const juce::String& paramId);
    void detach();

    void setAccent(juce::Colour c);

    void resized() override;
    void paint(juce::Graphics&) override;

    juce::Slider& slider() noexcept { return knob; }

private:
    void updateValueText();

    GravitasLookAndFeel& lnf;
    juce::String caption;
    juce::Colour accent { GravitasColours::amber() };

    juce::Slider knob { juce::Slider::RotaryHorizontalVerticalDrag,
                        juce::Slider::NoTextBox };
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attachment;
    juce::String valueText;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(GravitasKnob)
};
