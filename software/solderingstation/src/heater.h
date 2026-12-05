// ===================================================================================
// Heater Control and Temperature Measurement for T12 Tips                    * v1.0 *
// ===================================================================================
//
// Timer 1 divides the time into control cycles of HEATER_PERIOD ms. At the start of
// each cycle the heater is off. After HEATER_SETTLE us the OpAmp output has settled
// and an interrupt samples the thermocouple voltage, calculates the temperature with
// the calibration of the tip and the power for the rest of the cycle (direct or PID
// control). The heater is switched on by the hardware (OC1A) at the end of the cycle
// for the calculated time. The control works independently of the main program.
//
// Functions available:
// --------------------
// HTR_init()               init heater pin, ADC and timer 1, start control cycles
// HTR_set(t)               set target temperature in degrees Celsius (0: heater off)
// HTR_setCal(c)            set calibration of the tip: c[0..2] = temperatures at
//                          ADC values 200, 280, 360
// HTR_setPID(on)           set control type (0: direct, 1: PID)
// HTR_temp()               get smoothed tip temperature in degrees Celsius
// HTR_raw()                get smoothed ADC value of the tip (0..1023)
// HTR_power()              get smoothed heater power in percent (0..100)
// HTR_noTip()              check if no tip is connected (or sensor broken), valid
//                          after 6 control cycles
// HTR_vin(vcc)             get supply voltage in mV (vcc: supply voltage of the MCU)
// HTR_suspend()            stop the control cycles (heater off) to use the ADC
// HTR_resume()             start the control cycles again
// HTR_alive()              check if a control cycle was done since the last call
//                          (or the control is suspended), for the watchdog
//
// Notes:
// ------
// - Timer 1 (CTC mode, TOP = ICR1, prescaler 64), the heater pin OC1A and the ADC
//   are used by this module. The ADC must not be used while the control runs.
// - The measurement interrupt enables the interrupts (ISR_NOBLOCK) so that the 1ms
//   tick can run, but the main program is stopped during the measurement. This keeps
//   the I2C lines on port C quiet while the ADC samples.
//
// 2026 by Stefan Wagner:   https://github.com/wagiminator

#pragma once

#ifdef __cplusplus
extern "C" {
#endif

#include "system.h"
#include "gpio.h"

void HTR_init(void);                    // init and start control cycles
void HTR_set(uint16_t temp);            // set target temperature (0: off)
void HTR_setCal(const uint16_t* cal);   // set calibration of the tip
void HTR_setPID(uint8_t on);            // set control type
uint16_t HTR_temp(void);                // smoothed temperature in degrees Celsius
uint16_t HTR_raw(void);                 // smoothed ADC value
uint8_t HTR_power(void);                // smoothed power in percent
uint8_t HTR_noTip(void);                // 1: no tip connected
uint16_t HTR_vin(uint16_t vcc);         // supply voltage in mV
void HTR_suspend(void);                 // stop control (heater off)
void HTR_resume(void);                  // start control again
uint8_t HTR_alive(void);                // control cycle done since last call

#ifdef __cplusplus
};
#endif
