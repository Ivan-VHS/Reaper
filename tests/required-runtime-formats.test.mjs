import test from "node:test";
import assert from "node:assert/strict";
import { readFileSync } from "node:fs";
import { spawnSync } from "node:child_process";

const contract = JSON.parse(readFileSync(new URL("../language/reaper-required-runtime-formats.v1.json", import.meta.url), "utf8"));
const required = [".ptl", ".opl", ".ka", ".gdr", ".most"];

test("all five required source formats have a single Reaper-owned route", () => {
  assert.deepEqual(contract.formats.map((item) => item.extension).sort(), [...required].sort());
  assert.equal(contract.authority, "Reaper");
  assert.equal(contract.mandatory, true);
  for (const item of contract.formats) assert.equal(item.semantic_owner, "Reaper");
});

test("partial frontends remain explicitly gated instead of claiming full execution", () => {
  const byExtension = new Map(contract.formats.map((item) => [item.extension, item]));
  assert.equal(byExtension.get(".ka").status, "implemented");
  assert.equal(byExtension.get(".most").status, "implemented");
  assert.equal(byExtension.get(".gdr").status, "syntax-validation-only");
  assert.equal(contract.release_readiness.production_ready, false);
});

test("the executable policy validator passes against the Fabric manifest", () => {
  const result = spawnSync(process.execPath, ["tools/validate_required_runtime_formats.mjs"], { encoding: "utf8" });
  assert.equal(result.status, 0, result.stderr || result.stdout);
});

test("Polyglot Fabric enforces Reaper admission before loading a project", () => {
  const runner = readFileSync(new URL("../.polyglot-fabric/runner.rpr", import.meta.url), "utf8");
  assert.match(runner, /craft validate_runtime_authority/);
  assert.match(runner, /validate_runtime_authority\\(data, path\\)/);
  assert.match(runner, /Reaper mandatory runtime authority is missing or malformed/);
});
