#!/usr/bin/env bash
set -euo pipefail

if [[ "${EUID}" -ne 0 ]]; then
    echo "Run this installer as root: sudo bash deploy/reaper-runtime/install-systemd.sh" >&2
    exit 1
fi

for command in systemctl python3 curl install sed; do
    command -v "$command" >/dev/null 2>&1 || {
        echo "Required command is missing: $command" >&2
        exit 1
    }
done

if [[ ! -d /run/systemd/system ]]; then
    echo "systemd is required; this installer targets a Linux host with systemd." >&2
    exit 1
fi

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
REAPER_ROOT="$(cd "$SCRIPT_DIR/../.." && pwd)"
APP_FILE="$REAPER_ROOT/deploy/reaper-runtime/app.rpr"
VENV_ROOT="/opt/reaper-runtime"
VENV="$VENV_ROOT/venv"
SERVICE_USER="reaper-runtime"
SERVICE_GROUP="reaper-runtime"

if [[ ! -f "$REAPER_ROOT/pyproject.toml" || ! -f "$APP_FILE" ]]; then
    echo "Run this script from a complete Reaper repository checkout." >&2
    exit 1
fi

case "$REAPER_ROOT" in
    *[[:space:]]*|*'|'*|*'&'*)
        echo "The repository path must not contain whitespace, '|' or '&'." >&2
        exit 1
        ;;
esac

if ! getent group "$SERVICE_GROUP" >/dev/null; then
    groupadd --system "$SERVICE_GROUP"
fi
if ! id "$SERVICE_USER" >/dev/null 2>&1; then
    useradd --system --gid "$SERVICE_GROUP" --home-dir /var/lib/reaper-runtime \
        --create-home --shell /usr/sbin/nologin "$SERVICE_USER"
fi

install -d -m 0755 "$VENV_ROOT"
python3 -m venv "$VENV"
"$VENV/bin/python" -m pip install --disable-pip-version-check --upgrade pip setuptools
"$VENV/bin/python" -m pip install --disable-pip-version-check --no-deps "$REAPER_ROOT"
"$VENV/bin/python" -m reaper --check "$APP_FILE"

install -D -m 0755 "$SCRIPT_DIR/healthcheck.sh" /usr/local/libexec/reaper-runtime-healthcheck

sed \
    -e "s|@REAPER_ROOT@|$REAPER_ROOT|g" \
    -e "s|@REAPER_VENV@|$VENV|g" \
    "$SCRIPT_DIR/systemd/reaper-runtime.service" \
    > /etc/systemd/system/reaper-runtime.service

install -m 0644 "$SCRIPT_DIR/systemd/reaper-runtime-healthcheck.service" \
    /etc/systemd/system/reaper-runtime-healthcheck.service
install -m 0644 "$SCRIPT_DIR/systemd/reaper-runtime-healthcheck.timer" \
    /etc/systemd/system/reaper-runtime-healthcheck.timer

systemctl daemon-reload
systemctl enable --now reaper-runtime.service
systemctl enable --now reaper-runtime-healthcheck.timer

if ! curl --fail --silent --show-error --connect-timeout 2 --max-time 5 \
    --retry 12 --retry-delay 1 --retry-connrefused \
    http://127.0.0.1:8765/healthz >/dev/null; then
    journalctl -u reaper-runtime.service -n 60 --no-pager >&2 || true
    echo "Reaper Runtime did not pass its health probe." >&2
    exit 1
fi

echo "Reaper Runtime is installed and healthy."
echo "Service: systemctl status reaper-runtime"
echo "Logs:    journalctl -u reaper-runtime -f"
echo "Local:   http://127.0.0.1:8765/"
echo "Health:  http://127.0.0.1:8765/healthz"
echo "Next: configure Caddy using deploy/reaper-runtime/Caddyfile."
