#include "PluginProcessor.h"
#include "PluginEditor.h"

BoratoGravitasAudioProcessor::BoratoGravitasAudioProcessor()
    : AudioProcessor(BusesProperties()
          .withInput("Input", juce::AudioChannelSet::stereo(), true)
          .withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      apvts(*this, &undoManager, "PARAMETERS", createParameterLayout())
{
    apvts.addParameterListener(GravitasParams::oversample, this);
}

BoratoGravitasAudioProcessor::~BoratoGravitasAudioProcessor()
{
    apvts.removeParameterListener(GravitasParams::oversample, this);
}

void BoratoGravitasAudioProcessor::prepareToPlay(double sampleRate, int samplesPerBlock)
{
    engine.prepare(sampleRate, samplesPerBlock);

    const int osMode = (int) *apvts.getRawParameterValue(GravitasParams::oversample);
    setLatencySamples(engine.getLatencySamplesForMode(osMode));
}

void BoratoGravitasAudioProcessor::parameterChanged(const juce::String&, float)
{
    triggerAsyncUpdate(); // oversample changed — re-report latency off-thread
}

void BoratoGravitasAudioProcessor::handleAsyncUpdate()
{
    const int osMode = (int) *apvts.getRawParameterValue(GravitasParams::oversample);
    setLatencySamples(engine.getLatencySamplesForMode(osMode));
}

bool BoratoGravitasAudioProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const
{
    const auto& main = layouts.getMainOutputChannelSet();
    if (main != juce::AudioChannelSet::mono() && main != juce::AudioChannelSet::stereo())
        return false;
    return main == layouts.getMainInputChannelSet();
}

void BoratoGravitasAudioProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;

    for (int ch = getTotalNumInputChannels(); ch < getTotalNumOutputChannels(); ++ch)
        buffer.clear(ch, 0, buffer.getNumSamples());

    engine.process(buffer, apvts, meterState);
}

juce::AudioProcessorEditor* BoratoGravitasAudioProcessor::createEditor()
{
    return new BoratoGravitasAudioProcessorEditor(*this);
}

void BoratoGravitasAudioProcessor::getStateInformation(juce::MemoryBlock& destData)
{
    if (auto state = apvts.copyState(); state.isValid())
        if (auto xml = state.createXml())
            copyXmlToBinary(*xml, destData);
}

void BoratoGravitasAudioProcessor::setStateInformation(const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary(data, sizeInBytes))
    {
        if (xml->hasTagName(apvts.state.getType()))
        {
            apvts.replaceState(juce::ValueTree::fromXml(*xml));
            presetManager.stateRestored();
        }
    }
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new BoratoGravitasAudioProcessor();
}
