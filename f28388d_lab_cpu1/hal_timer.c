/** @file hal_timer.c
 *
 * @brief C28x port of hal_timer: CPU Timer 0, 1 and 2 as free-running
 *        tick counters.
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
#define HAL_TIMER_SYSCLK_MHZ (DEVICE_SYSCLK_FREQ / 1000000U)

/* Highest tick_us: the 16-bit prescaler divides by at most 65536. */
#define HAL_TIMER_MAX_TICK_US (65536U / HAL_TIMER_SYSCLK_MHZ)

/* Period of the free-running counter: the full 32-bit range. */
#define HAL_TIMER_PERIOD 0xFFFFFFFFU

/* Longest delay: elapsed must be able to exceed it. */
#define HAL_TIMER_MAX_DELAY (HAL_TIMER_PERIOD - 1U)

/* Base address of each channel, indexed by hal_timer_channel_t. */
static const uint32_t g_timer_base[HAL_TIMER_C28X_COUNT] = {
        CPUTIMER0_BASE, CPUTIMER1_BASE, CPUTIMER2_BASE};

/* Private types. */

/* Private data (file-scope variables use the g_<module>_prefix). */

static bool g_timer_initialized[HAL_TIMER_C28X_COUNT] = {false, false, false};

/* Tick length of each channel, set by hal_timer_init(). */
static uint32_t g_timer_tick_us[HAL_TIMER_C28X_COUNT] = {0, 0, 0};

/* Private function prototypes (static). */

/* Public functions. */

/* See hal_timer.h. */
hal_timer_status_t hal_timer_init (hal_timer_channel_t channel,
                                   const hal_timer_config_t * p_config)
{
    hal_timer_status_t result = HAL_TIMER_OK;

    /* NULL first: the checks after it dereference p_config. */
    if ((NULL == p_config) || ((uint32_t)channel >= HAL_TIMER_C28X_COUNT) ||
        (0U == p_config->tick_us) ||
        ((HAL_TIMER_MODE_FREE_RUN != p_config->mode) &&
         (HAL_TIMER_MODE_PERIODIC != p_config->mode)))
    {
        result = HAL_TIMER_ERR_PARAM;
    }

    if (HAL_TIMER_OK == result)
    {
        if (HAL_TIMER_MODE_PERIODIC == p_config->mode)
        {
            /* TODO: periodic mode (PRD period, interrupt, software
             * counter). */
            result = HAL_TIMER_ERR_UNSUPPORTED;
        }
        else if (p_config->tick_us > HAL_TIMER_MAX_TICK_US)
        {
            /* The 16-bit prescaler cannot divide that much. */
            result = HAL_TIMER_ERR_UNSUPPORTED;
        }
        else
        {
            /* Free-running mode with a supported tick length. */
        }
    }

    if (HAL_TIMER_OK == result)
    {
        const uint32_t base = g_timer_base[channel];
        const uint16_t prescaler =
                (uint16_t)((HAL_TIMER_SYSCLK_MHZ * p_config->tick_us) - 1U);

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
        g_timer_tick_us[channel] = p_config->tick_us;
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

        /* '>' and not '>=': start was taken somewhere inside a tick, so
         * delay + 1 tick edges are needed for at least delay full ticks. */
        if ((HAL_TIMER_OK == result) && (elapsed > delay))
        {
            done = true;
        }
    }

    return result;
}

/* See hal_timer.h. */
hal_timer_status_t hal_timer_get_tick_us (hal_timer_channel_t channel,
                                          uint32_t * p_tick_us)
{
    hal_timer_status_t result = HAL_TIMER_OK;

    if ((NULL == p_tick_us) || ((uint32_t)channel >= HAL_TIMER_C28X_COUNT))
    {
        result = HAL_TIMER_ERR_PARAM;
    }

    if (HAL_TIMER_OK == result)
    {
        if (g_timer_initialized[channel])
        {
            *p_tick_us = g_timer_tick_us[channel];
        }
        else
        {
            result = HAL_TIMER_ERR_NOT_INIT;
        }
    }

    return result;
}

/* Private functions (Doxygen comments go here: @brief, @param, @return). */

/*** end of file ***/
