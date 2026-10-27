/**
 * @file      app_ping_pong.c
 *
 * @brief     Simple ping-ping example for LR1110 or LR1120 chip
 *
 * The Clear BSD License
 * Copyright Semtech Corporation 2024. All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted (subject to the limitations in the disclaimer
 * below) provided that the following conditions are met:
 *     * Redistributions of source code must retain the above copyright
 *       notice, this list of conditions and the following disclaimer.
 *     * Redistributions in binary form must reproduce the above copyright
 *       notice, this list of conditions and the following disclaimer in the
 *       documentation and/or other materials provided with the distribution.
 *     * Neither the name of the Semtech corporation nor the
 *       names of its contributors may be used to endorse or promote products
 *       derived from this software without specific prior written permission.
 *
 * NO EXPRESS OR IMPLIED LICENSES TO ANY PARTY'S PATENT RIGHTS ARE GRANTED BY
 * THIS LICENSE. THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND
 * CONTRIBUTORS "AS IS" AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT
 * NOT LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A
 * PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL SEMTECH CORPORATION BE
 * LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR
 * CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF
 * SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS
 * INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN
 * CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE)
 * ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE
 * POSSIBILITY OF SUCH DAMAGE.
 */

/*
 * -----------------------------------------------------------------------------
 * --- DEPENDENCIES ------------------------------------------------------------
 */

#include <string.h>

#include "app_ping_pong.h"
#include "main_ping_pong.h"

#include "smtc_rac_api.h"
#include "smtc_sw_platform_helper.h"
#include "smtc_modem_hal.h"

// Use unified logging system
#define RAC_LOG_APP_PREFIX "PING-PONG"
#include "smtc_rac_log.h"

/*
 * -----------------------------------------------------------------------------
 * --- PRIVATE MACROS-----------------------------------------------------------
 */

// Backward compatibility alias for existing code
#define PING_PONG_PRINT( ... ) SMTC_HAL_TRACE_INFO( __VA_ARGS__ )

/**
 * @brief 载荷定义
 *
 * master 每包发送 PAYLOAD_SIZE 个字节的 MASTER_TX_PATTERN（0x55），
 * slave 收到后回复 PAYLOAD_SIZE 个字节的 SLAVE_TX_PATTERN（0x88）。
 */

#define PAYLOAD_SIZE ( 252 )
#define MASTER_TX_PATTERN ( 0x55 )
#define SLAVE_TX_PATTERN ( 0x88 )

/*
 * -----------------------------------------------------------------------------
 * --- PRIVATE CONSTANTS -------------------------------------------------------
 */

// 可配置的处理时间，可通过编译参数覆盖
// 用法：-DSLAVE_PROCESSING_TIME_MS=100
#ifndef SLAVE_PROCESSING_TIME_MS
#define SLAVE_PROCESSING_TIME_MS 100  // 默认 100ms：252 字节载荷的空中时间长，留足余量
#endif

/* 0（默认）：启动为 master，上电后立即发送。1：启动为 slave，仅接收。 */
#ifndef PING_PONG_START_AS_SLAVE
#define PING_PONG_START_AS_SLAVE 0
#endif

static const smtc_rac_scheduling_t    ASAP                      = SMTC_RAC_ASAP_TRANSACTION;       // (alias)
static const smtc_rac_scheduling_t    SCHEDULED                 = SMTC_RAC_SCHEDULED_TRANSACTION;  // (alias)
static const smtc_rac_lora_syncword_t SYNC_WORD                 = LORA_PRIVATE_NETWORK_SYNCWORD;   // (alias)
static const uint32_t                 NO_DELAY                  = 0;                               // ms
static const uint32_t                 DELAY                     = 250;                             // ms
static const uint32_t                 RX_PROCESSING_TIME        = 10;                              // ms (configurable)
static const uint32_t                 TX_SLAVE_TIME             = SLAVE_PROCESSING_TIME_MS;         // ms (configurable)
// 252 字节载荷在 SF9/125kHz 下空中时间约 1.3s，超过 LR2012 上 16 位 RTC
// 超时能可靠表达的范围，因此接收使用连续模式，由 RX_SYMBOL_TIMEOUT
//（255 个符号，约 1s）在没有前导码时产生 RX_TIMEOUT 事件。
static const uint32_t                 MASTER_RX_TIMEOUT         = RAL_RX_TIMEOUT_CONTINUOUS_MODE;
static const uint32_t                 SLAVE_RX_TIMEOUT          = RAL_RX_TIMEOUT_CONTINUOUS_MODE;
// Finite LoRa preamble-search timeout.  Leaving symb_nb_timeout at zero makes
// the modem rely solely on the RTC RX timeout; on some LR2012 boards that IRQ
// is not seen, so the RAC task stays RUNNING until the 128 s radio-planner
// failsafe resets the MCU.  255 symbols (~1 s at SF9/125 kHz) guarantees a
// timeout IRQ while still being long enough to detect a normal preamble.
static const uint8_t                  RX_SYMBOL_TIMEOUT         = 255;                             // symbols
static const uint8_t                  MAX_EXCHANGE_COUNT        = 25;                              // (no unit)
static const uint8_t                  MAX_RETRY_COUNT           = 5;                               // (no unit)

