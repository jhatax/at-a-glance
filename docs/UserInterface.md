# User Interface

This document records how _At A Glance_ implements the visual vocabulary: information placement, typography, palettes, icon sizes, glyphs, and captured screenshots. Live source defines the current implementation.

## Adjacent

- [ProductInvariants](ProductInvariants.md) defines properties this implementation must satisfy.
- [VisualVocabulary](VisualVocabulary.md) defines visual rules represented here.

## Visual Evidence

### Watch face

Checked-in screenshots are under `docs/assets/screenshots/`. Tables below describe live source. The gallery compares 2.0 with captures made from the `v1.8.1` tag using the same themes and battery orientations.

<table>
    <thead>
      <tr><th rowspan="2">Platform and theme</th><th colspan="2" scope="colgroup">2.0</th><th colspan="2" scope="colgroup">1.8.1</th></tr>
      <tr><th scope="col">Vertical battery</th><th scope="col">Horizontal battery</th><th scope="col">Vertical battery</th><th scope="col">Horizontal battery</th></tr>
    </thead>
    <tbody>
      <tr>
        <th scope="row">Gabbro, Night in Oxford</th>
        <td align="center"><img src="assets/screenshots/at-a-glance-gabbro-nightinoxford.png" alt="Gabbro, Night in Oxford, vertical battery bar (2.0)" width="160" /></td>
        <td align="center"><img src="assets/screenshots/at-a-glance-gabbro-nightinoxford-horizontal.png" alt="Gabbro, Night in Oxford, horizontal battery bar (2.0)" width="160" /></td>
        <td align="center"><img src="assets/screenshots/v1.8.1/at-a-glance-gabbro-nightinoxford.png" alt="Gabbro, Night in Oxford, vertical battery bar (1.8.1)" width="160" /></td>
        <td align="center"><img src="assets/screenshots/v1.8.1/at-a-glance-gabbro-nightinoxford-horizontal.png" alt="Gabbro, Night in Oxford, horizontal battery bar (1.8.1)" width="160" /></td>
      </tr>
      <tr>
        <th scope="row">Emery, Black on White</th>
        <td align="center"><img src="assets/screenshots/at-a-glance-emery-blackonwhite.png" alt="Emery, Black on White, vertical battery bar (2.0)" width="160" /></td>
        <td align="center"><img src="assets/screenshots/at-a-glance-emery-blackonwhite-horizontal.png" alt="Emery, Black on White, horizontal battery bar (2.0)" width="160" /></td>
        <td align="center"><img src="assets/screenshots/v1.8.1/at-a-glance-emery-blackonwhite.png" alt="Emery, Black on White, vertical battery bar (1.8.1)" width="160" /></td>
        <td align="center"><img src="assets/screenshots/v1.8.1/at-a-glance-emery-blackonwhite-horizontal.png" alt="Emery, Black on White, horizontal battery bar (1.8.1)" width="160" /></td>
      </tr>
      <tr>
        <th scope="row">Chalk, Clear as Celeste</th>
        <td align="center"><img src="assets/screenshots/at-a-glance-chalk-celeste.png" alt="Chalk, Clear as Celeste, vertical battery bar (2.0)" width="160" /></td>
        <td align="center"><img src="assets/screenshots/at-a-glance-chalk-celeste-horizontal.png" alt="Chalk, Clear as Celeste, horizontal battery bar (2.0)" width="160" /></td>
        <td align="center"><img src="assets/screenshots/v1.8.1/at-a-glance-chalk-celeste.png" alt="Chalk, Clear as Celeste, vertical battery bar (1.8.1)" width="160" /></td>
        <td align="center"><img src="assets/screenshots/v1.8.1/at-a-glance-chalk-celeste-horizontal.png" alt="Chalk, Clear as Celeste, horizontal battery bar (1.8.1)" width="160" /></td>
      </tr>
      <tr>
        <th scope="row">Flint, White on Black</th>
        <td align="center"><img src="assets/screenshots/at-a-glance-flint-whiteonblack.png" alt="Flint, White on Black, vertical battery bar (2.0)" width="130" /></td>
        <td align="center"><img src="assets/screenshots/at-a-glance-flint-whiteonblack-horizontal.png" alt="Flint, White on Black, horizontal battery bar (2.0)" width="130" /></td>
        <td align="center"><img src="assets/screenshots/v1.8.1/at-a-glance-flint-whiteonblack.png" alt="Flint, White on Black, vertical battery bar (1.8.1)" width="130" /></td>
        <td align="center"><img src="assets/screenshots/v1.8.1/at-a-glance-flint-whiteonblack-horizontal.png" alt="Flint, White on Black, horizontal battery bar (1.8.1)" width="130" /></td>
      </tr>
    </tbody>
