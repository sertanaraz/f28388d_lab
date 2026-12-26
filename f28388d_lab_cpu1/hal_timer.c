/** @file hal_timer.c
 *
 * @brief C28x port of hal_timer: CPU Timer 0, 1 and 2 as free-running
 *        microsecond counters.
 *
 * Channel mapping on this port: HAL_TIMER_0..2 = CPU Timer 0..2 of this CPU
 * (CPU1 and CPU2 each have their own).
 *
 * TODO: periodic mode.
 *
 * @par
 * COPYRIGHT NOTICE: (c) 2026 Sertan Araz.  All rights reserved.
 */

#include "hal_timer.h"

#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>

#include "driverlib.h"
#include "device.h"

/* Private constants. */

/* Number of CPU Timers of one C28x CPU. */
#define HAL_TIMER_C28X_COUNT 3U

/* SYSCLK in MHz: timer input clocks per microsecond. */
#define HAL_TIMER_SYSCLK_MHZ (DEVICE_SYSCLK_FREQ / 1000000UL)

/* Compile-time checks. */

/* The 1 us tick needs a whole number of SYSCLK cycles per microsecond. */
#if ((DEVICE_SYSCLK_FREQ % 1000000UL) != 0UL)
#error "hal_timer: SYSCLK must be an integer number of MHz"
#endif

/* The prescaler register holds SYSCLK_MHZ - 1 in 16 bits. */
#if (HAL_TIMER_SYSCLK_MHZ < 1UL) || (HAL_TIMER_SYSCLK_MHZ > 65536UL)
#error "hal_timer: SYSCLK_MHZ - 1 must fit the 16-bit prescaler"
#endif

/* Period of the free-running counter: the full 32-bit range. */
#define HAL_TIMER_PERIOD 0xFFFFFFFFUL

/* Longest delay: elapsed must be able to exceed it. */
#define HAL_TIMER_MAX_DELAY (HAL_TIMER_PERIOD - 1UL)

/* Base address of each channel, indexed by hal_timer_channel_t. */
static const uint32_t g_timer_base[HAL_TIMER_C28X_COUNT] = {
        CPUTIMER0_BASE, CPUTIMER1_BASE, CPUTIMER2_BASE};

/* Private types. */

/* Private data (file-scope variables use the g_<module>_prefix). */

static bool g_timer_initialized[HAL_TIMER_C28X_COUNT] = {false, false, false};

/* Private function prototypes (static). */

/* Public functions. */

/* See hal_timer.h. */
hal_timer_status_t hal_timer_init_free_run (hal_timer_channel_t channel)
{
    hal_timer_status_t result = HAL_TIMER_OK;

    /* Validate the channel before it is used as an index. */
    if ((uint32_t)channel >= HAL_TIMER_C28X_COUNT)
    {
        result = HAL_TIMER_ERR_PARAM;
    }
    else
    {
        const uint32_t base = g_timer_base[channel];

        /* 1 us tick: the prescaler counts SYSCLK_MHZ cycles. The cast is safe:
         * the #if checks at the top of this file keep the value in 16 bits. */
        const uint16_t prescaler = (uint16_t)(HAL_TIMER_SYSCLK_MHZ - 1UL);

        /* TODO: CPU Timer 2 can select another clock source
         * (CPUTimer_selectClockSource); SYSCLK,
         * the reset default, is assumed. */

        CPUTimer_stopTimer(base);
        CPUTimer_disableInterrupt(base);
        CPUTimer_setPeriod(base, HAL_TIMER_PERIOD);
        CPUTimer_setPreScaler(base, prescaler);
        CPUTimer_setEmulationMode(base, CPUTIMER_EMULATIONMODE_RUNFREE);
        CPUTimer_reloadTimerCounter(base);
        CPUTimer_clearOverflowFlag(base);
        CPUTimer_startTimer(base);

        g_timer_initialized[channel] = true;
    }

    return result;
}

/* See hal_timer.h. */
hal_timer_status_t hal_timer_now (hal_timer_channel_t channel, uint32_t * p_now)
{
    hal_timer_status_t result = HAL_TIMER_OK;

    if ((NULL == p_now) || ((uint32_t)channel >= HAL_TIMER_C28X_COUNT))
    {
        result = HAL_TIMER_ERR_PARAM;
    }

    if (HAL_TIMER_OK == result)
    {
        if (g_timer_initialized[channel])
        {
            *p_now = HAL_TIMER_PERIOD -
                     CPUTimer_getTimerCount(g_timer_base[channel]);
        }
        else
        {
            result = HAL_TIMER_ERR_NOT_INIT;
        }
    }

    return result;
}

/* See hal_timer.h. */
hal_timer_status_t hal_timer_elapsed (hal_timer_channel_t channel,
                                      uint32_t start, uint32_t * p_elapsed)
{
    hal_timer_status_t result = HAL_TIMER_OK;

    if (NULL == p_elapsed)
    {
        result = HAL_TIMER_ERR_PARAM;
    }
    else
    {
        uint32_t now = 0U;
        result = hal_timer_now(channel, &now);

        if (HAL_TIMER_OK == result)
        {
            *p_elapsed = now - start;
        }
    }

    return result;
}

/* See hal_timer.h. */
hal_timer_status_t hal_timer_delay (hal_timer_channel_t channel, uint32_t delay)
{
    hal_timer_status_t result = HAL_TIMER_OK;
    uint32_t start = 0U;
    uint32_t elapsed = 0U;
    bool done = false;

    if (HAL_TIMER_MAX_DELAY < delay)
    {
        result = HAL_TIMER_ERR_PARAM;
    }
    else
    {
        result = hal_timer_now(channel, &start);
    }

    while ((HAL_TIMER_OK == result) && (!done))
    {
        result = hal_timer_elapsed(channel, start, &elapsed);

        /* start was taken somewhere inside a microsecond, so delay + 1 counter
         * steps are needed for at least delay full microseconds. */
        if ((HAL_TIMER_OK == result) && (elapsed > delay))
        {
            done = true;
        }
    }

    return result;
}

/* Private functions (Doxygen comments go here: @brief, @param, @return). */

/*** end of file ***/
