# DEKAD – Weather Forecast Alarm Clock

**A standalone barometric weather-forecast alarm clock, built into a repurposed IKEA clock enclosure.**

DEKAD is a custom-built, low-power weather-forecast clock and functional alarm clock. Its name comes from the IKEA clock enclosure reused for the project: the original case gives the instrument its identity, while the electronics and firmware have been redesigned around an **Arduino Pro Mini (ATmega328P, 16 MHz)**, a **Nokia 5110 monochrome display**, a **DS3231 real-time clock (RTC)** and a **BME280 barometric pressure and temperature sensor**. The alarm uses the real-time clock for wake-up timing and a passive buzzer for audible alerts.

The current documented firmware release is **V36.8.5**.

<p align="center">
  <img src="images/presentation/DEKAD_PRODUCT_TRANSPARENT.png" width="420" alt="DEKAD finished product, transparent-background presentation image">
</p>

> **Hardware note:** The current V36.8.5 firmware targets an ATmega328P-based Arduino platform. This repository was previously named `SmartClock-ESP32-C3-DEKAD-Edition`; that name referred to an earlier development direction and does not describe the controller used by the current firmware.

## Project at a glance

- Barometric weather forecasting using an adapted Zambretti method.
- Three forecast categories: **SUNNY**, **CLOUDY** and **RAIN**.
- Separate 3-hour and 6-hour pressure-trend histories.
- Independent trend evaluation with hysteresis to reduce unnecessary changes between rising, steady and falling pressure.
- Seasonal thresholds for the steady-pressure classification.
- BME280 pressure and temperature sensing, with sea-level pressure compensation.
- DS3231 real-time clock with alarm/wake functionality.
- Automatic daylight saving time adjustment for mainland Portugal (summer/winter time).
- Configurable wake-up alarm with audible alert from the passive buzzer.
- Nokia 5110 monochrome LCD with dedicated weather icons.
- EEPROM-backed settings and low-power operation, including overnight sleep.

DEKAD is designed as a self-contained instrument. Firmware V36.8.5 does **not** use Wi-Fi, an Internet connection or a weather API to produce its forecasts.

## Offline by design

DEKAD is deliberately designed to forecast the weather without an Internet connection. This is a core design decision, not a missing feature.

The clock derives its forecast from atmospheric pressure measured by its own sensor and from the pressure trend recorded over time. It does not need Wi-Fi, a router, a cloud service or a third-party weather API.

This offline approach has several practical benefits:

- **Autonomy:** the instrument continues to operate when there is no network connection.
- **Resilience:** forecasts do not depend on remote servers, API availability, account access or changes to online services.
- **Privacy:** the clock does not need to send readings or device data to an external service.
- **Power efficiency:** avoiding network hardware and repeated wireless connections helps keep the design suitable for battery-powered operation.
- **A forecast derived on site:** the result is based on the pressure evolution measured by the instrument itself, rather than a downloaded forecast for a wider area.

DEKAD is not intended to replace professional meteorological services or numerical weather prediction. It is a standalone barometric instrument that interprets local pressure trends using an adapted Zambretti method. Its output is an indication of likely weather changes, not a guarantee of conditions at a particular place or time.

## How the forecast works

DEKAD evaluates changes in atmospheric pressure rather than retrieving a forecast from an online service. It calculates a Zambretti index from pressure and pressure tendency, then maps the result to one of three display categories.

The implementation has been adapted for this device. Among other changes, it maintains separate 3-hour and 6-hour histories, evaluates their trends independently, applies hysteresis to trend direction and uses season-dependent thresholds when pressure is classified as steady.

The display categories describe broad expected conditions; they are not direct measurements of cloud cover or rainfall. For example, **CLOUDY** does not mean that rain cannot occur.

The detailed formulas, decision rules and calibration rationale are documented in:

- [Algorithm](docs/ALGORITHM.md)
- [Calibration study](docs/CALIBRATION.md)

## Hardware

The current firmware is written for an **ATmega328P** microcontroller and uses a BME280 pressure and temperature sensor, a DS3231 real-time clock, a Nokia 5110 monochrome LCD, three control buttons and a passive piezo buzzer. The clock is powered by a rechargeable 3.7 V / 1200 mAh battery (103040 marking), with an HW-167 charging board and a voltage regulator. Battery voltage is measured at A1 through a divider made from **two 100 kΩ resistors**. The divider arrangement and battery-voltage measurement have been checked on the assembled device; the firmware applies the validated calibration and samples the battery every 15 minutes while active. The installed voltage regulator has been identified as an **HT7333-1 (3.3 V)**. The complete internal power routing is documented cautiously because the enclosure is closed.

