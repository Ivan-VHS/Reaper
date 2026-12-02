import { readFileSync } from "node:fs";
import { resolve } from "node:path";
import { fileURLToPath } from "node:url";

export const CHECK_NAME = "PNO / independent-review";
const API_VERSION = "2022-11-28";
const KINDS = new Set(["reproduction", "formal_proof_review", "contract_review", "test_review"]);

export function parseAttestation(body) {
  if (typeof body !== "string") return { valid: false, reason: "review body is empty" };
  const match = body.match(/<!--\s*PNO-REVIEW v1\s*([\s\S]*?)\s*-->/);
  if (!match) return { valid: false, reason: "missing PNO-REVIEW v1 block" };
  let value;
  try { value = JSON.parse(match[1]); } catch { return { valid: false, reason: "invalid attestation JSON" }; }
  if (value.independent !== true) return { valid: false, reason: "independent must be true" };
  if (!Array.isArray(value.conflicts) || value.conflicts.length !== 0) return { valid: false, reason: "conflicts must be an empty array" };
  if (typeof value.scope !== "string" || !value.scope.trim()) return { valid: false, reason: "review scope is missing" };
  const evidence = Array.isArray(value.evidence) ? value.evidence : [];
  if (!evidence.length || evidence.some((x) => typeof x !== "string" || !x.trim())) return { valid: false, reason: "concrete evidence is required" };
  const v = value.verification;
  if (!v || !KINDS.has(v.kind) || !["passed", "partial", "not_applicable"].includes(v.status)) return { valid: false, reason: "verification kind/status is missing or unsupported" };
  if (v.status === "passed" && (typeof v.method !== "string" || !v.method.trim())) return { valid: false, reason: "passed verification requires a method" };
  if (v.status === "not_applicable" && (typeof v.rationale !== "string" || !v.rationale.trim())) return { valid: false, reason: "not_applicable requires a rationale" };
  return { valid: true, value: { independent: true, conflicts: [], scope: value.scope.trim(), evidence, verification: v } };
}

export function isHighAssurance(paths, policy) {
  const high = policy.high_assurance;
  return paths.some((path) => high.exact_paths.includes(path) || high.path_prefixes.some((prefix) => path.startsWith(prefix)));
}

export function evaluateReviews({ reviews, pullRequestAuthor, headSha, commitAuthors = [], requiredApprovals = 1, requirePassedVerification = false }) {
  const author = String(pullRequestAuthor || "").toLowerCase();
  const contributors = new Set(commitAuthors.filter(Boolean).map((x) => String(x).toLowerCase()));
  const latest = new Map();
  for (const review of [...(reviews || [])].sort((a, b) => Date.parse(a.submitted_at || a.created_at || 0) - Date.parse(b.submitted_at || b.created_at || 0))) {
    const login = review.user && review.user.login;
    if (login) latest.set(login.toLowerCase(), review);
  }
  const eligible = [];
  const rejected = [];
  for (const [login, review] of latest) {
    if (login === author) { rejected.push(login + ": author cannot approve own change"); continue; }
    if (contributors.has(login)) { rejected.push(login + ": commit author cannot act as independent reviewer"); continue; }
    if (review.user && (review.user.type === "Bot" || login.endsWith("[bot]"))) { rejected.push(login + ": bot account is not an independent reviewer"); continue; }
    if (review.state !== "APPROVED") { rejected.push(login + ": latest state is " + (review.state || "unknown")); continue; }
    if (review.commit_id !== headSha) { rejected.push(login + ": approval is not for current head SHA"); continue; }
    const parsed = parseAttestation(review.body);
    if (!parsed.valid) { rejected.push(login + ": " + parsed.reason); continue; }
    eligible.push({ login, attestation: parsed.value });
  }
  const hasPassed = eligible.some((x) => x.attestation.verification.status === "passed");
  const approved = eligible.length >= requiredApprovals && (!requirePassedVerification || hasPassed);
  const reasons = [];
  if (eligible.length < requiredApprovals) reasons.push("requires " + requiredApprovals + " independent approval(s); found " + eligible.length);
  if (requirePassedVerification && !hasPassed) reasons.push("at least one independent verification must be marked passed");
  return { approved, eligible, rejected, hasPassed, requiredApprovals, reasons };
}

