/**
 * ==============================================================================
 * Motors.ino - The two drive motors and the weapon servo
 * ==============================================================================
 * Each motor has two input pins on the DRV8833 driver chip:
 *   input 1 on, input 2 off    turns one way
 *   input 1 off, input 2 on    turns the other way
 *   both off                   coasts: the motor is disconnected
 *   both on                    brakes: the motor's two wires are joined together
 *
 * Power is set with PWM: switching between two of these very fast. We switch between
 * driving and BRAKING ("slow decay" in the DRV8833 datasheet). Switching between
 * driving and coasting also works, but then a motor hardly pulls at low power.
 */
const uint32_t MOTOR_PWM_HZ     = 20000;  // too high to hear
const uint8_t  MOTOR_PWM_BITS   = 8;      // power goes from 0 to 255
const int      FULL_POWER       = 255;
const int      DEAD_BAND        = 15;     // power below this is treated as 0

// Slowing down needs care. A motor that turns faster than its power asks for works as a
// generator and pushes current back. The booster cannot take that current, so the motor
// voltage climbs and could damage the driver chip or the servo. A full brake is always
// safe, because then the current stays inside the motor. So, to go slower:
//   to a stop                 full brake at once
//   to the other direction    full brake, and turn around once the motor is slow enough
//   above half power          ease off gently. Faster if the other wheel pulls hard (a
//                             turn), because that wheel uses the current
//   below half power          full brake for a moment, then go on at the lower power
// Do not change these numbers without measuring the motor voltage (VM) while slowing down.
const float    HALF_POWER       = 128;
const float    EASE_OFF_MS      = 1000;   // easing off: time from full power to zero
const float    EASE_IN_TURN_MS  = 400;    // the same, while the other wheel pulls hard
const int      PULLS_HARD       = 200;    // power that counts as pulling hard
const float    TOO_FAST         = 1.25;   // brake if the motor may turn this much faster than its power
const int      TURN_AROUND_AT   = 64;     // slow enough to go the other way

// The car cannot measure how fast a motor turns, so it keeps a careful (high) estimate:
const float    BRAKE_MS         = 100;    // a full brake takes this long to lose 2/3 of the speed
const float    ROLL_OUT_MS      = 1300;   // without a brake it takes this long to stop from full speed

// After power-on or a lost signal the controller may already ask for full power in its
// first packet. Then the car also speeds up gradually, so it does not jump.
const float    SOFT_START_MS    = 500;    // from zero to full power
static bool    softStart        = false;

// --- Weapon servo ---
const int      WEAPON_REST_ANGLE = 0;     // angle at power-on and when the signal is lost
const uint32_t SERVO_PWM_HZ      = 50;    // servos expect one pulse every 20 ms
const uint8_t  SERVO_PWM_BITS    = 14;    // the most an ESP32-C3 can do
const int      SERVO_MIN_US      = 1000;  // pulse length for 0 degrees
const int      SERVO_MAX_US      = 2000;  // pulse length for 180 degrees

// Every output off. Safe to call before anything else has started.
void motorsOff() {
  const uint8_t pins[] = { A1Pin, A2Pin, B1Pin, B2Pin, WeaponPin };
  for (uint8_t pin : pins) {
    pinMode(pin, OUTPUT);
    digitalWrite(pin, LOW);
  }
  setMotorDriverPower(true);   // only now, with every input low
}

// Boards with a motor driver sleep pin (V5): HIGH wakes the driver, LOW puts it to sleep.
void setMotorDriverPower(bool on) {
#ifdef MOTOR_DRIVER_ENABLE_PIN
  pinMode(MOTOR_DRIVER_ENABLE_PIN, OUTPUT);
  digitalWrite(MOTOR_DRIVER_ENABLE_PIN, on ? HIGH : LOW);
#endif
}

void startPwm(uint8_t pin, uint32_t hz, uint8_t bits) {
  if (!ledcAttach(pin, hz, bits)) Serial.printf("[ERR] PWM could not start on GPIO%d\n", pin);
}

void startMotors() {
  startPwm(A1Pin, MOTOR_PWM_HZ, MOTOR_PWM_BITS);
  startPwm(A2Pin, MOTOR_PWM_HZ, MOTOR_PWM_BITS);
  startPwm(B1Pin, MOTOR_PWM_HZ, MOTOR_PWM_BITS);
  startPwm(B2Pin, MOTOR_PWM_HZ, MOTOR_PWM_BITS);
  startPwm(WeaponPin, SERVO_PWM_HZ, SERVO_PWM_BITS);
  stopEverything();
}

struct Motor {
  uint8_t pin1, pin2;
  int     target;    // the power that the controller asks for, -255 to 255
  float   power;     // the power that the motor gets now, 0 to 255
  float   speed;     // estimate: the fastest that it can be turning now, -255 to 255
  bool    braking;   // the full brake is on

  bool pullsHard() { return abs(target) >= PULLS_HARD && ready(); }
  bool ready()     { return power == abs(target); }

