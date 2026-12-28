#pragma once
#include <stdint.h>

enum LedState : uint8_t { LED_IDLE, LED_LISTENING, LED_HEARD, LED_TIMEOUT, LED_ERROR };

void statusLedInit();
void statusLedSet(LedState s);  // HEARD and TIMEOUT flash briefly, then fall back
void statusLedTick();           // call often from the controller task
