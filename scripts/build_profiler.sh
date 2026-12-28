#!/usr/bin/env bash
# Build a measurement version of one effect that blinks its CPU load on the LED.
#
# Usage: scripts/build_profiler.sh effects/<name>.cpp
# Output: build/profiler/<name>/profile_<name>.endl
set -euo pipefail

REPO_ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
cd "$REPO_ROOT"

if [[ $# -ne 1 || ! -f "$1" ]]; then
    echo "usage: $0 effects/<name>.cpp" >&2
    exit 1
fi

source_file="$1"
name="$(basename "$source_file" .cpp)"
out="build/profiler/${name}"
rm -rf "$out"

make TOOLCHAIN="${TOOLCHAIN:-arm-none-eabi-}" \
    BUILD_DIR="$out" \
    PATCH_NAME="profile_${name}" \
    PATCH_BIN="${out}/profile_${name}.endl" \
    SRC_CPP="${source_file} tests/profiler/cycle_profiler_patch.cpp internal/PatchCppWrapper.cpp" \
    CUSTOM_COMPILER_OPTIONS="-Wl,--wrap=_ZN5Patch11getInstanceEv"

echo "Built ${out}/profile_${name}.endl"
