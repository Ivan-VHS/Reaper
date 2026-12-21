#!/usr/bin/env bash
set -euo pipefail

ROOT="$(cd "$(dirname "$0")" && pwd)"
TMP="$(mktemp -d)"
trap 'rm -rf "$TMP"' EXIT

cc -std=c11 -O2 -Wall -Wextra -Wpedantic -Werror \
  "$ROOT/original_audit.c" -o "$TMP/original-audit"

mkdir -p "$TMP/repo/src" "$TMP/repo/tests" "$TMP/repo/vendor/ignored"
cat > "$TMP/repo/CMakeLists.txt" <<'SRC'
find_package(Qt6 REQUIRED COMPONENTS Widgets)
target_link_libraries(app PRIVATE Qt6::Widgets)
SRC
cat > "$TMP/repo/pyproject.toml" <<'SRC'
[project]
dependencies = ["z3-solver>=4.13"]
SRC
cat > "$TMP/repo/Cargo.toml" <<'SRC'
[dependencies]
serde = "1.0"
SRC
cat > "$TMP/repo/src/main.cpp" <<'SRC'
#include <stdio.h>
#include <QApplication>
#include <sqlite3.h>
#include <dlfcn.h>
int main(void) { system("echo test"); return 0; }
SRC
cat > "$TMP/repo/src/bridge.py" <<'SRC'
import ctypes
import subprocess
import tkinter
import z3
LIB = ctypes.CDLL("/trusted/libexample.so")
subprocess.run(["true"], check=True)
SRC
cat > "$TMP/repo/src/lib.rs" <<'SRC'
use std::process::Command;
use serde::Serialize;
SRC
cat > "$TMP/repo/tests/test.cpp" <<'SRC'
#include <assert.h>
SRC
cat > "$TMP/repo/vendor/ignored/hidden.py" <<'SRC'
import definitely_not_scanned
SRC
printf '%70000s' '' | tr ' ' 'X' > "$TMP/repo/src/long_line.c"
printf '\nsubprocess.run(["true"], check=True)\n' >> "$TMP/repo/src/long_line.c"
truncate -s 67108865 "$TMP/repo/src/too_large.c"

"$TMP/original-audit" --root "$TMP/repo" --repo fixture --output "$TMP/report.jsonl" 2> "$TMP/stats.txt"

grep -q '"kind":"source_file"' "$TMP/report.jsonl"
grep -q '"kind":"manifest_or_config"' "$TMP/report.jsonl"
grep -q '"kind":"dynamic_library_load"' "$TMP/report.jsonl"
grep -q '"kind":"process_spawn"' "$TMP/report.jsonl"
grep -q '"kind":"ui_framework"' "$TMP/report.jsonl"
grep -q '"kind":"database_access"' "$TMP/report.jsonl"
grep -q '"kind":"formal_solver"' "$TMP/report.jsonl"
grep -q '"kind":"build_dependency"' "$TMP/report.jsonl"
grep -q '"kind":"package_declaration"' "$TMP/report.jsonl"
grep -q '"scope":"test_or_fixture"' "$TMP/report.jsonl"
grep '"path":"src/long_line.c"' "$TMP/report.jsonl" | grep -q '"kind":"process_spawn"'
grep -q 'skipped_inputs=1' "$TMP/stats.txt"
if grep -q 'definitely_not_scanned' "$TMP/report.jsonl"; then
  echo "vendor directory was not excluded" >&2
  exit 1
fi

if command -v jq >/dev/null 2>&1; then
  jq -e -s 'length > 0 and all(.[]; .schema == "ivan-vhs.original-call-audit.v1")' "$TMP/report.jsonl" >/dev/null
fi

cat "$TMP/stats.txt"
echo "original-audit fixture tests: PASS"
