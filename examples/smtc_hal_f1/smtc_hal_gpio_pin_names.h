/**
 * @file      smtc_hal_gpio_pin_names.h
 *
 * @brief     Defines STM32F103C8T6 platform pin names
 */
#ifndef __SMTC_HAL_GPIO_PIN_NAMES_H__
#define __SMTC_HAL_GPIO_PIN_NAMES_H__

#ifdef __cplusplus
extern "C" {
#endif

typedef enum gpio_pin_names_e
{
    // GPIOA
    PA_0  = 0x00,
    PA_1  = 0x01,
    PA_2  = 0x02,
    PA_3  = 0x03,
    PA_4  = 0x04,
    PA_5  = 0x05,
    PA_6  = 0x06,
    PA_7  = 0x07,
    PA_8  = 0x08,
    PA_9  = 0x09,
    PA_10 = 0x0A,
    PA_11 = 0x0B,
    PA_12 = 0x0C,
    PA_13 = 0x0D,  // SWDIO
    PA_14 = 0x0E,  // SWCLK
    PA_15 = 0x0F,
    
    // GPIOB
    PB_0  = 0x10,
    PB_1  = 0x11,
    PB_2  = 0x12,
    PB_3  = 0x13,  // JTDO
    PB_4  = 0x14,  // JNTRST
    PB_5  = 0x15,
    PB_6  = 0x16,
    PB_7  = 0x17,
    PB_8  = 0x18,
    PB_9  = 0x19,
    PB_10 = 0x1A,
    PB_11 = 0x1B,
    PB_12 = 0x1C,
    PB_13 = 0x1D,
    PB_14 = 0x1E,
    PB_15 = 0x1F,
    
    // GPIOC
    PC_13 = 0x2D,  // LED
    PC_14 = 0x2E,  // OSC32_IN
    PC_15 = 0x2F,  // OSC32_OUT
    
    // Not connected
    NC = -1
} hal_gpio_pin_names_t;

#ifdef __cplusplus
}
#endif

#endif