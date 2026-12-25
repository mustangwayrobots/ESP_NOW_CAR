/**
 * ==============================================================================
 * Sounds.ino - The car sings through its motors
 * ==============================================================================
 * The car has no buzzer, so its motors hum (see motorTone() in Motors.ino). Only
 * while it stands still, and only if the controller allows car sounds (the "Car
 * sounds" setting). A note lasts at most 0.3 s, and the car waits during it, so the
 * sounds are short.
 *   connected     three notes up        match starts  one high note
 *   frozen        one low note          low battery   two low notes, every 30 s
 *   horn          the controller's SEL button: a beep every 0.2 s while it is held
 *                 (it finds a car in a room full of cars)
 */
const uint32_t HORN_REPEAT_MS       = 200;
const uint32_t LOW_BATTERY_SOUND_MS = 30000;

// Call on every loop pass. linked = the controller is driving this car.
void updateSounds(bool linked, bool justLinked) {
  static uint8_t  lastState    = STATE_FREE;
  static uint32_t lastHorn     = 0;
  static uint32_t lastLowBeep  = 0;

  uint8_t state = refereeState();
  bool stateChanged = state != lastState;
  lastState = state;
  if (!linked || !(soundFlags & SOUND_ALLOWED) || !motorsStopped()) return;

  if (justLinked) {
    motorTone(523, 70); motorTone(659, 70); motorTone(784, 110);
    return;
  }
  if (stateChanged && state == STATE_MATCH)  { motorTone(880, 250); return; }
  if (stateChanged && state == STATE_FROZEN) { motorTone(220, 250); return; }

  if ((soundFlags & SOUND_HORN) && millis() - lastHorn >= HORN_REPEAT_MS) {
    lastHorn = millis();
    motorTone(440, 90);
    return;
  }
  if (batteryIsLow() && millis() - lastLowBeep >= LOW_BATTERY_SOUND_MS) {
    lastLowBeep = millis();
    motorTone(262, 100); motorTone(0, 60); motorTone(262, 100);
  }
}