### Battery life

The assembled DEKAD unit currently achieves **approximately 10 days of operation per full charge**, measured from a full charge until the battery is exhausted. This is an observed result from the existing 3.7 V / 1200 mAh (103040-marked) battery, not a guaranteed specification. Actual runtime may vary with battery condition, true cell capacity, component variation and usage.

### Component connections

The diagram below summarises the firmware-defined signal connections. The battery/charger area is illustrative only: it is not a verified power schematic. The LDR wiring has been physically disconnected and is not functional. The LCD backlight turns on for 10 seconds whenever any of the three buttons is pressed. The indicator LEDs on the controller and RTC boards were removed to reduce battery consumption.

<p align="center">
  <img src="images/hardware/DEKAD_V36_8_5_wiring.png" width="900" alt="DEKAD V36.8.5 visual wiring diagram">
</p>

The editable technical reference diagram is also available as an [SVG file](images/hardware/DEKAD_V36_8_5_wiring.svg).

### Hardware photographs

The component photographs document the actual controller and RTC module used in the build. The Pro Mini image and both DS3231 views are WebP files (their extensions match their image format).

<p align="center">
  <img src="images/hardware/DEKAD_ATMEGA328P_CONTROLLER.webp" width="320" alt="Arduino Pro Mini controller board with ATmega328P">
  <br><sub>Arduino Pro Mini — ATmega328P controller</sub>
</p>

<p align="center">
  <img src="images/hardware/DEKAD_DS3231_RTC_MODULE.webp" width="280" alt="DS3231 real-time clock module, component side">
  <img src="images/hardware/DEKAD_DS3231_RTC_BACK.webp" width="280" alt="DS3231 real-time clock module, battery side">
  <br><sub>DS3231 RTC module — component side and CR2032 battery side</sub>
</p>

See the [Hardware documentation](docs/HARDWARE.md) and [wiring overview](docs/WIRING.md) for the pin assignments and documentation limits. The completed battery measurement calibration for the assembled prototype is described in [Battery voltage measurement and calibration](docs/BATTERY_CALIBRATION.md).

## Display gallery

The main-screen photograph shows the DEKAD in its normal clock view: the current time, measured temperature, battery-level indicator and the weather icon for the current day. The three following photographs show the separate forecast page for sunny, rainy and cloudy conditions.

<table>
  <tr>
    <td align="center" width="50%">
      <img src="images/display/DEKAD_MAIN_SCREEN_STATUS.jpg" width="340" alt="DEKAD main screen showing the current time, temperature, battery level and current-day weather icon">
      <br><sub>Main screen — current time, temperature, battery level and today's weather</sub>
    </td>
    <td align="center" width="50%">
      <img src="images/display/DEKAD_SUN_FORECAST.jpg" width="260" alt="DEKAD sunny forecast display">
      <br><sub>Sunny forecast</sub>
    </td>
  </tr>
  <tr>
    <td align="center" width="50%">
      <img src="images/display/DEKAD_RAIN_FORECAST.jpg" width="260" alt="DEKAD rain forecast display">
      <br><sub>Rain forecast</sub>
    </td>
    <td align="center" width="50%">
      <img src="images/display/DEKAD_CLOUDY_FORECAST.jpg" width="260" alt="DEKAD cloudy forecast display">
      <br><sub>Cloudy forecast</sub>
    </td>
  </tr>
</table>

## Alarm clock

DEKAD is also a functional alarm clock. When the alarm is enabled, a small alarm-clock icon appears in the upper-right corner of the main LCD screen, beside the time. The DS3231 provides the alarm timing and wake-up signal, while the passive buzzer provides the audible alert.

When the alarm is enabled, the firmware also shifts the time display to the left (X=5 instead of X=12 when disabled) to reserve room for the alarm icon at the upper-right. The time and icon are laid out together to keep the top line visually balanced and centred. The photograph below shows the actual LCD appearance with the alarm enabled.

