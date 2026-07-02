#include "PresetManager.h"
#include "PluginParameters.h"

namespace
{
    constexpr auto kPresetNameProperty = "presetName";
    constexpr auto kPresetExtension    = ".xml";
    constexpr auto kDefaultPresetName  = "Init";
}

PresetManager::PresetManager (juce::AudioProcessorValueTreeState& s)
    : apvts (s)
{
    if (! apvts.state.hasProperty (kPresetNameProperty))
        apvts.state.setProperty (kPresetNameProperty, kDefaultPresetName, nullptr);
}

// ============================================================================
//  Factory presets — overrides on top of the parameter defaults.
//  Choice params take the choice index; bools take 0/1.
// ============================================================================
const std::vector<PresetManager::FactoryPreset>& PresetManager::factoryPresets()
{
    using namespace GravitasParams;

    static const std::vector<FactoryPreset> presets = {
        { "Init", {} }, // pure parameter defaults

        { "Dark Glue Bass", {
            { mode, 1.f }, { matter, 2.f },                       // Opto + Tube
            { xover1, 100.f }, { scHpf, 30.f },
            { bandIds[0].threshold, -30.f }, { bandIds[0].ratio, 4.f },
            { bandIds[0].attack, 30.f },     { bandIds[0].release, 220.f },
            { bandIds[0].makeup, 2.5f },     { bandIds[0].mix, 82.f },
            { bandIds[1].threshold, -22.f }, { bandIds[1].ratio, 2.4f },
            { bandIds[1].mix, 48.f },
            { bandIds[2].mix, 30.f },        { bandIds[3].mix, 25.f },
            { globalMix, 72.f },
        } },

        { "Master Bus Glue", {
            { mode, 4.f }, { matter, 1.f },                       // VCA + Iron
            { bandIds[0].threshold, -18.f }, { bandIds[0].ratio, 2.f },
            { bandIds[0].knee, 12.f }, { bandIds[0].attack, 30.f },
            { bandIds[0].release, 300.f },   { bandIds[0].mix, 50.f },
            { bandIds[1].threshold, -16.f }, { bandIds[1].ratio, 2.f },
            { bandIds[1].knee, 12.f }, { bandIds[1].attack, 30.f },
            { bandIds[1].release, 300.f },   { bandIds[1].mix, 50.f },
            { bandIds[2].threshold, -14.f }, { bandIds[2].ratio, 2.f },
            { bandIds[2].knee, 12.f }, { bandIds[2].attack, 30.f },
            { bandIds[2].release, 300.f },   { bandIds[2].mix, 50.f },
            { bandIds[3].threshold, -12.f }, { bandIds[3].ratio, 2.f },
            { bandIds[3].knee, 12.f }, { bandIds[3].attack, 30.f },
            { bandIds[3].release, 300.f },   { bandIds[3].mix, 50.f },
            { globalMix, 50.f }, { scDetector, 1.f },              // RMS
        } },

        { "Drum Weight", {
            { mode, 2.f }, { matter, 1.f },                       // FET + Iron
            { bandIds[0].threshold, -26.f }, { bandIds[0].ratio, 5.f },
            { bandIds[0].attack, 4.f },      { bandIds[0].release, 110.f },
            { bandIds[0].makeup, 3.f },      { bandIds[0].mix, 70.f },
            { bandIds[1].threshold, -20.f }, { bandIds[1].ratio, 4.f },
            { bandIds[1].attack, 3.f },      { bandIds[1].release, 90.f },
            { bandIds[1].mix, 62.f },
            { bandIds[2].threshold, -16.f }, { bandIds[2].ratio, 4.f },
            { bandIds[2].attack, 3.f },      { bandIds[2].release, 90.f },
            { bandIds[2].mix, 55.f },
            { bandIds[3].threshold, -12.f }, { bandIds[3].ratio, 4.5f },
            { bandIds[3].attack, 2.f },      { bandIds[3].release, 80.f },
            { bandIds[3].mix, 55.f },
            { globalMix, 65.f }, { scDetector, 0.f },              // Peak
        } },

        { "Vocal Density", {
            { mode, 1.f }, { matter, 2.f },                       // Opto + Tube
            { scHpf, 150.f },
            { bandIds[0].mix, 25.f },
            { bandIds[1].threshold, -26.f }, { bandIds[1].ratio, 3.f },
            { bandIds[1].attack, 15.f },     { bandIds[1].release, 180.f },
            { bandIds[1].makeup, 2.f },      { bandIds[1].mix, 68.f },
            { bandIds[2].threshold, -24.f }, { bandIds[2].ratio, 3.2f },
            { bandIds[2].attack, 10.f },     { bandIds[2].release, 150.f },
            { bandIds[2].makeup, 1.5f },     { bandIds[2].mix, 66.f },
            { bandIds[3].threshold, -18.f }, { bandIds[3].ratio, 2.5f },
            { bandIds[3].mix, 45.f },
            { globalMix, 58.f },
        } },

        { "Parallel Crush", {
            { mode, 5.f }, { matter, 4.f },                       // Crush + Dust
            { bandIds[0].threshold, -40.f }, { bandIds[0].ratio, 12.f },
            { bandIds[0].attack, 0.5f },     { bandIds[0].release, 60.f },
            { bandIds[0].makeup, 6.f },      { bandIds[0].mix, 100.f },
            { bandIds[1].threshold, -38.f }, { bandIds[1].ratio, 14.f },
            { bandIds[1].attack, 0.5f },     { bandIds[1].release, 60.f },
            { bandIds[1].makeup, 6.f },      { bandIds[1].mix, 100.f },
            { bandIds[2].threshold, -36.f }, { bandIds[2].ratio, 16.f },
            { bandIds[2].attack, 0.5f },     { bandIds[2].release, 60.f },
            { bandIds[2].makeup, 6.f },      { bandIds[2].mix, 100.f },
            { bandIds[3].threshold, -34.f }, { bandIds[3].ratio, 18.f },
            { bandIds[3].attack, 0.3f },     { bandIds[3].release, 50.f },
            { bandIds[3].makeup, 6.f },      { bandIds[3].mix, 100.f },
            { globalMix, 42.f }, { scDetector, 0.f },              // Peak
        } },
    };

    return presets;
}

