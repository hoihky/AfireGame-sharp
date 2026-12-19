#!/usr/bin/env bash
# Print absolute path to an afire-sharp CMake build tree that has AfireScriptHost enabled.
# Prefer AFIRE_SHARP_BUILD_DIR, then cmake-build-debug (CLion), then build (cmake --preset debug).
set -euo pipefail

SHARP_ROOT="$(cd "$(dirname "$0")/.." && pwd)"

cache_has_script_host() {
  [[ -f "$1/CMakeCache.txt" ]] && grep -q 'AFIRE_SHARP_BUILD_SCRIPT_HOST:BOOL=ON' "$1/CMakeCache.txt"
}

if [[ -n "${AFIRE_SHARP_BUILD_DIR:-}" ]]; then
  if [[ -f "${AFIRE_SHARP_BUILD_DIR}/CMakeCache.txt" ]]; then
    cd "${AFIRE_SHARP_BUILD_DIR}" && pwd
    exit 0
  fi
  echo "AFIRE_SHARP_BUILD_DIR is set but has no CMakeCache.txt: ${AFIRE_SHARP_BUILD_DIR}" >&2
  exit 1
fi

for candidate in cmake-build-debug build cmake-build-release build-debug; do
  dir="$SHARP_ROOT/$candidate"
  if cache_has_script_host "$dir"; then
    echo "$dir"
    exit 0
  fi
done

for candidate in cmake-build-debug build cmake-build-release build-debug; do
  dir="$SHARP_ROOT/$candidate"
  if [[ -f "$dir/CMakeCache.txt" ]]; then
    echo "$dir"
    echo "Warning: $candidate was not configured with AFIRE_SHARP_BUILD_SCRIPT_HOST=ON." >&2
    exit 0
  fi
done

echo "No CMake build tree found under $SHARP_ROOT." >&2
echo "In CLion: open afire-sharp, use preset debug (or set AFIRE_SHARP_BUILD_SCRIPT_HOST=ON), then build target AfireScriptHost." >&2
echo "Or: cmake --preset debug && cmake --build cmake-build-debug --target AfireScriptHost -j8" >&2
echo "(CLion profile debug → cmake-build-debug/; see .idea/cmake.xml)" >&2
exit 1
