#!/bin/sh
set -eu

mkdir -p build

COMPILER_FLAGS="-g -O0"
LINKER_FLAGS="-lX11"
SRC="test.cpp"
TARGET="build/test"

clang++ $COMPILER_FLAGS "$SRC" -o "$TARGET" $LINKER_FLAGS
