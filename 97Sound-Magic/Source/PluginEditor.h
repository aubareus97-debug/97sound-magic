#pragma once
#include <JuceHeader.h>
#include "PluginProcessor.h"
#include "UI/TimelineCanvas.h"

class Sound97AudioProcessorEditor : public juce::AudioProcessorEditor
{
public:
    explicit Sound97AudioProcessorEditor (Sound97AudioProcessor&);
    ~Sound97AudioProcessorEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    Sound97AudioProcessor& audioProcessor;
    TimelineCanvas canvas;

    juce::TextButton clearButton { "CLEAR" };
    juce::TextButton undoButton  { "UNDO" };
    juce::ToggleButton snapButton { "SNAP" };

    std::array<std::unique_ptr<juce::TextButton>, 6> effectButtons;
    std::array<std::unique_ptr<juce::Slider>, 6> mixSliders;

    void updateToolSelection(EffectType t);

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (Sound97AudioProcessorEditor)
};
