// ===================================================================================
// Basic GPIO and ADC Functions for ATmega48/88/168/328(P)                   * v1.1 *
// ===================================================================================
//
// Pins must be defined as PB0, PB1, .., PD7 - e.g.:
// #define PIN_LED PB5      // LED on pin PB5
//
// PIN functions available:
// ------------------------
// PIN_input(PIN)           set PIN as INPUT (*)
// PIN_output(PIN)          set PIN as OUTPUT
// PIN_pullup(PIN)          enable internal PULLUP resistor on PIN (if input)
// PIN_pulloff(PIN)         disable internal PULLUP resistor on PIN (*)
//
// PIN_low(PIN)             set PIN output value to LOW (*)
// PIN_high(PIN)            set PIN output value to HIGH
// PIN_toggle(PIN)          toggle PIN output value
// PIN_read(PIN)            read PIN input value
// PIN_write(PIN, val)      write PIN output value (0 = LOW / 1 = HIGH)
//
// PORT functions available:
// -------------------------
// PORTB_input()            set complete PORT as input
// PORTB_output()           set complete PORT as output
// PORTB_write(val)         write PORT output value
// PORTB_read()             read PORT input value
// (the same for PORTC and PORTD)
//
// ADC functions available:
// ------------------------
// ADC_init()               init and enable ADC, 10-bit, AVCC as reference, 125kHz
// ADC_input(PIN)           select PIN as ADC input (PC0 .. PC5)
// ADC_input_TEMP()         select internal temperature sensor as ADC input
// ADC_input_VBG()          select internal 1.1V bandgap as ADC input
// ADC_REF_AVCC()           select AVCC as ADC reference
// ADC_REF_1V1()            select internal 1.1V as ADC reference
// ADC_read()               sample and read 10-bit ADC value
// ADC_read_VDD()           sample and read supply voltage VDD in mV
// ADC_read_TEMP()          sample and read chip temperature in degrees Celsius
//
// Notes:
// ------
// - (*) reset state
// - With constant pin names the macros compile to single sbi/cbi/sbis instructions.
// - PIN_pullup() and PIN_high() set the same bit: on an input it switches the pull-up
//   on, on an output it drives the pin high.
// - PB6/PB7 are used by the crystal, PC6 is RESET.
// - The ADC clock is F_CPU / 128 (125kHz at 16MHz), a conversion takes 104us.
// - ADC_read_VDD() and ADC_read_TEMP() change reference and input settings, they
//   wait for the reference to settle (AREF pin with capacitor). ADC_read_TEMP() needs
//   about 25ms. The chip temperature is not calibrated (+/-10 degrees).
//
// 2026 by Stefan Wagner:   https://github.com/wagiminator

#pragma once

