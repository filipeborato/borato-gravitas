#include "HeaderBarComponent.h"
#include "../PluginParameters.h"

HeaderBarComponent::HeaderBarComponent(GravitasLookAndFeel& l,
                                       juce::AudioProcessorValueTreeState& s,
                                       PresetManager& p,
                                       juce::UndoManager& u)
    : lnf(l), apvts(s), presets(p), undoManager(u)
{
    auto styleGhost = [](juce::TextButton& b)
    {
        b.setColour(juce::TextButton::buttonColourId, GravitasColours::panelBg());
        b.setColour(juce::TextButton::buttonOnColourId, GravitasColours::amber().withAlpha(0.85f));
        b.setColour(juce::TextButton::textColourOffId, GravitasColours::textLabel());
        b.setColour(juce::TextButton::textColourOnId, juce::Colours::black);
    };

    for (auto* b : { &prevPreset, &nextPreset, &abButton, &undoButton, &osButton, &bypassButton })
    {
        styleGhost(*b);
        addAndMakeVisible(*b);
    }

    bypassButton.setClickingTogglesState(true);
    bypassAtt = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(
        apvts, GravitasParams::bypass, bypassButton);

    osButton.onClick = [this] { cycleOversample(); };
    refreshOsText();

    prevPreset.onClick = [this] { presets.loadPrevious(); };
    nextPreset.onClick = [this] { presets.loadNext(); };

    // A/B compare: click switches slot; Shift+click copies current -> other.
    abButton.onClick = [this]
    {
        if (juce::ModifierKeys::getCurrentModifiers().isShiftDown())
            presets.copyCurrentToOtherSlot();
        else
            presets.toggleAB();
    };
    abButton.setTooltip("Compare A/B - click to switch slots. "
                        "Shift+click copies the current state to the other slot.");

    // Undo history: click undoes, Shift+click redoes.
    undoButton.onClick = [this]
    {
        if (juce::ModifierKeys::getCurrentModifiers().isShiftDown())
            undoManager.redo();
        else
            undoManager.undo();
    };
    undoButton.setTooltip("Undo the last parameter change. Shift+click redoes.");
    undoButton.setEnabled(false);

    osButton.setTooltip("Oversampling: Off / 2x / 4x (click to cycle)");
    bypassButton.setTooltip("Bypass all processing");

    presetName = presets.getCurrentPresetName();
    presets.addChangeListener(this);
}

void HeaderBarComponent::setUndoState(bool canUndo, bool canRedo)
{
    const bool enabled = canUndo || canRedo;
    if (undoButton.isEnabled() != enabled)
        undoButton.setEnabled(enabled);
}

HeaderBarComponent::~HeaderBarComponent()
{
    presets.removeChangeListener(this);
}

void HeaderBarComponent::changeListenerCallback(juce::ChangeBroadcaster*)
{
    presetName = presets.getCurrentPresetName();
    // Leading letter = active A/B slot.
    abButton.setButtonText(presets.isSlotB() ? "B / A" : "A / B");
    repaint();
}

void HeaderBarComponent::setGlobalGr(float grDb)
{
    if (juce::approximatelyEqual(grDb, globalGr)) return;
    globalGr = grDb;
    repaint();
}

void HeaderBarComponent::refreshOsText()
{
    if (auto* p = dynamic_cast<juce::AudioParameterChoice*>(apvts.getParameter(GravitasParams::oversample)))
        osButton.setButtonText("OS " + p->getCurrentChoiceName());
}

void HeaderBarComponent::cycleOversample()
{
    if (auto* p = dynamic_cast<juce::AudioParameterChoice*>(apvts.getParameter(GravitasParams::oversample)))
    {
        const int n = p->choices.size();
        const int next = (p->getIndex() + 1) % n;
        p->beginChangeGesture();
        p->setValueNotifyingHost(p->convertTo0to1((float) next));
        p->endChangeGesture();
        refreshOsText();
    }
}

void HeaderBarComponent::mouseDown(const juce::MouseEvent& e)
{
    if (presetNameArea.contains(e.getPosition()))
        showPresetMenu();
}

void HeaderBarComponent::showPresetMenu()
{
    const auto current = presets.getCurrentPresetName();

    juce::PopupMenu menu;
    menu.setLookAndFeel(&lnf);

    juce::Component::SafePointer<HeaderBarComponent> safe(this);

    menu.addSectionHeader("FACTORY");
    for (const auto& name : presets.getFactoryPresetNames())
        menu.addItem(name, true, name == current,
                     [safe, name] { if (safe != nullptr) safe->presets.loadFactoryPreset(name); });

    const auto userNames = presets.getUserPresetNames();
    if (! userNames.isEmpty())
    {
        menu.addSectionHeader("USER");
        for (const auto& name : userNames)
            menu.addItem(name, true, name == current,
                         [safe, name] { if (safe != nullptr) safe->presets.loadUserPreset(name); });
    }

    menu.addSeparator();
    menu.addItem("Save As...", [safe] { if (safe != nullptr) safe->promptSaveAs(); });

    if (presets.isUserPreset(current))
        menu.addItem("Delete \"" + current + "\"",
                     [safe, current] { if (safe != nullptr) safe->presets.deleteUserPreset(current); });

    menu.addItem("Open Presets Folder...", [safe]
    {
        if (safe != nullptr)
        {
            auto dir = safe->presets.getUserPresetDirectory();
            dir.createDirectory();
            dir.revealToUser();
        }
    });

    menu.showMenuAsync(juce::PopupMenu::Options()
                           .withTargetComponent(this)
                           .withTargetScreenArea(localAreaToGlobal(presetNameArea)));
}

