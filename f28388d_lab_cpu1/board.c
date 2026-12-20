/** @file board.c
 *
 * @brief Board support: pin configuration for the custom F28388D board.
 *
 * Pin map:
 *   GPIO0  I2CA SDA
 *   GPIO1  I2CA SCL
 *   GPIO2  I2CB SDA
 *   GPIO3  I2CB SCL
 *
 * TODO: verify the pin map and pull-ups against the board schematic.
 *
 * @par
 * COPYRIGHT NOTICE: (c) 2026 Sertan Araz.  All rights reserved.
 */

#include "board.h"

#include <stdint.h>

#include "driverlib.h"
#include "device.h"

/* Private constants. */

/* GPIO numbers of the I2C pins. */
#define BOARD_PIN_I2CA_SDA 0U
#define BOARD_PIN_I2CA_SCL 1U
#define BOARD_PIN_I2CB_SDA 2U
#define BOARD_PIN_I2CB_SCL 3U

/* Private types. */

/* Private data (file-scope variables use the g_ prefix). */

/* Private function prototypes (static). */

static void board_init_i2c_pin(uint32_t pin, uint32_t pin_config);

/* Public functions. */

/* See board.h. */
void board_init (void)
{
    board_init_i2c_pin(BOARD_PIN_I2CA_SDA, GPIO_0_I2CA_SDA);
    board_init_i2c_pin(BOARD_PIN_I2CA_SCL, GPIO_1_I2CA_SCL);
    board_init_i2c_pin(BOARD_PIN_I2CB_SDA, GPIO_2_I2CB_SDA);
    board_init_i2c_pin(BOARD_PIN_I2CB_SCL, GPIO_3_I2CB_SCL);
}

/* Private functions. */

/**
 * @brief Configure one I2C pin: pull-up, asynchronous input (the I2C
 *        module filters the signal itself), then the pin mux.
 *
 * The pad and qualification are set before the mux, so the pin is
 * already configured when it is connected to the I2C module.
 *
 * @param[in] pin         GPIO number.
 * @param[in] pin_config  Pin mux value from pin_map.h (GPIO_x_I2Cy_zzz).
 *
 * @return None.
 */
static void board_init_i2c_pin (uint32_t pin, uint32_t pin_config)
{
    GPIO_setPadConfig(pin, GPIO_PIN_TYPE_PULLUP);
    GPIO_setQualificationMode(pin, GPIO_QUAL_ASYNC);
    GPIO_setPinConfig(pin_config);
}

/*** end of file ***/
