#!/usr/bin/env bash
#
# How strong is the engine ? Play it against Stockfish limited to several Elo levels (UCI_Elo), and print
# its score against each one, as markdown. Not a human rating : a rough measure, to compare versions.
#
# Usage : scripts/strength.sh <engine> [elo...]
#   <engine> : a UCI binary, or a git ref built as a UCI engine ("." : the working tree)
#   e.g.     : scripts/strength.sh . 1600 1900 2200
# Environment : TC (default 10+0.1), GAMES (per level, default 100), CONCURRENCY, STOCKFISH (default stockfish),
#               ENGINE_OPTIONS (fastchess options of the engine, e.g. "option.Level=hard")

set -euo pipefail
source "$(dirname "$0")/lib.sh"

[[ $# -ge 1 ]] || die "usage : scripts/strength.sh <engine> [elo...]"
require_tools

NAME="$1"
ENGINE="$(uci_engine "$1")"
shift
LEVELS=("${@:-1600 1900 2200 2500}")
read -r -a LEVELS <<< "${LEVELS[*]}"
STOCKFISH="$(command -v "${STOCKFISH:-stockfish}")" || die "stockfish not found (set STOCKFISH)"
TC="${TC:-10+0.1}"
GAMES="${GAMES:-100}"

if [[ "$NAME" == "." ]]; then
    COMMIT="$(git -C "$REPO_ROOT" rev-parse --short HEAD) (working tree)"
elif [[ -f "$NAME" ]]; then
    COMMIT="unknown (binary $NAME)"
else
    COMMIT="$(git -C "$REPO_ROOT" rev-parse --short "$NAME^{commit}") ($NAME)"
fi

echo "# Strength of $NAME"
echo
echo '```'
echo "Commit   : $COMMIT"
echo "Date     : $(date -u +%F)"
machine_info
echo '```'
echo
echo "- Engine   : $NAME"
echo "- Opponent : $("$STOCKFISH" <<< quit | head -1)"
echo "- Options  : ${ENGINE_OPTIONS:-none}"
echo "- Games    : $GAMES per level, at $TC"
echo
echo "| Stockfish UCI_Elo | Games | Wins | Draws | Losses | Score |"
echo "|---|---|---|---|---|---|"

for elo in "${LEVELS[@]}"; do
    pgn="$(mktemp)"
    "$FASTCHESS" \
        -engine cmd="$ENGINE" name=engine ${ENGINE_OPTIONS:-} \
        -engine cmd="$STOCKFISH" name="stockfish-$elo" option.UCI_LimitStrength=true option.UCI_Elo="$elo" \
        -each tc="$TC" option.Hash=16 option.Threads=1 \
        -openings file="$OPENINGS" format=epd order=random \
        -rounds "$(( GAMES / 2 ))" -games 2 -repeat \
        -concurrency "$CONCURRENCY" -recover \
        -pgnout file="$pgn" \
        -config outname="$TOOLS_DIR/strength-state.json" >/dev/null

    # Results from the engine's side
    read -r wins draws losses < <(awk '
        /^\[White "/ { white = $2 }
        /^\[Result "/ {
            r = $2; gsub(/"|\]/, "", r)
            if (r == "1/2-1/2") d++
            else if ((r == "1-0") == (white == "\"engine\"]")) w++
            else l++
        }
        END { print w + 0, d + 0, l + 0 }' "$pgn")
    rm -f "$pgn"

    total=$(( wins + draws + losses ))
    score=$(awk -v w="$wins" -v d="$draws" -v t="$total" 'BEGIN { printf "%.0f%%", t ? (w + d / 2) * 100 / t : 0 }')
    echo "| $elo | $total | $wins | $draws | $losses | $score |"
done
