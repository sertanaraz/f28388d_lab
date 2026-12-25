# CM (Cortex-M4) firmware. The options are the same as in the CCS project
# (CM_FLASH configuration). Processor options are in the toolchain file.

set(TARGET f28388d_lab_cm)

add_executable(${TARGET}
    cm_main.c
    startup_cm.c
    device/cm.c
)
set_target_properties(${TARGET} PROPERTIES SUFFIX ".out")

target_include_directories(${TARGET} PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}/device
    ${CMAKE_CURRENT_SOURCE_DIR}/device/driverlib_cm
)

# Deviation D-002 (docs/deviations.md): the vendor startup file is built
# in relaxed mode. Its vector table cannot be written in strict ANSI C.
set_source_files_properties(startup_cm.c PROPERTIES
    COMPILE_OPTIONS "--relaxed_ansi")

# Linker options (CCS: Arm Linker).
# No heap: MISRA C:2025 Dir 4.12. The build checks the .map for malloc/free.
target_link_options(${TARGET} PRIVATE
    --heap_size=0
    --stack_size=512
    --warn_sections
    --reread_libs
    --rom_model
    --search_path=${TI_ARM_ROOT}/lib
)

# Linker command file, driverlib_cm (project copy) and the C runtime library.
target_link_libraries(${TARGET} PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/2838x_FLASH_lnk_cm.cmd
    ${CMAKE_CURRENT_SOURCE_DIR}/device/driverlib_cm/ccs/Debug/driverlib_cm.lib
    ${TI_ARM_ROOT}/lib/libc.a
)
