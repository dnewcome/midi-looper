#include "PluginProcessor.h"
#include "PluginEditor.h"

//==============================================================================
MIDISequencerAudioProcessorEditor::MIDISequencerAudioProcessorEditor (MIDISequencerAudioProcessor& p)
    : AudioProcessorEditor (&p), audioProcessor (p), pianoRoll(p)
{
    setSize (1200, 600);
    
    // Piano roll
    addAndMakeVisible(pianoRoll);
    
    // Play button
    addAndMakeVisible(playButton);
    playButton.setButtonText("Play");
    playButton.onClick = [this]
    {
        audioProcessor.setPlaying(!audioProcessor.isPlaying());
        playButton.setButtonText(audioProcessor.isPlaying() ? "Playing..." : "Play");
    };
    
    // Stop button
    addAndMakeVisible(stopButton);
    stopButton.setButtonText("Stop");
    stopButton.onClick = [this]
    {
        audioProcessor.setPlaying(false);
        audioProcessor.setRecording(false);
        playButton.setButtonText("Play");
        recordButton.setButtonText("Record");
    };
    
    // Record button
    addAndMakeVisible(recordButton);
    recordButton.setButtonText("Record");
    recordButton.onClick = [this]
    {
        bool isRecording = !audioProcessor.isRecording();
        audioProcessor.setRecording(isRecording);
        recordButton.setButtonText(isRecording ? "Recording..." : "Record");
        
        // Auto-start playback when recording
        if (isRecording && !audioProcessor.isPlaying())
        {
            audioProcessor.setPlaying(true);
            playButton.setButtonText("Playing...");
        }
    };
    
    // Clear button
    addAndMakeVisible(clearButton);
    clearButton.setButtonText("Clear All");
    clearButton.onClick = [this]
    {
        audioProcessor.clearAllNotes();
    };
    
    // Loop button
    addAndMakeVisible(loopButton);
    loopButton.setButtonText("Loop");
    loopButton.setToggleState(audioProcessor.isLooping(), juce::dontSendNotification);
    loopButton.onClick = [this]
    {
        audioProcessor.setLooping(loopButton.getToggleState());
    };
    
    // Tempo slider
    addAndMakeVisible(tempoLabel);
    tempoLabel.setText("Tempo (BPM)", juce::dontSendNotification);
    tempoLabel.setJustificationType(juce::Justification::centredRight);
    
    addAndMakeVisible(tempoSlider);
    tempoSlider.setRange(40.0, 240.0, 1.0);
    tempoSlider.setValue(audioProcessor.getTempo(), juce::dontSendNotification);
    tempoSlider.setTextBoxStyle(juce::Slider::TextBoxLeft, false, 60, 20);
    tempoSlider.onValueChange = [this]
    {
        audioProcessor.setTempo(tempoSlider.getValue());
    };
    
    // Loop length slider
    addAndMakeVisible(loopLengthLabel);
    loopLengthLabel.setText("Loop Length (beats)", juce::dontSendNotification);
    loopLengthLabel.setJustificationType(juce::Justification::centredRight);
    
    addAndMakeVisible(loopLengthSlider);
    loopLengthSlider.setRange(1.0, 64.0, 1.0);
    loopLengthSlider.setValue(audioProcessor.getLoopLength(), juce::dontSendNotification);
    loopLengthSlider.setTextBoxStyle(juce::Slider::TextBoxLeft, false, 60, 20);
    loopLengthSlider.onValueChange = [this]
    {
        audioProcessor.setLoopLength(loopLengthSlider.getValue());
    };
    
    startTimerHz(10);
}

MIDISequencerAudioProcessorEditor::~MIDISequencerAudioProcessorEditor()
{
    stopTimer();
}

//==============================================================================
void MIDISequencerAudioProcessorEditor::paint (juce::Graphics& g)
{
    g.fillAll (getLookAndFeel().findColour (juce::ResizableWindow::backgroundColourId));
}

void MIDISequencerAudioProcessorEditor::resized()
{
    auto bounds = getLocalBounds();
    
    // Transport controls at the top
    auto transportArea = bounds.removeFromTop(80);
    transportArea.reduce(10, 10);
    
    auto buttonWidth = 100;
    auto buttonHeight = 30;
    auto padding = 10;
    
    auto topRow = transportArea.removeFromTop(buttonHeight);
    playButton.setBounds(topRow.removeFromLeft(buttonWidth));
    topRow.removeFromLeft(padding);
    stopButton.setBounds(topRow.removeFromLeft(buttonWidth));
    topRow.removeFromLeft(padding);
    recordButton.setBounds(topRow.removeFromLeft(buttonWidth));
    topRow.removeFromLeft(padding);
    clearButton.setBounds(topRow.removeFromLeft(buttonWidth));
    topRow.removeFromLeft(padding);
    loopButton.setBounds(topRow.removeFromLeft(buttonWidth));
    
    transportArea.removeFromTop(padding);
    auto bottomRow = transportArea.removeFromTop(buttonHeight);
    
    tempoLabel.setBounds(bottomRow.removeFromLeft(120));
    bottomRow.removeFromLeft(5);
    tempoSlider.setBounds(bottomRow.removeFromLeft(150));
    bottomRow.removeFromLeft(20);
    
    loopLengthLabel.setBounds(bottomRow.removeFromLeft(140));
    bottomRow.removeFromLeft(5);
    loopLengthSlider.setBounds(bottomRow.removeFromLeft(150));
    
    // Piano roll takes the rest
    pianoRoll.setBounds(bounds);
}

void MIDISequencerAudioProcessorEditor::timerCallback()
{
    // Update button states
    playButton.setButtonText(audioProcessor.isPlaying() ? "Playing..." : "Play");
    recordButton.setButtonText(audioProcessor.isRecording() ? "Recording..." : "Record");
}
