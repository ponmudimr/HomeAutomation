#pragma once
#include <stdint.h>
#include "events.h"

void relaysInit();                       // call first in setup(): everything off, no boot click
bool relaysSetFanPattern(uint8_t mask);  // refuses unsafe patterns (all fan relays off instead)
void relaysSetLoad(Load load, bool on);
void relaysAllOff();
