# Forest City build: Linux, macOS and Windows (MinGW cross/native), one .o per src/*.cpp.
# Parallel by default: plain `make` uses all cores; `make -j` or `make JOBS=8` also work.
# Windows cross from Linux/macOS: make PLATFORM=windows -j
# Windows cross wrapper (used by CI/package scripts): make -f windows/Makefile -j

SHELL := /bin/bash

ifeq ($(origin PLATFORM),undefined)
  ifeq ($(OS),Windows_NT)
    PLATFORM := windows
  else ifeq ($(shell uname -s),Darwin)
    PLATFORM := mac
  else
    PLATFORM := linux
  endif
endif

# Jobs for the default target when the caller did not already pass -j.
JOBS ?= $(shell nproc 2>/dev/null || sysctl -n hw.ncpu 2>/dev/null || getconf _NPROCESSORS_ONLN 2>/dev/null || echo 4)

ifeq ($(PLATFORM),windows)
  # Fedora/Ubuntu cross by default; native MSYS2 (OS=Windows_NT or CROSS= CXX=g++) uses host tools.
  ifeq ($(OS),Windows_NT)
    CROSS ?=
  else
    CROSS ?= x86_64-w64-mingw32-
  endif
  ifeq ($(origin CXX),default)
    CXX := $(CROSS)g++
  endif
  WINDRES ?= $(CROSS)windres
  PKGCONF ?= $(if $(CROSS),mingw64-pkg-config,pkg-config)
  O ?= build/windows
  BIN ?= $(O)/ForestCity.exe
  CXXFLAGS ?= -O2 -march=x86-64-v2 -mtune=generic
  PKG = zlib cairo cairo-ft freetype2
  override CPPFLAGS += -D_USE_MATH_DEFINES -Iwindows/include $(shell $(PKGCONF) --cflags $(PKG))
  override CXXFLAGS += -std=c++17 -w
  WRAP = -Wl,--wrap=close,--wrap=read,--wrap=write,--wrap=rename,--wrap=usleep
  PLAT_LIBS = $(WRAP) -mwindows -Wl,--stack,16777216 -static-libgcc -static-libstdc++ $(shell $(PKGCONF) --libs $(PKG)) -lopengl32 -lgdi32 -lws2_32 -lbcrypt -lwinmm -lole32 -lavrt -lshell32 -Wl,-Bstatic -lwinpthread -Wl,-Bdynamic

  ALL_GAME_SRCS := $(wildcard src/*.cpp)
  GAME_SRCS := $(filter-out src/window_mac.cpp src/pad_mac.cpp,$(ALL_GAME_SRCS))
  PLAT_SRCS := linux/paint.cpp windows/screen.cpp windows/sound.cpp windows/posix.cpp windows/pad.cpp
  RES_OBJ = $(O)/app.o
else ifeq ($(PLATFORM),mac)
  ifeq ($(origin CXX),default)
    CXX := clang++
  endif
  O ?= build
  BIN ?= forest-city
  CXXFLAGS ?= -O2
  override CPPFLAGS += -I.
  override CXXFLAGS += -std=c++17 -w
  PLAT_LIBS = -framework Cocoa -framework OpenGL -framework CoreText -framework CoreGraphics -framework AudioToolbox -framework Security -lz

  ALL_GAME_SRCS := $(wildcard src/*.cpp)
  GAME_SRCS := $(filter-out src/window_ported.cpp,$(ALL_GAME_SRCS))
  PLAT_SRCS :=
  RES_OBJ :=
else ifeq ($(PLATFORM),linux)
  PKGCONF ?= pkg-config
  O ?= build
  BIN ?= forest-city
  ifeq ($(origin CXX),default)
    CXX := g++
  endif
  CXXFLAGS ?= -O2 -march=native
  PKG = zlib cairo cairo-ft freetype2 fontconfig alsa x11 xi xfixes xrandr egl gl
  override CPPFLAGS += -I. $(shell $(PKGCONF) --cflags $(PKG))
  override CXXFLAGS += -std=c++17 -w
  PLAT_LIBS = $(shell $(PKGCONF) --libs $(PKG)) -pthread

  ALL_GAME_SRCS := $(wildcard src/*.cpp)
  GAME_SRCS := $(filter-out src/window_mac.cpp src/pad_mac.cpp,$(ALL_GAME_SRCS))
  PLAT_SRCS := linux/paint.cpp linux/sound.cpp linux/screen.cpp linux/pad.cpp
  RES_OBJ :=
else
  $(error PLATFORM must be linux, mac or windows)
endif

# Start largest/longest translation units first so they do not form a single-threaded tail.
ifeq ($(PLATFORM),mac)
  PIN_SRCS := src/window_mac.cpp
else
  PIN_SRCS := src/window_ported.cpp
endif
SIZED_SRCS := $(shell ls -S $(GAME_SRCS) 2>/dev/null)
GAME_SRCS := $(PIN_SRCS) $(filter-out $(PIN_SRCS),$(SIZED_SRCS))

OBJ := $(patsubst %.cpp,$(O)/%.o,$(GAME_SRCS) $(PLAT_SRCS))
DEPS := $(OBJ:.o=.d)
NAMED := $(shell bash scripts/build-flags.sh)

.PHONY: all run dev clean check print-objs print-test-objs print-libs print-cxx test-objects help

.DEFAULT_GOAL := all
ifeq ($(findstring -j,$(MAKEFLAGS)),)
all:
	@$(MAKE) --no-print-directory PLATFORM=$(PLATFORM) -j$(JOBS) $(BIN)
else
all: $(BIN)
endif

$(BIN): $(OBJ) $(RES_OBJ)
	$(CXX) $(LDFLAGS) $(OBJ) $(RES_OBJ) -o $@ $(PLAT_LIBS) $(LDLIBS)

# One pattern rule for every game and platform source: .d files track header changes.
$(O)/%.o: %.cpp
	@mkdir -p $(@D)
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) $(NAMED) -MMD -MP -c $< -o $@

$(O)/app.o: windows/app.rc windows/app.manifest windows/icon.ico
	@mkdir -p $(@D)
	$(WINDRES) -Iwindows $< $@

# Non-window objects for test harnesses that supply their own main (and sometimes update.cpp).
WINDOW_OBJ := $(O)/src/window_ported.o
ifeq ($(PLATFORM),mac)
WINDOW_OBJ := $(O)/src/window_mac.o
endif
NON_WINDOW_OBJ := $(filter-out $(WINDOW_OBJ),$(OBJ))

print-objs:
	@echo $(OBJ)

print-test-objs:
	@echo $(NON_WINDOW_OBJ)

print-libs:
	@echo $(PLAT_LIBS)

print-cxx:
	@echo $(CXX)

test-objects: ## Build all non-window game and platform objects in parallel
	@$(MAKE) --no-print-directory PLATFORM=$(PLATFORM) -j$(JOBS) $(NON_WINDOW_OBJ)

run: $(BIN) ## Build and run
	./$(BIN)

# Quick, slower-running build in its own folder so dev and release can coexist.
dev: ## Quick -O1 build in $(O)/dev
	$(MAKE) --no-print-directory PLATFORM=$(PLATFORM) O=$(O)/dev BIN=$(if $(filter windows,$(PLATFORM)),$(O)/dev/forest-city.exe,$(O)/dev/forest-city) CXXFLAGS="-O1" all

clean: ## Remove built objects and binary for this PLATFORM/O
	rm -f $(OBJ) $(DEPS) $(RES_OBJ) $(BIN)

# Agent context (AGENTS.md, llm-wiki/) and include structure; python3 only, any platform.
check: ## Validate agent context and include structure
	python3 scripts/check_repo_context.py

help: ## Show targets with descriptions
	@grep -E '^[a-zA-Z0-9_-]+:.*?## .*$$' Makefile | awk 'BEGIN {FS = ":.*?## "}; {printf "  %-16s %s\n", $$1, $$2}'

-include $(DEPS)
