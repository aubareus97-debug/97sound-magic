#pragma once
#include <JuceHeader.h>
#include "DSP/EffectRegion.h"
#include <array>
#include <atomic>

class Sound97AudioProcessor : public juce::AudioProcessor
{
public:
    Sound97AudioProcessor();
    ~Sound97AudioProcessor() override;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    // Shared state with UI
    std::vector<EffectRegion> regions;
    juce::CriticalSection regionsLock;

    std::atomic<double> currentBeat { 0.0 };
    std::atomic<double> currentBpm { 120.0 };
    std::atomic<bool> isPlaying { false };
    std::atomic<EffectType> selectedTool { EffectType::Stutter };
    std::atomic<bool> snapEnabled { true };

    std::array<std::atomic<float>, 6> effectMix {};

    static constexpr int numWaveformBins = 512;
    std::array<std::atomic<float>, numWaveformBins> waveformPeaks {};
    double loopLengthBeats = 16.0;

    void addRegion(EffectType type, double startBeat, double endBeat);
    void clearRegions();
    void undoLastRegion();

private:
    int nextRegionId = 1;
    double sr = 44100.0;

    // Simple delay/doubler buffer
    juce::AudioBuffer<float> delayBuffer;
    int delayWritePos = 0;

    // Tape stop state
    double tapeSpeed = 1.0;
    bool wasTapeActive = false;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (Sound97AudioProcessor)
};
