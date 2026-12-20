# Automatic Street Light Controller

**LDR light sensing with moving-average filtering, hysteresis and minimum hold time, so the lamp switches cleanly at dusk and dawn.**

[![Compile firmware](https://github.com/GSKverse/ece-05-automatic-street-light/actions/workflows/compile.yml/badge.svg)](https://github.com/GSKverse/ece-05-automatic-street-light/actions/workflows/compile.yml) ![ECE](https://img.shields.io/badge/ECE-project-0f766e) ![Arduino](https://img.shields.io/badge/-Arduino-00979D) ![C++](https://img.shields.io/badge/-C%2B%2B-00599C) ![Relay](https://img.shields.io/badge/-Relay-6b7280) ![License: MIT](https://img.shields.io/badge/license-MIT-green)

![System architecture](docs/architecture.svg)

## Overview

The textbook "LDR switches a lamp" circuit chatters at dusk, when light hovers around the threshold.
This controller fixes that the way commercial photocells do: a **16-sample moving average**, two
separate thresholds (**hysteresis**), and a **minimum hold time** before any switch. Thresholds can be
tuned over serial and persist in **EEPROM**.

### Key features

- LDR + 10 kΩ divider read at 20 Hz
- Moving-average filter removes flicker
- Hysteresis band (ON < 300, OFF > 450 counts)
- 10 s minimum hold protects relay and lamp
- Runtime tuning via serial: `ON 300`, `OFF 450`
- Thresholds stored in EEPROM

## Signals

![Animated signal view](docs/signals.svg)

*Animated: the relay switches ON when light falls below the lower threshold and OFF only above the upper one (hysteresis).*

## How it works

The LDR's resistance falls as light increases. In a divider with a fixed 10 kΩ resistor:

$$V_{A0} = V_{CC}\,\frac{R_{fixed}}{R_{LDR} + R_{fixed}}$$

so the ADC reading rises with light. A single threshold oscillates when noise straddles it. Two
thresholds create a **Schmitt-trigger** behaviour in software:

- lamp turns **ON** only when light < `thrOn`
- lamp turns **OFF** only when light > `thrOff` (> `thrOn`)

The minimum hold time adds a second guard against passing headlights or clouds.

```mermaid
stateDiagram-v2
    [*] --> LampOff
    LampOff --> LampOn: light < ON threshold AND held 10 s
    LampOn --> LampOff: light > OFF threshold AND held 10 s
```

## Hardware

### Bill of materials

| Qty | Component | Purpose |
|---|---|---|
| 1 | Arduino Uno | Controller |
| 1 | LDR (GL5528) + 10 kΩ | Light sensor divider |
| 1 | 5 V relay module (opto-isolated) | Lamp switching |
| 1 | LED | Status |
| 1 | Lamp / LED strip | Load |

### Wiring

![Wiring diagram](docs/wiring.svg)

<details><summary>Pin map</summary>

| Arduino pin | Module | Module pin |
|---|---|---|
| `5V` | LDR divider | VCC |
| `A0` | LDR divider | OUT |
| `GND` | LDR divider | GND |
| `5V` | Relay module | VCC |
| `D7` | Relay module | IN |
| `GND` | Relay module | GND |

</details>

## Firmware


| Sketch | Target | Build size (avr-gcc -Os) |
|---|---|---|
| [`firmware/street_light/street_light.ino`](firmware/street_light/street_light.ino) | Arduino Uno (ATmega328P) | flash 6446 B (20%), RAM 262 B (13%) |

**Build**

```bash
arduino-cli core install arduino:avr
arduino-cli compile --fqbn arduino:avr:uno firmware/street_light
```

Every push is compiled automatically by GitHub Actions ([`compile.yml`](.github/workflows/compile.yml)).

### Serial output (115200 baud)

```text
time_ms,light_adc,lamp
61000,512,0
62000,296,1
```

## Verification plan

| Test | Method | Pass criterion |
|---|---|---|
| Hysteresis | Slowly dim and brighten a torch | Single clean ON and OFF transition |
| Transient immunity | Flash a light for 2 s at night | Lamp stays ON |
| EEPROM | Set `ON 250`, power-cycle | Threshold retained |

## Safety & limitations

Mains lamps must be switched by a rated, opto-isolated relay module in an enclosed box. Prototype with a 12 V LED strip.

## Roadmap

- [ ] Add an RTC for midnight dimming (PWM)
- [ ] Current sensor to detect a failed lamp

## Repository layout

```text
.github/workflows/compile.yml
.gitignore
LICENSE
README.md
docs/architecture.svg
docs/signals.svg
docs/wiring.svg
firmware/street_light/street_light.ino
```

---

**ECE-05 · Electronics & Communication** — ⬅️ Previous: [DHT22 Weather Station & Data Logger](https://github.com/GSKverse/ece-04-dht22-weather-station) · 🏠 [All projects](https://github.com/GSKverse) · Next: [PID Line-Following Robot](https://github.com/GSKverse/ece-06-pid-line-follower-robot) ➡️


<sub>© 2026 Gudipudi Sravan Kumar · MIT License</sub>
