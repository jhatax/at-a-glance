# User Interface

This document records how _At A Glance_ implements the visual vocabulary: information placement, typography, palettes, icon sizes, glyphs, and captured screenshots. Live source defines the current implementation.

## Adjacent

- [ProductInvariants](ProductInvariants.md) defines the properties this implementation must satisfy.
- [VisualVocabulary](VisualVocabulary.md) defines the visual rules represented here.

## Visual Evidence

### Watch face

Checked-in screenshots are under `docs/assets/screenshots/`. The tables below describe live source; the images show the states captured when they were taken.

| Platform and theme | Vertical battery bar | Horizontal battery bar |
| :-- | :-: | :-: |
| Gabbro, Night in Oxford | <img src="assets/screenshots/at-a-glance-gabbro-nightinoxford.png" alt="Gabbro, Night in Oxford, vertical battery bar" width="160"> | <img src="assets/screenshots/at-a-glance-gabbro-nightinoxford-horizontal.png" alt="Gabbro, Night in Oxford, horizontal battery bar" width="160"> |
| Emery, Black on White | <img src="assets/screenshots/at-a-glance-emery-blackonwhite.png" alt="Emery, Black on White, vertical battery bar" width="160"> | <img src="assets/screenshots/at-a-glance-emery-blackonwhite-horizontal.png" alt="Emery, Black on White, horizontal battery bar" width="160"> |
| Chalk, Clear as Celeste | <img src="assets/screenshots/at-a-glance-chalk-celeste.png" alt="Chalk, Clear as Celeste, vertical battery bar" width="160"> | <img src="assets/screenshots/at-a-glance-chalk-celeste-horizontal.png" alt="Chalk, Clear as Celeste, horizontal battery bar" width="160"> |
| Flint, White on Black | <img src="assets/screenshots/at-a-glance-flint-whiteonblack.png" alt="Flint, White on Black, vertical battery bar" width="130"> | <img src="assets/screenshots/at-a-glance-flint-whiteonblack-horizontal.png" alt="Flint, White on Black, horizontal battery bar" width="130"> |

[Contributing](Contributing.md) describes the glyph-development workflow. [Validation](Validation.md) defines the required evidence for visual changes.

### Settings

<img src="assets/screenshots/at-a-glance-settings.png" alt="At A Glance settings page" width="320"/>

- Choose a fixed theme or turn on **Sunrise / Sunset**.
- Choose a horizontal battery bar between time and date or a vertical bar along the right margin.
- Select a preset or enter your preferred daily steps goal. The watch face displays your progress towards the goal visually.

Read [SettingsandConfiguration](SettingsandConfiguration.md) for more information on managing settings.

## Current Visual Stack

The information hierarchy remains consistent across display families. Health-capable targets add steps and heart-rate context:

```text
top steps context
dominant centered time
battery track or horizontal rule
weather/date context
centered location
bottom heart-rate context
```

Horizontal orientation places the battery track between time and date. Vertical orientation places the battery track along the right margin and shows a horizontal rule in the central stack.

### Typography

The watch uses Cabin Medium for time and shares Cabin Condensed SemiBold across date, metrics, and location. The shared font includes lowercase and accented letters. Each role keeps its system font if its custom font fails to load. The system fallback uses bold Gothic for date and regular Gothic for metrics and location.

| Role | Compact system font | Compact custom font | Full system font | Full custom font |
| :-- | :-- | :-- | :-- | :-- |
| Time | `FONT_KEY_BITHAM_42_MEDIUM_NUMBERS` | `RESOURCE_ID_FONT_CABIN_MEDIUM_48` | `FONT_KEY_LECO_60_NUMBERS_AM_PM` (Emery)<br>`FONT_KEY_LECO_60_BOLD_NUMBERS_AM_PM` (Gabbro) | `RESOURCE_ID_FONT_CABIN_MEDIUM_64` (Emery)<br>`RESOURCE_ID_FONT_CABIN_MEDIUM_72` (Gabbro) |
| Date | `FONT_KEY_GOTHIC_14_BOLD` | `RESOURCE_ID_FONT_TEXT_14` | `FONT_KEY_GOTHIC_18_BOLD` | `RESOURCE_ID_FONT_TEXT_18` |
| Metrics and location | `FONT_KEY_GOTHIC_14` | `RESOURCE_ID_FONT_TEXT_14` | `FONT_KEY_GOTHIC_18` | `RESOURCE_ID_FONT_TEXT_18` |

