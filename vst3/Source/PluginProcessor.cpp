#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <cmath>

namespace
{
const std::array<std::array<float, 12>, 2> keyProfiles {{
    {{ 6.35f, 2.23f, 3.48f, 2.33f, 4.38f, 4.09f, 2.52f, 5.19f, 2.39f, 3.66f, 2.29f, 2.88f }},
    {{ 6.33f, 2.68f, 3.52f, 5.38f, 2.60f, 3.53f, 2.54f, 4.75f, 3.98f, 2.69f, 3.34f, 3.17f }}
}};
const char* scaleNames[] = { "Major", "Natural Minor", "Harmonic Minor", "Pentatonic" };
const int scaleIntervals[][7] = {
    { 0, 2, 4, 5, 7, 9, 11 },
    { 0, 2, 3, 5, 7, 8, 10 },
    { 0, 2, 3, 5, 7, 8, 11 },
    { 0, 3, 5, 7, 10, 0, 0 }
};
const int scaleLengths[] = { 7, 7, 7, 5 };
}

FunkyMelodyAudioProcessor::FunkyMelodyAudioProcessor()
    : AudioProcessor(BusesProperties()
        .withInput("Audio In", juce::AudioChannelSet::stereo(), true)
        .withOutput("Audio Out", juce::AudioChannelSet::stereo(), true))
{
}

void FunkyMelodyAudioProcessor::prepareToPlay(double sampleRate, int)
{
    currentSampleRate = sampleRate;
    analysisBuffer.setSize(1, 2048);
    analysisBuffer.clear();
    analysisWrite = 0;
    chroma.fill(0.0f);
}

bool FunkyMelodyAudioProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const
{
    const auto in = layouts.getMainInputChannelSet();
    const auto out = layouts.getMainOutputChannelSet();
    return (in == juce::AudioChannelSet::mono() || in == juce::AudioChannelSet::stereo())
        && out == in;
}

void FunkyMelodyAudioProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    if (auto* playHead = getPlayHead())
    {
        if (auto position = playHead->getPosition())
        {
            if (auto bpm = position->getBpm())
                hostBpm.store(*bpm);
            hostPlaying.store(position->getIsPlaying());
        }
    }
    if (autoDetect.load())
        analyseAudio(buffer);
    juce::ignoreUnused(midi);
}

void FunkyMelodyAudioProcessor::analyseAudio(const juce::AudioBuffer<float>& buffer)
{
    if (buffer.getNumSamples() == 0 || analysisBuffer.getNumSamples() != 2048)
        return;
    const auto* input = buffer.getReadPointer(0);
    for (int i = 0; i < buffer.getNumSamples(); ++i)
    {
        analysisBuffer.setSample(0, analysisWrite, input[i]);
        if (++analysisWrite == 2048)
        {
            analysisWrite = 0;
            auto* data = fftData.data();
            std::fill(fftData.begin(), fftData.end(), 0.0f);
            for (int n = 0; n < 2048; ++n)
                data[n] = analysisBuffer.getSample(0, n);
            window.multiplyWithWindowingTable(data, 2048);
            fft.performFrequencyOnlyForwardTransform(data);
            std::array<float, 12> frame {};
            for (int bin = 2; bin < 1024; ++bin)
            {
                const double hz = (double) bin * currentSampleRate / 2048.0;
                if (hz < 55.0 || hz > 2000.0)
                    continue;
                const int note = juce::roundToInt(69.0 + 12.0 * std::log2(hz / 440.0));
                frame[(note % 12 + 12) % 12] += data[bin];
            }
            for (int pc = 0; pc < 12; ++pc)
                chroma[(size_t) pc] = chroma[(size_t) pc] * 0.92f + frame[(size_t) pc] * 0.08f;

            float best = -1.0e9f, second = -1.0e9f;
            int bestKey = -1, bestMode = 1;
            for (int key = 0; key < 12; ++key)
                for (int mode = 0; mode < 2; ++mode)
                {
                    float score = 0.0f;
                    for (int pc = 0; pc < 12; ++pc)
                        score += chroma[(size_t) pc] * keyProfiles[(size_t) mode][(size_t) ((pc - key + 12) % 12)];
                    if (score > best) { second = best; best = score; bestKey = key; bestMode = mode; }
                    else if (score > second) second = score;
                }
            detectedKey.store(bestKey);
            detectedScale.store(bestMode);
            confidence.store(best > 0.0f ? juce::jlimit(0.0f, 1.0f, (best - second) / best) : 0.0f);
        }
    }
}

juce::MidiFile FunkyMelodyAudioProcessor::makeMidiFile() const
{
    const int key = autoDetect.load() && detectedKey.load() >= 0 ? detectedKey.load() : selectedKey.load();
    const int scale = autoDetect.load() ? juce::jlimit(0, 1, detectedScale.load()) : juce::jlimit(0, 3, selectedScale.load());
    const int style = juce::jlimit(0, 4, selectedStyle.load());
    const double bpm = hostSync.load() ? hostBpm.load() : 100.0;
    juce::MidiMessageSequence sequence;
    const int ppq = 960;
    const int bars = 4;
    const int notesPerBar = style == 1 ? 8 : (style == 2 ? 7 : 6);
    juce::Random random;
    for (int bar = 0; bar < bars; ++bar)
        for (int i = 0; i < notesPerBar; ++i)
        {
            const int degree = random.nextInt(scaleLengths[scale]);
            const int octave = random.nextBool() ? 72 : 60;
            const int note = octave + key + scaleIntervals[scale][degree];
            const double beat = (double) bar * 4.0 + (double) i * 4.0 / notesPerBar;
            const double start = beat * 60.0 / bpm;
            const double end = start + 0.16;
            sequence.addEvent(juce::MidiMessage::noteOn(1, note, (juce::uint8) 96), start);
            sequence.addEvent(juce::MidiMessage::noteOff(1, note), end);
        }
    sequence.updateMatchedPairs();
    juce::MidiFile file;
    file.setTicksPerQuarterNote(ppq);
    file.addTrack(sequence);
    return file;
}

juce::AudioProcessorEditor* FunkyMelodyAudioProcessor::createEditor()
{
    return new FunkyMelodyAudioProcessorEditor(*this);
}
void FunkyMelodyAudioProcessor::getStateInformation(juce::MemoryBlock& dest)
{
    juce::MemoryOutputStream stream(dest, true);
    stream.writeInt(selectedKey.load()); stream.writeInt(selectedScale.load());
    stream.writeInt(selectedStyle.load()); stream.writeBool(hostSync.load());
    stream.writeBool(autoDetect.load());
}
void FunkyMelodyAudioProcessor::setStateInformation(const void* data, int size)
{
    juce::MemoryInputStream stream(data, (size_t) size, false);
    selectedKey.store(stream.readInt()); selectedScale.store(stream.readInt());
    selectedStyle.store(stream.readInt()); hostSync.store(stream.readBool());
    autoDetect.store(stream.readBool());
}
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new FunkyMelodyAudioProcessor();
}
