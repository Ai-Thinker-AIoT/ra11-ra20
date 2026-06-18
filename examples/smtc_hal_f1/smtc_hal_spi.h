/**
 * @file      smtc_hal_spi.h
 *
 * @brief     SPI Hardware Abstraction Layer definition
 */
#ifndef __SMTC_HAL_SPI_H__
#define __SMTC_HAL_SPI_H__

#ifdef __cplusplus
extern "C" {
#endif

#include "smtc_hal_gpio.h"

#define RADIO_SPI_ID 1

void hal_spi_init(const uint32_t id, const hal_gpio_pin_names_t mosi, 
                  const hal_gpio_pin_names_t miso, const hal_gpio_pin_names_t sclk);
void hal_spi_de_init(const uint32_t id);
uint16_t hal_spi_in_out(const uint32_t id, const uint16_t out_data);

#ifdef __cplusplus
}
#endif

#endif