// Pure fan logic, no hardware. Also compiled by test/fan_logic_test.cpp on the PC.
#pragma once
#include <stdint.h>

enum : uint8_t { FAN_K1 = 1, FAN_K2 = 2, FAN_K3 = 4 };
constexpr uint8_t FAN_LEVEL_MAX = 4;  // 0 off, 1-3 capacitor speeds, 4 full (direct)

// Relay pattern for a fan level. Off: none. 1: 2.2 uF. 2: 3.3 uF. 3: both. 4: direct only.
inline uint8_t fanPattern(uint8_t level) {
  switch (level) {
    case 1: return FAN_K1;
    case 2: return FAN_K2;
    case 3: return FAN_K1 | FAN_K2;
    case 4: return FAN_K3;
    default: return 0;
  }
}

// Direct relay must never be on with a capacitor relay (it would short a charged capacitor).
inline bool fanPatternSafe(uint8_t mask) {
  return !((mask & FAN_K3) && (mask & (FAN_K1 | FAN_K2)));
}

// Fan button cycle: off -> 1 -> 2 -> 3 -> full -> off.
inline uint8_t fanNextLevel(uint8_t level) {
  return level >= FAN_LEVEL_MAX ? 0 : level + 1;
}
