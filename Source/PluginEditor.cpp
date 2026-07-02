#include "PluginEditor.h"
#include "ui/GravitasModel.h"

BoratoGravitasAudioProcessorEditor::BoratoGravitasAudioProcessorEditor(BoratoGravitasAudioProcessor& p)
    : AudioProcessorEditor(&p), processor(p), apvts(p.apvts)
{
    setLookAndFeel(&lookAndFeel);

    addAndMakeVisible(header);
    addAndMakeVisible(inMeter);
    addAndMakeVisible(outMeter);
    addAndMakeVisible(tabs);
    addAndMakeVisible(curve);
    addAndMakeVisible(readouts);
    addAndMakeVisible(knobRow);
    addAndMakeVisible(modeSel);
    addAndMakeVisible(matterSel);
    addAndMakeVisible(sidechain);
    addAndMakeVisible(bandLink);
    addAndMakeVisible(footer);

    tabs.onBandSelected     = [this](int b) { selectBand(b); };
    readouts.onBandSelected = [this](int b) { selectBand(b); };

    const int start = curve.getSelectedBand();
    tabs.setSelectedBand(start);
    readouts.setSelectedBand(start);
    knobRow.setSelectedBand(start);

    setResizable(true, true);
    if (auto* aspectConstrainer = getConstrainer())
        aspectConstrainer->setFixedAspectRatio((double) designW / (double) designH);
    setResizeLimits(1040, 650, 2160, 1350);
    setSize((int) designW, (int) designH);

    startTimerHz(30);
}

BoratoGravitasAudioProcessorEditor::~BoratoGravitasAudioProcessorEditor()
{
    stopTimer();
    setLookAndFeel(nullptr);
}

void BoratoGravitasAudioProcessorEditor::selectBand(int index)
{
    curve.setSelectedBand(index);
    tabs.setSelectedBand(index);
    readouts.setSelectedBand(index);
    knobRow.setSelectedBand(index);
}

void BoratoGravitasAudioProcessorEditor::timerCallback()
{
    const auto& m = processor.getMeterState();

    // Live band voicing (threshold/ratio/knee/mix from APVTS) + per-band GR.
    float gr[Gravitas::numBands];
    for (int i = 0; i < Gravitas::numBands; ++i)
        gr[i] = m.bandGr[(size_t) i].load();

    auto table = Gravitas::bandsFromState(apvts, gr);
    curve.setBandTable(table);
    readouts.setBandTable(table);

    // Global readouts.
    const float gmix = apvts.getRawParameterValue(GravitasParams::globalMix) != nullptr
                         ? apvts.getRawParameterValue(GravitasParams::globalMix)->load() * 0.01f
                         : 0.62f;
    readouts.setGlobal(m.globalGr.load(), gmix);
    header.setGlobalGr(m.globalGr.load());

    // Meters.
    inMeter.setLevels(m.inL.load(), m.inR.load());
    outMeter.setLevels(m.outL.load(), m.outR.load());

    // Undo housekeeping: while no mouse button is held, close the current
    // transaction so each knob drag/gesture becomes one undoable step.
    auto& undo = processor.undoManager;
    if (! juce::Component::isMouseButtonDownAnywhere())
        undo.beginNewTransaction();
    header.setUndoState(undo.canUndo(), undo.canRedo());
}

juce::Rectangle<int> BoratoGravitasAudioProcessorEditor::mapRect(float x, float y, float w, float h) const
{
    const float sx = (float) getWidth() / designW;
    const float sy = (float) getHeight() / designH;
    return juce::Rectangle<float>(x * sx, y * sy, w * sx, h * sy).toNearestInt();
}

void BoratoGravitasAudioProcessorEditor::resized()
{
    // --- Header ---
    header.setBounds(mapRect(0, 0, designW, 70));

    // --- Meter columns flank the central field ---
    constexpr float meterW = 116.0f;
    const float fieldTop = 78.0f;
    const float fieldBot = 676.0f;
    inMeter.setBounds (mapRect(10,                    fieldTop, meterW, fieldBot - fieldTop));
    outMeter.setBounds(mapRect(designW - 10 - meterW, fieldTop, meterW, fieldBot - fieldTop));

    // --- Central column between the meters ---
    const float cx = 10.0f + meterW + 10.0f;
    const float cw = designW - 2.0f * (10.0f + meterW + 10.0f);
    tabs.setBounds    (mapRect(cx,        fieldTop,        cw,        38));
    curve.setBounds   (mapRect(cx - 4,    fieldTop + 44,   cw + 8,    498));
    readouts.setBounds(mapRect(cx,        fieldTop + 548,  cw,        50));

    // --- Knob row (full width) ---
    knobRow.setBounds(mapRect(14, 684, designW - 28, 122));

    // --- Bottom control panels ---
    const float panelY = 812.0f;
    const float panelH = 70.0f;
    float x = 14.0f;
    modeSel.setBounds  (mapRect(x, panelY, 300, panelH)); x += 300 + 10;
    matterSel.setBounds(mapRect(x, panelY, 300, panelH)); x += 300 + 10;
    sidechain.setBounds(mapRect(x, panelY, 470, panelH)); x += 470 + 10;
    bandLink.setBounds (mapRect(x, panelY, designW - 14 - x, panelH));

    // --- Footer slogan ---
    footer.setBounds(mapRect(0, 884, designW, 16));
}

void BoratoGravitasAudioProcessorEditor::paint(juce::Graphics& g)
{
    GravitasLookAndFeel::fillVerticalGradient(g, getLocalBounds().toFloat(),
        GravitasColours::faceTop(), GravitasColours::faceBottom());

    g.setColour(GravitasColours::border());
    g.drawRect(getLocalBounds().toFloat(), 1.5f);
}