The date shows a two-letter weekday, the day of the month, and a three-letter month, separated by middle dots, as in `Mo·14·Dec`.

## Supported Display Modes

Black on White and White on Black are available on every watch. Color watches also offer Clear as Celeste and Night in Oxford. Black on White is the default.

With **Sunrise / Sunset** on, the watch starts in the light theme and follows the day/night state from weather updates. Color watches let you choose Black on White or Clear as Celeste for daytime and White on Black or Night in Oxford for nighttime. Monochrome watches use Black on White by day and White on Black by night.

### Display Mode Palette Characteristics

`layout_stylist.c` maps the active theme to its base palette. Battery, BPM, climate, and steps derive feature colors from it. Location, the horizontal rule, and the Bluetooth icon use the base palette.

### Realization of Shared Visual Identity

- Light and dark modes swap the time/date colors with the background color.
- Module `normal` colors follow base primary text. Module `outofrange` colors follow base out-of-range text.
- State colors depend on display capability and the light/dark palette. Color hardware retains colored metric-state cues even in Black on White and White on Black modes.

### Consolidated Color Palettes for Display Modes

**Source of truth**: Current palette code in `layout_stylist.c`, `climate.c`, `bpm.c`, `steps.c`, `battery.c`.

**Columns**

- Color's primary role
- `Mono-Light BW`: `THEME_B_ON_W` (on monochrome)
- `Mono-Dark BW`: `THEME_W_ON_B` (on monochrome)
- `Mono-Light C`: `THEME_B_ON_W` (on color)
- `Mono-Dark C`: `THEME_W_ON_B` (on color)
- `Clear as Celeste`: `THEME_CELESTE` (on color)
- `Night in Oxford`: `THEME_OXFORD` (on color)

