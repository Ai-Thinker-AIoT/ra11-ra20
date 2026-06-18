/**
 * @file      smtc_hal_gpio.c
 *
 * @brief     GPIO Hardware Abstraction Layer implementation
 */
#include <stdint.h>
#include <stdbool.h>
#include "smtc_hal_gpio.h"
#include "stm32f1xx_hal.h"

typedef struct bsp_gpio_s
{
    hal_gpio_pin_names_t pin;
    uint32_t             mode;
    uint32_t             pull;
    uint32_t             speed;
} gpio_t;

static hal_gpio_irq_t const* gpio_irq[16];

static void gpio_init(const gpio_t* gpio, const uint32_t value, const hal_gpio_irq_t* irq)
{
    GPIO_InitTypeDef gpio_local;
    GPIO_TypeDef* gpio_port;
    
    uint8_t port_num = (gpio->pin & 0xF0) >> 4;
    uint8_t pin_num = gpio->pin & 0x0F;
    
    switch(port_num) {
        case 0: gpio_port = GPIOA; __HAL_RCC_GPIOA_CLK_ENABLE(); break;
        case 1: gpio_port = GPIOB; __HAL_RCC_GPIOB_CLK_ENABLE(); break;
        case 2: gpio_port = GPIOC; __HAL_RCC_GPIOC_CLK_ENABLE(); break;
        default: return;
    }
    
    gpio_local.Pin = (1 << pin_num);
    gpio_local.Mode = gpio->mode;
    gpio_local.Pull = gpio->pull;
    gpio_local.Speed = gpio->speed;
    
    HAL_GPIO_WritePin(gpio_port, gpio_local.Pin, (GPIO_PinState)value);
    HAL_GPIO_Init(gpio_port, &gpio_local);
    
    if((gpio->mode == GPIO_MODE_IT_RISING) || (gpio->mode == GPIO_MODE_IT_FALLING) ||
       (gpio->mode == GPIO_MODE_IT_RISING_FALLING)) {
        hal_gpio_irq_attach(irq);
        
        uint32_t exti_irq;
        if(pin_num < 5) {
            exti_irq = EXTI0_IRQn + pin_num;
            HAL_NVIC_SetPriority(exti_irq, 0, 0);
            HAL_NVIC_EnableIRQ(exti_irq);
        } else if(pin_num < 10) {
            HAL_NVIC_SetPriority(EXTI9_5_IRQn, 0, 0);
            HAL_NVIC_EnableIRQ(EXTI9_5_IRQn);
        } else {
            HAL_NVIC_SetPriority(EXTI15_10_IRQn, 0, 0);
            HAL_NVIC_EnableIRQ(EXTI15_10_IRQn);
        }
    }
}

void hal_gpio_init_in(const hal_gpio_pin_names_t pin, const hal_gpio_pull_mode_t pull_mode,
                      const hal_gpio_irq_mode_t irq_mode, hal_gpio_irq_t* irq)
{
    const uint32_t modes[] = { GPIO_MODE_INPUT, GPIO_MODE_IT_RISING, 
                               GPIO_MODE_IT_FALLING, GPIO_MODE_IT_RISING_FALLING };
    const uint32_t pulls[] = { GPIO_NOPULL, GPIO_PULLUP, GPIO_PULLDOWN };

    gpio_t gpio = {
        .pin = pin,
        .mode = modes[irq_mode],
        .pull = pulls[pull_mode],
        .speed = GPIO_SPEED_FREQ_LOW,
    };

    if(irq != NULL) {
        irq->pin = pin;
    }

    gpio_init(&gpio, GPIO_PIN_RESET, irq);
}

void hal_gpio_init_out(const hal_gpio_pin_names_t pin, const uint32_t value)
{
    gpio_t gpio = {
        .pin = pin,
        .mode = GPIO_MODE_OUTPUT_PP,
        .pull = GPIO_NOPULL,
        .speed = GPIO_SPEED_FREQ_HIGH,
    };
    gpio_init(&gpio, (value != 0) ? GPIO_PIN_SET : GPIO_PIN_RESET, NULL);
}

void hal_gpio_irq_attach(const hal_gpio_irq_t* irq)
{
    if((irq != NULL) && (irq->callback != NULL)) {
        gpio_irq[(irq->pin) & 0x0F] = irq;
    }
}

void hal_gpio_irq_deatach(const hal_gpio_irq_t* irq)
{
    if(irq != NULL) {
        gpio_irq[(irq->pin) & 0x0F] = NULL;
    }
}

void hal_gpio_irq_enable(void)
{
    HAL_NVIC_EnableIRQ(EXTI0_IRQn);
    HAL_NVIC_EnableIRQ(EXTI1_IRQn);
    HAL_NVIC_EnableIRQ(EXTI2_IRQn);
    HAL_NVIC_EnableIRQ(EXTI3_IRQn);
    HAL_NVIC_EnableIRQ(EXTI4_IRQn);
    HAL_NVIC_EnableIRQ(EXTI9_5_IRQn);
    HAL_NVIC_EnableIRQ(EXTI15_10_IRQn);
}

