import test from "node:test";
import assert from "node:assert/strict";
import fs from "node:fs";
import path from "node:path";
import { fileURLToPath } from "node:url";
import { validateConformanceTraceability, validateFromRoot } from "../tools/validate_conformance_traceability.mjs";

const ROOT = path.resolve(path.dirname(fileURLToPath(import.meta.url)), "..");
const requirements = JSON.parse(fs.readFileSync(path.join(ROOT, "conformance/requirements.v1.json"), "utf8"));
const manifest = JSON.parse(fs.readFileSync(path.join(ROOT, "conformance/manifest.v1.json"), "utf8"));

test("every seed fixture maps to a normative requirement and test entry point", () => {
  const result = validateFromRoot(ROOT);
  assert.equal(result.caseCount, manifest.cases.length);
  assert.equal(result.mappedCaseCount, manifest.cases.length);
  assert.equal(result.requirementCount, requirements.requirements.length);
});

test("orphan conformance fixtures block the gate", () => {
  const changed = structuredClone(requirements);
  changed.requirements[0].positive_cases = [];
  assert.throws(
    () => validateConformanceTraceability(changed, manifest, ROOT),
    /orphan conformance case without a requirement/
  );
});

test("negative requirements must reference an expected error fixture", () => {
  const changed = structuredClone(requirements);
  const diagnostic = changed.requirements.find((item) => item.id === "RPR-DIAG-001");
  diagnostic.negative_cases = ["ast-ir-basic-output"];
  assert.throws(
    () => validateConformanceTraceability(changed, manifest, ROOT),
    /is not a positive success fixture|does not declare an expected error/
  );
});

test("verified status requires immutable CI evidence", () => {
  const changed = structuredClone(requirements);
  changed.requirements[0].status = "verified";
  assert.throws(
    () => validateConformanceTraceability(changed, manifest, ROOT),
    /verified status requires run_url and full commit_sha/
  );
});
