#include "ble_link.h"
#include <ArduinoBLE.h>

#define SYNAPSENSE_SERVICE_UUID "5e1f0001-7c3a-4b8e-9d2a-3f6c1e8b0a01"
#define ALERT_CHAR_UUID         "5e1f0002-7c3a-4b8e-9d2a-3f6c1e8b0a01"
#define CONTROL_CHAR_UUID       "5e1f0003-7c3a-4b8e-9d2a-3f6c1e8b0a01"

static BLEService batteryService("180F");
static BLEUnsignedCharCharacteristic batteryLevel("2A19", BLERead | BLENotify);

static BLEService synapService(SYNAPSENSE_SERVICE_UUID);
static BLEStringCharacteristic alertChar(ALERT_CHAR_UUID, BLERead | BLENotify, 64);
static BLEStringCharacteristic controlChar(CONTROL_CHAR_UUID, BLEWrite, 20);

static void onControlWritten(BLEDevice, BLECharacteristic) {
  String cmd = controlChar.value();
  cmd.trim();
  Serial.print("BLE cmd: '"); Serial.print(cmd); Serial.println("'");
  if (cmd.equalsIgnoreCase("TEST")) {
    // Counter + uptime make every test alert different, so you can see
    // each new notification arrive in nRF Connect.
    static uint16_t testCount = 0;
    char msg[64];
    snprintf(msg, sizeof(msg), "TEST ALERT #%u | t=%lus | link OK",
             ++testCount, (unsigned long)(millis() / 1000));
    bleSendAlert(msg);
  }
  // TODO: ACK / CANCEL / ARM / DISARM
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
  BLE.addService(synapService);

  batteryLevel.writeValue(100);  // TODO: real value from SAADC
  alertChar.writeValue("no events");
  controlChar.setEventHandler(BLEWritten, onControlWritten);

  BLE.advertise();
  return true;
}

void blePoll() { BLE.poll(); }

bool bleConnected() { return BLE.connected(); }

void bleSendAlert(const char *text) {
  alertChar.writeValue(text);
  Serial.print("BLE alert: "); Serial.print(text);
  Serial.println(alertChar.subscribed() ? "  (notified)" : "  (phone not subscribed)");
}

void bleSetBattery(uint8_t percent) { batteryLevel.writeValue(percent); }
