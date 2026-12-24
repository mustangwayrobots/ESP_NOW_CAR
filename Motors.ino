/**
 * ==============================================================================
 * Motors.ino - The two drive motors and the weapon servo
 * ==============================================================================
 * Each motor has two input pins. Power on input 1 turns it one way, power on
 * input 2 turns it the other way. Power is set with PWM: the pin switches on and
 * off very fast, and 0 to 255 sets how much of the time it is on.
 * Both inputs at 0 lets the motor coast to a stop.
 */
const uint32_t MOTOR_PWM_HZ   = 5000;  // 20000 is too high to hear, but test how it pulls at low speed
const uint8_t  MOTOR_PWM_BITS = 8;     // power goes from 0 to 255
const int      DEAD_BAND      = 15;    // power below this is treated as 0 (stops humming at rest)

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
  setWeaponAngle(WEAPON_REST_ANGLE);
}

// Sets one motor. input1 and input2 are 0 to 255.
void setMotor(uint8_t pin1, uint8_t pin2, int input1, int input2) {
  input1 = constrain(input1, 0, 255);
  input2 = constrain(input2, 0, 255);
  if (input1 < DEAD_BAND) input1 = 0;
  if (input2 < DEAD_BAND) input2 = 0;
  if (input1 > 0 && input2 > 0) {   // both directions at once makes no sense, so stop
    input1 = 0;
    input2 = 0;
  }
  ledcWrite(pin1, input1);
  ledcWrite(pin2, input2);
}

void setMotors(int a1, int a2, int b1, int b2) {
  setMotor(A1Pin, A2Pin, a1, a2);
  setMotor(B1Pin, B2Pin, b1, b2);
}

// The failsafe: motors stop and the weapon goes to its rest angle
void stopEverything() {
  setMotors(0, 0, 0, 0);
  setWeaponAngle(WEAPON_REST_ANGLE);
}

// 0 to 180 degrees
void setWeaponAngle(int angle) {
  uint32_t pulseUs  = map(constrain(angle, 0, 180), 0, 180, SERVO_MIN_US, SERVO_MAX_US);
  uint32_t periodUs = 1000000 / SERVO_PWM_HZ;
  ledcWrite(WeaponPin, (pulseUs << SERVO_PWM_BITS) / periodUs);
}
