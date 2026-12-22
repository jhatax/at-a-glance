# Native C tests

Run these tests to check watch face behavior and layout calculations on your computer. They compile the production C code with small replacements for Pebble dependencies. You need Clang, Python 3, and a POSIX shell. These tests run offline without the Pebble SDK or an emulator.

## Adjacent

- [Validation](../../docs/Validation.md) explains when to use native tests, an emulator, or a watch.

## Run tests

Run the commit matrix from the repository root. `npm test` and both Git hooks select this matrix too.

```sh
npm run test:native
```

| Platform | Display | Health |
| --- | --- | --- |
| Emery | 200×228 rectangle | Enabled |
| Chalk | 180×180 round | Enabled |
| Aplite | 144×168 rectangle | Disabled |
| Flint | 144×168 rectangle | Enabled |

The runner prints `ok`, `fail`, or `skipped` for each case, grouped by configuration and suite. A skip includes its reason. A failure includes a replay command.

List cases, run one suite, or replay a single case:

```sh
npm run test:native -- --list
npm run test:native -- --suite settings
npm run test:native -- --suite settings --case legacy_migration --platform flint --health health
```

`--case` takes an exact name and requires a suite. Use `--platform` to select a platform or `all`. Use `--health health`, `--health no-health`, or `--health both` to override the matrix's Health selection. Focused runs build selected suites and their declared dependencies.

Choose the suite by the behavior you're checking. `settings` covers validation and persistence, `parser` reads message tuples, `comms` tests delivery and retries, and `runtime` checks refresh and repaint dispatch. Use `layout` for calculated bounds, `climate` for temperature text, and `helpers` for shared computations.

Run all seven platforms with both Health variants when you change compile-time behavior, persistence layout, geometry, mocks, or the runner. That builds 14 configurations. Health variants exercise conditional code, including combinations that exist only in tests.

```sh
npm run test:native -- --matrix full
```

## Debug a failure

The runner prints `APP_LOG` messages with each case's result, including passing cases. Start debugging a failure with the printed replay command. An assertion failure identifies the case, source line, and assertion. Fatal failures also show the current input context and captured mock calls. Mock call capture is limited to 4,095 bytes and marks truncation. The runner continues with remaining cases after a failure or crash.

Use `--sanitize` or `NATIVE_SANITIZE=1` to test for memory errors and undefined behavior. The flag works with a focused case or either matrix.

To step through a case in LLDB, keep its build and launch the resulting binary:

```sh
npm run test:native -- --suite layout --case screen_bounds --platform flint --keep-build
lldb -- build/native-tests/flint-health/native_tests -v -v '-slayout::screen_bounds$'
```

In LLDB:

```text
breakpoint set --name test_layout__screen_bounds
run
```

The retained configuration directory contains the debug binary, `build.log`, and unfiltered output in `<suite>.<case>.log`. The runner writes selected compiler commands to `tests/native/compile_commands.json`. Normal runs remove temporary builds.

## Inspect calculated geometry

```sh
npm run test:native -- --suite layout --matrix full
npm run test:native -- --suite layout --case screen_bounds --platform chalk --bounds
npm run test:native -- --suite layout --platform gabbro --bounds --keep-build
```

The suite runs production layout and scaling calculations. It checks containment and spacing in both battery orientations. On a round display, solid shapes must fit the circle. For text and image frames, a corner can fall outside the circle while the visible content still fits. The checker reports partial intersections for visual review and fails frames that fall entirely outside.

