#include "GravitasLookAndFeel.h"

GravitasLookAndFeel::GravitasLookAndFeel()
{
    setColour(juce::Label::textColourId, GravitasColours::textLabel());
    setColour(juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
}

juce::Font GravitasLookAndFeel::monoFont(float height, bool bold)
{
    auto opts = juce::FontOptions(juce::Font::getDefaultMonospacedFontName(), height,
                                  bold ? juce::Font::bold : juce::Font::plain);
    return juce::Font(opts);
}

void GravitasLookAndFeel::drawTrackedText(juce::Graphics& g, const juce::String& text,
                                          juce::Rectangle<float> area, juce::Colour colour,
                                          float fontHeight, float tracking,
                                          juce::Justification just)
{
    g.setColour(colour);
    const auto font = monoFont(fontHeight);
    g.setFont(font);

    if (tracking <= 0.0f)
    {
        g.drawText(text, area, just, false);
        return;
    }

    // Manual letter spacing to emulate wide tracking.
    float total = 0.0f;
    for (int i = 0; i < text.length(); ++i)
        total += juce::GlyphArrangement::getStringWidth(font, text.substring(i, i + 1)) + tracking;
    total -= tracking;

    float x = area.getCentreX() - total * 0.5f;
    if (just.testFlags(juce::Justification::left))
        x = area.getX();
    else if (just.testFlags(juce::Justification::right))
        x = area.getRight() - total;

    const float y = area.getCentreY();
    for (int i = 0; i < text.length(); ++i)
    {
        const auto ch = text.substring(i, i + 1);
        const float w = juce::GlyphArrangement::getStringWidth(font, ch);
        g.drawText(ch, juce::Rectangle<float>(x, y - fontHeight, w + tracking, fontHeight * 2.0f),
                   juce::Justification::centredLeft, false);
        x += w + tracking;
    }
}

void GravitasLookAndFeel::fillVerticalGradient(juce::Graphics& g, juce::Rectangle<float> area,
                                               juce::Colour top, juce::Colour bottom)
{
    g.setGradientFill(juce::ColourGradient(top, area.getCentreX(), area.getY(),
                                           bottom, area.getCentreX(), area.getBottom(), false));
    g.fillRect(area);
}

void GravitasLookAndFeel::strokeDashed(juce::Graphics& g, const juce::Path& src, float thickness,
                                       float on, float off)
{
    const float dashes[] = { on, off };
    juce::Path dst;
    juce::PathStrokeType(thickness, juce::PathStrokeType::curved, juce::PathStrokeType::rounded)
        .createDashedStroke(dst, src, dashes, 2);
    g.fillPath(dst);
}
