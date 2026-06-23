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
//
//  The band voicing is LIVE: setBandTable() feeds a snapshot pulled from the
//  APVTS, so curves redraw as parameters change. The selected band's threshold
//  handle is draggable (FabFilter-style): horizontal drag edits threshold,
//  vertical drag edits ratio, both committed to the APVTS with begin/end
//  change gestures.
// ============================================================================
class TransferCurveComponent final : public juce::Component
{
public:
    TransferCurveComponent(GravitasLookAndFeel& lnf,
                           juce::AudioProcessorValueTreeState& apvts);

    void setSelectedBand(int bandIndex); // 0..numBands-1, or Gravitas::masterIndex
    int  getSelectedBand() const noexcept { return selectedBand; }

    // Push a fresh live snapshot of the band voicing (threshold/ratio/knee/mix).
    void setBandTable(const Gravitas::BandTable& table);

    void paint(juce::Graphics&) override;

    void mouseDown(const juce::MouseEvent&) override;
    void mouseDrag(const juce::MouseEvent&) override;
    void mouseUp(const juce::MouseEvent&) override;
    void mouseMove(const juce::MouseEvent&) override;

private:
    // Inner plot rectangle (excludes axis-label gutters).
    juce::Rectangle<float> plotArea() const;

    float dbToX(float db, juce::Rectangle<float> plot) const;
    float dbToY(float db, juce::Rectangle<float> plot) const;
    float xToDb(float x, juce::Rectangle<float> plot) const;
    float yToDb(float y, juce::Rectangle<float> plot) const;

    // Screen position of the selected band's draggable threshold handle.
    juce::Point<float> thresholdHandle(juce::Rectangle<float> plot, int index) const;
    bool overHandle(juce::Point<float> p) const;

    juce::Path curvePath(juce::Rectangle<float> plot,
                         const std::function<float(float)>& fn) const;

    void drawGrid(juce::Graphics&, juce::Rectangle<float> plot) const;
    void drawAxisLabels(juce::Graphics&, juce::Rectangle<float> plot) const;
    void drawDryReference(juce::Graphics&, juce::Rectangle<float> plot) const;
    void drawBand(juce::Graphics&, juce::Rectangle<float> plot, int index,
                  bool selected, bool masterView) const;
    void drawLegend(juce::Graphics&, juce::Rectangle<float> plot) const;

    // Commit a drag to the APVTS for the selected band.
    void setBandParam(const char* paramId, float value);

    GravitasLookAndFeel& lnf;
    juce::AudioProcessorValueTreeState& apvts;
    Gravitas::BandTable table { Gravitas::bands() };

    int  selectedBand { 2 };  // HIGH-MID, matching the reference mock
    bool dragging { false };
    bool hovering { false };
    bool gestureActive { false };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(TransferCurveComponent)
};
