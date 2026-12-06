#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

const int sda_pin = 5;
const int scl_pin = 6;

const int button_addr = 0x20; //gombos pcf
const int led_addr = 0x21; //ledes pcf
const int oled_addr = 0x3C; //oled kijelzo
const int gyro_addr = 0x69; //BMI160 gyro

//1. gomb: csak addig vilagit amig nyomod
//2-8 gomb: kapcsolo (egyszer be, megegyszer ki)

int led_state[8] = {0, 0, 0, 0, 0, 0, 0, 0}; //1 = ég a led
int button_state[8] = {0, 0, 0, 0, 0, 0, 0, 0}; //1 = le van nyomva
int last_button_state[8] = {0, 0, 0, 0, 0, 0, 0, 0};

//potmeterek
int pot_pins[4] = {0, 1, 3, 4};
int pot_ertek[4] = {0, 0, 0, 0}; //0 - 4095, ezt rajzoljuk ki
const int pot_kuszob = 20; //csak akkor frissul a kijelzo ha ennyinel tobbet valtozott

//gyro simitas
int x_sima = 0;
int y_sima = 0;

//kijelzo
Adafruit_SSD1306 display(128, 64, &Wire, -1);
const int kor_meret = 13; //korok sugara
int kor_ertek[8] = {0, 0, 0, 0, 0, 0, 0, 0}; //mennyire legyen kitoltve a kor (0 - kor_meret)
//felso sor: 4 potmeter, pacman stilusu korok
//also sor: elore, hatra, jobbra, balra dontes

//midi az usb kabelen (serial), a gepen a serial_midi_bridge.py csinal belole midi portot
//egy CC uzenet 3 byte: 176 + csatorna - 1, CC szam, ertek
//CC 1-4: potmeterek
//CC 5-8: elore, hatra, jobbra, balra dontes
//CC 20-27: a 8 led (0 = ki, 127 = be)
const int midi_csatorna = 1;
int midi_ertek[8] = {0, 0, 0, 0, 0, 0, 0, 0}; //pot + gyro ertekek 0 - 127
int last_midi_ertek[8] = {-1, -1, -1, -1, -1, -1, -1, -1}; //-1 hogy elsore biztos elkuldje
int last_led_state[8] = {-1, -1, -1, -1, -1, -1, -1, -1};

//idozites (delay nelkul)
unsigned long eido = 0; //mikor olvastuk utoljara a gombokat
int olvasas_ido = 20; //20ms-enkent olvasunk (prell ellen)
unsigned long kijelzo_eido = 0;
int kijelzo_ido = 40; //40ms-enkent frissul a kijelzo (hogy gyorsan kovesse a gombot)
unsigned long midi_eido = 0;
int midi_ido = 20; //20ms-enkent kuldunk midit


void setup() {
  Serial.begin(115200);
  Serial.setTxTimeoutMs(0); //ne akadjon meg ha nincs nyitva a serial monitor

  Wire.begin(sda_pin, scl_pin);

  //gombos pcf: minden lab 1-re hogy olvasni lehessen
  Wire.beginTransmission(button_addr);
  Wire.write(255);
  if (Wire.endTransmission() != 0){
    Serial.println("Nem talalom a gombos pcf-et (0x20)");
  }

  //ledes pcf: minden led ki (1 = ki mert a led a + ra van kotve)
  Wire.beginTransmission(led_addr);
  Wire.write(255);
  if (Wire.endTransmission() != 0){
    Serial.println("Nem talalom a ledes pcf-et (0x21)");
  }

  //gyro bekapcsolasa (a gyorsulasmero resze kell a donteshez)
  Wire.beginTransmission(gyro_addr);
  Wire.write(0x7E); //parancs regiszter
  Wire.write(0x11); //gyorsulasmero normal mod
  if (Wire.endTransmission() != 0){
    Serial.println("Nem talalom a gyrot (0x69)");
  }

  //oled
  if (!display.begin(SSD1306_SWITCHCAPVCC, oled_addr)){
    Serial.println("Nem talalom az oledet (0x3C)");
  }
  display.clearDisplay();
  display.display();
}

