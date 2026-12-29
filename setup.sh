#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DVECTORVERSE_GUI=ON "$@"
cmake --build build --config Release --parallel
ctest --test-dir build -C Release --output-on-failure
