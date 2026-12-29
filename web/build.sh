#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
mkdir -p build/site
em++ -std=c++17 -O3 -Isrc src/Experiment.cpp src/PhysicsEngine.cpp src/Impact.cpp \
  web/bindings.cpp -lembind -sMODULARIZE=1 -sEXPORT_ES6=1 -sENVIRONMENT=web \
  -sSINGLE_FILE=1 -o build/site/physics.mjs
cp web/{engine.js,lab.js,index.html,style.css} build/site/
python3 web/pack.py
