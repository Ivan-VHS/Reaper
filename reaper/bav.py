"""Unified Java/Reaper BAV (Beelzebul Antivirus) orchestration.

The Java guard performs deterministic Java-specific SAST and safe text inspection.
The existing 66-rule Python engine remains the canonical policy evaluator.
Both scanners are read-only and never execute the inspected project.
"""
from __future__ import annotations

import argparse
import hashlib
import json
import os
import re
import stat
import subprocess
import sys
import tempfile
from pathlib import Path
from typing import Any

PROJECT_ROOT = Path(__file__).resolve().parents[1]
JAVA_SOURCE = Path(__file__).resolve().parent / "java" / "src" / "main" / "java" / "org" / "ivanvhs" / "bav" / "Bav.java"
PYTHON_SCANNER = Path(__file__).resolve().parent / "security" / "beelzebul.py"
JAVA_MAIN = "org.ivanvhs.bav.Bav"
SEVERITY_WEIGHT = {"critical": 25, "high": 12, "medium": 5, "low": 2, "info": 1}
MAX_ENDPOINT_REPORT_BYTES = 16 * 1024 * 1024
MAX_ENDPOINT_FINDINGS = 100_000
MAX_ENDPOINT_FILES = 100_000
MAX_ENDPOINT_BYTES = 1 << 50
ENDPOINT_SEVERITY = {"SUSPICIOUS": ("medium", 40), "HIGH": ("high", 70), "CRITICAL": ("critical", 100)}
ENDPOINT_RULE_ID = re.compile(r"^BAV-E-[0-9]{3}$")


class BAVError(RuntimeError):
    """A required security scanner or its policy could not be executed safely."""


def evaluate_reaper_policy(report: dict[str, Any]) -> tuple[str, int, int]:
    """Run the versioned Reaper-language policy core against a sanitized BAV report."""
    core_path = Path(__file__).resolve().parent / "security" / "bav_policy_core.rpr"
    if not core_path.is_file():
        raise BAVError("Reaper BAV policy core is missing; refusing a Python-only verdict")

    try:
        from .runtime import Interpreter

        with tempfile.TemporaryDirectory(prefix="reaper-bav-policy-") as temporary:
            evidence_path = Path(temporary) / "report.json"
            evidence_path.write_text(
                json.dumps(report, ensure_ascii=False, separators=(",", ":")) + "\n",
                encoding="utf-8",
            )
            runner_source = (
                f"import {json.dumps(str(core_path))} as bav_core\n"
                f"make evidence := read_json({json.dumps(str(evidence_path))})\n"
                'make decision := bav_core["evaluate"](evidence)\n'
            )
            interpreter = Interpreter(
                output=lambda _line: None,
                max_steps=50_000,
                max_collection_items=100_000,
                max_text_length=2_000_000,
            )
            interpreter.run(
                runner_source,
                str(PROJECT_ROOT / "security" / "_bav_policy_runner.rpr"),
            )
            decision = interpreter.globals.get("decision")
    except Exception as exc:
        raise BAVError(f"Reaper policy evaluation failed safely: {str(exc)[:240]}") from exc

    if not isinstance(decision, list) or len(decision) != 4:
        raise BAVError("Reaper policy core returned an invalid decision record")
    if decision[0] is not True:
        code = str(decision[1])[:32] if len(decision) > 1 else "BAV-RUNTIME"
        raise BAVError(f"Reaper policy rejected the unified report ({code})")
    verdict, risk_score, findings_count = decision[1], decision[2], decision[3]
    if verdict not in {"clear", "review", "blocked"}:
        raise BAVError("Reaper policy returned an unsupported verdict")
    if type(risk_score) is not int or not 0 <= risk_score <= 100:
        raise BAVError("Reaper policy returned an invalid risk score")
    if type(findings_count) is not int or findings_count < 0:
        raise BAVError("Reaper policy returned an invalid findings count")
    return verdict, risk_score, findings_count


def _clean_environment() -> dict[str, str]:
    env = os.environ.copy()
    for key in (
        "JAVA_TOOL_OPTIONS",
        "JDK_JAVA_OPTIONS",
        "_JAVA_OPTIONS",
        "CLASSPATH",
        "PYTHONPATH",
        "PYTHONHOME",
    ):
        env.pop(key, None)
    env["PYTHONUTF8"] = "1"
    return env


