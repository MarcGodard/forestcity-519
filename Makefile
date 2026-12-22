# Linux build. macOS: see README.
CXX ?= g++
CXXFLAGS ?= -O2 -march=native
PKG = cairo cairo-ft freetype2 fontconfig alsa x11 xi xfixes xrandr gl
override CXXFLAGS += -std=c++17 -w $(shell pkg-config --cflags $(PKG))
OBJ = build/gridlock.o build/paint.o build/sound.o build/screen.o

gridlock: $(OBJ)
	$(CXX) $(OBJ) -o $@ $(shell pkg-config --libs $(PKG)) -pthread
build/gridlock.o: gridlock.cpp linux/port.h linux/window.inc $(wildcard src/*) | build
	$(CXX) $(CXXFLAGS) -c $< -o $@
build/%.o: linux/%.cpp linux/port.h | build
	$(CXX) $(CXXFLAGS) -c $< -o $@
build:
	mkdir -p $@
run: gridlock
	./gridlock
clean:
	rm -f $(OBJ) gridlock
.PHONY: run clean
