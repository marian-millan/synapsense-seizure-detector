#pragma once
#include <stdint.h>

// BLE link to the phone (test with nRF Connect).
//
// Advertises as "SynapSense" with:
//   - Battery Service (0x180F), shown natively by nRF Connect
//   - SynapSense service:
//       Alert   5e1f0002 (Read/Notify) : seizure alerts, readable text
//       Control 5e1f0003 (Write)       : commands from the phone (TEST, CANCEL, ...)
//       Status  5e1f0004 (Read/Notify) : what the device is doing right now
//
// This file only moves data. What the commands mean lives in alert.cpp.

typedef void (*BleCommandHandler)(const char *cmd);

bool bleInit();
void blePoll();                        // call every loop()
bool bleConnected();
bool bleAlertSubscribed();             // phone has notifications on for Alert
void bleOnCommand(BleCommandHandler handler);
void bleSendAlert(const char *text);
void bleSendStatus(const char *text);
void bleSetBattery(uint8_t percent);
