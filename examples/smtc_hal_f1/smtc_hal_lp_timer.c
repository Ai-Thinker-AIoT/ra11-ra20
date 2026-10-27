/**
 * @file      smtc_hal_lp_timer.c
 *
 * @brief     Low Power Timer Hardware Abstraction Layer implementation
 */
#include <stdint.h>
#include <stdbool.h>
#include "smtc_hal_lp_timer.h"
#include "stm32f1xx_hal.h"
#include "smtc_hal_mcu.h"

#define HAL_LP_TIMER_NB 2

/* Software timer resolution: 10 kHz => 1 ms == 10 timer counts. */
#define HAL_LP_TIMER_TICK_HZ 10000u

static TIM_HandleTypeDef tim_handle[HAL_LP_TIMER_NB];
static hal_lp_timer_irq_t tim_irq[HAL_LP_TIMER_NB] = {
    { .context = NULL, .callback = NULL },
    { .context = NULL, .callback = NULL },
};

/*
 * The TIM2/TIM3 kernel clock is PCLK1 when the APB1 prescaler is 1, and
 * 2 * PCLK1 otherwise (STM32F1 reference manual, "Timer clock").
 *
 * Do not hardcode a 72 MHz prescaler here: this board runs from HSE (8 MHz)
 * and the previous 7200-1 value made every software timer 9x too slow.  The
 * radio planner uses these timers to honour start_time_ms; a slow timer fires
 * after the scheduled slot, the planner declares the task ABORTED, and the
 * ping-pong state machine never reaches RX.
 */
static uint32_t hal_lp_timer_prescaler(void)
{
    uint32_t pclk1_hz    = HAL_RCC_GetPCLK1Freq();
    uint32_t timer_clk_hz;

    if((RCC->CFGR & RCC_CFGR_PPRE1) == RCC_CFGR_PPRE1_DIV1) {
        timer_clk_hz = pclk1_hz;
    } else {
        timer_clk_hz = pclk1_hz * 2u;
    }

    if(timer_clk_hz < HAL_LP_TIMER_TICK_HZ) {
        timer_clk_hz = HAL_LP_TIMER_TICK_HZ;
    }

    return (timer_clk_hz / HAL_LP_TIMER_TICK_HZ) - 1u;
}

void hal_lp_timer_init(hal_lp_timer_id_t id)
{
    if(id == HAL_LP_TIMER_ID_1) {
        __HAL_RCC_TIM2_CLK_ENABLE();
        tim_handle[id].Instance = TIM2;
    } else {
        __HAL_RCC_TIM3_CLK_ENABLE();
        tim_handle[id].Instance = TIM3;
    }
    tim_handle[id].Init.Prescaler = hal_lp_timer_prescaler();
    tim_handle[id].Init.CounterMode = TIM_COUNTERMODE_UP;
    tim_handle[id].Init.Period = 0xFFFF;
    tim_handle[id].Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
    tim_handle[id].Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_DISABLE;
    
    if(HAL_TIM_Base_Init(&tim_handle[id]) != HAL_OK) {
        mcu_panic();
    }
    
    tim_irq[id] = (hal_lp_timer_irq_t){ .context = NULL, .callback = NULL };
}

void hal_lp_timer_start(hal_lp_timer_id_t id, const uint32_t milliseconds, 
                        const hal_lp_timer_irq_t* tmr_irq)
{
    uint32_t period = milliseconds * (HAL_LP_TIMER_TICK_HZ / 1000u);
    if(period == 0u) {
        period = 1u;
    }
    period -= 1u;
    if(period > 0xFFFF) {
        period = 0xFFFF;
    }
    if(id == HAL_LP_TIMER_ID_1) {
        __HAL_RCC_TIM2_CLK_ENABLE();
        tim_handle[id].Instance = TIM2;
    } else {
        __HAL_RCC_TIM3_CLK_ENABLE();
        tim_handle[id].Instance = TIM3;
    }
    tim_handle[id].Init.Prescaler = hal_lp_timer_prescaler();
    tim_handle[id].Init.CounterMode = TIM_COUNTERMODE_UP;
    tim_handle[id].Init.Period = period;
    tim_handle[id].Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
    tim_handle[id].Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_DISABLE;
    
    if(HAL_TIM_Base_Init(&tim_handle[id]) != HAL_OK) {
        mcu_panic();
    }
    tim_irq[id] = *tmr_irq;
    
    HAL_TIM_Base_Start_IT(&tim_handle[id]);
}

void hal_lp_timer_stop(hal_lp_timer_id_t id)
{
    HAL_TIM_Base_Stop_IT(&tim_handle[id]);
}

void hal_lp_timer_irq_enable(hal_lp_timer_id_t id)
{
    HAL_NVIC_EnableIRQ((id == HAL_LP_TIMER_ID_1) ? TIM2_IRQn : TIM3_IRQn);
}

void hal_lp_timer_irq_disable(hal_lp_timer_id_t id)
{
    HAL_NVIC_DisableIRQ((id == HAL_LP_TIMER_ID_1) ? TIM2_IRQn : TIM3_IRQn);
}

void TIM2_IRQHandler(void)
{
    HAL_TIM_IRQHandler(&tim_handle[HAL_LP_TIMER_ID_1]);
}

void TIM3_IRQHandler(void)
{
    HAL_TIM_IRQHandler(&tim_handle[HAL_LP_TIMER_ID_2]);
}

void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef* htim)
{
    if(htim->Instance == TIM2) {
        HAL_TIM_Base_Stop_IT(&tim_handle[HAL_LP_TIMER_ID_1]);
        if(tim_irq[HAL_LP_TIMER_ID_1].callback != NULL) {
            tim_irq[HAL_LP_TIMER_ID_1].callback(tim_irq[HAL_LP_TIMER_ID_1].context);
        }
    } else if(htim->Instance == TIM3) {
        HAL_TIM_Base_Stop_IT(&tim_handle[HAL_LP_TIMER_ID_2]);
        if(tim_irq[HAL_LP_TIMER_ID_2].callback != NULL) {
            tim_irq[HAL_LP_TIMER_ID_2].callback(tim_irq[HAL_LP_TIMER_ID_2].context);
        }
    }
}

void HAL_TIM_Base_MspInit(TIM_HandleTypeDef* tim_baseHandle)
{
    if(tim_baseHandle->Instance == TIM2) {
        HAL_NVIC_SetPriority(TIM2_IRQn, 3, 0);
        HAL_NVIC_EnableIRQ(TIM2_IRQn);
    } else if(tim_baseHandle->Instance == TIM3) {
        HAL_NVIC_SetPriority(TIM3_IRQn, 3, 0);
        HAL_NVIC_EnableIRQ(TIM3_IRQn);
    }
}