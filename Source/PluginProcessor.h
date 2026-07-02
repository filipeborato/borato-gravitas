#pragma once

#include <JuceHeader.h>
#include "PluginParameters.h"
#include "MeterState.h"
#include "PresetManager.h"
#include "dsp/GravitasEngine.h"

// Processor shell. The DSP engine (multiband split -> per-band parallel
// compressor -> Matter stage -> recombination -> makeup/output) hangs off the
// parameter model in PluginParameters and publishes live levels through
// meterState for the editor to read.
class BoratoGravitasAudioProcessor final : public juce::AudioProcessor,
                                           private juce::AudioProcessorValueTreeState::Listener,
                                           private juce::AsyncUpdater
{
public:
    BoratoGravitasAudioProcessor();
    ~BoratoGravitasAudioProcessor() override;

    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "BORATO GRAVITAS"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return {}; }
    void changeProgramName(int, const juce::String&) override {}

    void getStateInformation(juce::MemoryBlock& destData) override;
    void setStateInformation(const void* data, int sizeInBytes) override;

    bool isBusesLayoutSupported(const BusesLayout& layouts) const override;

    // Undo history for parameter edits (header UNDO button). Must be declared
    // before apvts, which captures a pointer to it.
    juce::UndoManager undoManager;

    juce::AudioProcessorValueTreeState apvts;

    // Factory + user preset flow (drives the header bar's preset widget).
    PresetManager presetManager { apvts };

    // Live metering bridge — written by the audio thread, read by the editor.
    const GravitasMeterState& getMeterState() const noexcept { return meterState; }

private:
    // Oversample changes alter the resampler latency; report it to the host
    // from the message thread (parameterChanged may fire on the audio thread).
    void parameterChanged (const juce::String& parameterID, float newValue) override;
    void handleAsyncUpdate() override;

    GravitasMeterState meterState;
    GravitasEngine     engine;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(BoratoGravitasAudioProcessor)
};
