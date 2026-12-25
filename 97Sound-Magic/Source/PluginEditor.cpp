#include "PluginEditor.h"

Sound97AudioProcessorEditor::Sound97AudioProcessorEditor (Sound97AudioProcessor& p)
    : AudioProcessorEditor (&p), audioProcessor (p), canvas (p)
{
    setSize (920, 480);
    addAndMakeVisible (canvas);

    clearButton.setColour (juce::TextButton::buttonColourId, juce::Colour::fromRGB (24, 38, 32));
    clearButton.onClick = [this] { audioProcessor.clearRegions(); };
    addAndMakeVisible (clearButton);

    undoButton.setColour (juce::TextButton::buttonColourId, juce::Colour::fromRGB (24, 38, 32));
    undoButton.onClick = [this] { audioProcessor.undoLastRegion(); };
    addAndMakeVisible (undoButton);

    snapButton.setToggleState (audioProcessor.snapEnabled.load(), juce::dontSendNotification);
    snapButton.onClick = [this] { audioProcessor.snapEnabled.store (snapButton.getToggleState()); };
    addAndMakeVisible (snapButton);

    for (int i = 0; i < 6; ++i)
    {
        auto type = static_cast<EffectType> (i);
        auto btn = std::make_unique<juce::TextButton> (EffectRegion::getNameForType (type));
        btn->setColour (juce::TextButton::buttonColourId, juce::Colour::fromRGB (20, 32, 27));
        btn->setColour (juce::TextButton::textColourOffId, EffectRegion::getColourForType (type));
        btn->onClick = [this, type] { updateToolSelection (type); };
        addAndMakeVisible (*btn);
        effectButtons[i] = std::move (btn);

        auto slider = std::make_unique<juce::Slider> (juce::Slider::RotaryHorizontalVerticalDrag,
                                                      juce::Slider::NoTextBox);
        slider->setRange (0.0, 1.0, 0.01);
        slider->setValue (audioProcessor.effectMix[i].load());
        slider->setColour (juce::Slider::rotarySliderFillColourId, EffectRegion::getColourForType (type));
        slider->onValueChange = [this, i, s = slider.get()]
        {
            audioProcessor.effectMix[i].store (static_cast<float> (s->getValue()));
        };
        addAndMakeVisible (*slider);
        mixSliders[i] = std::move (slider);
    }

    updateToolSelection (audioProcessor.selectedTool.load());
}

Sound97AudioProcessorEditor::~Sound97AudioProcessorEditor() {}

void Sound97AudioProcessorEditor::updateToolSelection (EffectType t)
{
    audioProcessor.selectedTool.store (t);
    for (int i = 0; i < 6; ++i)
    {
        bool active = (i == static_cast<int> (t));
        auto col = EffectRegion::getColourForType (static_cast<EffectType> (i));
        effectButtons[i]->setColour (juce::TextButton::buttonColourId,
                                     active ? col.withAlpha (0.28f) : juce::Colour::fromRGB (20, 32, 27));
    }
}

void Sound97AudioProcessorEditor::paint (juce::Graphics& g)
{
    g.fillAll (juce::Colour::fromRGB (14, 22, 19));

    g.setColour (juce::Colour::fromRGB (120, 232, 178));
    g.setFont (juce::FontOptions (22.0f, juce::Font::bold));
    g.drawText ("97 SOUND", 20, 12, 220, 34, juce::Justification::centredLeft);

    g.setColour (juce::Colour::fromRGB (34, 54, 45));
    g.drawHorizontalLine (56, 16.0f, static_cast<float> (getWidth() - 16));
}

void Sound97AudioProcessorEditor::resized()
{
    clearButton.setBounds (getWidth() - 100, 14, 80, 30);
    undoButton.setBounds  (getWidth() - 190, 14, 80, 30);
    snapButton.setBounds  (getWidth() - 280, 14, 80, 30);

    canvas.setBounds (16, 68, getWidth() - 32, 250);

    int cardW = (getWidth() - 32 - (5 * 10)) / 6;
    int y = 334;
    for (int i = 0; i < 6; ++i)
    {
        int x = 16 + i * (cardW + 10);
        effectButtons[i]->setBounds (x, y, cardW, 38);
        mixSliders[i]->setBounds (x + (cardW / 2) - 34, y + 46, 68, 68);
    }
}
