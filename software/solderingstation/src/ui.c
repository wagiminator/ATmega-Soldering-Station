// ===================================================================================
// User Interface: Screens of the Soldering Station                           * v1.0 *
// ===================================================================================
// 2026 by Stefan Wagner:   https://github.com/wagiminator

#include <string.h>
#include <stdlib.h>
#include "ui.h"

UI_main_t  UI_main;
UI_menu_t  UI_menu;
UI_input_t UI_input;
UI_name_t  UI_name;
UI_cal_t   UI_cal;
UI_info_t  UI_info;
const char* UI_msg;

#define UI_LINES        5               // visible menu items
#define UI_DEG_C        OLED_SYM_DEGREE "C"

// ===================================================================================
// Helpers
// ===================================================================================

// Part n of a text in flash (parts are separated by \0)
const char* UI_part(const char* text, uint8_t n) {
  while(n--) text += strlen_P(text) + 1;
  return text;
}

// Width of a string in flash in pixels
static uint8_t UI_width_P(const char* s) {
  uint8_t n = strlen_P(s);
  return n ? n * 6 - 1 : 0;
}

// Draw a string in flash centered between x0 and x1
static void UI_center_P(int16_t x0, int16_t x1, int16_t y, const char* s, uint8_t c) {
  OLED_text_P(x0 + ((x1 - x0 + 1) - UI_width_P(s)) / 2, y, s, c);
}

// Draw a string from RAM right-aligned to x1
static void UI_right(int16_t x1, int16_t y, const char* s, uint8_t c) {
  OLED_text(x1 + 1 - OLED_textWidth(s), y, s, c);
}

// Title bar with text from flash and optional text from RAM
static void UI_title(const char* title, const char* extra) {
  int16_t w = UI_width_P(title) + (extra ? OLED_textWidth(extra) + 6 : 0);
  int16_t x = (OLED_WIDTH - w) / 2;
  OLED_fillRect(0, 0, OLED_WIDTH, 11, 1);
  x = OLED_text_P(x, 2, title, 0);
  if(extra) OLED_text(x + 6, 2, extra, 0);
}

// Label: text from flash, inverted in a box with rounded corners at (x,y)
static int16_t UI_label(int16_t x, int16_t y, const char* s) {
  int16_t w = UI_width_P(s) + 6;
  OLED_fillRoundRect(x, y, w, 10, 2, 1);
  OLED_text_P(x + 3, y + 1, s, 0);
  return w;
}

// Convert value into a string with a decimal point, e.g. 19234 -> "19.2" (dec = 1)
// or "19.23" (dec = 2), the value is rounded
static char* UI_fixed(char* buf, uint16_t mv, uint8_t dec) {
  uint16_t div = (dec == 1) ? 100 : 10;
  uint16_t v   = ((uint32_t)mv + div / 2) / div;
  uint8_t  n;
  utoa(v / (dec == 1 ? 10 : 100), buf, 10);
  n = strlen(buf);
  buf[n++] = '.';
  v %= (dec == 1) ? 10 : 100;
  if(dec == 2) buf[n++] = '0' + v / 10;
  buf[n++] = '0' + v % 10;
  buf[n] = 0;
  return buf;
}

// Keep the selected menu item visible
void UI_menuScroll(void) {
  if(UI_menu.sel < UI_menu.top) UI_menu.top = UI_menu.sel;
  if(UI_menu.sel >= UI_menu.top + UI_LINES) UI_menu.top = UI_menu.sel - UI_LINES + 1;
}

// ===================================================================================
// Main Screen
// ===================================================================================
static const char UI_ST_HOLD[]  PROGMEM = "HOLD";
static const char UI_ST_HEAT[]  PROGMEM = "HEAT";
static const char UI_ST_WORKY[] PROGMEM = "WORKY";
static const char UI_ST_BOOST[] PROGMEM = "BOOST";
static const char UI_ST_SLEEP[] PROGMEM = "SLEEP";
static const char UI_ST_OFF[]   PROGMEM = "OFF";
static const char UI_ST_ERROR[] PROGMEM = "ERROR";
static PGM_P const UI_STATUS[] PROGMEM = {
  UI_ST_HOLD, UI_ST_HEAT, UI_ST_WORKY, UI_ST_BOOST, UI_ST_SLEEP, UI_ST_OFF, UI_ST_ERROR
};

void UI_drawMain(void) {
  char buf[8];
  const char* s;
  int16_t x;

  // Setpoint and status
  x = OLED_text_P(0, 1, PSTR("SET "), 1);
  if(UI_main.target) {
    utoa(UI_main.target, buf, 10);
    x = OLED_text(x, 1, buf, 1);
    OLED_text_P(x, 1, PSTR(UI_DEG_C), 1);
  }
  else OLED_text_P(x, 1, UI_ST_OFF, 1);
  s = (PGM_P)pgm_read_word(&UI_STATUS[UI_main.status]);
  UI_label(OLED_WIDTH - UI_width_P(s) - 6, 0, s);

  // Tip temperature with big digits (or message)
  if(UI_main.status == UI_ERROR) {
    OLED_textScale_P(29, 23, PSTR("NO TIP"), 2, 1);
  }
  else {
    x = OLED_number(28, 16, UI_main.temp > 999 ? 999 : UI_main.temp, 3, 1);
    OLED_textScale_P(x + 1, 16, PSTR(UI_DEG_C), 2, 1);
  }

  // Tip name, heater power bar and supply voltage
  OLED_text(0, 56, UI_main.tip, 1);
  OLED_rect(36, 56, 56, 8, 1);
  OLED_fillRect(38, 58, (uint16_t)UI_main.power * 52 / 100, 4, 1);
  x = OLED_textWidth(UI_fixed(buf, UI_main.vin, 1));
  OLED_text(OLED_WIDTH - 6 - x, 56, buf, 1);
  OLED_char(OLED_WIDTH - 5, 56, 'V', 1);
}

