# Coding rules

Project rules for our own code. They add to BARR-C:2018 and MISRA C:2025
and settle the points where those leave a choice. MISRA wins when MISRA
and BARR-C conflict. Vendor code (device/, driverlib, startup_cm.c) is
out of scope (see deviations.md).

The rule references in brackets say where each rule comes from.

## 1. Declarations and names

1.1 The storage class (static, extern, typedef) is always written first:
    `static uint16_t g_count`, never `uint16_t static g_count`. This
    overrides the BARR-C 6.5 example. [MISRA Rule 1.5, Appendix F]

1.2 Private functions are static in both the prototype and the
    definition. Inline functions are always static inline.
    [MISRA Rule 8.8, Rule 8.10]

1.3 A function without parameters is declared with (void). Parameter
    types are always written inside the parentheses. [MISRA Rule 8.2]

1.4 Every name with linkage is unique in the whole project. Static
    functions and file-scope variables also carry the module prefix:
    `hal_i2c_wait_stop()`, `g_i2c_state`. [MISRA Rule 5.8, Rule 5.9]

1.5 Names are at most 31 characters long, for portability, although the
    TI compilers accept longer names. [BARR-C 6.1(d), 7.1(d),
    MISRA Rule 5.1]

1.6 Variable prefixes, in this order: `g` (file scope or global), then
    `p` or `pp` (pointer), then `b` (Boolean) or `h` (handle). Boolean
    names read as a question: `b_is_ready`, `gb_timer_initialized`.
    [BARR-C 7.1(j)-(m)]

1.7 Interrupt service routines end with `_isr`, are static and are
    placed at the end of the file. [BARR-C 6.5]

1.8 The struct tag of an opaque type has the same name as its typedef:
    `typedef struct lcd1602_t lcd1602_t;` in the .h, the members in the
    .c only. The pointer is not hidden in the typedef. [MISRA Dir 4.8,
    Rule 5.7]

## 2. Initialization

2.1 No global or static variable is left without an initializer. Even a
    zero is written on purpose: `static uint16_t g_count = 0U;`.
    [MISRA Rule 9.1]

2.2 Designated initializers are used where the meaning comes from the
    member name or the index: configuration structs and tables indexed by
    an enum. Plain positional initialization is used for simple lists of
    values whose meaning comes from their order. [MISRA Rule 9.2 to 9.5]

        static const uint32_t g_i2c_base[HAL_I2C_C28X_COUNT] = {
                [HAL_I2C_0] = I2CA_BASE,
                [HAL_I2C_1] = I2CB_BASE};

2.3 With designated initializers: each member at most once, in the order
    of the definition, never mixed with positional values, and enum
    members get enum constants, not 0. [MISRA Rule 9.4, Rule 10.3]

2.4 Initializer lists contain no function call, no ++ or --, no
    assignment and no volatile or register read. A value that comes from
    a function is first stored in a local variable. [MISRA Rule 13.1]

## 3. Types, constants and arithmetic

3.1 int is 16 bits on C28x and 32 bits on CM and STM32. Mixed widths and
    mixed signedness are converted explicitly before the operation, not
    after it: `((uint32_t)a) << 8U`. [MISRA Rule 10.1 to 10.8,
    Appendix D]

3.2 Constant expressions that can exceed 16 bits use the UL suffix or a
    (uint32_t) cast: `10000UL + 60000UL`. On C28x `10000U + 60000U` wraps
    to 4464. [MISRA Rule 12.4]

3.3 Bit masks are written as hex constants:
    `#define HAL_I2C_FLAG_X (0x1000U)`. The `1U << n` pattern is not
    used: the essential type of 1U is unsigned char, so `1U << 10U` is
    compliant on C28x and a violation on CM. When a shift is needed, the
    left operand is widened first (`(uint32_t)1U << 20U`). A shift by a
    variable amount is range-checked or documented as a precondition.
    [MISRA Rule 12.2]

3.4 Every cast has a comment that says why the value fits or why the
    conversion is safe. [BARR-C 1.6(a), MISRA Rule 10.8]

