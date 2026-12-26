/** @file cpu1_main.c
 *
 * @brief CPU1 (C28x) application entry point.
 *
 * @par
 * COPYRIGHT NOTICE: (c) 2026 Sertan Araz.  All rights reserved.
 */

#include "driverlib.h"
#include "device.h"
#include "board.h"
#include "hal_i2c.h"
#include "hal_timer.h"

/* TODO: test only; remove when the LCD driver is added. */
#define TEST_I2C_ADDR 0x27U /* PCF8574 I2C expander of the 16x2 LCD. */
#define TEST_DATA_LENGTH 10U
#define TEST_READ_LENGTH 1U

volatile uint32_t second_counter = 0U;

static void my_timer_callback(hal_timer_channel_t channel);

/**
 * @brief CPU1 entry point: initializes the device and runs the main loop.
 *
 * @return Never returns.
 */
int main (void)
{
    hal_i2c_status_t channel_status;
    const hal_i2c_config_t my_i2c = {.addr_mode = HAL_I2C_ADDR_7BIT,
                                     .bitrate_hz = 100000U,
                                     .timer_channel = HAL_TIMER_1,
                                     .timeout_us = 10000U};

    /* TODO: test only; remove when the LCD driver is added. */
    const uint_least8_t test_data[TEST_DATA_LENGTH] = {1U, 2U, 3U, 4U, 5U,
                                                       6U, 7U, 8U, 9U, 10U};
    /* TODO: test only; remove when the LCD driver is added. */
    uint_least8_t read_data[TEST_READ_LENGTH] = {0U};

    hal_timer_status_t timer_status;

    /* TODO: test only; remove when the LCD driver is added. */
    uint32_t start = 0U;
    uint32_t elapsed = 0U;

    /* Clocks, flash wait states and peripheral clocks. */
    Device_init();

    board_init();

    /* Start with the PIE disabled and every vector pointing to a default
     * handler, so that no interrupt can reach an unset vector. */
    Interrupt_initModule();
    Interrupt_initVectorTable();

    timer_status = hal_timer_tick_init(HAL_TIMER_0, 1000U, &my_timer_callback);

    if (HAL_TIMER_OK != timer_status)
    {
        ESTOP0;
    }

    /* Time base: CPU Timer 1, 1 us ticks. */
    timer_status = hal_timer_init(HAL_TIMER_1);
    if (HAL_TIMER_OK != timer_status)
    {
        ESTOP0;
    }

    /* TODO: test only; remove when the LCD driver is added. */
    timer_status = hal_timer_now(HAL_TIMER_1, &start);
    if (HAL_TIMER_OK != timer_status)
    {
        ESTOP0;
    }

    /* TODO: test only; remove when the LCD driver is added. */
    timer_status = hal_timer_delay(HAL_TIMER_1, 200000U); /* 200 ms */
    if (HAL_TIMER_OK != timer_status)
    {
        ESTOP0;
    }

    /* TODO: test only; remove when the LCD driver is added. */
    timer_status = hal_timer_elapsed(HAL_TIMER_1, start, &elapsed);
    if (HAL_TIMER_OK != timer_status)
    {
        ESTOP0;
    }

    channel_status = hal_i2c_init(HAL_I2C_0, &my_i2c);
    if (HAL_I2C_OK != channel_status)
    {
        ESTOP0;
    }

    channel_status = hal_i2c_init(HAL_I2C_1, &my_i2c);
    if (HAL_I2C_OK != channel_status)
    {
        ESTOP0;
    }

    /* Global interrupts (INTM) and real-time debug interrupts (DBGM). */
    EINT;
    ERTM;

    /* TODO: test only; remove when the LCD driver is added. */
    channel_status = hal_i2c_write(HAL_I2C_0, TEST_I2C_ADDR, test_data,
                                   TEST_DATA_LENGTH);
    if (HAL_I2C_OK != channel_status)
    {
        //  ESTOP0;
    }

    /* TODO: test only; remove when the LCD driver is added. */
    channel_status =
            hal_i2c_read(HAL_I2C_0, TEST_I2C_ADDR, read_data, TEST_READ_LENGTH);
    if (HAL_I2C_OK != channel_status)
    {
        //  ESTOP0;
    }

    /* TODO: test only; remove when the LCD driver is added. */
    channel_status = hal_i2c_write_read(HAL_I2C_0, TEST_I2C_ADDR, test_data, 1U,
                                        read_data, TEST_READ_LENGTH);
    if (HAL_I2C_OK != channel_status)
    {
        //   ESTOP0;
    }

    for (;;)
    {
        /* Main loop: nothing to do yet. */
    }
}

static void my_timer_callback (hal_timer_channel_t channel)
{
    static uint32_t counter = 0U;
    if (1000U <= counter)
    {
        second_counter++;
        counter = 0;
    }
    else
    {
        counter++;
    }
}
/*** end of file ***/
