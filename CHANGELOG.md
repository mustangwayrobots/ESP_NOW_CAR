# Changelog

All notable changes to the car firmware. Newest first.
The car and the controller must run the same **protocol version**.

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

### Web flasher, second update
- Pick your board from cards with pictures (V2 and V4 so far).
- **Works on more school networks.** The installer now comes from our own page instead of unpkg.com. If it cannot load, the page says so. Before, the Install button did nothing.
- The install steps match every window you see, and the page points to **What next** when it is done: unplug, flash the other robot, pair.
- **Having trouble?** lists the real error messages with a fix for each.
- Installing ends about 10 seconds sooner, and always uses the newest build, never one the browser kept.
- **Download the code (ZIP)** gives a folder that Arduino IDE opens right away.
- The build time is shown in your own time zone.

### README, second update
- New **Start here** guide: the first hour with the car and the controller, from charging to the first drive, with a table for wheels that turn the wrong way.
- New **Change the code** guide: setting up Arduino IDE, a first change to try, and where to look.
- More troubleshooting, and battery safety.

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
