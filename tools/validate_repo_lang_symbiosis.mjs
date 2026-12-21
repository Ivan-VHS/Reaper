#!/usr/bin/env node
import fs from "node:fs";
import path from "node:path";

const args = process.argv.slice(2);
let registryPath = path.resolve("federation/repo-lang-symbiosis.v1.json");
let profilePath = null;
for (let i = 0; i < args.length; i += 1) {
  if (args[i] === "--registry" && args[i+1]) registryPath = path.resolve(args[++i]);
  else if (args[i] === "--profile" && args[i+1]) profilePath = path.resolve(args[++i]);
  else if (args[i] === "--help") {
    console.log("node tools/validate_repo_lang_symbiosis.mjs [--registry FILE] [--profile FILE]");
    process.exit(0);
  } else {
    console.error("unknown or incomplete argument:", args[i]);
    process.exit(2);
  }
}
const errors = [];
const fail = (message) => errors.push(message);
const readJson = (file) => {
  try { return JSON.parse(fs.readFileSync(file, "utf8")); }
  catch (error) { fail(file + ": " + error.message); return null; }
};
const record = (value) => value !== null && typeof value === "object" && !Array.isArray(value);
const text = (value) => typeof value === "string" && value.trim().length > 0;
const levels = new Set(["implemented","partial","specified_only","planned"]);
const transports = new Set(["native-ffi","bounded-json","reaper-contract","git-submodule-pin","mathematical-artifact","reaper-module","knowledge-record","reaper-policy"]);
const registry = readJson(registryPath);
if (!registry) process.exit(1);
if (registry.schema !== "ivan-vhs.repo-lang-symbiosis.registry.v1" || registry.version !== "1.0.0" || registry.authority !== "Ivan-VHS/Reaper") fail("registry identity/version/authority is invalid");
const policy = registry.policy;
if (!record(policy) || policy.model !== "proposal-first-reviewed-build-time" || policy.live_grammar_mutation !== false || policy.automatic_apply !== false || policy.cross_repo_sync !== "explicit-versioned-contracts-only") fail("unsafe or unsupported global policy");
if (!Array.isArray(registry.profiles) || registry.profiles.length !== 10) fail("expected exactly ten profiles");
const ids = new Set();
const names = new Set();
function validateContract(item, where) {
  if (!record(item)) return fail(where + ": expected contract object");
  for (const key of ["id","summary","binding"]) if (!text(item[key])) fail(where + ": missing " + key);
  if (!levels.has(item.maturity)) fail(where + ": invalid maturity");
  if (!Array.isArray(item.evidence) || item.evidence.length === 0 || item.evidence.some((v) => !text(v))) fail(where + ": missing evidence");
}
function validateProfile(p, where) {
  if (!record(p) || p.schema !== "ivan-vhs.repo-lang-symbiosis.profile.v1" || p.version !== "1.0.0") return fail(where + ": invalid profile schema/version");
  const r = p.repository;
  if (!record(r) || !/^[a-z][a-z0-9-]+$/.test(r.id ?? "") || !/^Ivan-VHS\//.test(r.full_name ?? "") || !text(r.project_name)) fail(where + ": invalid repository identity");
  if (!text(p.role) || !record(p.domain) || !text(p.domain.id) || !text(p.domain.summary)) fail(where + ": role/domain is required");
  if (!Array.isArray(p.language_surfaces) || !p.language_surfaces.length) fail(where + ": language surfaces are required");
  else p.language_surfaces.forEach((s, i) => {
    if (!record(s) || !text(s.name) || !text(s.kind) || !text(s.role) || !levels.has(s.maturity)) fail(where + ": invalid language surface " + i);
  });
  for (const direction of ["language_to_repository","repository_to_language"]) {
    const block = p[direction];
    if (!record(block) || !levels.has(block.status)) { fail(where + ": invalid " + direction + " status"); continue; }
    const contracts = direction === "language_to_repository" ? block.contracts : block.exports;
    if (!Array.isArray(contracts) || !contracts.length) fail(where + ": no " + direction + " contracts");
    else contracts.forEach((c, i) => validateContract(c, where + "." + direction + "[" + i + "]"));
    if (direction === "repository_to_language" && (!Array.isArray(block.target_surfaces) || !block.target_surfaces.length)) fail(where + ": target_surfaces required");
  }
  const e = p.task_evolution;
  if (!record(e) || e.mode !== "proposal-first" || e.live_grammar_mutation !== false || e.apply_stage !== "reviewed-build-time") fail(where + ": task evolution must be proposal-first and reviewed-build-time");
  const required = ["base_revision","patch_sha256","conformance_test_ids","review_evidence_id"];
  if (!Array.isArray(e?.required_evidence) || required.some((v) => !e.required_evidence.includes(v))) fail(where + ": evolution evidence incomplete");
  if (r?.id === "duck" && r.project_name !== "Duck OS") fail(where + ": system product name must be Duck OS");
  if (r?.id === "reaper" && !p.language_surfaces.some((s) => s.name.startsWith("Reaper"))) fail(where + ": language must be named Reaper");
  if (r?.id === "kungen" && r.project_name !== "KUNGEN") fail(where + ": KUNGEN identity mismatch");
}
registry.profiles?.forEach((p, i) => {
  validateProfile(p, "profiles[" + i + "]");
  const id = p?.repository?.id;
  const full = p?.repository?.full_name;
  if (ids.has(id)) fail("duplicate repository id: " + id);
  if (names.has(full)) fail("duplicate repository name: " + full);
  ids.add(id); names.add(full);
});
const peerKeys = new Set();
if (!Array.isArray(registry.peer_contracts) || !registry.peer_contracts.length) fail("peer contracts missing");
registry.peer_contracts?.forEach((p, i) => {
  const at = "peer_contracts[" + i + "]";
  if (!record(p) || !ids.has(p.from) || !ids.has(p.to) || p.from === p.to) { fail(at + ": invalid endpoints"); return; }
  if (!transports.has(p.transport) || !text(p.interface) || !text(p.scope)) fail(at + ": invalid transport/interface/scope");
  if (!(levels.has(p.maturity) || p.maturity === "source_pinned_only")) fail(at + ": invalid maturity");
  if (p.maturity === "source_pinned_only" && p.transport !== "git-submodule-pin") fail(at + ": source pin maturity requires git-submodule-pin");
  if (p.transport === "git-submodule-pin" && p.maturity !== "source_pinned_only") fail(at + ": git pin is not a runtime integration");
  if ((p.from === "kaskad" || p.to === "kaskad") && p.transport !== "mathematical-artifact") fail(at + ": Kaskad can exchange mathematical artifacts only");
  const key = p.from + "->" + p.to + ":" + p.interface;
  if (peerKeys.has(key)) fail(at + ": duplicate peer interface " + key);
  peerKeys.add(key);
});
if (profilePath) {
  const local = readJson(profilePath);
  if (local) {
    validateProfile(local, "local profile");
    const expected = registry.profiles.find((p) => p.repository.id === local.repository?.id);
    if (!expected) fail("local profile id is absent from central registry");
    else if (JSON.stringify(local) !== JSON.stringify(expected)) fail("local profile differs from canonical registry profile");
  }
}
if (errors.length) {
  console.error("REPO_LANG_SYMBIOSIS:FAIL");
  for (const error of errors) console.error(" - " + error);
  process.exit(1);
}
console.log("REPO_LANG_SYMBIOSIS:PASS profiles=" + registry.profiles.length + " peer_contracts=" + registry.peer_contracts.length);
