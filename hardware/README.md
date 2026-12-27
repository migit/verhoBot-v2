# VerhoBot V2 - Hardware

Custom electronics and PCB documentation for **VerhoBot V2**, an open-source, battery-powered smart curtain robot.

VerhoBot V2 introduces a custom-designed carrier PCB built around the ESP32-C3 SuperMini. The board integrates battery charging, voltage boosting, motor control, power management and expansion interfaces into a compact assembly designed for the VerhoBot enclosure.

The PCB has been manufactured, with PCB fabrication and SMD assembly sponsored by **PCBWay**.

## PCB Revision 0.3

| Specification | Details |
|---|---|
| Board revision | 0.3 |
| PCB manufacturer | PCBWay |
| Board dimensions | Approximately 69.2 × 35.0 mm |
| PCB layers | 2 |
| Base material | FR-4 |
| Board thickness | 1.6 mm |
| Copper weight | 1 oz |
| Surface finish | HASL lead-free / ENIG |
| Silkscreen | White |
| Mounting | 2 × M2 non-plated holes |
| Assembly | Top-side SMD and selected through-hole components |
| Design software | KiCad |

**Revision 0.3** includes corrected ESP32-C3 SuperMini socket placement and updated routing. It supersedes the earlier revision 0.2 Gerber files.

## 1. PCB Design

The V2 carrier board consolidates the primary electronics into one PCB, reducing external wiring and simplifying assembly.

<img width="100%" height="50%" alt="verhoBot-pcb1" src="https://github.com/user-attachments/assets/92e42447-42a2-4d7f-b145-67bfae7afd2c" />

<img width="100%" height="50%" alt="verhoBot-pcb2" src="https://github.com/user-attachments/assets/13f68ce9-285e-4cb4-a6a9-94fde7010f72" />


### Main functional blocks

- ESP32-C3 SuperMini controller interface.
- USB-C power input.
- Li-ion battery charging.
- Boost voltage conversion.
- Reverse-polarity protection.
- Dual-channel DC motor driver.
- Battery-voltage monitoring.
- Encoder expansion interface.
- Manual wake-up button.
- Main power switch.

## 2. Main Components

| Reference | Component | Function |
|---|---|---|
| U2 | MCP73831T-2ACI/OT | Single-cell Li-ion charger |
| U3 | MT3608 | DC-DC boost converter |
| U4 | TB6612FNG | Dual DC motor driver |
| Q1 | AO3401A | Reverse-polarity protection |
| D1, D2 | SS14W / B5819W | Schottky diodes |
| D3 | PESD5V0S1BA | USB input transient protection |
| L1 | 22 µH inductor | Boost converter |
| J1 | USB-C | Power input |
| J2, J3 | 1×8 female sockets | ESP32-C3 SuperMini interface |
| J4 | JST-PH 2-pin | Battery connection |
| J5 | 1×2 header | Motor connection |
| J6 | 1×4 header | Encoder expansion |
| SW1 | SPDT slide switch | Power switching |
| SW2 | Omron B3U-1000P | Wake-up button |

The component values, footprints and manufacturer part numbers are documented in the PCBWay BOM.

## 3. Power Management

The PCB integrates battery charging and voltage conversion.

### USB-C charging

The MCP73831 provides single-cell Li-ion/LiPo charging.

- USB-C power input.
- 4.2 V battery charging.
- Programmable charging current.
- 6.8 kΩ PROG resistor, approximately 150 mA nominal charge-current setting.

### Boost converter

The MT3608 provides the boost-conversion stage.

The board includes the associated inductor, switching components and filtering capacitors.

### Battery connection

The battery connects through J4, a two-pin JST-PH connector.

- Single-cell 3.7 V nominal Li-ion/LiPo.
- Battery polarity must be observed.
- Use a protected battery configuration.

**Important:** Verify the actual assembled board's power rails and charging behavior before connecting the motor or operating the robot.

## 4. Motor Control

The TB6612FNG provides bidirectional DC motor control.

The motor connects through J5.

The board is designed for the N20 6 V geared motor used in the VerhoBot mechanical assembly.

Motor control is handled by the ESP32-C3 through the motor driver's control inputs.

The firmware is responsible for direction control, PWM operation and movement scheduling.

## 5. ESP32-C3 Interface

The ESP32-C3 SuperMini is installed using two 1×8 female socket headers, J2 and J3.

The module is removable, allowing replacement and easier development.

The USB-C connector on the SuperMini must face the designated side of the carrier board as indicated in the assembly drawing.

## 6. Expansion Interface

J6 provides a four-pin expansion connector.

| Pin | Signal |
|---|---|
| 1 | 3V3 |
| 2 | GND |
| 3 | ENC_A |
| 4 | ENC_B |

This interface is intended for encoder feedback and future hardware extensions.

## 7. PCB Manufacturing Files

The PCBWay manufacturing package includes:

| File | Description |
|---|---|
| `verhobot_pcbway_gerbers.zip` | Gerber manufacturing layers and Excellon drill files |
| `verhobot_bom_pcbway.xlsx` | Bill of Materials |
| `verhobot_pick_and_place.csv` | SMD component centroid/placement data |
| `verhobot_assembly_drawing_top.pdf` | Top-side assembly drawing |
| `verhobot_assembly_orientation_top.png` | Assembly orientation reference |
| `PCBWAY_ORDER_NOTES.txt` | Manufacturing and assembly instructions |

These files document revision 0.3.

## 8. Assembly Notes

The PCBWay assembly configuration covers top-side SMD components and selected through-hole headers.

The following components are intentionally not factory-fitted:

- ESP32-C3 SuperMini module.
- N20 gear motor.
- LiPo battery.
- Two M2 mounting screws.

The following test pads are designated DNP (Do Not Populate):

- TP2
- TP3
- TP4

The SuperMini, motor and battery are installed separately during final assembly.

## 9. Hardware Validation

Recommended verification before final installation:

- [ ] Inspect PCB soldering and component orientation.
- [ ] Verify USB-C input voltage.
- [ ] Verify battery charging operation.
- [ ] Check battery polarity.
- [ ] Measure boost converter output.
- [ ] Verify ESP32-C3 boot and programming.
- [ ] Verify motor driver operation.
- [ ] Test motor direction and PWM.
- [ ] Verify encoder expansion connections.
- [ ] Test power switch and wake-up button.
- [ ] Measure standby power consumption.
- [ ] Perform full mechanical curtain-travel testing.

## 10. Sponsorship and Acknowledgements

### PCBWay - PCB Manufacturing Partner

**Special thanks to PCBWay for sponsoring the VerhoBot V2 PCB fabrication and SMD assembly.**

Their manufacturing support helped bring the custom carrier PCB from the KiCad design stage to a physically manufactured and assembled board.

PCBWay supported the production of the revision 0.3 PCB, including printed circuit board fabrication and surface-mount component assembly.

<img width="10%" height="10%" alt="pcbway-logo" src="https://github.com/user-attachments/assets/16e149ed-ae63-4d9a-a27f-b8a45d124b60" />

Visit: https://www.pcbway.com/

## 11. Open Hardware

VerhoBot V2 is an open-source hardware project. The PCB design and associated manufacturing documentation are intended to support inspection, modification, replication and community contributions.

Refer to the repository license for the applicable hardware licensing terms.

---

**VerhoBot V2**

Built for the Finnish summer.

Open hardware. Open software. Built by makers, for makers.
