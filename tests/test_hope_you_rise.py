from __future__ import annotations

import unittest

from reaper.runtime import Interpreter


SOURCE = r'''
import "../stdlib/hope_you_rise.rpr" as hyr

make origin := hyr["hyr_vec3_make"](0.0, 0.0, 0.0)
make right := hyr["hyr_vec3_make"](1.0, 0.0, 0.0)
make up := hyr["hyr_vec3_make"](0.0, 1.0, 0.0)
make forward := hyr["hyr_vec3_make"](0.0, 0.0, 1.0)
make one := hyr["hyr_vec3_make"](1.0, 2.0, 3.0)
make two := hyr["hyr_vec3_make"](4.0, 5.0, 6.0)

assert(hyr["HYR_ENGINE_NAME"] == "HopeYouRise", "engine name is canonical")
assert(hyr["hyr_engine_contract_valid"](), "engine manifest and defaults are valid")
assert(origin[0] == "OK" and right[0] == "OK" and up[0] == "OK" and forward[0] == "OK", "vectors are created")

make added := hyr["hyr_vec3_add"](one[1], two[1])
make difference := hyr["hyr_vec3_subtract"](two[1], one[1])
make scaled := hyr["hyr_vec3_scale"](one[1], 2.0)
make dotted := hyr["hyr_vec3_dot"](one[1], two[1])
make crossed := hyr["hyr_vec3_cross"](one[1], two[1])
assert(added[1][1] == 5.0 and added[1][2] == 7.0 and added[1][3] == 9.0, "vector addition works")
assert(difference[1][1] == 3.0 and difference[1][2] == 3.0 and difference[1][3] == 3.0, "vector subtraction works")
assert(scaled[1][1] == 2.0 and scaled[1][2] == 4.0 and scaled[1][3] == 6.0, "vector scale works")
assert(dotted[1] == 32.0, "dot product works")
assert(crossed[1][1] == -3.0 and crossed[1][2] == 6.0 and crossed[1][3] == -3.0, "cross product works")
assert(not hyr["hyr_vec3_valid"]([hyr["HYR_VECTOR3_SCHEMA"], true, 0, 0]), "boolean is not a vector component")
assert(hyr["hyr_vec3_make"](1000001.0, 0.0, 0.0)[0] == "ERR", "vector range is bounded")
make max_vector := hyr["hyr_vec3_make"](1000000.0, 0.0, 0.0)
assert(hyr["hyr_vec3_add"](max_vector[1], max_vector[1])[0] == "ERR", "vector arithmetic rejects range overflow")

make identity := hyr["hyr_matrix4_identity"]()
make matrix_product := hyr["hyr_matrix4_multiply"](identity, identity)
make transformed := hyr["hyr_matrix4_transform_point"](identity, one[1])
make translated_matrix := [hyr["HYR_MATRIX4_SCHEMA"], 1.0, 0.0, 0.0, 10.0, 0.0, 1.0, 0.0, 0.0, 0.0, 0.0, 1.0, 0.0, 0.0, 0.0, 0.0, 1.0]
make translated_point := hyr["hyr_matrix4_transform_point"](translated_matrix, one[1])
assert(hyr["hyr_matrix4_valid"](identity), "identity matrix is valid")
assert(matrix_product[0] == "OK" and matrix_product[1] == identity, "matrix multiplication works")
make large_matrix := [hyr["HYR_MATRIX4_SCHEMA"], 1000000.0, 0.0, 0.0, 0.0, 0.0, 1000000.0, 0.0, 0.0, 0.0, 0.0, 1000000.0, 0.0, 0.0, 0.0, 0.0, 1000000.0]
assert(hyr["hyr_matrix4_multiply"](large_matrix, large_matrix)[0] == "ERR", "matrix multiplication rejects range overflow")
assert(transformed[0] == "OK" and transformed[1][1] == 1.0 and transformed[1][2] == 2.0 and transformed[1][3] == 3.0, "identity transforms a point")
assert(translated_point[0] == "OK" and translated_point[1][1] == 11.0 and translated_point[1][2] == 2.0 and translated_point[1][3] == 3.0, "matrix translation transforms a point")

make view := hyr["hyr_view_matrix"](right[1], up[1], forward[1], origin[1])
make perspective := hyr["hyr_perspective_projection"](1.0, 16.0 / 9.0, 0.1, 1000.0)
make orthographic := hyr["hyr_orthographic_projection"](-10.0, 10.0, -5.0, 5.0, 0.1, 100.0)
assert(view[0] == "OK" and hyr["hyr_matrix4_valid"](view[1]), "orthonormal camera basis creates a view matrix")
assert(perspective[0] == "OK" and hyr["hyr_matrix4_valid"](perspective[1]), "perspective projection is valid")
assert(orthographic[0] == "OK" and hyr["hyr_matrix4_valid"](orthographic[1]), "orthographic projection is valid")
assert(hyr["hyr_view_matrix"](right[1], right[1], forward[1], origin[1])[0] == "ERR", "non-orthogonal camera basis is rejected")
assert(hyr["hyr_perspective_projection"](1.0, 1.0, 10.0, 1.0)[0] == "ERR", "reversed clipping planes are rejected")

make viewport := hyr["hyr_viewport_make"](0, 0, 1280, 720, 1280, 720)
assert(viewport[0] == "OK" and hyr["hyr_viewport_valid"](viewport[1]), "viewport is bounded")
assert(hyr["hyr_viewport_make"](1200, 0, 200, 720, 1280, 720)[0] == "ERR", "viewport cannot escape its render target")
make camera := hyr["hyr_camera_make"](view[1], perspective[1], viewport[1], 0.1, 1000.0)
assert(camera[0] == "OK" and hyr["hyr_camera_valid"](camera[1]), "camera descriptor is valid")

make bounds_a := hyr["hyr_bounds3_make"](origin[1], one[1])
make bounds_center := hyr["hyr_vec3_make"](1.5, 2.5, 3.5)
make bounds_b := hyr["hyr_bounds3_make"](bounds_center[1], one[1])
make overlap := hyr["hyr_bounds3_intersects"](bounds_a[1], bounds_b[1])
assert(overlap[0] == "OK" and overlap[1], "overlapping axis-aligned bounds intersect")
assert(hyr["hyr_bounds3_make"](origin[1], hyr["hyr_vec3_make"](-1.0, 1.0, 1.0)[1])[0] == "ERR", "negative bounds extents are rejected")

make mesh := [hyr["HYR_MESH_SCHEMA"], 100, 24, 36, 1, bounds_a[1]]
make texture := [hyr["HYR_TEXTURE_SCHEMA"], 200, 1024, 1024, 11, "rgba8-unorm"]
make material := [hyr["HYR_MATERIAL_SCHEMA"], 300, 4294967295, 250, 750, 200, 0, "opaque"]
assert(hyr["hyr_mesh_valid"](mesh), "mesh descriptor is valid")
assert(hyr["hyr_texture_valid"](texture), "texture descriptor is valid")
assert(hyr["hyr_material_valid"](material), "PBR material descriptor is valid")
assert(not hyr["hyr_texture_valid"]([hyr["HYR_TEXTURE_SCHEMA"], 200, 1024, 1024, 11, "unknown"]), "unknown texture format is rejected")
assert(not hyr["hyr_material_valid"]([hyr["HYR_MATERIAL_SCHEMA"], 300, 4294967295, 1001, 750, 200, 0, "opaque"]), "PBR channels are bounded")

make profile := hyr["hyr_default_profile"]()
make handle := [5, 2]
make draw := [
    hyr["HYR_DRAW_SCHEMA"], 41, 1, 0, handle, 100, 300, identity, 0, 0
]
make batch := [draw]
assert(hyr["hyr_profile_valid"](profile), "default engine profile is valid")
assert(hyr["hyr_entity_handle_valid"](handle, profile[4]), "generation-qualified entity handle is valid")
assert(hyr["hyr_draw_command_valid"](draw, 41, profile[4]), "draw packet is valid")
assert(hyr["hyr_render_batch_valid"](batch, 41, 0, 0, profile[4], profile[5]), "ordered render batch is valid")
assert(not hyr["hyr_render_batch_valid"]([], 0, 0, 0, profile[4], profile[5]), "empty batch still validates world identity")
assert(not hyr["hyr_draw_command_valid"](draw, 42, profile[4]), "cross-world draw packet is rejected")
assert(not hyr["hyr_render_batch_valid"]([draw, draw], 41, 0, 0, profile[4], profile[5]), "duplicate sequence is rejected")
make frame := [hyr["HYR_FRAME_SCHEMA"], 1, 41, 16666667, viewport[1], batch]
assert(hyr["hyr_frame_valid"](frame, profile, 0, 0), "bounded frame packet is valid")
assert(not hyr["hyr_frame_valid"]([hyr["HYR_FRAME_SCHEMA"], 1, 41, 250000001, viewport[1], batch], profile, 0, 0), "oversized frame delta is rejected")
assert(hyr["hyr_frame_admissible"](profile, 16666667, 0), "normal frame is admissible")
assert(not hyr["hyr_frame_admissible"](profile, 250000001, 0), "oversized frame is not admissible")
assert(hyr["hyr_world_generation_advance"](41, 42), "world generation advances monotonically")
assert(not hyr["hyr_world_generation_advance"](41, 41), "world generation cannot be reused")

emit "HOPE_YOU_RISE_V1:PASS"
'''


class HopeYouRiseEngineTests(unittest.TestCase):
    def _run(self, engine: str) -> list[str]:
        output: list[str] = []
        result = Interpreter(output=output.append).run(
            SOURCE,
            "tests/hope_you_rise.rpr",
            engine=engine,
        )
        self.assertIsNone(result)
        return output

    def test_treewalk_and_vm_match_graphics_core_contract(self) -> None:
        treewalk = self._run("treewalk")
        vm = self._run("vm")
        self.assertEqual(treewalk, ["HOPE_YOU_RISE_V1:PASS"])
        self.assertEqual(vm, treewalk)


if __name__ == "__main__":
    unittest.main()
