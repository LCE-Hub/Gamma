#!/usr/bin/env bash
set -euo pipefail
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
REPO="$(dirname "$ROOT")"
GAME_SOURCE="${GAME_SOURCE:-$REPO}"
GAME_BUILD="${GAME_BUILD:-$REPO/build/windows64-clang}"
BUILD_DIR="${BUILD_DIR:-$ROOT/build}"
OUTPUT_DIR="${OUTPUT_DIR:-$GAME_BUILD/Minecraft.Client}"
LLVM_BIN="${LLVM_BIN:-/usr/lib/llvm/21/bin}"
CXX="${CXX:-c++}"
CMAKE="${CMAKE:-cmake}"
CMAKE_GENERATOR="${CMAKE_GENERATOR:-Ninja}"
TOOLCHAIN="${TOOLCHAIN:-}"
NM="${NM:-$LLVM_BIN/llvm-nm}"
AR="${AR:-$LLVM_BIN/llvm-ar}"
GAME_TARGET="${GAME_TARGET:-Minecraft.Client}"
DO_EXPORTS=1
DO_GAMMA=1
DO_REBUILD_GAME=0
usage() {
  cat <<'EOF'
uwaah usage: build.sh [options]

Options:
  --exports-only     Generate Minecraft.Client.Exports.h only
  --skip-exports     Skip exports header generation
  --skip-gamma       Skip building Gamma/mods
  --rebuild-game     Rebuild the game target after generating exports
  --game-target NAME Game target to rebuild (default: Minecraft.Client)
  --help             Show this help

Environment:
  GAME_SOURCE   Game source root (default: repo root)
  GAME_BUILD    Game build dir (default: build/windows64-clang)
  BUILD_DIR     Gamma build dir (default: Gamma/build)
  OUTPUT_DIR    Output dir for Gamma DLL/mods (default: GAME_BUILD/Minecraft.Client)
  LLVM_BIN      LLVM bin dir (default: /usr/lib/llvm/21/bin)
  TOOLCHAIN     CMake toolchain file
EOF
}

while [ $# -gt 0 ]; do
  case "$1" in
    --exports-only) DO_GAMMA=0 ;;
    --skip-exports) DO_EXPORTS=0 ;;
    --skip-gamma) DO_GAMMA=0 ;;
    --rebuild-game) DO_REBUILD_GAME=1 ;;
    --game-target) shift; GAME_TARGET="$1" ;;
    --help|-h) usage; exit 0 ;;
    *) echo "unknown option: $1" >&2; usage >&2; exit 1 ;;
  esac
  shift
done
if [ ! -f "$NM" ]; then
  NM="$(command -v llvm-nm)"
fi
if [ ! -f "$AR" ]; then
  AR="$(command -v llvm-ar)"
fi
EXPORTS_HEADER="$GAME_SOURCE/Minecraft.Client/Minecraft.Client.Exports.h"
mkdir -p "$BUILD_DIR/Tools"
if [ "$DO_EXPORTS" -eq 1 ]; then
  INPUTS=(
    "$GAME_BUILD/Minecraft.Client/CMakeFiles/Minecraft.Client.dir"
    "$GAME_BUILD/Minecraft.World/Minecraft.World.lib"
  )
  for NAME in 4J_Input.lib 4J_Storage.lib 4J_Render_PC.lib; do
    LIB="$GAME_SOURCE/Minecraft.Client/Windows64/4JLibs/libs/$NAME"
    if [ -f "$LIB" ]; then
      INPUTS+=("$LIB")
    fi
  done
  IGGY="$GAME_SOURCE/Minecraft.Client/Windows64/Iggy/lib/iggy_w64.lib"
  if [ -f "$IGGY" ]; then
    INPUTS+=("$IGGY")
  fi
  MISSING=0
  for INPUT in "${INPUTS[@]}"; do
    if [ ! -e "$INPUT" ]; then
      MISSING=1
      break
    fi
  done
  if [ "$MISSING" -eq 1 ]; then
    if [ ! -f "$EXPORTS_HEADER" ]; then
      mkdir -p "$(dirname "$EXPORTS_HEADER")"
      printf '#pragma once\n' > "$EXPORTS_HEADER"
      echo "Gamma: created empty exports header at $EXPORTS_HEADER"
      echo "Gamma: build the game once, then rerun ./Gamma/build.sh"
      exit 0
    fi
    echo "Gamma: missing game build inputs. skipping exports generation" >&2
  else
    "$CXX" -std=c++17 -O2 -o "$BUILD_DIR/Tools/ExportGameSymbols" "$ROOT/Tools/ExportGameSymbols.cpp"
    "$BUILD_DIR/Tools/ExportGameSymbols" --nm "$NM" --ar "$AR" --out "$EXPORTS_HEADER" "${INPUTS[@]}"
    if [ "$DO_REBUILD_GAME" -eq 1 ]; then
      "$CMAKE" --build "$GAME_BUILD" --target "$GAME_TARGET"
    fi
  fi
fi
if [ "$DO_GAMMA" -eq 1 ]; then
  CONFIGURE=(
    "$CMAKE" -S "$ROOT" -B "$BUILD_DIR" -G "$CMAKE_GENERATOR"
    "-DGAME_SOURCE_DIR=$GAME_SOURCE"
    "-DGAMMA_OUTPUT_DIR=$OUTPUT_DIR"
  )
  if [[ "$CMAKE_GENERATOR" == Ninja* ]]; then
    CONFIGURE+=("-DCMAKE_BUILD_TYPE=Release")
  fi
  if [ -z "$TOOLCHAIN" ] && [ "$(uname -s)" != "MINGW64_NT-10.0" ]; then
    TOOLCHAIN="$ROOT/cmake/GammaToolchain.cmake"
  fi
  if [ -n "$TOOLCHAIN" ]; then
    CONFIGURE+=("-DCMAKE_TOOLCHAIN_FILE=$TOOLCHAIN")
  fi
  "${CONFIGURE[@]}"
  "$CMAKE" --build "$BUILD_DIR" --config Release
fi
