#!/usr/bin/env bash
set -euo pipefail

fail() {
  printf '[automation-contract] ERROR: %s\n' "$1" >&2
  exit 1
}

require_file() {
  [[ -f "$1" ]] || fail "missing file: $1"
}

require_token() {
  local token="$1" file="$2" label="$3"
  grep -Fq -- "$token" "$file" || fail "$file is missing $label"
}

POLICY=".github/auto-merge-omega-policy.v1.json"
MERGE=".github/auto-merge-omega.sh"
MERGE_WORKFLOW=".github/workflows/verified-auto-merge.yml"
AUTOMATION_WORKFLOW=".github/workflows/automation-contract.yml"
DEPENDABOT=".github/dependabot.yml"
BRANCH_SYNC=".github/workflows/update-behind-pr-branches.yml"
COPILOT=".github/workflows/copilot-auto-review.yml"

for file in "$POLICY" "$MERGE" "$MERGE_WORKFLOW" "$AUTOMATION_WORKFLOW" "$DEPENDABOT" "$BRANCH_SYNC"; do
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
' "$POLICY" >/dev/null || fail "OMEGA policy violates schema or merge-safety invariants"

bash -n "$MERGE" || fail "OMEGA merge script has invalid Bash syntax"
bash -n .github/scripts/validate_automation_contract.sh || fail "automation validator has invalid Bash syntax"

for token in \
  "current_head" \
  "final_head" \
  "reviewThreads" \
  "check-runs" \
  "/statuses?per_page=100" \
  "PR_NUMBER_FILTER=" \
  "draft PRs are never eligible for auto-merge" \
  "--squash --match-head-commit" \
  "VERIFIED MERGE" \
  ".merged // false"; do
  require_token "$token" "$MERGE" "merge guard: $token"
done

if jq -e '.require_human_approval == true' "$POLICY" >/dev/null; then
  require_token "missing-current-head-human-approval" "$MERGE" "independent human approval enforcement"
elif jq -e '.require_copilot_approval == true' "$POLICY" >/dev/null; then
  require_token "missing-current-head-copilot-approval" "$MERGE" "Copilot approval enforcement"
else
  fail "policy has no enforced independent review gate"
fi

require_token 'cron: "*/5 * * * *"' "$MERGE_WORKFLOW" "five-minute sweep"
require_token "pull_request_review:" "$MERGE_WORKFLOW" "review-event trigger"
require_token "pull_request_target:" "$MERGE_WORKFLOW" "trusted-base evaluator trigger"
require_token "types: [opened, synchronize, reopened, ready_for_review, converted_to_draft]" "$MERGE_WORKFLOW" "PR head-update events"
require_token "workflow_dispatch:" "$MERGE_WORKFLOW" "manual recovery trigger"
require_token "if: github.event_name == 'pull_request'" "$MERGE_WORKFLOW" "read-only PR validator gate"
require_token "github.event_name == 'pull_request_target'" "$MERGE_WORKFLOW" "trusted-base evaluator activation"
require_token "github.event.pull_request.head.repo.full_name == github.repository" "$MERGE_WORKFLOW" "fork-origin write exclusion"
require_token "ref: main" "$MERGE_WORKFLOW" "trusted base checkout"
require_token "persist-credentials: false" "$MERGE_WORKFLOW" "checkout credential isolation"
require_token "PR_NUMBER_FILTER:" "$MERGE_WORKFLOW" "single-PR event filter"
require_token "bash .github/auto-merge-omega.sh" "$MERGE_WORKFLOW" "merge evaluator invocation"
require_token '".github/workflows/**"' "$MERGE_WORKFLOW" "workflow-change coverage"
require_token '".github/dependabot.yml"' "$MERGE_WORKFLOW" "Dependabot-change coverage"
require_token '".github/scripts/validate_automation_contract.sh"' "$MERGE_WORKFLOW" "validator path coverage"

require_token "bash .github/scripts/validate_automation_contract.sh" "$AUTOMATION_WORKFLOW" "daily automation validator execution"
require_token 'cron: "20 4 * * *"' "$AUTOMATION_WORKFLOW" "daily automation audit"
require_token "workflow_dispatch:" "$AUTOMATION_WORKFLOW" "manual automation audit"

if [[ -f "$COPILOT" ]]; then
  require_token "pull_request:" "$COPILOT" "Copilot advisory review trigger"
  require_token "copilot-code-review" "$COPILOT" "Copilot review API"
  require_token "PR_HEAD_SHA" "$COPILOT" "Copilot exact-head snapshot"
  require_token "ACTOR_INELIGIBLE" "$COPILOT" "non-fatal Copilot eligibility handling"
fi

# Confirm that every required workflow name exists in the repository.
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
[[ "$workflow_count" -gt 0 ]] || fail "no required workflows were checked"

# The updater is a metadata-only pull_request_target workflow.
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
  require_token "$token" "$BRANCH_SYNC" "safe branch-sync guard: $token"
done
if grep -Fq "actions/checkout@" "$BRANCH_SYNC"; then
  fail "branch updater must not checkout or execute untrusted PR source"
fi

# Validate each Dependabot ecosystem entry independently.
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
BEGIN { entry = 0; entry_count = 0; bad = 0; in_schedule = 0 }
{
  if ($0 ~ /^  - package-ecosystem:/) {
    finish_entry()
    entry = 1
    entry_count++
    ecosystem = value_of($0)
    interval = ""; day = ""; time = ""; timezone = ""; limit = ""
    in_schedule = 0
    next
  }
  if (!entry) next
  if ($0 ~ /^    schedule:[[:space:]]*$/) { in_schedule = 1; next }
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
  if (entry_count == 0) { print "Dependabot has no update entries" > "/dev/stderr"; bad = 1 }
  if (bad) exit 1
}
' "$DEPENDABOT" || fail "every Dependabot entry must be weekly Wednesday 06:30 Europe/Kyiv with a three-PR cap"

printf '[automation-contract] PASS: %s required workflows; trusted-base event merge; independent review; exact-head checks; safe PR sync; per-entry Dependabot\n' "$workflow_count"
