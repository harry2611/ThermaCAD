#!/usr/bin/env bash
set -euo pipefail

make
./build/thermacad --config data/configs/full_system_demo.json --output outputs/full_system_report.json --threads 4
python3 scripts/verify_report.py outputs/full_system_report.json
