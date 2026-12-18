#!/usr/bin/env bash
#
# Install the tools of the performance scripts, outside of the repository :
#   - fastchess, to play matches between engines (SPRT, strength)
#   - an openings book, so that the games of a match differ
#
# Usage : scripts/setup-tools.sh
# Tools directory : $BCE_TOOLS_DIR (default ~/.cache/better-chess-engine)

set -euo pipefail

TOOLS_DIR="${BCE_TOOLS_DIR:-${XDG_CACHE_HOME:-$HOME/.cache}/better-chess-engine}"
FASTCHESS_REF="${FASTCHESS_REF:-v1.8.3-alpha}"
BOOK_URL="https://github.com/official-stockfish/books/raw/master/UHO_Lichess_4852_v1.epd.zip"

mkdir -p "$TOOLS_DIR"

# fastchess
if [[ ! -x "$TOOLS_DIR/fastchess" ]]; then
    echo "Building fastchess $FASTCHESS_REF..."
    rm -rf "$TOOLS_DIR/fastchess-src"
    git -c advice.detachedHead=false clone --quiet --depth 1 --branch "$FASTCHESS_REF" https://github.com/Disservin/fastchess "$TOOLS_DIR/fastchess-src"
    make -C "$TOOLS_DIR/fastchess-src" -j"$(nproc)" >/dev/null
    cp "$TOOLS_DIR/fastchess-src/fastchess" "$TOOLS_DIR/fastchess"
    rm -rf "$TOOLS_DIR/fastchess-src"
fi

# Openings book (unbalanced human openings : fewer draws, matches decided sooner)
if [[ ! -f "$TOOLS_DIR/openings.epd" ]]; then
    echo "Downloading the openings book..."
    curl -sSfL "$BOOK_URL" -o "$TOOLS_DIR/openings.zip"
    unzip -p "$TOOLS_DIR/openings.zip" '*.epd' > "$TOOLS_DIR/openings.epd"
    rm "$TOOLS_DIR/openings.zip"
fi

echo "Tools ready in $TOOLS_DIR :"
echo "  fastchess    : $("$TOOLS_DIR/fastchess" --version 2>/dev/null | head -1 || echo "$FASTCHESS_REF")"
echo "  openings.epd : $(wc -l < "$TOOLS_DIR/openings.epd") positions"
