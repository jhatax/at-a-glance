# QA Harness

Use the QA harness to put a watch face build through a repeatable set of states on Pebble emulators. It records what ran and captures screenshots when the plan asks for them.

## Adjacent

- [Validation](../docs/Validation.md) explains which checks to run for your change.
- [Contributing](../docs/Contributing.md) covers the contributor workflow.

## Run a plan

After [developer setup](../docs/BuildandInstall.md#developer-setup), preview `canary` from the repository root, then run it.

```sh
./aag-build-qa.sh --exec canary --dry-run
./aag-build-qa.sh --exec canary
```

Canary runs two steps on Emery and expects four screenshots. The preview lists the executable steps and any discarded items without changing emulator state.

A real run wipes emulator state before plan resolution and confirmation. Once the plan proceeds, the harness builds and installs the watch face. Use `--force` to skip the normal prompt. Discarded items still require confirmation.

Find a plan or validate one you're editing:

```sh
./aag-build-qa.sh --plans
./aag-build-qa.sh --validate <name-or-path>
./aag-build-qa.sh --list-steps <name>
```

`--exec-plan` is an alias for `--exec`. `-ls` is short for `--list-steps`, which uses the same validation as `--validate`.

## Read the results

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
| `report.json` | Check the saved step results and expected and captured screenshot counts. View can rebuild a missing summary from this report. |
| `screenshots/` | Inspect the captured images at watch scale. |

A passing step confirms that it completed and produced the expected number of images. Open the images to check what the watch face actually showed. Screenshot-enabled weather, battery, health, and location steps expect one image. Bluetooth and `all` steps expect one before and one after the connection change.

Use `./aag-build-qa.sh --compare <run-a> <run-b>` to compare saved runs side by side. You can compare up to five runs. The command prints the path to the comparison under `qa/comparisons/`, where it saves the Markdown and JSON reports.

## Execution and ownership

The shell launcher prepares the environment and hands the action and plan name to Python. Python resolves the plan, runs steps in order on each emulator, and collects the results. `report.json` is the saved record of the run. The Markdown reports show those facts in a form you can read and share. [QA Harness Implementation Flow](docs/QAHarnessImplementationFlow.md) follows one plan through the source.

## Add a plan or test the harness

Start with a scenario for a focused check. Use a matrix to reuse steps across displays or emulators, and a suite to run several existing plans together. Keep plans in `qa/plans/`, validate the plan, and review its resolved steps before you run it. [Writing Test Cases and Plans](docs/WritingTestCasesAndPlans.md) has an example of each.

Run the Python unit tests when you change the harness itself:

```sh
npm run test:harness
```

To run one case, pass its full name to `unittest`.

```sh
PYTHONPATH=tools/harness_py uv run --python 3.13 python -m unittest unittests.test_harness_correctness.HarnessCorrectnessTests.test_named_scenario_loads_and_expands
```

Plan and report fixtures live under `tools/harness_py/unittests/fixtures/`. For an execution change, also run a real plan that exercises the changed path and review the run artifacts. See [Check a harness change](docs/QAHarnessImplementationFlow.md#check-a-harness-change) for the checks that apply.

## Read Next

- [Writing Test Cases and Plans](docs/WritingTestCasesAndPlans.md) for plan grammar and fixtures.
- [QA Harness Implementation Flow](docs/QAHarnessImplementationFlow.md) for handoffs and source ownership.
