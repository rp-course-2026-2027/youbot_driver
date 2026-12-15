#!/usr/bin/env bash
set -euo pipefail

cd "$(dirname "$0")/.."
if [[ ! -x build/bin/check_motion ]]; then
    echo "Build the stand test first with ./scripts/build-motion.sh" >&2
    exit 1
fi

exec ./build/bin/check_motion
