/** @file hal_timer.h
 *
 * @brief Timer interface: tick counters (free-running or periodic) for time
 *        measurement, delays and system ticks.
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
    HAL_TIMER_ERR_PARAM = 1,      /**< Invalid channel, NULL pointer or an
                                        invalid value (for example
                                        tick_us = 0 or an unknown mode). */
    HAL_TIMER_ERR_NOT_INIT = 2,   /**< The channel was not initialized. */
    HAL_TIMER_ERR_UNSUPPORTED = 3 /**< The port does not support the
                                        requested mode or setting. */
} hal_timer_status_t;

/** @brief How a channel counts. */
typedef enum
{
    HAL_TIMER_MODE_FREE_RUN = 0, /**< Hardware counter, no interrupt; short
                                      ticks (port limit), for time
                                      measurement and short delays. */
    HAL_TIMER_MODE_PERIODIC = 1  /**< One interrupt per tick, a software
                                      counter counts them; long ticks
                                      (for example 1 ms), for a system tick. */
} hal_timer_mode_t;

/** @brief Channel settings passed to hal_timer_init(). */
typedef struct
{
    hal_timer_mode_t mode; /**< Free-running or periodic. */
    uint32_t tick_us;      /**< Length of one tick in microseconds: the
                                counter step (FREE_RUN) or the interrupt
                                period (PERIODIC). 1 or more; the upper
                                limit depends on the port and the mode. */
} hal_timer_config_t;

/* Public function prototypes (Doxygen comments go here, not in the .c). */

/**
 * @brief Start a channel as a tick counter, counting up from 0, in the
 *        mode set in p_config.
 *
 * The counter wraps to 0 after 2^32 ticks (with tick_us = 1: about
 * 71.6 minutes). Calling this again restarts the counter, so every user
 * of the channel sees a jump; initialize each channel once at startup.
 *
 * @param[in] channel   Timer channel.
 * @param[in] p_config  Mode and tick length.
 *
 * @return HAL_TIMER_OK on success; HAL_TIMER_ERR_PARAM if a parameter is
 *         invalid; HAL_TIMER_ERR_UNSUPPORTED if the port does not support
 *         the mode or tick length. On an error the hardware is not touched.
 */
hal_timer_status_t hal_timer_init(hal_timer_channel_t channel,
                                  const hal_timer_config_t * p_config);

/**
 * @brief Read the current counter value of a channel, in ticks.
 *
 * @param[in]  channel  Initialized timer channel.
 * @param[out] p_now    Receives the counter value; not written on failure.
 *
 * @return HAL_TIMER_OK on success; HAL_TIMER_ERR_PARAM for an invalid
 *         channel or a NULL pointer; HAL_TIMER_ERR_NOT_INIT if the channel
 *         was not initialized.
 */
hal_timer_status_t hal_timer_now(hal_timer_channel_t channel, uint32_t * p_now);

/**
 * @brief Get the ticks elapsed since an earlier hal_timer_now() value.
 *
 * Computed as (now - start) in unsigned 32-bit arithmetic, so the result
 * stays correct across a counter wrap, as long as the interval is shorter
 * than 2^32 ticks.
 *
 * Always compare durations, not timestamps: (now >= start + n) breaks at
 * the wrap, (elapsed >= n) does not.
 *
 * @param[in]  channel    Initialized timer channel (the one start came from).
 * @param[in]  start      Value returned by hal_timer_now() earlier.
 * @param[out] p_elapsed  Receives the elapsed ticks; not written on failure.
 *
 * @return Same codes as hal_timer_now().
 */
hal_timer_status_t hal_timer_elapsed(hal_timer_channel_t channel,
                                     uint32_t start, uint32_t * p_elapsed);

/**
 * @brief Wait (busy loop) for at least the given number of ticks.
 *
 * Blocks the caller; interrupts still run. The wait can be up to one tick
 * longer than requested, because the current tick is already partly over
 * when the wait starts. In HAL_TIMER_MODE_PERIODIC the counter advances
 * only while interrupts are enabled: do not call this with interrupts
 * disabled (for example inside an interrupt handler).
 *
 * @param[in] channel  Initialized timer channel.
 * @param[in] delay    Ticks to wait, at most 2^32 - 2.
 *
 * @return HAL_TIMER_OK after the wait; HAL_TIMER_ERR_PARAM for an invalid
 *         channel or a delay above the limit; HAL_TIMER_ERR_NOT_INIT if the
 *         channel was not initialized (no wait).
 */
hal_timer_status_t hal_timer_delay(hal_timer_channel_t channel, uint32_t delay);

/**
 * @brief Get the tick length of a channel, as set in hal_timer_init().
 *        Lets other modules convert microseconds to ticks.
 *
 * @param[in]  channel    Initialized timer channel.
 * @param[out] p_tick_us  Receives the tick length in microseconds; not
 *                        written on failure.
 *
 * @return HAL_TIMER_OK on success; HAL_TIMER_ERR_PARAM for an invalid
 *         channel or a NULL pointer; HAL_TIMER_ERR_NOT_INIT if the channel
 *         was not initialized.
 */
hal_timer_status_t hal_timer_get_tick_us(hal_timer_channel_t channel,
                                         uint32_t * p_tick_us);

#endif /* HAL_TIMER_H */

/*** end of file ***/