export function validatePolicy(policy, repository) {
  if (policy.schema !== "pno.independent-review-policy.v1" || policy.policy_version !== "1.0.0") throw new Error("unsupported PNO policy schema/version");
  if (!Number.isInteger(policy.default_required_approvals) || policy.default_required_approvals < 1) throw new Error("default approvals must be a positive integer");
  if (policy.project.repository !== repository || !policy.project.name) throw new Error("policy repository/name mismatch");
  const high = policy.high_assurance;
  if (!Number.isInteger(high.required_approvals) || high.required_approvals < 2 || high.require_passed_verification !== true) throw new Error("high-assurance policy must require two reviewers and a passed verification");
  if (!Array.isArray(high.path_prefixes) || !Array.isArray(high.exact_paths)) throw new Error("high-assurance path lists must be arrays");
}

async function api(repository, token, path, method, body) {
  const response = await fetch("https://api.github.com/repos/" + repository + path, {
    method: method || "GET",
    headers: { Accept: "application/vnd.github+json", Authorization: "Bearer " + token, "X-GitHub-Api-Version": API_VERSION, ...(body ? { "Content-Type": "application/json" } : {}) },
    ...(body ? { body: JSON.stringify(body) } : {})
  });
  const text = await response.text();
  let data = {};
  try { data = text ? JSON.parse(text) : {}; } catch { data = { message: text }; }
  if (!response.ok) throw new Error((method || "GET") + " " + path + " failed (" + response.status + "): " + (data.message || text));
  return data;
}

async function disableAutoMerge(token, pullRequestNodeId) {
  const response = await fetch("https://api.github.com/graphql", {
    method: "POST",
    headers: {
      Accept: "application/vnd.github+json",
      Authorization: "Bearer " + token,
      "X-GitHub-Api-Version": API_VERSION,
      "Content-Type": "application/json"
    },
    body: JSON.stringify({
      query: "mutation($pullRequestId: ID!) { disablePullRequestAutoMerge(input: { pullRequestId: $pullRequestId }) { pullRequest { id } } }",
      variables: { pullRequestId: pullRequestNodeId }
    })
  });
  const text = await response.text();
  let data = {};
  try { data = text ? JSON.parse(text) : {}; } catch { data = { message: text }; }
  if (!response.ok || (data.errors && data.errors.length)) {
    throw new Error("could not disable native auto-merge after PNO rejection: " + (data.errors?.[0]?.message || data.message || response.status));
  }
}

async function listAll(repository, token, path) {
  const result = [];
  for (let page = 1; page <= 20; page++) {
    const separator = path.includes("?") ? "&" : "?";
    const pageItems = await api(repository, token, path + separator + "per_page=100&page=" + page);
    if (!Array.isArray(pageItems)) throw new Error("expected list from " + path);
    result.push(...pageItems);
    if (pageItems.length < 100) return result;
  }
  throw new Error("pagination limit exceeded for " + path);
}

async function writeCheck(repository, token, sha, approved, summary, details) {
  const query = "/commits/" + encodeURIComponent(sha) + "/check-runs?check_name=" + encodeURIComponent(CHECK_NAME) + "&filter=latest&per_page=100";
  const listed = await api(repository, token, query);
  const existing = (listed.check_runs || []).find((x) => x.name === CHECK_NAME && x.head_sha === sha && x.app && x.app.slug === "github-actions");
  const payload = { name: CHECK_NAME, head_sha: sha, status: "completed", conclusion: approved ? "success" : "failure", completed_at: new Date().toISOString(), output: { title: approved ? "Independent approval requirements satisfied" : "Independent approval is pending or invalid", summary, text: details } };
  if (existing) {
    delete payload.head_sha;
    return api(repository, token, "/check-runs/" + existing.id, "PATCH", payload);
  }
  return api(repository, token, "/check-runs", "POST", payload);
}

