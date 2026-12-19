from __future__ import annotations

import io
import json
import unittest
from contextlib import redirect_stderr, redirect_stdout
from pathlib import Path
from tempfile import TemporaryDirectory
from threading import Barrier, Event
from unittest.mock import MagicMock, Mock, call, patch

from ataglanceharness import _handle_install
from pebbleadapter import PebbleAdapter, PebbleEmulatorConnection, PebbleTimeoutError
from qaharnessconfig import REPO_ROOT
from qaplanexecutor_threaded import execute_plan_concurrently
from qaplanresolver import load_and_validate_plan


class TransportCancellationTests(unittest.TestCase):

  def test_install_response_wait_releases_subscription_when_stopped(self) -> None:
    stop = Event()
    with patch("pebbleadapter.PebbleConnection.__init__", return_value=None):
      connection = PebbleEmulatorConnection(Mock(), "emery", [], stop=stop)
    connection.event_handler = Mock()
    events = connection.event_handler.queue_events.return_value

    def cancel_during_wait(*, timeout):
      stop.set()
      raise PebbleTimeoutError()

    events.get.side_effect = cancel_during_wait
    with self.assertRaisesRegex(InterruptedError, "QA execution stopped"):
      connection.read_transport_message(object, object, timeout=300)

    events.get.assert_called_once()
    events.close.assert_called_once()


class EmulatorInstallTests(unittest.TestCase):

  def test_cli_install_and_restart_use_the_publish_bundle(self) -> None:
    with (
        redirect_stdout(io.StringIO()),
        patch.object(PebbleAdapter, "create_connection") as connect,
        patch.object(PebbleAdapter, "kill_emulator") as kill,
        patch("pebbleadapter.ToolAppInstaller") as installer,
        patch("pebbleadapter.APP_READY_DELAY_SECONDS", 0),
    ):
      connection = connect.return_value.__enter__.return_value
      self.assertEqual(_handle_install(["emery"]), 0)
      PebbleAdapter(Mock()).restart_emulator("emery")

    publish_install = call(
      connection,
      str(REPO_ROOT / "build/at-a-glance-publish.pbw"),
      quiet=True,
    )
    self.assertEqual(installer.call_args_list, [publish_install, publish_install])
    self.assertEqual(installer.return_value.install.call_count, 2)
    kill.assert_called_once_with("emery")


class PlanExecutionFailureTests(unittest.TestCase):

  def setUp(self) -> None:
    self.output_root = Path(self.enterContext(TemporaryDirectory()))
    self.enterContext(patch("qaharnessconfig.QARUNS_ROOT", self.output_root))
    self.shutdown = self.enterContext(patch.object(PebbleAdapter, "kill_emulators"))
    self.stdout = self.enterContext(redirect_stdout(io.StringIO()))
    self.stderr = self.enterContext(redirect_stderr(io.StringIO()))
    self.plan = load_and_validate_plan("smoke-theme")

  def test_failed_install_skips_only_that_emulator_and_generates_summary(self) -> None:
    connection = MagicMock()
    connection.screenshot.side_effect = lambda path: path.touch()
    with (
        patch.object(PebbleAdapter, "install_emulator", side_effect=[OSError("install failed"),
                                                                     None]) as install,
        patch.object(PebbleAdapter, "create_connection") as connect,
    ):
      connect.return_value.__enter__.return_value = connection
      self.assertEqual(execute_plan_concurrently(self.plan), 1)

    self.assertEqual(install.call_args_list, [call("emery"), call("flint")])
    self.assertEqual(
      [connection_call.args[0] for connection_call in connect.call_args_list], ["flint"] * 3
    )
    self.shutdown.assert_called_once_with(["emery", "flint"])
    run_dir = next(self.output_root.iterdir())
    self.assertIn("Skipping 'emery'", self.stdout.getvalue())
    self.assertIn("emulator install failed", (run_dir / "commands.log").read_text())
    self.assertTrue((run_dir / "summary.md").is_file())
    report = json.loads((run_dir / "report.json").read_text())
    self.assertEqual(report["status"], "failed")
    self.assertEqual(
      {
        emulator: {row["status"]
                   for row in report["step_outputs"] if row["emulator"] == emulator}
        for emulator in ("emery", "flint")
      },
      {
        "emery": {"failed"},
        "flint": {"passed"}
      },
    )

  def test_transient_log_write_resumes_after_three_retries(self) -> None:
    open_file = Path.open
    attempts = 0

    def flaky_open(path, *args, **kwargs):
      nonlocal attempts
      if path.name == "commands.log" and attempts < 3:
        attempts += 1
        raise OSError("temporarily unavailable")
      return open_file(path, *args, **kwargs)

    with (
        patch.object(Path, "open", flaky_open),
        patch("qaplanexecutor_threaded.sleep") as wait,
        patch.object(PebbleAdapter, "install_emulator"),
        patch.object(PebbleAdapter, "create_connection") as connect,
    ):
      connect.return_value.__enter__.return_value.screenshot.side_effect = lambda path: path.touch()
      self.assertEqual(execute_plan_concurrently(self.plan), 0)

    self.assertEqual([call.args for call in wait.call_args_list], [(2, ), (2, ), (2, )])
    self.assertEqual(connect.call_count, 6)

  def test_exhausted_log_writes_stop_both_workers_and_shut_down(self) -> None:
    workers_started = Barrier(2, timeout=3)
    open_file = Path.open
    failed_log = MagicMock()
    failed_log.__enter__.return_value.write.side_effect = OSError("log disk full")
    log_started = False

    def fail_append(path, *args, **kwargs):
      nonlocal log_started
      if path.name == "commands.log":
        if log_started:
          return failed_log
        log_started = True
      return open_file(path, *args, **kwargs)

    def execute_step(state, _step):
      workers_started.wait()
      if state.emulator == "emery":
        state.pebble.log_message("Test log record")
      if not state.stop.wait(3):
        raise AssertionError("Worker did not receive the stop signal")

    with (
        patch.object(Path, "open", fail_append),
        patch("qaplanexecutor_threaded.sleep") as wait,
        patch.object(PebbleAdapter, "install_emulator"),
        patch("qaplanexecutor_threaded._execute_emulator_step", side_effect=execute_step) as
        execute,
    ):
      self.assertEqual(execute_plan_concurrently(self.plan), 1)

    self.assertEqual(execute.call_count, 2)
    self.assertEqual(failed_log.__enter__.return_value.write.call_count, 4)
    self.assertEqual([call.args for call in wait.call_args_list], [(2, ), (2, ), (2, )])
    self.shutdown.assert_called_once_with(["emery", "flint"])
    self.assertIn("after 3 retries: log disk full", self.stderr.getvalue())
    run_dir = next(self.output_root.iterdir())
    self.assertTrue((run_dir / "summary.md").is_file())
    self.assertEqual(json.loads((run_dir / "report.json").read_text())["status"], "failed")
