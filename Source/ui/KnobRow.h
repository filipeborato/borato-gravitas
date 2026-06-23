#pragma once

#include <JuceHeader.h>
#include "GravitasLookAndFeel.h"
#include "GravitasKnob.h"
#include "GravitasModel.h"

// ============================================================================
//  KnobRow
//
//  Eight rotary knobs: Input | Threshold | Ratio | Attack | Release | Knee |
//  Makeup | Mix.
//
//  Input is always bound to the global inputTrim. The remaining seven follow
//  the currently selected band:
//    - a real band (0..3): bind to that band's per-band parameters.
//    - MASTER: Mix -> globalMix, Makeup -> output, the rest are detached/greyed.
//  setSelectedBand() re-points the SliderAttachments accordingly.
// ============================================================================
class KnobRow final : public juce::Component
{
public:
    KnobRow(GravitasLookAndFeel& lnf, juce::AudioProcessorValueTreeState& apvts);

    void setSelectedBand(int bandIndex); // 0..3 or Gravitas::masterIndex

    void resized() override;
    void paint(juce::Graphics&) override;

private:
    enum { Input, Threshold, Ratio, Attack, Release, Knee, Makeup, Mix, numKnobs };

    GravitasLookAndFeel& lnf;
    juce::AudioProcessorValueTreeState& apvts;
    std::array<std::unique_ptr<GravitasKnob>, numKnobs> knobs;
    int selectedBand { 2 };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(KnobRow)
};
