#pragma once

#include <JuceHeader.h>
#include "PluginProcessor.h"
#include "ui/GravitasLookAndFeel.h"
#include "ui/HeaderBarComponent.h"
#include "ui/BandTabsComponent.h"
#include "ui/TransferCurveComponent.h"
#include "ui/BandReadoutStrip.h"
#include "ui/MeterComponent.h"
#include "ui/KnobRow.h"
#include "ui/ChoiceSelector.h"
#include "ui/SidechainPanel.h"
#include "ui/BandLinkPanel.h"
#include "ui/FooterComponent.h"

class BoratoGravitasAudioProcessorEditor final : public juce::AudioProcessorEditor,
                                                 private juce::Timer
{
public:
    explicit BoratoGravitasAudioProcessorEditor(BoratoGravitasAudioProcessor&);
    ~BoratoGravitasAudioProcessorEditor() override;

    void paint(juce::Graphics&) override;
    void resized() override;

private:
    // Design canvas — drives the fixed aspect ratio (widescreen mock).
    static constexpr float designW = 1440.0f;
    static constexpr float designH = 900.0f;

    juce::Rectangle<int> mapRect(float x, float y, float w, float h) const;
    void selectBand(int index);
    void timerCallback() override;

    BoratoGravitasAudioProcessor& processor;
    juce::AudioProcessorValueTreeState& apvts;
    GravitasLookAndFeel lookAndFeel;

    HeaderBarComponent     header   { lookAndFeel, processor.apvts, processor.presetManager,
                                      processor.undoManager };
    MeterComponent         inMeter  { lookAndFeel, "INPUT" };
    MeterComponent         outMeter { lookAndFeel, "OUTPUT" };
    BandTabsComponent      tabs     { lookAndFeel };
    TransferCurveComponent curve    { lookAndFeel, processor.apvts };
    BandReadoutStrip       readouts { lookAndFeel };
    KnobRow                knobRow  { lookAndFeel, processor.apvts };
    ChoiceSelector         modeSel  { lookAndFeel, processor.apvts, "mode",   "MODE"   };
    ChoiceSelector         matterSel{ lookAndFeel, processor.apvts, "matter", "MATTER" };
    SidechainPanel         sidechain{ lookAndFeel, processor.apvts };
    BandLinkPanel          bandLink { lookAndFeel, processor.apvts };
    FooterComponent        footer   { lookAndFeel };

    // Hover tooltips for the header buttons and knobs (styled by lookAndFeel).
    juce::TooltipWindow    tooltips { this, 600 };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(BoratoGravitasAudioProcessorEditor)
};
