#pragma once

#include <JuceHeader.h>
#include <vector>

// ============================================================================
//  PresetManager — factory + user presets  (SHARED CONTRACT)
//
//  Owned by the processor so preset state survives editor open/close.
//
//  Factory presets are defined in code as parameter overrides applied on top
//  of the parameter defaults. User presets are APVTS XML files stored in
//  Documents/Borato Company/Gravitas/Presets/*.xml.
//
//  The current preset name is persisted as a property on apvts.state
//  ("presetName"), so it travels inside get/setStateInformation for free.
//
//  Broadcasts a change message whenever the current preset (name) changes —
//  the header bar listens and repaints. All load/save entry points are meant
//  to be called from the message thread.
// ============================================================================
class PresetManager final : public juce::ChangeBroadcaster
{
public:
    explicit PresetManager (juce::AudioProcessorValueTreeState& apvts);

    // ---- Browsing ----
    juce::StringArray getFactoryPresetNames() const;
    juce::StringArray getUserPresetNames() const;      // rescans the folder
    juce::String      getCurrentPresetName() const;
    bool              isUserPreset (const juce::String& name) const;

    // ---- Loading ----
    void loadFactoryPreset (const juce::String& name);
    bool loadUserPreset (const juce::String& name);
    void loadNext();       // cycles factory + user list, wraps around
    void loadPrevious();

    // ---- Saving / deleting user presets ----
    bool saveCurrentAs (const juce::String& name);
    bool deleteUserPreset (const juce::String& name);

    // ---- A/B compare (session-only, not persisted) ----
    // Two full-state slots. toggleAB() stores the current state in the active
    // slot and recalls the other one; on first use the inactive slot starts as
    // a copy of the current state, so the first toggle is sonically neutral.
    void toggleAB();
    void copyCurrentToOtherSlot();   // "A -> B" (or B -> A) without switching
    bool isSlotB() const noexcept { return slotB; }

    juce::File getUserPresetDirectory() const;

    // Called by the processor after setStateInformation restored a session
    // (the restored tree carries the preset name property).
    void stateRestored();

private:
    struct FactoryPreset
    {
        const char* name;
        std::vector<std::pair<const char*, float>> overrides; // paramID -> plain value
    };

    static const std::vector<FactoryPreset>& factoryPresets();

    void applyFactoryPreset (const FactoryPreset& preset);
    void setCurrentPresetName (const juce::String& name);
    void loadByOffset (int direction);
    juce::File presetFileFor (const juce::String& name) const;

    juce::AudioProcessorValueTreeState& apvts;

    // A/B compare: snapshot of the *inactive* slot's full state.
    juce::ValueTree abSnapshot;
    bool slotB { false };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PresetManager)
};
