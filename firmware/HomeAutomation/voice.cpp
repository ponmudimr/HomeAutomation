// Offline voice: wake word "Hi ESP", then English commands (MultiNet).
// The ESP-SR callback only posts events; it never touches relays.
#include <Arduino.h>
#include "ESP_I2S.h"
#include "ESP_SR.h"
#include "config.h"
#include "events.h"
#include "voice.h"

enum {
  CMD_LIGHT1_ON, CMD_LIGHT1_OFF,
  CMD_LIGHT2_ON, CMD_LIGHT2_OFF,
  CMD_SOCKET_ON, CMD_SOCKET_OFF,
  CMD_FAN_ON, CMD_FAN_OFF,
  CMD_FAN_1, CMD_FAN_2, CMD_FAN_3, CMD_FAN_FULL,
  CMD_ALL_OFF,
};

// Several phrases may map to one command. Keep phrases short and distinct.
static const sr_cmd_t kCommands[] = {
  {CMD_LIGHT1_ON, "turn on light one"},   {CMD_LIGHT1_ON, "light one on"},
  {CMD_LIGHT1_OFF, "turn off light one"}, {CMD_LIGHT1_OFF, "light one off"},
  {CMD_LIGHT2_ON, "turn on light two"},   {CMD_LIGHT2_ON, "light two on"},
  {CMD_LIGHT2_OFF, "turn off light two"}, {CMD_LIGHT2_OFF, "light two off"},
  {CMD_SOCKET_ON, "turn on socket"},      {CMD_SOCKET_ON, "turn on the plug"},
  {CMD_SOCKET_OFF, "turn off socket"},    {CMD_SOCKET_OFF, "turn off the plug"},
  {CMD_FAN_ON, "turn on fan"},            {CMD_FAN_ON, "turn on the fan"},
  {CMD_FAN_OFF, "turn off fan"},          {CMD_FAN_OFF, "turn off the fan"},
  {CMD_FAN_1, "fan speed one"},
  {CMD_FAN_2, "fan speed two"},
  {CMD_FAN_3, "fan speed three"},
  {CMD_FAN_FULL, "fan full speed"},       {CMD_FAN_FULL, "fan speed four"},
  {CMD_ALL_OFF, "turn off everything"},   {CMD_ALL_OFF, "all off"},
};

// I2S reader that converts the INMP441's 32-bit samples to 16-bit with gain.
// ESP-SR reads through I2SClass::readBytes (virtual via Stream), so overriding it works.
class MicI2S : public I2SClass {
public:
  size_t readBytes(char *buffer, size_t size) override {
    int16_t *out = (int16_t *)buffer;
    size_t samples = size / sizeof(int16_t);
    size_t done = 0;
    while (done < samples) {
      size_t n = min(samples - done, kChunk);
      size_t got = I2SClass::readBytes((char *)raw, n * sizeof(int32_t)) / sizeof(int32_t);
      if (got == 0) break;  // mic missing or timeout
      for (size_t i = 0; i < got; i++) {
        int32_t v = raw[i] >> (16 - MIC_GAIN_SHIFT);
        out[done + i] = (int16_t)constrain(v, -32768, 32767);
      }
      done += got;
    }
    return done * sizeof(int16_t);
  }

private:
  static constexpr size_t kChunk = 256;
  int32_t raw[kChunk];
};

static MicI2S mic;

static void onSrEvent(sr_event_t event, int command_id, int phrase_id) {
  switch (event) {
    case SR_EVENT_WAKEWORD:
      // Mono input gets no WAKEWORD_CHANNEL event, so switch to commands here.
      ESP_SR.setMode(SR_MODE_COMMAND);
      postEvent(EV_VOICE_LISTENING, 0, false, SRC_VOICE);
      break;
    case SR_EVENT_TIMEOUT:
      ESP_SR.setMode(SR_MODE_WAKEWORD);
      postEvent(EV_VOICE_TIMEOUT, 0, false, SRC_VOICE);
      break;
    case SR_EVENT_COMMAND:
      Serial.printf("[voice] heard \"%s\"\n",
                    (phrase_id >= 0 && phrase_id < (int)(sizeof(kCommands) / sizeof(kCommands[0])))
                      ? kCommands[phrase_id].str : "?");
      postEvent(EV_VOICE_HEARD, 0, false, SRC_VOICE);
      switch (command_id) {
        case CMD_LIGHT1_ON:  postEvent(EV_LOAD_SET, LOAD_LIGHT1, true, SRC_VOICE); break;
        case CMD_LIGHT1_OFF: postEvent(EV_LOAD_SET, LOAD_LIGHT1, false, SRC_VOICE); break;
        case CMD_LIGHT2_ON:  postEvent(EV_LOAD_SET, LOAD_LIGHT2, true, SRC_VOICE); break;
        case CMD_LIGHT2_OFF: postEvent(EV_LOAD_SET, LOAD_LIGHT2, false, SRC_VOICE); break;
        case CMD_SOCKET_ON:  postEvent(EV_LOAD_SET, LOAD_SOCKET, true, SRC_VOICE); break;
        case CMD_SOCKET_OFF: postEvent(EV_LOAD_SET, LOAD_SOCKET, false, SRC_VOICE); break;
        case CMD_FAN_ON:     postEvent(EV_FAN_ON, 0, false, SRC_VOICE); break;
        case CMD_FAN_OFF:    postEvent(EV_FAN_SET, 0, false, SRC_VOICE); break;
        case CMD_FAN_1:      postEvent(EV_FAN_SET, 1, false, SRC_VOICE); break;
        case CMD_FAN_2:      postEvent(EV_FAN_SET, 2, false, SRC_VOICE); break;
        case CMD_FAN_3:      postEvent(EV_FAN_SET, 3, false, SRC_VOICE); break;
        case CMD_FAN_FULL:   postEvent(EV_FAN_SET, 4, false, SRC_VOICE); break;
        case CMD_ALL_OFF:    postEvent(EV_ALL_OFF, 0, false, SRC_VOICE); break;
      }
      ESP_SR.setMode(SR_MODE_COMMAND);  // allow more commands until timeout
      break;
    default:
      break;
  }
}

bool voiceStart() {
  mic.setPins(PIN_MIC_SCK, PIN_MIC_WS, -1, PIN_MIC_SD);
  mic.setTimeout(1000);
  if (!mic.begin(I2S_MODE_STD, MIC_SAMPLE_RATE, I2S_DATA_BIT_WIDTH_32BIT, I2S_SLOT_MODE_MONO, I2S_STD_SLOT_LEFT)) {
    Serial.println("[voice] I2S start failed");
    return false;
  }
  ESP_SR.onEvent(onSrEvent);
  if (!ESP_SR.begin(mic, kCommands, sizeof(kCommands) / sizeof(kCommands[0]), SR_CHANNELS_MONO, SR_MODE_WAKEWORD, "M")) {
    Serial.println("[voice] ESP-SR start failed (check partition scheme 'ESP SR 16M' and OPI PSRAM)");
    return false;
  }
  Serial.println("[voice] ready, say \"Hi ESP\"");
  return true;
}
