# Validation

Made a change? Pick a check below. Use local tests for code you can verify on your computer. Use an emulator or watch to see what shows up on the screen or check what happens after a restart.

## Adjacent

- [Product Invariants](ProductInvariants.md) for properties to review.
- [Contributing](Contributing.md) for the change and review workflow.
- [Build and Install](BuildandInstall.md) for builds and emulator or watch installs.

## Choose a validation path

| If you changed… | Check… |
| :-- | :-- |
| Documentation | Read affected guides together. Check links, commands, examples, and Markdown. |
| Build tooling | Run the build or compiler-database path you changed. |
| Watch-face C | Run relevant native cases, build with the Pebble SDK, and exercise the behavior on an emulator or watch. Use the [emulator plans](#choose-an-emulator-plan) for repeatable checks. |
| PKJS or companion data | Run JS tests. For changes to what the phone sends, [check the phone companion](#check-the-phone-companion). |
| Settings, AppMessage, or persistence | Run relevant native and JS cases. On the changed path, check defaults, rejected values, applied values, and restart behavior as applicable. |
| Layout, palette, glyphs, or visible state | Use the full native layout matrix for calculation changes. Execute a plan using `aag-build-qa.sh` and inspect screenshots on affected display types. |
| QA harness code | Check the affected handoff and use a real plan for runtime changes. Follow [harness validation checks](../qa/docs/QAHarnessImplementationFlow.md#check-a-harness-change). |
| A release candidate | Complete [release validation](#release-validation-readiness-and-screenshots). |

## Automated tests

Pick a suite and run it from the repository root.

| To check… | Run | More examples |
| :-- | :-- | :-- |
| Watch face C and layout | `npm run test:native` | [Native C tests](../tests/native/README.md) |
| Phone events and outgoing messages | `npm run test:js` | [JavaScript tests](../tests/js/README.md) |
| QA plans, execution, and reports | `npm run test:harness` | [QA harness tests](../qa/README.md#add-a-plan-or-test-the-harness) |

The Python suite needs Pebble Tool and an active SDK. Each guide shows how to run a single case.

### Before running `npm test`

Complete [Developer Setup](BuildandInstall.md#developer-setup) first. `npm test` runs all three unit suites, then runs `visual-refresh`. That plan clears installed apps and saved state for every emulator in the active SDK before it builds or asks for confirmation. To keep that state, pick a unit suite from the table above.

Run from the repository root. Adding `$PWD` to `PATH` lets npm find `aag-build-qa.sh`.

```sh
PATH="$PWD:$PATH" npm test
```

To run just the emulator check, pick `visual-refresh` below.

## Check the phone companion

Run these checks when you change weather, location, or settings sync, or when you’re testing a release. Emulator plans send test values directly. A phone and watch let you check that the Pebble app delivers the real data.

[Install the build on your watch](BuildandInstall.md#watch-install), connect it to the Pebble app, and allow location access.

- **Weather and location.** Open the watch face and wait for a reading and a place name. If the phone app has the Plugins API, change the temperature unit and check that the current reading switches units. For the polling fallback, check that the name refreshes after you move far enough for a new lookup. [When a lookup runs](SettingsandConfiguration.md#weather-location-and-temperature-unit)
- **Settings.** Change the theme or battery placement in the Pebble app. Check that the watch updates. Restart the watch face and reopen settings. The watch and the form should both show the saved choice.
- **Sunrise / Sunset.** Save a scheduled theme and restart the watch face. Before weather arrives, check that the watch starts in the light theme from 07:00 through 18:59 local time and the dark theme outside those hours. After dark, check that the watch stays in the dark theme without a light flash when the first weather reading reports night.

If weather never arrives, try the Pebble app’s resync action. To check how the watch retries a failed sync, run the native communications suite. It covers a disconnect, a reconnect while retries are still running, and a fresh `SYNC` after retries run out.

```sh
npm run test:native -- --suite comms
```

## Validation of Watch Face Functionality

### Choose an emulator plan

| Plan | When to use it |
| :-- | :-- |
| [`canary`](../qa/plans/canary.scenario) | Get a quick integrated check on Emery with both battery orientations and connection states. |
| [`qa-smoke`](../qa/plans/qa-smoke.matrix) | Check integrated inputs with Bluetooth connected on Emery, Chalk, and Flint in white and black modes. |
| [`190_features`](../qa/plans/190_features.scenario) | Review location, charging, orientation, scheduled themes, and connection states together on Emery, Chalk, and Gabbro. |
| [`visual-refresh`](../qa/plans/visual-refresh.suite) | Review both battery orientations while charging and connected, across supported scheduled themes on Emery, Chalk, Basalt, Flint, and Gabbro. |
| [`smoke-bolt`](../qa/plans/smoke-bolt.scenario) | Check charging and thunderstorm bolts across battery orientations and day/night transitions with the white-black schedule. |
| [`smoke-health`](../qa/plans/smoke-health.scenario) | Review extreme Health inputs and their rendering on Flint, Chalk, Emery, and Gabbro. |
| [`smoke-weather`](../qa/plans/smoke-weather.scenario) | Review weather glyphs in supported fixed themes on Emery, Chalk, Gabbro, Flint, and Basalt. |
| [`pre-push-gate`](../qa/plans/pre-push-gate.suite) | Run `visual-refresh` and `smoke-bluetooth` together. |
| [`pre-release-gate`](../qa/plans/pre-release-gate.suite) | Run representative watch face states across all seven release emulators. |
| [`release-screenshots`](../qa/plans/release-screenshots.suite) | Capture both battery orientations in each supported fixed theme on Gabbro, Emery, Chalk, Basalt, Aplite, Diorite, and Flint. |

Start with a preview. It shows which steps can run and which the harness will skip, without changing emulator state.

```sh
./aag-build-qa.sh --exec pre-push-gate --dry-run
```

If the preview looks right, run the plan. This clears emulator state before asking you to confirm any skipped items, even with `--force`.

```sh
./aag-build-qa.sh --exec pre-push-gate --force
```

Open the run’s summary and screenshots. A passing run means the steps finished and the expected screenshots were captured. Look at the images to see whether the watch face looks right. [Find a run and its files](../qa/README.md#read-results)

#### Prepare gallery captures

Install ImageMagick, then choose whether to take new screenshots or use a run you already checked. Run the commands from the repository root.

```sh
brew install imagemagick
brew info imagemagick
```

**Take new screenshots.** This runs `release-screenshots` for both battery positions. It clears emulator state before the plan runs.

```sh
python3 tools/release-prep.py
```

**Use an existing run.** Replace `RUN_ID` with the directory name of a passing `release-screenshots` run.

```sh
python3 tools/release-prep.py --run-dir qa/qa-runs/RUN_ID
```

The script puts the finished images in the run’s `release-ready/` folder and updates the eight screenshots shared by the README and UI guide. For the gallery, it takes the capture after the Bluetooth change for each battery position and selected theme. Open the [watch face gallery](UserInterface.md#watch-face) to check what changed.

**What the script changes**

- Chalk and Gabbro get transparent corners.
- Flint loses one pixel from each edge.
- Emery gets 20% brighter.
- Aplite, Basalt, and Diorite are copied as captured.

### Check a specific behavior

[Install the build on your emulator](BuildandInstall.md#emulator-install), then pick the check you need. If you’re changing a message, use the [AppMessage key table](SettingsandConfiguration.md#appmessage-and-message-key-contract) to look up its ID.

#### Battery

```sh
pebble emu-battery --emulator emery --percent 19
pebble emu-battery --emulator emery --percent 75 --charging
```

Check that the fill shows each level and the charging bolt appears when plugged in.

#### Battery Orientation

1. If you’re checking defaults, start with fresh settings. Emery starts with a horizontal bar. Gabbro starts with a vertical bar.
2. Switch the placement on each watch. Use `aplite` in place of `emery` to check Aplite before a release.

   ```sh
   pebble send-app-message --emulator emery --int 10011=1
   pebble send-app-message --emulator gabbro --int 10011=0
   ```

3. Check that the bar moves right away and still shows the same charge. The horizontal rule should appear only with the vertical bar. If the charging bolt or Bluetooth icon is visible, it should stay in place.
4. Restart the watch face. The bar should return to the position you saved.

#### Bluetooth and repaint

Run `./aag-build-qa.sh --exec smoke-bluetooth` for before-and-after screenshots on Emery and Flint. To check how the icon behaves through a theme change:

1. Disconnect and confirm the icon appears.
2. Change the theme while disconnected. The icon should stay visible.
3. Reconnect and check that the icon clears.

- **Cold start.** Save vertical battery placement, then reopen the watch face while plugged in and disconnected. Before the next minute tick, look for the time, date, charging bolt, and disconnect icon.
- **Vibration.** Disconnect a real watch to feel the double pulse. Run `npm run test:native -- --suite climate` to check that repainting doesn’t call the vibration API again.

#### Weather and Theme

Run `./aag-build-qa.sh --exec smoke-theme` to see Black on White, White on Black, and then Black on White again on Emery and Flint. For a manual check of the storm glyph and fixed themes, run the commands one at a time.

```sh
# Show a thunderstorm at night, then in daylight.
pebble send-app-message --emulator emery --int 10002=700 10003=95 10004=0
pebble send-app-message --emulator emery --int 10002=700 10003=95 10004=1
# Switch to Night in Oxford, then Black on White.
pebble send-app-message --emulator emery --int 10005=8
pebble send-app-message --emulator emery --int 10005=1
```

Look for the storm bolt in both day and night. After each theme change, make sure the temperature and storm glyph are still there.

#### Weather and Location State

1. Send a clear daytime reading in Fahrenheit with `OAKLAND` as the place name. Check that you see both.

   ```sh
   pebble send-app-message --emulator emery --int 10001=0 10002=265 10003=0 10004=1 --string 10009=OAKLAND
   ```

2. Switch to Celsius. The temperature should change units and `OAKLAND` should stay.

   ```sh
   pebble send-app-message --emulator emery --int 10001=1
   ```

3. Clear the place name. It should show `---` while the weather stays visible.

   ```sh
   pebble send-app-message --emulator emery --string '10009='
   ```

4. Send a temperature without a condition code. The weather reading should clear.

   ```sh
   pebble send-app-message --emulator emery --int 10002=265
   ```

#### One-Shot Health

Use `./aag-build-qa.sh --exec smoke-health` to see a range of step and heart-rate values. To try your own values, run these commands one at a time on a Health-capable emulator.

```sh
# Show 72 BPM and 8,500 steps.
pebble send-app-message --emulator emery --int 10020=72
pebble send-app-message --emulator emery --int 10021=8500
# Return to HealthService readings.
pebble send-app-message --emulator emery --int 10020=0
pebble send-app-message --emulator emery --int 10021=0
```

Each override lasts for one refresh. Use 1–480 for BPM and 1–100,000 for steps. Zero or any other out-of-range value clears the override.

#### Config Page

Run `npm run test:js` to check how PKJS opens the Clay page and sends settings. To check the form itself, open it on a running emulator.

```sh
pebble emu-app-config
```

Check the defaults against the [settings catalog](SettingsandConfiguration.md#settings-catalog). Here are the knobs to try.

- **Themes**
  - Turn on **Sunrise / Sunset** and confirm that the fixed picker hides.
  - On a color watch, choose a light and a dark theme.
  - On a monochrome watch, confirm the schedule has no pair pickers.
  - Save your choice and check that the watch switches themes.

- **Battery placement.** Pick the other position and save. The bar should move on the watch.
- **Health.** On a Health-capable watch, save a preset with the custom field blank. Reopen the form and check the selected preset. Then save a custom goal and reopen the form to check that value. On a watch without Health, the goal controls should be hidden.
- **Restart.** Restart the watch face. Once startup sync finishes, reopen the form. The theme, battery placement, and step goal should match what you saved.
- **Cancel.** Change a setting and close without saving. The watch should keep the last saved value.

#### System Time Format

- Select each time format in the watch's system settings.
- Check it at startup and on the next minute tick.
- In 12-hour mode, a single-digit hour has no leading zero.

### Check drawing bounds

Enable `ATAGLANCE_DEBUG=1` in `wscript`, rebuild, and look for the debug outlines on the emulator. Turn it off and rebuild for the release.

## Release Validation, Readiness, and Screenshots

Run the release plan from the repository root. Like the other emulator plans, it clears emulator state before it builds.

```sh
./aag-build-qa.sh --exec pre-release-gate
```

Start with the [run’s summary and screenshots](../qa/README.md#read-results). Check weather and location on all seven emulators. On Health-capable emulators, also check both battery positions and the Health readings.

- Check [battery orientation](#battery-orientation) on Aplite and the [Clay form](#config-page) for defaults, changes, and settings after restart.
- Check [weather, location, and settings on a real phone and watch](#check-the-phone-companion).
- When fonts or layout change, inspect the clock in the [gallery captures](#prepare-gallery-captures), five-digit steps on Chalk and Gabbro in `smoke-health`, and longer place names in `pre-release-gate`.

When you share the result, include the run ID or a link to the screenshots and say which checks are still open. Before upload, [verify the version in the publish PBW](BuildandInstall.md#publishing).

## Read Next

- [Native C tests](../tests/native/README.md) for focused cases and geometry diagnostics.
- [JS tests](../tests/js/README.md) for companion behavior and retry cases.
- [QA README](../qa/README.md) for running plans and reading results.
