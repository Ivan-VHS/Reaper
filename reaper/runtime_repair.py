"""Conservative runtime-error repair for the Reaper developer workbench.

Repairs remain proposals until the complete candidate passes bounded,
capability-restricted execution in a fresh interpreter.
"""
from __future__ import annotations

from dataclasses import dataclass
from difflib import SequenceMatcher
import re

from .errors import ReaperRuntimeError


_DECLARATION = re.compile(
    r"\b(?P<keyword>make|vary)\s+(?P<name>[^\W\d]\w*)",
    re.UNICODE,
)
_UNKNOWN_NAME = re.compile(r"unknown name ['\"](?P<name>[^'\"]+)['\"]")
_IMMUTABLE_BINDING = re.compile(
    r"['\"](?P<name>[^'\"]+)['\"] was declared with ['\"]make['\"] "
    r"and cannot be changed; use ['\"]vary['\"]"
)
_EXTERNAL_EFFECT_WORDS = re.compile(
    r"\b(import|maza|native|process|filesystem|network|device|unsafe|"
    r"ffi|socket|http|read_file|write_file|open_file|spawn|exec)\b",
    re.IGNORECASE,
)


@dataclass(frozen=True, slots=True)
class RepairStep:
    """One deterministic source transformation."""

    rule_id: str
    title: str
    explanation: str
    start: int
    end: int
    replacement: str


@dataclass(frozen=True, slots=True)
class RepairResult:
    """Candidate source and evidence, separated by verification state."""

    verified: bool
    repaired_source: str | None
    suggested_source: str | None
    steps: tuple[RepairStep, ...]
    output: tuple[str, ...]
    reason: str


class _RepairOutputLimit(RuntimeError):
    """Stop candidate verification when captured output exceeds its budget."""


def _mask_strings_and_comments(source: str) -> str:
    """Keep offsets stable while hiding text that is not executable syntax."""
    return re.sub(
        r'"(?:\\.|[^"\\])*"|#.*$',
        lambda match: " " * len(match.group(0)),
        source,
        flags=re.MULTILINE,
    )


def _declared_names(masked_source: str) -> list[str]:
    return [match.group("name") for match in _DECLARATION.finditer(masked_source)]


def _unknown_name_step(source: str, error: BaseException) -> RepairStep | None:
    match = _UNKNOWN_NAME.search(str(error))
    if match is None:
        return None
    unknown = match.group("name")
    if not unknown or not re.fullmatch(r"[^\W\d]\w*", unknown, re.UNICODE):
        return None

    masked = _mask_strings_and_comments(source)
    declarations = list(dict.fromkeys(_declared_names(masked)))
    if unknown in declarations or not declarations:
        return None

    # A repeated unresolved token needs scope-aware semantic analysis; do not
    # replace all of its occurrences on the basis of edit distance alone.
    occurrences = list(re.finditer(
        r"(?<!\w)" + re.escape(unknown) + r"(?!\w)", masked, re.UNICODE
    ))
    if len(occurrences) != 1:
        return None

    ranked = sorted(
        (
            (SequenceMatcher(None, unknown.casefold(), candidate.casefold()).ratio(), candidate)
            for candidate in declarations
        ),
        key=lambda item: (-item[0], item[1].casefold()),
    )
    best_score, candidate = ranked[0]
    second_score = ranked[1][0] if len(ranked) > 1 else 0.0
    if best_score < 0.78 or best_score - second_score < 0.12:
        return None

    occurrence = occurrences[0]
    return RepairStep(
        rule_id="unknown-name-typo",
        title=f"Replace '{unknown}' with '{candidate}'",
        explanation=(
            f"'{unknown}' is not declared; '{candidate}' is the single close "
            "declared-name match in this source."
        ),
        start=occurrence.start(),
        end=occurrence.end(),
        replacement=candidate,
    )


def _immutable_binding_step(source: str, error: BaseException) -> RepairStep | None:
    match = _IMMUTABLE_BINDING.search(str(error))
    if match is None:
        return None
    name = match.group("name")
    masked = _mask_strings_and_comments(source)
    declaration_pattern = re.compile(
        r"\bmake(?=\s+" + re.escape(name) + r"(?!\w))",
        re.UNICODE,
    )
    declarations = list(declaration_pattern.finditer(masked))
    if len(declarations) != 1:
        return None
    declaration = declarations[0]
    return RepairStep(
        rule_id="immutable-binding",
        title=f"Change '{name}' declaration from make to vary",
        explanation=(
            f"'{name}' is reassigned, so its declaration must use the mutable "
            "binding keyword 'vary'."
        ),
        start=declaration.start(),
        end=declaration.end(),
        replacement="vary",
    )


