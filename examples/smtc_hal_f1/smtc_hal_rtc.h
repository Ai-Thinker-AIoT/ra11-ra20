/**
 * @file      smtc_hal_rtc.h
 *
 * @brief     RTC Hardware Abstraction Layer definition
 */
#ifndef __SMTC_HAL_RTC_H__
#define __SMTC_HAL_RTC_H__

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>
#include <stdbool.h>

void hal_rtc_init(void);
uint32_t hal_rtc_get_time_s(void);
uint32_t hal_rtc_get_time_ms(void);
uint32_t hal_rtc_get_time_100us(void);
void hal_rtc_wakeup_timer_set_ms(const int32_t milliseconds);
void hal_rtc_wakeup_timer_stop(void);
void hal_rtc_set_offset_to_test_wrapping(uint32_t offset);

#ifdef __cplusplus
}
#endif

#endif