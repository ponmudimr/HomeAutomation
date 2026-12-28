# Phase 1 plan: fan, 2 lights, socket, voice and buttons

Goal: a box that controls the fan (4 speeds), light 1, light 2 and the socket,
by offline voice and by manual buttons, with no Wi-Fi and no server.

## Done means
- Every load works from its button and from voice.
- From the end of a voice command to the relay click takes under 1 s.
- Buttons still work if voice is stuck or the mic is unplugged.
- After power loss or reset, everything comes back off.
- The direct fan relay is never on at the same time as a capacitor relay, in any code path.
- A 48 h soak test with dummy loads shows no lockups, resets or stray relay clicks.

## 1. Decisions to make first
| Item | Proposal | How to check |
|---|---|---|
| Toolchain | Arduino-ESP32 core 3.x (Arduino IDE 2), using the built-in `ESP_SR` library | M0: the example builds and hears "Hi ESP" |
| Board settings | Flash 16 MB QIO, PSRAM **OPI**, partition "ESP SR 16M" (holds the model files) | Boot log shows PSRAM 8 MB |
| Wake word | "Hi ESP" (ships with the library). Look at other WakeNet models later | M4 |
| Command model | MultiNet English (mn5q8_en / mn6_en / mn7_en, whichever the core ships) | M4 |
| Status LED | Onboard RGB LED on GPIO 48 (v1.0 board) or 38 (v1.1). Check the silkscreen | M0 |
| Fan type | Ordinary capacitor-run ceiling fan (confirm with an electrician) | Before M6 |

Note for Phase 1.2: plain ESP-IDF stays a fallback if the Arduino `ESP_SR` wrapper limits
custom commands or AFE settings. Keep the code modular so the control logic can move over.

## 2. Parts for the bench
- ESP32-S3 DevKitC N16R8 and a USB-C data cable
- 8-channel 5 V opto relay board (JD-VCC type)
- INMP441 mic, short wires (under 15 cm)
- 4 push buttons, breadboard, jumper wires
- 5 V 2 A adapter, 470 µF 10 V+ capacitor on the 5 V rail
- Dummy loads for testing: 12 V bulbs or LEDs switched through the relay contacts. **No mains in M0–M5.**
- Multimeter

## 3. Bench wiring
Relay board, wired to work from 3.3 V logic:
- Remove the JD-VCC jumper.
- JD-VCC and the coil GND go to the **5 V adapter**.
- VCC (the input/opto side) goes to the ESP32's **3.3 V**.
- IN pins go to the GPIOs. Each relay turns on when its pin is driven LOW (active-low).
- This keeps the opto truly isolated and lets 3.3 V drive it fully.

Relays and buttons (from CLAUDE.md):
| Load | GPIO | Button GPIO |
|---|---|---|
| Fan cap 2.2 µF (K1) | 4 | fan button 8 |
| Fan cap 3.3 µF (K2) | 5 | |
| Fan direct (K3) | 6 | |
| Light 1 | 7 | 17 |
| Light 2 | 15 | 18 |
| Socket | 9 | 13 |

Buttons connect between the GPIO and GND, using INPUT_PULLUP.
Mic INMP441: SCK 40, WS 41, SD 42, VDD 3.3 V, L/R to GND (left channel).
Common GND between the ESP32 and the relay board's input side.

Power budget: about 5 coils on at once × ~75 mA ≈ 0.4 A, plus the ESP32-S3 at ~0.3 A peak (more with Wi-Fi in Phase 1.2). A 2 A adapter is fine.

## 4. Firmware structure
```
src/
  config.h      pins, active level, timings, in one place
  relays.*      the only code that touches relay pins; fan interlock lives here
  buttons.*     debounce, short and long press -> events
  voice.*       ESP_SR setup, command IDs -> events
  controller.*  owns all state, handles events, calls relays
  status_led.*  idle / listening / heard / error colours
  main.ino      setup: relays safe-off first, then start tasks
```

Rules:
- **A single owner.** Buttons and voice only post events (`FAN_CYCLE`, `FAN_SET(n)`, `LIGHT1_TOGGLE`, `ALL_OFF`, …) to a FreeRTOS queue. Only the controller task changes state and calls `relays`.
- **Safe boot.** In `setup()`, first write HIGH (off) to every relay pin, *then* call `pinMode(OUTPUT)`, so nothing clicks at boot. Do this before starting voice.
- **Fan interlock.** All fan changes go through `fan_set(level)`:
  1. Turn K1, K2 and K3 off.
  2. If the level is 0, stop here.
  3. Wait 200 ms (non-blocking, or a short delay inside the controller task only).
  4. Switch on per the table: level 1 = K1, level 2 = K2, level 3 = K1+K2, level 4 (full) = K3 only.
  5. Add an assert: K3 is never on together with K1 or K2.
