#!/usr/bin/env bash
#
# build_all.sh - Build CPU1, CPU2 and CM with CMake.
#
# After each successful build the linker map file is checked: no dynamic
# memory (MISRA C:2025 Dir 4.12). --heap_size=0 alone only removes the heap
# memory; malloc would still link and return NULL. This check makes a linked
# malloc/calloc/realloc/free (or a .sysmem section) a build failure.
#
# Usage:     tools/build_all.sh   (run from the repository root)
# Exit code: 0 = all cores built and checked, 1 = a build or check failed.

set -u

status=0

# The symbol name is the last field of a TI map file line. [[:space:]]*$
# also accepts the CR of CRLF line endings.
HEAP_SYMBOLS="[[:space:]](malloc|calloc|realloc|free|memalign|aligned_alloc)[[:space:]]*$"

# check_no_heap PRESET
check_no_heap ()
{
    local preset="$1"
    local map="build/${preset}/f28388d_lab_${preset}.map"

    if [ ! -f "${map}" ]; then
        echo "FAIL: ${preset}: map file not found: ${map}"
        return 1
    fi

    # Self-check: main must be found with the same pattern style. If not,
    # the map format is not what this check expects, and "no malloc found"
    # would mean nothing.
    if ! grep -qE "[[:space:]]main[[:space:]]*$" "${map}"; then
        echo "FAIL: ${preset}: main not found in ${map}; map format not understood."
        return 1
    fi

    if grep -nE "${HEAP_SYMBOLS}|[.]sysmem" "${map}"; then
        echo "FAIL: ${preset}: dynamic memory linked (see the lines above, Dir 4.12)."
        return 1
    fi

    echo "${preset}: no dynamic memory in ${map}"
    return 0
}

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
        continue
    fi
    if ! check_no_heap "${preset}"; then
        status=1
    fi
done

if [ "${status}" -eq 0 ]; then
    echo "Build: all cores OK."
else
    echo "Build: FAILED (see above)."
fi

exit "${status}"
