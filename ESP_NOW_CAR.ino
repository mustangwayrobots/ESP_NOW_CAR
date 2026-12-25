/**
 * ==============================================================================
 * ESP NOW CAR - firmware for the Mustang Way Robots RC car (ESP32-C3)
 * ==============================================================================
 * Start here. This file picks the board, starts everything up, and then runs
 * one of two modes over and over:
 *
 *   Drive Mode    (DriveMode.ino)    listens to the paired controller and drives
 *   Binding Mode  (BindingMode.ino)  pairs the car with a new controller
 *
 * Want to change how the car moves? Look in Motors.ino.
 * Want to change the lights?        Look in StatusLed.ino.
 * Battery warning and power limit:  Battery.ino. Sleep: PowerSave.ino.
 */
#include <WiFi.h>
#include <esp_now.h>
#include <esp_wifi.h>
#include <Preferences.h>

// --- Board choice: remove the // in front of YOUR board, and only that one ---
// (The web flasher build chooses the board by itself, so leave all four as
//  comments when you save your work to GitHub.)
//#define HARDWARE_V2     // ESP32-C3 SuperMini, plain mini booster
//#define HARDWARE_V3     // ESP32-C3 SuperMini, MT3608 booster
//#define HARDWARE_V4     // ESP32-C3 Zero, SX1308 booster
//#define HARDWARE_V5     // ESP32-C3 Zero, SX1308 booster, slide switch (new board)

#if (defined(HARDWARE_V2) + defined(HARDWARE_V3) + defined(HARDWARE_V4) + defined(HARDWARE_V5)) > 1
  #error "More than one board chosen. Keep only one HARDWARE line at the top of ESP_NOW_CAR.ino."
#endif
#include "HardwareConfig.h"
#include "Protocol.h"        // Packet layout shared with the controller (keep both copies identical)

const bool DEBUG_MODE = true;   // true = print extra detail to the Serial Monitor

// What the status LED can say. The patterns themselves are in StatusLed.ino.
enum LedPattern {
  LED_NO_CONTROLLER,   // waiting for the paired controller
  LED_CONNECTED,       // controller connected, battery fine
  LED_BATTERY_LOW,     // controller connected, battery needs charging
  LED_MISMATCH,        // controller has different firmware
  LED_PAIRING,         // looking for a controller to pair with
  LED_PAIR_OK,         // pairing saved
  LED_PAIR_FAILED,     // pairing could not be saved
  LED_FROZEN,          // held by the referee
  LED_COUNTDOWN,       // a match is about to start
  LED_CAR_ID           // this car's own colour (just connected)
};

const char* const CAR_COLOR_NAMES[8] = {"Red", "Green", "Blue", "Yellow", "Cyan", "Purple", "Orange", "White"};
// LED colours, 0 to 255 each, in the same order as the names
const uint8_t CAR_COLOR_RGB[8][3] = {{255,0,0}, {0,255,0}, {0,0,255}, {255,200,0},
                                     {0,255,255}, {160,0,255}, {255,70,0}, {255,255,255}};

uint16_t carId = 0;                                // colour in the low 3 bits, number 1 to 999 in the rest

volatile uint8_t soundFlags = 0;   // the sound bits of the last drive packet (SOUND_HORN, SOUND_ALLOWED)

bool    driveModeActive = true;   // false = Binding Mode
uint8_t controllerMac[6];         // the controller this car is paired with

// Lock shared by the radio callbacks and the loop, so data is never read half-copied
portMUX_TYPE rxMux = portMUX_INITIALIZER_UNLOCKED;

// The flasher build passes the commit it was built from. A build made in Arduino IDE has none.
#ifndef BUILD_COMMIT
  #define BUILD_COMMIT local
#endif
#define TO_TEXT_(x) #x
#define TO_TEXT(x)  TO_TEXT_(x)

void setup() {
  motorsOff();   // first of all, so the motors cannot twitch while the rest starts up
  holdOutputs(false);       // let go of the pins if the car was asleep
  setCpuFrequencyMhz(80);   // plenty for this job, and it uses less power than 160

  Serial.begin(115200);
#if ARDUINO_USB_CDC_ON_BOOT
  Serial.setTxTimeoutMs(5);   // never let a stuck Serial Monitor hold up the car
#endif
  pinMode(BindPin, INPUT_PULLUP);
  startStatusLed();
  delay(100);                 // let the button's pull-up settle

  Serial.println("\n=============================================");
  Serial.printf("[SYS] %s\n", BOARD_VERSION_STR);
  Serial.printf("[SYS] Firmware built %s (%s), protocol v%d\n", __DATE__, TO_TEXT(BUILD_COMMIT), PROTOCOL_VERSION);
  Serial.println("=============================================");

  bool    bindButtonHeld = (digitalRead(BindPin) == LOW);
  uint8_t driveChannel   = 0;

  if (bindButtonHeld) {
    Serial.println("[SYS] Bind button is held. Starting Binding Mode.");
    driveModeActive = false;
  } else if (!readPairing(controllerMac, driveChannel)) {
    Serial.println("[SYS] Not paired yet. Starting Binding Mode.");
    driveModeActive = false;
  }

  if (driveModeActive) setupDriveMode(driveChannel);
  else                 setupBindingMode();

  // If loop() ever gets stuck, restart the car after 5 seconds instead of
  // leaving the motors running.
  enableLoopWDT();
}

void loop() {
  if (driveModeActive) loopDriveMode();
  else                 loopBindingMode();
  delay(1);   // a short rest saves battery; packets only arrive every 20 ms or so
}
