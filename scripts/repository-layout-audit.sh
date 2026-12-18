#!/usr/bin/env bash
set -euo pipefail

if ! git rev-parse --show-toplevel >/dev/null 2>&1; then
  echo "ERROR: run this audit from inside a Git repository." >&2
  exit 2
fi

root=$(git rev-parse --show-toplevel)
cd "$root"

warn_count=0
info_count=0
root_file_count=0
deep_count=0

warn() {
  warn_count=$((warn_count + 1))
  printf 'WARN: %s\n' "$1"
  printf '::warning title=Repository layout audit::%s\n' "$1"
}

info() {
  info_count=$((info_count + 1))
  printf 'INFO: %s\n' "$1"
}

while IFS= read -r -d '' path; do
  case "$path" in
    */node_modules/*|node_modules|*/__pycache__/*|__pycache__|*/.venv/*|.venv|*/venv/*|venv|*/.pytest_cache/*|.pytest_cache|*/.mypy_cache/*|.mypy_cache|*/.ruff_cache/*|.ruff_cache|*/CMakeFiles/*|CMakeFiles|*/.idea/*|.idea/*|*/.vs/*|.vs/*)
      warn "Tracked generated/developer directory candidate: $path"
      ;;
  esac

  case "$path" in
    build/*|dist/*|out/*|target/*|coverage/*|.cache/*|*/build/*|*/dist/*|*/out/*|*/target/*|*/coverage/*|*/.cache/*)
      warn "Tracked build or cache path candidate: $path"
      ;;
  esac

  case "$path" in
    */misc/*|misc/*|*/stuff/*|stuff/*|*/temp/*|temp/*|*/tmp/*|tmp/*|*/backup/*|backup/*|*/old/*|old/*|*/final/*|final/*|*/final2/*|final2/*)
      warn "Ambiguous directory name requires human review: $path"
      ;;
  esac

  if [[ "$path" != */* ]]; then
    root_file_count=$((root_file_count + 1))
    case "$path" in
      *.c|*.h|*.cc|*.hh|*.cpp|*.hpp|*.cxx|*.rs|*.go|*.py|*.js|*.ts|*.java|*.cs|*.rpr|*.sh|*.ps1)
        warn "Root-level implementation candidate; confirm whether it is a deliberate entry point: $path"
        ;;
    esac
  fi

  slash_count=$(printf '%s' "$path" | tr -cd '/' | wc -c | tr -d ' ')
  if [ "$slash_count" -ge 5 ]; then
    deep_count=$((deep_count + 1))
  fi
done < <(git ls-files -z)

for required in README.md LICENSE .gitignore; do
  if [ ! -f "$required" ]; then
    warn "Missing baseline repository file: $required"
  fi
done

if [ ! -d ".github/workflows" ]; then
  warn "No .github/workflows directory was found."
fi
if [ ! -d "docs" ]; then
  info "No docs/ directory; confirm whether this repository needs one."
fi

tracked_count=$(git ls-files | wc -l | tr -d ' ')
info "Tracked files: $tracked_count"
info "Root-level tracked files: $root_file_count"
info "Files at five or more nested directory levels: $deep_count"
info "Audit mode is read-only; no files are moved, edited, staged, or deleted."
printf 'SUMMARY: %s warning(s), %s informational line(s).\n' "$warn_count" "$info_count"

# Initial audit is advisory. Promote only verified, stack-specific rules to blocking CI.
exit 0
