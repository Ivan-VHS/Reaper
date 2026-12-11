from __future__ import annotations

import unittest

from reaper import Interpreter
from reaper.studio_accessibility import (
    InputDirection,
    JoystickAxisGate,
    StudioBlockError,
    StudioVisualProgram,
    next_focus_index,
)


class StudioVisualProgramTests(unittest.TestCase):
    def test_visual_blocks_generate_executable_reaper_source(self) -> None:
        program = StudioVisualProgram()
        program.add_variable("answer", "21 * 2")
        program.add_output("answer")

        source = program.source
        output: list[str] = []
        Interpreter(output=output.append).run(source, "<joystick-builder-test>")

        self.assertEqual(source, "make answer := 21 * 2\n\nemit answer")
        self.assertEqual(output, ["42"])

    def test_function_block_uses_the_regular_reaper_function_contract(self) -> None:
        program = StudioVisualProgram()
        program.add_function("double", "value", "value * 2")
        program.add_variable("answer", "double(21)")
        program.add_output("answer")

        output: list[str] = []
        Interpreter(output=output.append).run(
            program.source, "<joystick-function-test>"
        )

        self.assertEqual(output, ["42"])

    def test_invalid_fields_do_not_mutate_the_visual_program(self) -> None:
        program = StudioVisualProgram()
        program.add_variable("score", "10")

        with self.assertRaises(StudioBlockError):
            program.add_variable("bad-name", "2")
        with self.assertRaises(StudioBlockError):
            program.add_output('1\nemit "not a second command"')

        self.assertEqual(len(program.blocks), 1)
        self.assertEqual(program.source, "make score := 10")

    def test_visual_program_supports_reordering_and_removal(self) -> None:
        program = StudioVisualProgram()
        program.add_variable("first", "1")
        program.add_variable("second", "2")
        program.add_output("second")

        self.assertEqual(program.move(2, -1), 1)
        self.assertEqual(
            program.source,
            "make first := 1\n\nemit second\n\nmake second := 2",
        )
        self.assertEqual(program.remove(1).kind, "output")
        self.assertEqual(len(program.blocks), 2)
        self.assertEqual(program.move(0, -1), 0)

    def test_axis_gate_debounces_repeats_and_uses_release_hysteresis(self) -> None:
        gate = JoystickAxisGate(use_native=False)

        self.assertEqual(gate.update(0.8, 0.0, 100), InputDirection.RIGHT)
        self.assertIsNone(gate.update(0.8, 0.0, 459))
        self.assertEqual(gate.update(0.8, 0.0, 460), InputDirection.RIGHT)
        self.assertIsNone(gate.update(0.4, 0.0, 470))
        self.assertIsNone(gate.update(0.2, 0.0, 480))
        self.assertEqual(gate.update(0.0, -0.9, 500), InputDirection.UP)

    def test_axis_gate_rejects_invalid_values_and_focus_wraps(self) -> None:
        gate = JoystickAxisGate(use_native=False)

        with self.assertRaises(ValueError):
            gate.update(1.5, 0.0, 10)
        with self.assertRaises(ValueError):
            gate.update(0.0, 0.0, -1)

        self.assertEqual(next_focus_index(2, 3), 0)
        self.assertEqual(next_focus_index(0, 3, -1), 2)
        self.assertIsNone(next_focus_index(0, 0))


if __name__ == "__main__":
    unittest.main()
