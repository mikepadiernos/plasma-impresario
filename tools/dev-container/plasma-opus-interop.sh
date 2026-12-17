#!/bin/sh
# Exchange theme profiles and keymaps with Plasma Opus's own reader and writer.
#
# Usage: tools/dev-container/plasma-opus-interop.sh [build-dir] [plasma-opus-checkout] [ref]
#
# Run this on the host, not inside the development container. It copies
# src/core of the Plasma Opus checkout at ref (default origin/main) into
# build-dir with git archive, so the checkout and its working tree are only
# read. In the development container it then builds tools/interop/plasma-opus
# from that copy and runs build-dir/test_PlasmaOpusInterop against it. The
# build directory must already be configured. No Plasma Opus configuration,
# data or running instance is touched; every file is a temporary one.

set -eu

build=${1:-build}
opus=${2:-../plasma-opus}
ref=${3:-origin/main}
here=$(cd "$(dirname "$0")" && pwd)
root=$(cd "$here/../.." && pwd)
copy=$build/plasma-opus-src

rm -rf "${root:?}/$copy"
mkdir -p "$root/$copy"
git -C "$opus" archive "$ref" src/core | tar -x -C "$root/$copy"
echo "Plasma Opus $(git -C "$opus" rev-parse --short "$ref") ($ref)" >&2

"$here/run.sh" sh -c "cd /src && \
    cmake -S tools/interop/plasma-opus -B $build/plasma-opus-interop -G Ninja -DOPUS_SOURCE_DIR=/src/$copy >/dev/null && \
    cmake --build $build/plasma-opus-interop && \
    cmake --build $build --target test_PlasmaOpusInterop && \
    PLASMA_OPUS_INTEROP=/src/$build/plasma-opus-interop/plasma-opus-interop $build/test_PlasmaOpusInterop"
