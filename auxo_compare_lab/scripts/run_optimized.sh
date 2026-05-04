#!/usr/bin/env bash
set -euo pipefail

SCRIPT_DIR=$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)
ROOT_DIR=$(cd "$SCRIPT_DIR/.." && pwd)
VERSION_DIR="$ROOT_DIR/versions/auxo_optimized"
BUILD_DIR="$VERSION_DIR/build"
RESULT_DIR="$ROOT_DIR/results/auxo_optimized"
TEST_ID="${1:-4}"
PARALLEL_FLAG="${2:-1}"

mkdir -p "$BUILD_DIR" "$RESULT_DIR"
cmake -S "$VERSION_DIR" -B "$BUILD_DIR"
cmake --build "$BUILD_DIR" -j

cd "$BUILD_DIR"
/usr/bin/time -v ./pet2_main --parallel "$PARALLEL_FLAG" --test "$TEST_ID" 2>&1 | tee "$RESULT_DIR/test_${TEST_ID}_parallel_${PARALLEL_FLAG}.log"