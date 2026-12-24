# DEKAD V36.8.5 — Battery voltage measurement and calibration

## Purpose and scope

This note documents the battery-voltage measurement circuit and the conversion currently present in the reference V36.8.5 firmware. It is intended to make the calibration reproducible and to identify the hardware-specific values that must be checked when porting the code.

**This document does not change or replace the stable V36.8.5 firmware.** The constants described below are the values currently committed in the sketch.

## Assembled-device measurement arrangement

- Battery measurement input: **A1**.
- Divider: **two 100 kΩ resistors** in a 1:2 arrangement.
- Recorded reference observation (22 December 2026): battery terminal voltage approximately **4.18 V**, with approximately **2.09 V** at the A1 divider midpoint.
- The observed midpoint is consistent with a 1:2 divider: the ADC input voltage is approximately half the battery terminal voltage.

These are recorded measurements from the assembled DEKAD. The battery was fully charged during the calibration procedure, and the battery-voltage measurement was calibrated on the assembled prototype. The project treats this calibration as completed and valid for this DEKAD build. Values are not automatically transferable to another board, battery, resistor tolerance or wiring arrangement.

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

## Calibration status

The battery-voltage measurement was calibrated on the assembled DEKAD with the battery fully charged. The project accepts this calibration as valid for the reference prototype, and no further calibration work is currently pending for V36.8.5.

The conversion remains hardware-specific. When adapting the firmware to another microcontroller or board, review the ADC resolution, ADC reference, input range, divider ratio and calibration for that target. The prototype's 16 MHz clock was validated separately against the DS3231 RTC; clock validation and ADC calibration are separate checks.

## Release status

The recorded 4.18 V / 2.09 V observation supports the physical 1:2 divider arrangement. The full-charge calibration was completed and accepted for the assembled DEKAD prototype. The current V36.8.5 source is retained unchanged; this documentation records the completed calibration and the limits that apply when porting to different hardware.
