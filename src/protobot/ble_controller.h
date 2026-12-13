#ifndef BLE_CONTROLLER_H
#define BLE_CONTROLLER_H

#include <BLEDevice.h>
#include <BLEUtils.h>
#include <BLEClient.h>
#include "config.h"

BLEClient* pClient = nullptr;
BLERemoteCharacteristic* pJoystickChar = nullptr;
BLERemoteCharacteristic* pSettingsChar = nullptr;
BLERemoteCharacteristic* pShapeChar = nullptr;
BLERemoteCharacteristic* pActionChar = nullptr;
BLEAdvertisedDevice* myDevice = nullptr;
BLEScan* pScan = nullptr;

bool doConnect = false;
bool connected = false;
bool scanRequested = false;

static BLEUUID protoServiceUUID(SERVICE_UUID);
static BLEUUID protoGeneralServiceUUID(GENERAL_SERVICE_UUID);
static BLEUUID joystickCharUUID(JOYSTICK_UUID);
static BLEUUID settingsCharUUID(SETTINGS_UUID);
static BLEUUID shapeCharUUID(SHAPE_UUID);
static BLEUUID actionCharUUID(ACTION_RX_UUID);

// ============ HELPER FUNCTIONS ============

void clearCandidate() {
  if (myDevice) {
    delete myDevice;
    myDevice = nullptr;
  }
}

void clearConnectionState() {
  connected = false;
  doConnect = false;
  pJoystickChar = nullptr;
  pSettingsChar = nullptr;

  if (pClient) {
    if (pClient->isConnected()) {
      pClient->disconnect();
    }
    delete pClient;
    pClient = nullptr;
  }

  clearCandidate();
}

bool matchesProtoBotName(BLEAdvertisedDevice& device) {
  if (!device.haveName()) return false;

  String name = device.getName().c_str();
  name.toLowerCase();
  name.trim();

  return (name == "protobot" || name == "bot" || name == "robot");
}

bool matchesProtoBotUUID(BLEAdvertisedDevice& device) {
  if (!device.haveServiceUUID()) return false;

  if (device.isAdvertisingService(protoServiceUUID)) return true;
  if (device.isAdvertisingService(protoGeneralServiceUUID)) return true;

  return false;
}

bool isProtoBotAdvert(BLEAdvertisedDevice& device) {
  if (device.getRSSI() < -85) return false;
  if (matchesProtoBotName(device)) return true;
  if (matchesProtoBotUUID(device)) return true;

  return false;
}

// ============ BLE CALLBACKS ============

class MyClientCallbacks : public BLEClientCallbacks {
  void onConnect(BLEClient* pclient) override {
    Serial.println(">> BLE link connected");
  }

  void onDisconnect(BLEClient* pclient) override {
    Serial.println(">> BLE link disconnected");
    connected = false;
    pJoystickChar = nullptr;
    pSettingsChar = nullptr;
    scanRequested = true;
  }
};

class MyAdvertisedDeviceCallbacks : public BLEAdvertisedDeviceCallbacks {
  void onResult(BLEAdvertisedDevice device) override {
    if (connected || doConnect || myDevice != nullptr) return;
    if (!isProtoBotAdvert(device)) return;

    Serial.print(">> ProtoBot found: ");
    Serial.println(device.getAddress().toString().c_str());

    myDevice = new BLEAdvertisedDevice(device);
    doConnect = true;
    BLEDevice::getScan()->stop();
  }
};

// ============ BLE OPERATIONS ============

bool sendInitialSettings() {
  if (!pSettingsChar) return false;

  uint8_t settings[10] = {
    1,     // isAppConnectionReady
    0,     // avoidOnOFF
    0,     // FrontAvoidOnOFF
    0,     // faceNorthOnOFF
    0xFF,  // displayOnOFF
    0xFF,  // displayRed
    0xFF,  // displayGreen
    0xFF,  // displayBlue
    3,     // speed_reduction
    0      // touchGesture
  };

  try {
    pSettingsChar->writeValue(settings, sizeof(settings), false);
    Serial.println(">> Sent full settings packet");
    return true;
  } catch (...) {
    Serial.println(">> Failed writing settings packet");
    return false;
  }
}

