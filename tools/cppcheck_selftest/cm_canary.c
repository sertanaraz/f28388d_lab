/**
 * @file    cm_canary.c
 * @brief   Cppcheck self-test for the CM (Cortex-M4) setup.
 *
 * NOT product code: every finding below is deliberate. tools/run_cppcheck.sh
 * analyses this file first and checks that Cppcheck reports each expected
 * finding. If one is missing, the Cppcheck setup is broken (wrong type
 * sizes, TI headers or predefined macros not read, MISRA addon not run) and
 * the real analysis cannot be trusted.
 */

#include <stdint.h>

/* Expected: no preprocessorErrorDirective. Fails if the generated header
 * tools/cppcheck_cm_predefined.h is not force-included. */
#if !defined(__TI_ARM__)
#error "Cppcheck self-test: CM compiler predefined macros are missing"
#endif

uint64_t cm_canary_shift(uint32_t value);

uint64_t cm_canary_shift (uint32_t value)
{
    /* Expected: shiftTooManyBits. On CM uint32_t is 32 bit, so a shift by
     * 32 is undefined. (A uint16_t shift would not do: on CM it is promoted
     * to the 32-bit int first.)
     * Expected: misra-c2012-10.8 (composite expression cast to a wider
     * essential type), proves that the MISRA addon runs. */
    return (uint64_t)(value << 32U);
}
