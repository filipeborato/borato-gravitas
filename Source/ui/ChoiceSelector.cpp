#include "ChoiceSelector.h"

ChoiceSelector::ChoiceSelector(GravitasLookAndFeel& l, juce::AudioProcessorValueTreeState& s,
                               juce::String pid, juce::String t)
    : lnf(l), apvts(s), paramId(std::move(pid)), title(std::move(t))
{
    if (auto* choice = dynamic_cast<juce::AudioParameterChoice*>(apvts.getParameter(paramId)))
    {
        choices = choice->choices;
        current = choice->getIndex();
    }
    apvts.addParameterListener(paramId, this);
}

ChoiceSelector::~ChoiceSelector()
{
    apvts.removeParameterListener(paramId, this);
}

void ChoiceSelector::parameterChanged(const juce::String&, float)
{
    if (auto* choice = dynamic_cast<juce::AudioParameterChoice*>(apvts.getParameter(paramId)))
    {
        const int idx = choice->getIndex();
        if (idx != current)
        {
            current = idx;
            juce::MessageManager::callAsync([safe = juce::Component::SafePointer<ChoiceSelector>(this)]
            {
                if (safe != nullptr) safe->repaint();
            });
        }
    }
}

juce::Rectangle<float> ChoiceSelector::contentArea() const
{
    const float s = (float) getHeight() / 90.0f;
    return getLocalBounds().toFloat().reduced(6.0f * s).withTrimmedTop(16.0f * s);
}

juce::Rectangle<float> ChoiceSelector::segmentBounds(int index) const
{
    auto c = contentArea();
    const int n = choices.size();
    if (n <= 0) return {};
    const float gap = 4.0f;
    const float w = (c.getWidth() - gap * (n - 1)) / (float) n;
    return { c.getX() + (w + gap) * (float) index, c.getY(), w, c.getHeight() };
}

void ChoiceSelector::mouseUp(const juce::MouseEvent& e)
{
    for (int i = 0; i < choices.size(); ++i)
    {
        if (segmentBounds(i).contains(e.position))
        {
            if (auto* p = apvts.getParameter(paramId))
            {
                p->beginChangeGesture();
                p->setValueNotifyingHost(p->convertTo0to1((float) i));
                p->endChangeGesture();
            }
            current = i;
            repaint();
            return;
        }
    }
}

void ChoiceSelector::resized() {}

void ChoiceSelector::paint(juce::Graphics& g)
{
    const float s = (float) getHeight() / 90.0f;
    auto r = getLocalBounds().toFloat();

    // Panel.
    GravitasLookAndFeel::fillVerticalGradient(g, r,
        GravitasColours::panelBg(), GravitasColours::faceBottom());
    g.setColour(GravitasColours::border().withAlpha(0.8f));
    g.drawRoundedRectangle(r.reduced(1.0f), 4.0f * s, 1.0f);

    // Title strip.
    GravitasLookAndFeel::drawTrackedText(g, title,
        r.withHeight(15.0f * s).translated(0.0f, 3.0f * s),
        GravitasColours::textDim(), 9.5f * s, 2.0f * s, juce::Justification::centred);

    for (int i = 0; i < choices.size(); ++i)
    {
        auto seg = segmentBounds(i);
        const bool sel = (i == current);

        if (sel)
        {
            g.setColour(GravitasColours::amber().withAlpha(0.16f));
            g.fillRoundedRectangle(seg, 3.0f * s);
            g.setColour(GravitasColours::amber());
            g.drawRoundedRectangle(seg.reduced(0.5f * s), 3.0f * s, 1.4f * s);
        }
        else
        {
            g.setColour(GravitasColours::border().withAlpha(0.7f));
            g.drawRoundedRectangle(seg.reduced(0.5f * s), 3.0f * s, 1.0f * s);
        }

        GravitasLookAndFeel::drawTrackedText(g, choices[i].toUpperCase(), seg,
            sel ? GravitasColours::amberBright() : GravitasColours::textLabel(),
            9.0f * s, 0.4f * s, juce::Justification::centred);
    }
}
