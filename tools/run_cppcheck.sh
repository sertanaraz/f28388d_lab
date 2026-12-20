#!/usr/bin/env bash
#
# run_cppcheck.sh - Cppcheck + MISRA C addon for CPU1, CPU2 and CM.
#
# Our own code is checked and reported. Vendor files (device/ and
# startup_cm.c) are read for types and macros but never reported.
#
# Usage:     tools/run_cppcheck.sh   (run from the repository root)
# Exit code: 0 = no findings, 1 = findings or MISRA check skipped.

set -u

status=0
misra_missing=0

if ! command -v cppcheck > /dev/null; then
    echo "ERROR: cppcheck not found in PATH."
    exit 1
fi
cppcheck_dir="$(dirname "$(command -v cppcheck)")"

# Convert a bash path to a path that Windows programs understand.
to_native ()
{
    if command -v cygpath > /dev/null; then
        cygpath -m "$1"
    else
        echo "$1"
    fi
}

# Find the MISRA addon that belongs to the installed Cppcheck.
# Override with: MISRA_ADDON=/path/to/misra.py tools/run_cppcheck.sh
MISRA_ADDON="${MISRA_ADDON:-}"
if [ -n "${MISRA_ADDON}" ] && [ "${MISRA_ADDON}" != "misra" ] && [ ! -f "${MISRA_ADDON}" ]; then
    echo "ERROR: MISRA_ADDON is set, but the file does not exist:"
    echo "       ${MISRA_ADDON}"
    exit 1
fi
if [ -z "${MISRA_ADDON}" ]; then
    for candidate in "${cppcheck_dir}/../share/Cppcheck/addons/misra.py" "${cppcheck_dir}/addons/misra.py"; do
        if [ -f "${candidate}" ]; then
            MISRA_ADDON="$(to_native "${candidate}")"
            break
        fi
    done
fi
if [ -z "${MISRA_ADDON}" ]; then
    # Last try: let Cppcheck search its own addon directories.
    probe="$(mktemp --suffix=.c)"
    if ! cppcheck --quiet --addon=misra "$(to_native "${probe}")" 2>&1 | grep -q "Did not find addon"; then
        MISRA_ADDON="misra"
    fi
    rm -f "${probe}" cppcheck-addon-ctu-file-list
fi

ADDON_OPTS=()
if [ -n "${MISRA_ADDON}" ]; then
    ADDON_OPTS=(--addon="${MISRA_ADDON}")
    echo "$(cppcheck --version), MISRA addon: ${MISRA_ADDON}"
else
    echo "WARNING: MISRA check SKIPPED: misra.py was not found."
    echo "         Searched in:"
    echo "           ${cppcheck_dir}/../share/Cppcheck/addons/misra.py"
    echo "           ${cppcheck_dir}/addons/misra.py"
    echo "           Cppcheck's own addon directories (--addon=misra)"
    echo "         Fix: MISRA_ADDON=/path/to/misra.py tools/run_cppcheck.sh"
    echo "         Other Cppcheck checks still run."
    misra_missing=1
    status=1
fi

COMMON_OPTS=(
    --std=c99
    --enable=all
    --check-level=exhaustive
    --inline-suppr
    --error-exitcode=1
    --quiet
    "${ADDON_OPTS[@]}"
    --suppress=missingIncludeSystem
    --suppress=checkersReport
    "--suppress=*:*/device/*"
)

# run_core NAME PLATFORM PROJECT_DIR DRIVERLIB_DIR [EXTRA_OPTS...]
run_core ()
{
    local name="$1"
    local platform="$2"
    local project="$3"
    local driverlib="$4"
    shift 4

    local files
    mapfile -t files < <(find "${project}" -name "*.c" -not -path "*/device/*" -not -path "*_FLASH/*" -not -name "startup_cm.c")

    echo "=== ${name}: ${#files[@]} file(s) ==="
    if ! cppcheck "${COMMON_OPTS[@]}" --platform="${platform}" -D_FLASH "$@" -I"${project}" -I"${project}/device" -I"${driverlib}" "${files[@]}"; then
        status=1
    fi
}

run_core "CPU1" tools/cppcheck_c28x.xml f28388d_lab_cpu1 f28388d_lab_cpu1/device/driverlib -DCPU1
run_core "CPU2" tools/cppcheck_c28x.xml f28388d_lab_cpu2 f28388d_lab_cpu2/device/driverlib -DCPU2
run_core "CM"   tools/cppcheck_cm.xml   f28388d_lab_cm   f28388d_lab_cm/device/driverlib_cm

rm -f cppcheck-addon-ctu-file-list

if [ "${misra_missing}" -eq 1 ]; then
    echo "Cppcheck: MISRA check was SKIPPED because misra.py was not found."
    echo "          See the WARNING at the top."
elif [ "${status}" -eq 0 ]; then
    echo "Cppcheck: no findings."
else
    echo "Cppcheck: findings reported above."
fi

exit "${status}"
