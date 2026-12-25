/**
 * ==============================================================================
 * Sounds.ino - The car sings through its motors
 * ==============================================================================
 * The car has no buzzer, so its motors hum (see motorTone() in Motors.ino). Only
 * while it stands still, only if the controller allows car sounds (the "Car sounds"
 * setting), and never when the car's battery is low: a note draws motor current.
 * A note lasts at most 0.12 s, and the car waits during it, so the sounds are short.
 *   connected     two notes up          match starts  one high note
 *   frozen        one low note
 *   horn          the controller's SEL button: a beep every 0.2 s while it is held
 *                 (it finds a car in a room full of cars)
 * The low-battery warning is not a car sound: the controller already beeps for it.
 */
const uint32_t HORN_REPEAT_MS = 200;

// Call on every loop pass. linked = the controller is driving this car.
void updateSounds(bool linked, bool justLinked) {
  static uint8_t  lastState = STATE_FREE;
  static uint32_t lastHorn  = 0;

  uint8_t state = refereeState();
  bool stateChanged = state != lastState;
  lastState = state;
  if (!linked || !(soundFlags & SOUND_ALLOWED) || batteryIsLow() || !motorsStopped()) return;

  if (justLinked) {
    motorTone(523, 50); motorTone(784, 70);
    return;
  }
  if (stateChanged && state == STATE_MATCH)  { motorTone(880, 100); return; }
  if (stateChanged && state == STATE_FROZEN) { motorTone(220, 100); return; }

  if ((soundFlags & SOUND_HORN) && millis() - lastHorn >= HORN_REPEAT_MS) {
    lastHorn = millis();
    motorTone(440, 60);
  }
}
