#!/usr/bin/env node
import { existsSync, readFileSync } from "node:fs";
import { isAbsolute, relative, resolve } from "node:path";
import { pathToFileURL } from "node:url";

export const PROJECT_IDS = ["dak", "reaper", "pytyliki", "oplague", "ventusample", "kaskad", "ynifed", "memento"];
const REPOSITORIES = {
  dak: "Ivan-VHS/DAK", reaper: "Ivan-VHS/Reaper", pytyliki: "Ivan-VHS/Pytyliki",
  oplague: "Ivan-VHS/OPlague", ventusample: "Ivan-VHS/VentuSample",
  kaskad: "Ivan-VHS/Kaskad", ynifed: "Ivan-VHS/Ynifed", memento: "Ivan-VHS/MEMENTO"
};
const STATUS = "specified_not_runtime_certified";
const PROFILE = "federation/ivan-vhs-ecosystem-mesh-peer.v1.json";
const isObject = value => value !== null && typeof value === "object" && !Array.isArray(value);
const nonEmpty = value => typeof value === "string" && value.trim().length > 0;

function exactPeerSet(actual, expected) {
  return Array.isArray(actual) && actual.length === expected.length
    && new Set(actual).size === actual.length && expected.every(id => actual.includes(id));
}

export function validatePeerProfile(profile, expectedId, rootDir = process.cwd()) {
  const errors = [];
  if (!isObject(profile)) return ["peer profile must be a JSON object"];
  if (!PROJECT_IDS.includes(expectedId)) errors.push("expected project id is not canonical");
  if (profile.schema !== "ivan-vhs.ecosystem-mesh-peer.v1" || profile.version !== 1) {
    errors.push("unsupported peer profile schema/version");
  }
  if (!isObject(profile.project)) {
    errors.push("project identity block is required");
  } else {
    if (profile.project.id !== expectedId) errors.push("project.id does not match this repository");
    if (profile.project.repository !== REPOSITORIES[expectedId]) errors.push("project.repository does not match this repository");
    if (!nonEmpty(profile.project.role) || !nonEmpty(profile.project.ownership)) errors.push("project role and ownership are required");
  }

  const expected = PROJECT_IDS.filter(id => id !== expectedId);
  const exports = Array.isArray(profile.exports) ? profile.exports : [];
  if (!Array.isArray(profile.exports) || exports.length === 0) errors.push("at least one export is required");
  const exportIds = [];
  for (const item of exports) {
    if (!isObject(item) || !nonEmpty(item.id) || !nonEmpty(item.description) || !nonEmpty(item.reference)) {
      errors.push("each export needs id, description and owner reference");
      continue;
    }
    exportIds.push(item.id);
    const root = resolve(rootDir);
    const target = resolve(root, item.reference);
    const rel = relative(root, target);
    const separator = process.platform === "win32" ? "\\" : "/";
    if (isAbsolute(rel) || rel === ".." || rel.startsWith(".." + separator)) {
      errors.push("export reference escapes repository root: " + item.reference);
    } else if (!existsSync(target)) {
      errors.push("export reference does not exist: " + item.reference);
    }
  }
  if (new Set(exportIds).size !== exportIds.length) errors.push("export ids must be unique");

  const imports = Array.isArray(profile.imports_from_peers) ? profile.imports_from_peers : [];
  if (!exactPeerSet(imports.map(item => isObject(item) ? item.peer : null), expected)) {
    errors.push("imports_from_peers must cover all seven other repositories exactly once");
  }
  for (const item of imports) {
    if (!isObject(item) || !nonEmpty(item.capability) || !nonEmpty(item.channel)) {
      errors.push("each peer import needs capability and channel");
    }
    if (isObject(item) && item.status !== STATUS) errors.push("peer import status cannot be promoted without pair-level evidence");
  }

  const links = Array.isArray(profile.peer_links) ? profile.peer_links : [];
  if (!exactPeerSet(links.map(item => isObject(item) ? item.peer : null), expected)) {
    errors.push("peer_links must cover all seven other repositories exactly once");
  }
  for (const item of links) {
    if (!isObject(item) || !nonEmpty(item.this_to_peer) || !nonEmpty(item.peer_to_this)
      || !nonEmpty(item.channel) || !Array.isArray(item.guardrails)
      || item.guardrails.length === 0 || item.guardrails.some(rule => !nonEmpty(rule))) {
      errors.push("each peer link needs both directions, a channel and non-empty guardrails");
    }
    if (isObject(item) && item.status !== STATUS) errors.push("peer link status cannot be promoted without pair-level evidence");
  }

  if (!Array.isArray(profile.global_guardrails) || profile.global_guardrails.length < 4
    || profile.global_guardrails.some(rule => !nonEmpty(rule))) {
    errors.push("global guardrails must be explicit and non-empty");
  }
  if (!isObject(profile.verification)) {
    errors.push("verification block is required");
  } else {
    if (profile.verification.contract_status !== "specified") errors.push("contract_status must remain specified");
    if (profile.verification.runtime_status !== "not_verified") errors.push("runtime_status must remain not_verified");
    if (!Array.isArray(profile.verification.required_before_runtime_claim)
      || profile.verification.required_before_runtime_claim.length < 3
      || profile.verification.required_before_runtime_claim.some(item => !nonEmpty(item))) {
      errors.push("runtime certification gates must be explicit");
    }
  }
  return errors;
}

function main() {
  const expectedId = process.argv[2];
  if (!PROJECT_IDS.includes(expectedId)) {
    console.error("Usage: node tools/validate_ivan_vhs_mesh_peer.mjs <canonical-project-id>");
    return 2;
  }
  let profile;
  try {
    profile = JSON.parse(readFileSync(resolve(process.cwd(), PROFILE), "utf8"));
  } catch (error) {
    console.error("Cannot load peer profile:", error.message);
    return 2;
  }
  const errors = validatePeerProfile(profile, expectedId, process.cwd());
  if (errors.length) {
    for (const error of errors) console.error("ERROR:", error);
    return 1;
  }
  console.log(expectedId + ": seven peer links, seven imports and " + profile.exports.length + " existing owner exports validated.");
  console.log("Runtime status remains not_verified until owner/consumer tests pass.");
  return 0;
}
if (process.argv[1] && import.meta.url === pathToFileURL(resolve(process.argv[1])).href) process.exitCode = main();
