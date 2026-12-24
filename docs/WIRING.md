# DEKAD – Weather Forecast Alarm Clock | Wiring overview — V36.8.5

![DEKAD V36.8.5 visual wiring overview](../images/hardware/DEKAD_V36_8_5_wiring.png)

The detailed technical reference is available as the [V36.8.5 wiring SVG](../images/hardware/DEKAD_V36_8_5_wiring.svg).

This document presents the technical wiring diagram for the DEKAD V36.8.5 build and cross-checks it against the firmware. It is a signal-connection diagram, **not** a complete power schematic. D6 controls the LCD backlight, which turns on for 10 seconds whenever any of the three buttons is pressed. D7 carries the DS3231 SQW/INT wake signal. Do not use the image alone as a complete wiring or power-distribution instruction.

The former raster diagram `DEKAD_V36_8_5_WIRING.jpg` contained outdated connections and has been removed. Use the PNG above for the visual overview and the SVG link for the maintained technical signal diagram.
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
- **DS3231:** I²C on A4/A5; its SQW/INT wake signal is connected to D7 and wakes the controller.
- **Nokia 5110:** RESET D8, D/C D9, CE D10, DIN D11, CLK D13, and backlight control D6. The backlight turns on for 10 seconds after any button press.
- **Buttons:** UP D2, DOWN D3, MENU D4.
- **Buzzer:** passive buzzer signal D5.
- **Battery measurement:** the component-connection diagram identifies the battery-voltage input at A1. The assembled device uses a 1:2 divider made from two 100 kΩ resistors, with the midpoint connected to A1. This agrees with the documented assembled-device arrangement and firmware input. The diagram is illustrative and does not establish the complete battery/charger power routing.
- **LDR:** its wiring has been physically disconnected. Although the LDR/component may remain visible in photographs or older drawings, it is not electrically connected or functional. The current firmware does not define or read an LDR input; A0 is not used for LDR sensing.

## Diagram reference

The README presents the visual PNG, while this document links to the technical SVG. Both represent the V36.8.5 connection documentation; the SVG is the maintained technical signal reference. The pin assignments are cross-checked against the firmware.

## Electrical details not fully established by the diagram

The diagrams are not verified complete power schematics. The installed regulator is identified as HT7333-1 (3.3 V), but the drawings do not establish the complete power routing, protection circuitry or supply requirements of every module. Confirm these details on the assembled hardware before using the drawings for electrical modifications.

The reference ATmega328P prototype was tested at 16 MHz. Supply voltage is intentionally not specified as a universal requirement: users porting the firmware to another processor or board must select a compatible supply and clock configuration. The ADC reference, divider ratio and battery-voltage calibration must also be reviewed for the target hardware.

