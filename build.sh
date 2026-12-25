#!/bin/bash
# Builds all four programs with MinGW-w64.
set -e; cd "$(dirname "$0")"; X=x86_64-w64-mingw32; CXX=$(command -v $X-g++-posix || echo $X-g++); F="-std=c++17 -O2 -Wall -Wno-misleading-indentation -Wno-unused-parameter -static -s"; L="-lgdiplus -ldwmapi -lcomctl32 -lgdi32 -luser32"
for a in calc keys clicks term; do $X-windres $a.rc ${a}_res.o; done
$CXX $F -municode -mwindows calc.cpp calc_res.o -o ../Calculator.exe $L
$CXX $F -municode -mwindows keys.cpp keys_res.o -o "../67 Keyboard.exe" $L
$CXX $F -municode -mwindows clicks.cpp clicks_res.o -o "../67 Clicks.exe" $L
$CXX $F term.cpp term_res.o -o "../Terminal 67.exe"
rm -f *_res.o
