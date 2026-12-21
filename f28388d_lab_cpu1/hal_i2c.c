/** @file hal_i2c.c
 *
 * @brief I2C controller driver for the F2838x C28x I2C modules.
 *
 * Channel mapping on this port: HAL_I2C_0 = I2CA, HAL_I2C_1 = I2CB.
 *
 * @par
 * COPYRIGHT NOTICE: (c) 2026 Sertan Araz.  All rights reserved.
 */

#include "hal_i2c.h"

#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>

#include "driverlib.h"
#include "device.h"

/* Private constants. */

/* Number of I2C modules on the C28x side of the F2838x. */
#define HAL_I2C_C28X_COUNT 2U

/* Highest supported SCL frequency (fast mode), in Hz. */
#define HAL_I2C_MAX_FREQ 400000U

/* Highest target address for each address mode. */
#define HAL_I2C_MAX_ADDR_7BITS_MODE 0x7FU
#define HAL_I2C_MAX_ADDR_10BITS_MODE 0x3FFU

/* Longest timeout in ticks: hal_timer elapsed values must exceed it. */
#define HAL_I2C_MAX_TIMEOUT_TICKS 0xFFFFFFFEU

/* Base address of each channel, indexed by hal_i2c_channel_t. */
static const uint32_t g_i2c_base[HAL_I2C_C28X_COUNT] = {I2CA_BASE, I2CB_BASE};

/* Private types. */

/* Run-time settings of one channel, set by hal_i2c_init(). */
typedef struct
{
    hal_i2c_addr_mode_t addr_mode;
    hal_timer_channel_t timer_channel;
    uint32_t timeout_ticks; /* timeout_us converted to timer ticks */
} hal_i2c_state_t;

/* Private data (file-scope variables use the g_<module>_ prefix). */

/* Settings of each channel, set by hal_i2c_init(). */
static hal_i2c_state_t g_i2c_state[HAL_I2C_C28X_COUNT];

/* Private function prototypes (static). */

static hal_i2c_status_t hal_i2c_get_error(uint32_t base);

static void hal_i2c_recover(uint32_t base, hal_i2c_status_t error);

static hal_i2c_status_t hal_i2c_wait_tx_space(uint32_t base,
                                              const hal_i2c_state_t * p_state);

static hal_i2c_status_t hal_i2c_wait_stop(uint32_t base,
                                          const hal_i2c_state_t * p_state);

static hal_i2c_status_t hal_i2c_check_transfer(hal_i2c_channel_t channel,
                                               uint16_t target_addr,
                                               uint16_t length,
                                               uint32_t * p_base);

static void hal_i2c_start(uint32_t base, uint16_t target_addr, uint16_t length,
                          uint16_t mode, bool send_stop);

static hal_i2c_status_t hal_i2c_wait_rx_data(uint32_t base,
                                             const hal_i2c_state_t * p_state);

static hal_i2c_status_t hal_i2c_wait_ready(uint32_t base,
                                           const hal_i2c_state_t * p_state);

static hal_i2c_status_t hal_i2c_time_start(const hal_i2c_state_t * p_state,
                                           uint32_t * p_start);

static bool hal_i2c_time_is_up(const hal_i2c_state_t * p_state, uint32_t start);

/* Public functions. */

