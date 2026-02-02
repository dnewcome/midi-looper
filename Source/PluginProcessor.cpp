#include "PluginProcessor.h"
#include "PluginEditor.h"

//==============================================================================
MIDISequencerAudioProcessor::MIDISequencerAudioProcessor()
     : AudioProcessor (BusesProperties()
                       .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                       .withOutput ("Output", juce::AudioChannelSet::stereo(), true)
                       )
{
}

MIDISequencerAudioProcessor::~MIDISequencerAudioProcessor()
{
}

//==============================================================================
const juce::String MIDISequencerAudioProcessor::getName() const
{
    return JucePlugin_Name;
}

bool MIDISequencerAudioProcessor::acceptsMidi() const
{
    return true;
}

bool MIDISequencerAudioProcessor::producesMidi() const
{
    return true;
}

bool MIDISequencerAudioProcessor::isMidiEffect() const
{
    return true;
}

double MIDISequencerAudioProcessor::getTailLengthSeconds() const
{
    return 0.0;
}

int MIDISequencerAudioProcessor::getNumPrograms()
{
    return 1;
}

int MIDISequencerAudioProcessor::getCurrentProgram()
{
    return 0;
}

void MIDISequencerAudioProcessor::setCurrentProgram (int index)
{
    juce::ignoreUnused (index);
}

const juce::String MIDISequencerAudioProcessor::getProgramName (int index)
{
    juce::ignoreUnused (index);
    return {};
}

void MIDISequencerAudioProcessor::changeProgramName (int index, const juce::String& newName)
{
    juce::ignoreUnused (index, newName);
}

//==============================================================================
void MIDISequencerAudioProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    this->sampleRate = sampleRate;
    juce::ignoreUnused (samplesPerBlock);
}

void MIDISequencerAudioProcessor::releaseResources()
{
}

bool MIDISequencerAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    return true;
}

void MIDISequencerAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer,
                                                juce::MidiBuffer& midiMessages)
{
    buffer.clear();
    
    juce::MidiBuffer outputMidi;
    
    int numSamples = buffer.getNumSamples();
    double beatsPerSample = (currentTempo / 60.0) / sampleRate;
    
    // Pass through MIDI during recording so you can hear what you're playing
    if (recording && !playing)
    {
        outputMidi = midiMessages;
    }
    
    // Track MIDI activity (counter keeps it visible for ~200ms at 44.1kHz)
    if (!midiMessages.isEmpty())
        midiActivityCounter.store(10000);  // Reset counter when MIDI received
    else if (midiActivityCounter.load() > 0)
        midiActivityCounter.fetch_sub(numSamples);  // Decay over time
    
    // Process incoming MIDI for recording
    if (recording)
    {
        // In replace mode, delete notes as the playhead passes
        if (!overdubMode)
        {
            double blockStartBeat = currentBeatPosition;
            double blockEndBeat = currentBeatPosition + (numSamples * beatsPerSample);

            // Handle loop wrap-around for replace mode
            if (looping)
            {
                blockEndBeat = std::fmod(blockEndBeat, loopLengthInBeats);
            }

            // Remove notes that start within the current block's time range
            notes.erase(
                std::remove_if(notes.begin(), notes.end(),
                    [blockStartBeat, blockEndBeat, this](const MidiNote& note) {
                        if (blockEndBeat >= blockStartBeat)
                        {
                            // Normal case: no wrap-around
                            return note.startTime >= blockStartBeat && note.startTime < blockEndBeat;
                        }
                        else
                        {
                            // Wrap-around case
                            return note.startTime >= blockStartBeat || note.startTime < blockEndBeat;
                        }
                    }),
                notes.end());
        }

        for (const auto metadata : midiMessages)
        {
            auto message = metadata.getMessage();
            double beatTime = currentBeatPosition + (metadata.samplePosition * beatsPerSample);

            // Wrap beat time to loop length if looping
            if (looping)
            {
                beatTime = std::fmod(beatTime, loopLengthInBeats);
                if (beatTime < 0) beatTime += loopLengthInBeats;
            }

            if (message.isNoteOn())
            {
                int noteNumber = message.getNoteNumber();
                juce::uint8 velocity = message.getVelocity();
                activeNotes[noteNumber] = {beatTime, velocity};
            }
            else if (message.isNoteOff())
            {
                int noteNumber = message.getNoteNumber();
                if (activeNotes.find(noteNumber) != activeNotes.end())
                {
                    auto [startTime, velocity] = activeNotes[noteNumber];
                    double length = beatTime - startTime;
                    if (length < 0 && looping) // Handle wrap-around
                    {
                        length += loopLengthInBeats;
                    }
                    if (length > 0.01) // Minimum note length
                    {
                        addNote(noteNumber, startTime, length, velocity);
                    }
                    activeNotes.erase(noteNumber);
                }
            }

            // Pass through MIDI input when recording so you can hear it
            outputMidi.addEvent(message, metadata.samplePosition);
        }
    }
    
    // Playback
    if (playing)
    {
        for (int i = 0; i < numSamples; ++i)
        {
            double beatPos = currentBeatPosition + (i * beatsPerSample);
            
            // Check if we need to loop
            if (looping && beatPos >= loopLengthInBeats)
            {
                beatPos = std::fmod(beatPos, loopLengthInBeats);
                currentBeatPosition = beatPos;
                
                // Reset for next iteration
                i = numSamples; // Exit loop after handling the wrap
                break;
            }
            
            // Play notes that start in this sample
            for (const auto& note : notes)
            {
                // Check if note starts in this sample
                double prevBeat = currentBeatPosition + ((i - 1) * beatsPerSample);
                if (note.startTime > prevBeat && note.startTime <= beatPos)
                {
                    outputMidi.addEvent(juce::MidiMessage::noteOn(1, note.noteNumber, note.velocity), i);
                }
                
                // Check if note ends in this sample
                double noteEnd = note.startTime + note.length;
                if (noteEnd > prevBeat && noteEnd <= beatPos)
                {
                    outputMidi.addEvent(juce::MidiMessage::noteOff(1, note.noteNumber, juce::uint8(0)), i);
                }
            }
        }
        
        currentBeatPosition += numSamples * beatsPerSample;
        
        if (looping && currentBeatPosition >= loopLengthInBeats)
        {
            currentBeatPosition = std::fmod(currentBeatPosition, loopLengthInBeats);
        }
    }
    else if (recording)
    {
        // When recording without playback, still advance the beat position
        currentBeatPosition += numSamples * beatsPerSample;
        
        if (looping && currentBeatPosition >= loopLengthInBeats)
        {
            currentBeatPosition = std::fmod(currentBeatPosition, loopLengthInBeats);
        }
    }
    
    midiMessages.swapWith(outputMidi);
}

