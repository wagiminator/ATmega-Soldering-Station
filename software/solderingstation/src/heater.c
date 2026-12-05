// ===================================================================================
// Heater Control and Temperature Measurement for T12 Tips                    * v1.0 *
// ===================================================================================
// 2026 by Stefan Wagner:   https://github.com/wagiminator

#include "heater.h"

#if PIN_HEATER != PB1
  #error PIN_HEATER must be PB1 (OC1A)
#endif
#if PIN_SENSOR < PC0 || PIN_SENSOR > PC5 || PIN_VIN < PC0 || PIN_VIN > PC5
  #error PIN_SENSOR and PIN_VIN must be ADC pins (PC0 .. PC5)
#endif
#if HEATER_SAMPLES != 4 && HEATER_SAMPLES != 8 && HEATER_SAMPLES != 16 && HEATER_SAMPLES != 32
  #error HEATER_SAMPLES must be 4, 8, 16 or 32
#endif
#if HEATER_PERIOD < 10 || HEATER_PERIOD > 250
  #error HEATER_PERIOD must be between 10 and 250 ms
#endif
#if TEMP_NOTIP <= TEMP_LIMIT
  #error TEMP_NOTIP must be higher than TEMP_LIMIT
#endif

// ===================================================================================
// Timing of the Control Cycle (timer 1 ticks of 4us at 16MHz)
// ===================================================================================
//
//  0    START               SETTLE           (end of interrupt)  OCR1A        TOP
//  |      | supply voltage    | thermocouple   |    heater on       | heater off |
//  +------+-------------------+----------------+--------------------+------------+
//
// Timer 1 runs in CTC mode with TOP = ICR1. The interrupt at OCR1B = START samples
// the supply voltage, waits until the OpAmp has settled (the heater was switched off
// at the latest at TOP of the previous cycle), samples the thermocouple, calculates
// the power and switches the heater on at once (forced compare match). The hardware
// switches it off again at OCR1A. If the interrupt should ever stop, nothing switches
// the heater on any more.

#define HTR_TICKS_MS    (F_CPU / 64000)                         // timer ticks per ms
#define HTR_TOP         (HEATER_PERIOD * HTR_TICKS_MS - 1)      // last tick of a cycle
#define HTR_START       (HTR_TICKS_MS / 10)                     // start of interrupt
#define HTR_SETTLE      (HEATER_SETTLE * HTR_TICKS_MS / 1000UL)    // OpAmp settled
#define HTR_CONV        (13 * 128 / 64)                         // ticks per conversion
#define HTR_ON          (HTR_SETTLE + (HEATER_SAMPLES + 1) * HTR_CONV + HTR_TICKS_MS / 10)
#define HTR_DUTY_MAX    (HTR_TOP + 1 - HTR_ON)                  // max heater on time
#define HTR_MIN         8                                       // min heater on time

// Output compare modes of OC1A: switch heater on / off at compare match
#if HEATER_NMOS > 0
  #define HTR_COM_ON    (1<<COM1A1)                             // clear OC1A (low)
  #define HTR_COM_OFF   ((1<<COM1A1) | (1<<COM1A0))             // set OC1A (high)
#else
  #define HTR_COM_ON    ((1<<COM1A1) | (1<<COM1A0))             // set OC1A (high)
  #define HTR_COM_OFF   (1<<COM1A1)                             // clear OC1A (low)
#endif

#if HTR_SETTLE <= HTR_START + 6 * HTR_CONV
  #error HEATER_SETTLE too short (min 700us)
#endif
#if HTR_DUTY_MAX < HTR_TOP / 2
  #error HEATER_PERIOD too short for the measurement
#endif

// ADC channels (AVCC as reference)
#define HTR_MUX_SENSOR  ((1<<REFS0) | (PIN_SENSOR & 7))
#define HTR_MUX_VIN     ((1<<REFS0) | (PIN_VIN    & 7))

// ===================================================================================
// Variables
// ===================================================================================
static int16_t  HTR_calY[4];            // calibration: temperature (1/10 C) at ...
static const uint16_t HTR_calX[4] = { 0, 200*16, 280*16, 360*16 }; // ... ADC value x16
static volatile uint16_t HTR_target;    // target temperature in 1/10 C (0: off)
static volatile uint8_t  HTR_pid;       // control type
static volatile uint8_t  HTR_cycles;    // counter of control cycles
static volatile uint8_t  HTR_tip = 1;   // 0: no tip connected
static volatile uint16_t HTR_vinRaw;    // ADC value of the supply voltage x4
static volatile uint32_t HTR_rawDsp;    // smoothed ADC value x256 for the display
static volatile uint16_t HTR_pwrDsp;    // smoothed power x16 for the display
static uint8_t  HTR_alivePrev;          // cycle counter at the last HTR_alive() call
static uint8_t  HTR_running;            // 1: control cycles are running