/* See hal_i2c.h. C28x: FIFO enabled, free run under the debugger. */
hal_i2c_status_t hal_i2c_init (hal_i2c_channel_t channel,
                               const hal_i2c_config_t * p_config)
{
    hal_i2c_status_t result = HAL_I2C_OK;
    I2C_AddressMode addr_mode = I2C_ADDR_MODE_7BITS;
    uint32_t tick_us = 0U;
    uint32_t timeout_ticks = 0U;

    /* NULL first: the checks after it dereference p_config. */
    if ((NULL == p_config) || (0U == p_config->bitrate_hz) ||
        (p_config->bitrate_hz > HAL_I2C_MAX_FREQ) ||
        ((uint32_t)channel >= HAL_I2C_C28X_COUNT) ||
        ((HAL_I2C_ADDR_10BIT != p_config->addr_mode) &&
         (HAL_I2C_ADDR_7BIT != p_config->addr_mode)) ||
        (0U == p_config->timeout_us))
    {
        result = HAL_I2C_ERR_PARAM;
    }

    /* The timer channel must already work: this also checks that the
     * timer was initialized before the I2C channel. */
    if (HAL_I2C_OK == result)
    {
        const hal_timer_status_t timer_status =
                hal_timer_get_tick_us(p_config->timer_channel, &tick_us);

        if (HAL_TIMER_OK != timer_status)
        {
            result = HAL_I2C_ERR_PARAM;
        }
    }

    /* The timer channel must already work: this also checks that the
     * timer was initialized before the I2C channel. */
    if (HAL_I2C_OK == result)
    {
        const hal_timer_status_t timer_status =
                hal_timer_get_tick_us(p_config->timer_channel, &tick_us);

        if (HAL_TIMER_OK != timer_status)
        {
            result = HAL_I2C_ERR_PARAM;
        }
    }

    /* Round up, so the wait is never shorter than timeout_us. */
    if (HAL_I2C_OK == result)
    {
        timeout_ticks = p_config->timeout_us / tick_us;

        if (0U != (p_config->timeout_us % tick_us))
        {
            timeout_ticks++;
        }

        if (timeout_ticks > HAL_I2C_MAX_TIMEOUT_TICKS)
        {
            result = HAL_I2C_ERR_PARAM;
        }
    }

    if (HAL_I2C_OK == result)
    {
        /* Map the HAL address mode to the driverlib value. */
        if (HAL_I2C_ADDR_7BIT == p_config->addr_mode)
        {
            addr_mode = I2C_ADDR_MODE_7BITS;
        }
        else if (HAL_I2C_ADDR_10BIT == p_config->addr_mode)
        {
            addr_mode = I2C_ADDR_MODE_10BITS;
        }
        else
        {
            /* Unreachable: addr_mode was checked above. */
        }

        /* Configure only while the module is held in reset. */
        I2C_disableModule(g_i2c_base[channel]);
        I2C_initController(g_i2c_base[channel], DEVICE_SYSCLK_FREQ,
                           p_config->bitrate_hz, I2C_DUTYCYCLE_50);
        I2C_setBitCount(g_i2c_base[channel], I2C_BITCOUNT_8);
        I2C_setAddressMode(g_i2c_base[channel], addr_mode);
        /* Keep the bus running when the debugger halts the CPU. */
        I2C_setEmulationMode(g_i2c_base[channel], I2C_EMULATION_FREE_RUN);
        I2C_enableFIFO(g_i2c_base[channel]);
        I2C_enableModule(g_i2c_base[channel]);

        g_i2c_state[channel].addr_mode = p_config->addr_mode;
        g_i2c_state[channel].timer_channel = p_config->timer_channel;
        g_i2c_state[channel].timeout_ticks = timeout_ticks;
    }

    return result;
}

/* See hal_i2c.h. */
hal_i2c_status_t hal_i2c_write (hal_i2c_channel_t channel, uint16_t target_addr,
                                const uint_least8_t * p_data, uint16_t length)
{
    hal_i2c_status_t result = HAL_I2C_OK;
    uint32_t base = 0U;
    uint16_t index = 0U;
    bool started = false;

    if (NULL == p_data)
    {
        result = HAL_I2C_ERR_PARAM;
    }
    else
    {
        result = hal_i2c_check_transfer(channel, target_addr, length, &base);
    }

    if (HAL_I2C_OK == result)
    {
        hal_i2c_start(base, target_addr, length, I2C_CONTROLLER_SEND_MODE,
                      true);
        started = true;
    }

    while ((HAL_I2C_OK == result) && (index < length))
    {
        result = hal_i2c_wait_tx_space(base, &g_i2c_state[channel]);

        if (HAL_I2C_OK == result)
        {
            I2C_putData(base, (uint16_t)(p_data[index] & 0xFFU));
            index++;
        }
    }

    if (HAL_I2C_OK == result)
    {
        result = hal_i2c_wait_stop(base, &g_i2c_state[channel]);
    }

    if ((started) && (HAL_I2C_OK != result))
    {
        hal_i2c_recover(base, result);
    }

    return result;
}

