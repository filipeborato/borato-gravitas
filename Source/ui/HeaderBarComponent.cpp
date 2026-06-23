#include "HeaderBarComponent.h"

HeaderBarComponent::HeaderBarComponent(GravitasLookAndFeel& l) : lnf(l) {}

void HeaderBarComponent::setGlobalMix(float mix01)
{
    globalMix = mix01;
    repaint();
}

void HeaderBarComponent::setGlobalGr(float grDb)
{
    globalGr = grDb;
    repaint();
}

void HeaderBarComponent::paint(juce::Graphics& g)
{
    const float s = (float) getHeight() / 60.0f;
    auto r = getLocalBounds().toFloat();

    GravitasLookAndFeel::fillVerticalGradient(g, r,
        GravitasColours::faceTop(), GravitasColours::faceBottom());

    // Bottom hairline divider.
    g.setColour(GravitasColours::border());
    g.fillRect(juce::Rectangle<float>(r.getX(), r.getBottom() - 1.4f * s, r.getWidth(), 1.4f * s));

    auto content = r.reduced(18.0f * s, 0.0f);

    // --- Left: global MIX ---
    auto left = content.removeFromLeft(150.0f * s);
    GravitasLookAndFeel::drawTrackedText(g, "MIX",
        left.withTrimmedBottom(left.getHeight() * 0.5f), GravitasColours::textFaint(),
        10.0f * s, 2.0f * s, juce::Justification::bottomLeft);
    GravitasLookAndFeel::drawTrackedText(g, juce::String(juce::roundToInt(globalMix * 100.0f)) + "%",
        left.withTrimmedTop(left.getHeight() * 0.42f), GravitasColours::amberBright(),
        22.0f * s, 0.0f, juce::Justification::topLeft);

    // --- Right: GLOBAL GR ---
    auto right = content.removeFromRight(170.0f * s);
    GravitasLookAndFeel::drawTrackedText(g, "GLOBAL GR",
        right.withTrimmedBottom(right.getHeight() * 0.5f), GravitasColours::textFaint(),
        10.0f * s, 2.0f * s, juce::Justification::bottomRight);
    GravitasLookAndFeel::drawTrackedText(g, juce::String(globalGr, 1) + " dB",
        right.withTrimmedTop(right.getHeight() * 0.42f), GravitasColours::amberBright(),
        22.0f * s, 0.0f, juce::Justification::topRight);

    // --- Centre: title + subtitle ---
    GravitasLookAndFeel::drawTrackedText(g, "MULTIBAND GRAVITY FIELD",
        content.withTrimmedBottom(content.getHeight() * 0.46f), GravitasColours::textBright(),
        18.0f * s, 4.0f * s, juce::Justification::centredBottom);
    GravitasLookAndFeel::drawTrackedText(g, "Dynamic Transfer Curve",
        content.withTrimmedTop(content.getHeight() * 0.56f), GravitasColours::textDim(),
        11.0f * s, 2.5f * s, juce::Justification::centredTop);
}
