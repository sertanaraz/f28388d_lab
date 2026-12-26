# Deviations from BARR-C:2018 and MISRA C:2025

Each deviation is a known, accepted difference from a rule, with its scope,
its reason and what limits the risk (MISRA Compliance:2020, section 4).
A deviation marked "Temporary" is removed by the work named in its
mitigation.

## Scope

Vendor code is outside the scope of both standards: device/ (including
driverlib and driverlib_cm) and startup_cm.c, from C2000Ware 6.00.01.00.
It is not reformatted and is not analysed by Cppcheck. The changes made to
it are listed in vendor_changes.md. The rows below marked "vendor" record
where vendor code still affects our build.

## MISRA C:2025

| ID | Rule | Scope | Deviation | Rationale | Mitigation |
|----|------|-------|-----------|-----------|------------|
| D-002 | BARR-C 1.1, MISRA Rule 1.1 | f28388d_lab_cm/startup_cm.c (vendor) | Built with --relaxed_ansi (file-level option in CMake) | The vector table stores the initial stack pointer as a function pointer; strict mode rejects this conversion | Limited to this one vendor file; every other file uses --strict_ansi |
| D-003 | Rule 1.1 | device/driverlib/emif.h, mcan.h (vendor, CPU1 and CPU2) | Enum constants above INT_MAX (C99 constraint); the compiler reports warning #67 | Vendor headers, included through driverlib.h | These enums are not used by our code. The warning stays visible until vendor warnings are handled (then suppressed for vendor headers only) |
| D-004 | Rule 5.10 | device/device.c, device/cm.c (vendor) | `__error__` (reserved name) is defined in vendor code; driverlib ASSERT calls it while DEBUG is defined | Required by driverlib debug.h | Our code neither defines nor calls `__error__`. Its behaviour (ESTOP0 / bkpt) is described in implementation_defined.md. To be routed to board_fatal_error() |
| D-005 | Dir 4.3, Dir 1.2 | f28388d_lab_cpu1/cpu1_main.c | EINT and ESTOP0 (assembly macros) used directly in main. Temporary | No hal_cpu module yet | Removed when hal_cpu is written (hal_cpu_enable_interrupts(), hal_cpu_debug_break()) |

Rule 15.5 is not a deviation: MISRA C:2025 disapplies it, and this project
applies it as Required (gep.md, coding_rules.md 5.1).

## BARR-C:2018

| ID | Rule | Scope | Deviation | Rationale | Mitigation |
|----|------|-------|-----------|-----------|------------|
| D-001 | 8.3(a) | All own code | break is indented with the case body, not aligned with case | clang-format cannot align break with case | Cppcheck MISRA 16.3 check for a missing break |
| D-006 | 5.2(a) | C28x code | uint_least8_t is used where BARR-C asks for uint8_t | C28x has no 8-bit type (CHAR_BIT is 16), so uint8_t does not exist | The least type is 16 bits on C28x: code must not rely on 8-bit wrap; values are masked with 0xFFU where a byte is meant |
| D-007 | 4.2(a) | *_main.c | The main files have no header file | Nothing in main is used by another file | None needed |
| D-008 | 3.1(j) | All own code | A space before ( only in function definitions, not in prototypes or calls | Project style, set in .clang-format | Applied by clang-format, checked by the pre-commit hook |
| D-009 | 6.5 (example) | All own code | The storage class is written first (`static uint8_t prev`), not after the type as in the BARR-C example | Writing it elsewhere is obsolescent in C99; MISRA Rule 1.5 wins | coding_rules.md 1.1 |
| D-010 | Function layout (Appendix C) | All own code | The return type is on the same line as the function name | Project style decision | Applied by clang-format |
