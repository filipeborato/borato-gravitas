#pragma once

#include <JuceHeader.h>

// ============================================================================
//  Shared visual language for BORATO GRAVITAS. Dark graphite faceplate,
//  blue-grey technical grid, amber/gold highlights. Everything is drawn
//  procedurally — no rasterised art.
// ============================================================================

namespace GravitasColours
{
    // Faceplate / panels
    inline juce::Colour faceTop()    { return juce::Colour::fromRGB(0x14, 0x16, 0x1a); }
    inline juce::Colour faceBottom() { return juce::Colour::fromRGB(0x0a, 0x0b, 0x0d); }
    inline juce::Colour plotTop()    { return juce::Colour::fromRGB(0x10, 0x13, 0x17); }
    inline juce::Colour plotBottom() { return juce::Colour::fromRGB(0x0b, 0x0d, 0x10); }
    inline juce::Colour panelBg()    { return juce::Colour::fromRGB(0x0e, 0x10, 0x13); }

    // Grid / structure (blue-grey)
    inline juce::Colour gridMinor()  { return juce::Colour::fromRGB(0x20, 0x26, 0x2e); }
    inline juce::Colour gridMajor()  { return juce::Colour::fromRGB(0x2c, 0x35, 0x40); }
    inline juce::Colour gridZero()   { return juce::Colour::fromRGB(0x3e, 0x4a, 0x59); }
    inline juce::Colour border()     { return juce::Colour::fromRGB(0x2a, 0x31, 0x3a); }

    // Text
    inline juce::Colour textBright() { return juce::Colour::fromRGB(0xed, 0xf0, 0xf3); }
    inline juce::Colour textLabel()  { return juce::Colour::fromRGB(0xc4, 0xcc, 0xd4); }
    inline juce::Colour textDim()    { return juce::Colour::fromRGB(0x78, 0x84, 0x92); }
    inline juce::Colour textFaint()  { return juce::Colour::fromRGB(0x55, 0x5f, 0x6b); }

    // Highlights
    inline juce::Colour amber()      { return juce::Colour::fromRGB(0xf5, 0xa6, 0x23); }
    inline juce::Colour amberBright(){ return juce::Colour::fromRGB(0xff, 0xc4, 0x4d); }
    inline juce::Colour dryLine()    { return juce::Colour::fromRGB(0xc9, 0x97, 0x3e); }

    // Meter segments
    inline juce::Colour meterIdle()  { return juce::Colour::fromRGB(0x35, 0x40, 0x4c); }
    inline juce::Colour meterLow()   { return juce::Colour::fromRGB(0x2c, 0x35, 0x40); }
}

class GravitasLookAndFeel final : public juce::LookAndFeel_V4
{
public:
    GravitasLookAndFeel();

    // A monospaced, technical label font.
    static juce::Font monoFont(float height, bool bold = false);

    // Draws spaced uppercase text (emulates wide letter-spacing) in an area.
    static void drawTrackedText(juce::Graphics&, const juce::String& text,
                                juce::Rectangle<float> area, juce::Colour colour,
                                float fontHeight, float tracking,
                                juce::Justification just = juce::Justification::centred);

    static void fillVerticalGradient(juce::Graphics&, juce::Rectangle<float> area,
                                     juce::Colour top, juce::Colour bottom);

    // Stroke a path with an even dash pattern.
    static void strokeDashed(juce::Graphics&, const juce::Path& src, float thickness,
                             float on, float off);

    void drawRotarySlider(juce::Graphics&, int x, int y, int width, int height,
                          float sliderPos, float rotaryStartAngle, float rotaryEndAngle,
                          juce::Slider&) override;

    void drawTooltip(juce::Graphics&, const juce::String& text,
                     int width, int height) override;
};
