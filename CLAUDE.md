# ESP32 MIDI kontroller

Minden Arduino kódnál kövesd a `STYLE.md` szabályait: magyar kommentek, snake_case, csak alap C (nincs class/struct, ternáris operátor, bitmaszk; saját függvény csak ismétlődő részekre), és **nincs `delay()`**, csak `millis()` időzítés.

## A projekt röviden

ESP32-C3 Super Mini alapú MIDI kontroller VCV Rack-hez (Arduino IDE, esp32 core 3.x).

- I2C: SDA = GPIO5, SCL = GPIO6
  - 0x20: PCF8574T, 8 gomb (a GND-re húzza, megnyomva 0)
  - 0x21: PCF8574T, 8 led (330 ohm a 3.3V-ra, a PCF 0-ra húzza → ég)
  - 0x3C: SSD1306 OLED 128x64
  - 0x69: BMI160 gyro (a gyorsulásmérőből jön a dőlés)
- 4 potméter: GPIO 0, 1, 3, 4
- Gombok: az 1. gomb csak addig világít amíg nyomod, a 2-8. kapcsoló.
- OLED: felső sor a potméterek pacman stílusban (lentről, az óra járásával töltődik), alsó sor az előre / hátra / jobbra / balra dőlés.
- MIDI az USB-n, `Serial.write`-tal, 1-es csatorna: CC 1-4 potméterek, CC 5-8 dőlés, CC 20-27 ledek (0 / 127).
- A gépen (Fedora) a `pc/serial_midi_bridge.py` csinál belőle "ESP32 Kontroller" nevű ALSA MIDI portot, a `pc/esp32-midi-bridge.service` indítja bejelentkezéskor.

## Fontos

- GPIO8 (beépített led) és GPIO9 (BOOT) lábra nem szabad semmit kötni: ha a GPIO9 bootoláskor LOW, a board letöltő módban marad és nem indul el a program.
- Feltöltés előtt állítsd le a hidat (`systemctl --user stop esp32-midi-bridge`), és a Serial Monitor legyen bezárva.
- Feltöltés: `esp32:esp32:esp32c3:CDCOnBoot=cdc`, port `/dev/ttyACM0` (a `/dev/ttyUSB*` a laptop LTE modemje).
- Bluetooth MIDI-t kipróbáltuk és elvetettük (a Fedora bluez-ben nincs BLE MIDI, és a NimBLE 1.4 nem megy az esp32 core 3.x-szel).
