#!/bin/sh
# compiles the renderer
cd "$(dirname "$0")/.." && g++ -std=c++20 -Ofast -march=native -Wall -Wno-misleading-indentation -Wno-unused -Wno-format-truncation -o build/film src/main.cpp
