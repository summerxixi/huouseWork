#!/usr/bin/env bash
set -euo pipefail

SCRIPT_DIR=$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)
ROOT_DIR=$(cd "$SCRIPT_DIR/.." && pwd)
VERSION_DIR="$ROOT_DIR/versions/auxo_other/Auxo"
BUILD_DIR="$VERSION_DIR/build"
BIN_DIR="$VERSION_DIR/bin"
DATA_DIR="$ROOT_DIR/shared_data"
RESULT_DIR="$ROOT_DIR/results/auxo_other_compare"
TEST_ID="${1:-4}"

mkdir -p "$BUILD_DIR" "$RESULT_DIR"
cmake -S "$VERSION_DIR" -B "$BUILD_DIR"
cmake --build "$BUILD_DIR" -j

cd "$BIN_DIR"
/usr/bin/time -v ./main \
  --compare \
  --test "$TEST_ID" \
  -dataset "$DATA_DIR/rawdata.txt" \
  -edge "$DATA_DIR/edgeQueryTest.txt" \
  -nodein "$DATA_DIR/nodeInQueryTest.txt" \
  -nodeout "$DATA_DIR/nodeOutQueryTest.txt" \
  -truth_edges "$DATA_DIR/truth_edges.txt" \
  -truth_answer "$DATA_DIR/truth_answer.txt" \
  2>&1 | tee "$RESULT_DIR/test_${TEST_ID}.log"