# Validation

Choose a check that exercises what you changed. Use local tests for behavior you can verify on the host, and use an emulator or watch when the result depends on Pebble delivery, stored settings, or the rendered display.

## Adjacent

- [Product Invariants](ProductInvariants.md) for properties to review.
- [Contributing](Contributing.md) for the change and review workflow.
- [Build and Install](BuildandInstall.md) for builds and emulator or watch installs.

## Choose a validation path

| If you changed… | Check… |
| :-- | :-- |
| Documentation | Read affected guides together. Check links, commands, examples, and Markdown. |
| Build tooling | Run the build or compiler-database path you changed. |
| Watch-face C | Run relevant native cases, build with the Pebble SDK, and exercise the behavior in an emulator (start by confirming visual placement with `aag-build-qa.sh --exec visual-refresh`) or on a watch. |
| PKJS or companion data | Run JS tests. If the change affects real delivery, exercise it through the Pebble companion. |
| Settings, AppMessage, or persistence | Run relevant native and JS cases. On the changed path, check defaults, rejected values, applied values, and restart behavior as applicable. |
| Layout, palette, glyphs, or visible state | Use the full native layout matrix for calculation changes. Execute a plan using `aag-build-qa.sh` and inspect screenshots on affected display types. |
| QA harness code | Check the affected handoff and use a real plan for runtime changes. Follow [harness validation checks](../qa/docs/QAHarnessImplementationFlow.md#check-a-harness-change). |
| A release candidate | Complete [Release Validation](#release-validation). |

## Automated tests

Run one suite from the repository root when you need a focused check:

```sh
npm run test:native
npm run test:js
npm run test:harness
```

The [Native C guide](../tests/native/README.md) shows how to select a platform or case and inspect calculated geometry. The [JS guide](../tests/js/README.md) shows how to test simulated companion events and outgoing messages. The [QA guide](../qa/README.md) explains the Python suite and emulator runs.

### Before running `npm test`

`npm test` runs the three unit suites and then runs the `visual-refresh` emulator plan. The harness runs `pebble wipe` before it resolves the plan, builds the watch face, or installs it. Run the individual unit suites above if you need to keep your emulator state.

The npm smoke script looks up `aag-build-qa.sh` on `PATH`. From the repository root, run the full sequence with the repository on `PATH` for this invocation:

```sh
PATH="$PWD:$PATH" npm test
```

You can also run the plan directly with `./aag-build-qa.sh --exec visual-refresh`. A real run of that command also wipes emulator state.

## Validation of Watch Face Functionality

### Choose an emulator plan

| Plan | When to use it |
| :-- | :-- |
| `canary` | Get a quick integrated check on Emery with both battery orientations and connection states. |
| `qa-smoke` | Check integrated inputs with Bluetooth connected on Emery, Chalk, and Flint in white and black modes. |
| [`190_features`](../qa/plans/190_features.scenario) | Review location, charging, orientation, scheduled themes, and connection states together on Emery, Chalk, and Gabbro. |
| [`visual-refresh`](../qa/plans/visual-refresh.suite) | Review both battery orientations while charging and connected, across supported scheduled themes on Emery, Chalk, Basalt, Flint, and Gabbro. |
| [`smoke-bolt`](../qa/plans/smoke-bolt.scenario) | Check charging and thunderstorm bolts across battery orientations and day/night transitions with the white-black schedule. |
| [`smoke-weather`](../qa/plans/smoke-weather.scenario) | Review weather glyphs in supported fixed themes on Emery, Chalk, Gabbro, Flint, and Basalt. |
| `pre-push-gate` | Run `visual-refresh` and `smoke-bluetooth` together. |
| [`pre-release-gate`](../qa/plans/pre-release-gate.suite) | Run representative watch face states across all seven release emulators. |
| [`release-screenshots`](../qa/plans/release-screenshots.suite) | Capture both battery orientations in each supported fixed theme on Gabbro, Emery, Chalk, Basalt, Aplite, Diorite, and Flint. |

Preview the plan and check any discards before running it. For example:

```sh
./aag-build-qa.sh --exec pre-push-gate --dry-run
./aag-build-qa.sh --exec pre-push-gate --force
```

Discards still require confirmation with `--force`. Follow the [QA README](../qa/README.md#read-results) to find the run and open its reports, logs, and images.

#### Prepare gallery captures

Install ImageMagick and run [release-prep.py](../tools/release-prep.py) from the repository root. It runs `release-screenshots` for both battery orientations. The harness asks you to confirm any capability discards before continuing.

```sh
brew install imagemagick
brew info imagemagick
python3 tools/release-prep.py
```

To use captures from a passing run you've already inspected, replace `RUN_ID` with its run directory name:

```sh
python3 tools/release-prep.py --run-dir qa/qa-runs/RUN_ID
```

The script saves captures from all seven emulators in the run's `release-ready/` folder. It copies Aplite, Basalt, and Diorite captures as recorded. It masks the outer corners on Chalk and Gabbro, crops one pixel from each Flint edge, and increases Emery brightness by 20%. It selects the second capture in each battery orientation for Gabbro Oxford, Emery White, Chalk Celeste, and Flint Black. Review the eight images in the [watch face gallery](UserInterface.md#watch-face), which shares those files with the README.

### Check a specific behavior

Install the build on the emulator before sending commands. The [AppMessage key table](SettingsandConfiguration.md#appmessage-and-message-key-contract) explains numeric IDs below.

#### Battery

```sh
pebble emu-battery --emulator emery --percent 19
pebble emu-battery --emulator emery --percent 75 --charging
```

Check that the fill shows each level and the charging bolt appears when plugged in.

#### Battery Orientation

Start with a fresh settings record when checking defaults. Rectangular displays start horizontal and round displays start vertical. Send a change on each shape:

```sh
pebble send-app-message --emulator emery --int 10011=1
pebble send-app-message --emulator gabbro --int 10011=0
```

Check that the bar moves without restarting the watch face and that the horizontal rule appears only with vertical placement. Check the charge level in both orientations. When visible, the charging bolt and Bluetooth icon should stay in place. Restart and confirm the saved placement returns.

#### Bluetooth and repaint

Use [smoke-bluetooth](../qa/plans/smoke-bluetooth.scenario) for connection-state screenshots. While disconnected, change the theme and confirm the icon stays visible. Reconnect and confirm it clears. Use the [native climate suite](../tests/native/README.md#execution-and-ownership) to verify repaint never calls the vibration API. Check the double pulse on a watch when validating the haptic experience.

For a cold-start check, save vertical battery placement and reopen the watch face while charging and disconnected. Before the first minute tick, confirm that time, date, the charging bolt, and the disconnect icon are visible.

#### Weather and Theme

```sh
pebble send-app-message --emulator emery --int 10002=700 10003=95 10004=0
pebble send-app-message --emulator emery --int 10002=700 10003=95 10004=1
pebble send-app-message --emulator emery --int 10005=8
pebble send-app-message --emulator emery --int 10005=1
```

Check the climate glyph at each input and confirm that switching from Night in Oxford to Black on White preserves the reading. Direct input also lets you exercise glyphs outside the current plugin mapping.

To check Sunrise / Sunset, run these commands in order. The watch should show Black on White, then White on Black, then Black on White. Repeat on Flint for monochrome coverage.

```sh
pebble send-app-message --emulator emery --int 10005=5 10002=265 10003=0 10004=1
pebble send-app-message --emulator emery --int 10002=265 10003=0 10004=0
pebble send-app-message --emulator emery --int 10002=280 10003=0 10004=1
```

The [smoke-theme plan](../qa/plans/smoke-theme.scenario) runs the same sequence on both emulators and captures each state.

#### Weather and Location State

Run these in order:

```sh
pebble send-app-message --emulator emery --int 10001=0 10002=265 10003=0 10004=1 --string 10009=OAKLAND
pebble send-app-message --emulator emery --int 10001=1
pebble send-app-message --emulator emery --string '10009='
pebble send-app-message --emulator emery --int 10002=265
```

The unit change reformats the reading and keeps the location. The empty location displays `---` and keeps the climate reading. The last command sends a partial weather packet directly to C and clears the climate reading.

#### One-Shot Health

```sh
pebble send-app-message --emulator emery --int 10020=72
pebble send-app-message --emulator emery --int 10021=8500
pebble send-app-message --emulator emery --int 10020=0
pebble send-app-message --emulator emery --int 10021=0
```

Each override applies to one health refresh. BPM accepts 1 through 480 and steps accept 1 through 100,000. Zero or another out-of-range value clears the queued override and refreshes from HealthService.

#### Config Page

Run `npm run test:js` to check how PKJS opens the Clay page, handles a save, and sends settings. On a running emulator, open the form with this command.

```sh
pebble emu-app-config
```

Check options and defaults against the [settings catalog](SettingsandConfiguration.md#settings-catalog). Confirm that the form shows the fixed theme picker and battery placement. Turn on **Sunrise / Sunset** and confirm that the fixed picker hides. On a color watch, choose a light and a dark theme. On a monochrome watch, confirm the schedule has no pair pickers. Save a change and check for the expected repaint or refresh.

On a Health-capable watch, save a custom goal of one step. On a watch without Health, confirm that no goal controls appear. Close the form without saving and confirm the watch keeps its settings.

#### System Time Format

Select each time format in the watch's system settings. Check it at startup and on the next minute tick. In 12-hour mode, a single-digit hour has no leading zero.

### Check the phone companion

Install on a watch and connect through the Pebble app. Check that weather arrives after startup sync and that changing the companion's temperature unit reformats the current reading. Save a fixed theme, a scheduled pair, or a battery placement in Clay and check the choice after restart. For a scheduled pair, check that the light theme appears at startup and that a subsequent weather update applies the active day or night theme.

For startup recovery, disconnect before C replies to `SYNC`. Confirm disconnected attempts count toward the retry limit without sending. Reconnect during the retry window to check that the reply can send. If all retries fail, use the Pebble app's resync action.

### Inspect a debug build

For layer bounds, glyph bounds, and other debug output, enable the optional `ATAGLANCE_DEBUG=1` define in `wscript`. Disable it again for a normal release build.

## Review the evidence

Say what changed, which test or command you used, where to find a report or screenshots, and what still needs a check. A successful build, send, or plan step confirms that operation. Inspect screenshots or check the watch yourself for visual signoff.

## Release Validation

Run the release plan to build and install the release candidate on the plan’s emulators.

```sh
./aag-build-qa.sh --exec pre-release-gate
```

Review screenshots for battery, weather, location, Health, and display modes. The suite runs weather and location updates on all seven emulators. It also runs integrated states with both battery orientations and an individual Health update on Health-capable emulators. Use focused checks above to check battery orientation on Aplite. Check the Clay page, defaults, palette changes, and settings after restart. Verify weather and location through the phone companion. Include a hardware install check when the release needs one, and record any checks you couldn't run. Use [Publishing](BuildandInstall.md#publishing) to select the upload PBW.

## Read Next

- [Native C tests](../tests/native/README.md) for focused cases and geometry diagnostics.
- [JS tests](../tests/js/README.md) for companion behavior and retry cases.
- [QA README](../qa/README.md) for running plans and reading results.
