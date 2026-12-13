#include "Adafruit_seesaw.h"
#include "config.h"
#include "gamepad_controller.h"
#include "ble_controller.h"
#include "button_commands.h"

Adafruit_seesaw ss(&Wire1);

int last_x = 0, last_y = 0;

void setup() {
  Serial.begin(115200);
  while(!Serial) delay(10);

  Serial.println("ProtoBot Gamepad QT Controller!");
  
  initGamepad();
  initBLE();
}

void loop() {
  delay(10);

  // Handle BLE scanning and connection
  if (connected) {
    if (!pClient || !pClient->isConnected()) {
      Serial.println(">> Lost connection to ProtoBot");
      clearConnectionState();
      scanRequested = true;
      return;
    }

    // Read and send joystick data
    uint8_t x, y;
    readJoystick(x, y);
    y = 200 - y;  // ProtoBot: forward/backward is the other way round

    if (playing) {
      // replaying a recording: moving the joystick takes over again
      if ((x != 100) || (y != 100)) stopPlayback();
      else handlePlayback();
    }

    if (!playing && ((abs(x - last_x) > 3) || (abs(y - last_y) > 3))) {
      sendJoystickData(x, y);
      recordJoystick(x, y);
      Serial.printf(">> Sent -> X=%d Y=%d\n", x, y);
      last_x = x;
      last_y = y;
    }

    // Read buttons and handle commands
    handleButtonCommands();
    handleShapeEvents();
    return;
  }

  if (doConnect && !connected) {
    bool ok = connectToServer();

    if (ok) {
      Serial.println(">> Connected to ProtoBot");
      subscribeShapeNotify();
      applySpeed();
    } else {
      Serial.println(">> Candidate failed validation, rescanning...");
      clearConnectionState();
      scanRequested = true;
    }

    doConnect = false;
    return;
  }

  if (!connected && !doConnect) {
    if (scanRequested || !pScan->isScanning()) {
      scanRequested = false;
      startScan();
    }
  }
}
