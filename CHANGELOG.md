# Changelog

All notable changes to the car firmware. Newest first.
The car and the controller must run the same **protocol version**.

## 2026-12-25 (idea prototype, protocol 4)

### Car colour and number, and a teacher's referee (not tried on hardware)
- Protocol version 4 (5 with the sounds below). Update the car and the controller together.
- Every car has a fixed name made from its MAC address, like "Green 7". The controller shows it for a moment after connecting, and a colour LED (V4, V5) shows the colour.
- A teacher's controller (Menu > Referee mode) can freeze every car of the class, free them, or start a match with 3-2-1, GO, a timer and an automatic freeze. A car obeys only when its own controller has the same Class code (0 = none, 1 to 99). A frozen car frees itself after 2 minutes at the most, whatever the teacher's controller does; pressing freeze again gives the cars a new 2 minutes. The teacher's controller repeats the freeze for those 2 minutes, so a car that is switched off and on freezes again.
- **Sounds through the motors:** standing still, the car hums a two-note chirp when it connects, and a low note when frozen. The "Car sounds" setting on the controller turns this off. The SEL button on the controller is a horn that beeps the car so it can be found. The wheels should not turn (the push is small and brief); this is only tested in a computer model.
- Frozen: the car LED flashes briefly (purple on V4, V5). Countdown: fast white blink.

## 2026-12-25

### New board: car V5 (not built or tested yet)
- Support for the new V5 car board (ESP32-C3 Zero, SX1308 booster, slide switch). Pins differ from V4, so V4 firmware must not be loaded on a V5.
- On V5 the motor driver has its own on/off pin. The car keeps both inputs of each motor low, then switches the driver on, and puts the driver to sleep when the car goes to sleep.
- No change for V2, V3 and V4.

## 2026-12-24

### Battery and power

Update the controller too, because both use the new low-battery level. Pairing is kept.
- **The battery reading is steadier.** The voltage dips while the motors pull and comes back when they stop. The car now reports the highest voltage of the last minute, so hard driving no longer looks like an empty battery.
- **The low-battery warning means something:** it comes on below 3.6 V, when about a tenth of the battery should be left.
- **An almost empty battery makes the car slow, not restart.** When the voltage drops below 3.0 V while driving, the motors get less power.
- If the car did restart because of low voltage, it drives at half power and shows the low-battery signal until it is switched off and on.
- **A car that was left on goes to sleep** after 10 minutes without a controller. The LED is off. Switch the car off and on to wake it. It never sleeps while it is connected to a computer.
- The processor runs at 80 MHz instead of 160, which uses a little less power.

### Smoother motors

- **No more motor whine:** the motors are now switched 20,000 times a second, which is too high to hear.
- **Much better slow driving.** The motors brake instead of coast between power pulses, so they pull at low power and speed follows the stick more evenly.
- **The car brakes when you let go of the stick**, and when the signal is lost. Before, it rolled on. The wheels also hold still while the car is stopped.
- After a short loss of signal the car speeds up gradually again. Before, it could jump straight back to full speed.
- Easing off without letting go slows the car down gently, and changing direction brakes first. This protects the motor driver.
- Run the **Trim test** again after updating: the trim you need may be different.
- Works with the current controller firmware. Pairing is kept.

### Protocol version 3 (update the controller at the same time)
Cars that are already paired stay paired. Until both are updated, the car's LED shows the firmware mismatch signal and the car does not drive.
- **Longer range:** the car and controller now talk in Espressif's Long Range radio mode. Pairing still uses normal packets.
- The radio really sends at full power. The old setting was rounded down to 18 dBm; it is now 20 dBm.
- The car tells the controller how strongly it hears it, so the controller can show the signal strength.

### Pairing, second update
- If the controller the car answers pairs with another car, the car looks for a controller again after 5 seconds. Before, it waited 15 seconds and restarted, and a car that was already paired then stopped looking.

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
- Pick your board from cards with pictures (V2, V3 and V4).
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
