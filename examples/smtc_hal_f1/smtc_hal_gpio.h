/**
 * @file      smtc_hal_gpio.h
 *
 * @brief     GPIO Hardware Abstraction Layer definition
 */
#ifndef __SMTC_HAL_GPIO_H__
#define __SMTC_HAL_GPIO_H__

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>
#include <stdio.h>
#include "smtc_hal_gpio_pin_names.h"

/*!
 * GPIO IRQ data context
 */
typedef struct gpio_irq_s
{
    hal_gpio_pin_names_t pin;
    void*                context;
    void (*callback)(void* context);
} hal_gpio_irq_t;

/*!
 * GPIO Pull modes
 */
typedef enum gpio_pull_mode_e
{
    BSP_GPIO_PULL_MODE_NONE = 0,
    BSP_GPIO_PULL_MODE_UP   = 1,
    BSP_GPIO_PULL_MODE_DOWN = 2,
} hal_gpio_pull_mode_t;

/*!
 * GPIO IRQ modes
 */
typedef enum gpio_irq_mode_e
{
    BSP_GPIO_IRQ_MODE_OFF            = 0,
    BSP_GPIO_IRQ_MODE_RISING         = 1,
    BSP_GPIO_IRQ_MODE_FALLING        = 2,
    BSP_GPIO_IRQ_MODE_RISING_FALLING = 3,
} hal_gpio_irq_mode_t;

void hal_gpio_init_out(const hal_gpio_pin_names_t pin, const uint32_t value);
void hal_gpio_init_in(const hal_gpio_pin_names_t pin, const hal_gpio_pull_mode_t pull_mode,
                      const hal_gpio_irq_mode_t irq_mode, hal_gpio_irq_t* irq);
void hal_gpio_irq_attach(const hal_gpio_irq_t* irq);
void hal_gpio_irq_deatach(const hal_gpio_irq_t* irq);
void hal_gpio_irq_enable(void);
void hal_gpio_irq_disable(void);
void hal_gpio_set_value(const hal_gpio_pin_names_t pin, const uint32_t value);
uint32_t hal_gpio_get_value(const hal_gpio_pin_names_t pin);
void hal_gpio_clear_pending_irq(const hal_gpio_pin_names_t pin);
void hal_gpio_enable_clock(const hal_gpio_pin_names_t pin);

#ifdef __cplusplus
}
#endif

#endif