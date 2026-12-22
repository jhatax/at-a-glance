# QA Harness Implementation Flow

Use this map to follow a QA plan from its source file to the watch face and back to the report. It shows where each part of the harness takes over and which file to open when a result looks wrong.

## Adjacent

- [QA README](../README.md) for commands and run artifacts.
- [Writing Test Cases and Plans](WritingTestCasesAndPlans.md) for plan grammar and examples.
- [Settled QA Harness Decisions](../QAHarness-RAID_LOG.md) for decisions behind these boundaries.
- [Validation](../../docs/Validation.md) for choosing what to test.

## From plan to report

The launcher prepares the environment. Python owns the plan from the moment it receives the action and plan name. The executor schedules the work, and the Pebble adapter connects to plan emulators.

```text
aag-build-qa.sh
  -> tools/harness_shell/commandhandler.sh calls prepare_reset_actions()
       -> runtimehelper.sh calls pebble_wipe()
       -> after the wipe succeeds, hand off the action and plan name
       -> ataglanceharness.py dispatches the Python command
            -> qaplanexecutor_threaded.py coordinates the run
                 -> qaplanresolver.py calls qaplanparser.py to read the plan
                 <- PlanDefinition with executable steps
                 -> ask for confirmation when required
                 -> stop emulators in the resolved plan
                 -> build the watch face
                 -> install the build and start a worker on each successful install
                      -> PlanStep.run() uses pebbleadapter.py to drive the watch face
                 -> one result processor collects results and writes commands.log
                 -> finalize the run
                      -> qaharnessruntime.py writes report.json
                           -> qareportrenderer.py renders summary.md
```

The trace below follows `--exec qa-smoke`. The shell wipes emulator state before Python resolves the plan or asks for confirmation.

### 1. Read the plan

- [`qaplanparser.py`](../../tools/harness_py/qaplanparser.py) reads each plan block, keeps source order, and checks field names.
- [`qa-smoke.matrix`](../plans/qa-smoke.matrix) contains:
  - `PREAMBLE` with screenshots on Emery, Chalk, and Flint in white and black.
  - `STEPS` => [`smoke.steps`](../plans/smoke.steps), which supplies an integrated `all` step followed by a battery step.

The parser leaves step values as strings. It reports invalid items the harness can set aside and raises an error when the plan structure prevents it from reading further.

### 2. Resolve what can run

Suites can contain suites, matrices, and plans. [`qaplanresolver.py`](../../tools/harness_py/qaplanresolver.py) uses the support matrix in [`qaplangrammar.py`](../../tools/harness_py/qaplangrammar.py) to identify supported emulator and display pairs.

- For suites, the resolver follows member references and keeps each leaf plan's settings.
- Regardless of plan type, `qaplanresolver` walks all included members.
- A repeated or cyclic include is recorded as a discard.
- Equal resolved step identities are collapsed into a single step.
- The aggregated list of de-duplicated step identities is converted into typed `PlanStep` objects and a `PlanDefinition`.
- The harness reports discards before execution and asks for confirmation after resolution. `--force` skips the prompt when the plan has no discards.
- Validation, step listing, and dry runs resolve the plan through the inspection path, which skips the shell wipe.

The `qa-smoke` matrix expands two templates across six emulator and display pairs. Each pair contributes two captures from the `all` step and one from the battery step, for twelve steps and eighteen captures.

### 3. Run plan steps

Once the plan proceeds, [`qaplanexecutor_threaded.py`](../../tools/harness_py/qaplanexecutor_threaded.py) asks the adapter to stop each emulator in the resolved plan, then builds the watch face. After the build succeeds, the executor numbers steps in plan order.

- `PebbleAdapter` installs `build/at-a-glance-publish.pbw` on each emulator with steps to run. The executor starts a worker after each successful install. A failed install is logged and reported to the operator. Other emulators finish their steps, and the run still produces a summary.
- A worker opens a connection for the step and calls `PlanStep.run()`.
  - The step owns the operation order and decides when to ask for screenshots.
  - [`pebbleadapter.py`](../../tools/harness_py/pebbleadapter.py) owns the connection and talks to the emulator through libpebble2.
  - The `all` step sets battery and AppMessage values, takes a screenshot, changes Bluetooth state, and takes another screenshot.
  - If the disconnect requires a restart, the worker closes the connection and the adapter installs the same publish PBW again.

A single result processor takes each step's status, screenshot paths, and logs from workers. It writes each step's log as a block in `commands.log`. Step errors and missing expected screenshots can fail the step while later steps still run. A failed log write gets three retries with a two-second wait before each retry. If all retries fail, the processor reports the error, shuts down the results queue, and signals workers to stop. The executor joins workers and stops each emulator it attempted to start before writing the failure report.

Use the [AppMessage key contract](../../docs/SettingsandConfiguration.md#appmessage-and-message-key-contract) when tracing which values the harness sends to the watch.

### 4. Write and inspect the report

After the workers finish and the results queue drains, the executor stops the emulators it attempted to install. The shell wipes emulator state before the next real run. `PlanExecutionState.finalize()` matches results to the original plan by step ID. The report follows plan order even when emulators finish in a different order. A planned step with no result gets a failed row.

[`qaharnessruntime.py`](../../tools/harness_py/qaharnessruntime.py) owns run paths and report records. It writes `report.json` first, then calls [`qareportrenderer.py`](../../tools/harness_py/qareportrenderer.py) to render `summary.md`.

The JSON is the durable record, and the run ID is the output folder name. `commands.log` has the execution detail for diagnosing a failed step. [`qaresultinspector.py`](../../tools/harness_py/qaresultinspector.py) handles view and compare using existing runs. View can rebuild a missing summary from the saved JSON. The renderer uses those same report records for comparisons. Neither operation executes steps.

## Check a harness change

Compile the Python harness, check shell syntax, and run `npm run test:harness` and `git diff --check`. Then check the handoff you changed.

- Use fixtures to check grammar, filtering, or report loading.
- For an execution or capture change, run a screenshot-enabled matrix on more than one emulator. Check the order within each worker in `commands.log`, compare expected and captured counts in `report.json`, and review captured images.
- For a report change, check that view can render a summary again from the saved run.

## Read Next

- [Watchface Implementation Flow](../../docs/WatchfaceImplementationFlow.md) to follow an AppMessage from the C inbox to the display.
- [Python lessons from the QA harness](../../LessonsLearned/PythonQAHarness.md) to follow a battery step from plan to report.
