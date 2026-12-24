# Software dependencies and licence inventory

## Scope

This inventory is based on the committed **DEKAD V36.8.5** firmware source:

`firmware/DEKAD_V36_8_5_CALENDARIO_FIXO_DIA_21.ino`

The source was inspected for its direct includes. The supplied verbose build log confirms the target configuration, compiler package and Arduino library versions listed below. The Arduino IDE and CLI versions were confirmed separately from the IDE information dialog. The avr-libc version was identified from the `avr/include/avr/version.h` header in the supplied AVR package archive. The firmware does not include or call the Adafruit BME280 library: BME280 register access and Bosch compensation are implemented directly in the DEKAD sketch.

## Reference development and build environment

The supplied verbose Arduino IDE build log identifies this successful compilation:

| Setting | Confirmed value | Evidence |
|---|---|---|
| Arduino IDE | 2.3.10 | Arduino IDE information dialog |
| Arduino CLI | 1.5.1 | Arduino IDE information dialog |
| Board package | Arduino AVR Boards 1.8.8 | Verbose build log |
| Board selection | Arduino Pro or Pro Mini | Verbose build log |
| MCU | ATmega328P | Verbose build log |
| Clock | 16 MHz | Verbose build log |
| Build target | `atmega328p`, `ARDUINO_AVR_PRO` | Verbose build log |
| AVR compiler package | avr-gcc 7.3.0-atmel3.6.1-arduino7 | Verbose build log |
| avr-libc | 2.0.0 | `avr/include/avr/version.h` in supplied AVR package archive |
| Flash result | 28,390 bytes (92% of 30,720 bytes) | Verbose build log |
| SRAM result | 1,284 bytes (62% of 2,048 bytes); 764 bytes remaining | Verbose build log |

The IDE/CLI information dialog and AVR package archive supplement the build log; they are separate evidence for the development environment. This records the supplied environment and successful compilation. It does not prove that the same versions were used for an earlier historical upload to the device.

## Reproducing the reference build

The reference build recorded above targets an **Arduino Pro or Pro Mini with ATmega328P at 16 MHz**. The supply voltage is not specified here as a universal firmware requirement: it depends on the selected board and circuit. When porting the sketch, review the clock selection, ADC reference, input limits and battery-divider calibration.

To reproduce the reference build in Arduino IDE:

1. Install Arduino IDE **2.3.10**.
2. In Boards Manager, install **Arduino AVR Boards 1.8.8**.
3. Select **Arduino Pro or Pro Mini** as the board.
4. Select the **ATmega328P, 16 MHz** processor option only if this matches the exact target board's documented configuration. For a different board or voltage/clock variant, select its supported configuration instead; do not copy this selection blindly.
5. Install the library versions listed in the dependency table: Adafruit PCD8544 2.0.3, Adafruit GFX 1.12.6, Adafruit BusIO 1.17.4 and RTClib 2.1.4.
6. Open and compile the committed V36.8.5 sketch. Compare the resulting Flash and SRAM report with the recorded reference values above.

The documented reference result was **28,390 bytes Flash (92% of 30,720)** and **1,284 bytes SRAM (62% of 2,048)**. These are historical results from the supplied verbose build log, not a fresh build performed as part of this documentation update.

The original verbose build log and AVR package archive are not currently committed in this repository. Therefore the table above is an evidence-based record, but a third party cannot independently verify every toolchain detail from repository contents alone. Preserve the original log and package/version evidence with a future release artefact if available.

## Direct and transitive dependencies

