#!/usr/bin/env bash
set -uo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
VERIFY_DIR="${REAPER_VERIFY_DIR:-$ROOT/build/verify-all}"
LOG_DIR="$VERIFY_DIR/logs"
NATIVE_BUILD_DIR="$VERIFY_DIR/native"
EXAMPLES_DIR="$VERIFY_DIR/examples"
WHEEL_DIR="$VERIFY_DIR/wheel"
REPORT="$VERIFY_DIR/REPORT.md"
RESULTS="$VERIFY_DIR/results.tsv"
PYTHON="${PYTHON:-python3}"
NODE="${NODE:-node}"
CMAKE="${CMAKE:-cmake}"
CTEST="${CTEST:-ctest}"
FAILED=0
SECONDS_TOTAL=0
STARTED_AT="$(date -u +'%Y-%m-%dT%H:%M:%SZ')"

mkdir -p "$LOG_DIR" "$EXAMPLES_DIR" "$WHEEL_DIR"
: > "$RESULTS"
cat > "$REPORT" <<EOF
# Reaper verification report

- Started (UTC): $STARTED_AT
- Repository: $ROOT
- Commit: $(git -C "$ROOT" rev-parse --short HEAD 2>/dev/null || printf 'unavailable')
- Python: $($PYTHON --version 2>&1 || printf 'unavailable')
- Node: $($NODE --version 2>&1 || printf 'unavailable')
- CMake: $($CMAKE --version 2>/dev/null | head -n 1 || printf 'unavailable')

| Stage | Result | Seconds | Log |
|---|---:|---:|---|
EOF

say() { printf '%s\n' "$*"; }

record_stage() {
  local name="$1" status="$2" duration="$3" log="$4"
  printf '%s\t%s\t%s\t%s\n' "$name" "$status" "$duration" "$log" >> "$RESULTS"
  printf '| `%s` | **%s** | %s | [log](%s) |\n' "$name" "$status" "$duration" "${log#"$VERIFY_DIR"/}" >> "$REPORT"
}

run_stage() {
  local name="$1"
  shift
  local log="$LOG_DIR/$name.log"
  local started="$SECONDS"
  say "==> $name"
  if (cd "$ROOT" && "$@") >"$log" 2>&1; then
    local duration=$((SECONDS - started))
    record_stage "$name" "PASS" "$duration" "$log"
    say "PASS $name (${duration}s)"
    tail -n 8 "$log" 2>/dev/null || true
    return 0
  else
    local code=$?
    local duration=$((SECONDS - started))
    FAILED=1
    record_stage "$name" "FAIL (exit $code)" "$duration" "$log"
    say "FAIL $name (exit $code, ${duration}s)"
    tail -n 40 "$log" 2>/dev/null || true
    return "$code"
  fi
}

run_function_stage() {
  local name="$1"
  local function_name="$2"
  local log="$LOG_DIR/$name.log"
  local started="$SECONDS"
  say "==> $name"
  if (cd "$ROOT" && "$function_name") >"$log" 2>&1; then
    local duration=$((SECONDS - started))
    record_stage "$name" "PASS" "$duration" "$log"
    say "PASS $name (${duration}s)"
    tail -n 8 "$log" 2>/dev/null || true
    return 0
  else
    local code=$?
    local duration=$((SECONDS - started))
    FAILED=1
    record_stage "$name" "FAIL (exit $code)" "$duration" "$log"
    say "FAIL $name (exit $code, ${duration}s)"
    tail -n 40 "$log" 2>/dev/null || true
    return "$code"
  fi
}

record_skip() {
  local name="$1" reason="$2"
  record_stage "$name" "SKIP: $reason" 0 "$LOG_DIR/$name.log"
  printf '%s\n' "$reason" > "$LOG_DIR/$name.log"
}

