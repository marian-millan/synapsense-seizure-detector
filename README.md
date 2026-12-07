# Embedded Challenge

Embedded Challenge (Fall 2026) project: a wrist-worn device that watches
for the kind of movement you see in a tonic-clonic seizure and sends an alert
to a phone over Bluetooth.

It runs on the **Seeed Studio XIAO nRF52840 Sense**, which has a motion sensor
(accelerometer + gyroscope) and Bluetooth built in.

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

## LED

| LED | Meaning |
|-----|---------|
| Green blinking | Monitoring |
| Red fast blinking | Pre-alert: something was detected, 10 seconds to cancel |
| Red solid | Alert sent to the phone (or the IMU/Bluetooth didn't start) |
| Blue | A phone is connected |

## How an alert works

When the detector thinks it sees a seizure, the watch doesn't message the
phone straight away:

1. **Pre-alert.** The red LED blinks fast for 10 seconds. If the wearer is
   fine (say they were just shaking their hand), they can cancel it by writing
   `CANCEL` from the phone.
2. **Alert.** If nobody cancels, the alert goes to the phone and the red LED
   stays on. Writing `ACK` clears it.
3. **Cooldown.** For 60 seconds after an alert, new detections are ignored,
   so one long seizure doesn't send a pile of alerts.

If the phone isn't connected (or isn't subscribed) when the alert fires, the
watch keeps it and sends it as soon as the phone subscribes again.

The alert looks like this:

```
SEIZURE ALERT | conf 87% | t=00:12:41 | bat 100%
```

`conf` is how sure the detector is, `t` is the time since the watch was
turned on (there's no real clock on the board), and `bat` is the battery.
Alerts triggered with `TEST` start with `[TEST]`.

The timings are at the top of `include/alert.h`.

## Testing Bluetooth with your phone

Install **nRF Connect for Mobile** (by Nordic Semiconductor) and allow its
Bluetooth permissions.

1. Scan and connect to **SynapSense**. The blue LED turns on.
2. **Battery Service** shows the battery level (see "Battery" below).
3. Open the SynapSense service. For `5E1F0002…` (alert) and `5E1F0004…`
   (status), tap the subscribe button so updates get pushed to the phone,
   and the quote button to show them as text.
4. Write commands to `5E1F0003…` (control) as UTF-8 text:

| Command | What it does |
|---------|--------------|
| `TEST` | Pretends the detector fired, so you can try the whole flow |
| `CANCEL` | Cancels a pre-alert |
| `ACK` | Clears an alert |
| `DISARM` / `ARM` | Turns monitoring off / on |
| `STATUS` | Sends the current status again |
| `BAT` | Reads the battery right now and shows the voltage on status |

Try it: write `TEST`, watch the red LED blink and the status change to
`PRE-ALERT`. Then either write `CANCEL` (status says `CANCELLED`) or wait 10
seconds and the alert shows up. Remember the 60 second cooldown after an
alert; `TEST` is ignored until it's over.

The serial monitor shows the board's side:

```
BLE cmd: 'TEST'
BLE status: PRE-ALERT: write CANCEL within 10 s
BLE alert: [TEST] SEIZURE ALERT | conf 90% | t=00:02:13 | bat 100%  (notified)
BLE status: ALERT SENT: write ACK to clear
```

`(notified)` means the phone was subscribed and the alert was pushed to it.

Heads up: nRF Connect's log tab doesn't list incoming notifications, so check
the values on the services tab instead.

## IMU sampling

The IMU is sampled at exactly 50 Hz by a hardware timer (TIMER4) that fires
an interrupt every 20 ms. The interrupt just counts the tick; the main loop
then reads the IMU and stores the sample. (The IMU is on I2C, which can't be
used from inside an interrupt on this framework.)

Readings are calibrated before they're stored. Keep the watch still for a few
seconds when it turns on so it can measure the gyro bias; if it's moving,
it uses the saved values from `imu-test/` instead. The accelerometer offsets
also come from there, and they belong to the board that was tested.

The last 5 seconds (250 samples) are kept in a ring buffer. The detector can
grab them, oldest first, with:

```cpp
ImuSample w[WINDOW_LEN];
samplerWindow(w, WINDOW_LEN);
```

Every 10 seconds the serial monitor prints a check:

```
IMU: 500 samples in 10 s, window 250/250, missed 0
```

500 means it's really running at 50 Hz. `missed` counts ticks the loop was too
busy to handle and should stay at 0. The first line after startup shows fewer
samples because it includes the boot time.

## Battery

The watch reads the battery voltage once a minute with the chip's ADC and
turns it into a percentage. It shows up in three places: the Battery Service
in nRF Connect, the `bat` part of every alert, and the serial monitor
(`BAT: 3.92 V, 70%`).

If it drops below 15% the status changes to `LOW BATTERY`. That's reported
separately from seizure alerts, so a dead battery never looks like a seizure.

With only USB plugged in and no battery, the reading is meaningless (it
shows whatever the charger chip outputs), so test it on battery.

Hardware note for whoever wires the battery: on the XIAO, pin P0.14 must stay
LOW. The code sets it LOW at startup. Driving it HIGH can damage the
battery-sense pin.

## Code layout

```
include/        headers (what each part can do)
  led.h  imu.h  sampler.h  ble_link.h  alert.h  battery.h
src/
  main.cpp      setup and the main loop
  led.cpp       RGB LED, written straight to the GPIO registers
  imu.cpp       reads the accelerometer and gyroscope
  sampler.cpp   50 Hz timer interrupt and the 5 s ring buffer of samples
  ble_link.cpp  Bluetooth services (just moves data to and from the phone)
  alert.cpp     pre-alert, cancel, cooldown and the LED patterns
  battery.cpp   battery voltage with the ADC, written straight to its registers
```

Each part lives in its own file so we can work on them at the same time
without stepping on each other.

## Still to do

- Detection algorithm (it calls `alertDetected(confidence)` when it fires)
- Cancel by double-tapping the watch, not just from the phone
