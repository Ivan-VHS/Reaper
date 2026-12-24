import json
import tempfile
import unittest
from pathlib import Path

from reaper.neural import (
    Adam, Balam, BellAMI, ChinchSopioM, EVANJELLY, JJUUy, Pbravanchio,
    SoniSpros, Tensor, Trainer, UMenYART, create_model, cross_entropy_loss,
    load_checkpoint, mse_loss, model_catalog, save_checkpoint,
)


class NeuralTensorTests(unittest.TestCase):
    def test_reverse_mode_gradient_for_matrix_product(self):
        x = Tensor([[1.0, 2.0]], True)
        w = Tensor([[3.0], [4.0]], True)
        loss = ((x @ w) ** 2).mean()
        loss.backward()
        self.assertAlmostEqual(x.grad[0][0], 66.0)
        self.assertAlmostEqual(x.grad[0][1], 88.0)
        self.assertAlmostEqual(w.grad[0][0], 22.0)
        self.assertAlmostEqual(w.grad[1][0], 44.0)

    def test_broadcast_bias_gradient_accumulates_rows(self):
        x = Tensor([[1.0, 2.0], [3.0, 4.0]], True)
        bias = Tensor([[2.0, -1.0]], True)
        (x + bias).sum().backward()
        self.assertEqual(bias.grad, [[2.0, 2.0]])

    def test_cross_entropy_produces_finite_loss_and_gradient(self):
        logits = Tensor([[2.0, 0.0], [0.0, 2.0]], True)
        loss = cross_entropy_loss(logits, [0, 1])
        loss.backward()
        self.assertGreater(loss.data[0][0], 0.0)
        self.assertLess(logits.grad[0][0], 0.0)
        self.assertTrue(all(abs(value) < 1.0 for row in logits.grad for value in row))


class NeuralFrameworkTests(unittest.TestCase):
    def setUp(self):
        self.x = [[float(i), float(i % 2)] for i in range(12)]
        self.y = [[row[0] * 0.5 + row[1]] for row in self.x]

    def test_all_eight_model_factories_are_constructible_and_forward(self):
        names = [entry["name"] for entry in model_catalog()]
        self.assertEqual(len(names), 8)
        instances = [
            create_model("Balam", 2, 1, hidden_size=5),
            create_model("Chinch Sopio-M", 2, 1, sequence_length=2, hidden_size=4),
            create_model("JJUUy", 2, latent_size=1),
            create_model("Bell AMI", 2, 1, basis_count=4),
            create_model("U men YART", 2, 1, hidden_size=5),
            create_model("Soni Spros", 2, units=4),
            create_model("Pbravanchio", 2, 1, hidden_size=5),
            create_model("EVANJELLY", 2, 1, hidden_size=5, members=2),
        ]
        for model in instances:
            inputs = [row * 2 for row in self.x] if isinstance(model, ChinchSopioM) else self.x
            self.assertEqual(model(Tensor(inputs)).shape[0], len(inputs))

    def test_balam_trains_with_adam(self):
        model = Balam(2, 1, hidden_size=8, seed=4)
        initial = mse_loss(model(Tensor(self.x)), Tensor(self.y)).data[0][0]
        result = Trainer(seed=4).fit(model, self.x, self.y, epochs=90, batch_size=6, learning_rate=0.025)
        final = mse_loss(model(Tensor(self.x)), Tensor(self.y)).data[0][0]
        self.assertEqual(result.epochs_completed, 90)
        self.assertLess(final, initial)

    def test_autoencoder_trains_without_explicit_targets(self):
        model = JJUUy(2, latent_size=2, seed=2)
        result = Trainer(seed=2).fit(model, self.x, epochs=8, learning_rate=0.01)
        self.assertTrue(all("loss" in item for item in result.history))

    def test_classifier_training_with_cross_entropy(self):
        samples = [[-1.0, -0.5], [-0.8, -0.3], [-0.6, -0.4], [0.6, 0.4], [0.8, 0.3], [1.0, 0.5]]
        labels = [[0], [0], [0], [1], [1], [1]]
        model = Balam(2, 2, hidden_size=8, seed=8)
        result = Trainer(seed=8).fit(model, samples, labels, epochs=35, batch_size=3,
                                      learning_rate=0.02, loss="cross_entropy")
        predicted = [max(range(2), key=lambda col: row[col]) for row in model(Tensor(samples)).data]
        self.assertEqual(predicted, [0, 0, 0, 1, 1, 1])
        self.assertEqual(result.epochs_completed, 35)

    def test_soni_spros_learns_without_labels(self):
        model = SoniSpros(2, units=5, seed=3)
        result = Trainer(seed=3).fit(model, self.x, epochs=8)
        self.assertEqual(result.epochs_completed, 8)
        self.assertGreaterEqual(result.best_loss, 0.0)
        self.assertEqual(model.parameters(), [])

    def test_sequence_network_training(self):
        sequences = [[float(i), float(i + 1), float(i + 2), float(i + 3)] for i in range(8)]
        targets = [[row[-1] * 0.25] for row in sequences]
        model = ChinchSopioM(1, 1, sequence_length=4, hidden_size=4)
        result = Trainer(seed=3).fit(model, sequences, targets, epochs=4, learning_rate=0.01)
        self.assertEqual(result.epochs_completed, 4)

    def test_checkpoint_round_trip_is_json_and_shape_checked(self):
        model = Balam(2, 1, hidden_size=4)
        expected = model(Tensor(self.x)).to_list()
        with tempfile.TemporaryDirectory() as directory:
            path = Path(directory) / "checkpoint.json"
            save_checkpoint(model, path, {"epoch": 7})
            payload = json.loads(path.read_text(encoding="utf-8"))
            self.assertEqual(payload["schema"], 1)
            restored = Balam(2, 1, hidden_size=4)
            metadata = load_checkpoint(restored, path)
            self.assertEqual(metadata["epoch"], 7)
            self.assertEqual(restored(Tensor(self.x)).to_list(), expected)

    def test_som_checkpoint_round_trip(self):
        model = SoniSpros(2, units=3)
        with tempfile.TemporaryDirectory() as directory:
            path = Path(directory) / "som.json"
            save_checkpoint(model, path)
            restored = SoniSpros(2, units=3)
            load_checkpoint(restored, path)
            self.assertEqual(restored.weights, model.weights)

    def test_ensemble_and_gated_network_are_trainable(self):
        for model in (EVANJELLY(2, 1, hidden_size=4, members=2), Pbravanchio(2, 1, hidden_size=4),
                      BellAMI(2, 1, basis_count=4), UMenYART(2, 1, hidden_size=4)):
            result = Trainer(seed=6).fit(model, self.x, self.y, epochs=3, learning_rate=0.01)
            self.assertEqual(result.epochs_completed, 3)

    def test_invalid_shapes_fail_closed(self):
        with self.assertRaises(ValueError):
            Balam(2, 1)([[1.0]])
        with self.assertRaises(ValueError):
            create_model("not-a-model", 2, 1)


if __name__ == "__main__":
    unittest.main()