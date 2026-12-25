/**
 * ==============================================================================
 * PowerSave.ino - A car that was left on goes to sleep
 * ==============================================================================
 * Waiting for a controller takes about as much power as driving slowly, because
 * the radio listens all the time. So after 10 minutes without a controller, the
 * car switches off its radio, motors and LED. Asleep it uses only a small part of
 * that. To wake it, switch the car off and on.
 *
 * It never sleeps while a computer is connected, because a sleeping ESP32
 * disappears from the USB port and could not be flashed.
 */
const uint32_t SLEEP_AFTER_MS = 10 * 60 * 1000;

// Call on every loop pass. busy = the car is being used
void sleepWhenForgotten(bool busy) {
  static uint32_t lastBusy = 0;
  if (busy || HWCDC::isPlugged()) lastBusy = millis();
  if (millis() - lastBusy >= SLEEP_AFTER_MS) sleepUntilSwitchedOff();
}

// Asleep, the pins would be left loose and a motor could move. Holding them keeps
// them as they are (off).
void holdOutputs(bool hold) {
  const uint8_t pins[] = { A1Pin, A2Pin, B1Pin, B2Pin, WeaponPin };
  for (uint8_t pin : pins) {
    if (hold) gpio_hold_en((gpio_num_t)pin);
    else      gpio_hold_dis((gpio_num_t)pin);
  }
#ifdef MOTOR_DRIVER_ENABLE_PIN
  if (hold) gpio_hold_en((gpio_num_t)MOTOR_DRIVER_ENABLE_PIN);
  else      gpio_hold_dis((gpio_num_t)MOTOR_DRIVER_ENABLE_PIN);
#endif
  if (hold) gpio_deep_sleep_hold_en();
  else      gpio_deep_sleep_hold_dis();
}

void sleepUntilSwitchedOff() {
  Serial.println("[SYS] No controller for 10 minutes. Sleeping until the car is switched off and on.");
  delay(50);              // time to send that line
  writeLed(0, 0, 0);
  esp_now_deinit();
  WiFi.mode(WIFI_OFF);
  motorsOff();
  setMotorDriverPower(false);   // driver asleep: uses almost nothing, motors cannot move
  holdOutputs(true);
  esp_deep_sleep_start();   // never returns
}