/*
 * -----------------------------------------------------------------------------
 * --- PRIVATE TYPES -----------------------------------------------------------
 */

typedef struct ping_pong_s
{
    bool                is_master;              // true iff device starts exchange and adds delay between transactions
    bool                tx_requested;           // true iff the next transaction must be tx
    uint8_t             consecutive_fails;      // number of failed exchanges
    uint8_t             counter;                // incremented after each successful exchange
    uint32_t            tx_packet_count;        // number of TXDONE events
    uint32_t            rx_packet_count;        // number of RXDONE events
    uint8_t             payload[PAYLOAD_SIZE];  // bytes buffer
    uint8_t             radio_access_id;        // store result of `smtc_rac_open_radio`
    smtc_rac_context_t* transaction;            // associated transaction
} ping_pong_t;

/*
 * -----------------------------------------------------------------------------
 * --- PRIVATE VARIABLES -------------------------------------------------------
 */

static ping_pong_t ping_pong = {
    .is_master         = false,
    .tx_requested      = false,
    .consecutive_fails = 0,
    .counter           = 0,
    .tx_packet_count   = 0,
    .rx_packet_count   = 0,
    .payload           = { 0 },
    .radio_access_id   = 0,  // set in `ping_pong_init`

};

/*
 * -----------------------------------------------------------------------------
 * --- PRIVATE FUNCTIONS DECLARATION -------------------------------------------
 */

/** @brief 用指定字节填充整包载荷 */
static void ping_pong_fill_payload( uint8_t value );

/** @brief 校验接收到的载荷长度与内容是否符合预期 */
static bool ping_pong_payload_is_valid( uint8_t expected_value, uint16_t size );

/** @brief reset `ping_pong` structure */
static void restart_ping_pong( void );

/** @brief set `ping_pong.transaction` and start the transmission */
static void ping_pong_tx( smtc_rac_scheduling_t scheduling, uint32_t delay );

/** @brief set `ping_pong.transaction` and start the reception */
static void ping_pong_rx( smtc_rac_scheduling_t scheduling, uint32_t delay );

/** @brief switch on `SMTC_PF_LED_TX` and `SMTC_PF_LED_RX` according to `ping_pong.transaction` */
static void pre_ping_pong_callback( void );

/** @brief call `ping_pong_tx` or `ping_pong_rx` according to the current state of `ping_pong` */
static void post_ping_pong_callback( rp_status_t status );

/** @brief retry the last transaction */
static void retry_last_transaction( void );

/** @brief start exchange as master (send first packet) */
#if !PING_PONG_START_AS_SLAVE
static void ping_pong_start_as_master( void );
#endif

/*
 * -----------------------------------------------------------------------------
 * --- PUBLIC FUNCTIONS DEFINITION ---------------------------------------------
 */

