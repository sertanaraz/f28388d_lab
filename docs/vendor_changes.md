# Changes to vendor files (C2000Ware 6.00.01.00)

These files come from C2000Ware and were changed for this project.
Re-apply these changes whenever C2000Ware is updated.

## CPU1 and CPU2 (same changes in both projects)

| File | Change | Reason |
|------|--------|--------|
| device/device.c | asm( -> __asm( (1 place) | Strict ANSI mode: plain asm is a TI extension |
| device/driverlib/sysctl.h | asm( -> __asm( (4 macros, 1 comment) | Strict ANSI mode: plain asm is a TI extension |
| device/driverlib/inc/hw_types.h | HWREGB cast: (int16_t *) -> (int *) | Strict ANSI mode: __byte() takes int *, and int16_t is short on C28x |
| device/device.h | DEVICE_SYSCLK_FREQ: U suffix on all literals (2 macros: controlCARD and LaunchPad) | MISRA C 10.4: unsigned DEVICE_OSCSRC_FREQ was multiplied by signed literals |

## CM

| File | Change | Reason |
|------|--------|--------|
| startup_cm.c | Added includes: inc/hw_types.h, inc/hw_memmap.h, inc/hw_flash.h, inc/hw_nmi.h (NOTE in file) | NMI handler uses HWREG and register definitions that the file did not include |
| device/driverlib_cm/ethernet.h | interrupt -> __interrupt (3 prototypes) | Strict ANSI mode: plain interrupt is a TI extension |
| device/driverlib_cm/i2c.h | I2C_RxFIFOCfg: enum -> typedef uint32_t + #defines (NOTE in file) | C99: enum constants must fit in int; two values were above INT_MAX |

## Project settings (not file changes)

- All three projects: the include path and driverlib.lib point to the
  copy inside the project (device/driverlib or device/driverlib_cm),
  not to the installed C2000Ware.
- CM: startup_cm.c is built with --relaxed_ansi (file-level CCS option).
  See docs/deviations.md, D-002.

## How to update C2000Ware

1. Copy the new vendor files into each project's device/ folder
   (and startup_cm.c for CM).
2. Re-apply every change listed above. Changes marked in the files
   themselves start with "NOTE:".
3. Build all three projects and run tools/run_cppcheck.sh.
