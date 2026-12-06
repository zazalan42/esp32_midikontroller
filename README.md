# ESP32 MIDI kontroller (v1.0)

Egy ESP32-C3 Super Mini alapú MIDI kontroller VCV Rack-hez. 4 potméter, 8 gomb 8 leddel, egy dőlésérzékelő (gyro) és egy OLED kijelző. A MIDI az USB-C kábelen megy a gépre.

## Mit tud

- **4 potméter** → MIDI CC 1-4
- **Dőlés** (előre, hátra, jobbra, balra) → MIDI CC 5-8
- **8 gomb** → MIDI CC 20-27 (0 = ki, 127 = be)
  - 1. gomb: csak addig ég a ledje amíg nyomod
  - 2-8 gomb: kapcsoló, egyszer megnyomod és ég a ledje, még egyszer és kialszik
- **OLED kijelző**, 8 kör két sorban:
  - felső sor: a 4 potméter, pacman stílusban (lentről indul és az óra járásával töltődik)
  - alsó sor: dőlés előre / hátra / jobbra / balra, a kör közepéről töltődik
- Minden a MIDI 1-es csatornán megy, és csak akkor küld, ha változott valami.

## Alkatrészek

| Alkatrész | Cím / láb |
|---|---|
| ESP32-C3 Super Mini | - |
| PCF8574T (gombok) | I2C 0x20 |
| PCF8574T (ledek) | I2C 0x21 |
| SSD1306 OLED 128x64 | I2C 0x3C |
| BMI160 gyro | I2C 0x69 |
| 4 db potméter | GPIO 0, 1, 3, 4 |

## Bekötés

| Mit | ESP32-C3 láb |
|---|---|
| I2C SDA (mind a 4 modul) | GPIO5 |
| I2C SCL (mind a 4 modul) | GPIO6 |
| Modulok VCC + breadboard 3.3V | 3V3 |
| GND | GND |
| Potméterek középső lába | GPIO 0, 1, 3, 4 (a két szélső láb 3V3 és GND) |

- **Gombok:** a PCF lába és a GND közé, megnyomva 0-t olvas.
- **Ledek:** a led + lába 330 ohmon keresztül a 3.3V-ra, a - lába a PCF-re (a PCF 0-ra húzza → ég).
- **Táp:** csak az USB-C kábelről, a breadboard 3.3V sínjét az ESP 3V3 lába táplálja.
- A GPIO8-ra (beépített led) és GPIO9-re (BOOT gomb) ne köss semmit, különben nem megy a feltöltés.

### Kapcsolási rajz

**ESP32-C3 Super Mini** (felülről nézve, USB-C felül)

```
                            ┌───[ USB-C ]───┐
   I2C SDA ◄───── GPIO5  ───┤ ●           ● ├─── 5V
   I2C SCL ◄───── GPIO6  ───┤ ●           ● ├─── GND  ─────► GND sín
                  GPIO7  ───┤ ●           ● ├─── 3V3  ─────► 3.3V sín
   (ne kösd be!)  GPIO8  ───┤ ●   BOOT    ● ├─── GPIO4 ◄──── POT 4
   (ne kösd be!)  GPIO9  ───┤ ●   RST     ● ├─── GPIO3 ◄──── POT 3
                  GPIO10 ───┤ ●           ● ├─── GPIO2
                  GPIO20 ───┤ ●           ● ├─── GPIO1 ◄──── POT 2
                  GPIO21 ───┤ ●           ● ├─── GPIO0 ◄──── POT 1
                            └───────────────┘
```

**I2C busz** (mind a 4 modul ugyanarra a 4 vezetékre megy)

```
                SDA   SCL   3.3V  GND
                 │     │     │     │
   ESP GPIO5 ────┤     │     │     │
   ESP GPIO6 ──────────┤     │     │
   3.3V sín  ────────────────┤     │
   GND sín   ──────────────────────┤
                 │     │     │     │
                 ├─────┼─────┼─────┼──►  PCF8574T  0x20  (gombok)   A0, A1, A2 = GND
                 ├─────┼─────┼─────┼──►  PCF8574T  0x21  (ledek)    A0 = 3.3V, A1, A2 = GND
                 ├─────┼─────┼─────┼──►  SSD1306 OLED  0x3C
                 └─────┴─────┴─────┴──►  BMI160 gyro   0x69
```

**Gombok és ledek**

```
   PCF8574T 0x20 (gombok)              PCF8574T 0x21 (ledek)

   P0 ──[ gomb 1 ]── GND               3.3V ──[ 330Ω ]──(+ led 1 -)── P0
   P1 ──[ gomb 2 ]── GND               3.3V ──[ 330Ω ]──(+ led 2 -)── P1
   P2 ──[ gomb 3 ]── GND               3.3V ──[ 330Ω ]──(+ led 3 -)── P2
   P3 ──[ gomb 4 ]── GND               3.3V ──[ 330Ω ]──(+ led 4 -)── P3
   P4 ──[ gomb 5 ]── GND               3.3V ──[ 330Ω ]──(+ led 5 -)── P4
   P5 ──[ gomb 6 ]── GND               3.3V ──[ 330Ω ]──(+ led 6 -)── P5
   P6 ──[ gomb 7 ]── GND               3.3V ──[ 330Ω ]──(+ led 7 -)── P6
   P7 ──[ gomb 8 ]── GND               3.3V ──[ 330Ω ]──(+ led 8 -)── P7
```

**Potméterek** (mind a 4 ugyanígy)

