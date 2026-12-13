#ifndef BOARD_CONFIG_H
#define BOARD_CONFIG_H

// Hardware of the handheld controller: ESP32-PICO (QT Py format) + Adafruit Gamepad QT

// Gamepad QT buttons (seesaw pin numbers)
#define BUTTON_X         6
#define BUTTON_Y         2
#define BUTTON_A         5
#define BUTTON_B         1
#define BUTTON_SELECT    0
#define BUTTON_START    16
#define BUTTON_MASK ((1UL << BUTTON_X) | (1UL << BUTTON_Y) | (1UL << BUTTON_START) | \
                     (1UL << BUTTON_A) | (1UL << BUTTON_B) | (1UL << BUTTON_SELECT))

// I2C Pins (STEMMA QT port of the QT Py ESP32 Pico, used as Wire1)
#define SDA_PIN 22
#define SCL_PIN 19

// Seesaw Address
#define SEESAW_ADDR 0x50
#define SEESAW_VERSION 5743

// Joystick ADC Pins (on the seesaw)
#define JOYSTICK_X_PIN 14
#define JOYSTICK_Y_PIN 15

#endif