  // Moves one step closer to the target. ms is the time since the last step.
  void update(float ms, float easeOffMs) {
    float wanted     = abs(target);
    float forward    = speed * target > 0 ? fabsf(speed) : 0;   // speed in the wanted direction
    bool  turnAround = speed * target < 0 && fabsf(speed) > TURN_AROUND_AT;
    bool  tooFast    = power <= HALF_POWER && forward > wanted * TOO_FAST;

    braking = target == 0 || turnAround || tooFast || (braking && forward > min(wanted, HALF_POWER));
    if (braking) {
      power = 0;
      speed *= expf(-ms / BRAKE_MS);
      if (fabsf(speed) < 1) speed = 0;
      drive(0);
      return;
    }

    if (power > wanted && power > HALF_POWER) {
      power = max(power - FULL_POWER * ms / easeOffMs, wanted);
    } else if (softStart) {
      power = min(max(power, forward) + FULL_POWER * ms / SOFT_START_MS, wanted);
    } else {
      power = wanted;
    }
    speed = max(power, forward - FULL_POWER * ms / ROLL_OUT_MS);
    if (target < 0) speed = -speed;
    drive(target > 0 ? (int)power : -(int)power);
  }

  // One input stays on. The other is on for the part of the time that the motor brakes.
  // Power 0 means both are always on: a full brake.
  void drive(int newPower) {
    int brake = FULL_POWER - abs(newPower);
    ledcWrite(pin1, newPower >= 0 ? FULL_POWER : brake);
    ledcWrite(pin2, newPower >= 0 ? brake : FULL_POWER);
  }
};
static Motor motorA = { A1Pin, A2Pin, 0, 0, 0, true };
static Motor motorB = { B1Pin, B2Pin, 0, 0, 0, true };

// --- Sounds: the motors can hum ---
// Standing still, the two motors are pushed forward and back very briefly, many times a
// second. The wheels do not turn, but the motors sing. The push is small on purpose: it is
// well below the power that makes a wheel start to turn (see the model in the notes). The
// brake form (slow decay) is the same one that is used for driving.
const int TONE_POWER = 40;    // 0 to 255. Higher is louder and brings the wheels closer to moving
const int TONE_MAX_MS = 120;  // the loop waits during a note, so keep notes short

// True when the car stands still and the wheels cannot be turning
bool motorsStopped() {
  return motorA.target == 0 && motorB.target == 0 && motorA.power == 0 && motorB.power == 0 &&
         fabsf(motorA.speed) < 20 && fabsf(motorB.speed) < 20;
}

// Plays one note, or a pause with hz = 0. Does nothing if the car is not standing still.
void motorTone(int hz, int ms) {
  ms = constrain(ms, 0, TONE_MAX_MS);
  if (!motorsStopped()) return;
  if (hz <= 0) { delay(ms); return; }
  uint32_t halfUs = 500000UL / hz;
  uint32_t end = millis() + ms;
  while ((int32_t)(millis() - end) < 0) {
    motorA.drive(TONE_POWER);  motorB.drive(-TONE_POWER);
    delayMicroseconds(halfUs);
    motorA.drive(-TONE_POWER); motorB.drive(TONE_POWER);
    delayMicroseconds(halfUs);
  }
  motorA.drive(0);               // both inputs on again: the brake
  motorB.drive(0);
}

// Turns the two values from the packet (0 to 255 each) into one, -255 to 255
int signedPower(int input1, int input2) {
  input1 = constrain(input1, 0, FULL_POWER);
  input2 = constrain(input2, 0, FULL_POWER);
  if (input1 < DEAD_BAND) input1 = 0;
  if (input2 < DEAD_BAND) input2 = 0;
  if (input1 > 0 && input2 > 0) return 0;   // both directions at once makes no sense, so stop
  return input1 - input2;
}

// Call this on every pass of the loop: it moves the motors toward their targets
void updateMotors() {
  static uint32_t lastUpdate = 0;
  uint32_t now = millis();
  float ms = now - lastUpdate;
  lastUpdate = now;

  // Look at both motors first, before either one changes
  float easeA = motorB.pullsHard() ? EASE_IN_TURN_MS : EASE_OFF_MS;
  float easeB = motorA.pullsHard() ? EASE_IN_TURN_MS : EASE_OFF_MS;
  motorA.update(ms, easeA);
  motorB.update(ms, easeB);

  bool moving = motorA.target != 0 || motorB.target != 0;
  if (moving && motorA.ready() && motorB.ready()) softStart = false;
}

// The four motor values from a packet, 0 to 255 each
void setMotors(int a1, int a2, int b1, int b2) {
  motorA.target = signedPower(a1, a2);
  motorB.target = signedPower(b1, b2);
  if (motorA.target == 0 && motorB.target == 0) softStart = false;   // the stick was let go
  updateMotors();
}

// The failsafe: motors brake and the weapon goes to its rest angle
void stopEverything() {
  setMotors(0, 0, 0, 0);
  softStart = true;
  setWeaponAngle(WEAPON_REST_ANGLE);
}

// 0 to 180 degrees
void setWeaponAngle(int angle) {
  uint32_t pulseUs  = map(constrain(angle, 0, 180), 0, 180, SERVO_MIN_US, SERVO_MAX_US);
  uint32_t periodUs = 1000000 / SERVO_PWM_HZ;
  ledcWrite(WeaponPin, (pulseUs << SERVO_PWM_BITS) / periodUs);
}
