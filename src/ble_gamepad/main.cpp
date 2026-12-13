// Bluetooth gamepad mode: the controller shows up as a normal BLE gamepad
// on a PC, phone, tablet or in the browser (e.g. TurboWarp's Gamepad extension).
//
// Pair it like any Bluetooth device: "ESP32 Gamepad".
// Joystick = X/Y axes. Buttons use the Android gamepad layout
// (HID 1 = A, 2 = B, 4 = X, 5 = Y, 11 = Select, 12 = Start), also fine on Windows/Linux.

#include <Arduino.h>
#include <BleGamepad.h>
#include "Adafruit_seesaw.h"
#include "gamepad_controller.h"

Adafruit_seesaw ss(&Wire1);
BleGamepad bleGamepad("ESP32 Gamepad", "DIY", 100);

// Gamepad QT button -> HID button number (Android: 1 A, 2 B, 3 C, 4 X, 5 Y, 6 Z,
// 7 L1, 8 R1, 9 L2, 10 R2, 11 Select, 12 Start)
struct ButtonMap {
  uint8_t pin;
  uint8_t hid;
};
const ButtonMap BUTTONS[] = {
  {BUTTON_A, 1}, {BUTTON_B, 2}, {BUTTON_X, 4}, {BUTTON_Y, 5}, {BUTTON_SELECT, 11}, {BUTTON_START, 12},
};
const uint8_t NUM_BUTTONS = sizeof(BUTTONS) / sizeof(BUTTONS[0]);
const uint8_t HID_BUTTON_COUNT = 12;  // highest HID button number used

const int16_t AXIS_MAX = 32767;
const int DEADZONE = 40;  // raw counts around the centre (of 0..1023)

int16_t toAxis(int raw) {
  if (abs(raw - 512) < DEADZONE) raw = 512;
  return (int16_t)map(constrain(raw, 0, 1023), 0, 1023, 0, AXIS_MAX);
}

void setup() {
  Serial.begin(115200);
  Serial.println("ESP32 Gamepad: BLE gamepad mode");

  initGamepad();

  BleGamepadConfiguration config;
  config.setAutoReport(false);
  config.setButtonCount(HID_BUTTON_COUNT);
  config.setHatSwitchCount(0);
  config.setWhichAxes(true, true, false, false, false, false, false, false);  // X, Y only
  config.setAxesMin(0);
  config.setAxesMax(AXIS_MAX);
  bleGamepad.begin(&config);
}

void loop() {
  delay(10);
  if (!bleGamepad.isConnected()) return;

  int rawX, rawY;
  readJoystickRaw(rawX, rawY);
  int16_t x = toAxis(rawX), y = toAxis(1023 - rawY);  // forward = up
  uint32_t buttons = ss.digitalReadBulk(BUTTON_MASK);

  // only send when something changed (small joystick noise is ignored)
  static int16_t lastX = -1, lastY = -1;
  static uint32_t lastButtons = 0xFFFFFFFF;
  if (abs(x - lastX) < 200 && abs(y - lastY) < 200 && buttons == lastButtons) return;
  lastX = x;
  lastY = y;
  lastButtons = buttons;

  bleGamepad.setX(x);
  bleGamepad.setY(y);
  for (uint8_t i = 0; i < NUM_BUTTONS; i++) {
    bool pressed = !(buttons & (1UL << BUTTONS[i].pin));  // active low
    if (pressed) bleGamepad.press(BUTTONS[i].hid);
    else bleGamepad.release(BUTTONS[i].hid);
  }
  bleGamepad.sendReport();
}
