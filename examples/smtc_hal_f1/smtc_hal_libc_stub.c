/**
 * @file      smtc_hal_libc_stub.c
 *
 * @brief     LIBC stub functions
 */
#include <stdint.h>
#include <stdbool.h>
#include "smtc_hal_mcu.h"

int __attribute__((weak)) _close(int fildes)
{
    mcu_panic();
    return -1;
}

int __attribute__((weak)) _lseek(int file, int ptr, int dir)
{
    mcu_panic();
    return -1;
}

int __attribute__((weak)) _read(int file, char* ptr, int len)
{
    mcu_panic();
    return -1;
}

int __attribute__((weak)) _write(int file, char* ptr, int len)
{
    mcu_panic();
    return -1;
}

int __attribute__((weak)) _isatty(int file)
{
    mcu_panic();
    return 0;
}