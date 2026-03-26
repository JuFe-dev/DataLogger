#include <LiquidCrystal_I2C.h>
#include <RTClib.h>
#include <Wire.h>
#include <EEPROM.h>
#include "DHT.h"
 
#define DHTPIN 2
#define DHTTYPE DHT11
#define LDRPIN A0
#define LEDPIN 7
#define BUZZERPIN 8
#define BUTTON_NEXT 3
#define BUTTON_ACTION 4
#define BUTTON_RESET 5
 
const unsigned long debounceDelay = 120;
 
unsigned long resetPressTime = 0;
bool resetHolding = false;
 
unsigned long lastNextTime = 0;
unsigned long lastActionTime = 0;
unsigned long lastSaveMillis = 0;
 
const unsigned long intervalo = 60000;
 
DHT dht(DHTPIN, DHTTYPE);
LiquidCrystal_I2C lcd(0x27, 16, 2);
RTC_DS3231 RTC;
 
const int recordSize = 10;
const int maxRecords = 100;
 
int currentAddress = 10;
int unidadeTemp = 0;
int telaAtual = 0;
const int totalTelas = 4;
 
bool lastNextState = HIGH;
bool lastActionState = HIGH;
 
int recordIndex = 0;
int totalValidRecords = 0;
 
// LIMITES
const float TEMP_MIN = 20.0;
const float TEMP_MAX = 30.0;
 
const float HUM_MIN = 40.0;
const float HUM_MAX = 80.0;
 
const int LUM_MIN = 20;
const int LUM_MAX = 80;
 
// ICONES
byte termometro[8] = {B00100, B01010, B01010, B01010, B01010, B10001, B10001, B01110};
byte gota[8] = {B00100, B00100, B01010, B01010, B10001, B10001, B10001, B01110};
byte sol[8] = {B00100, B10101, B01110, B11111, B01110, B10101, B00100, B00000};
 
// LOGO
byte SIMB1[8] = {B11100, B11110, B11111, B11101, B11100, B11100, B11100, B11100};
byte SIMB2[8] = {B00000, B00000, B00000, B10000, B11100, B01111, B00111, B00001};
byte SIMB3[8] = {B00000, B00000, B00000, B00001, B00111, B11110, B11100, B10000};
byte SIMB4[8] = {B00111, B01111, B11111, B10111, B00111, B00111, B00111, B00111};
byte SIMB5[8] = {B11100, B11100, B11100, B11100, B11100, B11100, B11100, B11100};
 
// -------- FUNÇÕES --------
 
void clearLine(int line) {
    lcd.setCursor(0, line);
    lcd.print("                ");
}
 
float converterTemp(float c) {
    if (unidadeTemp == 0) return c;
    if (unidadeTemp == 1) return (c * 9.0 / 5.0) + 32.0;
    if (unidadeTemp == 2) return c + 273.15;
    return c;
}
 
char getUnit() {
    if (unidadeTemp == 0) return 'C';
    if (unidadeTemp == 1) return 'F';
    if (unidadeTemp == 2) return 'K';
    return 'C';
}
 
void contarRegistros() {
    totalValidRecords = 0;
 
    for (int i = 0; i < maxRecords; i++) {
        long ts;
        EEPROM.get(10 + i * recordSize, ts);
 
        if (ts > 1600000000 && ts < 2000000000) {
            totalValidRecords++;
        }
    }
 
    if (recordIndex >= totalValidRecords) {
        recordIndex = 0;
    }
}
 
// -------- SETUP --------
 
void setup() {
    pinMode(LEDPIN, OUTPUT);
    pinMode(BUZZERPIN, OUTPUT);
    pinMode(BUTTON_NEXT, INPUT_PULLUP);
    pinMode(BUTTON_ACTION, INPUT_PULLUP);
    pinMode(BUTTON_RESET, INPUT_PULLUP);
 
    Serial.begin(9600);
 
    dht.begin();
 
    lcd.init();
    lcd.backlight();
 
    lcd.createChar(0, termometro);
    lcd.createChar(1, gota);
    lcd.createChar(2, sol);
    lcd.createChar(3, SIMB1);
    lcd.createChar(4, SIMB2);
    lcd.createChar(5, SIMB3);
    lcd.createChar(6, SIMB4);
    lcd.createChar(7, SIMB5);
 
    RTC.begin();
 
    unidadeTemp = EEPROM.read(0);
    if (unidadeTemp > 2) unidadeTemp = 0;
 
    EEPROM.get(1, currentAddress);
 
    if (currentAddress < 10 || currentAddress > maxRecords * recordSize)
        currentAddress = 10;
 
    contarRegistros();
}
 
