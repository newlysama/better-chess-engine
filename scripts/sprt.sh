#!/usr/bin/env bash
#
# Is a change an improvement ? Play a new version of the engine against a base one until a sequential
# probability ratio test (SPRT) decides : H1 (the new one is at least elo1 stronger) or H0 (it is not
# stronger than elo0).
#
# Usage : scripts/sprt.sh <new> <base> [elo0] [elo1]
#   <new>, <base> : UCI binaries, or git refs built as UCI engines ("." : the working tree)
#   e.g.          : scripts/sprt.sh . dev
# Environment     : TC (time control, default 10+0.1), CONCURRENCY, ROUNDS (maximum, default 20000)

set -euo pipefail
source "$(dirname "$0")/lib.sh"

[[ $# -ge 2 ]] || die "usage : scripts/sprt.sh <new> <base> [elo0] [elo1]"
require_tools

NEW="$(uci_engine "$1")"
BASE="$(uci_engine "$2")"
ELO0="${3:-0}"
ELO1="${4:-10}"
TC="${TC:-10+0.1}"

echo "SPRT [$ELO0, $ELO1] at $TC, $CONCURRENCY games at a time"
echo "  new  : $1 ($NEW)"
echo "  base : $2 ($BASE)"

"$FASTCHESS" \
    -engine cmd="$NEW" name=new \
    -engine cmd="$BASE" name=base \
    -each tc="$TC" option.Hash=16 \
    -openings file="$OPENINGS" format=epd order=random \
    -rounds "${ROUNDS:-20000}" -games 2 -repeat \
    -concurrency "$CONCURRENCY" \
    -sprt elo0="$ELO0" elo1="$ELO1" alpha=0.05 beta=0.05 \
    -recover -ratinginterval 50 \
    -config outname="$TOOLS_DIR/sprt-state.json"
