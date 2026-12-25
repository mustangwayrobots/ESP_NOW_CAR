/**
 * ==============================================================================
 * StatusLed.ino - What the status LED shows
 * ==============================================================================
 *   Meaning                 Pattern                        Colour (V4 only)
 *   No controller           slow blink                     yellow
 *   Connected               solid                          green
 *   Connected, battery low  solid with a short wink off    orange
 *   Firmware mismatch       double blink, then a pause     red
 *   Pairing                 very fast blink                blue
 *   Paired                  solid for 1.5 seconds          green
 *   Pairing not saved       medium blink                   red
 *   Frozen by the referee   short flash, long pause        purple
 *   Match countdown         fast blink                     white
 *   Just connected          solid for 1.5 seconds          the car's own colour
 *
 * V2 and V3 have a plain LED, so every pattern can be told apart without colour.
 */
const uint8_t LED_BRIGHTNESS = 20;   // 0 to 255; the colour LED is very bright

static uint32_t ledLastShown = 0xFFFFFFFF;   // last colour written; this value = none yet

// Each colour value is 0 to LED_BRIGHTNESS. All zero = off.
void writeLed(uint8_t red, uint8_t green, uint8_t blue) {
  uint32_t colour = ((uint32_t)red << 16) | ((uint32_t)green << 8) | blue;
  if (colour == ledLastShown) return;        // no change, nothing to do
  ledLastShown = colour;
#if defined(STATUS_LED_RGB)
  rgbLedWriteOrdered(STATUS_LED, STATUS_LED_COLOR_ORDER, red, green, blue);
#else
  digitalWrite(STATUS_LED, colour ? LOW : HIGH);   // plain LED, on when the pin is LOW
#endif
}

void startStatusLed() {
#if !defined(STATUS_LED_RGB)
  pinMode(STATUS_LED, OUTPUT);
#endif
  writeLed(0, 0, 0);
}

// Call on every loop pass with what the LED should be saying now.
void showLed(LedPattern pattern) {
  const uint8_t  FULL = LED_BRIGHTNESS;
  const uint32_t now  = millis();

  switch (pattern) {
    case LED_NO_CONTROLLER:
      if (now % 1000 < 500) writeLed(FULL, FULL / 2, 0); else writeLed(0, 0, 0);
      break;
    case LED_CONNECTED:
    case LED_PAIR_OK:
      writeLed(0, FULL, 0);
      break;
    case LED_BATTERY_LOW:
      if (now % 1000 < 850) writeLed(FULL, FULL / 4, 0); else writeLed(0, 0, 0);
      break;
    case LED_MISMATCH: {
      uint32_t t = now % 1200;               // on, off, on, long off
      if (t < 120 || (t >= 240 && t < 360)) writeLed(FULL, 0, 0); else writeLed(0, 0, 0);
      break;
    }
    case LED_PAIRING:
      if (now % 100 < 50) writeLed(0, 0, FULL); else writeLed(0, 0, 0);
      break;
    case LED_PAIR_FAILED:
      if (now % 500 < 250) writeLed(FULL, 0, 0); else writeLed(0, 0, 0);
      break;
    case LED_FROZEN:
      if (now % 1000 < 150) writeLed(FULL * 2 / 3, 0, FULL); else writeLed(0, 0, 0);
      break;
    case LED_COUNTDOWN:
      if (now % 300 < 150) writeLed(FULL, FULL, FULL); else writeLed(0, 0, 0);
      break;
    case LED_CAR_ID: {
      const uint8_t *c = CAR_COLOR_RGB[carColor()];
      writeLed(c[0] * FULL / 255, c[1] * FULL / 255, c[2] * FULL / 255);   // a plain LED just lights up
      break;
    }
  }
}

// Shows a pattern for a set time. This pauses the car, so use it only just before a restart.
void showLedFor(LedPattern pattern, uint32_t ms) {
  uint32_t start = millis();
  while (millis() - start < ms) {
    showLed(pattern);
    delay(5);
  }
}
