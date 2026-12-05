// ===================================================================================
// Project:   Soldering Station - ATmega328P-controlled Soldering Station for T12 Tips
// Version:   v2.0
// Year:      2026
// Author:    Stefan Wagner
// Github:    https://github.com/wagiminator
// EasyEDA:   https://easyeda.com/wagiminator
// License:   http://creativecommons.org/licenses/by-sa/3.0/
// ===================================================================================
//
// Description:
// ------------
// Controls a soldering station for Hakko T12 tips: the thermocouple in the tip is
// measured while the heater is off, the heater is controlled directly (on/off) or by
// a PID controller in fixed control cycles. The station goes to sleep and switches
// off when the handle is not moved, has a boost mode, detects when the tip is
// removed or changed, and manages up to 8 tips with their own calibration. All
// settings are stored in the EEPROM in the same layout as firmware v1.9, so settings
// and calibrations are kept when updating.
//
// This firmware is a complete rewrite of the original Arduino firmware v1.9 (with
// contributions by John Glavinos, createskyblue, TaaraLabs and muink).
//
// Operating Instructions:
// -----------------------
// Main screen:   Turn the encoder to change the temperature. Press briefly for the
//                boost mode, hold for the setup menu. Moving the handle wakes the
//                station from sleep or off mode.
// Menus:         Turn to select, press to confirm. "Return" goes back.
// Calibration:   Wait until the tip has reached the temperature ("OK"), measure it
//                with a tip thermometer, enter the measured value and press. This is
//                done for three temperatures.
// Tip change:    When a tip is inserted, the list of tips appears: select the tip.
//
// Compilation Instructions:
// -------------------------
// - Adjust the settings in config.h if necessary.
// - Make sure GCC toolchain (gcc-avr, avr-libc) and avrdude are installed.
// - Connect an ISP programmer (e.g. USBasp) to the ICSP header of the station.
// - Run 'make fuses' once, then 'make flash'.


// ===================================================================================
// Libraries, Definitions and Macros
// ===================================================================================
#include <string.h>             // for string functions
#include <stdlib.h>             // for utoa()
#include "../config.h"          // user configuration
#include "system.h"             // for system functions
#include "gpio.h"               // for GPIO and ADC functions
#include "oled.h"               // for OLED functions
#include "rotary.h"             // for rotary encoder functions
#include "buzzer.h"             // for buzzer functions
#include "heater.h"             // for heater control and temperature measurement
#include "ui.h"                 // for user interface screens

#if TIP_MAX < 1 || TIP_MAX > 64
  #error TIP_MAX must be between 1 and 64
#endif

#define abs16(x)  ((x) < 0 ? -(x) : (x))

uint16_t VCC = 5000;            // supply voltage of the MCU in mV

// ===================================================================================
// Settings (stored in EEPROM, same layout as firmware v1.9)
// ===================================================================================
// Address  Content (16-bit values big-endian)
// 0..1     identifier 0xE76C
// 2..3     default temperature        4..5   sleep temperature
// 6        boost temperature          7      sleep time (min)
// 8        off time (min)             9      boost time (s)
// 10       main screen type (unused)  11     PID control
// 12       buzzer                     13     screen flip
// 14       encoder reverse            15     current tip
// 16       number of tips
// 17..     tips, 14 bytes each: name (6), temperatures at ADC 200, 280, 360 and chip
//          temperature during the calibration (2 bytes each)

#define SET_IDENT       0xE76C          // identifies the settings in the EEPROM
#define SET_TIPS        17              // address of the first tip
#define SET_TIPSIZE     14              // bytes per tip

