import test from "node:test";
import assert from "node:assert/strict";
import { parseAttestation, evaluateReviews, isHighAssurance, validatePolicy } from "./pno-independent-review.mjs";

const attestation = {
  independent: true, conflicts: [], scope: "Review of changed contract and edge cases",
  evidence: ["tests/contract.test.mjs", "docs/API_CONTRACT.md"],
  verification: { kind: "reproduction", status: "passed", method: "Reproduced the documented procedure independently" }
};
const body = "<!-- PNO-REVIEW v1\n" + JSON.stringify(attestation, null, 2) + "\n-->";
const review = (login, changes = {}) => ({
  user: { login, type: "User" }, state: "APPROVED", commit_id: "head-123",
  submitted_at: "2026-11-29T10:00:00Z", body, ...changes
});

test("accepts a complete independent attestation", () => assert.equal(parseAttestation(body).valid, true));
test("rejects missing, malformed and non-independent attestations", () => {
  assert.equal(parseAttestation("LGTM").valid, false);
  assert.equal(parseAttestation("<!-- PNO-REVIEW v1 {broken} -->").valid, false);
  assert.equal(parseAttestation("<!-- PNO-REVIEW v1 " + JSON.stringify({ ...attestation, independent: false }) + " -->").valid, false);
});
test("rejects declared conflicts", () => assert.equal(parseAttestation("<!-- PNO-REVIEW v1 " + JSON.stringify({ ...attestation, conflicts: ["co-author"] }) + " -->").valid, false));
test("accepts one reviewer for exact head", () => assert.equal(evaluateReviews({ reviews: [review("reviewer-a")], pullRequestAuthor: "author", headSha: "head-123" }).approved, true));
test("rejects self-approval and commit authors", () => {
  const r = evaluateReviews({ reviews: [review("author"), review("contributor")], pullRequestAuthor: "author", headSha: "head-123", commitAuthors: ["contributor"] });
  assert.equal(r.approved, false); assert.equal(r.eligible.length, 0);
});
test("rejects stale SHA", () => assert.equal(evaluateReviews({ reviews: [review("reviewer-a", { commit_id: "old" })], pullRequestAuthor: "author", headSha: "head-123" }).approved, false));
test("latest dismissal supersedes earlier approval", () => {
  const latest = review("reviewer-a", { state: "DISMISSED", submitted_at: "2026-11-29T11:00:00Z" });
  assert.equal(evaluateReviews({ reviews: [review("reviewer-a"), latest], pullRequestAuthor: "author", headSha: "head-123" }).approved, false);
});
test("high assurance requires two reviewers and a passed verification", () => {
  const partial = { ...attestation, verification: { kind: "formal_proof_review", status: "partial", method: "Read proof" } };
  const second = review("reviewer-b", { body: "<!-- PNO-REVIEW v1 " + JSON.stringify(partial) + " -->" });
  assert.equal(evaluateReviews({ reviews: [review("reviewer-a"), second], pullRequestAuthor: "author", headSha: "head-123", requiredApprovals: 2, requirePassedVerification: true }).approved, false);
  assert.equal(evaluateReviews({ reviews: [review("reviewer-a"), review("reviewer-b")], pullRequestAuthor: "author", headSha: "head-123", requiredApprovals: 2, requirePassedVerification: true }).approved, true);
});
test("classifies high-assurance paths by explicit prefixes and exact paths", () => {
  const policy = { high_assurance: { path_prefixes: ["src/irq/"], exact_paths: ["project-contract.json"] } };
  assert.equal(isHighAssurance(["src/irq/dispatch.c"], policy), true);
  assert.equal(isHighAssurance(["project-contract.json"], policy), true);
  assert.equal(isHighAssurance(["README.md"], policy), false);
});
test("rejects unsafe or incomplete policy settings", () => {
  const p = { schema: "pno.independent-review-policy.v1", policy_version: "1.0.0", project: { repository: "Ivan-VHS/Test", name: "Test" }, default_required_approvals: 1, high_assurance: { required_approvals: 2, require_passed_verification: true, path_prefixes: ["src/"], exact_paths: [] } };
  assert.throws(() => validatePolicy(p, "Ivan-VHS/Other"));
  assert.throws(() => validatePolicy({ ...p, high_assurance: { ...p.high_assurance, required_approvals: 1 } }, "Ivan-VHS/Test"));
  assert.doesNotThrow(() => validatePolicy(p, "Ivan-VHS/Test"));
});
