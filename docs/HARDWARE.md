# Hardware

This document describes the hardware evidenced by the DEKAD V36.8.5 firmware and the supplied build photographs. Where the exact module variant or power arrangement has not yet been verified, it is deliberately left unspecified.

## Main architecture

The current V36.8.5 build is based on an **ATmega328P** microcontroller, not an ESP32-C3. The controller is integrated into the case of a repurposed twin-bell alarm clock.

The firmware identifies the following principal hardware:

- ATmega328P-based Arduino-compatible controller.
- BME280 pressure and temperature sensor.
- DS3231 real-time clock module.
- Nokia 5110 monochrome LCD, driven by the Adafruit PCD8544 library.
- Buzzer for the alarm.
- Three physical control buttons.
- Battery-voltage measurement input.

An LDR is visible in the supplied build photographs, but the V36.8.5 source does not define an LDR input or show it participating in the firmware. Its electrical connection and current role therefore remain unverified.

The DS3231 and BME280 communicate over the I²C bus. The LCD uses a separate, software-configured serial interface.

## Controller pin assignment

The following assignments are taken directly from the V36.8.5 source code.

| ATmega328P pin | Function |
|---|---|
| D2 | UP button |
| D3 | DOWN button |
| D4 | MENU button |
| D5 | Buzzer |
| D6 | LCD backlight control |
| D7 | DS3231 SQW/INT wake input |
| D8 | Nokia 5110 LCD reset |
| D9 | Nokia 5110 LCD data/command |
| D10 | Nokia 5110 LCD chip enable |
| D11 | Nokia 5110 LCD data input (DIN) |
| D13 | Nokia 5110 LCD clock (CLK) |
| A1 | Battery-voltage measurement |
| A4 / A5 | I²C SDA / SCL (ATmega328P hardware I²C) |

The firmware attempts to initialise the BME280 at I²C address **0x76**, then **0x77** if the first address is not detected.

## Sensors and timekeeping

### BME280

The firmware reads the BME280 directly over I²C and performs temperature and pressure compensation in software. The sensor is placed in forced mode for measurements and returned to sleep afterwards to reduce power consumption.

Pressure is compensated to sea-level pressure using an altitude setting of **80 metres** in the current source. This is an installation parameter, not a universal value.

### DS3231

The DS3231 provides timekeeping and alarm/wake functions. Its SQW/INT output is connected to D7 and is used as a wake source for the microcontroller.

The real-time clock is also used to timestamp pressure-history samples, allowing the firmware to retain meaningful 3-hour and 6-hour comparisons across the overnight sleep period.

## Display and controls

The Nokia 5110 LCD is driven by the Adafruit PCD8544 library and uses the pin assignments listed above. The firmware controls its backlight separately.

The three buttons are assigned to UP (D2), DOWN (D3) and MENU (D4). The buzzer is connected to D5.

## Power management

The firmware uses the ATmega328P power-down sleep mode. The DS3231 alarm interrupt and the physical buttons can wake the controller. The BME280 is placed in sleep mode between forced measurements.

The normal overnight sleep period is **00:00 to 06:00**. The device enters this sleep path while the RTC reports a time before 06:00 and the backlight is off. Battery voltage is sampled at **15-minute intervals while the main loop is active**.

The weather sensor is normally sampled every **20 minutes**. The firmware keeps 21 pressure-history entries, representing approximately seven hours at that sampling interval. A final measurement is taken before entering overnight sleep when a measurement has not already been recorded in that minute.

The exact battery chemistry, capacity, regulator part number, charging circuit and complete power-path wiring must be confirmed from the final hardware before they are specified here. The photographs show the physical assembly, but are not sufficient on their own to establish every electrical connection or rating.

## Build photographs

See the photographs in:

- [Construction](../images/construction/)
- [Hardware details](../images/hardware/)
- [Display and enclosure](../images/display/)

## Verification notes

Before treating this guide as a complete wiring reference, confirm:

1. The exact controller board variant and operating voltage.
2. The LDR wiring and whether it has any function in the current build.
3. The battery, charger and regulator topology, including component ratings.
4. The exact BME280 breakout-board variant and its detected I²C address.
5. The final physical wiring against the pin table above.

This guide records the current firmware-defined interface and the observed build. It does not replace a verified circuit schematic.