def _run_json(command: list[str], *, cwd: Path, env: dict[str, str], timeout: int) -> dict[str, Any]:
    try:
        completed = subprocess.run(
            command,
            cwd=cwd,
            env=env,
            stdin=subprocess.DEVNULL,
            stdout=subprocess.PIPE,
            stderr=subprocess.PIPE,
            text=True,
            encoding="utf-8",
            errors="replace",
            timeout=timeout,
            check=False,
            shell=False,
        )
    except FileNotFoundError as exc:
        raise BAVError(f"required executable is unavailable: {command[0]}") from exc
    except subprocess.TimeoutExpired as exc:
        raise BAVError(f"scanner exceeded its {timeout}-second execution limit") from exc
    try:
        report = json.loads(completed.stdout)
    except json.JSONDecodeError as exc:
        detail = completed.stderr.strip().splitlines()
        reason = detail[-1] if detail else "scanner did not produce a valid JSON report"
        raise BAVError(f"scanner failed safely: {reason[:240]}") from exc
    if not isinstance(report, dict):
        raise BAVError("scanner returned a non-object report")
    if completed.returncode not in (0, 1, 2):
        raise BAVError(f"scanner exited with unexpected status {completed.returncode}")
    return report


def merge_reports(beelzebul: dict[str, Any], java_guard: dict[str, Any], root: Path) -> dict[str, Any]:
    """Merge component reports without suppressing or reclassifying findings."""
    merged: dict[tuple[str, str, int | None, str], dict[str, Any]] = {}
    for component, report in (("beelzebul", beelzebul), ("java_guard", java_guard)):
        findings = report.get("findings", [])
        if not isinstance(findings, list):
            raise BAVError(f"{component} returned an invalid findings collection")
        for finding in findings:
            if not isinstance(finding, dict):
                raise BAVError(f"{component} returned an invalid finding")
            rule_id = str(finding.get("rule_id", ""))
            path = str(finding.get("path", ""))
            line = finding.get("line")
            message = str(finding.get("message", ""))
            key = (rule_id, path, line if isinstance(line, int) else None, message)
            item = dict(finding)
            item["component"] = component
            merged.setdefault(key, item)

    findings = sorted(
        merged.values(),
        key=lambda item: (
            str(item.get("path", "")),
            item.get("line") if isinstance(item.get("line"), int) else 0,
            str(item.get("rule_id", "")),
            str(item.get("message", "")),
        ),
    )
    component_verdicts = {beelzebul.get("verdict"), java_guard.get("verdict")}
    if "blocked" in component_verdicts:
        verdict = "blocked"
    elif "review" in component_verdicts or findings or component_verdicts != {"clear"}:
        # A clear verdict requires positive confirmation from every mandatory engine.
        # Missing, unknown, or malformed component status must never become a clean scan.
        verdict = "review"
    else:
        verdict = "clear"

    component_risks = [
        value for value in (beelzebul.get("risk_score"), java_guard.get("risk_score"))
        if isinstance(value, (int, float))
    ]
    risk_score = min(100, max(component_risks, default=0))
    beelzebul_scan = beelzebul.get("scan", {})
    java_scan = java_guard.get("scan", {})
    scan = {
        "root": str(root),
        "tracked_paths": max(
            int(beelzebul_scan.get("tracked_paths", 0) or 0),
            int(java_scan.get("tracked_paths", 0) or 0),
        ),
        "text_files_scanned": max(
            int(beelzebul_scan.get("text_files_scanned", 0) or 0),
            int(java_scan.get("text_files_scanned", 0) or 0),
        ),
        "bytes_scanned": max(
            int(beelzebul_scan.get("total_bytes_scanned", 0) or 0),
            int(java_scan.get("bytes_scanned", 0) or 0),
        ),
        "read_only": True,
        "project_code_executed": False,
    }
    return {
        "schema": "bav.security.report.v1",
        "scanner": {"name": "BAV — Beelzebul Antivirus for Reaper", "version": "1.1.0"},
        "repository": str(root),
        "verdict": verdict,
        "risk_score": risk_score,
        "findings_count": len(findings),
        "findings": findings,
        "components": {
            "beelzebul": {
                "verdict": beelzebul.get("verdict", "unknown"),
                "risk_score": beelzebul.get("risk_score", 0),
                "findings_count": beelzebul.get("findings_count", len(beelzebul.get("findings", []))),
                "rules_total": beelzebul.get("policy", {}).get("rules_total", 66),
            },
            "java_guard": {
                "verdict": java_guard.get("verdict", "unknown"),
                "risk_score": java_guard.get("risk_score", 0),
                "findings_count": java_guard.get("findings_count", len(java_guard.get("findings", []))),
                "rules_total": java_guard.get("policy", {}).get("rules_total", 14),
            },
        },
        "policy": {
            "canonical": "security/beelzebul.v1.json",
            "beelzebul_rules": beelzebul.get("policy", {}).get("rules_total", 66),
            "java_guard_rules": java_guard.get("policy", {}).get("rules_total", 14),
            "secret_values_in_reports": False,
        },
        "scan": scan,
    }


