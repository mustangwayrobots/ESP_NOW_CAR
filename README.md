# ESP NOW CAR

An open-source, custom-designed remote-controlled (RC) car powered by the high-speed, low-latency **ESP-NOW** wireless protocol. 

Developed for high school STEM and robotics education, this project integrates a custom PCB mainboard, dual H-bridge motor drivers, 3D-printed chassis components, and custom N20 motor backplates into a rugged, modular robotics platform.

---

## 📸 Media & Hardware Gallery

### Assembled Chassis
![Assembled Chassis](docs/images/Assembled_Chassis.jpg)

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

## ⚡ Firmware Installation & Web Flashing

1. Lift the wheels off the table. The wrong board version can make a motor spin.
2. Connect a USB-C **data** cable to the port on the **ESP32 board**. The other USB-C port, on the blue charger board, only charges the battery.
3. Open the [Firmware Flasher](https://mustangwayrobots.github.io/ESP_NOW_CAR/flash/) in **Chrome** or **Edge** on a computer.
4. Pick your board version: look at the ESP32 board and the booster.
   * **V2:** ESP32-C3 SuperMini and a plain mini booster (not the MT3608)
   * **V3:** ESP32-C3 SuperMini and MT3608 booster
   * **V4:** ESP32-C3 Zero and SX1308 booster
5. Click **Install Firmware** and pick the board's port. When asked **Erase device?**, leave the box **unchecked** so your pairing is kept.
6. The car and its controller must run matching firmware (same protocol version). After updating one, update the other too.

### Pairing

Pair one car at a time, with the car right next to its controller. The car picks the controller with the strongest signal.

1. Hold the **bind button** on the car while switching it on, then let go. The LED blinks very fast and the car waits 60 seconds. A car that has never been paired does this by itself.
2. On the controller, open the menu and choose **Pair a car**. If it shows NOT PAIRED, press **SELECT**. Holding **MENU** while switching the controller on also works, and is the only way on controllers with older firmware.
3. When it works, the car's LED stays solid for 1.5 seconds and the controller shows **Paired!** Both then restart. The pairing survives power-off and web flashing.

### What the car's LED means

| LED | Colour on V4 | Meaning | What to do |
| :--- | :--- | :--- | :--- |
| Solid | Green | Connected | Drive! |
| Solid with a short wink off | Orange | Connected, but the battery is low | Charge the car soon |
| Slow blink | Yellow | No signal from the controller | Switch the controller on, or pair again |
| Double blink, then a pause | Red | The controller has different firmware | Update both |
| Very fast blink | Blue | Looking for a controller to pair with | Start pairing on the controller |
| Medium blink for 3 seconds | Red | The pairing could not be saved | Pair again |

### Troubleshooting

| Problem | Try this |
| :--- | :--- |
| The car will not connect | Look the LED up in the table above. If it blinks slowly and the controller is on, pair them again. |
| It paired with someone else's controller | Move the other cars and controllers away, or switch them off, and pair again. |
| The computer does not see the car | Use the port on the ESP32 board and try another cable. Many USB cables only charge. Then hold **BOOT**, tap **RST**, and let go of **BOOT**. |
| A motor spins as soon as the car is on | The wrong board version is probably installed. Switch the car off and flash the right one. |
| You need to know which firmware is on the car | Open the Arduino Serial Monitor and press **RST**. The first lines show the build date. |

### Changing the code

| To change | Open |
| :--- | :--- |
| How the motors and weapon move | `Motors.ino` |
| What the LED shows | `StatusLed.ino` |
| What happens while driving, and when the signal is lost | `DriveMode.ino` |
| How pairing works | `BindingMode.ino` |
| Battery reading and the low-battery level | `Battery.ino` |
| Pins for each board version | `HardwareConfig.h` |

### Building in Arduino IDE

* **Board:** MakerGO ESP32 C3 SuperMini · **Core:** esp32 3.3.12 (Boards Manager)
* Open `ESP_NOW_CAR.ino`. Near the top, remove the `//` in front of your board (`HARDWARE_V2`, `HARDWARE_V3` or `HARDWARE_V4`). It will not build until you choose one.
* No extra libraries are needed.

---

## 📁 Repository Layout

| Path | Contents |
| :--- | :--- |
| `*.ino`, `*.h` | The firmware (Arduino sketch). `Protocol.h` must match the controller repo's copy exactly. |
| `docs/` | Functional specifications and images |
| `flash/` | Web flasher page (GitHub Pages) |
| `.github/workflows/build.yml` | Builds every board version and publishes the flasher on each push |
| `CHANGELOG.md` | What changed, by date |
| `LICENSE` | MIT License |

---

## 📜 License

Released under the [MIT License](LICENSE).
