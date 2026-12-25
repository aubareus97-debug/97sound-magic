#pragma once
#include <JuceHeader.h>
#include <vector>

enum class EffectType
{
    Throw = 0,
    Reverse,
    Stutter,
    Tape,
    Demon,
    Doubler
};

struct EffectRegion
{
    int id = 0;
    EffectType type = EffectType::Stutter;
    double startBeat = 0.0;
    double endBeat = 1.0;
    float mix = 1.0f;
    float curve = 0.5f;

    bool containsBeat(double beat) const
    {
        return beat >= startBeat && beat < endBeat;
    }

    static juce::Colour getColourForType(EffectType t)
    {
        switch (t)
        {
            case EffectType::Throw:   return juce::Colour::fromRGB(72, 187, 150);
            case EffectType::Reverse: return juce::Colour::fromRGB(56, 152, 220);
            case EffectType::Stutter: return juce::Colour::fromRGB(235, 195, 66);
            case EffectType::Tape:    return juce::Colour::fromRGB(224, 92, 136);
            case EffectType::Demon:   return juce::Colour::fromRGB(152, 94, 224);
            case EffectType::Doubler: return juce::Colour::fromRGB(76, 209, 128);
        }
        return juce::Colours::white;
    }

    static juce::String getNameForType(EffectType t)
    {
        switch (t)
        {
            case EffectType::Throw:   return "THROW";
            case EffectType::Reverse: return "REVERSE";
            case EffectType::Stutter: return "STUTTER";
            case EffectType::Tape:    return "TAPE";
            case EffectType::Demon:   return "DEMON";
            case EffectType::Doubler: return "DOUBLER";
        }
        return "";
    }
};
