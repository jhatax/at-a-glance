# User Interface

Compare the watch face across Pebbles, pick a theme, or look up the fonts and colors each display uses.

## Adjacent

- [ProductInvariants](ProductInvariants.md) defines properties this implementation must satisfy.
- [VisualVocabulary](VisualVocabulary.md) defines visual rules represented here.

## Visual Evidence

### Watch face

Here's the visual layout of _At A Glance_. On watches with Pebble Health, steps appear at the top and heart rate at the bottom.

```text
Steps
Time
Battery track or horizontal rule
Temperature, weather icon, and date
Location
Heart rate
```

The gallery below compares the latest release to its predecessor using the same themes and battery positions.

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

### Settings

<table>
    <tbody>
      <tr>
        <td valign="top"><img src="assets/screenshots/at-a-glance-settings.png" alt="At A Glance settings page" width="240" /></td>
        <td valign="top">
          <ul>
            <li>Choose a <a href="#supported-themes">fixed theme</a> or turn on <strong>Sunrise / Sunset</strong>.</li>
            <li>Put the battery bar between the time and date or along the right edge. With the bar on the right, a horizontal rule takes its place under the clock.</li>
            <li>On Health-capable watches, select a preset or enter a daily step goal. The progress bar shows how close you are to that goal.</li>
            <li>See the <a href="SettingsandConfiguration.md#settings-catalog">settings catalog</a> for defaults and accepted values.</li>
          </ul>
        </td>
      </tr>
    </tbody>
</table>

## Supported Themes

In **Settings**, choose a fixed theme or turn on **Sunrise / Sunset** to use a mixed theme. Turning on Sunrise / Sunset hides the fixed theme picker.

### Fixed Themes

**Color watches** have **four** choices:

1. Black on White
2. White on Black
3. Clear as Celeste
4. Night in Oxford

**Monochrome watches** have **two** choices:

1. Black on White
2. White on Black

- Black on White is the **default** for all watches.

### Mixed Themes

Every watch can switch between Black on White by day and White on Black by night. Color watches have three more pairs.

| Day              | Night           | Watches |
| :--------------- | :-------------- | :------ |
| Black on White   | White on Black  | All     |
| Black on White   | Night in Oxford | Color   |
| Clear as Celeste | White on Black  | Color   |
| Clear as Celeste | Night in Oxford | Color   |

**When the theme switches**

- At startup, the watch uses the scheduled light theme from 07:00 through 18:59 local time and the scheduled dark theme outside those hours.
- A valid weather reading supplies the day/night value for the schedule. If that value is missing or unusable, the watch uses the same local hours as at startup.
- When the watch clears a weather reading, it resets the weather's day/night state to day.

### Intentional Visual Choices

- Time, date, and available readings use the theme’s main text color.
- Unavailable readings show `---` in the theme’s out-of-range text color. Weather, steps, and heart rate also show a dashed slash when their icons are visible.
- Color watches use state colors in every theme, including Black on White and White on Black.

### Consolidated Color Palettes for Supported Themes

