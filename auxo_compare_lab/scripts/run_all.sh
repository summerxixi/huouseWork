#!/usr/bin/env bash
set -euo pipefail

SCRIPT_DIR=$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)

"$SCRIPT_DIR/run_before.sh" 1
"$SCRIPT_DIR/run_before.sh" 3
"$SCRIPT_DIR/run_before.sh" 4
"$SCRIPT_DIR/run_optimized.sh" 1
"$SCRIPT_DIR/run_optimized.sh" 2
"$SCRIPT_DIR/run_optimized.sh" 3
"$SCRIPT_DIR/run_optimized.sh" 4
"$SCRIPT_DIR/run_other_compare.sh" 1
"$SCRIPT_DIR/run_other_compare.sh" 2
"$SCRIPT_DIR/run_other_compare.sh" 3
"$SCRIPT_DIR/run_other_compare.sh" 4