<p align="center">
  <img src="images/display/DEKAD_ALARM_ENABLED.jpg" width="260" alt="DEKAD Nokia 5110 display with the alarm enabled">
</p>

### Alarm operation during deep sleep

DEKAD retains its alarm functionality during overnight deep sleep. The DS3231 RTC continues to keep time independently and provides the wake-up signal at the programmed alarm time. This allows the ATmega328P to remain in low-power sleep mode overnight while still waking up to activate the audible alarm. Deep sleep therefore reduces power consumption without disabling the alarm-clock function.


### Automatic daylight saving time

The firmware automatically adjusts the DS3231 clock for daylight saving time in mainland Portugal. It advances the clock by one hour on the last Sunday of March and moves it back by one hour on the last Sunday of October. The adjustment is applied from 02:00 RTC time on the relevant Sunday.

The firmware records the year and month of the adjustment in EEPROM, preventing the same seasonal change from being applied more than once, including after a restart. The time-change check runs during normal operation and is also performed immediately after the device wakes from overnight deep sleep, before the alarm is checked. This keeps the alarm aligned with the corrected local time.


## Finished build — Steampunk edition

The photographs below show the completed DEKAD clock from the front and rear. The front view highlights the finished presentation; the rear view documents the external BME280 sensor.

<p align="center">
  <img src="images/construction/DEKAD_FINAL_STEAMPUNK.jpg" width="320" alt="Completed DEKAD clock, front view — Steampunk edition">
  <br><sub>Completed DEKAD — front view</sub>
</p>

<p align="center">
  <img src="images/construction/DEKAD_REAR_BME280.jpg" width="320" alt="Rear view of DEKAD showing the external BME280 sensor">
  <br><sub>Rear view — external BME280 sensor</sub>
</p>

### Steampunk decorative elements

The electronic board visible above the display and the other exposed components on the front are decorative elements. They are not part of the functional DEKAD circuitry and were added to create its Steampunk-inspired appearance. The external BME280 sensor, shown in the rear view, is functional and measures atmospheric pressure and temperature.

## Firmware

The V36.8.5 reference firmware source file is:

`firmware/DEKAD_V36_8_5_CALENDARIO_FIXO_DIA_21.ino`

This is the V36.8.5 reference source corresponding to the version installed and tested on the device. The release history and technical changes are recorded in [CHANGELOG.md](CHANGELOG.md).

## Project history and inspiration

DEKAD grew from the idea of adapting a traditional alarm clock into a compact weather instrument. The [Weather Forecast Arduino Clock by LenkaDesign](https://github.com/LenkaDesign/Weather-Forecast-Arduino-Clock) was an early conceptual inspiration. DEKAD has since developed into its own hardware and firmware implementation, with a substantially adapted pressure-trend and Zambretti forecasting approach. We are grateful to LenkaDesign for sharing the original project. See [Credits and acknowledgements](docs/CREDITS.md) for details.

## Repository layout

```text
DEKAD/
├── firmware/          # V36.8.5 reference firmware
├── docs/              # Hardware, wiring, algorithm, battery calibration, credits and dependencies
├── images/
│   ├── construction/  # Build and assembly photographs
│   ├── hardware/      # Components, hardware details and wiring diagram
│   ├── display/       # Main screen, forecast and alarm photographs
│   └── presentation/  # Product presentation image
└── data/
    └── era5/
        └── reanalysis-era5-single-levels-timeseries-sfc7hnce9mh.csv  # ERA5 hourly dataset (2015–2025)
```

## Current release status

**Firmware:** V36.8.5 (reference build)  
**Development status:** Working prototype; repository documentation and release review in progress.

The repository is being prepared for a complete technical release. It remains private while the firmware, photographs, documentation and licensing review are completed.

## Contributions and licensing

The original DEKAD project software and documentation in this repository are licensed under the **MIT License**. See the [LICENSE](LICENSE) file for the full licence text.

This licence applies to the original DEKAD material; it does not replace or relicense third-party libraries, tools or other works. Their respective copyright and licence terms continue to apply. Third-party dependencies and project inspiration are acknowledged in the relevant documentation. See [Credits and acknowledgements](docs/CREDITS.md) and the [software dependencies and licence inventory](docs/DEPENDENCIES.md).

---

*DEKAD — a traditional clock, re-engineered as a standalone barometric weather instrument.*
