# Python lessons from the QA harness

The At A Glance QA harness runs a watch face through states I want to inspect, such as a low battery, a weather change, or a Bluetooth disconnect. It started as shell-driven checks. As I added more displays, reusable plans, and screenshots, the hard part became keeping track of what should run, what actually ran, and where to find the result.

The design came together once I picked a unit of work I could follow all the way through. One **executable step** means one action with concrete values on one emulator in one display mode. The harness can name that step, run it, save its screenshots, and find its result later.

## Follow one battery check

Say I want to check a battery at 19 percent with the bar along the right margin. I write `STEP battery level=19 charging=0 orientation=1`. A matrix can reuse that same line for different emulators and display modes.

The parser reads the line and checks each field name. The resolver chooses supported emulator and display pairs, converts step values to integers, and constructs a battery step for each pair. The executor runs each step against its emulator and takes a screenshot if the plan requested one. The report ties the result and screenshot back to that step.

## How the architecture changed

1. **Hand off the run once.** We tried having Python produce steps and send them back to zsh. That gave us two representations of the same run. The launcher now prepares the environment and passes the action and plan name to Python. Python takes the run from there, through validation, execution, and reporting.
2. **Give each phase a question to answer.** The parser asks whether the line has every required field and uses only known field names. The resolver asks where the step can run. The step constructor asks whether each value is valid for that step. For battery orientation, the parser recognizes the field, the resolver turns the text into an integer, and the constructor checks that it is 0 or 1. The executor can then concentrate on running the step.
3. **Put repeated choices in the plan.** I used to put display mode on every step. Moving it into the preamble let a matrix reuse the same battery check on several watches. The support matrix decides which combinations can run. A suite lets me put existing plans together, and the resolver tracks which members it has already seen.
4. **Give a step an identity that survives execution.** Use the action, its resolved values, the emulator, the display, and whether screenshots were requested. Leave out timestamps, paths, and the result. A dictionary keeps the planned order and gives me one entry per identity. The same identity can name a screenshot and match the result back to the plan.
5. **Keep screenshots with the step that asked for them.** An early suite-wide switch made one member's screenshot policy spill over into other suite members. Each expanded step now carries its own request. A battery step takes one image. Bluetooth and `all` take two because I want to see the state on either side of the connection change.
6. **Let each step know how to run itself.** A generic step was enough at first. Once battery, health, and Bluetooth needed different operations and capture points, each step type earned its own `run()` method. The executor can call that method the same way for every type.
7. **Close the connection before restarting the emulator.** Restarting inside a Bluetooth step could leave its WebSocket open. The step now asks for a restart and returns. Leaving the adapter's `with` block closes the connection, then the worker can restart the emulator before its next step. A fresh connection for each step makes that order easy to follow.
8. **Run different emulators in parallel.** One worker per emulator keeps its steps in order. Workers put results and step logs on a queue for one collector. If Chalk finishes before Emery, the report still reads in plan order. I use `commands.log` when I need to see what happened during execution.
9. **Save the run once.** Early report readers were hard to change because display text and execution facts were mixed together. Now `report.json` stores run facts. The harness can rebuild `summary.md` or compare runs from those facts. The output folder name is the run ID, so I can find files with that run ID without maintaining a second index.
10. **Keep the harness focused on the watch face.** We considered building a general AppMessage library. Pebble Tool already let us send arbitrary messages. The useful work here was tying watch face states to reusable plans and comparable evidence.

## Four phases

Arrows follow one run. Validation and dry-run stop after resolution. View and compare consume existing reports without executing watchface steps.

```mermaid
flowchart TD
    shell["zsh validates the command and prepares the environment"]
    cli["Python receives the action and plan"]
    parse["Parse<br/>Numbered grammar records, references, and discards"]
    resolve["Resolve<br/>Supported configurations, typed steps, IDs, and expected captures"]
    prompt["Execution prompt when required"]
    lanes["Execute<br/>One serial worker per emulator"]
    step["Each step<br/>Open connection, run and capture, close, restart if requested"]
    collect["One result processor<br/>Collect results and write step logs"]
    finalize["Finalize after workers join and the result queue drains<br/>Assemble report rows in plan order"]
    json["Canonical report.json"]
    summary["Derived summary.md and comparisons"]
    validate["Resolved plan preview"]
    log["commands.log"]

    shell --> cli --> parse --> resolve
    resolve --> validate
    resolve --> prompt --> lanes --> step --> collect
    collect --> log
    collect --> finalize --> json --> summary
```

