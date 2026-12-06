# ESP32 MIDI kontroller – projekt dokumentáció

> Vázlat: a `<...>` részeket kell kitölteni, a dőlt betűs megjegyzések segítségnek vannak, a végén törölhetők.

**Készítette:** <név>
**Osztály / tantárgy:** <...>
**Dátum:** <...>
**Verzió:** v1.0
**Repó:** https://github.com/zazalan42/esp32_midikontroller

---

## Tartalomjegyzék

1. Bevezetés
2. Követelmények
3. Hardver
4. Szoftver
5. Kapcsolat a géppel (VCV Rack)
6. A fejlesztés menete
7. Tesztelés
8. Használati útmutató
9. Továbbfejlesztési lehetőségek
10. Összefoglalás
11. Források
12. Mellékletek

---

## 1. Bevezetés

### 1.1 A projekt célja
*Mit csinál a kontroller, miért készült, mire jó (VCV Rack paraméterek vezérlése).*

<...>

### 1.2 Rövid áttekintés
*Egy-két mondat a főbb részekről: potméterek, gombok, ledek, gyro, OLED, MIDI az USB-n.*

<...>

---

## 2. Követelmények

### 2.1 Funkcionális követelmények
*Mit kell tudnia.*

- [ ] 4 potméter értékének küldése MIDI CC-ként
- [ ] dőlés (előre, hátra, jobbra, balra) küldése MIDI CC-ként
- [ ] 8 gomb + 8 led (1. gomb nyomógomb, 2-8. kapcsoló)
- [ ] értékek kijelzése az OLED-en
- [ ] <...>

### 2.2 Megkötések
- csak alap programozási eszközök (nincs class, struct, stb.)
- nincs `delay()`, csak `millis()` időzítés
- magyar kommentek
- <...>

---

## 3. Hardver

### 3.1 Alkatrészlista

| Alkatrész | Darab | Feladat | Megjegyzés |
|---|---|---|---|
| ESP32-C3 Super Mini | 1 | vezérlő | |
| PCF8574T modul | 2 | gombok / ledek | 0x20, 0x21 |
| SSD1306 OLED 128x64 | 1 | kijelző | 0x3C |
| BMI160 gyro | 1 | dőlés mérése | 0x69 |
| potméter | 4 | | <érték, pl. 10k> |
| nyomógomb | 8 | | |
| led | 8 | | <szín> |
| 330 Ω ellenállás | 8 | led áramkorlát | |
| breadboard, vezetékek | | | |

### 3.2 Az ESP32-C3 Super Mini
*Rövid leírás, lábkiosztás kép, mely lábakat használjuk és miért (GPIO8 és GPIO9 strapping lábak!).*

<...>

### 3.3 Bekötés, kapcsolási rajz
*A README-ből a rajzok, vagy egy rendes kapcsolási rajz (pl. Fritzing / KiCad).*

<...>

### 3.4 Az I2C busz
*Mi az I2C, miért jó hogy 4 eszköz megy 2 vezetéken, címek, felhúzó ellenállások.*

<...>

### 3.5 Fénykép a kész eszközről
<kép>

---

## 4. Szoftver

### 4.1 Fejlesztőkörnyezet
- Arduino IDE <verzió>, esp32 core 3.x, alaplap: ESP32C3 Dev Module, USB CDC On Boot: Enabled
- könyvtárak: Adafruit SSD1306, Adafruit GFX, Wire
- <...>

### 4.2 A program felépítése
*`setup()` és `loop()` feladata, a három időzített rész (gombok 20 ms, kijelző 40 ms, MIDI 20 ms). Érdemes egy folyamatábrát rajzolni.*

<...>

### 4.3 Gombok és ledek
*PCF olvasás/írás, `bitRead()` / `bitWrite()`, kapcsoló logika (most nyomták le: `button_state == 1 && last_button_state == 0`), prell.*

<...>

### 4.4 Potméterek
*`analogRead()` 0-4095, 16 mérés átlaga, küszöb (`pot_kuszob`) hogy ne remegjen.*

<...>

