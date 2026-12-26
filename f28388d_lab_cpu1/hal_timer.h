/** @file hal_timer.h
 *
 * @brief Timer interface: free-running microsecond counters for time
 *        measurement and delays, and ticks (periodic interrupts).
 *
 * @par
 * COPYRIGHT NOTICE: (c) 2026 Sertan Araz.  All rights reserved.
 */

#ifndef HAL_TIMER_H
#define HAL_TIMER_H

#include <stdint.h>

/* Public constants. */

/* Public types. */

/** @brief Timer channel. Which channels exist and which hardware timer each
 *         one uses depends on the port. A channel used as a time base must
 *         not be used for anything else. */
typedef enum
{
    HAL_TIMER_0 = 0,
    HAL_TIMER_1 = 1,
    HAL_TIMER_2 = 2,
    HAL_TIMER_3 = 3,
    HAL_TIMER_COUNT = 4
} hal_timer_channel_t;

/** @brief Result of a timer operation. */
typedef enum
{
    HAL_TIMER_OK = 0,
    HAL_TIMER_ERR_PARAM = 1,       /**< Invalid channel, NULL pointer or a
                                         value out of range (for example a
                                         delay above the limit). */
    HAL_TIMER_ERR_NOT_INIT = 2,    /**< The channel was not initialized. */
    HAL_TIMER_ERR_UNSUPPORTED = 3, /**< The port or the channel mode does
                                         not support the request (for
                                         example hal_timer_now() on a
                                         tick channel). */
    HAL_TIMER_ERR_ALREADY_INIT = 4 /**< The channel was already started;
                                         each channel is started once. */
} hal_timer_status_t;

/**
 * @brief Function called from the timer interrupt at the end of each period
 *        of a tick channel (see hal_timer_tick_init()).
 *
 * @param[in] channel  The channel whose period ended, so one function can
 *                     serve several channels.
 */
typedef void (*hal_timer_tick_callback_t)(hal_timer_channel_t channel);

/* Public function prototypes (Doxygen comments go here, not in the .c). */

/* Microsecond time base: a free-running channel, read with hal_timer_now(),
 * hal_timer_elapsed() and hal_timer_delay(). */

/**
 * @brief Start a channel as a free-running microsecond counter, counting up
 *        from 0 with a resolution of 1 us.
 *
 * The counter wraps to 0 after 2^32 us (about 71.6 minutes). Each channel
 * is started once, at startup, in one mode; it cannot be started again or
 * switched to another mode while the program runs.
 *
 * @param[in] channel  Timer channel.
 *
 * @return HAL_TIMER_OK on success; HAL_TIMER_ERR_PARAM for an invalid
 *         channel; HAL_TIMER_ERR_ALREADY_INIT if the channel was already
 *         started (in any mode); HAL_TIMER_ERR_UNSUPPORTED if the port
 *         cannot make a 1 us tick. On an error the hardware is not touched.
 */
hal_timer_status_t hal_timer_init(hal_timer_channel_t channel);

/**
 * @brief Read the current counter value of a channel, as a timestamp in
 *        microseconds.
 *
 * Use it only as the start of an interval: pass it to hal_timer_elapsed()
 * to get a duration. Do not compare timestamps directly (see
 * hal_timer_elapsed()).
 *
 * @param[in]  channel  Initialized timer channel.
 * @param[out] p_now    Receives the timestamp; not written on failure.
 *
 * @return HAL_TIMER_OK on success; HAL_TIMER_ERR_PARAM for an invalid
 *         channel or a NULL pointer; HAL_TIMER_ERR_NOT_INIT if the channel
 *         was not initialized; HAL_TIMER_ERR_UNSUPPORTED if the channel is
 *         a tick channel (see hal_timer_tick_init()).
 */
hal_timer_status_t hal_timer_now(hal_timer_channel_t channel, uint32_t * p_now);