def propose_runtime_repair(
    source: str, error: BaseException
) -> tuple[str, RepairStep] | None:
    """Return one narrow source edit, without running or modifying the input."""
    step = _unknown_name_step(source, error)
    if step is None:
        step = _immutable_binding_step(source, error)
    if step is None:
        return None
    candidate = source[:step.start] + step.replacement + source[step.end:]
    if candidate == source:
        return None
    return candidate, step


def _is_replay_safe(source: str) -> tuple[bool, str]:
    """Reject code whose execution could perform unreviewed external effects."""
    if len(source.encode("utf-8")) > 64 * 1024:
        return False, "candidate exceeds the 64 KiB replay safety limit"
    masked = _mask_strings_and_comments(source)
    # Parentheses are currently excluded because they can represent calls or
    # grouped expressions whose evaluation context this recovery pass cannot
    # prove side-effect free.
    if "(" in masked or ")" in masked:
        return False, (
            "automatic verification was skipped because calls or grouped "
            "expressions may have side effects"
        )
    if _EXTERNAL_EFFECT_WORDS.search(masked):
        return False, (
            "automatic verification was skipped because the source contains "
            "an external-effect operation"
        )
    return True, ""


def _verify_candidate(source: str, filename: str) -> tuple[bool, tuple[str, ...], str]:
    """Run a fresh, capability-restricted interpreter with strict resource caps."""
    safe, reason = _is_replay_safe(source)
    if not safe:
        return False, (), reason

    captured: list[str] = []
    captured_size = 0

    def capture(line: str) -> None:
        nonlocal captured_size
        rendered = str(line)
        captured_size += len(rendered.encode("utf-8"))
        if len(captured) >= 256 or captured_size > 64 * 1024:
            raise _RepairOutputLimit("candidate output exceeded the replay budget")
        captured.append(rendered)

    try:
        from .runtime import Interpreter

        Interpreter(
            output=capture,
            max_steps=5_000,
            max_call_depth=32,
            max_collection_items=1_000,
            max_text_length=16_384,
            allow_native_ffi=False,
            max_heap_bytes=4 * 1024 * 1024,
            max_open_resources=0,
        ).run(source, filename)
    except Exception as error:
        return False, tuple(captured), f"candidate still fails: {error}"
    return True, tuple(captured), "candidate passed bounded isolated execution"


def repair_runtime_source(
    source: str,
    filename: str,
    error: BaseException,
    *,
    max_repairs: int = 3,
) -> RepairResult:
    """Propose and verify bounded repairs without mutating the original source.

    Only a completely successful candidate is returned as repaired source.
    Unsafe or still-failing candidates are returned separately as suggestions.
    """
    if not isinstance(source, str) or not isinstance(filename, str):
        raise TypeError("source and filename must be text")
    if isinstance(max_repairs, bool) or not isinstance(max_repairs, int) or not 1 <= max_repairs <= 5:
        raise ValueError("max_repairs must be between 1 and 5")

    candidate = source
    steps: list[RepairStep] = []
    current_error = error
    last_output: tuple[str, ...] = ()
    reason = "no deterministic runtime repair rule matched this error"

    for _ in range(max_repairs):
        proposal = propose_runtime_repair(candidate, current_error)
        if proposal is None:
            reason = f"no safe source edit available: {current_error}"
            break
        candidate, step = proposal
        steps.append(step)

        verified, output, verification_reason = _verify_candidate(candidate, filename)
        last_output = output
        if verified:
            return RepairResult(
                verified=True,
                repaired_source=candidate,
                suggested_source=None,
                steps=tuple(steps),
                output=output,
                reason=verification_reason,
            )

        reason = verification_reason
        if "automatic verification was skipped" in reason or "exceeds the replay safety limit" in reason:
            break

        # A second repair is permitted only for the actual exception raised by
        # executing the preceding candidate, never for a guessed future issue.
        try:
            from .runtime import Interpreter

            Interpreter(
                output=lambda _line: None,
                max_steps=5_000,
                max_call_depth=32,
                max_collection_items=1_000,
                max_text_length=16_384,
                allow_native_ffi=False,
                max_heap_bytes=4 * 1024 * 1024,
                max_open_resources=0,
            ).run(candidate, filename)
        except Exception as next_error:
            if isinstance(next_error, ReaperRuntimeError):
                current_error = next_error
                continue
            reason = f"candidate still fails: {next_error}"
            break
        else:
            return RepairResult(
                verified=True,
                repaired_source=candidate,
                suggested_source=None,
                steps=tuple(steps),
                output=last_output,
                reason="candidate passed bounded isolated execution",
            )

    return RepairResult(
        verified=False,
        repaired_source=None,
        suggested_source=candidate if steps else None,
        steps=tuple(steps),
        output=last_output,
        reason=reason,
    )
