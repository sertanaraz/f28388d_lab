/** @file hal_timer.c
 *
 * @brief C28x port of hal_timer: CPU Timer 0, 1 and 2 as free-running
 *        microsecond counters or ticks (periodic interrupts).
 *
 * Channel mapping on this port: HAL_TIMER_0..2 = CPU Timer 0..2 of this CPU
 * (CPU1 and CPU2 each have their own). Tick interrupts: Timer 0 through PIE
 * group 1 (needs a PIE acknowledge), Timer 1 on INT13, Timer 2 on INT14.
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

/* Prescaler for a 1 us tick: the timer counts down once every SYSCLK_MHZ
 * cycles. The cast is safe: the #if checks above keep the value in 16 bits. */
#define HAL_TIMER_PRESCALER_1US ((uint16_t)(HAL_TIMER_SYSCLK_MHZ - 1UL))

/* Longest delay: elapsed must be able to exceed it. */
#define HAL_TIMER_MAX_DELAY (HAL_TIMER_PERIOD - 1UL)

/* Private types. */

/* How a channel was started; HAL_TIMER_MODE_NONE until it is initialized. */
typedef enum
{
    HAL_TIMER_MODE_NONE = 0,
    HAL_TIMER_MODE_FREE_RUN = 1,
    HAL_TIMER_MODE_PERIODIC = 2
} hal_timer_mode_t;

/* Private data (file-scope variables use the g_<module>_prefix). */

/* Base address of each channel, indexed by hal_timer_channel_t. */
static const uint32_t g_timer_base[HAL_TIMER_C28X_COUNT] = {
        [HAL_TIMER_0] = CPUTIMER0_BASE,
        [HAL_TIMER_1] = CPUTIMER1_BASE,
        [HAL_TIMER_2] = CPUTIMER2_BASE};

static hal_timer_mode_t g_timer_mode[HAL_TIMER_C28X_COUNT] = {
        [HAL_TIMER_0] = HAL_TIMER_MODE_NONE,
        [HAL_TIMER_1] = HAL_TIMER_MODE_NONE,
        [HAL_TIMER_2] = HAL_TIMER_MODE_NONE};

/* Callback of each tick channel, or NULL. Written once by
 * hal_timer_tick_init() before the channel interrupt is enabled; only read
 * by the ISR after that. */
static hal_timer_tick_callback_t g_timer_callbacks[HAL_TIMER_C28X_COUNT] = {
        [HAL_TIMER_0] = NULL, [HAL_TIMER_1] = NULL, [HAL_TIMER_2] = NULL};

/* Periods counted by the ISRs (tick channels only). Written only by the
 * ISR of the channel; read by the main code as a single 32-bit read (one
 * MOVL on C28x), so a read always sees a whole value. */
static volatile uint32_t g_timer_counters[HAL_TIMER_C28X_COUNT] = {0U, 0U, 0U};

/* Private function prototypes (static). */

static inline void hal_timer_tick_run_callback(hal_timer_channel_t channel);

static __interrupt void hal_timer_cputimer0_isr(void);

static __interrupt void hal_timer_cputimer1_isr(void);

static __interrupt void hal_timer_cputimer2_isr(void);

/* Public functions. */

/* See hal_timer.h. */
hal_timer_status_t hal_timer_init (hal_timer_channel_t channel)
{
    hal_timer_status_t result = HAL_TIMER_OK;

    /* Validate the channel before it is used as an index. The underlying
     * type of the enum is chosen by the compiler (unsigned int on C28x,
     * unsigned char on CM, see docs/implementation_defined.md). The cast
     * gives one unsigned comparison for any of them, so a negative or too
     * large value is rejected by a single test. */
    if ((uint32_t)channel >= HAL_TIMER_C28X_COUNT)
    {
        result = HAL_TIMER_ERR_PARAM;
    }
    else if (HAL_TIMER_MODE_NONE != g_timer_mode[channel])
    {
        /* Each channel is started once, at startup. */
        result = HAL_TIMER_ERR_ALREADY_INIT;
    }
    else
    {
        const uint32_t base = g_timer_base[channel];

        /* TODO: CPU Timer 2 can select another clock source
         * (CPUTimer_selectClockSource); SYSCLK,
         * the reset default, is assumed. */

        CPUTimer_stopTimer(base);
        CPUTimer_disableInterrupt(base);
        CPUTimer_setPeriod(base, HAL_TIMER_PERIOD);
        CPUTimer_setPreScaler(base, HAL_TIMER_PRESCALER_1US);
        CPUTimer_setEmulationMode(base, CPUTIMER_EMULATIONMODE_RUNFREE);
        CPUTimer_reloadTimerCounter(base);
        CPUTimer_clearOverflowFlag(base);
        CPUTimer_startTimer(base);

        g_timer_mode[channel] = HAL_TIMER_MODE_FREE_RUN;
    }

    return result;
}

