# QA Harness

Use the QA harness to put a watch face build through a repeatable set of states on Pebble emulators. It records what ran and captures screenshots when the plan asks for them.

## Adjacent

- [Validation](../docs/Validation.md) explains which checks to run for your change.
- [Contributing](../docs/Contributing.md) covers the contributor workflow.

## Run a plan

After [developer setup](../docs/BuildandInstall.md#developer-setup), preview `canary` from the repository root. The preview preserves emulator state.

```sh
./aag-build-qa.sh --exec canary --dry-run
```

Look for two steps on Emery and four expected screenshots. Check whether the preview lists any discarded items.

If the preview looks right, run the plan. This clears saved state for every emulator in the active SDK before the build or any confirmation prompt.

```sh
./aag-build-qa.sh --exec canary
```

The harness builds and installs the publish PBW. Use `--force` to skip the normal prompt. Discarded items still require confirmation.

Find a plan or validate one you're editing:

```sh
./aag-build-qa.sh --plans
./aag-build-qa.sh --validate <name-or-path>
./aag-build-qa.sh --list-steps <name>
```

`--exec-plan` is an alias for `--exec`. `-ls` is short for `--list-steps`, which uses the same validation as `--validate`.

## Read results

Use the run ID from the closeout or find it with `--runs`:

```sh
./aag-build-qa.sh --runs
./aag-build-qa.sh --view <run-id-or-path>
```

Each run writes its files under `qa/qa-runs/<run-id>/`.

| File | When to open it |
| --- | --- |
| `summary.md` | See which steps passed and review their screenshots. |
| `commands.log` | Find the operation and diagnostics for a failed step. |
| `report.json` | Check saved step results and expected and captured screenshot counts. View can rebuild a missing summary from this report. |
| `screenshots/` | Inspect captured images at watch scale. |

A passing step confirms that it completed and produced the expected number of images. Open captured images to check what the watch face actually showed. Screenshot-enabled weather, battery, health, and location steps expect one image. Bluetooth and `all` steps expect one before and one after the connection change.

Use `./aag-build-qa.sh --compare <run-a> <run-b>` to compare saved runs side by side. You can compare up to five runs. The command prints the path to the comparison under `qa/comparisons/`, where it saves Markdown and JSON reports.

## Execution and ownership

The shell launcher prepares the environment and hands the action and plan name to Python. Python resolves the plan, runs steps in order on each emulator, and collects step results. `report.json` is the saved record of the run. Markdown reports show those facts in a form you can read and share. [QA Harness Implementation Flow](docs/QAHarnessImplementationFlow.md) follows one plan through the source.

## Add a plan or test the harness

### Add a plan

Choose a scenario for one check, a matrix to run the same steps across displays or emulators, or a suite to run existing plans together.

1. Save your plan in `qa/plans/`. If you’re starting from scratch, copy the [weather-preview scenario](docs/WritingTestCasesAndPlans.md#write-and-preview-a-scenario) and change the inputs you want to test.
2. Validate the plan from the repository root. Use its filename without the extension.

   ```sh
   ./aag-build-qa.sh --validate weather-preview
   ```

3. Check which steps will run and how many screenshots to expect. The example scenario should show one weather step on Emery and one expected screenshot. If the preview lists a discard you didn’t expect, fix the plan and validate again.
4. Once the preview looks right, [run the plan](#run-a-plan) with its name and [open the results](#read-results).

### Test a harness change

Run Python unit tests when you change the harness itself. They load Pebble Tool and the active SDK through the adapter. Complete [developer setup](../docs/BuildandInstall.md#developer-setup) before running them. The unit tests use test doubles for emulator operations.

```sh
npm run test:harness
```

To run one case, pass its full name to `unittest`. This example checks that a location scenario expands into the expected steps.

```sh
PYTHONPATH=tools/harness_py uv run --python 3.13 python -m unittest unittests.test_harness_correctness.HarnessCorrectnessTests.test_location_scenario_loads_and_expands
```

Plan and report fixtures live under `tools/harness_py/unittests/fixtures/`. For an execution change, also run a real plan that exercises the changed path and review its artifacts. See [Check a harness change](docs/QAHarnessImplementationFlow.md#check-a-harness-change) for applicable checks.

## Read Next

- [Writing Test Cases and Plans](docs/WritingTestCasesAndPlans.md) for plan grammar and fixtures.
- [QA Harness Implementation Flow](docs/QAHarnessImplementationFlow.md) for handoffs and source ownership.
