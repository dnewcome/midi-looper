#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_audio_devices/juce_audio_devices.h>
#include <juce_audio_utils/juce_audio_utils.h>
#include <atomic>

//==============================================================================
struct MidiNote
{
    int noteNumber;
    double startTime;  // in beats
    double length;     // in beats
    juce::uint8 velocity;
    
    juce::Rectangle<float> getBounds(float pixelsPerBeat, float noteHeight, 
                                      float scrollX, float scrollY) const
    {
        float x = static_cast<float>(startTime * pixelsPerBeat) - scrollX;
        float y = (127 - noteNumber) * noteHeight - scrollY;
        float width = static_cast<float>(length * pixelsPerBeat);
        return { x, y, width, noteHeight };
    }
};

//==============================================================================
class MIDISequencerAudioProcessor  : public juce::AudioProcessor
{
public:
    MIDISequencerAudioProcessor();
    ~MIDISequencerAudioProcessor() override;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;

    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;

    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    
    using AudioProcessor::processBlock; // Unhide the double version

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override;

    const juce::String getName() const override;

    bool acceptsMidi() const override;
    bool producesMidi() const override;
    bool isMidiEffect() const override;
    double getTailLengthSeconds() const override;

    int getNumPrograms() override;
    int getCurrentProgram() override;
    void setCurrentProgram (int index) override;
    const juce::String getProgramName (int index) override;
    void changeProgramName (int index, const juce::String& newName) override;

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    // Sequencer-specific methods
    void addNote(int noteNumber, double startTime, double length, juce::uint8 velocity);
    void removeNote(int index);
    void clearAllNotes();
    
    void setRecording(bool shouldRecord);
    bool isRecording() const { return recording; }
    
    void setPlaying(bool shouldPlay);
    bool isPlaying() const { return playing; }
    
    void setLooping(bool shouldLoop);
    bool isLooping() const { return looping; }

    void setOverdubMode(bool overdub) { overdubMode = overdub; }
    bool isOverdubMode() const { return overdubMode; }
    
    void setLoopLength(double beats) { loopLengthInBeats = beats; }
    double getLoopLength() const { return loopLengthInBeats; }
    
    void setTempo(double bpm) { currentTempo = bpm; }
    double getTempo() const { return currentTempo; }
    
    const std::vector<MidiNote>& getNotes() const { return notes; }
    std::vector<MidiNote>& getNotes() { return notes; }
    
    double getCurrentBeatPosition() const { return currentBeatPosition; }
    
    bool hasMidiActivity() const { return midiActivityCounter.load() > 0; }
    
private:
    std::vector<MidiNote> notes;
    
    bool recording = false;
    bool playing = false;
    bool looping = true;
    bool overdubMode = true;  // true = overdub, false = replace
    
    double currentTempo = 120.0;
    double loopLengthInBeats = 16.0;
    double currentBeatPosition = 0.0;
    double sampleRate = 44100.0;
    
    // For recording: noteNumber -> {startBeat, velocity}
    std::map<int, std::pair<double, juce::uint8>> activeNotes;
    
    std::atomic<int> midiActivityCounter { 0 };  // Counts down from N to show activity
    
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MIDISequencerAudioProcessor)
};
