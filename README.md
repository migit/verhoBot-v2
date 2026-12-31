<picture>
  <source media="(prefers-color-scheme: dark)" srcset="https://github.com/user-attachments/assets/1af8a198-7d25-48e2-88f3-5f1196d5d4bc">
  <source media="(prefers-color-scheme: light)" srcset="https://github.com/user-attachments/assets/53b96455-dda2-4d3b-a239-e46dd9a12c56">
  <img width="100%" height="100%" alt="verho_banner" src="https://github.com/user-attachments/assets/3a6c4d62-edfc-40f7-b2f0-12bc582d1462">
</picture>

<div align="center">

# VerhoBot V2

**The open curtain robot, rebuilt by a maker, for makers.**

![Status](https://img.shields.io/badge/STATUS-IN%20DEVELOPMENT-c8ff2e?style=flat-square&labelColor=101315)
![MCU](https://img.shields.io/badge/MCU-ESP32--C3-c8ff2e?style=flat-square&labelColor=101315)
[![V1](https://img.shields.io/badge/V1-OSHWA%20FI000004-e8ecee?style=flat-square&labelColor=101315)](https://certification.oshwa.org/fi000004.html)
![Made in](https://img.shields.io/badge/MADE%20IN-FINLAND-e8ecee?style=flat-square&labelColor=101315)

[Hardware](hardware/) · [V1 repo](https://github.com/migit/verhoBot) · [V1 on Thingiverse](https://www.thingiverse.com/thing:7370927) · [Discussions](https://github.com/migit/verhoBot-v2/discussions)

</div>

> **Status:** the rev 0.3 PCB is manufactured. The firmware compiles but has not yet been tested on hardware.

> ⚠️ **Rev 0.3 has no reverse-battery protection** (Q1 source and drain are swapped). Check battery polarity with a multimeter before plugging it in.

## Why I built it

Finnish summer nights barely get dark. Blackout curtains fix your sleep, then
block the sunrise that should wake you.

So I built a little robot that rides your existing curtain rail, closes it when
you need dark and opens it when it's time to wake up. No rope, no pulley, no
cloud, no subscription.

V1 got **122 stars, an OSHWA certification (FI000004)** and weeks of runtime on a
300 mAh cell, and a lot of you built it, forked it and told me what broke. The comments on
the V1 build video are the foundation of V2: stepper ideas, antenna warnings,
docking, even a steam locomotive. [Here's what you asked and what V2 does about it](#you-asked-v2-answers).
**V2 is built in the open with you.**

> [!NOTE]
> V1 stays stable and maintained in [its own repo](https://github.com/migit/verhoBot).
> V2 is a new generation and doesn't change what V1 promised.

## The next generation

V1 proved that a small robot can pull a real curtain. V2 rebuilds it around what V1 builders asked for.

| | V1 | V2 |
|---|---|---|
| Electronics | Separate modules and wiring | One carrier PCB |
| Position | Timed, can drift | Encoder counts, time-based fallback |
| Jams | No detection | Stall detection with an encoder |
| Wi-Fi access | Find the IP address | `verhobot.local` |

## How it works

```mermaid
flowchart LR
    Z["Deep sleep"] -->|timer or button| W["Wake"]
    W --> M["Move curtain"]
    M -->|button wake| N["Web dashboard"]
    M -->|timer wake| Z
    N -->|idle| Z
```

## Features

- Encoder position control with auto-calibration and stall detection
- Time-based fallback without an encoder
- 8 schedules with weekday selection and daylight saving time
- Deep sleep with timer and button wake
- Web dashboard and JSON API at `verhobot.local`
- Wi-Fi setup portal and over-the-air updates

## Architecture

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="docs/system-architecture-d.jpeg">
  <source media="(prefers-color-scheme: light)" srcset="docs/system-architecture-l.jpeg">
  <img width="100%" alt="VerhoBot V2 system architecture" src="docs/system-architecture-l.jpeg">
</picture>

## Hardware

| Part | Choice |
|---|---|
| Controller | ESP32-C3 SuperMini |
| Motor | N20 gear motor, 6 V |
| Motor driver | TB6612FNG |
| Charger | MCP73831, USB-C, about 150 mA |
| Boost | MT3608, about 5.5 V |
| Battery | Protected 3.7 V LiPo, JST-PH |

Gerbers and BOM are in [`hardware/`](hardware/).

## Quick start

1. Plug the SuperMini into the carrier board, then connect the motor and battery.
2. Build and flash with [PlatformIO](https://platformio.org/):
   ```bash
   cd firmware
   pio run -e verhobot_v2 -t upload
   ```
3. Open the serial monitor (`pio device monitor`) and note the device key on the `login:` line.
4. Join the `VerhoBot-XXXX` network with that key and enter your Wi-Fi details.
5. Open `http://verhobot.local`, log in as `admin` with the key and calibrate.

**Security:** each robot creates its own key for the setup network, web login and OTA updates. Traffic is plain HTTP, so keep the robot on a trusted network.

## Pin map

| GPIO | Signal | GPIO | Signal |
|---|---|---|---|
| 0 | Battery ADC | 4 | PWMA |
| 1 | Wake button | 5 | STBY |
| 2 | AIN1 | 6, 7 | Encoder A, B |
| 3 | AIN2 | 10 | Charger status |

## Design: a little train on your curtain rail

VerhoBot rides the rail and pulls the curtain behind it, like a locomotive pulling a carriage. That idea drives the case design: a compact engine body built around the PCB, with room for swappable shells. Build your own and share the STL.

## Positioning

The firmware shows curtain position from 0 to 100 %.

- **With an encoder:** auto-calibration finds both ends, then moves are measured in counts.
- **Without one:** position is estimated from run time. Set the closed and open ends by hand.

If you move the curtain by hand, recalibrate.

## Home Assistant

Native integration is **planned**: MQTT discovery first, with ESPHome being explored. The firmware already has a simple HTTP API, so this should work while the robot is awake (untested):

```yaml
rest_command:
  verhobot_open:
    url: "http://verhobot.local/api/open"
    username: admin
    password: !secret verhobot_key
  verhobot_close:
    url: "http://verhobot.local/api/close"
    username: admin
    password: !secret verhobot_key
```

The robot is unreachable during deep sleep, so use its built-in schedule for daily opening and closing.

## You asked, V2 answers

These came from comments on the V1 build video.

| You asked | V2 answer | Status |
|---|---|---|
| Count the travel instead of timing it | Encoder support | In firmware, untested |
| How does it wake from deep sleep? | RTC timer, plus a button on GPIO1 | In firmware, untested |
| ESPHome and Home Assistant | MQTT discovery and an ESPHome path | Planned / exploring |
| Better Wi-Fi than Super Mini clones | ESP32-C6 or a module with a proper antenna | Evaluating |
| Charge without plugging in a cable | Rail-end charging dock | Exploring |
| Two spring-loaded wheels for grip | Dual-wheel drive | Exploring |
| Make it look like a steam locomotive | Swappable shells | Open challenge |
| Fix the bot at the wall and run a cord | Anchor-and-cord adapter | Idea |
| Calibrate your 3D printer | Print profile and test piece | Planned |
| Less music in the video | Let the quiet motor do the talking | Noted |

## Roadmap

- [x] Rev 0.3 PCB manufactured
- [x] Firmware compiles
- [ ] Hardware test
- [ ] Web flasher with a tested firmware image
- [ ] Rev 0.4: reverse-polarity fix
- [ ] Case files and build guide
- [ ] MQTT and Home Assistant discovery
- [ ] OSHWA certification for V2

Later ideas: sunrise-aware schedules, ambient-light opening, multiple robots, solar trickle charging.

## Join the makers

Help is welcome with PCB review, firmware testing, Wi-Fi range, shell designs, Home Assistant and docs. Open an issue before big changes, keep pull requests small and say how you tested them.

Share your build in [Discussions](https://github.com/migit/verhoBot-v2/discussions) with `#verhobot`.

**Find me:** [GitHub](https://github.com/migit) · [Hackster](https://www.hackster.io/mikroller) · [Ko-fi](https://ko-fi.com/mikemakesstuff)

## License

Hardware: CERN-OHL-W v2 · Software: MIT · Docs and media: CC BY 4.0

Thanks to [PCBWay](https://www.pcbway.com/) for sponsoring PCB fabrication and assembly, and to everyone who starred, forked and tested V1.

<div align="center">

**Built for the Finnish summer.**

</div>
