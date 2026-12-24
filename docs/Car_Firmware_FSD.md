# Car Receiver Firmware – Functional Specification

Dec 24, 2026 · @Hog

This document describes what the car receiver firmware (Dec 24, 2026 code, protocol version 3) does today and what is still open. Past changes are in `CHANGELOG.md`. The car and controller must run the same protocol version; both carry an identical `Protocol.h`. It is one of four specifications: Car Firmware (this one), Controller Firmware, Car Hardware and Controller Hardware.

## 1. Scope

- **Covers:** the car sketch `ESP_NOW_CAR.ino` with `DriveMode`, `BindingMode`, `Motors`, `Radio`, `Storage`, `StatusLed`, `Battery` and `HardwareConfig.h`.
- **Does not cover:** pins, power and parts (Car Hardware FSD), or the controller side of the protocol (Controller Firmware FSD).
- **Status:** Draft 1.3, as-built. It describes what the code does, not what it should do. Unknowns are marked **\[?\]**.

## 2. What the Car Firmware Does

1. Pairs with exactly one controller over ESP-NOW and remembers its MAC address in flash.
2. Accepts drive and weapon commands only from that controller.
3. Drives two DC motors through a DRV8833 H-bridge and one hobby servo.
4. Stops both motors and returns the weapon to 0° if no valid packet arrives for 250 ms.
5. Replies with battery voltage and signal strength (telemetry) when the link comes up and every 200 ms after that. The controller treats these replies as proof the car is listening.

## 3. Change History

See `CHANGELOG.md`. IDs such as O-07 and N-06 refer to Section 12.

## 4. Hardware Dependencies

The firmware reaches hardware only through macros in `HardwareConfig.h`. GPIO numbers for each board revision are in the Car Hardware FSD.

| Macro | Role |
| --- | --- |
| `A1Pin`, `A2Pin` | Motor A inputs (PWM) |
| `B1Pin`, `B2Pin` | Motor B inputs (PWM) |
| `WeaponPin` | Servo signal (50 Hz PWM) |
| `BindPin` | Bind button, active low, internal pull-up |
| `BATTERY_ADC_PIN` | Battery divider input (ratio 2:1) |
| `STATUS_LED` | Status LED pin |
| `STATUS_LED_ACTIVE_LOW` / `STATUS_LED_RGB` | LED type: plain LED on when LOW (V2, V3) or WS2812 (V4) |
| `STATUS_LED_COLOR_ORDER` | Colour order of the WS2812 (V4) |
| `BOARD_VERSION_STR` | Printed at boot |
| `BOARD_DESCRIPTION` | Shown on the web flasher page |

**Revision selection:** uncomment one `#define HARDWARE_Vx` line at the top of `ESP_NOW_CAR.ino`. The GitHub flasher build passes `-DHARDWARE_Vx` instead, so all three lines are committed as comments. The build stops with an error if no board, or more than one, is chosen.

## 5. Software Structure

| File | Role |
| --- | --- |
| `ESP_NOW_CAR.ino` | Board choice, `setup()`, `loop()` dispatch |
| `Protocol.h` | Packet struct, packet types, version, binding channel, telemetry rate. Identical copy in the controller repo. |
| `DriveMode.ino` | Receive callback, link status, failsafe, telemetry, mismatch reply |
| `BindingMode.ino` | Pairing: listen, answer, save |
| `Motors.ino` | Motor and servo PWM, clamps, deadband, gradual slowing down, `stopEverything()` |
| `Radio.ino` | `startRadio()`, `addPeer()`, `setLongRange()`, used by both modes |
| `Battery.ino` | Non-blocking battery average, the low-battery state and the motor power limit |
| `PowerSave.ino` | Deep sleep for a car that was left on |
| `Storage.ino` | Reads and writes the pairing record |
| `StatusLed.ino` | `showLed()`: the LED patterns, and the one place that knows the LED type |
| `HardwareConfig.h` | Pin and revision macros |

Built with Arduino-ESP32 core 3.3.12. The design is a cooperative loop. ESP-NOW callbacks run in the Wi-Fi task and pass data to `loop()` through globals.