void hal_gpio_irq_disable(void)
{
    HAL_NVIC_DisableIRQ(EXTI0_IRQn);
    HAL_NVIC_DisableIRQ(EXTI1_IRQn);
    HAL_NVIC_DisableIRQ(EXTI2_IRQn);
    HAL_NVIC_DisableIRQ(EXTI3_IRQn);
    HAL_NVIC_DisableIRQ(EXTI4_IRQn);
    HAL_NVIC_DisableIRQ(EXTI9_5_IRQn);
    HAL_NVIC_DisableIRQ(EXTI15_10_IRQn);
}

void hal_gpio_set_value(const hal_gpio_pin_names_t pin, const uint32_t value)
{
    uint8_t port_num = (pin & 0xF0) >> 4;
    uint8_t pin_num = pin & 0x0F;
    GPIO_TypeDef* gpio_port;
    
    switch(port_num) {
        case 0: gpio_port = GPIOA; break;
        case 1: gpio_port = GPIOB; break;
        case 2: gpio_port = GPIOC; break;
        default: return;
    }
    
    HAL_GPIO_WritePin(gpio_port, (1 << pin_num), (value != 0) ? GPIO_PIN_SET : GPIO_PIN_RESET);
}

uint32_t hal_gpio_get_value(const hal_gpio_pin_names_t pin)
{
    uint8_t port_num = (pin & 0xF0) >> 4;
    uint8_t pin_num = pin & 0x0F;
    GPIO_TypeDef* gpio_port;
    
    switch(port_num) {
        case 0: gpio_port = GPIOA; break;
        case 1: gpio_port = GPIOB; break;
        case 2: gpio_port = GPIOC; break;
        default: return 0;
    }
    
    return (HAL_GPIO_ReadPin(gpio_port, (1 << pin_num)) != GPIO_PIN_RESET) ? 1 : 0;
}

void hal_gpio_clear_pending_irq(const hal_gpio_pin_names_t pin)
{
    uint8_t pin_num = pin & 0x0F;
    
    if(pin_num < 5) {
        NVIC_ClearPendingIRQ(EXTI0_IRQn + pin_num);
    } else if(pin_num < 10) {
        NVIC_ClearPendingIRQ(EXTI9_5_IRQn);
    } else {
        NVIC_ClearPendingIRQ(EXTI15_10_IRQn);
    }
}

void hal_gpio_enable_clock(const hal_gpio_pin_names_t pin)
{
    uint8_t port_num = (pin & 0xF0) >> 4;
    
    switch(port_num) {
        case 0: __HAL_RCC_GPIOA_CLK_ENABLE(); break;
        case 1: __HAL_RCC_GPIOB_CLK_ENABLE(); break;
        case 2: __HAL_RCC_GPIOC_CLK_ENABLE(); break;
        default: break;
    }
}

/* EXTI Interrupt Handlers */
void EXTI0_IRQHandler(void) { HAL_GPIO_EXTI_IRQHandler(GPIO_PIN_0); }
void EXTI1_IRQHandler(void) { HAL_GPIO_EXTI_IRQHandler(GPIO_PIN_1); }
void EXTI2_IRQHandler(void) { HAL_GPIO_EXTI_IRQHandler(GPIO_PIN_2); }
void EXTI3_IRQHandler(void) { HAL_GPIO_EXTI_IRQHandler(GPIO_PIN_3); }
void EXTI4_IRQHandler(void) { HAL_GPIO_EXTI_IRQHandler(GPIO_PIN_4); }

void EXTI9_5_IRQHandler(void)
{
    HAL_GPIO_EXTI_IRQHandler(GPIO_PIN_5);
    HAL_GPIO_EXTI_IRQHandler(GPIO_PIN_6);
    HAL_GPIO_EXTI_IRQHandler(GPIO_PIN_7);
    HAL_GPIO_EXTI_IRQHandler(GPIO_PIN_8);
    HAL_GPIO_EXTI_IRQHandler(GPIO_PIN_9);
}

void EXTI15_10_IRQHandler(void)
{
    HAL_GPIO_EXTI_IRQHandler(GPIO_PIN_10);
    HAL_GPIO_EXTI_IRQHandler(GPIO_PIN_11);
    HAL_GPIO_EXTI_IRQHandler(GPIO_PIN_12);
    HAL_GPIO_EXTI_IRQHandler(GPIO_PIN_13);
    HAL_GPIO_EXTI_IRQHandler(GPIO_PIN_14);
    HAL_GPIO_EXTI_IRQHandler(GPIO_PIN_15);
}

void HAL_GPIO_EXTI_Callback(uint16_t gpio_pin)
{
    uint8_t callback_index = 0;

    if(gpio_pin > 0) {
        while(gpio_pin != 0x01) {
            gpio_pin = gpio_pin >> 1;
            callback_index++;
        }
    }

    if((gpio_irq[callback_index] != NULL) && (gpio_irq[callback_index]->callback != NULL)) {
        gpio_irq[callback_index]->callback(gpio_irq[callback_index]->context);
    }
}