import os, tempfile, unittest
from pathlib import Path
from unittest.mock import patch
from reaper.noo_tah import Runtime, build_parser

class NooTahTests(unittest.TestCase):
    def test_explicit_node(self):
        with tempfile.TemporaryDirectory() as d:
            node=Path(d)/"node"; node.touch()
            with patch("reaper.noo_tah.shutil.which",return_value=None):
                self.assertEqual(Runtime.discover(str(node)).node,str(node.resolve()))
    def test_missing_node(self):
        with patch.dict(os.environ,{"NOO_TAH_NODE":""}), patch("reaper.noo_tah.shutil.which",return_value=None):
            with self.assertRaisesRegex(RuntimeError,"Node.js not found"): Runtime.discover()
    def test_run_arguments(self):
        a=build_parser().parse_args(["run","app.mjs","--","--port","3000"])
        self.assertEqual(a.args,["--port","3000"])
    def test_inspector_options(self):
        a=build_parser().parse_args(["inspect","--host","0.0.0.0","--port","9333","--brk","--timeout","3.5","server.mjs"])
        self.assertTrue(a.brk); self.assertEqual(a.port,"9333")
        self.assertEqual(a.timeout,3.5)

    def test_timeout_is_forwarded_to_node_process(self):
        with tempfile.TemporaryDirectory() as d:
            node=Path(d)/"node"; node.touch()
            rt=Runtime(str(node),None,None)
            with patch("reaper.noo_tah.subprocess.run") as run:
                rt.command(["-e","process.exit(0)"],timeout=1.25)
                self.assertEqual(run.call_args.kwargs["timeout"],1.25)

    def test_npm_and_npx_forward_timeout(self):
        rt=Runtime("node","npm-cli.js","npx-cli.js")
        with patch.object(rt,"command") as command:
            rt.npm_command(["ci"],timeout=15)
            self.assertEqual(command.call_args.kwargs["timeout"],15)
            rt.npx_command(["--version"],timeout=7)
            self.assertEqual(command.call_args.kwargs["timeout"],7)

    def test_timeout_rejects_non_finite_and_out_of_range_values(self):
        from reaper.noo_tah import positive_timeout
        import argparse
        for value in ("nan","inf","0","86401","not-a-number"):
            with self.subTest(value=value):
                with self.assertRaises(argparse.ArgumentTypeError):
                    positive_timeout(value)
    def test_project_command(self):
        a=build_parser().parse_args(["project","--cwd","/tmp"])
        self.assertEqual(a.action,"project")
    def test_runtime_command_never_shell(self):
        with tempfile.TemporaryDirectory() as d:
            node=Path(d)/"node"; node.touch()
            rt=Runtime(str(node),None,None)
            with patch("reaper.noo_tah.subprocess.run") as run:
                rt.command(["-e","process.exit(0)"])
                self.assertNotIn("shell",run.call_args.kwargs)
if __name__=="__main__": unittest.main()
