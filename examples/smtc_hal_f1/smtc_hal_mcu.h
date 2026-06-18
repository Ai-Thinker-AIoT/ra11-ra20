/**
 * @file      smtc_hal_mcu.h
 *
 * @brief     MCU Hardware Abstraction Layer definition
 */
#ifndef __SMTC_HAL_MCU_H__
#define __SMTC_HAL_MCU_H__

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>
#include <stdbool.h>
#include "smtc_hal_dbg_trace.h"

#define mcu_panic(...) \
    do { \
        SMTC_HAL_TRACE_ERROR("mcu_panic:%s\n", __func__); \
        SMTC_HAL_TRACE_ERROR("-> " __VA_ARGS__); \
        hal_mcu_reset(); \
    } while(0)

#define CRITICAL_SECTION_BEGIN() uint32_t mask; hal_mcu_critical_section_begin(&mask)
#define CRITICAL_SECTION_END() hal_mcu_critical_section_end(&mask)

void hal_mcu_critical_section_begin(uint32_t* mask);
void hal_mcu_critical_section_end(uint32_t* mask);
void hal_mcu_disable_irq(void);
void hal_mcu_enable_irq(void);
void hal_mcu_init(void);
void hal_mcu_reset(void);
void hal_mcu_wait_us(const int32_t microseconds);
void hal_mcu_set_sleep_for_ms(const int32_t milliseconds);
void hal_mcu_delay(const int32_t milliseconds);

#ifdef __cplusplus
}
#endif

#endif