void HeaderBarComponent::promptSaveAs()
{
    auto* window = new juce::AlertWindow("Save Preset",
                                         "Preset name:",
                                         juce::MessageBoxIconType::NoIcon,
                                         this);
    window->addTextEditor("name", presets.getCurrentPresetName());
    window->addButton("Save",   1, juce::KeyPress(juce::KeyPress::returnKey));
    window->addButton("Cancel", 0, juce::KeyPress(juce::KeyPress::escapeKey));

    juce::Component::SafePointer<HeaderBarComponent> safe(this);
    window->enterModalState(true,
        juce::ModalCallbackFunction::create([safe, window](int result)
        {
            if (result == 1 && safe != nullptr)
                safe->presets.saveCurrentAs(window->getTextEditorContents("name"));
        }),
        true /* delete when dismissed */);
}

void HeaderBarComponent::resized()
{
    const float s = (float) getHeight() / 64.0f;
    auto r = getLocalBounds().reduced(juce::roundToInt(14.0f * s), juce::roundToInt(12.0f * s));
    const int bh = r.getHeight();

    // Right cluster: GLOBAL GR readout | Bypass | OS | Undo | A/B.
    r.removeFromRight(juce::roundToInt(80.0f * s)); // GLOBAL GR readout area (painted)
    bypassButton.setBounds(r.removeFromRight(juce::roundToInt(78.0f * s)).withHeight(bh));
    r.removeFromRight(juce::roundToInt(6.0f * s));
    osButton.setBounds(r.removeFromRight(juce::roundToInt(64.0f * s)).withHeight(bh));
    r.removeFromRight(juce::roundToInt(6.0f * s));
    undoButton.setBounds(r.removeFromRight(juce::roundToInt(64.0f * s)).withHeight(bh));
    r.removeFromRight(juce::roundToInt(6.0f * s));
    abButton.setBounds(r.removeFromRight(juce::roundToInt(58.0f * s)).withHeight(bh));

    // Centre: preset chooser (fixed width, centred in remaining span).
    const int presetW = juce::roundToInt(260.0f * s);
    auto centre = juce::Rectangle<int>(getWidth() / 2 - presetW / 2, r.getY(), presetW, bh);
    prevPreset.setBounds(centre.removeFromLeft(juce::roundToInt(30.0f * s)));
    nextPreset.setBounds(centre.removeFromRight(juce::roundToInt(30.0f * s)));
    presetNameArea = centre; // middle span — painted as the (clickable) preset name
}

void HeaderBarComponent::paint(juce::Graphics& g)
{
    const float s = (float) getHeight() / 64.0f;
    auto r = getLocalBounds().toFloat();

    GravitasLookAndFeel::fillVerticalGradient(g, r,
        GravitasColours::faceTop(), GravitasColours::faceBottom());
    g.setColour(GravitasColours::border());
    g.fillRect(juce::Rectangle<float>(r.getX(), r.getBottom() - 1.4f * s, r.getWidth(), 1.4f * s));

    // --- Left: title + subtitle ---
    auto left = juce::Rectangle<float>(16.0f * s, 0.0f, 420.0f * s, r.getHeight());
    GravitasLookAndFeel::drawTrackedText(g, "BORATO GRAVITAS",
        left.withTrimmedBottom(left.getHeight() * 0.42f).withTrimmedTop(8.0f * s),
        GravitasColours::amber(), 24.0f * s, 4.0f * s, juce::Justification::bottomLeft);
    GravitasLookAndFeel::drawTrackedText(g, "MULTIBAND PARALLEL CHARACTER COMPRESSOR",
        left.withTrimmedTop(left.getHeight() * 0.60f),
        GravitasColours::textDim(), 9.0f * s, 1.6f * s, juce::Justification::topLeft);

    // --- Centre: preset name between the arrows ---
    auto presetMid = presetNameArea.toFloat();
    g.setColour(GravitasColours::panelBg());
    g.fillRoundedRectangle(presetMid.reduced(1.0f * s, 0.0f), 3.0f * s);
    g.setColour(GravitasColours::border());
    g.drawRoundedRectangle(presetMid.reduced(1.0f * s, 0.0f), 3.0f * s, 1.0f * s);
    GravitasLookAndFeel::drawTrackedText(g, presetName, presetMid,
        GravitasColours::amberBright(), 13.0f * s, 0.8f * s, juce::Justification::centred);

    // --- Right edge: GLOBAL GR readout ---
    auto grBox = juce::Rectangle<float>(r.getRight() - 84.0f * s, 0.0f, 78.0f * s, r.getHeight());
    GravitasLookAndFeel::drawTrackedText(g, "GLOBAL GR",
        grBox.withTrimmedBottom(grBox.getHeight() * 0.5f).withTrimmedTop(8.0f * s),
        GravitasColours::textFaint(), 8.5f * s, 1.4f * s, juce::Justification::bottomRight);
    GravitasLookAndFeel::drawTrackedText(g, juce::String(globalGr, 1) + " dB",
        grBox.withTrimmedTop(grBox.getHeight() * 0.46f),
        GravitasColours::amberBright(), 18.0f * s, 0.0f, juce::Justification::topRight);
}
