# DEKAD

**A barometric weather-forecast clock built around a classic DEKAD alarm-clock case.**

DEKAD is a custom-built, low-power weather-forecast clock that combines a traditional barometric forecasting approach with modern embedded electronics. It reworks an original clock enclosure into a standalone instrument with a Nokia 5110 display, real-time clock and environmental pressure sensing.

The current documented firmware release is **V36.8.5**.

> **Hardware note:** The current V36.8.5 firmware targets an ATmega328P-based Arduino platform. This repository was previously named `SmartClock-ESP32-C3-DEKAD-Edition`; that name referred to an earlier development direction and does not describe the controller used by the current firmware.

## Project at a glance

- Barometric weather forecasting using an adapted Zambretti method.
- Three forecast categories: **SUNNY**, **CLOUDY** and **RAIN**.
- Separate 3-hour and 6-hour pressure-trend histories.
- Independent trend evaluation with hysteresis to reduce unnecessary changes between rising, steady and falling pressure.
- Seasonal thresholds for the steady-pressure classification.
- BME280 pressure and temperature sensing, with sea-level pressure compensation.
- DS3231 real-time clock.
- Nokia 5110 monochrome LCD with dedicated weather icons.
- EEPROM-backed settings and low-power operation, including overnight sleep.

DEKAD is designed as a self-contained instrument. Firmware V36.8.5 does **not** use Wi-Fi, an Internet connection or a weather API to produce its forecasts.

## How the forecast works

DEKAD evaluates changes in atmospheric pressure rather than retrieving a forecast from an online service. It calculates a Zambretti index from pressure and pressure tendency, then maps the result to one of three display categories.

The implementation has been adapted for this device. Among other changes, it maintains separate 3-hour and 6-hour histories, evaluates their trends independently, applies hysteresis to trend direction and uses season-dependent thresholds when pressure is classified as steady.

The display categories describe broad expected conditions; they are not direct measurements of cloud cover or rainfall. For example, **CLOUDY** does not mean that rain cannot occur.

The detailed formulas, decision rules and calibration rationale will be documented in:

- [Algorithm](docs/ALGORITHM.md)
- [Calibration study](docs/CALIBRATION.md)

These documents will be added after their calculations and source material have been checked.

## Hardware

The current firmware is written for an **ATmega328P** microcontroller and uses the following principal modules:

- BME280 environmental sensor (pressure and temperature).
- DS3231 real-time clock.
- Nokia 5110 LCD.
- Battery-powered supply and supporting control circuitry.

The project has evolved through several hardware and firmware iterations. The hardware guide will record the confirmed components, wiring and power arrangement for the V36.8.5 build.

See [Hardware documentation](docs/HARDWARE.md) (under preparation).

## Firmware

The official firmware file for this release is:

`firmware/DEKAD_V36_8_5_CALENDARIO_FIXO_DIA_21_2.ino`

The source is intended to be published unchanged from the version installed and tested on the device. Any later changes will be identified in the changelog and released as a new version.

## Project history and inspiration

DEKAD grew from the idea of adapting a traditional alarm clock into a compact weather instrument. The [Weather Forecast Arduino Clock by LenkaDesign](https://github.com/LenkaDesign/Weather-Forecast-Arduino-Clock) was an early conceptual inspiration. DEKAD has since developed into its own hardware and firmware implementation, with a substantially adapted pressure-trend and Zambretti forecasting approach. We are grateful to LenkaDesign for sharing the original project. See [Credits and acknowledgements](docs/CREDITS.md) for details.

Further background and acknowledgements are recorded in [Project history](docs/HISTORY.md) and [Credits](docs/CREDITS.md).

## Repository layout

```text
DEKAD/
├── firmware/          # Released firmware
├── docs/              # Hardware, algorithm and project documentation
├── images/
│   ├── construction/  # Build and assembly photographs
│   ├── hardware/      # Components and hardware details
│   └── display/       # Display and interface photographs
└── data/
    └── era5/          # Supporting climate data, where redistribution is appropriate
```

## Current release status

**Firmware:** V36.8.5  
**Development status:** Working prototype; documentation and release packaging in progress.

The repository is being prepared for a complete technical release. Until the documentation and licensing review are complete, the repository remains private.

## Contributions and licensing

The project documentation, third-party components and software dependencies are being reviewed before a repository licence is selected. Until a licence file is added, no permission to reuse, modify or redistribute this project should be assumed.

Third-party libraries and original project inspiration will be acknowledged in the relevant documentation.

---

*DEKAD — a traditional clock, re-engineered as a standalone barometric weather instrument.*
