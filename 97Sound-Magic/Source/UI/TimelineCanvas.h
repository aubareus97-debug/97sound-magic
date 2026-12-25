#pragma once
#include <JuceHeader.h>
#include "../PluginProcessor.h"

class TimelineCanvas : public juce::Component, public juce::Timer
{
public:
    explicit TimelineCanvas(Sound97AudioProcessor& p) : processor(p)
    {
        startTimerHz(60);
    }

    void timerCallback() override { repaint(); }

    void paint(juce::Graphics& g) override
    {
        auto bounds = getLocalBounds().toFloat();
        g.fillAll(juce::Colour::fromRGB(11, 18, 15));

        int totalBeats = static_cast<int>(processor.loopLengthBeats);
        for (int b = 0; b <= totalBeats; ++b)
        {
            float x = (b / static_cast<float>(totalBeats)) * bounds.getWidth();
            float alpha = (b % 4 == 0) ? 0.55f : 0.18f;
            g.setColour(juce::Colour::fromRGB(72, 128, 102).withAlpha(alpha));
            g.drawVerticalLine(static_cast<int>(x), 0.0f, bounds.getHeight());
        }

        g.setColour(juce::Colour::fromRGB(58, 112, 88));
        float midY = bounds.getCentreY();
        for (int i = 0; i < Sound97AudioProcessor::numWaveformBins; ++i)
        {
            float peak = processor.waveformPeaks[i].load();
            float x = (i / static_cast<float>(Sound97AudioProcessor::numWaveformBins)) * bounds.getWidth();
            float h = peak * bounds.getHeight() * 0.44f;
            g.drawLine(x, midY - h, x, midY + h, 1.5f);
        }

        {
            const juce::ScopedLock sl(processor.regionsLock);
            for (const auto& r : processor.regions)
                drawRegionBox(g, r.type, r.startBeat, r.endBeat, 0.36f);
        }

        if (isDrawing)
            drawRegionBox(g, processor.selectedTool.load(), dragStartBeat, dragCurrentBeat, 0.62f);

        float playX = static_cast<float>(processor.currentBeat.load() / processor.loopLengthBeats) * bounds.getWidth();
        g.setColour(juce::Colour::fromRGB(130, 255, 196));
        g.drawVerticalLine(static_cast<int>(playX), 0.0f, bounds.getHeight());
    }

    void mouseDown(const juce::MouseEvent& e) override
    {
        if (e.mods.isRightButtonDown())
        {
            processor.undoLastRegion();
            return;
        }
        isDrawing = true;
        dragStartBeat = xToBeat(e.position.x);
        dragCurrentBeat = dragStartBeat;
    }

    void mouseDrag(const juce::MouseEvent& e) override
    {
        if (isDrawing)
            dragCurrentBeat = xToBeat(e.position.x);
    }

    void mouseUp(const juce::MouseEvent&) override
    {
        if (isDrawing && std::abs(dragCurrentBeat - dragStartBeat) >= 0.125)
            processor.addRegion(processor.selectedTool.load(), dragStartBeat, dragCurrentBeat);
        isDrawing = false;
    }

private:
    Sound97AudioProcessor& processor;
    bool isDrawing = false;
    double dragStartBeat = 0.0;
    double dragCurrentBeat = 0.0;

    double xToBeat(float x) const
    {
        double raw = juce::jlimit(0.0, 1.0, static_cast<double>(x / getWidth())) * processor.loopLengthBeats;
        if (processor.snapEnabled.load())
            raw = std::round(raw * 4.0) / 4.0;
        return raw;
    }

    void drawRegionBox(juce::Graphics& g, EffectType type, double startB, double endB, float alpha) const
    {
        float x1 = static_cast<float>(std::min(startB, endB) / processor.loopLengthBeats) * getWidth();
        float x2 = static_cast<float>(std::max(startB, endB) / processor.loopLengthBeats) * getWidth();
        juce::Rectangle<float> rect(x1, 6.0f, x2 - x1, static_cast<float>(getHeight()) - 12.0f);

        auto col = EffectRegion::getColourForType(type);
        g.setColour(col.withAlpha(alpha));
        g.fillRoundedRectangle(rect, 5.0f);
        g.setColour(col);
        g.drawRoundedRectangle(rect, 5.0f, 1.5f);
        g.setFont(12.0f);
        g.drawText(EffectRegion::getNameForType(type), rect.reduced(6.0f), juce::Justification::topLeft);
    }
};