typedef struct {
  uint16_t defTemp;                     // start temperature
  uint16_t sleepTemp;                   // temperature in sleep mode
  uint8_t  boostTemp;                   // temperature increase in boost mode (the
                                        // following 11 bytes are stored in this order)
  uint8_t  sleepTime;                   // minutes until sleep (0: never)
  uint8_t  offTime;                     // minutes until off (0: never)
  uint8_t  boostTime;                   // seconds of boost (0: until pressed again)
  uint8_t  screen;                      // main screen type of v1.9 (kept, unused)
  uint8_t  pid;                         // control type: 0: direct, 1: PID
  uint8_t  beep;                        // buzzer on
  uint8_t  flip;                        // screen rotated
  uint8_t  reverse;                     // encoder reversed
  uint8_t  tip;                         // current tip
  uint8_t  tips;                        // number of tips
  char     name[TIP_MAX][UI_NAMELEN];   // names of the tips
  uint16_t cal[TIP_MAX][4];             // calibration of the tips
} SET_t;

SET_t SET;

// Read and write 16-bit big-endian values
static uint16_t SET_read16(uint16_t a) {
  return ((uint16_t)EEPROM_read(a) << 8) | EEPROM_read(a + 1);
}
static void SET_write16(uint16_t a, uint16_t v) {
  EEPROM_write(a, v >> 8);
  EEPROM_write(a + 1, v & 0xFF);
}

// Default calibration of tip i
static void SET_defaultCal(uint8_t i) {
  SET.cal[i][0] = CAL_TEMP200;
  SET.cal[i][1] = CAL_TEMP280;
  SET.cal[i][2] = CAL_TEMP360;
  SET.cal[i][3] = 30;                   // chip temperature
}

// Default settings
static void SET_default(void) {
  memset(&SET, 0, sizeof(SET));
  SET.defTemp   = DEF_TEMP;
  SET.sleepTemp = DEF_SLEEP_TEMP;
  SET.boostTemp = DEF_BOOST_TEMP;
  SET.sleepTime = DEF_SLEEP_TIME;
  SET.offTime   = DEF_OFF_TIME;
  SET.boostTime = DEF_BOOST_TIME;
  SET.pid       = DEF_PID;
  SET.beep      = DEF_BEEP;
  SET.flip      = DEF_FLIP;
  SET.reverse   = DEF_REVERSE;
  SET.tips      = 1;
  strncpy_P(SET.name[0], PSTR(TIP_NAME), UI_NAMELEN - 1);
  SET_defaultCal(0);
}

// Check if the settings are plausible
static uint8_t SET_valid(void) {
  uint8_t i, j;
  if(SET.defTemp < TEMP_MIN || SET.defTemp > TEMP_MAX) return 0;
  if(SET.sleepTemp < 20 || SET.sleepTemp > 200)        return 0;
  if(SET.boostTemp < 10 || SET.boostTemp > 100)        return 0;
  if(SET.sleepTime > 30 || SET.offTime > 60 || SET.boostTime > 180) return 0;
  if((SET.pid | SET.beep | SET.flip | SET.reverse) > 1) return 0;
  if(!SET.tips || SET.tips > TIP_MAX || SET.tip >= SET.tips) return 0;
  for(i = 0; i < SET.tips; i++) {
    if(SET.name[i][UI_NAMELEN - 1]) return 0;
    for(j = 0; SET.name[i][j]; j++) {
      if(SET.name[i][j] < 32 || SET.name[i][j] > 126) return 0;
    }
    if(SET.cal[i][0] < 50 || SET.cal[i][0] >= SET.cal[i][1]
       || SET.cal[i][1] >= SET.cal[i][2] || SET.cal[i][2] > 999) return 0;
  }
  return 1;
}

// Store settings in the EEPROM (only changed bytes are written)
static void service(void);
void SET_save(void) {
  uint8_t i, j;
  uint16_t a = SET_TIPS;
  SET_write16(0, SET_IDENT);
  SET_write16(2, SET.defTemp);
  SET_write16(4, SET.sleepTemp);
  for(i = 0; i < 11; i++) EEPROM_write(6 + i, (&SET.boostTemp)[i]); // bytes 6..16
  for(i = 0; i < SET.tips; i++) {
    for(j = 0; j < UI_NAMELEN; j++) EEPROM_write(a++, SET.name[i][j]);
    for(j = 0; j < 4; j++, a += 2) SET_write16(a, SET.cal[i][j]);
    service();                          // writing can take a while
  }
}

