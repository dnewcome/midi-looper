#include "PianoRoll.h"

PianoRoll::PianoRoll(MIDISequencerAudioProcessor& p)
    : processor(p)
{
    startTimerHz(30); // 30 FPS refresh for playback cursor
}

PianoRoll::~PianoRoll()
{
    stopTimer();
}

void PianoRoll::paint(juce::Graphics& g)
{
    auto bounds = getLocalBounds();
    
    // Background
    g.fillAll(juce::Colour(0xff2a2a2a));
    
    // Draw grid
    g.setColour(juce::Colour(0xff3a3a3a));
    
    // Vertical grid lines (beats)
    float totalBeats = processor.getLoopLength();
    for (float beat = 0; beat < totalBeats; beat += 1.0f)
    {
        float x = beat * pixelsPerBeat - scrollX;
        if (x >= 0 && x < bounds.getWidth())
        {
            g.drawLine(x, 0, x, static_cast<float>(bounds.getHeight()), 1.0f);
        }
    }
    
    // Draw sub-divisions (lighter)
    g.setColour(juce::Colour(0xff333333));
    for (float beat = 0; beat < totalBeats; beat += gridDivision)
    {
        float x = beat * pixelsPerBeat - scrollX;
        if (x >= 0 && x < bounds.getWidth())
        {
            g.drawLine(x, 0, x, static_cast<float>(bounds.getHeight()), 0.5f);
        }
    }
    
    // Horizontal grid lines (notes) - draw C notes in white keys pattern
    for (int note = 0; note < 128; ++note)
    {
        float y = (127 - note) * noteHeight - scrollY;
        
        // Highlight C notes
        int pitchClass = note % 12;
        if (pitchClass == 0) // C note
        {
            g.setColour(juce::Colour(0xff404040));
            g.fillRect(0.0f, y, static_cast<float>(bounds.getWidth()), noteHeight);
        }
        
        g.setColour(juce::Colour(0xff353535));
        g.drawLine(0, y, static_cast<float>(bounds.getWidth()), y, 0.5f);
    }
    
    // Draw notes
    const auto& notes = processor.getNotes();
    for (size_t i = 0; i < notes.size(); ++i)
    {
        const auto& note = notes[i];
        auto noteBounds = note.getBounds(pixelsPerBeat, noteHeight, scrollX, scrollY);
        
        if (noteBounds.getRight() >= 0 && noteBounds.getX() < bounds.getWidth() &&
            noteBounds.getBottom() >= 0 && noteBounds.getY() < bounds.getHeight())
        {
            // Note body
            bool isSelected = (static_cast<int>(i) == selectedNoteIndex);
            g.setColour(isSelected ? juce::Colour(0xff4a9eff) : juce::Colour(0xff5a8ac8));
            g.fillRect(noteBounds);
            
            // Note border
            g.setColour(isSelected ? juce::Colour(0xff6ab4ff) : juce::Colour(0xff7a9ad8));
            g.drawRect(noteBounds, 1.0f);
            
            // Velocity indicator (darker left edge)
            float velocityAlpha = note.velocity / 127.0f;
            g.setColour(juce::Colour(0xff000000).withAlpha(0.3f * velocityAlpha));
            g.fillRect(noteBounds.getX(), noteBounds.getY(), 3.0f, noteBounds.getHeight());
        }
    }
    
    // Draw playback/recording cursor
    if (processor.isPlaying() || processor.isRecording())
    {
        double beatPos = processor.getCurrentBeatPosition();
        float cursorX = static_cast<float>(beatPos * pixelsPerBeat) - scrollX;

        // Red for recording, white for playback
        g.setColour(processor.isRecording() ? juce::Colours::red.withAlpha(0.9f)
                                            : juce::Colours::white.withAlpha(0.7f));
        g.drawLine(cursorX, 0, cursorX, static_cast<float>(bounds.getHeight()), 2.0f);
    }
    
    // Draw piano keys on the left (optional, simple version)
    int pianoKeyWidth = 60;
    g.setColour(juce::Colour(0xff1a1a1a));
    g.fillRect(0, 0, pianoKeyWidth, bounds.getHeight());
    
    for (int note = 0; note < 128; ++note)
    {
        float y = (127 - note) * noteHeight - scrollY;
        int pitchClass = note % 12;
        
        // White keys
        if (pitchClass == 0 || pitchClass == 2 || pitchClass == 4 || 
            pitchClass == 5 || pitchClass == 7 || pitchClass == 9 || pitchClass == 11)
        {
            g.setColour(juce::Colours::white);
            g.fillRect(2.0f, y + 1.0f, static_cast<float>(pianoKeyWidth - 4), noteHeight - 2.0f);
            g.setColour(juce::Colours::black);
            g.drawRect(2.0f, y + 1.0f, static_cast<float>(pianoKeyWidth - 4), noteHeight - 2.0f, 1.0f);
        }
        else // Black keys
        {
            g.setColour(juce::Colour(0xff2a2a2a));
            g.fillRect(2.0f, y + 1.0f, static_cast<float>(pianoKeyWidth * 0.6f), noteHeight - 2.0f);
            g.setColour(juce::Colours::black);
            g.drawRect(2.0f, y + 1.0f, static_cast<float>(pianoKeyWidth * 0.6f), noteHeight - 2.0f, 1.0f);
        }
        
        // Note labels on C notes
        if (pitchClass == 0)
        {
            g.setColour(juce::Colours::black);
            g.setFont(9.0f);
            g.drawText("C" + juce::String(note / 12 - 1), 
                      4, static_cast<int>(y), pianoKeyWidth - 8, static_cast<int>(noteHeight),
                      juce::Justification::centredLeft, false);
        }
    }
}

