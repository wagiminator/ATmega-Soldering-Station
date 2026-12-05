// ===================================================================================
// Basic System Functions for ATmega48/88/168/328(P)                          * v1.1 *
// ===================================================================================
// 2026 by Stefan Wagner:   https://github.com/wagiminator

#include "system.h"

// ===================================================================================
// System Tick (MIL) Functions
// ===================================================================================
static volatile uint32_t MIL_counter = 0;       // milliseconds since start

// Start system tick: timer 2 in CTC mode, prescaler 64, 1kHz interrupt
void MIL_init(void) {
  TCCR2A = (1<<WGM21);                          // CTC mode
  TCCR2B = (1<<CS22);                           // prescaler 64
  OCR2A  = (F_CPU / 64 / 1000) - 1;             // 1kHz
  TIMSK2 = (1<<OCIE2A);                         // enable compare match interrupt
}

// Read milliseconds (16-bit)
uint16_t MIL_read(void) {
  uint16_t result;
  INT_ATOMIC_BLOCK { result = (uint16_t)MIL_counter; }
  return result;
}

// Read milliseconds (32-bit)
uint32_t MIL_read32(void) {
  uint32_t result;
  INT_ATOMIC_BLOCK { result = MIL_counter; }
  return result;
}

// Interrupt service routine (with MIL_NOBLOCK other interrupts may interrupt this one)
#if MIL_NOBLOCK > 0
ISR(TIMER2_COMPA_vect, ISR_NOBLOCK) {
#else
ISR(TIMER2_COMPA_vect) {
#endif
  MIL_counter++;
  #if MIL_CALLBACK > 0
  MIL_callback();
  #endif
}
