from __future__ import annotations

import tempfile
import unittest
from pathlib import Path

from reaper import Interpreter


class WorkframeRollbackContractTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls) -> None:
        cls.module = (Path(__file__).resolve().parents[1] / "code.workframe.rpr").resolve()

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

    def test_schema_and_record_validation(self) -> None:
        self.assertEqual(
            self.run_expression('workframe["WORKFRAME_ROLLBACK_SCHEMA"]'),
            ["reaper.workframe.rollback-log.v1"],
        )
        self.assertEqual(
            self.run_expression(
                'workframe["workframe_rollback_record_valid"]('
                '[1, "STEP_ENTER", 1, "0x0000000000000001", 401, 0, 0, 0])'
            ),
            ["true"],
        )
        self.assertEqual(
            self.run_expression(
                'workframe["workframe_rollback_record_valid"]('
                '[2, "COMPENSATE_OK", 1, "0x0000000000000001", 401, 4, 0, 1])'
            ),
            ["true"],
        )
        self.assertEqual(
            self.run_expression(
                'workframe["workframe_rollback_record_valid"]('
                '[2, "COMPENSATE_OK", 1, "0x0000000000000001", 401, 0, 0, 1])'
            ),
            ["false"],
        )

    def test_batch_requires_contiguous_monotonic_sequence(self) -> None:
        valid = (
            'workframe["workframe_rollback_batch_valid"](['
            '[1, "STEP_ENTER", 1, "0x0000000000000001", 401, 0, 0, 0], '
            '[2, "STEP_COMMIT", 1, "0x0000000000000001", 401, 64, 12, 0]'
            '])'
        )
        invalid = (
            'workframe["workframe_rollback_batch_valid"](['
            '[1, "STEP_ENTER", 1, "0x0000000000000001", 401, 0, 0, 0], '
            '[3, "STEP_COMMIT", 1, "0x0000000000000001", 401, 64, 12, 0]'
            '])'
        )
        self.assertEqual(self.run_expression(valid), ["true"])
        self.assertEqual(self.run_expression(invalid), ["false"])

    def test_candidates_reverse_topology_and_skip_compensated_targets(self) -> None:
        records = (
            '[1, "STEP_ENTER", 1, "0x0000000000000001", 401, 0, 0, 0], '
            '[2, "STEP_COMMIT", 1, "0x0000000000000001", 401, 64, 12, 0], '
            '[3, "STEP_ENTER", 2, "0x0000000000000002", 402, 0, 0, 0], '
            '[4, "STEP_COMMIT", 2, "0x0000000000000002", 402, 64, 13, 0], '
            '[5, "STEP_FAIL", 3, "0x0000000000000003", 403, 0, 0, 0], '
            '[6, "COMPENSATE_OK", 2, "0x0000000000000002", 402, 4, 14, 4]'
        )
        expression = (
            'size(workframe["workframe_rollback_candidates"]([' + records +
            '], 5, 3, 0))'
        )
        self.assertEqual(self.run_expression(expression), ["1"])
        expression = (
            'workframe["workframe_rollback_candidates"]([' + records +
            '], 5, 3, 0)[0][0]'
        )
        self.assertEqual(self.run_expression(expression), ["2"])
        expression = (
            'workframe["workframe_rollback_candidates"]([' + records +
            '], 5, 3, 2)[0][0]'
        )
        self.assertEqual(self.run_expression(expression), ["nothing"])

    def test_digest_mismatch_is_a_hard_rejection(self) -> None:
        self.assertEqual(
            self.run_expression(
                'workframe["workframe_rollback_digest_matches"]('
                '"aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa", '
                '"bbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbb")'
            ),
            ["false"],
        )
        self.assertEqual(
            self.run_expression(
                'workframe["workframe_rollback_digest_matches"]('
                '"aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa", '
                '"aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa")'
            ),
            ["true"],
        )


if __name__ == "__main__":
    unittest.main()
