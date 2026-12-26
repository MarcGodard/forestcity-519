# Linux build. macOS: see README.
CXX ?= g++
CXXFLAGS ?= -O2 -march=native
PKG = zlib cairo cairo-ft freetype2 fontconfig alsa x11 xi xfixes xrandr egl gl
override CXXFLAGS += -std=c++17 -w $(shell pkg-config --cflags $(PKG))
O = build
BIN = forest-city
OBJ = $(O)/gridlock.o $(O)/paint.o $(O)/sound.o $(O)/mic.o $(O)/screen.o $(O)/pad.o

$(BIN): $(OBJ) $(O)/libopus.a
	$(CXX) $(LDFLAGS) $(OBJ) $(O)/libopus.a -o $@ $(shell pkg-config --libs $(PKG)) -pthread
NAMED := $(shell bash scripts/build-flags.sh)
$(O)/gridlock.o: gridlock.cpp linux/port.h $(wildcard linux/*.inc) $(wildcard src/*) build/version.h | $(O)
	$(CXX) $(CXXFLAGS) $(NAMED) -c $< -o $@
$(O)/%.o: linux/%.cpp linux/port.h src/plat_pad.h | $(O)
	$(CXX) $(CXXFLAGS) -c $< -o $@
$(O)/libopus.a: scripts/opus.sh $(shell find vendor/opus -name '*.[ch]') | $(O)
	bash scripts/opus.sh $@
$(O):
	mkdir -p $@
# quick, slow-running build for looking at things; own folder so both can exist
dev:
	$(MAKE) --no-print-directory O=build/dev BIN=build/dev/forest-city CXXFLAGS="-O1 -march=native" build/dev/forest-city
run: forest-city
	./forest-city
clean:
	rm -f $(OBJ) $(O)/libopus.a forest-city
# agent context (AGENTS.md, llm-wiki/) and include structure; python3 only, any platform
check:
	python3 scripts/check_repo_context.py
.PHONY: dev run clean check
