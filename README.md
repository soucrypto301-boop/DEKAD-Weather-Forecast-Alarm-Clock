# SmartClock ESP32-C3 – DEKAD Edition

SmartClock baseado em ESP32-C3, desenvolvido para integração numa caixa DEKAD original.

O projeto combina um display Nokia 5110, sincronização horária por Wi-Fi/NTP, sensores de luminosidade e bateria, buzzer e três botões físicos para navegação e controlo do alarme.

---

## Estado atual

**Hardware Assembly / Base Firmware**

O hardware principal encontra-se em fase de montagem física.

### Confirmado

- ESP32-C3 Super Mini
- Nokia 5110 LCD
- Display na orientação correta
- Wi-Fi funcional
- Sincronização NTP funcional
- Fuso horário de Portugal continental
- Serial Monitor via USB CDC
- Arquitetura dos botões definida
- Arquitetura do alarme definida
- Arquitetura de alimentação definida

---

## Pinout

| GPIO | Função |
|---:|---|
| GPIO 0 | 🔵 Botão azul — MENU / Snooze +3 min |
| GPIO 1 | 🟡 Botão amarelo — UP / Snooze +5 min |
| GPIO 2 | 🔊 Buzzer |
| GPIO 3 | 🔴 Botão vermelho — OK / Stop Alarm |
| GPIO 4 | 🌞 LDR |
| GPIO 5 | 🔋 Medição da bateria |
| GPIO 6 | Nokia 5110 CLK |
| GPIO 7 | Nokia 5110 DIN |
| GPIO 8 | Nokia 5110 LIGHT |
| GPIO 10 | Nokia 5110 CE |
| GPIO 20 | Nokia 5110 RST |
| GPIO 21 | Nokia 5110 DC |

---

## Controlos

### Funcionamento normal

**🔵 Azul**
- MENU
- Navegação / voltar

**🟡 Amarelo**
- UP
- Navegação / aumentar valores

**🔴 Vermelho**
- OK
- Confirmar / selecionar

### Durante o alarme

**🔵 Azul**
- Snooze +3 minutos

**🟡 Amarelo**
- Snooze +5 minutos

**🔴 Vermelho**
- Desligar o alarme

Não será utilizado um interruptor dedicado para desligar o alarme.

---

## Interruptor físico DEKAD

O interruptor ON/OFF original da caixa será utilizado como:

**corte total da alimentação do SmartClock.**

Não será ligado a um GPIO.

```text
Bateria
   │
   ▼
Interruptor ON/OFF
   │
   ▼
Regulador 3.3 V
   │
   ▼
SmartClock
