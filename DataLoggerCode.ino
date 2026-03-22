#include <LiquidCrystal_I2C.h> // Biblioteca para LCD com comunicação I2C
#include <RTClib.h>            // Biblioteca para o módulo RTC (relógio)
#include <Wire.h>              // Comunicação I2C base
#include <EEPROM.h>            // Memória
#include "DHT.h"               // Sensor DHT (temperatura/umidade)
 
// Definição dos pinos
#define DHTPIN 2
#define DHTTYPE DHT11
#define LDRPIN A0
#define LEDPIN 7
#define BUZZERPIN 8
#define BUTTON_NEXT 3
#define BUTTON_ACTION 4
#define BUTTON_RESET 5
 
// Tempo para debounce (evitar múltiplos cliques falsos)
const unsigned long debounceDelay = 120;
 
// Variáveis para controle do botão de reset (pressionado por tempo)
unsigned long resetPressTime = 0;
bool resetHolding = false;
 
// Controle de tempo dos botões
unsigned long lastNextTime = 0;
unsigned long lastActionTime = 0;
unsigned long lastSaveMillis = 0;
 
// Intervalo de salvamento (1 minuto)
const unsigned long intervalo = 60000;
 
// Inicialização dos sensores e dispositivos
DHT dht(DHTPIN, DHTTYPE);
LiquidCrystal_I2C lcd(0x27, 16, 2);
RTC_DS3231 RTC;
 
// Cada registro ocupa 10 bytes na EEPROM
const int recordSize = 10;
const int maxRecords = 100;
 
int currentAddress = 10; // endereço atual na EEPROM
int unidadeTemp = 0;     // 0=C, 1=F, 2=K
int telaAtual = 0;       // qual tela está ativa
const int totalTelas = 4;
 
// Estados anteriores dos botões (para detectar clique)
bool lastNextState = HIGH;
bool lastActionState = HIGH;
 
int recordIndex = 0;        // índice atual do histórico
int totalValidRecords = 0;  // quantidade de registros válidos
 
// LIMITES de alerta
const float TEMP_MIN = 15.0;
const float TEMP_MAX = 25.0;
const int LUM_MIN = 0;
const int LUM_MAX = 30;
const float HUM_MIN = 30.0;
const float HUM_MAX = 50.0;
 
// Ícones personalizados do LCD
byte termometro[8] = {B00100,B01010,B01010,B01010,B01010,B10001,B10001,B01110};
byte gota[8] = {B00100,B00100,B01010,B01010,B10001,B10001,B10001,B01110};
byte sol[8] = {B00100,B10101,B01110,B11111,B01110,B10101,B00100,B00000};
 
// Logo customizado
byte SIMB1[8] = {B11100,B11110,B11111,B11101,B11100,B11100,B11100,B11100};
byte SIMB2[8] = {B00000,B00000,B00000,B10000,B11100,B01111,B00111,B00001};
byte SIMB3[8] = {B00000,B00000,B00000,B00001,B00111,B11110,B11100,B10000};
byte SIMB4[8] = {B00111,B01111,B11111,B10111,B00111,B00111,B00111,B00111};
byte SIMB5[8] = {B11100,B11100,B11100,B11100,B11100,B11100,B11100,B11100};
 
//FUNÇÕES:
 
// Converte temperatura conforme unidade escolhida
float converterTemp(float c) {
    if (unidadeTemp == 0) return c;                    // Celsius
    if (unidadeTemp == 1) return (c * 9.0 / 5.0) + 32; // Fahrenheit
    if (unidadeTemp == 2) return c + 273.15;           // Kelvin
    return c;
}
 
// Retorna símbolo da unidade
char getUnit() {
    if (unidadeTemp == 0) return 'C';
    if (unidadeTemp == 1) return 'F';
    if (unidadeTemp == 2) return 'K';
    return 'C';
}
 
// Conta quantos registros válidos existem na EEPROM
void contarRegistros() {
    totalValidRecords = 0;
 
    for (int i = 0; i < maxRecords; i++) {
        long ts;
        EEPROM.get(10 + i * recordSize, ts);
 
        // Verifica se timestamp é válido
        if (ts > 1600000000 && ts < 2000000000) {
            totalValidRecords++;
        }
    }
 
    // Ajusta índice se estiver fora do limite
    if (recordIndex >= totalValidRecords) {
        recordIndex = 0;
    }
}
 
