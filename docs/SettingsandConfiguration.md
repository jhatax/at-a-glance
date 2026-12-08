# Settings and Configuration

Use this guide to change a setting and follow it from the Pebble app to the watch. The catalog gives you the defaults and accepted values. The delivery and persistence sections explain when the watch applies and saves a change.

## Adjacent

- [Product Invariants](ProductInvariants.md) for the properties settings must preserve.
- [Visual Vocabulary](VisualVocabulary.md) for the display rules affected by settings.

## Change Checklist

1. Start at the source of the value. Edit [Clay's form](../src/pkjs/config.json) for labels, options, and phone-side defaults. Use the [PKJS entry point](../src/pkjs/index.js) for form normalization, companion subscriptions, and outgoing messages.
2. Follow the value to the watch. [Settings declarations](../src/modules/settings.h) define the fields, defaults, and accepted values. [The loader](../src/modules/settings.c) handles storage. The [message parser](../src/c/ataglance_message_parser.c) reads the tuples, the [runtime boundary](../src/modules/watchface_runtime_boundary.c) applies them, and the [communications handler](../src/c/ataglance_comms_handler.c) saves persisted changes.
3. If you change a message key, rebuild and reconcile the explicit ID in [the manifest](../package.json) with generated keys, inbox sizing, PKJS, C parsing, QA helpers, and manual commands.
4. Test the behavior that changed. For a form edit, open the page, save a change, and check the watch. For a persisted setting, check it again after restart. If you change validation or storage, exercise invalid live values and saved records too.

### Test a settings change

Run `npm run test:js` to check how PKJS opens the Clay page, handles a save, and sends settings. To see the form, [install the build on an emulator](BuildandInstall.md#emulator-install) and run `pebble emu-app-config`. Check the options and defaults, save a change, and look for the expected repaint or refresh. If you changed the step goal controls, check a watch with Health and one without it. Use [Validation](Validation.md#choose-a-validation-path) to choose the watch-side checks.

## Settings Catalog

Every supported watch offers a display theme and battery placement. Only Health-capable watches offer a step goal. The watch's time format follows its system preference, and Pebble controls weather refresh and heart-rate sampling.

| Setting | Source | Watch field | Default | Accepted values | Saved on watch |
| --- | --- | --- | --- | --- | --- |
| Display mode | Clay | `display_mode` | Black on White | `0` and `1` on monochrome, `0` through `3` on color | Yes |
| Battery orientation | Clay | `battery_orientation` | Horizontal on rectangular watches, vertical on round watches | `0` horizontal, `1` vertical | Yes |
| Daily step goal | Clay | `steps_goal` | 10,000 | 1 through 32,000 | Yes on Health builds |
| Temperature unit | Pebble companion | `temp_unit` | Fahrenheit | `0` Fahrenheit, `1` Celsius | Runtime only |

Weather, location, and one-shot Health overrides are also runtime data.

## From Clay to the watch

When the user opens settings, PKJS passes Clay's URL to Pebble. When the user saves, `clay.getSettings()` stores the form values on the phone. PKJS normalizes the returned values and queues the AppMessage. Closing the form without saving sends nothing.

Clay calls the battery placements **Down the Middle** and **Along the Right Margin**. Screen shape determines the initial choice. A saved preference takes precedence. See the [settings screenshot](UserInterface.md#settings).

For a daily step goal, PKJS uses a parseable custom value first, then the preset, then the default. It clamps the result to 1 through 32,000 and sends `STEPS_GOAL`. Both form input keys stay on the phone. Clay filters the controls by Health capability. PKJS checks that active-watch information identifies a non-Aplite watch with firmware 3.8 or newer before sending the goal. C guards the path with `PBL_HEALTH`.

## PKJS Message Delivery

One Promise queue orders startup `SYNC`, Clay saves, and companion updates. Plugin callbacks compare their values when their turn starts. A queued operation ends on acknowledgment or final failure. Retries reuse the payload, with up to four attempts and delays of one, two, and three seconds.

PKJS remembers the climate, location, and unit values it delivered successfully. A later identical update is still eligible after a failed send. When a callback has no fields to send, the queue advances immediately.

## Weather Scheduling and Delivery

### Startup synchronization

PKJS sends `SYNC=1` when it becomes ready. C checks the phone connection before each reply attempt and stops on success or when the retry limit is reached. After the reply, PKJS subscribes to `weather/location` and `preferences/units` if the Plugins API is available. A repeated reply leaves the subscriptions in place. Use the Pebble app's resync action if startup retries run out.

### Weather, location, and temperature unit

- **Climate.** PKJS uses the first location from the default weather source. It sends temperature, mapped condition, and day/night together when all three are valid and any one changes. Day begins at sunrise and ends at sunset. The wire value is integer Celsius tenths from `-1600` through `1600`. C converts it to the display unit and rounds to the nearest whole degree.
- **Location.** PKJS trims and uppercases supplied text before comparing it with the last acknowledged value. Missing text keeps the current label. An empty string clears it, and the watch displays `---`. Location can change independently of climate.
- **Temperature unit.** A separate companion subscription supplies the preference. Before a unit has been acknowledged, PKJS adds Fahrenheit to a weather or location send. Once acknowledged, that fallback carries forward until a companion preference changes it. A unit update can reformat the current reading on its own.

## AppMessage and Message-Key Contract

[`package.json`](../package.json) owns the explicit IDs under `messageKeys`. The [December 7 decisions](RAID_LOG.md#december-7-2026) explain the renumbering when the two cadence settings retired.

| Key | ID | Role |
| --- | --- | --- |
| `PING` | `10000` | Retained manifest key |
| `TEMP_UNIT` | `10001` | Display unit |
| `TEMPERATURE` | `10002` | Temperature in Celsius tenths |
| `WEATHER_CONDITION` | `10003` | Climate condition |
| `IS_DAY` | `10004` | Day/night flag |
| `DISPLAY_MODE` | `10005` | Display theme |
| `STEPS_GOAL` | `10006` | Daily goal on Health builds |
| `STEPS_GOAL_PRESET` | `10007` | Clay-only input |
| `STEPS_GOAL_CUSTOM` | `10008` | Clay-only input |
| `MAYBE_CURRENT_LOCATION` | `10009` | Optional location text |
| `SYNC` | `10010` | Startup handshake |
| `BATTERY_ORIENTATION` | `10011` | Battery placement |

QA also uses two C-only keys for one-shot Health overrides. `WATCHFACE_ONESHOT_MESSAGE_KEY_BPM` is `10020` and `WATCHFACE_ONESHOT_MESSAGE_KEY_STEPS` is `10021`. See [One-Shot Health](Validation.md#one-shot-health) for the commands and value ranges.

## Runtime mutation

C loads saved settings before creating the watch face. The runtime applies valid live changes before the inbox handler attempts to save them. Temperature unit reformats the climate reading. Display theme repaints the watch face. Battery orientation changes the affected frames. A new step goal refreshes the Health display.

## Persistence

Key `4` stores display mode, battery orientation, and the step goal on Health builds. A fresh install uses defaults without writing them to flash. An accepted change to a persisted value triggers a save attempt, including when the user changes back to the default. A failed save leaves the live values in effect.

The loader prefers the current record and sanitizes loaded values before saving corrections. It can migrate readable key `2` or `3` records to key `4` and removes legacy keys after a successful replacement.

- A read failure on a correctly sized current record uses defaults for that launch and preserves the record.
- A nonempty current record of the wrong size is discarded. The loader attempts to save defaults.
- A positive short write discards the partial current record. A zero or negative write result leaves the key in place.

## Read Next

- [Runtime Architecture](RuntimeArchitecture.md) for the lifecycle and update paths.
- [User Interface](UserInterface.md) for what the settings change on the display.
- [Validation](Validation.md) for companion, emulator, and persistence checks.
