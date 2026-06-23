#pragma once

#include <JuceHeader.h>
#include "GravitasLookAndFeel.h"

// ============================================================================
//  HeaderBarComponent
//
//  Full-width title bar:
//    Left   : BORATO GRAVITAS + "Multiband Parallel Character Compressor".
//    Centre : preset display ("Dark Glue Bass") with prev / next arrows.
//    Right  : A/B, Undo (visual stubs), OS (oversample), Bypass, GLOBAL GR.
//
//  Bypass binds to the `bypass` parameter; OS cycles the `oversample` choice.
//  GLOBAL GR is a live readout pushed from the editor's meter timer.
// ============================================================================
class HeaderBarComponent final : public juce::Component
{
public:
    HeaderBarComponent(GravitasLookAndFeel& lnf, juce::AudioProcessorValueTreeState& apvts);

    void setGlobalGr(float grDb);     // <= 0

    void resized() override;
    void paint(juce::Graphics&) override;

private:
    void cycleOversample();
    void refreshOsText();

    GravitasLookAndFeel& lnf;
    juce::AudioProcessorValueTreeState& apvts;

    juce::TextButton prevPreset { "<" }, nextPreset { ">" };
    juce::TextButton abButton { "A / B" }, undoButton { "UNDO" };
    juce::TextButton osButton { "OS" }, bypassButton { "BYPASS" };
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> bypassAtt;

    juce::String presetName { "Dark Glue Bass" };
    float globalGr { 0.0f };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(HeaderBarComponent)
};
