/**
 * @file      smtc_hal_spi.c
 *
 * @brief     SPI Hardware Abstraction Layer implementation
 */
#include <stdint.h>
#include <stdbool.h>
#include "smtc_hal_spi.h"
#include "stm32f1xx_hal.h"
#include "smtc_hal_gpio.h"
#include "smtc_hal_mcu.h"

typedef struct spi_s
{
    SPI_TypeDef*      interface;
    SPI_HandleTypeDef handle;
    struct
    {
        hal_gpio_pin_names_t mosi;
        hal_gpio_pin_names_t miso;
        hal_gpio_pin_names_t sclk;
    } pins;
} spi_t;

static spi_t spi_periph[] = {
    [0] = {
        .interface = SPI1,
        .handle    = {0},
        .pins = {
            .mosi = NC,
            .miso = NC,
            .sclk = NC,
        },
    },
};

void hal_spi_init(const uint32_t id, const hal_gpio_pin_names_t mosi,
                  const hal_gpio_pin_names_t miso, const hal_gpio_pin_names_t sclk)
{
    assert_param((id > 0) && ((id - 1) < sizeof(spi_periph)));
    uint32_t local_id = id - 1;

    spi_periph[local_id].handle.Instance = spi_periph[local_id].interface;
    spi_periph[local_id].handle.Init.Mode = SPI_MODE_MASTER;
    spi_periph[local_id].handle.Init.Direction = SPI_DIRECTION_2LINES;
    spi_periph[local_id].handle.Init.DataSize = SPI_DATASIZE_8BIT;
    spi_periph[local_id].handle.Init.CLKPolarity = SPI_POLARITY_LOW;
    spi_periph[local_id].handle.Init.CLKPhase = SPI_PHASE_1EDGE;
    spi_periph[local_id].handle.Init.NSS = SPI_NSS_SOFT;
    spi_periph[local_id].handle.Init.BaudRatePrescaler = SPI_BAUDRATEPRESCALER_8;
    spi_periph[local_id].handle.Init.FirstBit = SPI_FIRSTBIT_MSB;
    spi_periph[local_id].handle.Init.CRCCalculation = SPI_CRCCALCULATION_DISABLE;
    spi_periph[local_id].handle.Init.CRCPolynomial = 7;

    spi_periph[local_id].pins.mosi = mosi;
    spi_periph[local_id].pins.miso = miso;
    spi_periph[local_id].pins.sclk = sclk;

    if(HAL_SPI_Init(&spi_periph[local_id].handle) != HAL_OK) {
        mcu_panic();
    }
    __HAL_SPI_ENABLE(&spi_periph[local_id].handle);
}

void hal_spi_de_init(const uint32_t id)
{
    assert_param((id > 0) && ((id - 1) < sizeof(spi_periph)));
    uint32_t local_id = id - 1;
    HAL_SPI_DeInit(&spi_periph[local_id].handle);
}

uint16_t hal_spi_in_out(const uint32_t id, const uint16_t out_data)
{
    assert_param((id > 0) && ((id - 1) < sizeof(spi_periph)));
    uint32_t local_id = id - 1;
    
    uint8_t rx_data;
    uint8_t tx_data = (uint8_t)(out_data & 0xFF);
    
    HAL_SPI_TransmitReceive(&spi_periph[local_id].handle, &tx_data, &rx_data, 1, HAL_MAX_DELAY);
    
    return rx_data;
}

void HAL_SPI_MspInit(SPI_HandleTypeDef* spiHandle)
{
    if(spiHandle->Instance == spi_periph[0].interface) {
        GPIO_InitTypeDef gpio = {
            .Mode = GPIO_MODE_AF_PP,
            .Pull = GPIO_NOPULL,
            .Speed = GPIO_SPEED_FREQ_HIGH,
        };
        
        // MISO
        hal_gpio_enable_clock(spi_periph[0].pins.miso);
        uint8_t port_num = (spi_periph[0].pins.miso & 0xF0) >> 4;
        uint8_t pin_num = spi_periph[0].pins.miso & 0x0F;
        GPIO_TypeDef* gpio_port;
        switch(port_num) {
            case 0: gpio_port = GPIOA; break;
            case 1: gpio_port = GPIOB; break;
            default: return;
        }
        gpio.Pin = (1 << pin_num);
        HAL_GPIO_Init(gpio_port, &gpio);

        // MOSI
        hal_gpio_enable_clock(spi_periph[0].pins.mosi);
        port_num = (spi_periph[0].pins.mosi & 0xF0) >> 4;
        pin_num = spi_periph[0].pins.mosi & 0x0F;
        switch(port_num) {
            case 0: gpio_port = GPIOA; break;
            case 1: gpio_port = GPIOB; break;
            default: return;
        }
        gpio.Pin = (1 << pin_num);
        HAL_GPIO_Init(gpio_port, &gpio);

        // SCLK
        hal_gpio_enable_clock(spi_periph[0].pins.sclk);
        port_num = (spi_periph[0].pins.sclk & 0xF0) >> 4;
        pin_num = spi_periph[0].pins.sclk & 0x0F;
        switch(port_num) {
            case 0: gpio_port = GPIOA; break;
            case 1: gpio_port = GPIOB; break;
            default: return;
        }
        gpio.Pin = (1 << pin_num);
        HAL_GPIO_Init(gpio_port, &gpio);

        __HAL_RCC_SPI1_CLK_ENABLE();
    }
}

void HAL_SPI_MspDeInit(SPI_HandleTypeDef* spiHandle)
{
    if(spiHandle->Instance == spi_periph[0].interface) {
        __HAL_RCC_SPI1_CLK_DISABLE();

        GPIO_InitTypeDef gpio = {
            .Mode = GPIO_MODE_INPUT,
            .Pull = GPIO_PULLDOWN,
        };

        uint8_t port_num = (spi_periph[0].pins.miso & 0xF0) >> 4;
        uint8_t pin_num = spi_periph[0].pins.miso & 0x0F;
        GPIO_TypeDef* gpio_port;
        switch(port_num) {
            case 0: gpio_port = GPIOA; break;
            case 1: gpio_port = GPIOB; break;
            default: return;
        }
        gpio.Pin = (1 << pin_num);
        HAL_GPIO_Init(gpio_port, &gpio);

        port_num = (spi_periph[0].pins.mosi & 0xF0) >> 4;
        pin_num = spi_periph[0].pins.mosi & 0x0F;
        switch(port_num) {
            case 0: gpio_port = GPIOA; break;
            case 1: gpio_port = GPIOB; break;
            default: return;
        }
        gpio.Pin = (1 << pin_num);
        HAL_GPIO_Init(gpio_port, &gpio);

        port_num = (spi_periph[0].pins.sclk & 0xF0) >> 4;
        pin_num = spi_periph[0].pins.sclk & 0x0F;
        switch(port_num) {
            case 0: gpio_port = GPIOA; break;
            case 1: gpio_port = GPIOB; break;
            default: return;
        }
        gpio.Pin = (1 << pin_num);
        HAL_GPIO_Init(gpio_port, &gpio);
    }
}