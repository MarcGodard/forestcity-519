#!/bin/bash
# vmmake.sh NAME: compile into build/vm/NAME
cd /home/marc/Documents/Github/worktrees/gridlock-02-streets; mkdir -p build/vm/$1
touch src/prelude.h; make --no-print-directory -j6 O=build/vm/$1 BIN=build/vm/$1/forest-city CXXFLAGS=-O1 build/vm/$1/forest-city > build/make_$1.log 2>&1 || { grep -A6 "error" build/make_$1.log | head -${ERR:-40}; exit 1; }; echo BUILT
