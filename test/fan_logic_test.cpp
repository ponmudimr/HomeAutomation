// Host test for the fan logic: g++ -std=c++17 -I firmware/HomeAutomation test/fan_logic_test.cpp -o /tmp/t && /tmp/t
#include <cassert>
#include <cstdio>
#include "fan_logic.h"

int main() {
  assert(fanPattern(0) == 0);
  assert(fanPattern(1) == FAN_K1);
  assert(fanPattern(2) == FAN_K2);
  assert(fanPattern(3) == (FAN_K1 | FAN_K2));
  assert(fanPattern(4) == FAN_K3);
  assert(fanPattern(5) == 0);  // out of range -> off
  for (int lvl = 0; lvl <= 255; lvl++) assert(fanPatternSafe(fanPattern(lvl)));
  for (int m = 0; m < 8; m++) assert(fanPatternSafe(m) == !((m & FAN_K3) && (m & 3)));
  uint8_t lvl = 0;
  const uint8_t cycle[] = {1, 2, 3, 4, 0, 1};
  for (uint8_t want : cycle) assert((lvl = fanNextLevel(lvl)) == want);
  std::puts("fan_logic: all tests passed");
}