bool connectToServer() {
  if (!myDevice) return false;

  pClient = BLEDevice::createClient();
  pClient->setClientCallbacks(new MyClientCallbacks());

  if (!pClient->connect(myDevice)) {
    Serial.println(">> Failed to connect");
    delete pClient;
    pClient = nullptr;
    return false;
  }

  Serial.println(">> Connected to ProtoBot");

  BLERemoteService* service = nullptr;

  try {
    service = pClient->getService(protoServiceUUID);
  } catch (...) {
    service = nullptr;
  }

  if (!service) {
    Serial.println(">> SERVICE_UUID not found, trying GENERAL_SERVICE_UUID...");
    try {
      service = pClient->getService(protoGeneralServiceUUID);
    } catch (...) {
      service = nullptr;
    }
  }

  if (!service) {
    Serial.println(">> Target ProtoBot service not found on this device - Disconnecting");
    pClient->disconnect();
    delete pClient;
    pClient = nullptr;
    return false;
  }

  Serial.println(">> Target ProtoBot service FOUND!");

  try {
    pJoystickChar = service->getCharacteristic(joystickCharUUID);
  } catch (...) {
    pJoystickChar = nullptr;
  }

  if (!pJoystickChar) {
    Serial.println(">> Joystick characteristic missing, disconnecting.");
    pClient->disconnect();
    delete pClient;
    pClient = nullptr;
    return false;
  }

  try {
    pSettingsChar = service->getCharacteristic(settingsCharUUID);
  } catch (...) {
    pSettingsChar = nullptr;
  }

  try {
    pShapeChar = service->getCharacteristic(shapeCharUUID);
  } catch (...) {
    pShapeChar = nullptr;
  }

  try {
    pActionChar = service->getCharacteristic(actionCharUUID);
  } catch (...) {
    pActionChar = nullptr;
  }

  if (!pSettingsChar) {
    Serial.println(">> Settings characteristic missing, disconnecting.");
    pClient->disconnect();
    delete pClient;
    pClient = nullptr;
    pJoystickChar = nullptr;
    return false;
  }

  if (!sendInitialSettings()) {
    Serial.println(">> Failed to send initial settings, disconnecting.");
    pClient->disconnect();
    delete pClient;
    pClient = nullptr;
    pJoystickChar = nullptr;
    pSettingsChar = nullptr;
    return false;
  }

  connected = true;
  Serial.println(">> ProtoBot GATT connected");
  Serial.printf(">> Characteristics: Joystick=%s, Settings=%s, Shape=%s, Action=%s\n",
    pJoystickChar ? "OK" : "FAIL",
    pSettingsChar ? "OK" : "FAIL",
    pShapeChar ? "OK" : "FAIL",
    pActionChar ? "OK" : "FAIL");
  return true;
}

void startScan() {
  if (pScan->isScanning()) return;

  clearCandidate();
  doConnect = false;

  Serial.println(">> Scanning for ProtoBot...");
  pScan->start(2, false);
}

void initBLE() {
  BLEDevice::init("ESP32-Pico-Controller");

  pScan = BLEDevice::getScan();
  pScan->setAdvertisedDeviceCallbacks(new MyAdvertisedDeviceCallbacks());
  pScan->setActiveScan(true);
  pScan->setInterval(100);
  pScan->setWindow(80);

  startScan();
}

void sendJoystickData(uint8_t x, uint8_t y) {
  if (!pJoystickChar) return;

  uint8_t buf[2] = { x, y };
  try {
    pJoystickChar->writeValue(buf, 2, false);
  } catch (...) {
    Serial.println(">> Error: joystick write failed");
    clearConnectionState();
    scanRequested = true;
  }
}

#endif
