#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

//==================== LABAK, CIMEK ====================
const int sda_pin = 5;
const int scl_pin = 6;
const int button_addr = 0x20; //gombos pcf
const int led_addr = 0x21;    //ledes pcf
const int oled_addr = 0x3C;   //oled kijelzo
const int gyro_addr = 0x69;   //BMI160 gyro
int pot_pins[4] = {0, 1, 3, 4};

//==================== VALTOZOK ====================
//gombok: 1. gomb amig nyomod addig eg, 2-8 kapcsolo
int led_state[8] = {0, 0, 0, 0, 0, 0, 0, 0};         //1 = eg a led
int button_state[8] = {0, 0, 0, 0, 0, 0, 0, 0};      //1 = le van nyomva
int last_button_state[8] = {0, 0, 0, 0, 0, 0, 0, 0};

//potmeterek es gyro
int pot_ertek[4] = {0, 0, 0, 0}; //0 - 4095
const int pot_kuszob = 20;       //ennyinel kisebb valtozas csak zaj
int x_sima = 0;                  //simitott gyro ertekek
int y_sima = 0;

//kijelzo: felso sor a 4 pot (pacman), also sor elore / hatra / jobbra / balra
Adafruit_SSD1306 display(128, 64, &Wire, -1);
const int kor_meret = 13;                    //korok sugara
int kor_ertek[8] = {0, 0, 0, 0, 0, 0, 0, 0}; //also sor kitoltese (0 - kor_meret)

//midi: CC 1-4 pot, CC 5-8 dontes, CC 20-27 ledek
const int midi_csatorna = 1;
int midi_ertek[8] = {0, 0, 0, 0, 0, 0, 0, 0};              //0 - 127
int last_midi_ertek[8] = {-1, -1, -1, -1, -1, -1, -1, -1}; //-1 hogy elsore biztos kimenjen
int last_led_state[8] = {-1, -1, -1, -1, -1, -1, -1, -1};

//idozites (delay nelkul!)
unsigned long eido = 0;         //gombok + midi, 20ms-enkent
unsigned long kijelzo_eido = 0; //pot + gyro + kijelzo, 40ms-enkent


//==================== FUNKCIOK ====================
//egy byte kiirasa i2c-n (0 = sikerult)
int i2c_ir(int addr, int ertek){
  Wire.beginTransmission(addr);
  Wire.write(ertek);
  return Wire.endTransmission();
}

//ket byte-bol (also, felso) egy elojeles szam: -32768 - 32767
int ket_byte_olvas(){
  int szam = Wire.read();
  szam = szam + Wire.read() * 256;
  if (szam > 32767){ szam = szam - 65536; }
  return szam;
}

//dontes -> kor meret + midi ertek (16384 = 1g = 90 fok, a masik irany 0)
void dontes(int i, int ertek){
  ertek = constrain(ertek, 0, 16384);
  kor_ertek[i] = map(ertek, 0, 16384, 0, kor_meret);
  midi_ertek[i] = map(ertek, 0, 16384, 0, 127);
}

//midi CC: 3 byte a serialon, a gepen a hid csinal belole midit
void cc_kuld(int cc, int ertek){
  Serial.write(176 + midi_csatorna - 1);
  Serial.write(cc);
  Serial.write(ertek);
}

//pacman kor: lentrol (6 ora) indul, az ora jarasaval toltodik, 5 fokos szeletekbol
void pacman(int x, int y, int pot){
  float szog = 270 - pot * 360.0 / 4095; //meddig tart a kitoltes
  for (float fok = 270; fok > szog; fok = fok - 5){
    float kovi = max(fok - 5, szog);
    display.fillTriangle(x, y, x + cos(radians(fok)) * kor_meret, y - sin(radians(fok)) * kor_meret,
                         x + cos(radians(kovi)) * kor_meret, y - sin(radians(kovi)) * kor_meret, SSD1306_WHITE);
  }
}


