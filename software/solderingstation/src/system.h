// ===================================================================================
// Basic System Functions for ATmega48/88/168/328(P)                          * v1.1 *
// ===================================================================================
//
// System tick (MIL) functions available (timer 2, 1kHz):
// -------------------------------------------------------
// MIL_init()               start the system tick (1ms, interrupt)
// MIL_read()               milliseconds since start (16-bit, wraps after 65s)
// MIL_read32()             milliseconds since start (32-bit)
// MIL_callback()           function called by the tick every millisecond (defined
//                          by the application, see MIL_CALLBACK below)
//
// Delay (DLY) functions available:
// --------------------------------
// DLY_us(n)                delay n microseconds
// DLY_ms(n)                delay n milliseconds
//
// Watchdog Timer (WDT) and Reset (RST) functions available:
// ---------------------------------------------------------
// WDT_start()              start watchdog timer with a period of about 1 second
// WDT_reset()              reset watchdog timer
// WDT_stop()               stop watchdog timer (call early after a watchdog reset)
// RST_now()                conduct software reset (via watchdog)
//
// Interrupt (INT) functions available:
// ------------------------------------
// INT_enable()             global interrupt enable
// INT_disable()            global interrupt disable
// INT_ATOMIC_BLOCK { }     execute block without being interrupted
//
// EEPROM functions available:
// ---------------------------
// EEPROM_read(a)           read  8-bit byte from EEPROM address a
// EEPROM_write(a,b)        write (update) 8-bit byte b to EEPROM address a
//
// Notes:
// ------
// - F_CPU must be defined before system.h is included (e.g. in the makefile). The
//   clock source is set by the fuses (16MHz crystal).
// - Timer 2 is used by the system tick. With MIL_NOBLOCK = 1 the tick interrupt
//   allows other interrupts while it runs (ISR_NOBLOCK). With MIL_NOBLOCK = 0 it
//   runs with interrupts disabled, so it can itself interrupt a long interrupt
//   routine that enabled the interrupts (ISR_NOBLOCK) without running twice at once.
// - DLY_us() and DLY_ms() expect compile-time constants.
//
// 2026 by Stefan Wagner:   https://github.com/wagiminator

#pragma once

#ifdef __cplusplus
extern "C" {
#endif

#ifndef F_CPU
  #define F_CPU             16000000    // default: 16MHz crystal
#endif

#include <avr/io.h>
#include <avr/wdt.h>
#include <avr/eeprom.h>
#include <avr/interrupt.h>
#include <avr/pgmspace.h>
#include <util/delay.h>
#include <util/atomic.h>
#include "../config.h"

// ===================================================================================
// System Tick (MIL) Functions
// ===================================================================================
#ifndef MIL_CALLBACK
  #define MIL_CALLBACK      1           // 1: call MIL_callback() every millisecond
#endif
#ifndef MIL_NOBLOCK
  #define MIL_NOBLOCK       1           // 1: tick interrupt can be interrupted
#endif

void MIL_init(void);                    // start system tick
uint16_t MIL_read(void);                // read milliseconds (16-bit)
uint32_t MIL_read32(void);              // read milliseconds (32-bit)
#if MIL_CALLBACK > 0
void MIL_callback(void);                // to be defined by the application
#endif

// ===================================================================================
// Delay (DLY) Functions
// ===================================================================================
#define DLY_us(n)           _delay_us(n)
#define DLY_ms(n)           _delay_ms(n)

// ===================================================================================
// Watchdog Timer (WDT) and Reset (RST) Functions
// ===================================================================================
#define WDT_start()         wdt_enable(WDTO_1S)
#define WDT_reset()         wdt_reset()
#define WDT_stop()          do { MCUSR = 0; wdt_disable(); } while(0)
#define RST_now()           do { wdt_enable(WDTO_15MS); while(1); } while(0)

// ===================================================================================
// Interrupt (INT) Functions
// ===================================================================================
#define INT_enable()        sei()
#define INT_disable()       cli()
#define INT_ATOMIC_BLOCK    ATOMIC_BLOCK(ATOMIC_RESTORESTATE)

// ===================================================================================
// EEPROM Functions
// ===================================================================================
#define EEPROM_read(a)      eeprom_read_byte((const uint8_t*)(uint16_t)(a))
#define EEPROM_write(a,b)   eeprom_update_byte((uint8_t*)(uint16_t)(a), (b))

#ifdef __cplusplus
};
#endif