//Configuração:
 
void setup() {
    // Configura pinos
    pinMode(LEDPIN, OUTPUT);
    pinMode(BUZZERPIN, OUTPUT);
    pinMode(BUTTON_NEXT, INPUT_PULLUP);
    pinMode(BUTTON_ACTION, INPUT_PULLUP);
    pinMode(BUTTON_RESET, INPUT_PULLUP);
 
    Serial.begin(9600);
 
    dht.begin();       // inicia sensor DHT
    lcd.init();        // inicia LCD
    lcd.backlight();   // liga luz de fundo
 
    // Cria caracteres personalizados
    lcd.createChar(0, termometro);
    lcd.createChar(1, gota);
    lcd.createChar(2, sol);
    lcd.createChar(3, SIMB1);
    lcd.createChar(4, SIMB2);
    lcd.createChar(5, SIMB3);
    lcd.createChar(6, SIMB4);
    lcd.createChar(7, SIMB5);
 
    RTC.begin(); // inicia relógio
 
    // Lê unidade salva
    unidadeTemp = EEPROM.read(0);
    if (unidadeTemp > 2) unidadeTemp = 0;
 
    // Lê endereço atual da EEPROM
    EEPROM.get(1, currentAddress);
 
    // Validação do endereço
    if (currentAddress < 10 || currentAddress > maxRecords * recordSize)
        currentAddress = 10;
 
    contarRegistros();
}
 
//LOOP: 
 
void loop() {
    unsigned long now = millis(); // tempo atual
 
    // Leitura dos botões
    bool nextState = digitalRead(BUTTON_NEXT);
    bool actionState = digitalRead(BUTTON_ACTION);
    bool resetState = digitalRead(BUTTON_RESET);
 
    // RESET (segurando botão por 2 segundos)
    if (resetState == LOW && !resetHolding) {
        resetHolding = true;
        resetPressTime = millis();
    }
 
    if (resetState == LOW && resetHolding) {
        if (millis() - resetPressTime > 2000) {
            clearEEPROM(); // limpa memória
            resetHolding = false;
        }
    }
 
    if (resetState == HIGH)
        resetHolding = false;
 
    // Botão NEXT → troca de tela
    if (lastNextState == HIGH && nextState == LOW && (now - lastNextTime > debounceDelay)) {
        telaAtual = (telaAtual + 1) % totalTelas;
        recordIndex = 0;
        lcd.clear();
        lastNextTime = now;
    }
 
    // Botão ACTION → depende da tela
    if (lastActionState == HIGH && actionState == LOW && (now - lastActionTime > debounceDelay)) {
 
        if (telaAtual == 2) {
            unidadeTemp = (unidadeTemp + 1) % 3;
            EEPROM.update(0, unidadeTemp);
        }
        else if (telaAtual == 1 && totalValidRecords > 0) {
            recordIndex = (recordIndex + 1) % totalValidRecords;
        }
 
        lcd.clear();
        lastActionTime = now;
    }
 
    lastNextState = nextState;
    lastActionState = actionState;
 
    // Leitura do relógio
    DateTime time = RTC.now();
 
    // Leitura dos sensores
    float humidity = dht.readHumidity();
    float temperature = dht.readTemperature();
 
    // Para se a leitura falhar
    if (isnan(humidity) || isnan(temperature)) return;
 
    int luminosity = readLuminosity();
 
    checkAlerts(temperature, humidity, luminosity);
 
    // Exibe tela atual
    switch (telaAtual) {
        case 0: showMonitor(time, temperature, humidity, luminosity); break;
        case 1: showHistory(); break;
        case 2: showUnitConfig(); break;
        case 3: showLogo(); break;
    }
 
    // Salva dados a cada 1 minuto
    if (now - lastSaveMillis >= intervalo) {
        lastSaveMillis = now;
        saveData(time.unixtime(), temperature, humidity, luminosity);
        contarRegistros();
    }
}