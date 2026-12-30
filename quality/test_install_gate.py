"""Gate orchestration tests: deliberately mock subprocesses, never claim PE validation."""
import os
from pathlib import Path
import subprocess
import tempfile
import unittest
from unittest.mock import patch
import verify_install_plan as gate


class InstallGateTests(unittest.TestCase):
    def test_missing_reference_fails_before_build(self):
        with tempfile.TemporaryDirectory() as tmp, patch.dict(os.environ, {"PSU_PLAN_EXE": str(Path(tmp)/"missing.exe")}), patch.object(gate.subprocess, "run") as run:
            with self.assertRaises(SystemExit):
                gate.main()
            run.assert_not_called()

    def test_strict_gate_failure_stops_before_other_commands(self):
        with tempfile.TemporaryDirectory() as tmp:
            ref = Path(tmp)/"fixture.exe"
            ref.touch()
            with patch.dict(os.environ, {"PSU_PLAN_EXE": str(ref), "PSU_PLAN_PSUC_EXE": ""}), patch.object(gate.subprocess, "run", side_effect=subprocess.CalledProcessError(1, "fixture")) as run:
                with self.assertRaises(subprocess.CalledProcessError):
                    gate.main()
                self.assertEqual(run.call_count, 1)
                self.assertIn("--build-gate", run.call_args.args[0])
                self.assertIn("--exe", run.call_args.args[0])

    def test_success_path_runs_failure_and_profile_fixtures(self):
        with tempfile.TemporaryDirectory() as tmp:
            ref = Path(tmp)/"fixture.exe"
            ref.touch()
            with patch.dict(os.environ, {"PSU_PLAN_EXE": str(ref), "PSU_PLAN_PSUC_EXE": ""}), patch.object(gate.subprocess, "run") as run:
                gate.main()
                calls = [c.args[0] for c in run.call_args_list]
                self.assertEqual(len(calls), 4)
                self.assertIn("--build-gate", calls[0])
                self.assertIn("--failure-fixture", calls[2])
                self.assertIn("--gate-psuc", calls[3])
                self.assertIn("--synthetic-clementine", calls[3])


if __name__ == "__main__":
    unittest.main()
