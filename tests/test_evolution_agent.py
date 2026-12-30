from __future__ import annotations

import hashlib
from pathlib import Path
import tempfile
import unittest
from unittest.mock import patch

from reaper.evolution_agent import (
    EvolutionAgentError,
    Proposal,
    RprEvolutionAgent,
    run_reaper_task,
    sha256_text,
    validate_relative_rpr_path,
)


class EvolutionAgentPathTests(unittest.TestCase):
    def test_accepts_only_registered_relative_rpr_paths(self) -> None:
        self.assertEqual(validate_relative_rpr_path("selfhost/compiler.rpr"), "selfhost/compiler.rpr")
        self.assertEqual(validate_relative_rpr_path("main.rpr"), "main.rpr")
        for candidate in (
            "../outside.rpr",
            "/tmp/source.rpr",
            "C:/repo/source.rpr",
            "reaper\\source.rpr",
            "docs/readme.md",
            "unknown/source.rpr",
            "reaper/./source.rpr",
        ):
            with self.subTest(candidate=candidate):
                with self.assertRaises(EvolutionAgentError):
                    validate_relative_rpr_path(candidate)

    def test_refuses_symlinked_source(self) -> None:
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            (root / "reaper").mkdir()
            outside = root / "outside.rpr"
            outside.write_text("emit 1\n", encoding="utf-8")
            link = root / "reaper" / "linked.rpr"
            try:
                link.symlink_to(outside)
            except (OSError, NotImplementedError):
                self.skipTest("symlink creation is unavailable")
            agent = RprEvolutionAgent(root)
            with self.assertRaisesRegex(EvolutionAgentError, "symbolic links"):
                agent._safe_path("reaper/linked.rpr")


class EvolutionAgentProposalTests(unittest.TestCase):
    def setUp(self) -> None:
        self.temp = tempfile.TemporaryDirectory()
        self.root = Path(self.temp.name)
        (self.root / "reaper").mkdir()
        (self.root / "selfhost").mkdir()
        contract_source = Path(__file__).resolve().parents[1] / "selfhost" / "reaper_evolution_agent.rpr"
        (self.root / "selfhost" / "reaper_evolution_agent.rpr").write_text(
            contract_source.read_text(encoding="utf-8"), encoding="utf-8"
        )
        self.source_path = self.root / "reaper" / "sample.rpr"
        self.source_path.write_text("emit 1\n", encoding="utf-8")
        self.agent = RprEvolutionAgent(self.root)

    def tearDown(self) -> None:
        self.temp.cleanup()

    def proposal(self, *, path="reaper/sample.rpr", source="emit 2\n", expected=None):
        current = self.source_path.read_bytes()
        digest = expected or hashlib.sha256(current).hexdigest()
        return [
            "reaper.rpr-evolution-proposal.v1",
            "sample-improvement",
            "A focused change to the sample Reaper source.",
            [[path, digest, source]],
            [],
        ]

    def test_validates_a_hash_pinned_source_replacement(self) -> None:
        with patch.object(self.agent, "_verify_source"):
            proposal = self.agent._validate_proposal(self.proposal())
        self.assertEqual(proposal.proposal_id, "sample-improvement")
        self.assertEqual(proposal.changes[0].new_sha256, sha256_text("emit 2\n"))

    def test_rejects_stale_hash_and_no_op(self) -> None:
        with patch.object(self.agent, "_verify_source"):
            with self.assertRaisesRegex(EvolutionAgentError, "stale source"):
                self.agent._validate_proposal(self.proposal(expected="0" * 64))
            with self.assertRaisesRegex(EvolutionAgentError, "no-op"):
                self.agent._validate_proposal(self.proposal(source="emit 1\n"))

    def test_rejects_duplicate_paths_and_non_rpr_targets(self) -> None:
        digest = hashlib.sha256(self.source_path.read_bytes()).hexdigest()
        duplicate = [
            "reaper.rpr-evolution-proposal.v1", "duplicate-change",
            "This proposal repeats a file path twice.",
            [["reaper/sample.rpr", digest, "emit 2\n"], ["reaper/sample.rpr", digest, "emit 3\n"]], [],
        ]
        with patch.object(self.agent, "_verify_source"):
            with self.assertRaisesRegex(EvolutionAgentError, "duplicate change path"):
                self.agent._validate_proposal(duplicate)
            with self.assertRaises(EvolutionAgentError):
                self.agent._validate_proposal(self.proposal(path="reaper/sample.py"))

    def test_materializes_then_verifies_a_transaction(self) -> None:
        digest = hashlib.sha256(self.source_path.read_bytes()).hexdigest()
        from reaper.evolution_agent import Change
        proposal = Proposal(
            "sample-improvement", "Update the source with a verified replacement.",
            (), (),
        )
        proposal = Proposal(
            proposal.proposal_id, proposal.summary,
            (Change("reaper/sample.rpr", digest, "emit 2\n", sha256_text("emit 2\n")),), (),
        )
        with patch.object(self.agent, "_verify_source"), patch.object(self.agent, "_run_checks"):
            paths = self.agent._apply_changes(proposal)
        self.assertEqual(paths, ("reaper/sample.rpr",))
        self.assertEqual(self.source_path.read_text(encoding="utf-8"), "emit 2\n")

    def test_rolls_back_when_post_write_verification_fails(self) -> None:
        original = self.source_path.read_bytes()
        digest = hashlib.sha256(original).hexdigest()
        from reaper.evolution_agent import Change
        proposal = Proposal(
            "rollback-improvement", "A replacement used to exercise rollback.",
            (Change("reaper/sample.rpr", digest, "emit 9\n", sha256_text("emit 9\n")),), (),
        )
        with patch.object(self.agent, "_verify_source", side_effect=EvolutionAgentError("bad candidate")), patch.object(self.agent, "_run_checks"):
            with self.assertRaisesRegex(EvolutionAgentError, "rolled back"):
                self.agent._apply_changes(proposal)
        self.assertEqual(self.source_path.read_bytes(), original)