// ===================================================================================
// Temperature Calculation
// ===================================================================================

// Convert ADC value x16 into temperature in 1/10 C (linear between the calibration
// points, extrapolated above the last one)
static int16_t HTR_calc(uint16_t raw) {
  uint8_t i = (raw < HTR_calX[2]) ? ((raw < HTR_calX[1]) ? 0 : 1) : 2;
  return HTR_calY[i] + (int32_t)((int16_t)(raw - HTR_calX[i]))
         * (HTR_calY[i+1] - HTR_calY[i]) / (int16_t)(HTR_calX[i+1] - HTR_calX[i]);
}

// ===================================================================================
// Control Cycle Interrupt
// ===================================================================================
ISR(TIMER1_COMPB_vect, ISR_NOBLOCK) {
  static uint16_t rawCtl;               // ADC value x16, lightly filtered for control
  static int16_t  tempPrev;             // previous temperature (PID derivative)
  static int16_t  integ;                // integral of the PID controller
  static uint8_t  bad, good;            // counters for tip detection
  static uint8_t  first = 1;            // first measurement
  uint16_t sum, duty, start;
  int16_t  temp, err;
  int32_t  out;
  uint8_t  power, i;

  // Heater must be off now (safety: force it off)
  TCCR1C = (1<<FOC1A);

  // Sample supply voltage while the OpAmp settles
  ADMUX = HTR_MUX_VIN;
  ADC_read();                           // discard first sample after channel change
  sum = 0;
  for(i = 4; i; i--) sum += ADC_read();
  HTR_vinRaw = sum;

  // Sample thermocouple voltage after the OpAmp has settled
  ADMUX = HTR_MUX_SENSOR;
  while(TCNT1 < HTR_SETTLE);            // wait for the OpAmp
  ADC_read();                           // discard first sample after channel change
  sum = 0;
  for(i = HEATER_SAMPLES; i; i--) sum += ADC_read();
  #if HEATER_SAMPLES < 16
  sum <<= (HEATER_SAMPLES == 4) ? 2 : 1;  // ADC value x16
  #elif HEATER_SAMPLES > 16
  sum >>= 1;
  #endif

  // Filter and calculate temperature
  if(first) {                           // start filters with the first value
    rawCtl = sum;
    HTR_rawDsp = (uint32_t)sum << 4;
    first = 0;
  }
  rawCtl = (rawCtl + sum + 1) >> 1;     // light filter for the control
  temp = HTR_calc(rawCtl);

  // Detect missing tip (reading too high for some cycles)
  if(temp > TEMP_NOTIP * 10) {
    good = 0;
    if(bad < 4) bad++;
    else HTR_tip = 0;
  }
  else {
    bad = 0;
    if(good < 8) good++;
    else if(!HTR_tip) {                 // tip was just connected:
      HTR_tip = 1;
      HTR_rawDsp = (uint32_t)rawCtl << 4; // restart display filter
      tempPrev = temp;
    }
  }
  HTR_rawDsp += ((int32_t)((uint32_t)sum << 4) - (int32_t)HTR_rawDsp) >> 4;

  // Control
  power = 0;
  if(HTR_target && HTR_tip) {
    err = HTR_target - temp;
    if(!HTR_pid) {                      // direct control: full power below target
      if(err > 5) power = 255;
      integ = 0;
    }
    else if(err > PID_BAND * 10) {      // PID: far below target -> full power
      power = 255;
      integ = 0;
    }
    else if(err >= -PID_BAND * 10) {    // PID: near target
      integ += PID_KI * err;
      if(integ < 0) integ = 0;
      if(integ > 255 * 16) integ = 255 * 16;
      out = ((int32_t)PID_KP * err + integ + (int32_t)PID_KD * (tempPrev - temp)) >> 4;
      power = out < 0 ? 0 : (out > 255 ? 255 : out);
    }                                   // (far above target -> off)
  }
  else integ = 0;
  tempPrev = temp;

  // Switch heater on now and off by the hardware at OCR1A
  duty = (uint32_t)power * HTR_DUTY_MAX / 255;
  start = TCNT1;
  if(duty >= HTR_MIN && start < HTR_TOP - HTR_MIN) {
    if(duty > HTR_TOP - start) duty = HTR_TOP - start;
    OCR1A  = start + duty;              // switch off here
    TCCR1A = HTR_COM_ON;                // switch on now
    TCCR1C = (1<<FOC1A);
    TCCR1A = HTR_COM_OFF;
  }
  HTR_pwrDsp += ((int16_t)((uint16_t)power << 4) - (int16_t)HTR_pwrDsp) >> 3;
  HTR_cycles++;
}