//==================== SETUP ====================
void setup() {
  Serial.begin(115200);
  Serial.setTxTimeoutMs(0); //ne akadjon meg ha nincs nyitva a serial monitor
  Wire.begin(sda_pin, scl_pin);

  //pcf-ek: minden lab 1 (a gombok igy olvashatok, a ledek kialszanak)
  if (i2c_ir(button_addr, 255) != 0){ Serial.println("Nem talalom a gombos pcf-et (0x20)"); }
  if (i2c_ir(led_addr, 255) != 0){ Serial.println("Nem talalom a ledes pcf-et (0x21)"); }

  //gyro: gyorsulasmero normal modba (0x7E parancs regiszter)
  Wire.beginTransmission(gyro_addr);
  Wire.write(0x7E);
  Wire.write(0x11);
  if (Wire.endTransmission() != 0){ Serial.println("Nem talalom a gyrot (0x69)"); }

  if (!display.begin(SSD1306_SWITCHCAPVCC, oled_addr)){ Serial.println("Nem talalom az oledet (0x3C)"); }
}


void loop() {
  unsigned long ido = millis();

  //==================== GOMBOK, LEDEK, MIDI (20ms) ====================
  if (ido - eido >= 20){
    eido = ido;

    //gombok: megnyomva 0-t ad (a gnd-re huzza), ezert 1 - ...
    Wire.requestFrom(button_addr, 1);
    int gombok = Wire.read();

    int ledek = 255; //a pcf-en 0 = eg (a led a + ra van kotve)
    for (int i = 0; i < 8; i++){
      if (gombok != -1){ button_state[i] = 1 - bitRead(gombok, i); } //-1 = nem jott valasz

      if (i == 0){ led_state[0] = button_state[0]; } //1. gomb: amig nyomod
      else if (button_state[i] == 1 && last_button_state[i] == 0){ led_state[i] = 1 - led_state[i]; } //2-8: lenyomasra valt
      last_button_state[i] = button_state[i];
      if (led_state[i] == 1){ bitWrite(ledek, i, 0); }

      //midi, csak ami valtozott. pot + gyro: legalabb 2-t (remeg a pot), vagy a szelen
      int kulonbseg = abs(midi_ertek[i] - last_midi_ertek[i]);
      if (kulonbseg >= 2 || (kulonbseg >= 1 && (midi_ertek[i] == 0 || midi_ertek[i] == 127))){
        cc_kuld(i + 1, midi_ertek[i]);
        last_midi_ertek[i] = midi_ertek[i];
      }
      if (led_state[i] != last_led_state[i]){
        cc_kuld(20 + i, led_state[i] * 127); //led: 0 vagy 127
        last_led_state[i] = led_state[i];
      }
    }
    i2c_ir(led_addr, ledek);
  }

  //==================== POTMETEREK, GYRO, KIJELZO (40ms) ====================
  if (ido - kijelzo_eido >= 40){
    kijelzo_eido = ido;

    //potmeterek: 16 meres atlaga (zajos az adc), csak a kuszob felett ugrik
    for (int i = 0; i < 4; i++){
      int pot = 0;
      for (int k = 0; k < 16; k++){ pot = pot + analogRead(pot_pins[i]); }
      pot = pot / 16;

      if (abs(pot - pot_ertek[i]) > pot_kuszob){ pot_ertek[i] = pot; }
      if (pot < pot_kuszob){ pot_ertek[i] = 0; }              //a szeleken pontosan 0
      if (pot > 4095 - pot_kuszob){ pot_ertek[i] = 4095; }    //es max
      midi_ertek[i] = map(pot_ertek[i], 0, 4095, 0, 127);
    }

    //gyro: X es Y gyorsulas a 0x12 regisztertol, regi + uj fele simitas
    i2c_ir(gyro_addr, 0x12);
    Wire.requestFrom(gyro_addr, 4);
    if (Wire.available() == 4){
      x_sima = (x_sima + ket_byte_olvas()) / 2;
      y_sima = (y_sima + ket_byte_olvas()) / 2;
      //ha forditva jon ki, csereld meg a + / - t
      dontes(4, x_sima);  //elore
      dontes(5, -x_sima); //hatra
      dontes(6, -y_sima); //jobbra
      dontes(7, y_sima);  //balra
    }

    //rajzolas: felso sor pacman, also sor kozeprol toltodik
    display.clearDisplay();
    for (int i = 0; i < 8; i++){
      int x = 16 + (i % 4) * 32;
      int y = 16 + (i / 4) * 32;
      display.drawCircle(x, y, kor_meret, SSD1306_WHITE);
      if (i < 4){ pacman(x, y, pot_ertek[i]); }
      else { display.fillCircle(x, y, kor_ertek[i], SSD1306_WHITE); }
    }

    //gyors i2c amig a kijelzot kuldjuk, utana vissza a pcf-ek miatt
    Wire.setClock(400000);
    display.display();
    Wire.setClock(100000);
  }
}