// -------- LOOP --------
 
void loop() {
    unsigned long now = millis();
 
    bool nextState = digitalRead(BUTTON_NEXT);
    bool actionState = digitalRead(BUTTON_ACTION);
    bool resetState = digitalRead(BUTTON_RESET);
 
    if (resetState == LOW && !resetHolding) {
        resetHolding = true;
        resetPressTime = millis();
    }
 
    if (resetState == LOW && resetHolding) {
        if (millis() - resetPressTime > 2000) {
            clearEEPROM();
            resetHolding = false;
        }
    }
 
    if (resetState == HIGH)
        resetHolding = false;
 
    if (lastNextState == HIGH && nextState == LOW && (now - lastNextTime > debounceDelay)) {
        telaAtual = (telaAtual + 1) % totalTelas;
        recordIndex = 0;
        lcd.clear();
        lastNextTime = now;
    }
 
    if (lastActionState == HIGH && actionState == LOW && (now - lastActionTime > debounceDelay)) {
 
      bool mudouAlgo = false;
 
      if (telaAtual == 2) {
          unidadeTemp = (unidadeTemp + 1) % 3;
          EEPROM.update(0, unidadeTemp);
          mudouAlgo = true;
      }
      else if (telaAtual == 1 && totalValidRecords > 0) {
          recordIndex = (recordIndex + 1) % totalValidRecords;
          mudouAlgo = true;
      }
 
      if (mudouAlgo) {
          lcd.clear();
      }
 
      lastActionTime = now;
    }
 
    lastNextState = nextState;
    lastActionState = actionState;
 
    DateTime time = RTC.now();
 
    float humidity = dht.readHumidity();
    float temperature = dht.readTemperature();
 
    if (isnan(humidity) || isnan(temperature)) return;
 
    int luminosity = readLuminosity();
 
    checkAlerts(temperature, humidity, luminosity);
 
    switch (telaAtual) {
        case 0: showMonitor(time, temperature, humidity, luminosity); break;
        case 1: showHistory(); break;
        case 2: showUnitConfig(); break;
        case 3: showLogo(); break;
    }
 
    if (now - lastSaveMillis >= intervalo) {
        lastSaveMillis = now;
        saveData(time.unixtime(), temperature, humidity, luminosity);
        contarRegistros();
    }
}
 
// -------- TELAS --------
 
void showMonitor(DateTime time, float t, float u, int l) {
 
    lcd.setCursor(0, 0);
    lcd.print("MON ");
 
    lcd.setCursor(4, 0);
    lcd.write(byte(0));
    lcd.print(converterTemp(t), 1);
    lcd.print(getUnit());
 
    lcd.setCursor(12, 0);
    lcd.write(byte(1));
    lcd.print(u, 0);
    lcd.print("%");
 
    lcd.setCursor(0, 1);
    lcd.write(byte(2));
    lcd.print(l);
    lcd.print("% ");
 
    if (time.hour() < 10) lcd.print("0");
    lcd.print(time.hour());
    lcd.print(":");
 
    if (time.minute() < 10) lcd.print("0");
    lcd.print(time.minute());
}
 
