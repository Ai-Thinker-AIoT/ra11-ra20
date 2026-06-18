/**
 * @file      smtc_hal_rng.c
 *
 * @brief     Random Number Generator Hardware Abstraction Layer implementation
 */
#include <stdint.h>
#include <stdbool.h>
#include "smtc_hal_rng.h"
#include "stm32f1xx_hal.h"
#include "smtc_hal_mcu.h"

// STM32F103没有硬件RNG，使用软件伪随机
static uint32_t rng_seed = 0;

uint32_t hal_rng_get_random(void)
{
    // 使用ADC噪声或未初始化RAM作为种子
    if(rng_seed == 0) {
        rng_seed = HAL_GetTick();
    }
    
    // 线性同余生成器
    rng_seed = rng_seed * 1103515245 + 12345;
    return rng_seed;
}

uint32_t hal_rng_get_random_in_range(const uint32_t val_1, const uint32_t val_2)
{
    if(val_1 <= val_2) {
        return (uint32_t)((hal_rng_get_random() % (val_2 - val_1 + 1)) + val_1);
    } else {
        return (uint32_t)((hal_rng_get_random() % (val_1 - val_2 + 1)) + val_2);
    }
}

int32_t hal_rng_get_signed_random_in_range(const int32_t val_1, const int32_t val_2)
{
    uint32_t tmp_range;
    
    if(val_1 <= val_2) {
        tmp_range = (val_2 - val_1);
        return (int32_t)((val_1 + hal_rng_get_random_in_range(0, tmp_range)));
    } else {
        tmp_range = (val_1 - val_2);
        return (int32_t)((val_2 + hal_rng_get_random_in_range(0, tmp_range)));
    }
}