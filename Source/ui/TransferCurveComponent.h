#pragma once

#include <JuceHeader.h>
#include "GravitasLookAndFeel.h"
#include "GravitasModel.h"

// ============================================================================
//  TransferCurveComponent
//
//  The multiband parallel-compression "Dynamic Transfer Curve" display.
//    X = input level (dB), Y = output level (dB).
//    - dashed dry/reference diagonal (unity)
//    - per-band wet (compressed) curve, each with its own threshold + knee
//    - per-band parallel-blend (mix) curve
//    - shaded gain-reduction "gravity field" between dry and wet
//    - threshold markers, axis grid/labels, legend
//    - the selected band is lifted forward; the rest sit back, dimmed
// ============================================================================
class TransferCurveComponent final : public juce::Component
{
public:
    explicit TransferCurveComponent(GravitasLookAndFeel& lnf);

    void setSelectedBand(int bandIndex); // 0..numBands-1, or Gravitas::masterIndex
    int  getSelectedBand() const noexcept { return selectedBand; }

    void paint(juce::Graphics&) override;

private:
    // Inner plot rectangle (excludes axis-label gutters).
    juce::Rectangle<float> plotArea() const;

    float dbToX(float db, juce::Rectangle<float> plot) const;
    float dbToY(float db, juce::Rectangle<float> plot) const;

    // Build a path of out = f(in) sampled across the visible input range.
    juce::Path curvePath(juce::Rectangle<float> plot,
                         const std::function<float(float)>& fn) const;

    void drawGrid(juce::Graphics&, juce::Rectangle<float> plot) const;
    void drawAxisLabels(juce::Graphics&, juce::Rectangle<float> plot) const;
    void drawDryReference(juce::Graphics&, juce::Rectangle<float> plot) const;
    void drawBand(juce::Graphics&, juce::Rectangle<float> plot, int index,
                  bool selected, bool masterView) const;
    void drawLegend(juce::Graphics&, juce::Rectangle<float> plot) const;

    GravitasLookAndFeel& lnf;
    int selectedBand { 2 }; // HIGH-MID, matching the reference mock

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(TransferCurveComponent)
};
