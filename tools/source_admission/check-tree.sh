#!/usr/bin/env bash
set -euo pipefail

ROOT="${1:-.}"
ROOT="$(cd "$ROOT" && pwd)"
SCRIPT_DIR="$(cd "$(dirname "$0")" && pwd)"
REPO_ROOT="$(cd "$SCRIPT_DIR/../.." && pwd)"
ROUTE_BIN="$(mktemp "${TMPDIR:-/tmp}/reaper-source-route.XXXXXX")"
trap 'rm -f "$ROUTE_BIN"' EXIT

"${CC:-cc}" -std=c17 -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Werror \
  -I"$REPO_ROOT/include" \
  "$REPO_ROOT/src/source_admission.c" \
  "$REPO_ROOT/src/source_admission_cli.c" \
  -o "$ROUTE_BIN"

count=0
while IFS= read -r -d '' path; do
  "$ROUTE_BIN" "$path" >/dev/null
  count=$((count + 1))
done < <(
  find "$ROOT" \
    -type d \( -name .git -o -path "$ROOT/.reaper/_deps" \) -prune -o \
    -type f \( -iname '*.ptl' -o -iname '*.opl' -o -iname '*.ka' \
      -o -iname '*.gdr' -o -iname '*.most' -o -iname '*.most-uk' \) \
    -print0
)

printf 'REAPER_SOURCE_ADMISSION:PASS files=%s root=%s\n' "$count" "$ROOT"
