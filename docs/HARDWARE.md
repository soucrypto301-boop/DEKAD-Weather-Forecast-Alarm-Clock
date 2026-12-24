# DEKAD – Weather Forecast Alarm Clock | Hardware

This document describes the hardware evidenced by the DEKAD V36.8.5 firmware and the supplied build photographs. Where the exact module variant or power arrangement has not yet been verified, it is deliberately left unspecified.

## Main architecture

The current V36.8.5 reference build is based on an **ATmega328P** microcontroller, configured and tested at **16 MHz**. The controller is integrated into the case of a repurposed twin-bell alarm clock. The prototype's supply arrangement is specific to this build; this documentation does not prescribe a universal supply voltage for firmware reuse on other boards or microcontrollers.

The firmware identifies the following principal hardware:

- ATmega328P-based Arduino-compatible controller.
- BME280 pressure and temperature sensor.
- DS3231 real-time clock module.
- Nokia 5110 monochrome LCD, driven by the Adafruit PCD8544 library.
- Passive piezoelectric buzzer for audible alarms and alerts.
- Three physical control buttons.
- Battery-voltage measurement input.
- Rechargeable battery and charging module.

The LDR wiring has been physically disconnected. The LDR may remain visible in photographs or as a physical component, but it is not electrically connected and is not functional.

The indicator LEDs on both the Arduino-compatible controller board and the DS3231 RTC module were also removed as a battery-saving measure, avoiding their continuous indicator-light consumption.

The DS3231 and BME280 communicate over the I²C bus. The LCD uses a separate, software-configured serial interface.

## Component photographs

The following photographs show the actual controller and DS3231 RTC module used in the documented build. The RTC is shown from both sides; the rear view includes the CR2032 battery. The files are stored as WebP and use the `.webp` extension.

<figure>
  <img src="../images/hardware/DEKAD_ATMEGA328P_CONTROLLER.webp" alt="Arduino Pro Mini controller board with ATmega328P" width="48%">
  <figcaption>Arduino Pro Mini — ATmega328P controller.</figcaption>
</figure>

<figure>
  <img src="../images/hardware/DEKAD_DS3231_RTC_MODULE.webp" alt="DS3231 real-time clock module, component side" width="48%">
  <img src="../images/hardware/DEKAD_DS3231_RTC_BACK.webp" alt="DS3231 real-time clock module, CR2032 battery side" width="48%">
  <figcaption>DS3231 RTC module — component side and CR2032 battery side.</figcaption>
</figure>

## Controller pin assignment

The following assignments are taken directly from the V36.8.5 source code.

| ATmega328P pin | Function |
|---|---|
| D2 | UP button |
| D3 | DOWN button |
| D4 | MENU button |
| D5 | Passive buzzer drive |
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

### Clock and platform adaptation

The reference prototype uses an ATmega328P at **16 MHz**. This clock setting was validated on the assembled device by comparing firmware timing against the DS3231 RTC. When adapting the firmware to another board or microcontroller, select a supported clock configuration for that target and review all timing-dependent code. The supply voltage is a property of the chosen board and circuit, not a universal firmware requirement.

## Sensors and timekeeping

### BME280

The firmware reads the BME280 directly over I²C and performs temperature and pressure compensation in software. The sensor is placed in forced mode for measurements and returned to sleep afterwards to reduce power consumption.

Pressure is compensated to sea-level pressure using an altitude setting of **80 metres** in the current source. This is an installation parameter, not a universal value.

### DS3231

The DS3231 provides timekeeping and alarm/wake functions. Its SQW/INT output is connected to D7 and is used as a wake source for the microcontroller.

The real-time clock is also used to timestamp pressure-history samples, allowing the firmware to retain meaningful 3-hour and 6-hour comparisons across the overnight sleep period.

## Display, controls and audible alerts

The Nokia 5110 LCD is driven by the Adafruit PCD8544 library and uses the pin assignments listed above. Its backlight is controlled through D6: pressing any of the three buttons turns it on for 10 seconds, after which it switches off automatically. The LDR is not involved.

The three buttons are assigned to UP (D2), DOWN (D3) and MENU (D4). A **passive piezoelectric buzzer** is driven from D5. Unlike an active buzzer, a passive buzzer requires an alternating drive signal (for example, a generated tone) to produce sound.

