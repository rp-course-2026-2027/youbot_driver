#!/usr/bin/env bash
set -euo pipefail

cd "$(dirname "$0")/.."
if [[ ! -x build/bin/check_recovery ]]; then
    echo "Build the monitor first with ./scripts/build-recovery.sh" >&2
    exit 1
fi

./build/bin/check_recovery 2>&1 | tee -a recovery.log
