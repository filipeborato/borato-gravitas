#include "PluginParameters.h"

namespace
{
    juce::NormalisableRange<float> freqRange(float min, float max, float centre)
    {
        juce::NormalisableRange<float> range { min, max, 1.0f };
        range.setSkewForCentre(centre);
        return range;
    }
}

juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout()
{
    using namespace GravitasParams;
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;

    for (int b = 0; b < numBands; ++b)
    {
        const auto& ids = bandIds[(size_t) b];
        const auto& def = bandDefaults[(size_t) b];
        const juce::String label = ids.displayName;

        params.push_back(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID { ids.threshold, 1 }, label + " Threshold",
            juce::NormalisableRange<float> { -60.0f, 0.0f, 0.1f }, def.thresholdDb,
            juce::AudioParameterFloatAttributes().withLabel("dB")));

        params.push_back(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID { ids.ratio, 1 }, label + " Ratio",
            juce::NormalisableRange<float> { 1.0f, 20.0f, 0.01f, 0.4f }, def.ratio,
            juce::AudioParameterFloatAttributes().withLabel(":1")));

        params.push_back(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID { ids.knee, 1 }, label + " Knee",
            juce::NormalisableRange<float> { 0.0f, 24.0f, 0.1f }, def.kneeDb,
            juce::AudioParameterFloatAttributes().withLabel("dB")));

        params.push_back(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID { ids.attack, 1 }, label + " Attack",
            juce::NormalisableRange<float> { 0.1f, 200.0f, 0.1f, 0.4f }, 12.0f,
            juce::AudioParameterFloatAttributes().withLabel("ms")));

        params.push_back(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID { ids.release, 1 }, label + " Release",
            juce::NormalisableRange<float> { 5.0f, 1000.0f, 0.1f, 0.4f }, 120.0f,
            juce::AudioParameterFloatAttributes().withLabel("ms")));

        params.push_back(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID { ids.makeup, 1 }, label + " Makeup",
            juce::NormalisableRange<float> { -12.0f, 12.0f, 0.1f }, 0.0f,
            juce::AudioParameterFloatAttributes().withLabel("dB")));

        params.push_back(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID { ids.mix, 1 }, label + " Mix",
            juce::NormalisableRange<float> { 0.0f, 100.0f, 0.1f }, def.mix * 100.0f,
            juce::AudioParameterFloatAttributes().withLabel("%")));

        params.push_back(std::make_unique<juce::AudioParameterBool>(
            juce::ParameterID { ids.on, 1 }, label + " On", true));
    }

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID { xover1, 1 }, "Crossover 1", freqRange(40.0f, 500.0f, 120.0f), 120.0f,
        juce::AudioParameterFloatAttributes().withLabel("Hz")));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID { xover2, 1 }, "Crossover 2", freqRange(200.0f, 3000.0f, 800.0f), 800.0f,
        juce::AudioParameterFloatAttributes().withLabel("Hz")));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID { xover3, 1 }, "Crossover 3", freqRange(1500.0f, 16000.0f, 5000.0f), 5000.0f,
        juce::AudioParameterFloatAttributes().withLabel("Hz")));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID { inputTrim, 1 }, "Input",
        juce::NormalisableRange<float> { -24.0f, 24.0f, 0.1f }, 0.0f,
        juce::AudioParameterFloatAttributes().withLabel("dB")));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID { globalMix, 1 }, "Global Mix",
        juce::NormalisableRange<float> { 0.0f, 100.0f, 0.1f }, 62.0f,
        juce::AudioParameterFloatAttributes().withLabel("%")));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID { output, 1 }, "Output",
        juce::NormalisableRange<float> { -24.0f, 24.0f, 0.1f }, 0.0f,
        juce::AudioParameterFloatAttributes().withLabel("dB")));

    params.push_back(std::make_unique<juce::AudioParameterBool>(
        juce::ParameterID { bypass, 1 }, "Bypass", false));

    params.push_back(std::make_unique<juce::AudioParameterChoice>(
        juce::ParameterID { oversample, 1 }, "Oversampling", osChoices(), 0));

    params.push_back(std::make_unique<juce::AudioParameterChoice>(
        juce::ParameterID { mode, 1 }, "Mode", modeChoices(), 2 /* FET */));

    params.push_back(std::make_unique<juce::AudioParameterChoice>(
        juce::ParameterID { matter, 1 }, "Matter", matterChoices(), 1 /* Iron */));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID { scHpf, 1 }, "SC HPF", freqRange(20.0f, 500.0f, 120.0f), 120.0f,
        juce::AudioParameterFloatAttributes().withLabel("Hz")));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID { scTilt, 1 }, "SC Tilt",
        juce::NormalisableRange<float> { -12.0f, 12.0f, 0.1f }, 0.0f,
        juce::AudioParameterFloatAttributes().withLabel("dB")));

    params.push_back(std::make_unique<juce::AudioParameterBool>(
        juce::ParameterID { scListen, 1 }, "SC Listen", false));

    params.push_back(std::make_unique<juce::AudioParameterChoice>(
        juce::ParameterID { scDetector, 1 }, "Detector", detectorChoices(), 1 /* RMS */));

    return { params.begin(), params.end() };
}
