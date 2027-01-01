import test from "node:test";
import assert from "node:assert/strict";
import { readFileSync } from "node:fs";

const catalog = JSON.parse(readFileSync("ecosystem/portfolio-providers.v1.json", "utf8"));
const addonRegistry = JSON.parse(readFileSync("addons/ecosystem/registry.v1.json", "utf8"));
const coreRegistry = JSON.parse(readFileSync("core/ecosystem_core.v1.json", "utf8"));
const legacyCatalog = JSON.parse(readFileSync("ecosystem/catalog.v1.json", "utf8"));
const nativeSource = readFileSync("src/ecosystem_provider.c", "utf8");
const publicProviderHeader = readFileSync("include/reaper/ecosystem_provider.h", "utf8");
const hostBridgeHeader = readFileSync("include/reaper/ecosystem_provider_host.h", "utf8");
const addonIndex = readFileSync("addons/ecosystem/index.rpr", "utf8");

const expected = [
  ["pytyliki", "Pytyliki"],
  ["oplague", "OPlague"],
  ["ventusample", "VentuSample"],
  ["dak", "DAK"],
  ["kaskad", "Kaskad"],
  ["sam", "SAM"],
  ["kungen", "Kungen"],
  ["potreby", "Potreby"],
  ["dind", "DIND"],
  ["noi", "Noi"],
  ["builder-upt", "Builder-UPT"],
  ["hope-you-rise", "HopeYouRise"]
];

test("portfolio inventory covers the Reaper host and all twelve peer repositories", () => {
  assert.equal(catalog.portfolio_repository_count, 13);
  assert.equal(catalog.peer_provider_count, 12);
  assert.equal(legacyCatalog.repository_count, 13);
  assert.equal(legacyCatalog.peer_provider_count, 12);
  assert.equal(legacyCatalog.runtime_provider_count, 0);
  assert.equal(catalog.providers.length, 12);
  assert.deepEqual(
    catalog.providers.map(provider => [provider.id, provider.repository.split("/")[1]]),
    expected
  );
});

test("every repository has one unique capability and fail-closed activation", () => {
  const ids = catalog.providers.map(provider => provider.id);
  const capabilities = catalog.providers.map(provider => provider.capability);
  assert.equal(new Set(ids).size, ids.length);
  assert.equal(new Set(capabilities).size, capabilities.length);

  for (const provider of catalog.providers) {
    assert.equal(provider.runtime_state, "not_registered");
    assert.equal(provider.maturity, "contract-only");
    assert.ok(Array.isArray(provider.required_effects));
    assert.ok(provider.exports.length > 0);
  }
});

test("the native core registry and Reaper language addon index include HopeYouRise", () => {
  assert.equal(addonRegistry.addon_count, 12);
  assert.ok(addonRegistry.addons.some(addon => addon.source_repo === "Ivan-VHS/HopeYouRise"));
  assert.equal(coreRegistry.subsystem_count, 12);
  assert.ok(coreRegistry.subsystems.some(item => item.source_repo === "Ivan-VHS/HopeYouRise"));
  assert.match(addonIndex, /hope_you_rise\/addon\.rpr/);
  assert.match(addonIndex, /EMBEDDED_ADDON_COUNT := 12/);
});

test("native registry maps the same twelve repositories in the same order", () => {
  const native = [...nativeSource.matchAll(/\{ "([^"]+)", "Ivan-VHS\/([^"]+)"/g)]
    .map(match => [match[1], match[2]]);
  assert.deepEqual(native, expected);
});

test("no provider receives implicit filesystem, process, network or device grants", () => {
  assert.deepEqual(catalog.activation_policy.default_effect_grants, []);
  assert.equal(catalog.activation_policy.unregistered_behavior, "provider_unavailable");
  assert.equal(catalog.activation_policy.native_provider_isolation,
    "in-process-trusted-code; this ABI is not a sandbox");
  assert.ok(catalog.promotion_gates.length >= 6);
});

test("peer provider ABI is independent from Reaper host-runtime headers", () => {
  assert.doesNotMatch(publicProviderHeader, /host_gateway\\.h|platform_runtime\\.h/);
  assert.match(hostBridgeHeader, /reaper\\/ecosystem_provider\\.h/);
  assert.match(hostBridgeHeader, /reaper\\/host_gateway\\.h/);
  assert.match(publicProviderHeader, /rpr_ecosystem_invoke\\(/);
  assert.match(hostBridgeHeader, /rpr_ecosystem_invoke_with_host_grant_v1\\(/);
});
