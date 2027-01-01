from __future__ import annotations

import difflib
import subprocess
import tempfile
import unittest
from pathlib import Path

from reaper.self_improvement import PatchProposal, SelfImprovementError, SelfImprovementLoop


class SelfImprovementLoopTests(unittest.TestCase):
    def setUp(self) -> None:
        self.temp = tempfile.TemporaryDirectory()
        self.root = Path(self.temp.name) / "project"
        for folder in ("reaper", "tests", "selfhost"):
            (self.root / folder).mkdir(parents=True)
        (self.root / "reaper" / "__init__.py").write_text("")
        (self.root / "reaper" / "__main__.py").write_text(
            "from pathlib import Path\nimport sys\n"
            "args=[x for x in sys.argv[1:] if not x.startswith('--')]\n"
            "raise SystemExit(1 if any(Path(x).is_file() and 'FAIL' in Path(x).read_text() for x in args) else 0)\n"
        )
        (self.root / "tests" / "test_smoke.py").write_text(
            "import unittest\nclass Smoke(unittest.TestCase):\n def test_ok(self): self.assertEqual(2, 1 + 1)\n"
        )
        (self.root / "selfhost" / "engine.rpr").write_text("craft value() { yield 1 }\n")
        (self.root / "selfhost" / "engine_tests.rpr").write_text('assert(true, "baseline")\n')
        self.git("init", "--quiet")
        self.git("config", "user.email", "test@example.invalid")
        self.git("config", "user.name", "Reaper Tests")
        self.git("add", ".")
        self.git("commit", "--quiet", "-m", "baseline")

    def tearDown(self) -> None:
        self.temp.cleanup()

    def git(self, *args: str) -> str:
        result = subprocess.run(["git", *args], cwd=self.root, capture_output=True, text=True)
        if result.returncode:
            self.fail(result.stderr or result.stdout)
        return result.stdout.strip()

    @staticmethod
    def patch(path: str, before: str, after: str) -> str:
        body = "".join(difflib.unified_diff(before.splitlines(True), after.splitlines(True),
                                            fromfile=f"a/{path}", tofile=f"b/{path}"))
        return f"diff --git a/{path} b/{path}\n" + body

    @staticmethod
    def new_file(path: str, text: str) -> str:
        lines = text.splitlines(True)
        body = "".join("+" + line for line in lines)
        return (f"diff --git a/{path} b/{path}\nnew file mode 100644\n--- /dev/null\n"
                f"+++ b/{path}\n@@ -0,0 +1,{len(lines)} @@\n{body}")

    def candidate(self, after: str = "craft value() { yield 2 }\n", test: str = 'assert(2 == 2, "fixed")\n') -> str:
        return self.patch("selfhost/engine.rpr", "craft value() { yield 1 }\n", after) + self.patch(
            "selfhost/engine_tests.rpr", 'assert(true, "baseline")\n', test
        )

    def test_accepts_checked_patch_and_leaves_checkout_clean(self) -> None:
        items = iter([PatchProposal(self.candidate(), "Fix scalar behavior"), None])
        report = SelfImprovementLoop(self.root, lambda _: next(items)).run()
        self.assertTrue(report.ready_for_review)
        self.assertIn("yield 2", report.accepted_patch)
        self.assertEqual(self.git("status", "--porcelain"), "")
        self.assertEqual((self.root / "selfhost/engine.rpr").read_text(), "craft value() { yield 1 }\n")

    def test_accepts_new_source_and_test_files(self) -> None:
        patch = self.new_file("selfhost/new.rpr", "craft fresh() { yield 3 }\n")
        patch += self.new_file("selfhost/new_tests.rpr", 'assert(3 == 3, "new")\n')
        report = SelfImprovementLoop(self.root, lambda _: PatchProposal(patch, "Add verified source")).run()
        self.assertTrue(report.ready_for_review)
        self.assertIn("selfhost/new.rpr", report.cycles[0].changed_paths)

    def test_missing_reaper_test_is_rejected(self) -> None:
        patch = self.patch("selfhost/engine.rpr", "craft value() { yield 1 }\n", "craft value() { yield 3 }\n")
        report = SelfImprovementLoop(self.root, lambda _: PatchProposal(patch, "Uncovered edit")).run()
        self.assertEqual(report.status, "candidate_rejected")
        self.assertIn("regression test", report.feedback)

    def test_changes_outside_selfhost_are_rejected(self) -> None:
        old = (self.root / "tests/test_smoke.py").read_text()
        patch = self.patch("tests/test_smoke.py", old, old.replace("import unittest", "import os"))
        report = SelfImprovementLoop(self.root, lambda _: PatchProposal(patch, "Escape")).run()
        self.assertEqual(report.status, "candidate_rejected")

    def test_failing_candidate_is_discarded(self) -> None:
        report = SelfImprovementLoop(self.root, lambda _: PatchProposal(
            self.candidate("craft value() { yield 9 }\n", 'emit "FAIL"\n'), "Broken edit"
        )).run()
        self.assertEqual(report.status, "candidate_rejected")
        self.assertFalse(report.ready_for_review)
        self.assertEqual(self.git("status", "--porcelain"), "")

    def test_duplicate_patch_stops_the_loop(self) -> None:
        proposal = PatchProposal(self.candidate(), "One improvement")
        values = iter([proposal, proposal])
        report = SelfImprovementLoop(self.root, lambda _: next(values), max_cycles=4).run()
        self.assertEqual(report.status, "partial_review_ready")
        self.assertIn("repeated", report.feedback)

    def test_dirty_checkout_and_invalid_cycle_budget_are_rejected(self) -> None:
        (self.root / "dirty.txt").write_text("x")
        loop = SelfImprovementLoop(self.root, lambda _: None)
        with self.assertRaisesRegex(SelfImprovementError, "not clean"):
            loop.run()
        with self.assertRaises(SelfImprovementError):
            SelfImprovementLoop(self.root, lambda _: None, max_cycles=9)

    def test_baseline_failure_stops_before_provider(self) -> None:
        (self.root / "tests/test_smoke.py").write_text("raise RuntimeError('broken')\n")
        self.git("add", ".")
        self.git("commit", "--quiet", "-m", "broken baseline")
        called = False

        def provider(_):
            nonlocal called
            called = True
            return None

        report = SelfImprovementLoop(self.root, provider).run()
        self.assertEqual(report.status, "baseline_failed")
        self.assertFalse(called)


if __name__ == "__main__":
    unittest.main()
