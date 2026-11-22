#include <Arduino.h>
#include <string.h>
#include "alert.h"
#include "ble_link.h"
#include "led.h"
#include "battery.h"

enum State { DISARMED, MONITORING, PRE_ALERT, ALERTED };

static State    state        = MONITORING;
static uint32_t stateSince   = 0;     // millis() when we entered the state
static uint32_t cooldownEnd  = 0;     // ignore detections until this time
static bool     fault        = false;

// The event being handled
static uint8_t  eventConfidence = 0;
static uint32_t eventTime       = 0;
static bool     eventIsTest     = false;

// If the phone isn't subscribed when the alert fires, we keep it and
// send it again as soon as the phone subscribes.
static char alertText[64];
static bool alertPending = false;

static char statusText[64];

// ---------------------------------------------------------------------------

static void setState(State s, const char *status) {
  state = s;
  stateSince = millis();
  strncpy(statusText, status, sizeof(statusText) - 1);
  bleSendStatus(statusText);
}

static void formatUptime(char *buf, size_t len, uint32_t ms) {
  uint32_t s = ms / 1000;
  snprintf(buf, len, "%02lu:%02lu:%02lu",
           (unsigned long)(s / 3600), (unsigned long)((s / 60) % 60),
           (unsigned long)(s % 60));
}

static void sendAlert() {
  char t[12];
  formatUptime(t, sizeof(t), eventTime);
  snprintf(alertText, sizeof(alertText), "%sSEIZURE ALERT | conf %u%% | t=%s | bat %u%%",
           eventIsTest ? "[TEST] " : "", eventConfidence, t, batteryPercent());
  bleSendAlert(alertText);
  alertPending = !bleAlertSubscribed();
}

static void startPreAlert(uint8_t confidence, bool isTest) {
  if (state != MONITORING) return;                    // already busy or disarmed
  if ((int32_t)(millis() - cooldownEnd) < 0) return;  // still in cooldown

  eventConfidence = confidence > 100 ? 100 : confidence;
  eventTime = millis();
  eventIsTest = isTest;
  setState(PRE_ALERT, "PRE-ALERT: write CANCEL within 10 s");
}

// LED patterns, recomputed every loop from the current state.
static void updateLeds(uint32_t now) {
  bool red   = false;
  bool green = false;
  bool blue  = bleConnected();

  if (fault) {
    red = true;
  } else {
    switch (state) {
      case MONITORING: green = (now / 500) % 2; break;  // slow heartbeat
      case PRE_ALERT:  red   = (now / 150) % 2; break;  // fast blink
      case ALERTED:    red   = true;            break;  // solid
      case DISARMED:                            break;  // only blue
    }
  }

  red   ? ledOn(LED_RED_BIT)   : ledOff(LED_RED_BIT);
  green ? ledOn(LED_GREEN_BIT) : ledOff(LED_GREEN_BIT);
  blue  ? ledOn(LED_BLUE_BIT)  : ledOff(LED_BLUE_BIT);
}

// ---------------------------------------------------------------------------

void alertInit() {
  bleOnCommand(alertCommand);
  setState(MONITORING, "MONITORING");
}

void alertSetFault(bool f) { fault = f; }

void alertDetected(uint8_t confidence) { startPreAlert(confidence, false); }

void alertUpdate() {
  uint32_t now = millis();

  if (state == PRE_ALERT && now - stateSince >= PRE_ALERT_MS) {
    sendAlert();
    cooldownEnd = now + COOLDOWN_MS;
    setState(ALERTED, "ALERT SENT: write ACK to clear");
  } else if (state == ALERTED && now - stateSince >= COOLDOWN_MS) {
    setState(MONITORING, "MONITORING");
  }

  // Phone (re)subscribed after missing the alert: send it again.
  if (alertPending && bleAlertSubscribed()) {
    bleSendAlert(alertText);
    alertPending = false;
  }

  updateLeds(now);
}

void alertCommand(const char *cmd) {
  if (strcmp(cmd, "TEST") == 0) {
    // Simulate the detector firing, so the whole flow can be demoed.
    int32_t left = (int32_t)(cooldownEnd - millis());
    if (state != MONITORING) {
      bleSendStatus("BUSY: TEST ignored");
    } else if (left > 0) {
      char msg[64];
      snprintf(msg, sizeof(msg), "COOLDOWN: TEST ignored, %ld s left",
               (long)(left / 1000 + 1));
      bleSendStatus(msg);
    } else {
      startPreAlert(90, true);
    }
  } else if (strcmp(cmd, "CANCEL") == 0) {
    if (state == PRE_ALERT) setState(MONITORING, "CANCELLED by wearer");
    else bleSendStatus("Nothing to cancel");
  } else if (strcmp(cmd, "ACK") == 0) {
    if (state == ALERTED) setState(MONITORING, "ACKNOWLEDGED, monitoring");
    else bleSendStatus("Nothing to acknowledge");
  } else if (strcmp(cmd, "DISARM") == 0) {
    setState(DISARMED, "DISARMED: write ARM to resume");
  } else if (strcmp(cmd, "ARM") == 0) {
    setState(MONITORING, "MONITORING");
  } else if (strcmp(cmd, "STATUS") == 0) {
    bleSendStatus(statusText);
  } else if (strcmp(cmd, "BAT") == 0) {
    batteryReadNow();
    char msg[48];
    // %f isn't always supported by printf on microcontrollers, so print
    // the voltage as whole volts + hundredths
    unsigned cv = (unsigned)(batteryVoltage() * 100 + 0.5f);
    snprintf(msg, sizeof(msg), "BATTERY: %u.%02u V, %u%%%s", cv / 100, cv % 100,
             batteryPercent(), batteryOnUsb() ? ", on USB" : "");
    bleSendStatus(msg);
  } else {
    bleSendStatus("Unknown command");
  }
}