// Load settings from the EEPROM (or the defaults)
void SET_load(void) {
  uint8_t i, j;
  uint16_t a = SET_TIPS;
  if(SET_read16(0) == SET_IDENT) {
    SET.defTemp   = SET_read16(2);
    SET.sleepTemp = SET_read16(4);
    for(i = 0; i < 11; i++) (&SET.boostTemp)[i] = EEPROM_read(6 + i); // bytes 6..16
    for(i = 0; i < SET.tips && i < TIP_MAX; i++) {
      for(j = 0; j < UI_NAMELEN; j++) SET.name[i][j] = EEPROM_read(a++);
      for(j = 0; j < 4; j++, a += 2) SET.cal[i][j] = SET_read16(a);
    }
    if(SET_valid()) return;
  }
  SET_default();
  SET_save();
}

// ===================================================================================
// Rotary Encoder, Switch and Handle Movement
// ===================================================================================
// The 1ms tick reads the encoder, checks the vibration switch of the handle for
// changes and debounces the encoder switch: a short event is given when the switch
// is released, a long event as soon as it is held for KEY_LONG_PRESS.

enum { KEY_NONE, KEY_SHORT, KEY_LONG };

#define KEY_DEBOUNCE  10                // switch must be stable this long (ms)

static volatile uint8_t KEY_event;      // last event of the switch
static volatile uint8_t KEY_moved;      // 1: handle was moved

// Called by the system tick every millisecond
void MIL_callback(void) {
  static uint8_t  raw, stable, cnt, done, sw;
  static uint16_t held;
  uint8_t b;

  ROT_update();                                 // read encoder

  b = PIN_read(PIN_SWITCH) ? 1 : 0;             // vibration switch changed?
  if(b != sw) {
    sw = b;
    KEY_moved = 1;
  }

  b = ROT_pressed() ? 1 : 0;                    // encoder switch
  if(b != raw) {                                // debounce
    raw = b;
    cnt = 0;
    return;
  }
  if(cnt < KEY_DEBOUNCE) {
    cnt++;
    return;
  }
  if(b != stable) {                             // state has changed
    stable = b;
    held = 0;
    if(!b && !done) KEY_event = KEY_SHORT;      // released before long press
    done = 0;
  }
  else if(b && !done && ++held >= KEY_LONG_PRESS) {
    KEY_event = KEY_LONG;                       // held long enough
    done = 1;
  }
}

// Get the last event of the switch and clear it
static uint8_t KEY_get(void) {
  uint8_t k;
  INT_ATOMIC_BLOCK { k = KEY_event; KEY_event = KEY_NONE; }
  return k;
}

// Check if the handle was moved and clear the flag
static uint8_t KEY_handleMoved(void) {
  uint8_t m;
  INT_ATOMIC_BLOCK { m = KEY_moved; KEY_moved = 0; }
  return m;
}

// Get the detents the encoder was turned (positive: clockwise)
static int8_t ENC_get(void) {
  int8_t d;
  INT_ATOMIC_BLOCK { d = ROT_get(); }
  return SET.reverse ? -d : d;
}

// ===================================================================================
// Helpers
// ===================================================================================

// Reset the watchdog if the heater control is running
static void service(void) {
  if(HTR_alive()) WDT_reset();
}

// Draw a screen
static void show(void (*draw)(void)) {
  service();
  OLED_render(draw);
}

// Beep (if the buzzer is enabled)
static void beep(void) {
  if(SET.beep) BUZ_beep();
}

// Change a value with the encoder within min..max
static uint16_t change(uint16_t v, int16_t d, uint16_t min, uint16_t max) {
  int16_t n = (int16_t)v + d;
  return n < (int16_t)min ? min : (n > (int16_t)max ? max : (uint16_t)n);
}

