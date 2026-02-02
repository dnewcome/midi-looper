#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include <juce_audio_processors/juce_audio_processors.h>
#include "PluginProcessor.h"

//==============================================================================
class PianoRoll : public juce::Component,
                  public juce::Timer
{
public:
    PianoRoll(MIDISequencerAudioProcessor& p);
    ~PianoRoll() override;

    void paint(juce::Graphics& g) override;
    void resized() override;
    
    void mouseDown(const juce::MouseEvent& event) override;
    void mouseDrag(const juce::MouseEvent& event) override;
    void mouseUp(const juce::MouseEvent& event) override;
    void mouseWheelMove(const juce::MouseEvent& event, 
                       const juce::MouseWheelDetails& wheel) override;
    
    void timerCallback() override;

private:
    MIDISequencerAudioProcessor& processor;
    
    // View parameters
    float pixelsPerBeat = 40.0f;
    float noteHeight = 10.0f;
    float scrollX = 0.0f;
    float scrollY = 0.0f;
    
    // Interaction state
    enum class InteractionMode
    {
        None,
        Drawing,
        Dragging,
        Resizing
    };
    
    InteractionMode mode = InteractionMode::None;
    int selectedNoteIndex = -1;
    juce::Point<float> dragStartPos;
    double dragStartNoteTime = 0.0;
    double dragStartNoteLength = 0.0;
    
    // Grid snapping
    bool snapToGrid = true;
    double gridDivision = 0.25; // 16th notes
    
    // Helper methods
    int getNoteNumberAtY(float y) const;
    double getBeatAtX(float x) const;
    double snapToGridIfNeeded(double beat) const;
    int findNoteAtPosition(float x, float y) const;
    bool isNearNoteEnd(float x, float y, int noteIndex) const;
    
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PianoRoll)
};
