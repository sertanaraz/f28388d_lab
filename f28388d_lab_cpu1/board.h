/** @file board.h
 *
 * @brief Board support: pin configuration for the custom F28388D board.
 *
 * @par
 * COPYRIGHT NOTICE: (c) 2026 Sertan Araz.  All rights reserved.
 */

#ifndef BOARD_H
#define BOARD_H

/* Public constants. */

/* Public types. */

/* Public function prototypes. */

/**
 * @brief Configure the board: pin mux and pad settings of every peripheral
 *        used on this board (pin map: see board.c). Call once, after
 *        Device_init() and before the peripheral drivers are initialized.
 *
 * @return None.
 */
void board_init(void);

#endif /* BOARD_H */

/*** end of file ***/
