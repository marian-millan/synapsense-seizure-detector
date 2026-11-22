# SynapSense

Our Embedded Challenge (Fall 2026) project: a wrist-worn device that watches
for the kind of movement you see in a tonic-clonic seizure and sends an alert
to a phone over Bluetooth.

It runs on the **Seeed Studio XIAO nRF52840 Sense**, which has a motion sensor
(accelerometer + gyroscope) and Bluetooth built in.

> This is a student prototype, not a medical device.

## Who's doing what

| Person | Working on |
|--------|------------|
| Ilayda | Bluetooth, project setup, detection if there's time |
| Hans   | Recording IMU data and the detection algorithm |
| Marian | Circuit, enclosure and testing |

## Getting started

You need VS Code with the PlatformIO extension.

1. Clone the repo and open the `embedded-challenge` folder in VS Code.
   Open just this folder, not a workspace with other projects in it,
   otherwise PlatformIO can get confused about which project to build.
2. Hit **Build** (the ✓ at the bottom). The first build downloads the board
   support and libraries, so give it a few minutes.
3. Plug the board in with a USB-C cable that carries data and hit **Upload** (→).
   If it can't find the board, double-tap the little reset button and try again.
4. Open the **Serial Monitor** (plug icon). You should see:
   ```
   IMU: OK
   BLE: advertising as SynapSense
   ```

The board setup is all in `platformio.ini`. We're using the mbed version of
the Arduino core (`seeed-xiao-mbed-nrf52840-sense`). The platform has to be
the GitHub link because Seeed's platform isn't in PlatformIO's registry.

### Seeing the IMU data

By default the IMU readings aren't printed, so the serial monitor stays
readable. To stream them (for example to graph them in Teleplot), change this
line in `platformio.ini` and upload again:

```ini
-D PRINT_IMU=1
```

### Red squiggles in VS Code

If VS Code underlines `NRF_P0` in red but the build succeeds, it's just the
editor not finding a header. Run **PlatformIO: Rebuild IntelliSense Index**
from the command palette. If Build says SUCCESS, the code is fine.

## LED

| LED | Meaning |
|-----|---------|
| Green blinking | Running |
| Blue | A phone is connected |
| Red | The IMU or Bluetooth didn't start (check the serial monitor) |

## Testing Bluetooth with your phone

Install **nRF Connect for Mobile** (by Nordic Semiconductor) and allow its
Bluetooth permissions.

1. Scan and connect to **SynapSense**. The blue LED turns on.
2. **Battery Service** shows the battery level (a placeholder 100% for now).
3. In the SynapSense service:
   - `5E1F0002…` is the **alert**. Tap the subscribe button so the phone
     gets alerts pushed to it, and the quote button to show it as text.
   - `5E1F0003…` is **control**. Write `TEST` to it as UTF-8 text.
4. The alert should change by itself to something like
   `TEST ALERT #3 | t=120s | link OK`. The number goes up each time.

The serial monitor shows the board's side of it:

```
BLE cmd: 'TEST'
BLE alert: TEST ALERT #3 | t=120s | link OK  (notified)
```

`(notified)` means the phone was subscribed and the alert was pushed to it.

Heads up: nRF Connect's log tab doesn't list incoming notifications, so check
the value on the services tab instead.

## Code layout

```
include/        headers (what each part can do)
  led.h  imu.h  ble_link.h
src/
  main.cpp      setup and the main loop
  led.cpp       RGB LED, written straight to the GPIO registers
  imu.cpp       reads the accelerometer and gyroscope
  ble_link.cpp  Bluetooth services and alerts
```

Each part lives in its own file so we can work on them at the same time
without stepping on each other.

## Still to do

- Real battery level from the ADC
- Timer interrupt for IMU sampling instead of `millis()`
- Detection algorithm
- Pre-alert with a cancel window, and the rest of the control commands
  (ACK, CANCEL, ARM, DISARM)