| Shared variable | `volatile` | Written by | Read by |
| --- | --- | --- | --- |
| `newPacketFlag` | Yes, plus `rxMux` | Drive callback | Drive loop |
| `receivedPacket` | Guarded by `rxMux` | Drive callback | Drive loop (takes a copy) |
| `signalDbm` | Yes | Drive callback | `sendTelemetry()` |
| `mismatchFlag` | Yes | Drive callback | Drive loop |
| `candidateMac`, `candidateChannel`, `candidateRssi` | Guarded by `rxMux`; fixed once `controllerChosen` is set | Binding callback | Binding loop |
| `candidateHeard`, `pairConfirmed` | Yes | Binding callback | Binding loop |
| `controllerChosen` | Yes, plus `rxMux` | Binding loop | Binding callback |

The mode is chosen once in `setup()` and changes only by restart.

## 6. Communication Protocol

### 6.1 Radio

- Wi-Fi station mode, 20 dBm, ESP-NOW, no encryption, Wi-Fi power saving off.
- **Long Range mode:** the radio hears normal packets and Espressif Long Range packets. Telemetry is sent in Long Range at 500 kbit/s. Pairing and mismatch replies are normal packets at 1 Mbit/s, because firmware before version 3 cannot hear Long Range.
- **Binding channel:** 1 (`BINDING_CHANNEL`).
- **Driving channel:** the channel the controller sent during pairing (1, 6 or 11), saved in flash. A pairing made by older firmware has no saved channel; then the old rule applies: last byte of the controller's MAC modulo 3: 0 → channel 1, 1 → channel 6, 2 → channel 11.

### 6.2 Packet

One packed struct, defined in `Protocol.h`, is used in both directions (28 bytes: 3 bytes, six 32-bit ints and 1 byte). A packet is accepted only if it is exactly 28 bytes and starts with `PROTOCOL_VERSION` (3). The older packets (version 1, 25 bytes, and version 2, 27 bytes) are ignored.

| Field | Type | Meaning |
| --- | --- | --- |
| `protocolVersion` | uint8 | Always `PROTOCOL_VERSION` |
| `packetType` | uint8 | See 6.3 |
| `channel` | uint8 | Bind request, acknowledgement and confirmation: the drive channel. Otherwise 0. |
| `motor_A1`, `motor_A2` | int | Motor A PWM, 0–255 |
| `motor_B1`, `motor_B2` | int | Motor B PWM, 0–255 |
| `weapon` | int | Servo angle, 0–180 |
| `battery` | int | Battery voltage in mV (telemetry only) |
| `signal` | int8 | How strongly the car hears the controller, in dBm (telemetry only) |

### 6.3 Modes and messages

| Type | Name | From, to | When |
| --- | --- | --- | --- |
| 0 `PKT_BIND_REQUEST` | Bind request | Controller to broadcast, channel 1. Carries the drive channel. | Repeated by the controller while binding |
| 1 `PKT_DRIVE` | Drive | Controller to car | 20 ms active, 50 ms idle, 100 ms after 3 s without a reply (controller side) |
| 2 `PKT_BIND_ACK` | Bind acknowledgement | Car to the chosen controller, unicast. Echoes the drive channel. | Every 100 ms until confirmed |
| 3 `PKT_BIND_CONFIRM` | Bind confirmed | Controller to car, unicast. Carries the drive channel. | Every 100 ms for 1.5 s after the acknowledgement |
| 4 `PKT_TELEMETRY` | Telemetry | Car to controller | On link-up, then every 200 ms while linked. Also once a second while the controller is sending another protocol version. |

The controller shows CONNECTED only while telemetry keeps arriving, so the telemetry doubles as the car's "I am listening" reply.

## 7. Operating Modes

### 7.1 Boot

1. Set all four motor pins and the weapon pin LOW as outputs, before anything else. Release the pin hold used in sleep and set the CPU to 80 MHz.
2. Start Serial at 115200, set the bind pin to pull-up, turn the LED off, wait 100 ms.
3. Print the board name, build date, commit (flasher builds that pass `BUILD_COMMIT`) and protocol version.
4. Bind pin LOW, or no usable pairing saved: Binding Mode. Otherwise: Normal Mode.
5. Turn on the loop watchdog: if `loop()` does not finish a pass within 5 s, the chip restarts.

