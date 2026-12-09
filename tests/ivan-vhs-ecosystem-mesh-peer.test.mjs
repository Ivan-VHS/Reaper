import test from "node:test";
import assert from "node:assert/strict";
import { readFileSync } from "node:fs";
import { resolve } from "node:path";
import { PROJECT_IDS, validatePeerProfile } from "../tools/validate_ivan_vhs_mesh_peer.mjs";

const PROJECT_ID = "reaper";
const profile = JSON.parse(readFileSync(resolve(process.cwd(),
  "federation/ivan-vhs-ecosystem-mesh-peer.v1.json"), "utf8"));

test("local profile and owner export references are valid", () => {
  assert.deepEqual(validatePeerProfile(profile, PROJECT_ID, process.cwd()), []);
});

test("imports and links each cover the seven other repositories once", () => {
  const expected = PROJECT_IDS.filter(id => id !== PROJECT_ID).sort();
  assert.deepEqual(profile.imports_from_peers.map(item => item.peer).sort(), expected);
  assert.deepEqual(profile.peer_links.map(item => item.peer).sort(), expected);
});

test("missing and duplicate peers are rejected", () => {
  const missing = structuredClone(profile);
  missing.peer_links.pop();
  assert.ok(validatePeerProfile(missing, PROJECT_ID).some(error => error.includes("peer_links must cover")));
  const duplicate = structuredClone(profile);
  duplicate.peer_links[1].peer = duplicate.peer_links[0].peer;
  assert.ok(validatePeerProfile(duplicate, PROJECT_ID).some(error => error.includes("peer_links must cover")));
});

test("directional contracts and guardrails cannot be empty", () => {
  const changed = structuredClone(profile);
  changed.peer_links[0].peer_to_this = "";
  changed.peer_links[0].guardrails = [];
  const errors = validatePeerProfile(changed, PROJECT_ID);
  assert.ok(errors.some(error => error.includes("both directions")));
});

test("runtime status cannot be promoted without pair-level evidence", () => {
  const changed = structuredClone(profile);
  changed.peer_links[0].status = "implemented";
  assert.ok(validatePeerProfile(changed, PROJECT_ID).some(error => error.includes("status cannot be promoted")));
  const verified = structuredClone(profile);
  verified.verification.runtime_status = "verified";
  assert.ok(validatePeerProfile(verified, PROJECT_ID).some(error => error.includes("runtime_status")));
});

test("export references cannot escape the owning repository", () => {
  const changed = structuredClone(profile);
  changed.exports[0].reference = "../outside.txt";
  assert.ok(validatePeerProfile(changed, PROJECT_ID).some(error => error.includes("escapes repository root")));
});
