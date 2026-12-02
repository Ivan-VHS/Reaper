import test from "node:test";
import assert from "node:assert/strict";
import { readFileSync } from "node:fs";
import path from "node:path";
import { fileURLToPath } from "node:url";
import { canonicalPlan, canonicalPlanDigest, topologicalOrder, validatePlan } from "../tools/plan_ir.mjs";

const root = path.resolve(path.dirname(fileURLToPath(import.meta.url)), "..");
const base = path.join(root, "spec/conformance/plan-ir");
const index = JSON.parse(readFileSync(path.join(base, "index.v1.json"), "utf8"));

for (const item of index.cases) {
  test("Plan IR case: " + item.id, () => {
    const plan = JSON.parse(readFileSync(path.join(base, item.path), "utf8"));
    const result = validatePlan(plan);
    if (item.expected === "valid") {
      assert.equal(result.ok, true, JSON.stringify(result.errors));
      const first = canonicalPlan(plan);
      const second = canonicalPlan(JSON.parse(first));
      assert.equal(first, second);
      assert.equal(canonicalPlanDigest(plan), canonicalPlanDigest(JSON.parse(first)));
      assert.equal(topologicalOrder(plan.nodes).length, plan.nodes.length);
    } else {
      assert.equal(result.ok, false);
      assert.ok(result.errors.some((error) => error.code === item.expected), JSON.stringify(result.errors));
    }
  });
}

test("dependency tie-break is stable and independent of source ordering", () => {
  const nodes = [
    { id: "z.last", depends_on: ["b.middle"] },
    { id: "a.first", depends_on: [] },
    { id: "b.middle", depends_on: ["a.first"] }
  ];
  assert.deepEqual(topologicalOrder(nodes), ["a.first", "b.middle", "z.last"]);
});

test("unknown schema fields and duplicate set entries are rejected", () => {
  const validPath = path.join(base, "valid/minimal.plan.json");
  const valid = JSON.parse(readFileSync(validPath, "utf8"));

  const rootExtension = structuredClone(valid);
  rootExtension.unversioned = true;
  assert.ok(validatePlan(rootExtension).errors.some((error) => error.code === "RPR-PLAN-E001"));

  const targetExtension = structuredClone(valid);
  targetExtension.target.hosted_runtime = "glibc";
  assert.ok(validatePlan(targetExtension).errors.some((error) => error.code === "RPR-PLAN-E006"));

  const duplicateEffect = structuredClone(valid);
  duplicateEffect.nodes[0].effects.push(duplicateEffect.nodes[0].effects[0]);
  assert.ok(validatePlan(duplicateEffect).errors.some((error) => error.code === "RPR-PLAN-E001"));
});

test("SYSV64 is restricted to the x86_64 little-endian LP64 target", () => {
  const validPath = path.join(base, "valid/minimal.plan.json");
  const plan = JSON.parse(readFileSync(validPath, "utf8"));
  plan.target.architecture = "aarch64";
  assert.ok(validatePlan(plan).errors.some((error) => error.code === "RPR-PLAN-E006"));
});

test("DABI64 is restricted to the x86_64 little-endian kernel target", () => {
  const plan = JSON.parse(readFileSync(path.join(base, "valid/boot.plan.json"), "utf8"));
  plan.target.architecture = "aarch64";
  assert.ok(validatePlan(plan).errors.some((error) => error.code === "RPR-PLAN-E006"));
});

test("Plan IR versions use canonical SemVer core numbers", () => {
  const plan = JSON.parse(readFileSync(path.join(base, "valid/minimal.plan.json"), "utf8"));
  plan.plan_version = "1.0.1-rc.1+build.7";
  assert.equal(validatePlan(plan).ok, true);
  plan.plan_version = "01.0.0";
  assert.ok(validatePlan(plan).errors.some((error) => error.code === "RPR-PLAN-E001"));
});

test("missing edges are not mislabeled as dependency cycles", () => {
  const plan = JSON.parse(readFileSync(path.join(base, "invalid/missing-dependency.plan.json"), "utf8"));
  const errors = validatePlan(plan).errors;
  assert.ok(errors.some((error) => error.code === "RPR-PLAN-E003"));
  assert.equal(errors.some((error) => error.code === "RPR-PLAN-E004"), false);
});

test("an illegal lifecycle step produces one stable transition diagnostic", () => {
  const plan = JSON.parse(readFileSync(path.join(base, "invalid/illegal-transition.plan.json"), "utf8"));
  const errors = validatePlan(plan).errors;
  assert.equal(errors.filter((error) => error.code === "RPR-PLAN-E005").length, 1);
});

