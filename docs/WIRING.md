# Wiring overview — DEKAD V36.8.5

![DEKAD V36.8.5 firmware-defined wiring overview](../images/hardware/DEKAD_V36_8_5_wiring.svg)

This drawing documents the signal assignments found in the V36.8.5 firmware. It is **not** a complete electrical schematic and must not be used to infer power-rail voltages or battery/charger wiring.

## Controller pinout

| ATmega328P pin | Connected function |
|---|---|
| D2 | UP button |
| D3 | DOWN button |
| D4 | MENU button |
| D5 | Buzzer signal |
| D6 | Nokia 5110 backlight control |
| D7 | DS3231 SQW/INT wake signal |
| D8 | Nokia 5110 RESET |
| D9 | Nokia 5110 D/C |
| D10 | Nokia 5110 CE |
| D11 | Nokia 5110 DIN |
| D13 | Nokia 5110 CLK |
| A1 | Battery-voltage measurement input |
| A4 | I²C SDA — BME280 and DS3231 |
| A5 | I²C SCL — BME280 and DS3231 |

## Module connections

- **BME280:** I²C on A4/A5. The firmware attempts address 0x76 and then 0x77.
- **DS3231:** I²C on A4/A5; SQW/INT to D7.
- **Nokia 5110:** RESET D8, D/C D9, CE D10, DIN D11, CLK D13, backlight control D6.
- **Buttons:** UP D2, DOWN D3, MENU D4.
- **Buzzer:** signal D5.
- **Battery measurement:** divider output to A1.

## Items deliberately not specified

The source does not establish the complete power wiring. The following must be checked on the actual assembled clock before a full circuit schematic can be issued:

1. Battery chemistry, cell configuration and nominal voltage.
2. Charger/protection-board model and wiring.
3. Regulator model, input/output voltage and current capability.
4. Battery divider resistor values and exact connection.
5. Ground distribution and supply voltage used by each module.
6. LDR connection. An LDR is visible in the build photographs, but no LDR input is defined in the current V36.8.5 source.

Do not connect modules based on assumed supply voltages. Verify the board labels and measure the rails before powering the assembly.