</table>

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
temperature, weather icon, and date from left to right
centered location
bottom heart-rate context
```

Horizontal orientation places the battery track between time and date. Vertical orientation places the battery track along the right margin and shows a horizontal rule in the central stack.

### Typography

The watch uses Cabin Medium for time. Date, metrics, and location share Cabin SemiCondensed Medium at 15 px on compact displays and 20 px on full displays. The shared font includes lowercase and accented letters. Each role keeps its system font if its custom font fails to load. The system fallback uses bold Gothic for date and regular Gothic for metrics and location.

| Role | Compact system font | Compact custom font | Full system font | Full custom font |
| :-- | :-- | :-- | :-- | :-- |
| Time | `FONT_KEY_BITHAM_42_MEDIUM_NUMBERS` | `RESOURCE_ID_FONT_TIME_48` | `FONT_KEY_LECO_60_NUMBERS_AM_PM` (Emery)<br>`FONT_KEY_LECO_60_BOLD_NUMBERS_AM_PM` (Gabbro) | `RESOURCE_ID_FONT_TIME_64` (Emery)<br>`RESOURCE_ID_FONT_TIME_72` (Gabbro) |
| Date | `FONT_KEY_GOTHIC_14_BOLD` | `RESOURCE_ID_FONT_TEXT_15` | `FONT_KEY_GOTHIC_18_BOLD` | `RESOURCE_ID_FONT_TEXT_20` |
| Metrics and location | `FONT_KEY_GOTHIC_14` | `RESOURCE_ID_FONT_TEXT_15` | `FONT_KEY_GOTHIC_18` | `RESOURCE_ID_FONT_TEXT_20` |

The watch draws each text label in two layers offset one pixel horizontally to give the strokes more weight. The date uses a three-letter weekday, the day of the month, and an uppercase three-letter month separated by spaces, as in `Mon 14 DEC`.

## Supported Display Modes

Black on White and White on Black are available on every watch. Color watches also offer Clear as Celeste and Night in Oxford. Black on White is the default.

With **Sunrise / Sunset** on, the watch starts in the light theme and follows the day/night state from weather updates. Color watches let you choose Black on White or Clear as Celeste for daytime and White on Black or Night in Oxford for nighttime. Monochrome watches use Black on White by day and White on Black by night.

### Display Mode Palette Characteristics

`layout_stylist.c` maps the active theme to its base palette. Battery, BPM, climate, and steps derive feature colors from it. Location, the horizontal rule, and the Bluetooth icon use the base palette.

### Realization of Shared Visual Identity

- Light and dark modes swap colors for time and date with the background color.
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
- **Compact** battery bolt and Bluetooth icon size: `14x14`
- **Full** battery bolt and Bluetooth icon size: `16x16`

## Watchface Chrome

- Location stays centered under weather and date in a frame that spans 92% of the face width. The layout targets 19 characters on full displays and 17 on compact displays. Fit depends on the font and individual character widths. The label shows the place name in primary text color or `---` in the unavailable text color.
- The centered horizontal rule spans 56% of the face width and is 4 px thick on both display sizes. It uses primary text color and appears when the battery track runs vertically.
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

Out-of-range metric and weather states use a shared diagonal slash. Three line segments follow the diagonal of the 28×28 design grid and scale to the icon frame. The stroke is 2 px on both compact and full displays.

## Read Next

- [RuntimeArchitecture](RuntimeArchitecture.md) for runtime ownership and update flows behind this display.
- [WatchfaceImplementationFlow](WatchfaceImplementationFlow.md) for implementation flow, source responsibilities, and interconnections.
- [SettingsandConfiguration](SettingsandConfiguration.md) for the settings catalog.
- [Validation](Validation.md) for validation contract, scenarios, and visual review evidence.