| Color role | Mono-Light BW | Mono-Dark BW | Mono-Light C | Mono-Dark C | Clear as Celeste | Night in Oxford |
| :-- | :-- | :-- | :-- | :-- | :-- | :-- |
| **PRIMARY** |  |  |  |  |  |  |
| Background | `GColorWhite` | `GColorBlack` | `GColorWhite` | `GColorBlack` | `GColorCeleste` | `GColorOxfordBlue` |
| Primary text | `GColorBlack` | `GColorWhite` | `GColorBlack` | `GColorWhite` | `GColorBlack` | `GColorWhite` |
| Out-of-Range text | `GColorDarkGray` | `GColorLightGray` | `GColorDarkGray` | `GColorLightGray` | `GColorDarkGray` | `GColorLightGray` |
| Date | `GColorBlack` | `GColorWhite` | `GColorBlack` | `GColorWhite` | `GColorOxfordBlue` | `GColorCeleste` |
| Time | `GColorBlack` | `GColorWhite` | `GColorBlack` | `GColorWhite` | `GColorOxfordBlue` | `GColorCeleste` |
| **BATTERY** |  |  |  |  |  |  |
| Background | `GColorWhite` | `GColorBlack` | `GColorWhite` | `GColorBlack` | `GColorCeleste` | `GColorOxfordBlue` |
| Track | `GColorLightGray` | `GColorDarkGray` | `GColorLightGray` | `GColorDarkGray` | `GColorLightGray` | `GColorDarkGray` |
| Normal (`>50`) | `GColorBlack` | `GColorWhite` | `GColorBlack` | `GColorWhite` | `GColorBlack` | `GColorWhite` |
| Medium (`21-50`) | `GColorBlack` | `GColorWhite` | `GColorVividViolet` | `GColorYellow` | `GColorVividViolet` | `GColorYellow` |
| Critical (`<=20`) | `GColorBlack` | `GColorWhite` | `GColorRed` | `GColorRed` | `GColorRed` | `GColorRed` |
| Plugged In | `GColorBlack` | `GColorWhite` | `GColorIslamicGreen` | `GColorBrightGreen` | `GColorIslamicGreen` | `GColorBrightGreen` |
| **STEPS** |  |  |  |  |  |  |
| Background | `GColorWhite` | `GColorBlack` | `GColorWhite` | `GColorBlack` | `GColorCeleste` | `GColorOxfordBlue` |
| Normal | `GColorBlack` | `GColorWhite` | `GColorBlack` | `GColorWhite` | `GColorBlack` | `GColorWhite` |
| Out-of-Range | `GColorDarkGray` | `GColorLightGray` | `GColorDarkGray` | `GColorLightGray` | `GColorDarkGray` | `GColorLightGray` |
| Approaching (`>=70%` of goal, below goal) | `GColorBlack` | `GColorWhite` | `GColorVividViolet` | `GColorYellow` | `GColorVividViolet` | `GColorYellow` |
| Achieved (`>= goal`) | `GColorBlack` | `GColorWhite` | `GColorIslamicGreen` | `GColorBrightGreen` | `GColorIslamicGreen` | `GColorBrightGreen` |
| **CLIMATE** |  |  |  |  |  |  |
| Background | `GColorWhite` | `GColorBlack` | `GColorWhite` | `GColorBlack` | `GColorCeleste` | `GColorOxfordBlue` |
| Normal | `GColorBlack` | `GColorWhite` | `GColorBlack` | `GColorWhite` | `GColorBlack` | `GColorWhite` |
| Out-of-Range | `GColorDarkGray` | `GColorLightGray` | `GColorDarkGray` | `GColorLightGray` | `GColorDarkGray` | `GColorLightGray` |
| Sun | `GColorBlack` | `GColorWhite` | `GColorWindsorTan` | `GColorChromeYellow` | `GColorWindsorTan` | `GColorChromeYellow` |
| Cold | `GColorDarkGray` | `GColorWhite` | `GColorDarkGray` | `GColorWhite` | `GColorDarkGray` | `GColorWhite` |
| Cloud | `GColorBlack` | `GColorWhite` | `GColorBlue` | `GColorElectricBlue` | `GColorBlue` | `GColorElectricBlue` |
| Clear Ring (night) | `GColorDarkGray` | `GColorLightGray` | `GColorDarkGray` | `GColorBabyBlueEyes` | `GColorDarkGray` | `GColorBabyBlueEyes` |
| Clear Fill | `GColorLightGray` | `GColorDarkGray` | `GColorLightGray` | `GColorBabyBlueEyes` | `GColorLightGray` | `GColorBabyBlueEyes` |
| **HEART-RATE BPM** |  |  |  |  |  |  |
| Background | `GColorWhite` | `GColorBlack` | `GColorWhite` | `GColorBlack` | `GColorCeleste` | `GColorOxfordBlue` |
| Normal | `GColorBlack` | `GColorWhite` | `GColorBlack` | `GColorWhite` | `GColorBlack` | `GColorWhite` |
| Out-of-Range | `GColorDarkGray` | `GColorLightGray` | `GColorDarkGray` | `GColorLightGray` | `GColorDarkGray` | `GColorLightGray` |
| Elevated (`100-119`) | `GColorBlack` | `GColorWhite` | `GColorVividViolet` | `GColorYellow` | `GColorVividViolet` | `GColorYellow` |
| Critical (`>=120`) | `GColorBlack` | `GColorWhite` | `GColorRed` | `GColorRed` | `GColorRed` | `GColorRed` |

## Current Icon Sizes

- **Compact** data icon size: `18x18`
- **Full** data icon size: `28x28`
- **Compact** battery bolt and Bluetooth icon size: `16x16`
- **Full** battery bolt and Bluetooth icon size: `20x20`

## Watchface Chrome

- Location stays centered under weather and date in a frame that spans 92% of the face width. The layout targets 19 characters on full displays and 17 on compact displays. Fit depends on the font and the width of the characters. The label shows the place name in primary text color or `---` in the unavailable text color.
- The centered horizontal rule spans 56% of the face width and is 4 px thick on full displays and 3 px on compact displays. It uses primary text color and appears when the battery track runs vertically.
- The slashed Bluetooth icon appears when the phone disconnects and clears on reconnect. A disconnect also triggers a double pulse.
- The Bluetooth icon and charging bolt sit at opposite ends of the central band. Their positions stay fixed when the battery track moves.

