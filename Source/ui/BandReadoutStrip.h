#pragma once

#include <JuceHeader.h>
#include "GravitasLookAndFeel.h"
#include "GravitasModel.h"

// Bottom strip: one cell per band (+ MASTER) showing GR and MIX readouts.
// Cells are also clickable, mirroring the top tabs.
class BandReadoutStrip final : public juce::Component
{
public:
    explicit BandReadoutStrip(GravitasLookAndFeel& lnf);

    void setSelectedBand(int index);
    std::function<void(int)> onBandSelected;

    // Live per-band voicing + global readout values.
    void setBandTable(const Gravitas::BandTable& table);
    void setGlobal(float grDb, float mix01);

    void paint(juce::Graphics&) override;
    void mouseUp(const juce::MouseEvent&) override;

private:
    static constexpr int numCells = Gravitas::numBands + 1;
    juce::Rectangle<float> cellBounds(int index) const;

    GravitasLookAndFeel& lnf;
    int selected { 2 };
    Gravitas::BandTable table { Gravitas::bands() };
    float globalGr { -4.8f }, globalMix { 0.62f };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(BandReadoutStrip)
};
