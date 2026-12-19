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

# Settings shared by all cores; the same as the CCS projects.
#   --c99, --strict_ansi: BARR-C 1.1
add_compile_options(
    "$<$<COMPILE_LANGUAGE:C>:--c99>"
    "$<$<COMPILE_LANGUAGE:C>:--strict_ansi>"
    -Ooff
    --diag_warning=225
    --diag_wrap=off
    --display_error_number
    --gen_func_subsections=on
)
add_compile_definitions(DEBUG _FLASH)

add_subdirectory(f28388d_lab_${CORE})
