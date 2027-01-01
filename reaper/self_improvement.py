"""Bounded, review-gated improvement cycles for Reaper's .rpr sources."""
from __future__ import annotations

from dataclasses import asdict, dataclass
import hashlib
import json
import os
from pathlib import Path, PurePosixPath
import subprocess
import sys
import tempfile
from time import perf_counter
from typing import Callable, Sequence

MAX_CYCLES = 8
MAX_PATCH_BYTES = 1_000_000
MAX_CHANGED_FILES = 32
MAX_CHANGED_LINES = 5_000


class SelfImprovementError(ValueError):
    """The repository or candidate violated an evolution gate."""


@dataclass(frozen=True)
class CheckResult:
    name: str
    passed: bool
    duration_seconds: float
    summary: str


@dataclass(frozen=True)
class ProposalContext:
    cycle: int
    base_commit: str
    previous_feedback: str
    accepted_patch_digests: tuple[str, ...]
    current_diff: str


@dataclass(frozen=True)
class PatchProposal:
    patch: str
    summary: str


@dataclass(frozen=True)
class CycleResult:
    cycle: int
    summary: str
    patch_sha256: str
    changed_paths: tuple[str, ...]
    passed: bool
    checks: tuple[CheckResult, ...]
    feedback: str


@dataclass(frozen=True)
class SelfImprovementReport:
    root: str
    base_commit: str
    status: str
    cycles: tuple[CycleResult, ...]
    baseline_checks: tuple[CheckResult, ...]
    accepted_patch: str
    feedback: str

    @property
    def ready_for_review(self) -> bool:
        return bool(self.accepted_patch) and self.status in {
            "ready_for_review", "partial_review_ready", "cycle_budget_reached"
        }

    def to_dict(self, *, include_patch: bool = False) -> dict[str, object]:
        result = asdict(self)
        result["ready_for_review"] = self.ready_for_review
        if not include_patch:
            result.pop("accepted_patch")
            result["accepted_patch_sha256"] = hashlib.sha256(
                self.accepted_patch.encode("utf-8")
            ).hexdigest() if self.accepted_patch else ""
        return result

    def to_json(self, *, include_patch: bool = False) -> str:
        return json.dumps(self.to_dict(include_patch=include_patch), ensure_ascii=False, indent=2)


ProposalProvider = Callable[[ProposalContext], PatchProposal | None]