## Current Glyph Realization

The current glyph system uses familiar heart-and-waveform, weather, walking, battery, and power marks that read at watch scale.

### Health Glyphs

- Steps use a walking bitmap asset.
- BPM uses an ECG bitmap asset.
- Walking and ECG bitmap foreground pixels are recolored from the metric's live state color.
- Health text uses normal text color when available and out-of-range text color when unavailable.
- Out-of-range steps and BPM draw the shared absence slash over the icon.

### Battery Glyphs

- The horizontal track spans 64% of the face width. Its fill grows from the left as charge increases.
- The vertical track spans 64% of the face height on rectangular displays. On round displays it follows an arc along the right edge, sized from 64% of a half-circle. Vertical fill grows from the bottom as charge increases.
- The track is 8 px thick on full displays and 6 px on compact displays. The fill is inset by 2 px and 1 px, respectively.
- Track uses a neutral gray; fill uses the live battery state color.
- A filled bolt appears only when the watch is plugged in.
- On color displays, plugged-in state also shifts the battery color to the plugged-in palette color.

### Climate Glyphs

Climate glyphs are drawn in the climate icon frame on a `28x28` reference grid. [PKJS](../src/pkjs/index.js) maps Pebble weather plugin condition names to watch codes and skips the climate update when it cannot map the condition.

| Icon Family   | Pebble plugin                         | Fall-back OpenMeteo Engine |
| :------------ | :------------------------------------ | :------------------------- |
| Out-of-range  | —                                     | `<0` or `>99`              |
| Clear         | `sun`                                 | `0-1`                      |
| Partly cloudy | `partly_cloudy`                       | `2`                        |
| Cloud         | `cloudy                               | `3`                        |
| Fog           | —                                     | `4-48`                     |
| Drizzle       | —                                     | `49-55`                    |
| Sleet drizzle | —                                     | `56-57`                    |
| Rain          | `light_rain`: `61`                    | `58-63`                    |
| Heavy rain    | `heavy_rain`: `65`                    | `64-65`                    |
| Heavy sleet   | `rain_and_snow`: `66`                 | `66-67`                    |
| Snow          | `light_snow`:`71`, `heavy_snow`: `75` | `68-77`                    |
| Showers       | —                                     | `78-81`                    |
| Heavy showers | —                                     | `82`                       |
| Snow showers  | —                                     | `83-86`                    |
| Thunderstorm  | —                                     | `87-99`                    |

**Current climate glyph realization**

- Day clear weather uses a sun glyph.
- Night clear weather uses a filled/ringed clear glyph.
- Partly cloudy draws a reduced clear glyph behind a cloud.
- Cloud uses three lobes plus a shared body fill so the silhouette reads as one cloud.
- Fog uses three horizontal bars.
- Drizzle uses three heavier staggered marks.
- Rain uses slanted rain marks; heavy rain uses longer marks.
- Snow uses a procedural snowflake with six spokes, chevrons, and a center dot.
- Sleet drizzle combines a cloud, a snowflake, and rain marks. Heavy sleet uses a cloud and two snowflakes.
- Showers combine a cloud with rain marks while keeping precipitation separate from the cloud baseline.
- Snow showers use three separated snowflakes. Small snowflake frames use fewer details to preserve recognition.
- Thunderstorm uses the shared filled bolt primitive.
- Out-of-range weather draws a cloud with the shared absence slash.

### Unavailable-state slash

Out-of-range metric and weather states use a shared diagonal slash. The slash is drawn from the 28x28 design-space diagonal with three line segments and a 2px stroke, then scaled to the active icon frame.

## Read Next

- [RuntimeArchitecture](RuntimeArchitecture.md) for the runtime ownership and update flows behind this display.
- [WatchfaceImplementationFlow](WatchfaceImplementationFlow.md) for implementation flow, source responsibilities, and interconnections.
- [SettingsandConfiguration](SettingsandConfiguration.md) for the settings catalog.
- [Validation](Validation.md) for validation contract, scenarios, and visual review evidence.