// ===================================================================================
// Menus and Input Screens
// ===================================================================================
static const char MENU_SETUP[]   PROGMEM = "Setup Menu\0Tip Settings\0Temp Settings\0"
                                           "Timer Settings\0Control Type\0Buzzer\0"
                                           "Screen Flip\0Encoder Reverse\0Information\0Return";
static const char MENU_TIP[]     PROGMEM = "Tip:\0Change Tip\0Calibrate Tip\0Rename Tip\0"
                                           "Delete Tip\0Add new Tip\0Return";
static const char MENU_TEMP[]    PROGMEM = "Temp Settings\0Default Temp\0Sleep Temp\0"
                                           "Boost Temp\0Return";
static const char MENU_TIMER[]   PROGMEM = "Timer Settings\0Sleep Timer\0Off Timer\0"
                                           "Boost Timer\0Return";
static const char MENU_CONTROL[] PROGMEM = "Control Type\0Direct\0PID";
static const char MENU_BUZZER[]  PROGMEM = "Buzzer\0Disable\0Enable";
static const char MENU_FLIP[]    PROGMEM = "Screen Flip\0Disable\0Enable";
static const char MENU_REVERSE[] PROGMEM = "Encoder Reverse\0Disable\0Enable";
static const char MENU_STORE[]   PROGMEM = "Store Settings?\0No\0Yes";
static const char MENU_SURE[]    PROGMEM = "Are you sure?\0No\0Yes";
static const char MENU_SELECT[]  PROGMEM = "Select Tip";
static const char MSG_DELETE[]   PROGMEM = "Warning\0You cannot\0delete your\0last tip!";
static const char MSG_MAXTIP[]   PROGMEM = "Warning\0You reached the\0maximum number\0of tips!";
static const char MSG_CALERR[]   PROGMEM = "Warning\0The values are\0not plausible,\0not stored!";
static const char UNIT_DEGREE[]  PROGMEM = OLED_SYM_DEGREE "C";
static const char UNIT_MINUTES[] PROGMEM = "min";
static const char UNIT_SECONDS[] PROGMEM = "s";

// Menu: select one of count items, returns the selected item
static uint8_t menu(const char* text, uint8_t count, uint8_t sel) {
  int8_t d;
  UI_menu.text  = text;
  UI_menu.count = count;
  UI_menu.sel   = sel;
  UI_menu.top   = 0;
  UI_menuScroll();
  KEY_get();
  while(KEY_get() != KEY_SHORT) {
    d = ENC_get();
    if(d) {
      UI_menu.sel = change(UI_menu.sel, d, 0, count - 1);
      UI_menuScroll();
    }
    show(UI_drawMenu);
  }
  UI_menu.extra = 0;
  UI_menu.names = 0;
  beep();
  return UI_menu.sel;
}

// Input of a value between min and max (0: off, if min is 0)
static uint16_t input(const char* title, const char* unit, uint16_t value,
                      uint16_t min, uint16_t max, uint8_t step) {
  int8_t d;
  UI_input.title   = title;
  UI_input.unit    = unit;
  UI_input.value   = value;
  UI_input.zeroOff = !min;
  KEY_get();
  while(KEY_get() != KEY_SHORT) {
    d = ENC_get();
    if(d) UI_input.value = change(UI_input.value, d * step, min, max);
    show(UI_drawInput);
  }
  beep();
  return UI_input.value;
}

// Message: show until the switch is pressed
static void message(const char* text) {
  UI_msg = text;
  KEY_get();
  while(KEY_get() != KEY_SHORT) show(UI_drawMessage);
  beep();
}

// ===================================================================================
// Tip Settings
// ===================================================================================

// Select the current tip from the list
static void selectTip(void) {
  UI_menu.names = SET.name;
  SET.tip = menu(MENU_SELECT, SET.tips, SET.tip);
  HTR_setCal(SET.cal[SET.tip]);
}

