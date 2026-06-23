#pragma once

#include <JuceHeader.h>
#include "PluginParameters.h"
#include "MeterState.h"
#include "dsp/GravitasEngine.h"

// Processor shell. The DSP engine (multiband split -> per-band parallel
// compressor -> Matter stage -> recombination -> makeup/output) hangs off the
// parameter model in PluginParameters and publishes live levels through
// meterState for the editor to read.
class BoratoGravitasAudioProcessor final : public juce::AudioProcessor
{
public:
    BoratoGravitasAudioProcessor();
    ~BoratoGravitasAudioProcessor() override = default;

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

    juce::AudioProcessorValueTreeState apvts;

    // Live metering bridge — written by the audio thread, read by the editor.
    const GravitasMeterState& getMeterState() const noexcept { return meterState; }

private:
    GravitasMeterState meterState;
    GravitasEngine     engine;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(BoratoGravitasAudioProcessor)
};
