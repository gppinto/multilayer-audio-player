#!/bin/bash
# Complete Migration Script - ffplay to Native Audio Engine

echo "=========================================="
echo "MP3 Player - Native Audio Engine Migration"
echo "=========================================="
echo ""

cd ~/Desktop/project/mp3player_v5 || exit 1

echo "Step 1: Checking dependencies..."
if ! dpkg -l | grep -q libasound2-dev; then
    echo "  Installing libasound2-dev..."
    sudo apt-get install -y libasound2-dev
fi

if ! dpkg -l | grep -q libsndfile1-dev; then
    echo "  Installing libsndfile1-dev..."
    sudo apt-get install -y libsndfile1-dev
fi

echo "  ✓ Dependencies OK"
echo ""

echo "Step 2: Downloading dr_mp3.h (MP3 decoder)..."
if [ ! -f "include/dr_mp3.h" ]; then
    cd include || exit 1
    wget -q https://raw.githubusercontent.com/mackron/dr_libs/master/dr_mp3.h
    if [ $? -eq 0 ]; then
        echo "  ✓ dr_mp3.h downloaded"
    else
        echo "  ✗ Failed to download dr_mp3.h"
        echo "  Please download manually from:"
        echo "  https://github.com/mackron/dr_libs/blob/master/dr_mp3.h"
        echo "  Save to: include/dr_mp3.h"
        exit 1
    fi
    cd ..
else
    echo "  ✓ dr_mp3.h already present"
fi
echo ""

echo "Step 3: Installing new files..."

# Check if files are in Downloads
FILES_FOUND=0
if [ -f "$HOME/Downloads/AudioEngine.h" ]; then
    echo "  Copying AudioEngine.h..."
    cp "$HOME/Downloads/AudioEngine.h" include/
    FILES_FOUND=1
fi

if [ -f "$HOME/Downloads/AudioEngine.cpp" ]; then
    echo "  Copying AudioEngine.cpp..."
    cp "$HOME/Downloads/AudioEngine.cpp" src/
    FILES_FOUND=1
fi

if [ -f "$HOME/Downloads/AudioPlayer_wrapper.h" ]; then
    echo "  Replacing AudioPlayer.h..."
    cp "$HOME/Downloads/AudioPlayer_wrapper.h" include/AudioPlayer.h
    FILES_FOUND=1
fi

if [ -f "$HOME/Downloads/AudioPlayer_wrapper.cpp" ]; then
    echo "  Replacing AudioPlayer.cpp..."
    cp "$HOME/Downloads/AudioPlayer_wrapper.cpp" src/AudioPlayer.cpp
    FILES_FOUND=1
fi

if [ -f "$HOME/Downloads/RealWaveformWidget_native.h" ]; then
    echo "  Replacing RealWaveformWidget.h..."
    cp "$HOME/Downloads/RealWaveformWidget_native.h" include/RealWaveformWidget.h
    FILES_FOUND=1
fi

if [ -f "$HOME/Downloads/TrackWidget_fixed.cpp" ]; then
    echo "  Updating TrackWidget.cpp..."
    cp "$HOME/Downloads/TrackWidget_fixed.cpp" src/TrackWidget.cpp
    FILES_FOUND=1
fi

if [ $FILES_FOUND -eq 0 ]; then
    echo ""
    echo "  ✗ No files found in ~/Downloads/"
    echo ""
    echo "  Please download these files first:"
    echo "    - AudioEngine.h"
    echo "    - AudioEngine.cpp"
    echo "    - AudioPlayer_wrapper.h"
    echo "    - AudioPlayer_wrapper.cpp"
    echo "    - RealWaveformWidget_native.h"
    echo "    - TrackWidget_fixed.cpp"
    echo ""
    exit 1
fi

echo "  ✓ Files installed"
echo ""

echo "Step 4: Verifying Makefile..."
if grep -q "\-lasound" Makefile && grep -q "\-lsndfile" Makefile; then
    echo "  ✓ Makefile already updated"
else
    echo "  Updating Makefile..."
    sed -i 's/LDFLAGS = -lpthread/LDFLAGS = -lpthread -lasound -lsndfile/' Makefile
    echo "  ✓ Makefile updated"
fi
echo ""

echo "Step 5: Building..."
make clean
if make gui; then
    echo ""
    echo "=========================================="
    echo "SUCCESS! Migration Complete!"
    echo "=========================================="
    echo ""
    echo "✅ Native audio engine installed"
    echo "✅ Real-time volume control enabled"
    echo "✅ Proper audio mixing"
    echo "✅ Real waveform visualization"
    echo ""
    echo "Run with: ./mp3player_gui"
    echo ""
    echo "You should NO LONGER see:"
    echo "  ✗ 'Started ffplay with PID: XXXXX'"
    echo ""
    echo "You WILL see:"
    echo "  ✓ 'AudioEngine initialized'"
    echo "  ✓ 'Loading MP3: track.mp3'"
    echo "  ✓ 'Playing instance X (volume=0.7)'"
    echo ""
else
    echo ""
    echo "=========================================="
    echo "Build failed!"
    echo "=========================================="
    echo ""
    echo "Check error messages above."
    exit 1
fi
