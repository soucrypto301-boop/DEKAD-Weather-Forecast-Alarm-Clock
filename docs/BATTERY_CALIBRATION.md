# DEKAD V36.8.5 — Battery voltage measurement and calibration

## Purpose and scope

This note documents the battery-voltage measurement circuit and the conversion currently present in the reference V36.8.5 firmware. It is intended to make the calibration reproducible and to identify the hardware-specific values that must be checked when porting the code.

**This document does not change or replace the stable V36.8.5 firmware.** The constants described below are the values currently committed in the sketch.

## Assembled-device measurement arrangement

- Battery measurement input: **A1**.
- Divider: **two 100 kΩ resistors** in a 1:2 arrangement.
- Recorded reference observation (22 December 2026): battery terminal voltage approximately **4.18 V**, with approximately **2.09 V** at the A1 divider midpoint.
- The observed midpoint is consistent with a 1:2 divider: the ADC input voltage is approximately half the battery terminal voltage.

These are recorded measurements from the assembled DEKAD, not guaranteed values for another board, battery, resistor tolerance or wiring arrangement.

## Conversion currently in firmware V36.8.5

The function `lerBateria()` averages 16 ADC readings and applies:

```cpp
uint32_t media = soma / 16UL;
uint32_t mv = (media * 5056UL) / 1023UL;
mv = (mv * 979UL + 500UL) / 1000UL;
if (mv > 4200U) mv = 4200U;
```

The corresponding definitions are:

- `BATTERY_PIN A1`
- `BATTERY_CAL_NUM 979UL`
- `BATTERY_CAL_DEN 1000UL`
- `BATTERY_MAX_MV 4200U`
- `BATTERY_FACTOR 1.532` (defined in the source but not used by `lerBateria()`).

The 5056 mV multiplier is the full-scale value assumed by the current integer conversion. The 979/1000 correction is a further 2.1% reduction, introduced after an earlier reading of approximately 4.29 V against a 4.20 V reference. The 4,200 mV clamp prevents the displayed result from exceeding 4.20 V.

## Important calibration limitation

The sketch does not explicitly call `analogReference()`. On an ATmega328P, the ADC reference therefore depends on the board's hardware/reference configuration and the selected Arduino core defaults. The constant 5056 mV must not be interpreted as proof of the actual ADC reference voltage.

For the recorded 1:2 divider, the correct conversion depends on:
1. the actual ADC reference voltage at the target board;
2. the actual divider ratio, including resistor tolerances;
3. any external AREF or board-specific ADC configuration;
4. the measured battery voltage used as the calibration reference.

The prototype's 16 MHz clock was validated separately against the DS3231 RTC. Clock validation does not establish ADC-reference accuracy.

## Recommended validation procedure for a hardware build

1. Measure the battery terminal voltage with a calibrated multimeter.
2. Measure the divider midpoint at A1 with the same meter.
3. Record the raw ADC average from the target board (without changing the stable release firmware; use a separate temporary diagnostic sketch if needed).
4. Confirm the configured ADC reference from the board schematic and measure it where practical.
5. Calculate the divider ratio from the measured battery and midpoint voltages.
6. Compare the firmware's displayed millivolts with the multimeter reading at more than one battery voltage, not only at full charge.
7. Only then derive or change calibration constants for that specific hardware.

Do not assume that the current 5056/1023 conversion is portable to another microcontroller or board. A port must review the ADC resolution, ADC reference, input range, divider ratio and calibration.

## Release status

The recorded 4.18 V / 2.09 V observation supports the physical 1:2 divider arrangement. It does **not**, by itself, prove that the current firmware conversion is correctly calibrated across the battery range because the corresponding raw ADC average and actual ADC reference were not recorded alongside that observation.

The current V36.8.5 source is retained unchanged. Treat the ADC conversion as a hardware-specific calibration item to verify before adapting the firmware or claiming measurement accuracy.
