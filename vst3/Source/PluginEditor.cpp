#include "PluginEditor.h"

namespace
{
const juce::StringArray noteNames { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
const juce::StringArray scaleNames { "Major", "Natural Minor", "Harmonic Minor", "Pentatonic" };
const juce::StringArray styles { "Afrobeats", "Amapiano", "Trap", "Dancehall", "Gospel Trap" };
}

FunkyMelodyAudioProcessorEditor::FunkyMelodyAudioProcessorEditor(FunkyMelodyAudioProcessor& p)
    : AudioProcessorEditor(&p), processor(p)
{
    setSize(520, 420);
    heading.setText("FUNKYSOUNDSS  MELODY GEN", juce::dontSendNotification);
    heading.setFont(juce::Font(juce::FontOptions(24.0f, juce::Font::bold)));
    heading.setColour(juce::Label::textColourId, juce::Colour(0xff7dd3fc));
    addAndMakeVisible(heading);

    keyBox.addItemList(noteNames, 1);
    keyBox.setSelectedId(processor.getSelectedKey() + 1);
    keyBox.onChange = [this] { processor.setKey(keyBox.getSelectedId() - 1); };
    addAndMakeVisible(keyBox);

    scaleBox.addItemList(scaleNames, 1);
    scaleBox.setSelectedId(processor.getSelectedScale() + 1);
    scaleBox.onChange = [this] { processor.setScale(scaleBox.getSelectedId() - 1); };
    addAndMakeVisible(scaleBox);

    styleBox.addItemList(styles, 1);
    styleBox.setSelectedId(processor.getSelectedStyle() + 1);
    styleBox.onChange = [this] { processor.setStyle(styleBox.getSelectedId() - 1); };
    addAndMakeVisible(styleBox);

    autoButton.setToggleState(true, juce::dontSendNotification);
    autoButton.onClick = [this] {
        processor.setAutoDetect(autoButton.getToggleState());
        keyBox.setEnabled(!autoButton.getToggleState());
    };
    addAndMakeVisible(autoButton);
    syncButton.setToggleState(true, juce::dontSendNotification);
    syncButton.onClick = [this] { processor.setHostSync(syncButton.getToggleState()); };
    addAndMakeVisible(syncButton);

    exportButton.onClick = [this] { writeMidiAndDrag(false); };
    addAndMakeVisible(exportButton);
    dragButton.onClick = [this] { writeMidiAndDrag(true); };
    addAndMakeVisible(dragButton);

    detected.setJustificationType(juce::Justification::centredLeft);
    tempo.setJustificationType(juce::Justification::centredLeft);
    status.setJustificationType(juce::Justification::centredLeft);
    addAndMakeVisible(detected); addAndMakeVisible(tempo); addAndMakeVisible(status);
    startTimerHz(4);
}
void FunkyMelodyAudioProcessorEditor::paint(juce::Graphics& g)
{
    g.fillAll(juce::Colour(0xff111827));
    g.setColour(juce::Colour(0xff263449));
    g.drawRoundedRectangle(getLocalBounds().toFloat().reduced(8.0f), 12.0f, 1.5f);
}
void FunkyMelodyAudioProcessorEditor::resized()
{
    auto area = getLocalBounds().reduced(24);
    heading.setBounds(area.removeFromTop(48));
    area.removeFromTop(12);
    detected.setBounds(area.removeFromTop(28));
    tempo.setBounds(area.removeFromTop(24));
    area.removeFromTop(8);
    auto row = area.removeFromTop(34);
    keyBox.setBounds(row.removeFromLeft(130)); row.removeFromLeft(10);
    scaleBox.setBounds(row.removeFromLeft(190)); row.removeFromLeft(10);
    styleBox.setBounds(row);
    area.removeFromTop(12);
    autoButton.setBounds(area.removeFromTop(30));
    syncButton.setBounds(area.removeFromTop(30));
    area.removeFromTop(14);
    exportButton.setBounds(area.removeFromTop(42));
    area.removeFromTop(8);
    dragButton.setBounds(area.removeFromTop(42));
    status.setBounds(area.removeFromTop(30));
}
void FunkyMelodyAudioProcessorEditor::refreshStatus()
{
    const int k = processor.getDetectedKey();
    detected.setText(processor.isAutoDetect()
        ? (k >= 0 ? "Detected key: " + noteNames[k] + " (scale estimate shown by selected scale)" : "Detected key: listening for audio...")
        : "Manual key: " + noteNames[processor.getSelectedKey()], juce::dontSendNotification);
    tempo.setText("Host tempo: " + juce::String(processor.getHostBpm(), 1) + " BPM"
        + (processor.isHostPlaying() ? "  •  PLAYING" : "  •  STOPPED"), juce::dontSendNotification);
}
void FunkyMelodyAudioProcessorEditor::writeMidiAndDrag(bool drag)
{
    auto folder = juce::File::getSpecialLocation(juce::File::tempDirectory)
        .getChildFile("FUNKYSOUNDSS-MIDI");
    folder.createDirectory();
    lastMidiFile = folder.getChildFile("FUNKYSOUNDSS-Melody.mid");
    juce::FileOutputStream stream(lastMidiFile);
    if (!stream.openedOk()) { status.setText("Could not create MIDI file.", juce::dontSendNotification); return; }
    auto file = processor.makeMidiFile();
    file.writeTo(stream);
    stream.flush();
    if (drag)
        juce::DragAndDropContainer::performExternalDragDropOfFiles({ lastMidiFile.getFullPathName() }, false, this);
    status.setText(drag ? "Drag started. Drop the MIDI into the FL Studio Playlist." : "MIDI saved: " + lastMidiFile.getFullPathName(), juce::dontSendNotification);
}
