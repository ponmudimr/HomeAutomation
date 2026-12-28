// Polled buttons with debounce. Fan: short press cycles speed, long press turns it off.
// Others toggle on press.
#include <Arduino.h>
#include "config.h"
#include "events.h"
#include "buttons.h"

struct Button {
  uint8_t pin;
  bool stable;        // debounced state, true = pressed
  bool raw;
  uint32_t changedAt;
  uint32_t pressedAt;
  bool longFired;
};

static Button buttons[] = {
  {PIN_BTN_FAN}, {PIN_BTN_LIGHT1}, {PIN_BTN_LIGHT2}, {PIN_BTN_SOCKET},
};
static const Load kToggleLoad[] = {LOAD_COUNT, LOAD_LIGHT1, LOAD_LIGHT2, LOAD_SOCKET};

static void onPress(int i) {
  if (i > 0) postEvent(EV_LOAD_TOGGLE, kToggleLoad[i], false, SRC_BUTTON);
}

static void onRelease(int i, uint32_t heldMs) {
  if (i == 0 && !buttons[0].longFired && heldMs < BTN_LONG_PRESS_MS)
    postEvent(EV_FAN_CYCLE, 0, false, SRC_BUTTON);
}

static void buttonTask(void *) {
  for (Button &b : buttons) pinMode(b.pin, INPUT_PULLUP);
  TickType_t last = xTaskGetTickCount();
  for (;;) {
    uint32_t now = millis();
    for (int i = 0; i < (int)(sizeof(buttons) / sizeof(buttons[0])); i++) {
      Button &b = buttons[i];
      bool raw = digitalRead(b.pin) == LOW;
      if (raw != b.raw) {
        b.raw = raw;
        b.changedAt = now;
      }
      if (raw != b.stable && now - b.changedAt >= BTN_DEBOUNCE_MS) {
        b.stable = raw;
        if (raw) {
          b.pressedAt = now;
          b.longFired = false;
          onPress(i);
        } else {
          onRelease(i, now - b.pressedAt);
        }
      }
      if (i == 0 && b.stable && !b.longFired && now - b.pressedAt >= BTN_LONG_PRESS_MS) {
        b.longFired = true;
        postEvent(EV_FAN_SET, 0, false, SRC_BUTTON);
      }
    }
    vTaskDelayUntil(&last, pdMS_TO_TICKS(BTN_POLL_MS));
  }
}

void buttonsStart() {
  xTaskCreatePinnedToCore(buttonTask, "buttons", 3072, nullptr, 4, nullptr, 1);
}
