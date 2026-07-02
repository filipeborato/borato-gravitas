#include "GravitasKnob.h"

GravitasKnob::GravitasKnob(GravitasLookAndFeel& l, juce::String c)
    : lnf(l), caption(std::move(c))
{
    knob.setLookAndFeel(&lnf);
    knob.setRotaryParameters(juce::MathConstants<float>::pi * 1.2f,
                             juce::MathConstants<float>::pi * 2.8f, true);
    knob.setColour(juce::Slider::rotarySliderFillColourId, accent);
    knob.onValueChange = [this] { updateValueText(); };
    addAndMakeVisible(knob);
}

void GravitasKnob::setAccent(juce::Colour c)
{
    accent = c;
    knob.setColour(juce::Slider::rotarySliderFillColourId, accent);
    repaint();
}

void GravitasKnob::attachTo(juce::AudioProcessorValueTreeState& apvts, const juce::String& paramId)
{
    attachment.reset(); // detach before rebinding
    auto* param = apvts.getParameter(paramId);
    if (paramId.isEmpty() || param == nullptr)
    {
        detach();
        return;
    }

    knob.setEnabled(true);
    attachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        apvts, paramId, knob);

    // Double-click snaps back to the parameter default; the tooltip names the
    // bound parameter in full (the caption is an abbreviation).
    knob.setDoubleClickReturnValue(true, param->convertFrom0to1(param->getDefaultValue()));
    knob.setTooltip(param->getName(64) + " - double-click to reset");

    updateValueText();
    repaint();
}

void GravitasKnob::detach()
{
    attachment.reset();
    knob.setEnabled(false);
    knob.setTooltip({});
    valueText = "--";
    repaint();
}

void GravitasKnob::updateValueText()
{
    valueText = knob.getTextFromValue(knob.getValue());
    repaint();
}

void GravitasKnob::resized()
{
    auto r = getLocalBounds();
    const int cap = juce::roundToInt(r.getHeight() * 0.18f);
    const int val = juce::roundToInt(r.getHeight() * 0.18f);
    r.removeFromTop(cap);
    r.removeFromBottom(val);
    const int d = juce::jmin(r.getWidth(), r.getHeight());
    knob.setBounds(r.withSizeKeepingCentre(d, d));
}

void GravitasKnob::paint(juce::Graphics& g)
{
    const float s = (float) getHeight() / 100.0f;
    auto r = getLocalBounds().toFloat();

    auto top = r.removeFromTop(r.getHeight() * 0.18f);
    GravitasLookAndFeel::drawTrackedText(g, caption, top,
        knob.isEnabled() ? GravitasColours::textLabel() : GravitasColours::textFaint(),
        10.5f * s, 1.2f * s, juce::Justification::centred);

    auto bottom = r.removeFromBottom(r.getHeight() * 0.22f);
    GravitasLookAndFeel::drawTrackedText(g, valueText, bottom,
        knob.isEnabled() ? accent.brighter(0.15f) : GravitasColours::textFaint(),
        12.5f * s, 0.0f, juce::Justification::centred);
}