void ping_pong_init( void )
{
    // 上电先打印编译时间，再打印当前工作模式
    PING_PONG_PRINT( "compile time: %s %s\n", __DATE__, __TIME__ );
    ping_pong.is_master = ( PING_PONG_START_AS_SLAVE == 0 );
    PING_PONG_PRINT( "work mode: %s\n", ping_pong.is_master ? "master" : "slave" );

    // initialize static struct

    ping_pong.radio_access_id = SMTC_SW_PLATFORM( smtc_rac_open_radio( RAC_HIGH_PRIORITY ) );

    ping_pong.transaction = smtc_rac_get_context( ping_pong.radio_access_id );

    ping_pong.transaction->smtc_rac_data_buffer_setup.tx_payload_buffer         = &ping_pong.payload[0];
    ping_pong.transaction->smtc_rac_data_buffer_setup.rx_payload_buffer         = &ping_pong.payload[0];
    ping_pong.transaction->smtc_rac_data_buffer_setup.size_of_tx_payload_buffer = sizeof( ping_pong.payload );
    ping_pong.transaction->smtc_rac_data_buffer_setup.size_of_rx_payload_buffer = sizeof( ping_pong.payload );

    ping_pong.transaction->modulation_type                        = SMTC_RAC_MODULATION_LORA;
    ping_pong.transaction->radio_params.lora.is_ranging_exchange  = false;
    ping_pong.transaction->radio_params.lora.frequency_in_hz      = RF_FREQ_IN_HZ;
    ping_pong.transaction->radio_params.lora.tx_power_in_dbm      = TX_OUTPUT_POWER_DBM;
    ping_pong.transaction->radio_params.lora.sf                   = LORA_SPREADING_FACTOR;
    ping_pong.transaction->radio_params.lora.bw                   = LORA_BANDWIDTH;
    ping_pong.transaction->radio_params.lora.cr                   = LORA_CODING_RATE;
    ping_pong.transaction->radio_params.lora.preamble_len_in_symb = LORA_PREAMBLE_LENGTH;
    ping_pong.transaction->radio_params.lora.header_type          = LORA_PKT_LEN_MODE;
    ping_pong.transaction->radio_params.lora.invert_iq_is_on      = LORA_IQ;
    ping_pong.transaction->radio_params.lora.crc_is_on            = LORA_CRC;
    ping_pong.transaction->radio_params.lora.sync_word            = SYNC_WORD;
    ping_pong.transaction->radio_params.lora.tx_size              = PAYLOAD_SIZE;
    ping_pong.transaction->radio_params.lora.max_rx_size          = sizeof( ping_pong.payload );

    ping_pong.transaction->scheduler_config.start_time_ms                   = 0;     // set at each transaction
    ping_pong.transaction->scheduler_config.scheduling                      = ASAP;  // set at each transaction
    ping_pong.transaction->scheduler_config.callback_post_radio_transaction = post_ping_pong_callback;
    ping_pong.transaction->scheduler_config.callback_pre_radio_transaction  = pre_ping_pong_callback;

#if PING_PONG_START_AS_SLAVE
    restart_ping_pong( );
#else
    ping_pong_start_as_master( );
#endif
}

/*
 * -----------------------------------------------------------------------------
 * --- PRIVATE FUNCTIONS DEFINITION --------------------------------------------
 */

/**
 * @brief 用指定字节填充整包载荷
 *
 * @param[in]  value  要填充的字节值
 */
static void ping_pong_fill_payload( uint8_t value )
{
    ( void ) memset( ping_pong.payload, value, PAYLOAD_SIZE );
}

/**
 * @brief 校验接收到的载荷长度与内容是否符合预期
 *
 * @param[in]  expected_value  期望的载荷字节值
 * @param[in]  size            实际接收到的字节数
 * @return     bool            true 表示长度和内容都正确，false 表示不匹配
 */
static bool ping_pong_payload_is_valid( uint8_t expected_value, uint16_t size )
{
    uint16_t index;

    if( size != PAYLOAD_SIZE )
    {
        return false;
    }

    for( index = 0; index < PAYLOAD_SIZE; index++ )
    {
        if( ping_pong.payload[index] != expected_value )
        {
            return false;
        }
    }

    return true;
}

#if !PING_PONG_START_AS_SLAVE
static void ping_pong_start_as_master( void )
{
    PING_PONG_PRINT( "starting ping-pong as master\n" );
    ping_pong.is_master         = true;
    ping_pong.tx_requested      = false;
    ping_pong.consecutive_fails = 0;
    ping_pong.counter           = 0;
    ping_pong_tx( ASAP, NO_DELAY );
}
#endif

static void restart_ping_pong( void )
{
#if PING_PONG_START_AS_SLAVE
    PING_PONG_PRINT( "this device is still slave\n" );
    ping_pong.is_master         = false;
    ping_pong.consecutive_fails = 0;
    ping_pong.counter           = 0;
    ping_pong_rx( ASAP, NO_DELAY );
#else
    // A master that runs out of retries must keep transmitting.  Turning it
    // into a slave as well leaves both boards waiting in RX forever.
    PING_PONG_PRINT( "this device is still master\n" );
    ping_pong_start_as_master( );
#endif
}

