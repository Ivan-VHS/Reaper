from __future__ import annotations

import json
import sqlite3
import tempfile
from contextlib import redirect_stdout
import io
import unittest
from datetime import date
from pathlib import Path

from reaper.polyglot import (
    PolyglotError,
    PolyglotStore,
    clean_subtitles,
    main,
    run_review,
    tokenize,
)


class PolyglotProfileTests(unittest.TestCase):
    def workspace(self, directory: str, **kwargs: object) -> PolyglotWorkspace:
        return PolyglotWorkspace.create(
            Path(directory) / "polyglot.json",
            target_language=str(kwargs.pop("target_language", "Spanish")),
            language_code=str(kwargs.pop("language_code", "es")),
            on_date=date(2026, 1, 1),
            **kwargs,
        )

    def tearDown(self) -> None:
        self.store.close()
        self.temp.cleanup()

    def test_profiles_are_multi_language_and_selection_is_explicit(self) -> None:
        self.store.create_profile("日本語", "Russian", "A0", "travel", 30)
        self.assertEqual(len(self.store.list_profiles()), 2)
        with self.assertRaisesRegex(PolyglotError, "choose a target"):
            self.store.get_profile()
        self.assertEqual(self.store.get_profile("english")["id"], self.profile["id"])
        self.assertEqual(self.store.get_profile("日本語")["daily_minutes"], 30)

    def test_contextual_card_review_builds_known_term_coverage(self) -> None:
        content_id = self.store.add_content(
            self.profile, "Short dialogue", "hello world hello there",
            kind="dialogue", source="course lesson",
        )
        card_id = self.store.add_phrase(
            self.profile, "hello world", "привет мир",
            context="A greeting in a short dialogue", tags=("greeting",),
            content_id=content_id,
        )
        self.assertEqual(self.store.due_count(self.profile), 1)
        result = self.store.record_review(card_id, 4)
        self.assertEqual(result["repetitions"], 1)
        item = self.store.get_content(self.profile, content_id)
        self.assertEqual(item["coverage"], 0.75)
        self.assertTrue(item["in_comprehensible_band"])
        self.assertEqual(item["unknown_terms"], ["there"])

    def test_srs_lapse_resets_interval_and_tracks_history(self) -> None:
        card_id = self.store.add_phrase(self.profile, "good morning", "доброе утро")
        first = self.store.record_review(card_id, 5)
        self.assertEqual(first["interval_days"], 1)
        second = self.store.record_review(card_id, 5)
        self.assertEqual(second["interval_days"], 3)
        lapse = self.store.record_review(card_id, 1)
        self.assertEqual(lapse["interval_days"], 1)
        self.assertEqual(lapse["repetitions"], 0)
        self.assertEqual(lapse["lapses"], 1)
        self.assertEqual(len(self.store.connection.execute(
            "SELECT id FROM review_events WHERE phrase_id=?", (card_id,)
        ).fetchall()), 3)

    def test_new_cards_are_due_and_interactive_review_can_be_driven(self) -> None:
        card_id = self.store.add_phrase(
            self.profile, "How are you?", "Как дела?",
            context="A casual written greeting",
            personal_example="I am doing well today.",
        )
        output: list[str] = []
        reviewed = run_review(self.store, self.profile, fixed_rating=5, output_fn=output.append)
        self.assertEqual(reviewed, 1)
        self.assertTrue(any("Ответ: How are you?" in line for line in output))
        self.assertTrue(any("Личный пример: I am doing well today." in line for line in output))
        self.assertEqual(self.store.due_count(self.profile), 0)
        self.assertEqual(self.store.list_phrases(self.profile)[0]["id"], card_id)

    def test_plan_allocates_all_minutes_and_increases_review_pressure(self) -> None:
        baseline = self.store.session_plan(self.profile)
        self.assertEqual(sum(task["minutes"] for task in baseline), 45)
        for index in range(20):
            self.store.add_phrase(self.profile, f"phrase {index}", f"перевод {index}")
        busy = self.store.session_plan(self.profile)
        self.assertEqual(sum(task["minutes"] for task in busy), 45)
        baseline_review = next(task["minutes"] for task in baseline if task["mode"] == "review")
        busy_review = next(task["minutes"] for task in busy if task["mode"] == "review")
        self.assertGreaterEqual(busy_review, baseline_review)

    def test_script_profile_written_tones_and_romanization_bridge(self) -> None:
        profile = self.store.create_profile(
            "Mandarin", "Russian", "A0", "conversation", 35, language_code="zh"
        )
        self.assertEqual(profile["script_family"], "han")
        self.assertEqual(profile["tonal_language"], 1)
        self.assertEqual(profile["romanization_bridge"], 1)
        self.assertIn("tone marks", profile["orthography_focus"])
        tasks = {item["mode"]: item for item in self.store.session_plan(profile)}
        self.assertIn("тон", tasks["analysis"]["task"])
        self.assertIn("родную письменность", tasks["reading"]["task"])

    def test_phrase_card_keeps_personal_example_and_frequency_rank(self) -> None:
        card_id = self.store.add_phrase(
            self.profile,
            "Could you say that again?",
            "Не могли бы вы повторить?",
            context="Polite clarification in conversation",
            personal_example="Could you say that again a little more slowly?",
            frequency_rank=420,
        )
        card = next(item for item in self.store.list_phrases(self.profile) if item["id"] == card_id)
        self.assertEqual(card["personal_example"], "Could you say that again a little more slowly?")
        self.assertEqual(card["frequency_rank"], 420)

    def test_frequency_rank_moves_high_frequency_cards_forward(self) -> None:
        later = self.store.add_phrase(
            self.profile, "less common construction", "менее частая конструкция"
        )
        top = self.store.add_phrase(
            self.profile, "hello", "привет", frequency_rank=25
        )
        middle = self.store.add_phrase(
            self.profile, "good morning", "доброе утро", frequency_rank=150
        )
        ordered = self.store.list_phrases(self.profile)
        self.assertEqual([item["id"] for item in ordered], [top, middle, later])

    def test_script_can_be_overridden_for_a_language_variant(self) -> None:
        profile = self.store.create_profile(
            "Serbian", "Russian", script_family="latin", tonal_language=False,
            romanization_bridge=False, orthography_focus="stress marks and palatal spelling contrasts",
        )
        self.assertEqual(profile["script_family"], "latin")
        self.assertEqual(profile["tonal_language"], 0)
        self.assertEqual(profile["romanization_bridge"], 0)
        self.assertEqual(profile["orthography_focus"], "stress marks and palatal spelling contrasts")

    def test_cli_exposes_script_tone_and_phrase_context_options(self) -> None:
        output = io.StringIO()
        with redirect_stdout(output):
            code = main([
                "--db", str(self.db), "init", "Mandarin", "--native", "Russian",
                "--code", "zh", "--tonal", "--romanization-bridge", "on",
                "--orthography-focus", "written tone marks and minimal spelling pairs",
            ])
        self.assertEqual(code, 0)
        with redirect_stdout(io.StringIO()):
            code = main([
                "--db", str(self.db), "--target", "Mandarin", "phrase", "add", "你好",
                "--translation", "hello", "--context", "A friendly greeting",
                "--personal-example", "你好，我今天很好。", "--frequency-rank", "100",
            ])
        self.assertEqual(code, 0)
        with PolyglotStore(self.db) as check:
            profile = check.get_profile("Mandarin")
            self.assertEqual(profile["script_family"], "han")
            card = check.list_phrases(profile)[0]
            self.assertEqual(card["personal_example"], "你好，我今天很好。")
            self.assertEqual(card["frequency_rank"], 100)

    def test_existing_schema_v1_database_is_migrated_additively(self) -> None:
        legacy = Path(self.temp.name) / "legacy-v1.sqlite3"
        connection = sqlite3.connect(legacy)
        connection.executescript(
            """
            CREATE TABLE metadata (key TEXT PRIMARY KEY, value TEXT NOT NULL);
            INSERT INTO metadata(key,value) VALUES('schema_version','1');
            CREATE TABLE profiles (
                id INTEGER PRIMARY KEY, target_language TEXT NOT NULL COLLATE NOCASE UNIQUE,
                native_language TEXT NOT NULL, current_level TEXT NOT NULL DEFAULT 'A0',
                goal TEXT NOT NULL DEFAULT '', daily_minutes INTEGER NOT NULL DEFAULT 45,
                created_at TEXT NOT NULL, updated_at TEXT NOT NULL
            );
            CREATE TABLE content (
                id INTEGER PRIMARY KEY, profile_id INTEGER NOT NULL, created_at TEXT NOT NULL
            );
            CREATE TABLE phrases (
                id INTEGER PRIMARY KEY, profile_id INTEGER NOT NULL, content_id INTEGER,
                phrase TEXT NOT NULL, translation TEXT NOT NULL, context TEXT NOT NULL DEFAULT '',
                pronunciation TEXT NOT NULL DEFAULT '', source TEXT NOT NULL DEFAULT '',
                tags_json TEXT NOT NULL DEFAULT '[]', ease REAL NOT NULL DEFAULT 2.5,
                interval_days INTEGER NOT NULL DEFAULT 0, repetitions INTEGER NOT NULL DEFAULT 0,
                lapses INTEGER NOT NULL DEFAULT 0, due_on TEXT NOT NULL,
                last_reviewed_at TEXT NOT NULL DEFAULT '', created_at TEXT NOT NULL,
                updated_at TEXT NOT NULL
            );
            CREATE TABLE sessions (
                id INTEGER PRIMARY KEY, profile_id INTEGER NOT NULL, created_at TEXT NOT NULL
            );
            INSERT INTO profiles(
                target_language,native_language,current_level,goal,daily_minutes,created_at,updated_at
            ) VALUES('Japanese','Russian','A1','travel',30,'2026-01-01','2026-01-01');
            """
        )
        connection.close()
        with PolyglotStore(legacy) as migrated:
            profile = migrated.get_profile("Japanese")
            self.assertEqual(profile["script_family"], "japanese")
            self.assertEqual(profile["romanization_bridge"], 1)
            self.assertIn("kana", profile["orthography_focus"])
            phrase_columns = {
                row["name"] for row in migrated.connection.execute("PRAGMA table_info(phrases)")
            }
            profile_columns = {
                row["name"] for row in migrated.connection.execute("PRAGMA table_info(profiles)")
            }
            self.assertIn("personal_example", phrase_columns)
            self.assertIn("frequency_rank", phrase_columns)
            self.assertIn("orthography_focus", profile_columns)
            version = migrated.connection.execute(
                "SELECT value FROM metadata WHERE key='schema_version'"
            ).fetchone()["value"]
            self.assertEqual(version, "3")

    def test_session_report_and_json_export(self) -> None:
        self.store.log_session(self.profile, 25, "reading", "Article with written notes", 4)
        self.store.log_session(self.profile, 10, "writing", "Summarized the story", 3)
        report = self.store.report(self.profile)
        self.assertEqual(report["last_7_days_minutes"], 35)
        self.assertEqual(report["last_7_days_sessions"], 2)
        self.assertEqual(report["total_study_minutes"], 35)
        self.assertEqual(report["learning_phase"], "written_foundation")
        self.assertGreater(report["total_study_hours"], 0)
        exported = self.store.export_profile(self.profile)
        self.assertEqual(exported["schema_version"], 3)
        self.assertEqual(len(exported["sessions"]), 2)
        self.assertEqual(json.loads(json.dumps(exported))["profile"]["target_language"], "English")

    def test_audio_media_and_oral_practice_are_not_reaper_features(self) -> None:
        with self.assertRaisesRegex(PolyglotError, "content kind"):
            self.store.add_content(self.profile, "Audio lesson", "not imported", kind="audio")
        with self.assertRaisesRegex(PolyglotError, "content kind"):
            self.store.add_content(self.profile, "Video lesson", "not imported", kind="video")
        for mode in ("listening", "speaking", "shadowing", "conversation"):
            with self.subTest(mode=mode):
                with self.assertRaisesRegex(PolyglotError, "session mode"):
                    self.store.log_session(self.profile, 5, mode)

    def test_duplicate_content_and_phrase_are_reported(self) -> None:
        self.store.add_content(self.profile, "Story", "Once upon a time.")
        with self.assertRaisesRegex(PolyglotError, "already imported"):
            self.store.add_content(self.profile, "Story", "Once upon a time.")
        self.store.add_phrase(self.profile, "thank you", "спасибо")
        with self.assertRaisesRegex(PolyglotError, "already exist"):
            self.store.add_phrase(self.profile, "thank you", "спасибо")

    def test_invalid_profile_and_session_inputs_fail_closed(self) -> None:
        with self.assertRaisesRegex(PolyglotError, "level"):
            self.store.create_profile("French", "Russian", "C8")
        with self.assertRaisesRegex(PolyglotError, "between 5 and 240"):
            self.store.create_profile("French", "Russian", daily_minutes=2)
        with self.assertRaisesRegex(PolyglotError, "session mode"):
            self.store.log_session(self.profile, 10, "gaming")
        with self.assertRaisesRegex(PolyglotError, "rating"):
            self.store.record_review(999, 9)

    def test_cjk_tokenization_is_explicitly_character_approximate(self) -> None:
        self.assertTrue(tokenize("你好世界"))
        self.assertEqual(tokenize("สวัสดี"), ["ส", "วั", "ส", "ดี"])
        content_id = self.store.add_content(self.profile, "Japanese", "こんにちは世界")
        item = self.store.get_content(self.profile, content_id)
        self.assertIn("CJK", item["coverage_note"])


