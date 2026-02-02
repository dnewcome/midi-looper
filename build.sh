#!/bin/bash

echo "Building MIDI Sequencer..."
echo "=========================="

# Create build directory
mkdir -p build
cd build

# Configure with CMake
echo "Configuring with CMake..."
cmake .. -DCMAKE_BUILD_TYPE=Release

# Build
echo "Building..."
cmake --build . --config Release -j$(nproc)

echo ""
echo "Build complete!"
echo ""
echo "Built products are in: build/MIDISequencer_artefacts/Release/"
echo ""
echo "Available formats:"
echo "  - Standalone application"
echo "  - VST3 plugin"
echo "  - AU plugin (macOS only)"
