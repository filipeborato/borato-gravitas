#pragma once

#include <JuceHeader.h>
#include "GravitasLookAndFeel.h"
#include "../PresetManager.h"

// ============================================================================
//  HeaderBarComponent
//
//  Full-width title bar:
//    Left   : BORATO GRAVITAS + "Multiband Parallel Character Compressor".
//    Centre : preset widget — prev / next arrows step through factory + user
//             presets; clicking the name opens the preset menu (load, Save As…,
//             Delete, Open Presets Folder…).
//    Right  : A/B (click switches slot, Shift+click copies current to the
//             other slot), UNDO (click undoes, Shift+click redoes), OS
//             (oversample), Bypass, GLOBAL GR.
//
//  Bypass binds to the `bypass` parameter; OS cycles the `oversample` choice.
//  GLOBAL GR is a live readout pushed from the editor's meter timer.
// ============================================================================
class HeaderBarComponent final : public juce::Component,
                                 private juce::ChangeListener
{
public:
    HeaderBarComponent(GravitasLookAndFeel& lnf,
                       juce::AudioProcessorValueTreeState& apvts,
                       PresetManager& presets,
                       juce::UndoManager& undoManager);
    ~HeaderBarComponent() override;

    void setGlobalGr(float grDb);     // <= 0
    void setUndoState(bool canUndo, bool canRedo); // from the editor's timer

    void resized() override;
    void paint(juce::Graphics&) override;
    void mouseDown(const juce::MouseEvent&) override;

private:
    void cycleOversample();
    void refreshOsText();
    void showPresetMenu();
    void promptSaveAs();
    void changeListenerCallback(juce::ChangeBroadcaster*) override;

    GravitasLookAndFeel& lnf;
    juce::AudioProcessorValueTreeState& apvts;
    PresetManager& presets;
    juce::UndoManager& undoManager;

    juce::TextButton prevPreset { "<" }, nextPreset { ">" };
    juce::TextButton abButton { "A / B" }, undoButton { "UNDO" };
    juce::TextButton osButton { "OS" }, bypassButton { "BYPASS" };
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> bypassAtt;

    juce::Rectangle<int> presetNameArea; // clickable centre of the preset widget
    juce::String presetName;
    float globalGr { 0.0f };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(HeaderBarComponent)
};
