# Kód stílus (Arduino / ESP32-C3)

Minden .ino fájl így nézzen ki. A minta: `~/Desktop/arduino-programs/helo/helo.ino` és `first_sketch.ino`.

## Nyelv
- A kommentek **magyarul** vannak, röviden, lazán (pl. `//ido reset & kövi lámpa`).
- Ékezet nem kötelező, lehet vegyesen is.
- A változónevek maradhatnak angolul, de egy-egy magyar (pl. `ido`, `zold_ido`) is belefér.
- A Serial üzenetek is magyarul.

## Elnevezés
- `snake_case` minden: `led_pin`, `button_state`, `last_button_state`.
- Pinek és fix értékek: `const int` a fájl tetején.
- Rövidítés belefér (`rlp`, `eido`), de legyen mellette komment ha nem egyértelmű.

## Formázás
- `if (feltetel){` – nincs szóköz a `)` és `{` között.
- `} else {` egy sorban, de `else if` lehet új sorban egy üres sor után.
- 2 szóköz behúzás.
- Komment: `//komment` szóköz nélkül, vagy a sor végén.
- Üres sorok szabadon, a `setup()` / `loop()` elején is lehet.
- Kikommentelt debug sorok (`//Serial.println(...)`) maradhatnak.
- Rövid `if` mehet egy sorba: `if (pot < pot_kuszob){ pot_ertek[i] = 0; }`.
- A nagy programrészek fölé látványos fejléc: `//==================== GOMBOK, LEDEK, MIDI (20ms) ====================`.
- Kommentből annyi, hogy látszódjon mi mit csinál és miért, nem kell túlmagyarázni.

## Amit NEM használunk (csak alap dolgok!)
- Nincs `class`, `struct`, `enum`, `typedef`, `namespace`.
- Nincs template, pointer trükk, referencia (`&`), lambda, `auto`.
- Nincs bitmaszk varázslás (`~`, `^`, `&=`, `<<`) – helyette `bitRead()` / `bitWrite()` vagy sima `if`.
- Nincs ternáris operátor (`a ? b : c`) – helyette `if / else`.
- Nincs `uint8_t`, `unsigned long` csak a `millis()` időkhöz – egyébként `int`.
- Nincs `printf`, csak `Serial.print()` / `Serial.println()`.
- **Nincs `delay()`!** (a tanár szerint tilos) – helyette `millis()`.

## Amit lehet
- Saját függvény (funkció), ha valami többször ismétlődik (pl. `i2c_ir()`, `cc_kuld()`, `pacman()`). Csak sima `int` / `void`, `int` paraméterekkel, a `setup()` elé egy `FUNKCIOK` fejléc alá.
- `int` tömbök (`int led_state[8]`), `for` ciklus, `if / else if` láncok.
- Állapotgép sima `int state` változóval (mint a `helo.ino`-ban).
- Időzítés csak `millis()`-szel (`ido - eido >= ...` mint a `helo.ino`-ban).
- Arduino alap függvények: `pinMode`, `digitalRead/Write`, `analogRead`, `bitRead`, `bitWrite`, `map`, `constrain`, `Wire`.
- Kész library használható (pl. `Adafruit_SSD1306` az oledhez), a példányt úgy kell létrehozni ahogy a library kéri (pl. `&Wire`) – ez kivétel.
- Szenzor regisztereket sima `Wire`-rel olvasunk, két byte-ot így rakunk össze: `felso * 256 + also`, és ha `> 32767` akkor `- 65536`.

## ESP32-C3 Super Mini megjegyzések
- I2C most: SDA = GPIO5, SCL = GPIO6 (`Wire.begin(5, 6)`).
- GPIO8 (beépített led) és GPIO9 (BOOT gomb) ne legyen bekötve semmire, különben nem megy a feltöltés.
- Táp: csak az USB-C kábelről. A breadboard 3.3V sínjét az ESP 3V3 lába táplálja.
- MIDI: nincs bluetooth. A CC üzenetek 3 byte-ként mennek `Serial.write`-tal (176 + csatorna - 1, CC szám, érték), a gépen a `serial_midi_bridge.py` csinál belőle MIDI portot.
- I2C eszközök: 0x20 gombos PCF8574, 0x21 ledes PCF8574, 0x3C SSD1306 oled (128x64), 0x69 BMI160 gyro.
- Potméterek: GPIO 0, 1, 3, 4 (`analogRead`, 0 - 4095).
- `Serial.setTxTimeoutMs(0);` maradjon bent, különben lelassul ha nincs nyitva a serial monitor.
