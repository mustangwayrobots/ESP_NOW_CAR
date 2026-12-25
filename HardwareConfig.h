/**
 * ==============================================================================
 * HardwareConfig.h - Multi-Revision Pin Layout Definitions
 * ==============================================================================
 * The board is chosen at the top of ESP_NOW_CAR.ino. The GitHub flasher build
 * chooses it by passing -DHARDWARE_Vx.
 *
 * Status LED type, one per board:
 *   STATUS_LED_ACTIVE_LOW  plain LED, ON when the pin is LOW
 *   STATUS_LED_RGB         WS2812 colour LED (also set STATUS_LED_COLOR_ORDER)
 *
 * BOARD_DESCRIPTION is shown on the web flasher page, so students can tell the
 * boards apart.
 *
 * Radio channels are not set here: see Protocol.h (pairing) and the saved
 * pairing (driving).
 */
#pragma once

#if defined(HARDWARE_V3)
  #define BOARD_VERSION_STR "ESP32-C3 RC Receiver V3 Layout"
  #define BOARD_DESCRIPTION "ESP32-C3 SuperMini and MT3608 booster"
  #define STATUS_LED        8
  #define STATUS_LED_ACTIVE_LOW
  #define A1Pin             1
  #define A2Pin             0
  #define B1Pin             7
  #define B2Pin             4
  #define BindPin           6
  #define WeaponPin         10
  #define BATTERY_ADC_PIN   3

#elif defined(HARDWARE_V4)
  #define BOARD_VERSION_STR "ESP32-C3 RC Receiver V4 Layout"
  #define BOARD_DESCRIPTION "ESP32-C3 Zero and SX1308 booster"
  #define STATUS_LED        10  // WS2812 RGB LED on the ESP32-C3 Zero module
  #define STATUS_LED_RGB
  #define STATUS_LED_COLOR_ORDER LED_COLOR_ORDER_RGB  // same as the core's own ESP32-C3 Zero board
  #define A1Pin             6
  #define A2Pin             7
  #define B1Pin             3
  #define B2Pin             4
  #define BindPin           0
  #define WeaponPin         5
  #define BATTERY_ADC_PIN   1

#elif defined(HARDWARE_V5)
  #define BOARD_VERSION_STR "ESP32-C3 RC Receiver V5 Layout"
  #define BOARD_DESCRIPTION "ESP32-C3 Zero, SX1308 booster, slide switch and 220 uF capacitors"
  #define STATUS_LED        10  // WS2812 RGB LED on the ESP32-C3 Zero module
  #define STATUS_LED_RGB
  #define STATUS_LED_COLOR_ORDER LED_COLOR_ORDER_RGB
  #define A1Pin             7
  #define A2Pin             3
  #define B1Pin             0
  #define B2Pin             20
  #define MOTOR_DRIVER_ENABLE_PIN 4   // DRV8833 sleep pin: HIGH = driver on. Set only after both inputs of each motor are LOW.
  #define BindPin           6
  #define WeaponPin         5
  #define BATTERY_ADC_PIN   1

#elif defined(HARDWARE_V2)
  #define BOARD_VERSION_STR "ESP32-C3 RC Receiver V2.0 (Legacy)"
  #define BOARD_DESCRIPTION "ESP32-C3 SuperMini and a plain mini booster (not the MT3608)"
  #define STATUS_LED        8
  #define STATUS_LED_ACTIVE_LOW
  #define A1Pin             1
  #define A2Pin             0
  #define B1Pin             20
  #define B2Pin             10
  #define BindPin           5
  #define WeaponPin         4
  #define BATTERY_ADC_PIN   3

#else
  #error "No board chosen. At the top of ESP_NOW_CAR.ino, remove the // in front of your board."
#endif