class PolyglotImportTests(unittest.TestCase):
    def test_subtitle_cleaning_removes_cues_and_preserves_text(self) -> None:
        source = "WEBVTT\n\n00:00:01.000 --> 00:00:02.000\nHello there!\n\n2\n00:00:02,000 --> 00:00:03,000\nHow are you?\n"
        self.assertEqual(clean_subtitles(source), "Hello there!\nHow are you?")

    def test_utf8_file_import_path(self) -> None:
        with tempfile.TemporaryDirectory() as directory:
            workspace = self.workspace(
                directory,
                target_language="Mandarin",
                language_code="zh",
                daily_minutes=30,
            )
            self.assertEqual(workspace.profile["script_family"], "han")
            self.assertTrue(workspace.profile["tonal_language"])
            self.assertTrue(workspace.profile["romanization_bridge"])
            self.assertIn("tones", workspace.profile["phonetic_focus"])

    def test_script_detection_handles_supported_writing_systems(self) -> None:
        self.assertEqual(detect_script("Привіт, світе"), "cyrillic")
        self.assertEqual(detect_script("مرحبا بالعالم"), "arabic")
        self.assertEqual(detect_script("こんにちは世界"), "japanese")
        self.assertEqual(detect_script("안녕하세요"), "hangul")
        self.assertEqual(detect_script("สวัสดี"), "thai")


