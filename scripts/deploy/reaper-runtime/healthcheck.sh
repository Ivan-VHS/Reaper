#!/usr/bin/env bash
set -euo pipefail

health_url="${REAPER_RUNTIME_HEALTH_URL:-http://127.0.0.1:8765/healthz}"

if curl --fail --silent --show-error --connect-timeout 2 --max-time 5 "$health_url" >/dev/null; then
    exit 0
fi

logger -t reaper-runtime-healthcheck "health probe failed; restarting reaper-runtime.service" || true
systemctl restart reaper-runtime.service