// Enter a new name for the current tip (characters ' ' .. '_')
static void renameTip(void) {
  uint8_t i, end = 0;
  int16_t c;
  for(i = 0; i < UI_NAMELEN - 1; i++) {
    c = SET.name[SET.tip][i];
    if(!c) end = 1;                             // after the end: spaces
    if(end) c = ' ';
    if(c >= 'a' && c <= 'z') c -= 32;           // lower case -> upper case
    if(c < ' ' || c > '_') c = 'A';
    UI_name.name[i] = c;
  }
  UI_name.name[UI_NAMELEN - 1] = 0;
  for(UI_name.pos = 0; UI_name.pos < UI_NAMELEN - 1; UI_name.pos++) {
    KEY_get();
    while(KEY_get() != KEY_SHORT) {
      c = UI_name.name[UI_name.pos] + ENC_get();
      while(c > '_') c -= 64;                   // wrap around
      while(c < ' ') c += 64;
      UI_name.name[UI_name.pos] = c;
      show(UI_drawName);
    }
    beep();
  }
  for(i = UI_NAMELEN - 2; i && UI_name.name[i] == ' '; i--)
    UI_name.name[i] = 0;                        // remove trailing spaces
  memcpy(SET.name[SET.tip], UI_name.name, UI_NAMELEN);
}

// Calibrate the current tip at the ADC values 200, 280 and 360
static void calibrateTip(void) {
  uint16_t cal[4], target;
  uint8_t  beeped;
  for(UI_cal.step = 0; UI_cal.step < 3; UI_cal.step++) {
    target = SET.cal[SET.tip][UI_cal.step];     // temperature at this ADC value
    HTR_set(target);
    UI_cal.adcTarget = 200 + UI_cal.step * 80;
    UI_cal.value = target;
    beeped = 0;
    KEY_get();
    while(KEY_get() != KEY_SHORT) {
      UI_cal.value = change(UI_cal.value, ENC_get(), 100, 500);
      UI_cal.adc   = HTR_raw();
      UI_cal.ready = !HTR_noTip() && abs16((int16_t)(HTR_temp() - target)) < TEMP_READY;
      if(UI_cal.ready && !beeped) {
        beep();                                 // beep once when ready
        beeped = 1;
      }
      show(UI_drawCal);
    }
    cal[UI_cal.step] = UI_cal.value;
    beep();
  }
  HTR_set(0);
  HTR_suspend();                                // chip temperature (as in v1.9)
  cal[3] = ADC_read_TEMP();
  HTR_resume();
  if(cal[0] + 10 < cal[1] && cal[1] + 10 < cal[2]) {
    if(menu(MENU_STORE, 2, 0)) {
      memcpy(SET.cal[SET.tip], cal, sizeof(cal));
      HTR_setCal(cal);
    }
  }
  else message(MSG_CALERR);
}

// Delete the current tip
static void deleteTip(void) {
  uint8_t i;
  if(SET.tips == 1) message(MSG_DELETE);
  else if(menu(MENU_SURE, 2, 0)) {
    for(i = SET.tip; i < SET.tips - 1; i++) {
      memcpy(SET.name[i], SET.name[i + 1], UI_NAMELEN);
      memcpy(SET.cal[i],  SET.cal[i + 1],  sizeof(SET.cal[0]));
    }
    SET.tips--;
    if(SET.tip >= SET.tips) SET.tip = SET.tips - 1;
    HTR_setCal(SET.cal[SET.tip]);
  }
}

// Add a new tip with default calibration
static void addTip(void) {
  if(SET.tips >= TIP_MAX) {
    message(MSG_MAXTIP);
    return;
  }
  SET.tip = SET.tips++;
  memset(SET.name[SET.tip], 0, UI_NAMELEN);     // name: "TIPn"
  strcpy_P(SET.name[SET.tip], PSTR("TIP"));
  utoa(SET.tips, SET.name[SET.tip] + 3, 10);
  SET_defaultCal(SET.tip);
  renameTip();
  HTR_setCal(SET.cal[SET.tip]);
}