class ComprehensibleInputTests(unittest.TestCase):
    def test_spaced_language_coverage_and_difficulty_band(self) -> None:
        with tempfile.TemporaryDirectory() as directory:
            workspace = PolyglotProfileTests().workspace(directory)
            workspace.add_phrase("hola", "hello")
            workspace.add_phrase("mundo", "world")
            analysis = workspace.analyze_text("Hola, mundo, nuevo amigo.")
            self.assertEqual(analysis["known_units"], 2)
            self.assertEqual(analysis["total_units"], 4)
            self.assertEqual(analysis["coverage"], 0.5)
            self.assertEqual(analysis["band"], "too_hard")
            self.assertTrue(analysis["is_heuristic"])

    def test_compact_script_uses_character_coverage(self) -> None:
        with tempfile.TemporaryDirectory() as directory:
            workspace = PolyglotProfileTests().workspace(
                directory,
                target_language="Chinese",
                language_code="zh",
            )
            workspace.add_phrase("你好", "hello")
            analysis = workspace.analyze_text("你好世界")
            self.assertEqual(analysis["script_family"], "han")
            self.assertEqual(analysis["known_units"], 2)
            self.assertEqual(analysis["total_units"], 4)
            self.assertEqual(analysis["coverage"], 0.5)

    def test_add_content_persists_comprehension_estimate(self) -> None:
        with tempfile.TemporaryDirectory() as directory:
            workspace = PolyglotProfileTests().workspace(directory)
            workspace.add_phrase("good morning", "good morning")
            item = workspace.add_content(
                "Short greeting",
                "Good morning",
                source="lesson 1",
                audio_ref="audio/greeting.mp3",
            )
            self.assertEqual(item["comprehension_band"], "too_easy")
            self.assertEqual(item["audio_ref"], "audio/greeting.mp3")


