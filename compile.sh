#!/bin/sh
set -eu
mkdir -p engine
em++ native/engine.cpp -std=c++20 -O3 -ffast-math -msimd128 --use-port=libjpeg \
  -sFILESYSTEM=0 -sALLOW_MEMORY_GROWTH=1 -sMODULARIZE=1 -sEXPORT_ES6=1 \
  -sENVIRONMENT=worker -sEXPORTED_RUNTIME_METHODS=HEAPU8,ccall,UTF8ToString \
  -o engine/render.mjs
