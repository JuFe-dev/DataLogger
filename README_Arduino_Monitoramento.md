# 📟 Sistema de Monitoramento Ambiental com Arduino

Sistema embarcado para monitoramento de **temperatura, umidade e luminosidade**, com exibição em LCD, armazenamento histórico em EEPROM e sistema de alertas com LED e buzzer.

---

## 🚀 Funcionalidades

- 📊 Monitoramento em tempo real:
  - Temperatura (DHT11)
  - Umidade (DHT11)
  - Luminosidade (LDR)

- 🖥️ Interface com display LCD I2C (16x2)

- ⏱️ Relógio em tempo real (RTC DS3231)

- 💾 Armazenamento de dados em EEPROM:
  - Registro a cada 60 segundos
  - Histórico navegável

- 🔔 Sistema de alertas:
  - LED e buzzer ativados fora das condições ideais

- 🔘 Navegação por botões:
  - Troca de telas
  - Interação com histórico
  - Configuração de unidade de temperatura

- 🧹 Reset de memória:
  - Botão dedicado com pressão longa (2 segundos)

---

## 🧠 Lógica de Alertas

Faixas ideais definidas:

| Variável     | Faixa Ideal        |
|--------------|------------------|
| Temperatura  | 15°C < t < 25°C  |
| Umidade      | 30% < u < 50%    |
| Luminosidade | 0% < l < 30%     |

### Comportamento:
- 🚨 Fora da faixa → LED + buzzer ativados
- ✅ Dentro da faixa → sistema normal

---

## 🖥️ Telas do Sistema

1. Monitor (Tempo Real)
2. Status
3. Histórico
4. Configuração

---

## 🔘 Botões

| Botão         | Função |
|--------------|--------|
| BUTTON_NEXT  | Troca de tela |
| BUTTON_ACTION| Interação |
| BUTTON_RESET | Limpa EEPROM (segurar 2s) |

---

## 🔧 Hardware Utilizado

- Arduino Uno
- DHT11
- RTC DS3231
- LCD I2C 16x2
- LDR + resistor
- LED
- Buzzer
- Botões

---

## ⚙️ Bibliotecas

- LiquidCrystal_I2C
- RTClib
- Wire
- EEPROM
- DHT

---

## 💡 Melhorias Futuras

- Interface sem flicker
- Dashboard remoto
- Wi-Fi (ESP32)

---

Projeto desenvolvido para fins educacionais 🚀
