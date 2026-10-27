/**
 * @file      smtc_hal_rtc.c
 *
 * @brief     RTC Hardware Abstraction Layer implementation
 */
#include <time.h>
#include "smtc_hal_rtc.h"
#include "stm32f1xx_hal.h"
#include "smtc_hal_mcu.h"

static RTC_HandleTypeDef hal_rtc_handle;
static volatile uint64_t sys_tick_ms = 0;     // SysTick毫秒计数器
// static volatile uint32_t rtc_seconds = 0;     // RTC秒计数器
// static uint32_t          offset_to_test_wrapping = 0;

void HAL_SYSTICK_Callback(void)
{
    sys_tick_ms++;
}

void hal_rtc_init(void)
{
    hal_rtc_handle.Instance = RTC;
    hal_rtc_handle.Init.AsynchPrediv = RTC_AUTO_1_SECOND;
    hal_rtc_handle.Init.OutPut = RTC_OUTPUTSOURCE_NONE;
    if(HAL_RTC_Init(&hal_rtc_handle) != HAL_OK) {
        mcu_panic();
    }
    
    // // 使能RTC秒中断
    // HAL_NVIC_SetPriority(RTC_IRQn, 0, 0);
    // HAL_NVIC_EnableIRQ(RTC_IRQn);
}

uint32_t hal_rtc_get_time_s(void)
{
    return HAL_GetTick( ) / 1000u;
}

uint32_t hal_rtc_get_time_ms(void)
{
    /* SysTick HAL_IncTick; HAL_SYSTICK_Callback was never called so sys_tick_ms stayed 0. */
    return HAL_GetTick( );
}

void hal_rtc_wakeup_timer_set_ms(const int32_t milliseconds)
{
    // STM32F1 RTC没有wakeup timer，使用TIM2替代
    // 这个功能在lp_timer中实现
}

void hal_rtc_wakeup_timer_stop(void)
{
    // 在lp_timer中实现
}

void hal_rtc_set_offset_to_test_wrapping(uint32_t offset)
{
    // offset_to_test_wrapping = offset;
}

void RTC_IRQHandler(void)
{
    // 处理秒中断
    // if(__HAL_RTC_SECOND_GET_FLAG(&hal_rtc_handle, RTC_FLAG_SEC) != RESET) {
    //     __HAL_RTC_SECOND_CLEAR_FLAG(&hal_rtc_handle, RTC_FLAG_SEC);
    //     rtc_seconds++;  // 每秒增加1
    // }
}

void HAL_RTC_MspInit(RTC_HandleTypeDef *hrtc)
{
  RCC_PeriphCLKInitTypeDef  PeriphClkInitStruct;
  
  __HAL_RCC_PWR_CLK_ENABLE();
  HAL_PWR_EnableBkUpAccess();

  PeriphClkInitStruct.PeriphClockSelection = RCC_PERIPHCLK_RTC;
  PeriphClkInitStruct.RTCClockSelection = RCC_RTCCLKSOURCE_LSI;
  if(HAL_RCCEx_PeriphCLKConfig(&PeriphClkInitStruct) != HAL_OK)
  { 
    mcu_panic();
  }

  __HAL_RCC_RTC_ENABLE(); 
  
}
void HAL_RTC_MspDeInit(RTC_HandleTypeDef *hrtc)
{
   __HAL_RCC_RTC_DISABLE();
}