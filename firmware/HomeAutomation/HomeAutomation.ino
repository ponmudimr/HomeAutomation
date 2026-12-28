// HomeAutomation phase 1: fan (4 speeds), 2 lights, socket. Voice (offline) + buttons.
// Board: ESP32-S3 DevKitC N16R8. Settings: see firmware/README.md.
#include "config.h"
#include "events.h"
#include "relays.h"
#include "buttons.h"
#include "status_led.h"
#include "voice.h"
#include "controller.h"

void setup() {
  relaysInit();  // first: everything off, before anything else can run
  Serial.begin(115200);
  delay(300);
  Serial.println("\n[boot] HomeAutomation phase 1");

  statusLedInit();
  controllerCreateQueue();
  buttonsStart();              // buttons work even if voice fails
  bool voiceOk = voiceStart();
  controllerStart(voiceOk);
  Serial.println("[boot] serial: f0-f4 fan, fan, l1, l2, s, off, st, help");
}

// Serial test commands (no voice needed).
void loop() {
  static String line;
  while (Serial.available()) {
    char c = Serial.read();
    if (c != '\n' && c != '\r') {
      if (line.length() < 16) line += c;
      continue;
    }
    line.trim();
    if (line.length() == 2 && line[0] == 'f' && line[1] >= '0' && line[1] <= '4') postEvent(EV_FAN_SET, line[1] - '0');
    else if (line == "fan") postEvent(EV_FAN_CYCLE);
    else if (line == "l1") postEvent(EV_LOAD_TOGGLE, LOAD_LIGHT1);
    else if (line == "l2") postEvent(EV_LOAD_TOGGLE, LOAD_LIGHT2);
    else if (line == "s") postEvent(EV_LOAD_TOGGLE, LOAD_SOCKET);
    else if (line == "off") postEvent(EV_ALL_OFF);
    else if (line == "st") postEvent(EV_STATUS);
    else if (line.length()) Serial.println("commands: f0-f4, fan, l1, l2, s, off, st");
    line = "";
  }
  delay(20);
}
