# Software dependencies and licence inventory

## Scope

This inventory is based on the committed **DEKAD V36.8.5** firmware source:

`firmware/DEKAD_V36_8_5_CALENDARIO_FIXO_DIA_21.ino`

The source was inspected for its direct includes and the Arduino library metadata was checked against the upstream projects. The firmware does not include or call the Adafruit BME280 library: BME280 register access and Bosch compensation are implemented directly in the DEKAD sketch.

## Direct and transitive dependencies

| Component | Role in DEKAD | Version evidence | Licence identified | Notes |
|---|---|---|---|---|
| Adafruit PCD8544 Nokia 5110 LCD library | Nokia 5110 display driver | 2.0.3 in upstream `library.properties`; this matches the version previously used for the DEKAD build | BSD 3-Clause | Directly included as `Adafruit_PCD8544.h`. |
| Adafruit GFX Library | Graphics primitives used by the display driver | Exact installed version not recorded in the repository | BSD 3-Clause | Declared dependency of the PCD8544 library. |
| Adafruit BusIO | Hardware bus abstraction | Upstream metadata inspected; exact installed version not recorded | MIT | Declared dependency by PCD8544 and RTClib. |
| Adafruit RTClib | DS3231 real-time clock interface | 2.1.4, as recorded for the DEKAD development environment and confirmed by upstream metadata | MIT | Directly included as `RTClib.h`. |
| Arduino AVR core | Arduino API and ATmega328P platform support, including `Arduino.h`, `Wire.h`, `EEPROM.h` and AVR sleep support | Exact installed core/platform version not recorded in this repository | Arduino core contains components under LGPL/GPL and other notices; check the exact core release and its bundled notices | The selected board package and version must be captured from the actual build environment before a reproducible release. |
| AVR toolchain / avr-libc | Compiler, C/C++ runtime and AVR headers | Exact versions not recorded | Multiple upstream licences/notices apply | Build-toolchain inventory remains to be pinned to the actual build. |

Upstream project and licence references:

- [Adafruit PCD8544 library](https://github.com/adafruit/Adafruit-PCD8544-Nokia-5110-LCD-library) — [BSD licence](https://github.com/adafruit/Adafruit-PCD8544-Nokia-5110-LCD-library/blob/master/license.txt)
- [Adafruit GFX Library](https://github.com/adafruit/Adafruit-GFX-Library) — [BSD licence](https://github.com/adafruit/Adafruit-GFX-Library/blob/master/license.txt)
- [Adafruit BusIO](https://github.com/adafruit/Adafruit_BusIO) — [MIT licence](https://github.com/adafruit/Adafruit_BusIO/blob/master/LICENSE)
- [Adafruit RTClib](https://github.com/adafruit/RTClib) — [MIT licence](https://github.com/adafruit/RTClib/blob/master/license.txt)
- [Arduino AVR core](https://github.com/arduino/ArduinoCore-avr) — see the licence and third-party notices distributed with the exact core release.

## Built-in platform headers

The sketch also includes `Arduino.h`, `Wire.h`, `EEPROM.h`, `avr/pgmspace.h` and `avr/sleep.h`. These are supplied by the selected Arduino AVR platform/toolchain, rather than being separate user-installed Arduino libraries.

## Compliance notes

- The BSD and MIT licences are permissive, but their copyright and licence notices must be retained when redistributing the relevant library source; binary redistribution also requires the applicable notices in accompanying documentation/materials.
- No third-party library source files are currently vendored in this repository. The firmware includes the libraries by header and expects users to install the dependencies in their Arduino environment.
- The exact Adafruit GFX, Adafruit BusIO, Arduino AVR core and AVR toolchain versions used for the reference build are not pinned in the repository. This prevents a fully reproducible dependency manifest at present.
- The Arduino platform licence position must be checked against the exact selected core release and the actual form of distribution. Arduino's own guidance explains that the core and linked libraries are part of the software licensing review: [Licensing for products based on Arduino](https://support.arduino.cc/hc/en-us/articles/4415094490770-Licensing-for-products-based-on-Arduino).
- This inventory is a technical compliance aid, not legal advice. It does not choose a licence for DEKAD itself.

## Release checklist

Before publishing a reproducible firmware release:

1. Record the exact Arduino board package/core version and selected board/clock configuration.
2. Record the exact installed versions of Adafruit GFX and Adafruit BusIO.
3. Record the AVR compiler and avr-libc versions from the build environment.
4. Preserve the relevant upstream licence and copyright notices in a third-party notices file if distributing source or binaries.
5. Recheck this inventory whenever a library, platform package or toolchain version changes.
