/** @file cpu1_main.c
 *
 * @brief CPU1 (C28x) application entry point.
 *
 * @par
 * COPYRIGHT NOTICE: (c) 2026 Sertan Araz.  All rights reserved.
 */

#include "driverlib.h"
#include "device.h"

/**
 * @brief CPU1 entry point: initializes the device and runs the main loop.
 *
 * @return Never returns.
 */
int main (void)
{
    /* Clocks, flash wait states and peripheral clocks. */
    Device_init();

    /* Start with the PIE disabled and every vector pointing to a default
     * handler, so that no interrupt can reach an unset vector. */
    Interrupt_initModule();
    Interrupt_initVectorTable();

    /* Global interrupts (INTM) and real-time debug interrupts (DBGM). */
    EINT;
    ERTM;

    for (;;)
    {
        /* Main loop: nothing to do yet. */
    }
}

/*** end of file ***/
