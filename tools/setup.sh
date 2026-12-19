#!/usr/bin/env bash
#
# setup.sh - One-time setup after cloning. REQUIRED for every developer.
#
# Sets the Git options this repository needs, enables the pre-commit
# hook and checks that the required tools are installed.
#
# Usage: tools/setup.sh   (run from the repository root)

set -u

ok=1

echo "== Git settings =="
git config core.autocrlf false
git config core.hooksPath tools/git-hooks
echo "  core.autocrlf  = $(git config --get core.autocrlf)"
echo "  core.hooksPath = $(git config --get core.hooksPath)"

echo "== Required tools =="
for tool in clang-format cppcheck python; do
    if version="$("${tool}" --version 2> /dev/null)" && [ -n "${version}" ]; then
        echo "  OK       ${tool}: $(echo "${version}" | head -1)"
    else
        echo "  MISSING  ${tool}"
        ok=0
    fi
done
echo "  Versions in use: clang-format 19, Cppcheck 2.16."
echo "  Other versions may format or report differently."

if [ "${ok}" -eq 1 ]; then
    echo "== Self-test: tools/run_cppcheck.sh =="
    if ! tools/run_cppcheck.sh; then
        ok=0
    fi
fi

if [ "${ok}" -eq 1 ]; then
    echo "Setup complete."
    exit 0
fi

echo "Setup INCOMPLETE: fix the problems above, then run tools/setup.sh again."
exit 1