/* See hal_i2c.h. */
hal_i2c_status_t hal_i2c_read (hal_i2c_channel_t channel, uint16_t target_addr,
                               uint_least8_t * p_data, uint16_t length)
{
    hal_i2c_status_t result = HAL_I2C_OK;
    uint32_t base = 0U;
    uint16_t index = 0U;
    bool started = false;

    if (NULL == p_data)
    {
        result = HAL_I2C_ERR_PARAM;
    }
    else
    {
        result = hal_i2c_check_transfer(channel, target_addr, length, &base);
    }

    if (HAL_I2C_OK == result)
    {
        hal_i2c_start(base, target_addr, length, I2C_CONTROLLER_RECEIVE_MODE,
                      true);
        started = true;
    }

    while ((HAL_I2C_OK == result) && (index < length))
    {
        result = hal_i2c_wait_rx_data(base, &g_i2c_state[channel]);

        if (HAL_I2C_OK == result)
        {
            p_data[index] = (uint_least8_t)(I2C_getData(base) & 0xFFU);
            index++;
        }
    }

    if (HAL_I2C_OK == result)
    {
        result = hal_i2c_wait_stop(base, &g_i2c_state[channel]);
    }

    if ((started) && (HAL_I2C_OK != result))
    {
        hal_i2c_recover(base, result);
    }

    return result;
}

/* See hal_i2c.h. */
hal_i2c_status_t hal_i2c_write_read (hal_i2c_channel_t channel,
                                     uint16_t target_addr,
                                     const uint_least8_t * p_tx,
                                     uint16_t tx_length, uint_least8_t * p_rx,
                                     uint16_t rx_length)
{
    hal_i2c_status_t result = HAL_I2C_OK;
    uint32_t base = 0U;
    uint16_t index = 0U;
    bool started = false;

    if ((NULL == p_tx) || (NULL == p_rx) || (0U == rx_length))
    {
        result = HAL_I2C_ERR_PARAM;
    }
    else
    {
        result = hal_i2c_check_transfer(channel, target_addr, tx_length, &base);
    }

    if (HAL_I2C_OK == result)
    {
        hal_i2c_start(base, target_addr, tx_length, I2C_CONTROLLER_SEND_MODE,
                      false);
        started = true;
    }

    while ((HAL_I2C_OK == result) && (index < tx_length))
    {
        result = hal_i2c_wait_tx_space(base, &g_i2c_state[channel]);

        if (HAL_I2C_OK == result)
        {
            I2C_putData(base, (uint16_t)(p_tx[index] & 0xFFU));
            index++;
        }
    }

    if (HAL_I2C_OK == result)
    {
        result = hal_i2c_wait_ready(base, &g_i2c_state[channel]);
    }

    if (HAL_I2C_OK == result)
    {
        hal_i2c_start(base, target_addr, rx_length, I2C_CONTROLLER_RECEIVE_MODE,
                      true);
        index = 0U;
    }

    while ((HAL_I2C_OK == result) && (index < rx_length))
    {
        result = hal_i2c_wait_rx_data(base, &g_i2c_state[channel]);

        if (HAL_I2C_OK == result)
        {
            p_rx[index] = (uint_least8_t)(I2C_getData(base) & 0xFFU);
            index++;
        }
    }

    if (HAL_I2C_OK == result)
    {
        result = hal_i2c_wait_stop(base, &g_i2c_state[channel]);
    }

    if ((started) && (HAL_I2C_OK != result))
    {
        hal_i2c_recover(base, result);
    }

    return result;
}

/* Private functions. */

/**
 * @brief Read the bus error flags of an I2C module. The flags are not
 *        cleared here (see hal_i2c_recover()).
 *
 * @param[in] base  I2C module base address (from g_i2c_base).
 *
 * @return HAL_I2C_ERR_NACK if the target did not acknowledge,
 *         HAL_I2C_ERR_ARB_LOST if arbitration was lost, else HAL_I2C_OK.
 */
