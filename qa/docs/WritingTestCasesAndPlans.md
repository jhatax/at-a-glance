# Writing Test Cases and Plans

Start with one scenario and check what the harness will run. Use a matrix when you want to repeat steps on several displays or emulators. Use a suite when you want to run plans you already have.

## Adjacent

- [QA README](../README.md) for running plans and reading results.
- [Validation](../../docs/Validation.md) for choosing what to check.

## Write and preview a scenario

Save this as `qa/plans/weather-preview.scenario`. It sends a clear daytime reading of 26.5°C to Emery in white mode and asks for one screenshot.

```text
PREAMBLE
  SCREENSHOTS yes
  EMULATORS emery
  THEMES white
END

EXECUTE
  STEP weather temp=265 code=0 is_day=1
END
```

Run the preview from the repository root:

```sh
./aag-build-qa.sh --validate weather-preview
```

Look for one executable step and one expected screenshot. Run `./aag-build-qa.sh --exec weather-preview` to wipe emulator state, build, install, and capture the step. See [Run a plan](../README.md#run-a-plan) for confirmation and [Read results](../README.md#read-results) for the report.

## Reuse steps in a matrix

Save these shared actions as `qa/plans/weather-preview.steps`. A steps file contains an `EXECUTE` block. The matrix supplies emulator names, display names, and screenshot policy.

```text
EXECUTE
  STEP weather temp=265 code=0 is_day=1
  STEP battery level=80 charging=1 orientation=0
END
```

Save this as `qa/plans/weather-matrix.matrix`:

```text
PREAMBLE
  SCREENSHOTS yes
  EMULATORS emery chalk
  THEMES white black
END

STEPS
  weather-preview.steps
END
```

List one `.steps` path per line, relative to the matrix file. The resolver reads files in listed order and expands each step across supported emulator and display pairs. Validating `weather-matrix` shows eight executable steps with eight expected screenshots.

## Combine plans in a suite

Save this as `qa/plans/weather-suite.suite`:

```text
MEMBERS
  INCLUDE SCENARIO weather-preview
  INCLUDE MATRIX weather-matrix
END
```

Use a member's filename without its extension. `INCLUDE SUITE` can reference another suite. Each scenario or matrix keeps its own preamble. This suite resolves to eight steps because the Emery white weather step is identical in both members.

## Plan rules

- Close each `PREAMBLE`, `EXECUTE`, `STEPS`, or `MEMBERS` block with `END`.
- A scenario has a preamble and inline `EXECUTE` steps. A matrix has a preamble and a `STEPS` block. A suite uses `MEMBERS`, and a reusable steps file uses `EXECUTE`.
- In a preamble, give `SCREENSHOTS` one value, `yes` or `no`. Give `EMULATORS` and `THEMES` one or more names.
- Keep comments on their own lines. The parser ignores the whole line wherever it finds `#`. It also skips text outside the grammar, so validate after editing.
- A scenario or matrix needs at least one executable step. A suite needs at least one member and must resolve to executable steps.

Use `aplite`, `basalt`, `chalk`, `diorite`, `emery`, `flint`, or `gabbro`. All support fixed displays `white` and `black` and the scheduled pair `white-black`. Basalt, Chalk, Emery, and Gabbro also support fixed displays `celeste` and `oxford` and scheduled pairs `white-oxford`, `celeste-black`, and `celeste-oxford`. Scheduled pairs list the day theme first. Steps inherit their display from the plan.

Use [smoke-theme](../plans/smoke-theme.scenario) to check the white → black → white sequence on Emery and Flint. Run `./aag-build-qa.sh --exec smoke-theme` and inspect all three screenshots per emulator.

## Steps and arguments

Write `STEP <capability> field=value ...` in an `EXECUTE` block. Supply every field once. Field order is flexible. Quote text that contains spaces, such as `location="San Francisco"`.

| Capability | Required fields | What to enter |
| --- | --- | --- |
| `weather` | `temp`, `code`, `is_day` | Temperature in integer Celsius tenths, integer condition code, and `0` for night or `1` for day. |
| `battery` | `level`, `charging`, `orientation` | Level from 0 through 100. Charging is `0` or `1`. Orientation is `0` horizontal or `1` vertical. |
| `health` | `bpm`, `steps` | Integer values for [one-shot Health overrides](../../docs/Validation.md#one-shot-health). |
| `location` | `location` | Text to show on the watch. |
| `bluetooth` | `connected` | `0` disconnected or `1` connected. |
| `all` | `temp`, `code`, `is_day`, `bpm`, `steps`, `level`, `charging`, `orientation`, `location`, `connected` | All fields listed above. |

Use `health` and `all` on Health-capable emulators. Aplite supports weather, battery, location, and Bluetooth steps. An `all` step sets battery state, sends the watch data and display mode in one AppMessage, and then changes Bluetooth state.

## Read the preview

- **Steps.** The resolver gives each concrete step an identity based on its capability, values, emulator, display, and screenshot request. Equal identities run once.
- **Screenshots.** With `SCREENSHOTS yes`, weather, battery, health, and location steps expect one image. Bluetooth and `all` expect one before and one after the connection change. With `SCREENSHOTS no`, a step expects zero images.
- **Discards.** Look for unknown or incompatible displays, unsupported capabilities, rejected step inputs, and repeated or cyclic includes. Fix the plan or review any discards before running. They require confirmation even with `--force`.
- **Errors.** A broken block or a plan with no executable steps stops validation. Use the printed reason to find the source line or plan that needs attention.

## Fixtures and tests

Under `tools/harness_py/unittests/fixtures/`, use fixtures from `scenarios/` and `invalid-scenarios/` when changing the grammar or resolver. Use `invalid-reports/` for report validation. Run `npm run test:harness` from the repository root.

Use `./aag-build-qa.sh --plans` to list maintained plans. The [QA implementation flow](QAHarnessImplementationFlow.md) follows `qa-smoke` from its matrix and shared steps through to the report.

## Read Next

- [QA Harness Implementation Flow](QAHarnessImplementationFlow.md) for handoffs through parsing, resolution, and execution.
