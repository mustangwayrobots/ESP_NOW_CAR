/**
 * ==============================================================================
 * Battery.ino - Battery voltage, the low-battery warning, and the power limit
 * ==============================================================================
 * Call updateBattery() on every loop pass. It takes ONE reading every 10 ms and
 * keeps the last 16, so the average filters out motor noise without ever pausing
 * the car.
 * analogReadMilliVolts() uses the chip's factory calibration.
 *
 * A battery's voltage dips while the motors pull hard and comes back when they
 * stop. So there are two numbers:
 *
 *   voltageNow        The last 4 readings (40 ms), dips included. It drives the power
 *                     limit: if the voltage gets close to where the ESP32 would
 *                     restart, the motors get less power.
 *   batteryMillivolts()  The highest average of the last minute. A driver lets
 *                     go of the stick now and then, so this is close to the voltage
 *                     without load, which tells how full the battery really is.
 *                     It is sent to the controller and used for the warning.
 */
const int      BATTERY_SAMPLES   = 16;
const uint32_t BATTERY_SAMPLE_MS = 10;
const int      BATTERY_DIVIDER   = 2;     // two 10k resistors halve the battery voltage
const int      BATTERY_MAX_MV    = 4200;  // a full 1S LiPo; higher readings are capped
const int      BATTERY_PRESENT_MV = 2500; // below this there is no battery (USB power only)
const int      BATTERY_SECONDS   = 60;    // batteryMillivolts() looks back this far

// Low-battery warning: about a tenth of the battery is left at this voltage.
// The controller uses the same two voltages for its own warning.
const int      BATTERY_LOW_MV      = 3600;  // warn below this
const int      BATTERY_OK_MV       = 3700;  // stop warning above this

// Power limit. Below 3.0 V a LiPo is damaged, and the ESP32 is close to restarting.
const int      LIMIT_BELOW_MV = 3000;  // under load below this: take power away
const int      LIMIT_OK_MV    = 3150;  // above this: give it back
const float    LIMIT_DOWN     = 0.75;  // percent per reading (100 readings a second). A rolling motor
                                      // slows down about this fast by itself, so it never has to brake
const float    LIMIT_UP       = 0.1;   // percent per reading, only while the motors run
const int      LIMIT_KEEPS    = 15;    // never go below this motor value: Motors.ino treats less as "stop"
const float    LIMIT_AFTER_BROWNOUT = 50;  // percent, until the next power-on

static uint32_t batterySamples[BATTERY_SAMPLES];
static uint32_t batterySum   = 0;
static int      batteryIndex = 0;
static int      batteryCount = 0;     // how many samples are filled in so far

static int      voltageNow   = 0;
static int      bestOfSecond[BATTERY_SECONDS];   // highest average in each of the last seconds
static bool     batteryLow   = false;
static bool     hadBrownout  = false;            // this start-up was caused by too low a voltage
static float    powerLimit   = 100;              // percent
static bool     motorsAreOn  = false;            // the controller is asking for motor power

void startBattery() {
  hadBrownout = (esp_reset_reason() == ESP_RST_BROWNOUT);
  if (!hadBrownout) return;
  powerLimit = LIMIT_AFTER_BROWNOUT;
  Serial.printf("[WARN] The car restarted because its voltage dropped too low. Motors are limited to %d%%\n"
                "       until it is switched off and on. Charge the battery.\n", (int)LIMIT_AFTER_BROWNOUT);
}

void updateBattery() {
  static uint32_t lastSample = 0;
  if (batteryCount > 0 && millis() - lastSample < BATTERY_SAMPLE_MS) return;
  lastSample = millis();

  uint32_t mv = analogReadMilliVolts(BATTERY_ADC_PIN);
  batterySum -= batterySamples[batteryIndex];   // drop the oldest (0 until the buffer fills)
  batterySamples[batteryIndex] = mv;
  batterySum += mv;
  batteryIndex = (batteryIndex + 1) % BATTERY_SAMPLES;
  if (batteryCount < BATTERY_SAMPLES) batteryCount++;
  int average = min((int)(batterySum / batteryCount) * BATTERY_DIVIDER, BATTERY_MAX_MV);

  // Each second has its own place in bestOfSecond[]. A new second starts at 0.
  static uint32_t lastSecond = 0;
  uint32_t second = millis() / 1000;
  if (second != lastSecond) bestOfSecond[second % BATTERY_SECONDS] = 0;
  lastSecond = second;
  int &best = bestOfSecond[second % BATTERY_SECONDS];
  best = max(best, average);

  // The newest 4 readings are the ones just before batteryIndex
  uint32_t newest = 0;
  for (int i = 1; i <= 4; i++) newest += batterySamples[(batteryIndex + BATTERY_SAMPLES - i) % BATTERY_SAMPLES];
  voltageNow = newest / 4 * BATTERY_DIVIDER;
  if (batteryCount < BATTERY_SAMPLES) return;   // just switched on, too few readings to judge
  updatePowerLimit();

  int rested = batteryMillivolts();
  if (rested < BATTERY_LOW_MV && rested >= BATTERY_PRESENT_MV) {
    if (!batteryLow) Serial.printf("[WARN] Battery low (%d mV). Charge it soon.\n", rested);
    batteryLow = true;
  }
  if (rested > BATTERY_OK_MV || rested < BATTERY_PRESENT_MV) batteryLow = false;
}

// Takes motor power away when the voltage is too low, and gives it back more slowly.
// With the motors off the voltage always looks fine, so that proves nothing and the
// limit stays as it is. An almost empty battery makes the car slow instead of
// making it restart.
static void updatePowerLimit() {
  float highest = hadBrownout ? LIMIT_AFTER_BROWNOUT : 100;
  if (batteryMillivolts() < BATTERY_PRESENT_MV) powerLimit = highest;   // USB power only, no limit
  else if (voltageNow < LIMIT_BELOW_MV) powerLimit -= LIMIT_DOWN;
  else if (voltageNow > LIMIT_OK_MV && motorsAreOn) powerLimit += LIMIT_UP;
  powerLimit = constrain(powerLimit, 0.0f, highest);
}

// How full the battery is: the highest voltage of the last minute
int batteryMillivolts() {
  int highest = 0;
  for (int mv : bestOfSecond) highest = max(highest, mv);
  return highest;
}

static int limited(int value) {
  if (value <= LIMIT_KEEPS) return value;
  return max(min(value, 255) * (int)powerLimit / 100, LIMIT_KEEPS);
}

// Lowers the motor values in a packet when the battery cannot keep up. Both motors get
// weaker by the same share, so the car still steers the same way.
void limitPower(RC_Packet_Structure &command) {
  motorsAreOn = command.motor_A1 || command.motor_A2 || command.motor_B1 || command.motor_B2;
  command.motor_A1 = limited(command.motor_A1);
  command.motor_A2 = limited(command.motor_A2);
  command.motor_B1 = limited(command.motor_B1);
  command.motor_B2 = limited(command.motor_B2);
}

bool batteryIsLow() {
  return batteryLow || hadBrownout;
}