Each pass of `loop()` ends with a 1 ms rest. Serial output waits at most about 100 ms if a connected monitor stops reading.

### 7.2 Normal setup

1. Read the reset reason. After a brownout, limit the motors to 50% (7.8). Attach PWM: four motor pins at 20 kHz, 8-bit, motors braked. Servo pin at 50 Hz, 14-bit (the ESP32-C3 maximum), set to 0°. A failed attach prints an error.
2. Start the radio on the saved drive channel (restart on failure) and add the controller as a unicast peer.
3. Receive callback: ignore packets not from the paired MAC. From that MAC, a packet of the wrong size or version sets `mismatchFlag`. A current drive packet is copied and `newPacketFlag` set under the `rxMux` lock.

### 7.3 Normal loop

Each pass:

1. **Battery.** `updateBattery()` takes one reading if 10 ms have passed and updates the low-battery state and the power limit (7.8). `updateMotors()` moves each motor toward its target (7.4).
2. **Command handling** (if `newPacketFlag` is set): take a copy of the packet under `rxMux`, clear the flag, record the time, apply the power limit (7.8), then 7.4.
3. **Link status and failsafe.** Linked means at least one packet has been received and the last one was processed within the last 250 ms. When the link drops, both motors brake and the weapon goes to 0°, once.
4. **Telemetry.** When the link comes up, and then every 200 ms while linked: send the battery voltage (7.8) and the signal strength of the last drive packet to the paired MAC as `PKT_TELEMETRY`, in Long Range.
5. **Mismatch.** If `mismatchFlag` is set: clear it, note the time, and at most once a second print a warning and send one normal (not Long Range) telemetry packet so the controller can show the mismatch.
6. **LED.** See 7.9.
7. **Sleep.** See 7.10.

### 7.4 Command handling

1. Clamp each motor value to 0–255.
2. Values below 15 become 0 (deadband).
3. If both inputs of one motor are above 0, the motor stops. Otherwise the two values become one target, −255 to 255.
4. Move each motor to its target, as described below.
5. Clamp the weapon angle to 0–180 and map it to a 1000–2000 µs pulse at 50 Hz (14-bit duty 819 to 1638).

**Drive and brake (slow decay).** One input of the motor stays on. The other carries the inverted PWM, so the motor is driven for part of each period and shorted (braked) for the rest. Target 0 keeps both inputs on: a full brake. Until the first PWM is attached, and while pairing, both inputs are 0 (coast).

Why not drive and coast (fast decay), as before Dec 24, 2026: the current then drops to zero in every pause, so there is little pull at low power, and less still at a higher PWM frequency. In a simulation with typical 6 V N20 values, a car needed roughly 35 to 65% power to start moving with drive and coast at 5 kHz, and about 25% with drive and brake, at 5 or 20 kHz. This has not been measured on a real car.

**Slowing down.** A motor turning faster than its power asks for returns current to `VM`. The boost converter cannot absorb it, so `VM` rises, in the same simulation to 25 V and more in the worst case. The DRV8833 is rated for 11.8 V, its sleep input (tied to `VM` on this board) for 7 V, and the servo for about 6 V. A full brake returns almost nothing. So for each motor:

| Wanted | How |
| --- | --- |
| Faster | At once |
| Stop | Full brake at once |
| Other direction | Full brake until the estimated speed is 64 or less, then at once |
| Slower, above half power | Power falls gradually: full power to zero in 1000 ms, or in 400 ms while the other motor steadily gets 200 or more |
| Slower, at or below half power | Full brake until the estimated speed is down to the new power. Not needed if the estimate is at most 1.25 times the new power |
| Faster after the failsafe, or in the first packet after power-on | Gradually, zero to full power in 500 ms, until both motors reach their targets once or a stop packet arrives. The controller's own ramp may still be at full power then |

The car cannot measure motor speed. It keeps a high estimate: at least the present power, falling to 1/e in 100 ms of full brake, or from full to zero in 1300 ms without a brake.

