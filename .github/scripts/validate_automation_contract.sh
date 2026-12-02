#!/usr/bin/env bash
set -euo pipefail

fail() {
  printf '[automation-contract] ERROR: %s\n' "$1" >&2
  exit 1
}

require_file() {
  [[ -f "$1" ]] || fail "required file is missing: $1"
}

require_token() {
  local token="$1"
  local file="$2"
  local label="$3"
  grep -Fq -- "$token" "$file" || fail "$file is missing $label"
}

POLICY=".github/auto-merge-omega-policy.v1.json"
MERGE_SCRIPT=".github/auto-merge-omega.sh"
MERGE_WORKFLOW=".github/workflows/verified-auto-merge.yml"
DEPENDABOT=".github/dependabot.yml"
COPILOT=".github/workflows/copilot-auto-review.yml"
BRANCH_SYNC=".github/workflows/update-behind-pr-branches.yml"
AUTOMATION_WORKFLOW=".github/workflows/automation-contract.yml"

for file in "$POLICY" "$MERGE_SCRIPT" "$MERGE_WORKFLOW" "$DEPENDABOT" "$BRANCH_SYNC" "$AUTOMATION_WORKFLOW"; do
  require_file "$file"
done

jq -e '
  .schema_version == 1 and
  .base_branch == "main" and
  .merge_method == "squash" and
  .require_current_head_approval == true and
  .require_resolved_review_threads == true and
  .allow_fork_prs == false and
  (.require_human_approval == true or .require_copilot_approval == true) and
  (.required_workflows | type == "array" and length > 0 and length == (unique | length))
' "$POLICY" >/dev/null || fail "OMEGA policy violates the required merge-safety contract"

bash -n "$MERGE_SCRIPT" || fail "OMEGA merge script has invalid Bash syntax"

if jq -e '.require_human_approval == true' "$POLICY" >/dev/null; then
  require_token "missing-current-head-human-approval" "$MERGE_SCRIPT" "independent human approval enforcement"
elif jq -e '.require_copilot_approval == true' "$POLICY" >/dev/null; then
  require_token "missing-current-head-copilot-approval" "$MERGE_SCRIPT" "Copilot approval enforcement"
else
  fail "merge policy must select an enforced human or Copilot review gate"
fi

for token in \
  "current_head" \
  "final_head" \
  "reviewThreads" \
  "check-runs" \
  "/statuses?per_page=100" \
  "--match-head-commit" \
  "--squash --match-head-commit" \
  "VERIFIED MERGE" \
  ".merged // false"; do
  require_token "$token" "$MERGE_SCRIPT" "guard: $token"
done

require_token 'cron: "*/5 * * * *"' "$MERGE_WORKFLOW" "five-minute verification schedule"
require_token "pull_request_review:" "$MERGE_WORKFLOW" "review-event reevaluation"
require_token "types: [opened, synchronize, reopened, ready_for_review, converted_to_draft]" "$MERGE_WORKFLOW" "PR head-update event coverage"
require_token "PR_NUMBER_FILTER:" "$MERGE_WORKFLOW" "single-PR event filtering"
require_token "github.event_name == 'pull_request'" "$MERGE_WORKFLOW" "PR head-update evaluator activation"
require_token "PR_NUMBER_FILTER=" "$MERGE_SCRIPT" "single-PR evaluator filter"
require_token "draft PRs are never eligible for auto-merge" "$MERGE_SCRIPT" "draft PR exclusion"
require_token "workflow_dispatch:" "$MERGE_WORKFLOW" "manual recovery trigger"
require_token "bash .github/auto-merge-omega.sh" "$MERGE_WORKFLOW" "guarded merge evaluator"
require_token '".github/workflows/**"' "$MERGE_WORKFLOW" "workflow-change trigger coverage"
require_token '".github/dependabot.yml"' "$MERGE_WORKFLOW" "Dependabot-change trigger coverage"
require_token '".github/scripts/validate_automation_contract.sh"' "$MERGE_WORKFLOW" "shell validator path"
require_token "bash .github/scripts/validate_automation_contract.sh" "$MERGE_WORKFLOW" "validator execution"

