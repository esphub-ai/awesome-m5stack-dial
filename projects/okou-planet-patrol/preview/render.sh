#!/usr/bin/env bash
# Build and run the shared game renderer on a Linux host using M5GFX 0.3.0.
set -euo pipefail
here="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
gfx="${1:?Provide the M5GFX 0.3.0 src directory}"
out="${2:-$here/../images}"
work="$(mktemp -d)"
trap 'rm -r "$work"' EXIT
flags=(-O2 -DLGFX_LINUX_FB -I"$gfx")
objs=()
for src in "$gfx"/lgfx/{utility,Fonts/efont,Fonts/IPA}/*.c; do
  obj="$work/$(basename "$src").o"
  gcc "${flags[@]}" -c "$src" -o "$obj"
  objs+=("$obj")
done
g++ -std=gnu++17 "${flags[@]}" \
  "$gfx"/lgfx/v1/{LGFXBase,lgfx_v1,lgfx_fonts,lgfx_v1_platforms,lgfx_v1_panel}.cpp \
  "$here"/../{Display,Game}.cpp "$here/render.cpp" "${objs[@]}" -lpthread -o "$work/render"
mkdir -p "$out"
"$work/render" "$out"
