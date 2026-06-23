#pragma once

#include <JuceHeader.h>
#include "GravitasLookAndFeel.h"
#include "GravitasModel.h"

// ============================================================================
//  BandLinkPanel
//
//  Compact SOLO / MUTE matrix from the mock's right-hand "BAND LINK" block.
//  The four per-band enable params (lowOn..highOn) act as MUTE toggles
//  (off = muted). SOLO is a UI-only convenience that mutes the other bands.
// ============================================================================
class BandLinkPanel final : public juce::Component
{
public:
    BandLinkPanel(GravitasLookAndFeel& lnf, juce::AudioProcessorValueTreeState& apvts);

    void resized() override;
    void paint(juce::Graphics&) override;
    void mouseUp(const juce::MouseEvent&) override;

private:
    juce::Rectangle<float> cellBounds(int row, int band) const; // row 0=solo,1=mute

    GravitasLookAndFeel& lnf;
    juce::AudioProcessorValueTreeState& apvts;
    std::array<bool, Gravitas::numBands> solo {};

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(BandLinkPanel)
};