// Tip settings menu
static void tipMenu(void) {
  uint8_t sel = 0;
  while(1) {
    UI_menu.extra = SET.name[SET.tip];
    sel = menu(MENU_TIP, 6, sel);
    switch(sel) {
      case 0:  selectTip();    break;
      case 1:  calibrateTip(); break;
      case 2:  renameTip();    break;
      case 3:  deleteTip();    break;
      case 4:  addTip();       break;
      default: return;
    }
  }
}

// ===================================================================================
// Setup Menu
// ===================================================================================

// Temperature settings menu
static void tempMenu(void) {
  uint8_t sel = 0;
  while(1) {
    sel = menu(MENU_TEMP, 4, sel);
    switch(sel) {
      case 0:  SET.defTemp   = input(PSTR("Default Temp"), UNIT_DEGREE, SET.defTemp,
                                     TEMP_MIN, TEMP_MAX, TEMP_STEP); break;
      case 1:  SET.sleepTemp = input(PSTR("Sleep Temp"), UNIT_DEGREE, SET.sleepTemp,
                                     20, 200, 10); break;
      case 2:  SET.boostTemp = input(PSTR("Boost Temp"), UNIT_DEGREE, SET.boostTemp,
                                     10, 100, 10); break;
      default: return;
    }
  }
}

// Timer settings menu
static void timerMenu(void) {
  uint8_t sel = 0;
  while(1) {
    sel = menu(MENU_TIMER, 4, sel);
    switch(sel) {
      case 0:  SET.sleepTime = input(PSTR("Sleep Timer"), UNIT_MINUTES, SET.sleepTime,
                                     0, 30, 1); break;
      case 1:  SET.offTime   = input(PSTR("Off Timer"), UNIT_MINUTES, SET.offTime,
                                     0, 60, 5); break;
      case 2:  SET.boostTime = input(PSTR("Boost Timer"), UNIT_SECONDS, SET.boostTime,
                                     0, 180, 10); break;
      default: return;
    }
  }
}

// Information screen (voltages and chip temperature are measured every second)
static void info(void) {
  uint16_t last = MIL_read() - 1000;
  KEY_get();
  while(KEY_get() != KEY_SHORT) {
    if((uint16_t)(MIL_read() - last) >= 1000) {
      last = MIL_read();
      HTR_suspend();                            // the ADC is needed here
      VCC = ADC_read_VDD();
      UI_info.chip = ADC_read_TEMP();
      HTR_resume();
      UI_info.vcc = VCC;
    }
    UI_info.vin = HTR_vin(VCC);
    UI_info.adc = HTR_raw();
    show(UI_drawInfo);
  }
  beep();
}

// Setup menu (heater off)
static void setup(void) {
  uint8_t sel = 0;
  HTR_set(0);
  while(1) {
    sel = menu(MENU_SETUP, 9, sel);
    switch(sel) {
      case 0:  tipMenu();   break;
      case 1:  tempMenu();  break;
      case 2:  timerMenu(); break;
      case 3:  SET.pid     = menu(MENU_CONTROL, 2, SET.pid);
               HTR_setPID(SET.pid); break;
      case 4:  SET.beep    = menu(MENU_BUZZER,  2, SET.beep);    break;
      case 5:  SET.flip    = menu(MENU_FLIP,    2, SET.flip);
               OLED_flip(SET.flip); break;
      case 6:  SET.reverse = menu(MENU_REVERSE, 2, SET.reverse); break;
      case 7:  info();      break;
      default: SET_save();  return;
    }
  }
}