| Component | Role in DEKAD | Version evidence | Licence identified | Notes |
|---|---|---|---|---|
| Adafruit PCD8544 Nokia 5110 LCD library | Nokia 5110 display driver | 2.0.3 — confirmed by build log | BSD 3-Clause | Directly included as `Adafruit_PCD8544.h`. |
| Adafruit GFX Library | Graphics primitives used by the display driver | 1.12.6 — confirmed by build log | BSD 2-Clause | Dependency of the PCD8544 library. |
| Adafruit BusIO | Hardware bus abstraction | 1.17.4 — confirmed by build log | MIT | Dependency of PCD8544 and RTClib. |
| Adafruit RTClib | DS3231 real-time clock interface | 2.1.4 — confirmed by build log | MIT | Directly included as `RTClib.h`. |
| Arduino AVR core / Arduino AVR Boards | Arduino API and ATmega328P platform support, including `Arduino.h`, `Wire.h`, `EEPROM.h` and AVR sleep support | Arduino AVR Boards 1.8.8 — confirmed by build log | Core distribution includes components with different licence notices; check the exact release and bundled notices | The selected board is Arduino Pro or Pro Mini, ATmega328P, 16 MHz. |
| AVR GCC toolchain | C/C++ compiler and AVR build tools | 7.3.0-atmel3.6.1-arduino7 — confirmed by build log | Toolchain distribution includes upstream licence notices | Compiler package version is recorded; individual bundled component versions may differ. |
| avr-libc | AVR C library and runtime headers | 2.0.0 — identified from supplied package header | Multiple licence and notice terms apply; consult the installed release | Version identified from `avr/include/avr/version.h` in the supplied AVR package archive. |

Upstream project and licence references:

- [Adafruit PCD8544 library](https://github.com/adafruit/Adafruit-PCD8544-Nokia-5110-LCD-library) — [BSD licence](https://github.com/adafruit/Adafruit-PCD8544-Nokia-5110-LCD-library/blob/master/license.txt)
- [Adafruit GFX Library](https://github.com/adafruit/Adafruit-GFX-Library) — [BSD licence](https://github.com/adafruit/Adafruit-GFX-Library/blob/master/license.txt)
- [Adafruit BusIO](https://github.com/adafruit/Adafruit_BusIO) — [MIT licence](https://github.com/adafruit/Adafruit_BusIO/blob/master/LICENSE)
- [Adafruit RTClib](https://github.com/adafruit/RTClib) — [MIT licence](https://github.com/adafruit/RTClib/blob/master/license.txt)
- [Arduino AVR core](https://github.com/arduino/ArduinoCore-avr) — see the licence and third-party notices distributed with Arduino AVR Boards 1.8.8.
- [AVR Libc](https://www.nongnu.org/avr-libc/) — consult the licence and notices for the installed release.

## Built-in platform headers

The sketch also includes `Arduino.h`, `Wire.h`, `EEPROM.h`, `avr/pgmspace.h` and `avr/sleep.h`. These are supplied by the selected Arduino AVR platform/toolchain, rather than being separate user-installed Arduino libraries.

## Compliance notes

- The BSD and MIT licences are permissive, but their copyright and licence notices must be retained when redistributing the relevant library source; binary redistribution also requires the applicable notices in accompanying documentation/materials.
- No third-party library source files are currently vendored in this repository. The firmware includes the libraries by header and expects users to install the dependencies in their Arduino environment.
- The supplied evidence records the Arduino IDE 2.3.10, Arduino CLI 1.5.1, Arduino AVR Boards 1.8.8, AVR GCC compiler package, avr-libc 2.0.0 and Adafruit library versions for this reference development/build environment.
- The Arduino platform licence position must be checked against the exact selected core release and the actual form of distribution. Arduino's own guidance explains that the core and linked libraries are part of the software licensing review: [Licensing for products based on Arduino](https://support.arduino.cc/hc/en-us/articles/4415094490770-Licensing-for-products-based-on-Arduino).
- This inventory is a technical compliance aid, not legal advice. It does not choose a licence for DEKAD itself.

## Release checklist

Before publishing a reproducible firmware release:

1. Preserve the verbose build log or a machine-readable build manifest alongside the release.
2. Preserve the relevant upstream licence and copyright notices in a third-party notices file if distributing source or binaries.
3. Recheck this inventory whenever a library, platform package or toolchain version changes.
4. Review [battery voltage measurement and calibration](BATTERY_CALIBRATION.md) for the board-specific ADC reference and divider assumptions before adapting the firmware.