With these rules, `VM` stayed at or below 6.5 V in 41 simulated situations with 8 combinations of a typical motor with a light to heavy car, and at or below 7.3 V when the motor values were varied further. This is a simulation, not a measurement (O-19).

### 7.5 Binding setup

Start the radio on channel 1.

- **Receive callback** (current protocol only): until a controller is chosen, each bind request with a valid drive channel is compared by signal strength (RSSI), and the strongest sender's MAC and channel are kept. After that, a bind confirmation from the chosen MAC with the same channel sets `pairConfirmed`.

### 7.6 Binding loop

1. Show the pairing pattern on the LED.
2. **Listen.** If no request is heard and 60 s have passed since power-on, restart. After the first request, listen for 1 more second, then choose the strongest controller and add it as a unicast peer on channel 1.
3. **Answer.** Send a bind acknowledgement (echoing the channel) to the chosen MAC every 100 ms. If it is not confirmed within 5 s, that controller probably chose another car: forget it and go back to step 2.
4. **Save.** On confirmation, write the pairing record. Saved: LED solid for 1.5 s. Failed: print an error and blink for 3 s; the old pairing is kept. Then restart.

### 7.7 States

| State | Entry | Exit |
| --- | --- | --- |
| Binding | Bind button held at power-up, or no usable pairing saved | Confirmed pair then restart, or 60 s without success then restart |
| Normal, not linked | Normal setup done, no packet for more than 250 ms | A valid drive packet |
| Normal, linked | Valid packet within 250 ms | 250 ms of silence |

### 7.8 Battery

The battery is read under load, so its voltage dips while the motors pull. The firmware uses two numbers:

- **Reported voltage:** the highest 160 ms average of the last 60 s. A driver lets go of the stick now and then, so this is close to the voltage without load. It is sent as telemetry and used for the warning: on below 3600 mV, off above 3700 mV. The controller uses the same two levels. Driving for more than a minute without letting go still reads low.
- **Voltage right now:** the average of the last 4 readings (40 ms). It sets the power limit.

**Power limit.** Below 3000 mV the limit falls by 0.75 points per reading (every 10 ms), so from 100% to 0 in 1.3 s. That is about how fast a rolling motor slows down by itself. A faster fall would run ahead of the motors and make the car brake. Above 3150 mV, and only while the controller asks for motor power, it rises by 0.1 point per reading. Both motors are scaled by the same percentage, so steering is kept. A value above 15 is never scaled below 15, because the motor code treats less as a stop.

**After a brownout restart** the limit cannot rise above 50%, and the LED shows the low-battery pattern, until the car is switched off and on.

When the reported voltage is below 2500 mV the car assumes there is no battery (USB power only): no warning and no limit.

The levels were chosen with a computer model of a 500 mAh cell, the booster and two motors, not measured on a car.

### 7.9 Status LED

| State | Pattern | Colour (V4) |
| --- | --- | --- |
| Linked | Solid | Green |
| Linked, battery low | On 850 ms, off 150 ms | Orange |
| Not linked | 500 ms on, 500 ms off | Yellow |
| Not linked, mismatched packet in the last 1.5 s | Two 120 ms flashes every 1.2 s | Red |
| Binding | 50 ms on, 50 ms off | Blue |
| Pairing saved | Solid for 1.5 s | Green |
| Pairing not saved | 250 ms on, 250 ms off, for 3 s | Red |

### 7.10 Sleep

After 10 minutes without a drive packet or a mismatched packet from the paired controller, in Normal Mode, the car turns off the LED and the radio, sets the motor and servo pins LOW, holds them there and enters deep sleep. Nothing wakes it but switching it off and on, or RST. The timer restarts while a USB host is connected, because a sleeping chip cannot be flashed. Binding Mode does not sleep.

## 8. Functional Requirements

