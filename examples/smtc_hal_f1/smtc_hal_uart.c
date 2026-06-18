/**
 * @file      smtc_hal_uart.c
 * @brief     UART Hardware Abstraction Layer
 */
#include <string.h>
#include "smtc_hal_uart.h"
#include "stm32f1xx_hal.h"
#include "modem_pinout.h"
#include "smtc_hal_mcu.h"
#include "ai_ringbuff.h"
/*
 * -----------------------------------------------------------------------------
 * --- 私有变量 ----------------------------------------------------------------
 */

static UART_HandleTypeDef huart1;
static uint8_t g_rx_buffer[256];
static uint8_t g_rx_index = 0;

#define TRACE_UART_RING_SIZE 256
static char trace_uart_ring_buf[TRACE_UART_RING_SIZE];

/* axk_cmd_test overrides this with a larger buffer in cmd_parser.c */
__attribute__( ( weak ) ) ring_buff_t sg_uart_ring_buff;

static void trace_uart_ring_buff_init( void )
{
    if( sg_uart_ring_buff.buffer == NULL )
    {
        ring_buff_init( &sg_uart_ring_buff, trace_uart_ring_buf, TRACE_UART_RING_SIZE );
    }
}

/*
 * -----------------------------------------------------------------------------
 * --- 公共API实现 -------------------------------------------------------------
 */

void trace_uart_init(void)
{
    huart1.Instance                    = USART1;
    huart1.Init.BaudRate               = 115200;
    huart1.Init.WordLength             = UART_WORDLENGTH_8B;
    huart1.Init.StopBits               = UART_STOPBITS_1;
    huart1.Init.Parity                 = UART_PARITY_NONE;
    huart1.Init.Mode                   = UART_MODE_TX | UART_MODE_RX;
    huart1.Init.HwFlowCtl              = UART_HWCONTROL_NONE;
    huart1.Init.OverSampling           = UART_OVERSAMPLING_16;
    
    if(HAL_UART_Init(&huart1) != HAL_OK)
    {
        mcu_panic();
    }

    trace_uart_ring_buff_init( );
    
    // 清空接收缓冲区
    memset(g_rx_buffer, 0, sizeof(g_rx_buffer));
    g_rx_index = 0;

    // 启动中断接收
    if(HAL_UART_Receive_IT(&huart1, &g_rx_buffer[g_rx_index], 1) != HAL_OK)
    {
        mcu_panic();
    }
}

void trace_uart_deinit(void)
{
    HAL_UART_AbortReceive_IT(&huart1);
    HAL_UART_DeInit(&huart1);
}

void trace_uart_tx(uint8_t* buff, uint16_t len)
{
    HAL_UART_Transmit(&huart1, buff, len, 0xffff);
}

void trace_uart_tx_string(const char* str)
{
    trace_uart_tx((uint8_t*)str, strlen(str));
}

/*
 * -----------------------------------------------------------------------------
 * --- 中断回调 ----------------------------------------------------------------
 */

void USART1_IRQHandler(void)
{
  HAL_UART_IRQHandler(&huart1);
}

void HAL_UART_RxCpltCallback(UART_HandleTypeDef* huart)
{
    if(huart->Instance == USART1)
    {
        // 获取接收到的字符
        char rx_char = g_rx_buffer[g_rx_index];
        
        ring_buff_push_data(&sg_uart_ring_buff, &rx_char, 1);
        
        // 继续接收下一个字符（使用同一个缓冲区位置）
        HAL_UART_Receive_IT(huart, &g_rx_buffer[g_rx_index], 1);
    }
}

void HAL_UART_ErrorCallback(UART_HandleTypeDef* huart)
{
    if(huart->Instance == USART1)
    {
        __HAL_UART_CLEAR_OREFLAG(huart);
        __HAL_UART_CLEAR_NEFLAG(huart);
        __HAL_UART_CLEAR_PEFLAG(huart);
        
        // 重新启动接收
        HAL_UART_Receive_IT(huart, &g_rx_buffer[g_rx_index], 1);
    }
}

void HAL_UART_MspInit(UART_HandleTypeDef* huart)
{
    GPIO_InitTypeDef GPIO_InitStruct;
    
    if(huart->Instance == USART1)
    {
        __HAL_RCC_USART1_CLK_ENABLE();
        __HAL_RCC_GPIOA_CLK_ENABLE();
        
        HAL_NVIC_SetPriority(USART1_IRQn, 0, 0);
        HAL_NVIC_EnableIRQ(USART1_IRQn);
        
        // 配置TX和RX引脚
        uint16_t tx_pin = DEBUG_UART_TX & 0x0F;
        uint16_t rx_pin = DEBUG_UART_RX & 0x0F;
        
        GPIO_InitStruct.Pin       = (1 << tx_pin);
        GPIO_InitStruct.Mode      = GPIO_MODE_AF_PP;
        GPIO_InitStruct.Pull      = GPIO_NOPULL;
        GPIO_InitStruct.Speed     = GPIO_SPEED_FREQ_HIGH;
        HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);
        
        GPIO_InitStruct.Pin       = (1 << rx_pin);
        GPIO_InitStruct.Mode      = GPIO_MODE_INPUT;
        GPIO_InitStruct.Pull      = GPIO_PULLUP;
        HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);
    }
    else
    {
        mcu_panic();
    }
}

void HAL_UART_MspDeInit(UART_HandleTypeDef* huart)
{
    if(huart->Instance == USART1)
    {
        __HAL_RCC_USART1_CLK_DISABLE();
        HAL_NVIC_DisableIRQ(USART1_IRQn);
        HAL_GPIO_DeInit(GPIOA, DEBUG_UART_TX);
        HAL_GPIO_DeInit(GPIOA, DEBUG_UART_RX);
    }
}
