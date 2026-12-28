// All pins, levels and timings in one place. Matches the pin map in CLAUDE.md.
#pragma once
#include <stdint.h>

// ---- Relays (8-channel opto board, active-low) ----
#define RELAY_ACTIVE_LOW 1  // set to 0 if your board turns on with HIGH

#define PIN_FAN_K1     4   // 2.2 uF capacitor
#define PIN_FAN_K2     5   // 3.3 uF capacitor
#define PIN_FAN_K3     6   // direct (full speed)
#define PIN_LIGHT1     7
#define PIN_LIGHT2     15
#define PIN_SOCKET     9
#define PIN_LED_STRIP  16  // phase 2; held off in phase 1

// ---- Buttons (to GND, INPUT_PULLUP) ----
#define PIN_BTN_FAN    8
#define PIN_BTN_LIGHT1 17
#define PIN_BTN_LIGHT2 18
#define PIN_BTN_SOCKET 13

// ---- Mic INMP441 (I2S, L/R to GND = left slot) ----
#define PIN_MIC_SCK 40
#define PIN_MIC_WS  41
#define PIN_MIC_SD  42
#define MIC_SAMPLE_RATE 16000  // ESP-SR needs 16 kHz, 16-bit
// INMP441 gives 24-bit samples in 32-bit slots. We keep (32 - 16 - MIC_GAIN_SHIFT)
// high bits: 0 = plain 32->16, each step doubles the level. Tune in M4.
#define MIC_GAIN_SHIFT 3

// ---- Status LED (onboard RGB: GPIO 48 on DevKitC-1 v1.0, 38 on v1.1) ----
#define PIN_STATUS_LED 48
#define STATUS_LED_BRIGHTNESS 20  // 0-255, the onboard LED is very bright

// ---- Timings ----
#define FAN_SWITCH_GAP_MS   200   // all fan relays off -> wait -> new speed
#define BTN_POLL_MS         5
#define BTN_DEBOUNCE_MS     30
#define BTN_LONG_PRESS_MS   1000
#define FAN_DEFAULT_LEVEL   2     // used by "turn on fan" before any speed was chosen
#define STATUS_LOG_PERIOD_MS 60000  // uptime/heap log for the soak test
