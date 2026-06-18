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

static TIM_HandleTypeDef tim_handle[HAL_LP_TIMER_NB];
static hal_lp_timer_irq_t tim_irq[HAL_LP_TIMER_NB] = {
    { .context = NULL, .callback = NULL },
    { .context = NULL, .callback = NULL },
};

void hal_lp_timer_init(hal_lp_timer_id_t id)
{
    if(id == HAL_LP_TIMER_ID_1) {
        __HAL_RCC_TIM2_CLK_ENABLE();
        tim_handle[id].Instance = TIM2;
    } else {
        __HAL_RCC_TIM3_CLK_ENABLE();
        tim_handle[id].Instance = TIM3;
    }
     // 配置为1ms定时：Prescaler = 72MHz / 10kHz - 1 = 7200 - 1
    tim_handle[id].Init.Prescaler = 7200 - 1;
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
    uint32_t period = milliseconds*10 - 1;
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
    tim_handle[id].Init.Prescaler = 7200 - 1;        // 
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