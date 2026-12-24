/**
 * ==============================================================================
 * Battery.ino - Battery voltage and the low-battery warning
 * ==============================================================================
 * Call updateBattery() on every loop pass. It takes ONE reading every 10 ms and
 * keeps the last 16, so the average covers about 160 ms and filters out motor
 * noise without ever pausing the car.
 * analogReadMilliVolts() uses the chip's factory calibration.
 */
const int      BATTERY_SAMPLES   = 16;
const uint32_t BATTERY_SAMPLE_MS = 10;
const int      BATTERY_DIVIDER   = 2;     // two 10k resistors halve the battery voltage
const int      BATTERY_MAX_MV    = 4200;  // a full 1S LiPo; higher readings are capped

// Low-battery warning. The voltage dips when the motors pull hard, so it has to
// stay low for a while before the warning comes on, and recover before it goes off.
// The controller uses the same two voltages for its own warning.
const int      BATTERY_LOW_MV      = 3400;  // warn below this
const int      BATTERY_OK_MV       = 3500;  // stop warning above this
const int      BATTERY_PRESENT_MV  = 2500;  // below this there is no battery (USB power only)
const uint32_t BATTERY_LOW_HOLD_MS = 5000;

static uint32_t batterySamples[BATTERY_SAMPLES];
static uint32_t batterySum   = 0;
static int      batteryIndex = 0;
static int      batteryCount = 0;     // how many samples are filled in so far
static bool     batteryLow   = false;

void updateBattery() {
  static uint32_t lastSample = 0;
  static uint32_t lastTimeSteady = 0;   // last time the voltage agreed with batteryLow
  if (batteryCount > 0 && millis() - lastSample < BATTERY_SAMPLE_MS) return;
  lastSample = millis();

  uint32_t mv = analogReadMilliVolts(BATTERY_ADC_PIN);
  batterySum -= batterySamples[batteryIndex];   // drop the oldest (0 until the buffer fills)
  batterySamples[batteryIndex] = mv;
  batterySum += mv;
  batteryIndex = (batteryIndex + 1) % BATTERY_SAMPLES;
  if (batteryCount < BATTERY_SAMPLES) batteryCount++;

  int  now = batteryMillivolts();
  bool wantsChange;
  if (batteryLow) wantsChange = now > BATTERY_OK_MV || now < BATTERY_PRESENT_MV;
  else            wantsChange = now < BATTERY_LOW_MV && now >= BATTERY_PRESENT_MV;

  if (!wantsChange) {
    lastTimeSteady = millis();
  } else if (millis() - lastTimeSteady >= BATTERY_LOW_HOLD_MS) {
    batteryLow     = !batteryLow;
    lastTimeSteady = millis();
    if (batteryLow) Serial.printf("[WARN] Battery low (%d mV). Charge it soon.\n", now);
  }
}

int batteryMillivolts() {
  if (batteryCount == 0) return 0;
  uint32_t pinMv = batterySum / batteryCount;
  return constrain((int)(pinMv * BATTERY_DIVIDER), 0, BATTERY_MAX_MV);
}

bool batteryIsLow() {
  return batteryLow;
}
