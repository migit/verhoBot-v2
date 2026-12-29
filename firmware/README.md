# VerhoBot V2 firmware

ESP32-C3 SuperMini firmware for the VerhoBot V2 carrier board (PCB rev 0.3).
Built with Arduino-ESP32 core 4.0.0 (pioarduino).

## What it does

| Feature | Notes |
|---|---|
| **Encoder position control** | Quadrature decoder on GPIO6/7 (EXP header). Position in counts, shown as 0-100 %. |
| **Auto-calibration** | Drives closed until the encoder stops, then open until it stops, stores the travel and the encoder direction. |
| **Stall detection** | In encoder mode a move is stopped if the counts freeze for 700 ms. |
| **Time-based fallback** | Without a calibrated encoder it behaves like V1: full travel = `CURTAIN_TRAVEL_TIME` ms. |
| **Soft start / stop** | 20 kHz PWM ramps, adjustable speed, reversible direction. |
| **Scheduler** | 8 slots, weekday mask, target position 0-100 %, local time with DST (Europe/Helsinki by default). |
| **Deep sleep** | Wakes on timer or the wake button (GPIO1). The motor driver stays in standby (STBY held low). |
| **Battery** | Voltage, percentage, charger state (GPIO10, STAT), motor lockout below 3.35 V. |
| **Provisioning** | No hard-coded credentials. If there is no WiFi (or it fails) the board opens `VerhoBot-XXXX` with a captive portal. |
| **Dashboard + API** | Dark HUD page at `http://verhobot.local`, JSON API under `/api/`. |
| **OTA** | ArduinoOTA on `verhobot.local` (password = device key). |

## Pin map (matches pins.h)

| Signal | GPIO | Signal | GPIO |
|---|---|---|---|
| AIN1 | 2 | Wake button | 1 |
| AIN2 | 3 | Battery ADC | 0 |
| PWMA | 4 | Charger STAT | 10 |
| STBY | 5 | Encoder A / B | 6 / 7 |

## Build and flash

```
pio run -t upload          # first time, over the SuperMini USB-C
VERHOBOT_KEY=yourkey pio run -e verhobot_ota -t upload   # later, over WiFi
pio device monitor
```
If the board does not enumerate, hold BOOT, tap RST, release BOOT.

## First run

1. Power the board (battery, slide switch on) and flash the firmware.
2. Open the serial monitor and note the `login:` line (the device key).
   Join the WiFi `VerhoBot-XXXX` using that key as the password, open any web page, pick your network, **Save & reboot**.
3. Open `http://verhobot.local` and log in as `admin` with the key. Check **battery**, **mode** and **encoder**.
4. Press **JOG** to confirm the direction. If it is reversed, tick *Reverse motor direction* in Settings.
5. **Calibrate:**
   - Auto: press **AUTO CALIBRATE** (needs soft end stops or an encoder that stops when the curtain stops).
   - Manual: jog to the closed end -> **SET CLOSED HERE**, jog to the open end -> **SET OPEN HERE**.
6. Add schedule entries and press SAVE on each row.

## Behaviour

- **Timer wake:** runs the due event, re-syncs the clock if it is older than 24 h, goes back to sleep. No web server.
- **Button wake:** toggles the curtain (below 50 % -> open, otherwise close), then keeps WiFi and the dashboard up for the "awake after button" time.
- **Power-on / reset:** dashboard stays up for 5 minutes. Use **STAY AWAKE** for 30 minutes of OTA or testing.
- **Long sleeps** are halved repeatedly (2 h cap) so the RTC clock drift stays small. The clock is re-synced about once a day.

## JSON API (all GET)

`/api/status`, `/api/open`, `/api/close`, `/api/move?pct=40`, `/api/stop`,
`/api/jog?dir=open|close&ms=250`, `/api/calibrate`, `/api/setlimit?which=open|closed`, `/api/setpos?pct=50`,
`/api/schedule?i=0&en=1&h=7&m=30&d=127&p=100` (`d` = weekday bitmask, bit0 = Sunday),
`/api/settings?inv=0&spd=80&win=60`, `/api/wifi?ssid=..&pass=..`, `/api/scan`, `/api/stay?on=1`, `/api/reboot`.

## Hardware notes that affect the firmware

- **Encoder power:** the encoder is powered from the EXP header 3V3 pin and keeps drawing a few mA in deep sleep. Unplug its VCC for long battery life.
- **GPIO2 (AIN1)** is a strapping pin: the firmware keeps it HIGH when idle and before sleeping.
- **Position after sleep** is restored from flash. If you move the curtain by hand, use `/api/setpos` or recalibrate.
- **Battery divider** ratio is `BATTERY_CAL` (2.08). Calibrate it against a multimeter if the voltage looks off.
- **Antenna:** a few ground vias sit under the SuperMini antenna end. Range should be fine, but test it.

## Status

Compiles with pioarduino 61.04.00 (Arduino-ESP32 core 4.0.0). Not yet tested on hardware. Cores 3.x and 2.x are not verified.

The merged image for the web flasher (address `0x0`) is `.pio/build/verhobot_v2/firmware.factory.bin`.
Flashing it with a full erase resets settings and creates a new device key.

## Status LED

The onboard blue LED (GPIO8, active low) shows what the robot is doing.

| State | Light |
|---|---|
| Wake by button or power-on | Three quick swells |
| Ready | Slow breathing |
| Motor moving | Fast pulse |
| Connecting to Wi-Fi | Quicker breathing |
| Setup hotspot | Double blink |
| Charging | Very slow swell |
| Updating over the air | Rapid flicker |
| Error | Burst of three blinks |
| Low battery | One short blink every 3 s |
| Asleep | Off |

- If several states apply, only one pattern shows. Updating and moving take priority.
- Scheduled wake-ups stay dark unless the curtain moves.
- To dim the LED, lower `LED_MAX` in `include/led.h`.
- The red power LED is not controlled by firmware and may stay lit during sleep. Include it when you measure sleep current.
