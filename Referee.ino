/**
 * ==============================================================================
 * Referee.ino - Car colour and number, and the teacher's freeze and match commands
 * ==============================================================================
 * Car colour and number: made from this board's own MAC address, so every car has
 * a fixed name like "Green 7". It is sent in the telemetry. The controller shows it
 * when it connects and the car's colour LED shows the colour for a moment.
 *
 * Referee: a teacher's controller can freeze every car of the class, release them,
 * or start a match (3-2-1, GO, the match time, then freeze). A car obeys only if the
 * referee's class code is not 0 and is the same code that the car's own controller
 * sends in every drive packet. So there is nothing to set on the car itself.
 * A frozen car frees itself 2 minutes after the freeze began on the teacher's clock (the repeats carry the time left), whatever the referee does. Every
 * new press of freeze on the referee's controller has its own number (matchId), and starts a
 * new 2 minutes. The referee repeats the same freeze for those 2 minutes, so a car that is
 * switched off and on freezes again as soon as its controller connects, but a repeat of an
 * old freeze never holds a car longer.
 */
const uint32_t FREEZE_MAX_MS = 2UL * 60 * 1000;    // a frozen car frees itself this long after the freeze began
const uint32_t REF_MAX_GO_MS     = 10000;           // longest countdown a car accepts
const uint32_t REF_MAX_MATCH_SEC = 3600;            // longest match a car accepts

static volatile uint8_t classCodeSeen = 0;         // class code in the last drive packet (written by the radio callback)
static RC_Packet_Structure refereePacket;          // the last referee packet (guard with rxMux)
static volatile bool refereePending = false;

static uint8_t  refState    = STATE_FREE;
static uint32_t stateSince  = 0;                   // when the state began
static uint32_t freezeUntil = 0;                   // FROZEN: the car frees itself then
static uint32_t goAt        = 0;                   // COUNTDOWN: when the match starts
static uint32_t endAt       = 0;                   // MATCH: when it ends
static uint8_t  lastMatchId = 0;
static uint8_t  lastFreezeId = 0;
static bool     haveFreezeId = false;
static bool     haveMatchId = false;

// Makes the colour and number from the MAC address. Wi-Fi must be on first.
void startCarId() {
  uint8_t mac[6];
  WiFi.macAddress(mac);
  uint32_t hash = 2166136261u;                     // FNV-1a
  for (int i = 0; i < 6; i++) hash = (hash ^ mac[i]) * 16777619u;
  carId = (hash & 7) | ((1 + (hash >> 3) % 999) << 3);  // 7992 names: 30 cars in one room share a name only about 5% of the time
}

uint8_t carColor()  { return carId & 7; }
uint8_t carNumber() { return carId >> 3; }

// Called from the radio callback for every drive packet of our controller
void noteClassCode(uint8_t code) { classCodeSeen = code; }

// Called from the radio callback: a referee packet from anyone. Only copies it.
void offerRefereePacket(const RC_Packet_Structure *packet) {
  uint8_t code = classCodeSeen;
  if (code == 0 || packet->classCode != code) return;    // not our class
  portENTER_CRITICAL(&rxMux);
  refereePacket  = *packet;
  refereePending = true;
  portEXIT_CRITICAL(&rxMux);
}

uint8_t refereeState() { return refState; }

// True while the car may drive: nobody froze it and no match is waiting to start
bool refereeAllowsDriving() { return refState == STATE_FREE || refState == STATE_MATCH; }

static void setState(uint8_t state) {
  refState   = state;
  stateSince = millis();
  if (state == STATE_FROZEN) freezeUntil = stateSince + FREEZE_MAX_MS;
  const char *names[] = {"FREE", "FROZEN", "COUNTDOWN", "MATCH"};
  Serial.printf("[REF] %s\n", names[state]);
}

// Call on every loop pass
void updateReferee() {
  uint32_t now = millis();

  if (refereePending) {
    RC_Packet_Structure p;
    portENTER_CRITICAL(&rxMux);
    p = refereePacket;
    refereePending = false;
    portEXIT_CRITICAL(&rxMux);

    if (p.refCommand == REF_FREEZE) {
      bool sameFreeze = haveFreezeId && p.matchId == lastFreezeId;
      uint32_t left = min((uint32_t)p.refGoMs * 10, FREEZE_MAX_MS);   // the teacher's clock: a restarted car never holds on longer
      if (!sameFreeze) {                             // a new freeze, even if already frozen
        haveFreezeId = true;
        lastFreezeId = p.matchId;
        if (left > 0) { setState(STATE_FROZEN); freezeUntil = now + left; }
      }                                              // a repeat of the same freeze changes nothing
    } else if (p.refCommand == REF_RELEASE) {
      haveMatchId = false;
      // the last freeze number is kept: a late copy of that freeze must not freeze the car again
      if (refState != STATE_FREE) setState(STATE_FREE);
    } else if (p.refCommand == REF_MATCH) {
      bool sameMatch = haveMatchId && p.matchId == lastMatchId;
      if (!sameMatch) {                              // a new match
        haveMatchId = true;
        lastMatchId = p.matchId;
        setState(STATE_COUNTDOWN);
      }
      if (refState == STATE_COUNTDOWN) {             // every copy sets the start time again, so the cars stay in step
        goAt  = now + min((uint32_t)p.refGoMs, REF_MAX_GO_MS);   // a stray packet cannot hold a car for long
        endAt = goAt + min((uint32_t)p.refMatchSec, REF_MAX_MATCH_SEC) * 1000;
      }
    }
  }

  if (refState == STATE_COUNTDOWN && (int32_t)(now - goAt) >= 0)  setState(STATE_MATCH);
  if (refState == STATE_MATCH     && (int32_t)(now - endAt) >= 0) setState(STATE_FROZEN);
  if (refState == STATE_FROZEN    && (int32_t)(now - freezeUntil) >= 0) setState(STATE_FREE);
}
