#!/usr/bin/env bash
#
# setup.sh - One-time setup after cloning. REQUIRED for every developer.
#
# Sets the Git options this repository needs, enables the pre-commit
# hook, checks that the required tools are installed and builds the
# project once as a self-test.
#
# Usage: tools/setup.sh   (run from the repository root)

set -u

ok=1

echo "== Git settings =="
git config core.autocrlf false
git config core.hooksPath tools/git-hooks
echo "  core.autocrlf  = $(git config --get core.autocrlf)"
echo "  core.hooksPath = $(git config --get core.hooksPath)"

echo "== Submodules =="
if git submodule update --init --recursive; then
    echo "  OK       submodules checked out"
else
    echo "  FAILED   git submodule update"
    ok=0
fi

echo "== Required tools =="
for tool in cmake ninja clang-format cppcheck python; do
    if version="$("${tool}" --version 2> /dev/null)" && [ -n "${version}" ]; then
        echo "  OK       ${tool}: $(echo "${version}" | head -1)"
    else
        echo "  MISSING  ${tool}"
        ok=0
    fi
done
echo "  Versions in use: CMake 3.31, Ninja 1.12, clang-format 19, Cppcheck 2.16."
echo "  Other versions may format or report differently."

if [ "${ok}" -eq 1 ]; then
    echo "== Self-test: build and Cppcheck =="
    if ! tools/build_all.sh; then
        ok=0
    fi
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
