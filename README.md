## !!! Warning: the version with "t" is the test version, there may be stability problems! Not recommended for production environments
## !!! 警告：带有“t”的是测试版本，可能存在稳定性问题！不建议用于生产环境

# 1. Overview
The current firmware v2.0 (a complete rewrite, see [chapter 2](#2-firmware-v20)) is in [software/solderingstation](https://github.com/wagiminator/ATmega-Soldering-Station/tree/master/software/solderingstation). The features of the UI upgrade by createskyblue are listed further below.

T12 焊台控制器功能介绍
T12 Quick Heating Soldering Station featuring
- 烙铁头温度实时监测
- Temperature measurement of the tip
- PID温度控制
- Direct or PID control of the heater
- 可以通过编码器进行控制温度
- Temperature control via rotary encoder
- 短按编码器进入短时升温模式
- Boost mode by short pressing rotary encoder switch
- 长按编码器进入主菜单
- Setup menu by long pressing rotary encoder switch
- 手柄震动检测（需要手柄含有震动传感器）
- Handle movement detection (by checking ball switch)
- 手柄连接检测（通过判断烙铁头温度是否能够被读取来实现）
- Iron unconnected detection (by idenfying invalid temperature readings)
- 定时器设定 - 随眠，关机时间
- Time driven sleep/power off mode if iron is unused (movement detection)
- 可以测量主控芯片电压以及温度
- Measurement of input voltage, Vcc and ATmega's internal temperature
- 在OLED上实现信息显示
- Information display on OLED
- 支持无源蜂鸣器
- Buzzer
- 允许设置不同烙铁头的温度校准值
- Calibrating and managing different soldering tips
- 设置被保存在EEPROM，掉电不丢失
- Storing user settings into the EEPROM
- 允许热插拔烙铁头，并弹出烙铁头配置选择菜单
- Tip change detection
- Support for N-Channel and P-Channel MOSFETs

## =========UI upgraded version =========

- 芯片过热以及低电压报警
- Chip overheating and low voltage alarm
- 更好的实时温度条以及实时功率条
- Better real-time temperature bar and real-time power bar
- 拥有过渡动画
- Have transition animation
- 内置屏幕保护程序
- Built in screen saver
- 屏幕翻转设置
- Screen flip settings
- 内置英文、中文语言包
- Built in English and Chinese language pack
- 开机密码设置
- System Password
- 允许设置旋钮方向
- Knob direction setting menu
- 内嵌看门狗，宕机自动重启
- Watchdog timer automatic reset the MCU

## V1.8t7 New features:

- EEPROM可用性检查机制
- EEPROM availability check

- 允许保存最大30个烙铁头的配置
- Tip change detection30 preservable soldering tip configurations

- 9段温度曲线拟合
- 9 segments of temperature curve fitting

## Links:
- Project Video: https://youtu.be/I9ATDxvQ1Bc
- Video from John Glavinos (electronics4all): https://youtu.be/4YDcWfOQmz4
- Video from LHW-createskyblue (UI-v1.6L): https://b23.tv/LiOe54
- T245 version with P-channel MOSFET by TaaraLabs: https://taaralabs.eu/atmega-t245/

# 2. Firmware v2.0
The firmware in [software/solderingstation](https://github.com/wagiminator/ATmega-Soldering-Station/tree/master/software/solderingstation) is a complete rewrite of the original Arduino firmware v1.9 in plain C for avr-gcc, without Arduino libraries. It has the same functions and keeps the settings and tip calibrations of v1.9, but controls the heater in fixed, interrupt-driven cycles. The UI upgrade by createskyblue in [software/UI_upgrade_by_createskyblue](https://github.com/wagiminator/ATmega-Soldering-Station/tree/master/software/UI_upgrade_by_createskyblue) is an alternative firmware and remains unchanged.

## Features
- Temperature measurement of the tip with a three-point calibration per tip.
- Direct (on/off) or PID control of the heater in fixed control cycles of 40ms, independent of the display and the menus.
- The thermocouple is measured 1ms after the heater has been switched off, with 16 samples, while the main program is stopped and the I2C lines are quiet.
- The heater is switched off by the timer hardware: if the control interrupt should ever stop, nothing switches the heater on any more, and the watchdog restarts the microcontroller.
- Temperature control with the rotary encoder, boost mode by a short press, setup menu by a long press.
- Sleep and off mode after a selectable time without movement of the handle (vibration switch), waking up by moving the handle, turning the encoder or pressing it.
- Detection of a missing tip (heater off) and of a newly inserted tip (the list of tips appears).
- Up to 8 tips with names and their own calibration: change, calibrate, rename, delete and add tips.
- Information screen with supply voltage, supply voltage of the microcontroller, chip temperature and ADC value of the tip.
- SSD1306 or SH1106 OLED, screen flip, encoder direction, buzzer on/off, N- or P-channel MOSFET.
- Settings and tips are stored in the EEPROM in the same layout as firmware v1.9, so they are kept when changing from v1.9 to v2.0 and back.
- 13.6KB of flash (v1.9 with the same compiler: 25.6KB) and about 550 bytes of RAM including the stack (no frame buffer).

![SolderingStation2_screens.png](https://raw.githubusercontent.com/wagiminator/ATmega-Soldering-Station/master/documentation/SolderingStation2_screens.png)

## Structure
The structure follows the [MCU Templates](https://github.com/wagiminator/MCU-Templates). The system, GPIO, I2C and OLED functions for the ATmega328P are taken from the [Tapuino](https://github.com/wagiminator/C64-Collection/tree/master/C64_Tapuino) firmware, the encoder functions from the [MCU-Templates Libraries](https://github.com/wagiminator/MCU-Templates/tree/main/Libraries).

|File|Content|
|:-|:-|
|config.h|central configuration: pins, hardware, heater control, temperatures, default settings|
|makefile|build and upload with avr-gcc and avrdude|
|platformio.ini / solderingstation.ino|build with PlatformIO or the Arduino IDE (MiniCore)|
|src/main.c|application: settings in the EEPROM, encoder and switch, menus, sleep/off/boost modes, tip detection|
|src/heater.c|control cycle: timer 1, ADC, temperature calculation, direct and PID control, tip detection|
|src/ui.c|screens: main screen, menus, value input, name input, calibration, information, messages|
|src/oled.c, src/i2c.c|SSD1306/SH1106 driver with page rendering (no frame buffer needed)|
|src/rotary.c|rotary encoder with state table|
|src/buzzer.c|tone generation with timer 0|
|src/system.c, src/system.h, src/gpio.h|system tick, delays, watchdog, EEPROM, GPIO and ADC functions|

## How the Firmware Works
**The measurement.** The thermocouple in the T12 tip and the heater share the same two wires. The thermocouple delivers only about 22 microvolts per degree, the OpAmp amplifies this by 201 (R8/R9). This works only while the heater is off: while it is on, the OpAmp output is saturated, and after switching it off the output needs some time to settle.

**The control cycle.** Timer 1 runs with 4us per tick in CTC mode (TOP = ICR1) and divides the time into cycles of 40ms. At the start of each cycle the heater is off. An interrupt at 0.1ms samples the supply voltage, waits until 1ms has passed since the start of the cycle, and samples the thermocouple 16 times (plus one sample that is discarded after the channel change), which takes 1.8ms. Then it calculates the temperature and the power and switches the heater on at once with a forced compare match (FOC1A). The timer hardware switches the heater off again at OCR1A, at the latest at the end of the cycle, so the heater is always off for at least 1ms before the next measurement. The heater can be on for up to 92.8% of a cycle. The control therefore runs at a constant rate of 25Hz, completely independent of what the main program is doing, and the power takes effect right after the measurement. The original firmware measured the temperature in the main loop between the display updates and smoothed it strongly, so the reaction of the control depended on the drawing time of the display.

**Quiet ADC.** The ADC input of the thermocouple (PC0) is right next to the I2C lines of the display (PC4, PC5). The measurement interrupt enables the interrupts again (ISR_NOBLOCK), so that the 1ms tick can run, but it stops the main program. The I2C hardware finishes the byte it is sending and then holds the clock line until the main program continues, so the lines are quiet while the ADC samples. The 1ms tick runs with disabled interrupts (MIL_NOBLOCK = 0) and can therefore never run twice at the same time.

**Temperature and calibration.** The sum of the 16 samples is the ADC value with four fractional bits. For the control it is only lightly filtered (average with the previous value), for the display it is smoothed with a time constant of about 0.6s, and the shown temperature stays at the setpoint as long as it is within one degree of it, like in the original firmware. The temperature is calculated linearly between the calibration points of the tip: 21°C at ADC value 0 and the stored temperatures at the ADC values 200, 280 and 360 (above 360 the last line is extended). For the calibration, the heater is regulated to the temperature that the current calibration assigns to ADC value 200, 280 and 360; the temperature measured with a tip thermometer is then entered as the new calibration point.

**Control.** In direct mode the heater gets full power while the temperature is more than 0.5 degrees below the setpoint, otherwise none. In PID mode the heater gets full power more than 20 degrees below the setpoint and no power more than 20 degrees above it; in between a PID controller with integer arithmetic calculates the power (temperatures in tenths of a degree, the integral is limited to the power range). A reading above 500°C for five cycles means that no tip is connected: the heater stays off until valid readings come again for nine cycles.

**Display.** A frame buffer for the 128x64 OLED would need half of the RAM. The display is therefore drawn page by page: the drawing function of a screen is called for each of the eight 8-pixel rows, and each row is sent via I2C (400kHz). The screens use a 5x8 font, a scaled version of it and 13x32 seven-segment digits for the temperature. The main screen is drawn about 25 times per second.

**Encoder, switch and handle.** Timer 2 generates a 1ms tick that reads the encoder with a state table (contact bounce cancels itself out), debounces the encoder switch (short event when released before 500ms, long event after 500ms) and checks the vibration switch of the handle for changes. Timer 0 generates the 4kHz tone for the passive buzzer, so the interrupts do not disturb it.

**Settings and safety.** The settings are stored in the EEPROM in the layout of firmware v1.9; only changed bytes are written. When loading, all values are checked, implausible settings are replaced by the defaults. The setpoint including boost is limited to 450°C. The watchdog (1s) is only reset when the control interrupt has run since the last check.

## Configuration
All settings that depend on the hardware or on personal preferences are collected in [config.h](https://github.com/wagiminator/ATmega-Soldering-Station/blob/master/software/solderingstation/config.h) next to the makefile. The values of the setup menu start with the defaults given there.

|Setting|Default|Description|
|:-|:-|:-|
|PIN_SENSOR, PIN_VIN|PC0, PC1|OpAmp output (thermocouple) and voltage divider (ADC pins)|
|PIN_HEATER|PB1|heater driver (must be OC1A = PB1)|
|PIN_BUZZER|PD5|passive buzzer (must be OC0B = PD5)|
|PIN_ENC_A, PIN_ENC_B, PIN_ENC_SW|PD7, PB0, PD6|rotary encoder and its switch|
|PIN_SWITCH|PB2|vibration switch in the handle|
|HEATER_NMOS|1|1: N-channel MOSFET with driver transistor (heater on = pin low), 0: P-channel MOSFET (heater on = pin high)|
|VIN_R1, VIN_R2|47, 10|voltage divider of the supply voltage (kOhm)|
|ROT_STEPS|4|state changes per detent of the encoder (4 or 2)|
|OLED_ADDR, OLED_SH1106|0x3C, 0|I2C address of the OLED, 1: SH1106 1.3" display|
|I2C_CLOCK|400000|I2C clock rate in Hz|
|HEATER_PERIOD|40|length of a control cycle in ms|
|HEATER_SETTLE|1000|time between switching off the heater and measuring (us)|
|HEATER_SAMPLES|16|ADC samples per measurement (4, 8, 16 or 32)|
|PID_KP, PID_KI, PID_KD|48, 2, 96|gains of the PID controller|
|PID_BAND|20|outside this band around the setpoint full power or off (degrees)|
|TEMP_MIN, TEMP_MAX, TEMP_STEP|150, 400, 10|range and step of the temperature setting (°C)|
|TEMP_LIMIT|450|highest setpoint including boost (°C)|
|TEMP_NOTIP|500|readings above this mean that no tip is connected (°C)|
|TEMP_READY|5|"WORKY" and beep within this difference to the setpoint (°C)|
|CAL_TEMP200, CAL_TEMP280, CAL_TEMP360|216, 308, 390|default calibration: temperatures at the ADC values 200, 280, 360|
|CAL_AMBIENT|21|temperature at ADC value 0|
|TIP_MAX, TIP_NAME|8, "BC1.5"|maximum number of tips, name of the first tip|
|DEF_TEMP, DEF_SLEEP_TEMP, DEF_BOOST_TEMP|320, 150, 50|default, sleep and boost temperature (°C)|
|DEF_SLEEP_TIME, DEF_OFF_TIME, DEF_BOOST_TIME|5, 15, 40|minutes until sleep and off, seconds of boost (0: never/unlimited)|
|DEF_PID, DEF_BEEP, DEF_FLIP, DEF_REVERSE|0, 1, 0, 0|control type (0: direct), buzzer, screen flip, encoder reverse|
|BEEP_FREQ, BEEP_TIME|4000, 60|beep frequency (Hz) and duration (ms)|
|KEY_LONG_PRESS|500|hold time of the encoder switch for the setup menu (ms)|
|MIL_NOBLOCK|0|must be 0 (see "Quiet ADC")|

# 3. Installing the Firmware
An AVR ISP programmer (e.g. USBasp or USBtinyISP) is required to flash the firmware. Suitable programmers to build yourself, such as the picoISP, the picoAVR or the USB ISP programmer sticks, can be found in the [AVR-Programmer](https://github.com/wagiminator/AVR-Programmer) repository, otherwise a cheap [USBasp](https://aliexpress.com/wholesale?SearchText=usbasp) does the job as well. Connect the programmer to the ICSP header of the board.

**Disconnect the power supply of the soldering station while flashing and let the programmer supply the board with 5V.** According to the schematic, the driver transistor Q1 only keeps the heater off while PB1 is driven by the microcontroller; during the reset (and thus during programming) the heater would be switched on. For the same reason, no bootloader should be used.

|File|Content|
|:-|:-|
|[solderingstation.hex](https://github.com/wagiminator/ATmega-Soldering-Station/raw/master/software/solderingstation/bin/solderingstation.hex)|firmware v2.0 for the ATmega328P with 16MHz crystal (without bootloader)|

The fuses are: low 0xFF (external 16MHz crystal), high 0xD7 (no bootloader, EEPROM is kept when flashing), extended 0xFC (brown-out detection at 4.3V, protects the EEPROM when the station is switched off). Compared to v1.9 (high 0xDB, extended 0xFD), EESAVE and the higher brown-out level are new. **Write the fuses first and then the firmware:** flashing erases the chip, and only with EESAVE set the settings and calibrations in the EEPROM survive this.

### Uploading in the Web Browser
The easiest way: open the [AVR ISP Programmer Web App](https://wagiminator.github.io/apps/avrisp/) in Chrome, Edge or Opera on a desktop computer. Nothing needs to be installed.
- Connect the programmer to the PC and to the board, click "Choose programmer" and select it.
- Click "Read chip info", then set the fuses to low 0xFF, high 0xD7, extended 0xFC and click "Write changed fuses".
- Open solderingstation.hex and click "Flash firmware".

### Uploading with the Python Tool avrprog
[avrprog.py](https://github.com/wagiminator/MCU-Flash-Tools/blob/main/avrprog.py) from the [MCU-Flash-Tools](https://github.com/wagiminator/MCU-Flash-Tools) is a small single-file tool for USBasp and USBtinyISP that detects the programmer and the chip automatically. Download it, install PyUSB (`pip install pyusb`) and run (fuses first, as the tool erases the chip before writing the fuses):
```
python3 avrprog.py -l 0xff -H 0xd7 -E 0xfc
python3 avrprog.py -f solderingstation.hex
```
Linux users need a udev rule for the programmer first, see the [avrprog description](https://github.com/wagiminator/MCU-Flash-Tools#avrprog).

### Uploading with avrdude
- Make sure you have installed [avrdude](https://github.com/avrdudes/avrdude).
- Open a terminal and navigate to the folder software/solderingstation/bin.
- Execute the following commands (if necessary replace "usbasp" with the programmer you use):
  ```
  avrdude -c usbasp -p m328p -U lfuse:w:0xff:m -U hfuse:w:0xd7:m -U efuse:w:0xfc:m
  avrdude -c usbasp -p m328p -U flash:w:solderingstation.hex
  ```

### Compiling and Uploading with the Makefile
- Install the toolchain: `sudo apt install build-essential gcc-avr avr-libc avrdude`
- Adjust config.h if necessary.
- Open a terminal in the folder software/solderingstation.
- Run `make fuses` once, then `make flash` (use `PROGRMR=...` for another programmer).

### Compiling and Uploading with the Arduino IDE
- Install [MiniCore](https://github.com/MCUdude/MiniCore).
- Open software/solderingstation/solderingstation.ino.
- Select board "ATmega328", clock "External 16 MHz", BOD "4.3V", EEPROM "EEPROM retained", bootloader "No bootloader" and the programmer "USBasp (MiniCore)".
- Run "Burn Bootloader" once to set the fuses, then "Upload Using Programmer".

### Compiling and Uploading with PlatformIO
- Open the folder software/solderingstation in PlatformIO.
- Run `pio run -t fuses` once to set the fuses, then `pio run -t upload`.

# 4. Operating Instructions
## Main Screen
The upper line shows the setpoint and the state of the station, the middle the temperature of the tip, the lower line the name of the tip, the heater power and the supply voltage.

|Action|Function|
|:-|:-|
|Turn the encoder|change the temperature (150 - 400°C in steps of 10 degrees)|
|Press briefly|boost mode on/off (default: 50 degrees more for 40 seconds); in sleep or off mode: wake up|
|Hold for 0.5s|setup menu (the heater is off in the menus)|
|Move the handle|wake up from sleep or off mode, restart the sleep timer|

|State|Meaning|
|:-|:-|
|HEAT|heating up (heater power above 30%)|
|HOLD|holding the temperature|
|WORKY|working temperature reached (within 5 degrees of the setpoint)|
|BOOST|boost mode|
|SLEEP|sleep mode: no movement for the sleep time, temperature lowered to the sleep temperature|
|OFF|off mode: no movement for the off time, heater off|
|ERROR|no tip connected (or the sensor is broken), heater off|

The buzzer beeps at power-up, when the working temperature is reached, when the boost mode ends, when the station goes to sleep or off and wakes up, when a tip is inserted and for every confirmation in the menus.

## Setup Menu
Turn the encoder to select, press to confirm, "Return" goes back. The settings are stored when leaving the setup menu.

|Menu|Function|
|:-|:-|
|Tip Settings|Change Tip, Calibrate Tip, Rename Tip, Delete Tip, Add new Tip (max. 8)|
|Temp Settings|Default Temp (start temperature), Sleep Temp, Boost Temp|
|Timer Settings|Sleep Timer (minutes), Off Timer (minutes), Boost Timer (seconds); 0 = OFF|
|Control Type|Direct (on/off) or PID|
|Buzzer|Disable/Enable|
|Screen Flip|rotate the display by 180 degrees|
|Encoder Reverse|reverse the direction of the encoder|
|Information|firmware version, supply voltage, MCU supply voltage, chip temperature, ADC value of the tip|

## Changing a Tip
When the tip is removed, the station shows "NO TIP" and switches the heater off. When a tip is inserted, the list of tips appears: select the tip with the encoder and press. New tips are added in Tip Settings -> Add new Tip; they get the default calibration and a name that can be changed (characters are selected with the encoder, a press goes to the next of the five characters).

## Calibrating a Tip
You need a tip thermometer. For best results, wait at least three minutes after switching on the soldering station before you start. Select Tip Settings -> Calibrate Tip. The calibration has three steps (ADC values 200, 280 and 360, about 216, 308 and 390°C with the default calibration). In each step the station heats the tip and shows "WAIT" until the temperature has settled, then "OK" with a beep. Measure the temperature of the tip with the thermometer, set the measured value with the encoder and press. After the third step the new values can be stored. Values that do not rise by more than 10 degrees from step to step are rejected.

# 5. Versions, Upgrades and Notes

## Soldering Station v2.0:

![IMG_20190731_190146_x.jpg](https://image.easyeda.com/pullimage/iSYD3M8FjNd8ndt1cC7noTcUAdRtz9oFH6hKmoNl.jpeg)
![IMG_20190731_182904_x.jpg](https://image.easyeda.com/pullimage/kgryPQpReu7YGh16ewXIt2tQha6rTmhtARw9nPZh.jpeg)

## Soldering Station v2.5:

![IMG_20200621_132138_x2.jpg](https://image.easyeda.com/pullimage/8LPUnbOCw2uFf1ozHYkTESbvH1LjlA1zKstsrS5v.jpeg)
![IMG_20200621_121350_x.jpg](https://image.easyeda.com/pullimage/5ZW6mQs1im9htCg3NJSryApeGUiSlwTFXnvxJSLq.jpeg)

## Soldering Station v2.6:

![IMG_20200816_141230_x.jpg](https://image.easyeda.com/pullimage/B0Crwq4ZAkTLbKYQlWMz32sMSgKbYp6pCCGzzExT.jpeg)
![IMG_20200816_130923_x.jpg](https://image.easyeda.com/pullimage/BpBMLRUhObBq2KgvY0ECxCkv6uOqRW2V4trbMem0.jpeg)

## UI-V1.8t6 UI Upgrade by createskyblue & lihaoyun6

![](software/UI_upgrade_by_createskyblue/img/readme/1.jpg)

### Default control interface

![](software/UI_upgrade_by_createskyblue/img/readme/2.jpg)

### EEPROM availability check

![](software/UI_upgrade_by_createskyblue/img/readme/3.jpg)

### Tip menu

![](software/UI_upgrade_by_createskyblue/img/readme/4.jpg)

### 9 segments of temperature curve fitting & Soldering tip calibration page

![](software/UI_upgrade_by_createskyblue/img/readme/5.jpg)

### Temperature calibration coefficient

![](software/UI_upgrade_by_createskyblue/img/readme/6.jpg)

### Encoder direction regulation

Video from LHW-createskyblue (UI-v1.6L): https://b23.tv/LiOe54
	
![](https://image.lceda.cn/pullimage/dD94Lz6baKfVFCMcqzb7acjT7sRY7NwJ7NaJmOt9.gif)
![](https://image.lceda.cn/pullimage/zIsCozlXO0gjzfxcF4wCfAmhQwTKoQBLKd5zZtRd.gif)
![](https://image.lceda.cn/pullimage/cfhvmAOQPhwq7iCPhLvNDeRbOcbccIucCHhU2Abj.gif)
![](https://image.lceda.cn/pullimage/ij3I4sFpNrQPefPdkgIqGjraDEWEPJYjb4974HlC.gif)
![](https://image.lceda.cn/pullimage/OsLI0MkxMrv7w0GgVg1tZPt6CMrcyhoFSeOnWrzp.gif)

## Notes and Errors

- In the board version 2.5 the diode D1 may overheat. To be on the safe side, the 18V zener diode D4 should be removed and the soldering station should be operated with a maximum of 20V. Alternatively, the diode D1 can be replaced with an SS54 schottky diode and the BJT Q1 with an FMMT619. 

# 6. Power Supply Specification Requirements #

Choose a power supply with an output voltage between 12V and 24V which can provide an output current according to the table below. The power supply must be well stabilized. The current and power is determined by the resistance (R = 8 Ohm) of the heater.

|Voltage (U)|Current (I) = U / R|Power (P) = U² / R|
|-|-|-|
|12 V|1.50 A|18 W|
|13 V|1.63 A|21 W|
|14 V|1.75 A|25 W|
|15 V|1.88 A|28 W|
|16 V|2.00 A|32 W|
|17 V|2.13 A|36 W|
|18 V|2.25 A|41 W|
|19 V|2.38 A|45 W|
|20 V|2.50 A|50 W|
|21 V|2.63 A|55 W|
|22 V|2.75 A|61 W|
|23 V|2.88 A|66 W|
|24 V|3.00 A|72 W|

# 7. Temperature Measurement and OpAmp Considerations #

A thermocouple (temperature sensor) is located in the T12 soldering tip. It creates a very small voltage depending on the temperature difference between the hot end and the cold junction (about 22 microvolts per degree Celsius). To measure this, the heater must be switched off since both share the same connections. The low voltage is amplified by the OpAmp and measured by the ADC of the microcontroller. The LMV358 is a very cheap and versatile OpAmp, but not the ideal choice for this task because it has a fairly high input offset voltage and is quite noisy. Although the SolderingStation also works with this OpAmp thanks to the software's smoothing and calibration algorithms, I highly recommend spending a little more money in a better one. The OPA2330AIDR or OPA2333AIDR for instance have the same pinout and can also be used with this board. They provide significantly more accurate and stable temperature measurements.

![SolderingStationV2_LMV358_Noise.png](https://image.easyeda.com/pullimage/Q1peGd04fhp8kQzYYe6WfFqgOCv8MpL39cS0y2rr.png)
![SolderingStationV2_OPA2330_Noise.png](https://image.easyeda.com/pullimage/w2mQcD786pNi5hLEd5bqK2hezrsrUUhtttMRZYih.png)
![SolderingStationV2_LMV358_SettleTime_2.png](https://image.easyeda.com/pullimage/YyUQY5VyZgBz92o5gpugZDDaUfl1TFoNJoGNMEi2.png)
![SolderingStationV2_OPA2330_SettleTime.png](https://image.easyeda.com/pullimage/08cMT2owQsOTnGl71miryML8imI4eP9j3chbK31M.png)

# 8. Heater High Side Switch with N-Channel MOSFET and Charge Pump #

The microcontroller switches the heater on and off via the MOSFET. Since the temperature measurement must be done over the same line and against ground, the MOSFET has to be placed between the supply voltage and the heater (high-side switch). A P-Channel MOSFET is normally used for this configuration. However, N-Channel MOSFETs usually have a lower resistance (RDS (on)), in the case of the IRLR7843 only 3 milliohms. A low resistance means a higher efficiency and a lower heat development of the MOSFET. For an N-channel MOSFET to function as a high-side switch, an additional circuit is required to maintain a positive GATE-TO-SOURCE voltage after the MOSFET is switched on. This is done using a so-called charge pump consisting of a capacitor and a diode. The principle of operation is illustrated in the following graphic by [Smallp Tsai](https://github.com/SmallpTsai):

![chargepump.png](https://image.easyeda.com/pullimage/2uMULK2Igux1CcmuzeTBr1Wtl1le8SuoqR9W6blq.png)
![SolderingStationV2_ChargePump.png](https://image.easyeda.com/pullimage/UwAxl6ON0Pn9orkxrE9tfgfZAGFxWH5Xc9pkDvmm.png)

**Safety note:** The driver transistor Q1 has to actively keep the heater off. The firmware covers software faults, but not a defective component: if the microcontroller no longer drives PB1 or the 5V supply fails, R5 pulls the gate of the MOSFET up and the heater stays on without temperature control. There is no independent hardware protection against this. Never leave the soldering station unattended and always disconnect it from the power supply after use. A 10k pull-up resistor between PB1 (net D9) and VCC keeps the heater off as long as the 5V supply is present and PB1 is not driven (e.g. during reset or if the crystal fails). It does not help if the 5V supply fails, if PB1 is stuck at low or if Q1 or Q2 is defective.

# 9. Building Instructions #

In addition to the components for the PCB you will need the following:

- 3D-printed case
- Aviator Plug (4- or 5-pin depending on your iron handle)
- DC Power Jack (5.5 * 2.1 mm)
- Rocker Switch (KCD1 15 * 10 mm)
- Some wires
- 4 Self-tapping screws (2.3 * 5 mm)

![parts.jpg](https://image.easyeda.com/pullimage/A29gEDpw2Ld6S96m6f88GDKLpD0YJHm0m3R5Tp5r.jpeg)
![IMG_20200621_130414_x.jpg](https://image.easyeda.com/pullimage/NQZMhCwVRTmA4HVYrDjr6y938flXDBzT6woWXocX.jpeg)

Make sure that all parts fit nicely into the case. Solder the wires to the connectors and protect them with heat shrinks. Use thick wires (AWG18) for the power connections. Make all connections according to the schematic down below but keep in mind, that there's no standard pinout. Solder the wires directly to the corresponding pads on the pcb. To make the soldering station ESD-safe, connect the earth (E) terminal of the aviator plug to a female dupont connector and glue it into the corresponding opening on the case. Now you can connect the soldering station via a male dupont connector to an earth terminal. Upload the firmware (see [chapter 3](#3-installing-the-firmware)) and screw the pcb on top of the case.

![connections.png](https://image.easyeda.com/pullimage/q0JfyFSQSTueZhpBkhrBhFbxtL1UqRARK1nrKThv.png)

The pinout shown works for the [Quecoo handles from aliexpress](https://aliexpress.com/wholesale?SearchText=quecoo+handle). Different handles may have different pinouts. If you are assembling your handle yourself, follow the scheme shown below. The video by [John Glavinos (electronics4all)](https://www.youtube.com/watch?v=DcmiFfuZw38) shows how it's done.

![T12_handle.png](https://image.easyeda.com/pullimage/lltLU6vx2PQw5RX0tyTdofLoEhgYBBF5NR6Qr1Xt.png)

# 10. References, Links and Notes
- Original firmware v1.3 - v1.9 (Arduino, U8glib, PID library): [software/original in the repository history](https://github.com/wagiminator/ATmega-Soldering-Station/tree/06f89c9/software/original). Thank you for the code contributions to the original firmware: [John Glavinos](https://youtu.be/4YDcWfOQmz4), [createskyblue](https://github.com/createskyblue), [TaaraLabs](https://github.com/TaaraLabs), [muink](https://github.com/muink).
- [MCU Templates](https://github.com/wagiminator/MCU-Templates): structure of the firmware, rotary encoder library and 7-segment font.
- [Tapuino](https://github.com/wagiminator/C64-Collection/tree/master/C64_Tapuino): system, GPIO, I2C and OLED page rendering functions for the ATmega328P.
- [MCU-Flash-Tools](https://github.com/wagiminator/MCU-Flash-Tools) and [AVR ISP Programmer Web App](https://wagiminator.github.io/apps/avrisp/): uploading the firmware.
- [AVR-Programmer](https://github.com/wagiminator/AVR-Programmer): programmers to build yourself.
- [ATmega328P product page and datasheet](https://www.microchip.com/en-us/product/ATmega328P)
- [SSD1306 Datasheet](https://cdn-shop.adafruit.com/datasheets/SSD1306.pdf)
- [simavr](https://github.com/buserror/simavr): AVR simulator used for testing.

# 11. License #

![license.png](https://i.creativecommons.org/l/by-sa/3.0/88x31.png)

This work is licensed under Creative Commons Attribution-ShareAlike 3.0 Unported License. 
(http://creativecommons.org/licenses/by-sa/3.0/)