class ReaperTaskIntegrationTests(unittest.TestCase):
    def test_sample_task_produces_a_dry_run_without_mutating_source(self) -> None:
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            (root / "reaper").mkdir()
            (root / "selfhost").mkdir()
            (root / "evolution" / "tasks").mkdir(parents=True)
            repository = Path(__file__).resolve().parents[1]
            (root / "selfhost" / "reaper_evolution_agent.rpr").write_text(
                (repository / "selfhost" / "reaper_evolution_agent.rpr").read_text(encoding="utf-8"),
                encoding="utf-8",
            )
            (root / "evolution" / "tasks" / "normalize_trailing_whitespace.rpr").write_text(
                (repository / "evolution" / "tasks" / "normalize_trailing_whitespace.rpr").read_text(encoding="utf-8"),
                encoding="utf-8",
            )
            target = root / "reaper" / "sample.rpr"
            target.write_text("emit 1  \n", encoding="utf-8")

            agent = RprEvolutionAgent(root)
            report = agent.run_cycle(1)

            self.assertEqual(report.proposals, 1)
            self.assertEqual(report.proposed_changes, ("reaper/sample.rpr",))
            self.assertEqual(target.read_text(encoding="utf-8"), "emit 1  \n")


class RestrictedReaperTaskTests(unittest.TestCase):
    def test_executes_standalone_rpr_task_and_self_test(self) -> None:
        with tempfile.TemporaryDirectory() as directory:
            task = Path(directory) / "task.rpr"
            task.write_text(
                'craft self_test() { yield true }\n'
                'craft evolve(context) { yield context["target"] }\n',
                encoding="utf-8",
            )
            result, _tested = run_reaper_task(task, {"target": "reaper/sample.rpr"})
            self.assertEqual(result, "reaper/sample.rpr")

    def test_rejects_filesystem_capabilities(self) -> None:
        with tempfile.TemporaryDirectory() as directory:
            task = Path(directory) / "task.rpr"
            task.write_text(
                'craft evolve(context) { file_open("secret.txt", "r") }\n',
                encoding="utf-8",
            )
            with self.assertRaisesRegex(EvolutionAgentError, "unknown name|failed"):
                run_reaper_task(task, {})

    def test_rejects_module_imports(self) -> None:
        with tempfile.TemporaryDirectory() as directory:
            task = Path(directory) / "task.rpr"
            task.write_text(
                'import "../reaper/runtime.rpr" as runtime\n'
                'craft evolve(context) { yield nothing }\n',
                encoding="utf-8",
            )
            with self.assertRaisesRegex(EvolutionAgentError, "cannot import|failed"):
                run_reaper_task(task, {})


if __name__ == "__main__":
    unittest.main()