- **Cores.** ESP_SR (AFE and detection) runs on core 0. Controller and buttons run on core 1, so a busy voice pipeline can't block the buttons.
- **Watchdog.** Enable the task watchdog on the controller task. If voice init fails, log it, show the error LED and keep running with buttons only.
- **No saved state in Phase 1.** Everything starts off after a power cut, which also meets the socket requirement.
- **Serial debug commands** (`f2`, `l1`, `s`, `off`, `st` for status) for testing without voice.

Button behaviour:
| Button | Short press | Long press (>1 s) |
|---|---|---|
| Fan | Cycle off → 1 → 2 → 3 → full → off | Fan off |
| Light 1 / Light 2 / Socket | Toggle | (none) |

Debounce: 30 ms, polled every 5–10 ms in the button task (simpler and more robust than interrupts here).

## 5. Voice commands
Say the wake word, then a command within about 6 s. Phrases are kept short and distinct from each other.
| Command | Event |
|---|---|
| turn on light one / turn off light one | LIGHT1_ON / OFF |
| turn on light two / turn off light two | LIGHT2_ON / OFF |
| turn on socket / turn off socket | SOCKET_ON / OFF |
| turn on fan | FAN_SET(last speed, default 2) |
| turn off fan | FAN_SET(0) |
| fan speed one / two / three | FAN_SET(1/2/3) |
| fan full speed | FAN_SET(4) |
| turn off everything | ALL_OFF |

Feedback (there's no speaker until Phase 1.2): the LED turns blue while listening, flashes green when a command is understood and red on timeout. The relay click confirms the action.

## 6. Milestones
Each milestone ends with its pass check. Don't start the next one until it passes.

**M0: Toolchain and board**
- Install Arduino IDE 2 and ESP32 core 3.x, and select the board settings from §1.
- Flash blink on the status LED, then the `ESP_SR` example sketch.
- Pass: the boot log shows 16 MB flash and 8 MB PSRAM, and the example builds and flashes.

**M1: Relays**
- Write `config.h` and `relays.*`, with the safe-boot order.
- A test sketch steps through each relay once a second.
- Pass: no click at power-up or reset, each channel's LED and contacts switch, and a multimeter shows contact continuity.

**M2: Fan logic**
- Write `fan_set()` with the interlock.
- Test every transition (0→4, 4→1, 3→4, rapid presses) and log relay states over serial.
- Pass: K3 is never on together with K1 or K2, every change has the 200 ms gap, and rapid input never leaves a wrong state.

**M3: Buttons and controller**
- Write `buttons.*`, the event queue, the controller and the serial commands.
- Pass: all four buttons behave per the table, 50 fast presses cause no double toggles, and serial commands work.

**M4: Mic and voice**
- Read raw I2S from the INMP441 and print the peak level, checking it's quiet in silence and clear when you talk.
- Turn on the wake word, then add the command list from §5.
- Measure the time from the end of a command to the event in the log.
- Pass: the wake word works at 2–3 m in a quiet room on 9 of 10 tries, the commands work, latency is under 1 s, and an hour with the TV or talking gives at most 1 false wake.

**M5: Integration and soak**
- Run voice and buttons together. Unplug the mic while running and check the buttons still work.
- Soak for 48 h with dummy loads and a periodic serial status log (uptime, free heap).
- Pass: no resets, free heap is stable, no stray clicks.

**M6: Real mounting spot test, still low voltage**
- Put the bench setup where the box will go and repeat the M4 voice tests at real distances, with the fan running.
- Pass: the same recognition rates as M4, or decide where to move the mic now.

**M7: Mains (done by the electrician)**
- Fan capacitors (440 V AC, each with a 220 k bleed resistor and 2.2 Ω in series), the 6 A fuse, the earthed socket and the barrier between mains and low voltage (6–8 mm).
- First test with mains disconnected (continuity and relay switching), then power up under supervision.
- Pass: the electrician signs off and every load works from both voice and buttons.

## 7. Risks and what to do about them
| Risk | Mitigation |
|---|---|
| Relay board won't trigger from 3.3 V | The JD-VCC wiring in §3 fixes this. If not, add an NPN or ULN2803 driver |
| Fan hums or speeds are wrong | Check the capacitor values against the fan's original regulator |
| Poor voice pickup with the fan on | Mic away from the fan airflow, a foam cover, test in M6 |
| ESP_SR wrapper too limited | Move the voice module to ESP-IDF, keeping the controller code |
| Relay contacts weld when switching the fan | The interlock and the 200 ms gap, with the 2.2 Ω series resistors limiting current |
| Mic picks up relay noise | Short I2S wires, separate GND return for the coil supply (JD-VCC) |

## 8. Before starting
- Run `git init` and add a `.gitignore` for build output.
- Get the parts in §2.
- Check the board version (status LED pin) and record it in CLAUDE.md.
