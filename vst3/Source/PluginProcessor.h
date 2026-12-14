#pragma once
#include <JuceHeader.h>
#include <array>
#include <atomic>

class FunkyMelodyAudioProcessor : public juce::AudioProcessor
{
public:
    FunkyMelodyAudioProcessor();
    ~FunkyMelodyAudioProcessor() override = default;

    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported(const BusesLayout& layouts) const override;
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return true; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return {}; }
    void changeProgramName(int, const juce::String&) override {}
    void getStateInformation(juce::MemoryBlock&) override;
    void setStateInformation(const void*, int) override;

    void setKey(int key) { selectedKey.store(key); }
    void setScale(int scale) { selectedScale.store(scale); }
    void setStyle(int style) { selectedStyle.store(style); }
    void setHostSync(bool enabled) { hostSync.store(enabled); }
    int getDetectedKey() const { return detectedKey.load(); }
    int getDetectedScale() const { return detectedScale.load(); }
    float getDetectionConfidence() const { return confidence.load(); }
    double getHostBpm() const { return hostBpm.load(); }
    bool isHostPlaying() const { return hostPlaying.load(); }
    bool isAutoDetect() const { return autoDetect.load(); }
    void setAutoDetect(bool enabled) { autoDetect.store(enabled); }

    juce::MidiFile makeMidiFile() const;
    int getSelectedKey() const { return selectedKey.load(); }
    int getSelectedScale() const { return selectedScale.load(); }
    int getSelectedStyle() const { return selectedStyle.load(); }
    bool getHostSync() const { return hostSync.load(); }

private:
    void analyseAudio(const juce::AudioBuffer<float>& buffer);
    std::array<float, 12> chroma {};
    std::atomic<int> selectedKey { 0 }, selectedScale { 1 }, selectedStyle { 0 };
    std::atomic<int> detectedKey { -1 }, detectedScale { 1 };
    std::atomic<float> confidence { 0.0f };
    std::atomic<double> hostBpm { 120.0 };
    std::atomic<bool> hostPlaying { false }, hostSync { true }, autoDetect { true };
    double currentSampleRate = 44100.0;
    juce::AudioBuffer<float> analysisBuffer;
    int analysisWrite = 0;
    juce::dsp::FFT fft { 11 };
    juce::dsp::WindowingFunction<float> window { 2048, juce::dsp::WindowingFunction<float>::hann };
    std::array<float, 4096> fftData {};
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(FunkyMelodyAudioProcessor)
};