| ID | Requirement |
| --- | --- |
| CF-01 | All motor and weapon pins shall be driven LOW as outputs immediately after reset. |
| CF-02 | The car shall enter Binding Mode if the bind button is held at power-up. |
| CF-03 | The car shall enter Binding Mode if no non-zero controller MAC is stored. |
| CF-04 | Otherwise the car shall start in Normal Mode. |
| CF-05 | If ESP-NOW fails to initialize, the car shall restart. |
| CF-06 | The car shall ignore any packet that is not exactly the current packet size with the current `PROTOCOL_VERSION`. |
| CF-07 | The car shall restart if the main loop is stuck for 5 s. |
| CF-10 | In Binding Mode the car shall listen on channel 1 for bind requests with a valid drive channel, keep listening for 1 s after the first, and choose the sender with the strongest signal. |
| CF-11 | After choosing a controller the car shall send bind acknowledgements to that MAC every 100 ms, echoing the channel. |
| CF-12 | Pairing shall complete only when a bind confirmation with the same channel arrives from the chosen MAC. |
| CF-13 | On completion the car shall store the MAC and drive channel as one record (namespace `rc_car`, key `pairing`), show the result on the LED and restart. |
| CF-14 | If no confirmation arrives within 5 s of choosing a controller, the car shall listen for bind requests again. It shall restart if it is not paired after 60 s. |
| CF-15 | Binding Mode shall be shown by a 10 Hz LED toggle. |
| CF-20 | Normal Mode shall use the saved drive channel, or, if none is saved, the channel derived from the stored MAC (1, 6 or 11). |
| CF-21 | The car shall act only on current-protocol drive packets from the stored MAC. |
| CF-22 | Motor values shall be clamped to 0–255, with values below 15 treated as 0. |
| CF-23 | If both inputs of a motor are non-zero, both shall be set to 0. |
| CF-24 | The weapon angle shall be clamped to 0–180 and output as a 50 Hz servo pulse of 1–2 ms. |
| CF-26 | The weapon shall be at 0° at power-on in Normal Mode and shall return to 0° when the link is lost. |
| CF-25 | Motor PWM shall be 20 kHz at 8-bit resolution, switching between drive and brake. |
| CF-27 | A motor shall slow down only as described in Section 7.4, so that it returns as little current as possible to `VM`. |
| CF-28 | After the failsafe has stopped the car, power shall rise no faster than full scale in 500 ms until the targets are reached once. |
| CF-30 | If no valid packet arrives for more than 250 ms, or none has arrived since boot, both motors shall be braked. |
| CF-31 | The LED shall show the patterns in Section 7.9. |
| CF-32 | The failsafe shall be evaluated on every pass of the main loop. |
| CF-40 | While linked the car shall send battery voltage and signal strength to the stored MAC when the link comes up and every 200 ms. |
| CF-41 | The reported voltage shall be the highest value in the last 60 s of the running average of 16 calibrated readings (one every 10 ms, without blocking the loop) times 2, capped to 0–4200 mV. |
| CF-42 | Telemetry shall use `PKT_TELEMETRY`. |
| CF-43 | No telemetry shall be sent while the link is down, except one packet a second while the stored controller is sending another protocol version. |
| CF-44 | While linked, the LED shall warn when the reported voltage is below 3600 mV, until it is above 3700 mV, and after a brownout restart. |
| CF-45 | Motor power shall be reduced while the battery is below 3000 mV under load, and restored slowly above 3150 mV. |
| CF-46 | In Normal Mode the car shall enter deep sleep with all outputs held LOW after 10 minutes without its controller, unless a USB host is connected. |
| CF-50 | The car shall print startup information, warnings and errors to Serial at 115200 baud, plus extra detail when `DEBUG_MODE` is true. |

## 9. Key Parameters

