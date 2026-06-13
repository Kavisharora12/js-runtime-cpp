#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
mkdir -p build
g++ -std=c++14 -I include \
  src/main.cpp src/value.cpp src/lexer.cpp src/parser.cpp src/interpreter.cpp \
  -O3 -o build/jsruntime
echo "Build successful: build/jsruntime"
echo "Usage: ./build/jsruntime test.js"