class SelfImprovementLoop:
    """Test provider-generated .rpr patches in a disposable Git worktree.

    The provider is caller-supplied. This class neither connects to a model nor
    writes, commits, pushes, approves or merges changes in the user's checkout.
    """

    def __init__(
        self,
        root: str | Path,
        proposal_provider: ProposalProvider,
        *,
        max_cycles: int = 3,
        timeout_seconds: int = 600,
    ) -> None:
        candidate = Path(root).expanduser()
        if candidate.is_symlink():
            raise SelfImprovementError("repository root must not be a symbolic link")
        try:
            self.root = candidate.resolve(strict=True)
        except OSError as error:
            raise SelfImprovementError(f"cannot resolve repository root: {error}") from error
        if not self.root.is_dir() or not callable(proposal_provider):
            raise SelfImprovementError("repository root and callable proposal provider are required")
        if type(max_cycles) is not int or not 1 <= max_cycles <= MAX_CYCLES:
            raise SelfImprovementError(f"max_cycles must be between 1 and {MAX_CYCLES}")
        if type(timeout_seconds) is not int or not 1 <= timeout_seconds <= 1800:
            raise SelfImprovementError("timeout_seconds must be between 1 and 1800")
        self.provider = proposal_provider
        self.max_cycles = max_cycles
        self.timeout_seconds = timeout_seconds

    def _run(self, command: Sequence[str], cwd: Path, input_text: str | None = None,
             timeout: int | None = None) -> subprocess.CompletedProcess[str]:
        env = os.environ.copy()
        env["GIT_TERMINAL_PROMPT"] = "0"
        try:
            return subprocess.run(
                list(command), cwd=cwd, input=input_text, capture_output=True,
                text=True, encoding="utf-8", errors="replace",
                timeout=timeout or self.timeout_seconds, check=False, shell=False, env=env,
            )
        except (OSError, subprocess.TimeoutExpired) as error:
            raise SelfImprovementError(f"command failed or timed out: {command[0]}: {error}") from error

    def _git(self, cwd: Path, *args: str, input_text: str | None = None) -> str:
        result = self._run(["git", *args], cwd, input_text, timeout=30)
        if result.returncode:
            raise SelfImprovementError((result.stderr or result.stdout).strip() or f"git {args[0]} failed")
        return result.stdout.strip()

    def _base_commit(self) -> str:
        top = Path(self._git(self.root, "rev-parse", "--show-toplevel")).resolve()
        if top != self.root:
            raise SelfImprovementError("root must be the Git repository top-level directory")
        if self._git(self.root, "status", "--porcelain", "--untracked-files=all"):
            raise SelfImprovementError("repository checkout is not clean; commit or stash changes first")
        return self._git(self.root, "rev-parse", "HEAD")

    def _check(self, cwd: Path, name: str, command: Sequence[str]) -> CheckResult:
        start = perf_counter()
        try:
            result = self._run(command, cwd)
            output = (result.stdout + "\n" + result.stderr).strip()
            summary = "\n".join(output.splitlines()[-10:]) or f"exit {result.returncode}"
            return CheckResult(name, result.returncode == 0, perf_counter() - start, summary)
        except SelfImprovementError as error:
            return CheckResult(name, False, perf_counter() - start, str(error))

    def _checks(self, cwd: Path, changed: Sequence[str] = ()) -> tuple[CheckResult, ...]:
        checks = [self._check(cwd, "python-syntax", [
            sys.executable, "-m", "compileall", "-q", "reaper", "tests"
        ])]
        if not checks[-1].passed:
            return tuple(checks)
        checks.append(self._check(cwd, "python-tests", [
            sys.executable, "-m", "unittest", "discover", "-s", "tests", "-v"
        ]))
        if not checks[-1].passed:
            return tuple(checks)
        runner = cwd / "selfhost" / "reaper_test_runner.rpr"
        if runner.is_file():
            checks.append(self._check(cwd, "reaper-selfhost-tests", [
                sys.executable, "-m", "reaper", str(runner.relative_to(cwd))
            ]))
            if not checks[-1].passed:
                return tuple(checks)
        for name in sorted(set(changed)):
            if not name.endswith(".rpr"):
                continue
            checks.append(self._check(cwd, f"reaper-check:{name}", [
                sys.executable, "-m", "reaper", "--check", name
            ]))
            if not checks[-1].passed:
                return tuple(checks)
        for name in sorted(set(changed)):
            path = PurePosixPath(name)
            if path.suffix == ".rpr" and (path.name.endswith("_tests.rpr") or "tests" in path.parts):
                checks.append(self._check(cwd, f"reaper-test:{name}", [
                    sys.executable, "-m", "reaper", name
                ]))
                if not checks[-1].passed:
                    return tuple(checks)
        return tuple(checks)

    def _changed_paths(self, cwd: Path) -> tuple[str, ...]:
        output = self._git(cwd, "diff", "--name-status", "--no-renames", "HEAD")
        paths = []
        for row in output.splitlines():
            status, name = row.split("\t", 1)
            if status not in {"A", "M"}:
                raise SelfImprovementError(f"additions and edits only; rejected {status}: {name}")
            paths.append(name)
        return tuple(sorted(paths))

    def _apply_and_validate(self, cwd: Path, patch: str) -> tuple[str, ...]:
        if not isinstance(patch, str) or not patch.strip() or len(patch.encode("utf-8")) > MAX_PATCH_BYTES:
            raise SelfImprovementError("patch must be non-empty text no larger than 1 MiB")
        if "\x00" in patch or "GIT binary patch" in patch:
            raise SelfImprovementError("binary patches are not accepted")
        self._git(cwd, "apply", "--check", "--whitespace=error", input_text=patch)
        self._git(cwd, "apply", "--whitespace=error", input_text=patch)
        self._git(cwd, "add", "-N", "--", "selfhost")
        self._git(cwd, "diff", "--check", "HEAD")
        paths = self._changed_paths(cwd)
        if not paths or len(paths) > MAX_CHANGED_FILES:
            raise SelfImprovementError("patch must change 1–32 files")
        stats = self._git(cwd, "diff", "--numstat", "HEAD")
        lines = 0
        for row in stats.splitlines():
            added, removed, _ = row.split("\t", 2)
            if added == "-" or removed == "-":
                raise SelfImprovementError("binary changes are not accepted")
            lines += int(added) + int(removed)
        if lines > MAX_CHANGED_LINES:
            raise SelfImprovementError("patch exceeds the 5,000-line budget")
        summary = self._git(cwd, "diff", "--summary", "HEAD")
        if any(word in summary for word in ("mode change", "create mode 120000", "typechange")):
            raise SelfImprovementError("file mode changes and symlinks are not accepted")
        source, tests = [], []
        for name in paths:
            path = PurePosixPath(name)
            if path.is_absolute() or ".." in path.parts or path.suffix != ".rpr" or not path.parts or path.parts[0] != "selfhost":
                raise SelfImprovementError(f"only selfhost/*.rpr paths may change: {name}")
            target = cwd.joinpath(*path.parts)
            probe = cwd
            for part in path.parts:
                probe /= part
                if probe.is_symlink():
                    raise SelfImprovementError(f"symbolic links are not accepted: {name}")
            if not target.is_file():
                raise SelfImprovementError(f"candidate must be a regular source file: {name}")
            if path.name.endswith("_tests.rpr") or "tests" in path.parts:
                tests.append(name)
            else:
                source.append(name)
        if not source or not tests:
            raise SelfImprovementError("patch needs production .rpr code and a .rpr regression test")
        return paths

    def run(self) -> SelfImprovementReport:
        base = self._base_commit()
        cycles: list[CycleResult] = []
        digests: list[str] = []
        with tempfile.TemporaryDirectory(prefix="reaper-evolve-") as temporary:
            worktree = Path(temporary) / "candidate"
            self._git(self.root, "worktree", "add", "--detach", str(worktree), base)
            try:
                baseline = self._checks(worktree)
                failure = next((item for item in baseline if not item.passed), None)
                if failure or not baseline:
                    return SelfImprovementReport(str(self.root), base, "baseline_failed", (), baseline, "",
                                                 failure.summary if failure else "no baseline evidence")
                feedback = "Baseline passed."
                for index in range(1, self.max_cycles + 1):
                    prior = self._git(worktree, "diff", "--binary", "HEAD")
                    context = ProposalContext(index, base, feedback, tuple(digests), prior)
                    try:
                        proposal = self.provider(context)
                    except Exception as error:
                        status = "partial_review_ready" if digests else "provider_failed"
                        return SelfImprovementReport(str(self.root), base, status, tuple(cycles), baseline, prior,
                                                     f"provider failed: {type(error).__name__}: {error}")
                    if proposal is None:
                        status = "ready_for_review" if prior else "no_improvement"
                        return SelfImprovementReport(str(self.root), base, status, tuple(cycles), baseline, prior,
                                                     "provider finished the bounded cycle")
                    if not isinstance(proposal, PatchProposal) or not proposal.summary.strip() or len(proposal.summary) > 512:
                        status = "partial_review_ready" if digests else "provider_contract_failed"
                        return SelfImprovementReport(str(self.root), base, status, tuple(cycles), baseline, prior,
                                                     "provider must return PatchProposal with a 1–512 character summary")
                    digest = hashlib.sha256(proposal.patch.encode("utf-8")).hexdigest()
                    if digest in digests:
                        cycles.append(CycleResult(index, proposal.summary, digest, (), False, (), "duplicate patch; stopped"))
                        status = "partial_review_ready" if digests else "stopped_repeated_patch"
                        return SelfImprovementReport(str(self.root), base, status, tuple(cycles), baseline, prior,
                                                     "repeated proposal stopped the loop")
                    try:
                        changed = self._apply_and_validate(worktree, proposal.patch)
                        checks = self._checks(worktree, changed)
                        failed = next((item for item in checks if not item.passed), None)
                        if failed:
                            raise SelfImprovementError(failed.summary)
                    except SelfImprovementError as error:
                        self._git(worktree, "reset", "--hard", "HEAD")
                        self._git(worktree, "clean", "-fd", "--", "selfhost")
                        if prior:
                            self._git(worktree, "apply", "--whitespace=error", input_text=prior)
                            self._git(worktree, "add", "-N", "--", "selfhost")
                        status = "partial_review_ready" if digests else "candidate_rejected"
                        cycles.append(CycleResult(index, proposal.summary, digest, (), False, (), str(error)))
                        return SelfImprovementReport(str(self.root), base, status, tuple(cycles), baseline, prior, str(error))
                    digests.append(digest)
                    cycles.append(CycleResult(index, proposal.summary, digest, changed, True, checks, "passed"))
                    feedback = "Candidate passed all configured checks."
                final_diff = self._git(worktree, "diff", "--binary", "HEAD")
                return SelfImprovementReport(str(self.root), base, "cycle_budget_reached", tuple(cycles), baseline,
                                             final_diff, f"reached cycle limit {self.max_cycles}")
            finally:
                self._git(self.root, "worktree", "remove", "--force", str(worktree))


def run_self_improvement(root: str | Path, proposal_provider: ProposalProvider, *,
                         max_cycles: int = 3, timeout_seconds: int = 600) -> SelfImprovementReport:
    return SelfImprovementLoop(root, proposal_provider, max_cycles=max_cycles,
                               timeout_seconds=timeout_seconds).run()
