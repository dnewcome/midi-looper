#include "PluginProcessor.h"
#include "PluginEditor.h"

//==============================================================================
MIDISequencerAudioProcessorEditor::MIDISequencerAudioProcessorEditor (MIDISequencerAudioProcessor& p)
    : AudioProcessorEditor (&p), audioProcessor (p), pianoRoll(p)
{
    setSize (1200, 600);
    setWantsKeyboardFocus(true);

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

    // Overdub/Replace toggle
    addAndMakeVisible(overdubButton);
    overdubButton.setButtonText("Overdub");
    overdubButton.setToggleState(audioProcessor.isOverdubMode(), juce::dontSendNotification);
    overdubButton.onClick = [this]
    {
        audioProcessor.setOverdubMode(overdubButton.getToggleState());
        overdubButton.setButtonText(overdubButton.getToggleState() ? "Overdub" : "Replace");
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
    
    // MIDI activity indicator
    addAndMakeVisible(midiActivityLabel);
    midiActivityLabel.setText("MIDI: No Input", juce::dontSendNotification);
    midiActivityLabel.setJustificationType(juce::Justification::centred);
    midiActivityLabel.setColour(juce::Label::backgroundColourId, juce::Colours::darkgrey);
    midiActivityLabel.setColour(juce::Label::textColourId, juce::Colours::white);
    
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
    topRow.removeFromLeft(padding);
    overdubButton.setBounds(topRow.removeFromLeft(buttonWidth));

    transportArea.removeFromTop(padding);
    auto bottomRow = transportArea.removeFromTop(buttonHeight);
    
    tempoLabel.setBounds(bottomRow.removeFromLeft(120));
    bottomRow.removeFromLeft(5);
    tempoSlider.setBounds(bottomRow.removeFromLeft(150));
    bottomRow.removeFromLeft(20);
    
    loopLengthLabel.setBounds(bottomRow.removeFromLeft(140));
    bottomRow.removeFromLeft(5);
    loopLengthSlider.setBounds(bottomRow.removeFromLeft(150));
    
    bottomRow.removeFromLeft(20);
    midiActivityLabel.setBounds(bottomRow.removeFromLeft(150));
    
    // Piano roll takes the rest
    pianoRoll.setBounds(bounds);
}

void MIDISequencerAudioProcessorEditor::timerCallback()
{
    // Update button states
    playButton.setButtonText(audioProcessor.isPlaying() ? "Playing..." : "Play");
    recordButton.setButtonText(audioProcessor.isRecording() ? "Recording..." : "Record");

    // Update MIDI activity indicator
    if (audioProcessor.hasMidiActivity())
    {
        midiActivityLabel.setText("MIDI: Active", juce::dontSendNotification);
        midiActivityLabel.setColour(juce::Label::backgroundColourId, juce::Colours::green.darker());
    }
    else
    {
        midiActivityLabel.setText("MIDI: No Input", juce::dontSendNotification);
        midiActivityLabel.setColour(juce::Label::backgroundColourId, juce::Colours::darkgrey);
    }
}

bool MIDISequencerAudioProcessorEditor::keyPressed(const juce::KeyPress& key)
{
    if (key == juce::KeyPress::spaceKey)
    {
        if (audioProcessor.isPlaying())
        {
            // Stop playback
            audioProcessor.setPlaying(false);
            audioProcessor.setRecording(false);
        }
        else if (audioProcessor.isRecording())
        {
            // Transition from recording to playback
            audioProcessor.setRecording(false);
            audioProcessor.setPlaying(true);
        }
        else
        {
            // Start playback
            audioProcessor.setPlaying(true);
        }
        return true;
    }

    return false;
}
