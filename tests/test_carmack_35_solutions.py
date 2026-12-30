from __future__ import annotations

import unittest

from reaper.runtime import Interpreter


SOURCE = '''import "../backend/carmack_35_solutions.rpr" as carmack

make rows := carmack["carmack35_catalog"]()
assert(carmack["carmack35_validate"](rows), "the catalogue has 35 unique, well-formed records")
assert(size(rows) == 35, "the catalogue contains exactly 35 records")
assert(size(carmack["carmack35_by_profile"](rows, "networked-only")) == 6, "network patterns are isolated")
assert(size(carmack["carmack35_by_profile"](rows, "vr-only")) == 2, "VR patterns are isolated")
assert(size(carmack["carmack35_by_status"](rows, "implemented-c17")) == 1, "one native span primitive is implemented")
assert(size(carmack["carmack35_by_status"](rows, "legacy-do-not-adopt")) == 1, "self-modifying code is explicitly legacy-only")

make span := carmack["carmack35_find"](rows, "C35-07")
assert(span[1] == "span-buffering", "span buffering has a stable catalogue identity")
make unsafe := carmack["carmack35_find"](rows, "self-modifying-assembly")
assert(unsafe[7] == "legacy-do-not-adopt", "self-modifying assembly is not recommended")

make reference_chain := carmack["carmack35_reference_chain"]()
make offline_chain := carmack["carmack35_offline_chain"]()
assert(carmack["carmack35_chain_valid"](rows, reference_chain), "the supplied reference chain is preserved")
assert(carmack["carmack35_offline_chain_valid"](rows, offline_chain), "the offline chain excludes network and VR stages")
assert(not carmack["carmack35_offline_chain_valid"](rows, ["C35-19"]), "client prediction is invalid for offline-only use")
assert(not carmack["carmack35_offline_chain_valid"](rows, ["C35-31"]), "timewarp requires a VR host")
assert(not carmack["carmack35_chain_valid"](rows, ["C35-01", "C35-01"]), "duplicate stages are rejected")
assert(not carmack["carmack35_chain_valid"](rows, ["C35-99"]), "unknown stages are rejected")

emit "CARMACK_35_REAPER_POLICY:PASS"
'''


class Carmack35ReaperTests(unittest.TestCase):
    def _run(self, engine: str) -> list[str]:
        output: list[str] = []
        result = Interpreter(output=output.append).run(
            SOURCE,
            "tests/carmack_35_solutions.rpr",
            engine=engine,
        )
        self.assertIsNone(result)
        return output

    def test_treewalk_and_vm_validate_catalogue_and_profile_boundaries(self) -> None:
        treewalk = self._run("treewalk")
        vm = self._run("vm")
        self.assertEqual(treewalk, ["CARMACK_35_REAPER_POLICY:PASS"])
        self.assertEqual(vm, treewalk)


if __name__ == "__main__":
    unittest.main()