3.5 A digit is converted to a character through an int-rank type:
    `const uint16_t digit = (uint16_t)(value % 10U);` then
    `'0' + digit`. With a uint32_t value, `'0' + (value % 10U)` is a
    violation on C28x (uint32_t is unsigned long there). [MISRA Rule 10.2]

3.6 Bit-fields are avoided; masks and shifts are used instead. If one is
    ever needed: unsigned int type, at most 16 bits per field, no signed
    bit-fields, and a note that the bit order depends on the compiler.
    [MISRA Rule 6.1, BARR-C 5.3(a), 5.5(b)]

3.7 No dynamic memory: no malloc, calloc, realloc or free. The heap size
    is 0 and the build fails if they are linked. [MISRA Dir 4.12,
    Rule 21.3]

## 4. Expressions and statements

4.1 ++ and -- are always statements of their own:
    `p_rx[index] = data; index++;`. Not `p_rx[index++]`, not as a
    function argument. Waiting loops use
    `while (0U < timeout) { ...; timeout--; }`, not
    `while (timeout-- > 0U)` (which leaves timeout wrapped).
    [MISRA Rule 13.3]

4.2 A volatile variable or a register is read at most once in an
    expression. When the value is needed more than once, it is copied
    first: `const uint32_t now = g_timer_ticks;`. No ++ or -- in a macro
    argument and no side effects in function arguments.
    [MISRA Rule 13.2]

4.3 The right side of && and || has no side effect: no function call
    with side effects and no volatile or register read. Error chains use
    `if (OK == result) { result = f(); }`. [MISRA Rule 13.5]

4.4 Pointers are tested against NULL explicitly: `(NULL == p_data)`,
    `(NULL != p) && ...`. Not `!p`, not `if (p)`. [MISRA Rule 11.11,
    Rule 14.4]

4.5 A function address is always taken with &:
    `Interrupt_register(INT_TIMER0, &hal_timer_cputimer0_isr)`. A
    function name is used either with & or with (). [MISRA Rule 17.12]

4.6 Arrays are accessed by index: `buf[i]`. To start in the middle of an
    array, `&buf[i]` is used, not `buf + i`. `&buf` (a pointer to the
    whole array) is not used. No +, -, += or -= on pointers.
    [MISRA Rule 18.4]

4.7 Code is selected for a compile-time configuration with #if, not with
    `if (CONFIG_CONSTANT ...)`. Flags changed by an ISR are volatile.
    [MISRA Rule 14.3]

## 5. Functions and control flow

5.1 One return per function, at the end. The result variable is passed
    down a chain: `if (HAL_I2C_OK == result) { result = ...; }`. No goto.
    MISRA C:2025 lists Rule 15.5 as disapplied; this project applies it
    as Required. [MISRA Rule 15.5, project decision]

5.2 A loop has at most one break. A result variable in the loop
    condition is preferred:
    `while ((0U < timeout) && (HAL_I2C_ERR_TIMEOUT == result))`.
    [MISRA Rule 15.4]

5.3 Every switch has a default, placed last, that treats an unexpected
    value as an error (for example `result = HAL_I2C_ERR_PARAM;`), even
    when all enum values are covered. Every clause, default included,
    ends with an unconditional break. No return inside a case.
    [MISRA Rule 16.4, Rule 16.5, Rule 15.5]

5.4 Function parameters are never modified. A local copy is used:
    `uint32_t remaining = timeout;`. To walk a buffer, an index is used,
    not a moving pointer. The data a pointer parameter points to (an
    output parameter) can be written. [MISRA Rule 17.8]

5.5 Every returned status code is tested. A `(void)` cast is allowed
    only with a comment that says why the value can be ignored (for
    example memset). [MISRA Rule 17.7, Dir 4.7]

5.6 Public functions check all their parameters. Static functions do
    not repeat the checks: their preconditions are the caller's
    responsibility and are documented in their Doxygen comment.
    [MISRA Dir 4.1, Dir 4.11, Rule 2.1]