void showHistory() {
 
    static int lastRecordIndex = -1;
    static int lastTotalRecords = -1;
    static bool lastHadData = false;
 
    bool hasData = (totalValidRecords > 0);
 
    // Só limpa quando realmente necessário
    if (recordIndex != lastRecordIndex ||
        totalValidRecords != lastTotalRecords ||
        hasData != lastHadData) {
 
        lcd.clear();
 
        lastRecordIndex = recordIndex;
        lastTotalRecords = totalValidRecords;
        lastHadData = hasData;
    }
 
    // SEM DADOS
    if (!hasData) {
        lcd.setCursor(0, 0);
        lcd.print("HIS Sem dados");
 
        lcd.setCursor(0, 1);
        lcd.print("Aguardando...");
        return;
    }
 
    // CALCULO DO ENDEREÇO
    int addr = currentAddress - (recordIndex + 1) * recordSize;
 
    if (addr < 10)
        addr += maxRecords * recordSize;
 
    long timestamp;
    int temp, hum, lum;
 
    EEPROM.get(addr, timestamp);
    EEPROM.get(addr + 4, temp);
    EEPROM.get(addr + 6, hum);
    EEPROM.get(addr + 8, lum);
 
    DateTime time(timestamp);
 
    // LINHA 1
    lcd.setCursor(0, 0);
    lcd.print("HIS ");
 
    lcd.setCursor(4, 0);
    lcd.write(byte(0));
    lcd.print(converterTemp(temp / 100.0), 1);
    lcd.print(getUnit());
 
    lcd.setCursor(12, 0);
    lcd.write(byte(1));
    lcd.print(hum / 100.0, 0);
    lcd.print("%");
 
    // LINHA 2
    lcd.setCursor(0, 1);
    lcd.write(byte(2));
    lcd.print(lum);
    lcd.print("% ");
 
    if (time.hour() < 10) lcd.print("0");
    lcd.print(time.hour());
    lcd.print(":");
 
    if (time.minute() < 10) lcd.print("0");
    lcd.print(time.minute());
 
    lcd.setCursor(11, 1);
    lcd.print(recordIndex + 1);
    lcd.print("/");
    lcd.print(totalValidRecords);
}
 
void showUnitConfig() {
 
    lcd.setCursor(0, 0);
    lcd.print("CFG Unidade:");
 
    lcd.setCursor(0, 1);
 
    if (unidadeTemp == 0) lcd.print("Celsius");
    if (unidadeTemp == 1) lcd.print("Fahrenheit");
    if (unidadeTemp == 2) lcd.print("Kelvin");
}
 
void showLogo() {
 
    byte count = 3;
 
    for (byte y = 0; y < 2; y++) {
        for (byte x = 0; x < 4; x++) {
            lcd.setCursor(x, y);
            lcd.write(count);
            count++;
        }
    }
 
    lcd.setCursor(5, 0);
    lcd.print("DEVELOPED");
 
    lcd.setCursor(5, 1);
    lcd.print("by NEW ERA");
}
 
// -------- RESTO --------
 
void saveData(long timestamp, float t, float u, int l) {
    int tempInt = (int)(t * 100);
    int humInt = (int)(u * 100);
 
    EEPROM.put(currentAddress, timestamp);
    EEPROM.put(currentAddress + 4, tempInt);
    EEPROM.put(currentAddress + 6, humInt);
    EEPROM.put(currentAddress + 8, l);
 
    currentAddress += recordSize;
 
    if (currentAddress >= maxRecords * recordSize)
        currentAddress = 10;
 
    EEPROM.put(1, currentAddress);
}
 
int readLuminosity() {
    long sum = 0;
 
    for (int i = 0; i < 10; i++) {
        sum += analogRead(LDRPIN);
        delay(5);
    }
 
    int avg = sum / 10;
 
    return map(avg, 0, 1023, 100, 0);
}
 
void checkAlerts(float temperature, float humidity, int luminosity) {
    bool tempFora = (temperature < TEMP_MIN || temperature > TEMP_MAX);
    bool humFora = (humidity < HUM_MIN || humidity > HUM_MAX);
    bool lumFora = (luminosity < LUM_MIN || luminosity > LUM_MAX);
 
    if (tempFora || humFora || lumFora) {
        digitalWrite(LEDPIN, HIGH);
        tone(BUZZERPIN, 2000);
    } else {
        digitalWrite(LEDPIN, LOW);
        noTone(BUZZERPIN);
    }
}
 
void clearEEPROM() {
    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print("Limpando...");
 
    for (int i = 0; i < EEPROM.length(); i++) {
        EEPROM.write(i, 0);
    }
 
    currentAddress = 10;
    EEPROM.put(1, currentAddress);
 
    totalValidRecords = 0;
    recordIndex = 0;
 
    lcd.setCursor(0, 1);
    lcd.print("Concluido!");
 
    delay(1500);
    lcd.clear();
}
