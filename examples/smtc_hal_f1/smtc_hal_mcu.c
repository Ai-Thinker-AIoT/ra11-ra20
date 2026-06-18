/**
 * @file      smtc_hal_mcu.c
 *
 * @brief     MCU Hardware Abstraction Layer implementation
 */
#include <stdint.h>
#include <stdbool.h>
#include "smtc_hal_mcu.h"
#include "modem_pinout.h"
#include "stm32f1xx_hal.h"
#include "smtc_hal_uart.h"
#include "smtc_hal_rtc.h"
#include "smtc_hal_spi.h"
#include "smtc_hal_lp_timer.h"
#include "smtc_hal_watchdog.h"

#define LOW_POWER_MODE 0
#ifndef HW_DEBUG_PROBE
#define HW_DEBUG_PROBE 0
#endif

static void system_clock_config(void)
{
    RCC_OscInitTypeDef RCC_OscInitStruct = {0};
    RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};

    HAL_PWR_EnableBkUpAccess();
    // 配置 HSE 振荡器
    RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSE|RCC_OSCILLATORTYPE_LSI;
    RCC_OscInitStruct.HSEState = RCC_HSE_ON;           // 开启 HSE
    RCC_OscInitStruct.LSEState = RCC_LSE_OFF;          // 不使用 LSE
    RCC_OscInitStruct.HSIState = RCC_HSI_OFF;          // 关闭 HSI（可选）
    RCC_OscInitStruct.LSIState = RCC_LSI_ON;          // 使用 LSI
    
    // PLL 配置：HSE 8MHz /1 *9 = 72MHz
    RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
    RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSE;
    RCC_OscInitStruct.PLL.PLLMUL = RCC_PLL_MUL9;       // 8MHz * 9 = 72MHz
    
    // 注意：F103 没有 PLL.PLLDIV，也没有 HSEPredivValue
    // HSE 预分频在 PLL 输入之前，但 F103 固定为 1（除非使用 HSE 分频器）
    
    if(HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK) {
        mcu_panic();
    }

    // 配置时钟源和分频器
    RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK | RCC_CLOCKTYPE_SYSCLK |
                                   RCC_CLOCKTYPE_PCLK1 | RCC_CLOCKTYPE_PCLK2;
    RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
    RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;   // HCLK = SYSCLK = 72MHz
    RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV2;    // PCLK1 = HCLK/2 = 36MHz
    RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;    // PCLK2 = HCLK = 72MHz
    
    if(HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_2) != HAL_OK) {
        mcu_panic();
    }
    
    // 可选：配置 Systick 中断优先级（如果需要）
    HAL_SYSTICK_Config(HAL_RCC_GetHCLKFreq() / 1000);  // 1ms 中断
    HAL_SYSTICK_CLKSourceConfig(SYSTICK_CLKSOURCE_HCLK);
    HAL_NVIC_SetPriority(SysTick_IRQn, 0, 0);
}

void hal_mcu_critical_section_begin(uint32_t* mask)
{
    *mask = __get_PRIMASK();
    __disable_irq();
}

void hal_mcu_critical_section_end(uint32_t* mask)
{
    __set_PRIMASK(*mask);
}

void hal_mcu_disable_irq(void)
{
    __disable_irq();
}

void hal_mcu_enable_irq(void)
{
    __enable_irq();
}

void hal_mcu_init(void)
{
    HAL_Init();
    system_clock_config();
    hal_watchdog_init();
    
#if HAL_DBG_TRACE == HAL_FEATURE_ON
    trace_uart_init();
#endif
    
    hal_gpio_init_out(RADIO_NSS, 1);
    hal_gpio_init_in(RADIO_BUSY_PIN, BSP_GPIO_PULL_MODE_NONE, BSP_GPIO_IRQ_MODE_OFF, NULL);
    hal_gpio_init_in(RADIO_DIOX, BSP_GPIO_PULL_MODE_DOWN, BSP_GPIO_IRQ_MODE_OFF, NULL);
    hal_gpio_init_out(RADIO_NRST, 1);
    
    hal_lp_timer_init(HAL_LP_TIMER_ID_1);
    hal_spi_init(RADIO_SPI_ID, RADIO_SPI_MOSI, RADIO_SPI_MISO, RADIO_SPI_SCLK);
    hal_rtc_init();
}

void hal_mcu_reset(void)
{
    __disable_irq();
    NVIC_SystemReset();
}

void hal_mcu_wait_us(const int32_t microseconds)
{
    uint32_t nop_count = microseconds * 8;  // 72MHz下粗略估算
    for(uint32_t i = 0; i < nop_count; i++) {
        __NOP();
    }
}

void hal_mcu_delay(const int32_t milliseconds)
{
    if(milliseconds <= 0) return;
    HAL_Delay(milliseconds);
}

void hal_mcu_set_sleep_for_ms(const int32_t milliseconds)
{
    if(milliseconds <= 0) return;
    
    // HAL_SuspendTick();
    HAL_Delay(milliseconds);
    // HAL_ResumeTick();
}

void SysTick_Handler(void)
{
    HAL_IncTick();
    HAL_SYSTICK_IRQHandler();
}

void HardFault_Handler(void)
{
    SMTC_HAL_TRACE_ERROR("HARDFAULT_Handler\n");
    while(1);
}