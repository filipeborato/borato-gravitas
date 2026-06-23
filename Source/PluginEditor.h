#pragma once

#include <JuceHeader.h>
#include "PluginProcessor.h"
#include "ui/GravitasLookAndFeel.h"
#include "ui/HeaderBarComponent.h"
#include "ui/BandTabsComponent.h"
#include "ui/TransferCurveComponent.h"
#include "ui/BandReadoutStrip.h"

class BoratoGravitasAudioProcessorEditor final : public juce::AudioProcessorEditor
{
public:
    explicit BoratoGravitasAudioProcessorEditor(BoratoGravitasAudioProcessor&);
    ~BoratoGravitasAudioProcessorEditor() override;

    void paint(juce::Graphics&) override;
    void resized() override;

private:
    // Design canvas — drives the fixed aspect ratio.
    static constexpr float designW = 1000.0f;
    static constexpr float designH = 720.0f;

    juce::Rectangle<int> mapRect(float x, float y, float w, float h) const;
    void selectBand(int index);

    BoratoGravitasAudioProcessor& processor;
    GravitasLookAndFeel lookAndFeel;

    HeaderBarComponent     header   { lookAndFeel };
    BandTabsComponent      tabs     { lookAndFeel };
    TransferCurveComponent curve    { lookAndFeel };
    BandReadoutStrip       readouts { lookAndFeel };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(BoratoGravitasAudioProcessorEditor)
};
