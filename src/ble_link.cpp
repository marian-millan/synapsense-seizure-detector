#include "ble_link.h"
#include <ArduinoBLE.h>

#define SYNAPSENSE_SERVICE_UUID "5e1f0001-7c3a-4b8e-9d2a-3f6c1e8b0a01"
#define ALERT_CHAR_UUID         "5e1f0002-7c3a-4b8e-9d2a-3f6c1e8b0a01"
#define CONTROL_CHAR_UUID       "5e1f0003-7c3a-4b8e-9d2a-3f6c1e8b0a01"
#define STATUS_CHAR_UUID        "5e1f0004-7c3a-4b8e-9d2a-3f6c1e8b0a01"

static BLEService batteryService("180F");
static BLEUnsignedCharCharacteristic batteryLevel("2A19", BLERead | BLENotify);

static BLEService synapService(SYNAPSENSE_SERVICE_UUID);
static BLEStringCharacteristic alertChar(ALERT_CHAR_UUID, BLERead | BLENotify, 64);
static BLEStringCharacteristic controlChar(CONTROL_CHAR_UUID, BLEWrite, 20);
static BLEStringCharacteristic statusChar(STATUS_CHAR_UUID, BLERead | BLENotify, 64);

static BleCommandHandler commandHandler = nullptr;

static void onControlWritten(BLEDevice, BLECharacteristic) {
  String cmd = controlChar.value();
  cmd.trim();
  cmd.toUpperCase();
  Serial.print("BLE cmd: '"); Serial.print(cmd); Serial.println("'");
  if (commandHandler) commandHandler(cmd.c_str());
}

bool bleInit() {
  if (!BLE.begin()) return false;

  BLE.setLocalName("SynapSense");
  BLE.setDeviceName("SynapSense");
  BLE.setAdvertisedService(synapService);

  batteryService.addCharacteristic(batteryLevel);
  BLE.addService(batteryService);

  synapService.addCharacteristic(alertChar);
  synapService.addCharacteristic(controlChar);
  synapService.addCharacteristic(statusChar);
  BLE.addService(synapService);

  batteryLevel.writeValue(0);    // real value comes from battery.cpp
  alertChar.writeValue("no events");
  statusChar.writeValue("starting");
  controlChar.setEventHandler(BLEWritten, onControlWritten);

  BLE.advertise();
  return true;
}

void blePoll() { BLE.poll(); }

bool bleConnected() { return BLE.connected(); }

bool bleAlertSubscribed() { return BLE.connected() && alertChar.subscribed(); }

void bleOnCommand(BleCommandHandler handler) { commandHandler = handler; }

void bleSendAlert(const char *text) {
  alertChar.writeValue(text);
  Serial.print("BLE alert: "); Serial.print(text);
  Serial.println(alertChar.subscribed() ? "  (notified)" : "  (phone not subscribed)");
}

void bleSendStatus(const char *text) {
  statusChar.writeValue(text);
  Serial.print("BLE status: "); Serial.println(text);
}

void bleSetBattery(uint8_t percent) { batteryLevel.writeValue(percent); }
