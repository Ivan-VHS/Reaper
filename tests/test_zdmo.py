from __future__ import annotations

import unittest

from reaper import Interpreter
from reaper.memory import MemoryManager
from reaper.zdmo import ObscuraPool, MedaledValue, ObscuraValue


class ZDMOOperatorTests(unittest.TestCase):
    def run_source(self, source: str, engine: str = "treewalk") -> list[str]:
        output: list[str] = []
        Interpreter(output=output.append).run(source, engine=engine)
        return output

    def test_zero_balance_is_exact_and_strict(self) -> None:
        self.assertEqual(self.run_source("emit 24 +- 24"), ["0"])
        with self.assertRaisesRegex(Exception, r"\+\-.*balances differ"):
            self.run_source("emit 24 +- 23")

    def test_zero_balance_preserves_integer_or_float_zero(self) -> None:
        self.assertEqual(self.run_source("emit 24 +- 24"), ["0"])
        self.assertEqual(self.run_source("emit 24.0 +- 24"), ["0.0"])

    def test_double_dash_is_one_paired_debit(self) -> None:
        self.assertEqual(self.run_source("emit 17 -- 5"), ["7"])
        self.assertEqual(self.run_source("emit 8 -- 0"), ["8"])

    def test_medal_assignment_and_member_access(self) -> None:
        output = self.run_source(
            'make award := "compiled" =+ {rank: "gold", reason: "all contracts hold"}\n'
            'emit award.value\n'
            'emit award.medal.rank\n'
            'emit award.medal.reason'
        )
        self.assertEqual(output, ["compiled", "gold", "all contracts hold"])

    def test_obscura_is_bounded_and_exposes_receipt(self) -> None:
        output = self.run_source(
            'make secret := 9 =$= {bytes: 8, ttl: 200, tag: "semantic-shadow"}\n'
            'emit secret.value\n'
            'emit secret.receipt.bytes\n'
            'emit secret.receipt.tag\n'
            'emit secret.live'
        )
        self.assertEqual(output, ["9", "8", "semantic-shadow", "true"])

    def test_treewalk_and_vm_have_identical_zdmo_semantics(self) -> None:
        source = """
        make zero := 32 +- 32
        make reduced := 21 -- 7
        make award := reduced =+ {rank: "silver", reason: "balanced reduction"}
        make shadow := award =$= {bytes: 12, ttl: 80, tag: "proof"}
        emit zero
        emit reduced
        emit award.medal.rank
        emit shadow.value
        emit shadow.receipt.bytes
        """
        self.assertEqual(self.run_source(source, "treewalk"), self.run_source(source, "vm"))
        self.assertEqual(
            self.run_source(source, "treewalk"),
            ["0", "7", "silver", "7", "12"],
        )

    def test_obscura_pool_releases_expired_storage(self) -> None:
        memory = MemoryManager(max_heap_bytes=1024)
        pool = ObscuraPool(max_bytes=16, max_entries=1)
        value = pool.reserve("payload", {"bytes": 8, "ttl": 4, "tag": "short"}, 10, memory)
        self.assertIsInstance(value, ObscuraValue)
        self.assertEqual(pool.stats()["used_bytes"], 8)
        self.assertEqual(memory.stats()["objects"], 1)
        self.assertEqual(pool.expire(13, memory), 0)
        self.assertEqual(pool.expire(14, memory), 1)
        self.assertFalse(value.receipt.active)
        self.assertEqual(pool.stats()["used_bytes"], 0)
        self.assertEqual(memory.stats()["objects"], 0)

    def test_obscura_pool_rejects_budget_overrun(self) -> None:
        memory = MemoryManager(max_heap_bytes=1024)
        pool = ObscuraPool(max_bytes=8, max_entries=1)
        pool.reserve("first", {"bytes": 8}, 1, memory)
        with self.assertRaisesRegex(ValueError, "entry budget"):
            pool.reserve("second", {"bytes": 1}, 1, memory)

    def test_runtime_rejects_unknown_metadata_fields(self) -> None:
        with self.assertRaisesRegex(Exception, "does not accept specification field"):
            self.run_source('emit 7 =+ {rank: "gold", hidden: "not allowed"}')
        with self.assertRaisesRegex(Exception, "does not accept specification field"):
            self.run_source('emit 7 =$= {bytes: 8, hidden: 1}')

    def test_medal_is_a_typed_immutable_value(self) -> None:
        output = self.run_source(
            'make award := 5 =+ {rank: "diamond", reason: "verified"}\n'
            'emit award.medal.id'
        )
        self.assertEqual(output, ["zdmo-1"])
        self.assertIs(MedaledValue.__dataclass_params__.frozen, True)


if __name__ == "__main__":
    unittest.main()
