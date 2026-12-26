# CPU1 (C28x) firmware. The options are the same as in the CCS project
# (CPU1_FLASH configuration). Processor options are in the toolchain file.

set(TARGET f28388d_lab_cpu1)

add_executable(${TARGET}
    cpu1_main.c
    hal_i2c.c
    board.c
    device/device.c
    device/f2838x_codestartbranch.asm
)
set_target_properties(${TARGET} PROPERTIES SUFFIX ".out")

target_include_directories(${TARGET} PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}/device
    ${CMAKE_CURRENT_SOURCE_DIR}/device/driverlib
)

target_compile_definitions(${TARGET} PRIVATE CPU1)

# The entry point is code_start, not _c_int00: suppress diagnostic 10063.
target_compile_options(${TARGET} PRIVATE --diag_suppress=10063)

# Linker options (CCS: C2000 Linker).
# No heap: MISRA C:2025 Dir 4.12. The build checks the .map for malloc/free.
target_link_options(${TARGET} PRIVATE
    --heap_size=0
    --stack_size=0x100
    --warn_sections
    --reread_libs
    --rom_model
    --entry_point=code_start
    --diag_suppress=10063
    --search_path=${TI_C2000_ROOT}/lib
)

# Linker command file, the emb-hal port, driverlib (project copy) and the
# C runtime library.
target_link_libraries(${TARGET} PRIVATE
    hal_f2838x_c28x
    ${CMAKE_CURRENT_SOURCE_DIR}/2838x_FLASH_lnk_cpu1.cmd
    ${CMAKE_CURRENT_SOURCE_DIR}/device/driverlib/ccs/Debug/driverlib.lib
    ${TI_C2000_ROOT}/lib/libc.a
)
