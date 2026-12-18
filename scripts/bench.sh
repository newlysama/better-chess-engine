#!/usr/bin/env bash
#
# Measure the working tree's performance, and save it with the results of its version :
#   benchmarks/v<version>/perft.txt  : move generation (parallel perft, depth 6)
#   benchmarks/v<version>/search.txt : search at a fixed depth (single thread), and its node count signature
# The version is the project's (meson.build). Run it on a quiet machine : other programs slow it down.
#
# Usage : scripts/bench.sh
# Environment : PERFT_DEPTH (default 6), SEARCH_DEPTH (default : the engine's)

set -euo pipefail
source "$(dirname "$0")/lib.sh"

VERSION="$(project_version)"
OUT="$REPO_ROOT/benchmarks/v$VERSION"
CHESS="$(build_engine .)"

mkdir -p "$OUT"

# Machine and code the measures come from
header() {
    echo "Commit   : $(git -C "$REPO_ROOT" rev-parse --short HEAD)$(git -C "$REPO_ROOT" diff --quiet HEAD -- src || echo ' (with local changes)')"
    echo "Date     : $(date -u +%F)"
    machine_info
    echo
}

echo "Perft benchmark (depth ${PERFT_DEPTH:-6})..."
{ header; "$CHESS" --bench perft "${PERFT_DEPTH:-6}"; } > "$OUT/perft.txt"

echo "Search benchmark..."
# shellcheck disable=SC2086
{ header; "$CHESS" --bench search ${SEARCH_DEPTH:-}; } > "$OUT/search.txt"

echo
echo "Saved in benchmarks/v$VERSION :"
grep -H -E "^(Nodes/second|Total nodes)" "$OUT"/perft.txt "$OUT"/search.txt | sed "s|$OUT/||"
