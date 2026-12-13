# ESP32 QT Py Gamepad

A small, battery-powered handheld controller: an ESP32 (Bluetooth + Wi-Fi), a joystick,
6 buttons, a LiPo battery with USB-C charging and a free STEMMA QT port, in a 3D printed
case. The same hardware can do different jobs just by flashing a different firmware.

<img src="images/readme/12_in_hand.jpg" width="500">

## Firmwares

| Env | What it does |
|---|---|
| `ble_gamepad` (default) | standard Bluetooth gamepad for a PC, phone, tablet or the browser |
| `protobot` | remote control for the [Microbots ProtoBot](https://github.com/microbotsio/ProtoBot) robot |

Flash one with `pio run -e <env> -t upload` (see [Firmware](#firmware)).

### Bluetooth gamepad

Pair it like any Bluetooth device ("ESP32 Gamepad"). The joystick is the X/Y axes,
the buttons use the Android gamepad layout, so A, B, X, Y, Select and Start show up as
themselves (on Windows/Linux they are buttons 1, 2, 4, 5, 11, 12). Works in games, gamepad testers and
in the browser, e.g. TurboWarp's *Gamepad* extension for your own Scratch games.

<img src="images/readme/gamepad_pc.gif" width="270"> ([full video](images/readme/gamepad_pc.mp4))

### ProtoBot remote

It connects to the robot by itself and talks the same BLE protocol as the MicroLink app,
so it works with the official robot firmware.

| Control | Action |
|---|---|
| Joystick | drive |
| **Y** | speed: slow → medium → fast (eyes green / blue / red) |
| **X** | bumper mode on/off (eyes blink 2× = on, 1× = off) |
| **B** | draw a shape: 1 click = circle, 2 = square, 3 = triangle, 4 = figure 8 |
| **A** | face north on/off: the robot turns to north when standing still (eyes blink 2× = on, 1× = off) |
| **Start** | record your driving (eyes purple), press again to stop; up to 15 s |
| **Select** | replay the recording (eyes cyan); press again or move the joystick to stop |

Switch it on and it scans for a ProtoBot nearby, connects and starts at slow speed.
If the connection drops it reconnects by itself.

<img src="images/readme/protobot_drive.gif" width="270"> ([full video](images/readme/protobot_drive.mp4))

### More ideas

The ESP32 can do much more with a new firmware:

- remote for other robots: any BLE robot, or ESP32-to-ESP32 with ESP-NOW (fast, no pairing)
- presentation clicker or phone camera shutter (BLE keyboard)
- BLE MIDI controller for music apps
- smart-home buttons over Wi-Fi (MQTT, Home Assistant)

and the free STEMMA QT port takes more I2C boards without soldering: an IMU for tilt
control, a small OLED, a vibration motor, a slider (see the photo below).

## Parts

| Part | Approx. price |
|---|---|
| [Adafruit Mini I2C STEMMA QT Gamepad (Gamepad QT, seesaw)](https://www.adafruit.com/product/5743) | ~$10 |
| ESP32-PICO board in QT Py format (e.g. [Adafruit QT Py ESP32 Pico](https://www.adafruit.com/product/5395)) | ~$15 |
| [Adafruit LiIon/LiPoly Charger BFF for QT Py](https://www.adafruit.com/product/5397) (with on/off switch) | ~$5 |
| 3.7 V LiPo battery, 170 mAh (about 20 × 17 mm) | ~$5 |
| STEMMA QT / JST SH 4-pin cable | ~$1 |
| 3D printed case (below), ~15-20 g of filament | <$1 |
| **Total** | **~$35-40** + shipping |

Prices are rough Adafruit prices and change over time. With a clone ESP32 QT Py board
and a generic LiPo it comes to about $20-25.

## Hardware files

- **Onshape (editable CAD):** [ProtoBot Gamepad](https://cad.onshape.com/documents/f6b622e828276007f011ffbe/w/14eed24bc9ff8df1eea86fb0/e/ea45a0bc470fb0d6e59853ee)
- [`hardware/case.stl`](hardware/case.stl): ready to print
- [`hardware/case.step`](hardware/case.step): the case
- [`hardware/joystick_stemma_assembly.step`](hardware/joystick_stemma_assembly.step): full assembly with the boards

## Assembly

**1. Controller board and charger.** Solder the LiPo BFF under the QT Py board with short
headers, so they make one small stack.

<img src="images/readme/01_qtpy_top.jpg" height="260"> <img src="images/readme/02_stack_side.jpg" height="260"> 

**1.1 Remove the battery connector.** Desolder the battery connector to save space. Make sure not to rip off the battery terminal pads. Use a lot of solder.  

<img src="images/readme/04_lipo_bff.jpg" height="260"> 

**2. Battery.** Solder the battery wires straight onto the BFF battery pads (red = +,
black = −). This saves the height of the connector. Cover the solder joints with hot glue
so the wires can't break off or short.
<img src="images/readme/05_battery_soldered.jpg" height="260"><img src="images/readme/06b_battery_glued.jpg" height="260">

**3. Test before closing.** Plug the Gamepad QT into the QT Py STEMMA QT port, flash the
firmware (below) and check that it drives the robot.

<img src="images/readme/07_test_wiring.jpg" height="320">

**4. Short cable.** Cut a STEMMA QT cable short and strip the ends, then solder the wires
directly to the I2C pads on the back of the Gamepad QT (GND, 3V, SDA, SCL) and cover them
with hot glue. The plug end stays in the QT Py.

<img src="images/readme/08_cut_cable.jpg" height="320"> <img src="images/readme/08b_cable_glued.jpg" height="320">

**5. Into the case.** The battery and board stack go into the case, with the USB-C port
in the side opening and the switch at the window in the back. Screw the Gamepad QT on top. Use hot glue to hold everything in place if needed. 

<img src="images/readme/09_inside_case.jpg" height="300">

**6. Done.**
 
<img src="images/readme/10_finished_top.jpg" height="220"> <img src="images/readme/11_finished_back.jpg" height="220">

The STEMMA QT port on the Gamepad QT stays free, so more I2C boards can be plugged in
later (here a slide potentiometer):

<img src="images/readme/13_stemma_extension.jpg" height="260">

Charge it through the USB-C port; the BFF charges the battery.

## Firmware

PlatformIO project, one environment per firmware (see `platformio.ini`).

```bash
pio run -t upload                  # build and flash the default (Bluetooth gamepad) over USB-C
pio run -e protobot -t upload      # build and flash the ProtoBot remote
pio device monitor                 # log at 115200 baud
```

| File | What it does |
|---|---|
| `include/board_config.h` | the hardware: button numbers, I2C pins (SDA 22, SCL 19), seesaw |
| `include/gamepad_controller.h` | reads the Gamepad QT joystick and buttons over I2C |
| `src/ble_gamepad/main.cpp` | Bluetooth gamepad (ESP32-BLE-Gamepad library) |
| `src/protobot/main.cpp` | ProtoBot remote: scan, connect, send joystick, read buttons |
| `src/protobot/config.h` | ProtoBot BLE UUIDs |
| `src/protobot/ble_controller.h` | finds and connects to the ProtoBot |
| `src/protobot/button_commands.h` | what each button does |
| `src/protobot/protobot_features.h` | speed, bumper mode, face north, shapes (robot BLE packets) |
| `src/protobot/recorder.h` | record and replay the joystick driving |
| `examples/` | early test sketches, not built |

To add your own firmware: make a folder `src/<name>/` with a `main.cpp`, include
`gamepad_controller.h`, and add an `[env:<name>]` with `build_src_filter = +<<name>/>`
to `platformio.ini`.

## License

MIT, see [LICENSE](LICENSE). This covers the code and the hardware files.