static void ping_pong_tx( smtc_rac_scheduling_t scheduling, uint32_t delay )
{
    // configure transaction
    ping_pong.transaction->radio_params.lora.is_tx           = true;
    ping_pong.transaction->radio_params.lora.symb_nb_timeout = 0;
    ping_pong.transaction->scheduler_config.scheduling       = scheduling;
    ping_pong.transaction->scheduler_config.start_time_ms    = smtc_modem_hal_get_time_in_ms( ) + delay;

    // fill payload: master sends 0x55, slave replies 0x88
    const uint8_t tx_pattern = ( ping_pong.is_master ) ? MASTER_TX_PATTERN : SLAVE_TX_PATTERN;
    ping_pong_fill_payload( tx_pattern );

    // call the rac API
    PING_PONG_PRINT( "sending %u bytes of 0x%02X (delay=%lums)\n", ( unsigned int ) PAYLOAD_SIZE,
                     ( unsigned int ) tx_pattern, ( unsigned long ) delay );
    smtc_rac_return_code_t error_code =
        SMTC_SW_PLATFORM( smtc_rac_submit_radio_transaction( ping_pong.radio_access_id ) );
    SMTC_MODEM_HAL_PANIC_ON_FAILURE( error_code == SMTC_RAC_SUCCESS );
}

static void ping_pong_rx( smtc_rac_scheduling_t scheduling, uint32_t delay )
{
    // configure transaction
    ping_pong.transaction->radio_params.lora.is_tx           = false;
    ping_pong.transaction->radio_params.lora.symb_nb_timeout = RX_SYMBOL_TIMEOUT;
    ping_pong.transaction->radio_params.lora.rx_timeout_ms   =
        ( ping_pong.is_master ) ? MASTER_RX_TIMEOUT : SLAVE_RX_TIMEOUT;
    ping_pong.transaction->scheduler_config.scheduling       = scheduling;
    ping_pong.transaction->scheduler_config.start_time_ms    = smtc_modem_hal_get_time_in_ms( ) + delay;

    // clear payload
    memset( ping_pong.payload, 0, sizeof( ping_pong.payload ) );

    // call the rac API
    PING_PONG_PRINT( "receiving...\n" );
    smtc_rac_return_code_t error_code =
        SMTC_SW_PLATFORM( smtc_rac_submit_radio_transaction( ping_pong.radio_access_id ) );
    SMTC_MODEM_HAL_PANIC_ON_FAILURE( error_code == SMTC_RAC_SUCCESS );
}

static void pre_ping_pong_callback( void )
{
    const smtc_led_pin_e led = ( ping_pong.transaction->radio_params.lora.is_tx ) ? SMTC_PF_LED_TX : SMTC_PF_LED_RX;
    set_led( led, true );
}