// ============================================================================
//  Browsing
// ============================================================================
juce::StringArray PresetManager::getFactoryPresetNames() const
{
    juce::StringArray names;
    for (const auto& p : factoryPresets())
        names.add (p.name);
    return names;
}

juce::StringArray PresetManager::getUserPresetNames() const
{
    juce::StringArray names;
    for (const auto& f : getUserPresetDirectory().findChildFiles (
             juce::File::findFiles, false, "*" + juce::String (kPresetExtension)))
        names.add (f.getFileNameWithoutExtension());
    names.sortNatural();
    return names;
}

juce::String PresetManager::getCurrentPresetName() const
{
    return apvts.state.getProperty (kPresetNameProperty, kDefaultPresetName).toString();
}

bool PresetManager::isUserPreset (const juce::String& name) const
{
    return presetFileFor (name).existsAsFile();
}

juce::File PresetManager::getUserPresetDirectory() const
{
    return juce::File::getSpecialLocation (juce::File::userDocumentsDirectory)
        .getChildFile ("Borato Company")
        .getChildFile ("Gravitas")
        .getChildFile ("Presets");
}

juce::File PresetManager::presetFileFor (const juce::String& name) const
{
    return getUserPresetDirectory()
        .getChildFile (juce::File::createLegalFileName (name) + kPresetExtension);
}

// ============================================================================
//  Loading
// ============================================================================
void PresetManager::loadFactoryPreset (const juce::String& name)
{
    for (const auto& p : factoryPresets())
    {
        if (name == p.name)
        {
            applyFactoryPreset (p);
            setCurrentPresetName (p.name);
            return;
        }
    }
}

