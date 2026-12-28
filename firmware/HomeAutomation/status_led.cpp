#include <Arduino.h>
#include "config.h"
#include "status_led.h"

static LedState base = LED_IDLE;   // what to show when no flash is running
static LedState shown = LED_ERROR; // force first write
static uint32_t flashUntil = 0;
static LedState flash = LED_IDLE;

static void show(LedState s) {
  if (s == shown) return;
  shown = s;
  const uint8_t b = STATUS_LED_BRIGHTNESS;
  switch (s) {
    case LED_IDLE: rgbLedWrite(PIN_STATUS_LED, 0, 0, 0); break;
    case LED_LISTENING: rgbLedWrite(PIN_STATUS_LED, 0, 0, b); break;
    case LED_HEARD: rgbLedWrite(PIN_STATUS_LED, 0, b, 0); break;
    case LED_TIMEOUT: rgbLedWrite(PIN_STATUS_LED, b / 2, b / 2, 0); break;
    case LED_ERROR: rgbLedWrite(PIN_STATUS_LED, b, 0, 0); break;
  }
}

void statusLedInit() {
  show(LED_IDLE);
}

void statusLedSet(LedState s) {
  if (base == LED_ERROR) return;  // error stays until reset
  if (s == LED_HEARD || s == LED_TIMEOUT) {
    flash = s;
    flashUntil = millis() + 300;
    if (s == LED_TIMEOUT) base = LED_IDLE;
  } else {
    base = s;
  }
  statusLedTick();
}

void statusLedTick() {
  show((int32_t)(flashUntil - millis()) > 0 && base != LED_ERROR ? flash : base);
}
