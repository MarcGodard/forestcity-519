C=$(make -n -j16 GAME=0.4 O=build/x BIN=build/x/forest-city CXXFLAGS=-O0 | grep " -c gridlock.cpp" | sed 's/ -o [^ ]*//'); eval "$C -fsyntax-only"
