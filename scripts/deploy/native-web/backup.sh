#!/bin/sh
set -eu

DATABASE_PATH="${1:-/var/lib/reaper-web/app.sqlite3}"
BACKUP_DIRECTORY="${2:-/var/lib/reaper-web/backups}"
RETENTION_DAYS="${3:-14}"

case "$RETENTION_DAYS" in
    ''|*[!0-9]*) echo "retention days must be a non-negative integer" >&2; exit 2 ;;
esac
if [ "$RETENTION_DAYS" -gt 3650 ]; then
    echo "retention days exceeds the 10-year safety limit" >&2
    exit 2
fi
case "$DATABASE_PATH$BACKUP_DIRECTORY" in
    *"'"*|*"$(printf '\n')"*)
        echo "database and backup paths may not contain quotes or newlines" >&2
        exit 2
        ;;
esac
if [ ! -f "$DATABASE_PATH" ]; then
    echo "SQLite database does not exist: $DATABASE_PATH" >&2
    exit 1
fi

umask 077
mkdir -p "$BACKUP_DIRECTORY"
chmod 700 "$BACKUP_DIRECTORY"
STAMP="$(date -u +%Y%m%dT%H%M%SZ)"
TEMPORARY_PATH="$BACKUP_DIRECTORY/.reaper-web-$STAMP-$$.tmp"
BACKUP_PATH="$BACKUP_DIRECTORY/reaper-web-$STAMP.sqlite3"
trap 'rm -f "$TEMPORARY_PATH"' EXIT HUP INT TERM

# The SQLite shell .backup command uses the online backup API and produces a
# consistent snapshot while the service keeps handling requests.
sqlite3 "$DATABASE_PATH" ".timeout 10000" ".backup '$TEMPORARY_PATH'"
INTEGRITY="$(sqlite3 "$TEMPORARY_PATH" "PRAGMA integrity_check;")"
if [ "$INTEGRITY" != "ok" ]; then
    echo "backup integrity_check failed: $INTEGRITY" >&2
    exit 1
fi
chmod 600 "$TEMPORARY_PATH"
mv -f "$TEMPORARY_PATH" "$BACKUP_PATH"
find "$BACKUP_DIRECTORY" -type f -name 'reaper-web-*.sqlite3' -mtime "+$RETENTION_DAYS" -delete
printf 'REAPER_WEB_BACKUP_OK %s\n' "$BACKUP_PATH"