static hal_i2c_status_t hal_i2c_get_error (uint32_t base)
{
    hal_i2c_status_t result = HAL_I2C_OK;
    const uint16_t status = I2C_getStatus(base);

    if (0U != (I2C_STS_NO_ACK & status))
    {
        result = HAL_I2C_ERR_NACK;
    }
    else if (0U != (I2C_STS_ARB_LOST & status))
    {
        result = HAL_I2C_ERR_ARB_LOST;
    }
    else
    {
        /* No bus error. */
    }

    return result;
}

/**
 * @brief Bring an I2C module back to a clean state after a failed
 *        transfer: release the bus (STOP), clear the error flags and
 *        empty the FIFOs, so the next transfer does not see the old error.
 *
 * @param[in] base   I2C module base address (from g_i2c_base).
 * @param[in] error  Error that ended the transfer. No STOP is sent after
 *                   HAL_I2C_ERR_ARB_LOST: the bus then belongs to another
 *                   controller.
 *
 * @return None.
 */
static void hal_i2c_recover (uint32_t base, hal_i2c_status_t error)
{
    if (HAL_I2C_ERR_ARB_LOST != error)
    {
        I2C_sendStopCondition(base);
    }

    I2C_clearStatus(base, I2C_STS_NO_ACK | I2C_STS_ARB_LOST);

    /* Disabling the FIFOs resets their pointers, which drops any byte
     * that was not sent. */
    I2C_disableFIFO(base);
    I2C_enableFIFO(base);
}

/**
 * @brief Wait until the TX FIFO has room for at least one byte.
 *
 * @param[in] base     I2C module base address (from g_i2c_base).
 * @param[in] p_state  Channel settings (from g_i2c_state); not NULL.
 *
 * @return HAL_I2C_OK when there is room; HAL_I2C_ERR_NACK or
 *         HAL_I2C_ERR_ARB_LOST if a bus error occurs while waiting;
 *         HAL_I2C_ERR_TIMEOUT after the channel timeout.
 */
static hal_i2c_status_t hal_i2c_wait_tx_space (uint32_t base,
                                               const hal_i2c_state_t * p_state)
{
    bool has_space = false;
    uint32_t start = 0U;
    hal_i2c_status_t result = hal_i2c_time_start(p_state, &start);


    while ((HAL_I2C_OK == result) && (!has_space))
    {
        result = hal_i2c_get_error(base);
        if (HAL_I2C_OK == result)
        {
            if (I2C_FIFO_TXFULL != I2C_getTxFIFOStatus(base))
            {
                has_space = true;
            }
            else if (hal_i2c_time_is_up(p_state, start))
            {
                result = HAL_I2C_ERR_TIMEOUT;
            }
            else
            {
                /* Not yet: keep waiting. */
            }
        }
    }

    return result;
}

/**
 * @brief Wait until the module has generated the STOP condition that
 *        ends the transfer, then clear the STOP flag.
 *
 * @param[in] base     I2C module base address (from g_i2c_base).
 * @param[in] p_state  Channel settings (from g_i2c_state); not NULL.
 *
 * @return HAL_I2C_OK after the STOP; HAL_I2C_ERR_NACK or
 *         HAL_I2C_ERR_ARB_LOST if a bus error occurs while waiting (no STOP
 *         follows a NACK on this module); HAL_I2C_ERR_TIMEOUT after the
 *         channel timeout.
 */
static hal_i2c_status_t hal_i2c_wait_stop (uint32_t base,
                                           const hal_i2c_state_t * p_state)
{
    bool stopped = false;
    uint32_t start = 0U;
    hal_i2c_status_t result = hal_i2c_time_start(p_state, &start);


    while ((HAL_I2C_OK == result) && (!stopped))
    {
        result = hal_i2c_get_error(base);
        if (HAL_I2C_OK == result)
        {
            if (0U != (I2C_getStatus(base) & I2C_STS_STOP_CONDITION))
            {
                stopped = true;
                I2C_clearStatus(base, I2C_STS_STOP_CONDITION);
            }
            else if (hal_i2c_time_is_up(p_state, start))
            {
                result = HAL_I2C_ERR_TIMEOUT;
            }
            else
            {
                /* Not yet: keep waiting. */
            }
        }
    }

    return result;
}

