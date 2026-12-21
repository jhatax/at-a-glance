from __future__ import annotations

from datetime import datetime
from html import escape
from pathlib import Path

from qaharnessruntime import ConsolidatedQARunOutputs, QAStepOutput


def render_report_top(runs: list[ConsolidatedQARunOutputs], heading: str) -> str:
  lines = [
    heading,
    "",
    f"| Detail | {" | ".join(f"Run-{i + 1} Output" for i in range(len(runs)))} |",
    f"| --- | {" | ".join("---:" for _ in runs)} |",
    _row("**Date**", [_format_date(run.started_at) for run in runs]),
    _row("**Status**", [run.status for run in runs]),
    _row("**QA Plan Executed**", [f"`{run.plan}`" for run in runs]),
    _row("**Screenshots**", [_screenshot_summary(run) for run in runs]),
    _row("**Steps Run**", [str(len(run.step_outputs)) for run in runs]),
  ]

  joined = "\n".join(lines)
  return joined


def _render_report_steps(runs: list[ConsolidatedQARunOutputs]) -> str:
  # Build one dictionary per run, mapping each step ID to its full result.
  steps_by_run = [{step.step_id: step for step in run.step_outputs} for run in runs]
  # Build the shared row order by keeping each step ID the first time it appears.
  step_ids = dict.fromkeys(step_id for steps in steps_by_run for step_id in steps)
  lines: list[str] = []
  # Render one row per step ID.
  for index, step_id in enumerate(step_ids, start=1):
    # Look up the same step ID in every run. A missing result renders as Not run.
    entries = [steps.get(step_id) for steps in steps_by_run]
    lines.append(_row(f"**Step-{index}**", [_step_cell(entry) for entry in entries]))

  return "\n".join(lines)


def _render_report_outputs(runs: list[ConsolidatedQARunOutputs]) -> str:
  lines = [
    _row("**Logs**", [_output_link(run.run_outputs.get("commands_log", "")) for run in runs]),
    _row("**JSON**", [_output_link(run.run_outputs.get("report_json", "")) for run in runs]),
  ]
  return "\n".join(lines)


def generate_report(runs: list[ConsolidatedQARunOutputs], heading: str) -> str:
  if not runs:
    raise ValueError("You must specify at least one run to render into report")
  top = render_report_top(runs, heading)
  steps = _render_report_steps(runs)
  outputs = _render_report_outputs(runs)
  return f"{top}\n{steps}\n{outputs}"


def _screenshot_summary(run: ConsolidatedQARunOutputs) -> str:
  return (
    f"Expected: **{run.resolved['expected_screenshots']}**; "
    f"Captured: **{run.resolved['captured_screenshots']}**"
  )


def _step_cell(step: QAStepOutput | None) -> str:
  if not step:
    return "Not run"
  lines = [
    f"Result: **{step.status.upper()}**",
    f"Emulator: {step.emulator or 'none'}",
  ]
  lines.extend(f"{key}: {value}" for key, value in step.step_args.items())
  for index, path in enumerate(step.screenshot_ctx.paths, start=1):
    image_path = escape(str(path), quote=True)
    lines.append(f'<img src="{image_path}" alt="Screenshot {index}">')
  return "<br>".join(lines)


def _output_link(path: str) -> str:
  if not path:
    return "none"
  return f"[{Path(path).name}]({path})"


def _row(label: str, values: list[str]) -> str:
  return f"| {" | ".join([label, *values])} |"


def _format_date(value: str) -> str:
  timestamp = datetime.fromisoformat(value)
  return timestamp.astimezone().strftime("%B %-d, %Y at %-I:%M:%S %p %Z")