verify_preflight() {
  set -euo pipefail
  local missing=0
  for command_name in "$PYTHON" "$NODE" "$CMAKE" "$CTEST" bash; do
    if ! command -v "$command_name" >/dev/null 2>&1; then
      printf 'Missing required command: %s\n' "$command_name"
      missing=1
    fi
  done
  if [[ "$missing" -ne 0 ]]; then
    return 1
  fi
  "$PYTHON" -c 'import sys; assert (3, 10) <= sys.version_info[:2] <= (3, 12), sys.version'
  "$NODE" -e 'const major = Number(process.versions.node.split(".")[0]); if (major < 22) process.exit(1);'
  bash -n "$ROOT/scripts/verify-all.sh"
  "$NODE" --version
  "$CMAKE" --version
  "$CTEST" --version
  return "$missing"
}

verify_examples() {
  set -euo pipefail
  cd "$EXAMPLES_DIR"
  export PYTHONPATH="$ROOT${PYTHONPATH:+:$PYTHONPATH}"
  mkdir -p examples/data language domains frameworks schemas federation stdlib selfhost
  if [[ -d "$ROOT/examples/data" ]]; then cp -a "$ROOT/examples/data/." examples/data/; fi
  if [[ -d "$ROOT/language" ]]; then cp -a "$ROOT/language/." language/; fi
  if [[ -d "$ROOT/domains" ]]; then cp -a "$ROOT/domains/." domains/; fi
  if [[ -d "$ROOT/frameworks" ]]; then cp -a "$ROOT/frameworks/." frameworks/; fi
  if [[ -d "$ROOT/schemas" ]]; then cp -a "$ROOT/schemas/." schemas/; fi
  if [[ -d "$ROOT/federation" ]]; then cp -a "$ROOT/federation/." federation/; fi
  if [[ -d "$ROOT/stdlib" ]]; then cp -a "$ROOT/stdlib/." stdlib/; fi
  if [[ -d "$ROOT/selfhost" ]]; then cp -a "$ROOT/selfhost/." selfhost/; fi

  # Parse/check every maintained end-to-end example used by the current CI flow.
  for example in flow device_audit typed_registry framework_registry neural_systems mora_archive_contracts early_math mathematical_research theory_claim_dag_v1 semantic_vocabulary polyflow_abstract_study; do
    "$PYTHON" -m reaper --check "$ROOT/examples/$example.rpr"
  done

  "$PYTHON" -m reaper "$ROOT/selfhost/type_system.rpr" | tee type-system.out
  grep -qx 'SELFHOST_TYPE_SYSTEM_OK' type-system.out

  "$PYTHON" -m reaper --check "$ROOT/federation/ivan-vhs-six-repo.v1.rpr"
  "$PYTHON" -m reaper --check "$ROOT/domains/akira/conformance.rpr"

  "$PYTHON" -m reaper "$ROOT/domains/akira/conformance.rpr" | tee akira-world-treewalk.out
  grep -qx 'AKIRA_WORLD_POLICY_V1:PASS' akira-world-treewalk.out
  "$PYTHON" -m reaper --engine vm "$ROOT/domains/akira/conformance.rpr" | tee akira-world-vm.out
  grep -qx 'AKIRA_WORLD_POLICY_V1:PASS' akira-world-vm.out

  "$PYTHON" -m reaper "$ROOT/examples/quantum_semantic_runtime.rpr" | tee quantum-semantic-runtime.out
  grep -qx 'REAPER_QUANTUM_SEMANTIC_RUNTIME_V1:PASS' quantum-semantic-runtime.out

  "$PYTHON" -m reaper --check "$ROOT/tests/github_auto_forge_conformance.rpr"
  "$PYTHON" -m reaper "$ROOT/tests/github_auto_forge_conformance.rpr" | tee github-auto-forge.out
  grep -qx 'REAPER_GITHUB_AUTO_FORGE_V1:PASS' github-auto-forge.out

  "$PYTHON" -m reaper "$ROOT/examples/semantic_vocabulary.rpr" | tee semantic-vocabulary-treewalk.out
  grep -qx 'REAPER_SEMANTIC_VOCABULARY_V1:PASS' semantic-vocabulary-treewalk.out
  "$PYTHON" -m reaper --engine vm "$ROOT/examples/semantic_vocabulary.rpr" | tee semantic-vocabulary-vm.out
  grep -qx 'REAPER_SEMANTIC_VOCABULARY_V1:PASS' semantic-vocabulary-vm.out

  # Verify the Reaper-native IVHS registry, router, evolution ledger and facade.
  "$PYTHON" -m reaper --check "$EXAMPLES_DIR/selfhost/ivhs_evolution_tests.rpr"
  "$PYTHON" -m reaper "$EXAMPLES_DIR/selfhost/ivhs_evolution_tests.rpr" | tee ivhs-evolution.out
  grep -qx "IVHS_SELF_EVOLUTION_V1:PASS" ivhs-evolution.out

  "$PYTHON" -m reaper --check "$ROOT/examples/ivhs_self_evolving.rpr"
  "$PYTHON" -m reaper "$ROOT/examples/ivhs_self_evolving.rpr" | tee ivhs-example.out
  grep -qx "IVHS_REAPER_ORCHESTRATOR_EXAMPLE:PASS" ivhs-example.out

  "$PYTHON" -m reaper "$ROOT/examples/flow.rpr" > flow.out
  "$PYTHON" -m reaper "$ROOT/examples/typed_registry.rpr" > typed-registry.out
  "$PYTHON" -m reaper "$ROOT/examples/framework_registry.rpr" | tee framework-registry.out
  grep -qx 'REAPER_FRAMEWORK_REGISTRY_V2:PASS' framework-registry.out

  "$PYTHON" -m reaper "$ROOT/examples/neural_systems.rpr" | tee neural-systems.out
  grep -qx 'REAPER_NEURAL_SYSTEMS:PASS' neural-systems.out

  "$PYTHON" -m reaper "$ROOT/examples/ai_primitives.rpr" | tee ai-primitives.out
  grep -qx 'REAPER_AI_PRIMITIVES:PASS' ai-primitives.out
  "$PYTHON" -m reaper --engine vm "$ROOT/examples/ai_primitives.rpr" | tee ai-primitives-vm.out
  grep -qx 'REAPER_AI_PRIMITIVES:PASS' ai-primitives-vm.out

  "$PYTHON" -m reaper "$ROOT/examples/mora_archive_contracts.rpr" > mora-archive.out
  "$PYTHON" -m reaper "$ROOT/examples/early_math.rpr" > early-math.out
  "$PYTHON" -m reaper "$ROOT/examples/mathematical_research.rpr" > mathematical-research.out

  "$PYTHON" -m reaper "$ROOT/examples/theory_claim_dag_v1.rpr" | tee theory-claim-dag.out
  grep -qx 'REAPER_THEORY_CLAIM_DAG_V1:PASS' theory-claim-dag.out

  "$PYTHON" -m reaper "$ROOT/examples/polyflow_abstract_study.rpr" | tee polyflow-abstract-study.out
  grep -qx 'REAPER_POLYFLOW_ABSTRACT_STUDY_V1:PASS' polyflow-abstract-study.out

  "$PYTHON" -m reaper "$ROOT/examples/device_audit.rpr" > device-audit.out
  "$PYTHON" - "$EXAMPLES_DIR/device-audit-report.json" <<'PY'
import json
import sys
from pathlib import Path

report_path = Path(sys.argv[1])
if not report_path.is_file():
    raise SystemExit(f"expected report was not produced: {report_path}")
report = json.loads(report_path.read_text(encoding="utf-8"))
assert report.get("schema") == "reaper.oplage-comparison.v1", report
assert report.get("mode") == "read_only", report
PY

  "$PYTHON" -m reaper "$ROOT/federation/ivan-vhs-six-repo.v1.rpr" | tee federation-report.out
  grep -qx 'IVAN_VHS_FEDERATION_V1:PASS' federation-report.out
}

