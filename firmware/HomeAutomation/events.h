// Events posted by buttons, voice and serial. Only the controller acts on them.
#pragma once
#include <stdint.h>

enum EventType : uint8_t {
  EV_FAN_CYCLE,    // fan button short press
  EV_FAN_SET,      // arg = level 0..4
  EV_FAN_ON,       // last used speed
  EV_LOAD_TOGGLE,  // arg = Load
  EV_LOAD_SET,     // arg = Load, on = true/false
  EV_ALL_OFF,
  EV_STATUS,       // print state
  EV_VOICE_LISTENING,
  EV_VOICE_HEARD,
  EV_VOICE_TIMEOUT,
};

enum Load : uint8_t { LOAD_LIGHT1, LOAD_LIGHT2, LOAD_SOCKET, LOAD_COUNT };

enum EventSource : uint8_t { SRC_BUTTON, SRC_VOICE, SRC_SERIAL };

struct Event {
  EventType type;
  uint8_t arg;
  bool on;
  EventSource src;
};

// Thread-safe, never blocks. Returns false if the queue is full.
bool postEvent(EventType type, uint8_t arg = 0, bool on = false, EventSource src = SRC_SERIAL);
