// ===================================================================================
// User Interface: Screens of the Soldering Station                           * v1.0 *
// ===================================================================================
//
// The screens are drawn with OLED_render(UI_draw...). Each drawing function takes its
// content from the corresponding global structure below, which the main program
// fills before drawing.
//
// Screens available:
// ------------------
// UI_drawMain()            main screen: setpoint, status, big tip temperature, tip
//                          name, heater power and supply voltage
// UI_drawMenu()            menu with title bar and up to five visible items
// UI_drawInput()           input of a value with big digits
// UI_drawName()            input of a tip name, character by character
// UI_drawCal()             calibration step: ADC value, state, measured temperature
// UI_drawInfo()            information: firmware, voltages, chip temperature
// UI_drawMessage()         message with title and up to three lines
//
// Texts in flash with several parts (title, items, lines) are stored one after the
// other, each part terminated with \0, e.g. "Title\0Item 1\0Item 2".
//
// 2026 by Stefan Wagner:   https://github.com/wagiminator

#pragma once

#ifdef __cplusplus
extern "C" {
#endif

#include "system.h"
#include "oled.h"

#define VERSION         "v2.0"          // firmware version (information screen)
#define UI_NAMELEN      6               // length of a tip name including \0

// Status shown on the main screen
enum { UI_HOLD, UI_HEAT, UI_WORKY, UI_BOOST, UI_SLEEP, UI_OFF, UI_ERROR };

// Main screen
typedef struct {
  uint16_t target;                      // setpoint in degrees (0: off)
  uint16_t temp;                        // tip temperature in degrees
  uint8_t  status;                      // UI_HOLD .. UI_ERROR
  uint8_t  power;                       // heater power in percent
  uint16_t vin;                         // supply voltage in mV
  const char* tip;                      // name of the current tip
} UI_main_t;

// Menu
typedef struct {
  const char* text;                     // flash: title, then the items
  const char* extra;                    // RAM: text added to the title (or 0)
  char (*names)[UI_NAMELEN];            // RAM: names as items instead of text (or 0)
  uint8_t  count;                       // number of items
  uint8_t  sel;                         // selected item
  uint8_t  top;                         // first visible item
} UI_menu_t;

// Input of a value
typedef struct {
  const char* title;                    // flash: title
  const char* unit;                     // flash: unit
  uint16_t value;                       // current value (0 with zeroOff: "OFF")
  uint8_t  zeroOff;                     // 1: value 0 means "off"
} UI_input_t;

// Input of a name
typedef struct {
  char     name[UI_NAMELEN];            // name
  uint8_t  pos;                         // position of the character to change
} UI_name_t;

// Calibration step
typedef struct {
  uint8_t  step;                        // step 0..2
  uint16_t adc;                         // ADC value now
  uint16_t adcTarget;                   // ADC value of the step
  uint8_t  ready;                       // 1: temperature has settled
  uint16_t value;                       // measured temperature entered by the user
} UI_cal_t;

// Information
typedef struct {
  uint16_t vin;                         // supply voltage in mV
  uint16_t vcc;                         // MCU supply voltage in mV
  int16_t  chip;                        // chip temperature in degrees
  uint16_t adc;                         // ADC value of the tip
} UI_info_t;

extern UI_main_t  UI_main;
extern UI_menu_t  UI_menu;
extern UI_input_t UI_input;
extern UI_name_t  UI_name;
extern UI_cal_t   UI_cal;
extern UI_info_t  UI_info;
extern const char* UI_msg;              // flash: title and up to three lines

// Helpers
const char* UI_part(const char* text, uint8_t n); // part n of a text in flash
void UI_menuScroll(void);               // keep the selected item visible

// Screens
void UI_drawMain(void);
void UI_drawMenu(void);
void UI_drawInput(void);
void UI_drawName(void);
void UI_drawCal(void);
void UI_drawInfo(void);
void UI_drawMessage(void);

#ifdef __cplusplus
};
#endif