if [[ -f "$COPILOT" ]]; then
  require_token "pull_request:" "$COPILOT" "PR trigger"
  require_token "copilot-code-review" "$COPILOT" "Copilot review API call"
  require_token "PR_HEAD_SHA" "$COPILOT" "exact-head snapshot"
  require_token "current_head" "$COPILOT" "exact-head recheck"
elif jq -e '.require_copilot_approval == true' "$POLICY" >/dev/null; then
  fail "Copilot approval is required but copilot-auto-review.yml is missing"
fi

workflow_count=0
while IFS= read -r required_name; do
  [[ -n "$required_name" ]] || continue
  workflow_count=$((workflow_count + 1))
  found=false
  for workflow in .github/workflows/*.yml .github/workflows/*.yaml; do
    [[ -f "$workflow" ]] || continue
    declared_name="$(sed -n 's/^name:[[:space:]]*//p' "$workflow" | head -n 1 | sed -e 's/^"//' -e 's/"$//' -e "s/^'//" -e "s/'$//")"
    if [[ "$declared_name" == "$required_name" ]]; then
      found=true
      break
    fi
  done
  [[ "$found" == true ]] || fail "required workflow is missing or renamed: $required_name"
done < <(jq -r '.required_workflows[]' "$POLICY")

[[ "$workflow_count" -gt 0 ]] || fail "no required workflows were evaluated"

for token in \
  "pull_request_target:" \
  'cron: "17 * * * *"' \
  "workflow_dispatch:" \
  "contents: write" \
  "pull-requests: write" \
  "head.repo.full_name == github.repository" \
  '"$base_ref" != "main"' \
  '"$draft" != "false"' \
  "PR_HEAD_SHA" \
  "expected_head_sha=\$current_sha" \
  "compare/main..." \
  '"$state" == "dirty"'; do
  require_token "$token" "$BRANCH_SYNC" "safe branch-update guard: $token"
done
if grep -Fq "actions/checkout@" "$BRANCH_SYNC"; then
  fail "PR branch updater must not check out or execute untrusted PR code"
fi

awk '
function value_of(line, value) {
  value = line
  sub(/^[[:space:]]*[^:]*:[[:space:]]*/, "", value)
  gsub(/[ \t"]/, "", value)
  return value
}
function finish_entry() {
  if (!entry) return
  if (!(ecosystem != "" && interval == "weekly" && day == "wednesday" &&
        time == "06:30" && timezone == "Europe/Kyiv" && limit == "3")) {
    printf "invalid Dependabot schedule for ecosystem %s\n", ecosystem > "/dev/stderr"
    bad = 1
  }
}
BEGIN {
  entry = 0
  entry_count = 0
  bad = 0
  in_schedule = 0
}
{
  if ($0 ~ /^  - package-ecosystem:/) {
    finish_entry()
    entry = 1
    entry_count++
    ecosystem = value_of($0)
    interval = ""
    day = ""
    time = ""
    timezone = ""
    limit = ""
    in_schedule = 0
    next
  }
  if (!entry) next
  if ($0 ~ /^    schedule:[[:space:]]*$/) {
    in_schedule = 1
    next
  }
  if ($0 ~ /^    [[:alnum:]_-]+:/ && $0 !~ /^    schedule:/) {
    in_schedule = 0
    if ($0 ~ /^    open-pull-requests-limit:/) limit = value_of($0)
    next
  }
  if (in_schedule && $0 ~ /^      [[:alnum:]_-]+:/) {
    if ($0 ~ /^      interval:/) interval = value_of($0)
    else if ($0 ~ /^      day:/) day = value_of($0)
    else if ($0 ~ /^      time:/) time = value_of($0)
    else if ($0 ~ /^      timezone:/) timezone = value_of($0)
  }
}
END {
  finish_entry()
  if (entry_count == 0) {
    print "Dependabot has no update entries" > "/dev/stderr"
    bad = 1
  }
  if (bad) exit 1
}
' "$DEPENDABOT" || fail "Dependabot entries must independently declare weekly Wednesday 06:30 Europe/Kyiv updates and a three-PR limit"

printf '[automation-contract] PASS: %s required workflows; exact-head review/check/status guards; safe PR synchronization; independently validated Dependabot entries\n' "$workflow_count"
