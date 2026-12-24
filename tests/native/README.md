# Native C tests

Run these tests to check watch face behavior and layout calculations on your computer. They compile the production C code with small replacements for Pebble dependencies. You need Clang, Python 3, and a POSIX shell. These tests run offline without the Pebble SDK or an emulator.

## Adjacent

- [Validation](../../docs/Validation.md) explains when to use native tests, an emulator, or a watch.

## Run tests

Run the commit matrix from the repository root. `npm test` and both Git hooks select this matrix too.

```sh
npm run test:native
```

| Platform | Display           | Health   |
| -------- | ----------------- | -------- |
| Emery    | 200×228 rectangle | Enabled  |
| Chalk    | 180×180 round     | Enabled  |
| Aplite   | 144×168 rectangle | Disabled |
| Flint    | 144×168 rectangle | Enabled  |

The runner prints `ok`, `fail`, or `skipped` for each case, grouped by configuration and suite. A skip includes its reason. A failure includes a replay command.

List cases, run one suite, or replay a single case:

```sh
npm run test:native -- --list
npm run test:native -- --suite settings
npm run test:native -- --suite settings --case legacy_migration --platform flint --health health
```

`--case` takes an exact name and requires a suite. Use `--platform` to select a platform or `all`. Use `--health health`, `--health no-health`, or `--health both` to override the matrix's Health selection. Focused runs build selected suites and their declared dependencies.

Choose the suite by the behavior you're checking. `settings` covers validation and persistence, `parser` reads message tuples, and `comms` tests delivery and retries. Use `runtime` for event routing and repaint decisions, `renderer` for text-layer setup and cleanup, `layout` for calculated bounds, `climate` for temperature text, and `helpers` for shared computations.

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

When you change how the watch handles an AppMessage, start with `npm run test:native -- --suite comms`. It runs the watch's message handler on your computer using stand-ins for Pebble APIs.

- Changed a message key? Check the manifest against the generated keys and run `pebble build` to compile against the target SDK. [AppMessage key contract](../../docs/SettingsandConfiguration.md#appmessage-and-message-key-contract)
- Changed how a message is delivered? Send it to an emulator or watch and check that it takes effect. [Validation checks](../../docs/Validation.md#check-a-specific-behavior)

### Flat run list

Every selection produces a `run-list.tsv` with one row per case and configuration. A retained run keeps it at `build/native-tests/run-list.tsv` alongside the shared `registration/` directory. Each row lists platform, Health variant, suite, and exact case:

```text
emery	health	comms	open_retries
emery	health	comms	reinitialize_cancels_timer
```

The runner reads rows in order and uses the platform and Health variant to find the binary. A failed build leaves its rows visible as `not run (build failed)` and removes any old binary for that configuration.

## Add a case

1. Open the file in `suites/` that covers the behavior. Add a non-static `test_<suite>__<case>(void)` function. Use the filename without `.c` as the suite name and put two underscores before the case name.
2. Set up the inputs, call the production function, and check the result. This example for `suites/settings.c` checks that an invalid battery orientation leaves the current choice in place.

   ```c
   void test_settings__rejects_invalid_battery_orientation(void) {
     WatchfaceSettings settings = {.battery_orientation = BATTERY_ORIENTATION_VERT_RIGHT};
     cl_assert(!settings_set_battery_orientation(&settings, BATTERY_ORIENTATION_MAX + 1));
     cl_assert_equal_i(BATTERY_ORIENTATION_VERT_RIGHT, settings.battery_orientation);
   }
   ```

3. List the suite and check that your case appears. Then run that case on its own. After adding the example above, you’d run:

   ```sh
   npm run test:native -- --suite settings --list
   npm run test:native -- --suite settings --case rejects_invalid_battery_orientation
   ```

4. When the case passes, run the commit matrix with `npm run test:native`.

- Use `test_context()` when the failure message needs to show which input was under test.
- Keep the function available in every build so Clar can find it. Put capability checks inside the case and call `test_skip("reason")` on builds where the case can’t run.

### Organize a suite

Keep includes and a short suite description first, followed by shared types and state, lifecycle callbacks, private helpers, and cases. Use the suite's existing `// Clar lifecycle:`, `// Suite helpers:`, and `// Test cases.` markers.

Use `test_<suite>__initialize(void)` and `test_<suite>__cleanup(void)` for setup and cleanup shared by every case. Omit empty callbacks. Keep scenario-specific setup with the case or in a private helper. Cleanup must handle partial setup. Clar runs cleanup after ordinary assertion failures. Use `cl_check` in cleanup when you need remaining cleanup statements to run after a failed check.

### Add a suite or mock

**Add a suite**

1. Create `suites/<suite>.c` and include `test_runner.h` for assertions and failure details. Pick a distinct suite name. The runner rejects pairs such as `foo` and `foo_bar` because Clar’s filters can match both.
2. Add the suite to the source table in [`run.sh`](run.sh). List the production files it needs. If it needs none, leave the entry empty. For an existing suite, update the entry when a new case adds a dependency.
3. Add the first case, list the suite to check discovery, and run it as shown above.

**Add a mock**

1. Add the stand-in to the relevant part of `test_mocks.c` and expose the inputs and results your cases need in `test_mocks.h`.
2. If the production code needs an SDK declaration the tests don’t have yet, add it to `include/pebble.h`.
3. Run the cases that use the mock, then run the [full matrix](#run-tests) to check both Health variants on every platform.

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
