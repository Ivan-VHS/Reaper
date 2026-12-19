from __future__ import annotations

import json

from reaper.recovery import CONTRACT, RecoveryStore, file_digest, text_digest


def test_recovery_snapshot_round_trips_atomically(tmp_path):
    source = tmp_path / "session.rpr"
    source.write_text("make value := 1\n", encoding="utf-8")
    store = RecoveryStore(tmp_path / "state" / "recovery.json")

    assert store.save("make value := 2\n", source, file_digest(source))
    snapshot = store.load()

    assert snapshot is not None
    assert snapshot.content == "make value := 2\n"
    assert snapshot.source_path == str(source)
    assert snapshot.baseline_digest == file_digest(source)
    assert snapshot.saved_at
    assert list((tmp_path / "state").glob("*.tmp")) == []


def test_recovery_rejects_wrong_contract_and_malformed_fields(tmp_path):
    path = tmp_path / "recovery.json"
    path.write_text(json.dumps({
        "contract": "wrong",
        "content": "draft",
        "source_path": None,
        "baseline_digest": None,
        "saved_at": "now",
    }), encoding="utf-8")
    assert RecoveryStore(path).load() is None

    path.write_text(json.dumps({
        "contract": CONTRACT,
        "content": "draft",
        "source_path": None,
        "baseline_digest": "not-a-hash",
        "saved_at": "now",
    }), encoding="utf-8")
    assert RecoveryStore(path).load() is None


def test_recovery_snapshot_is_bounded(tmp_path):
    store = RecoveryStore(tmp_path / "recovery.json")
    assert not store.save("x" * (8 * 1024 * 1024 + 1), None, None)
    assert store.load() is None


def test_clear_removes_only_the_recovery_snapshot(tmp_path):
    path = tmp_path / "recovery.json"
    store = RecoveryStore(path)
    assert store.save("draft", None, None)
    store.clear()
    assert store.load() is None


def test_file_digest_detects_external_changes(tmp_path):
    path = tmp_path / "source.rpr"
    path.write_text("version one", encoding="utf-8")
    original = file_digest(path)
    path.write_text("version two", encoding="utf-8")
    assert original is not None
    assert file_digest(path) != original
    assert text_digest("version one") == original
