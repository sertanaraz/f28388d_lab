#!/usr/bin/env bash
#
# build_all.sh - Build CPU1, CPU2 and CM with CMake.
#
# Usage:     tools/build_all.sh   (run from the repository root)
# Exit code: 0 = all cores built, 1 = a build failed.

set -u

status=0

for preset in cpu1 cpu2 cm; do
    echo "=== Build ${preset} ==="
    if [ ! -f "build/${preset}/CMakeCache.txt" ]; then
        if ! cmake --preset "${preset}" > /dev/null; then
            echo "FAIL: configure ${preset}"
            status=1
            continue
        fi
    fi
    if ! cmake --build --preset "${preset}"; then
        echo "FAIL: build ${preset}"
        status=1
    fi
done

if [ "${status}" -eq 0 ]; then
    echo "Build: all cores OK."
else
    echo "Build: FAILED (see above)."
fi

exit "${status}"
