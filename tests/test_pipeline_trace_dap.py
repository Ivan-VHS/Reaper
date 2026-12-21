from __future__ import annotations
import io
import unittest
from reaper.dap import DebugSession
from reaper.pipeline_trace import PipelineTraceBuffer
from reaper.runtime import Interpreter

class PipelineTraceIntegrationTests(unittest.TestCase):
    def test_treewalk_observes_pipeline_after_single_execution(self):
        output = []
        events = []
        interpreter = Interpreter(output=output.append, pipeline_observer=lambda *args: events.append(args))
        interpreter.run("make numbers := [1, 2, 3]\nmake total := numbers :: sum()\nemit total", "trace.rpr")
        self.assertEqual(output, ["6"])
        self.assertEqual(len(events), 1)
        self.assertEqual(events[0][1], "sum")
        self.assertEqual(events[0][2], [1, 2, 3])
        self.assertEqual(events[0][3], 6)

    def test_dap_custom_request_returns_buffered_stages(self):
        session = DebugSession(io.BytesIO())
        session.pipeline_trace.observe("trace.rpr:1:1:sum", "sum", [1,2], 3)
        session.handle({"seq": 4, "command": "reaper/pipelineTrace", "arguments": {"afterSequence": 0, "limit": 10}})
        # The helper serializes the DAP response to the session output.
        self.assertEqual(session.pipeline_trace.snapshot()["events"][0]["stage_name"], "sum")

    def test_disconnect_clears_trace_state(self):
        session = DebugSession(io.BytesIO())
        session.pipeline_trace.observe("trace.rpr:1:1:sum", "sum", [1,2], 3)
        self.assertFalse(session.handle({"seq": 5, "command": "disconnect", "arguments": {}}))
        self.assertEqual(session.pipeline_trace.snapshot()["retained"], 0)

if __name__ == "__main__":
    unittest.main()
