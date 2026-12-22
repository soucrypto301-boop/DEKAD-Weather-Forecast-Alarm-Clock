# Credits and acknowledgements

## Inspiration

DEKAD was inspired by **Weather Forecast Arduino Clock**, a project by **LenkaDesign**.

Original project:
https://github.com/LenkaDesign/Weather-Forecast-Arduino-Clock

We acknowledge LenkaDesign for publishing the project and sharing the ideas that helped inspire DEKAD.

DEKAD evolved as an independent implementation, with its own hardware adaptations, firmware architecture, barometric forecasting logic, power management and user interface. The LenkaDesign project is acknowledged as inspiration; it is not identified as the source of the current DEKAD firmware.

## Weather icons

The LenkaDesign source repository contains three weather bitmap arrays named `IconClear`, `IconCloudy` and `IconRainy` in `Weather-Forecast-Arduino-Clock/icons.c`. They contain 72 bytes each and are drawn at 24 × 24 pixels in the original project.

The DEKAD V36.8.5 firmware contains three arrays with the same descriptive names. Each DEKAD bitmap contains 32 bytes and is drawn at 16 × 16 pixels. A direct comparison of the source arrays confirms that none of the three DEKAD byte arrays is identical to its LenkaDesign counterpart.

This comparison rules out exact bitmap-array reuse. It does not, by itself, establish the full design history or exclude a visual influence from the original icons. The icons currently in DEKAD are therefore documented as DEKAD bitmap implementations, without claiming that their visual concepts have no influence from the inspiration project.

## Third-party software and hardware

The firmware comparison performed so far found a substantially different implementation and did not identify copied code blocks from the inspected LenkaDesign source files. This is a source review, not a formal proof of independent authorship or a complete audit of every historical revision and dependency.

The firmware dependency and licence review is documented in [Software dependencies and licence inventory](DEPENDENCIES.md), including the versions identified for the reference development/build environment.

The original LenkaDesign repository is distributed under GPL-3.0. This acknowledgement does not incorporate its code or assets into DEKAD, and does not replace or alter the licences of third-party works. Any future reuse of original code or assets must be reviewed against their applicable licence terms.

The original DEKAD project material in this repository is licensed under the MIT License; see the repository's [LICENSE](../LICENSE) file. This licence does not change the terms applicable to third-party works, including the separately acknowledged LenkaDesign project and the dependencies listed in [DEPENDENCIES.md](DEPENDENCIES.md).