### 4.5 Gyro (dőlés)
*BMI160 bekapcsolása, X és Y gyorsulás olvasása, két byte összerakása, 16384 = 1g, simítás.*

<...>

### 4.6 OLED kijelző
*Kör rajzolása, pacman kitöltés háromszögekből (`fillTriangle`), szögszámítás.*

<...>

### 4.7 MIDI küldés
*Mi a MIDI CC üzenet (3 byte: 176 + csatorna - 1, CC szám, érték), csak változáskor küld, CC kiosztás táblázat.*

| Vezérlő | MIDI CC |
|---|---|
| potméter 1-4 | 1-4 |
| dőlés előre / hátra / jobbra / balra | 5-8 |
| led 1-8 | 20-27 |

---

## 5. Kapcsolat a géppel (VCV Rack)

### 5.1 Miért kell híd program
*Az ESP32-C3 USB-je csak soros port, nem lehet igazi USB MIDI eszköz.*

<...>

### 5.2 A `pc/serial_midi_bridge.py`
*Mit csinál, ALSA MIDI port "ESP32 Kontroller" néven, automatikus indítás (systemd).*

<...>

### 5.3 Beállítás a VCV Rack-ben
*MIDI-Map, MIDI-CC modul, képernyőképek.*

<...>

---

## 6. A fejlesztés menete

### 6.1 Lépések / verziók
*Milyen sorrendben készült (led villogtatás → gombok → OLED → gyro → MIDI), mikor mi változott (git log).*

<...>

### 6.2 Problémák és megoldásaik

| Probléma | Ok | Megoldás |
|---|---|---|
| nem ment a feltöltés | az I2C a GPIO8/9-en volt (strapping lábak) | I2C áttéve GPIO5/6-ra |
| lelassult a villogás pár perc után | `Serial.println` blokkolt, ha nem olvasta senki | `Serial.setTxTimeoutMs(0)` |
| a board nem indult el ("waiting for download") | a GPIO9 bootoláskor LOW volt | semmi nem lehet a GPIO9-en |
| remegett / csúszott a kijelző | zajos ADC, túl erős simítás | átlagolás + küszöb |
| Bluetooth MIDI nem ment | Fedora bluez-ben nincs BLE MIDI, NimBLE nem kompatibilis | USB serial + híd program |
| újraindítás után elveszett a VCV mapping | az ALSA szám változott | fix név + automatikus indítás |
| <...> | | |

---

## 7. Tesztelés

*Mit és hogyan teszteltél, mi lett az eredmény.*

| Teszt | Elvárt eredmény | Eredmény |
|---|---|---|
| I2C eszközök megtalálása | mind a 4 cím megjelenik | <...> |
| gombok és ledek | 1. gomb nyomógomb, többi kapcsoló | <...> |
| potméterek | a kör követi, nem remeg | <...> |
| dőlés | a megfelelő kör töltődik | <...> |
| MIDI a VCV-ben | a gombok mozognak | <...> |
| újraindítás után | megmarad a mapping | <...> |

---

## 8. Használati útmutató

*Rövid lépések egy új felhasználónak: bedugás, híd, VCV megnyitása, mire jó melyik gomb.*

1. <...>
2. <...>
3. <...>

---

## 9. Továbbfejlesztési lehetőségek

- ESP32-S3 board, ami igazi USB MIDI eszköz (nem kell híd program)
- MIDI bemenet: a VCV-ből lehessen a ledeket kapcsolni
- feliratok / számok az OLED-en
- doboz (3D nyomtatott ház)
- <...>

---

## 10. Összefoglalás

*Mi sikerült, mit tanultál belőle.*

<...>

---

## 11. Források

- ESP32-C3 adatlap (Espressif)
- ESP32-C3 Super Mini lábkiosztás: espboards.dev
- PCF8574 adatlap
- BMI160 adatlap
- Adafruit SSD1306 könyvtár
- VCV Rack dokumentáció
- <...>

---

## 12. Mellékletek

- A teljes forráskód: `esp32_midikontroller.ino`
- `pc/serial_midi_bridge.py`, `pc/esp32-midi-bridge.service`
- `STYLE.md` (kód stílus)
- <...>
