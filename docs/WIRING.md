# Wiring overview — DEKAD V36.8.5

![DEKAD V36.8.5 component connection overview](../images/hardware/DEKAD_V36_8_5_WIRING.jpg)

This document cross-checks the README wiring diagram against the V36.8.5 firmware. The image is a component-connection overview, **not** a complete or fully firmware-verified electrical schematic. In particular, it omits two signal connections that are defined and used by the firmware: the LCD backlight control on D6 and the DS3231 SQW/INT wake signal on D7. Do not use the image alone as a wiring instruction.

## Controller pinout defined by the firmware

| ATmega328P pin | Connected function |
|---|---|
| D2 | UP button |
| D3 | DOWN button |
| D4 | MENU button |
| D5 | Passive buzzer signal |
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
- **DS3231:** I²C on A4/A5; the firmware also assigns its SQW/INT wake signal to D7. This D7 connection is not shown in the README diagram.
- **Nokia 5110:** RESET D8, D/C D9, CE D10, DIN D11, CLK D13, and backlight control D6. The D6 backlight-control connection is not shown in the README diagram.
- **Buttons:** UP D2, DOWN D3, MENU D4.
- **Buzzer:** passive buzzer signal D5.
- **Battery measurement:** the README diagram shows a 1:2 divider made from two 100 kΩ resistors, with the midpoint connected to A1. This agrees with the documented assembled-device arrangement and firmware input. The diagram is illustrative and does not establish the complete battery/charger power routing.
- **LDR:** shown connected to A0 in the README diagram and described there as physically retained but unused. The current V36.8.5 firmware does not define or read an LDR input; A0 is therefore not a firmware-controlled signal.

## Comparison with the README diagram

The diagram and firmware agree on the following signal assignments: D2, D3, D4, D5, D8, D9, D10, D11, D13, A1, A4 and A5. The two 100 kΩ battery-divider values and A1 midpoint shown in the diagram also agree with the documented build.

The diagram is **incomplete** relative to the firmware because it does not show:
1. **D6 → Nokia 5110 backlight control.**
2. **D7 → DS3231 SQW/INT wake signal.**

The diagram additionally shows the LDR on A0, but that is a physically retained, firmware-unused connection; it is not part of the current firmware pin map.

## Electrical details not fully established by the diagram

The image is not a verified complete power schematic. Do not infer from it alone the exact power routing, protection circuitry, regulator implementation or supply requirements of every module. Confirm these details on the assembled hardware before using the drawing for electrical modifications.

