#pragma once
#include <stdint.h>

// Alert workflow: what happens after the detector thinks it saw a seizure.
//
//   MONITORING --detector fires--> PRE_ALERT (red LED blinks, 10 s)
//        ^                            |            |
//        |                     CANCEL from phone   timeout
//        |                            |            v
//        +----------------------------+        ALERTED (red LED on, alert sent)
//        +------------- ACK or cooldown ends --------+
//
// DISARM / ARM turn monitoring off and on.

static const uint32_t PRE_ALERT_MS = 10000;  // wearer's window to cancel
static const uint32_t COOLDOWN_MS  = 60000;  // no new alerts for the same event

void alertInit();
void alertUpdate();                    // call every loop()
void alertSetFault(bool fault);        // sensor/BLE problem: red LED solid

// The detector calls this when it sees a seizure-like pattern.
// confidence: 0-100
void alertDetected(uint8_t confidence);

// Commands from the phone: TEST, CANCEL, ACK, ARM, DISARM, STATUS, BAT
void alertCommand(const char *cmd);
