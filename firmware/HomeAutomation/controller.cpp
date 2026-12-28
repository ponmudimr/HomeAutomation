// Owns all state. Handles events from buttons, voice and serial one at a time.
#include <Arduino.h>
#include <esp_task_wdt.h>
#include "config.h"
#include "events.h"
#include "fan_logic.h"
#include "relays.h"
#include "status_led.h"
#include "controller.h"

static QueueHandle_t queue;

static uint8_t fanLevel = 0;
static uint8_t lastFanLevel = FAN_DEFAULT_LEVEL;
static bool loadOn[LOAD_COUNT] = {};

static const char *kLoadNames[LOAD_COUNT] = {"light1", "light2", "socket"};
static const char *kSrcNames[] = {"button", "voice", "serial"};

bool postEvent(EventType type, uint8_t arg, bool on, EventSource src) {
  if (!queue) return false;
  Event e{type, arg, on, src};
  return xQueueSend(queue, &e, 0) == pdTRUE;
}

static void setFan(uint8_t level, EventSource src) {
  if (level > FAN_LEVEL_MAX || level == fanLevel) return;
  relaysSetFanPattern(0);  // all three off
  fanLevel = 0;
  if (level > 0) {
    esp_task_wdt_reset();
    vTaskDelay(pdMS_TO_TICKS(FAN_SWITCH_GAP_MS));
    if (relaysSetFanPattern(fanPattern(level))) fanLevel = level;
    lastFanLevel = fanLevel ? fanLevel : lastFanLevel;
  }
  Serial.printf("[ctl] fan %u (%s)\n", fanLevel, kSrcNames[src]);
}

static void setLoad(Load load, bool on, EventSource src) {
  if (load >= LOAD_COUNT) return;
  loadOn[load] = on;
  relaysSetLoad(load, on);
  Serial.printf("[ctl] %s %s (%s)\n", kLoadNames[load], on ? "on" : "off", kSrcNames[src]);
}

static void printStatus() {
  Serial.printf("[status] up %lus heap %u psram %u | fan %u | light1 %d light2 %d socket %d\n",
                (unsigned long)(millis() / 1000), (unsigned)ESP.getFreeHeap(), (unsigned)ESP.getFreePsram(),
                fanLevel, loadOn[LOAD_LIGHT1], loadOn[LOAD_LIGHT2], loadOn[LOAD_SOCKET]);
}

static void handle(const Event &e) {
  switch (e.type) {
    case EV_FAN_CYCLE: setFan(fanNextLevel(fanLevel), e.src); break;
    case EV_FAN_SET: setFan(e.arg, e.src); break;
    case EV_FAN_ON: setFan(lastFanLevel, e.src); break;
    case EV_LOAD_TOGGLE: if (e.arg < LOAD_COUNT) setLoad((Load)e.arg, !loadOn[e.arg], e.src); break;
    case EV_LOAD_SET: setLoad((Load)e.arg, e.on, e.src); break;
    case EV_ALL_OFF:
      relaysAllOff();
      fanLevel = 0;
      for (bool &l : loadOn) l = false;
      Serial.printf("[ctl] all off (%s)\n", kSrcNames[e.src]);
      break;
    case EV_STATUS: printStatus(); break;
    case EV_VOICE_LISTENING: statusLedSet(LED_LISTENING); break;
    case EV_VOICE_HEARD: statusLedSet(LED_HEARD); break;
    case EV_VOICE_TIMEOUT: statusLedSet(LED_TIMEOUT); break;
  }
}

static void controllerTask(void *) {
  esp_task_wdt_add(nullptr);
  uint32_t lastLog = millis();
  Event e;
  for (;;) {
    if (xQueueReceive(queue, &e, pdMS_TO_TICKS(50)) == pdTRUE) handle(e);
    statusLedTick();
    if (millis() - lastLog >= STATUS_LOG_PERIOD_MS) {
      lastLog = millis();
      printStatus();
    }
    esp_task_wdt_reset();
  }
}

void controllerCreateQueue() {
  if (!queue) queue = xQueueCreate(16, sizeof(Event));
}

void controllerStart(bool voiceOk) {
  controllerCreateQueue();
  if (!voiceOk) statusLedSet(LED_ERROR);
  xTaskCreatePinnedToCore(controllerTask, "controller", 4096, nullptr, 3, nullptr, 1);
}