The palette values come from `layout_stylist.c`, `climate.c`, `bpm.c`, `steps.c`, and `battery.c`.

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
| Primary text | `GColorBlack` | `GColorWhite` | `GColorBlack` | `GColorWhite` | `GColorOxfordBlue` | `GColorCeleste` |
| Out-of-Range text | `GColorDarkGray` | `GColorLightGray` | `GColorDarkGray` | `GColorLightGray` | `GColorDarkGray` | `GColorLightGray` |
| Date | `GColorBlack` | `GColorWhite` | `GColorBlack` | `GColorWhite` | `GColorOxfordBlue` | `GColorCeleste` |
| Time | `GColorBlack` | `GColorWhite` | `GColorBlack` | `GColorWhite` | `GColorOxfordBlue` | `GColorCeleste` |
| **BATTERY** |  |  |  |  |  |  |
| Background | `GColorWhite` | `GColorBlack` | `GColorWhite` | `GColorBlack` | `GColorCeleste` | `GColorOxfordBlue` |
| Track | `GColorLightGray` | `GColorDarkGray` | `GColorLightGray` | `GColorDarkGray` | `GColorLightGray` | `GColorDarkGray` |
| Normal (`>50`) | `GColorBlack` | `GColorWhite` | `GColorBlack` | `GColorWhite` | `GColorOxfordBlue` | `GColorCeleste` |
| Medium (`21-50`) | `GColorBlack` | `GColorWhite` | `GColorVividViolet` | `GColorYellow` | `GColorVividViolet` | `GColorYellow` |
| Critical (`<=20`) | `GColorBlack` | `GColorWhite` | `GColorRed` | `GColorRed` | `GColorRed` | `GColorRed` |
| Plugged In | `GColorBlack` | `GColorWhite` | `GColorIslamicGreen` | `GColorBrightGreen` | `GColorIslamicGreen` | `GColorBrightGreen` |
| **STEPS** |  |  |  |  |  |  |
| Background | `GColorWhite` | `GColorBlack` | `GColorWhite` | `GColorBlack` | `GColorCeleste` | `GColorOxfordBlue` |
| Normal | `GColorBlack` | `GColorWhite` | `GColorBlack` | `GColorWhite` | `GColorOxfordBlue` | `GColorCeleste` |
| Out-of-Range | `GColorDarkGray` | `GColorLightGray` | `GColorDarkGray` | `GColorLightGray` | `GColorDarkGray` | `GColorLightGray` |
| Approaching (`>=70%` of goal, below goal) | `GColorBlack` | `GColorWhite` | `GColorVividViolet` | `GColorYellow` | `GColorVividViolet` | `GColorYellow` |
| Achieved (`>= goal`) | `GColorBlack` | `GColorWhite` | `GColorIslamicGreen` | `GColorBrightGreen` | `GColorIslamicGreen` | `GColorBrightGreen` |
| **CLIMATE** |  |  |  |  |  |  |
| Background | `GColorWhite` | `GColorBlack` | `GColorWhite` | `GColorBlack` | `GColorCeleste` | `GColorOxfordBlue` |
| Normal | `GColorBlack` | `GColorWhite` | `GColorBlack` | `GColorWhite` | `GColorOxfordBlue` | `GColorCeleste` |
| Out-of-Range | `GColorDarkGray` | `GColorLightGray` | `GColorDarkGray` | `GColorLightGray` | `GColorDarkGray` | `GColorLightGray` |
| Sun | `GColorBlack` | `GColorWhite` | `GColorWindsorTan` | `GColorChromeYellow` | `GColorWindsorTan` | `GColorChromeYellow` |
| Cold | `GColorDarkGray` | `GColorWhite` | `GColorDarkGray` | `GColorWhite` | `GColorDarkGray` | `GColorWhite` |
| Cloud | `GColorBlack` | `GColorWhite` | `GColorBlue` | `GColorElectricBlue` | `GColorBlue` | `GColorElectricBlue` |
| Clear Ring (night) | `GColorDarkGray` | `GColorLightGray` | `GColorDarkGray` | `GColorBabyBlueEyes` | `GColorDarkGray` | `GColorBabyBlueEyes` |
| Clear Fill | `GColorLightGray` | `GColorDarkGray` | `GColorLightGray` | `GColorBabyBlueEyes` | `GColorLightGray` | `GColorBabyBlueEyes` |
| **HEART-RATE BPM** |  |  |  |  |  |  |
| Background | `GColorWhite` | `GColorBlack` | `GColorWhite` | `GColorBlack` | `GColorCeleste` | `GColorOxfordBlue` |
| Normal | `GColorBlack` | `GColorWhite` | `GColorBlack` | `GColorWhite` | `GColorOxfordBlue` | `GColorCeleste` |
| Out-of-Range | `GColorDarkGray` | `GColorLightGray` | `GColorDarkGray` | `GColorLightGray` | `GColorDarkGray` | `GColorLightGray` |
| Elevated (`100-119`) | `GColorBlack` | `GColorWhite` | `GColorVividViolet` | `GColorYellow` | `GColorVividViolet` | `GColorYellow` |
| Critical (`>=120`) | `GColorBlack` | `GColorWhite` | `GColorRed` | `GColorRed` | `GColorRed` | `GColorRed` |

## Typography

Compact watches and Emery use Cabin SemiCondensed Medium. Gabbro uses Cabin Medium. The watch draws each label twice, with the second layer one pixel to the right, to make the text easier to read. The date looks like `Mon 14 DEC`.

