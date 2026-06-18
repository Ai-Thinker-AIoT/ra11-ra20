/**
 * @file      smtc_hal_lp_timer.h
 *
 * @brief     Low Power Timer Hardware Abstraction Layer definition
 */
#ifndef SMTC_HAL_LP_TIMER_H
#define SMTC_HAL_LP_TIMER_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>
#include <stdbool.h>

typedef enum hal_lp_timer_id_e
{
    HAL_LP_TIMER_ID_1 = 0,
    HAL_LP_TIMER_ID_2 = 1,
} hal_lp_timer_id_t;

typedef struct hal_lp_timer_irq_s
{
    void* context;
    void (*callback)(void* context);
} hal_lp_timer_irq_t;

void hal_lp_timer_init(hal_lp_timer_id_t id);
void hal_lp_timer_start(hal_lp_timer_id_t id, const uint32_t milliseconds, 
                        const hal_lp_timer_irq_t* tmr_irq);
void hal_lp_timer_stop(hal_lp_timer_id_t id);
void hal_lp_timer_irq_enable(hal_lp_timer_id_t id);
void hal_lp_timer_irq_disable(hal_lp_timer_id_t id);

#ifdef __cplusplus
}
#endif

#endif