# User Interface

This document records how _At A Glance_ implements the visual vocabulary: information placement, typography, palettes, icon sizes, glyphs, and captured screenshots. Live source defines the current implementation.

## Adjacent

- [ProductInvariants](ProductInvariants.md) defines the properties this implementation must satisfy.
- [VisualVocabulary](VisualVocabulary.md) defines the visual rules represented here.

## Visual Evidence

### Watch face

Checked-in screenshots are under `docs/assets/screenshots/`. The tables below describe live source; the images show the states captured when they were taken.

|  |  |  |
| :-: | :-: | :-: |
| <b><img src="assets/screenshots/at-a-glance-emery-blackonwhite.png" alt="Emery Black on White" width="160"><br>Emery: Black on White</b> | <b><img src="assets/screenshots/at-a-glance-emery-whiteonblack.png" alt="Emery White on Black" width="160"><br>Emery: White on Black</b> | <b><img src="assets/screenshots/at-a-glance-chalk-celeste.png" alt="Chalk Clear as Celeste" width="160"><br>Chalk: Clear as Celeste</b> |
| <b><img src="assets/screenshots/at-a-glance-aplite-blackonwhite.png" alt="Aplite Black on White" width="130"><br>Aplite: Black on White</b> | <b><img src="assets/screenshots/at-a-glance-flint-whiteonblack.png" alt="Flint White on Black" width="130"><br>Flint: White on Black</b> | <b><img src="assets/screenshots/at-a-glance-gabbro-nightinoxford.png" alt="Gabbro Night in Oxford" width="160"><br>Gabbro: Night in Oxford</b> |

[Contributing](Contributing.md) describes the glyph-development workflow. [Validation](Validation.md) defines the required evidence for visual changes.

### Settings

This Emery Settings capture predates the Sunrise / Sunset controls.

<img src="assets/screenshots/at-a-glance-settings.png" alt="At A Glance settings page" width="320"/>

- Choose a fixed theme or turn on **Sunrise / Sunset**.
- The battery bar creeps either lower or to the left as you use your watch.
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

The `layout_stylist` selects fonts by display class (compact or full) and font role. The `Text` role is shared by climate, BPM, and steps; location has its own font role. System fonts are selected first and replaced by the corresponding custom font when it loads successfully.

**Notes**

- Sizes: Font sizes are customized for compact and full displays.
- Custom fonts: **Cabin** for time and full-display location text; **Oswald** for date, metrics, and compact-display location text.
- Location text: PKJS trims location text and converts it to uppercase. The watch stores received text in a bounded buffer.
- Location fonts: Retain lowercase and Latin-1 glyphs so direct AppMessage and QA inputs render without a separate font restriction.

| Role | Compact system font | Compact custom font | Full system font | Full custom font |
| :-- | :-- | :-- | :-- | :-- |
| <b>Time</b> | `FONT_KEY_BITHAM_42_MEDIUM_NUMBERS` | `RESOURCE_ID_FONT_CABIN_MEDIUM_42` | `FONT_KEY_LECO_60_NUMBERS_AM_PM` (Emery)<br>`FONT_KEY_LECO_60_BOLD_NUMBERS_AM_PM` (Gabbro) | `RESOURCE_ID_FONT_CABIN_MEDIUM_58` (Emery)<br>`RESOURCE_ID_FONT_CABIN_MEDIUM_70` (Gabbro) |
| <b>Date</b> | `FONT_KEY_GOTHIC_18_BOLD` | `RESOURCE_ID_FONT_DATE_TEXT_15` | `FONT_KEY_GOTHIC_24_BOLD` | `RESOURCE_ID_FONT_DATE_TEXT_20` |
| <b>Text (Steps, Temp., etc.)</b> | `FONT_KEY_GOTHIC_18_BOLD` | `RESOURCE_ID_FONT_DATE_TEXT_15` | `FONT_KEY_GOTHIC_24_BOLD` | `RESOURCE_ID_FONT_DATE_TEXT_20` |
| <b>Location</b> | `FONT_KEY_GOTHIC_14` | `RESOURCE_ID_FONT_DATE_TEXT_15` | `FONT_KEY_GOTHIC_18` | `RESOURCE_ID_FONT_LOCATION_17` |

## Supported Display Modes

Black on White and White on Black are available on every watch. Color watches also offer Clear as Celeste and Night in Oxford. Black on White is the default.

With **Sunrise / Sunset** on, the watch starts in the light theme and follows the day/night state from weather updates. Color watches let you choose Black on White or Clear as Celeste for daytime and White on Black or Night in Oxford for nighttime. Monochrome watches use Black on White by day and White on Black by night.

### Display Mode Palette Characteristics

`layout_stylist.c` maps the active theme to its base palette. Battery, BPM, climate, and steps derive module palettes from it. Modules copy the base background and normal text colors, copy the unavailable color where needed, and add feature-specific state colors.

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
| :-- | :-: | :-: | :-: | :-: | :-: | :-: |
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

## Current Glyph Realization

The current glyph system uses familiar heart-and-waveform, weather, walking, battery, and power marks that read at watch scale.

### Health Glyphs

- Steps use a walking bitmap asset.
- BPM uses an ECG bitmap asset.
- Walking and ECG bitmap foreground pixels are recolored from the metric's live state color.
- Health text uses normal text color when available and out-of-range text color when unavailable.
- Out-of-range steps and BPM draw the shared absence slash over the icon.

### Battery Glyphs

- Horizontal battery uses a centered fill rectangle inside a track rectangle.
- Vertical battery uses a fill rectangle inside a track rectangle on rectangular displays and a fill chord inside a track chord on round displays.
- Horizontal and vertical tracks occupy 72 percent of their available extent.
- Horizontal fill width is proportional to charge percentage. Vertical fill drains downward as charge decreases.
- Track uses a neutral gray; fill uses the live battery state color.
- A filled bolt appears only when the watch is plugged in.
- On color displays, plugged-in state also shifts the battery color to the plugged-in palette color.

### Climate Glyphs

Climate glyphs are procedural and drawn in the climate icon frame. The current procedural glyph reference grid is `28x28`. Weather condition codes are grouped into the current icon families:

| Weather code range | Current icon family |
| ------------------ | ------------------- |
| `<0` or `>99`      | Out-of-range        |
| `0-1`              | Clear               |
| `2`                | Partly cloudy       |
| `3`                | Cloud               |
| `4-48`             | Fog                 |
| `49-55`            | Drizzle             |
| `56-57`            | Sleet drizzle       |
| `58-63`            | Rain                |
| `64-65`            | Heavy rain          |
| `66-67`            | Heavy sleet         |
| `68-77`            | Snow                |
| `78-81`            | Showers             |
| `82`               | Heavy showers       |
| `83-86`            | Snow showers        |
| `87-99`            | Thunderstorm        |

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
