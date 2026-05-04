#!/usr/bin/env bash
set -euo pipefail

SCRIPT_DIR=$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)
ROOT_DIR=$(cd "$SCRIPT_DIR/.." && pwd)
VERSION_DIR="$ROOT_DIR/versions/auxo_other/Auxo"
BUILD_DIR="$VERSION_DIR/build"
BIN_DIR="$VERSION_DIR/bin"
DATASET="$ROOT_DIR/shared_data/rawdata.txt"
RESULT_DIR="$ROOT_DIR/results/auxo_other"
RESULT_FILE="$RESULT_DIR/lkml.txt"

mkdir -p "$BUILD_DIR" "$RESULT_DIR"
cmake -S "$VERSION_DIR" -B "$BUILD_DIR"
cmake --build "$BUILD_DIR" -j

cd "$BIN_DIR"
/usr/bin/time -v ./main -dataset "$DATASET" -result "$RESULT_FILE" 2>&1 | tee "$RESULT_DIR/run.log"