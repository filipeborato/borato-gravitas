#include "KnobRow.h"

using namespace Gravitas;

KnobRow::KnobRow(GravitasLookAndFeel& l, juce::AudioProcessorValueTreeState& s)
    : lnf(l), apvts(s)
{
    const char* captions[numKnobs] = {
        "INPUT", "THRESHOLD", "RATIO", "ATTACK", "RELEASE", "KNEE", "MAKEUP", "MIX"
    };
    for (int i = 0; i < numKnobs; ++i)
    {
        knobs[(size_t) i] = std::make_unique<GravitasKnob>(lnf, captions[i]);
        addAndMakeVisible(*knobs[(size_t) i]);
    }

    // Input is permanently the global pre-split trim.
    knobs[Input]->attachTo(apvts, GravitasParams::inputTrim);
    setSelectedBand(selectedBand);
}

void KnobRow::setSelectedBand(int bandIndex)
{
    selectedBand = bandIndex;

    const bool master = (bandIndex >= numBands);
    const auto accent = master ? GravitasColours::textLabel() : bandColour(bandIndex);

    // Input knob keeps its global binding; accent stays amber.
    knobs[Input]->setAccent(GravitasColours::amber());

    for (int i = Threshold; i < numKnobs; ++i)
        knobs[(size_t) i]->setAccent(accent);

    if (master)
    {
        // MASTER: only Mix (-> globalMix) and Makeup (-> output) are live.
        knobs[Threshold]->detach();
        knobs[Ratio]->detach();
        knobs[Attack]->detach();
        knobs[Release]->detach();
        knobs[Knee]->detach();
        knobs[Makeup]->attachTo(apvts, GravitasParams::output);
        knobs[Mix]->attachTo(apvts, GravitasParams::globalMix);
        knobs[Makeup]->setAccent(GravitasColours::amber());
        knobs[Mix]->setAccent(GravitasColours::amber());
    }
    else
    {
        const auto& ids = GravitasParams::bandIds[(size_t) bandIndex];
        knobs[Threshold]->attachTo(apvts, ids.threshold);
        knobs[Ratio]->attachTo(apvts, ids.ratio);
        knobs[Attack]->attachTo(apvts, ids.attack);
        knobs[Release]->attachTo(apvts, ids.release);
        knobs[Knee]->attachTo(apvts, ids.knee);
        knobs[Makeup]->attachTo(apvts, ids.makeup);
        knobs[Mix]->attachTo(apvts, ids.mix);
    }
}

void KnobRow::resized()
{
    auto r = getLocalBounds().reduced(4, 2);
    const float gap = 6.0f;
    const float w = (r.getWidth() - gap * (numKnobs - 1)) / (float) numKnobs;
    float x = (float) r.getX();
    for (int i = 0; i < numKnobs; ++i)
    {
        knobs[(size_t) i]->setBounds(juce::Rectangle<float>(x, (float) r.getY(), w, (float) r.getHeight()).toNearestInt());
        x += w + gap;
    }
}

void KnobRow::paint(juce::Graphics& g)
{
    // Thin separators between knobs, matching the mock's dotted dividers.
    const float s = (float) getHeight() / 100.0f;
    g.setColour(GravitasColours::border().withAlpha(0.5f));
    for (int i = 1; i < numKnobs; ++i)
    {
        auto b = knobs[(size_t) i]->getBounds();
        const float x = (float) b.getX() - 3.0f;
        juce::Path p;
        p.startNewSubPath(x, (float) getHeight() * 0.18f);
        p.lineTo(x, (float) getHeight() * 0.82f);
        GravitasLookAndFeel::strokeDashed(g, p, 1.0f * s, 2.0f * s, 3.0f * s);
    }
}
