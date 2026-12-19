#!/usr/bin/env bash
# CLion / terminal: build AfireScriptHost + HelloCsGame (Debug) and run.
set -euo pipefail

SHARP_ROOT="$(cd "$(dirname "$0")/.." && pwd)"
cd "$SHARP_ROOT"

BUILD_DIR="$("$SHARP_ROOT/tools/detect-afire-sharp-build-dir.sh")"
export AFIRE_ENGINE_ROOT="${AFIRE_ENGINE_ROOT:-$SHARP_ROOT/../afire}"

if [[ ! -d "$AFIRE_ENGINE_ROOT/assets" ]]; then
  echo "AFIRE_ENGINE_ROOT must contain assets/: $AFIRE_ENGINE_ROOT" >&2
  echo "Set AFIRE_ENGINE_ROOT to your Afire C++ engine checkout." >&2
  exit 1
fi

echo "Using build dir: $BUILD_DIR"
echo "Using engine root: $AFIRE_ENGINE_ROOT"

if ! grep -q 'AFIRE_SHARP_BUILD_SCRIPT_HOST:BOOL=ON' "$BUILD_DIR/CMakeCache.txt" 2>/dev/null; then
  echo "Reconfigure required: AFIRE_SHARP_BUILD_SCRIPT_HOST is OFF in $BUILD_DIR" >&2
  echo "  cmake --preset debug -S \"$SHARP_ROOT\"" >&2
  echo "Or in CLion: CMake profile with AFIRE_SHARP_BUILD_SCRIPT_HOST=ON, then Reload CMake Project." >&2
  exit 1
fi

cmake --build "$BUILD_DIR" --target AfireScriptHost AfireHelloCsGameDebug
exec "$SHARP_ROOT/tools/run-afire-script-host.sh" "$BUILD_DIR" Debug