class PhraseAndReviewTests(unittest.TestCase):
    def test_contextual_card_and_duplicate_protection(self) -> None:
        with tempfile.TemporaryDirectory() as directory:
            workspace = PolyglotProfileTests().workspace(directory)
            phrase = workspace.add_phrase(
                "¿Qué tal?",
                "How are you?",
                context="A casual greeting between friends.",
                pronunciation="keh tal",
                personal_example="¿Qué tal estuvo tu día?",
                tags=["greeting", "conversation"],
            )
            self.assertEqual(phrase["id"], "phrase-000001")
            self.assertEqual(phrase["context"], "A casual greeting between friends.")
            self.assertEqual(phrase["tags"], ["conversation", "greeting"])
            with self.assertRaisesRegex(PolyglotError, "already exists"):
                workspace.add_phrase("¿Qué tal?", "How are you?")

    def test_spaced_repetition_schedule_is_deterministic(self) -> None:
        with tempfile.TemporaryDirectory() as directory:
            workspace = PolyglotProfileTests().workspace(directory)
            phrase = workspace.add_phrase("buenos días", "good morning", on_date="2026-01-01")
            self.assertEqual(len(workspace.due_phrases("2026-01-01")), 1)

            first = workspace.review_phrase(phrase["id"], "good", on_date="2026-01-01")
            self.assertEqual(first["interval_days"], 1)
            self.assertEqual(first["due_on"], "2026-01-02")
            self.assertEqual(workspace.due_phrases("2026-01-01"), [])

            second = workspace.review_phrase(phrase["id"], "good", on_date="2026-01-02")
            self.assertEqual(second["interval_days"], 6)
            self.assertEqual(second["due_on"], "2026-01-08")
            self.assertEqual(second["review_count"], 2)

    def test_again_resets_repetition_streak_and_keeps_minimum_ease(self) -> None:
        with tempfile.TemporaryDirectory() as directory:
            workspace = PolyglotProfileTests().workspace(directory)
            phrase = workspace.add_phrase("gracias", "thank you")
            result = workspace.review_phrase(phrase["id"], "again", on_date="2026-01-01")
            self.assertEqual(result["repetitions"], 0)
            self.assertEqual(result["interval_days"], 1)
            self.assertEqual(result["ease_factor"], 2.3)

    def test_review_rejects_unknown_card_and_rating(self) -> None:
        with tempfile.TemporaryDirectory() as directory:
            workspace = PolyglotProfileTests().workspace(directory)
            with self.assertRaisesRegex(PolyglotError, "unknown phrase"):
                workspace.review_phrase("phrase-999999", "good")
            phrase = workspace.add_phrase("hola", "hello")
            with self.assertRaisesRegex(PolyglotError, "rating"):
                workspace.review_phrase(phrase["id"], "perfect")