verify_wheel() {
  set -euo pipefail
  "$PYTHON" -m pip wheel "$ROOT" --no-deps --wheel-dir "$WHEEL_DIR"
  local wheels=("$WHEEL_DIR"/*.whl)
  if [[ "${#wheels[@]}" -ne 1 ]]; then
    printf 'Expected exactly one wheel, found %s\n' "${#wheels[@]}"
    return 1
  fi
  "$PYTHON" - "${wheels[0]}" <<'PY'
import sys
import zipfile

wheel = sys.argv[1]
with zipfile.ZipFile(wheel) as archive:
    names = set(archive.namelist())
    required = [
        *(f"reaper/harvest_bundle/chunk-{i:03d}.b64" for i in range(1, 17)),
        "reaper/mathematical_research.v1.json",
        "reaper/security/__init__.py",
        "reaper/security/capabilities.py",
        "reaper/security/beelzebul.py",
        "reaper/security/beelzebul.v1.json",
        "reaper/frameworks/__init__.py",
        "reaper/frameworks/skeleton/manifest.rpr",
        "reaper/frameworks/skeleton/layers.rpr",
        "reaper/frameworks/skeleton/lifecycle.rpr",
        "reaper/frameworks/skeleton/capabilities.rpr",
        "reaper/frameworks/skeleton/extensions.rpr",
    ]
    missing = [name for name in required if name not in names]
    if missing:
        raise SystemExit(f"wheel is missing packaged modules or contract data: {missing}")

    entry_points_path = next(
        (name for name in names if name.endswith(".dist-info/entry_points.txt")),
        None,
    )
    if entry_points_path is None:
        raise SystemExit("wheel is missing entry_points.txt")
    entry_points = archive.read(entry_points_path).decode("utf-8")
    required_entry_points = [
        "reaper = reaper.cli:main",
        "reaper-lsp = reaper.lsp:serve",
        "reaper-dap = reaper.dap:serve",
        "reaper-studio = reaper.desktop:main",
        "kontexa = kontexa.server:main",
    ]
    missing_entry_points = [
        entry for entry in required_entry_points if entry not in entry_points
    ]
    if missing_entry_points:
        raise SystemExit(f"wheel is missing declared command entry points: {missing_entry_points}")
print(f"Validated wheel modules, framework assets, security policy and entry points: {wheel}")
PY

  local install_dir="$WHEEL_DIR/isolated-install"
  "$PYTHON" -m pip install --no-deps --no-compile --target "$install_dir" "${wheels[0]}"
  (
    cd "$install_dir"
    PYTHONPATH="$install_dir${PYTHONPATH:+:$PYTHONPATH}" "$PYTHON" - <<'PY'
from importlib.resources import files
from pathlib import Path
import importlib
import reaper

installed_package = Path(reaper.__file__).resolve()
expected_package = (Path.cwd() / "reaper" / "__init__.py").resolve()
assert installed_package == expected_package, (
    f"expected wheel import from {expected_package}, got {installed_package}"
)

for package in (
    "reaper",
    "reaper.apps",
    "reaper.kora",
    "reaper.harvest_bundle",
    "reaper.frameworks",
    "reaper.security",
    "reaper.security.capabilities",
    "reaper.security.beelzebul",
    "kontexa",
):
    importlib.import_module(package)

from reaper.security import (
    CapabilityAuthority,
    CapabilityError,
    CapabilityToken,
    capability_scope,
    require_capability,
)

assert all((CapabilityAuthority, CapabilityError, CapabilityToken, capability_scope, require_capability))
assert files("reaper.frameworks").joinpath("skeleton", "manifest.rpr").is_file()
assert files("reaper.security").joinpath("beelzebul.v1.json").is_file()
print("Installed-package imports, public capability API and bundled resources passed")
PY
    PYTHONPATH="$install_dir${PYTHONPATH:+:$PYTHONPATH}" "$PYTHON" -m reaper --help >/dev/null
  )
}

say "Reaper verification starts: $STARTED_AT"
say "Build and reports: $VERIFY_DIR"

run_function_stage "toolchain-preflight" verify_preflight
if [[ "$FAILED" -ne 0 ]]; then
  record_skip "remaining-stages" "toolchain preflight failed"
else
  run_stage "repository-structure" bash scripts/verify_repository_structure.sh
  run_stage "conformance-traceability" "$NODE" tools/validate_conformance_traceability.mjs
  run_stage "conformance-traceability-tests" "$NODE" --test tests/conformance-traceability.test.mjs

  run_stage "markdown-links" "$PYTHON" .github/scripts/check_readme_links.py
  run_stage "markdown-inventory" "$PYTHON" tools/validate_markdown_inventory.py
  run_stage "markdown-unicode-profile" "$PYTHON" tools/validate_markdown_unicode_profile.py
  run_stage "markdown-inventory-tests" "$PYTHON" -m unittest discover -s tests -p test_markdown_inventory.py -v
  run_stage "platform-capability-matrix" "$PYTHON" scripts/validate_platform_matrix.py
  run_stage "platform-capability-matrix-tests" "$PYTHON" -m unittest tests.test_platform_matrix -v
  run_stage "visual-canon" "$PYTHON" tools/validate_visual_canon.py reaper/ui_theme.py
  run_stage "most-function-contracts" "$PYTHON" tools/validate_most_functions.py
  run_stage "language-surface-registry" "$PYTHON" tools/validate_features.py language/features.json --summary
  run_stage "engineering-evolution-contract" "$PYTHON" tools/validate_engineering_evolution.py
  run_stage "release-lifecycle-policy" "$PYTHON" -m reaper --check "$ROOT/release/release_lifecycle.rpr"
  run_stage "release-lifecycle-tests" bash -c 'set -euo pipefail; "$1" -m reaper "$2" | tee "$3"; grep -qx "REAPER_RELEASE_LIFECYCLE_V1:PASS" "$3"' _ "$PYTHON" "$ROOT/release/release_lifecycle_tests.rpr" "$EXAMPLES_DIR/release-lifecycle.out"
  run_stage "release-packaging-tests" "$PYTHON" -m unittest tests.test_ivhs_release -v
  run_stage "language-society-journal" "$PYTHON" -m reaper.task_evolution verify --journal "$ROOT/.vhs/language-society/journal.v1.json"
  run_stage "python-source-compile" "$PYTHON" -m compileall -q reaper tests
  run_stage "ecosystem-reaper-adapters" "$PYTHON" -m unittest tests.test_ecosystem -v

  if run_stage "native-configure" "$CMAKE" -S "$ROOT" -B "$NATIVE_BUILD_DIR" -DCMAKE_BUILD_TYPE=Release -DREAPER_BUILD_TESTS=ON; then
    if run_stage "native-build" "$CMAKE" --build "$NATIVE_BUILD_DIR" --parallel; then
      if [[ -f "$NATIVE_BUILD_DIR/CTestTestfile.cmake" ]]; then
        run_stage "native-ctest" "$CTEST" --test-dir "$NATIVE_BUILD_DIR" --output-on-failure
      else
        record_skip "native-ctest" "CTest files were not generated"
      fi
    else
      record_skip "native-ctest" "native build failed"
    fi
  else
    record_skip "native-build" "native configure failed"
    record_skip "native-ctest" "native configure failed"
  fi

  run_stage "semantic-core-conformance" "$PYTHON" -m unittest tests.test_conformance -v
  run_stage "typed-binding-conformance" "$PYTHON" -m unittest tests.test_typed_bindings tests.test_typecheck -v
  run_stage "lsp-dap-ide-protocols" "$PYTHON" -m unittest tests.test_ide_protocols tests.test_language_service tests.test_ide_support -v
  run_stage "complete-reference-test-suite" "$PYTHON" -m unittest discover -s tests -v
  run_function_stage "executable-examples" verify_examples
  run_function_stage "wheel-build-and-contract-data" verify_wheel
fi

FINISHED_AT="$(date -u +'%Y-%m-%dT%H:%M:%SZ')"
TOTAL_SECONDS="$SECONDS"
{
  printf '\n## Result\n\n'
  printf -- '- Finished (UTC): %s\n' "$FINISHED_AT"
  printf -- '- Total seconds: %s\n' "$TOTAL_SECONDS"
  if [[ "$FAILED" -eq 0 ]]; then
    printf -- '- Overall: **PASS**\n'
  else
    printf -- '- Overall: **FAIL**\n'
  fi
  printf '\nLogs: `logs/*.log`  \nNative build: `native/`  \nWheel artifacts: `wheel/`  \nExample outputs: `examples/`\n'
} >> "$REPORT"

say ""
say "Report: $REPORT"
if [[ "$FAILED" -eq 0 ]]; then
  say "OVERALL PASS (${TOTAL_SECONDS}s)"
  exit 0
fi
say "OVERALL FAIL (${TOTAL_SECONDS}s); see $REPORT"
exit 1