/**
 * @brief Check that a controller transfer can start: valid channel and
 *        length, target address within the channel's address mode, and
 *        a free bus. Nothing is written to the hardware.
 *
 * @param[in]  channel      I2C channel.
 * @param[in]  target_addr  Target address (right-aligned).
 * @param[in]  length       Number of bytes (must not be 0).
 * @param[out] p_base       Receives the module base address on success;
 *                          not written on failure.
 *
 * @return HAL_I2C_OK if the transfer can start; HAL_I2C_ERR_PARAM for an
 *         invalid parameter; HAL_I2C_ERR_BUSY if the bus is in use.
 */
static hal_i2c_status_t hal_i2c_check_transfer (hal_i2c_channel_t channel,
                                                uint16_t target_addr,
                                                uint16_t length,
                                                uint32_t * p_base)
{
    hal_i2c_status_t result = HAL_I2C_OK;
    uint32_t base = 0U;

    if ((NULL == p_base) || (0U == length) ||
        ((uint32_t)channel >= HAL_I2C_C28X_COUNT))
    {
        result = HAL_I2C_ERR_PARAM;
    }

    /* The channel is valid from here on: g_i2c_base and g_i2c_state can
     * be indexed with it. */
    if (HAL_I2C_OK == result)
    {
        uint16_t max_addr = HAL_I2C_MAX_ADDR_7BITS_MODE;

        base = g_i2c_base[channel];

        if (HAL_I2C_ADDR_10BIT == g_i2c_state[channel].addr_mode)
        {
            max_addr = HAL_I2C_MAX_ADDR_10BITS_MODE;
        }

        if (target_addr > max_addr)
        {
            result = HAL_I2C_ERR_PARAM;
        }
    }

    if (HAL_I2C_OK == result)
    {
        if ((I2C_isBusBusy(base)) || (I2C_getStopConditionStatus(base)))
        {
            result = HAL_I2C_ERR_BUSY;
        }
    }

    if (HAL_I2C_OK == result)
    {
        *p_base = base;
    }

    return result;
}

/**
 * @brief Wait until the RX FIFO holds at least one received byte.
 *
 * @param[in] base     I2C module base address (from g_i2c_base).
 * @param[in] p_state  Channel settings (from g_i2c_state); not NULL.
 *
 * @return HAL_I2C_OK when a byte is available; HAL_I2C_ERR_NACK or
 *         HAL_I2C_ERR_ARB_LOST if a bus error occurs while waiting;
 *         HAL_I2C_ERR_TIMEOUT after the channel timeout.
 */
static hal_i2c_status_t hal_i2c_wait_rx_data (uint32_t base,
                                              const hal_i2c_state_t * p_state)
{
    bool has_data = false;
    uint32_t start = 0U;
    hal_i2c_status_t result = hal_i2c_time_start(p_state, &start);


    while ((HAL_I2C_OK == result) && (!has_data))
    {
        result = hal_i2c_get_error(base);
        if (HAL_I2C_OK == result)
        {
            if (I2C_FIFO_RXEMPTY != I2C_getRxFIFOStatus(base))
            {
                has_data = true;
            }
            else if (hal_i2c_time_is_up(p_state, start))
            {
                result = HAL_I2C_ERR_TIMEOUT;
            }
            else
            {
                /* Not yet: keep waiting. */
            }
        }
    }

    return result;
}

/**
 * @brief Start a controller transfer (or one phase of hal_i2c_write_read()):
 *        clear the old flags, set address, count and mode, send START.
 *
 * @param[in] base         I2C module base address (from g_i2c_base).
 * @param[in] target_addr  Target address (right-aligned, already checked).
 * @param[in] length       Number of bytes in this phase (already checked).
 * @param[in] mode         I2C_CONTROLLER_SEND_MODE or
 *                         I2C_CONTROLLER_RECEIVE_MODE.
 * @param[in] send_stop    true: send STOP when the count reaches 0.
 *                         false: keep the bus after the last byte (for a
 *                         repeated START); ARDY is set instead.
 *
 * @return None.
 */
