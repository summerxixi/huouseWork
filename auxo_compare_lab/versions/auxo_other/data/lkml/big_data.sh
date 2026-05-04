#!/usr/bin/env bash
set -euo pipefail

cd "$(dirname "$0")"

python3 gen_data.py data_1e8.txt 10000000 500000 uniform

echo "Generated data_1e8.txt"
