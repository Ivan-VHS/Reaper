import { readFileSync } from "node:fs";
import { fileURLToPath } from "node:url";
import { dirname, resolve } from "node:path";

const root = resolve(dirname(fileURLToPath(import.meta.url)), "..");
const contract = JSON.parse(readFileSync(resolve(root, "language/reaper-required-runtime-formats.v1.json"), "utf8"));
const fabric = JSON.parse(readFileSync(resolve(root, "polyglot.fabric.json"), "utf8"));

const required = [".ptl", ".opl", ".ka", ".gdr", ".most"];
const failures = [];
const fail = (message) => failures.push(message);

if (contract.schema !== "ivhs.reaper.required-runtime-formats.v1") fail("unsupported contract schema");
if (contract.authority !== "Reaper" || contract.mandatory !== true) fail("Reaper must remain the mandatory authority");
if (contract.policy?.unknown_extension !== "reject") fail("unknown extensions must fail closed");
if (contract.policy?.implicit_fallback !== "forbidden") fail("implicit fallback must be forbidden");
if (contract.policy?.argv_array_dispatch !== "required") fail("adapter dispatch must use an argv array");
const entries = new Map((contract.formats ?? []).map((item) => [item.extension, item]));
for (const extension of required) {
  const item = entries.get(extension);
  if (!item) { fail(`missing required format: ${extension}`); continue; }
  if (!item.adapter || !item.language || !item.semantic_owner) fail(`incomplete adapter identity: ${extension}`);
  if (fabric.discovery?.extensions?.[extension] !== item.adapter) fail(`fabric extension route mismatch: ${extension}`);\n  const runtime = fabric.runtimes?.[item.adapter];\n  if (!Array.isArray(runtime?.command) || runtime.command.length === 0) fail(`missing required runtime command: ${extension}`);\n  if (JSON.stringify(runtime.command) !== JSON.stringify(item.check)) fail(`contract/runtime command mismatch: ${extension}`);
  if (!Array.isArray(item.check) || item.check.length === 0) fail(`missing check command: ${extension}`);
  if (item.check.some((part) => typeof part !== "string" || part.length === 0)) fail(`invalid argv entry: ${extension}`);
}
for (const extension of entries.keys()) {
  if (!required.includes(extension)) fail(`unexpected required-format entry: ${extension}`);
}
if (contract.release_readiness?.production_ready !== false) fail("release readiness must remain blocked until all adapter gates pass");
for (const item of contract.formats ?? []) {
  if (item.status === "implemented" && !item.execution) fail(`implemented format lacks execution model: ${item.extension}`);
  if (item.status !== "implemented" && item.execution === "Reaper interpreter/VM") fail(`partial format cannot claim full Reaper execution: ${item.extension}`);
}
if (failures.length) {
  for (const failure of failures) process.stderr.write(`RUNTIME-FORMAT-E001: ${failure}\n`);
  process.exitCode = 1;
} else {
  process.stdout.write("Reaper required runtime formats: 5 routes verified; fail-closed policy OK; production gate remains explicit.\n");
}
