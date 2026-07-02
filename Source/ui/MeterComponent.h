#pragma once

#include <JuceHeader.h>
#include "GravitasLookAndFeel.h"

// ============================================================================
//  MeterComponent
//
//  A thin, technical, segmented stereo level meter with a dB scale gutter.
//  Two channels (L / R), blue-grey idle segments lighting amber when active.
//  Levels are pushed in dBFS via setLevels() from the editor's timer.
// ============================================================================
class MeterComponent final : public juce::Component
{
public:
    MeterComponent(GravitasLookAndFeel& lnf, juce::String caption);

    void setLevels(float dbL, float dbR); // dBFS; only repaints on change

    void paint(juce::Graphics&) override;

private:
    static constexpr float dbTop = 12.0f;
    static constexpr float dbBot = -60.0f;
    static constexpr int   segments = 28;

    // Peak-hold ballistics (wall-clock: hold, then fall).
    static constexpr double holdMs     = 800.0;
    static constexpr float  fallDbPerS = 24.0f;

    struct PeakHold
    {
        float  db          { -100.0f };
        double holdUntilMs { 0.0 };

        // Returns true when the displayed peak moved.
        bool update(float levelDb, double nowMs, double dtMs);
    };

    void drawColumn(juce::Graphics&, juce::Rectangle<float> col,
                    float dbLevel, float peakDb) const;

    GravitasLookAndFeel& lnf;
    juce::String caption;
    float levelL { -100.0f }, levelR { -100.0f };
    PeakHold peakL, peakR;
    double lastUpdateMs { 0.0 };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(MeterComponent)
};
