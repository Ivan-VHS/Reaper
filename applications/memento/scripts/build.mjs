import { cpSync, existsSync, mkdirSync, readdirSync, readFileSync, rmSync, statSync, writeFileSync } from "node:fs";
import { dirname, join, resolve } from "node:path";
import { fileURLToPath } from "node:url";

const root = resolve(dirname(fileURLToPath(import.meta.url)), "..");
const output = join(root, "dist");
const version = JSON.parse(readFileSync(join(root, "version.json"), "utf8"));
const required = ["index.html", "styles.css", "styles-part-2.css", "styles-part-3.css", "styles-part-4.css", "app.js", "policy.js", "policy.rpr", "policy-vectors.v1.json", "sw.js", "manifest.webmanifest", "assets/memento-mark.svg"];
const supporting = ["README.md", "VERIFICATION.md", "BUILDINFO.md", "application.contract.json", "version.json"];

for (const path of [...required, ...supporting]) {
  if (!existsSync(join(root, path)) || !statSync(join(root, path)).isFile()) {
    throw new Error(`Required MEMENTO build input is missing: ${path}`);
  }
}

if (!/^MEMENTO-REL-1\.0\.0-FINAL$/.test(version.release_code) || !/^MEMENTO-BLD-20261205\.001$/.test(version.build_code)) {
  throw new Error("MEMENTO release/build identifiers do not match the release manifest.");
}

rmSync(output, { recursive: true, force: true });
mkdirSync(output, { recursive: true });
for (const path of [...required, ...supporting]) cpSync(join(root, path), join(output, path), { recursive: true });
const screenshotsDir = join(root, "screenshots");
if (!existsSync(screenshotsDir) || !statSync(screenshotsDir).isDirectory()) {
  throw new Error("Required MEMENTO screenshot evidence directory is missing.");
}
cpSync(screenshotsDir, join(output, "screenshots"), { recursive: true });

const buildInfo = {
  product: version.product,
  release: version.release,
  release_code: version.release_code,
  build_code: version.build_code,
  policy_contract: version.policy_contract,
  build_date: version.build_date,
  distribution: version.distribution,
  source: "applications/memento",
  screenshot_evidence: "screenshots/",
  package_scope: "PWA browser shell; not a native DAK application",
};
writeFileSync(join(output, "build-info.json"), `${JSON.stringify(buildInfo, null, 2)}\n`);
writeFileSync(join(output, "BUILDINFO.md"), [
  `# ${version.product} build ${version.release}`,
  "",
  `- Release: \`${version.release_code}\``,
  `- Build: \`${version.build_code}\``,
  `- Reaper policy: \`${version.policy_contract}\``,
  `- Date: ${version.build_date}`,
  `- Distribution: ${version.distribution}`,
  "",
  "This package contains the installable PWA shell, its Reaper policy source, shared policy vectors, documentation and captured UI evidence.",
  "This is not a native DAK desktop/mobile package and does not include a push delivery service.",
].join("\n") + "\n");

const index = readFileSync(join(output, "index.html"), "utf8");
if (!index.includes("rel=\"manifest\"") || !index.includes("type=\"module\" src=\"app.js\"") || !index.includes("id=\"note-first-step\"") || !index.includes("id=\"note-after\" multiple") || !index.includes("id=\"waiting-field\"")) {
  throw new Error("MEMENTO build integrity check failed: app shell references are incomplete.");
}
const policy = readFileSync(join(output, "policy.rpr"), "utf8");
if (!policy.includes("craft evaluate_memento") || !policy.includes("yield [\"friction\", \"replan\", 0]") || !policy.includes("follow_up_due")) {
  throw new Error("MEMENTO Reaper policy is missing the deferral-reframe contract.");
}
const screenshotFiles = readdirSync(join(output, "screenshots")).filter((name) => /\.(?:png|webp)$/.test(name)).length;
const files = required.length + supporting.length + screenshotFiles + 2;
console.log(`MEMENTO_BUILD:PASS ${version.build_code}`);
console.log(`MEMENTO_RELEASE:${version.release_code}`);
console.log(`MEMENTO_BUILD_FILES:${files}`);
console.log(`MEMENTO_SCREENSHOTS:${screenshotFiles}`);
console.log(`MEMENTO_OUTPUT:${output}`);