def load_endpoint_report(path: Path) -> dict[str, Any]:
    """Load one bounded, completed-or-explicitly-incomplete DAK scan report."""
    candidate = Path(path).expanduser()
    if candidate.is_symlink():
        raise BAVError("DAK endpoint report must not be a symbolic link")
    try:
        descriptor = os.open(candidate, os.O_RDONLY | getattr(os, "O_NOFOLLOW", 0))
    except OSError as exc:
        raise BAVError(f"cannot open DAK endpoint report safely: {exc}") from exc

    try:
        metadata = os.fstat(descriptor)
        if not stat.S_ISREG(metadata.st_mode):
            raise BAVError("DAK endpoint report must be a regular file")
        if metadata.st_size > MAX_ENDPOINT_REPORT_BYTES:
            raise BAVError("DAK endpoint report exceeds the 16 MiB limit")
        with os.fdopen(descriptor, "rb", closefd=False) as stream:
            raw = stream.read(MAX_ENDPOINT_REPORT_BYTES + 1)
    finally:
        os.close(descriptor)

    if len(raw) > MAX_ENDPOINT_REPORT_BYTES:
        raise BAVError("DAK endpoint report exceeded the 16 MiB read limit")
    try:
        report = json.loads(raw.decode("utf-8", errors="strict"))
    except (UnicodeError, json.JSONDecodeError) as exc:
        raise BAVError("DAK endpoint report is not valid UTF-8 JSON") from exc
    if not isinstance(report, dict) or report.get("schema") != "beelzebub.scan-report.v1":
        raise BAVError("DAK endpoint report has an unsupported schema")

    target = report.get("target")
    if not isinstance(target, str) or not target or len(target) > 4096:
        raise BAVError("DAK endpoint report has an invalid scan target")
    counters: dict[str, int] = {}
    for field in ("files_scanned", "bytes_scanned", "skipped", "failures", "duration_ms"):
        value = report.get(field)
        if isinstance(value, bool) or not isinstance(value, int) or value < 0:
            raise BAVError(f"DAK endpoint report has an invalid {field} counter")
        counters[field] = value
    if counters["files_scanned"] > MAX_ENDPOINT_FILES or counters["bytes_scanned"] > MAX_ENDPOINT_BYTES:
        raise BAVError("DAK endpoint report exceeds the configured resource bounds")
    if counters["skipped"] > MAX_ENDPOINT_FILES or counters["failures"] > MAX_ENDPOINT_FILES:
        raise BAVError("DAK endpoint report has an invalid skipped/failure count")
    cancelled = report.get("cancelled")
    if not isinstance(cancelled, bool):
        raise BAVError("DAK endpoint report has an invalid cancelled flag")

    findings = report.get("findings")
    if not isinstance(findings, list) or len(findings) > MAX_ENDPOINT_FINDINGS:
        raise BAVError("DAK endpoint report has a malformed or oversized findings collection")
    normalized: list[dict[str, Any]] = []
    for index, finding in enumerate(findings):
        if not isinstance(finding, dict):
            raise BAVError(f"DAK endpoint finding {index} is not an object")
        rule_id = finding.get("rule_id")
        if not isinstance(rule_id, str) or ENDPOINT_RULE_ID.fullmatch(rule_id) is None:
            raise BAVError(f"DAK endpoint finding {index} has an invalid stable rule ID")
        severity = finding.get("severity")
        if severity not in ENDPOINT_SEVERITY:
            raise BAVError(f"DAK endpoint finding {index} has an unsupported severity")
        file_path = finding.get("path")
        name = finding.get("name")
        reason = finding.get("reason")
        digest = finding.get("sha256")
        size = finding.get("size")
        if not isinstance(file_path, str) or not file_path or len(file_path) > 4096:
            raise BAVError(f"DAK endpoint finding {index} has an invalid path")
        if not isinstance(name, str) or not name or len(name) > 512:
            raise BAVError(f"DAK endpoint finding {index} has an invalid name")
        if not isinstance(reason, str) or len(reason) > 8192:
            raise BAVError(f"DAK endpoint finding {index} has an invalid reason")
        if not isinstance(digest, str) or re.fullmatch(r"[0-9a-f]{64}", digest) is None:
            raise BAVError(f"DAK endpoint finding {index} has an invalid SHA-256")
        if isinstance(size, bool) or not isinstance(size, int) or not 0 <= size <= MAX_ENDPOINT_BYTES:
            raise BAVError(f"DAK endpoint finding {index} has an invalid file size")
        normalized.append({
            "rule_id": rule_id,
            "severity": severity,
            "path": file_path,
            "name": name,
            "reason": reason,
            "sha256": digest,
            "size": size,
        })

    complete = not cancelled and counters["skipped"] == 0 and counters["failures"] == 0
    return {
        "schema": "beelzebub.scan-report.v1",
        "target": target,
        **counters,
        "cancelled": cancelled,
        "findings": normalized,
        "complete": complete,
        "report_sha256": hashlib.sha256(raw).hexdigest(),
    }


