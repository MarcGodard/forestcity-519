# Windows build from the repository root: make -f windows/Makefile [-j N]
# (Cross compile with MinGW on Fedora/Ubuntu, or native MinGW/MSYS2 with CXX=g++ CROSS=.)
# Shared rules live in the top-level Makefile so Windows compiles the same parallel .o files.
PLATFORM := windows
export PLATFORM
include Makefile
