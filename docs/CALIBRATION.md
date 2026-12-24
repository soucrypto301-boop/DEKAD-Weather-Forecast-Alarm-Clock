# Historical Calibration Study (2015–2025)

## Purpose

This document records the historical-data review used to assess the seasonal steady-pressure thresholds in DEKAD. The purpose was to decide whether the existing seasonal settings should be retained, not to claim that a barometric clock can reproduce a professional weather forecast.

The decision retained in firmware V36.8.5 is:

| Season | Sunny threshold when pressure is steady |
|---|---:|
| Winter | Z10 |
| Spring | Z12 |
| Summer | Z14 |
| Autumn | Z11 |

These thresholds apply only to the **steady-pressure (EST)** branch. Rising and falling pressure retain their own Zambretti classification limits.

## Dataset

The analysis used an ERA5 hourly single-levels time-series CSV covering **1 January 2015 to 31 December 2025**.

Variables used:

- Mean sea-level pressure (`msl`, Pa)
- Total cloud cover (`tcc`, fraction from 0 to 1)
- Total precipitation (`tp`, metres)

The source file is [`data/era5/reanalysis-era5-single-levels-timeseries-sfc7hnce9mh.csv`](../data/era5/reanalysis-era5-single-levels-timeseries-sfc7hnce9mh.csv) in this repository. It contains 96,432 hourly records and no missing values in these fields. The original CSV is included so the historical dataset used by this study is available alongside the methodology. The ERA5 series used for the analysis represents a grid point near **Lisbon, Portugal**, at **38.75° N, 9.00° W**. These are gridded reanalysis values, not measurements from the DEKAD sensor or direct observations from a weather station at the clock's exact location.

## How the comparison was made

### Pressure and trend representation

Mean sea-level pressure was converted from pascals to the firmware's integer tenths-of-hPa representation. Three-hour and six-hour tendencies were approximated from the hourly series by comparing each hour with the value three or six records earlier.

The DEKAD trend-direction hysteresis was then applied using the firmware thresholds:

- Enter rising above +1.7 hPa.
- Enter falling below −1.7 hPa.
- Return from rising to steady at +1.5 hPa or lower.
- Return from falling to steady at −1.5 hPa or higher.
- A direct reversal requires crossing the opposite ±1.7 hPa threshold.

The Zambretti index equations and the rising/falling classification limits were kept unchanged. Only the seasonal steady-pressure sunny threshold was varied.

### Weather-state proxy

ERA5 cloud cover and precipitation were used to form a deliberately simple binary reference for this threshold comparison:

- **Clear proxy:** total cloud cover at or below 0.25 and hourly precipitation below 0.1 mm.
- **Non-clear proxy:** total cloud cover at or above 0.75, or hourly precipitation of at least 0.1 mm.
- Hours between the cloud-cover limits, when not meeting the precipitation condition, were excluded as ambiguous.

A DEKAD `SUN` result was compared with the clear proxy; `CLOUD` or `RAIN` was compared with the non-clear proxy. This is a simplified evaluation proxy, not an official meteorological verification category. In particular, a one-hour cloud-cover/precipitation label is not equivalent to a human observation of the sky or to a daily forecast outcome.

### Important approximation

The ERA5 series is hourly, whereas the device records pressure on its own sampling schedule and searches for historical readings within a time tolerance. The analysis therefore uses hourly three- and six-hour offsets as a reproducible approximation; it is not a bit-for-bit replay of every firmware sample, sleep interval, retained history entry or forecast update.

The first hours without a complete trend history were excluded. The candidate comparison is consequently an offline historical assessment, not a formal operational validation of the physical clock.

## Results from the reproducible comparison

Using the method above, the retained settings produced the following seasonal agreement rates against the clear/non-clear proxy:

| Season | Retained threshold | Eligible hourly cases | Agreement |
|---|---:|---:|---:|
| Winter | Z10 | 18,906 | 64.76% |
| Spring | Z12 | 18,174 | 59.71% |
| Summer | Z14 | 19,510 | 78.85% |
| Autumn | Z11 | 18,833 | 60.12% |
| **All seasons** | **Z10 / Z12 / Z14 / Z11** | **75,423** | **66.03%** |

The eligible cases are the hours remaining after the trend-history warm-up and exclusion of ambiguous cloud-cover cases. They are not all 96,432 hours in the source file.

### Candidate threshold comparison

The candidate values were compared separately within each season, while keeping the other branches and thresholds unchanged. The highest agreement in this particular proxy comparison was:

| Season | Best tested candidate | Agreement | Retained setting |
|---|---:|---:|---:|
| Winter | Z10 | 64.76% | Z10 |
| Spring | Z12 | 59.71% | Z12 |
| Summer | Z13 | 78.93% | Z14 |
| Autumn | Z11 | 60.12% | Z11 |

In summer, Z13 exceeded Z14 by only **0.08 percentage points** in this simplified comparison. The difference is very small and should not be treated as evidence of a meaningful practical advantage. The project retained Z14 as the established seasonal setting rather than changing the released firmware on the basis of such a marginal proxy difference.

These percentages are descriptive results for this dataset and method. They should not be presented as the probability that DEKAD will forecast the weather correctly.

## Decision

The project retained the four seasonal steady-pressure thresholds:

- Winter: **Z10**
- Spring: **Z12**
- Summer: **Z14**
- Autumn: **Z11**

The decision reflects the ten-year historical review, the desire for seasonally differentiated behaviour and the practical judgement that a very small difference in a simplified proxy does not justify changing a tested firmware release.

The firmware V36.8.5 remains the reference release. This calibration note documents the rationale; it does not authorise or imply a firmware change.

## Limitations and interpretation

1. ERA5 is a reanalysis dataset on a grid. Its values are not direct observations at the clock's exact location.
2. The nearest grid point may not capture local exposure, buildings, terrain or short-lived showers.
3. Cloud-cover and precipitation thresholds are proxies selected for this comparison, not a complete definition of observed weather.
4. The hourly reconstruction approximates the device's sampling and history lookup.
5. The three-state barometric method is not intended to provide the same information or skill as a modern numerical weather-prediction service.
6. Agreement rates depend on the proxy definitions and excluded ambiguous hours. They should always be quoted together with this methodology.

The historical dataset supports a reasoned engineering choice for DEKAD's seasonal thresholds. It does not establish universal thresholds for other locations or climates.
