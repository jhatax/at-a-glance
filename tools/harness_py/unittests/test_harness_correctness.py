from __future__ import annotations

import json
import unittest
from pathlib import Path
from tempfile import TemporaryDirectory
from typing import Final
from unittest.mock import Mock, patch

from ataglanceharness import handle_validate_plan
from pebbleadapter import PebbleAdapter
from qaharnessconfig import THEME_VALUES
from qaharnessruntime import (
  REPORT_STEP_SCHEMA,
  ConsolidatedQARunOutputs,
  QAStepOutput,
  ScreenshotsContext,
)
from qaplangrammar import QAPlanGrammar
from qaplanparser import parse_scenario, parse_suite
from qaplanresolver import AllStep, LocationStep, MemberDiscard, load_and_validate_plan
from qareportrenderer import generate_report
from qaresultinspector import write_summary_report

QA_ROOT: Final = Path(__file__).resolve().parents[3] / "qa"
PLANS_ROOT: Final = QA_ROOT / "plans"
FIXTURES_ROOT: Final = Path(__file__).resolve().parent / "fixtures"


class HarnessCorrectnessTests(unittest.TestCase):

  def test_connection_startup_keeps_the_original_error(self) -> None:
    for socket_open in (False, True):
      with self.subTest(socket_open=socket_open):
        socket = Mock() if socket_open else None
        error = PermissionError("Emulator startup failed")
        connection = Mock()
        connection.transport.ws = socket
        connection.connect.side_effect = error

        with (
            patch("pebbleadapter.ManagedEmulatorTransport"),
            patch("pebbleadapter.PebbleEmulatorConnection", return_value=connection),
            self.assertRaises(PermissionError) as caught,
            PebbleAdapter(print).create_connection("emery", []),
        ):
          self.fail("Startup failure should prevent the connection from being yielded")

        self.assertIs(caught.exception, error)
        if socket is not None:
          socket.close.assert_called_once_with()

  def test_parser_returns_parsed_scenario_without_expanding(self) -> None:
    screenshots, emulators, displays, steps, _ = parse_scenario(PLANS_ROOT / "canary.scenario")
    self.assertEqual(screenshots, "yes")
    self.assertEqual(emulators, ["emery"])
    self.assertEqual(displays, ["white"])
    self.assertEqual(len(steps), 2)
    self.assertNotIn("emulator", steps[0].fields)

  def test_canary_is_a_real_integrated_step(self) -> None:
    expected_steps: Final[int] = 2
    screenshots, emulators, displays, steps, _ = parse_scenario(PLANS_ROOT / "canary.scenario")
    self.assertEqual(screenshots, "yes")
    self.assertEqual(emulators, ["emery"])
    self.assertEqual(displays, ["white"])
    self.assertEqual([step.capability for step in steps], ["all", "all"])

    plan = load_and_validate_plan("canary", PLANS_ROOT)
    self.assertEqual(plan.step_count, expected_steps)
    step = next(iter(plan.steps.values()))
    self.assertIsInstance(step, AllStep)
    self.assertTrue(step.capture_screenshots)
    self.assertEqual(
      plan.expected_screenshots,
      expected_steps * QAPlanGrammar.EXPECTED_SCREENSHOTS["all"],
    )

  def test_parser_returns_parsed_suite_with_resolved_scenarios(self) -> None:
    discovered = {}
    repeated, parsed = parse_suite(
      FIXTURES_ROOT / "scenarios" / "qa-emery.suite",
      discovered,
    )
    self.assertEqual(
      [member.name for member in parsed],
      ["emery-weather", "emery-battery", "emery-health", "emery-location"],
    )
    self.assertEqual(
      list(discovered),
      [
        ("scenario", "emery-weather"),
        ("scenario", "emery-battery"),
        ("scenario", "emery-health"),
        ("scenario", "emery-location"),
      ],
    )
    self.assertEqual(repeated, [])

  def test_parser_returns_direct_suite_members_in_order(self) -> None:
    _discarded, members = parse_suite(FIXTURES_ROOT / "scenarios" / "run-them-all.suite", )
    self.assertEqual(
      [(member.kind, member.name) for member in members],
      [
        ("scenario", "weather"),
        ("scenario", "battery"),
        ("scenario", "health"),
        ("matrix", "slice3-matrix"),
      ],
    )

  def test_visual_refresh_suite_expands_color_and_flint_matrices(self) -> None:
    plan = load_and_validate_plan("visual-refresh", PLANS_ROOT)
    color_configs = [
      (emulator, theme) for emulator in ("emery", "chalk", "basalt", "gabbro")
      for theme in ("oxford", "white-black", "celeste-oxford", "celeste-black", "white-oxford")
    ]
    self.assertEqual(plan.path, PLANS_ROOT / "visual-refresh.suite")
    self.assertEqual(
      plan.execution_configs, color_configs + [("flint", "black"), ("flint", "white-black")]
    )
    self.assertEqual(plan.discarded, [])
    self.assertEqual(plan.step_count, 44)
    self.assertTrue(all(step.capture_screenshots for step in plan.steps.values()))
    self.assertEqual(plan.expected_screenshots, 88)
    self.assertEqual(plan.captured_screenshots, 0)

  def test_theme_values_match_the_watch_app_message_contract(self) -> None:
    self.assertEqual(
      THEME_VALUES, {
        "white": 1,
        "black": 4,
        "celeste": 2,
        "oxford": 8,
        "white-black": 5,
        "white-oxford": 9,
        "celeste-black": 6,
        "celeste-oxford": 10,
      }
    )

  def test_day_night_visual_refresh_sends_both_transitions_on_each_watch(self) -> None:
    plan = load_and_validate_plan("smoke-theme", PLANS_ROOT)
    self.assertEqual(plan.execution_configs, [("emery", "white-black"), ("flint", "white-black")])
    self.assertEqual(plan.expected_screenshots, 6)
    self.assertEqual(plan.discarded, [])

    for emulator, _ in plan.execution_configs:
      connection = Mock()
      screenshot = Mock()
      for step in plan.steps.values():
        if step.emulator == emulator:
          step.run(connection, screenshot)

      packets = [call.args[0] for call in connection.send_app_message.call_args_list]
      self.assertEqual([packet[10005] for packet in packets], [5, 5, 5])
      self.assertEqual([packet[10004] for packet in packets], [1, 0, 1])
      self.assertEqual(screenshot.call_count, 3)

  def test_location_scenario_loads_and_expands(self) -> None:
    location_plan = FIXTURES_ROOT / "scenarios" / "emery-location.scenario"
    plan = load_and_validate_plan(str(location_plan))
    self.assertEqual(len(plan.steps), 6)
    locations: list[str] = []
    for step in plan.steps.values():
      self.assertTrue(isinstance(step, LocationStep))
      self.assertTrue(isinstance(step.location, str))
      locations.append(step.location)
    self.assertEqual(
      locations, [
        "LÀs-_ÿegasÿ",
        "LÀs-_ÿegasÿÅÉÑØ",
        "Oakland",
        "San-Francisco",
        "Cabo San Lucas",
        "Las_Vegas",
      ]
    )
    self.assertEqual(plan.expected_screenshots, 6)

  def test_direct_scenario_path_loads(self) -> None:
    path = PLANS_ROOT / "qa-smoke.matrix"
    plan = load_and_validate_plan(str(path))
    self.assertEqual(plan.name, "qa-smoke")
    self.assertEqual(plan.path, path)

  def test_matrix_loads_preamble_and_step_files(self) -> None:
    path = FIXTURES_ROOT / "scenarios" / "slice3-matrix.matrix"
    plan = load_and_validate_plan(str(path))
    self.assertEqual(plan.name, "slice3-matrix")
    self.assertEqual(len(plan.execution_configs), 6)
    self.assertEqual(len(plan.steps), 18)
    self.assertEqual(plan.expected_screenshots, 18)

  def test_suite_aggregates_matrix_members(self) -> None:
    _discarded, members = parse_suite(FIXTURES_ROOT / "scenarios" / "run-them-all.suite", )
    self.assertIn(
      ("matrix", "slice3-matrix"),
      [(member.kind, member.name) for member in members],
    )

  def test_nested_suite_members_are_discovered_once_in_order(self) -> None:
    plan = load_and_validate_plan(
      str(FIXTURES_ROOT / "scenarios" / "duplicate-nested-members.suite")
    )
    self.assertEqual(
      plan.execution_configs,
      [("emery", "white"), ("chalk", "black")],
    )
    self.assertEqual(len(plan.steps), 2)
    self.assertEqual(
      [step.capability for step in plan.steps.values()],
      ["weather", "battery"],
    )

  def test_missing_suite_member_is_discarded_without_resolution(self) -> None:
    plan = load_and_validate_plan(str(FIXTURES_ROOT / "scenarios" / "suite-missing-member.suite"))
    self.assertEqual(plan.step_count, 1)
    self.assertEqual(len(plan.discarded), 1)
    self.assertEqual(
      plan.discarded[0],
      MemberDiscard(
        kind="scenario",
        name="missing-scenario",
        reason="Unknown included plan 'missing-scenario'",
      ),
    )

  def test_commit_smoke_loads_and_expands_across_visual_matrix(self) -> None:
    expected_steps_by_type: Final[int] = 6
    plan = load_and_validate_plan("qa-smoke", PLANS_ROOT)
    self.assertEqual(plan.name, "qa-smoke")
    self.assertEqual(len(plan.execution_configs), expected_steps_by_type)
    self.assertEqual(len(plan.steps), 12)
    self.assertEqual(
      [step.capability for step in plan.steps.values()],
      ["all"] * expected_steps_by_type + ["battery"] * expected_steps_by_type,
    )
    self.assertTrue(all(step.capture_screenshots for step in plan.steps.values()))
    self.assertEqual(
      plan.expected_screenshots,
      expected_steps_by_type * QAPlanGrammar.EXPECTED_SCREENSHOTS["all"] +
      expected_steps_by_type * QAPlanGrammar.EXPECTED_SCREENSHOTS["battery"],
    )
    self.assertEqual(plan.captured_screenshots, 0)
    first_step = next(iter(plan.steps.values()))
    first_step.captured_screenshots = 2

  def test_report_step_projection_matches_report_schema(self) -> None:
    from qaplanexecutor_threaded import PlanExecutionState
    plan = load_and_validate_plan("canary", PLANS_ROOT)
    step = next(iter(plan.steps.values()))
    exec_state = PlanExecutionState(
      plan=plan,
      step_results=[{
        "step_result_id": step.step_id,
        "status": "passed",
        "screenshot_paths": [],
      }],
      runtime=None,
      results_q=None,
    )
    exec_state.build_step_outputs()
    row = exec_state.step_outputs[0]
    self.assertEqual(set(row.step_args), set(REPORT_STEP_SCHEMA[step.capability]))
    self.assertNotIn("emulator", row.step_args)
    self.assertNotIn("capture_screenshots", row.step_args)
    self.assertNotIn("expected_screenshots", row.step_args)
    self.assertNotIn("captured_screenshots", row.step_args)
    self.assertNotIn("_step_id", row.step_args)

  def test_pre_push_gate_combines_visual_refresh_and_bluetooth(self) -> None:
    plan = load_and_validate_plan("pre-push-gate", PLANS_ROOT)
    self.assertEqual(plan.name, "pre-push-gate")
    self.assertEqual(len(plan.execution_configs), 23)
    self.assertEqual(plan.step_count, 46)
    self.assertEqual(
      [
        (step.emulator, step.display)
        for step in plan.steps.values() if step.capability == "bluetooth"
      ],
      [
        ("emery", "black"),
        ("flint", "black"),
      ],
    )
    self.assertEqual(plan.expected_screenshots, 92)
    self.assertEqual(plan.captured_screenshots, 0)

  def test_pre_release_gate_preserves_supported_coverage_without_discards(self) -> None:
    plan = load_and_validate_plan("pre-release-gate", PLANS_ROOT)
    self.assertEqual(plan.path, PLANS_ROOT / "pre-release-gate.suite")
    self.assertEqual(plan.discarded, [])
    self.assertEqual(len(plan.execution_configs), 18)
    self.assertEqual(plan.step_count, 120)
    self.assertEqual(plan.expected_screenshots, 152)

    for emulator, theme in plan.execution_configs:
      with self.subTest(emulator=emulator, theme=theme):
        capabilities = [
          step.capability for step in plan.steps.values()
          if (step.emulator, step.display) == (emulator, theme)
        ]
        updates = ["weather", "location", "weather", "location"]
        expected = updates if emulator == "aplite" else ["all", "health", *updates, "all"]
        self.assertEqual(capabilities, expected)

  def test_direct_suite_path_loads(self) -> None:
    path = PLANS_ROOT / "pre-push-gate.suite"
    plan = load_and_validate_plan(str(path))
    self.assertEqual(plan.name, "pre-push-gate")
    self.assertEqual(plan.path, path)

  def test_unknown_step_field_is_rejected(self) -> None:
    path = FIXTURES_ROOT / "invalid-scenarios" / "unknown-option.scenario"
    with self.assertRaisesRegex(ValueError, "Plan has no valid STEP directives"):
      handle_validate_plan(str(path))

  def test_suite_include_cycle_is_ignored(self) -> None:
    path = FIXTURES_ROOT / "invalid-scenarios" / "include-cycle-a.suite"
    plan = load_and_validate_plan(str(path), path.parent)
    self.assertEqual(plan.step_count, 1)
    self.assertEqual(plan.execution_configs, [("emery", "white")])
    self.assertEqual(
      [item.name for item in plan.discarded if isinstance(item, MemberDiscard)],
      ["cycle-base", "include-cycle-a"],
    )

  def test_unsupported_emulator_is_rejected(self) -> None:
    path = FIXTURES_ROOT / "invalid-scenarios" / "unsupported-emulator.scenario"
    with self.assertRaisesRegex(ValueError, "Unsupported emulator"):
      handle_validate_plan(str(path))

  def test_unsupported_display_mode_is_rejected(self) -> None:
    path = FIXTURES_ROOT / "invalid-scenarios" / "unsupported-display.scenario"
    with self.assertRaisesRegex(ValueError, "No supported emulator/display configurations remain"):
      handle_validate_plan(str(path))

  def test_color_display_mode_is_rejected_on_monochrome_emulator(self) -> None:
    path = FIXTURES_ROOT / "invalid-scenarios" / "color-display-on-monochrome.scenario"
    with self.assertRaisesRegex(ValueError, "No supported emulator/display configurations remain"):
      handle_validate_plan(str(path))

  def test_validate_handler_returns_process_status(self) -> None:
    self.assertEqual(handle_validate_plan(str(PLANS_ROOT / "qa-smoke")), 0)

  def test_capability_arguments_are_validated_by_key(self) -> None:
    self.assertTrue(
      QAPlanGrammar.does_step_have_needed_attributes(
        "battery", {
          "charging": "0",
          "level": "50",
          "orientation": "0",
        }
      )
    )
    self.assertFalse(QAPlanGrammar.does_step_have_needed_attributes("battery", {"level": "50"}))
    with self.assertRaisesRegex(ValueError, "Unsupported capability"):
      QAPlanGrammar.does_step_have_needed_attributes("unknown", {"charging": "0", "level": "50"})

  def test_report_step_accepts_capability_arguments_in_any_order(self) -> None:
    step = QAStepOutput.from_dict(
      {
        "step_id": "battery_emery_white_50_0_horizontal",
        "capability": "battery",
        "status": "passed",
        "emulator": "emery",
        "step_args": {
          "charging": 0,
          "display": "white",
          "level": 50,
          "orientation": 0,
        },
        "screenshot_ctx": {
          "expected": 0,
          "captured": 0,
          "paths": []
        },
      }
    )
    self.assertEqual(step.capability, "battery")
    self.assertEqual(step.screenshot_ctx.captured, 0)

  def test_summary_report_matches_report_fixture(self) -> None:
    report_root = FIXTURES_ROOT / "reports" / "canary"
    expected = (report_root / "summary.md").read_text(encoding="utf-8").strip()

    with TemporaryDirectory() as temporary_directory:
      generated_summary = Path(temporary_directory) / "GeneratedReport.md"
      generated = write_summary_report(report_root, generated_summary).strip()
      self.assertEqual(generated, expected)

  def test_comparison_report_aligns_reordered_steps_and_marks_missing_results(self) -> None:
    comparison = FIXTURES_ROOT / "reports" / "comparison"
    runs = [
      ConsolidatedQARunOutputs.from_dict(
        json.loads((comparison / run / "report.json").read_text(encoding="utf-8"))
      ) for run in ("run-a", "run-b")
    ]

    report = generate_report(runs, "# QA Comparison")
    rows = [
      line.strip("| ").split(" | ") for line in report.splitlines() if line.startswith("| **Step-")
    ]

    # The battery levels identify steps A through D as 80, 70, 85, and 90.
    expected_rows = [
      ("**Step-1**", ["level: 80", "level: 80"]),
      ("**Step-2**", ["level: 70", "Not run"]),
      ("**Step-3**", ["level: 85", "level: 85"]),
      ("**Step-4**", ["Not run", "level: 90"]),
    ]
    self.assertEqual(len(rows), len(expected_rows))
    for (label, *cells), (expected_label, expected_cells) in zip(rows, expected_rows):
      with self.subTest(row=expected_label):
        self.assertEqual(label, expected_label)
        self.assertEqual(len(cells), len(expected_cells))
        for cell, expected in zip(cells, expected_cells):
          if expected == "Not run":
            self.assertEqual(cell, expected)
          else:
            self.assertIn(expected, cell.split("<br>"))

  def test_report_rejects_screenshot_path_count_mismatch(self) -> None:
    with self.assertRaisesRegex(ValueError, "Captured screenshots mismatch"):
      ScreenshotsContext.from_dict(
        {
          "expected": 1,
          "captured": 0,
          "paths": ["screenshots/step.png"],
        }
      )

  def test_report_rejects_capture_count_greater_than_expected(self) -> None:
    with self.assertRaisesRegex(ValueError, "Captured screenshots mismatch"):
      ScreenshotsContext.from_dict(
        {
          "expected": 1,
          "captured": 2,
          "paths": ["one.png", "two.png"],
        }
      )

  def test_run_identity_matches_timestamp_and_folder(self) -> None:
    run = ConsolidatedQARunOutputs.from_dict(
      {
        "plan":
        "canary",
        "started_at":
        "20260727T154241",
        "output_folder":
        "/tmp/20260727T154241-pid1234",
        "run_id":
        "20260727T154241-pid1234",
        "status":
        "passed",
        "resolved": {
          "expected_screenshots": 0,
          "captured_screenshots": 0,
        },
        "run_outputs": {
          "root": "/tmp/20260727T154241-pid1234"
        },
        "step_count":
        1,
        "step_outputs": [
          {
            "step_id": "battery_emery_white_50_0_horizontal",
            "capability": "battery",
            "status": "passed",
            "emulator": "emery",
            "step_args": {
              "charging": 0,
              "display": "white",
              "level": 50,
              "orientation": 0,
            },
            "screenshot_ctx": {
              "expected": 0,
              "captured": 0,
              "paths": []
            },
          }
        ],
      }
    )
    self.assertEqual(run.run_id, "20260727T154241-pid1234")

  def test_run_identity_rejects_run_id_mismatch(self) -> None:
    report = {
      "plan":
      "canary",
      "started_at":
      "20260727T154242",
      "output_folder":
      "/tmp/20260727T154241-pid1234",
      "run_id":
      "20260727T154242-pid1234",
      "status":
      "passed",
      "resolved": {
        "expected_screenshots": 0,
        "captured_screenshots": 0,
      },
      "run_outputs": {
        "root": "/tmp/20260727T154241-pid1234"
      },
      "step_count":
      1,
      "step_outputs": [
        {
          "step_id": "battery_emery_white_50_0_horizontal",
          "capability": "battery",
          "status": "passed",
          "emulator": "emery",
          "step_args": {
            "charging": 0,
            "display": "white",
            "level": 50,
            "orientation": 0,
          },
          "screenshot_ctx": {
            "expected": 0,
            "captured": 0,
            "paths": []
          },
        }
      ],
    }
    with self.assertRaisesRegex(ValueError, "Run-id and output_folder"):
      ConsolidatedQARunOutputs.from_dict(report)

  def test_report_rejects_missing_required_resolved_context(self) -> None:
    path = FIXTURES_ROOT / "invalid-reports" / "missing-resolved.json"
    with self.assertRaisesRegex(ValueError, "resolved"):
      ConsolidatedQARunOutputs.from_dict(json.loads(path.read_text(encoding="utf-8")))

  def test_report_rejects_invalid_screenshot_count(self) -> None:
    path = FIXTURES_ROOT / "invalid-reports" / "invalid-screenshot-count.json"
    with self.assertRaisesRegex(ValueError, "Captured screenshots mismatch"):
      ConsolidatedQARunOutputs.from_dict(json.loads(path.read_text(encoding="utf-8")))

  def test_report_rejects_unknown_capability(self) -> None:
    path = FIXTURES_ROOT / "invalid-reports" / "unknown-capability.json"
    with self.assertRaisesRegex(ValueError, "Invalid capability"):
      ConsolidatedQARunOutputs.from_dict(json.loads(path.read_text(encoding="utf-8")))


if __name__ == "__main__":
  unittest.main()
