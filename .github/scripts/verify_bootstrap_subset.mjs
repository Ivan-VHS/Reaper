import { readFileSync } from "node:fs";
import path from "node:path";

const root = process.cwd();
const manifestPath = path.join(root, "selfhost", "bootstrap_subset.v1.json");

function fail(message) {
  console.error(`BOOTSTRAP_SUBSET:FAIL: ${message}`);
  process.exitCode = 1;
}

function readJson(file) {
  try {
    return JSON.parse(readFileSync(file, "utf8"));
  } catch (error) {
    fail(`cannot read ${path.relative(root, file)}: ${error.message}`);
    return null;
  }
}

function sameStrings(left, right) {
  return JSON.stringify([...left].sort()) === JSON.stringify([...right].sort());
}

function resolveImport(importer, specifier) {
  if (!specifier.endsWith(".rpr")) {
    throw new Error(`non-Reaper import from ${importer}: ${specifier}`);
  }

  const resolved = path.posix.normalize(
    path.posix.join(path.posix.dirname(importer), specifier),
  );
  if (!resolved.startsWith("selfhost/")) {
    throw new Error(`import escapes selfhost/: ${importer} -> ${specifier}`);
  }
  return resolved;
}

const manifest = readJson(manifestPath);
if (manifest === null) process.exit(1);
if (manifest.schema !== "reaper.bootstrap-subset.v1" || manifest.version !== "1.0.0") {
  fail("unsupported bootstrap-subset schema or version");
}
if (manifest.entrypoint !== "selfhost/compiler.rpr") {
  fail("unexpected compiler entrypoint");
}
if (
  manifest.policy?.source_extension !== ".rpr" ||
  manifest.policy?.allow_python_imports !== false ||
  manifest.policy?.allow_imports_outside_selfhost !== false
) {
  fail("bootstrap import policy is not strict");
}

const declared = new Map();
for (const module of manifest.modules ?? []) {
  if (typeof module.path !== "string" || !module.path.startsWith("selfhost/")) {
    fail("module path must be rooted under selfhost/");
    continue;
  }
  if (declared.has(module.path)) {
    fail(`duplicate module entry: ${module.path}`);
    continue;
  }
  declared.set(module.path, module);
}

const visited = new Set();
const actualEdges = [];
const queue = [manifest.entrypoint];

while (queue.length > 0 && process.exitCode !== 1) {
  const modulePath = queue.shift();
  if (visited.has(modulePath)) continue;
  visited.add(modulePath);

  if (!declared.has(modulePath)) {
    fail(`unregistered bootstrap dependency: ${modulePath}`);
    break;
  }

  const absolutePath = path.resolve(root, modulePath);
  if (!absolutePath.startsWith(root + path.sep)) {
    fail(`module path escapes repository root: ${modulePath}`);
    break;
  }

  let source;
  try {
    source = readFileSync(absolutePath, "utf8");
  } catch (error) {
    fail(`declared module is missing: ${modulePath} (${error.message})`);
    break;
  }

  const aliases = new Set();
  const imports = [];
  const expression = /^\s*import\s+"([^"]+)"\s+as\s+([A-Za-z_][A-Za-z0-9_]*)\s*$/gm;
  for (const match of source.matchAll(expression)) {
    const specifier = match[1];
    const alias = match[2];
    if (aliases.has(alias)) {
      fail(`duplicate import alias ${alias} in ${modulePath}`);
      break;
    }
    aliases.add(alias);

    try {
      const dependency = resolveImport(modulePath, specifier);
      imports.push(dependency);
      actualEdges.push(`${modulePath} -> ${dependency}`);
      queue.push(dependency);
    } catch (error) {
      fail(error.message);
      break;
    }
  }

  const expectedImports = declared.get(modulePath).imports ?? [];
  if (!sameStrings(imports, expectedImports)) {
    fail(
      `import set changed for ${modulePath}; expected [${expectedImports.join(", ")}], ` +
      `found [${imports.join(", ")}]`,
    );
  }
}

if (process.exitCode !== 1) {
  if (!sameStrings(visited, declared.keys())) {
    fail("manifest modules do not equal the transitive import closure");
  }

  const expectedEdges = [];
  for (const module of declared.values()) {
    for (const dependency of module.imports ?? []) {
      expectedEdges.push(`${module.path} -> ${dependency}`);
    }
  }
  if (!sameStrings(actualEdges, expectedEdges)) {
    fail("manifest import edges do not match the checked source files");
  }

  const summary = manifest.observed_closure ?? {};
  if (
    summary.module_count !== visited.size ||
    summary.direct_import_edge_count !== actualEdges.length
  ) {
    fail("observed closure counters do not match the actual dependency graph");
  }
}

if (process.exitCode === 1) process.exit(1);
console.log(
  `REAPER_BOOTSTRAP_SUBSET_V1:PASS (${visited.size} modules, ${actualEdges.length} edges)`,
);
