#ifndef GAMEPAD_CONTROLLER_H
#define GAMEPAD_CONTROLLER_H

#include "Adafruit_seesaw.h"
#include "board_config.h"

extern Adafruit_seesaw ss;

void initGamepad() {
  Wire1.begin(SDA_PIN, SCL_PIN);
  
  if(!ss.begin(SEESAW_ADDR)) {
    Serial.println("ERROR! seesaw not found");
    while(1) delay(1);
  }
  
  Serial.println("seesaw started");
  
  uint32_t version = ((ss.getVersion() >> 16) & 0xFFFF);
  if (version != SEESAW_VERSION) {
    Serial.print("Wrong firmware loaded? ");
    Serial.println(version);
    while(1) delay(10);
  }
  
  Serial.println("Found Product 5743 (Gamepad QT)");
  
  ss.pinModeBulk(BUTTON_MASK, INPUT_PULLUP);
  ss.setGPIOInterrupts(BUTTON_MASK, 1);
}

uint8_t mapJoystick(int raw) {
  if (raw < 512) {
    return (uint8_t)map(raw, 0, 511, 0, 100);
  } else {
    return (uint8_t)map(raw, 512, 1023, 100, 200);
  }
}

// Raw joystick, 0..1023: x grows to the right, y grows downwards (pulled back)
void readJoystickRaw(int &rawX, int &rawY) {
  rawX = 1023 - ss.analogRead(JOYSTICK_X_PIN);
  rawY = 1023 - ss.analogRead(JOYSTICK_Y_PIN);
}

// Joystick as 0..200 with 100 = centre and a dead zone around the centre
void readJoystick(uint8_t &x, uint8_t &y) {
  int rawX, rawY;
  readJoystickRaw(rawX, rawY);

  x = mapJoystick(rawX);
  y = mapJoystick(rawY);

  if ((x > 70) && (x < 130)) x = 100;
  if ((y > 70) && (y < 130)) y = 100;
}

void readButtons() {
  uint32_t buttons = ss.digitalReadBulk(BUTTON_MASK);

  if (!(buttons & (1UL << BUTTON_A))) {
    Serial.println("Button A pressed");
  }
  if (!(buttons & (1UL << BUTTON_B))) {
    Serial.println("Button B pressed");
  }
  if (!(buttons & (1UL << BUTTON_Y))) {
    Serial.println("Button Y pressed");
  }
  if (!(buttons & (1UL << BUTTON_X))) {
    Serial.println("Button X pressed");
  }
  if (!(buttons & (1UL << BUTTON_SELECT))) {
    Serial.println("Button SELECT pressed");
  }
  if (!(buttons & (1UL << BUTTON_START))) {
    Serial.println("Button START pressed");
  }
}

#endif