bool PresetManager::loadUserPreset (const juce::String& name)
{
    auto file = presetFileFor (name);
    if (! file.existsAsFile())
        return false;

    auto xml = juce::parseXML (file);
    if (xml == nullptr || ! xml->hasTagName (apvts.state.getType()))
        return false;

    apvts.replaceState (juce::ValueTree::fromXml (*xml));
    // The old tree was discarded wholesale — stale undo actions would target it.
    if (apvts.undoManager != nullptr)
        apvts.undoManager->clearUndoHistory();
    setCurrentPresetName (name);
    return true;
}

void PresetManager::loadNext()     { loadByOffset (+1); }
void PresetManager::loadPrevious() { loadByOffset (-1); }

void PresetManager::loadByOffset (int direction)
{
    auto factory = getFactoryPresetNames();
    auto all     = factory;
    all.addArray (getUserPresetNames());
    if (all.isEmpty())
        return;

    // Unknown / modified current name lands on the first preset when stepping.
    const int current = all.indexOf (getCurrentPresetName());
    const int n       = all.size();
    const int next    = (current < 0) ? 0 : ((current + direction) % n + n) % n;

    const auto& name = all[next];
    if (factory.contains (name))
        loadFactoryPreset (name);
    else
        loadUserPreset (name);
}

void PresetManager::applyFactoryPreset (const FactoryPreset& preset)
{
    // Start from the parameter defaults, then apply the preset's overrides.
    for (auto* p : apvts.processor.getParameters())
        if (auto* rp = dynamic_cast<juce::RangedAudioParameter*> (p))
            rp->setValueNotifyingHost (rp->getDefaultValue());

    for (const auto& [id, value] : preset.overrides)
        if (auto* rp = apvts.getParameter (id))
            rp->setValueNotifyingHost (rp->convertTo0to1 (value));
}

// ============================================================================
//  Saving / deleting
// ============================================================================
bool PresetManager::saveCurrentAs (const juce::String& rawName)
{
    const auto name = rawName.trim();
    if (name.isEmpty())
        return false;

    auto dir = getUserPresetDirectory();
    if (! dir.createDirectory())
        return false;

    auto state = apvts.copyState();
    state.setProperty (kPresetNameProperty, name, nullptr);

    auto xml = state.createXml();
    if (xml == nullptr || ! xml->writeTo (presetFileFor (name)))
        return false;

    setCurrentPresetName (name);
    return true;
}

bool PresetManager::deleteUserPreset (const juce::String& name)
{
    auto file = presetFileFor (name);
    if (! file.existsAsFile())
        return false;

    const bool ok = file.deleteFile();
    if (ok)
        sendChangeMessage(); // menu contents changed even if the name didn't
    return ok;
}

// ============================================================================
//  A/B compare
// ============================================================================
void PresetManager::toggleAB()
{
    auto current = apvts.copyState();

    // First use: the other slot starts as a copy of what we hear now.
    if (! abSnapshot.isValid())
        abSnapshot = current.createCopy();

    apvts.replaceState (abSnapshot);
    if (apvts.undoManager != nullptr)
        apvts.undoManager->clearUndoHistory(); // stale actions target the swapped-out tree
    abSnapshot = current;
    slotB      = ! slotB;
    sendChangeMessage();
}

void PresetManager::copyCurrentToOtherSlot()
{
    abSnapshot = apvts.copyState();
    sendChangeMessage();
}

// ============================================================================
void PresetManager::stateRestored()
{
    // Name arrives inside the restored tree; just make sure it exists and
    // tell listeners to refresh their display.
    if (! apvts.state.hasProperty (kPresetNameProperty))
        apvts.state.setProperty (kPresetNameProperty, kDefaultPresetName, nullptr);
    if (apvts.undoManager != nullptr)
        apvts.undoManager->clearUndoHistory(); // session reload starts a fresh history
    sendChangeMessage();
}

void PresetManager::setCurrentPresetName (const juce::String& name)
{
    apvts.state.setProperty (kPresetNameProperty, name, nullptr);
    sendChangeMessage();
}
