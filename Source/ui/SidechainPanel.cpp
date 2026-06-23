#include "SidechainPanel.h"
#include "../PluginParameters.h"

SidechainPanel::SidechainPanel(GravitasLookAndFeel& l, juce::AudioProcessorValueTreeState& s)
    : lnf(l), apvts(s), detector(l, s, GravitasParams::scDetector, "DETECTOR")
{
    hpf.attachTo(apvts, GravitasParams::scHpf);
    tilt.attachTo(apvts, GravitasParams::scTilt);
    hpf.setAccent(GravitasColours::amber());
    tilt.setAccent(GravitasColours::amber());

    listen.setClickingTogglesState(true);
    listen.setColour(juce::TextButton::buttonColourId, GravitasColours::panelBg());
    listen.setColour(juce::TextButton::buttonOnColourId, GravitasColours::amber().withAlpha(0.85f));
    listen.setColour(juce::TextButton::textColourOffId, GravitasColours::textLabel());
    listen.setColour(juce::TextButton::textColourOnId, juce::Colours::black);
    listenAtt = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(
        apvts, GravitasParams::scListen, listen);

    addAndMakeVisible(hpf);
    addAndMakeVisible(tilt);
    addAndMakeVisible(listen);
    addAndMakeVisible(detector);
}

void SidechainPanel::resized()
{
    const float s = (float) getHeight() / 90.0f;
    auto r = getLocalBounds().reduced(juce::roundToInt(6.0f * s));
    r.removeFromTop(juce::roundToInt(15.0f * s)); // title strip

    const int knobW = juce::roundToInt(52.0f * s);
    hpf.setBounds(r.removeFromLeft(knobW));
    tilt.setBounds(r.removeFromLeft(knobW));

    r.removeFromLeft(juce::roundToInt(6.0f * s));
    auto listenCol = r.removeFromLeft(juce::roundToInt(70.0f * s));
    listen.setBounds(listenCol.withSizeKeepingCentre(listenCol.getWidth(),
                     juce::roundToInt(40.0f * s)).reduced(juce::roundToInt(2.0f * s)));

    r.removeFromLeft(juce::roundToInt(6.0f * s));
    detector.setBounds(r);
}

void SidechainPanel::paint(juce::Graphics& g)
{
    const float s = (float) getHeight() / 90.0f;
    auto r = getLocalBounds().toFloat();

    GravitasLookAndFeel::fillVerticalGradient(g, r,
        GravitasColours::panelBg(), GravitasColours::faceBottom());
    g.setColour(GravitasColours::border().withAlpha(0.8f));
    g.drawRoundedRectangle(r.reduced(1.0f), 4.0f * s, 1.0f);

    GravitasLookAndFeel::drawTrackedText(g, "SIDECHAIN",
        r.withHeight(15.0f * s).translated(0.0f, 3.0f * s),
        GravitasColours::textDim(), 9.5f * s, 2.0f * s, juce::Justification::centred);
}