async function main() {
  const eventPath = process.env.GITHUB_EVENT_PATH;
  const token = process.env.GITHUB_TOKEN;
  const repository = process.env.GITHUB_REPOSITORY;
  if (!eventPath || !token || !repository) throw new Error("GITHUB_EVENT_PATH, GITHUB_TOKEN and GITHUB_REPOSITORY are required");
  const event = JSON.parse(readFileSync(eventPath, "utf8"));
  const prNumber = Number(process.env.PR_NUMBER || (event.pull_request && event.pull_request.number) || 0);
  if (!Number.isInteger(prNumber) || prNumber < 1) throw new Error("event does not identify a pull request");
  const pr = await api(repository, token, "/pulls/" + prNumber);
  const expectedBase = process.env.PNO_BASE_SHA;
  if (expectedBase && pr.base.sha !== expectedBase) throw new Error("base SHA changed during evaluation; refusing stale policy");
  const headSha = pr.head && pr.head.sha;
  if (!headSha) throw new Error("pull request has no head SHA");
  const policy = JSON.parse(readFileSync(resolve("independent-review-policy.v1.json"), "utf8"));
  validatePolicy(policy, repository);
  const [reviews, commits, files] = await Promise.all([
    listAll(repository, token, "/pulls/" + prNumber + "/reviews"),
    listAll(repository, token, "/pulls/" + prNumber + "/commits"),
    listAll(repository, token, "/pulls/" + prNumber + "/files")
  ]);
  const paths = files.map((x) => x.filename).filter(Boolean);
  const high = isHighAssurance(paths, policy);
  const required = high ? policy.high_assurance.required_approvals : policy.default_required_approvals;
  const authors = commits.flatMap((x) => [x.author && x.author.login, x.committer && x.committer.login]).filter(Boolean);
  const result = evaluateReviews({ reviews, pullRequestAuthor: pr.user && pr.user.login, headSha, commitAuthors: authors, requiredApprovals: required, requirePassedVerification: high && policy.high_assurance.require_passed_verification });
  let autoMergeState = "not enabled";
  if (!result.approved && pr.auto_merge) {
    if (!pr.node_id) throw new Error("PNO rejected the review but the PR has no GraphQL node ID for disabling auto-merge");
    await disableAutoMerge(token, pr.node_id);
    autoMergeState = "disabled after failed re-evaluation";
  }
  const lines = [
    "Repository: " + repository, "Pull request: #" + prNumber, "Head SHA: " + headSha,
    "Classification: " + (high ? "high-assurance" : "standard"),
    "Required independent approvals: " + required, "Eligible approvals: " + result.eligible.length,
    "Independent verification passed: " + (result.hasPassed ? "yes" : "no"),
    "Decision: " + (result.approved ? "requirements satisfied" : "BLOCKED: " + result.reasons.join("; ")),
    "Native auto-merge: " + autoMergeState
  ];
  const details = [
    "This check validates GitHub review identity, current-head binding, contributor separation and declared attestation structure.",
    "It cannot establish truth, reviewer competence or undisclosed conflicts; a GitHub review is not academic peer review.",
    "", "Eligible reviewers:", ...(result.eligible.length ? result.eligible.map((x) => "- " + x.login + ": " + x.attestation.verification.kind + "/" + x.attestation.verification.status + "; " + x.attestation.scope) : ["- none"]),
    "", "Rejected/superseded reviews:", ...(result.rejected.length ? result.rejected.map((x) => "- " + x) : ["- none"]),
    "", "Changed paths:", ...paths.map((x) => "- " + x)
  ].join("\n");
  await writeCheck(repository, token, headSha, result.approved, lines.join("\n"), details);
  process.stdout.write(lines.join("\n") + "\n");
  if (!result.approved) process.exitCode = 1;
}

if (process.argv[1] && fileURLToPath(import.meta.url) === resolve(process.argv[1])) {
  main().catch((error) => { process.stderr.write("PNO failed closed: " + error.message + "\n"); process.exitCode = 1; });
}
