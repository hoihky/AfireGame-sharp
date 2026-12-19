#!/usr/bin/env bash
# Run AfireScriptHost with HelloCsGame (or custom runtimeconfig + assembly).
# Usage:
#   AFIRE_ENGINE_ROOT=/path/to/afire ./tools/run-afire-script-host.sh \
#     [cmake-build-dir] [Debug|Release] [runtimeconfig] [assembly] [entryType] [entryMethod]...
#
# If cmake-build-dir is omitted, auto-detects cmake-build-debug/ (CLion) or build/ (preset).
set -euo pipefail

SHARP_ROOT="$(cd "$(dirname "$0")/.." && pwd)"

# Optional first arg: build directory (absolute, or relative to afire-sharp).
# Resolve before cd to ENGINE_ROOT so relative paths stay under afire-sharp.
BUILD_DIR=""
if [[ $# -ge 1 && ( -d "$1" || -d "$SHARP_ROOT/$1" || "$1" = /* ) ]]; then
  _BUILD_ARG="$1"
  if [[ "$_BUILD_ARG" = /* ]]; then
    BUILD_DIR="$_BUILD_ARG"
  elif [[ -d "$_BUILD_ARG" ]]; then
    BUILD_DIR="$(cd "$_BUILD_ARG" && pwd)"
  elif [[ -d "$SHARP_ROOT/$_BUILD_ARG" ]]; then
    BUILD_DIR="$(cd "$SHARP_ROOT/$_BUILD_ARG" && pwd)"
  fi
  if [[ -n "$BUILD_DIR" && -f "$BUILD_DIR/CMakeCache.txt" ]]; then
    shift
  else
    BUILD_DIR=""
  fi
fi
if [[ -z "$BUILD_DIR" ]]; then
  BUILD_DIR="$("$SHARP_ROOT/tools/detect-afire-sharp-build-dir.sh")"
fi

CONFIG="${1:-Debug}"
RUNTIME_CONFIG_ARG="${2:-}"
ASSEMBLY_ARG="${3:-}"
# Remaining args (entry type/method, etc.) go to AfireScriptHost after assembly.
EXTRA_ARGS=()
if [[ $# -ge 4 ]]; then
  EXTRA_ARGS=("${@:4}")
fi

ENGINE_ROOT="${AFIRE_ENGINE_ROOT:-$SHARP_ROOT/../afire}"
ENGINE_ROOT="$(cd "$ENGINE_ROOT" && pwd)"

case "$(uname -s)" in
  Darwin)  LIB_ENV=(DYLD_LIBRARY_PATH) ;;
  Linux)   LIB_ENV=(LD_LIBRARY_PATH) ;;
  *)       LIB_ENV=() ;;
esac

NATIVE_DIR="$BUILD_DIR/native"
HOST="$NATIVE_DIR/AfireScriptHost"
if [[ ! -x "$HOST" ]]; then
  HOST="$BUILD_DIR/AfireScriptHost"
fi
if [[ ! -x "$HOST" ]]; then
  echo "AfireScriptHost not found under $BUILD_DIR (configure with -DAFIRE_SHARP_BUILD_SCRIPT_HOST=ON)" >&2
  echo "  cmake --build \"$BUILD_DIR\" --target AfireScriptHost -j8" >&2
  echo "  Or (preset): cmake --preset debug && cmake --build cmake-build-debug --target AfireScriptHost -j8" >&2
  echo "  CLion: enable profile debug (.idea/cmake.xml) and build target AfireScriptHost" >&2
  exit 1
fi

# Optional override for libAfireInterop.dylib. Must come from the *same* CMake build as
# AfireScriptHost — mixing build/ host with build-interop/ interop duplicates static
# AfireEngine + ImGui and triggers "Mismatched struct layout" in ImGui.
INTEROP_LIB_DIR="${AFIRE_INTEROP_NATIVE_DIR:-}"

GAME_DIR="$SHARP_ROOT/scripting/samples/HelloCsGame/bin/$CONFIG/net8.0"
RUNTIME_CONFIG="${RUNTIME_CONFIG_ARG:-$GAME_DIR/HelloCsGame.runtimeconfig.json}"
ASSEMBLY="${ASSEMBLY_ARG:-$GAME_DIR/HelloCsGame.dll}"

# Absolutize game paths against the caller's cwd (or leave absolute). Required because
# we cd to ENGINE_ROOT before exec, so relative paths would be looked up under afire/.
abs_path() {
  local p="$1"
  if [[ "$p" = /* ]]; then
    printf '%s\n' "$p"
    return
  fi
  local dir base
  dir="$(cd "$(dirname "$p")" && pwd)"
  base="$(basename "$p")"
  printf '%s/%s\n' "$dir" "$base"
}

RUNTIME_CONFIG="$(abs_path "$RUNTIME_CONFIG")"
ASSEMBLY="$(abs_path "$ASSEMBLY")"

if [[ ! -f "$RUNTIME_CONFIG" || ! -f "$ASSEMBLY" ]]; then
  echo "Missing managed game:" >&2
  echo "  runtimeconfig: $RUNTIME_CONFIG" >&2
  echo "  assembly:      $ASSEMBLY" >&2
  echo "  Build e.g.: dotnet build $SHARP_ROOT/scripting/samples/PlatformerCsGame/PlatformerCsGame.csproj -c $CONFIG" >&2
  echo "  or: cmake --build $BUILD_DIR --target AfirePlatformerCsGameDebug / AfireHelloCsGameDebug" >&2
  exit 2
fi

if [[ ! -d "$ENGINE_ROOT/assets" ]]; then
  echo "AFIRE_ENGINE_ROOT must contain assets/ (got: $ENGINE_ROOT)" >&2
  exit 3
fi

if [[ -n "${INTEROP_LIB_DIR:-}" && "$INTEROP_LIB_DIR" != "$NATIVE_DIR" ]]; then
  echo "warning: AFIRE_INTEROP_NATIVE_DIR differs from host native dir; rebuild both from one CMake build to avoid ImGui/engine mismatch." >&2
fi

if ((${#LIB_ENV[@]})); then
  _lib_var="${LIB_ENV[0]}"
  _lib_prev="${!_lib_var:-}"
  _lib_paths="$NATIVE_DIR"
  if [[ -n "${INTEROP_LIB_DIR:-}" && "$INTEROP_LIB_DIR" != "$NATIVE_DIR" ]]; then
    _lib_paths="$INTEROP_LIB_DIR:$_lib_paths"
  fi
  export "$_lib_var=${_lib_paths}${_lib_prev:+:$_lib_prev}"
fi

cd "$ENGINE_ROOT"
if ((${#EXTRA_ARGS[@]})); then
  exec "$HOST" "$RUNTIME_CONFIG" "$ASSEMBLY" "${EXTRA_ARGS[@]}"
else
  exec "$HOST" "$RUNTIME_CONFIG" "$ASSEMBLY"
fi
