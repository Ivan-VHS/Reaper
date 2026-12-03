from __future__ import annotations

import importlib
import dataclasses
import importlib.machinery
import sys
import types
import unittest
from pathlib import Path


def run_reference_runtime(root: Path, source: str, output: list[str]) -> None:
    # Load the reference runtime as a package submodule without executing the
    # broad reaper.__init__ facade. The latter currently exports an unrelated
    # CLife symbol that is absent from reaper.clife on the upstream base.
    previous = {
        name: module
        for name, module in tuple(sys.modules.items())
        if name == "reaper" or name.startswith("reaper.")
    }
    for name in previous:
        sys.modules.pop(name, None)

    package = types.ModuleType("reaper")
    package_loader = importlib.machinery.SourceFileLoader(
        "reaper", str(root / "reaper" / "__init__.py")
    )
    package_spec = importlib.util.spec_from_loader(
        "reaper", package_loader, is_package=True
    )
    package.__spec__ = package_spec
    package.__loader__ = package_loader
    package.__file__ = str(root / "reaper" / "__init__.py")
    package.__path__ = package_spec.submodule_search_locations
    package.__package__ = "reaper"
    sys.modules["reaper"] = package
    try:
        runtime_spec = importlib.util.spec_from_file_location(
            "reaper.runtime", root / "reaper" / "runtime.py"
        )
        if runtime_spec is None or runtime_spec.loader is None:
            raise RuntimeError("cannot construct the Reaper reference-runtime loader")
        runtime = importlib.util.module_from_spec(runtime_spec)
        # The current upstream runtime.py references dataclasses.field but
        # imports only dataclass. Keep this compatibility shim test-local.
        runtime.field = dataclasses.field
        sys.modules["reaper.runtime"] = runtime
        runtime_spec.loader.exec_module(runtime)
        runtime.Interpreter(output=output.append, max_steps=250_000).run(
            source,
            "hardware_workspace_conformance.rpr",
        )
    finally:
        for name in tuple(sys.modules):
            if name == "reaper" or name.startswith("reaper."):
                sys.modules.pop(name, None)
        sys.modules.update(previous)


class HardwareWorkspaceContractTests(unittest.TestCase):
    def test_reaper_native_contract_suite(self) -> None:
        root = Path(__file__).resolve().parents[1]
        module = (root / "selfhost" / "hardware_workspace.rpr").read_text(encoding="utf-8")
        fixtures = (root / "tests" / "hardware_workspace_conformance.rpr").read_text(encoding="utf-8")
        output: list[str] = []
        run_reference_runtime(root, module + "\n\n" + fixtures, output)
        self.assertEqual(output, ["REAPER_HARDWARE_WORKSPACE_V1_OK"])


if __name__ == "__main__":
    unittest.main()
