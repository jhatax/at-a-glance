# Settings and Configuration

Use this guide to change a setting and follow it from the Pebble app to the watch. The catalog lists defaults and accepted values. Sections on delivery and persistence explain when the watch applies and saves a change.

## Adjacent

- [Product Invariants](ProductInvariants.md) for properties settings must preserve.
- [Visual Vocabulary](VisualVocabulary.md) for display rules affected by settings.

## Change Checklist

1. Start at the source of the value. Edit [Clay's form](../src/pkjs/config.json) for labels, options, and phone-side defaults. Use the [PKJS entry point](../src/pkjs/index.js) for form normalization, companion subscriptions, and outgoing messages.
2. Follow the value to the watch. [Settings declarations](../src/modules/settings.h) define settings fields, defaults, and accepted values. [The loader](../src/modules/settings.c) handles storage. The [message parser](../src/c/ataglance_message_parser.c) reads message tuples, the [runtime boundary](../src/modules/watchface_runtime_boundary.c) applies them, and the [communications handler](../src/c/ataglance_comms_handler.c) saves persisted changes.
3. If you change a message key, rebuild and reconcile the explicit ID in [the manifest](../package.json) with generated keys, inbox sizing, PKJS, C parsing, QA helpers, and manual commands.
4. Follow [Clay config page checks](Validation.md#config-page) for form changes. Check persisted settings after restart. If you change validation or storage, exercise invalid live values and saved records too.

## Settings Catalog

Every supported watch offers a display theme and battery placement. Only Health-capable watches offer a step goal. The watch's time format follows its system preference. Pebble controls heart-rate sampling.

| Setting | Source | Watch field | Default | Accepted values | Saved on watch |
| --- | --- | --- | --- | --- | --- |
| Display theme | Clay | `theme` | Black on White, schedule off | See [Theme values](#theme-values) | Yes |
| Battery orientation | Clay | `battery_orientation` | Horizontal on rectangular watches, vertical on round watches | `0` horizontal, `1` vertical | Yes |
| Daily step goal | Clay | `steps_goal` | 10,000. A fresh Clay form shows that preset and leaves the custom field blank. | 1 through 32,000 | Yes on Health builds |
| Temperature unit | Pebble companion | `temp_unit` | Fahrenheit | `0` Fahrenheit, `1` Celsius | Runtime only |

Weather, location, and one-shot Health overrides are also runtime data.

## From Clay to the watch

When the user opens settings, PKJS passes Clay's URL to Pebble. When the user saves, `clay.getSettings()` stores values from that form on the phone. Clay stores theme choices, battery orientation, and step-goal inputs as integers. PKJS uses numeric values directly and queues the AppMessage. Numeric strings take the same fallback as other invalid values. Closing the form without saving sends nothing.

### Theme values

With **Sunrise / Sunset** off, Clay shows the fixed theme picker. Turning it on hides that picker and shows separate light and dark choices on color watches. Monochrome watches use the built-in pair. PKJS enables the schedule controls when all three Clay schedule keys are available.

PKJS sends one `THEME` value to the watch. A scheduled pair combines one numeric light value and one numeric dark value with bitwise OR. A numeric string in either picker leaves the fixed theme selection in effect if present. PKJS removes the schedule toggle and pair picker keys before sending.

| Fixed theme or scheduled pair (day / night) | Value | Watch support |
| ------------------------------------------- | ----- | ------------- |
| Black on White                              | `1`   | All           |
| Clear as Celeste                            | `2`   | Color         |
| White on Black                              | `4`   | All           |
| Night in Oxford                             | `8`   | Color         |
| Black on White / White on Black             | `5`   | All           |
| Clear as Celeste / White on Black           | `6`   | Color         |
| Black on White / Night in Oxford            | `9`   | Color         |
| Clear as Celeste / Night in Oxford          | `10`  | Color         |

### Battery placement and step goal

Clay calls its battery placements **Down the Middle** and **Along the Right Margin**. Screen shape determines the initial choice. A saved preference takes precedence. See the [settings screenshot](UserInterface.md#settings).

A non-zero numeric custom goal overrides the preset. Leave the custom field blank or clear it to use the selected preset. Clay serializes the blank field as numeric `0`. PKJS clamps a numeric goal to 1 through 32,000 and uses 10,000 when the selected value is missing or nonnumeric. It sends the result as `STEPS_GOAL`. Both form input keys stay on the phone. Clay filters its controls by Health capability. PKJS checks that active-watch information identifies a non-Aplite watch with firmware 3.8 or newer before sending the goal. C guards the path with `PBL_HEALTH`.

## From the watch back to Clay

The watch sends its current settings with the startup `SYNC` reply and again after a changed setting saves successfully. The settings update has no `SYNC` key. PKJS stores the supplied values on the phone for the next time Clay opens.

- **Theme.** A fixed theme arrives as `THEME`. PKJS sets the Sunrise / Sunset toggle to Boolean `false` and clears both scheduled choices. A scheduled theme arrives as `THEME_MIXED=1` with `LIGHT_THEME` and `DARK_THEME`. PKJS sets the toggle to Boolean `true`, restores the pair, and clears the fixed choice.
- **Battery placement.** PKJS restores the value from `BATTERY_ORIENTATION`.
- **Daily step goal.** Health builds send one numeric `STEPS_GOAL`. If the value matches a preset, PKJS restores that preset and blanks the custom field. Otherwise it restores the custom value and blanks the preset.

The watch retries AppMessage setup, startup replies, and settings updates separately. Each gets up to four attempts, with waits of one, two, and three seconds before the retries. [Watch-side retry code](../src/c/ataglance_comms_handler.c)

## PKJS Message Delivery

One Promise queue orders startup `SYNC`, Clay saves, and companion updates. Plugin callbacks compare their values when their turn starts. A queued operation ends on acknowledgment or final failure. Retries reuse the payload, with up to four attempts and delays of one, two, and three seconds. The polling reachability check allows three attempts.

PKJS remembers climate, location, and unit values it delivered successfully. A later identical update is still eligible after a failed send. When a callback has no fields to send, the queue advances immediately.

See [Promise request chaining](../LessonsLearned/PromiseRequestChaining.md) for a worked example of when a Promise chain advances.

## Weather Scheduling and Delivery

### Startup synchronization

PKJS sends `SYNC=1` when it becomes ready. C checks the phone connection before each reply attempt and stops on success or when the retry limit is reached. After the reply, PKJS subscribes to `weather/location` and `preferences/units` on phones with the Plugins API. On phone apps without the Plugins API, PKJS starts one polling loop. Each cycle checks watch reachability with `PING`, gets the phone’s location, fetches Open-Meteo weather, and then checks the place name. It schedules the next cycle 30 minutes after the current cycle finishes. A repeated reply keeps existing subscriptions or the polling loop active. Use the Pebble app's resync action if startup retries run out.

### Weather, location, and temperature unit

The watch's climate module owns the accepted ranges. It accepts `TEMPERATURE` in integer Celsius tenths from `-1600` through `1600` and an integer `WEATHER_CONDITION` from `0` through `99`. PKJS converts units and maps provider values for transport. The companion normally also sends `IS_DAY` as `1` for day or `0` for night. The watch converts temperature to the display unit and rounds to the nearest whole degree.

The [day/night fallback decision](RAID_LOG.md#local-hours-for-missing-or-malformed-daynight) keeps valid temperature and condition when day/night is missing or malformed. Both PKJS weather paths use the phone's local clock when they need the fallback. The watch uses its own local clock if `IS_DAY` is still missing or invalid. Local time from 07:00 through 18:59 counts as day.

- **Pebble weather plugin.** PKJS uses the first location from Pebble's default weather source. For each solar time, it prefers the single timestamp and falls back to the first daily forecast entry. Day runs from sunrise until sunset. If those times are missing, invalid, or out of order, PKJS uses local hours. PKJS skips the climate update if the temperature fails conversion or falls outside the accepted range, or if it cannot map the condition. It still checks the place name.
- **Open-Meteo polling.** PKJS uses the provider's `is_day` when it is `0` or `1` and uses local hours otherwise. The poller requires a finite nonnegative weather code and a temperature that converts to finite Celsius tenths. The watch checks the resulting values against its accepted ranges. Open-Meteo can return `weather_code=-1`. The poller treats this response as an acquisition failure and sends the climate clear below.
- **Climate clear.** The polling path signals unavailable climate with `TEMPERATURE=0`, `WEATHER_CONDITION=-1`, and `IS_DAY=1`. The watch clears the climate reading and uses the light theme if a schedule is active.
- **Location.** PKJS sends location in its own AppMessage. The Pebble plugin path trims and uppercases the short place name. The polling fallback looks up an OpenStreetMap name when it has no cached name or when either latitude or longitude has changed by at least 0.02° from its cached position. It trims and uppercases the returned name, then keeps up to 34 UTF-8 bytes. The cut falls at a Unicode code point boundary. PKJS uses an empty string to clear the watch label to `---` when a reading has no usable name or the polling lookup fails.
- **Temperature unit.** A separate companion subscription supplies the preference. Until a unit has been acknowledged, PKJS adds Fahrenheit to a plugin climate message. A later preference update can reformat the current reading on its own. Polling uses the watchface's Fahrenheit default.

## AppMessage and Message-Key Contract

[`package.json`](../package.json) owns explicit IDs under `messageKeys`. See [December 7 decisions](RAID_LOG.md#december-7-2026) for renumbering after both cadence settings retired.

| Key | ID | Role |
| --- | --- | --- |
| `PING` | `10000` | Checks watch reachability before a polling cycle |
| `TEMP_UNIT` | `10001` | Display unit |
| `TEMPERATURE` | `10002` | Temperature in Celsius tenths |
| `WEATHER_CONDITION` | `10003` | Climate condition |
| `IS_DAY` | `10004` | Day/night flag |
| `THEME` | `10005` | Fixed theme or scheduled pair sent to the watch, fixed theme sent back to Clay |
| `STEPS_GOAL` | `10006` | Daily goal in both directions on Health builds |
| `STEPS_GOAL_PRESET` | `10007` | _Clay-only input_ |
| `STEPS_GOAL_CUSTOM` | `10008` | _Clay-only input_ |
| `MAYBE_CURRENT_LOCATION` | `10009` | Optional location text |
| `SYNC` | `10010` | Startup handshake |
| `BATTERY_ORIENTATION` | `10011` | Battery placement in both directions |
| `LIGHT_THEME` | `10012` | Daytime choice sent from the watch to Clay |
| `DARK_THEME` | `10013` | Nighttime choice sent from the watch to Clay |
| `THEME_MIXED` | `10014` | Sunrise / Sunset flag sent from the watch to Clay |

QA also uses two C-only keys for one-shot Health overrides. `WATCHFACE_ONESHOT_MESSAGE_KEY_BPM` is `10020` and `WATCHFACE_ONESHOT_MESSAGE_KEY_STEPS` is `10021`. See [One-Shot Health](Validation.md#one-shot-health) for commands and value ranges.

## Runtime mutation

C loads saved settings before creating the watch face. The runtime applies valid live changes before the inbox handler attempts to save them. Temperature unit reformats the climate reading. A theme change repaints the watch face. A day/night change can also repaint when a scheduled pair is active. Battery orientation moves the battery track and changes horizontal-rule visibility. A new step goal refreshes steps. [Runtime event flow](RuntimeArchitecture.md#2-runtime-event-flow)

## Persistence

Key `4` stores the fixed theme or scheduled pair, battery orientation, and the step goal on Health builds. A fresh install uses defaults without writing them to flash. An accepted change to a persisted value triggers a save attempt, including when the user changes back to the default. A failed save keeps current live values in effect.

The loader prefers the current record and sanitizes loaded values before saving corrections. When it migrates key `2` or `3`, it maps old values `0, 1, 2, 3` to `1, 4, 2, 8` respectively, subject to color support. It attempts to remove legacy keys after a full read of key `4` or a successful migration write. Older key `4` records go through current-value validation directly. See [Theme upgrade from key 4](RAID_LOG.md#theme-upgrade-from-key-4).

- The loader reads a correctly sized current record once. A short read or error uses defaults for that launch and preserves all stored records.
- If the current record has a nonzero wrong size, the loader attempts to delete it and looks for a readable legacy record. If neither legacy key can be read, it uses defaults in memory and skips the write.
- A positive short write discards the partial current record. A zero or negative write result leaves the key in place.

## Read Next

- [Runtime Architecture](RuntimeArchitecture.md) for lifecycle and update paths.
- [User Interface](UserInterface.md) for what the settings change on the display.
- [Validation](Validation.md) for companion, emulator, and persistence checks.
