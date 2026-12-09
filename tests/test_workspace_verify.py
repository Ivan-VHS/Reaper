from __future__ import annotations

import io
import subprocess
import tempfile
import unittest
from pathlib import Path

from reaper.apps.common import ApplicationInputError
from reaper.apps.workspace_verify import run as verify_workspace
from reaper.apps.application_forge import run as forge


def scaffold():
    return forge({
        "task": "scaffold",
        "project": {"id":"verification-demo","name":"Verification Demo","domain":"visual","version":"0.1.0","targets":["linux-x86_64"]},
        "requirements": [{
            "id":"safe-svg","title":"Safe SVG output","description":"Create escaped SVG assets.",
            "capability_id":"visual.svg-primitives","acceptance":["Valid SVG","Escaped text"]
        }],
        "inventory": {},
    })


class FakeProcess:
    def __init__(self, command, **kwargs):
        self.command = command
        self.stdout = io.BytesIO(b"fake stdout")
        self.stderr = io.BytesIO(b"")
        self.return_code = 0
        self.kwargs = kwargs

    def wait(self, timeout=None):
        if self.return_code == -999:
            raise subprocess.TimeoutExpired(self.command, timeout)
        return self.return_code

    def kill(self):
        self.return_code = -9


class WorkspaceVerifyTests(unittest.TestCase):
    def setUp(self):
        self.temp = tempfile.TemporaryDirectory()
        self.root = Path(self.temp.name)
        self.scaffold = scaffold()
        self.approval = {
            "approved":True,
            "plan_id":self.scaffold["plan"]["plan_id"],
            "approved_by":"local-operator",
            "approved_at_utc":"2026-12-05T12:00:00Z",
            "scope":"execute-approved-test-preset",
            "acknowledged_execution_risk":True,
            "trusted_local_workspace":True,
        }

    def tearDown(self):
        self.temp.cleanup()

    def payload(self, **changes):
        result={"workspace_root":str(self.root),"scaffold":self.scaffold,
                "approval":self.approval,"preset":"cmake-build-ctest"}
        result.update(changes)
        return result

    def test_fixed_cmake_preset_runs_three_steps_without_shell(self):
        calls=[]
        def fake(command, **kwargs):
            calls.append((command,kwargs))
            return FakeProcess(command,**kwargs)
        result=verify_workspace(self.payload(),process_factory=fake)
        self.assertEqual(result["status"],"PASS")
        self.assertEqual(result["step_count"],3)
        self.assertTrue(all(kwargs["shell"] is False for _,kwargs in calls))
        self.assertTrue(all(kwargs["cwd"]==str(self.root) for _,kwargs in calls))
        self.assertEqual(calls[0][0],["cmake","-S",".","-B","build","-DBUILD_TESTING=ON"])

    def test_approval_and_plan_binding_are_required(self):
        bad=dict(self.approval,approved=False)
        with self.assertRaisesRegex(ApplicationInputError,"explicit approval"):
            verify_workspace(self.payload(approval=bad))
        bad=dict(self.approval,plan_id="0"*24)
        with self.assertRaisesRegex(ApplicationInputError,"does not match"):
            verify_workspace(self.payload(approval=bad))
        bad=dict(self.approval,trusted_local_workspace=False)
        with self.assertRaisesRegex(ApplicationInputError,"trusted local workspace"):
            verify_workspace(self.payload(approval=bad))

    def test_arbitrary_commands_and_unknown_presets_are_not_accepted(self):
        with self.assertRaisesRegex(ApplicationInputError,"preset must be one of"):
            verify_workspace(self.payload(preset="bash -c rm"))
        bad=self.payload()
        bad["command"]="rm -rf"
        with self.assertRaises(ApplicationInputError):
            verify_workspace(bad)

    def test_stops_pipeline_after_first_failed_step(self):
        calls=[]
        def fake(command, **kwargs):
            calls.append(command)
            process=FakeProcess(command,**kwargs)
            if len(calls)==2:
                process.return_code=1
            return process
        result=verify_workspace(self.payload(),process_factory=fake)
        self.assertEqual(result["status"],"FAIL")
        self.assertEqual(result["step_count"],2)

    def test_report_states_that_execution_is_not_sandboxed(self):
        result=verify_workspace(self.payload(preset="python-unittest"),
            process_factory=lambda command,**kwargs: FakeProcess(command,**kwargs))
        self.assertTrue(result["execution_policy"]["project_code_executed"])
        self.assertTrue(result["execution_policy"]["not_a_sandbox"])
        self.assertFalse(result["execution_policy"]["network_isolated"])
        self.assertFalse(result["execution_policy"]["filesystem_isolated"])


if __name__=="__main__":
    unittest.main()
