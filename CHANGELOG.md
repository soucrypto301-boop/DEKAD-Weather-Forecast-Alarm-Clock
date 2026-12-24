# Changelog

All notable DEKAD firmware and documentation changes are recorded here.

This changelog distinguishes firmware releases from repository documentation updates. Documentation commits do not imply a change to the firmware installed on the clock.

## [V36.8.5] — 2026-11-13

Current reference firmware release, installed and tested on the DEKAD device.

### Forecast logic
- Retains the adapted Zambretti calculation and the three main forecast states: SOL, NUBL and CHUV.
- Uses separate 3-hour and 6-hour pressure histories, with independent rising/steady/falling hysteresis memories.
- Applies the V36.8.5 fixed-date seasonal calendar to the steady-pressure branch only:
  - Winter (21 December–20 March): Z10
  - Spring (21 March–20 June): Z12
  - Summer (21 June–20 September): Z14
  - Autumn (21 September–20 December): Z11
- Uses three-hour pressure tendency as the primary input for today's forecast, with six-hour fallback; tomorrow's forecast prioritises six hours, with three-hour fallback.
- Retains the last valid forecast when neither pressure-history window is available.
- Requires three consecutive valid evaluations of an opposing 3-hour/6-hour direction before confirming the INST description. The confirmation sequence is reset when either history is unavailable, the inversion disappears, or the device enters its overnight sleep routine.

### Sensor, history and power management
- Uses the BME280 in forced measurement mode and returns it to sleep between readings.
- Maintains a 21-entry meteorological history, corresponding to approximately seven hours at the normal 20-minute sampling interval.
- Uses a DS3231 real-time clock for timekeeping and wake scheduling.
- Enters ATmega328P power-down sleep during the overnight period, with normal wake scheduled for 06:00; the source's night condition is any time before 06:00.
- Samples battery voltage at 15-minute intervals while active.
- Keeps the three existing weather icons and the Nokia 5110 display interface.

### Source-level notes
- The source header identifies V36.8.5 as a meteorological revision over V36.8.2, retaining the V36.8.0 independent hysteresis design.
- The seasonal calendar uses fixed dates on the 21st, not astronomical season boundaries.
- The firmware does not use Wi-Fi, Internet connectivity or an online weather API.

## Documentation updates

### 2026-12-22
- Audited the published hardware and algorithm documentation against the V36.8.5 source file.
- Clarified the 21-entry / seven-hour pressure history and 20-minute sampling interval.
- Confirmed the independent 3-hour and 6-hour hysteresis memories initialise to steady after a reset.
- Corrected README links and references to documentation already present in the repository.
- Added this changelog. No firmware source or installed firmware was modified.


### 2026-12-24
- Added a dedicated battery-voltage measurement and calibration note for the assembled DEKAD prototype.
- Recorded the full-charge battery calibration as completed and accepted for the reference build; no firmware constants or source code were changed.
- Added reference build reproduction guidance and clarified which hardware settings must be reviewed when porting to another board.
- Linked the battery calibration note from the README and hardware documentation. No firmware source or installed firmware was modified.


### 2026-12-24
- Added the original ERA5 hourly single-levels CSV (2015–2025) under `data/era5/` to accompany the historical seasonal-threshold calibration study.
- Linked the dataset from `docs/CALIBRATION.md` and updated the README repository layout. No firmware source or installed firmware was modified.
