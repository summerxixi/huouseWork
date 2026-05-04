#!/usr/bin/env bash
set -euo pipefail

cd "$(dirname "$0")"

python3 gen_data.py data_1e4.txt 10000 2000 uniform
python3 gen_data.py data_1e5.txt 100000 20000 uniform
python3 gen_data.py data_1e6.txt 1000000 200000 uniform
python3 gen_data.py data_skew.txt 1000000 200000 skewed

echo "Data files generated in datas/."
