/** @file hal_timer.h
 *
 * @brief Timer interface: microsecond counters (free-running, later periodic)
 *        for time measurement, delays and system ticks.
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
    HAL_TIMER_ERR_UNSUPPORTED = 3, /**< The port does not support the
                                        requested mode or setting. */
} hal_timer_status_t;

/* Public function prototypes (Doxygen comments go here, not in the .c). */

/**
 * @brief Start a channel as a free-running microsecond counter, counting up
 *        from 0 with a resolution of 1 us.
 *
 * The counter wraps to 0 after 2^32 us (about 71.6 minutes). Calling this
 * again restarts the counter, so every user of the channel sees a jump;
 * initialize each channel once at startup.
 *
 * @param[in] channel  Timer channel.
 *
 * @return HAL_TIMER_OK on success; HAL_TIMER_ERR_PARAM for an invalid
 *         channel; HAL_TIMER_ERR_UNSUPPORTED if the port cannot make a 1 us
 *         tick. On an error the hardware is not touched.
 */
hal_timer_status_t hal_timer_init_free_run(hal_timer_channel_t channel);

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
 *         was not initialized.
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
 *         channel was not initialized (no wait).
 */
hal_timer_status_t hal_timer_delay(hal_timer_channel_t channel, uint32_t delay);

#endif /* HAL_TIMER_H */

/*** end of file ***/