/* See hal_timer.h. */
hal_timer_status_t hal_timer_tick_init (hal_timer_channel_t channel,
                                        uint32_t period_us,
                                        hal_timer_tick_callback_t p_callback)
{
    hal_timer_status_t result = HAL_TIMER_OK;

    /* Channel cast: see hal_timer_init(). */
    if (((uint32_t)channel >= HAL_TIMER_C28X_COUNT) || (0U == period_us))
    {
        result = HAL_TIMER_ERR_PARAM;
    }
    else if (HAL_TIMER_MODE_NONE != g_timer_mode[channel])
    {
        /* Each channel is started once, at startup. */
        result = HAL_TIMER_ERR_ALREADY_INIT;
    }
    else
    {
        const uint32_t base = g_timer_base[channel];
        /* 1 us tick: the counter reloads from PRD, so PRD + 1 ticks make
         * one period. Cannot underflow: period_us was checked above. */
        const uint32_t timer_period = period_us - 1UL;
        const uint32_t timer_int_number[HAL_TIMER_C28X_COUNT] = {
                [HAL_TIMER_0] = INT_TIMER0,
                [HAL_TIMER_1] = INT_TIMER1,
                [HAL_TIMER_2] = INT_TIMER2};
        void (*const timer_isr[HAL_TIMER_C28X_COUNT])(void) = {
                [HAL_TIMER_0] = &hal_timer_cputimer0_isr,
                [HAL_TIMER_1] = &hal_timer_cputimer1_isr,
                [HAL_TIMER_2] = &hal_timer_cputimer2_isr};

        g_timer_counters[channel] = 0U;
        /* Before the interrupt is enabled: the ISR only reads it. Same type
         * on both sides; Cppcheck 2.16 reports an element of an array of
         * function pointers as a Rule 11.1 conversion (false positive). */
        /* cppcheck-suppress misra-c2012-11.1 */
        g_timer_callbacks[channel] = p_callback;

        Interrupt_register(timer_int_number[channel], timer_isr[channel]);
        CPUTimer_stopTimer(base);
        CPUTimer_setPreScaler(base, HAL_TIMER_PRESCALER_1US);
        CPUTimer_setPeriod(base, timer_period);
        CPUTimer_setEmulationMode(base, CPUTIMER_EMULATIONMODE_RUNFREE);
        CPUTimer_reloadTimerCounter(base);
        CPUTimer_clearOverflowFlag(base);
        CPUTimer_enableInterrupt(base);
        Interrupt_enable(timer_int_number[channel]);
        CPUTimer_startTimer(base);

        g_timer_mode[channel] = HAL_TIMER_MODE_PERIODIC;
    }

    return result;
}

