# Validation

Choose a check that exercises what you changed. Use local tests for behavior you can verify on the host, and use an emulator or watch when the result depends on Pebble delivery, stored settings, or the rendered display.

## Adjacent

- [Product Invariants](ProductInvariants.md) for the properties under review.
- [Contributing](Contributing.md) for the change and review workflow.
- [Build and Install](BuildandInstall.md) for builds and emulator or watch installs.

## Choose a validation path

| If you changed… | Check… |
| --- | --- |
| Documentation | Read the affected guides together. Check links, commands, examples, and Markdown. |
| Build tooling | Run the build or compiler-database path you changed. |
| Watch-face C | Run the relevant native cases, build with the Pebble SDK, and exercise the behavior in an emulator or on a watch. |
| PKJS or companion data | Run the JS tests. If the change affects real delivery, exercise it through the Pebble companion. |
| Settings, AppMessage, or persistence | Run the relevant native and JS cases. On the changed path, check defaults, rejected values, applied values, and restart behavior as applicable. |
| Layout, palette, glyphs, or visible state | Use the full native layout matrix for calculation changes. Inspect screenshots on the affected display types. |
| QA harness code | Check the affected handoff and use a real plan for runtime changes. Follow the [harness validation checks](../qa/docs/QAHarnessImplementationFlow.md#check-a-harness-change). |
| A release candidate | Complete [Release Validation](#release-validation). |

## Automated tests

Run one suite from the repository root when you need a focused check:

```sh
npm run test:native
npm run test:js
npm run test:harness
```

The [Native C guide](../tests/native/README.md) shows how to select a platform or case and inspect calculated geometry. The [JS guide](../tests/js/README.md) shows how to test simulated companion events and outgoing messages. The [QA guide](../qa/README.md) explains the Python suite and emulator runs.

`npm test` runs those three suites and then invokes `test:smoke` for `visual-refresh`. Build first and make sure the shell can find `aag-build-qa.sh` on `PATH` for the npm smoke script. You can also run the plan directly with `./aag-build-qa.sh --exec visual-refresh`.

## Validation of Watch Face Functionality

### Choose an emulator plan

| Plan | When to use it |
| --- | --- |
| `canary` | Get a quick integrated check on Emery with both battery orientations and connection states. |
| `qa-smoke` | Check integrated inputs on Emery, Chalk, and Flint in white and black modes. |
| `visual-refresh` | Capture the same six surfaces for visual review, including charging and Bluetooth states. |
| `pre-push-gate` | Run `visual-refresh` and `smoke-bluetooth` together. |
| `pre-release-gate` | Run representative watch face states across the release matrix. |

Preview the plan and check any discards before running it. For example:

```sh
./aag-build-qa.sh --exec pre-push-gate --dry-run
./aag-build-qa.sh --exec pre-push-gate --force
```

Discards still require confirmation with `--force`. Follow the [QA README](../qa/README.md#read-the-results) to find the run and open its reports, logs, and images.

### Check a specific behavior

Install the build on the emulator before sending commands. The [AppMessage key table](SettingsandConfiguration.md#appmessage-and-message-key-contract) explains the numeric IDs below.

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

Check that the bar moves without restarting the watch face. Change the charge level in both orientations. Restart and confirm the last placement returns.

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

Each override applies to one health refresh. BPM accepts 1 through 220 and steps accept 1 through 100,000. Zero or another out-of-range value clears the queued override and refreshes from HealthService.

#### Config Page

```sh
pebble emu-app-config
```

Check that the form shows the fixed theme picker and battery placement. Turn on **Sunrise / Sunset** and confirm that the fixed picker hides. On a color watch, choose a light and a dark theme. On a monochrome watch, confirm the schedule has no pair pickers. On a Health-capable watch, save a custom goal of one step. On a watch without Health, confirm the goal controls are absent. Close the form without saving and confirm the watch keeps its settings.

#### System Time Format

Select each time format in the watch's system settings. Check it at startup and on a time refresh. In 12-hour mode, a single-digit hour has no leading zero.

### Check the phone companion

Install on a watch and connect through the Pebble app. Check that weather arrives after startup sync and that changing the companion's temperature unit reformats the current reading. Save a fixed theme, a scheduled pair, or a battery placement in Clay and check the choice after restart. For a scheduled pair, check that the light theme appears at startup and that a subsequent weather update applies the active day or night theme.

For startup recovery, disconnect before C replies to `SYNC`. Confirm disconnected attempts count toward the retry limit without sending. Reconnect during the retry window to check that the reply can send. If the retries run out, use the Pebble app's resync action.

### Inspect a debug build

For layer bounds, glyph bounds, and other debug output, enable the optional `ATAGLANCE_DEBUG=1` define in `wscript`. Disable it again for a normal release build.

## Review the evidence

Say what changed, which test or command you used, where the report or screenshots are, and what still needs a check. A successful build, send, or plan step confirms that operation. Review the screenshots or watch yourself for visual signoff.

## Release Validation

Build the release candidate, then run the release plan:

```sh
./aag-build-qa.sh --exec pre-release-gate
```

Review the screenshots for battery, weather, location, Health, and display modes. The plan uses integrated `all` steps, which require Health. Use the focused checks above for Aplite and for changing battery orientation. Check the Clay page, defaults, palette changes, and settings after restart. Verify weather and location through the phone companion. Include a hardware install check when the release needs one, and record any checks you couldn't run. Use [Publishing](BuildandInstall.md#publishing) to select the upload PBW.

## Read Next

- [Native C tests](../tests/native/README.md) for focused cases and geometry diagnostics.
- [JS tests](../tests/js/README.md) for companion behavior and retry cases.
- [QA README](../qa/README.md) for running plans and reading results.
