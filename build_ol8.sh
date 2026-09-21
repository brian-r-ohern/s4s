#!/bin/sh
# SPDX-License-Identifier: Apache-2.0
set -eu

ROOT=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
BUILD=${S4S_BUILD_DIR:-"$ROOT/build/cpp-ol8"}
DISTRO=0
MAKE_GOLD=0
if [ "$#" -gt 1 ] || { [ "$#" -eq 1 ] && [ "$1" != "--distro" ] && [ "$1" != "--make-gold" ]; }; then
  echo "Usage: $0 [--distro|--make-gold]" >&2
  exit 2
fi
if [ "$#" -eq 1 ] && [ "$1" = "--distro" ]; then DISTRO=1; fi
if [ "$#" -eq 1 ] && [ "$1" = "--make-gold" ]; then MAKE_GOLD=1; fi
if [ "$DISTRO" -eq 1 ] || [ "$MAKE_GOLD" -eq 1 ]; then BUILD_TYPE=Release; else BUILD_TYPE=RelWithDebInfo; fi

require() { command -v "$1" >/dev/null 2>&1 || { echo "ERROR: $1 is required." >&2; exit 2; }; }
require cmake
require c++
require ctest

echo "Build environment:"
cmake --version | sed -n '1p'
c++ --version | sed -n '1p'

if ! printf '%s\n' \
  '#include <span>' \
  'int main() { int value = 0; std::span<int> values(&value, 1); return values.empty(); }' \
  | c++ -std=c++20 -x c++ -fsyntax-only - >/dev/null 2>&1; then
  echo "ERROR: The selected compiler does not support the required C++20 library features." >&2
  echo "Enable GCC Toolset 15 and rerun this script; i.e., run: scl enable gcc-toolset-15 bash" >&2
  exit 2
fi

cmake -S "$ROOT/cpp" -B "$BUILD" \
  -DCMAKE_BUILD_TYPE="$BUILD_TYPE" \
  -DCMAKE_EXPORT_COMPILE_COMMANDS=ON
cmake --build "$BUILD" --parallel
ctest --test-dir "$BUILD" --output-on-failure
"$BUILD/stanag4607-filter" --version

if [ "$MAKE_GOLD" -eq 1 ]; then
  cmake -DROOT="$ROOT" -DBIN_DIR="$BUILD" -DEXE_SUFFIX="" -DEXPECTED_VERSION=1.0.0 \
    -P "$ROOT/cmake/make_distro_gold.cmake"
fi

if [ "$DISTRO" -eq 1 ]; then
  cmake \
    -DROOT="$ROOT" \
    -DBUILD_DIR="$BUILD" \
    -DBIN_DIR="$BUILD" \
    -DPLATFORM="ol8-$(uname -m)" \
    -DARCHITECTURE="$(uname -m)" \
    -DEXE_SUFFIX="" \
    -DEXPECTED_VERSION=1.0.0 \
    -DUNIX_PERMISSIONS=ON \
    -P "$ROOT/cmake/distro.cmake"
fi
