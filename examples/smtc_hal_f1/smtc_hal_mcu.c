/**
 * @file      smtc_hal_mcu.c
 *
 * @brief     MCU Hardware Abstraction Layer implementation
 *
 * SYSCLK is HSE 8 MHz (no PLL) in SystemInit — SPL SetSysClockToHSE.
 * PLL×9=72 MHz caused IACCVIOL (CFSR=1, PC in SRAM) on this MCU.
 * UART on PA9/PA10 115200 after clock, same pins as llcc68 HALUart1Init.
 */
#include <stdint.h>
#include <stdbool.h>
#include "smtc_hal_mcu.h"
#include "modem_pinout.h"
#include "stm32f1xx_hal.h"
#include "smtc_hal_gpio.h"
#include "smtc_hal_uart.h"
#include "smtc_hal_rtc.h"
#include "smtc_hal_spi.h"
#include "smtc_hal_lp_timer.h"
#include "smtc_hal_watchdog.h"

#define LOW_POWER_MODE 0
#ifndef HW_DEBUG_PROBE
#define HW_DEBUG_PROBE 0
#endif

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
    SystemCoreClockUpdate( );
    HAL_Init( );
    HAL_NVIC_SetPriorityGrouping( NVIC_PRIORITYGROUP_4 );

    RCC->CSR |= RCC_CSR_LSION;
    while( ( RCC->CSR & RCC_CSR_LSIRDY ) == 0u )
    {
    }

    trace_uart_init( );

    hal_watchdog_init( );

    hal_gpio_init_out( RADIO_NSS, 1 );
    hal_gpio_init_in( RADIO_BUSY_PIN, BSP_GPIO_PULL_MODE_NONE, BSP_GPIO_IRQ_MODE_OFF, NULL );
    hal_gpio_init_in( RADIO_DIOX, BSP_GPIO_PULL_MODE_DOWN, BSP_GPIO_IRQ_MODE_OFF, NULL );
    hal_gpio_init_out( RADIO_NRST, 1 );

    hal_lp_timer_init( HAL_LP_TIMER_ID_1 );
    hal_spi_init( RADIO_SPI_ID, RADIO_SPI_MOSI, RADIO_SPI_MISO, RADIO_SPI_SCLK );
    hal_rtc_init( );
}

void hal_mcu_reset(void)
{
    __disable_irq();
    NVIC_SystemReset();
}

void hal_mcu_wait_us(const int32_t microseconds)
{
    uint32_t cycles;

    if( microseconds <= 0 )
    {
        return;
    }
    cycles = ( uint32_t ) microseconds * ( SystemCoreClock / 1000000u );
    cycles = ( cycles + 3u ) / 4u;
    while( cycles > 0 )
    {
        __NOP( );
        cycles--;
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
    HAL_IncTick( );
    HAL_SYSTICK_IRQHandler( );
}

void HardFault_Dump( uint32_t* sp );

__attribute__( ( naked ) ) void HardFault_Handler( void )
{
    __asm volatile( "tst lr, #4\n"
                    "ite eq\n"
                    "mrseq r0, msp\n"
                    "mrsne r0, psp\n"
                    "b HardFault_Dump\n" );
}

void HardFault_Dump( uint32_t* sp )
{
    uint32_t cfsr = SCB->CFSR;
    uint32_t hfsr = SCB->HFSR;
    uint32_t r0   = sp[0];
    uint32_t r1   = sp[1];
    uint32_t pc   = sp[6];
    uint32_t lr   = sp[5];
    uint32_t psr  = sp[7];
    trace_uart_init( );
    trace_uart_tx_string( "\r\nHF CFSR=" );
    trace_uart_put_hex32( cfsr );
    trace_uart_tx_string( " HFSR=" );
    trace_uart_put_hex32( hfsr );
    trace_uart_tx_string( " PC=" );
    trace_uart_put_hex32( pc );
    trace_uart_tx_string( " LR=" );
    trace_uart_put_hex32( lr );
    trace_uart_tx_string( " R0=" );
    trace_uart_put_hex32( r0 );
    trace_uart_tx_string( " R1=" );
    trace_uart_put_hex32( r1 );
    trace_uart_tx_string( " PSR=" );
    trace_uart_put_hex32( psr );
    trace_uart_tx_string( "\r\n" );
    while( 1 )
    {
    }
}
