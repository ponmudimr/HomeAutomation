# HomeAutomation: voice-controlled room controller

## Status and how to work
- Planning stage. Do not write code until asked.
- Small room. Everything goes in one box. Voice commands must respond fast.
- Board: ESP32-S3 DevKitC N16R8. Voice: ESP-SR, offline, English commands.

## Phases
1. Fan (speed steps), 2 lights, 1 power socket, voice and manual buttons. Must work fully on its own.
1.2. AI voice assistant with wired speaker.
2. IR: AC, TV, colour-changing LED strip, with a learning mode (press remote, store code in flash).
Final: PCB, enclosure, mains wiring.

## Pin map
| Function | GPIO |
|---|---|
| Fan relays: 2.2 uF, 3.3 uF, direct | 4, 5, 6 |
| Light 1, Light 2, Socket relays | 7, 15, 9 |
| LED strip relay (phase 2) | 16 |
| Buttons: fan, light 1, light 2, socket (to GND, INPUT_PULLUP) | 8, 17, 18, 13 |
| Mic INMP441: SCK, WS, SD (3.3 V, L/R to GND) | 40, 41, 42 |
| Amp MAX98357A: BCLK, LRC, DIN (VIN 5 V) | 14, 21, 47 |
| IR transmitter, IR receiver, Learn button | 10, 11, 12 |
| Keep free for UART | 1, 2 |

GPIO 35-37 are used by memory on N16R8.
Relay board: 8-channel 5 V opto-isolated, often active-low.

## Fan (ordinary fan only, not BLDC)
Off: none. Speed 1: 2.2 uF. Speed 2: 3.3 uF. Speed 3: both. Full: direct only.
On each change turn all three off, wait 200 ms, then switch on.
Capacitors 440 V AC, each with 220 k bleed across and 2.2 ohm in series (mains rated).

## IR (phase 2)
2x TSAL6200, 47 ohm each from 5 V, 2N2222, 330 ohm base, 10 k base to GND. TSOP38238 on 3.3 V.
Libraries to try: IRremoteESP8266.

## AI assistant (phase 1.2)
Wake word on the board; speech to text, AI and text to speech over Wi-Fi.
Free setup preferred: Whisper on Groq, Gemini API free tier, Edge TTS (Piper fallback), small server on a ThinkCentre. Check free limits.

## Power and safety
- 5 V 2 A adapter, 470 uF on the 5 V rail.
- Socket: 6 A, earthed, light loads only, off after power cut.
- Fuse about 6 A. Insulating barrier between mains and low voltage, 6-8 mm clearance.
- An electrician wires or checks all 230 V work. Test with mains disconnected first.

## Later
A normal ESP32 may be added over ESP-NOW.

## Open points
- Confirm fan type and that relays trigger from 3.3 V.
- Choose Arduino IDE or ESP-IDF; check voice and IR libraries work together.
- AC and TV brand and model.
- Status LED pin.
- Test voice pickup at the mounting spot.
