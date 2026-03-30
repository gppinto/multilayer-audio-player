#!/bin/bash
# Automated GUI Fixes Installation Script

echo "=========================================="
echo "MP3 Player GUI - Fixes Installation"
echo "=========================================="
echo ""

# Check we're in the right directory
if [ ! -d "src" ] || [ ! -d "include" ]; then
    echo "ERROR: Please run this from your mp3player_v5 directory"
    echo "Usage: cd ~/Desktop/project/mp3player_v5 && bash apply_fixes.sh"
    exit 1
fi

echo "Current directory: $(pwd)"
echo ""

# Create backup directory
BACKUP_DIR="backup_$(date +%Y%m%d_%H%M%S)"
mkdir -p "$BACKUP_DIR"

echo "Step 1: Creating backups in $BACKUP_DIR/"
cp src/AudioPlayer.cpp "$BACKUP_DIR/" 2>/dev/null && echo "  ✓ Backed up AudioPlayer.cpp"
cp src/TrackWidget.cpp "$BACKUP_DIR/" 2>/dev/null && echo "  ✓ Backed up TrackWidget.cpp"
cp include/AudioPlayer.h "$BACKUP_DIR/" 2>/dev/null && echo "  ✓ Backed up AudioPlayer.h"
cp include/TrackWidget.h "$BACKUP_DIR/" 2>/dev/null && echo "  ✓ Backed up TrackWidget.h"
echo ""

echo "Step 2: Checking for fixed files..."
MISSING=0

FILES=(
    "AudioPlayer_fixed.cpp:src/AudioPlayer.cpp"
    "AudioPlayer_fixed.h:include/AudioPlayer.h"
    "TrackWidget_fixed.cpp:src/TrackWidget.cpp"
    "TrackWidget_fixed.h:include/TrackWidget.h"
    "OscilloscopeWidget.h:include/OscilloscopeWidget.h"
)

for entry in "${FILES[@]}"; do
    SOURCE="${entry%%:*}"
    DEST="${entry##*:}"
    
    if [ -f "$SOURCE" ] || [ -f "~/Downloads/$SOURCE" ]; then
        echo "  ✓ Found $SOURCE"
    else
        echo "  ✗ MISSING: $SOURCE"
        echo "    Please download from outputs folder"
        MISSING=$((MISSING + 1))
    fi
done

echo ""

if [ $MISSING -gt 0 ]; then
    echo "ERROR: $MISSING file(s) missing!"
    echo ""
    echo "Please download these files from the outputs folder:"
    echo "  - AudioPlayer_fixed.cpp"
    echo "  - AudioPlayer_fixed.h"
    echo "  - TrackWidget_fixed.cpp"
    echo "  - TrackWidget_fixed.h"
    echo "  - OscilloscopeWidget.h"
    echo ""
    echo "Place them in the current directory or ~/Downloads/"
    exit 1
fi

echo "Step 3: Installing fixed files..."

# Function to copy file (try current dir first, then Downloads)
copy_file() {
    SOURCE=$1
    DEST=$2
    
    if [ -f "$SOURCE" ]; then
        cp "$SOURCE" "$DEST"
        echo "  ✓ Installed $SOURCE → $DEST"
        return 0
    elif [ -f "$HOME/Downloads/$SOURCE" ]; then
        cp "$HOME/Downloads/$SOURCE" "$DEST"
        echo "  ✓ Installed ~/Downloads/$SOURCE → $DEST"
        return 0
    else
        echo "  ✗ Failed to install $SOURCE"
        return 1
    fi
}

copy_file "AudioPlayer_fixed.cpp" "src/AudioPlayer.cpp"
copy_file "AudioPlayer_fixed.h" "include/AudioPlayer.h"
copy_file "TrackWidget_fixed.cpp" "src/TrackWidget.cpp"
copy_file "TrackWidget_fixed.h" "include/TrackWidget.h"
copy_file "OscilloscopeWidget.h" "include/OscilloscopeWidget.h"

echo ""
echo "Step 4: Verifying ffplay installation..."
if command -v ffplay &> /dev/null; then
    echo "  ✓ ffplay found: $(which ffplay)"
else
    echo "  ✗ ffplay not found!"
    echo ""
    echo "Installing ffmpeg (includes ffplay)..."
    sudo apt-get update && sudo apt-get install -y ffmpeg
    
    if command -v ffplay &> /dev/null; then
        echo "  ✓ ffplay installed successfully!"
    else
        echo "  ✗ ffplay installation failed!"
        echo "    Audio playback will not work without ffplay"
    fi
fi

echo ""
echo "Step 5: Building GUI..."
echo ""

make clean
if make gui; then
    echo ""
    echo "=========================================="
    echo "SUCCESS! All fixes applied!"
    echo "=========================================="
    echo ""
    echo "🎉 Your GUI has been upgraded with:"
    echo "  ✓ Working audio playback"
    echo "  ✓ Beautiful oscilloscope visualization"
    echo "  ✓ Improved fonts and layout"
    echo "  ✓ Fixed loop checkbox"
    echo "  ✓ Better button styling"
    echo ""
    echo "Run with: ./mp3player_gui"
    echo ""
    echo "Backups saved in: $BACKUP_DIR/"
    echo ""
else
    echo ""
    echo "=========================================="
    echo "Build failed!"
    echo "=========================================="
    echo ""
    echo "Check the error messages above."
    echo "Your original files are backed up in: $BACKUP_DIR/"
    echo ""
    echo "To restore backups:"
    echo "  cp $BACKUP_DIR/* src/"
    echo "  cp $BACKUP_DIR/*.h include/"
    exit 1
fi
