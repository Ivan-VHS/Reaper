from __future__ import annotations

from pathlib import Path
import unittest

from reaper import Interpreter


ROOT = Path(__file__).resolve().parents[1]
RUNNER = ROOT / "tests" / "_record_forms_runner.rpr"


def run_reaper(expressions: list[str]) -> list[str]:
    output: list[str] = []
    source = (
        'import "../stdlib/record_forms.rpr" as forms\n'
        + "\n".join(f"emit {expression}" for expression in expressions)
        + "\n"
    )
    Interpreter(output=output.append).run(source, filename=str(RUNNER))
    return output


VALID = [
    'forms["record_form_valid"](forms["ribbon_make"]("logical", 2, [[1, "ui", "open", {}], [2, "ui", "close", {}]]))',
    'forms["record_form_valid"](forms["braid_make"]("barrier", [{"id": "cpu", "steps": [[1, "decode", {}], [2, "execute", {}]]}, {"id": "gpu", "steps": [[1, "upload", {}], [2, "draw", {}]]}]))',
    'forms["record_form_valid"](forms["constellation_make"]([{"id": "source", "role": "input"}, {"id": "sink", "role": "output"}], [["source", "sink", "feeds"]], true))',
    'forms["record_form_valid"](forms["lattice_make"](4, 3, [[0, 0, "A", 1], [3, 2, "B", 0.5]]))',
    'forms["record_form_valid"](forms["ledger_make"]("USD", ["cash", "revenue"], [["post-1", "cash", "revenue", 125, "sale"]]))',
    'forms["record_form_valid"](forms["delta_make"](7, [["set", ["user", "name"], "Ada", 7], ["drop", ["user", "temporary"], nothing, 7]]))',
    'forms["record_form_valid"](forms["chronicle_make"]([["user:1", "city", "Dnipro", 1, 10, 4]], 5))',
    'forms["record_form_valid"](forms["statewheel_make"]("draft", ["published"], [["draft", "review", "approved", "policy.editor"], ["approved", "publish", "published", "policy.release"]]))',
    'forms["record_form_valid"](forms["decision_grid_make"](["tier", "amount"], [[10, {"tier": "gold"}, "approve", "priority client"], [20, {"tier": "silver"}, "review", "manual review"]], "deny"))',
    'forms["record_form_valid"](forms["proof_net_make"]([["claim-1", "x equals x", "supported"]], [["evidence-1", "test", "tests/proof.rpr", "aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa"]], [["claim-1", "evidence-1", "supports"]]))',
    'forms["record_form_valid"](forms["spectrum_make"]([["cpu", "percent", [[1, 20, "good"], [2, 25, "good"]]], ["memory", "mb", [[1, 128, "good"], [2, 132, "good"]]]], 2))',
    'forms["record_form_valid"](forms["reservoir_make"]([["heap", "bytes", 100, 40, 25]], [["heap", 10, "reserve", 1], ["heap", -5, "release", 2]]))',
    'forms["record_form_valid"](forms["capsule_make"]("build.bot", ["repo.read", "artifact.write"], ["shell.exec"], {"steps": 1000, "bytes": 65536}, 500, {"target": "release"}))',
    'forms["record_form_valid"](forms["mesh_make"]([["node-a", 1, {"node-a": 1}], ["node-b", 1, {"node-a": 1, "node-b": 1}]], [["user.name", "node-a", 1, "Ada", false]], "lww"))',
    'forms["record_form_valid"](forms["lens_make"]("users", ["id", "name"], [["active", "eq", true]], ["name"], 100))',
    'forms["record_form_valid"](forms["route_make"]("ingress", [[1, "ingress", "auth", "token-present"], [2, "auth", "store", "allowed"]], "at-least-once", ["dead-letter"]))',
    'forms["record_form_valid"](forms["checkpoint_make"](4, "aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa", nothing, [[0, "bbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbb", 1024]], "atomic"))',
    'forms["record_form_valid"](forms["mosaic_make"]("columnar", [["id", "u64"], ["label", "utf8"]], [[0, 100, "raw", 1024, "cccccccccccccccccccccccccccccccccccccccccccccccccccccccccccccccc"], [100, 100, "delta", 256, "dddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddd"]]))',
]