5.7 main ends with `for (;;)`. No `return 0;` after it (unreachable).
    [MISRA Rule 2.1, Rule 17.4, BARR-C 8.4(c)]

5.8 No recursion, direct or through function pointers. [MISRA Rule 17.2]

## 6. Interrupts, callbacks and shared data

6.1 Variables shared between an ISR and the main code are volatile, and a
    comment says why the access is atomic (on C28x a 32-bit aligned read
    is one MOVL). [MISRA Dir 5.1]

6.2 A callback called from an interrupt is short and does not wait: it
    sets a flag or stores a value; the work is done in the main loop. A
    callback does not call functions of the driver that called it.
    [MISRA Dir 5.1, Rule 17.2]

6.3 Volatile buffers are not passed to memcpy, memset or other functions
    that take a non-volatile pointer; they are copied element by element.
    Const data is not passed to a non-const pointer parameter by a cast;
    a local copy is used. [MISRA Rule 11.8]

6.4 Drivers do not store the caller's pointers (configuration structs,
    buffers); they copy the values. An asynchronous API that must keep a
    buffer address documents "Buffer must remain valid until the transfer
    completes". [MISRA Rule 18.6]

## 7. Data from outside and between cores

7.1 Received data (I2C, IPC, UART/CAN/Ethernet length fields, ADC) is
    range-checked, and CRC-checked where a CRC exists, before it is used.
    The HAL only moves the bytes; the device driver, which knows their
    meaning, checks them. [MISRA Dir 4.14]

7.2 Received bytes are combined with shifts and masks, never by casting a
    byte pointer to a wider type:
    `((uint32_t)p_rx[0] << 24U) | ...`. [MISRA Rule 11.3]

7.3 Messages between C28x and CM are packed and unpacked with shifts and
    masks. No struct is cast onto shared memory, and no enum type is used
    in a shared struct or message: a fixed-width field (for example
    uint16_t) holds the enum value. The two cores have different char,
    int, enum sizes and alignment. [MISRA Rule 11.3, Dir 5.1]

7.4 Every wait for another core has a timeout. The handshake order
    between cores is fixed and documented. No waiting inside an ISR.
    [MISRA Dir 5.2]

7.5 Direct register access (integer to pointer) happens only in the HAL
    port, through driverlib. [MISRA Rule 11.4]

## 8. Preprocessor and files

8.1 Include paths always use /, never \:
    `#include "driverlib/i2c.h"`. [MISRA Rule 20.2]

8.2 File names use only a-z, 0-9, _ and . and do not match a standard
    header name. [MISRA Rule 20.2, BARR-C 4.1]

8.3 Configuration macros are defined in a configuration header. If a
    required one is missing, the build stops:
    `#if !defined(X)` / `#error "..."` / `#endif`. Numeric macros are
    always compared in #if: `#if (HAL_X_COUNT > 0U)`. "Is it defined" is
    tested with `#if defined(...)`. [MISRA Rule 20.8, Rule 20.9]

8.4 Include guards are named after the file (`HAL_TIMER_H`), never start
    with an underscore, and are unique in the project. When a module moves
    to emb-hal, the copy in this project is deleted in the same commit.
    [MISRA Dir 4.10, Rule 20.15]

8.5 Assembly appears only in port files, inside functions or macros.
    [MISRA Dir 4.3, Dir 1.2]

## 9. Errors

9.1 abort, exit and the standard assert are not used. An error that
    cannot be recovered goes to board_fatal_error() (not written yet).
    [MISRA Rule 21.8, Dir 4.7]

## 10. Formatting and documentation

10.1 Formatting is done by clang-format (.clang-format). Return type on
     the same line as the function name. A space before ( only in
     function definitions and after keywords. [BARR-C 3.1(j),
     project decision]

10.2 Public functions are documented in the .h (the contract), static
     functions in the .c. The .c says only "See <module>.h." above a
     public function. [project decision]

10.3 Abbreviations used in names and comments are listed in
     abbreviations.md. [BARR-C 1.5(b)]
