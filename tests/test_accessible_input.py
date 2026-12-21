"""Tests for Reaper Studio's keyboard/joystick authoring boundary."""
from __future__ import annotations

import unittest

from reaper.accessible_input import (
    GamepadInput,
    GamepadReader,
    block_specs,
    create_block,
    cycle_block_field,
    render_program,
    set_block_field,
    validate_generated_source,
)
from reaper.parser import parse
from reaper.runtime import Interpreter


class AccessibleInputTests(unittest.TestCase):
    def test_every_visual_block_generates_parseable_canonical_reaper(self) -> None:
        blocks = [create_block(spec.kind) for spec in block_specs()]
        source = render_program(blocks)

        self.assertIn("emit", source)
        self.assertIn("make score_", source)
        self.assertIn("loop while", source)
        self.assertIn("when", source)
        self.assertIn("each item_", source)
        self.assertIn("craft double_", source)
        parse(source, "<joystick-test>")

    def test_every_field_choice_generates_parseable_source(self) -> None:
        for spec in block_specs():
            for field in spec.fields:
                for choice in field.choices:
                    with self.subTest(block=spec.kind, field=field.key, choice=choice):
                        block = create_block(spec.kind)
                        set_block_field(block, field.key, choice)
                        parse(render_program([block]), "<joystick-choice-test>")

    def test_generated_program_executes_on_the_reference_runtime(self) -> None:
        blocks = [create_block(spec.kind) for spec in block_specs()]
        output: list[str] = []

        Interpreter(output=output.append).run(render_program(blocks), "<joystick-test>")

        self.assertEqual(
            output,
            [
                "Привет!",
                "1",
                "2",
                "3",
                "Да, получилось!",
                "1",
                "2",
                "3",
                "42",
            ],
        )

    def test_choice_fields_cycle_and_wrap(self) -> None:
        block = create_block("message")
        self.assertEqual(cycle_block_field(block, "text"), "Я создал программу!")
        self.assertEqual(cycle_block_field(block, "text", -1), "Привет!")

    def test_unknown_choice_is_rejected(self) -> None:
        block = create_block("condition")
        with self.assertRaises(ValueError):
            set_block_field(block, "condition", "os.execute()")

    def test_unknown_block_is_rejected(self) -> None:
        with self.assertRaises(ValueError):
            create_block("shell")

    def test_empty_program_is_not_valid(self) -> None:
        valid, message = validate_generated_source("")
        self.assertFalse(valid)
        self.assertIn("блок", message.lower())

    def test_rendering_empty_sequence_is_empty(self) -> None:
        self.assertEqual(render_program([]), "")

    def test_gamepad_reader_has_a_neutral_safe_fallback(self) -> None:
        reader = GamepadReader()
        try:
            state = reader.poll()
            self.assertIsInstance(state, GamepadInput)
            self.assertIn(state.direction, (None, "up", "down", "left", "right"))
        finally:
            reader.close()


if __name__ == "__main__":
    unittest.main()
