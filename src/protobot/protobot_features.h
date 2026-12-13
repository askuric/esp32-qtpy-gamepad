#ifndef PROTOBOT_FEATURES_H
#define PROTOBOT_FEATURES_H

#include "config.h"

extern BLERemoteCharacteristic* pSettingsChar;
extern BLERemoteCharacteristic* pJoystickChar;
extern BLERemoteCharacteristic* pShapeChar;

// ============ SPEED (shown as eye color) ============
// The robot reads settings[8] as speed_reduction = 4 - value,
// so the byte we send is: 3 = fast, 2 = medium, 1 = slow.
struct SpeedLevel {
  const char* name;
  uint8_t value;
  uint8_t r, g, b;
};

const SpeedLevel SPEEDS[] = {
  {"SLOW (green)",  1, 0x00, 0xFF, 0x00},
  {"MEDIUM (blue)", 2, 0x00, 0x00, 0xFF},
  {"FAST (red)",    3, 0xFF, 0x00, 0x00},
};
const uint8_t NUM_SPEEDS = sizeof(SPEEDS) / sizeof(SPEEDS[0]);

uint8_t speed_index = 0;  // start slow
bool bumper_on = false;   // robot "FrontAvoid": stops and turns away from obstacles
bool face_north_on = false;  // robot turns to face north while standing still

void writeSettings(uint8_t r, uint8_t g, uint8_t b) {
  if (!pSettingsChar) return;
  uint8_t settings[10] = {
    1,                       // isAppConnectionReady
    0,                       // avoidOnOFF
    (uint8_t)bumper_on,      // FrontAvoidOnOFF
    (uint8_t)face_north_on,  // faceNorthOnOFF
    0xFF,                    // display on
    r, g, b,
    SPEEDS[speed_index].value,
    0                        // touchGesture
  };
  pSettingsChar->writeValue(settings, sizeof(settings), false);
}

void applySpeed() {
  const SpeedLevel& s = SPEEDS[speed_index];
  writeSettings(s.r, s.g, s.b);
  Serial.printf(">> Speed: %s%s\n", s.name, bumper_on ? " [bumper]" : "");
}

void cycleSpeed() {
  speed_index = (speed_index + 1) % NUM_SPEEDS;
  applySpeed();
}

// ============ SHAPES ============
// Shape packet format (from ProtoBot firmware ProtoBot_Ble.cpp):
//   [0] on/off (1 = start, 0 = stop)
//   [1] shape number: 1=circle, 2=triangle, 3=square, 4=infinity
//   [2] size 0..100
//   [3] loop (0 = once, 1 = repeat)
// While a shape runs the robot ignores the joystick; it returns to joystick
// control by itself when the shape finishes (loop=0).
// Running a shape also forces the robot to full speed, so we re-apply our
// speed when the robot notifies that the shape is done.
#define SHAPE_CIRCLE   1
#define SHAPE_TRIANGLE 2
#define SHAPE_SQUARE   3
#define SHAPE_INFINITY 4
#define SHAPE_SIZE     30

volatile bool shape_finished = false;
bool shape_running = false;

void sendStop() {
  if (!pJoystickChar) return;
  uint8_t stop[2] = {100, 100};  // centered joystick = stop
  pJoystickChar->writeValue(stop, 2, false);
}

void doShape(uint8_t shape, uint8_t size) {
  if (!pShapeChar) return;
  sendStop();  // so the robot doesn't drive off after the shape
  uint8_t pkt[4] = {1, shape, size, 0};
  pShapeChar->writeValue(pkt, sizeof(pkt), false);
  shape_running = true;
  Serial.printf(">> Shape started: num=%d size=%d\n", shape, size);
}

// B button: the number of quick clicks picks the shape
//   1 click = circle, 2 = square, 3 = triangle, 4 = figure 8
// The shape starts once no further click comes within CLICK_WINDOW_MS.
#define CLICK_WINDOW_MS 400
const uint8_t SHAPE_BY_CLICKS[] = {SHAPE_CIRCLE, SHAPE_SQUARE, SHAPE_TRIANGLE, SHAPE_INFINITY};
const char* SHAPE_NAMES[] = {"circle", "square", "triangle", "figure-8"};
const uint8_t NUM_SHAPES = sizeof(SHAPE_BY_CLICKS);

uint8_t shape_clicks = 0;
uint32_t last_click_ms = 0;

void onShapeClick() {
  if (shape_clicks > 0 && (millis() - last_click_ms) < 60) return;  // ignore button bounce
  if (shape_clicks < NUM_SHAPES) shape_clicks++;
  last_click_ms = millis();
}

// Call from loop(): starts the shape once the clicks are finished
void handleShapeClicks() {
  if (shape_clicks == 0 || (millis() - last_click_ms) < CLICK_WINDOW_MS) return;
  uint8_t i = shape_clicks - 1;
  shape_clicks = 0;
  Serial.printf(">> Shape: %s (%d click%s)\n", SHAPE_NAMES[i], i + 1, i ? "s" : "");
  doShape(SHAPE_BY_CLICKS[i], SHAPE_SIZE);
}

// ============ BUMPER / FACE NORTH ============
void blinkEyes(uint8_t times) {
  const SpeedLevel& s = SPEEDS[speed_index];
  for (uint8_t i = 0; i < times; i++) {
    writeSettings(0, 0, 0);
    delay(200);
    writeSettings(s.r, s.g, s.b);
    delay(200);
  }
}

void toggleBumper() {
  bumper_on = !bumper_on;
  Serial.printf(">> Bumper %s\n", bumper_on ? "ON" : "OFF");
  blinkEyes(bumper_on ? 2 : 1);
  applySpeed();
}

void toggleFaceNorth() {
  face_north_on = !face_north_on;
  Serial.printf(">> Face north %s\n", face_north_on ? "ON" : "OFF");
  blinkEyes(face_north_on ? 2 : 1);
  applySpeed();
}

// Robot notifies the shape characteristic with 1 byte: 1 = shape on, 0 = off
static void onShapeNotify(BLERemoteCharacteristic*, uint8_t* data, size_t len, bool) {
  if (len >= 1 && data[0] == 0) shape_finished = true;
}

void subscribeShapeNotify() {
  if (pShapeChar && pShapeChar->canNotify()) {
    pShapeChar->registerForNotify(onShapeNotify);
    Serial.println(">> Subscribed to shape notifications");
  } else {
    Serial.println(">> Shape notifications not available");
  }
}

// Call from loop(): restores speed/color once a shape is done
void handleShapeEvents() {
  if (shape_finished) {
    shape_finished = false;
    if (shape_running) {
      shape_running = false;
      Serial.println(">> Shape finished");
      applySpeed();
    }
  }
}

#endif
