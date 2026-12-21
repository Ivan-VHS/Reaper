from __future__ import annotations

import unittest

from reaper.chat_assistant import ReaperChatAssistant


class ReaperChatAssistantTests(unittest.TestCase):
    def setUp(self):
        self.assistant = ReaperChatAssistant()

    def test_capability_report_is_local_and_discloses_model_boundary(self):
        reply = self.assistant.ask("Покажи возможности")
        self.assertIn("полностью локально", reply.reply)
        self.assertIn("Transformer", reply.reply)
        self.assertIn("сетевых запросов", "\n".join(self.assistant.capabilities()))

    def test_generates_and_validates_reaper_function(self):
        reply = self.assistant.ask("Создай функцию double, которая удваивает число")
        self.assertEqual(reply.language, "reaper")
        self.assertEqual(reply.filename, "double.rpr")
        self.assertIn("craft double(value)", reply.code)
        self.assertIn("value * 2", reply.code)
        self.assertIn("TypeChecker", reply.reply)

    def test_infers_recipe_name_when_request_uses_a_relative_clause(self):
        reply = self.assistant.ask("Создай функцию, которая удваивает число")
        self.assertIn("craft double(value)", reply.code)

    def test_generates_factorial_with_bounded_loop(self):
        reply = self.assistant.ask("Реализуй функцию factorial")
        self.assertIn("loop while index <= value", reply.code)
        self.assertIn("yield result", reply.code)

    def test_analyzes_local_editor_source(self):
        source = "craft greet(name) {\n    yield name\n}\nmake value := 4\n"
        reply = self.assistant.ask("Объясни, что делает код", source_context=source, source_name="main.rpr")
        self.assertIn("Функций: 1", reply.reply)
        self.assertIn("greet", reply.reply)

    def test_reports_local_diagnostics(self):
        source = "emit 1 * \"two\""
        reply = self.assistant.ask("Проверь ошибки типов", source_context=source, source_name="broken.rpr")
        self.assertTrue("RPR-" in reply.reply or "Ошибок" in reply.reply)

    def test_formats_without_writing_source_file(self):
        source = "craft greet(name) {\nyield name\n}\n"
        reply = self.assistant.ask("Отформатируй код", source_context=source, source_name="main.rpr")
        self.assertIn("    yield name", reply.code)
        self.assertEqual(reply.filename, "main.rpr")

    def test_unsupported_free_form_request_does_not_fake_generation(self):
        reply = self.assistant.ask("Создай полноценный движок произвольного поведения")
        self.assertEqual(reply.code, "")
        self.assertIn("не поставляется", reply.reply)

    def test_empty_request_is_rejected(self):
        with self.assertRaises(ValueError):
            self.assistant.ask("  ")


if __name__ == "__main__":
    unittest.main()