class StudyPlanningTests(unittest.TestCase):
    def test_profile_can_be_reconfigured_as_the_learner_progresses(self) -> None:
        with tempfile.TemporaryDirectory() as directory:
            workspace = PolyglotProfileTests().workspace(directory, daily_minutes=30)
            updated = workspace.configure(
                level="A2",
                daily_minutes=50,
                comprehension_target=0.85,
                romanization_bridge=False,
                goal="Travel and conversation",
            )
            self.assertEqual(updated["level"], "A2")
            self.assertEqual(updated["daily_minutes"], 50)
            self.assertEqual(updated["comprehension_target"], 0.85)
            self.assertFalse(updated["romanization_bridge"])
            self.assertEqual(updated["goal"], "Travel and conversation")

    def test_daily_plan_has_four_pillars_and_exact_time_budget(self) -> None:
        with tempfile.TemporaryDirectory() as directory:
            workspace = PolyglotProfileTests().workspace(directory, daily_minutes=45)
            plan = workspace.daily_plan("2026-01-01")
            self.assertEqual(plan["total_minutes"], 45)
            self.assertEqual(len(plan["tasks"]), 4)
            self.assertEqual(sum(item["minutes"] for item in plan["tasks"]), 45)
            self.assertEqual(
                {item["pillar"] for item in plan["tasks"]},
                {"audio_visual", "contextual_reading", "spaced_repetition", "speaking_feedback"},
            )

    def test_session_logging_and_phase_progress(self) -> None:
        with tempfile.TemporaryDirectory() as directory:
            workspace = PolyglotProfileTests().workspace(directory)
            workspace.log_session(
                "audio_visual", 30, comprehension=0.82, on_date="2026-01-01"
            )
            workspace.log_session(
                "speaking_feedback", 35, oral_confidence=3,
                notes="Retold a short story; fix past tense.", on_date="2026-01-01"
            )
            status = workspace.status("2026-01-01")
            self.assertEqual(status["study_minutes"], 65)
            self.assertEqual(status["phase"], "sound_foundation")
            self.assertEqual(status["average_session_comprehension"], 0.82)
            self.assertEqual(status["session_count"], 2)

    def test_session_validation(self) -> None:
        with tempfile.TemporaryDirectory() as directory:
            workspace = PolyglotProfileTests().workspace(directory)
            with self.assertRaisesRegex(PolyglotError, "minutes"):
                workspace.log_session("audio_visual", 0)
            with self.assertRaisesRegex(PolyglotError, "comprehension"):
                workspace.log_session("audio_visual", 10, comprehension=1.2)
            with self.assertRaisesRegex(PolyglotError, "pillar"):
                workspace.log_session("grammar", 10)