/**
 * @brief Get the time elapsed since an earlier hal_timer_now() value, in
 *        microseconds.
 *
 * Computed as (now - start) in unsigned 32-bit arithmetic, so the result
 * stays correct across a counter wrap, as long as the interval is shorter
 * than 2^32 us (about 71.6 minutes). The resolution is 1 us.
 *
 * Always compare durations, not timestamps: (now >= start + n) breaks at
 * the wrap, (elapsed >= n) does not.
 *
 * @param[in]  channel    Initialized timer channel (the one start came from).
 * @param[in]  start      Value returned by hal_timer_now() earlier.
 * @param[out] p_elapsed  Receives the elapsed time in microseconds; not
 *                        written on failure.
 *
 * @return Same codes as hal_timer_now().
 */
hal_timer_status_t hal_timer_elapsed(hal_timer_channel_t channel,
                                     uint32_t start, uint32_t * p_elapsed);

/**
 * @brief Wait (busy loop) for at least the given number of microseconds.
 *
 * Blocks the caller; interrupts still run. The wait can be up to 1 us
 * longer than requested, because the current microsecond is already partly
 * over when the wait starts.
 *
 * @param[in] channel  Initialized timer channel.
 * @param[in] delay    Microseconds to wait, at most 2^32 - 2 (about
 *                     71.6 minutes).
 *
 * @return HAL_TIMER_OK after the wait; HAL_TIMER_ERR_PARAM for an invalid
 *         channel or a delay above the limit; HAL_TIMER_ERR_NOT_INIT if the
 *         channel was not initialized; HAL_TIMER_ERR_UNSUPPORTED if the
 *         channel is a tick channel. No wait on an error.
 */
hal_timer_status_t hal_timer_delay(hal_timer_channel_t channel, uint32_t delay);

/* Tick: a periodic channel with an interrupt, a period count and an
 * optional callback, read with hal_timer_tick_get_count(). */

/**
 * @brief Start a channel as a tick: one interrupt every period_us
 *        microseconds, counted by the driver.
 *
 * Each channel is started once, at startup, in one mode (see
 * hal_timer_init()). The count advances only while interrupts are
 * enabled; read it with hal_timer_tick_get_count(). hal_timer_now(),
 * hal_timer_elapsed() and hal_timer_delay() are for free-running channels
 * and return HAL_TIMER_ERR_UNSUPPORTED here. Very short periods (below about
 * 10 us) leave little CPU time for other code.
 *
 * p_callback, if not NULL, is called at the end of each period, after the
 * count was increased. It runs inside the interrupt, so it must be short
 * and must not wait: set a flag or store a value (shared variables must be
 * volatile) and do the work in the main loop. It must not call
 * hal_timer_delay() or start a timer channel.
 *
 * @pre The interrupt controller is set up (on C28x: Interrupt_initModule()
 *      and Interrupt_initVectorTable() were called before this function).
 *
 * @param[in] channel     Timer channel.
 * @param[in] period_us   Period in microseconds, 1 or more.
 * @param[in] p_callback  Function to call at the end of each period, or
 *                        NULL for none.
 *
 * @return HAL_TIMER_OK on success; HAL_TIMER_ERR_PARAM for an invalid
 *         channel or period_us = 0; HAL_TIMER_ERR_ALREADY_INIT if the
 *         channel was already started (in any mode). On an error the
 *         hardware is not touched.
 */
hal_timer_status_t hal_timer_tick_init(hal_timer_channel_t channel,
                                       uint32_t period_us,
                                       hal_timer_tick_callback_t p_callback);

/**
 * @brief Read how many periods a tick channel has counted since it was
 *        started.
 *
 * The count wraps to 0 after 2^32 periods (with a 1 ms period: about
 * 49.7 days). To measure a number of periods, subtract two counts in
 * unsigned 32-bit arithmetic: (count - start) stays correct across the
 * wrap. Do not compare counts directly.
 *
 * @param[in]  channel    Tick channel.
 * @param[out] p_count    Receives the count; not written on failure.
 *
 * @return HAL_TIMER_OK on success; HAL_TIMER_ERR_PARAM for an invalid
 *         channel or a NULL pointer; HAL_TIMER_ERR_NOT_INIT if the channel
 *         was not initialized; HAL_TIMER_ERR_UNSUPPORTED if the channel is
 *         free-running.
 */
hal_timer_status_t hal_timer_tick_get_count(hal_timer_channel_t channel,
                                            uint32_t * p_count);

#endif /* HAL_TIMER_H */

/*** end of file ***/
