import unittest

from reaper.agency import (
    Action, AgencyError, HumanAgency, SharedOperation,
)


class HumanAgencyTests(unittest.TestCase):
    def test_timeline_undo_and_non_destructive_preview(self):
        agency = HumanAgency({"volume": 1})
        rev1 = agency.apply({"volume": 2}, actor="human", reason="adjust", at_ms=10)
        preview = agency.preview({"volume": 9}, expected_revision=rev1)
        self.assertEqual(agency.state()["volume"], 2)
        agency.commit_preview(preview["token"], actor="human", reason="trial accepted", at_ms=20)
        self.assertEqual(agency.state()["volume"], 9)
        agency.undo_to(rev1, actor="human", at_ms=30)
        self.assertEqual(agency.state()["volume"], 2)
        self.assertEqual([e["revision"] for e in agency.timeline()], [0, 1, 2, 3])

    def test_stale_preview_cannot_overwrite_newer_state(self):
        agency = HumanAgency({"x": 1})
        preview = agency.preview({"x": 2})
        agency.apply({"x": 3}, actor="human", reason="concurrent edit", at_ms=1)
        with self.assertRaises(AgencyError):
            agency.commit_preview(preview["token"], actor="human", reason="stale", at_ms=2)
        self.assertEqual(agency.state()["x"], 3)

    def test_open_export_round_trip_and_integrity(self):
        agency = HumanAgency({"name": "local"})
        agency.apply({"n": 4}, actor="human", reason="edit", at_ms=12)
        exported = agency.export_json()
        restored = HumanAgency.import_json(exported)
        self.assertEqual(restored.state(), agency.state())
        self.assertEqual(restored.timeline(), agency.timeline())
        with self.assertRaises(AgencyError):
            HumanAgency.import_json(exported.replace('"local"', '"tampered"'))

    def test_action_chain_and_irreversible_confirmation(self):
        agency = HumanAgency()
        sent = []
        agency.register_action(Action(
            "sum", ("a", "b"), ("total",), "local.compute", False,
            lambda values: {"total": values["a"] + values["b"]},
        ))
        agency.register_action(Action(
            "send", ("total",), ("receipt",), "external.send", True,
            lambda values: (sent.append(values["total"]) or {"receipt": "ok"}),
        ))
        result = agency.run_plan(["sum"], {"a": 2, "b": 3}, {"local.compute"})
        self.assertEqual(result["total"], 5)
        with self.assertRaises(AgencyError):
            agency.run_plan(["send"], {"total": 5}, {"external.send"})
        token = agency.propose("send", {"total": 5}, summary="Send report", at_ms=10)
        self.assertEqual(sent, [])
        with self.assertRaises(AgencyError):
            agency.confirm(token, human_confirmed=False, granted_capabilities={"external.send"})
        self.assertEqual(agency.confirm(token, human_confirmed=True,
                                        granted_capabilities={"external.send"}), {"receipt": "ok"})
        self.assertEqual(sent, [5])

    def test_collaboration_is_deterministic(self):
        agency = HumanAgency()
        result = agency.merge_operations([
            SharedOperation("deadline", "later", "zoe", 5),
            SharedOperation("deadline", "earlier", "amy", 5),
        ])
        self.assertEqual(result["deadline"], "later")
        agency.add_comment("doc-1", "amy", "Please review this section", 8)
        self.assertEqual(agency.export_json(), agency.export_json())

    def test_adaptive_ui_explanation_and_attention_budget(self):
        profile = HumanAgency.adaptive_profile(in_vehicle=True, noisy=True,
                                                visual_fatigue=True, one_hand=True)
        self.assertGreaterEqual(profile.minimum_target_px, 56)
        self.assertTrue(profile.voice_primary)
        self.assertTrue(profile.captions)
        explanation = HumanAgency.explain("approved", [
            {"name": "risk", "source": "scan:42", "weight": -0.9},
            {"name": "coverage", "source": "test:9", "weight": 0.2},
        ])
        self.assertEqual(explanation["factors"][0]["name"], "risk")
        self.assertEqual(agency_notify(), "deliver")

    def test_privacy_memory_and_extension_boundaries(self):
        agency = HumanAgency()
        agency.privacy_receipt(subject="session-1", field="location",
                               purpose="route preview", destination="local", at_ms=1)
        agency.remember("preferred-unit", "ms", subject="session-1", scope="audio",
                        expires_ms=100, consumers=["ventu"])
        self.assertEqual(agency.recall("preferred-unit", scope="audio",
                                       consumer="ventu", now_ms=50), "ms")
        with self.assertRaises(AgencyError):
            agency.recall("preferred-unit", scope="audio", consumer="oplague", now_ms=50)
        self.assertEqual(len(agency.privacy_report("session-1")), 1)
        agency.forget_subject("session-1")
        self.assertEqual(agency.privacy_report("session-1"), [])
        manifest = {"schema": "reaper.agency-extension.v1",
                    "capabilities": ["local.read"], "actions": ["inspect"]}
        self.assertEqual(HumanAgency.validate_extension(
            manifest, granted_capabilities={"local.read"}), ("inspect",))
        with self.assertRaises(AgencyError):
            HumanAgency.validate_extension(manifest, granted_capabilities=set())


def agency_notify():
    return HumanAgency().notify(notification_id="n1", day_key="2026-12-13",
                                urgency="normal", daily_budget=1)


if __name__ == "__main__":
    unittest.main()
