#ifndef BUTTON_COMMANDS_H
#define BUTTON_COMMANDS_H

#include "config.h"

struct ButtonState {
  bool A_pressed = false;
  bool B_pressed = false;
  bool X_pressed = false;
  bool Y_pressed = false;
  bool SELECT_pressed = false;
  bool START_pressed = false;
  
  bool A_last = false;
  bool B_last = false;
  bool X_last = false;
  bool Y_last = false;
  bool SELECT_last = false;
  bool START_last = false;
};

ButtonState button_state;

void updateButtonStates(uint32_t buttons) {
  button_state.A_last = button_state.A_pressed;
  button_state.B_last = button_state.B_pressed;
  button_state.X_last = button_state.X_pressed;
  button_state.Y_last = button_state.Y_pressed;
  button_state.SELECT_last = button_state.SELECT_pressed;
  button_state.START_last = button_state.START_pressed;
  
  button_state.A_pressed = !(buttons & (1UL << BUTTON_A));
  button_state.B_pressed = !(buttons & (1UL << BUTTON_B));
  button_state.X_pressed = !(buttons & (1UL << BUTTON_X));
  button_state.Y_pressed = !(buttons & (1UL << BUTTON_Y));
  button_state.SELECT_pressed = !(buttons & (1UL << BUTTON_SELECT));
  button_state.START_pressed = !(buttons & (1UL << BUTTON_START));
}

bool wasJustPressed(bool current, bool last) {
  return current && !last;
}

#include "protobot_features.h"
#include "recorder.h"

void handleButtonCommands() {
  uint32_t buttons = ss.digitalReadBulk(BUTTON_MASK);
  updateButtonStates(buttons);

  // B: shapes by number of clicks (1 circle, 2 square, 3 triangle, 4 figure-8)
  if (wasJustPressed(button_state.B_pressed, button_state.B_last)) onShapeClick();
  handleShapeClicks();

  // X: bumper mode on/off (eyes blink 2x = on, 1x = off)
  if (wasJustPressed(button_state.X_pressed, button_state.X_last)) toggleBumper();

  // Y: speed (eyes: green = slow, blue = medium, red = fast)
  if (wasJustPressed(button_state.Y_pressed, button_state.Y_last)) cycleSpeed();

  // A: face north on/off (eyes blink 2x = on, 1x = off)
  if (wasJustPressed(button_state.A_pressed, button_state.A_last)) toggleFaceNorth();

  // START: record the joystick on/off, SELECT: play the recording
  if (wasJustPressed(button_state.START_pressed, button_state.START_last)) onRecordButton();
  if (wasJustPressed(button_state.SELECT_pressed, button_state.SELECT_last)) onPlayButton();
  handleRecordTimeout();
}

#endif
