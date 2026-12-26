# Top-level CMake file for f28388d_lab.
#
# Each core is built in its own build folder with its own toolchain
# (see CMakePresets.json). The CORE cache variable selects the core.

cmake_minimum_required(VERSION 3.25)

project(f28388d_lab LANGUAGES C ASM)

set(CORE "" CACHE STRING "Core to build: cpu1, cpu2 or cm")
set_property(CACHE CORE PROPERTY STRINGS cpu1 cpu2 cm)

if(NOT CORE MATCHES "^(cpu1|cpu2|cm)$")
    message(FATAL_ERROR
        "CORE must be cpu1, cpu2 or cm. Use a preset: cmake --preset cpu1")
endif()

# Settings shared by all cores.
# CMake is the only build; CCS only loads and debugs the .out files.
#   --c99, --strict_ansi: BARR-C 1.1
#   --diag_error=994: MISRA C:2025 Rule 17.4 (Mandatory).
#   Rule 17.3 needs no option: in C99 an undeclared function is error #20.
add_compile_options(
    "$<$<COMPILE_LANGUAGE:C>:--c99>"
    "$<$<COMPILE_LANGUAGE:C>:--strict_ansi>"
    -Ooff
    --diag_error=994
    --diag_wrap=off
    --display_error_number
    --gen_func_subsections=on
)
add_compile_definitions(DEBUG _FLASH)

# emb-hal (git submodule): HAL interface and ports. Each core links the
# port it needs; emb-hal itself compiles nothing.
add_subdirectory(external/emb-hal)

add_subdirectory(f28388d_lab_${CORE})