def merge_federated_report(
    repository_report: dict[str, Any],
    endpoint_report: dict[str, Any] | None,
) -> dict[str, Any]:
    """Merge repository SAST and DAK endpoint evidence without conflating them."""
    if endpoint_report is None:
        return repository_report
    if endpoint_report.get("schema") != "beelzebub.scan-report.v1":
        raise BAVError("DAK endpoint report was not validated before federated merge")

    endpoint_findings: list[dict[str, Any]] = []
    endpoint_risk = 0
    for finding in endpoint_report["findings"]:
        severity, risk = ENDPOINT_SEVERITY[finding["severity"]]
        endpoint_risk = max(endpoint_risk, risk)
        endpoint_findings.append({
            "rule_id": finding["rule_id"],
            "severity": severity,
            "enforcement": "review",
            "path": finding["path"],
            "line": None,
            "message": f"{finding['name']}: {finding['reason']}",
            "remediation": (
                "Review the file and its provenance. Use DAK's explicit quarantine "
                "action only after a human confirms the target and operation."
            ),
            "component": "dak_endpoint",
            "sha256": finding["sha256"],
            "file_size": finding["size"],
        })

    findings = list(repository_report["findings"]) + endpoint_findings
    findings.sort(key=lambda item: (
        str(item.get("component", "")),
        str(item.get("path", "")),
        item.get("line") if isinstance(item.get("line"), int) else 0,
        str(item.get("rule_id", "")),
        str(item.get("message", "")),
    ))

    endpoint_complete = bool(endpoint_report["complete"])
    if endpoint_findings:
        endpoint_verdict = "review"
    elif endpoint_complete:
        endpoint_verdict = "clear"
    else:
        endpoint_verdict = "unknown"

    repository_verdict = repository_report["verdict"]
    if repository_verdict == "blocked":
        verdict = "blocked"
    elif repository_verdict == "review" or endpoint_findings:
        verdict = "review"
    elif endpoint_complete:
        verdict = "clear"
    else:
        verdict = "unknown"

    components = dict(repository_report["components"])
    components["dak_endpoint"] = {
        "verdict": endpoint_verdict,
        "risk_score": endpoint_risk,
        "findings_count": len(endpoint_findings),
        "rules_total": 0,
        "files_scanned": endpoint_report["files_scanned"],
        "bytes_scanned": endpoint_report["bytes_scanned"],
        "skipped": endpoint_report["skipped"],
        "failures": endpoint_report["failures"],
        "cancelled": endpoint_report["cancelled"],
        "complete": endpoint_complete,
        "report_schema": endpoint_report["schema"],
        "report_sha256": endpoint_report["report_sha256"],
        "kernel_enforcement": False,
        "on_access_interception": False,
    }

    result = dict(repository_report)
    result.update({
        "schema": "bav.federated.security.report.v2",
        "scanner": {
            "name": "BAV Federation — Reaper repository + DAK endpoint",
            "version": "2.0.0",
        },
        "verdict": verdict,
        "risk_score": max(int(repository_report["risk_score"]), endpoint_risk),
        "findings_count": len(findings),
        "findings": findings,
        "components": components,
        "policy": {
            **repository_report["policy"],
            "endpoint_scanner": "DAK Beelzebub AV",
            "endpoint_report_schema": endpoint_report["schema"],
            "endpoint_report_sha256": endpoint_report["report_sha256"],
            "secret_values_in_reports": False,
        },
    })
    return result


