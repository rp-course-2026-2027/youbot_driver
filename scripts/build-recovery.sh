#!/usr/bin/env bash
set -euo pipefail

exec "$(dirname "$0")/build.sh" --target check_recovery
