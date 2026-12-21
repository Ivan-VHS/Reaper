from __future__ import annotations

import unittest

from reaper import Interpreter, ReaperRuntimeError


class HollowFlowTests(unittest.TestCase):
    def run_source(self, source: str, engine: str = "treewalk") -> list[str]:
        output: list[str] = []
        Interpreter(output=output.append).run(source, engine=engine)
        return output

    def assert_both_engines(self, source: str, expected: list[str]) -> None:
        for engine in ("treewalk", "vm"):
            with self.subTest(engine=engine):
                self.assertEqual(self.run_source(source, engine), expected)

    def test_option_pipeline_short_circuits_and_restores_missing_values(self) -> None:
        source = """
        vary calls := 0

        craft double(value) {
            yield value * 2
        }

        craft count_call(value) {
            change calls := calls + 1
            yield some(value)
        }

        craft positive(value) {
            when value > 0 {
                yield some(value)
            } otherwise {
                yield none()
            }
        }

        craft fallback() {
            yield some(7)
        }

        make missing := none()
        make still_missing := missing :: option_map(count_call)
        make restored := still_missing :: option_or_else(fallback)
        make mapped := some(5) :: option_map(double) :: option_and_then(positive)

        emit option_is_none(still_missing)
        emit calls
        emit option_value(restored)
        emit option_value(mapped)
        """
        self.assert_both_engines(source, ["true", "0", "7", "10"])

    def test_option_map_keeps_present_none_as_a_value(self) -> None:
        source = """
        craft return_nothing(value) {
            yield nothing
        }

        make wrapped := some(1) :: option_map(return_nothing)
        emit option_is_some(wrapped)
        emit option_value(wrapped) == nothing
        """
        self.assert_both_engines(source, ["true", "true"])

    def test_option_and_then_requires_an_option_result(self) -> None:
        source = """
        craft invalid(value) {
            yield value
        }
        make result := some(1) :: option_and_then(invalid)
        """
        for engine in ("treewalk", "vm"):
            with self.subTest(engine=engine), self.assertRaisesRegex(
                ReaperRuntimeError, "expected an Option value"
            ):
                self.run_source(source, engine)

    def test_result_pipeline_propagates_errors_and_recovers_explicitly(self) -> None:
        source = """
        vary recovery_calls := 0

        craft validate(value) {
            when value > 0 {
                yield ok(value)
            } otherwise {
                yield err("must be positive")
            }
        }

        craft recover(message) {
            change recovery_calls := recovery_calls + 1
            yield ok(42)
        }

        make passed := ok(3) :: result_and_then(validate) :: result_recover(recover)
        make failed := ok(-1) :: result_and_then(validate)
        make recovered := failed :: result_recover(recover)

        emit result_value(passed)
        emit result_value(recovered)
        emit recovery_calls
        """
        self.assert_both_engines(source, ["3", "42", "1"])

    def test_result_and_then_requires_a_result_result(self) -> None:
        source = """
        craft invalid(value) {
            yield value
        }
        make result := ok(1) :: result_and_then(invalid)
        """
        for engine in ("treewalk", "vm"):
            with self.subTest(engine=engine), self.assertRaisesRegex(
                ReaperRuntimeError, "expected a Result value"
            ):
                self.run_source(source, engine)


if __name__ == "__main__":
    unittest.main()
