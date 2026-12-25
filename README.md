# ESP NOW CAR

An open-source, custom-designed remote-controlled (RC) car powered by the high-speed, low-latency **ESP-NOW** wireless protocol. 

Developed for high school STEM and robotics education, this project integrates a custom PCB mainboard, dual H-bridge motor drivers, 3D-printed chassis components, and custom N20 motor backplates into a rugged, modular robotics platform.

![The car](docs/images/Assembled_Chassis.jpg)

**Jump to:** [Start here](#-start-here-your-first-hour) · [LED meanings](#-what-the-cars-led-means) · [Troubleshooting](#-troubleshooting) · [Change the code](#-change-the-code) · [Hardware](#-hardware-gallery)

---

## 🚀 Start here: your first hour

You need a car, a [controller](https://github.com/mustangwayrobots/ESP_NOW_Controller), a USB-C **data** cable and a computer with **Chrome** or **Edge**. Are both robots already flashed and paired? Go to [step 6](#6-first-drive).

Each robot has **two USB-C ports**. The one on the blue **charger board** only charges the battery. The one on the **ESP32 board** is for firmware.

### 1. Charge both batteries

1. Switch the robot **off**.
2. Plug the USB-C cable into the blue **charger board**.
3. One light on the charger means charging. The other light means full.

**Battery safety:** stay nearby while a battery charges. Never use or charge a battery that is puffy, dented or hot. Switch the robot off and tell your teacher.

### 2. Flash the car

**Newly built car, or a new booster?** First have your teacher check the booster with a multimeter: its output must be **5.5 V or a little less, never more**. For example, 5.2 V is fine. The car brakes with its motors, and with a higher setting that can damage the motor driver.

1. Switch the car **off** and lift its wheels off the table. A motor can turn while the firmware is being installed.
2. Connect the USB cable to the port on the **ESP32 board**.
3. Open the [car flasher](https://mustangwayrobots.github.io/ESP_NOW_CAR/flash/) and follow its steps.
4. Pick your board version. Look at the ESP32 board and the booster:
   * **V2:** ESP32-C3 SuperMini and a plain mini booster (not the MT3608)
   * **V3:** ESP32-C3 SuperMini and MT3608 booster
   * **V4:** ESP32-C3 Zero and SX1308 booster
   * **V5:** ESP32-C3 Zero, SX1308 booster and a slide power switch (new board)
5. When asked **Erase device**, leave the box **unchecked**, so a saved pairing is kept.
6. Unplug the cable when it is done.

### 3. Flash the controller

Do the same with the [controller flasher](https://mustangwayrobots.github.io/ESP_NOW_Controller/flash/). Pick your controller version:
* **V1:** has a small booster board
* **V2:** has an HT7833 regulator (small, 3 legs) and no booster board

The car and the controller must run **matching firmware**. If you update one, update the other too.

### 4. Calibrate the stick

Unplug the controller and switch it on. A new controller shows **CALIBRATE**. Let go of the stick and press **SELECT**. This teaches the controller where the stick rests, so the car does not creep.

### 5. Pair the car and the controller

Pair one car at a time, right next to its controller. The car and the controller each pick the strongest signal.

1. Unplug the car's USB cable. While it is in, the switch cannot turn the car off and on.
2. Hold the car's **bind button** while switching it on, then let go. The LED blinks **very fast** and the car waits 60 seconds. A car that has never been paired does this by itself.
3. On the controller, press **SELECT** if it shows **NOT PAIRED**. Otherwise press **MENU** and choose **Pair a car**.
4. The controller shows **Paired!** and the car's LED stays on without blinking. Both restart by themselves.

You only do this once. The pairing survives power-off and web flashing.

### 6. First drive

1. Hold the car up, or put it on a stand, so the **wheels are in the air**. Keep fingers, hair and sleeves away from the wheels and the weapon.
2. Switch both on. The controller shows **CONNECTED** and the car's battery voltage. If it says **Let go**, let go of the stick once.
3. Push the stick **forward** a little and look at the wheels. Fix what is wrong in the controller's menu, one line at a time from the top. After each change, start again at the top.

| With the stick pushed forward | Change in the menu |
| :--- | :--- |
| Both wheels turn backward | **Left wheel** and **Right wheel** |
| Only the left wheel turns backward | **Left wheel** |
| Only the right wheel turns backward | **Right wheel** |
| Both turn forward, but the car steers left when you push right | **Swap motors** |

4. Put the car on the floor with some space around it. For the first try, set **Max speed** to about 50%.
5. The car drifts to one side? See [If the car does not drive straight](https://github.com/mustangwayrobots/ESP_NOW_Controller#if-the-car-does-not-drive-straight).

| Control | What it does |
| :--- | :--- |
| Stick | Drive and steer |
| Press the stick and push it sideways | Spin on the spot. Push farther to spin faster. |
| Hold **UP** | Weapon on |
| **MENU** | Stop the car and open the settings |

The car brakes when you let go of the stick, and stops by itself when it loses the controller's signal.

Left on without a controller for 10 minutes, the car goes to sleep. The controller dims its screen after 1 minute without a touch and sleeps after 10 minutes. Neither sleeps while it is connected to a computer.

---

## 💡 What the car's LED means

Some ESP32 boards also have a small power light that is always on. Ignore that one.

| LED | Colour on V4 | Meaning | What to do |
| :--- | :--- | :--- | :--- |
| Solid | Green | Connected | Drive! |
| Solid with a short wink off | Orange | Connected, but the battery is low | Charge the car soon |
| Slow blink | Yellow | No signal from the controller | Switch the controller on, or pair again |
| Double blink, then a pause | Red | The controller has different firmware | Update both |
| Off, with the switch on | Off | Asleep after 10 minutes without a controller, or the battery is empty | Switch it off and on. Still dark? Charge it. |
| Very fast blink | Blue | Looking for a controller to pair with | Start pairing on the controller |
| Medium blink for 3 seconds | Red | The pairing could not be saved | Pair again |

---

## 🔧 Troubleshooting

| Problem | Try this |
| :--- | :--- |
| The car will not connect | Look the LED up in the table above. If it blinks slowly and the controller is on, pair them again. |
| Pairing does nothing | Unplug the USB cable from the car first. The LED must blink **very fast**. Hold the bind button before you switch on, not after. |
| The controller shows **FIRMWARE / Mismatch**, or the car's LED blinks twice, then pauses | Flash both, the car and the controller. |
| It paired with someone else's controller | Move the other cars and controllers away, or switch them off, and pair again. |
| Connected, but the wheels do not turn | Charge the car. On USB power alone the motors have no battery to run from, so switch the car on. Check **Max speed** in the controller's menu. |
| The car only moves when you push the stick far, or jumps when it starts | Change **Start power** in the controller's menu. Raise it until a tiny push makes the car creep. Lower it if the car jumps. |
| The car is slow, or it restarts while driving | The battery is almost empty. Charge it. |
| The controller's screen is dark | It is asleep. Press **UP** or **DOWN**. Still dark? Charge the controller. |
| The controller shows **LOW BATTERY** | **Charge the car** means the car. **Charge the remote** means the controller. A V1 controller cannot warn about its own battery, so charge it regularly. |
| The car creeps with nobody touching the stick | Choose **Calibrate stick** in the controller's menu. |
| A motor spins every time you switch the car on | The wrong board version is probably installed. Switch the car off and flash the right one. |
| The computer does not see the car | Use the port on the ESP32 board and try another cable. Many USB cables only charge. Then hold **BOOT**, tap **RST**, and let go of **BOOT**. |
| You need to know which firmware is on the car | In the flasher, click the install button and pick the port, then choose **Logs & Console** and **Reset Device**. The first lines show the board and the build date. |

The flasher page has more help under **Having trouble?**

---

## 💻 Change the code

You cannot break anything for good. If your change does not work, the [flasher](https://mustangwayrobots.github.io/ESP_NOW_CAR/flash/) puts the club's firmware back.

### Set up (once)

1. Install [Arduino IDE](https://www.arduino.cc/en/software).
2. Open **Tools > Board > Boards Manager**, search for `esp32`, and install **esp32 by Espressif Systems**, version **3.3.12**. If that version is not in the list, first paste this into **File > Preferences > Additional boards manager URLs**:
   `https://espressif.github.io/arduino-esp32/package_esp32_index.json`
3. [Download the code](https://mustangwayrobots.github.io/ESP_NOW_CAR/flash/ESP_NOW_CAR.zip) and unzip it (on Windows: right-click, **Extract All**).
4. Open the `ESP_NOW_CAR` folder and double-click `ESP_NOW_CAR.ino`. You should see all the files as tabs along the top.
5. Near the top of that file, remove the `//` in front of **your** board (`HARDWARE_V2`, `HARDWARE_V3`, `HARDWARE_V4` or `HARDWARE_V5`). It will not build until you choose one.
6. Choose **Tools > Board > esp32 > MakerGO ESP32 C3 SuperMini**. This is right for all versions, also for the V4 and V5 with the Zero.

No extra libraries are needed. Did you use GitHub's own **Download ZIP** button? Then rename the folder from `ESP_NOW_CAR-main` to `ESP_NOW_CAR` first. If Arduino IDE offers to create a folder and move the file, say no: the other tabs would be left behind.

### Your first change

1. Open the `StatusLed.ino` tab and find `case LED_NO_CONTROLLER:`.
2. Change `now % 1000 < 500` to `now % 300 < 150`. The slow blink becomes a quick one.
3. Switch the car off, lift the wheels, and plug the USB cable into the ESP32 board. Pick the port under **Tools > Port** and click **Upload** (the arrow).
4. Leave the controller off and look at the LED of your paired car. It blinks faster.

### Where to look

| To change | Open |
| :--- | :--- |
| How the motors and weapon move | `Motors.ino` |
| What the LED shows | `StatusLed.ino` |
| What happens while driving, and when the signal is lost | `DriveMode.ino` |
| How pairing works | `BindingMode.ino` |
| Battery reading and the low-battery level | `Battery.ino` |
| Pins for each board version | `HardwareConfig.h` |

---

## 📸 Hardware Gallery

### Custom N20 Motor Backplates
![N20 Motor Backplate](docs/images/N20_BackPlate.jpg)

### Circuit Schematic
![Schematic](docs/images/schematic.png)

### PCB Layout & Dimensions
![PCB Layout](docs/images/PCB_Layout.png)

---

## 🛠️ Hardware & Prototype Status

* **Status:** Prototype & Testing Stage (Pre-production for classroom PCB manufacturing).
* **Microcontroller Testing:** Currently evaluating the **ESP32-C3 Zero** against the **ESP32-C3 Super Mini** to optimize Wi-Fi/ESP-NOW RF performance and signal stability before finalizing student PCB runs.
* **PCB Dimensions:** Custom double-sided board measuring **86.00mm x 42.00mm** (mounting holes 79mm x 35mm apart) designed in EasyEDA Pro.

---

## 📋 Bill of Materials (BOM)

| Component | Description | Qty |
| :--- | :--- | :--- |
| **Microcontroller** | ESP32-C3 Zero / Super Mini (Pinout verification in progress) | 1 |
| **Motor Drivers** | Dual H-Bridge Motor Driver Module (DRV8833 compatible) | 1 Set |
| **Motors** | N20 Micro Gear Motors with custom backplates | 2 |
| **Power Management** | TP4056 Li-Ion Charging Module (with battery protection) | 1 |
| **Voltage Regulation** | Mini DC-DC Step-Up (Boost) Converter Module | 1 |
| **Switch & Inputs** | Power Slide Switch & Tactile Bind Switch (`SW3`) | 1 Each |
| **Chassis** | Custom 3D-printed frame and wheels (PETG/TPU) | 1 Set |

---

## 📄 Specifications

| Document | Covers |
| :--- | :--- |
| [Car Firmware FSD](docs/Car_Firmware_FSD.md) | What the car firmware does, protocol, open items |
| [Car Hardware FSD](docs/Car_Hardware_FSD.md) | Car board V2–V4: power, pins, parts, open items |
| [Controller Firmware FSD](https://github.com/mustangwayrobots/ESP_NOW_Controller/blob/main/docs/Controller_Firmware_FSD.md) | Handheld controller firmware (separate repo) |
| [Controller Hardware FSD](https://github.com/mustangwayrobots/ESP_NOW_Controller/blob/main/docs/Controller_Hardware_FSD.md) | Handheld controller board (separate repo) |

---

## 📁 Repository Layout

| Path | Contents |
| :--- | :--- |
| `*.ino`, `*.h` | The firmware (Arduino sketch). `Protocol.h` must match the controller repo's copy exactly. |
| `docs/` | Functional specifications and images |
| `flash/` | Web flasher page (GitHub Pages), its board pictures and its "What next" list |
| `.github/workflows/build.yml` | Builds every board version and publishes the flasher on each push |
| `CHANGELOG.md` | What changed, by date |
| `LICENSE` | MIT License |

---

## 📜 License

Released under the [MIT License](LICENSE).