void loop() {
  unsigned long ido = millis();

  //csak 20ms-enkent csinalunk valamit, delay nelkul
  if (ido - eido >= olvasas_ido){
    eido = ido;

    //gombok beolvasasa
    Wire.requestFrom(button_addr, 1);
    if (Wire.available()){
      int gombok = Wire.read();

      for (int i = 0; i < 8; i++){
        //ha 0 akkor le van nyomva (a gomb a gnd-re huzza)
        if (bitRead(gombok, i) == 0){
          button_state[i] = 1;
        } else {
          button_state[i] = 0;
        }
      }
    }

    //1. gomb: amig nyomod addig eg
    led_state[0] = button_state[0];

    //2-8 gomb: kapcsolo
    for (int i = 1; i < 8; i++){
      //csak akkor valt ha most nyomtuk le
      if (button_state[i] == 1 && last_button_state[i] == 0){
        if (led_state[i] == 1){
          led_state[i] = 0;
        } else {
          led_state[i] = 1;
        }
      }
    }

    //ledek kiirasa a pcf-re
    int ledek = 255;
    for (int i = 0; i < 8; i++){
      if (led_state[i] == 1){
        bitWrite(ledek, i, 0); //0 = eg
      }
    }
    Wire.beginTransmission(led_addr);
    Wire.write(ledek);
    Wire.endTransmission();

    //elozo allapot mentese
    for (int i = 0; i < 8; i++){
      last_button_state[i] = button_state[i];
    }
  }

  //kijelzo frissitese 100ms-enkent
  if (ido - kijelzo_eido >= kijelzo_ido){
    kijelzo_eido = ido;

    //potmeterek (0 - 4095)
    for (int i = 0; i < 4; i++){
      //16 meres atlaga, mert az esp adc-je eleg zajos
      int osszeg = 0;
      for (int k = 0; k < 16; k++){
        osszeg = osszeg + analogRead(pot_pins[i]);
      }
      int pot = osszeg / 16;

      //csak akkor valtozik ha tenyleg tekertek rajta (kuszob)
      //nincs csuszas, egybol odaugrik az uj ertekre
      if (abs(pot - pot_ertek[i]) > pot_kuszob){
        pot_ertek[i] = pot;
      }
      //a ket szelen legyen pontosan 0 es max
      if (pot < pot_kuszob){
        pot_ertek[i] = 0;
      }
      if (pot > 4095 - pot_kuszob){
        pot_ertek[i] = 4095;
      }

      midi_ertek[i] = map(pot_ertek[i], 0, 4095, 0, 127);
    }

    //gyro beolvasasa: X es Y gyorsulas (0x12 regisztertol 4 byte)
    Wire.beginTransmission(gyro_addr);
    Wire.write(0x12);
    Wire.endTransmission();
    Wire.requestFrom(gyro_addr, 4);
    if (Wire.available() == 4){
      int x_also = Wire.read();
      int x_felso = Wire.read();
      int y_also = Wire.read();
      int y_felso = Wire.read();

      //ket byte-bol egy szam (-32768 - 32767)
      int x = x_felso * 256 + x_also;
      if (x > 32767){
        x = x - 65536;
      }
      int y = y_felso * 256 + y_also;
      if (y > 32767){
        y = y - 65536;
      }

      //gyro simitas (regi fele + uj fele), kicsit nyugodtabb de nem kesik sokat
      x_sima = (x_sima + x) / 2;
      y_sima = (y_sima + y) / 2;
      x = x_sima;
      y = y_sima;

      //16384 = 1g = 90 fokos dontes
      //ha forditva jon ki akkor csereld meg az elore/hatra vagy jobbra/balra sort
      int elore = 0;
      int hatra = 0;
      int jobbra = 0;
      int balra = 0;

      if (x > 0){
        elore = x;
      } else {
        hatra = -x;
      }

      if (y > 0){
        balra = y;
      } else {
        jobbra = -y;
      }

      kor_ertek[4] = map(elore, 0, 16384, 0, kor_meret);
      kor_ertek[5] = map(hatra, 0, 16384, 0, kor_meret);
      kor_ertek[6] = map(jobbra, 0, 16384, 0, kor_meret);
      kor_ertek[7] = map(balra, 0, 16384, 0, kor_meret);

      midi_ertek[4] = constrain(map(elore, 0, 16384, 0, 127), 0, 127);
      midi_ertek[5] = constrain(map(hatra, 0, 16384, 0, 127), 0, 127);
      midi_ertek[6] = constrain(map(jobbra, 0, 16384, 0, 127), 0, 127);
      midi_ertek[7] = constrain(map(balra, 0, 16384, 0, 127), 0, 127);
    }

    //rajzolas
    display.clearDisplay();

    //felso sor: pacman stilusu korok
    //6 oratol (lentrol) indul es az ora jarasaval megy korbe, teljes kor = pot a maximumon
    for (int i = 0; i < 4; i++){
      int kor_x = 16 + i * 32;
      int kor_y = 16;

      display.drawCircle(kor_x, kor_y, kor_meret, SSD1306_WHITE); //kor korvonala

      float szog = 270 - pot_ertek[i] * 360.0 / 4095; //meddig tart a kitoltes (fok)

      //kitoltes kis haromszogekbol (mint egy pizza szeletek)
      for (float fok = 270; fok > szog; fok = fok - 5){
        float kovetkezo = fok - 5;
        if (kovetkezo < szog){
          kovetkezo = szog;
        }
        float rad1 = fok * 3.14159 / 180;
        float rad2 = kovetkezo * 3.14159 / 180;
        display.fillTriangle(kor_x, kor_y,
                             kor_x + cos(rad1) * kor_meret, kor_y - sin(rad1) * kor_meret,
                             kor_x + cos(rad2) * kor_meret, kor_y - sin(rad2) * kor_meret,
                             SSD1306_WHITE);
      }
    }

    //also sor: gyro korok, kitoltes az ertek szerint
    for (int i = 4; i < 8; i++){
      int kor_x = 16 + (i - 4) * 32;
      int kor_y = 48;

      int ertek = constrain(kor_ertek[i], 0, kor_meret);
      display.drawCircle(kor_x, kor_y, kor_meret, SSD1306_WHITE); //kor korvonala
      display.fillCircle(kor_x, kor_y, ertek, SSD1306_WHITE); //kitoltes az ertek szerint
    }

    //gyorsabb i2c amig a kijelzot kuldjuk, utana vissza a pcf miatt
    Wire.setClock(400000);
    display.display();
    Wire.setClock(100000);
  }

  //midi kuldes 20ms-enkent, csak ami valtozott
  if (ido - midi_eido >= midi_ido){
    midi_eido = ido;

    //pot es gyro: CC 1-8
    for (int i = 0; i < 8; i++){
      int kulonbseg = abs(midi_ertek[i] - last_midi_ertek[i]);
      //csak ha legalabb 2-t valtozott (a pot kicsit remeg), vagy elerte a szelet
      if (kulonbseg >= 2 || (kulonbseg >= 1 && (midi_ertek[i] == 0 || midi_ertek[i] == 127))){
        Serial.write(176 + midi_csatorna - 1);
        Serial.write(i + 1);
        Serial.write(midi_ertek[i]);
        last_midi_ertek[i] = midi_ertek[i];
      }
    }

    //ledek: CC 20-27
    for (int i = 0; i < 8; i++){
      if (led_state[i] != last_led_state[i]){
        int led_ertek = 0;
        if (led_state[i] == 1){
          led_ertek = 127;
        }
        Serial.write(176 + midi_csatorna - 1);
        Serial.write(20 + i);
        Serial.write(led_ertek);
        last_led_state[i] = led_state[i];
      }
    }
  }
}
