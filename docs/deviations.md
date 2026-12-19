# Deviations from BARR-C:2018 and MISRA C

| ID | Rule | Scope | Deviation | Rationale | Mitigation |
|----|------|-------|-----------|-----------|------------|
| D-001 | BARR-C 8.3(a) | All own code | break is indented with the case body, not aligned with case | clang-format cannot align break with case | Cppcheck MISRA C 16.3 check for a missing break |
| D-002 | BARR-C 1.1 (strict ANSI) | f28388d_lab_cm/startup_cm.c (vendor) | File is built with --relaxed_ansi (file-level CCS option) | Vector table stores the initial stack pointer as a function pointer; strict mode rejects this conversion | Limited to this one vendor file; all other files use --strict_ansi |
