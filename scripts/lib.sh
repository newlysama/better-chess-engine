#!/usr/bin/env bash
#
# Shared helpers of the performance scripts (sourced, not run).

TOOLS_DIR="${BCE_TOOLS_DIR:-${XDG_CACHE_HOME:-$HOME/.cache}/better-chess-engine}"
REPO_ROOT="$(git -C "$(dirname "${BASH_SOURCE[0]}")" rev-parse --show-toplevel)"
FASTCHESS="$TOOLS_DIR/fastchess"
OPENINGS="$TOOLS_DIR/openings.epd"

# Games played at the same time : each one runs two single-threaded engines
CONCURRENCY="${CONCURRENCY:-$(( $(nproc) / 2 > 1 ? $(nproc) / 2 - 1 : 1 ))}"

export CC="${CC:-clang-19}"
export CXX="${CXX:-clang++-19}"

# Fail with a message
die() {
    echo "error: $*" >&2
    exit 1
}

# The project's version, from meson.build (e.g. 1.1.0)
project_version() {
    grep -m1 -oP "version\s*:\s*'\K[^']+" "$REPO_ROOT/meson.build"
}

# Check that the match tools are installed
require_tools() {
    [[ -x "$FASTCHESS" && -f "$OPENINGS" ]] || die "match tools missing : run scripts/setup-tools.sh first"
}

# Build a release binary of a git ref (commit, branch, tag) or of the working tree ("."), with extra meson
# options, and print its path. Refs are exported to the tools directory and built there, once per commit.
#   build_engine <ref> [meson options...]
build_engine() {
    local ref="$1"
    shift
    local options=("-Dmode=release" "$@")
    local key src build

    if [[ "$ref" == "." ]]; then
        src="$REPO_ROOT"
        key="worktree"
    else
        local commit
        commit="$(git -C "$REPO_ROOT" rev-parse --verify --quiet "$ref^{commit}")" || die "unknown git ref : $ref"
        key="${commit:0:12}"
        src="$TOOLS_DIR/src/$key"
        if [[ ! -d "$src" ]]; then
            mkdir -p "$src"
            git -C "$REPO_ROOT" archive "$commit" | tar -x -C "$src"
        fi
    fi

    build="$TOOLS_DIR/build/$key-$(echo "${options[*]}" | tr -c 'a-zA-Z0-9=\n' '_')"
    if [[ ! -f "$build/build.ninja" ]]; then
        meson setup "$build" "$src" "${options[@]}" >/dev/null || die "meson setup failed for $ref"
    fi
    ninja -C "$build" >/dev/null || die "build failed for $ref"

    echo "$build/src/main/chess"
}

# A binary path as is, or a git ref built as a UCI engine. The working tree's binary (".") is copied aside,
# so that rebuilding the working tree during a match doesn't replace it.
#   uci_engine <binary|ref>
uci_engine() {
    if [[ -x "$1" && -f "$1" ]]; then
        realpath "$1"
    elif [[ "$1" == "." ]]; then
        local binary snapshot
        binary="$(build_engine . -Duci=true)"
        snapshot="$TOOLS_DIR/snapshots/$(date +%Y%m%d-%H%M%S)-$$"
        mkdir -p "$snapshot"
        cp "$binary" "$snapshot/chess"
        echo "$snapshot/chess"
    else
        build_engine "$1" -Duci=true
    fi
}

# Description of the machine, for the results
machine_info() {
    echo "CPU      : $(lscpu | grep -m1 'Model name' | sed 's/.*:\s*//')"
    echo "Threads  : $(nproc)"
    echo "Compiler : $($CXX --version | head -1)"
    echo "OS       : $(uname -sr)"
}
