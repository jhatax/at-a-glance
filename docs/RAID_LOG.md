# RAID Log

This log records decisions, risks, assumptions, and issues that shaped _At A Glance_. Read entries in reverse date order, then follow their links to see what changed and why.

## December 21, 2026

### Use the watch clock for the startup palette

Watch testing showed a jarring flash after dark when Sunrise / Sunset started in the light theme and the first weather update switched it to the dark theme. That result supersedes the earlier startup rule. Before the first weather update, the watchface now uses `use_wallclock_is_day()` to choose the initial palette. It starts in the configured light theme from 07:00 through 18:59 local time and the configured dark theme outside those hours. Weather updates still supply day or night once they arrive. [Earlier startup decision](#the-watchface-chooses-the-palette) · [Earlier local-hours decision](#local-hours-for-missing-or-malformed-daynight) · [Watchface startup](../src/modules/watchface.c)

### Keep AppMessage retries independent

Give AppMessage initialization, startup `SYNC` replies, and settings sends separate attempt counts and timers. Each operation can try four times, starting immediately and waiting one, two, and three seconds between attempts. Keep the pending retry when a late outbox failure arrives for the same message type. A failed dictionary write alone does not schedule a retry. [Communications handler](../src/c/ataglance_comms_handler.c) · [Native regression tests](../tests/native/suites/comms.c)

### Restore Clay settings from the watch

Send current watch settings in the startup `SYNC` reply and after a successful settings save. Reserve `SYNC=1` for starting companion weather delivery. Restore the active theme and step-goal controls in Clay. Clear inactive fields so stale values cannot affect the next save. [Watch-to-Clay settings flow](SettingsandConfiguration.md#from-the-watch-back-to-clay) · [Clay round-trip tests](../tests/js/index.test.js)

### Fixed and Mixed themes are mutually exclusive

**Accepted.** `FIXED` stores one `THEME` choice. `MIXED` stores the scheduled `LIGHT_THEME` and `DARK_THEME` choices. When PKJS restores a fixed theme from the watch, it clears both scheduled choices. When it restores a mixed theme, it clears `THEME`. [Watch-to-Clay settings flow](SettingsandConfiguration.md#from-the-watch-back-to-clay) · [PKJS settings receiver](../src/pkjs/index.js)

### Pre-commit validates the staged snapshot

**Accepted.** Format a private copy of the staged tree and run the pre-commit checks from that same copy. This makes the checks reflect what Git will commit, including when a file is partially staged. Apply the formatting patch to the index only after all checks pass. [Contributor guide](Contributing.md#review-and-commit) · [Pre-commit hook](../.githooks/pre-commit)

### Read key 4 once at startup

**Accepted.** Supersedes the [earlier retry decision](#retry-a-failed-key-4-read-once). The settings loader reads a correctly sized key `4` once. On a short read or error, use defaults in memory for that launch and preserve all stored records. A nonempty key `4` of the wrong size is discarded on a best-effort basis. Try key `3`, then key `2`, and migrate the first readable record. Use defaults in memory if neither is readable. A full read or successful write of key `4` permits best-effort legacy cleanup. A later user change still triggers the usual best-effort write of the full record. [Settings loader](../src/modules/settings.c) · [Persistence](SettingsandConfiguration.md#persistence)

### Retry a failed key 4 read once

**Accepted for implementation.** If the settings loader fails to read a correctly sized key `4` record at startup, pause briefly and retry once. Use the saved settings if the retry succeeds. If it fails, leave key `4` in place and start with defaults. A later change to a persisted setting takes effect immediately and triggers the usual best-effort write of the full record. The settings loader owns the retry. This decision is closed. [Earlier key 4 recovery decision](#december-7-2026) · [Best-effort persistence](SettingsandConfiguration.md#persistence)

## December 20, 2026

### Bound polling place names by UTF-8 bytes

Trim and uppercase OpenStreetMap place names before applying a 34-byte UTF-8 limit. Stop before a character crosses the limit so the full name prefix fits the compact location buffer with its terminator. [Earlier location length decision](#location-length-follows-the-source) · [Companion delivery](SettingsandConfiguration.md#weather-location-and-temperature-unit)

### Polling send failures preserve the displayed reading

When a polling climate or Location send exhausts its AppMessage retries, resolve that operation so the other update and later polls can proceed. Only an acknowledgment updates the last-delivered reading, so a later poll can retry the same value. Keep the current watch display after a delivery failure. Send a clear when acquisition fails, following the earlier decision for each reading. This behavior is settled. Reopen it only if evidence from a supported path shows that it violates the agreed behavior. [Independent clears decision](#climate-and-location-clear-independently) · [Polling implementation](../src/pkjs/weather_location.js)

## December 19, 2026

### Minify JavaScript in the publish bundle

Keep Webpack output and debug maps for local development. In the publish copy, minify Clay's embedded settings script first, then minify the consolidated PebbleKit JS with the same pinned tool. [Earlier publish bundle decision](#qa-installs-the-publish-bundle) · [Publishing](BuildandInstall.md#publishing)

## December 18, 2026

### Steps and heart-rate bitmaps

Replace the steps footprints with a walking figure. Keep `WALK` as a bitmap resource with 18 px and 28 px variants so each display gets the approved pixels. Use opaque black and transparent pixels so the steps renderer can apply its live color. Keep the existing `ECG` heart-and-waveform bitmaps. At 18 px, thresholding the source or redrawing the waveform made the pulse harder to read. Compare bitmap candidates at watch size beside the metric they identify, then inspect the packaged result in emulator captures. [Earlier steps recoloring and BPM direction](#runtime-review-findings-resolved) · [Glyph selection](VisualVocabulary.md#glyph-and-icon-selection) · [Health glyphs](UserInterface.md#health-glyphs)

The `smoke-health` run `20261218T230756-pid3097` captured all 24 expected screenshots on Chalk, Emery, Flint, and Gabbro.

### Bluetooth bitmaps match their frames

Keep the Bluetooth disconnect icon at 14 px on compact displays and 16 px on full displays. Replace the oversized source assets with black-and-transparent bitmaps named `bt_14.png` and `bt_16.png`. The manifest selects the size and retains the `BT` resource ID. Matching the bitmap to the battery-band frame preserves the slash and rune at native size. Verify both sizes with before-and-after disconnect captures. [Watchface chrome and dispatch](#watchface-chrome-and-dispatch) · [Current icon sizes](UserInterface.md#current-icon-sizes) · [Resource manifest](../package.json) · [Bluetooth smoke plan](../qa/plans/smoke-bluetooth.scenario)

The Chalk and Emery disconnect captures from `20261218T232921-pid6899` matched the source silhouettes pixel for pixel. That run stopped during emulator reinstall. The focused Emery run `20261218T233615-pid9301` passed.

### Shared absence slash contrast

Draw the shared two-pixel absence slash across the icon for unavailable steps, heart rate, and weather. The renderer clears the diagonal with the supplied background color and chooses a legible foreground from that background. This keeps the dash geometry and contrast in one place. [Absence language](VisualVocabulary.md#absence-language) · [Shared renderer](../src/modules/substratum_renderer.c)

### Restored QA plans use the current grammar

Update restored scenarios in `qa/plans/` to the live grammar before running them by name. For `smoke-health`, change the preamble keyword from `DISPLAYS` to `THEMES` and retain the emulator, theme, and step cases. [Theme payload and QA grammar](#theme-payload-and-qa-grammar) · [Plan authoring](../qa/docs/WritingTestCasesAndPlans.md)

### Typography and overlapping text layers

Use Cabin SemiCondensed Medium for non-time text at 15 px on compact displays and 20 px on full displays. Keep Cabin Medium for time. Name font resources for their role and size so the IDs describe their use. Draw text in two layers offset horizontally by one pixel to give it more weight. Use a spaced date such as `Mon 14 DEC` for scanning. [Earlier text geometry](#per-field-text-geometry) · [Typography and resource IDs](UserInterface.md#typography)

### Platform dimensions and weather-row placement

Use compile-time display dimensions to prepare the watchface surface. Place temperature, the weather icon, and date in that order. Scale icons from one square reference grid and retain the platform-specific frame and battery geometry. [Earlier platform geometry](#reuse-architecture-not-geometry) · [Battery band decision](#battery-band-and-right-edge-clearance) · [Current layout](UserInterface.md#watch-face)

### Clay supplies numeric settings

Serialize theme, battery orientation, and step-goal controls as integers in Clay. PKJS consumes numeric values directly and uses the setting's fallback for numeric strings. A zero custom goal selects the preset. [Earlier step-goal decision](#december-7-2026) · [Settings delivery](SettingsandConfiguration.md#from-clay-to-the-watch)

### The climate module owns accepted weather values

Let the watch's climate module decide which temperature and condition values are valid for display. PKJS converts units, maps provider values for transport, and handles acquisition failures. Open-Meteo can return `weather_code=-1`. Treat that provider response as an acquisition failure and send the documented climate clear. [Day/night fallback decision](#local-hours-for-missing-or-malformed-daynight) · [Companion delivery and weather contract](SettingsandConfiguration.md#weather-location-and-temperature-unit)

### QA installs the publish bundle

Use `at-a-glance-publish.pbw` for every Python harness emulator install, including explicit installs, plan starts, and restarts. Keep the shell wipe before real plan execution and stop attempted emulators at teardown. Feed the build's SDK compiler path to the compile database generator and include existing C and header files under `src/`. [Earlier QA build compiler decision](#december-7-2026) · [Build and install](BuildandInstall.md#publishing) · [QA execution](../qa/docs/QAHarnessImplementationFlow.md#3-run-plan-steps)

## December 16, 2026

### Documentation Ontology owns scope and navigation

Retire Documentation Contracts. Keep one map for document ownership and primary reading paths. Move scope and navigation rules into Documentation Ontology and use each canonical page for its own detail. [Current rules](DocumentationOntology.md#document-scope-and-navigation) · [Earlier contract](https://github.com/jhatax/at-a-glance/blob/10762da1ae04b90d5b07ce055778b79e4999ae2a/docs/DocumentationContracts.md#adding-a-document)

## December 15, 2026

### Local hours for missing or malformed day/night

Keep a climate reading when temperature and condition are valid and day/night is missing or malformed. Use local time to report night from 7 p.m. until 7 a.m. and day from 7 a.m. until 7 p.m. Apply this rule on the phone and again on the watch if it receives an unresolved value. Keep the light-theme default for startup and an unavailable climate reading. [Companion delivery and packet contract](SettingsandConfiguration.md#weather-location-and-temperature-unit) · [Watch receive behavior](RuntimeArchitecture.md#climate-specific-transport-behavior)

### Climate and Location clear independently

A failed phone location request sends separate climate and Location clears. A failed place-name lookup can clear Location on its own. Separate messages let each reading update or clear without replacing the other. [Earlier phone-owned acquisition decision](#phone-owned-acquisition) · [Climate completeness and theme fallback](#climate-completeness-and-theme-fallback) · [Companion delivery](SettingsandConfiguration.md#weather-location-and-temperature-unit)

### Location length follows the source

Keep uppercase place names. The Pebble plugin path forwards the full trimmed short name after uppercasing. The polling fallback keeps the 15 UTF-16 code unit limit before uppercasing. The wider watch layout gives longer labels room to render. [Earlier uppercase Location decision](#uppercase-production-location-names) · [Companion delivery](SettingsandConfiguration.md#weather-location-and-temperature-unit) · [Location layout](UserInterface.md#watchface-chrome)

### Battery band and right-edge clearance

Narrow the battery span and leave room for the date beside the right-edge track. Widen the centered rule and keep both status icons anchored. Use the same band position when the horizontal track is created at launch and when it returns after an orientation change. [Earlier vertical battery geometry](#vertical-battery-geometry-follows-the-display-shape) · [Watchface chrome and dispatch](#watchface-chrome-and-dispatch) · [Current battery geometry](UserInterface.md#battery-glyphs)

### System time format travels with the clock snapshot

Keep the system 12/24-hour preference outside saved watchface settings. Capture it with local time at launch and on clock ticks. A palette repaint redraws the stored time text. [Earlier system time format decision](#system-time-format) · [Runtime event flow](RuntimeArchitecture.md#2-runtime-event-flow)

## December 14, 2026

### Watchface chrome and dispatch

Group Location, the horizontal rule, and Bluetooth under one owner with separate element paths and shared teardown. Apply event data before resolving theme and layout so a repaint can redraw without replaying a disconnect pulse. Keep the charging bolt and Bluetooth icon anchored in both orientations. [Earlier horizontal-rule ownership](#the-horizontal-rule-owns-a-dedicated-layer) · [Earlier orientation relayout](#orientation-relayout-selects-three-narrow-visual-updates) · [Runtime Architecture](RuntimeArchitecture.md#element-lifecycle) · [User Interface](UserInterface.md#watchface-chrome)

## December 13, 2026

### Climate completeness and theme fallback

Carry temperature, condition, and day/night in one climate message. Send location separately so location can still update when climate is skipped or delivery fails. Keep the last acknowledged value for each message. [Companion delivery](SettingsandConfiguration.md#weather-location-and-temperature-unit) · [JS weather tests](../tests/js/weather_location.test.js)

Use local hours when the weather plugin cannot supply usable solar times. Reserve the light-theme default for startup and for a climate reading the watch clears. Apply climate state before the watchface compares day/night, so a clear can repaint an already-dark watch. [Palette resolution](RuntimeArchitecture.md#stylist) · [Climate handling](RuntimeArchitecture.md#climate-specific-transport-behavior)

### Scheduled palette after a settings-only update

The watchface now uses stored day/night to select the palette on a theme-only repaint. A temperature-unit change redraws the stored reading and preserves day/night. On Emery, saving a scheduled pair after dark switched to Night in Oxford. Changing units then displayed `27°C` in place of `80°F` and kept the dark palette. Both cases have native regression tests. [Runtime dispatch](RuntimeArchitecture.md#2-runtime-event-flow) · [Native climate tests](../tests/native/suites/climate.c)

## December 11, 2026

### Theme payload and QA grammar

Keep AppMessage ID `10005` and rename the key to `THEME`. Give each fixed theme one bit so a scheduled pair can carry its light and dark themes in one value. Use `THEMES` in QA plan preambles and list the day theme first in pair names. [Theme values](SettingsandConfiguration.md#theme-values) · [QA plan grammar](../qa/docs/WritingTestCasesAndPlans.md)

### Theme upgrade from key 4

Key `4` has only been used in local testing. Accept theme resets or changes in those test records and keep the migration for released keys `2` and `3`. [Persistence](SettingsandConfiguration.md#persistence)

## December 10, 2026

### Weather-based theme schedule

Offer **Sunrise / Sunset** on every supported watch. Color watches offer separate light and dark choices. Black-and-white watches use black on white by day and white on black by night. The schedule is off by default. [Clay controls](../src/pkjs/config.json) · [PKJS settings](../src/pkjs/index.js)

### The watchface chooses the palette

Start with the configured light theme when a schedule is enabled. The watchface applies this startup palette before creating the climate module, when local sunrise and sunset are unknown. As weather arrives, the watchface owns theme selection and repaint. The stylist maps a concrete theme to a palette, and one refresh passes that palette to the feature modules. [Watchface](../src/modules/watchface.c) · [Layout stylist](../src/modules/layout_stylist.c)

### Weather source and solar times

Use Pebble's default weather source when the Plugins API is available. Request all available properties for the first location. For each solar time, prefer the scalar timestamp and fall back to the first daily forecast entry. Use the resulting day/night value in the complete climate update. Revise the [December 7 cadence decision](#december-7-2026) for phones without the Plugins API. Start one 30-minute polling loop and use Open-Meteo's day/night value on those phones. [PKJS weather integration](../src/pkjs/index.js) · [Polling and plugin weather](SettingsandConfiguration.md#weather-location-and-temperature-unit)

### Preserve legacy display themes

Map each old fixed theme to the same palette when migrating settings keys `2` and `3`. The existing save-before-delete rule still applies. [Persistence](SettingsandConfiguration.md#persistence) · [Native settings tests](../tests/native/suites/settings.c)

## December 9, 2026

### Follow Pebble Dark Mode proposal withdrawn

The [Sunrise / Sunset decision](#weather-based-theme-schedule) supersedes the plan to wait for Pebble's Dark Mode service. Weather supplies the schedule's day/night state. SDK availability no longer blocks this feature.

### Clear unavailable location

Revise the [December 7 location text decision](#december-7-2026). A plugin reading without a place name or a polling lookup that yields no name sends an empty location. The watch displays `---`. Weather and location can update independently. [Weather delivery](SettingsandConfiguration.md#weather-location-and-temperature-unit)

## December 7, 2026

These decisions record the transition to PebbleKit plugins and the settings, validation, and tooling work that followed. The earlier entries retain the contracts in effect when they were written.

| Decision | Accepted direction | Evidence |
| --- | --- | --- |
| Minimum step goal | Extend [Health capability filtering](#health-capability-filtering) with a minimum of one step. Clay documents the range for custom goals, PKJS clamps to that range, and C accepts goals in that range. | `a8305f0`, `f65e238`, `9594c57`, [Settings header](../src/modules/settings.h), [PKJS settings](../src/pkjs/index.js), [Clay configuration](../src/pkjs/config.json) |
| Plugin and climate validation | Extend [native execution and ownership](#native-execution-and-ownership) to check temperature text at the renderer boundary. Exercise plugin weather and preference data through production PKJS callbacks and check outgoing AppMessages. Keep real-device delivery and visual checks with the operator. | `29d61b3`, `61d3b98`, [JS tests](../tests/js/README.md), [Native climate test](../tests/native/suites/climate.c), [Validation](Validation.md) |
| Ordered plugin delivery | Extend [weather response ordering](#polling-era-weather-response-ordering) to plugin callbacks. Build and check updates when their turn starts in the shared queue. Retries reuse the request's payload, and each request finishes on acknowledgment or exhausted retries. Track acknowledged climate, location, and unit independently. An acknowledged Fahrenheit fallback carries forward until a companion preference changes it. Exhausted retries leave a later identical update eligible to send. | `9b6fd6d`, `0a9ebc3`, [PKJS entry point](../src/pkjs/index.js), [JS weather tests](../tests/js/weather_location.test.js) |
| Plugin-era AppMessage IDs | Revise the assignments from [stable message IDs](#stable-message-ids) for this change. Remove weather and heart-rate cadence keys and use the manifest's revised explicit assignments. The QA resolver follows those assignments. Battery orientation moves from `10013` to `10011`. | `3081c0f`, `1155b42`, [Manifest](../package.json), [QA resolver](../tools/harness_py/qaplanresolver.py) |
| Location text updates | Extend [uppercase production location names](#uppercase-production-location-names). Trim and uppercase supplied text before comparing it with the last acknowledged location. Missing text preserves the label. An explicit empty string clears it. Climate and location can update independently. The watch bounds the received text. | `9b6fd6d`, [PKJS entry point](../src/pkjs/index.js), [JS weather tests](../tests/js/weather_location.test.js) |
| Pebble-owned weather and health cadence | Supersede the scheduling and availability rules in [phone-owned acquisition](#phone-owned-acquisition). After the watch answers `SYNC`, PKJS subscribes to Pebble's default weather source and temperature-unit preference. Pebble owns weather refresh and heart-rate sampling cadence. App polling, connectivity probes, cached replay, and the combined weather/location clear retire with the old acquisition path. The [Health capability boundary](#health-capability-filtering) still applies to step goals. | `3544a23`, `2dbd175`, `8ddc635`, [PKJS entry point](../src/pkjs/index.js), [Clay configuration](../src/pkjs/config.json) |
| Settings key 4 and recovery | Extend [persisted format and key migration](#persisted-format-and-key-migration) and [frugal persistence](#persist-pebble-settings-frugally). Migrate keys `2` and `3` to key `4`, which stores display mode, battery orientation, and the step goal on Health builds. A fresh install uses defaults without writing them. A read failure on a correctly sized current record preserves it. A wrong-sized current record is rebuilt with defaults. A positive short write discards the partial current record. Zero or negative write results leave the key alone. | `ee0deb9`, [Settings loader](../src/modules/settings.c), [Native settings tests](../tests/native/suites/settings.c) |
| Temperature precision with plugins | Revise the Celsius-only input in the earlier temperature transport decision. Accept Celsius or Fahrenheit plugin readings and send integer Celsius tenths. C still owns conversion to the display unit and rounds to the nearest whole degree for display. | `3544a23`, [PKJS conversion](../src/pkjs/index.js), [Climate formatter](../src/modules/climate.c), [Native climate test](../tests/native/suites/climate.c) |
| QA build compiler | Extend the earlier Build access decision for the harness. `PebbleAdapter` puts the active SDK's compiler directory first on `PATH` for both Waf calls. Scope the change to those calls. | `9f15c4b`, [Build and install](BuildandInstall.md), [Pebble adapter](../tools/harness_py/pebbleadapter.py) |

## Open Risks

### Scheduled palette after a weather failure

Type: Issue Status: Fix in source, emulator confirmation pending

Emery previously stayed dark with `white-black` after an unavailable reading followed by a valid daytime reading. The current dispatch applies the clear before comparing day/night and requests repaint on the resulting transition. Recheck by sending valid night weather, the current polling clear (`temp=0 code=-1 is_day=1`), then valid daytime weather. The clear should switch to the light palette, which should stay active when the climate text returns. [Polling clear](../src/pkjs/weather_location.js) · [Repaint decision](../src/modules/watchface.c)

### Plugin weather-condition coverage

Type: Risk Status: Open

Owner: PKJS weather integration.

**December 7, 2026 update.** The [plugin source is now in use](#december-7-2026). The risk remains open. The current [condition map](../src/pkjs/index.js) has no thunderstorm mapping. Confirm which condition values Pebble supplies and what glyph coverage can be retained.

**Earlier review.** The November 23 plugin review identified missing standard mappings for weather distinctions used by the watchface, including thunderstorms. Adopting that vocabulary could remove condition detail from existing glyphs. This risk concerns the [representative WMO branch coverage](#representative-weather-qa-coverage) and [shared bolt primitive](#shared-bolt-primitive): a new source must retain the condition distinctions that drive those glyphs.

Next action: verify the current plugin contract and resolve condition mappings before adopting it as the weather source. Preserve Celsius-tenths transport and C rendering. Scheduling changes do not establish that plugin integration is complete.

## November 28, 2026

### Polling-Era Weather Response Ordering

This entry describes the polling-era queue preserved in the November 28 release. The [December 7 plugin decisions](#december-7-2026) superseded acquisition and replay and carried forward ordered delivery and acknowledgment-based state. The original entry follows.

The [historical out-of-order response entry](#weather-responses-can-arrive-out-of-order) records a superseded implementation. The current Promise chain replaces request-ID filtering, and the accepted weather/location absence decision replaces the fixed OAK fallback with an unavailable payload for both fields.

Current PKJS serializes acquisition, changed-data delivery, unavailable delivery, and cached replay in one Promise chain. Each queued operation waits for prior sends to succeed or exhaust retries. This preserves refresh order and prevents an older unavailable update from clearing newer weather and location data. [SettingsandConfiguration](SettingsandConfiguration.md#weather-scheduling-and-delivery) owns the current contract.

## November 25, 2026

This update reconciles commits after `5154e5c` on November 11, 2026, through `7adb509` on November 25, 2026, with the decisions settled in the November 25 review.

### Phone-owned acquisition

Type: Decision Status: Accepted

Commit `060a931` superseded the C-owned cadence introduced in `12aa103` and returned scheduling to PKJS to prepare for subscription-based plugins. Bidirectional `SYNC` replaced `JS_READY`, and `REFRESH` was removed. The change preserves the [narrow transport boundary](#keep-the-ataglancewatchface-boundary-narrow): C retains parsing, validation, lifecycle cleanup, state, and rendering. PKJS restores its interval from Clay storage; C’s persisted copy does not drive that schedule.

Startup synchronization stops after its bounded attempts. Recovery belongs to the user through the phone app’s resync action. The watchface does not restart itself or add indefinite retry timers. Connectivity probes before later acquisition cycles reduce phone work when updates cannot reach the watch.

The connectivity decision refines the weather/location absence decision: a failed probe preserves displayed data; acquisition failure clears both fields. Plugin adoption remains separate work, subject to the [weather-condition coverage risk](#plugin-weather-condition-coverage).

### Health capability filtering

Type: Decision Status: Accepted

The current health-configuration decision supersedes [keeping health controls visible on non-health targets](#health-settings-on-non-health-targets). Clay filters controls by capability, PKJS omits unsupported health keys, and C retains its feature guards. These checks apply the same capability boundary at configuration, transport, and runtime.

### System time format

Type: Decision Status: Accepted

Commit `d5d5c96` replaced the app-owned `TIME_FORMAT` preference with the system 12/24-hour setting, read on every time refresh. Removing the stored field required the [format migration below](#persisted-format-and-key-migration).

### Stable message IDs

Type: Decision Status: Accepted

Explicit message IDs extend the [battery-orientation key decision](#battery-orientation-default-follows-device-geometry). Preserving numeric assignments keeps existing keys stable when another key is renamed or removed. The manifest, generated mapping, and QA commands continue to share those assignments.

### Persisted format and key migration

Type: Decision Status: Accepted

This decision refines [frugal settings persistence](#persist-pebble-settings-frugally). Normal updates still write only when a validated persisted field changes. Changing the persisted format and its storage key is itself a persisted-state change, even when user preference values stay the same.

The loader writes the replacement immediately during migration and deletes the readable legacy record only after the write succeeds. A failed replacement write preserves that record for another attempt. For the incompatible layout caused by removing `TIME_FORMAT`, explicit conversion under a new key supersedes the older instruction to append fields to the existing struct. [SettingsandConfiguration](SettingsandConfiguration.md#persistence) owns the persistence contract.

### PKJS build compatibility

Type: Decision Status: Accepted

Promise chains support the [response-ordering contract](#polling-era-weather-response-ordering) within the current build. Explicit null checks and Promise chains remain the accepted forms in place of optional chaining and `async`/`await`; adding transpilation machinery requires a separate decision. This compatibility decision applies to the current toolchain. Reconsidering syntax support requires fresh toolchain evidence.

### Native execution and ownership

Type: Decision Status: Accepted

Commit `7adb509` established six native suites. `run.sh` owns selection, the consolidated suite-to-source table, compilation, process launches, and aggregate status. Clar owns registration, assertions, and case lifecycle. `discover.py` reuses Clar’s parser for listing and exact selection; runner diagnostics and Pebble replacements remain project-owned.

The native scope and test matrices extend the accepted QA-evidence decision with host-side behavioral checks. Canonical `report.json` remains the QA harness’s reporting contract, and visual signoff remains with the operator. Keeping Clar pinned and unmodified preserves its ownership of discovery and case lifecycle; project integration stays outside the dependency.

Every selection becomes one ordered list of platform, health variant, suite, and case. Generate it each run; keep saved-list input and its extra validation machinery outside the runner. Each configuration reuses one binary across isolated case processes. Diagnostics retain case context, logs, and replay commands. Suite files keep lifecycle callbacks, private helpers, and cases in a consistent order. [Native C tests](../tests/native/README.md) owns the execution and authoring contracts.

### Geometry and visual evidence

Type: Decision Status: Accepted

Native geometry checks supplement the [glyph-lab validation gate](#glyph-lab-is-the-validation-gate-for-glyph-work) and preserve the [platform-specific geometry decision](#reuse-architecture-not-geometry). The earlier [round-validation closure](#round-visual-validation-is-not-final) applies to its milestone; later geometry changes still need fresh evidence.

Native tests execute production calculations and collect all boundary violations. Expected results come from containment rules and geometric relationships, without a maintained coordinate table. A text or image frame intersecting a round screen’s edge does not alone prove visible clipping. The accepted Gabbro observations do not establish a general pixel-overflow allowance.

Native checks cover behavior and calculated geometry. They do not establish complete SDK ABI compatibility or rendered correctness. The target build and operator visual review retain those responsibilities. [Native C tests](../tests/native/README.md#inspect-calculated-geometry) records the checks and their limits.

### Settled Issues Since November 11, 2026

Status: Closed. The commits and regression coverage below record each resolution.

| Issue | Resolution | Evidence |
| --- | --- | --- |
| Removing `TIME_FORMAT` shifted persisted fields. | Read the old layout explicitly, copy retained fields, and write the new shape to key `3`. | `4dd4253`; [settings migration tests](../tests/native/suites/settings.c) |
| Migration failures could erase preferences or persist defaults. | Preserve readable key `2` until key `3` is saved successfully. Discard unreadable legacy records without persisting defaults. | `4dd4253`; [legacy read and migration write failure tests](../tests/native/suites/settings.c) |
| Cached replay could overwrite newer weather and suppress correction. | Queue replay itself and read the cache when that operation executes. | `4dd4253`; [refresh controller](https://github.com/jhatax/at-a-glance/blob/c6819c518c7bbaacb0854202b7ddfc96eba3b208/src/pkjs/weather_location.js) |
| Incomplete Promise settlement could release or stall the refresh chain. | Return delivery promises for changed data, unavailable data, and cached replay. Settle sends on success or exhausted retries before continuing. | `6b673f0`, `4dd4253`; [delivery regression tests](../tests/js/weather_location.test.js) |
| Native assertion failures or crashes could prevent later cases from running. | Use Clar cleanup for assertion failures and fresh processes for crash isolation; preserve diagnostics and continue the run. | `7adb509`; [runner regression checks](../tests/native/verify_runner.py) |

## Earlier Decision Index

Use this index to find earlier decisions by topic. The [December 7 decisions](#december-7-2026) identify the directions they extend or supersede.

| Decision | Accepted direction | Canonical evidence |
| --- | --- | --- |
| Required strata | Watchface creation requires date, time, battery, climate, and horizontal-rule strata; optional icons never gate required text. | [RuntimeArchitecture](RuntimeArchitecture.md) |
| Embedded allocation | Procedural polygon point storage uses bounded local arrays instead of heap-allocated coordinate buffers. | [Contributing](Contributing.md) |
| Runtime boundaries | `ataglance.c` adapts transport; the runtime boundary interprets facts; modules own source state and layers. | [RuntimeArchitecture](RuntimeArchitecture.md) |
| Prepared surface | `watchface` owns `WatchfaceSurface`; modules receive only narrow prepared inputs. | [WatchfaceImplementationFlow](WatchfaceImplementationFlow.md) |
| Platform geometry | Reuse the architect/stylist architecture while giving each target intentional geometry instead of uniformly scaling another device class. | [UserInterface](UserInterface.md) |
| Lifecycle failure | Keep the established Pebble lifecycle behavior unless fresh evidence reveals a crash, leak, or teardown defect. | [RuntimeArchitecture](RuntimeArchitecture.md) |
| Display default | Light mode is the product and Clay default. | [SettingsandConfiguration](SettingsandConfiguration.md) |
| Startup temperature unit | Keep `TEMP_UNIT_DEFAULT` at `TEMP_UNIT_F` (`0`) so zero-initialized settings start in Fahrenheit. Apply the Pebble companion’s explicit temperature preference when it arrives. Revisit the default in a separate behavior and documentation change. | [Settings header](../src/modules/settings.h), [PKJS entry point](../src/pkjs/index.js) |
| Health configuration | Clay filters controls, PKJS omits unsupported health settings, and C guards health paths. | [SettingsandConfiguration](SettingsandConfiguration.md) |
| Text geometry | Field widths and heights follow role, font, and target geometry; there is no uniform-width invariant. | [UserInterface](UserInterface.md) |
| Shared bolt | Charging and thunderstorm may reuse a low-level bolt primitive without sharing product semantics. | [VisualVocabulary](VisualVocabulary.md) |
| Glyph validation | Validate non-trivial glyph work with representative emulators and visual evidence before production use. | [Contributing](Contributing.md) |
| Tiny snowflakes | Reduce topology in mini frames instead of forcing large-frame detail. | [UserInterface](UserInterface.md) |
| Palette reference | The consolidated UI palette table follows active module palette code. | [UserInterface](UserInterface.md) |
| Weather scheduling | PKJS restores its saved Clay interval and schedules after completion; C owns bounded startup synchronization. | [SettingsandConfiguration](SettingsandConfiguration.md) |
| Climate/location delivery | Serialize acquisition, changed-data sends, unavailable sends, and cached replay; advance result caches after acknowledgment. | [SettingsandConfiguration](SettingsandConfiguration.md) |
| Platform time format | Read the system 12/24-hour preference on every time refresh; keep it outside persisted watchface settings. | [SettingsandConfiguration](SettingsandConfiguration.md) |
| Connectivity and data availability | Probe before acquisition. Failed probes preserve displayed data; failed acquisition clears weather and location together. | [SettingsandConfiguration](SettingsandConfiguration.md#weather-scheduling-and-delivery) |
| Startup recovery | End startup synchronization after bounded retries; the user resynchronizes through the phone app. | [SettingsandConfiguration](SettingsandConfiguration.md#startup-synchronization), [Communications handler](../src/c/ataglance_comms_handler.c) |
| Temperature transport | Request Celsius, send integer Celsius-tenths, and retain conversion and formatting in C. | [SettingsandConfiguration](SettingsandConfiguration.md), [RuntimeArchitecture](RuntimeArchitecture.md#climate-specific-transport-behavior) |
| Climate completeness in PKJS | Extend the [C climate completeness decision](#runtime-review-findings-resolved) to the sender. Send temperature, condition, and day/night together only when all three are valid. A location-only packet leaves the watch's existing climate reading in place. | [PKJS entry point](../src/pkjs/index.js), [C runtime boundary](../src/modules/watchface_runtime_boundary.c) |
| Message IDs | Assign explicit numeric IDs in the manifest and preserve existing assignments when changing keys. | [SettingsandConfiguration](SettingsandConfiguration.md#appmessage-and-message-key-contract) |
| Settings migration | A new format uses a new storage key. During load, write the converted format before deleting readable legacy storage. | [SettingsandConfiguration](SettingsandConfiguration.md#persistence), [Settings loader](../src/modules/settings.c), [Settings tests](../tests/native/suites/settings.c) |
| PKJS build compatibility | Use explicit null checks and Promise chains without adding transpilation machinery. | [PKJS entry point](../src/pkjs/index.js), [Refresh controller](https://github.com/jhatax/at-a-glance/blob/c6819c518c7bbaacb0854202b7ddfc96eba3b208/src/pkjs/weather_location.js), [Build script](../wscript) |
| Native C scope | Compile production C against narrow dependency replacements; keep test branches out of production and visual signoff with the operator. | [Native C tests](../tests/native/README.md#execution-and-ownership) |
| Native case isolation | Build once per configuration and run each case in a fresh process; continue after failures and reject stale binaries after failed builds. | [Native C tests](../tests/native/README.md#flat-run-list) |
| Native test matrices | Use the representative commit matrix for routine gates and the full matrix for platform, health, persistence, geometry, mock, or runner changes. | [Native C tests](../tests/native/README.md#run-tests) |
| Dependency integrity | Keep vendored Clar identical to a pinned upstream revision; keep integration code outside it and protect vendor files from formatters. | [Clar provenance](../tests/native/vendor/clar/UPSTREAM.md) |
| Geometry validation | Check production calculations against containment rules and geometric relationships; keep frame intersections distinct from rendered clipping. | [Native geometry checks](../tests/native/README.md#inspect-calculated-geometry) |
| Weather/location absence | Failed retrieval clears both fields through one unavailable payload; there is no fixed-location fallback. | [RuntimeArchitecture](RuntimeArchitecture.md) |
| Location presentation | Production PKJS limits locations to 15 characters and renders them uppercase; direct AppMessage and QA inputs may retain case. | [UserInterface](UserInterface.md) |
| Battery presentation | Battery state is rendered as a track rather than percentage text. | [UserInterface](UserInterface.md) |
| Build access | Direct `pebble build` remains a first-class operator flow; the harness is optional automation. | [BuildandInstall](BuildandInstall.md) |
| QA evidence | `report.json` is canonical; rendered Markdown is derived, and operator visual signoff remains human-owned. | [QAHarnessImplementationFlow](../qa/docs/QAHarnessImplementationFlow.md) |
| Release hygiene | Forced debug defines and incidental screenshots stay out of normal release commits. | [Contributing](Contributing.md) |
| Prototype shortcuts | Replace prototype shortcuts before release when they bypass established ownership. | [Contributing](Contributing.md) |
| Horizontal-rule ownership | `watchface` owns the horizontal rule as a dedicated layer with explicit lifecycle and targeted refresh. | [WatchfaceImplementationFlow](WatchfaceImplementationFlow.md) |
| Frugal settings persistence | Write on validated field changes; loading a legacy format also writes its replacement under the new key. | [SettingsandConfiguration](SettingsandConfiguration.md) |
| Display precision and best-effort persistence | Apply validated settings to the watchface immediately. Attempt to save persisted changes afterward and keep the live settings if the save fails. When migrating from a legacy key, delete legacy keys only after the replacement saves successfully. | [Live settings handler](../src/c/ataglance_comms_handler.c), [Settings loader](../src/modules/settings.c) |
| Temperature unit persistence | Keep `TEMP_UNIT` in runtime memory. A companion preference change refreshes the climate display. A change or correction to this field alone never triggers a flash write. | [Settings loader](../src/modules/settings.c), [Runtime boundary](../src/modules/watchface_runtime_boundary.c) |
| Settings validation | Sanitize on initial load; reject invalid live updates and retain the current valid value. | [SettingsandConfiguration](SettingsandConfiguration.md#runtime-mutation) |
| Orientation refresh | Orientation changes target battery, Bluetooth-icon layout, and horizontal rule; connection handling remains separate. | [RuntimeArchitecture](RuntimeArchitecture.md) |
| Dirty versus refresh | `layer_mark_dirty()` schedules a layer redraw; application refresh masks separately control state reads, frame application, visibility, and alerts. | [RuntimeArchitecture](RuntimeArchitecture.md) |
| Battery-orientation state | Settings own the preference, prepared strata carry orientation, and the battery module retains its drawing state. | [WatchfaceImplementationFlow](WatchfaceImplementationFlow.md) |
| Vertical battery geometry | Rectangular targets use nested rectangles; round targets use nested chords. Both occupy 72 percent and drain downward. | [UserInterface](UserInterface.md) |
| Battery-orientation setting | Clay key `10013` selects horizontal or vertical battery presentation. | [SettingsandConfiguration](SettingsandConfiguration.md) |
| Charging indication | The procedural bolt is the required charging indicator; color remains supporting information. | [UserInterface](UserInterface.md) |
| Editor include policy | `Completion.HeaderInsertion: Never` leaves include changes under developer control. | [`.clangd`](../.clangd) |

## Historical Log

These entries preserve decisions and issues from earlier reviews in their original context.

RAID means:

- Risk: a future problem that may occur.
- Assumption: something currently treated as true but not yet proven.
- Issue: an active problem already affecting the work.
- Decision: an accepted direction or tradeoff.

### Earlier Issue and Risk Reviews

#### Create failure paths may retain stale module state

Type: Issue Status: Closed

Module create paths now gate success on required layers/resources before retaining live surface state. Optional resources are explicitly non-fatal, and partial optional resources are cleaned up before returning success.

Decision: required text/control resources determine module success; optional icon resources may fail without failing the module when the text-bearing stratum remains usable.

#### Renderer allocation strategy in draw path

Type: Issue Status: Closed

The shared filled-polygon renderer now uses a bounded local `GPoint` array after input validation instead of heap-allocating scaled point storage in a drawing path.

Decision: accept the small bounded stack reservation because Pebble heap fragmentation is a larger draw-path risk than an explicit eight-point array.

#### Outside-in helper hardening findings

Type: Issue Status: Closed

The outside-in source review produced two accepted helper-level fixes:

- `substratum_renderer_scale_icon_coord()` now clamps scaled coordinates against the resolved icon frame dimension, not the original design-grid dimension.
- Bitmap palette mutation is explicitly documented at the helper boundary as requiring palettized PNG resources.

Decision: keep these as narrow helper hardening fixes. Do not move bitmap recolor policy into callers unless a future non-palettized resource requires a different rendering strategy.

#### Weather responses can arrive out of order

Type: Risk Status: Closed

PebbleKit JS starts weather fetches on ready and on an interval. Request ids prevent stale callbacks from applying. Geolocation denial falls back to the fixed OAK weather location, and network errors, timeouts, non-200 responses, parse failures, and malformed current-weather payloads send unavailable weather sentinels.

Decision: code-path robustness is the test for this issue. OAK remains the fixed documented weather fallback. `watchface.h` owns the C-side weather sentinel values as part of the AppMessage/runtime ingress contract, and PebbleKit JS mirrors those values manually for unavailable-weather packets.

#### Round visual validation is not final

Type: Risk Status: Closed

Round targets are present in `package.json`, and the screenshot-led visual pass has been confirmed complete for the current milestone.

Decision: no active round visual validation blocker remains for this milestone.

#### Header cleanup is deferred

Type: Issue Status: Closed

Some public module headers still expose or import symbols more broadly than the steady-state architecture should require. `layout_design.h` is now accepted as private design vocabulary for the architect/stylist boundary, but public header exposure still needs a focused audit.

Audit result:

- `layout_design.h` remains private design vocabulary for the architect/stylist boundary. Its live includes are limited to `layout_architect.c` and `layout_stylist.c`.
- `ataglance.c` has the intended app-container include boundary: Pebble, `helper.h`, and `watchface.h`.
- Feature module headers that expose `Layer*`, `GFont`, `ColorPalette`, or substrata types intentionally include Pebble and `watchface_components.h`. Those are API contract dependencies, not leakage.
- `climate_glyphs.h` no longer imports `watchface_components.h` or `watchface_debug.h`; the glyph helper contract now exposes only Pebble drawing/color types and `ClimatePalette`.
- `substratum_renderer.h` no longer exposes stale declarations for unimplemented frame helpers or private coordinate validators.
- `is_valid_design_x_coord()` and `is_valid_design_y_coord()` now have private `static` linkage in `substratum_renderer.c`.
- `substratum_renderer.h` explicitly includes `helper.h` because its public stroke-width macro intentionally uses `HELPER_CLAMP_MIN`.
- `helper.h` is accepted shared utility vocabulary. Modules and components may include it directly when they use helper macros or helper APIs; that include is not header leakage by itself.

Decision: the header cleanup finding is closed. Remaining header/API work should be opened as a new, specific finding if future audits identify a fresh boundary leak.

#### Runtime helper boundaries need audit

Type: Issue Status: Closed

The accepted runtime boundary is now:

- `watchface` owns the prepared `WatchfaceSurface`.
- Feature modules do not retain `WatchfaceSurface*`.
- Create paths receive only prepared substrata, frames, and resolved fonts.
- Refresh paths receive the shared base `ColorPalette*` plus any narrow runtime scalar they actually need, such as time format, temperature unit, or steps goal.

Decision: the shared base palette is accepted visual vocabulary, not a boundary leak. Do not split it into smaller color packets unless live code proves a real ownership problem that the current contract cannot express cleanly.

Surface-retention migration status: Done.

Feature modules no longer retain `static const WatchfaceSurface* s_surface`. The create and refresh contracts now pass narrow substrata, resolved fonts, current palettes, and runtime payloads instead of the whole prepared surface.

Completed surface-retention migration:

| Module | Create needs | Refresh needs | Callback-retained context | Remove retained `WatchfaceSurface*` by |
| --- | --- | --- | --- | --- |
| `date` | `WatchfaceTextSubstratum*`, resolved `GFont` | current `ColorPalette*` | none | retaining only the stable `text->color_role` needed to resolve the current palette color |
| `time` | `WatchfaceTextSubstratum*`, resolved `GFont` | current `ColorPalette*`, `time_format` | none | retaining only the stable `text->color_role` needed to resolve the current palette color |
| `battery` | `WatchfaceBatteryStratum*` frames | current `ColorPalette*` | current palette pointer plus track/fill/bolt frames for Pebble update procs | copying the small `track`, `fill`, and `bolt` frame values into module-owned callback context |
| `climate` | `WatchfaceTextSubstratum*`, `WatchfaceIconSubstratum*`, resolved `GFont` | current `ColorPalette*`, `temp_unit` | current copied `ClimatePalette` for the climate icon update proc | retaining text layer, icon layer state, weather source state, and current module palette copy only |
| `bpm` | `WatchfaceTextSubstratum*`, `WatchfaceIconSubstratum*`, resolved `GFont` | current `ColorPalette*` | current palette pointer for the BPM icon update proc | retaining text color role, BPM source/debug state, and current palette pointer only |
| `steps` | `WatchfaceTextSubstratum*`, `WatchfaceIconSubstratum*`, resolved `GFont` | current `ColorPalette*` | current palette pointer, bitmap, and bitmap foreground color | retaining text color role, steps source/debug state, bitmap state, and current palette pointer only |

Accepted boundary notes:

- Date and time consume the base palette to resolve role-owned text colors.
- Battery, climate, BPM, and steps derive module-owned palettes from the shared base palette and retain only the module-local state their Pebble update procs need.
- `watchface_runtime_boundary.c` still owns runtime event interpretation only; it does not construct palettes or own render policy.
- Module-specific palette migration template:

  1. Keep the full base `ColorPalette` flowing through current module refresh APIs as the accepted shared visual contract.
  2. Define a module-owned palette type for module-specific semantic colors.
  3. Define `c_dark_*_palette` and `c_light_*_palette` as `static const` values, following the `layout_stylist.c` palette-definition pattern.
  4. Select the module palette from the incoming base palette's `is_light_mode`. Do not store `is_light_mode` inside the module palette.
  5. Keep source-state interpretation inside the module. Palette selection should choose colors only; it must not decide whether a battery is low, BPM is high, or weather is available.
  6. Do not duplicate base palette colors in static module palettes. If lower drawing code needs base colors, copy them from the active base palette during refresh into the module's current palette instance.
  7. Use one vocabulary consistently within the module; climate uses `unknown` because the glyph state represents unknown weather data. In climate, the current palette's `unknown` and `default_color` are copied from `palette->unavailable_text` and `palette->primary_text`, respectively.
  8. Store only the selected/current module palette needed by Pebble update procs.
  9. Keep B/W fallback decisions for module-owned colors in the static module palette constants with `PBL_IF_COLOR_ELSE`.
  10. After each module migrates, run `git diff --check`, `pebble build`, and stage only that module's reviewed files plus this RAID log if the process changes.

Accepted climate boundary:

- `climate.c` owns climate styling policy. It defines the light/dark `ClimatePalette` templates, selects the template from the active base `ColorPalette.is_light_mode`, and copies active base colors into the current module palette during refresh.
- `climate.c` retains the active copied `ClimatePalette` because Pebble layer update procs need callback-visible colors after refresh returns.
- `climate_glyphs.c` is a rendering helper only. It receives a fully-resolved `ClimatePalette*` and must not select light/dark mode, inspect `ColorPalette`, or derive module styling policy.
- The module updates the active climate palette only when the selected template or injected base colors differ from the currently retained copy.

Validation result: `watchface.c` still owns and inspects the whole `WatchfaceSurface`; feature modules no longer retain `static const WatchfaceSurface* s_surface`.

Implementation note: date, time, battery, climate, BPM, and steps now receive narrow create inputs and current palettes on refresh. The remaining helper audit is broader than surface retention and covers style/font helper boundaries.

Next action: audit font/style helper ownership.

#### Weather glyph visual defects need a focused pass

Type: Issue Status: Closed

The screenshot grid `weather-condition-watchface-grid.png` exposed several weather glyph defects across compact and full targets. These are product/visual issues, not part of the runtime-boundary migration.

The broader split-glyph concern is closed. The original reason to consider separate compact/reference glyph paths was the complexity of scaling and rounding one glyph contract across all display classes. That risk has been reduced through hard engineering work: renderer coordinate hardening, generated glyph auditing, the `ataglance_build_test_harness.sh` flow, emulator visual passes, and real-device validation.

Decision: keep the single production glyph path for now. Do not split compact and reference weather glyphs unless a future glyph change proves the hardened single-path contract is insufficient.

Validated meta-entry:

1. Review `weather_subframe()` usage before tuning individual glyphs.
2. Review each weather glyph against compact and reference/full display classes.
3. Validate glyph changes with the test harness and real devices before closing product-visible TODOs.

Unavailable glyph decision:

- Device visual testing changed the unavailable weather slash contract. Contrast now comes from the longer segmented slash geometry, so the slash does not need to use `primary_text`. The weather unavailable slash should use `unavailable_text` to keep the unavailable icon semantically consistent while preserving legibility.

Weather color decision:

- Device visual testing rejected `GColorCobaltBlue` as too low-contrast for weather glyphs and rejected `GColorElectricBlue` as too luminescent on white backgrounds. Outdoor and dim-room device testing now drives the climate palette. Cloud, fog, drizzle, rain, and shower glyphs use module-owned climate palette colors selected for the active display mode. Snow, snow showers, and sleet use their own cold-weather palette slot so cold-weather vocabulary stays visually distinct from rain/cloud vocabulary.

Process:

1. Prototype and validate non-trivial weather glyph changes in `tools/glyph-lab` or an equivalent screenshot-led harness first.
2. Port validated glyphs into the main watchface tree one glyph at a time.
3. For each glyph, capture before/after behavior, document the geometry intent in code where it clarifies maintenance, request approval, then commit.

Resolved by harness and device validation:

- Fog/condition `45`, rain/showers/condition `80`, partly cloudy, drizzle, sleet, snowflake, light showers, and light snow showers have been fixed or materially improved and validated using the test harness and physical devices.
- The clear/sun glyph now uses an outline body instead of a filled disk.
- Light heavy showers, cloudy, and unavailable weather glyphs remain good on all platforms.

Completed code slices:

- Fog bar spacing was widened in `src/modules/climate_glyphs.c` from y positions `10/15/20` to `6/14/22` and validated through the glyph harness and device review.
- Weather colors were moved into the module-owned climate palette after device testing. Cloud/fog/rain glyph families and snow/sleet glyph families now use separate module palette slots.
- Climate glyph rendering now receives only `ClimatePalette`. The current climate palette copies `background`, `default_color`, and `unknown` from the active base palette so glyph drawing no longer depends on the broader base `ColorPalette` and base text colors do not drift.
- Rain, sleet, snow, shower, partly-cloudy, and sun glyph changes were validated through the test harness and device review.

Decision: weather glyph work is complete for the current milestone. Future weather glyph changes should reopen a specific product/visual finding with fresh harness or device evidence.

#### Documentation source-of-truth drift

Type: Issue Status: Closed

The main live documentation set has been reconciled to the current runtime, layout, palette, and product contracts. `README.md`, `ARCHITECTURE_LEDGER.md`, `RAID_LOG.md`, and `VisualVocabulary.md` now speak in current-state language rather than pre-migration backlog prose.

Decision: treat `archive/`, older review ledgers, and planning notes as historical context only. They do not reopen closed work unless a fresh source audit proves the code still has the issue.

#### Background stratum cleanup

Type: Issue Status: Closed

The stale background stratum was removed after the background layer went away. This included deleting `WatchfaceBackgroundStratum`, removing `WatchfaceSurface.background`, removing unused background palette fields, and removing `WATCHFACE_UPDATE_BACKGROUND`.

Decision: background color remains window/style state unless a real background module is restored.

#### Runtime update mask cleanup

Type: Issue Status: Closed

The unused private `WatchfaceRuntimeUpdateMask` was removed from `watchface_runtime_boundary.c`. Runtime-boundary handling no longer accumulates a mask that is discarded.

Decision: `ataglance.c` does not receive a runtime-update result. It parses transport data, calls the watchface runtime boundary, then observes pre/post settings only for persistence and HR sample-period application.

#### Battery rule vocabulary cleanup

Type: Issue Status: Closed

Battery internals now use `track` vocabulary for the horizontal battery track instead of stale `rule` names.

Decision: this was naming cleanup only; behavior and drawing policy did not change.

#### Layout architect comment cleanup

Type: Issue Status: Closed

Stale commented-out calculations were removed from `layout_architect.c`, local indentation was normalized, and the round design margin was raised to prevent Chalk icon clipping.

Decision: keep layout comments focused on current geometry contracts rather than preserving old calculation experiments inline.

#### Runtime review findings resolved

Type: Issue Status: Closed

The current runtime-boundary review found and resolved several defects before commit:

- Incomplete or malformed weather packets no longer become valid zeroed weather. Runtime now sends an atomic `ClimateUpdate` packet and sets `is_complete` only when all weather tuples parse; climate owns applying valid weather or clearing stale weather.
- The weather packet contract was renamed from parser-centric `data_parsed` to runtime-owned `is_complete`, and the boundary is documented in `climate.h` and `ARCHITECTURE_LEDGER.md`.
- The private `climate_is_day_is_valid()` predicate was restored to `static` linkage.
- Battery track fill again uses the computed battery color, preserving low/medium/charging color policy and removing the dead `fill_color` calculation.
- Steps bitmap recoloring now combines real-device glanceability with cheap repaint behavior: desired foreground is `gcolor_legible_over()` the active palette background, while mutation tracks the bitmap's current foreground color and only replaces when it changes.
- Steps availability now treats `0` as unavailable in both production and debug paths. Product decision: zero steps should render as the cockpit-style `---` panel rather than as a useful metric value.
- BPM waveform stroke width is intentionally fixed at 2px after real Flint hardware testing showed the scaled procedural glyph was not sufficiently visible. This visual change is accepted as product legibility work within the current staged slice.
- BPM icon direction remains open: prefer a real BPM icon asset over the current rendered procedural glyph when a suitable asset is found.
- The stale `watchface-runtime-boundary.md` handoff plan was archived under `archive/` so the live authority remains `ARCHITECTURE_LEDGER.md`, this RAID log, module headers, and source.

Decision: runtime supplies atomic update packets and transport completeness; feature modules own domain validity, source-state fallback, and render-specific legibility choices.

#### Final review decisions migrated

These decisions were previously recorded in `FINAL_REVIEW_LEDGER.md`; this RAID log is now their decision record.

##### Pebble lifecycle failure handling

Type: Decision Status: Accepted

Keep the existing Pebble lifecycle flow when watchface creation fails. Refresh guards and teardown behavior are sufficient unless a concrete crash, leak, or teardown defect is found.

##### Display mode defaults

Type: Decision Status: Accepted

Light mode is the product and Clay default, matching `DISPLAY_MODE_DEFAULT` in the live C settings contract.

##### Health settings on non-health targets

Type: Decision Status: Accepted

Keep the health setting visible across the shared configuration surface, with the configuration text making clear that it applies only to health-capable Pebble models. C health paths remain feature-guarded.

##### Per-field text geometry

Type: Decision Status: Accepted

Text widths and heights are per-field layout decisions. Do not force a uniform width invariant across climate, steps, BPM, or compact/full strata.

##### Shared bolt primitive

Type: Decision Status: Accepted

The battery charging and thunderstorm bolt may share a low-level glyph primitive. Keep product-specific semantics out of that renderer so reuse does not become a coupled product-level component.

##### Release build hygiene

Type: Decision Status: Accepted

Keep forced debug build defines out of normal release commits, and keep screenshots or scratch artifacts out of source commits unless explicitly chosen as documentation or release assets.

##### Representative weather QA coverage

Type: Decision Status: Accepted

Every emulator weather plan covers the fourteen real WMO codes that enter distinct current mapping branches: `0`, `2`, `3`, `45`, `51`, `56`, `61`, `65`, `66`, `71`, `80`, `82`, `85`, and `95`. This is representative branch coverage, not an exhaustive 0–99 sweep.

##### Adaptive tiny-snowflake topology

Type: Decision Status: Accepted

`draw_weather_snowflake()` reduces topology when the active frame is too small for full detail; larger frames retain the full procedural geometry. Do not force the large-frame chevrons into mini frames.

##### Palette documentation follows live source

Type: Decision Status: Accepted

The consolidated palette table in `docs/UserInterface.md` follows the active module palettes in `layout_stylist.c`, `battery.c`, `steps.c`, `bpm.c`, and `climate.c`. Update the table from those sources when palette decisions change.

### Earlier Accepted Decisions

#### Reuse architecture, not geometry

Type: Decision Status: Accepted

The code should reuse the architect/stylist/surface architecture across platforms. It should not assume that product geometry, icon dimensions, text dimensions, or spacing can be reused by scaling from another device class.

#### One prepared surface contract

Type: Decision Status: Accepted

`watchface` owns `WatchfaceSurface` storage. The architect prepares that surface from scratch and stores final geometry plus compact/full state. `watchface.c` passes only the narrow substrata, frames, fonts, palette, and runtime scalar values each feature module needs. Feature modules must not retain `WatchfaceSurface*`; Pebble update procs may retain only minimal callback context such as the active palette pointer and copied frame values.

#### Shared visual DNA across display families

Type: Decision Status: Accepted

Rectangular and round targets should feel like the same product: top steps context, dominant centered time, centered battery track, weather/date context, and bottom heart-rate context. Geometry can differ by shape.

#### Glyph lab is the validation gate for glyph work

Type: Decision Status: Accepted

Validate non-trivial glyph changes in `tools/glyph-lab` before porting them into the main watchface tree.

#### Battery text drops the percent sign

Type: Decision Status: Accepted

Battery text no longer shows `%` where battery text is used. The current primary layout uses a battery track instead of battery text.

#### Keep the ataglance/watchface boundary narrow

Type: Decision Status: Accepted

`ataglance.c` parses AppMessage transport tuples and converts them to typed runtime facts before calling narrow watchface setters. `watchface` should not parse raw dictionaries or take a shared runtime-update package unless message volume or atomic multi-field coherence makes the current setter path meaningfully worse.

#### Uppercase production location names

Type: Decision Status: Accepted

PKJS limits production location names to 15 characters, then normalizes them to uppercase before sending them to the watch. Uppercase is the intended product presentation because it is more legible in the 14-point and 16-point location fonts. Keep the expanded lowercase and Latin-1 font glyph coverage: direct AppMessage and QA inputs may use their original case, and the production presentation policy must not constrain that validation surface merely to save approximately 1 KB of font resources.

#### Replace prototype shortcuts before final code

Type: Decision Status: Accepted

A shortcut may prove a concept. Before release, replace any shortcut that bypasses an established ownership boundary with the smallest complete design. The battery-orientation work exposed two shortcuts: removing change-only persistence before reviewing its settled rationale, and drawing the horizontal rule through the root layer instead of giving it a dedicated layer.

#### The horizontal rule owns a dedicated layer

Type: Decision Status: Accepted

`watchface.c` owns the horizontal rule as a dedicated Pebble layer with a prepared frame, local-coordinate update proc, visibility, create/destroy lifecycle, and targeted update bit. Root-layer drawing would obscure that ownership and couple the rule to root repaint behavior.

#### Persist Pebble settings frugally

Type: Decision Status: Accepted

Write the persisted settings struct only when a validated persisted field changes. This policy limits writes to Pebble's flash-backed storage. Preserve the pre/post settings comparison during refactors, append new persisted fields to the struct, and document them at the persistence boundary.

#### Orientation relayout selects three narrow visual updates

Type: Decision Status: Accepted

An accepted battery-orientation change recalculates geometry once, then targets battery layout, Bluetooth layout, and the horizontal rule. The Bluetooth layout update reframes and redraws the icon. Connection-state reads and disconnect vibration remain in the connection-event path. Display-mode repaint also leaves connection behavior unchanged.

#### Pebble rendering and application refresh are separate contracts

Type: Decision Status: Accepted

`layer_mark_dirty()` schedules Pebble rendering and may cause the window hierarchy to redraw. Application refresh masks independently control service reads, source-state mutation, frame application, visibility changes, and alerts. Application code requests required refresh operations.

#### Battery orientation has one source and explicit derived state

Type: Decision Status: Accepted

`WatchfaceSettings.battery_orientation` owns the persisted preference. The layout architect receives orientation as an explicit input. `LayoutBatteryStratum` and `WatchfaceBatteryStratum` carry the calculated orientation, and the battery module copies `battery->is_vertical` directly into callback-visible state. Existing layout and module-refresh boundaries carry orientation directly.

#### Vertical battery geometry follows the display shape

Type: Decision Status: Accepted

The vertical battery occupies 72 percent of the available extent and drains downward. Rectangular targets draw a fill rectangle inside a track rectangle. Round targets draw a fill chord inside a concentric track chord. A symmetric `grect_inset()` derives the inner radial frame. Both shapes preserve equivalent behavior through shape-specific geometry.

#### Battery orientation default follows device geometry

Type: Decision Status: Accepted

Clay message key `10013` selects horizontal or vertical battery presentation. The key remains appended to the manifest-backed message-key list. Setting changes stay reconciled across Clay, generated keys, AppMessage sizing and parsing, settings, runtime dispatch, documentation, and QA commands.

#### The charging bolt is required

Type: Decision Status: Accepted

The bolt is the explicit charging indicator; color remains supporting information. Procedural drawing removes the former bitmap allocation risk. Battery-module creation requires the bolt layer and uses the established teardown path after partial creation.

#### Developers own include decisions

Type: Decision Status: Accepted

`Completion.HeaderInsertion: Never` disables automatic header insertion. Header additions and removals remain deliberate source changes reviewed against direct module dependencies. Developers retain ownership of include changes.

## Scope And Rules

- Record only decisions, risks, assumptions, or issues with durable architectural, product, platform, or validation consequences.
- Record decisions under their date, in reverse date order. Link to the earlier decision when a change extends or supersedes it.
- Name the affected contract and evidence; never use the log as the sole behavior specification.
- Keep active entries concrete: type, status, impact, owner, and next action must be clear.
- Preserve historical entries verbatim. They are a time capsule and can describe superseded behavior.
- Close or archive resolved risks and issues; do not turn the log into a general backlog.
- Link to the canonical source document instead of duplicating detailed implementation guidance.

## Adjacent

- [RuntimeArchitecture](RuntimeArchitecture.md) owns current runtime boundaries and lifecycle behavior.
- [Documentation Ontology](DocumentationOntology.md#document-scope-and-navigation) owns document scope and navigation rules.

## Read Next

- [Contributing](Contributing.md) for applying these decisions during a change.
- [Validation](Validation.md) for the evidence required to confirm a new direction.