```
   3.3V ─────┐
             █
             █◄──── középső láb ────► GPIO0 / GPIO1 / GPIO3 / GPIO4
             █
   GND  ─────┘
```

## Feltöltés

1. Arduino IDE, alaplap: **ESP32C3 Dev Module** (esp32 by Espressif, 3.x).
2. Tools → **USB CDC On Boot: Enabled**.
3. Library Manager-ből: **Adafruit SSD1306** (az Adafruit GFX-et és BusIO-t is felrakja).
4. Port: `/dev/ttyACM0` (Linuxon a `/dev/ttyUSB*` általában valami más, pl. a laptop LTE modemje).
5. Upload.

## Indítás gépbekapcsolás után

1. **Dugd be az ESP-t** USB-C-vel. A kijelzőn megjelennek a körök, a program magától indul.
2. **A híd magától fut**, bejelentkezéskor automatikusan elindul (systemd szolgáltatás, lásd lent). Nem kell vele semmit csinálni, és az ESP-t később is bedughatod, megvárja.
   Ellenőrzés: `systemctl --user status esp32-midi-bridge` → ha `active (running)` és `Csatlakozva: /dev/ttyACM0`, akkor jó.
   (Ha még nincs beállítva az automatikus indítás, kézzel: `python3 pc/serial_midi_bridge.py`, és a terminált hagyd nyitva.)
3. **Indítsd a VCV Rack-et**:
   ```
   ~/Desktop/VCV/Rack2Free/Rack
   ```
4. **Nyisd meg a mentett patch-et.** A MIDI-Map-ben az eszköz legyen **ESP32 Kontroller**; ha üres, válaszd ki újra (driver: ALSA).
5. **Próba:** tekerd meg egy potmétert, a VCV-ben mozdulnia kell a hozzá rendelt gombnak.

Ha nem megy:
- A kijelző sötét → húzd ki és dugd vissza az ESP-t. Ha így sem, nézd meg, hogy a GPIO9-re nincs-e kötve semmi.
- A híd azt írja, `Varok az ESP-re` → az ESP nincs bedugva, vagy nem a `/dev/ttyACM0`-n van (`ls /dev/ttyACM*`).
- A VCV-ben nincs ESP32 Kontroller → a híd nem fut, vagy a VCV előbb indult: zárd be a VCV-t, indítsd a hidat, aztán a VCV-t.
- Feltöltés előtt a hidat állítsd le (Ctrl+C, vagy `systemctl --user stop esp32-midi-bridge`).

## VCV Rack (Linux)

Az ESP32-C3 nem tud igazi USB MIDI eszköz lenni, ezért a MIDI byte-okat a serial porton küldi. A `pc/serial_midi_bridge.py` ebből csinál egy MIDI portot a gépen.

```
python3 pc/serial_midi_bridge.py
```

- Csak Python 3 kell hozzá meg az ALSA (`libasound`), semmi mást nem kell telepíteni.
- Ha nem a `/dev/ttyACM0`-n van az ESP: `python3 pc/serial_midi_bridge.py /dev/ttyACM1`
- A **Serial Monitor legyen bezárva**, egyszerre csak egy program használhatja a portot.
- VCV Rack-ben: **MIDI-Map** modul → driver: **ALSA**, eszköz: **ESP32 Kontroller**. Kattints egy üres sorra, aztán egy gombra a patch-ben, és tekerd meg a potmétert.

### Hogy újraindítás után is megmaradjon a MIDI mapping

A VCV a patch-ben a MIDI eszközt névvel **és ALSA számmal** menti (pl. `ESP32 Kontroller:MIDI 128:0`). A szám attól függ, ki indult előbb, ezért **a hídnak mindig a VCV előtt kell elindulnia**. Ezért a híd bejelentkezéskor magától elindul (**ezen a gépen már be van állítva**). Új gépen egyszer kell beállítani:

```
mkdir -p ~/.config/systemd/user
cp pc/esp32-midi-bridge.service ~/.config/systemd/user/
systemctl --user daemon-reload
systemctl --user enable --now esp32-midi-bridge.service
```

- Ellenőrzés: `systemctl --user status esp32-midi-bridge`, a kiírásai: `journalctl --user -u esp32-midi-bridge -f`
- Ha fut a szolgáltatás, ne indítsd el kézzel is a `serial_midi_bridge.py`-t (ketten nem olvashatják a portot).
- Feltöltés előtt állítsd le, különben elveszi a port elől a byte-okat: `systemctl --user stop esp32-midi-bridge`, utána `systemctl --user start esp32-midi-bridge`.
- A patch-et mentsd el (**Ctrl+S**), a MIDI-Map beállításai is benne vannak.

## Fájlok

```
esp32_midikontroller/
├── esp32_midikontroller.ino        a program (ezt nyisd meg az Arduino IDE-ben)
├── README.md                       ez a leírás
├── STYLE.md                        kód stílus szabályok (magyar kommentek, csak alap dolgok, nincs delay())
├── CLAUDE.md                       projekt összefoglaló és szabályok a Claude Code-nak
├── pc/
│   ├── serial_midi_bridge.py       serial → MIDI híd a géphez
│   └── esp32-midi-bridge.service   a híd automatikus indítása bejelentkezéskor
└── docs/
    └── doc_minta.md                projekt dokumentáció vázlat (kitöltendő)
```

A repó mappája egyben az Arduino sketch mappa is, ezért kell, hogy a `.ino` fájl neve megegyezzen a mappa nevével. A `pc/` és `docs/` mappákat az Arduino IDE nem fordítja bele a programba.
