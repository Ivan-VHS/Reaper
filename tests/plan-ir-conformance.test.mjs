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
