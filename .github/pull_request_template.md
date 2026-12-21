## Summary

<!-- What does this change do, and why? -->

## Review checklist

Tick each item, or explain below why it does not apply.

### Build and tools
- [ ] All cores build and Cppcheck reports no findings (pre-commit hook passed).
- [ ] No new deviation, or the new deviation is recorded in docs/deviations.md.

### Run-time failures (MISRA Dir 4.1)
- [ ] Arithmetic: no overflow, division by zero or bits lost by shifts.
- [ ] Integer promotion: mixed widths and signedness are converted explicitly
      before the operation (int is 16 bits on C28x, 32 bits on CM and STM32).
- [ ] Array indices are checked before use.
- [ ] No dynamic memory.
- [ ] Parameters are checked before they are passed to library functions.
- [ ] Pointer arithmetic stays within the same array.
- [ ] Pointers are checked for NULL before they are dereferenced, or the reason
      for not checking is documented.

### Errors and code (MISRA Dir 4.3, 4.4, 4.5, 4.7)
- [ ] Every returned error code is tested in a meaningful way.
- [ ] Assembly only in port files, encapsulated in functions or macros.
- [ ] No commented-out code.
- [ ] No identifiers that can be confused (case, underscore, O/0, l/1, rn/m).

### Documentation
- [ ] Public functions are documented in the .h, static functions in the .c.
- [ ] No test-only code in product code (or it is marked TODO and tracked).
