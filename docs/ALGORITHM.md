# Forecast Algorithm — DEKAD V36.8.5

## Overview

DEKAD uses a locally calculated barometric forecast inspired by the Zambretti method. It does not retrieve forecasts from an online weather service. The firmware combines sea-level pressure with independently evaluated pressure tendencies over approximately three and six hours.

The result is reduced to three broad display states:

- `SUN` — favourable / settled
- `CLOUD` — changeable or unsettled
- `RAIN` — poorer conditions expected

These are forecast categories, not direct observations. A `CLOUD` result does not rule out showers or periods of rain.

## 1. Pressure input

The BME280 supplies the measured pressure. The firmware compensates the reading to sea-level pressure using the configured installation altitude before using it in the forecasting calculation.

The Zambretti calculation receives sea-level pressure in tenths of a hectopascal (`hPa × 10`). The integer representation avoids floating-point arithmetic in the index calculation.

## 2. Independent 3-hour and 6-hour histories

The firmware looks for historical pressure samples close to two target ages:

- 180 minutes (3 hours)
- 360 minutes (6 hours)

A sample is accepted when it is within ±30 minutes of the target age. The closest eligible sample is selected.

For each available window, the pressure tendency is:

`tendency = current sea-level pressure − historical sea-level pressure`

The stored/displayed tendency is expressed in tenths of hPa. A positive value means rising pressure; a negative value means falling pressure.

Each window maintains its own hysteresis state. The 3-hour direction does not overwrite the 6-hour direction, or vice versa. If a window has no suitable historical sample, its previous direction is retained and that window is not used as a newly measured trend. Both direction memories initialise to steady after a controller restart or reset.

The firmware stores 21 samples, normally collected every 20 minutes, giving approximately seven hours of pressure history. The history is held in RAM; it is not a persistent EEPROM record.

## 3. Trend-direction hysteresis

The direction thresholds are deliberately separated to avoid rapid switching around zero:

| Previous direction | Condition | New direction |
|---|---:|---|
| Steady | above +1.7 hPa | Rising |
| Steady | below −1.7 hPa | Falling |
| Steady | otherwise | Steady |
| Rising | below −1.7 hPa | Falling |
| Rising | +1.5 hPa or lower | Steady |
| Rising | otherwise | Rising |
| Falling | above +1.7 hPa | Rising |
| Falling | −1.5 hPa or higher | Steady |
| Falling | otherwise | Falling |

The entry threshold is ±1.7 hPa. Once a direction is established, the return-to-steady threshold is ±1.5 hPa. A direct reversal requires crossing the opposite ±1.7 hPa threshold.

This hysteresis changes the interpreted direction, not the numerical pressure tendency shown in the diagnostic display.

## 4. Zambretti index

The firmware calculates an integer Zambretti index from the interpreted pressure direction and current sea-level pressure. The pressure input is in tenths of hPa.

The equations implemented in V36.8.5 are:

| Direction | Integer expression for Z × 1000 |
|---|---|
| Falling | `127000 − 12 × pressureSL10` |
| Rising | `185000 − 16 × pressureSL10` |
| Steady | `144000 − 13 × pressureSL10` |

The result is rounded to the nearest integer and constrained to the range **Z1–Z32**.

These are the equations in the released firmware; they are documented here to make the implementation reproducible.

## 5. Mapping the index to forecast states

The mapping depends on the interpreted pressure direction.

### Falling pressure

| Zambretti index | State |
|---:|---|
| Z1–Z4 | SUN |
| Z5–Z6 | CLOUD |
| Z7–Z32 | RAIN |

### Rising pressure

| Zambretti index | State |
|---:|---|
| Z1–Z23 | SUN |
| Z24–Z30 | CLOUD |
| Z31–Z32 | RAIN |

### Steady pressure

For steady pressure, the threshold for `SUN` changes with the season. Values above the seasonal sunny threshold up to Z15 are classified as `CLOUD`; values above Z15 are classified as `RAIN`.

| Season | Calendar dates | Sunny threshold |
|---|---|---:|
| Winter | 21 December – 20 March | Z10 |
| Spring | 21 March – 20 June | Z12 |
| Summer | 21 June – 20 September | Z14 |
| Autumn | 21 September – 20 December | Z11 |

The seasonal calendar uses fixed dates on the 21st; it does not calculate astronomical equinoxes or solstices.

## 6. Why the seasonal thresholds were adapted

The seasonal steady-pressure thresholds were selected after comparing candidate settings against a ten-year historical weather dataset for the project's local calibration area. The intention was to adapt the steady-pressure branch to seasonal behaviour rather than assume that one fixed threshold performs equally well throughout the year.

The adopted settings are **Z10 / Z12 / Z14 / Z11** for winter, spring, summer and autumn respectively.

The calibration dataset, evaluation method, limitations and decision record are documented in [CALIBRATION.md](CALIBRATION.md). The historical dataset is a gridded reanalysis product and must not be described as a set of direct observations from the clock's exact location.

## 7. Today and tomorrow use different history priorities

The two forecast panels use the same current pressure but different trend-window priorities:

- **Today:** use the 3-hour trend when available; otherwise fall back to 6 hours.
- **Tomorrow:** use the 6-hour trend when available; otherwise fall back to 3 hours.

The two histories are evaluated independently. If neither window is available, the firmware retains the last valid forecast rather than generating a new result from missing trend data.

This distinction matters after the overnight sleep period: a 6-hour history may not yet be available when the device first wakes. The last pressure sample before sleep remains in RAM during power-down, and a new measurement is taken after waking.

## 8. INST confirmation

The firmware also tracks an inversion between the confirmed 3-hour and 6-hour directions. An inversion is present when one window is rising and the other is falling.

The `INST` confirmation counter advances only when both windows are valid and their confirmed directions oppose one another. It is reset if either window is unavailable or the inversion disappears. The counter is capped at three confirmations. Under the normal 20-minute measurement interval, the first and third confirmations are typically about 40 minutes apart.

The counter is reset when the device enters overnight sleep; an `INST` confirmation sequence is not carried through the sleep period. This is a confirmation condition used by the descriptive forecast logic; it does not replace the three main forecast states.

## 9. Design principles

The V36.8.5 implementation is built around the following choices:

- Use local pressure history rather than an Internet forecast service.
- Keep 3-hour and 6-hour trend memories independent.
- Apply hysteresis to reduce unstable direction changes.
- Use seasonal thresholds only in the steady-pressure branch.
- Keep the user-facing forecast to three broad categories.
- Preserve the last valid forecast when the required history is temporarily unavailable.

## Scope and limitations

A barometric forecast is an indication of likely changes, not a guarantee of the weather at a particular moment. Local showers, convective weather, exposure, sensor placement, pressure compensation and the quality/timing of historical samples can all affect agreement with observed conditions.

The algorithm description follows the DEKAD V36.8.5 source. It does not claim that the method has been scientifically validated for all locations or climates.
