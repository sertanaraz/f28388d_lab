/**
 * @file    c28x_canary.c
 * @brief   Cppcheck self-test for the C28x (CPU1, CPU2) setup.
 *
 * NOT product code: every finding below is deliberate. tools/run_cppcheck.sh
 * analyses this file first and checks that Cppcheck reports each expected
 * finding. If one is missing, the Cppcheck setup is broken (wrong type
 * sizes, TI headers or predefined macros not read, MISRA addon not run) and
 * the real analysis cannot be trusted.
 */

#include <stdint.h>

/* Expected: no preprocessorErrorDirective. Fails if the generated header
 * tools/cppcheck_c28x_predefined.h is not force-included. */
#if !defined(__TMS320C2000__)
#error "Cppcheck self-test: C28x compiler predefined macros are missing"
#endif

uint32_t c28x_canary_shift(uint16_t value);

uint32_t c28x_canary_shift (uint16_t value)
{
    /* Expected: shiftTooManyBits. On C28x uint16_t and int are 16 bit, so
     * the shift is undefined. Cppcheck only sees this if it reads the TI
     * stdint.h with the C28x type sizes.
     * Expected: misra-c2012-10.8 (composite expression cast to a wider
     * essential type), proves that the MISRA addon runs. */
    return (uint32_t)(value << 20U);
}