No project-specific photograph of the installed buzzer is currently available. If an illustrative reference image is added later, it must be clearly labelled as generic and not as a photograph of the exact installed part.

## Power management

The firmware uses the ATmega328P power-down sleep mode. The DS3231 alarm interrupt and the physical buttons can wake the controller. The BME280 is placed in sleep mode between forced measurements.

The normal overnight sleep period is **00:00 to 06:00**. The device enters this sleep path while the RTC reports a time before 06:00 and the backlight is off. Battery voltage is sampled at **15-minute intervals while the main loop is active**.

The weather sensor is normally sampled every **20 minutes**. The firmware keeps 21 pressure-history entries, representing approximately seven hours at that sampling interval. A final measurement is taken before entering overnight sleep when a measurement has not already been recorded in that minute.

### Battery and charging

The repository includes photographs of the battery marked **103040** and the charging board marked **HW-167**. These names describe the visible markings/model identification in the photographs; they do not, by themselves, verify the complete electrical design, protection features, charging current, or safe operating limits.

<figure>
  <img src="../images/hardware/DEKAD_BATTERY_103040.jpg" alt="DEKAD battery marked 103040" width="48%">
  <img src="../images/hardware/DEKAD_BATTERY_CHARGER_BOARD.jpg" alt="DEKAD charging board marked HW-167" width="48%">
  <figcaption>Photographs of the installed battery and charging board.</figcaption>
</figure>

The battery photograph shows a printed nominal rating of **3.7 V / 1200 mAh**. Treat this as the manufacturer's marking rather than an independently measured capacity.

The assembled DEKAD currently provides **approximately 10 days of autonomy per full charge**, measured from a full charge until the battery is exhausted. This is an observed runtime for the present build and battery, not a guaranteed or independently standardised specification. Runtime can vary with the actual cell capacity and condition, component variation and usage. The 1200 mAh printed rating has not been independently capacity-tested.

The installed voltage regulator has been identified as an **HT7333-1 (3.3 V)**. A photograph of the regulator used in the DEKAD build is available at [DEKAD_VOLTAGE_REGULATOR.jpg](../images/hardware/DEKAD_VOLTAGE_REGULATOR.jpg). The component identification is confirmed, but the complete charging topology, protection arrangement and detailed internal wiring are not established by the photograph alone. The connection infographic therefore remains illustrative for the power path rather than a verified circuit schematic.

For the battery divider, ADC conversion and calibration limits, see [Battery voltage measurement and calibration](BATTERY_CALIBRATION.md). The firmware's ADC conversion is hardware-specific and must not be assumed to transfer unchanged to another board.

## Battery-saving hardware changes

The following physical or functional changes were made to reduce consumption:

- LDR wiring is physically disconnected and the sensor is non-functional.
- The indicator LED was removed from the Arduino-compatible controller board.
- The indicator LED was removed from the DS3231 RTC module.
- The BME280 is returned to sleep between measurements, and the controller uses power-down sleep overnight.

## Connection infographic

See the [DEKAD V36.8.5 visual wiring diagram](../images/hardware/DEKAD_V36_8_5_wiring.png) for the presentation overview and the [technical SVG wiring diagram](../images/hardware/DEKAD_V36_8_5_wiring.svg) for the signal-connection reference. The battery/charger power path is illustrative, not a verified circuit schematic.

## Build photographs

See the photographs in:

- [Construction](../images/construction/)
- [Hardware details](../images/hardware/)
- [Display and enclosure](../images/display/)

The project is housed in a reused IKEA clock enclosure; the project name DEKAD refers to this original IKEA case.

## Verification notes

Documentation limits:

- The battery, charging board and voltage regulator are documented using the available component photographs and project information.
- The internal power wiring is not photographed because the enclosure is already closed. Any power illustration must be labelled as illustrative, not as a verified circuit schematic.
- The regulator model is identified as HT7333-1 (3.3 V); the detailed power-path topology remains unspecified because the complete internal wiring has not been verified.
- The firmware-defined signal pin assignments remain documented separately from the illustrative power arrangement.
- The reference firmware clock is 16 MHz on the tested ATmega328P build. Supply voltage and ADC reference are board/circuit dependent and must be checked when porting the firmware.

This guide records the current firmware-defined interface and the observed build. It does not replace a verified circuit schematic.
