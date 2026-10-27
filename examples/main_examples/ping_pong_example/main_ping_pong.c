/**
 * @file      main_ping_pong.c
 *
 * @brief     Simple ping-pong example for LR2012/LR2021 (LR20xx) or LR1121 radio
 *
 * The Clear BSD License
 * Copyright Semtech Corporation 2025. All rights reserved.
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

#include "app_periodic_uplink.h"
#include "app_ping_pong.h"
#include "main_ping_pong.h"

#include "modem_pinout.h"
#include "radio_planner.h"
#include "smtc_hal_gpio.h"
#include "smtc_hal_mcu.h"
#include "smtc_hal_watchdog.h"
#include "smtc_rac_api.h"

// Use unified logging system
#define RAC_LOG_APP_PREFIX "MAIN-PING-PONG"
#include "smtc_rac_log.h"

/*
 * -----------------------------------------------------------------------------
 * --- PUBLIC FUNCTIONS DEFINITION ---------------------------------------------
 */

void main_ping_pong( void )
{
    hal_mcu_init( );
    smtc_rac_init( );

    hal_gpio_init_out( SMTC_LED_TX, 0 );
    hal_gpio_init_out( SMTC_LED_RX, 0 );

    ping_pong_init( );
    periodic_uplink_init( );

    while( true )
    {
        hal_watchdog_reload( );

        // Fallback for a missed rising edge on the radio IRQ line.  The radio
        // keeps DIO9 high until its IRQ status is read, so sampling the level
        // here lets the planner recover instead of waiting for the 128 s
        // failsafe (or the watchdog) when the EXTI edge is lost.
        if( ( smtc_rac_is_irq_flag_pending( ) == false ) &&
            ( rp_radio_is_free( smtc_rac_get_rp( ) ) == false ) &&
            ( hal_gpio_get_value( RADIO_DIOX ) != 0 ) )
        {
            rp_radio_irq_callback( smtc_rac_get_rp( ) );
        }

        smtc_rac_run_engine( );
        // Tight loop (matching axk_cmd_example) to ensure radio_planner and DIO IRQs are serviced promptly.
        // Long sleep was removed because it starves the planner and can trigger watchdog reset during scheduled TX/RX.
    }
}