void PianoRoll::resized()
{
}

void PianoRoll::mouseDown(const juce::MouseEvent& event)
{
    dragStartPos = event.position;
    
    int noteIndex = findNoteAtPosition(event.position.x, event.position.y);
    
    if (noteIndex >= 0)
    {
        selectedNoteIndex = noteIndex;
        
        // Check if clicking near the end of the note for resizing
        if (isNearNoteEnd(event.position.x, event.position.y, noteIndex))
        {
            mode = InteractionMode::Resizing;
            const auto& note = processor.getNotes()[noteIndex];
            dragStartNoteLength = note.length;
        }
        else
        {
            mode = InteractionMode::Dragging;
            const auto& note = processor.getNotes()[noteIndex];
            dragStartNoteTime = note.startTime;
        }
    }
    else
    {
        // Start drawing a new note
        mode = InteractionMode::Drawing;
        selectedNoteIndex = -1;
        
        int noteNumber = getNoteNumberAtY(event.position.y);
        double startBeat = snapToGridIfNeeded(getBeatAtX(event.position.x));
        
        processor.addNote(noteNumber, startBeat, gridDivision, 100);
        selectedNoteIndex = static_cast<int>(processor.getNotes().size()) - 1;
    }
    
    repaint();
}

void PianoRoll::mouseDrag(const juce::MouseEvent& event)
{
    if (mode == InteractionMode::Drawing && selectedNoteIndex >= 0)
    {
        auto& notes = processor.getNotes();
        auto& note = notes[selectedNoteIndex];
        
        double endBeat = snapToGridIfNeeded(getBeatAtX(event.position.x));
        note.length = juce::jmax(gridDivision, endBeat - note.startTime);
    }
    else if (mode == InteractionMode::Dragging && selectedNoteIndex >= 0)
    {
        auto& notes = processor.getNotes();
        auto& note = notes[selectedNoteIndex];
        
        float deltaX = event.position.x - dragStartPos.x;
        float deltaY = event.position.y - dragStartPos.y;
        
        double beatDelta = deltaX / pixelsPerBeat;
        int noteDelta = static_cast<int>(-deltaY / noteHeight);
        
        note.startTime = juce::jmax(0.0, snapToGridIfNeeded(dragStartNoteTime + beatDelta));
        note.noteNumber = juce::jlimit(0, 127, 
            (static_cast<int>(dragStartNoteTime * pixelsPerBeat) / static_cast<int>(noteHeight)) + noteDelta);
        
        // Recalculate note number from Y position more accurately
        note.noteNumber = getNoteNumberAtY(dragStartPos.y + deltaY);
    }
    else if (mode == InteractionMode::Resizing && selectedNoteIndex >= 0)
    {
        auto& notes = processor.getNotes();
        auto& note = notes[selectedNoteIndex];
        
        double endBeat = snapToGridIfNeeded(getBeatAtX(event.position.x));
        note.length = juce::jmax(gridDivision, endBeat - note.startTime);
    }
    
    repaint();
}

