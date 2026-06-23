#pragma once

#include <JuceHeader.h>
#include "GravitasLookAndFeel.h"
#include "GravitasModel.h"

// Top band selector: LOW / LOW-MID / HIGH-MID / HIGH / MASTER.
class BandTabsComponent final : public juce::Component
{
public:
    explicit BandTabsComponent(GravitasLookAndFeel& lnf);

    void setSelectedBand(int index);
    int  getSelectedBand() const noexcept { return selected; }

    std::function<void(int)> onBandSelected;

    void paint(juce::Graphics&) override;
    void mouseUp(const juce::MouseEvent&) override;

private:
    int tabAtX(float x) const;             // -1 if none
    juce::Rectangle<float> tabBounds(int index) const;

    static constexpr int numTabs = Gravitas::numBands + 1; // + MASTER

    GravitasLookAndFeel& lnf;
    int selected { 2 };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(BandTabsComponent)
};
