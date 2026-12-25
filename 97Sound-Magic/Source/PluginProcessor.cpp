#include "PluginProcessor.h"
#include "PluginEditor.h"

Sound97AudioProcessor::Sound97AudioProcessor()
    : AudioProcessor (BusesProperties()
                      .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                      .withOutput ("Output", juce::AudioChannelSet::stereo(), true))
{
    for (auto& peak : waveformPeaks)
        peak.store(0.0f);
    for (auto& m : effectMix)
        m.store(1.0f);
}

Sound97AudioProcessor::~Sound97AudioProcessor() {}

void Sound97AudioProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    juce::ignoreUnused(samplesPerBlock);
    sr = sampleRate > 0.0 ? sampleRate : 44100.0;
    int maxDelaySamples = static_cast<int>(sr * 2.0);
    delayBuffer.setSize(2, maxDelaySamples);
    delayBuffer.clear();
    delayWritePos = 0;
}

void Sound97AudioProcessor::releaseResources() {}

void Sound97AudioProcessor::addRegion(EffectType type, double startBeat, double endBeat)
{
    const juce::ScopedLock sl(regionsLock);
    EffectRegion r;
    r.id = nextRegionId++;
    r.type = type;
    r.startBeat = std::min(startBeat, endBeat);
    r.endBeat = std::max(startBeat, endBeat);
    r.mix = effectMix[static_cast<int>(type)].load();
    regions.push_back(r);
}

void Sound97AudioProcessor::clearRegions()
{
    const juce::ScopedLock sl(regionsLock);
    regions.clear();
}

void Sound97AudioProcessor::undoLastRegion()
{
    const juce::ScopedLock sl(regionsLock);
    if (!regions.empty())
        regions.pop_back();
}

void Sound97AudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;

    if (auto* ph = getPlayHead())
    {
        if (auto pos = ph->getPosition())
        {
            isPlaying.store(pos->getIsPlaying());
            if (auto bpm = pos->getBpm())
                currentBpm.store(*bpm);
            if (auto ppq = pos->getPpqPosition())
                currentBeat.store(std::fmod(*ppq, loopLengthBeats));
        }
    }

    const int numSamples = buffer.getNumSamples();
    const int numChannels = buffer.getNumChannels();
    double beat = currentBeat.load();
    if (beat < 0.0) beat += loopLengthBeats;

    float peak = buffer.getMagnitude(0, 0, numSamples);
    int bin = juce::jlimit(0, numWaveformBins - 1,
                           static_cast<int>((beat / loopLengthBeats) * numWaveformBins));
    waveformPeaks[bin].store(peak);

    EffectType activeEffect = EffectType::Stutter;
    bool hasActive = false;
    {
        const juce::ScopedTryLock stl(regionsLock);
        if (stl.isLocked())
        {
            for (const auto& r : regions)
            {
                if (r.containsBeat(beat))
                {
                    activeEffect = r.type;
                    hasActive = true;
                    break;
                }
            }
        }
    }

    const int bufLen = delayBuffer.getNumSamples();
    float mix = hasActive ? effectMix[static_cast<int>(activeEffect)].load() : 0.0f;

    // Delay line write + basic DSP evaluation
    int throwDelaySamples = juce::jlimit(1, bufLen - 1, static_cast<int>(sr * (60.0 / currentBpm.load()) * 0.5));
    int doublerSamplesL = juce::jlimit(1, bufLen - 1, static_cast<int>(sr * 0.016));
    int doublerSamplesR = juce::jlimit(1, bufLen - 1, static_cast<int>(sr * 0.024));

    if (!hasActive || activeEffect != EffectType::Tape)
    {
        wasTapeActive = false;
        tapeSpeed = 1.0;
    }

    for (int i = 0; i < numSamples; ++i)
    {
        for (int ch = 0; ch < std::min(numChannels, 2); ++ch)
        {
            float dry = buffer.getSample(ch, i);
            delayBuffer.setSample(ch, delayWritePos, dry);
            float wet = dry;

            if (hasActive)
            {
                switch (activeEffect)
                {
                    case EffectType::Stutter:
                    {
                        double sub = std::fmod(beat * 4.0, 1.0);
                        wet = (sub < 0.45) ? dry : 0.0f;
                        break;
                    }
                    case EffectType::Throw:
                    {
                        int rPos = (delayWritePos - throwDelaySamples + bufLen) % bufLen;
                        wet = dry + delayBuffer.getSample(ch, rPos) * 0.55f;
                        break;
                    }
                    case EffectType::Doubler:
                    {
                        int dSamp = (ch == 0) ? doublerSamplesL : doublerSamplesR;
                        int rPos = (delayWritePos - dSamp + bufLen) % bufLen;
                        wet = (dry + delayBuffer.getSample(ch, rPos)) * 0.7f;
                        break;
                    }
                    case EffectType::Tape:
                    {
                        if (!wasTapeActive)
                        {
                            tapeSpeed = 1.0;
                            wasTapeActive = true;
                        }
                        tapeSpeed = std::max(0.0, tapeSpeed - 0.00004);
                        wet = dry * static_cast<float>(tapeSpeed);
                        break;
                    }
                    case EffectType::Reverse:
                    {
                        int revPos = (delayWritePos - (i * 2) + bufLen) % bufLen;
                        wet = delayBuffer.getSample(ch, revPos);
                        break;
                    }
                    case EffectType::Demon:
                    {
                        int rPos = (delayWritePos - static_cast<int>(sr * 0.012) + bufLen) % bufLen;
                        wet = std::tanh(dry * 2.0f) * 0.6f + delayBuffer.getSample(ch, rPos) * 0.4f;
                        break;
                    }
                }
                buffer.setSample(ch, i, dry * (1.0f - mix) + wet * mix);
            }
        }
        delayWritePos = (delayWritePos + 1) % bufLen;
    }
}

juce::AudioProcessorEditor* Sound97AudioProcessor::createEditor()
{
    return new Sound97AudioProcessorEditor (*this);
}

void Sound97AudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    juce::MemoryOutputStream stream(destData, true);
    const juce::ScopedLock sl(regionsLock);
    stream.writeInt(static_cast<int>(regions.size()));
    for (const auto& r : regions)
    {
        stream.writeInt(static_cast<int>(r.type));
        stream.writeDouble(r.startBeat);
        stream.writeDouble(r.endBeat);
        stream.writeFloat(r.mix);
    }
}

void Sound97AudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    juce::MemoryInputStream stream(data, static_cast<size_t>(sizeInBytes), false);
    if (stream.getNumBytesRemaining() < 4) return;
    int count = stream.readInt();
    const juce::ScopedLock sl(regionsLock);
    regions.clear();
    for (int i = 0; i < count && stream.getNumBytesRemaining() >= 24; ++i)
    {
        EffectRegion r;
        r.id = nextRegionId++;
        r.type = static_cast<EffectType>(stream.readInt());
        r.startBeat = stream.readDouble();
        r.endBeat = stream.readDouble();
        r.mix = stream.readFloat();
        regions.push_back(r);
    }
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new Sound97AudioProcessor();
}
