# Phase 1 firmware

Arduino-ESP32 core 3.3.x, built-in `ESP_SR` library. No extra libraries needed.

## Board settings (Arduino IDE: Tools menu)
| Setting | Value |
|---|---|
| Board | ESP32S3 Dev Module |
| Flash Size | 16MB |
| Flash Mode | QIO 80MHz |
| PSRAM | **OPI PSRAM** |
| Partition Scheme | **ESP SR 16M (3MB APP/6MB SPIFFS/3.9MB MODEL)** |
| USB CDC On Boot | Enabled (serial over the USB port) |

The SR partition scheme also flashes `srmodels.bin` (wake word + command model).

## arduino-cli
```
FQBN="esp32:esp32:esp32s3:FlashSize=16M,FlashMode=qio,PSRAM=opi,PartitionScheme=esp_sr_16,CDCOnBoot=cdc"
arduino-cli compile --fqbn "$FQBN" firmware/HomeAutomation
arduino-cli upload  --fqbn "$FQBN" -p /dev/ttyACM0 firmware/HomeAutomation
arduino-cli monitor -p /dev/ttyACM0 -c baudrate=115200
```

## Host test (fan logic, no board needed)
```
g++ -std=c++17 -I firmware/HomeAutomation test/fan_logic_test.cpp -o fan_test && ./fan_test
```

## Using it
- Voice: say **"Hi ESP"** (LED blue), then a command, e.g. "turn on light one",
  "fan speed two", "fan full speed", "turn off everything". More commands work
  until a timeout (LED flashes yellow). Full list: `voice.cpp`.
- Buttons: fan short press cycles off > 1 > 2 > 3 > full > off, long press (1 s) = fan off.
  Light 1, light 2, socket buttons toggle.
- Serial: `f0`-`f4` fan level, `fan` cycle, `l1` `l2` `s` toggle, `off` all off, `st` status.
- LED: off idle, blue listening, green heard, yellow timeout, red = voice failed to start
  (buttons and serial still work).

## Things to tune on the bench
- `RELAY_ACTIVE_LOW` in `config.h` if your relay board turns on with HIGH.
- `PIN_STATUS_LED`: 48 (DevKitC-1 v1.0) or 38 (v1.1).
- `MIC_GAIN_SHIFT`: raise if voice is not heard from 2-3 m, lower if it false-triggers.