// ===================================================================================
// Control Functions
// ===================================================================================

// Init heater pin, ADC and timer 1, start control cycles
void HTR_init(void) {
  // Heater pin: off level
  #if HEATER_NMOS > 0
  PIN_high(PIN_HEATER);
  #else
  PIN_low(PIN_HEATER);
  #endif
  PIN_output(PIN_HEATER);

  // Timer 1: CTC mode with TOP = ICR1, prescaler 64, heater off
  TCCR1B = 0;
  TCCR1A = HTR_COM_OFF;                 // OC1A: heater off at compare match
  TCCR1C = (1<<FOC1A);                  // force heater off now
  ICR1   = HTR_TOP;                     // length of a cycle
  OCR1A  = HTR_TOP;
  OCR1B  = HTR_START;                   // start of the measurement
  TCNT1  = 0;
  TCCR1B = (1<<WGM13) | (1<<WGM12) | (1<<CS11) | (1<<CS10);

  // Init ADC and start control cycles
  PIN_input(PIN_SENSOR);
  PIN_input(PIN_VIN);
  DIDR0 = (1<<(PIN_SENSOR & 7)) | (1<<(PIN_VIN & 7)); // disable digital inputs
  ADC_init();
  HTR_resume();
}

// Set target temperature in degrees Celsius (0: heater off)
void HTR_set(uint16_t temp) {
  if(temp > TEMP_LIMIT) temp = TEMP_LIMIT;
  INT_ATOMIC_BLOCK { HTR_target = temp * 10; }
}

// Set calibration of the tip (temperatures at ADC values 200, 280, 360)
void HTR_setCal(const uint16_t* cal) {
  INT_ATOMIC_BLOCK {
    HTR_calY[0] = CAL_AMBIENT * 10;
    for(uint8_t i = 0; i < 3; i++) HTR_calY[i+1] = cal[i] * 10;
  }
}

// Set control type (0: direct, 1: PID)
void HTR_setPID(uint8_t on) {
  HTR_pid = on;
}

// Get smoothed tip temperature in degrees Celsius
uint16_t HTR_temp(void) {
  uint16_t raw;
  int16_t  temp;
  INT_ATOMIC_BLOCK {
    raw  = (HTR_rawDsp + 8) >> 4;
    temp = HTR_calc(raw);
  }
  return temp < 0 ? 0 : (temp + 5) / 10;
}

// Get smoothed ADC value of the tip (0..1023)
uint16_t HTR_raw(void) {
  uint16_t raw;
  INT_ATOMIC_BLOCK { raw = (HTR_rawDsp + 128) >> 8; }
  return raw;
}

// Get smoothed heater power in percent
uint8_t HTR_power(void) {
  uint16_t pwr;
  INT_ATOMIC_BLOCK { pwr = HTR_pwrDsp; }
  return ((uint32_t)pwr * 100 + 2040) / (255 * 16);
}

// Check if no tip is connected
uint8_t HTR_noTip(void) {
  return !HTR_tip;
}

// Get supply voltage in mV (vcc: supply voltage of the MCU in mV)
uint16_t HTR_vin(uint16_t vcc) {
  uint16_t raw;
  INT_ATOMIC_BLOCK { raw = HTR_vinRaw; }
  return (uint32_t)raw * vcc * (VIN_R1 + VIN_R2) / (4UL * 1024 * VIN_R2);
}

// Stop the control cycles, switch the heater off
void HTR_suspend(void) {
  if(!HTR_running) return;
  TIMSK1 &= ~(1<<OCIE1B);               // no more measurements
  TCCR1C = (1<<FOC1A);                  // heater off
  HTR_running = 0;
}

// Start the control cycles again
void HTR_resume(void) {
  if(HTR_running) return;
  ADC_REF_AVCC();                       // AVCC as reference ...
  DLY_ms(5);                            // ... needs some time to settle
  TIFR1  = (1<<OCF1B);                  // clear pending interrupt
  TIMSK1 |= (1<<OCIE1B);                // enable measurement interrupt
  HTR_running = 1;
}

// Check if a control cycle was done since the last call (or control is suspended)
uint8_t HTR_alive(void) {
  uint8_t cycles = HTR_cycles;
  uint8_t alive = (cycles != HTR_alivePrev) || !HTR_running;
  HTR_alivePrev = cycles;
  return alive;
}
