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

void GravitasLookAndFeel::drawTooltip(juce::Graphics& g, const juce::String& text,
                                      int width, int height)
{
    auto r = juce::Rectangle<float>(0.0f, 0.0f, (float) width, (float) height);
    g.setColour(GravitasColours::panelBg());
    g.fillRoundedRectangle(r, 3.0f);
    g.setColour(GravitasColours::border());
    g.drawRoundedRectangle(r.reduced(0.5f), 3.0f, 1.0f);

    g.setColour(GravitasColours::textLabel());
    g.setFont(monoFont(13.0f));
    g.drawFittedText(text, juce::Rectangle<int>(0, 0, width, height).reduced(8, 4),
                     juce::Justification::centredLeft, 3);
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

void GravitasLookAndFeel::drawRotarySlider(juce::Graphics& g, int x, int y, int width, int height,
                                           float sliderPos, float rotaryStartAngle,
                                           float rotaryEndAngle, juce::Slider& slider)
{
    auto bounds = juce::Rectangle<int>(x, y, width, height).toFloat().reduced(2.0f);
    const float radius = juce::jmin(bounds.getWidth(), bounds.getHeight()) * 0.5f;
    const float cx = bounds.getCentreX();
    const float cy = bounds.getCentreY();
    const float angle = rotaryStartAngle + sliderPos * (rotaryEndAngle - rotaryStartAngle);

    const bool enabled = slider.isEnabled();
    auto accent = slider.findColour(juce::Slider::rotarySliderFillColourId);
    if (! enabled) accent = GravitasColours::textFaint();

    const float ringR  = radius - 1.5f;
    const float trackR = ringR - 3.0f;
    const float lineW  = juce::jmax(2.0f, radius * 0.16f);

    // Knob body — dark dished disc with subtle gradient.
    const float bodyR = trackR - 4.0f;
    {
        juce::ColourGradient grad(GravitasColours::faceTop().brighter(0.10f), cx, cy - bodyR,
                                  GravitasColours::faceBottom(),              cx, cy + bodyR, false);
        g.setGradientFill(grad);
        g.fillEllipse(cx - bodyR, cy - bodyR, bodyR * 2.0f, bodyR * 2.0f);
        g.setColour(GravitasColours::border());
        g.drawEllipse(cx - bodyR, cy - bodyR, bodyR * 2.0f, bodyR * 2.0f, 1.0f);
    }

    // Track arc (idle).
    juce::Path track;
    track.addCentredArc(cx, cy, trackR, trackR, 0.0f, rotaryStartAngle, rotaryEndAngle, true);
    g.setColour(GravitasColours::gridMajor().withAlpha(enabled ? 1.0f : 0.5f));
    g.strokePath(track, juce::PathStrokeType(lineW, juce::PathStrokeType::curved,
                                             juce::PathStrokeType::rounded));

    // Value arc (accent).
    if (sliderPos > 0.001f)
    {
        juce::Path val;
        val.addCentredArc(cx, cy, trackR, trackR, 0.0f, rotaryStartAngle, angle, true);
        g.setColour(accent.withAlpha(enabled ? 1.0f : 0.45f));
        g.strokePath(val, juce::PathStrokeType(lineW, juce::PathStrokeType::curved,
                                               juce::PathStrokeType::rounded));
    }

    // Pointer.
    juce::Point<float> tip(cx + std::cos(angle - juce::MathConstants<float>::halfPi) * (bodyR - 2.0f),
                           cy + std::sin(angle - juce::MathConstants<float>::halfPi) * (bodyR - 2.0f));
    juce::Point<float> base(cx + std::cos(angle - juce::MathConstants<float>::halfPi) * (bodyR * 0.35f),
                            cy + std::sin(angle - juce::MathConstants<float>::halfPi) * (bodyR * 0.35f));
    g.setColour(enabled ? accent.brighter(0.2f) : GravitasColours::textFaint());
    g.drawLine({ base, tip }, juce::jmax(1.6f, radius * 0.10f));
}
