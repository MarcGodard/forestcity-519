# Windows build with MinGW, from the root of the project: make -f windows/Makefile (Fedora: mingw64-*, MSYS2: P= CROSS=)
CROSS ?= x86_64-w64-mingw32-
CXXFLAGS ?= -O2 -march=x86-64-v2 -mtune=generic
PKGCONF ?= mingw64-pkg-config
O = build/windows
BIN = $(O)/ForestCity.exe
PKG = zlib cairo cairo-ft freetype2
F = -std=c++17 -D_USE_MATH_DEFINES -w -Iwindows/include $(shell $(PKGCONF) --cflags $(PKG))
WRAP = -Wl,--wrap=close,--wrap=read,--wrap=write,--wrap=rename,--wrap=usleep
OBJ = $(O)/gridlock.o $(O)/paint.o $(O)/screen.o $(O)/sound.o $(O)/posix.o $(O)/pad.o $(O)/app.o
$(BIN): $(OBJ)
	$(CROSS)g++ $(OBJ) -o $@ $(WRAP) -mwindows -Wl,--stack,16777216 -static-libgcc -static-libstdc++ $(shell $(PKGCONF) --libs $(PKG)) -lopengl32 -lgdi32 -lws2_32 -lbcrypt -lwinmm -lole32 -lavrt -lshell32 -Wl,-Bstatic -lwinpthread -Wl,-Bdynamic
NAMED := $(shell bash scripts/build-flags.sh)
# -mbig-obj: with -g1 the one big file has more than the 32,768 sections a plain object may hold
$(O)/gridlock.o: gridlock.cpp build/version.h $(wildcard src/*) $(wildcard linux/*.inc) linux/port.h windows/gl.h $(wildcard windows/include/*.h)
	@mkdir -p $(O)
	$(CROSS)g++ $(CXXFLAGS) $(F) $(NAMED) -Wa,-mbig-obj -c $< -o $@
$(O)/paint.o: linux/paint.cpp linux/port.h
	@mkdir -p $(O)
	$(CROSS)g++ $(CXXFLAGS) $(F) -c $< -o $@
$(O)/app.o: windows/app.rc windows/app.manifest windows/icon.ico
	@mkdir -p $(O)
	$(CROSS)windres -Iwindows $< $@
$(O)/%.o: windows/%.cpp linux/port.h windows/gl.h src/plat_pad.h windows/pad_hid.h
	@mkdir -p $(O)
	$(CROSS)g++ $(CXXFLAGS) -std=c++17 -w -c $< -o $@