/* See hal_timer.h. */
hal_timer_status_t hal_timer_now (hal_timer_channel_t channel, uint32_t * p_now)
{
    hal_timer_status_t result = HAL_TIMER_OK;

    /* Channel cast: see hal_timer_init(). */
    if ((NULL == p_now) || ((uint32_t)channel >= HAL_TIMER_C28X_COUNT))
    {
        result = HAL_TIMER_ERR_PARAM;
    }

    if (HAL_TIMER_OK == result)
    {
        if (HAL_TIMER_MODE_FREE_RUN == g_timer_mode[channel])
        {
            *p_now = HAL_TIMER_PERIOD -
                     CPUTimer_getTimerCount(g_timer_base[channel]);
        }
        else if (HAL_TIMER_MODE_PERIODIC == g_timer_mode[channel])
        {
            /* A tick channel: its time is read with
             * hal_timer_tick_get_count(). */
            result = HAL_TIMER_ERR_UNSUPPORTED;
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
    bool b_done = false;

    if (HAL_TIMER_MAX_DELAY < delay)
    {
        result = HAL_TIMER_ERR_PARAM;
    }
    else
    {
        result = hal_timer_now(channel, &start);
    }

    while ((HAL_TIMER_OK == result) && (!b_done))
    {
        result = hal_timer_elapsed(channel, start, &elapsed);

        /* start was taken somewhere inside a microsecond, so delay + 1 counter
         * steps are needed for at least delay full microseconds. */
        if ((HAL_TIMER_OK == result) && (elapsed > delay))
        {
            b_done = true;
        }
    }

    return result;
}

/* See hal_timer.h. */
hal_timer_status_t hal_timer_tick_get_count (hal_timer_channel_t channel,
                                             uint32_t * p_count)
{
    hal_timer_status_t result = HAL_TIMER_OK;

    /* Channel cast: see hal_timer_init(). */
    if ((NULL == p_count) || ((uint32_t)channel >= HAL_TIMER_C28X_COUNT))
    {
        result = HAL_TIMER_ERR_PARAM;
    }

    if (HAL_TIMER_OK == result)
    {
        if (HAL_TIMER_MODE_PERIODIC == g_timer_mode[channel])
        {
            /* One 32-bit read (one MOVL on C28x): the ISR cannot change
             * the value in the middle of the read. */
            const uint32_t count = g_timer_counters[channel];

            *p_count = count;
        }
        else if (HAL_TIMER_MODE_FREE_RUN == g_timer_mode[channel])
        {
            result = HAL_TIMER_ERR_UNSUPPORTED;
        }
        else
        {
            result = HAL_TIMER_ERR_NOT_INIT;
        }
    }

    return result;
}

/* Private functions (Doxygen comments go here: @brief, @param, @return). */

/**
 * @brief Call the callback of a tick channel, if it has one.
 *
 * Called by the ISRs only, with a constant channel, so the channel is not
 * checked again (the project rule: static functions document their
 * preconditions instead of checking them).
 *
 * @param[in] channel  Valid timer channel (below HAL_TIMER_C28X_COUNT).
 */
static inline void hal_timer_tick_run_callback (hal_timer_channel_t channel)
{
    /* Read the table once: the same pointer is tested and called. Same type
     * on both sides (Cppcheck 2.16 false positive for Rule 11.1, see
     * hal_timer_tick_init()). */
    /* cppcheck-suppress misra-c2012-11.1 */
    const hal_timer_tick_callback_t p_callback = g_timer_callbacks[channel];

    if (NULL != p_callback)
    {
        (*p_callback)(channel);
    }
}

/**
 * @brief CPU Timer 0 interrupt (PIE group 1): count one period of tick
 *        channel HAL_TIMER_0, call its callback, then acknowledge the group.
 */
static __interrupt void hal_timer_cputimer0_isr (void)
{
    g_timer_counters[HAL_TIMER_0]++;
    hal_timer_tick_run_callback(HAL_TIMER_0);
    /* Timer 0 goes through PIE group 1: acknowledge it last. */
    Interrupt_clearACKGroup(INTERRUPT_ACK_GROUP1);
}

/**
 * @brief CPU Timer 1 interrupt (INT13): count one period of tick channel
 *        HAL_TIMER_1 and call its callback.
 */
static __interrupt void hal_timer_cputimer1_isr (void)
{
    g_timer_counters[HAL_TIMER_1]++;
    hal_timer_tick_run_callback(HAL_TIMER_1);
    /* INT13 is not routed through the PIE: no acknowledge needed. */
}

/**
 * @brief CPU Timer 2 interrupt (INT14): count one period of tick channel
 *        HAL_TIMER_2 and call its callback.
 */
static __interrupt void hal_timer_cputimer2_isr (void)
{
    g_timer_counters[HAL_TIMER_2]++;
    hal_timer_tick_run_callback(HAL_TIMER_2);
    /* INT14 is not routed through the PIE: no acknowledge needed. */
}

/*** end of file ***/
