from __future__ import annotations

import unittest

from reaper.runtime import Interpreter


SOURCE = r'''
import "../stdlib/hope_you_rise.rpr" as core
import "../stdlib/hope_you_rise_pipeline.rpr" as hyr

make identity := core["hyr_matrix4_identity"]()
make scene := [
    hyr["HYRP_SCENE_SCHEMA"],
    7,
    [[0, 1], [1, 1]],
    [identity, identity],
    [100, 101],
    [200, 201],
    ["mesh", "sprite"],
    [0, 1]
]
assert(hyr["hyrp_scene_table_valid"](scene, 64), "SoA scene accepts aligned component columns")
make bad_scene := [
    hyr["HYRP_SCENE_SCHEMA"],
    7,
    [[1, 1], [0, 1]],
    [identity, identity],
    [100, 101],
    [200, 201],
    ["mesh", "sprite"],
    [0, 1]
]
assert(not hyr["hyrp_scene_table_valid"](bad_scene, 64), "scene slots must be in deterministic unique order")
make short_scene := [
    hyr["HYRP_SCENE_SCHEMA"], 7, [[0, 1]], [identity, identity],
    [100], [200], ["mesh"], [0]
]
assert(not hyr["hyrp_scene_table_valid"](short_scene, 64), "SoA columns must have identical lengths")

make active_pipeline := [
    hyr["HYRP_PIPELINE_SCHEMA"], "main-pbr", "webgpu",
    "aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa",
    "bbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbb",
    "reaper-shaderc-1", "provider-7", 4, 1,
    "cccccccccccccccccccccccccccccccccccccccccccccccccccccccccccccccc",
    "ready"
]
make candidate_pipeline := [
    hyr["HYRP_PIPELINE_SCHEMA"], "main-pbr", "webgpu",
    "dddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddd",
    "bbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbb",
    "reaper-shaderc-1", "provider-7", 4, 2,
    "cccccccccccccccccccccccccccccccccccccccccccccccccccccccccccccccc",
    "ready"
]
assert(hyr["hyrp_pipeline_valid"](active_pipeline), "pipeline descriptor is valid")
assert(hyr["hyrp_pipeline_usable"](active_pipeline, "webgpu", 4), "ready pipeline matches the active backend generation")
assert(not hyr["hyrp_pipeline_usable"](active_pipeline, "vulkan", 4), "pipeline cannot cross target APIs")
assert(not hyr["hyrp_pipeline_usable"](active_pipeline, "webgpu", 5), "pipeline cannot cross device generations")
assert(hyr["hyrp_pipeline_transition_valid"]("queued", "compiling"), "queued work can begin asynchronously")
assert(hyr["hyrp_pipeline_transition_valid"]("compiling", "ready"), "successful compilation can publish ready state")
assert(not hyr["hyrp_pipeline_transition_valid"]("queued", "ready"), "pipeline cannot skip compilation")
assert(hyr["hyrp_hot_reload_compatible"](active_pipeline, candidate_pipeline), "compatible ready candidate can replace active pipeline")
make bad_layout := [
    hyr["HYRP_PIPELINE_SCHEMA"], "main-pbr", "webgpu",
    "dddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddd",
    "eeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeee",
    "reaper-shaderc-1", "provider-7", 4, 2,
    "cccccccccccccccccccccccccccccccccccccccccccccccccccccccccccccccc",
    "ready"
]
assert(not hyr["hyrp_hot_reload_compatible"](active_pipeline, bad_layout), "hot reload rejects resource-layout changes")
assert(hyr["hyrp_pipeline_cache_key_matches"](active_pipeline, active_pipeline), "identical pipeline keys match")

make chunk_a := [
    hyr["HYRP_CHUNK_SCHEMA"], 10, 0, 128, 256, 16, 100, "basis-uastc",
    "aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa"
]
make chunk_b := [
    hyr["HYRP_CHUNK_SCHEMA"], 11, 128, 64, 128, 16, 90, "zstd",
    "bbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbb"
]
make package := [
    hyr["HYRP_PACKAGE_SCHEMA"], 77, 3,
    "cccccccccccccccccccccccccccccccccccccccccccccccccccccccccccccccc",
    192, 384, 2
]
assert(hyr["hyrp_chunk_valid"](chunk_a, 1000000), "asset chunk descriptor is valid")
assert(hyr["hyrp_package_valid"](package, [chunk_a, chunk_b], 8, 512, 1024), "manifest validates bounded, non-overlapping chunks")
make overlapping_chunk := [
    hyr["HYRP_CHUNK_SCHEMA"], 12, 64, 64, 128, 16, 80, "none",
    "dddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddd"
]
make overlapping_package := [
    hyr["HYRP_PACKAGE_SCHEMA"], 77, 3,
    "cccccccccccccccccccccccccccccccccccccccccccccccccccccccccccccccc",
    192, 384, 2
]
assert(not hyr["hyrp_package_valid"](overlapping_package, [chunk_a, overlapping_chunk], 8, 512, 1024), "overlapping package ranges are rejected")
assert(not hyr["hyrp_package_valid"](package, [chunk_a, chunk_b], 1, 512, 1024), "chunk count limit is enforced")
assert(not hyr["hyrp_package_valid"](package, [chunk_a, chunk_b], 8, 128, 1024), "stored-byte budget is enforced")

make request_a := [hyr["HYRP_STREAM_REQUEST_SCHEMA"], 1, 3, 10, 100, 40, 128]
make request_b := [hyr["HYRP_STREAM_REQUEST_SCHEMA"], 2, 3, 11, 100, 40, 64]
make request_c := [hyr["HYRP_STREAM_REQUEST_SCHEMA"], 3, 3, 12, 90, 30, 32]
assert(hyr["hyrp_stream_batch_valid"]([request_a, request_b, request_c], 3, 20, 256), "stream requests follow deterministic priority/deadline/id order")
assert(not hyr["hyrp_stream_batch_valid"]([request_b, request_a], 3, 20, 256), "stream batch rejects unstable tie ordering")
assert(not hyr["hyrp_stream_batch_valid"]([request_a, request_b], 3, 20, 100), "stream batch rejects transfer-budget overflow")

make splat := [
    hyr["HYRP_GAUSSIAN_SCHEMA"], 500, 50000, "KHR_gaussian_splatting",
    "spz-2-experimental", "right-handed-y-up", 3
]
assert(hyr["hyrp_gaussian_splat_valid"](splat), "Gaussian splat asset uses the glTF extension contract")
assert(not hyr["hyrp_gaussian_splat_valid"]([
    hyr["HYRP_GAUSSIAN_SCHEMA"], 500, 50000, "vendor-private",
    "none", "right-handed-y-up", 3
]), "unknown splat formats fail closed")

make neural_pass := [
    hyr["HYRP_NEURAL_PASS_SCHEMA"], "temporal-upscale",
    "aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa",
    "temporal-upscale", 1280, 720, 1920, 1080, true, true,
    "deterministic", 1, "spatial-upscale"
]
assert(hyr["hyrp_neural_pass_valid"](neural_pass), "local neural pass descriptor is valid")
assert(hyr["hyrp_neural_pass_replay_safe"](neural_pass), "deterministic local model can participate in replay")
make variable_neural_pass := [
    hyr["HYRP_NEURAL_PASS_SCHEMA"], "temporal-upscale",
    "aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa",
    "temporal-upscale", 1280, 720, 1920, 1080, true, false,
    "best-effort", 1, "spatial-upscale"
]
assert(hyr["hyrp_neural_pass_valid"](variable_neural_pass), "best-effort neural pass remains an optional visual effect")
assert(not hyr["hyrp_neural_pass_replay_safe"](variable_neural_pass), "non-deterministic neural output is excluded from deterministic replay")
make remote_neural_pass := [
    hyr["HYRP_NEURAL_PASS_SCHEMA"], "remote-upscale",
    "aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa",
    "spatial-upscale", 640, 360, 1280, 720, false, true,
    "deterministic", 1, "native-resolution"
]
assert(not hyr["hyrp_neural_pass_valid"](remote_neural_pass), "remote model execution is denied by the local-only default")

emit "HOPE_YOU_RISE_PIPELINE_V1:PASS"
'''


class HopeYouRisePipelineTests(unittest.TestCase):
    def _run(self, engine: str) -> list[str]:
        output: list[str] = []
        result = Interpreter(output=output.append).run(
            SOURCE,
            "tests/hope_you_rise_pipeline.rpr",
            engine=engine,
        )
        self.assertIsNone(result)
        return output

    def test_treewalk_and_vm_match_pipeline_contract(self) -> None:
        treewalk = self._run("treewalk")
        vm = self._run("vm")
        self.assertEqual(treewalk, ["HOPE_YOU_RISE_PIPELINE_V1:PASS"])
        self.assertEqual(vm, treewalk)


if __name__ == "__main__":
    unittest.main()
