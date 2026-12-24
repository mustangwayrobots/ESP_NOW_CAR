# Changelog

All notable changes to the car firmware. Newest first.
The car and the controller must run the same **protocol version**.

## Not released yet: smoother motors

- **No more motor whine:** the motors are now switched 20,000 times a second, which is too high to hear.
- **Much better slow driving.** The motors brake instead of coast between power pulses, so they pull at low power and speed follows the stick more evenly.
- **The car brakes when you let go of the stick**, and when the signal is lost. Before, it rolled on. The wheels also hold still while the car is stopped.
- After a short loss of signal the car speeds up gradually again. Before, it could jump straight back to full speed.
- Easing off without letting go slows the car down gently, and changing direction brakes first. This protects the motor driver.
- Run the **Trim test** again after updating: the trim you need may be different.
- Works with the current controller firmware. Pairing is kept.

## 2026-12-24

### Protocol version 3 (update the controller at the same time)
Cars that are already paired stay paired. Until both are updated, the car's LED shows the firmware mismatch signal and the car does not drive.
- **Longer range:** the car and controller now talk in Espressif's Long Range radio mode. Pairing still uses normal packets.
- The radio really sends at full power. The old setting was rounded down to 18 dBm; it is now 20 dBm.
- The car tells the controller how strongly it hears it, so the controller can show the signal strength.

### Driving
- The weapon servo now works. Before, it never got a signal. It sits at 0 degrees at power-on and goes back to 0 degrees when the controller signal is lost.
- The motors are switched off sooner at power-on, so they should no longer twitch.
- If the firmware ever gets stuck, the car restarts by itself instead of driving on.

### LED
- Low-battery warning: the LED winks off once a second.
- V4 boards now use colours: green connected, orange battery low, yellow no controller, red problem, blue pairing.
- The firmware mismatch signal is now a double blink, so it no longer looks like pairing.

### Pairing
- The car listens for one second and picks the controller with the strongest signal, so it should no longer pair with someone else's across the room.
- The LED stays solid for 1.5 seconds when pairing worked, and blinks for 3 seconds if it could not be saved.

### Building
- Arduino IDE builds stop with a clear message until you choose your board, instead of quietly using V2.
- The Serial Monitor shows the build date at startup.
- The code is split by job: `Motors.ino`, `Radio.ino`, `DriveMode.ino`, `BindingMode.ino`.

### README
- Added an LED table and troubleshooting. The photos are smaller and no longer contain location data.

## 2026-11-12

### Protocol version 2 (update the controller at the same time)
- Every packet now starts with a protocol version number. Packets from mismatched firmware are ignored.
- Battery reports (telemetry) have their own packet type and are sent every 200 ms while driving. The controller shows CONNECTED only while these arrive.
- The controller sends its drive channel during pairing, and the car saves it. Pairings made with older firmware keep working.
- Quick-blinking LED: the paired controller is running a different protocol version.
- Battery voltage is now read without pausing the car.

### Web flasher
- Web flashing no longer erases the saved pairing.

### Repository
- Specifications and images moved to `docs/`. Added `LICENSE` (MIT) and this changelog.

### Earlier on Nov 12
- Board select line for V2, V3 and V4; V4 WS2812 status LED.
- Safer pairing handshake with confirmation, longer pairing window, safe packet copying, no false link at boot.

Earlier history: see the git log.
