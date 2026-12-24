/**
 * ==============================================================================
 * Radio.ino - Starting ESP-NOW, used by both modes
 * ==============================================================================
 */

// Starts the radio on one Wi-Fi channel. Restarts the car if that fails.
void startRadio(uint8_t channel) {
  WiFi.mode(WIFI_STA);
  WiFi.setSleep(false);                  // keep the radio awake so no packet is missed
  WiFi.setTxPower(WIFI_POWER_20dBm);     // full power (19.5 would be rounded down to 18)
  // Hear Long Range packets as well as normal ones
  if (esp_wifi_set_protocol(WIFI_IF_STA, WIFI_PROTOCOL_11B | WIFI_PROTOCOL_11G |
                                         WIFI_PROTOCOL_11N | WIFI_PROTOCOL_LR) != ESP_OK) {
    Serial.println("[ERR] Could not turn on Long Range mode.");
  }

  if (esp_now_init() != ESP_OK) {
    Serial.println("[ERR] ESP-NOW did not start. Restarting...");
    delay(500);
    ESP.restart();
  }
  esp_wifi_set_channel(channel, WIFI_SECOND_CHAN_NONE);
}

// ESP-NOW can only send to a device that was added as a "peer" first.
void addPeer(const uint8_t *mac, uint8_t channel) {
  if (esp_now_is_peer_exist(mac)) return;
  esp_now_peer_info_t peer = {};
  memcpy(peer.peer_addr, mac, 6);
  peer.channel = channel;
  peer.ifidx   = WIFI_IF_STA;
  peer.encrypt = false;
  if (esp_now_add_peer(&peer) != ESP_OK) Serial.println("[ERR] Could not add the controller as a peer.");
}

// Chooses how packets to one peer are sent from now on.
//   true  = Long Range mode: 500 kbit/s, reaches farther
//   false = normal packets: 1 Mbit/s, any firmware version can hear them
// Receiving needs no choice: startRadio() lets the radio hear both kinds.
void setLongRange(const uint8_t *mac, bool longRange) {
  esp_now_rate_config_t rate = {};
  rate.phymode = longRange ? WIFI_PHY_MODE_LR        : WIFI_PHY_MODE_11B;
  rate.rate    = longRange ? WIFI_PHY_RATE_LORA_500K : WIFI_PHY_RATE_1M_L;
  if (esp_now_set_peer_rate_config(mac, &rate) != ESP_OK) Serial.println("[ERR] Could not set the radio mode.");
}

// Prints a label, a MAC address and a drive channel on one line
void printController(const char *label, const uint8_t *mac, uint8_t channel) {
  Serial.printf("%s %02X:%02X:%02X:%02X:%02X:%02X (drive channel %d)\n",
                label, mac[0], mac[1], mac[2], mac[3], mac[4], mac[5], channel);
}