| Parameter | Value |
| --- | --- |
| Failsafe timeout | 250 ms |
| Protocol version | 3 |
| Telemetry period | 200 ms |
| Motor deadband | 15 of 255 |
| Motor PWM | 20 kHz, 8-bit, drive and brake |
| Easing off above half power | 1000 ms for full power, 400 ms while the other motor pulls hard |
| Speeding up after a lost signal | 500 ms for full power |
| Speed estimate | 100 ms (1/e) while braking, 1300 ms full to zero otherwise |
| Servo PWM | 50 Hz, 14-bit, duty 819–1638 |
| Weapon rest angle | 0° |
| Battery averaging | Last 16 samples, one every 10 ms; highest average of 60 s is reported |
| Battery cap | 4200 mV |
| Battery low / recovered | 3600 mV / 3700 mV |
| Power limit falls / rises | below 3000 mV / above 3150 mV |
| Power limit after a brownout | 50% until the next power-on |
| Sleep | after 10 min without the controller |
| CPU clock | 80 MHz |
| Bind request wait | 60 s |
| Controller comparison time | 1 s |
| Handshake timeout (after choosing) | 5 s, then listen again |
| Acknowledgement interval | 100 ms |
| Post-pairing delay | 1.5 s (3 s if not saved) |
| Loop watchdog | 5 s |
| TX power | 20 dBm |
| Radio mode | Long Range, 500 kbit/s; normal, 1 Mbit/s, for pairing and mismatch replies |
| Binding channel | 1 |
| Driving channels | 1, 6, 11 (saved at pairing) |

## 10. Storage

- `Preferences` namespace `rc_car`, one record: `pairing` (7 bytes: controller MAC, then drive channel).
- Older firmware saved two records, `controller_mac` (6 bytes) and sometimes `drive_ch` (1 byte). They are still read when there is no `pairing` record, and removed after the next successful pairing.
- A missing or all-zero MAC counts as unpaired.
- The record is written only after a confirmed pairing. It is one write, so a failure keeps the old pairing complete.
- The only way to change pairing is to pair again.

## 11. Safety Behavior

- Outputs are low from reset until PWM is attached.
- Motors stop within about 250 ms of link loss. While the controller menu is open they are stopped too: a controller sends stop packets, or nothing at all if its firmware is older.
- Both bridge inputs can never be driven at once.
- If the firmware gets stuck, the watchdog restarts the chip within about 5 s, which stops the motors.
- The weapon moves to 0° at power-on and when the link is lost, so 0° must be its safe position.
- There is no hard low-battery cutoff. The LED and the controller warn the driver, and the motors get weaker as the battery runs empty (7.8).
- In sleep all outputs are held LOW.

## 12. Remaining Observations

Severity is my estimate. Themes follow your priorities: Clarity, Pairing, Latency.

| ID | Severity | Theme | Status | Observation |
| --- | --- | --- | --- | --- |
| N-06 | Low | Safety | Optional | **Authentication is by MAC address only.** A device that copies the controller's MAC could send commands, and there is no sequence number against replay. ESP-NOW encryption with a per-pair key would harden this. Optional for a club setting. |
| O-10 | Low | Clarity | Open | **GPIO20 shares UART0 RX** on V2 (motor B input 1). Arduino IDE (MakerGO ESP32 C3 SuperMini) and the GitHub flasher build both set "USB CDC On Boot" to Enabled, so Serial goes over USB, not GPIO20. Still to confirm on a web-flashed V2 car. V3 and V4 avoid it. |
| O-15 | Low | Clarity | Open | **Channel is set after `esp_now_init()`.** Works, but verify the order. |
| O-16 | Low | Clarity | Deferred | **Servo pulse is 1–2 ms.** An MG90S usually spans about 0.5–2.4 ms, so the full 180° is not reached. Deferred with the weapon design. |
| O-19 | Medium | Safety | Open | **`VM` while slowing down is only simulated.** Measure it with a meter that holds the maximum, or a scope, while easing off from full speed. A larger capacitor on `VM` (car hardware H-07) helps a little. A clamp on `VM` on the next board would help most. |

## 13. Open Questions

1. **Toolchain.** Core 3.3.12, board MakerGO ESP32 C3 SuperMini, "USB CDC On Boot" Enabled. The GitHub flasher build uses the same settings (pinned in `.github/workflows/build.yml`).
2. **V4 LED colour order.** Set to RGB, as in the Arduino core's own ESP32-C3 Zero board file. If "connected" shows red instead of green on a real V4, change `STATUS_LED_COLOR_ORDER` to `LED_COLOR_ORDER_GRB`.
3. **Weapon.** The servo pulse range (O-16), and whether 0° is still the right rest angle, when the flipper is designed.
4. **Drive and brake at 20 kHz.** To be confirmed on a real car: low-speed pull, how hard it brakes, and `VM` while slowing down (O-19).
