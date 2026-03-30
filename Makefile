# Makefile for High-Performance MP3/WAV Player (Console + GUI)

CXX = g++
CXXFLAGS = -std=c++17 -Wall -Wextra -I./include
OPTFLAGS = -O3 -march=native -flto -ffast-math -funroll-loops -DNDEBUG
LDFLAGS = -lpthread -lasound -lsndfile -ljack

# Qt5 configuration
QT5_CFLAGS = $(shell pkg-config --cflags Qt5Widgets Qt5Concurrent 2>/dev/null)
QT5_LIBS = $(shell pkg-config --libs Qt5Widgets Qt5Concurrent 2>/dev/null)
MOC = $(shell pkg-config --variable=host_bins Qt5Core 2>/dev/null)/moc

# Qt5 needs position independent code
QT5_OPTFLAGS = $(OPTFLAGS) -fPIC

# Directories
SRCDIR = src
OBJDIR = build
INCDIR = include

# Source files
CONSOLE_SOURCES = $(SRCDIR)/main.cpp $(SRCDIR)/AudioPlayer.cpp $(SRCDIR)/AudioEngine.cpp
GUI_SOURCES = $(SRCDIR)/main_gui.cpp $(SRCDIR)/AudioPlayer.cpp $(SRCDIR)/AudioEngine.cpp $(SRCDIR)/TrackWidget.cpp $(SRCDIR)/MainWindow.cpp

# Object files
CONSOLE_OBJECTS = $(patsubst $(SRCDIR)/%.cpp,$(OBJDIR)/%.o,$(CONSOLE_SOURCES))
GUI_OBJECTS = $(patsubst $(SRCDIR)/%.cpp,$(OBJDIR)/%_gui.o,$(GUI_SOURCES))

# MOC files
MOC_HEADERS = $(INCDIR)/TrackWidget.h $(INCDIR)/MainWindow.h
MOC_SOURCES = $(patsubst $(INCDIR)/%.h,$(OBJDIR)/moc_%.cpp,$(MOC_HEADERS))
MOC_OBJECTS = $(patsubst $(OBJDIR)/moc_%.cpp,$(OBJDIR)/moc_%.o,$(MOC_SOURCES))

# Targets
TARGET_CONSOLE = mp3player
TARGET_GUI = mp3player_gui

.PHONY: all console gui clean run run-gui check-qt5 both show-opts

all: console

console: $(TARGET_CONSOLE)

gui: check-qt5 $(TARGET_GUI)

check-qt5:
	@if [ -z "$(QT5_CFLAGS)" ]; then \
		echo ""; \
		echo "ERROR: Qt5 not found!"; \
		echo ""; \
		echo "Please install Qt5 development packages:"; \
		echo "  sudo apt-get install qtbase5-dev libqt5widgets5 qtbase5-dev-tools"; \
		echo ""; \
		exit 1; \
	fi
	@echo "Qt5 found - building GUI version..."

# Console version
$(TARGET_CONSOLE): $(CONSOLE_OBJECTS)
	@echo "Linking console executable..."
	$(CXX) $(CXXFLAGS) $(OPTFLAGS) -o $@ $^ $(LDFLAGS)
	@echo "Console build complete! Run with: ./$(TARGET_CONSOLE)"

$(OBJDIR)/%.o: $(SRCDIR)/%.cpp | $(OBJDIR)
	@echo "Compiling $<..."
	$(CXX) $(CXXFLAGS) $(OPTFLAGS) -c $< -o $@

# GUI version
$(TARGET_GUI): $(GUI_OBJECTS) $(MOC_OBJECTS)
	@echo "Linking GUI executable..."
	$(CXX) $(CXXFLAGS) $(QT5_OPTFLAGS) $(QT5_CFLAGS) -o $@ $^ $(LDFLAGS) $(QT5_LIBS)
	@echo "GUI build complete! Run with: ./$(TARGET_GUI)"

$(OBJDIR)/%_gui.o: $(SRCDIR)/%.cpp | $(OBJDIR)
	@echo "Compiling $< (GUI)..."
	$(CXX) $(CXXFLAGS) $(QT5_OPTFLAGS) $(QT5_CFLAGS) -c $< -o $@

# MOC generation and compilation
$(OBJDIR)/moc_%.cpp: $(INCDIR)/%.h | $(OBJDIR)
	@echo "Generating MOC for $<..."
	$(MOC) $< -o $@

$(OBJDIR)/moc_%.o: $(OBJDIR)/moc_%.cpp
	@echo "Compiling $<..."
	$(CXX) $(CXXFLAGS) $(QT5_OPTFLAGS) $(QT5_CFLAGS) -c $< -o $@

# Create build directory
$(OBJDIR):
	mkdir -p $(OBJDIR)

# Clean
clean:
	rm -rf $(OBJDIR) $(TARGET_CONSOLE) $(TARGET_GUI)
	@echo "Clean complete."

# Run targets
run: $(TARGET_CONSOLE)
	./$(TARGET_CONSOLE)

run-gui: $(TARGET_GUI)
	./$(TARGET_GUI)

# Build both versions
both: console gui

# Show optimization flags
show-opts:
	@echo "Optimization flags: $(OPTFLAGS)"
	@echo "Qt5 optimization flags: $(QT5_OPTFLAGS)"
	@echo "Compiler: $(CXX)"
	@$(CXX) --version | head -1
	@echo ""
	@echo "Qt5 flags: $(QT5_CFLAGS)"
	@echo "Qt5 libs: $(QT5_LIBS)"
