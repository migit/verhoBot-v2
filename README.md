<div align="center">

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="https://github.com/user-attachments/assets/aba6153e-b872-4d4a-9a58-02b24fb0d8ed">
  <source media="(prefers-color-scheme: light)" srcset="https://github.com/user-attachments/assets/56020f1e-bfad-4f00-b733-0ede581f7c40">
  <img width="100%" height="100%" alt="verho_banner" src="https://github.com/user-attachments/assets/3a6c4d62-edfc-40f7-b2f0-12bc582d1462">
</picture>

# VerhoBot **V2**

### Darkness when you sleep. Sunlight when you wake.
*The second-generation open-source curtain robot — custom PCB, real position sensing, smart-home native.*

[![Status](https://img.shields.io/badge/status-in%20design-b84a00)](#roadmap)
[![Hardware](https://img.shields.io/badge/hardware-CERN--OHL-blue)](#license)
[![Firmware](https://img.shields.io/badge/firmware-MIT-green)](#license)
[![MCU](https://img.shields.io/badge/MCU-ESP32--C3-red)](#hardware)
[![PlatformIO](https://img.shields.io/badge/built%20with-PlatformIO-orange)](#getting-started)
[![OSHWA](https://img.shields.io/badge/V1-OSHWA%20FI000004-brightgreen)](https://certification.oshwa.org/fi000004.html)
[![Made in Finland](https://img.shields.io/badge/made%20for-Finnish%20summer-003580)](#why-verhobot)

[**V1 repo**](https://github.com/migit/verhoBot) · [**Web flasher**](https://myworks.gt.tc/verhobot) · [**Thingiverse**](https://www.thingiverse.com/thing:7370927) · [**Roadmap**](#roadmap) · [**Contribute**](#contributing)

</div>

---

## Why VerhoBot?

In Finland the summer sun barely sets. Blackout curtains save your sleep, then
keep the morning light out. **VerhoBot rides your existing curtain, closes it when
you need dark, and opens it when it's time to wake up.** No rope, no pulley, no
cloud, no subscription.

V1 proved the idea: **72 stars, OSHWA-certified (FI000004), weeks of daily
runtime on a 300 mAh cell.** V2 turns a great prototype into a *product-grade*
open-hardware platform.

## What's new in V2

| | **V1** (stable, maintained) | **V2** (this repo) |
|---|---|---|
| Board | ESP32-C3 Super Mini + breakouts | **Single custom PCB**, integrated power, charging and motor driver |
| Position | Time-based (`CURTAIN_TRAVEL_TIME`), drifts | **Sensed position** (endstops / encoder), self-calibrating |
| Stall safety | None | **Motor current monitoring** with stall and obstacle detection |
| Wi-Fi setup | AP + dashboard, no re-provisioning | **Captive portal**, re-provisionable any time |
| Discovery | Find IP in router list | **`verhobot.local`** (mDNS) |
| Smart home | Planned | **MQTT + Home Assistant auto-discovery** |
| Wake logic | Fixed schedule | **Sunrise/sunset-aware** automation, smart alarm mode |
| Power | Always-on status LED | **Power-gated** peripherals, no vampire LED |
| Enclosure | Sized around the parts | **Designed around the PCB**, 80 × 40 mm footprint class |

> V2 items are **design goals**, not shipped features. Status lives in the [roadmap](#roadmap).

## Highlights

- **Sun-aware scheduling.** Open at sunrise, close at sunset, with offsets. Works offline from date and location.
- **Knows where it is.** No more drift; calibrate once, trust forever.
- **Won't fight your curtains.** Stall detection protects fabric, rail and motor.
- **Home Assistant native.** MQTT discovery, plus a clean REST API for everything else.
- **Weeks between charges.** Deep sleep first, awake only when it matters.
- **USB-C** charging and a web-based flasher for updates (OTA after first flash).
- **Fully open.** Schematic, PCB, firmware, CAD. No vendor lock-in. You own everything.

## How it works

```mermaid
flowchart LR
    RTC[Deep sleep<br/>RTC timer] -->|scheduled wake| W[Wake]
    BTN[Wake button] -->|manual wake| W
    W --> S[Read position + battery]
    S --> M[Move curtain<br/>current-monitored]
    M --> N[Wi-Fi + web server<br/>60 s window]
    N -->|idle| RTC
    N -.->|MQTT / REST| HA[(Home Assistant)]
```

Wake → move → report → sleep. The bot is awake for seconds a day, which is the
whole reason a tiny cell can last.

## Hardware

### PCB

<img width="1573" height="865" alt="3D_PCB" src="https://github.com/user-attachments/assets/70e060f9-df0d-4cb0-bf45-b43713f6956a" />


### Architecture

<img width="1774" height="887" alt="ESP32-C3 Robotic Power Architecture" src="https://github.com/user-attachments/assets/678a362a-48ca-4c57-b966-ec369059ed17" />




| Block | V1 part | V2 direction |
|---|---|---|
| MCU | ESP32-C3 Super Mini | ESP32-C3 module placed directly on the PCB |
| Motor | N20, 100 RPM, 6 V class | N20 100 RPM (kept, proven torque/speed balance) |
| Driver | TB6612FNG | TB6612FNG, with a shunt for current sensing |
| Charging | USB-C Li-ion charger | USB-C Li-ion charger, on-board |
| Boost | MT3608 to ~5.5 V motor rail | MT3608-class boost, on-board |
| Battery | 3.7 V 300 mAh | Chosen to fit the new enclosure |
| Position | Time-based | Endstop / encoder (under evaluation) |

### Mechanical

- Rail-mounted, compatible with existing curtains
- 3D-printable two-piece shell, designed **around the PCB**, not the other way round
- STL / STEP in [`/mechanical`](mechanical/)

### Files

```
hardware/      KiCad project, schematic PDF, Gerbers, BOM, pick-and-place
firmware/      PlatformIO project (ESP32-C3)
mechanical/    STL, STEP, print notes
web/           Dashboard and Web Serial flasher sources
docs/          Build guide, API, images, design notes
```

## Getting started

> Firmware and hardware are under active development. These instructions describe the intended V2 flow.

```bash
git clone https://github.com/migit/verhoBot-v2.git
cd verhoBot-v2/firmware
pio run -t upload        # first flash over USB-C
pio device monitor
```

**First boot**

1. Join the `VerhoBot-Setup` Wi-Fi network (captive portal opens automatically).
2. Enter your Wi-Fi credentials and schedule, then save.
3. Open `http://verhobot.local`.
4. Run the one-time calibration: fully open, then fully closed.

Prefer no toolchain? Use the [web flasher](https://myworks.gt.tc/verhobot).

## Dashboard

A technical-drawing aesthetic: paper-white, burnt orange, monospace. Live position,
battery, next scheduled action, manual control, calibration and OTA.

<!-- Add a screenshot or GIF: docs/images/dashboard.png -->

## Integrations

| Interface | Status |
|---|---|
| Web dashboard | ✅ carried over from V1, redesigned |
| REST API | 🛠 planned |
| MQTT + Home Assistant discovery | 🛠 planned |
| Matter (Wi-Fi) | 🔬 exploring |

## Roadmap

- [x] V1 stable, OSHWA certified, maintained separately
- [ ] **Phase 1, Hardware:** schematic review, custom PCB, enclosure fit
- [ ] **Phase 2, Firmware core:** state machine, sensed position, stall detection
- [ ] **Phase 3, Connectivity:** captive-portal provisioning, mDNS, OTA
- [ ] **Phase 4, Smart home:** MQTT, Home Assistant discovery, sunrise/sunset logic
- [ ] **Phase 5, Release:** build guide, BOM, OSHWA certification for V2

Later: ambient-light-triggered opening, multi-bot groups, solar trickle charging.

## Design principles

Open-source first · Repairable · Affordable parts · Low power · Easy to build ·
Easy to modify · **No vendor lock-in**

## Contributing

Schematic and PCB review is the most valuable help right now. Open an issue,
comment on a draft, or send a PR. See [`CONTRIBUTING.md`](CONTRIBUTING.md).

## Acknowledgements

- PCB fabrication and assembly support: **PCBWay**
- The makers who starred, forked and tested V1

## License

- **Hardware:** CERN-OHL-P
- **Firmware and software:** MIT
- **Docs and media:** CC BY 4.0

V1 is OSHWA-certified under UID **FI000004**.

<div align="center">

**VerhoBot** · *Built for the Finnish summer. Makers for makers.*

</div>
