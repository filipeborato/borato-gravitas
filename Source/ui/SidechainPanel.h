#pragma once

#include <JuceHeader.h>
#include "GravitasLookAndFeel.h"
#include "GravitasKnob.h"
#include "ChoiceSelector.h"

// ============================================================================
//  SidechainPanel
//
//  Detector section: HPF (scHpf) and Tilt (scTilt) knobs, a LISTEN audition
//  toggle (scListen), and a Peak/RMS/Hybrid detector selector (scDetector).
// ============================================================================
class SidechainPanel final : public juce::Component
{
public:
    SidechainPanel(GravitasLookAndFeel& lnf, juce::AudioProcessorValueTreeState& apvts);

    void resized() override;
    void paint(juce::Graphics&) override;

private:
    GravitasLookAndFeel& lnf;
    juce::AudioProcessorValueTreeState& apvts;

    GravitasKnob hpf  { lnf, "HPF" };
    GravitasKnob tilt { lnf, "TILT" };
    juce::TextButton listen { "LISTEN" };
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> listenAtt;
    ChoiceSelector detector;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(SidechainPanel)
};
