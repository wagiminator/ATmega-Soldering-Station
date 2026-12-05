// ===================================================================================
// User Configuration for the Soldering Station Firmware
// ===================================================================================
//
// All settings that depend on the hardware or on personal preferences are collected
// here. The values in the setup menu of the device (temperatures, timers, control
// type, buzzer, screen flip, encoder direction, tips and their calibration) are
// stored in the EEPROM and start with the default values given below.
//
// Pins are named PB0..PB7, PC0..PC7, PD0..PD7.

#pragma once

// ===================================================================================
// Pin Assignments (Soldering Station v2.x)
// ===================================================================================
#define PIN_SENSOR        PC0           // tip temperature from the OpAmp (ADC0)
#define PIN_VIN           PC1           // supply voltage via divider (ADC1)
#define PIN_HEATER        PB1           // heater MOSFET driver (must be OC1A = PB1)
#define PIN_BUZZER        PD5           // passive buzzer (must be OC0B = PD5)
#define PIN_ENC_A         PD7           // rotary encoder A
#define PIN_ENC_B         PB0           // rotary encoder B
#define PIN_ENC_SW        PD6           // rotary encoder switch (to GND)
#define PIN_SWITCH        PB2           // vibration switch in the handle (external pull-up)

// OLED: SDA = PC4, SCL = PC5 (hardware I2C)

// ===================================================================================
// Hardware
// ===================================================================================
#define HEATER_NMOS       1             // 1: N-channel MOSFET with driver transistor
                                        //    (heater on = pin low), 0: P-channel (on = high)
#define VIN_R1            47            // upper resistor of the voltage divider (kOhm)
#define VIN_R2            10            // lower resistor of the voltage divider (kOhm)
#define ROT_STEPS         4             // encoder state changes per detent (4 or 2)

#define OLED_ADDR         0x3C          // I2C address of the OLED (0x3C or 0x3D)
#define OLED_SH1106       0             // 0: SSD1306 0.96", 1: SH1106 1.3" (column offset)
#define I2C_CLOCK         400000        // I2C clock rate in Hz

// ===================================================================================
// Heater Control
// ===================================================================================
#define HEATER_PERIOD     40            // length of a control cycle in ms (10 - 250)
#define HEATER_SETTLE     1000          // time for the OpAmp to settle after the heater
                                        // was switched off, before measuring (us)
#define HEATER_SAMPLES    16            // ADC samples per measurement (4, 8, 16, 32)

// PID controller (power 0..255, temperatures in 1/10 degree, gains in 1/16):
// power = (KP * error + sum of KI * error per cycle + KD * fall per cycle) / 16
#define PID_KP            48            // PID: proportional gain
#define PID_KI            2             // PID: integral gain
#define PID_KD            96            // PID: derivative gain
#define PID_BAND          20            // PID: full power or off outside +/- this band (C)

// ===================================================================================
// Temperatures (degrees Celsius, recommended soldering temperature: 300 - 380)
// ===================================================================================
#define TEMP_MIN          150           // lowest selectable temperature
#define TEMP_MAX          400           // highest selectable temperature
#define TEMP_STEP         10            // temperature change per encoder detent
#define TEMP_LIMIT        450           // highest setpoint including boost
#define TEMP_NOTIP        500           // readings above mean no tip or a broken sensor
#define TEMP_READY        5             // "ready" (and beep) within +/- this difference

// Default calibration of a tip: temperatures at the ADC values 200, 280 and 360
#define CAL_TEMP200       216           // temperature at ADC = 200
#define CAL_TEMP280       308           // temperature at ADC = 280
#define CAL_TEMP360       390           // temperature at ADC = 360
#define CAL_AMBIENT       21            // temperature at ADC = 0 (room temperature)

#define TIP_MAX           8             // max number of tips (EEPROM: 14 bytes each)
#define TIP_NAME          "BC1.5"       // name of the first tip (max 5 characters)

// ===================================================================================
// Default Settings (until changed in the setup menu)
// ===================================================================================
#define DEF_TEMP          320           // start temperature
#define DEF_SLEEP_TEMP    150           // temperature in sleep mode (20 - 200)
#define DEF_BOOST_TEMP    50            // temperature increase in boost mode (10 - 100)
#define DEF_SLEEP_TIME    5             // minutes without movement until sleep (0: never)
#define DEF_OFF_TIME      15            // minutes without movement until off (0: never)
#define DEF_BOOST_TIME    40            // seconds in boost mode (0: until pressed again)
#define DEF_PID           0             // control type: 0: direct, 1: PID
#define DEF_BEEP          1             // buzzer: 0: off, 1: on
#define DEF_FLIP          0             // screen: 0: normal, 1: rotated by 180 degrees
#define DEF_REVERSE       0             // encoder direction: 0: normal, 1: reversed

// ===================================================================================
// Buzzer and Buttons
// ===================================================================================
#define BEEP_FREQ         4000          // beep frequency in Hz (MLT-5030: 4000Hz)
#define BEEP_TIME         60            // beep duration in ms
#define KEY_LONG_PRESS    500           // hold encoder switch this long for the menu (ms)

// ===================================================================================
// System
// ===================================================================================
#define MIL_NOBLOCK       0             // the 1ms tick must not run twice at once, because
                                        // the measurement interrupt lets it interrupt
