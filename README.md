# MIDI Sequencer/Looper - JUCE Plugin

A piano roll-based MIDI sequencer, looper, and arpeggiator built with JUCE. Works as a standalone application or as a VST3/AU plugin.

## Features

### Current Implementation (v0.1)
- **Piano Roll Editor**: Full-featured piano roll with mouse-based note editing
- **Note Input**:
  - Click and drag to draw new notes
  - Click on existing notes to select and drag them around
  - Click near the end of notes to resize them
  - Grid snapping to 16th notes (configurable)
- **MIDI Recording**: Record MIDI input directly to the piano roll
- **Playback**: Play back your sequence with tempo control
- **Looping**: Set loop length and enable/disable looping
- **Transport Controls**: Play, Stop, Record, Clear
- **Visual Feedback**:
  - Piano keys on the left showing note names
  - Grid lines for beats and subdivisions
  - Playback cursor showing current position
  - Highlighted C notes for easy orientation
  - Velocity visualization on notes

### Mouse Controls
- **Left Click + Drag**: Draw new note or resize selected note end
- **Click on Note**: Select note
- **Drag Note**: Move note to different pitch/time
- **Scroll Wheel**: Vertical scroll
- **Shift + Scroll**: Horizontal scroll
- **Cmd/Ctrl + Scroll**: Zoom in/out

## Building

### Prerequisites
- CMake 3.15 or higher
- C++17 compatible compiler
- macOS: Xcode
- Windows: Visual Studio 2019 or later
- Linux: GCC or Clang

### Build Instructions

```bash
# Clone and build
mkdir build
cd build
cmake ..
cmake --build . --config Release

# On macOS, the built products will be in:
# build/MIDISequencer_artefacts/Release/

# Standalone: MIDISequencer.app
# VST3: MIDISequencer.vst3
# AU: MIDISequencer.component
```

### Installing the Plugin

**macOS:**
- VST3: Copy to `~/Library/Audio/Plug-Ins/VST3/`
- AU: Copy to `~/Library/Audio/Plug-Ins/Components/`

**Windows:**
- VST3: Copy to `C:\Program Files\Common Files\VST3\`

**Linux:**
- VST3: Copy to `~/.vst3/`

## Usage

### As Standalone Application
1. Launch the MIDISequencer standalone app
2. Connect your MIDI keyboard (if you have one)
3. Click **Record** and play notes on your keyboard
4. Click **Stop** when done
5. Press **Play** to hear your sequence back
6. Click on notes to select and edit them

### As Plugin
1. Load MIDISequencer as a MIDI effect in your DAW
2. Place it before an instrument plugin in your signal chain
3. Record MIDI or draw notes in the piano roll
4. The plugin will output the MIDI sequence to the next plugin/instrument

### Drawing Notes Manually
1. Click anywhere in the piano roll to create a note
2. Drag right to extend the note length
3. Click and drag existing notes to move them
4. Click near the right edge of a note to resize it
5. Use **Clear All** to start fresh

### Tempo and Loop Settings
- **Tempo**: Adjust BPM (40-240)
- **Loop Length**: Set loop length in beats (1-64)
- **Loop Toggle**: Enable/disable looping

## Next Steps for Development

This is a prototype foundation. Here are suggested next features to implement:

1. **Copy/Paste/Delete**
   - Keyboard shortcuts for deleting selected notes
   - Copy and paste notes
   - Select multiple notes

2. **Velocity Editing**
   - Click and drag to adjust note velocity
   - Velocity lane below piano roll

3. **Quantization**
   - Quantize recorded/drawn notes to grid
   - Adjustable grid divisions (1/4, 1/8, 1/16, 1/32)

4. **Arpeggiator Mode**
   - Different arp patterns (up, down, random, etc.)
   - Rate control
   - Gate/length control

5. **Save/Load**
   - Save sequences to file
   - Load sequences from file
   - Plugin state saving

6. **MIDI CC Support**
   - Record and edit MIDI CC data
   - Automation lanes

7. **Pattern Management**
   - Multiple patterns
   - Pattern chaining
   - Song mode

8. **UI Improvements**
   - Keyboard shortcuts
   - Undo/Redo
   - Better visual design
   - Snap to scale/key
   - Chord mode

## Technical Notes

### Architecture
- **PluginProcessor**: Handles MIDI processing, recording, and playback
- **PianoRoll**: Custom component for note visualization and editing
- **PluginEditor**: Main UI with transport controls

### MIDI Processing
- Notes are stored with beat-based timing (not sample-based)
- Timing is synchronized to the host tempo when running as a plugin
- Standalone uses internal tempo control
- Recording captures note-on/note-off events and creates notes with accurate timing

### Note Storage
- Notes stored as: `{noteNumber, startTime, length, velocity}`
- Times are in beats (quarter notes)
- All editing operations maintain beat-based precision

## License

This is a template/starting point for your own development. Modify as needed for your project.

## Troubleshooting

### No Sound in Standalone
- Make sure you've connected a MIDI keyboard or drawn notes
- Check your audio device settings in the audio device selector
- Ensure you're connected to a soft synth or have MIDI output routed

### Plugin Not Recognized in DAW
- Ensure the plugin is copied to the correct directory
- Restart your DAW after installing
- Check if your DAW supports VST3 or AU (depending on what you built)
- Some DAWs need to be told to rescan for new plugins

### Build Issues
- Make sure CMake version is 3.15+
- Ensure you have a C++17 compatible compiler
- JUCE will be automatically downloaded during CMake configuration
- If JUCE download fails, check your internet connection

## Contributing

This is a starting point for your own sequencer project. Feel free to extend it with:
- Additional editing modes
- More sophisticated quantization
- Advanced arpeggiator patterns
- Effects and modulation
- Your own creative ideas!
