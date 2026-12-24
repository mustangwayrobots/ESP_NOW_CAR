/**
 * ==============================================================================
 * BindingMode.ino - Pairs the car with a controller
 * ==============================================================================
 * 1. LISTEN   Wait up to 60 s for a pairing request. After the first one, keep
 *             listening for 1 more second and choose the controller with the
 *             strongest signal. In a full classroom that is normally the one
 *             right next to the car.
 * 2. ANSWER   Answer that controller every 100 ms until it confirms (up to 5 s). If it
 *             does not, it probably paired with another car, so go back to step 1.
 * 3. SAVE     Save the controller's address and drive channel, show the result on
 *             the LED, and restart into Drive Mode.
 *
 * After 60 s without success the car restarts, and any old pairing is kept.
 */
const uint32_t BIND_WAIT_MS      = 60000;   // wait this long for a request
const uint32_t BIND_COMPARE_MS   = 1000;    // then compare controllers for this long
const uint32_t BIND_CONFIRM_MS   = 5000;    // wait this long for the confirmation
const uint32_t ACK_SEND_MS       = 100;     // time between answers
const uint32_t RESULT_SHOW_MS    = 1500;    // show success this long
const uint32_t FAILURE_SHOW_MS   = 3000;    // show a failure this long

// Written by the radio callback until controllerChosen is set, then left alone
static uint8_t candidateMac[6];
static uint8_t candidateChannel = 0;
static int     candidateRssi    = 0;             // signal strength; closer to 0 is stronger
static volatile bool candidateHeard   = false;   // at least one controller has asked to pair
static volatile bool controllerChosen = false;   // set by the loop when listening is over
static volatile bool pairConfirmed    = false;   // the chosen controller heard our answer

// Runs inside the Wi-Fi task, so it only copies data and raises flags.
void onBindingPacket(const esp_now_recv_info_t *info, const uint8_t *data, int len) {
  if (!isCurrentProtocol(data, len)) return;
  const RC_Packet_Structure *packet = (const RC_Packet_Structure *)data;
  int rssi = info->rx_ctrl->rssi;

  portENTER_CRITICAL(&rxMux);
  if (packet->packetType == PKT_BIND_REQUEST && !controllerChosen && isDriveChannel(packet->channel)) {
    if (!candidateHeard || rssi > candidateRssi) {
      memcpy(candidateMac, info->src_addr, 6);
      candidateChannel = packet->channel;
      candidateRssi    = rssi;
      candidateHeard   = true;
    }
  }
  if (packet->packetType == PKT_BIND_CONFIRM && controllerChosen &&
      packet->channel == candidateChannel && memcmp(info->src_addr, candidateMac, 6) == 0) {
    pairConfirmed = true;
  }
  portEXIT_CRITICAL(&rxMux);
}

void setupBindingMode() {
  startRadio(BINDING_CHANNEL);
  esp_now_register_recv_cb(onBindingPacket);
  Serial.println("[BIND] Waiting for a controller. Keep it close to the car.");
}

void sendAnswer() {
  RC_Packet_Structure packet = {};
  setPacketHeader(packet, PKT_BIND_ACK, candidateChannel);   // send the channel back as a check
  esp_now_send(candidateMac, (const uint8_t *)&packet, sizeof(packet));
}

void finishPairing() {
  if (writePairing(candidateMac, candidateChannel)) {
    printController("[BIND] Paired and saved:", candidateMac, candidateChannel);
    showLedFor(LED_PAIR_OK, RESULT_SHOW_MS);
  } else {
    Serial.println("[ERR] The pairing could not be saved. The old pairing (if any) is kept.");
    showLedFor(LED_PAIR_FAILED, FAILURE_SHOW_MS);
  }
  ESP.restart();
}

void loopBindingMode() {
  static const uint32_t startTime = millis();
  static bool     comparing   = false;
  static uint32_t compareTime = 0;
  static uint32_t chosenTime  = 0;
  static uint32_t lastAnswer  = 0;

  showLed(LED_PAIRING);

  if (!controllerChosen) {
    // --- Step 1: LISTEN ---
    if (!candidateHeard) {
      if (millis() - startTime > BIND_WAIT_MS) {
        Serial.println("[BIND] Not paired within 60 s. Restarting...");
        ESP.restart();
      }
      return;
    }
    if (!comparing) {
      comparing   = true;
      compareTime = millis();
    }
    if (millis() - compareTime < BIND_COMPARE_MS) return;

    portENTER_CRITICAL(&rxMux);
    controllerChosen = true;   // from here the callback no longer changes the candidate
    portEXIT_CRITICAL(&rxMux);
    chosenTime = millis();
    printController("[BIND] Closest controller:", candidateMac, candidateChannel);
    if (DEBUG_MODE) Serial.printf("[BIND] Signal strength %d dBm\n", candidateRssi);
    addPeer(candidateMac, BINDING_CHANNEL);
  }

  // --- Step 3: SAVE ---
  if (pairConfirmed) finishPairing();

  // --- Step 2: ANSWER ---
  if (millis() - chosenTime > BIND_CONFIRM_MS) {
    Serial.println("[BIND] That controller did not confirm. Listening again...");
    portENTER_CRITICAL(&rxMux);
    if (!pairConfirmed) {        // unless the confirmation came in just now
      candidateHeard   = false;
      controllerChosen = false;
      comparing        = false;
    }
    portEXIT_CRITICAL(&rxMux);
    return;
  }
  if (millis() - lastAnswer >= ACK_SEND_MS) {
    lastAnswer = millis();
    sendAnswer();
  }
}