static void post_ping_pong_callback( rp_status_t status )
{
    set_led( SMTC_PF_LED_TX, false );
    set_led( SMTC_PF_LED_RX, false );

    switch( status )
    {
    case RP_STATUS_TX_DONE:
        ping_pong.tx_packet_count += 1;
        PING_PONG_PRINT( "TXDONE: packet #%lu sent (%u bytes of 0x%02X)\n",
                         ( unsigned long ) ping_pong.tx_packet_count, ( unsigned int ) PAYLOAD_SIZE,
                         ( unsigned int ) ( ping_pong.is_master ? MASTER_TX_PATTERN : SLAVE_TX_PATTERN ) );

        if( ping_pong.is_master == true )
        {
            ping_pong_rx( SCHEDULED, RX_PROCESSING_TIME );
        }
        else
        {
            ping_pong_rx( ASAP, NO_DELAY );
        }
        break;

    case RP_STATUS_RX_PACKET:
    {
        const uint16_t rx_size  = ping_pong.transaction->smtc_rac_data_result.rx_size;
        const uint8_t  expected = ( ping_pong.is_master ) ? SLAVE_TX_PATTERN : MASTER_TX_PATTERN;

        ping_pong.rx_packet_count += 1;
        PING_PONG_PRINT( "RXDONE: packet #%lu received, size=%u, RSSI=%d dBm, SNR=%d dB\n",
                         ( unsigned long ) ping_pong.rx_packet_count, ( unsigned int ) rx_size,
                         ( int ) ping_pong.transaction->smtc_rac_data_result.rssi_result,
                         ( int ) ping_pong.transaction->smtc_rac_data_result.snr_result );

        if( ping_pong_payload_is_valid( expected, rx_size ) == false )
        {
            PING_PONG_PRINT( "ERROR: unexpected payload (size=%u, first=0x%02X, expected %u bytes of 0x%02X)\n",
                             ( unsigned int ) rx_size, ( unsigned int ) ping_pong.payload[0],
                             ( unsigned int ) PAYLOAD_SIZE, ( unsigned int ) expected );

            ping_pong.consecutive_fails += 1;

            if( ping_pong.is_master == true )
            {
                if( ping_pong.consecutive_fails >= MAX_RETRY_COUNT )
                {
                    PING_PONG_PRINT( "max retry count reached, restarting\n" );
                    restart_ping_pong( );
                }
                else
                {
                    PING_PONG_PRINT( "retrying (fails=%d, max=%d)\n", ping_pong.consecutive_fails, MAX_RETRY_COUNT );
                    ping_pong_tx( ASAP, DELAY );
                }
            }
            else
            {
                // slave 只在收到合法 master 数据后才回复，否则继续监听
                ping_pong_rx( ASAP, NO_DELAY );
            }
            break;
        }

        ping_pong.consecutive_fails = 0;

        // slave 收到 master 的数据后回复 0x88 载荷
        if( ping_pong.is_master == false )
        {
            ping_pong_tx( SCHEDULED, TX_SLAVE_TIME );
            break;
        }

        ping_pong.counter += 1;

        if( ping_pong.counter >= MAX_EXCHANGE_COUNT )
        {
            PING_PONG_PRINT( "max exchange count reached, restarting\n" );
            restart_ping_pong( );
            break;
        }

        ping_pong_tx( ASAP, DELAY );
        break;
    }

    case RP_STATUS_RX_TIMEOUT:
        PING_PONG_PRINT( "usp/rac: new event: transaction (reception) has ended (timeout)\n" );
        ping_pong.consecutive_fails += 1;

        if( ping_pong.is_master == false )
        {
            PING_PONG_PRINT( "device is slave, continuing\n" );
            // slave does not use `ping_pong.consecutive_fails`, it starts a new rx every time
            ping_pong_rx( ASAP, NO_DELAY );
            break;
        }

        if( ping_pong.consecutive_fails >= MAX_RETRY_COUNT )
        {
            PING_PONG_PRINT( "max retry count reached, restarting\n" );
            restart_ping_pong( );
            break;
        }

        PING_PONG_PRINT( "retrying (fails=%d, max=%d)\n", ping_pong.consecutive_fails, MAX_RETRY_COUNT );
        ping_pong_tx( ASAP, DELAY );
        break;

    case RP_STATUS_TASK_ABORTED:
        PING_PONG_PRINT( "usp/rac: new event: transaction aborted\n" );
        ping_pong.consecutive_fails += 1;

        if( ping_pong.tx_requested == true )
        {
            PING_PONG_PRINT( "TX requested, continuing\n" );
            ping_pong.tx_requested      = false;
            ping_pong.consecutive_fails = 0;
            ping_pong.counter           = 0;
            ping_pong_tx( ASAP, NO_DELAY );
            break;
        }
        else
        {
            retry_last_transaction( );
        }

        break;

    case RP_STATUS_RX_CRC_ERROR:  // single error case that could occur
        PING_PONG_PRINT( "usp/rac: new event: ERROR: RX_CRC_ERROR\n" );
        ping_pong.consecutive_fails += 1;
        retry_last_transaction( );
        break;

    default:  // other error cases should not occur
        PING_PONG_PRINT( "usp/rac: new event: ERROR: unexpected transaction status: %d\n", ( int ) status );
        SMTC_MODEM_HAL_PANIC( );
        break;
    }
}

static void retry_last_transaction( void )
{
    PING_PONG_PRINT( "trying last transaction again\n" );
    ping_pong.transaction->scheduler_config.scheduling    = ASAP;
    ping_pong.transaction->scheduler_config.start_time_ms = smtc_modem_hal_get_time_in_ms( ) + RX_PROCESSING_TIME;
    smtc_rac_return_code_t error_code =
        SMTC_SW_PLATFORM( smtc_rac_submit_radio_transaction( ping_pong.radio_access_id ) );
    SMTC_MODEM_HAL_PANIC_ON_FAILURE( error_code == SMTC_RAC_SUCCESS );
}
