// The only code that touches relay pins.
#include <Arduino.h>
#include <driver/gpio.h>
#include "config.h"
#include "fan_logic.h"
#include "relays.h"

static const uint8_t kOn = RELAY_ACTIVE_LOW ? LOW : HIGH;
static const uint8_t kOff = RELAY_ACTIVE_LOW ? HIGH : LOW;

static const uint8_t kFanPins[] = {PIN_FAN_K1, PIN_FAN_K2, PIN_FAN_K3};
static const uint8_t kLoadPins[LOAD_COUNT] = {PIN_LIGHT1, PIN_LIGHT2, PIN_SOCKET};
static const uint8_t kAllPins[] = {PIN_FAN_K1, PIN_FAN_K2, PIN_FAN_K3, PIN_LIGHT1, PIN_LIGHT2, PIN_SOCKET, PIN_LED_STRIP};

static void writeRelay(uint8_t pin, bool on) {
  digitalWrite(pin, on ? kOn : kOff);
}

void relaysInit() {
  for (uint8_t pin : kAllPins) {
    // Latch the OFF level in the output register before the pin becomes an output,
    // so an active-low relay never sees LOW at boot. (Arduino digitalWrite ignores
    // pins that are not yet set up, so use the IDF call here.)
    gpio_set_level((gpio_num_t)pin, kOff);
    pinMode(pin, OUTPUT);
    digitalWrite(pin, kOff);
  }
}

bool relaysSetFanPattern(uint8_t mask) {
  if (!fanPatternSafe(mask)) {
    for (uint8_t pin : kFanPins) writeRelay(pin, false);
    Serial.printf("[relays] REFUSED unsafe fan pattern 0x%02x, fan off\n", mask);
    return false;
  }
  // Turn off first, then on, so K3 and K1/K2 never overlap even for a moment.
  for (int i = 0; i < 3; i++)
    if (!(mask & (1 << i))) writeRelay(kFanPins[i], false);
  for (int i = 0; i < 3; i++)
    if (mask & (1 << i)) writeRelay(kFanPins[i], true);
  return true;
}

void relaysSetLoad(Load load, bool on) {
  if (load < LOAD_COUNT) writeRelay(kLoadPins[load], on);
}

void relaysAllOff() {
  for (uint8_t pin : kAllPins) writeRelay(pin, false);
}
