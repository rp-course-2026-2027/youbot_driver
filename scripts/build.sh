#!/usr/bin/env bash
set -euo pipefail

cd "$(dirname "$0")/.."
cmake -S . -B build
cmake --build build --parallel "${CMAKE_BUILD_PARALLEL_LEVEL:-4}" "$@"