//==============================================================================
bool MIDISequencerAudioProcessor::hasEditor() const
{
    return true;
}

juce::AudioProcessorEditor* MIDISequencerAudioProcessor::createEditor()
{
    return new MIDISequencerAudioProcessorEditor (*this);
}

//==============================================================================
void MIDISequencerAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    juce::ignoreUnused (destData);
}

void MIDISequencerAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    juce::ignoreUnused (data, sizeInBytes);
}

//==============================================================================
void MIDISequencerAudioProcessor::addNote(int noteNumber, double startTime, double length, juce::uint8 velocity)
{
    notes.push_back({ noteNumber, startTime, length, velocity });
}

void MIDISequencerAudioProcessor::removeNote(int index)
{
    if (index >= 0 && index < static_cast<int>(notes.size()))
    {
        notes.erase(notes.begin() + index);
    }
}

void MIDISequencerAudioProcessor::clearAllNotes()
{
    notes.clear();
}

void MIDISequencerAudioProcessor::setRecording(bool shouldRecord)
{
    if (shouldRecord && !recording)
    {
        // Starting recording - reset position to 0
        currentBeatPosition = 0.0;
    }
    
    recording = shouldRecord;
    
    if (!recording)
    {
        // Finish any active notes
        for (const auto& [noteNumber, noteData] : activeNotes)
        {
            auto [startTime, velocity] = noteData;
            double length = currentBeatPosition - startTime;
            if (length < 0 && looping) // Handle wrap-around
            {
                length += loopLengthInBeats;
            }
            if (length > 0.01)
            {
                addNote(noteNumber, startTime, length, velocity);
            }
        }
        activeNotes.clear();
    }
}

void MIDISequencerAudioProcessor::setPlaying(bool shouldPlay)
{
    playing = shouldPlay;
    if (!playing && !recording)
    {
        // Reset position when stopping (unless we're still recording)
        currentBeatPosition = 0.0;
    }
}

void MIDISequencerAudioProcessor::setLooping(bool shouldLoop)
{
    looping = shouldLoop;
}

//==============================================================================
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new MIDISequencerAudioProcessor();
}