| Font set | Time | Date | Metrics | Location |
| :-- | :-- | :-- | :-- | :-- |
| Compact-System | `FONT_KEY_BITHAM_42_MEDIUM_NUMBERS` | `FONT_KEY_GOTHIC_14_BOLD` | `FONT_KEY_GOTHIC_14` | `FONT_KEY_GOTHIC_14` |
| Emery-System | `FONT_KEY_LECO_60_NUMBERS_AM_PM` | `FONT_KEY_GOTHIC_18_BOLD` | `FONT_KEY_GOTHIC_18` | `FONT_KEY_GOTHIC_18` |
| Gabbro-System | `FONT_KEY_LECO_60_BOLD_NUMBERS_AM_PM` | `FONT_KEY_GOTHIC_18_BOLD` | `FONT_KEY_GOTHIC_18` | `FONT_KEY_GOTHIC_18` |
| Compact-Custom | `RESOURCE_ID_FONT_TIME_44` | `RESOURCE_ID_FONT_TEXT_14` | `RESOURCE_ID_FONT_TEXT_14` | `RESOURCE_ID_FONT_TEXT_14` |
| Emery-Custom | `RESOURCE_ID_FONT_TIME_64` | `RESOURCE_ID_FONT_TEXT_18` | `RESOURCE_ID_FONT_TEXT_18` | `RESOURCE_ID_FONT_TEXT_18` |
| Gabbro-Custom | `RESOURCE_ID_FONT_TIME_72` | `RESOURCE_ID_FONT_TEXT_20` | `RESOURCE_ID_FONT_TEXT_20` | `RESOURCE_ID_FONT_TEXT_20` |

## Current Icon Sizes

| Icon                           | Compact displays | Emery and Gabbro |
| :----------------------------- | :--------------- | :--------------- |
| Weather, steps, and heart rate | 18×18 px         | 28×28 px         |
| Charging bolt and Bluetooth    | 14×14 px         | 16×16 px         |

## Watchface Chrome

**Edge-to-edge content**

- Time and location share the same edge-to-edge text width, with a left margin and an inset on the battery-bar side.

**Location Text**

- Location stays centered under weather and date.
- The layout targets 19 characters on full displays and 17 on compact displays.
- Fit depends on the font and individual character widths.
- The place name uses the primary text color. When the name is unavailable, the label shows `---` in the out-of-range text color.

**Horizontal Rule when Battery is Vertical**

- The centered horizontal rule spans 56% of the face width and is 4 px thick on both display sizes.
- It uses primary text color and appears when the battery track runs vertically.

**Bluetooth Connection & Battery Charging Status**

- The slashed Bluetooth icon appears when the phone disconnects and clears on reconnect. A disconnect also triggers a double pulse.
- The Bluetooth icon and charging bolt sit at opposite ends of the central band. Their positions stay fixed when the battery track moves.

## Displaying Glyphs and Icons

The watch face uses heart-and-waveform, weather, walking, battery, and power icons that are easy to read at watch size.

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

The table lists the watch’s condition-code ranges, including values QA can send directly. [PKJS](../src/pkjs/index.js) maps Pebble weather plugin condition names to watch codes and skips the climate update when it cannot map the condition.

| Icon Family   | Pebble plugin                          | Watch condition code |
| :------------ | :------------------------------------- | :------------------- |
| Out-of-range  | —                                      | `<0` or `>99`        |
| Clear         | `sun`                                  | `0-1`                |
| Partly cloudy | `partly_cloudy`                        | `2`                  |
| Cloud         | `cloudy`                               | `3`                  |
| Fog           | —                                      | `4-48`               |
| Drizzle       | —                                      | `49-55`              |
| Sleet drizzle | —                                      | `56-57`              |
| Rain          | `light_rain`: `61`                     | `58-63`              |
| Heavy rain    | `heavy_rain`: `65`                     | `64-65`              |
| Heavy sleet   | `rain_and_snow`: `66`                  | `66-67`              |
| Snow          | `light_snow`: `71`, `heavy_snow`: `75` | `68-77`              |
| Showers       | —                                      | `78-81`              |
| Heavy showers | —                                      | `82`                 |
| Snow showers  | —                                      | `83-86`              |
| Thunderstorm  | —                                      | `87-99`              |

The weather glyphs use a 28×28 design grid. Drawing helpers in `substratum_renderer.c` scale them to fit smaller displays.

**Current climate glyphs**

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

- [Runtime Architecture](RuntimeArchitecture.md) for runtime ownership and update flows behind this display.
- [Watchface Implementation Flow](WatchfaceImplementationFlow.md) for implementation flow, source responsibilities, and interconnections.
- [Settings and Configuration](SettingsandConfiguration.md) for the settings catalog.
- [Validation](Validation.md) for validation contract, scenarios, and visual review evidence.
