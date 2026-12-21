from __future__ import annotations

import unittest

from reaper.runtime import Interpreter


SOURCE = r'''
import "../stdlib/hope_you_rise_pipeline.rpr" as pipeline
import "../stdlib/hope_you_rise_delivery.rpr" as delivery

make web_target := [
    delivery["HYRD_TARGET_SCHEMA"], "web-demo", "browser", "wasm32",
    "webgpu", "wasm", true, 10485760
]
make desktop_target := [
    delivery["HYRD_TARGET_SCHEMA"], "desktop-release", "desktop", "x86_64",
    "vulkan", "native", true, 268435456
]
assert(delivery["hyrd_target_valid"](web_target), "browser wasm target is valid")
assert(delivery["hyrd_target_valid"](desktop_target), "desktop native target is valid")
assert(not delivery["hyrd_target_valid"]([
    delivery["HYRD_TARGET_SCHEMA"], "broken", "browser", "x86_64",
    "vulkan", "native", true, 10485760
]), "browser target cannot masquerade as a native binary")

make base_pack := [
    delivery["HYRD_FEATURE_SCHEMA"], "base-runtime", "runtime", [],
    512000, "aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa", "static"
]
make codec_pack := [
    delivery["HYRD_FEATURE_SCHEMA"], "basis-codec", "codec", ["base-runtime"],
    128000, "bbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbb", "static"
]
make splat_pack := [
    delivery["HYRD_FEATURE_SCHEMA"], "gaussian-splat", "gaussian-splat", ["base-runtime"],
    900000, "cccccccccccccccccccccccccccccccccccccccccccccccccccccccccccccccc", "dynamic"
]
make editor_pack := [
    delivery["HYRD_FEATURE_SCHEMA"], "editor-tools", "editor", ["base-runtime"],
    700000, "dddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddd", "dynamic"
]
make packs := [base_pack, codec_pack, splat_pack, editor_pack]
assert(delivery["hyrd_feature_set_valid"](packs, ["base-runtime"], 8, 2000000), "unused optional feature packs are not linked")
assert(delivery["hyrd_feature_set_valid"](packs, ["base-runtime", "basis-codec"], 8, 2000000), "dependency-complete feature selection is valid")
assert(not delivery["hyrd_feature_set_valid"](packs, ["basis-codec"], 8, 2000000), "selected packs must include dependencies")
assert(not delivery["hyrd_feature_set_valid"](packs, ["base-runtime", "base-runtime"], 8, 2000000), "duplicate feature IDs are rejected")
assert(not delivery["hyrd_feature_set_valid"](packs, ["base-runtime", "gaussian-splat"], 8, 600000), "selected pack budget is enforced")

make bundle := [
    delivery["HYRD_BUNDLE_SCHEMA"], "build-001", web_target, packs,
    ["base-runtime", "basis-codec"], 1800000, 3000000,
    "eeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeee",
    5440000,
    "ffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffff",
    true, "stripped-release", "a1b2c3d"
]
assert(delivery["hyrd_bundle_valid"](bundle, 10000000, 8), "minimal offline release manifest is valid")
assert(not delivery["hyrd_bundle_valid"]([
    delivery["HYRD_BUNDLE_SCHEMA"], "build-002", web_target, packs,
    ["base-runtime"], 1800000, 3000000,
    "eeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeee",
    5440000,
    "ffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffff",
    false, "stripped-release", "a1b2c3d"
], 10000000, 8), "release packages cannot introduce a network runtime")
assert(not delivery["hyrd_bundle_valid"](bundle, 1000000, 8), "external release budget is enforced")

make seed := [
    delivery["HYRD_WORLD_SEED_SCHEMA"], 12345, "worldgen-r3",
    "aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa"
]
assert(delivery["hyrd_world_seed_valid"](seed), "world seed pins the generator revision and rules digest")
make rng_a := delivery["hyrd_lcg_next"](12345, 100)
make rng_b := delivery["hyrd_lcg_next"](12345, 100)
assert(rng_a == rng_b, "same seed and bound produce the same output")
assert(rng_a[0] == "OK", "bounded RNG returns a tagged result")
assert(rng_a[1][1] >= 0 and rng_a[1][1] < 100, "bounded RNG stays within the caller limit")
assert(delivery["hyrd_lcg_next"](12345, 0)[0] == "ERR", "zero RNG bounds fail closed")

make replay_header := [
    delivery["HYRD_REPLAY_HEADER_SCHEMA"], 17,
    "aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa",
    "sim-fixed-q16-v1", 60, 12345,
    "bbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbb",
    3,
    "cccccccccccccccccccccccccccccccccccccccccccccccccccccccccccccccc"
]
make record_1 := [
    delivery["HYRD_REPLAY_RECORD_SCHEMA"], 1, 10, "key", 32, 1,
    "dddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddd"
]
make record_2 := [
    delivery["HYRD_REPLAY_RECORD_SCHEMA"], 2, 10, "axis", 4, -1200,
    "eeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeee"
]
make record_3 := [
    delivery["HYRD_REPLAY_RECORD_SCHEMA"], 3, 14, "button", 1, 0,
    "ffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffff"
]
assert(delivery["hyrd_replay_journal_valid"](replay_header, [record_1, record_2, record_3], 100, 20), "contiguous replay records with monotonic ticks are valid")
assert(not delivery["hyrd_replay_journal_valid"](replay_header, [record_1, record_3, record_2], 100, 20), "sequence and tick regressions are rejected")
assert(not delivery["hyrd_replay_journal_valid"](replay_header, [record_1, record_2], 100, 20), "header record count must match journal length")
assert(not delivery["hyrd_replay_journal_valid"](replay_header, [record_1, record_2, record_3], 100, 2), "maximum replay tick span is enforced")

make analytics_adapter := [
    delivery["HYRD_INTEGRATION_SCHEMA"], "local-analytics", "analytics",
    "adapter-v1", "consent-gated", true, 65536, 24, "anonymous-aggregate"
]
make payment_adapter := [
    delivery["HYRD_INTEGRATION_SCHEMA"], "store-checkout", "payments",
    "adapter-v1", "user-initiated", true, 0, 0, "transaction-token"
]
assert(delivery["hyrd_integration_valid"](analytics_adapter, 1048576), "analytics is optional, consent-gated and data-minimal")
assert(delivery["hyrd_integration_valid"](payment_adapter, 1048576), "payments require explicit user-initiated flow and token-only records")
assert(not delivery["hyrd_integration_valid"]([
    delivery["HYRD_INTEGRATION_SCHEMA"], "silent-analytics", "analytics",
    "adapter-v1", "consent-gated", false, 0, 24, "anonymous-aggregate"
], 1048576), "external integrations require explicit consent")
assert(not delivery["hyrd_integration_valid"]([
    delivery["HYRD_INTEGRATION_SCHEMA"], "automatic-checkout", "payments",
    "adapter-v1", "consent-gated", true, 0, 0, "transaction-token"
], 1048576), "payments must be user initiated")
assert(not delivery["hyrd_integration_valid"]([
    delivery["HYRD_INTEGRATION_SCHEMA"], "analytics-buffer", "analytics",
    "adapter-v1", "disabled", true, 1024, 24, "anonymous-aggregate"
], 1048576), "disabled integrations cannot retain outbound buffers")

emit "HOPE_YOU_RISE_DELIVERY_V1:PASS"
'''


class HopeYouRiseDeliveryTests(unittest.TestCase):
    def _run(self, engine: str) -> list[str]:
        output: list[str] = []
        result = Interpreter(output=output.append).run(
            SOURCE,
            "tests/hope_you_rise_delivery.rpr",
            engine=engine,
        )
        self.assertIsNone(result)
        return output

    def test_treewalk_and_vm_match_release_rng_and_replay_contracts(self) -> None:
        treewalk = self._run("treewalk")
        vm = self._run("vm")
        self.assertEqual(treewalk, ["HOPE_YOU_RISE_DELIVERY_V1:PASS"])
        self.assertEqual(vm, treewalk)


if __name__ == "__main__":
    unittest.main()
