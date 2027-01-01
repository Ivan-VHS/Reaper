import fs from "node:fs";
import path from "node:path";
import { fileURLToPath } from "node:url";

const ROOT = path.resolve(path.dirname(fileURLToPath(import.meta.url)), "..");
const REQUIREMENTS_PATH = "conformance/requirements.v1.json";
const MANIFEST_PATH = "conformance/manifest.v1.json";
const SCHEMA_PATH = "schemas/conformance-requirements.v1.schema.json";

function repoFile(rootDir, relativePath) {
  if (typeof relativePath !== "string" || relativePath.length === 0 || path.isAbsolute(relativePath)) {
    throw new Error(`invalid repository-relative path: ${String(relativePath)}`);
  }
  const absolute = path.resolve(rootDir, relativePath);
  const prefix = rootDir.endsWith(path.sep) ? rootDir : rootDir + path.sep;
  if (absolute !== rootDir && !absolute.startsWith(prefix)) throw new Error(`path escapes repository root: ${relativePath}`);
  if (!fs.existsSync(absolute) || !fs.statSync(absolute).isFile()) throw new Error(`missing evidence file: ${relativePath}`);
  return fs.readFileSync(absolute, "utf8");
}

export function validateConformanceTraceability(requirements, manifest, rootDir = ROOT) {
  const errors = [];
  const fail = (message) => errors.push(message);
  if (requirements?.schema !== "reaper.conformance-requirements/v1") fail("unsupported requirements schema");
  if (requirements?.semantic_core !== manifest?.semantic_core) fail("requirements and conformance manifest use different semantic-core versions");
  if (requirements?.suite_version !== manifest?.suite_version) fail("requirements and conformance manifest use different suite versions");
  if (typeof requirements?.coverage_scope !== "string" || requirements.coverage_scope.trim() === "") fail("coverage scope must be explicit");
  if (!Array.isArray(requirements?.requirements) || requirements.requirements.length === 0) fail("requirements must be a non-empty array");
  if (!Array.isArray(manifest?.cases) || manifest.cases.length === 0) fail("conformance manifest must contain cases");

  const caseIds = new Set((manifest?.cases ?? []).map((item) => item.id));
  const mappedCases = new Set();
  const requirementIds = new Set();
  const statuses = new Set();
  let testReferenceCount = 0;

  for (const req of requirements?.requirements ?? []) {
    if (!/^RPR-[A-Z]+-[0-9]{3}$/.test(req.id ?? "")) fail(`invalid requirement ID: ${req.id}`);
    if (requirementIds.has(req.id)) fail(`duplicate requirement ID: ${req.id}`);
    requirementIds.add(req.id);
    statuses.add(req.status);
    if (!req.title) fail(`${req.id}: title is required`);
    if (!Array.isArray(req.implementation) || req.implementation.length === 0) fail(`${req.id}: implementation paths are required`);
    for (const item of req.implementation ?? []) {
      try { repoFile(rootDir, item); } catch (error) { fail(`${req.id}: ${error.message}`); }
    }

    try {
      const spec = repoFile(rootDir, req.spec?.file);
      if (!req.spec?.section || !spec.includes(req.spec.section)) fail(`${req.id}: normative section not found in ${req.spec?.file}`);
    } catch (error) { fail(`${req.id}: ${error.message}`); }

    if (!Array.isArray(req.positive_cases)) fail(`${req.id}: positive_cases must be an array`);
    if (!Array.isArray(req.negative_cases)) fail(`${req.id}: negative_cases must be an array`);
    if (!req.positive_cases?.length && !req.negative_cases?.length) fail(`${req.id}: at least one conformance case is required`);
    if (req.negative_required && !req.negative_cases?.length) fail(`${req.id}: specified failure behavior needs a negative case`);

    for (const [kind, ids] of [["positive", req.positive_cases ?? []], ["negative", req.negative_cases ?? []]]) {
      for (const id of ids) {
        if (!caseIds.has(id)) { fail(`${req.id}: unknown ${kind} conformance case ${id}`); continue; }
        mappedCases.add(id);
        const fixture = manifest.cases.find((item) => item.id === id);
        if (kind === "positive" && (fixture.expected_error || !Array.isArray(fixture.expected_stdout) || typeof fixture.expected_exit_code !== "number")) {
          fail(`${req.id}: ${id} is not a positive success fixture`);
        }
        if (kind === "negative" && (!fixture.expected_error?.class || !fixture.expected_error?.message_contains)) {
          fail(`${req.id}: ${id} does not declare an expected error class and stable message fragment`);
        }
        if (typeof fixture.native?.supported !== "boolean") fail(`${id}: native.supported must be explicit`);
        if (!fixture.native?.supported && !fixture.native?.reason) fail(`${id}: unsupported native case needs a reason`);
      }
    }

    if (!Array.isArray(req.tests) || req.tests.length === 0) fail(`${req.id}: test entry points are required`);
    for (const item of req.tests ?? []) {
      testReferenceCount += 1;
      try {
        const source = repoFile(rootDir, item.file);
        const declaration = new RegExp(`\\bdef\\s+${item.function}\\s*\\(`);
        if (!declaration.test(source)) fail(`${req.id}: test function not found: ${item.file}::${item.function}`);
      } catch (error) { fail(`${req.id}: ${error.message}`); }
    }

    if (req.status === "verified" && (!req.run_url || !/^[a-f0-9]{40}$/.test(req.commit_sha ?? ""))) {
      fail(`${req.id}: verified status requires run_url and full commit_sha`);
    }
    if (["partial","blocked"].includes(req.status) && !req.limitation) {
      fail(`${req.id}: partial/blocked status requires a limitation record`);
    }
  }

  for (const id of caseIds) {
    if (!mappedCases.has(id)) fail(`orphan conformance case without a requirement: ${id}`);
  }

  const schema = JSON.parse(repoFile(rootDir, SCHEMA_PATH));
  if (schema.$id !== "https://github.com/Ivan-VHS/Reaper/blob/main/schemas/conformance-requirements.v1.schema.json") {
    fail("conformance requirements schema has an unexpected $id");
  }
  repoFile(rootDir, REQUIREMENTS_PATH);
  repoFile(rootDir, MANIFEST_PATH);

  if (errors.length) throw new Error(`Conformance traceability failed:\n- ${errors.join("\n- ")}`);
  return {
    requirementCount: requirements.requirements.length,
    caseCount: caseIds.size,
    mappedCaseCount: mappedCases.size,
    testReferenceCount,
    statuses: Object.fromEntries([...statuses].map((status) => [status, requirements.requirements.filter((item) => item.status === status).length]))
  };
}

export function validateFromRoot(rootDir = ROOT) {
  const requirements = JSON.parse(repoFile(rootDir, REQUIREMENTS_PATH));
  const manifest = JSON.parse(repoFile(rootDir, MANIFEST_PATH));
  return validateConformanceTraceability(requirements, manifest, rootDir);
}

if (process.argv[1] && path.resolve(process.argv[1]) === fileURLToPath(import.meta.url)) {
  try {
    const result = validateFromRoot();
    console.log(`Conformance traceability OK: ${result.requirementCount} requirements; ${result.mappedCaseCount}/${result.caseCount} seed cases mapped.`);
    console.log(`Requirement statuses: ${JSON.stringify(result.statuses)}`);
  } catch (error) {
    console.error(error.message);
    process.exitCode = 1;
  }
}
