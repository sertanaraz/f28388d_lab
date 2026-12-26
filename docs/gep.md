# MISRA C:2025 guideline enforcement plan (GEP)

How each MISRA C:2025 guideline is checked in this project, and the
current compliance (MISRA Compliance:2020, sections 3 and 5). Guideline
numbers and categories are from MISRA C:2025 Appendix A. The guideline
titles are not copied; see the MISRA document.

MISRA and MISRA C are registered trademarks of The MISRA Consortium
Limited. This document does not reproduce guideline text.

## Methods

| Code | Method |
|------|--------|
| Cppcheck | Cppcheck 2.16 MISRA addon (based on MISRA C:2012), run by the pre-commit hook and CI |
| core | Cppcheck core checks (--enable=style and others) |
| compiler | TI compiler in --c99 --strict_ansi mode; selected diagnostics are errors |
| build | tools/build_all.sh checks (for example the .map check) |
| review | Pull request checklist (.github/pull_request_template.md) |
| rules | Coding pattern in coding_rules.md |
| test | Unit tests (planned: Ceedling, coverage, sanitizers) |

The addon uses MISRA C:2012 numbers. Where C:2025 moved a rule, the addon
check is used under the new number: C:2012 Rule 21.1 is used for Rule
20.15, Rule 21.2 for Rule 5.10, Rule 11.7 for Rule 11.4. C:2012 Rules 1.2
and 17.6 are not in C:2025.

"review" after Cppcheck means our own test set (2026-12-23) showed that the
addon misses some cases of the rule; the PR checklist covers them.

## Category changes (MISRA Compliance:2020, section 5)

| Guideline | MISRA category | Project category | Reason |
|-----------|----------------|------------------|--------|
| Rule 15.5 | Disapplied | Required | Single exit point at the end (coding_rules.md 5.1) |

No guideline is disapplied in this project.

## Guidelines

