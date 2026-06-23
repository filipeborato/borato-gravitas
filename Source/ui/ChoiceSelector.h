#pragma once

#include <JuceHeader.h>
#include "GravitasLookAndFeel.h"

// ============================================================================
//  ChoiceSelector
//
//  A horizontal radio-style group of segmented buttons bound to an
//  AudioParameterChoice in the APVTS. Used for MODE (Clean/Opto/FET/Vari-Mu/
//  VCA/Crush) and MATTER (Transparent/Iron/Tube/Tape/Dust). Selecting a segment
//  sets the choice parameter; the panel has a title strip.
// ============================================================================
class ChoiceSelector final : public juce::Component,
                             private juce::AudioProcessorValueTreeState::Listener
{
public:
    ChoiceSelector(GravitasLookAndFeel& lnf, juce::AudioProcessorValueTreeState& apvts,
                   juce::String paramId, juce::String title);
    ~ChoiceSelector() override;

    void resized() override;
    void paint(juce::Graphics&) override;
    void mouseUp(const juce::MouseEvent&) override;

private:
    void parameterChanged(const juce::String& id, float newValue) override;
    juce::Rectangle<float> segmentBounds(int index) const;
    juce::Rectangle<float> contentArea() const;

    GravitasLookAndFeel& lnf;
    juce::AudioProcessorValueTreeState& apvts;
    juce::String paramId, title;
    juce::StringArray choices;
    int current { 0 };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(ChoiceSelector)
};