#ifdef __cplusplus
extern "C" {
#endif

#include "system.h"

// ===================================================================================
// Enumerate PIN Designators (use these designators to define pins)
// ===================================================================================
// avr-libc defines PB0..PD7 as bit numbers (0..7); they are replaced by pin numbers
#undef PB0
#undef PB1
#undef PB2
#undef PB3
#undef PB4
#undef PB5
#undef PB6
#undef PB7
#undef PC0
#undef PC1
#undef PC2
#undef PC3
#undef PC4
#undef PC5
#undef PC6
#undef PC7
#undef PD0
#undef PD1
#undef PD2
#undef PD3
#undef PD4
#undef PD5
#undef PD6
#undef PD7

enum { PB0, PB1, PB2, PB3, PB4, PB5, PB6, PB7,
       PC0, PC1, PC2, PC3, PC4, PC5, PC6, PC7,
       PD0, PD1, PD2, PD3, PD4, PD5, PD6, PD7 };

// Port registers: PINx, DDRx and PORTx follow each other for B, C and D
#define _GPIO_PIN(x)        (&PINB)[((x)>>3)*3]
#define _GPIO_DDR(x)        (&DDRB)[((x)>>3)*3]
#define _GPIO_PORT(x)       (&PORTB)[((x)>>3)*3]
#define _GPIO_BIT(x)        (1<<((x)&7))

// ===================================================================================
// PIN Functions
// ===================================================================================
#define PIN_input(x)        _GPIO_DDR(x)  &= ~_GPIO_BIT(x)
#define PIN_output(x)       _GPIO_DDR(x)  |=  _GPIO_BIT(x)
#define PIN_pullup(x)       _GPIO_PORT(x) |=  _GPIO_BIT(x)
#define PIN_pulloff(x)      _GPIO_PORT(x) &= ~_GPIO_BIT(x)
#define PIN_low(x)          _GPIO_PORT(x) &= ~_GPIO_BIT(x)
#define PIN_high(x)         _GPIO_PORT(x) |=  _GPIO_BIT(x)
#define PIN_toggle(x)       _GPIO_PIN(x)   =  _GPIO_BIT(x)
#define PIN_read(x)         (_GPIO_PIN(x) &   _GPIO_BIT(x))
#define PIN_write(x, v)     ((v) ? (PIN_high(x)) : (PIN_low(x)))

// ===================================================================================
// PORT Functions
// ===================================================================================
#define PORTB_input()       DDRB  = 0x00
#define PORTB_output()      DDRB  = 0xff
#define PORTB_write(v)      PORTB = (v)
#define PORTB_read()        (PINB)

#define PORTC_input()       DDRC  = 0x00
#define PORTC_output()      DDRC  = 0xff
#define PORTC_write(v)      PORTC = (v)
#define PORTC_read()        (PINC)

#define PORTD_input()       DDRD  = 0x00
#define PORTD_output()      DDRD  = 0xff
#define PORTD_write(v)      PORTD = (v)
#define PORTD_read()        (PIND)

// ===================================================================================
// ADC Functions
// ===================================================================================
#define ADC_REF_AVCC()      ADMUX = (ADMUX & 0x3F) | (1<<REFS0)
#define ADC_REF_1V1()       ADMUX = (ADMUX & 0x3F) | (1<<REFS1) | (1<<REFS0)
#define ADC_input(PIN)      ADMUX = (ADMUX & 0xF0) | ((PIN) & 7)
#define ADC_input_TEMP()    ADMUX = (ADMUX & 0xF0) | 0x08
#define ADC_input_VBG()     ADMUX = (ADMUX & 0xF0) | 0x0E

// ADC init: 10-bit, AVCC as reference, prescaler 128
static inline void ADC_init(void) {
  ADMUX  = (1<<REFS0);                        // AVCC as reference, channel 0
  ADCSRA = (1<<ADEN)                          // enable ADC
         | (1<<ADPS2) | (1<<ADPS1) | (1<<ADPS0); // prescaler 128
}

// ADC sample and read (10-bit)
static inline uint16_t ADC_read(void) {
  ADCSRA |= (1<<ADSC);                        // start conversion
  while(ADCSRA & (1<<ADSC));                  // wait until conversion is complete
  return ADC;                                 // return sample value
}

// Sample and read supply voltage (VDD = AVCC) in millivolts
static inline uint16_t ADC_read_VDD(void) {
  uint16_t raw = 0;
  ADC_REF_AVCC();                             // AVCC as reference
  ADC_input_VBG();                            // measure bandgap voltage
  DLY_ms(2);                                  // time for the bandgap to settle
  ADC_read();                                 // discard first sample
  for(uint8_t i=8; i; i--) raw += ADC_read(); // sum of 8 samples
  if(!raw) return 0xFFFF;                     // prevent division by zero
  return (1100UL * 1024 * 8) / raw;           // VDD = 1.1V * 1024 / ADC
}

// Sample and read chip temperature in degrees Celsius (typical values)
static inline int16_t ADC_read_TEMP(void) {
  uint16_t raw = 0;
  ADC_REF_1V1();                              // internal 1.1V as reference
  ADC_input_TEMP();                           // temperature sensor as input
  DLY_ms(25);                                 // time for the AREF capacitor to settle
  ADC_read();                                 // discard first sample
  for(uint8_t i=8; i; i--) raw += ADC_read(); // sum of 8 samples
  ADC_REF_AVCC();                             // back to AVCC as reference
  return ((int32_t)raw * 100 - 8 * 32431L) / (8 * 122); // T = (ADC - 324.31) / 1.22
}

#ifdef __cplusplus
};
#endif
