from __future__ import annotations

import tempfile
import unittest
from pathlib import Path

from reaper import Interpreter


class WorkframeAutoscalingTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls) -> None:
        cls.module = (
            Path(__file__).resolve().parents[1] / "frameworks" / "workframe_autoscaling.rpr"
        ).resolve()

    def run_expression(self, expression: str) -> list[str]:
        with tempfile.TemporaryDirectory() as directory:
            entry = Path(directory) / "check.rpr"
            source = (
                f'import "{self.module.as_posix()}" as workframe\n'
                f"emit {expression}\n"
            )
            entry.write_text(source, encoding="utf-8")
            output: list[str] = []
            Interpreter(output=output.append).run(source, str(entry))
            return output

    def test_catalog_has_sixty_unique_versioned_entries(self) -> None:
        self.assertEqual(self.run_expression('size(workframe["workframe_catalog"]())'), ["60"])
        self.assertEqual(self.run_expression('workframe["workframe_catalog_valid"]()'), ["true"])
        self.assertEqual(
            self.run_expression('workframe["workframe_kind_id"]("воркфрейм-сетка")'),
            ["workframe.workframe-mesh.v1"],
        )

    def test_autocreate_expands_minimum_replicas_with_stable_indexes(self) -> None:
        self.assertEqual(
            self.run_expression(
                'size(workframe["workframe_autocreate_many"](['
                '["cpu.workers", "ворк", 2, 8], '
                '["mesh.workers", "workframe.workframe-mesh.v1", 1, 4]'
                '], 10))'
            ),
            ["3"],
        )
        self.assertEqual(
            self.run_expression(
                'workframe["workframe_autocreate_many"](['
                '["cpu.workers", "ворк", 2, 8]'
                '], 10)[1][2]'
            ),
            ["1"],
        )

    def test_autocreate_rejects_budget_and_duplicate_templates(self) -> None:
        self.assertEqual(
            self.run_expression(
                'workframe["workframe_autocreate_many"](['
                '["cpu.workers", "ворк", 3, 8]'
                '], 2) == nothing'
            ),
            ["true"],
        )
        self.assertEqual(
            self.run_expression(
                'workframe["workframe_autocreate_many"](['
                '["same", "ворк", 1, 2], ["same", "фрейм", 1, 2]'
                '], 8) == nothing'
            ),
            ["true"],
        )

    def test_scale_uses_hysteresis_and_hard_bounds(self) -> None:
        self.assertEqual(
            self.run_expression('workframe["workframe_next_instances"](2, 9000, 7000, 1, 5, 1)'),
            ["3"],
        )
        self.assertEqual(
            self.run_expression('workframe["workframe_next_instances"](4, 3000, 7000, 1, 5, 1)'),
            ["3"],
        )
        self.assertEqual(
            self.run_expression('workframe["workframe_next_instances"](2, 7000, 7000, 1, 5, 1)'),
            ["2"],
        )
        self.assertEqual(
            self.run_expression('workframe["workframe_next_instances"](2, 10000, 7000, 1, 2, 8)'),
            ["2"],
        )

    def test_autoscale_reconciles_multiple_templates_atomically(self) -> None:
        self.assertEqual(
            self.run_expression(
                'size(workframe["workframe_autoscale_many"](['
                '["cpu.workers", "ворк", 2, 1, 5, 7000], '
                '["mesh.workers", "воркфрейм-сетка", 4, 1, 5, 7000]'
                '], [9000, 3000], 8, 1))'
            ),
            ["6"],
        )
        self.assertEqual(
            self.run_expression(
                'workframe["workframe_autoscale_many"](['
                '["cpu.workers", "ворк", 2, 1, 5, 7000], '
                '["mesh.workers", "воркфрейм-сетка", 4, 1, 5, 7000]'
                '], [9000, 3000], 5, 1) == nothing'
            ),
            ["true"],
        )


if __name__ == "__main__":
    unittest.main()