Use `--bounds` to see each frame from top to bottom, then left to right. The output gives its origin, size, and bottom-right edge. With `--keep-build`, find it in `build/native-tests/<platform>-<variant>/layout.screen_bounds.log`. Use [emulator checks in Validation](../../docs/Validation.md#validation-of-watch-face-functionality) to review actual clipping, glyph pixels, and visual overlap.

## Execution and ownership

The runner selects suites and configurations, generates Clar registration once, and builds one binary per configuration. It starts a fresh process for each case. Clar selects the case and runs its setup and cleanup. The runner records the result and starts the next case.

| File | Responsibility |
| --- | --- |
| [`run.sh`](run.sh) | Selects cases and profiles, maps suites to production files, builds binaries, and reports results. |
| [`discover.py`](discover.py) | Uses Clar's parser to list cases and validate exact names before a build. |
| [`test_runner.c`](test_runner.c) | Calls Clar and supplies diagnostics, including context, logs, skip reasons, and replay commands. |
| [`test_mocks.c`](test_mocks.c) | Supplies controlled inputs for messages, storage, timers, watch face calls, and SDK geometry. |
| [`suites/`](suites/) | Owns cases, optional lifecycle callbacks, and private test helpers. |
| [`include/pebble.h`](include/pebble.h) | Declares the subset of SDK APIs and constants used by tests. |

The climate suite also exercises the production dispatcher. Its cases cover clock snapshots, Location fallback and repaint, rule visibility, and Bluetooth redraw without a second disconnect pulse. See the [dispatch flow](../../docs/RuntimeArchitecture.md#2-runtime-event-flow).

The communications suite connects the real handler, parser, runtime boundary, and settings code. It uses AppMessage constants from the host shim. Check the manifest and generated keys when validating delivery. The normal watch face build checks the target SDK and ARM toolchain. [Settings and Configuration](../../docs/SettingsandConfiguration.md#appmessage-and-message-key-contract) owns the message-key contract.

### Flat run list

Every selection produces a `run-list.tsv` with one row per case and configuration. A retained run keeps it at `build/native-tests/run-list.tsv` alongside the shared `registration/` directory. Each row lists platform, Health variant, suite, and exact case:

```text
emery	health	comms	open_retries
emery	health	comms	reinitialize_cancels_timer
```

The runner reads rows in order and uses the platform and Health variant to find the binary. A failed build leaves its rows visible as `not run (build failed)` and removes any old binary for that configuration.

## Add a case

Open the file in `suites/` that owns the behavior. Add a non-static `test_<suite>__<case>(void)` function. Use the filename without `.c` as the suite name. The double underscore separates it from the case name.

For example, a case in `suites/settings.c` can check that an invalid battery orientation leaves the accepted value in place:

```c
void test_settings__rejects_invalid_battery_orientation(void) {
  WatchfaceSettings settings = {.battery_orientation = BATTERY_ORIENTATION_VERTICAL};
  cl_assert(!settings_set_battery_orientation(&settings, BATTERY_ORIENTATION_MAX + 1));
  cl_assert_equal_i(BATTERY_ORIENTATION_VERTICAL, settings.battery_orientation);
}
```

Set up test inputs, call production code, and assert the result. Use `test_context()` when a failure needs to identify which input was under test. Keep the function declaration present in every configuration so Clar can discover it. Put capability guards inside the case and call `test_skip("reason")` when it cannot run. List the suite, run the new case, then run the commit matrix.

### Organize a suite

Keep includes and a short suite description first, followed by shared types and state, lifecycle callbacks, private helpers, and cases. Use the suite's existing `// Clar lifecycle:`, `// Suite helpers:`, and `// Test cases.` markers.

Use `test_<suite>__initialize(void)` and `test_<suite>__cleanup(void)` for setup and cleanup shared by every case. Omit empty callbacks. Keep scenario-specific setup with the case or in a private helper. Cleanup must handle partial setup. Clar runs cleanup after ordinary assertion failures. Use `cl_check` in cleanup when you need remaining cleanup statements to run after a failed check.

### Add a suite or mock

Create `suites/<suite>.c` and list its production sources in the suite-to-source table in `run.sh`. A case added to an existing suite needs a table change only when it adds a dependency. Use an empty branch for a suite without production sources. Give each suite a distinct name. Clar's selection can overlap for names such as `foo` and `foo_bar`, so the runner rejects that combination.

Include `test_runner.h` for assertions and diagnostics. Add dependency replacements to the relevant section of `test_mocks.c/.h`, with direct controls and observations for tests that use them. Add SDK declarations to `include/pebble.h` when the compiled code needs them.

## Check discovery and the runner

Use discovery directly to print case names in source order or check a single name before compilation:

```sh
python3 tests/native/discover.py tests/native/suites/comms.c
python3 tests/native/discover.py tests/native/suites/comms.c open_retries
```

After changing runner code, discovery, matrices, lifecycle, or diagnostics, run:

```sh
python3 tests/native/verify_runner.py
```

The verifier uses disposable builds and probe cases to check selection, build reuse, failure replay, cleanup, and continuation after a failing case. It also exercises a checkout path containing spaces.

## Dependency boundary

Clar owns registration, assertions, and case lifecycle. Vendored files match a pinned upstream revision and are excluded from project formatting. See [Clar provenance](vendor/clar/UPSTREAM.md) for the revision, license, and known Python warning.
