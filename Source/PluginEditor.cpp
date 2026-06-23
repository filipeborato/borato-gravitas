#include "PluginEditor.h"
#include "ui/GravitasModel.h"

BoratoGravitasAudioProcessorEditor::BoratoGravitasAudioProcessorEditor(BoratoGravitasAudioProcessor& p)
    : AudioProcessorEditor(&p), processor(p)
{
    setLookAndFeel(&lookAndFeel);

    addAndMakeVisible(header);
    addAndMakeVisible(tabs);
    addAndMakeVisible(curve);
    addAndMakeVisible(readouts);

    tabs.onBandSelected     = [this](int b) { selectBand(b); };
    readouts.onBandSelected = [this](int b) { selectBand(b); };

    const int start = curve.getSelectedBand();
    tabs.setSelectedBand(start);
    readouts.setSelectedBand(start);

    setResizable(true, true);
    if (auto* aspectConstrainer = getConstrainer())
        aspectConstrainer->setFixedAspectRatio((double) designW / (double) designH);
    setResizeLimits(720, 518, 2000, 1440);
    setSize((int) designW, (int) designH);
}

BoratoGravitasAudioProcessorEditor::~BoratoGravitasAudioProcessorEditor()
{
    setLookAndFeel(nullptr);
}

void BoratoGravitasAudioProcessorEditor::selectBand(int index)
{
    curve.setSelectedBand(index);
    tabs.setSelectedBand(index);
    readouts.setSelectedBand(index);
}

juce::Rectangle<int> BoratoGravitasAudioProcessorEditor::mapRect(float x, float y, float w, float h) const
{
    const float sx = (float) getWidth() / designW;
    const float sy = (float) getHeight() / designH;
    return juce::Rectangle<float>(x * sx, y * sy, w * sx, h * sy).toNearestInt();
}

void BoratoGravitasAudioProcessorEditor::resized()
{
    header.setBounds  (mapRect(0,   0,   designW, 64));
    tabs.setBounds    (mapRect(16,  74,  designW - 32, 38));
    curve.setBounds   (mapRect(8,   118, designW - 16, 520));
    readouts.setBounds(mapRect(16,  646, designW - 32, 62));
}

void BoratoGravitasAudioProcessorEditor::paint(juce::Graphics& g)
{
    GravitasLookAndFeel::fillVerticalGradient(g, getLocalBounds().toFloat(),
        GravitasColours::faceTop(), GravitasColours::faceBottom());

    g.setColour(GravitasColours::border());
    g.drawRect(getLocalBounds().toFloat(), 1.5f);
}
