#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include <juce_audio_processors/juce_audio_processors.h>
#include "PluginProcessor.h"
#include "PianoRoll.h"

//==============================================================================
class MIDISequencerAudioProcessorEditor  : public juce::AudioProcessorEditor,
                                           public juce::Timer
{
public:
    MIDISequencerAudioProcessorEditor (MIDISequencerAudioProcessor&);
    ~MIDISequencerAudioProcessorEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;
    void timerCallback() override;
    bool keyPressed (const juce::KeyPress& key) override;

private:
    MIDISequencerAudioProcessor& audioProcessor;
    
    PianoRoll pianoRoll;
    
    // Transport controls
    juce::TextButton playButton;
    juce::TextButton stopButton;
    juce::TextButton recordButton;
    juce::TextButton clearButton;
    
    juce::ToggleButton loopButton;
    juce::ToggleButton overdubButton;
    
    juce::Label tempoLabel;
    juce::Slider tempoSlider;
    
    juce::Label loopLengthLabel;
    juce::Slider loopLengthSlider;
    
    juce::Label midiActivityLabel;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MIDISequencerAudioProcessorEditor)
};
