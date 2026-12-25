/**
 * ==============================================================================
 * DriveMode.ino - Listens to the paired controller and drives the car
 * ==============================================================================
 * The controller sends a drive packet every 20 to 100 ms. If none arrives for
 * 250 ms the motors stop (the failsafe).
 *
 * While packets arrive, the car answers every 200 ms with its battery voltage and
 * how strongly it hears the controller (telemetry). The controller shows CONNECTED
 * only while those answers arrive.
 */
const uint32_t FAILSAFE_TIMEOUT_MS = 250;    // motors stop after this long without a packet
const uint32_t MISMATCH_REPLY_MS   = 1000;   // on mismatch, answer the controller at most this often
const uint32_t CAR_ID_SHOW_MS      = 1500;   // show the car's own colour this long after connecting
const uint32_t MISMATCH_SHOW_MS    = 1500;   // keep the mismatch LED on this long after the last one

static RC_Packet_Structure receivedPacket;       // written by the radio callback (guard with rxMux)
static volatile bool newPacketFlag = false;      // a fresh drive packet is waiting
static volatile int  signalDbm     = 0;          // signal strength of the last drive packet
static volatile bool mismatchFlag  = false;      // our controller sent another protocol version

// Runs inside the Wi-Fi task every time a packet arrives, so it must be quick:
// check the packet, copy it, raise a flag.
void onDrivePacket(const esp_now_recv_info_t *info, const uint8_t *data, int len) {
  if (isCurrentProtocol(data, len) && ((const RC_Packet_Structure *)data)->packetType == PKT_REFEREE) {
    offerRefereePacket((const RC_Packet_Structure *)data);     // from the teacher's controller: any sender
    return;
  }
  if (memcmp(info->src_addr, controllerMac, 6) != 0) return;   // not our controller
  if (!isCurrentProtocol(data, len)) {                         // our controller, other firmware
    mismatchFlag = true;
    return;
  }
  const RC_Packet_Structure *packet = (const RC_Packet_Structure *)data;
  if (packet->packetType != PKT_DRIVE) return;
  noteClassCode(packet->classCode);

  portENTER_CRITICAL(&rxMux);
  receivedPacket = *packet;
  signalDbm      = info->rx_ctrl->rssi;
  newPacketFlag  = true;
  portEXIT_CRITICAL(&rxMux);
}

void setupDriveMode(uint8_t driveChannel) {
  printController("[DRIVE] Paired with controller", controllerMac, driveChannel);
  startBattery();
  startMotors();
  startRadio(driveChannel);
  startCarId();
  addPeer(controllerMac, driveChannel);
  esp_now_register_recv_cb(onDrivePacket);
  Serial.println("[DRIVE] Ready. Waiting for the controller.");
}

// Sends our battery voltage and signal strength to the paired controller.
// Long Range reaches farther, but firmware before version 3 cannot hear it.
void sendTelemetry(bool longRange) {
  RC_Packet_Structure packet = {};
  setPacketHeader(packet, PKT_TELEMETRY);
  packet.battery = batteryMillivolts();
  packet.signal  = signalDbm;
  packet.carId   = carId;
  packet.refState = refereeState();
  setLongRange(controllerMac, longRange);
  esp_now_send(controllerMac, (const uint8_t *)&packet, sizeof(packet));
}

void loopDriveMode() {
  static bool     everReceived   = false;   // stays false until the first real packet
  static bool     wasLinked      = false;
  static uint32_t lastPacketTime = 0;
  static uint32_t lastTelemetry  = 0;

  updateBattery();
  updateMotors();
  updateReferee();

  // 1. Take the newest packet, if there is one, and act on it
  if (newPacketFlag) {
    RC_Packet_Structure command;
    portENTER_CRITICAL(&rxMux);
    command       = receivedPacket;
    newPacketFlag = false;
    portEXIT_CRITICAL(&rxMux);

    everReceived   = true;
    lastPacketTime = millis();
    soundFlags     = command.sound;
    if (refereeAllowsDriving()) {
      limitPower(command);
      setMotors(command.motor_A1, command.motor_A2, command.motor_B1, command.motor_B2);
      setWeaponAngle(command.weapon);
    }
  }
  if (!refereeAllowsDriving()) stopEverything();   // frozen, or waiting for GO

  // 2. Failsafe: too long without a packet means the link is down, so stop
  bool linked = everReceived && millis() - lastPacketTime <= FAILSAFE_TIMEOUT_MS;
  if (wasLinked && !linked) {
    stopEverything();
    if (DEBUG_MODE) Serial.printf("[DRIVE] Controller signal lost (last heard at %d dBm). Motors stopped.\n", signalDbm);
  }
  bool justLinked = linked && !wasLinked;
  static uint32_t linkedAt = 0;
  if (justLinked) linkedAt = millis();
  wasLinked = linked;
  if (justLinked && DEBUG_MODE) Serial.println("[DRIVE] Controller connected.");

  // 3. Telemetry: at once when the link comes up, then on a steady beat
  if (linked && (justLinked || millis() - lastTelemetry >= TELEMETRY_PERIOD_MS)) {
    lastTelemetry = millis();
    sendTelemetry(true);
  }

  // 3b. Sounds (only while standing still)
  if (!linked) soundFlags = 0;
  updateSounds(linked, justLinked);

  // 4. Show how things are going
  bool mismatch = checkMismatch();
  if (linked && refereeState() == STATE_FROZEN)    showLed(LED_FROZEN);
  else if (linked && refereeState() == STATE_COUNTDOWN) showLed(LED_COUNTDOWN);
  else if (linked && millis() - linkedAt < CAR_ID_SHOW_MS) showLed(LED_CAR_ID);
  else if (linked)   showLed(batteryIsLow() ? LED_BATTERY_LOW : LED_CONNECTED);
  else if (mismatch) showLed(LED_MISMATCH);
  else               showLed(LED_NO_CONTROLLER);

  // 5. Left on and forgotten? Save the battery.
  sleepWhenForgotten(linked || mismatch);
}

// Returns true while our controller is sending another protocol version. Now and
// then it answers with one of our own packets, so the controller can see the
// mismatch too and show it on its screen.
bool checkMismatch() {
  static bool     everSeen  = false;
  static uint32_t lastSeen  = 0;
  static uint32_t lastReply = 0;

  if (mismatchFlag) {
    mismatchFlag = false;
    bool firstTime = !everSeen;
    everSeen = true;
    lastSeen = millis();
    if (firstTime || millis() - lastReply >= MISMATCH_REPLY_MS) {
      lastReply = millis();
      Serial.printf("[WARN] The controller runs a different protocol version (this car is v%d). Update both.\n",
                    PROTOCOL_VERSION);
      sendTelemetry(false);   // a normal packet, so older firmware can hear it
    }
  }
  return everSeen && millis() - lastSeen < MISMATCH_SHOW_MS;
}