def _write_report(path: Path, report: dict[str, Any]) -> None:
    path = path.expanduser().resolve()
    path.parent.mkdir(parents=True, exist_ok=True)
    encoded = json.dumps(report, ensure_ascii=False, indent=2) + "\n"
    temporary: Path | None = None
    try:
        with tempfile.NamedTemporaryFile(
            mode="w", encoding="utf-8", newline="\n", dir=path.parent,
            prefix=f".{path.name}.", suffix=".tmp", delete=False,
        ) as stream:
            temporary = Path(stream.name)
            stream.write(encoded)
            stream.flush()
            os.fsync(stream.fileno())
        os.replace(temporary, path)
    finally:
        if temporary is not None:
            try:
                temporary.unlink(missing_ok=True)
            except OSError:
                pass


def _format_text(report: dict[str, Any]) -> str:
    lines = [
        f"BAV {report['scanner']['version']} — {report['repository']}",
        f"Verdict: {report['verdict'].upper()} | risk: {report['risk_score']}/100",
        (
            "Engines: "
            f"Beelzebul {report['components']['beelzebul']['verdict']} "
            f"({report['components']['beelzebul']['findings_count']} findings), "
            f"Java Guard {report['components']['java_guard']['verdict']} "
            f"({report['components']['java_guard']['findings_count']} findings)"
        ),
        "Mode: read-only; inspected project code is never executed.",
    ]
    endpoint = report.get("components", {}).get("dak_endpoint")
    if endpoint is not None:
        lines.append(
            "DAK endpoint: "
            f"{endpoint['verdict']} ({endpoint['findings_count']} findings); "
            f"files={endpoint['files_scanned']}, bytes={endpoint['bytes_scanned']}, "
            f"complete={str(endpoint['complete']).lower()}"
        )
        if not endpoint["complete"]:
            lines.append("Endpoint evidence is incomplete; this report cannot be CLEAR.")
    if not report["findings"]:
        lines.append("No automated findings.")
    for finding in report["findings"]:
        location = finding.get("path", "<unknown>")
        if finding.get("line"):
            location += f":{finding['line']}"
        lines.append(
            f"[{str(finding.get('severity', 'info')).upper()} / "
            f"{str(finding.get('enforcement', 'observe')).upper()}] "
            f"{finding.get('rule_id', 'UNKNOWN')} {location}: {finding.get('message', '')}"
        )
        if finding.get("remediation"):
            lines.append(f"  Fix: {finding['remediation']}")
    lines.append("A clear repository scan is not a malware-free or security certification.")
    return "\n".join(lines)


