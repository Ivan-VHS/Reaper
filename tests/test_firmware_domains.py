from __future__ import annotations

import unittest
from pathlib import Path

from reaper.runtime import Interpreter


class ReaperFirmwareDomainRegistryTests(unittest.TestCase):
    def test_registry_is_complete_ordered_and_dependency_valid(self) -> None:
        root = Path(__file__).resolve().parents[1]
        registry = (root / "backend" / "firmware_domains.rpr").read_text(
            encoding="utf-8"
        )
        checks = """
assert(firmware_domain_validate(), "firmware domain registry is invalid")
assert(size(firmware_domain_catalog()) == 15, "firmware domain count changed")
assert(size(unique(firmware_domain_ids())) == 15, "firmware domain IDs are not unique")
assert(size(unique(firmware_domain_modules())) == 15, "firmware modules are not unique")
assert(size(firmware_domain_order()) == 15, "firmware dependency graph is cyclic")
make flash := firmware_domain_find("firmware.flash")
assert(flash != nothing, "flash domain is missing")
assert(flash[5] == "platform-host", "flash mechanism owner changed")
make orchestrator := firmware_domain_find("firmware.flow")
assert(orchestrator != nothing, "firmware flow domain is missing")
assert(orchestrator[4] == "reaper", "Reaper must own firmware orchestration")
emit "FIRMWARE_DOMAINS_OK"
"""
        output: list[str] = []
        Interpreter(output=output.append).run(
            registry + "\n" + checks,
            str(root / "backend" / "firmware_domains.rpr"),
        )
        self.assertEqual(output[-1], "FIRMWARE_DOMAINS_OK")


if __name__ == "__main__":
    unittest.main()
