from __future__ import annotations

import tempfile
import unittest
from pathlib import Path

from reaper import Interpreter, Neuro456Error


ROOT = Path(__file__).resolve().parents[1]
LIBRARY = ROOT / "stdlib" / "neuro456.rpr"


class Neuro456Tests(unittest.TestCase):
    def run_source(
        self,
        source: str,
        engine: str = "treewalk",
        capabilities: set[str] | None = None,
    ) -> list[str]:
        with tempfile.TemporaryDirectory() as directory:
            path = Path(directory) / "main.rpr"
            import_path = str(LIBRARY).replace("\\", "/")
            source = source.replace("__NEURO456_LIBRARY__", import_path)
            path.write_text(source, encoding="utf-8")
            output: list[str] = []
            interpreter = Interpreter(
                output=output.append,
                neuro456_capabilities=capabilities,
            )
            interpreter.run(source, str(path), engine=engine)
            return output

    def test_reaper_source_pipeline_runs_in_treewalk_and_vm(self) -> None:
        source = '''
import "__NEURO456_LIBRARY__" as neuro

craft normalize(context) {
    make message := context["payload"]["message"]
    yield {
        "value": message ++ " | normalized",
        "state_patch": {"normalized": true},
        "signals": ["message.normalized"]
    }
}

craft brand(context) {
    yield {
        "value": context["previous"] ++ " | REAPER 456",
        "state_patch": {"brand": "REAPER 456"},
        "signals": ["neurofabric.completed"]
    }
}

make first := neuro.register(
    "n456.normalize", "message.received", normalize, 20,
    ["pure", "state.write"], [],
    {"required": ["message"], "properties": {"message": "text"}}
)
make second := neuro.register(
    "n456.brand", "message.received", brand, 10,
    ["pure", "state.write"], ["n456.normalize"], nothing
)
make report := neuro.dispatch("message.received", {"message": "Reaper"})
emit report["protocol"]
emit report["status"]
emit report["value"]
emit report["state"]["brand"]
emit report["state_committed"]
emit size(report["signals"])
emit report["counts"]["completed"]
'''
        expected = [
            "reaper.456.neurofabric.v1",
            "completed",
            "Reaper | normalized | REAPER 456",
            "REAPER 456",
            "true",
            "2",
            "2",
        ]
        for engine in ("treewalk", "vm"):
            with self.subTest(engine=engine):
                self.assertEqual(self.run_source(source, engine), expected)

    def test_dispatch_state_is_transactional_on_handler_failure(self) -> None:
        source = '''
import "__NEURO456_LIBRARY__" as neuro

craft prepare(context) {
    yield {"value": "prepared", "state_patch": {"temporary": true}}
}
craft fail(context) {
    throw "intentional 456 failure"
}
make first := neuro.register(
    "n456.prepare", "transaction.test", prepare, 20, ["pure", "state.write"], [], nothing
)
make second := neuro.register(
    "n456.fail", "transaction.test", fail, 10, ["pure"], ["n456.prepare"], nothing
)
make report := neuro.dispatch("transaction.test", {})
emit report["status"]
emit report["state_committed"]
emit size(report["state"])
emit report["results"][1]["status"]
'''
        expected = ["degraded", "false", "0", "failed"]
        for engine in ("treewalk", "vm"):
            with self.subTest(engine=engine):
                self.assertEqual(self.run_source(source, engine), expected)

    def test_missing_capability_denies_handler_and_skips_dependents(self) -> None:
        source = '''
import "__NEURO456_LIBRARY__" as neuro

craft protected(context) {
    yield {"value": "should not run"}
}
craft dependent(context) {
    yield {"value": "must not run"}
}
make first := neuro.register(
    "n456.protected", "secure.event", protected, 20,
    ["network.http"], [], nothing
)
make second := neuro.register(
    "n456.dependent", "secure.event", dependent, 10,
    ["pure"], ["n456.protected"], nothing
)
make report := neuro.dispatch("secure.event", {})
emit report["status"]
emit report["results"][0]["status"]
emit report["results"][1]["status"]
emit report["state_committed"]
'''
        expected = ["degraded", "denied", "skipped", "false"]
        self.assertEqual(self.run_source(source), expected)

    def test_host_can_explicitly_grant_a_capability(self) -> None:
        source = '''
import "__NEURO456_LIBRARY__" as neuro

craft protected(context) {
    yield {"value": "approved by host"}
}
make registration := neuro.register(
    "n456.protected", "secure.event", protected, 0,
    ["network.http"], [], nothing
)
make report := neuro.dispatch("secure.event", {})
emit report["status"]
emit report["value"]
'''
        output = self.run_source(
            source,
            capabilities={"pure", "state.read", "state.write", "network.http"},
        )
        self.assertEqual(output, ["completed", "approved by host"])

    def test_disabled_dependency_blocks_dependent(self) -> None:
        source = '''
import "__NEURO456_LIBRARY__" as neuro

craft base(context) { yield "base" }
craft next(context) { yield "next" }
make first := neuro.register("n456.base", "chain.event", base, 10, ["pure"], [], nothing)
make second := neuro.register(
    "n456.next", "chain.event", next, 0, ["pure"], ["n456.base"], nothing
)
make disabled := neuro.enable("n456.base", false)
make report := neuro.dispatch("chain.event", {})
emit report["status"]
emit report["results"][0]["reason"]
'''
        self.assertEqual(self.run_source(source), ["degraded", "disabled_dependency"])

    def test_neurofabric_contract_and_host_validation(self) -> None:
        interpreter = Interpreter(output=lambda _line: None)
        contract = interpreter.neuro456.inspect()
        self.assertEqual(contract["protocol"], "reaper.456.neurofabric.v1")
        self.assertEqual(len(contract["phases"]), 4)
        self.assertEqual(len(contract["roles"]), 5)
        self.assertEqual(len(contract["guarantees"]), 6)
        with self.assertRaises(Neuro456Error):
            interpreter.neuro456.register(
                "456.invalid", "test.event", lambda _context: "no", 0,
                ["pure"], [], None
            )

    def test_input_schema_rejects_type_mismatch_without_state_commit(self) -> None:
        source = '''
import "__NEURO456_LIBRARY__" as neuro

craft consume(context) {
    yield {"value": "consumed", "state_patch": {"consumed": true}}
}
make registration := neuro.register(
    "n456.consume", "typed.event", consume, 0, ["pure"], [],
    {"required": ["count"], "properties": {"count": "integer"}}
)
make report := neuro.dispatch("typed.event", {"count": "not-an-integer"})
emit report["status"]
emit report["state_committed"]
emit report["results"][0]["status"]
emit size(report["state"])
'''
        self.assertEqual(
            self.run_source(source),
            ["degraded", "false", "failed", "0"],
        )



    def test_state_patch_requires_declared_state_write(self) -> None:
        source = '''
import "__NEURO456_LIBRARY__" as neuro

craft undeclared_write(context) {
    yield {"value": "not committed", "state_patch": {"secret": "value"}}
}
make registration := neuro.register(
    "n456.undeclared", "state.test", undeclared_write, 0, ["pure"], [], nothing
)
make report := neuro.dispatch("state.test", {})
emit report["status"]
emit report["state_committed"]
emit size(report["state"])
emit report["results"][0]["status"]
'''
        self.assertEqual(
            self.run_source(source),
            ["degraded", "false", "0", "failed"],
        )

    def test_state_is_hidden_without_state_read_effect(self) -> None:
        source = '''
import "__NEURO456_LIBRARY__" as neuro

craft seed_state(context) {
    yield {"value": "seeded", "state_patch": {"secret": "hidden"}}
}
craft inspect_without_read(context) {
    yield size(context["state"])
}
make writer := neuro.register(
    "n456.seed", "state.seed", seed_state, 0,
    ["pure", "state.write"], [], nothing
)
make reader := neuro.register(
    "n456.no_read", "state.inspect", inspect_without_read, 0,
    ["pure"], [], nothing
)
make seeded := neuro.dispatch("state.seed", {})
make report := neuro.dispatch("state.inspect", {})
emit report["value"]
emit size(report["state"])
'''
        expected = ["0", "1"]
        for engine in ("treewalk", "vm"):
            with self.subTest(engine=engine):
                self.assertEqual(self.run_source(source, engine), expected)


if __name__ == "__main__":
    unittest.main()
