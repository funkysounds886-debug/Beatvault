#pragma once
#include <JuceHeader.h>
#include "PluginProcessor.h"

class FunkyMelodyAudioProcessorEditor : public juce::AudioProcessorEditor
{
public:
    explicit FunkyMelodyAudioProcessorEditor(FunkyMelodyAudioProcessor&);
    void paint(juce::Graphics&) override;
    void resized() override;
private:
    void refreshStatus();
    void writeMidiAndDrag(bool drag);
    FunkyMelodyAudioProcessor& processor;
    juce::ComboBox keyBox, scaleBox, styleBox;
    juce::ToggleButton autoButton { "AUTO DETECT KEY" }, syncButton { "SYNC TO FL STUDIO" };
    juce::TextButton exportButton { "EXPORT MIDI" }, dragButton { "DRAG MIDI TO PLAYLIST" };
    juce::Label heading, detected, tempo, status;
    juce::File lastMidiFile;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(FunkyMelodyAudioProcessorEditor)
};
