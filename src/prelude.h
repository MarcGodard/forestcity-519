// Platform and standard C++ headers shared by the game translation units.
// Split from the former single-file preamble in gridlock.cpp by
// tools/split_headers.py.
#pragma once
#if !defined(__APPLE__) && !defined(__linux__) && !defined(_WIN32)
#error                                                                         \
    "This build targets macOS (system frameworks), Linux (linux/) and Windows (linux/ with windows/)."
#endif

#ifndef __APPLE__
#include "../linux/port.h"
#else
#define GL_SILENCE_DEPRECATION
#include <AudioToolbox/AudioToolbox.h>
#include <CoreFoundation/CoreFoundation.h>
#include <CoreGraphics/CoreGraphics.h>
#include <CoreText/CoreText.h>
#include <OpenGL/OpenGL.h>
#include <OpenGL/gl3.h>
#include <OpenGL/gl3ext.h>
#include <Security/SecureTransport.h>
#include <mach-o/dyld.h>
#include <mach/mach_time.h>
#include <objc/message.h>
#include <objc/runtime.h>
#endif
#include <dlfcn.h>
#include <fcntl.h>
#include <pwd.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <unistd.h>

#include <algorithm>
#include <array>
#include <atomic>
#include <chrono>
#include <cmath>
#include <condition_variable>
#include <cstdarg>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <deque>
#include <functional>
#include <map>
#include <memory>
#include <mutex>
#include <queue>
#include <random>
#include <set>
#include <string>
#include <thread>
#include <unordered_map>
#include <vector>

// All three from scripts/build-flags.sh. First of all: a plain clang++ or the
// updater's test sets none. Without a version or a key the game never looks for
// another.
#ifndef GAME_VERSION
#define GAME_VERSION "dev"
#endif
#ifndef GAME_BUILD
#define GAME_BUILD "dev"
#endif
#ifndef UPDATE_KEY
#define UPDATE_KEY ""
#endif