// ===================================================================================
// Menu
// ===================================================================================
void UI_drawMenu(void) {
  uint8_t i, idx;
  int16_t y;

  UI_title(UI_menu.text, UI_menu.extra);
  for(i = 0; i < UI_LINES; i++) {
    idx = UI_menu.top + i;
    if(idx >= UI_menu.count) break;
    y = 13 + i * 10;
    if(idx == UI_menu.sel) OLED_fillRoundRect(0, y - 1, 120, 10, 2, 1);
    if(UI_menu.names) OLED_text(6, y, UI_menu.names[idx], idx != UI_menu.sel);
    else OLED_text_P(6, y, UI_part(UI_menu.text, idx + 1), idx != UI_menu.sel);
  }
  if(UI_menu.top) OLED_char(122, 13, OLED_SYM_UP[0], 1);
  if(UI_menu.top + UI_LINES < UI_menu.count) OLED_char(122, 53, OLED_SYM_DOWN[0], 1);
}

// ===================================================================================
// Input of a Value
// ===================================================================================
void UI_drawInput(void) {
  uint16_t v = UI_input.value;
  uint8_t  digits;
  int16_t  x;

  UI_title(UI_input.title, 0);
  if(UI_input.zeroOff && !v) {
    OLED_textScale_P(47, 26, UI_ST_OFF, 2, 1);
    return;
  }
  digits = (v >= 100) ? 3 : ((v >= 10) ? 2 : 1);
  x = (OLED_WIDTH - digits * 16 - UI_width_P(UI_input.unit) - 1) / 2;
  x = OLED_number(x, 20, v, digits, 1);
  OLED_text_P(x, 44, UI_input.unit, 1);
}

// ===================================================================================
// Input of a Tip Name
// ===================================================================================
void UI_drawName(void) {
  uint8_t i;
  int16_t x;

  UI_title(PSTR("Tip Name"), 0);
  for(i = 0; i < UI_NAMELEN - 1; i++) {
    x = 26 + i * 16;
    if(i == UI_name.pos) OLED_fillRoundRect(x - 2, 19, 14, 20, 2, 1);
    else OLED_hline(x - 1, 40, 12, 1);
    OLED_charScale(x, 21, UI_name.name[i], 2, i != UI_name.pos);
  }
  UI_center_P(0, OLED_WIDTH - 1, 54, PSTR("Turn, press: next"), 1);
}

// ===================================================================================
// Calibration
// ===================================================================================
void UI_drawCal(void) {
  char buf[8];
  int16_t x;

  buf[0] = '1' + UI_cal.step; buf[1] = '/'; buf[2] = '3'; buf[3] = 0;
  UI_title(PSTR("Calibration"), buf);

  x = OLED_text_P(0, 14, PSTR("ADC "), 1);
  x = OLED_text(x, 14, utoa(UI_cal.adc, buf, 10), 1);
  x = OLED_text_P(x, 14, PSTR(" / "), 1);
  OLED_text(x, 14, utoa(UI_cal.adcTarget, buf, 10), 1);
  if(UI_cal.ready) {
    UI_label(OLED_WIDTH - 21, 13, PSTR("OK"));
    OLED_text_P(0, 25, PSTR("Measured"), 1);
    OLED_text_P(0, 35, PSTR("temp:"), 1);
  }
  else {
    UI_label(OLED_WIDTH - 27, 13, PSTR("WAIT"));
    OLED_text_P(0, 25, PSTR("Heating,"), 1);
    OLED_text_P(0, 35, PSTR("wait..."), 1);
  }
  x = OLED_number(54, 31, UI_cal.value, 3, 1);
  OLED_text_P(x, 55, PSTR(UI_DEG_C), 1);
}

// ===================================================================================
// Information
// ===================================================================================
void UI_drawInfo(void) {
  char buf[8];

  UI_title(PSTR("Information"), 0);
  OLED_text_P(0, 14, PSTR("Firmware"), 1);
  OLED_text_P(OLED_WIDTH - UI_width_P(PSTR(VERSION)), 14, PSTR(VERSION), 1);

  OLED_text_P(0, 24, PSTR("Supply"), 1);
  UI_right(OLED_WIDTH - 13, 24, UI_fixed(buf, UI_info.vin, 1), 1);
  OLED_char(OLED_WIDTH - 5, 24, 'V', 1);

  OLED_text_P(0, 34, PSTR("MCU Vcc"), 1);
  UI_right(OLED_WIDTH - 13, 34, UI_fixed(buf, UI_info.vcc, 2), 1);
  OLED_char(OLED_WIDTH - 5, 34, 'V', 1);

  OLED_text_P(0, 44, PSTR("Chip temp"), 1);
  itoa(UI_info.chip, buf, 10);
  UI_right(OLED_WIDTH - 13, 44, buf, 1);
  OLED_text_P(OLED_WIDTH - 11, 44, PSTR(UI_DEG_C), 1);

  OLED_text_P(0, 54, PSTR("Tip ADC"), 1);
  UI_right(OLED_WIDTH - 1, 54, utoa(UI_info.adc, buf, 10), 1);
}

// ===================================================================================
// Message
// ===================================================================================
void UI_drawMessage(void) {
  uint8_t i;
  UI_title(UI_msg, 0);
  for(i = 1; i <= 3; i++) UI_center_P(0, OLED_WIDTH - 1, 6 + i * 10, UI_part(UI_msg, i), 1);
  UI_label(54, 53, PSTR("OK"));
}
