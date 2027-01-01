#!/usr/bin/env bash
set -euo pipefail

if [[ "${EUID}" -ne 0 ]]; then
    echo "Run this updater as root." >&2
    exit 1
fi

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
REAPER_ROOT="$(cd "$SCRIPT_DIR/../.." && pwd)"
VENV="/opt/reaper-runtime/venv"
APP_FILE="$REAPER_ROOT/deploy/reaper-runtime/app.rpr"

if [[ ! -x "$VENV/bin/python" || ! -f "$APP_FILE" ]]; then
    echo "Reaper Runtime is not installed from this checkout; run install-systemd.sh first." >&2
    exit 1
fi

"$VENV/bin/python" -m pip install --disable-pip-version-check --no-deps "$REAPER_ROOT"
"$VENV/bin/python" -m reaper --check "$APP_FILE"
systemctl restart reaper-runtime.service

if ! curl --fail --silent --show-error --connect-timeout 2 --max-time 5 \
    --retry 12 --retry-delay 1 --retry-connrefused \
    http://127.0.0.1:8765/healthz >/dev/null; then
    journalctl -u reaper-runtime.service -n 60 --no-pager >&2 || true
    echo "Updated Reaper Runtime failed its health probe." >&2
    exit 1
fi

echo "Reaper Runtime updated and healthy."