| Guideline | Category | Method | Status |
|-----------|----------|--------|--------|
| Dir 1.1 | Required | implementation_defined.md sections 1-5 | Partly: some rows "to verify" |
| Dir 1.2 | Advisory | implementation_defined.md section 6; --strict_ansi | Compliant (D-005 temporary) |
| Dir 2.1 | Required | Build of all cores in the pre-commit hook; CI build planned | Compliant |
| Dir 3.1 | Required | Public API contracts in the .h files; no formal requirements document | Partly |
| Dir 4.1 | Required | PR checklist "Run-time failures"; Cppcheck core; unit tests (planned) | Compliant |
| Dir 4.2 | Advisory | implementation_defined.md section 7 | Compliant |
| Dir 4.3 | Required | Review; assembly only in port files | Deviation D-005 (temporary) |
| Dir 4.4 | Advisory | Review (PR checklist) | Compliant |
| Dir 4.5 | Advisory | Review (PR checklist) | Compliant |
| Dir 4.6 | Advisory | Review; Cppcheck 4.6-like checks via 10.x; uint_least8_t on C28x | Compliant (D-006) |
| Dir 4.7 | Required | Review (PR checklist); coding_rules.md 5.5 | Compliant |
| Dir 4.8 | Advisory | Opaque types for object drivers (coding_rules.md 1.8); review | Compliant |
| Dir 4.9 | Advisory | Review | Compliant |
| Dir 4.10 | Required | Include guards (template); guard check script (planned) | Compliant |
| Dir 4.11 | Required | Public functions check parameters; driverlib ranges checked in source (PR checklist) | Compliant |
| Dir 4.12 | Required | --heap_size=0; build_all.sh fails on malloc/free/.sysmem in the .map | Compliant |
| Dir 4.13 | Advisory | Init-once and NOT_INIT checks (hal_timer); hal_i2c planned | Partly |
| Dir 4.14 | Required | Device drivers validate received data (coding_rules.md 7.1); PR checklist | Compliant (no external data yet) |
| Dir 4.15 | Required | No floating-point in our code | N/A |
| Dir 5.1 | Required | ISR-shared data volatile, atomic access documented (coding_rules.md 6.1); IPC protocol (planned) | Compliant |
| Dir 5.2 | Required | Timeouts on every wait; no waits in ISRs (coding_rules.md 7.4) | Compliant |
| Dir 5.3 | Required | No threads (bare-metal) | N/A |
| Rule 1.1 | Required | --c99 --strict_ansi; TI diagnostics; vendor warnings visible | Deviation D-002, D-003 |
| Rule 1.3 | Required | core checks (UB: shifts, overflow, null deref) | Compliant |
| Rule 1.4 | Required | Cppcheck addon; C99 only (no C11 features) | Compliant |
| Rule 1.5 | Required | Appendix F items through Rules 8.2, 8.8, 20.15 (Cppcheck) and coding_rules.md 1.1 (review); F items 6, 8, 9, 10 N/A | Compliant |
| Rule 2.1 | Required | core (unreachable code) + TI unreachable warning | Compliant |
| Rule 2.2 | Required | Cppcheck + review | Compliant |
| Rule 2.3 | Advisory | Cppcheck addon; emb-hal analysed with its unit tests | Compliant |
| Rule 2.4 | Advisory | Cppcheck | Compliant |
| Rule 2.5 | Advisory | Cppcheck addon; emb-hal analysed with its unit tests | Compliant |
| Rule 2.6 | Advisory | core (unusedLabel) | Compliant |
| Rule 2.7 | Advisory | Cppcheck | Compliant |
| Rule 2.8 | Advisory | core (unusedVariable) | Compliant |
| Rule 3.1 | Required | Cppcheck | Compliant |
| Rule 3.2 | Required | Cppcheck | Compliant |
| Rule 4.1 | Required | Cppcheck | Compliant |
| Rule 4.2 | Advisory | Cppcheck | Compliant |
| Rule 5.1 | Required | Cppcheck | Compliant |
| Rule 5.2 | Required | Cppcheck | Compliant |
| Rule 5.3 | Required | core (shadowVariable) | Compliant |
| Rule 5.4 | Required | Cppcheck | Compliant |
| Rule 5.5 | Required | Cppcheck | Compliant |
| Rule 5.6 | Required | Cppcheck | Compliant |
| Rule 5.7 | Required | Cppcheck | Compliant |
| Rule 5.8 | Required | Cppcheck | Compliant |
| Rule 5.9 | Advisory | Cppcheck | Compliant |
| Rule 5.10 | Required | Cppcheck (as C:2012 Rule 21.2) + review; reserved names used only by vendor code | Deviation D-004 (vendor) |
| Rule 6.1 | Required | Cppcheck | Compliant |
| Rule 6.2 | Required | Cppcheck | Compliant |
| Rule 6.3 | Required | review | Compliant |
| Rule 7.1 | Required | Cppcheck + review | Compliant |
| Rule 7.2 | Required | Cppcheck | Compliant |
| Rule 7.3 | Required | Cppcheck | Compliant |
| Rule 7.4 | Required | Cppcheck | Compliant |
| Rule 7.5 | Mandatory | integer constant macros (UINT16_C, ...) not used | N/A |
| Rule 7.6 | Required | integer constant macros (UINT16_C, ...) not used | N/A |
| Rule 8.1 | Required | Cppcheck | Compliant |
| Rule 8.2 | Required | Cppcheck | Compliant |
| Rule 8.3 | Required | review | Compliant |
| Rule 8.4 | Required | Cppcheck | Compliant |
| Rule 8.5 | Required | Cppcheck | Compliant |
| Rule 8.6 | Required | Linkers reject duplicate definitions (implementation_defined.md section 4); module prefixes | Compliant |
| Rule 8.7 | Advisory | Cppcheck addon; emb-hal analysed with its unit tests (no rule disapplied) | Compliant |
| Rule 8.8 | Required | Cppcheck + review | Compliant |
| Rule 8.9 | Advisory | Cppcheck | Compliant |
| Rule 8.10 | Required | Cppcheck + review | Compliant |
| Rule 8.11 | Advisory | Cppcheck | Compliant |
| Rule 8.12 | Required | Cppcheck | Compliant |
| Rule 8.13 | Advisory | core (constParameter, constVariable) | Compliant |
| Rule 8.14 | Required | Cppcheck | Compliant |
| Rule 8.15 | Required | C11 _Alignas not used (C99 project) | N/A |
| Rule 8.16 | Advisory | C11 _Alignas not used (C99 project) | N/A |
| Rule 8.17 | Advisory | C11 _Alignas not used (C99 project) | N/A |
| Rule 8.18 | Required | review | Compliant |
| Rule 8.19 | Advisory | review | Compliant |
| Rule 9.1 | Mandatory | core (uninitvar) | Compliant |
| Rule 9.2 | Required | Cppcheck + review | Compliant |
| Rule 9.3 | Required | Cppcheck + review | Compliant |
| Rule 9.4 | Required | Cppcheck + review | Compliant |
| Rule 9.5 | Required | Cppcheck + review | Compliant |
| Rule 9.6 | Required | chained designators not used | N/A |
| Rule 9.7 | Mandatory | C11 _Atomic not used (C99 project) | N/A |
| Rule 10.1 | Required | Cppcheck + review | Compliant |
| Rule 10.2 | Required | Cppcheck + review | Compliant |
| Rule 10.3 | Required | Cppcheck + review | Compliant |
| Rule 10.4 | Required | Cppcheck | Compliant |
| Rule 10.5 | Advisory | Cppcheck | Compliant |
| Rule 10.6 | Required | Cppcheck | Compliant |
| Rule 10.7 | Required | Cppcheck | Compliant |
| Rule 10.8 | Required | Cppcheck | Compliant |
| Rule 11.1 | Required | Cppcheck addon (one documented false positive, implementation_defined.md section 8) | Compliant |
| Rule 11.2 | Required | Cppcheck | Compliant |
| Rule 11.3 | Required | Cppcheck | Compliant |
| Rule 11.4 | Required | Register access only through driverlib (coding_rules.md 7.5); Cppcheck addon | Compliant |
| Rule 11.5 | Advisory | Cppcheck | Compliant |
| Rule 11.6 | Required | Cppcheck | Compliant |
| Rule 11.8 | Required | Cppcheck | Compliant |
| Rule 11.9 | Required | Cppcheck | Compliant |
| Rule 11.10 | Required | C11 _Atomic not used (C99 project) | N/A |
| Rule 11.11 | Required | Review (PR checklist "Cppcheck gaps"); addon has no check | Compliant |
| Rule 12.1 | Advisory | Cppcheck | Compliant |
| Rule 12.2 | Required | Cppcheck | Compliant |
| Rule 12.3 | Advisory | Cppcheck | Compliant |
| Rule 12.4 | Advisory | Cppcheck | Compliant |
| Rule 12.5 | Mandatory | core (sizeofwithsilentarraypointer) | Compliant |
| Rule 12.6 | Required | C11 _Atomic not used (C99 project) | N/A |
| Rule 13.1 | Required | Cppcheck + review | Compliant |
| Rule 13.2 | Required | core (unknownEvaluationOrder), simple cases only | Compliant |
| Rule 13.3 | Advisory | Cppcheck | Compliant |
| Rule 13.4 | Advisory | Cppcheck | Compliant |
| Rule 13.5 | Required | Cppcheck | Compliant |
| Rule 13.6 | Required | Cppcheck | Compliant |
| Rule 14.1 | Required | Cppcheck | Compliant |
| Rule 14.2 | Required | Cppcheck | Compliant |
| Rule 14.3 | Required | core (knownConditionTrueFalse) | Compliant |
| Rule 14.4 | Required | Cppcheck | Compliant |
| Rule 15.1 | Advisory | Cppcheck | Compliant |
| Rule 15.2 | Required | Cppcheck | Compliant |
| Rule 15.3 | Required | Cppcheck | Compliant |
| Rule 15.4 | Advisory | Cppcheck | Compliant |
| Rule 15.5 | Required (was Disapplied) | Cppcheck addon (findings not suppressed); coding_rules.md 5.1 | Compliant |
| Rule 15.6 | Required | Cppcheck | Compliant |
| Rule 15.7 | Required | Cppcheck | Compliant |
| Rule 16.1 | Required | Cppcheck | Compliant |
| Rule 16.2 | Required | Cppcheck | Compliant |
| Rule 16.3 | Required | Cppcheck | Compliant |
| Rule 16.4 | Required | Cppcheck | Compliant |
| Rule 16.5 | Required | Cppcheck | Compliant |
| Rule 16.6 | Required | Cppcheck | Compliant |
| Rule 16.7 | Required | Cppcheck | Compliant |
| Rule 17.1 | Required | Cppcheck | Compliant |
| Rule 17.2 | Required | Cppcheck addon (direct only); call graph analysis (planned) | Compliant |
| Rule 17.3 | Mandatory | C99 mode: implicit declaration is TI error #20 | Compliant |
| Rule 17.4 | Mandatory | TI #994 as error (--diag_error=994) | Compliant |
| Rule 17.5 | Required | core (argumentSize) | Compliant |
| Rule 17.7 | Required | Cppcheck | Compliant |
| Rule 17.8 | Advisory | Cppcheck | Compliant |
| Rule 17.9 | Mandatory | C11 _Noreturn not used (C99 project) | N/A |
| Rule 17.10 | Required | C11 _Noreturn not used (C99 project) | N/A |
| Rule 17.11 | Advisory | C11 _Noreturn not used (C99 project) | N/A |
| Rule 17.12 | Advisory | review | Compliant |
| Rule 17.13 | Required | review | Compliant |
| Rule 18.1 | Required | core (arrayIndexOutOfBounds) | Compliant |
| Rule 18.2 | Required | core (comparePointers) | Compliant |
| Rule 18.3 | Required | core (comparePointers) | Compliant |
| Rule 18.4 | Advisory | Cppcheck | Compliant |
| Rule 18.5 | Advisory | Cppcheck | Compliant |
| Rule 18.6 | Required | core (danglingLifetime) | Compliant |
| Rule 18.7 | Required | Cppcheck | Compliant |
| Rule 18.8 | Required | Cppcheck | Compliant |
| Rule 18.9 | Required | no objects with temporary lifetime in array form (C11 rule) | N/A |
| Rule 18.10 | Mandatory | review | Compliant |
| Rule 19.1 | Mandatory | core (overlappingWriteFunction) | Compliant |
| Rule 19.2 | Advisory | Cppcheck | Compliant |
| Rule 19.3 | Required | review | Compliant |
| Rule 20.1 | Advisory | Cppcheck | Compliant |
| Rule 20.2 | Required | Cppcheck | Compliant |
| Rule 20.3 | Required | Cppcheck | Compliant |
| Rule 20.4 | Required | Cppcheck | Compliant |
| Rule 20.5 | Advisory | Cppcheck | Compliant |
| Rule 20.6 | Required | review | Compliant |
| Rule 20.7 | Required | Cppcheck | Compliant |
| Rule 20.8 | Required | Cppcheck | Compliant |
| Rule 20.9 | Required | Cppcheck | Compliant |
| Rule 20.10 | Advisory | Cppcheck | Compliant |
| Rule 20.11 | Required | Cppcheck | Compliant |
| Rule 20.12 | Required | Cppcheck | Compliant |
| Rule 20.13 | Required | Cppcheck | Compliant |
| Rule 20.14 | Required | Cppcheck | Compliant |
| Rule 20.15 | Required | Cppcheck (as C:2012 Rule 21.1) + guard check script (planned) | Compliant |
| Rule 21.3 | Required | Cppcheck addon; .map check in build_all.sh | Compliant |
| Rule 21.4 | Required | Cppcheck | Compliant |
| Rule 21.5 | Required | Cppcheck | Compliant |
| Rule 21.6 | Required | Cppcheck | Compliant |
| Rule 21.7 | Required | Cppcheck | Compliant |
| Rule 21.8 | Required | Cppcheck addon; coding_rules.md 9.1 | Compliant |
| Rule 21.9 | Required | Cppcheck | Compliant |
| Rule 21.10 | Required | Cppcheck | Compliant |
| Rule 21.11 | Advisory | <tgmath.h> not used | N/A |
| Rule 21.12 | Required | Cppcheck | Compliant |
| Rule 21.13 | Mandatory | <ctype.h> not used | N/A |
| Rule 21.14 | Required | Cppcheck | Compliant |
| Rule 21.15 | Required | Cppcheck | Compliant |
| Rule 21.16 | Required | Cppcheck | Compliant |
| Rule 21.17 | Mandatory | core (bufferAccessOutOfBounds) | Compliant |
| Rule 21.18 | Mandatory | core (bufferAccessOutOfBounds) | Compliant |
| Rule 21.19 | Mandatory | localeconv, getenv, setlocale, strerror, time functions not used | N/A |
| Rule 21.20 | Mandatory | localeconv, getenv, setlocale, strerror, time functions not used | N/A |
| Rule 21.21 | Required | Cppcheck | Compliant |
| Rule 21.22 | Mandatory | <tgmath.h> not used | N/A |
| Rule 21.23 | Required | <tgmath.h> not used | N/A |
| Rule 21.24 | Required | review | Compliant |
| Rule 21.25 | Required | C11 _Atomic not used (C99 project) | N/A |
| Rule 21.26 | Required | C11 threads not used (bare-metal) | N/A |
| Rule 22.1 | Required | core (resource leaks) | Compliant |
| Rule 22.2 | Mandatory | no dynamic memory (Dir 4.12) | N/A |
| Rule 22.3 | Required | no <stdio.h> (Rule 21.6) | N/A |
| Rule 22.4 | Mandatory | no <stdio.h> (Rule 21.6) | N/A |
| Rule 22.5 | Mandatory | no <stdio.h> (Rule 21.6) | N/A |
| Rule 22.6 | Mandatory | no <stdio.h> (Rule 21.6) | N/A |
| Rule 22.7 | Required | no <stdio.h> (Rule 21.6) | N/A |
| Rule 22.8 | Required | errno-setting functions not used | N/A |
| Rule 22.9 | Required | errno-setting functions not used | N/A |
| Rule 22.10 | Required | errno-setting functions not used | N/A |
| Rule 22.11 | Required | C11 threads not used (bare-metal) | N/A |
| Rule 22.12 | Mandatory | C11 threads not used (bare-metal) | N/A |
| Rule 22.13 | Required | C11 threads not used (bare-metal) | N/A |
| Rule 22.14 | Mandatory | C11 threads not used (bare-metal) | N/A |
| Rule 22.15 | Required | C11 threads not used (bare-metal) | N/A |
| Rule 22.16 | Required | C11 threads not used (bare-metal) | N/A |
| Rule 22.17 | Required | C11 threads not used (bare-metal) | N/A |
| Rule 22.18 | Required | C11 threads not used (bare-metal) | N/A |
| Rule 22.19 | Required | C11 threads not used (bare-metal) | N/A |
| Rule 22.20 | Mandatory | C11 threads not used (bare-metal) | N/A |
| Rule 23.1 | Advisory | C11 _Generic not used (C99 project) | N/A |
| Rule 23.2 | Required | C11 _Generic not used (C99 project) | N/A |
| Rule 23.3 | Advisory | C11 _Generic not used (C99 project) | N/A |
| Rule 23.4 | Required | C11 _Generic not used (C99 project) | N/A |
| Rule 23.5 | Advisory | C11 _Generic not used (C99 project) | N/A |
| Rule 23.6 | Required | C11 _Generic not used (C99 project) | N/A |
| Rule 23.7 | Advisory | C11 _Generic not used (C99 project) | N/A |
| Rule 23.8 | Required | C11 _Generic not used (C99 project) | N/A |

## Summary


223 guidelines: 22 Mandatory, 154 Required, 46 Advisory, 1 Disapplied.