def scan(
    root: Path,
    policy: Path | None = None,
    base_ref: str | None = None,
    endpoint_report: Path | None = None,
) -> dict[str, Any]:
    root = root.expanduser().resolve(strict=True)
    if not root.is_dir():
        raise BAVError("scan root must be an existing directory")
    policy_path = (policy or (Path(__file__).resolve().parent / "security" / "beelzebul.v1.json")).expanduser().resolve(strict=True)
    if not policy_path.is_file():
        raise BAVError("canonical Beelzebul policy is not a regular file")
    endpoint_evidence = load_endpoint_report(endpoint_report) if endpoint_report is not None else None
    if not JAVA_SOURCE.is_file() or not PYTHON_SCANNER.is_file():
        raise BAVError("BAV engine sources are incomplete; refusing a partial scan")

    env = _clean_environment()
    javac = "javac"
    java = "java"
    python = sys.executable
    with tempfile.TemporaryDirectory(prefix="reaper-bav-") as temporary:
        classes = Path(temporary) / "classes"
        classes.mkdir()
        try:
            compile_result = subprocess.run(
                [javac, "--release", "17", "-proc:none", "-encoding", "UTF-8", "-d", str(classes), str(JAVA_SOURCE)],
                cwd=PROJECT_ROOT,
                env=env,
                stdin=subprocess.DEVNULL,
                stdout=subprocess.PIPE,
                stderr=subprocess.PIPE,
                text=True,
                encoding="utf-8",
                errors="replace",
                timeout=60,
                check=False,
                shell=False,
            )
        except FileNotFoundError as exc:
            raise BAVError("JDK 17 compiler (javac) is required for the Java Guard") from exc
        except subprocess.TimeoutExpired as exc:
            raise BAVError("Java Guard compilation exceeded its 60-second limit") from exc
        if compile_result.returncode != 0:
            details = compile_result.stderr.strip().splitlines()
            reason = details[-1] if details else "javac compilation failed"
            raise BAVError(f"Java Guard compilation failed: {reason[:240]}")

        java_report = _run_json(
            [java, "-Xms16m", "-Xmx256m", "-Dfile.encoding=UTF-8", "-cp", str(classes),
             JAVA_MAIN, "scan", "--root", str(root), "--json"],
            cwd=PROJECT_ROOT,
            env=env,
            timeout=90,
        )
        legacy_command = [
            python, "-I", str(PYTHON_SCANNER),
            "--root", str(root), "--policy", str(policy_path), "--json",
        ]
        if base_ref:
            legacy_command.extend(["--base-ref", base_ref])
        beelzebul_report = _run_json(
            legacy_command, cwd=PROJECT_ROOT, env=env, timeout=120
        )
    if beelzebul_report.get("schema") not in (None, "beelzebul.report.v1"):
        raise BAVError("canonical Beelzebul engine returned an unexpected report schema")
    report = merge_reports(beelzebul_report, java_report, root)
    verdict, risk_score, findings_count = evaluate_reaper_policy(report)
    if (
        verdict != report["verdict"]
        or risk_score != report["risk_score"]
        or findings_count != report["findings_count"]
    ):
        raise BAVError("Python/Java aggregate diverges from the Reaper-language policy decision")
    return report


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(
        prog="reaper security scan",
        description="Run the unified, read-only Java/Reaper BAV security pipeline.",
    )
    parser.add_argument("--root", type=Path, default=Path.cwd(), help="repository root to inspect")
    parser.add_argument("--policy", type=Path, help="canonical Beelzebul JSON policy")
    parser.add_argument("--base-ref", help="Git base ref for change-correlation checks")
    parser.add_argument(
        "--endpoint-report",
        type=Path,
        help="completed DAK Beelzebub scan-report.v1 JSON to include as endpoint evidence",
    )
    parser.add_argument("--json", action="store_true", help="emit the unified machine-readable report")
    parser.add_argument("--output", type=Path, help="atomically write the unified JSON report")
    parser.add_argument("--strict-review", action="store_true", help="return 1 when review findings exist")
    args = parser.parse_args(argv)
    try:
        report = scan(args.root, args.policy, args.base_ref, args.endpoint_report)
    except (BAVError, OSError, ValueError) as exc:
        print(f"BAV ERROR: {exc}", file=sys.stderr)
        return 2

    encoded = json.dumps(report, ensure_ascii=False, indent=2)
    if args.output:
        try:
            _write_report(args.output, report)
        except OSError as exc:
            print(f"BAV ERROR: cannot write report: {exc}", file=sys.stderr)
            return 2
    print(encoded if args.json else _format_text(report))
    if report["verdict"] in {"blocked", "unknown"}:
        return 2
    if args.strict_review and report["verdict"] == "review":
        return 1
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
