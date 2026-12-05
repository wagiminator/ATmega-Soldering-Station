// ===================================================================================
// Buzzer Tone Functions (Timer 0) for ATmega48/88/168/328(P)                 * v1.0 *
// ===================================================================================
// 2026 by Stefan Wagner:   https://github.com/wagiminator

#include "buzzer.h"

#if BUZ_PIN != PD5
  #error BUZ_PIN (PIN_BUZZER) must be PD5 (OC0B)
#endif

// Init pin and timer: CTC mode (TOP = OCR0A), timer stopped
void BUZ_init(void) {
  PIN_low(BUZ_PIN);                             // pin low while the buzzer is silent
  PIN_output(BUZ_PIN);
  TCCR0A = (1<<WGM01);                          // CTC mode, OC0B disconnected
  TCCR0B = 0;                                   // timer stopped
  OCR0B  = 0;                                   // toggle at the start of each period
}

// Play tone with frequency f for ms milliseconds (blocking)
void BUZ_tone(uint16_t freq, uint16_t ms) {
  uint8_t presc = (1<<CS01);                    // prescaler 8
  uint16_t top;
  if(freq < 500 || freq > 20000) return;        // frequency out of range
  top = (F_CPU / 16) / freq;                    // f = F_CPU / (2 * 8 * (1 + OCR0A))
  if(top > 256) {                               // low frequency:
    top >>= 3;                                  // f = F_CPU / (2 * 64 * (1 + OCR0A))
    presc = (1<<CS01) | (1<<CS00);              // prescaler 64
  }
  OCR0A  = top - 1;                             // set period
  TCNT0  = 0;
  TCCR0A = (1<<COM0B0) | (1<<WGM01);            // toggle OC0B on compare match
  TCCR0B = presc;                               // start timer
  while(ms--) DLY_ms(1);                        // wait
  TCCR0B = 0;                                   // stop timer
  TCCR0A = (1<<WGM01);                          // disconnect OC0B
  PIN_low(BUZ_PIN);                             // pin low again
}
