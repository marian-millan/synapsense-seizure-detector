#pragma once
#include <stdint.h>

// BLE link to the phone (test with nRF Connect). Owner: Bluetooth.
//
// Advertises as "SynapSense" with:
//   - Battery Service (0x180F), shown natively by nRF Connect
//   - SynapSense service:
//       Alert   (Read/Notify) : human-readable alert text
//       Control (Write)       : "TEST" sends a test alert

bool bleInit();
void blePoll();                        // call every loop()
bool bleConnected();
void bleSendAlert(const char *text);   // notify the phone
void bleSetBattery(uint8_t percent);
