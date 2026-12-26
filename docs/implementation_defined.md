# Implementation-defined behaviour

How the two compilers of this project behave where the C standard leaves
the choice to the implementation (MISRA C:2025 Dir 1.1), and which
language extensions and assembly the project uses (Dir 1.2, Dir 4.2).
MISRA C:2025 Appendix G is the checklist for this file.

| Core | Compiler | Options that change the answers below |
|------|----------|----------------------------------------|
| CPU1, CPU2 (C28x) | TI C2000 22.6.3.LTS (cl2000) | -v28 -ml -mt --abi=eabi --float_support=fpu64 --c99 --strict_ansi |
| CM (Cortex-M4) | TI ARM 20.2.7.LTS (armcl) | -mv7M4 --code_state=16 --float_support=none -me --c99 --strict_ansi |

Sources:
- [M] The compiler's own predefined macros (`--preproc_macros`), kept in
  tools/cppcheck_*_predefined.h. Verified.
- [E] An experiment in this project (date given). Verified.
- [U] TI manuals, read 2026-12-26 (page numbers of these revisions):
  - SPRU514AA, TMS320C28x Optimizing C/C++ Compiler User's Guide. This
    revision is for v25.11.0.LTS; SPRU514Z is the one for v22.6.0.LTS.
    The sections used here describe the language and the EABI; recheck
    them against SPRU514Z if a difference is suspected.
  - SPNU151W, ARM Optimizing C/C++ Compiler User's Guide, v20.2.0.LTS
    (matches the compiler in use).
  - SPRU430F, TMS320C28x CPU and Instruction Set Reference Guide.

## 1. Types (C99 J.3.4, J.3.5, J.3.9)

Sizes in bits. On C28x one "byte" (sizeof unit) is 16 bits.

| Item | C28x | CM | Source |
|------|------|----|--------|
| CHAR_BIT | 16 | 8 | M |
| Plain char | signed | unsigned | M |
| short / int | 16 / 16 | 16 / 32 | M |
| long / long long | 32 / 64 | 32 / 64 | M |
| float / double / long double | 32 / 64 / 64 | 32 / 64 / 64 | M |
| Pointer (object and function) | 32 (sizeof = 2); the compiler assumes addresses of globals and functions fit in 22 bits | 32 (sizeof = 4) | U: SPRU514 Table 6-1 p.106; SPNU151 Table 5-1 p.90 |
| size_t / ptrdiff_t | unsigned long / long | unsigned int / int | M |
| uintptr_t | 32-bit unsigned (`__uint32_t`); 16 bits in CLA code (`__TMS320C28XX_CLA__`) | 32-bit unsigned (`__uint32_t`) | Compiler headers, checked 2026-12-26: stdint.h line 47 includes sys/stdint.h, which takes `__uintptr_t` from machine/_types.h (C28x lines 117-121, CM line 122) |
| wchar_t | unsigned long (32) | unsigned short (16) | M |
| Byte order | little-endian | little-endian | M |
| uint8_t, int8_t | do not exist | exist | M (CHAR_BIT 16) |
| Enum underlying type | first of unsigned int, int, unsigned long, long, ... that holds all values: unsigned int for our enums | first of unsigned char, signed char, unsigned short, short, unsigned int, int, ... (--enum_type=packed, the default): unsigned char for our enums | U: SPRU514 6.3.1 p.107; SPNU151 5.5.1 p.91; M (CM) |
| Type of an enum constant (C) | int when the value fits in int | int when the value fits in int | U: same sections |

Consequences for our code:
- Code that must behave the same on both cores follows the MISRA essential
  type model (coding_rules.md section 3). uint8_t is not used in shared
  code; uint_least8_t is (deviations.md D-006).
- Plain char holds characters only, never numbers (its sign differs).
- Enums are never used in data shared between cores or in messages; a
  fixed-width field holds the value (coding_rules.md 7.3). The same enum
  is 16 bits wide on C28x and 8 bits wide on CM.
- An enum parameter is unsigned on both compilers, but our code does not
  rely on that: the channel checks cast to uint32_t and compare once, which
  works for any underlying type.
- Addresses are never stored in uint16_t. When an address must be held in
  an integer, uintptr_t is used (MISRA Rule 11.4, Rule 11.6).

## 2. Integers and arithmetic (C99 J.3.5)

| Item | C28x | CM | Source |
|------|------|----|--------|
| Right shift of a negative signed value | arithmetic (sign extended) | arithmetic (sign extended) | U: SPRU514 6.1.1 J.3.5 p.103; SPNU151 5.1.1 J.3.5 p.84 |
| Conversion to a signed type that cannot hold the value | the bits that do not fit are dropped, no signal | same | U: same pages |
| Signed representation | two's complement, no trap representations | same | U: same pages |