class PersistenceAndCliTests(unittest.TestCase):
    def test_save_load_roundtrip(self) -> None:
        with tempfile.TemporaryDirectory() as directory:
            path = Path(directory) / "polyglot.json"
            workspace = PolyglotWorkspace.create(
                path, target_language="French", language_code="fr"
            )
            workspace.add_phrase("bonjour", "hello", context="A daytime greeting")
            workspace.log_session("contextual_reading", 20, comprehension=0.76)
            workspace.save()

            loaded = PolyglotWorkspace.load(path)
            self.assertEqual(loaded.profile["target_language"], "French")
            self.assertEqual(loaded.data["phrases"][0]["text"], "bonjour")
            self.assertEqual(loaded.status()["study_minutes"], 20)
            self.assertEqual(json.loads(path.read_text(encoding="utf-8"))["schema_version"], 1)

    def test_init_refuses_to_overwrite_existing_workspace(self) -> None:
        with tempfile.TemporaryDirectory() as directory:
            path = Path(directory) / "polyglot.json"
            PolyglotWorkspace.create(path, target_language="German")
            with self.assertRaisesRegex(PolyglotError, "refusing to overwrite"):
                PolyglotWorkspace.create(path, target_language="Spanish")

    def test_cli_init_add_phrase_and_status(self) -> None:
        with tempfile.TemporaryDirectory() as directory:
            path = Path(directory) / "polyglot.json"
            code = main([
                "polyglot", "init", "--target-language", "Spanish", "--code", "es",
                "--store", str(path), "--json",
            ])
            self.assertEqual(code, 0)
            code = main([
                "polyglot", "add-phrase", "--store", str(path), "--json",
                "--text", "hola", "--meaning", "hello", "--context", "A greeting",
            ])
            self.assertEqual(code, 0)
            code = main(["polyglot", "status", "--store", str(path), "--json"])
            self.assertEqual(code, 0)

    def test_cli_analyze_reads_text_argument(self) -> None:
        with tempfile.TemporaryDirectory() as directory:
            path = Path(directory) / "polyglot.json"
            PolyglotWorkspace.create(path, target_language="Spanish")
            workspace = PolyglotWorkspace.load(path)
            workspace.add_phrase("hola", "hello")
            workspace.save()
            code = main([
                "polyglot", "analyze", "--store", str(path),
                "--text", "hola mundo", "--json",
            ])
            self.assertEqual(code, 0)

    def test_load_rejects_invalid_schema(self) -> None:
        with tempfile.TemporaryDirectory() as directory:
            path = Path(directory) / "bad.json"
            path.write_text('{"schema_version": 99}', encoding="utf-8")
            with self.assertRaisesRegex(PolyglotError, "schema"):
                PolyglotWorkspace.load(path)


if __name__ == "__main__":
    unittest.main()
