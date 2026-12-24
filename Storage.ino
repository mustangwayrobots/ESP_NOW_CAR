/**
 * ==============================================================================
 * Storage.ino - Remembers the paired controller while the power is off
 * ==============================================================================
 * The pairing is one 7-byte record: the controller's MAC address (6 bytes) and
 * the drive channel (1 byte). One record means it is saved completely or not at all.
 *
 * Older firmware used two records, "controller_mac" and "drive_ch". They are
 * still read, so cars paired before this change stay paired.
 */
Preferences nvStorage;
const char *STORAGE_NAME = "rc_car";

bool isUsableMac(const uint8_t *mac) {
  for (int i = 0; i < 6; i++) if (mac[i] != 0) return true;
  return false;   // all zeros
}

// The oldest pairings have no saved channel. Both sides then work it out from the controller's MAC.
uint8_t channelFromMac(const uint8_t *mac) {
  const uint8_t channels[] = { 1, 6, 11 };
  return channels[mac[5] % 3];
}

// Reads the saved pairing. Returns false if the car has never been paired.
bool readPairing(uint8_t *macOut, uint8_t &channelOut) {
  uint8_t record[7] = {};

  nvStorage.begin(STORAGE_NAME, true);   // true = read only
  if (nvStorage.isKey("pairing")) {
    nvStorage.getBytes("pairing", record, sizeof(record));
  } else if (nvStorage.isKey("controller_mac")) {
    nvStorage.getBytes("controller_mac", record, 6);
    record[6] = nvStorage.getUChar("drive_ch", 0);
  }
  nvStorage.end();

  if (!isUsableMac(record)) return false;
  memcpy(macOut, record, 6);
  channelOut = isDriveChannel(record[6]) ? record[6] : channelFromMac(record);
  return true;
}

// Saves a pairing. Returns false if it could not be saved; the old pairing is then kept.
bool writePairing(const uint8_t *mac, uint8_t channel) {
  uint8_t record[7];
  memcpy(record, mac, 6);
  record[6] = channel;

  nvStorage.begin(STORAGE_NAME, false);
  bool saved = nvStorage.putBytes("pairing", record, sizeof(record)) == sizeof(record);
  if (saved) {   // the old records are out of date now
    if (nvStorage.isKey("controller_mac")) nvStorage.remove("controller_mac");
    if (nvStorage.isKey("drive_ch"))       nvStorage.remove("drive_ch");
  }
  nvStorage.end();
  return saved;
}
