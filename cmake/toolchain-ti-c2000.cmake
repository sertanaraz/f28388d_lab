# Toolchain file for the TI C2000 compiler (cl2000), used by CPU1 and CPU2.
#
# The compiler location can be changed with the TI_C2000_ROOT
# environment variable or cache variable.

set(CMAKE_SYSTEM_NAME Generic)
set(CMAKE_SYSTEM_PROCESSOR c28x)

if(DEFINED ENV{TI_C2000_ROOT})
    set(TI_C2000_ROOT "$ENV{TI_C2000_ROOT}" CACHE PATH "TI C2000 compiler root")
else()
    set(TI_C2000_ROOT "C:/ti/ccs1281/ccs/tools/compiler/ti-cgt-c2000_22.6.3.LTS"
        CACHE PATH "TI C2000 compiler root")
endif()

if(CMAKE_HOST_WIN32)
    set(TI_EXE_SUFFIX ".exe")
else()
    set(TI_EXE_SUFFIX "")
endif()

set(CMAKE_C_COMPILER "${TI_C2000_ROOT}/bin/cl2000${TI_EXE_SUFFIX}")
set(CMAKE_ASM_COMPILER "${TI_C2000_ROOT}/bin/cl2000${TI_EXE_SUFFIX}")

if(NOT EXISTS "${CMAKE_C_COMPILER}")
    message(FATAL_ERROR
        "TI C2000 compiler not found: ${CMAKE_C_COMPILER}. "
        "Install TI C2000 CGT 22.6.3.LTS (included with CCS 12.8.1) "
        "or set the TI_C2000_ROOT environment variable to its folder.")
endif()

# Compiler checks only compile; an embedded program cannot be linked
# without its linker command file.
set(CMAKE_TRY_COMPILE_TARGET_TYPE STATIC_LIBRARY)

# The TI compiler does not search its own include folder by default.
set(CMAKE_C_STANDARD_INCLUDE_DIRECTORIES "${TI_C2000_ROOT}/include")

# C28x processor options (CCS: C2000 Compiler -> Processor Options). They are
# used for compiling and linking (the linker command file checks __TI_EABI__).
set(TI_C28X_FLAGS "-v28 -ml -mt --cla_support=cla2 --float_support=fpu64 --idiv_support=idiv0 --tmu_support=tmu0 --vcu_support=vcrc --abi=eabi")
set(CMAKE_C_FLAGS_INIT "${TI_C28X_FLAGS}")
set(CMAKE_ASM_FLAGS_INIT "${TI_C28X_FLAGS}")
