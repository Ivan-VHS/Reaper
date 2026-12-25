import json
import tempfile
import unittest
from pathlib import Path

from reaper.neural import load_checkpoint
from reaper.neural_teacher import AutoTeacher, run_self_test


class AutoTeacherTests(unittest.TestCase):
    def setUp(self):
        self.inputs = [[float(i), float(i % 3)] for i in range(12)]
        self.targets = [[2.0 * row[0] - 0.5 * row[1]] for row in self.inputs]

    def test_diagnostics_and_dataset_fingerprint(self):
        teacher = AutoTeacher(max_epochs=2)
        report = teacher.diagnose(self.inputs, self.targets)
        self.assertEqual(report["samples"], 12)
        self.assertEqual(report["features"], 2)
        result_a = teacher.teach("Balam", self.inputs, self.targets)
        result_b = teacher.teach("Balam", self.inputs, self.targets)
        self.assertEqual(result_a.dataset_fingerprint, result_b.dataset_fingerprint)

    def test_balam_is_trained_and_checkpointed(self):
        with tempfile.TemporaryDirectory() as directory:
            teacher = AutoTeacher(max_epochs=3, patience=2, checkpoint_dir=directory)
            result = teacher.teach("Balam", self.inputs, self.targets)
            self.assertEqual(result.status, "completed")
            self.assertIsNotNone(result.checkpoint_path)
            self.assertTrue(Path(result.checkpoint_path).exists())
            self.assertEqual(result.metric_name, "validation_loss")
            self.assertTrue(result.best_metric >= 0.0)

    def test_jjuuy_uses_self_supervised_targets(self):
        teacher = AutoTeacher(max_epochs=3)
        result = teacher.teach("JJUUy", self.inputs)
        self.assertEqual(result.plan["learning_mode"], "self-supervised")
        self.assertIn("reconstructs its input", " ".join(result.plan["notes"]))

    def test_soni_spros_ignores_labels_and_measures_quantization_error(self):
        teacher = AutoTeacher(max_epochs=3)
        result = teacher.teach("Soni Spros", self.inputs, self.targets)
        self.assertEqual(result.metric_name, "quantization_error")
        self.assertTrue(any("ignored" in warning for warning in result.warnings))
        self.assertGreaterEqual(result.metric_after, 0.0)

    def test_chinch_sopio_m_accepts_configured_windows(self):
        windows = [[float(i), float(i + 1), float(i + 2), float(i + 3)] for i in range(12)]
        teacher = AutoTeacher(max_epochs=2)
        result = teacher.teach(
            "Chinch Sopio-M",
            windows,
            self.targets,
            model_options={"sequence_length": 2, "hidden_size": 5},
        )
        self.assertEqual(result.status, "completed")

    def test_classification_selects_cross_entropy(self):
        classes = [[0.0] if i < 6 else [1.0] for i in range(12)]
        teacher = AutoTeacher(max_epochs=3)
        result = teacher.teach("Bell AMI", self.inputs, classes, task="classification")
        self.assertEqual(result.plan["loss"], "cross_entropy")
        self.assertEqual(result.diagnostics["class_counts"], {"0": 6, "1": 6})

    def test_stack_trains_all_eight_model_families(self):
        teacher = AutoTeacher(max_epochs=2, batch_size=4, patience=1)
        report = teacher.teach_stack(self.inputs, self.targets)
        self.assertEqual(report["status"], "completed")
        self.assertEqual(report["models_trained"], 8)
        self.assertEqual(len(report["results"]), 8)
        self.assertEqual(
            set(report["results"]),
            {"Balam", "Chinch Sopio-M", "JJUUy", "Bell AMI",
             "U men YART", "Soni Spros", "Pbravanchio", "EVANJELLY"},
        )

    def test_stack_self_test_runs_all_eight_models(self):
        report = run_self_test()
        self.assertEqual(report["status"], "passed")
        self.assertEqual(report["models_trained"], 8)

    def test_teacher_rejects_oversized_or_malformed_datasets(self):
        teacher = AutoTeacher(max_samples=8, max_features=4, max_epochs=2)
        with self.assertRaises(ValueError):
            teacher.diagnose([[0.0] for _ in range(9)])
        with self.assertRaises(ValueError):
            teacher.teach("Balam", self.inputs, [[0.0]])

    def test_manual_checkpoint_metadata_contains_no_raw_training_data(self):
        with tempfile.TemporaryDirectory() as directory:
            teacher = AutoTeacher(max_epochs=2, checkpoint_dir=directory)
            result = teacher.teach("Balam", self.inputs, self.targets)
            payload = json.loads(Path(result.checkpoint_path).read_text(encoding="utf-8"))
            self.assertEqual(payload["metadata"]["dataset_fingerprint"], result.dataset_fingerprint)
            self.assertNotIn("inputs", payload["metadata"])
            self.assertNotIn("targets", payload["metadata"])


if __name__ == "__main__":
    unittest.main()