static void hal_i2c_start (uint32_t base, uint16_t target_addr, uint16_t length,
                           uint16_t mode, bool send_stop)
{
    /* A STOP sent by an earlier recovery leaves the STOP flag set;
     * clear it so that wait_stop() sees only this transfer's STOP. */
    I2C_clearStatus(base,
                    I2C_STS_STOP_CONDITION | I2C_STS_NO_ACK | I2C_STS_ARB_LOST);
    I2C_setTargetAddress(base, target_addr);
    I2C_setDataCount(base, length);
    I2C_setConfig(base, mode);
    I2C_sendStartCondition(base);

    if (send_stop)
    {
        /* In this mode STP means: send STOP when the count reaches 0. */
        I2C_sendStopCondition(base);
    }
}

/**
 * @brief Wait until the module sets ARDY: the count of a transfer started
 *        without STOP has reached 0 and the module holds the bus, ready
 *        for a repeated START. ARDY is cleared by the next START.
 *
 * @param[in] base     I2C module base address (from g_i2c_base).
 * @param[in] p_state  Channel settings (from g_i2c_state); not NULL.
 *
 * @return HAL_I2C_OK when ARDY is set; HAL_I2C_ERR_NACK or
 *         HAL_I2C_ERR_ARB_LOST if a bus error occurs while waiting;
 *         HAL_I2C_ERR_TIMEOUT after the channel timeout.
 */
static hal_i2c_status_t hal_i2c_wait_ready (uint32_t base,
                                            const hal_i2c_state_t * p_state)
{
    bool ready = false;
    uint32_t start = 0U;
    hal_i2c_status_t result = hal_i2c_time_start(p_state, &start);

    while ((HAL_I2C_OK == result) && (!ready))
    {
        result = hal_i2c_get_error(base);

        if (HAL_I2C_OK == result)
        {
            if (0U != (I2C_getStatus(base) & I2C_STS_REG_ACCESS_RDY))
            {
                ready = true;
            }
            else if (hal_i2c_time_is_up(p_state, start))
            {
                result = HAL_I2C_ERR_TIMEOUT;
            }
            else
            {
                /* Not yet: keep waiting. */
            }
        }
    }

    return result;
}

/**
 * @brief Read the timer at the start of a wait.
 *
 * @param[in]  p_state  Channel settings (from g_i2c_state); not NULL.
 * @param[out] p_start  Receives the start time in timer ticks; not NULL.
 *
 * @return HAL_I2C_OK on success; HAL_I2C_ERR_TIMEOUT if the timer cannot be
 *         read. hal_i2c_init() checked the timer channel, so that should not
 *         happen; if it does, time cannot be measured and failing the wait
 *         is the safe choice.
 */
static hal_i2c_status_t hal_i2c_time_start (const hal_i2c_state_t * p_state,
                                            uint32_t * p_start)
{
    hal_i2c_status_t i2c_result = HAL_I2C_OK;
    const hal_timer_status_t timer_result =
            hal_timer_now(p_state->timer_channel, p_start);

    if (HAL_TIMER_OK != timer_result)
    {
        i2c_result = HAL_I2C_ERR_TIMEOUT;
    }

    return i2c_result;
}

/**
 * @brief Check whether a wait that started at start has lasted longer than
 *        the channel timeout.
 *
 * @param[in] p_state  Channel settings (from g_i2c_state); not NULL.
 * @param[in] start    Value from hal_i2c_time_start().
 *
 * @return true if more than timeout_ticks have passed, or if the timer
 *         cannot be read (time cannot be measured, so the wait is failed
 *         on the safe side); false otherwise.
 */
static bool hal_i2c_time_is_up (const hal_i2c_state_t * p_state, uint32_t start)
{
    uint32_t elapsed = 0U;
    bool is_up = false;

    const hal_timer_status_t timer_result =
            hal_timer_elapsed(p_state->timer_channel, start, &elapsed);

    if ((HAL_TIMER_OK != timer_result) || (elapsed > p_state->timeout_ticks))
    {
        is_up = true;
    }

    return is_up;
}

/*** end of file ***/
