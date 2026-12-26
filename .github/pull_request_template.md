## Summary

<!-- What does this change do, and why? -->

## Review checklist

Tick each item, or explain below why it does not apply (N/A + reason).

### Build and tools
- [ ] All cores build and Cppcheck reports no findings; the Cppcheck
      self-test passed (pre-commit hook passed) (Rule 1.1, Dir 4.12).
- [ ] Every Cppcheck suppression has a written reason; a false positive is
      confirmed with a minimal test, not assumed.
- [ ] No new deviation, or the new deviation is recorded in docs/deviations.md
      (MISRA Compliance:2020).

### Run-time failures (MISRA Dir 4.1)
- [ ] Arithmetic: no overflow, division by zero or bits lost by shifts
      (Dir 4.1, Rule 12.2, Rule 12.4).
- [ ] Integer promotion: mixed widths and signedness are converted explicitly
      before the operation (int is 16 bits on C28x, 32 bits on CM and STM32)
      (Rule 10.1, Rule 10.3, Rule 10.4, Rule 10.8).
- [ ] Constants that can exceed 16 bits use the UL suffix (Rule 12.4).
- [ ] Every cast has a comment that says why the value fits (BARR-C 1.6.a).
- [ ] Array indices are checked before use (Dir 4.1, Rule 18.1).
- [ ] No dynamic memory (Dir 4.12, Rule 21.3).
- [ ] Parameters are checked before they are passed to library functions, and
      the valid ranges of the called driverlib functions were checked in their
      source (Dir 4.11).
- [ ] Data from outside (I2C, IPC messages, UART/CAN/Ethernet length fields,
      ADC) is validated before use (Dir 4.14).
- [ ] Pointer arithmetic: arrays are accessed by index, no +, -, += or -= on
      pointers (Rule 18.4).
- [ ] Pointers are checked for NULL before they are dereferenced, or the reason
      for not checking is documented (Dir 4.1, Rule 2.1).

### Side effects and shared data (MISRA Dir 5.1)
- [ ] A volatile variable or a register is read at most once in an expression
      (Rule 13.2).
- [ ] No ++ or -- inside another expression (Rule 13.3).
- [ ] No function call with side effects, no volatile or register read on the
      right side of && or || (Rule 13.5).
- [ ] Initializer lists have no function calls, ++/--, assignments or volatile
      reads (Rule 13.1).
- [ ] Variables shared with an ISR are volatile, and a comment says why the
      access is atomic (Dir 5.1).

### Errors and code (MISRA Dir 4.3, 4.4, 4.5, 4.7)
- [ ] Every returned error code is tested in a meaningful way; every (void)
      cast has a comment that says why the value can be ignored
      (Dir 4.7, Rule 17.7).
- [ ] One return per function, at the end (Rule 15.5, project rule).
- [ ] Function parameters are not modified (Rule 17.8).
- [ ] Function addresses are taken with & (Rule 17.12).
- [ ] Assembly only in port files, encapsulated in functions or macros
      (Dir 4.3).
- [ ] No commented-out code (Dir 4.4).
- [ ] No identifiers that can be confused (case, underscore, O/0, l/1, rn/m)
      (Dir 4.5).

### Cppcheck gaps (check by hand: the addon misses these)
- [ ] No bitwise operation on a signed value, no unary minus on an unsigned
      value, no non-Boolean value with &&, || or ! (Rule 10.1).
- [ ] No signed value assigned to an unsigned object (Rule 10.3).
- [ ] Pointers are tested against NULL explicitly: (NULL == p), not !p or
      (p) (Rule 11.11).
- [ ] File-scope arrays are fully and correctly initialized, enum-indexed
      tables use designated initializers (Rule 9.2 to 9.5).
- [ ] No octal constants (Rule 7.1).
- [ ] No dead assignments (Rule 2.2).
- [ ] static is used on both the prototype and the definition of private
      functions; inline functions are static (Rule 8.8, Rule 8.10).

### Documentation
- [ ] Public functions are documented in the .h, static functions in the .c.
- [ ] No test-only code in product code (or it is marked TODO and tracked).
