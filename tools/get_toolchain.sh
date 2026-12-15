#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 Leo Kuroshita (@kurogedelic), Hügelton Instruments
# Download JieLi's Linux toolchain (clang 4.0.1 for pi32v2) and link it as DEST/toolchain.
#   tools/get_toolchain.sh [DEST]      (default: ~/.jieli)
set -eu
DEST="${1:-$HOME/.jieli}"
URL="https://pkgman.jieliapp.com/s/linux-toolchain"
mkdir -p "$DEST"

# Download to a temporary archive first. A dropped connection must never leave a
# half-extracted toolchain that makes the next build fail in a misleading way.
ARCHIVE="$(mktemp "$DEST/.jieli-toolchain.XXXXXX.tar.xz")"
cleanup() {
    rm -f "$ARCHIVE"
}
trap cleanup EXIT HUP INT TERM

curl --fail --location --show-error \
    --connect-timeout 30 --max-time 900 \
    --retry 6 --retry-all-errors --retry-delay 3 \
    "$URL" --output "$ARCHIVE"
xz --test "$ARCHIVE"
tar -xJf "$ARCHIVE" -C "$DEST"

TC="$(find "$DEST" -maxdepth 1 -type d -name 'jieli-linux-toolchains-*' -print | sort | tail -1)"
test -n "$TC"
ln -sfn "$(basename "$TC")" "$DEST/toolchain"
echo "JIELI_TOOLCHAIN=$DEST/toolchain ($(basename "$TC"))"
