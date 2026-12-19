# Toolchain file for the TI ARM compiler (armcl), used by CM (Cortex-M4).
#
# The compiler location can be changed with the TI_ARM_ROOT
# environment variable or cache variable.

set(CMAKE_SYSTEM_NAME Generic)
set(CMAKE_SYSTEM_PROCESSOR arm)

if(DEFINED ENV{TI_ARM_ROOT})
    set(TI_ARM_ROOT "$ENV{TI_ARM_ROOT}" CACHE PATH "TI ARM compiler root")
else()
    set(TI_ARM_ROOT "C:/ti/ccs1281/ccs/tools/compiler/ti-cgt-arm_20.2.7.LTS"
        CACHE PATH "TI ARM compiler root")
endif()

if(CMAKE_HOST_WIN32)
    set(TI_EXE_SUFFIX ".exe")
else()
    set(TI_EXE_SUFFIX "")
endif()

set(CMAKE_C_COMPILER "${TI_ARM_ROOT}/bin/armcl${TI_EXE_SUFFIX}")
set(CMAKE_ASM_COMPILER "${TI_ARM_ROOT}/bin/armcl${TI_EXE_SUFFIX}")

if(NOT EXISTS "${CMAKE_C_COMPILER}")
    message(FATAL_ERROR
        "TI ARM compiler not found: ${CMAKE_C_COMPILER}. "
        "Install TI ARM CGT 20.2.7.LTS (included with CCS 12.8.1) "
        "or set the TI_ARM_ROOT environment variable to its folder.")
endif()

# Compiler checks only compile; an embedded program cannot be linked
# without its linker command file.
set(CMAKE_TRY_COMPILE_TARGET_TYPE STATIC_LIBRARY)

# The TI compiler does not search its own include folder by default.
set(CMAKE_C_STANDARD_INCLUDE_DIRECTORIES "${TI_ARM_ROOT}/include")

# Cortex-M4 processor options (CCS: Arm Compiler -> Processor Options).
# They are used for compiling and linking.
set(TI_CM4_FLAGS "-mv7M4 --code_state=16 --float_support=none -me")
set(CMAKE_C_FLAGS_INIT "${TI_CM4_FLAGS}")
set(CMAKE_ASM_FLAGS_INIT "${TI_CM4_FLAGS}")
