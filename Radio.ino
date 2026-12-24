/**
 * ==============================================================================
 * Radio.ino - Starting ESP-NOW, used by both modes
 * ==============================================================================
 */

// Starts the radio on one Wi-Fi channel. Restarts the car if that fails.
void startRadio(uint8_t channel) {
  WiFi.mode(WIFI_STA);
  WiFi.setSleep(false);                  // keep the radio awake so no packet is missed
  WiFi.setTxPower(WIFI_POWER_19_5dBm);

  if (esp_now_init() != ESP_OK) {
    Serial.println("[ERR] ESP-NOW did not start. Restarting...");
    delay(500);
    ESP.restart();
  }
  esp_wifi_set_channel(channel, WIFI_SECOND_CHAN_NONE);
}

// ESP-NOW can only send to a device that was added as a "peer" first.
void addPeer(const uint8_t *mac, uint8_t channel) {
  esp_now_peer_info_t peer = {};
  memcpy(peer.peer_addr, mac, 6);
  peer.channel = channel;
  peer.ifidx   = WIFI_IF_STA;
  peer.encrypt = false;
  if (esp_now_add_peer(&peer) != ESP_OK) Serial.println("[ERR] Could not add the controller as a peer.");
}

// Prints a label, a MAC address and a drive channel on one line
void printController(const char *label, const uint8_t *mac, uint8_t channel) {
  Serial.printf("%s %02X:%02X:%02X:%02X:%02X:%02X (drive channel %d)\n",
                label, mac[0], mac[1], mac[2], mac[3], mac[4], mac[5], channel);
}
