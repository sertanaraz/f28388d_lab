/** @file hal_i2c.h
 *
 * @brief I2C controller driver interface (blocking, polling).
 *
 * @par
 * COPYRIGHT NOTICE: (c) 2026 Sertan Araz.  All rights reserved.
 */

#ifndef HAL_I2C_H
#define HAL_I2C_H

#include <stdint.h>

#include "hal_timer.h"

/* Public constants. */

/* Public types. */

/** @brief I2C channel. Which channels exist depends on the port; an
 *         unsupported channel is rejected with HAL_I2C_ERR_PARAM. */
typedef enum
{
    HAL_I2C_0 = 0,
    HAL_I2C_1 = 1,
    HAL_I2C_2 = 2,
    HAL_I2C_3 = 3,
    HAL_I2C_COUNT = 4
} hal_i2c_channel_t;

/** @brief Result of an I2C operation. */
typedef enum
{
    HAL_I2C_OK = 0,
    HAL_I2C_ERR_PARAM = 1,
    HAL_I2C_ERR_BUSY = 2,
    HAL_I2C_ERR_NACK = 3,
    HAL_I2C_ERR_ARB_LOST = 4,
    HAL_I2C_ERR_TIMEOUT = 5
} hal_i2c_status_t;

/** @brief Target address width. */
typedef enum
{
    HAL_I2C_ADDR_7BIT = 0,
    HAL_I2C_ADDR_10BIT = 1
} hal_i2c_addr_mode_t;

/** @brief Channel settings passed to hal_i2c_init(). */
typedef struct
{
    hal_i2c_addr_mode_t addr_mode;     /**< 7-bit or 10-bit target address. */
    uint32_t bitrate_hz;               /**< SCL frequency in Hz, 1 to 400000. */
    hal_timer_channel_t timer_channel; /**< Timer channel for timeouts; it
                                            must be started first with
                                            hal_timer_init_free_run() and not
                                            be re-initialized while this I2C
                                            channel is in use. */
    uint32_t timeout_us;               /**< Longest wait for each step of a
                                            transfer (room in the TX FIFO, a
                                            received byte, the STOP), in
                                            microseconds; 1 to 2^32 - 2. */
} hal_i2c_config_t;

/* Public function prototypes. */

/**
 * @brief Initialize an I2C channel as a controller (blocking, polling).
 *
 * @param[in] channel   I2C channel. Which channels exist depends on the port.
 * @param[in] p_config  Bit rate, address mode, timer channel and timeout.
 *
 * @return HAL_I2C_OK on success; HAL_I2C_ERR_PARAM if a parameter is
 *         invalid or the timer channel is not initialized (the hardware is
 *         then not touched).
 */
hal_i2c_status_t hal_i2c_init(hal_i2c_channel_t channel,
                              const hal_i2c_config_t * p_config);

/**
 * @brief Write bytes to a target: START, address + W, data, STOP.
 *        Blocks until the transfer ends, fails or times out.
 *
 * Each element of p_data holds one byte (0 to 255). On targets where
 * uint_least8_t is wider than 8 bits (C28x: 16 bits), only the low
 * 8 bits are sent.
 *
 * @param[in] channel      Initialized I2C channel.
 * @param[in] target_addr  Target address, right-aligned (7-bit: up to
 *                         0x7F, 10-bit: up to 0x3FF, as set in init).
 * @param[in] p_data       Bytes to send.
 * @param[in] length       Number of bytes, 1 to 65535.
 *
 * @return HAL_I2C_OK on success;
 *         HAL_I2C_ERR_PARAM for an invalid parameter (nothing sent);
 *         HAL_I2C_ERR_BUSY if the bus is in use (nothing sent);
 *         HAL_I2C_ERR_NACK if the target did not acknowledge;
 *         HAL_I2C_ERR_ARB_LOST if another controller won the bus;
 *         HAL_I2C_ERR_TIMEOUT if one step of the transfer took longer than
 *         timeout_us (see hal_i2c_config_t).
 */
hal_i2c_status_t hal_i2c_write(hal_i2c_channel_t channel, uint16_t target_addr,
                               const uint_least8_t * p_data, uint16_t length);

/**
 * @brief Read bytes from a target: START, address + R, data, STOP.
 *        Blocks until the transfer ends, fails or times out.
 *
 * Each element of p_data receives one byte (0 to 255). On targets where
 * uint_least8_t is wider than 8 bits (C28x: 16 bits), the upper bits
 * are 0.
 *
 * @param[in]  channel      Initialized I2C channel.
 * @param[in]  target_addr  Target address, right-aligned (7-bit: up to
 *                          0x7F, 10-bit: up to 0x3FF, as set in init).
 * @param[out] p_data       Buffer for the received bytes; at least
 *                          length elements.
 * @param[in]  length       Number of bytes, 1 to 65535.
 *
 * @return Same codes as hal_i2c_write(). On an error, the content of
 *         p_data is undefined.
 */
hal_i2c_status_t hal_i2c_read(hal_i2c_channel_t channel, uint16_t target_addr,
                              uint_least8_t * p_data, uint16_t length);

/**
 * @brief Write bytes, then read bytes from the same target without
 *        releasing the bus: START, address + W, tx data, repeated START,
 *        address + R, rx data, STOP. Typical use: write a register
 *        address, then read the register contents.
 *        Blocks until the transfer ends, fails or times out.
 *
 * Byte handling is the same as in hal_i2c_write() and hal_i2c_read().
 *
 * @param[in]  channel      Initialized I2C channel.
 * @param[in]  target_addr  Target address, right-aligned (7-bit: up to
 *                          0x7F, 10-bit: up to 0x3FF, as set in init).
 * @param[in]  p_tx         Bytes to send first.
 * @param[in]  tx_length    Number of bytes to send, 1 to 65535.
 * @param[out] p_rx         Buffer for the received bytes; at least
 *                          rx_length elements.
 * @param[in]  rx_length    Number of bytes to read, 1 to 65535.
 *
 * @return Same codes as hal_i2c_write(). On an error, the content of
 *         p_rx is undefined.
 */
hal_i2c_status_t hal_i2c_write_read(hal_i2c_channel_t channel,
                                    uint16_t target_addr,
                                    const uint_least8_t * p_tx,
                                    uint16_t tx_length, uint_least8_t * p_rx,
                                    uint16_t rx_length);

#endif /* HAL_I2C_H */

/*** end of file ***/
