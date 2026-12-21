#!/usr/bin/env bash
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
PYTHON="${PYTHON:-python3}"
VENV="${REAPER_VENV:-$ROOT/.venv}"

"$PYTHON" -m venv "$VENV"
"$VENV/bin/python" -m pip install --upgrade pip setuptools
"$VENV/bin/python" -m pip install --no-deps "$ROOT"

REAPER="$VENV/bin/reaper"
"$REAPER" --version
"$REAPER" --check "$ROOT/examples/flow.rpr"
"$REAPER" "$ROOT/examples/flow.rpr"
"$REAPER" --engine vm "$ROOT/examples/flow.rpr"

printf '\nReaper Runtime is installed in: %s\n' "$VENV"
printf 'Activate it with: source "%s/bin/activate"\n' "$VENV"
