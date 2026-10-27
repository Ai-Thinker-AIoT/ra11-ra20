/**
 * @file      smtc_hal_uart.c
 * @brief     USART1 PA9 TX / PA10 RX, 115200 8N1 — same as llcc68 HALUart1Init
 *
 * Clock must already be final (SystemInit SetSysClockTo72). Baud uses PCLK2
 * from RCC registers, matching SPL USART_Init / RCC_GetClocksFreq.
 */
#include <string.h>
#include "smtc_hal_uart.h"
#include "stm32f1xx.h"
#include "stm32f1xx_hal_uart.h"
#include "ai_ringbuff.h"

#define TRACE_UART_RING_SIZE 256
static char trace_uart_ring_buf[TRACE_UART_RING_SIZE];
__attribute__( ( weak ) ) ring_buff_t sg_uart_ring_buff;

#ifndef HSE_VALUE
#define HSE_VALUE 8000000U
#endif
#ifndef HSI_VALUE
#define HSI_VALUE 8000000U
#endif

/* SPL RCC_GetClocksFreq PCLK2 (USART1 clock). */
static uint32_t uart_pclk2_hz( void )
{
    uint32_t tmp;
    uint32_t pllmull;
    uint32_t sysclk;
    uint32_t hclk;
    static const uint8_t ahb_shift[16] = { 0, 0, 0, 0, 0, 0, 0, 0, 1, 2, 3, 4, 6, 7, 8, 9 };
    static const uint8_t apb_shift[8]  = { 0, 0, 0, 0, 1, 2, 3, 4 };

    tmp = RCC->CFGR & RCC_CFGR_SWS;
    if( tmp == RCC_CFGR_SWS_HSE )
    {
        sysclk = HSE_VALUE;
    }
    else if( tmp == RCC_CFGR_SWS_PLL )
    {
        pllmull = ( ( RCC->CFGR & RCC_CFGR_PLLMULL ) >> 18 ) + 2u;
        if( ( RCC->CFGR & RCC_CFGR_PLLSRC ) == 0u )
        {
            sysclk = ( HSI_VALUE >> 1 ) * pllmull;
        }
        else if( ( RCC->CFGR & RCC_CFGR_PLLXTPRE ) != 0u )
        {
            sysclk = ( HSE_VALUE >> 1 ) * pllmull;
        }
        else
        {
            sysclk = HSE_VALUE * pllmull;
        }
    }
    else
    {
        sysclk = HSI_VALUE;
    }

    hclk = sysclk >> ahb_shift[( RCC->CFGR & RCC_CFGR_HPRE ) >> 4];
    return hclk >> apb_shift[( RCC->CFGR & RCC_CFGR_PPRE2 ) >> 11];
}

static void uart1_poll_putc( char c )
{
    while( ( USART1->SR & USART_SR_TXE ) == 0u )
    {
    }
    USART1->DR = ( uint16_t )( ( uint8_t ) c );
}

static void uart1_hw_init( void )
{
    volatile uint32_t dummy;
    uint32_t          pclk;
    uint32_t          brr;

    RCC->APB2ENR |= RCC_APB2ENR_IOPAEN | RCC_APB2ENR_USART1EN;
    dummy = RCC->APB2ENR;
    ( void ) dummy;

    /* USART_DeInit equivalent */
    USART1->CR1 = 0;
    USART1->CR2 = 0;
    USART1->CR3 = 0;

    /* PA9 AF_PP 50 MHz (USART1_TX), PA10 IPU (USART1_RX) — HALUart1Init */
    GPIOA->CRH &= ~( 0xFFu << 4 );
    GPIOA->CRH |= ( 0x8Bu << 4 );
    GPIOA->ODR |= ( 1u << 10 );

    pclk = uart_pclk2_hz( );
    brr  = UART_BRR_SAMPLING16( pclk, 115200u );
    if( brr < 16u )
    {
        brr = 16u;
    }
    USART1->BRR = brr;
    USART1->CR1 = USART_CR1_TE | USART_CR1_RE | USART_CR1_UE;
}

void trace_uart_disable( void )
{
    while( ( USART1->SR & USART_SR_TC ) == 0u )
    {
    }
    USART1->CR1 = 0;
}

void trace_uart_put_hex32( uint32_t value )
{
    static const char hex[] = "0123456789ABCDEF";
    int               i;
    uart1_poll_putc( '0' );
    uart1_poll_putc( 'x' );
    for( i = 7; i >= 0; i-- )
    {
        uart1_poll_putc( hex[( value >> ( i * 4 ) ) & 0xFu] );
    }
}

void early_uart_boot_banner( void )
{
    uart1_hw_init( );
    trace_uart_tx_string( "\r\nBOOT USART1 PA9/PA10 115200\r\n" );
}

void trace_uart_put_dec( uint32_t value )
{
    char     buf[10];
    uint32_t n = 0;
    if( value == 0u )
    {
        uart1_poll_putc( '0' );
        return;
    }
    while( value > 0u )
    {
        buf[n++] = ( char )( '0' + ( value % 10u ) );
        value /= 10u;
    }
    while( n > 0u )
    {
        uart1_poll_putc( buf[--n] );
    }
}

void trace_uart_set_pclk( uint32_t pclk_hz )
{
    ( void ) pclk_hz;
    uart1_hw_init( );
}

void trace_uart_init( void )
{
    uart1_hw_init( );
    if( sg_uart_ring_buff.buffer == NULL )
    {
        ring_buff_init( &sg_uart_ring_buff, trace_uart_ring_buf, TRACE_UART_RING_SIZE );
    }
}

void trace_uart_deinit( void )
{
    USART1->CR1 = 0;
}

void trace_uart_tx( uint8_t* buff, uint16_t len )
{
    uint16_t i;
    if( buff == NULL )
    {
        return;
    }
    for( i = 0; i < len; i++ )
    {
        uart1_poll_putc( ( char ) buff[i] );
    }
}

void trace_uart_tx_string( const char* str )
{
    if( str == NULL )
    {
        return;
    }
    while( *str != '\0' )
    {
        uart1_poll_putc( *str++ );
    }
}

void USART1_IRQHandler( void )
{
    ( void ) USART1->SR;
    ( void ) USART1->DR;
}

bool trace_uart_is_command_available( void )
{
    return false;
}

void trace_uart_process_commands( void ) {}

void hw_modem_uart_init( void ) {}
void hw_modem_uart_deinit( void ) {}
void hw_modem_uart_dma_start_rx( uint8_t* buff, uint16_t size )
{
    ( void ) buff;
    ( void ) size;
}
void hw_modem_uart_dma_stop_rx( void ) {}
void hw_modem_uart_tx( uint8_t* buff, uint8_t len )
{
    trace_uart_tx( buff, len );
}