// ===================================================================================
// Main Function
// ===================================================================================
int main(void) {
  uint16_t set, target, temp, shown = 0;
  uint32_t now, lastAct, boostStart = 0;
  uint16_t idle;
  uint8_t  sleep = 0, off = 0, boost = 0, tip, armed = 1, act, k, i;
  int8_t   d;

  // Setup
  WDT_stop();                                   // in case of a watchdog reset
  HTR_init();                                   // heater off, prepare control
  SET_load();                                   // load settings from the EEPROM
  BUZ_init();                                   // init buzzer
  ROT_init();                                   // init rotary encoder and switch
  PIN_input(PIN_SWITCH);                        // vibration switch (external pull-up)
  VCC = ADC_read_VDD();                         // supply voltage of the MCU
  HTR_setCal(SET.cal[SET.tip]);                 // calibration of the current tip
  HTR_setPID(SET.pid);                          // control type
  MIL_init();                                   // start system tick
  INT_enable();                                 // start control cycles
  OLED_init();                                  // init OLED
  OLED_flip(SET.flip);                          // screen orientation
  for(i = 0; i < 6; ) if(HTR_alive()) i++;      // wait for the tip detection
  WDT_start();                                  // start watchdog
  tip = !HTR_noTip();
  set = SET.defTemp;
  lastAct = MIL_read32();
  beep(); beep();

  // Loop
  while(1) {
    now = MIL_read32();
    act = KEY_handleMoved();

    // Encoder: change temperature
    d = ENC_get();
    if(d) {
      set = change(set, d * TEMP_STEP, TEMP_MIN, TEMP_MAX);
      act = 1;
    }

    // Switch: boost mode (short) or setup menu (long)
    k = KEY_get();
    if(k == KEY_LONG) {
      beep();
      setup();
      boost = 0;
      armed = 1;
      act = 1;
      now = MIL_read32();                       // the menu took some time
    }
    else if(k == KEY_SHORT) {
      beep();
      if(!sleep && !off) {                      // in sleep/off mode: only wake up
        boost = !boost;
        boostStart = now;
        if(!boost) armed = 1;
      }
      act = 1;
    }

    // Activity: wake up and restart the timers
    if(act) {
      if(sleep || off) {
        beep();
        armed = 1;
      }
      sleep = 0;
      off = 0;
      lastAct = now;
    }

    // Timers: sleep, off and end of boost
    idle = (now - lastAct) / 60000;             // minutes without activity
    if(!sleep && SET.sleepTime && idle >= SET.sleepTime) { sleep = 1; beep(); }
    if(!off   && SET.offTime   && idle >= SET.offTime)   { off   = 1; beep(); }
    if(boost && SET.boostTime && (now - boostStart) >= SET.boostTime * 1000UL) {
      boost = 0;
      armed = 1;
      beep();
    }
    if(sleep || off) boost = 0;

    // Tip removed or inserted
    if(HTR_noTip()) tip = 0;
    else if(!tip) {                             // tip was just inserted
      HTR_set(0);
      beep();
      selectTip();
      SET_save();
      tip = 1;
      armed = 1;
      lastAct = now = MIL_read32();             // the menu took some time
    }

    // Set heater target
    if(off)        target = 0;
    else if(sleep) target = SET.sleepTemp;
    else if(boost) target = set + SET.boostTemp;
    else           target = set;
    if(target > TEMP_LIMIT) target = TEMP_LIMIT;
    HTR_set(target);

    // Temperature shown: stays at the target while it is close to it
    temp = HTR_temp();
    if(shown != target || abs16((int16_t)(shown - temp)) > 5) shown = temp;
    if(abs16((int16_t)(shown - target)) <= 1) shown = target;

    // Status, beep when the working temperature is reached
    if(!tip) UI_main.status = UI_ERROR;
    else if(off)   UI_main.status = UI_OFF;
    else if(sleep) UI_main.status = UI_SLEEP;
    else if(boost) UI_main.status = UI_BOOST;
    else if(abs16((int16_t)(temp - target)) < TEMP_READY) {
      UI_main.status = UI_WORKY;
      if(armed) beep();
      armed = 0;
    }
    else UI_main.status = (HTR_power() > 29) ? UI_HEAT : UI_HOLD;

    // Draw main screen
    UI_main.target = target;
    UI_main.temp   = shown;
    UI_main.power  = HTR_power();
    UI_main.vin    = HTR_vin(VCC);
    UI_main.tip    = SET.name[SET.tip];
    show(UI_drawMain);
  }
}
