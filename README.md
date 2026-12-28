<div align="center">

# 🏠 HomeAutomation

**An offline, voice-controlled room controller on a single ESP32-S3.**

Fan with 4 speeds, 2 lights and a power socket, controlled by voice or by
wall buttons, with no cloud and no Wi-Fi needed.

![Board](https://img.shields.io/badge/board-ESP32--S3%20N16R8-red)
![Framework](https://img.shields.io/badge/Arduino--ESP32-3.3.x-blue)
![Voice](https://img.shields.io/badge/voice-ESP--SR%20offline-green)
![Status](https://img.shields.io/badge/status-phase%201%20bench%20testing-orange)

</div>

---

## ✨ Features (Phase 1)
- 🎙️ **Offline voice:** say "Hi ESP" and then a command such as "turn on light one", "fan speed two" or "turn off everything". Speech recognition runs on the chip (Espressif ESP-SR).
- 🔘 **Manual buttons:** they keep working even if voice fails.
- 🌀 **Fan with 4 speeds** using capacitor steps (2.2 µF, 3.3 µF, both, direct). It has a hardware-safe interlock and a 200 ms gap between relay changes.
- 🔒 **Safe by default:** no relay clicks at boot, everything comes back off after a power cut, and a watchdog restarts a stuck controller.
- 💡 **Status LED:** blue while listening, green when it hears a command, yellow on timeout, red if voice failed.
- 🖥️ **Serial test commands** for bench testing without voice.

## 🗺️ Roadmap
| Phase | Scope | Status |
|---|---|---|
| 1 | Fan, 2 lights, socket, voice and buttons, fully offline | Firmware done, waiting for parts |
| 1.2 | AI voice assistant: wake word on the board; speech to text, LLM and text to speech on a home server; wired speaker | Planned |
| 2 | IR control of the AC, TV and RGB LED strip, with a learning mode | Planned |
| Final | PCB, enclosure, mains wiring (by an electrician) | Planned |

## 🔌 Hardware
| Part | Notes |
|---|---|
| ESP32-S3 DevKitC **N16R8** | 16 MB flash, 8 MB OPI PSRAM |
| 8-channel 5 V opto relay board | Active-low. Remove the JD-VCC jumper: JD-VCC to 5 V, VCC to 3.3 V |
| INMP441 I2S microphone | 3.3 V, L/R to GND |
| 4 push buttons | To GND, internal pull-ups |
| 5 V 2 A adapter | Plus 470 µF on the 5 V rail |
| Fan capacitors | 440 V AC, each with a 220 kΩ bleed resistor and 2.2 Ω in series |

### Pin map
| Function | GPIO |
|---|---|
| Fan relays: 2.2 µF, 3.3 µF, direct | 4, 5, 6 |
| Light 1, Light 2, Socket relays | 7, 15, 9 |
| Buttons: fan, light 1, light 2, socket | 8, 17, 18, 13 |
| Mic INMP441: SCK, WS, SD | 40, 41, 42 |
| Status LED (onboard RGB) | 48 (v1.0) / 38 (v1.1) |
| Reserved: LED strip relay, amp, IR | 16 · 14, 21, 47 · 10, 11, 12 |

## 🚀 Getting started
1. Install the **Arduino IDE 2** (or `arduino-cli`) with the **esp32 core 3.3.x**.
2. Open `firmware/HomeAutomation/HomeAutomation.ino`.
3. Choose these board settings: **ESP32S3 Dev Module**, Flash 16MB QIO, **PSRAM: OPI**, **Partition: ESP SR 16M**, USB CDC On Boot: Enabled.
4. Upload, then open the serial monitor at 115200 baud and type `st` to see the status.

With `arduino-cli`:
```bash
FQBN="esp32:esp32:esp32s3:FlashSize=16M,FlashMode=qio,PSRAM=opi,PartitionScheme=esp_sr_16,CDCOnBoot=cdc"
arduino-cli compile --fqbn "$FQBN" firmware/HomeAutomation
arduino-cli upload  --fqbn "$FQBN" -p /dev/ttyACM0 firmware/HomeAutomation
```

See [`firmware/README.md`](firmware/README.md) for the full command list and what to tune on the bench.

## 🗣️ Voice commands
| Say | Action |
|---|---|
| turn on / turn off light one | Light 1 |
| turn on / turn off light two | Light 2 |
| turn on / turn off socket | Socket |
| turn on / turn off fan | Fan (on = last used speed) |
| fan speed one / two / three | Fan speeds 1–3 |
| fan full speed | Fan direct |
| turn off everything | All off |

## 🧱 Firmware design
```
buttons ─┐
voice   ─┼──► event queue ──► controller ──► relays (the only code that touches relay pins)
serial  ─┘                        └────────► status LED
```
- The voice pipeline (ESP-SR) runs on **core 0**. The controller and buttons run on **core 1**.
- Inputs only post events. One controller task owns all state, so there are no races.
- The fan relay logic is pure code (`fan_logic.h`) and is tested on the PC:
  ```bash
  g++ -std=c++17 -I firmware/HomeAutomation test/fan_logic_test.cpp -o fan_test && ./fan_test
  ```

## 📁 Repository layout
```
├── CLAUDE.md            project brief: pins, phases, safety rules
├── PHASE1_PLAN.md       detailed phase 1 plan and milestones (M0–M7)
├── firmware/
│   ├── README.md        build, flash, usage, tuning
│   └── HomeAutomation/  Arduino sketch
└── test/                PC-side tests
```

## ⚠️ Safety
This project switches **230 V mains**. Test all logic at low voltage with dummy loads first.
All mains wiring must be done or checked by a qualified electrician, with a ~6 A fuse,
an earthed socket and a 6–8 mm barrier between mains and low voltage.

## 👤 Author
**Ponmudi M R**, ECE, Bannari Amman Institute of Technology · [GitHub](https://github.com/ponmudimr)