INVALID = [
    'forms["ribbon_valid"](forms["ribbon_make"]("logical", 3, [[2, "ui", "open", {}], [1, "ui", "close", {}]]))',
    'forms["braid_valid"](forms["braid_make"]("barrier", [{"id": "only-lane", "steps": [[1, "work", {}]]}]))',
    'forms["constellation_valid"](forms["constellation_make"]([{"id": "a", "role": "input"}], [["a", "missing", "feeds"]], true))',
    'forms["lattice_valid"](forms["lattice_make"](2, 2, [[0, 0, "A", 1], [0, 0, "B", 1]]))',
    'forms["ledger_valid"](forms["ledger_make"]("USD", ["cash"], [["post-1", "cash", "cash", 10, "invalid self-transfer"]]))',
    'forms["delta_valid"](forms["delta_make"](1, [["set", ["user", "name"], "Ada", 1], ["drop", ["user", "name"], nothing, 1]]))',
    'forms["chronicle_valid"](forms["chronicle_make"]([["user:1", "city", "Dnipro", 10, 2, 12]], 12))',
    'forms["statewheel_valid"](forms["statewheel_make"]("done", ["done"], [["done", "reopen", "draft", "policy.admin"]]))',
    'forms["decision_grid_valid"](forms["decision_grid_make"](["tier"], [[1, {"unknown": "gold"}, "approve", "bad input"]], "deny"))',
    'forms["proof_net_valid"](forms["proof_net_make"]([["claim-1", "x", "supported"]], [], [["claim-1", "missing-evidence", "supports"]]))',
    'forms["spectrum_valid"](forms["spectrum_make"]([["cpu", "percent", [[2, 20, "good"], [1, 25, "good"]]]], 2))',
    'forms["reservoir_valid"](forms["reservoir_make"]([["heap", "bytes", 100, 80, 30]], []))',
    'forms["capsule_valid"](forms["capsule_make"]("build.bot", ["repo.read"], ["repo.read"], {"steps": 100, "bytes": 1000}, 50, {}))',
    'forms["mesh_valid"](forms["mesh_make"]([["node-a", 1, {"node-a": 1}], ["node-b", 1, {"node-b": 1}]], [["key", "unknown-peer", 1, "v", false]], "lww"))',
    'forms["lens_valid"](forms["lens_make"]("users", ["id"], [["active", "regex-anything", true]], [], 10))',
    'forms["route_valid"](forms["route_make"]("ingress", [[2, "auth", "store", "ok"], [1, "ingress", "auth", "ok"]], "at-least-once", []))',
    'forms["checkpoint_valid"](forms["checkpoint_make"](1, "aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa", nothing, [[0, "bbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbb", 100], [50, "cccccccccccccccccccccccccccccccccccccccccccccccccccccccccccccccc", 10]], "atomic"))',
    'forms["mosaic_valid"](forms["mosaic_make"]("columnar", [["id", "u64"]], [[0, 100, "raw", 1024, "cccccccccccccccccccccccccccccccccccccccccccccccccccccccccccccccc"], [50, 10, "delta", 128, "dddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddd"]]))',
]


class RecordFormsTests(unittest.TestCase):
    def test_catalog_has_eighteen_distinct_topologies(self) -> None:
        self.assertEqual(run_reaper(['size(forms["record_form_catalog"]())']), ["18"])

    def test_all_eighteen_native_forms_construct_and_validate(self) -> None:
        self.assertEqual(run_reaper(VALID), ["true"] * 18)

    def test_each_form_rejects_a_shape_specific_invariant_violation(self) -> None:
        self.assertEqual(run_reaper(INVALID), ["false"] * 18)

    def test_generic_dispatch_rejects_unknown_or_missing_discriminators(self) -> None:
        expressions = [
            'forms["record_form_valid"]({"kind": "unknown"})',
            'forms["record_form_valid"]({"schema": "not-a-record"})',
        ]
        self.assertEqual(run_reaper(expressions), ["false", "false"])

    def test_catalog_describes_different_storage_and_execution_shapes(self) -> None:
        output = run_reaper([
            'forms["record_form_catalog"]()[0]["form"]',
            'forms["record_form_catalog"]()[1]["form"]',
            'forms["record_form_catalog"]()[5]["form"]',
            'forms["record_form_catalog"]()[10]["form"]',
            'forms["record_form_catalog"]()[17]["form"]',
        ])
        self.assertEqual(
            output,
            [
                "monotonic event ribbon",
                "parallel lanes",
                "sparse patch stream",
                "channel time series",
                "typed chunk layout",
            ],
        )


if __name__ == "__main__":
    unittest.main()