Volatile accesses (J.3.10, SPRU514 p.104, SPNU151 p.85): the compiler
does not change their size and does not reorder two volatile accesses,
but it may reorder a volatile and a non-volatile access, and a
read-modify-write such as `g_count++` can be two accesses. volatile is
therefore not a lock: a variable written by an ISR is written by that ISR
only, and the main code only reads it (coding_rules.md 6.1).

Our code does not depend on these: shifts are done on unsigned values
(MISRA Rule 10.1) and narrowing casts are range-checked (coding_rules.md
3.4). The rows are recorded for Dir 1.1.

## 3. Identifiers (C99 J.3.3)

| Item | C28x | CM | Source |
|------|------|----|--------|
| Significant characters | unlimited | unlimited | U: SPRU514 6.1.1 J.3.3 p.102; SPNU151 5.1.1 J.3.3 p.83 |
| Case sensitive | yes | yes | C99 5.2.4.1 |

The project limits names to 31 characters anyway (coding_rules.md 1.5,
MISRA Rule 5.1).

## 4. Linker behaviour

| Item | C28x | CM | Source |
|------|------|----|--------|
| Two definitions of the same object, both used | link error "symbol redefined" | link error "symbol redefined" | E (2026-12-25) |
| Two definitions of the same object, neither used | link error | the unused copy is dropped silently (`#pragma RETAIN` needed to see the error) | E (2026-12-25) |
| Tentative definitions merged as common symbols | no | no | E (2026-12-25) |

Evidence for MISRA Rule 8.6, together with module-prefixed names
(coding_rules.md 1.4). An unused duplicate is also caught by MISRA Rule 2.8
(Cppcheck unusedVariable).

## 5. Run-time library and debug behaviour

| Item | C28x | CM | Source |
|------|------|----|--------|
| Heap | 0 (--heap_size=0); the build fails if malloc, free or .sysmem are linked | same | E, tools/build_all.sh |
| `__error__` (called by driverlib ASSERT while DEBUG is defined) | device/device.c: ESTOP0. Without an emulator ESTOP0 is treated as a NOP, so `__error__` returns and the program goes on with the invalid value | device/cm.c: `bkpt #0`. Without a debugger this raises a HardFault | Vendor source; U: SPRU430F, ESTOP0, p.193 |
| DEBUG macro | defined in every build (CMakeLists.txt) | same | Build files |

The `__error__` behaviour is not safe. It will be routed to
board_fatal_error() (deviations.md D-004).

## 6. Language extensions (Dir 1.2)

The project is built with --strict_ansi: TI extensions must use their
reserved spelling (`__interrupt`, `__asm`).

| Extension | Where | Why | How it is checked |
|-----------|-------|-----|-------------------|
| `__interrupt` | emb-hal port/f2838x_c28x/hal_timer_f2838x_c28x.c (C28x ISRs); vendor ethernet.h | The compiler saves and restores the full context and returns with IRET | Board test of the tick channels |
| `__asm` | vendor device.c, sysctl.h; EINT, ERTM, ESTOP0, EALLOW, EDIS macros | No C equivalent for these instructions | See section 7 |
| `#pragma` (RETAIN, DATA_SECTION, CODE_SECTION) | vendor code only (none in our code yet) | Placement of code and data | Listed here when our code starts using one |
| Intrinsics (`__disable_interrupts`, `__enable_interrupts`, `__byte`) | vendor code | Single-instruction operations | Vendor code |
| `--relaxed_ansi` for one file | startup_cm.c (vendor) | Vector table | deviations.md D-002 |

## 7. Assembly inventory (Dir 4.2, Dir 4.3)

| Item | File | Why assembly | C interface |
|------|------|--------------|-------------|
| code_start, wait-state setup and branch to _c_int00 | f2838x_codestartbranch.asm (vendor, CPU1/CPU2) | Runs before the C environment exists | Linker entry point (--entry_point=code_start) |
| EINT, ERTM | driverlib macros, used in cpu1_main.c | Enable interrupts / real-time debug mode | Macro; to move into hal_cpu (deviations.md D-005) |
| ESTOP0 | driverlib macro, used in cpu1_main.c and device.c | Debug halt | Macro; to move into hal_cpu (hal_cpu_debug_break) |
| EALLOW, EDIS | driverlib macros and functions | Protected register access | Used inside driverlib only |
| `__asm` in device.c | vendor | Flash and clock setup sequences | Vendor functions |

## 8. Tool notes

Not compiler behaviour, but recorded here so that the analysis results can
be read correctly.

- Cppcheck 2.16 MISRA addon: assigning an element of an array of function
  pointers to a variable of the same type is reported as Rule 11.1. A
  minimal test (2026-12-26) showed this is a false positive. Suppressed
  inline in emb-hal port/f2838x_c28x/hal_timer_f2838x_c28x.c, with the
  reason.
- Cppcheck does not support `__has_include` in C mode. The generated
  predefined headers define it as 1 (reason in the header). Without it no
  file was analysed.
- The Cppcheck MISRA addon follows MISRA C:2012. Rules it misses are
  checked by hand through the pull request checklist (gep.md).