void PianoRoll::mouseUp(const juce::MouseEvent& event)
{
    juce::ignoreUnused(event);
    
    // Clean up very short notes
    if (mode == InteractionMode::Drawing && selectedNoteIndex >= 0)
    {
        const auto& note = processor.getNotes()[selectedNoteIndex];
        if (note.length < gridDivision * 0.5)
        {
            processor.removeNote(selectedNoteIndex);
            selectedNoteIndex = -1;
        }
    }
    
    mode = InteractionMode::None;
    repaint();
}

void PianoRoll::mouseWheelMove(const juce::MouseEvent& event, 
                               const juce::MouseWheelDetails& wheel)
{
    if (event.mods.isCommandDown())
    {
        // Zoom
        float zoomFactor = 1.0f + (wheel.deltaY * 2.0f);
        pixelsPerBeat *= zoomFactor;
        pixelsPerBeat = juce::jlimit(10.0f, 200.0f, pixelsPerBeat);
    }
    else if (event.mods.isShiftDown())
    {
        // Horizontal scroll
        scrollX -= wheel.deltaY * 100.0f;
        scrollX = juce::jmax(0.0f, scrollX);
    }
    else
    {
        // Vertical scroll
        scrollY -= wheel.deltaY * 100.0f;
        scrollY = juce::jlimit(0.0f, 128.0f * noteHeight - getHeight(), scrollY);
    }
    
    repaint();
}

void PianoRoll::timerCallback()
{
    if (processor.isPlaying() || processor.isRecording())
    {
        repaint();
    }
}

//==============================================================================
// Helper methods

int PianoRoll::getNoteNumberAtY(float y) const
{
    int noteNumber = 127 - static_cast<int>((y + scrollY) / noteHeight);
    return juce::jlimit(0, 127, noteNumber);
}

double PianoRoll::getBeatAtX(float x) const
{
    return (x + scrollX) / pixelsPerBeat;
}

double PianoRoll::snapToGridIfNeeded(double beat) const
{
    if (snapToGrid)
    {
        return std::round(beat / gridDivision) * gridDivision;
    }
    return beat;
}

int PianoRoll::findNoteAtPosition(float x, float y) const
{
    const auto& notes = processor.getNotes();
    
    for (int i = static_cast<int>(notes.size()) - 1; i >= 0; --i)
    {
        auto noteBounds = notes[i].getBounds(pixelsPerBeat, noteHeight, scrollX, scrollY);
        if (noteBounds.contains(x, y))
        {
            return i;
        }
    }
    
    return -1;
}

bool PianoRoll::isNearNoteEnd(float x, float y, int noteIndex) const
{
    if (noteIndex < 0 || noteIndex >= static_cast<int>(processor.getNotes().size()))
        return false;
    
    const auto& note = processor.getNotes()[noteIndex];
    auto noteBounds = note.getBounds(pixelsPerBeat, noteHeight, scrollX, scrollY);
    
    float endX = noteBounds.getRight();
    return std::abs(x - endX) < 8.0f && noteBounds.contains(x, y);
}
