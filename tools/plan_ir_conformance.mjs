import { readFileSync } from "node:fs";
import path from "node:path";
import { fileURLToPath } from "node:url";
import { canonicalPlan, canonicalPlanDigest, topologicalOrder, validatePlan } from "./plan_ir.mjs";

const root = path.resolve(path.dirname(fileURLToPath(import.meta.url)), "..");
const index = JSON.parse(readFileSync(path.join(root, "spec/conformance/plan-ir/index.v1.json"), "utf8"));
if (index.schema !== "reaper.plan-ir-conformance/v1" || index.suite_version !== "1.0.0") {
  throw new Error("unsupported Plan IR conformance index");
}

let passed = 0;
for (const testCase of index.cases) {
  const plan = JSON.parse(readFileSync(path.join(root, "spec/conformance/plan-ir", testCase.path), "utf8"));
  const result = validatePlan(plan);
  if (testCase.expected === "valid") {
    if (!result.ok) throw new Error(testCase.id + ": unexpected diagnostics " + JSON.stringify(result.errors));
    const bytesA = canonicalPlan(plan);
    const bytesB = canonicalPlan(JSON.parse(bytesA));
    if (bytesA !== bytesB || canonicalPlanDigest(plan) !== canonicalPlanDigest(JSON.parse(bytesA))) {
      throw new Error(testCase.id + ": canonical representation is not deterministic");
    }
    if (topologicalOrder(plan.nodes).length !== plan.nodes.length) {
      throw new Error(testCase.id + ": topological order is incomplete");
    }
  } else if (!result.errors.some((error) => error.code === testCase.expected)) {
    throw new Error(testCase.id + ": expected " + testCase.expected + ", got " + JSON.stringify(result.errors));
  }
  passed += 1;
}

process.stdout.write("REAPER_PLAN_IR_CONFORMANCE:PASS cases=" + passed + "\n");
