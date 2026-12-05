// ===================================================================================
// Buzzer Tone Functions (Timer 0) for ATmega48/88/168/328(P)                 * v1.0 *
// ===================================================================================
//
// Generates square wave tones for passive buzzers with the hardware of timer 0 on
// pin OC0B (PD5). Interrupts do not disturb the tone.
//
// Functions available:
// --------------------
// BUZ_init()               init pin and timer
// BUZ_tone(f,ms)           play tone with frequency f (500 - 20000Hz) for ms
//                          milliseconds (blocking)
// BUZ_beep()               short beep (BUZ_BEEP_FREQ for BUZ_BEEP_TIME ms)
//
// Notes:
// ------
// - Timer 0 runs in CTC mode with prescaler 8 (64 below 3.9kHz at 16MHz) and
//   toggles OC0B on every compare match. Timer 0 cannot be used for other purposes.
// - The buzzer must be connected to OC0B = PD5.
//
// 2026 by Stefan Wagner:   https://github.com/wagiminator

#pragma once

#ifdef __cplusplus
extern "C" {
#endif

#include "system.h"
#include "gpio.h"

// Buzzer parameters (set in config.h)
#define BUZ_PIN               PIN_BUZZER    // pin connected to buzzer (must be PD5)
#define BUZ_BEEP_FREQ         BEEP_FREQ     // beep frequency in Hz
#define BUZ_BEEP_TIME         BEEP_TIME     // beep duration in ms

// Buzzer functions
void BUZ_init(void);                        // init pin and timer
void BUZ_tone(uint16_t freq, uint16_t ms);  // play tone (blocking)
#define BUZ_beep()            BUZ_tone(BUZ_BEEP_FREQ, BUZ_BEEP_TIME)

#ifdef __cplusplus
}
#endif
