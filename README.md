<picture>
  <source media="(prefers-color-scheme: dark)" srcset="https://github.com/user-attachments/assets/399810e4-1053-48b8-9c95-c2ba21bc63aa">
  <source media="(prefers-color-scheme: light)" srcset="https://github.com/user-attachments/assets/4461b7bf-24ba-460c-b8e2-25a0e6291683">
  <img width="100%" height="100%" alt="verho_banner" src="https://github.com/user-attachments/assets/3a6c4d62-edfc-40f7-b2f0-12bc582d1462">
</picture>


<div align="center">

### VERHOBOT **V2**
**The open curtain robot, rebuilt by a maker, for makers.**

[![STATUS](https://img.shields.io/badge/STATUS-IN%20DESIGN-c8ff2e?style=flat-square&labelColor=101315)](#04--roadmap)
[![MCU](https://img.shields.io/badge/MCU-ESP32--C3-c8ff2e?style=flat-square&labelColor=101315)](#03--build-it)
[![FLASH](https://img.shields.io/badge/FLASH-IN%20BROWSER-c8ff2e?style=flat-square&labelColor=101315)](#02--flash-it)
[![HARDWARE](https://img.shields.io/badge/HARDWARE-OPEN-c8ff2e?style=flat-square&labelColor=101315)](#08--license)
[![V1](https://img.shields.io/badge/V1-OSHWA%20FI000004-e8ecee?style=flat-square&labelColor=101315)](https://certification.oshwa.org/fi000004.html)
[![MADE IN](https://img.shields.io/badge/MADE%20IN-FINLAND-e8ecee?style=flat-square&labelColor=101315)](#why-i-built-it)

**[▶ FLASHER](https://migit.github.io/verhoBot-v2/flasher/)** · **[V1 REPO](https://github.com/migit/verhoBot)** · **[THINGIVERSE](https://www.thingiverse.com/thing:7370927)** · **[BUILD IT](#03--build-it)** · **[JOIN IN](#06--join-the-makers)**

</div>

---

## WHY I BUILT IT

Finnish summer nights barely get dark. Blackout curtains fix your sleep, then
block the sunrise that should wake you.

So I built a little robot that rides your existing curtain rail, closes it when
you need dark and opens it when it's time to wake up. No rope, no pulley, no
cloud, no subscription.

V1 got **72 stars, an OSHWA certification (FI000004)** and weeks of runtime on a
300 mAh cell, and a lot of you built it, forked it and told me what broke. The comments on
the V1 build video are the foundation of V2: stepper ideas, antenna warnings,
docking, even a steam locomotive. [Here's what you asked and what V2 does about it](#05--you-asked-v2-answers).
**V2 is built in the open with you.**

> [!NOTE]
> V1 stays stable and maintained in [its own repo](https://github.com/migit/verhoBot).
> V2 is a new generation and doesn't change what V1 promised.

**Who this is for:** first-time ESP32 builders, tinkerers who want a useful
project, PCB and firmware folks who like a real constraint (a coin of battery,
a quiet motor, a curtain that must not jam), and anyone tired of closed smart-home gear.

---

## 01 · WHAT'S NEW

| | V1 | **V2** |
|---|---|---|
| **Board** | ESP32-C3 Super Mini + breakouts | **One custom PCB**: power, charging, driver on board |
| **Position** | Time based, drifts | **Sensed**, self-calibrating |
| **Safety** | None | **Stall and obstacle detection** via motor current |
| **Wi-Fi setup** | AP + dashboard | **Captive portal**, re-provisionable any time |
| **Discovery** | Find the IP in your router | **`verhobot.local`** (mDNS) |
| **Smart home** | Planned | **MQTT + Home Assistant discovery** |
| **Schedule** | Fixed times | **Sunrise and sunset aware** |
| **Power** | Always-on status LED | **Power-gated** parts, no vampire LED |
| **Enclosure** | Sized around parts | **Designed around the PCB** |
| **Flashing** | Web flasher | **V2 web flasher** with firmware list and live console |

> [!IMPORTANT]
> V2 items are **design goals**, not shipped features. Real status is in the [roadmap](#04--roadmap).

### How it works

```mermaid
%%{init: {'theme':'base','themeVariables':{'background':'#0a0c0d','primaryColor':'#101315','primaryBorderColor':'#c8ff2e','primaryTextColor':'#e8ecee','lineColor':'#c8ff2e','secondaryColor':'#101315','tertiaryColor':'#0a0c0d','fontFamily':'monospace'}}}%%
flowchart LR
    RTC["DEEP SLEEP<br/>RTC timer"] -->|scheduled wake| W["WAKE"]
    BTN["WAKE BUTTON"] -->|manual wake| W
    W --> S["READ<br/>position + battery"]
    S --> M["MOVE<br/>current monitored"]
    M --> N["WI-FI + WEB<br/>60 s window"]
    N -->|idle| RTC
    N -.->|MQTT / REST| HA[("HOME ASSISTANT")]
```

Wake, move, report, sleep. It's awake for seconds a day, which is why a tiny cell lasts.

**How does it wake from deep sleep?** (asked in the V1 comments)

- **Scheduled wake:** the RTC timer wakes the ESP32-C3 at the next open or close time.
- **Button wake:** a push button on a dedicated wake GPIO. V1.2.1 moved it to GPIO1 because the C3 can't wake from deep sleep on the BOOT button.
- **Awake window:** after moving it serves the dashboard for 60 s, then sleeps again.

---

## 02 · FLASH IT

No drivers, no IDE. Plug in over USB-C, pick a build, flash from the browser.

**[▶ Open the V2 flasher](https://migit.github.io/verhoBot-v2/flasher/)**

```
01 PLUG IN  →  02 PICK BUILD  →  03 FLASH
PORT → SYNC → ERASE → WRITE → RESET
```

| Need | Detail |
|---|---|
| Browser | Chrome or Edge on desktop (Web Serial), over HTTPS |
| Cable | USB-C **data** cable (charge-only cables won't show a port) |
| No port? | Hold **BOOT** on the Super Mini while plugging in |
| Address | `0x0` merged image (default) or `0x10000` app only |
| Baud | 115200 |

<details>
<summary><b>Maintainers: publishing firmware to the flasher</b></summary>

Put builds in `web/flasher/bin/`. The flasher looks for them in this order:
`list.php`, then `manifest.json` (newest first), then a directory listing, then a single `firmware.bin`.

GitHub Pages can't run PHP or list folders, so use a manifest:

```json
["verhobot-v2-0.1.0.bin", "verhobot-v2-0.0.9.bin"]
```

Add `web/flasher/img/verhobot-v2.webp` (or `.png` / `.jpg`) for the unit photo.
</details>

**Prefer the toolchain?**

```bash
git clone https://github.com/migit/verhoBot-v2.git
cd verhoBot-v2/firmware
pio run -t upload
pio device monitor
```

**First boot:** join the `VerhoBot-Setup` network (the captive portal opens), enter
your Wi-Fi and schedule, then open `http://verhobot.local` and run calibration
once, fully open then fully closed.

---

## 03 · BUILD IT

### Parts

| Block | V1 | V2 direction |
|---|---|---|
| MCU | ESP32-C3 Super Mini | ESP32-C3 module on the PCB with a proper antenna keepout; C6 under evaluation |
| Motor | N20 100 RPM, 6 V class | N20 with feedback, or a small stepper (under evaluation) |
| Driver | TB6612FNG | TB6612FNG plus a shunt for current sensing |
| Charging | USB-C Li-ion charger | On board |
| Boost | MT3608 motor rail | On board |
| Battery | 3.7 V 300 mAh | Sized to the new enclosure |
| Position | Time based | Pulse counting (stepper steps or encoder/Hall), plus endstops |

```
USB-C ─► Li-ion charger ─► 3.7 V cell ─┬─► 3V3 ─► ESP32-C3 ─┬─► Motor driver ─► N20 gear motor
                                        │                     ├─► Position sensing
                                        └─► Boost rail ──────►├─► Current sense
                                                              └─► Battery ADC, wake button
```

### Repo map

```
hardware/     KiCad project, schematic PDF, Gerbers, BOM
firmware/     PlatformIO project (ESP32-C3)
mechanical/   STL, STEP, print notes
web/          flasher/ and dashboard sources
docs/         build guide, API, images
```

### Print it

Rail mounted, fits existing curtains, shell designed around the PCB. Files go in
[`mechanical/`](mechanical/) with print profile and tolerance notes; V1 models are on [Thingiverse](https://www.thingiverse.com/thing:7370927).

### Dashboard and integrations

The dashboard shares the flasher's look: dark panels, acid-lime accent,
segmented meters, monospace readouts, light mode via system setting.

| Interface | Status |
|---|---|
| Web dashboard | carried over from V1, restyled |
| V2 web flasher | done |
| REST API | planned |
| MQTT + Home Assistant discovery | planned |
| ESPHome compatible firmware path | exploring |
| Matter over Wi-Fi | exploring |

<!-- docs/images/dashboard.png -->

---

## 04 · ROADMAP

```
PHASE 1  HARDWARE      ░░░░░░░░░░  schematic review, PCB, enclosure fit
PHASE 2  FIRMWARE      ░░░░░░░░░░  state machine, pulse-counted position, stall detection
PHASE 3  CONNECTIVITY  ██░░░░░░░░  flasher done · captive portal, mDNS, OTA
PHASE 4  SMART HOME    ░░░░░░░░░░  MQTT, HA discovery, ESPHome path, sun-aware logic
PHASE 5  RELEASE       ░░░░░░░░░░  build guide, BOM, OSHWA for V2
```

Later: ambient-light opening, multi-bot groups, solar trickle charge, charging dock, shell skins, anchor-and-cord adapter.

---

## 05 · YOU ASKED, V2 ANSWERS

These are real comments from the V1 build video. Thank you. Several of them
changed the V2 plan.

| You said | What V2 does | Status |
|---|---|---|
| Use a small **stepper** and count pulses instead of timing the travel (came up twice) | Real position from pulses. Stepper vs N20 with encoder or Hall is being compared on noise, torque and battery cost | EVALUATING |
| A variant that **recharges at a docked position**, since cable charging is a chore | Rail-end dock with charge contacts. Cable-only stays the cheap default | EXPLORING |
| **How does it wake from deep sleep?** | Documented [above](#how-it-works): RTC timer plus a button on a real wake pin | DOCUMENTED |
| **Two wheels**, one each side of the rail, **spring-pressed** | Spring-preloaded dual-wheel drive for grip | EXPLORING |
| **C3 Super Mini clones have awful Wi-Fi antennas**; the C6 has Zigbee and is steadier | Own PCB with a proper antenna keepout. C6 for Zigbee/Thread is under evaluation | EVALUATING |
| **ESPHome + Home Assistant** would be nice | An ESPHome-compatible path next to native MQTT discovery | EXPLORING |
| **Fix the bot at the wall end** and run a cord around a pulley | Optional anchor-and-cord adapter for rails that won't grip | ADAPTER IDEA |
| **V2 should look like a steam locomotive** (it pulls the curtain like a train) | Swappable shell skins. A locomotive shell is officially invited | OPEN CHALLENGE |
| **Calibrate your 3D printer** | Fair. Print profile, tolerances and a test piece go in `mechanical/` | PLANNED |
| **Hate the music** | Noted. The next video lets the quiet motor do the talking | NOTED |

Got an idea that isn't here? [Open a Discussion](https://github.com/migit/verhoBot-v2/discussions).

---

## 06 · JOIN THE MAKERS

V2 gets better when people poke at it. Here's where you can help, whatever your skill level.

**Help wanted**
- **PCB review.** Read the schematic draft before anything gets manufactured.
- **Current sensing.** Shunt value, filtering and stall thresholds for N20 motors.
- **Position sensing.** Stepper pulses, Hall, or encoder: what has worked for you?
- **Wi-Fi range.** Antenna layout tips, C3 vs C6 results from your own boards.
- **Shell skins.** Locomotive, spaceship, whatever you like. Fit the PCB and share the STL.
- **Home Assistant.** MQTT discovery and a custom card.
- **Docs and translations.** A clear build guide is worth as much as firmware.
- **Test on your curtains.** Heavy, light, rod, rail: report what happens.

**Share your build.** Open a Discussion or tag your post `#verhobot`. Photos of
mounts, odd curtains and failures all help the next person.

**How to contribute**
1. Open an issue before big changes.
2. Keep PRs small and describe how you tested.
3. For hardware changes, include a schematic snippet or a photo.

See [`CONTRIBUTING.md`](CONTRIBUTING.md). Questions are welcome; nobody gets mocked for first-project mistakes.

**Find me**
[GitHub](https://github.com/migit) · [Hackster](https://www.hackster.io/mikroller) · [Ko-fi](https://ko-fi.com/mikemakesstuff)

If V2 saves you a sleepless summer, a star or a Ko-fi coffee helps me keep building in the open.

Thanks to **PCBWay** for fabrication support and to everyone who starred, forked and tested V1.

---



**Principles:** open source first, repairable, affordable parts, low power, easy to
build, easy to modify, no vendor lock-in.

---

## 07 · LICENSE

| | |
|---|---|
| Hardware | CERN-OHL-P (or your chosen OSHWA compatible license) |
| Firmware and software | MIT |
| Docs and media | CC BY 4.0 |

V1 is OSHWA certified under UID **FI000004**.

<div align="center">

<br>

**VERHOBOT V2** · *Built for the Finnish summer. Makers for makers.*

</div>
