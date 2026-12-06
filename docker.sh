#!/usr/bin/env bash
set -euo pipefail
HERE="$(cd "$(dirname "$0")" && pwd)"
exec docker run --rm -v "$HERE":/project -w /project ghcr.io/cis547/cis547vm:release "$@"