| Phase | Owner | Handoff |
| --- | --- | --- |
| Parse | `qaplanparser.py` | Convert plan text to grammar records. Skip out-of-grammar lines, record invalid recognized items, and raise when structure prevents parsing. |
| Resolve | `qaplanresolver.py` | Expand plan references and supported configurations, build typed steps, and return an ordered `PlanDefinition` with discards. A valid plan has at least one executable step. |
| Execute | `qaplanexecutor_threaded.py` and `pebbleadapter.py` | Route numbered steps to emulator workers. Each worker returns a result with status, screenshot paths, and its logs. |
| Finalize | Executor, `qaharnessruntime.py`, and `qareportrenderer.py` | Join results to the plan, write JSON, render Markdown, and return the run status. |

## Two edges worth remembering

- **Repeated includes and equal steps mean different things.** The older decision record called both discards. Today, if two inputs produce the same executable step, the resolver keeps one and carries on. If a suite references a member it has already discovered, the harness records a discard and asks for confirmation before running.
- **Reading a report still loads the SDK.** Viewing a report performs no emulator operations. The reader reconstructs typed steps to check what it read, and that import reaches the Pebble adapter. The lesson for me is that runtime ownership and import dependencies are two things to check separately.

## Try it with a real plan and report

Here I use the real harness to resolve `qa-smoke` and group its steps by emulator. Then I load a saved `canary` run from its JSON and render a fresh summary in memory. I can see plan order and report reconstruction without starting an emulator.

```python
import json
from contextlib import redirect_stdout
from io import StringIO
from pathlib import Path

from qaharnessruntime import ConsolidatedQARunOutputs
from qaplanexecutor_threaded import stratify_steps_by_emulator
from qaplanresolver import load_and_validate_plan
from qareportrenderer import generate_report


def verify_plan() -> None:
    with redirect_stdout(StringIO()):
        plan = load_and_validate_plan("qa-smoke")

    assert len(plan.execution_configs) == 6
    assert plan.step_count == 12
    assert plan.expected_screenshots == 18
    assert not plan.discarded

    lanes = stratify_steps_by_emulator(plan.steps)
    assert list(lanes) == ["emery", "chalk", "flint"]
    assert [step.step_number for step in plan.steps.values()] == list(range(1, 13))
    for emulator, steps in lanes.items():
        expected = [step for step in plan.steps.values() if step.emulator == emulator]
        assert steps == expected
        assert len(steps) == 4


def verify_report() -> None:
    fixture = Path("tools/harness_py/unittests/fixtures/reports/canary")
    data = json.loads((fixture / "report.json").read_text(encoding="utf-8"))
    run = ConsolidatedQARunOutputs.from_dict(data)
    assert run.run_id == run.output_folder.name == data["run_id"]
    assert run.step_count == 2
    assert run.resolved == {"expected_screenshots": 4, "captured_screenshots": 4}

    reloaded = ConsolidatedQARunOutputs.from_dict(json.loads(json.dumps(run.as_dict())))
    assert reloaded.as_dict() == run.as_dict()

    summary = generate_report([reloaded], "# QA Summary Report")
    assert "`canary`" in summary
    assert summary.count("Result: **PASSED**") == 2


verify_plan()
verify_report()
print("Harness plan and report checks passed.")
```

Run the embedded example from the repository root with Pebble Tool and the active SDK available.

````sh
awk '/^```python$/ { code = 1; next } /^```$/ && code { exit } code' LessonsLearned/PythonQAHarness.md |
  PYTHONDONTWRITEBYTECODE=1 PYTHONPATH=tools/harness_py uv run --python 3.13 python -
````

To see what both checks catch, change the expected step count or remove `orientation` from one step in the loaded JSON before calling `from_dict()`. The first change fails a plan assertion. The second makes the report reader reject a malformed step. If I change execution or capture, I still run a real screenshot-enabled matrix and check the step order, logs, and images.

## What I'd do the same way next time

- Name the input, output, and owner at each handoff. Decide which bad inputs can be skipped, which should be reported, and which should stop the run.
- Use an iterator for a stream, a dataclass for a record, and a context manager for a resource. The numbered line reader, parsed step, and emulator connection are good examples. Reach for ordinary Python such as `if not runs` and `enumerate(..., start=1)` when it says what I mean.
- Settle one contract before implementing it. Then follow one example through the code, tests, and output. Revisit a design choice when that example gives me new evidence.

## Adjacent

- [Settled QA Harness Decisions](../qa/QAHarness-RAID_LOG.md) records project decisions that guided this work.
- [Promise request chaining](PromiseRequestChaining.md) covers the related problem of ordering asynchronous operations in PebbleKit JS.

## Read Next

- [QA Harness Implementation Flow](../qa/docs/QAHarnessImplementationFlow.md) maps live modules, types, and call sites.
- [Writing Test Cases and Plans](../qa/docs/WritingTestCasesAndPlans.md) defines the executable grammar and fixtures.
- [Validation](../docs/Validation.md) describes the evidence required for a harness change.
