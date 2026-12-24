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

// A motor that turns faster than its power asks for works as a generator and pushes
// current back. The booster cannot take it, so the motor voltage would climb and could
// damage the driver chip or the servo. That is why the car slows down gradually, unless
// the other wheel is driving and uses that current up. A full stop is always at once:
// braking keeps the current inside the motor.
const float    GRADUAL_MS       = 500;    // from full power to almost zero. Shorter is riskier!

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
  int     target;   // what the controller asks for, -255 to 255
  float   power;    // what the motor gets right now, -255 to 255

  // Has to go slower, but not stop or turn the other way
  bool isSlowingDown() {
    return target != 0 && (target > 0) == (power > 0) && abs(target) < fabsf(power);
  }
  bool isDriving() { return target != 0 && !isSlowingDown(); }

  // Goes to the target at once, or at most maxStep closer to it
  void moveToTarget(bool gradually, float maxStep) {
    if (gradually && target != 0) power += constrain(target - power, -maxStep, maxStep);
    else                          power = target;
    write();
  }

  // One input stays on. The other is on for the part of the time that the motor brakes.
  // Power 0 means both are always on: a full brake.
  void write() {
    int brake = FULL_POWER - abs((int)power);
    ledcWrite(pin1, power >= 0 ? FULL_POWER : brake);
    ledcWrite(pin2, power >= 0 ? brake : FULL_POWER);
  }
};
static Motor motorA = { A1Pin, A2Pin, 0, 0 };
static Motor motorB = { B1Pin, B2Pin, 0, 0 };

// After power-on or a lost signal the controller may already ask for full power in its first packet.
// Then the car speeds up gradually too, so it does not jump.
static bool softStart = false;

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
  float maxStep = FULL_POWER * (now - lastUpdate) / GRADUAL_MS;
  lastUpdate = now;

  // Decide for both motors first, before either one changes
  bool gentleA = motorA.isSlowingDown() && !motorB.isDriving();
  bool gentleB = motorB.isSlowingDown() && !motorA.isDriving();

  motorA.moveToTarget(gentleA || softStart, maxStep);
  motorB.moveToTarget(gentleB || softStart, maxStep);

  bool moving = motorA.target != 0 || motorB.target != 0;
  if (moving && motorA.power == motorA.target && motorB.power == motorB.target) softStart = false;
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
