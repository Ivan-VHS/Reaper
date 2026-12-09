from __future__ import annotations

import unittest
from datetime import date, datetime, timedelta, timezone
from decimal import Decimal
from uuid import UUID

from reaper import Interpreter
from reaper.octa8_v2 import (
    Octa8Set, Octa8Typed, Octa8V2Error, octa8_annotate, octa8_ref,
    octa8_typed, octa8_v2_digest, octa8_v2_from_json, octa8_v2_pack,
    octa8_v2_to_json, octa8_v2_unpack, octa8_v2_validate,
)


class Octa8V2Tests(unittest.TestCase):
    def test_v1_style_primitives_and_semantic_scalars_round_trip(self):
        values = [
            None, True, -7, 2**60, 2**63, 1.25, "Reaper", b"octa",
            [1, "x"], {"b": 2, "a": False}, Decimal("19.9900"),
            date(2026, 12, 9),
            datetime(2026, 12, 9, 10, 15, tzinfo=timezone.utc),
            timedelta(milliseconds=500),
            UUID("550e8400-e29b-41d4-a716-446655440000"),
            {"reader", "writer"},
        ]
        for value in values:
            with self.subTest(value=value):
                envelope = octa8_v2_pack(value)
                self.assertTrue(octa8_v2_validate(envelope))
                restored = octa8_v2_unpack(envelope)
                if isinstance(value, (Decimal, date, datetime, timedelta, UUID)):
                    self.assertIsInstance(restored, Octa8Typed)
                    self.assertEqual(restored.type_name, envelope["root"]["kind"])
                elif isinstance(value, set):
                    self.assertEqual(restored, Octa8Set(("reader", "writer")))
                elif type(value) is int and not -(2**53 - 1) <= value <= 2**53 - 1:
                    self.assertEqual(restored, Octa8Typed("u64" if value > 2**63 - 1 else "i64", value))
                else:
                    self.assertEqual(restored, value)

    def test_fixed_width_integer_and_decimal_precision(self):
        envelope = octa8_v2_pack({
            "count": octa8_typed("u32", 4_000_000_000, {"unit": "items"}),
            "price": octa8_typed("decimal", Decimal("199.9900"), {"unit": "USD", "scale": 4}),
        })
        root = envelope["root"]["value"]
        self.assertEqual(root["count"]["type"], "u32")
        self.assertEqual(root["price"]["value"], "199.9900")
        self.assertEqual(root["price"]["meta"]["unit"], "USD")
        self.assertEqual(octa8_v2_unpack(envelope)["price"].value, Decimal("199.9900"))
        with self.assertRaises(Octa8V2Error):
            octa8_v2_pack(octa8_typed("i8", 128))

    def test_annotations_ids_and_internal_references(self):
        value = {
            "user": octa8_annotate({"id": "u-1"}, {"desc": "profile"}, "user"),
            "user_ref": octa8_ref("@user"),
            "direct_ref": octa8_ref("#/user/id"),
        }
        envelope = octa8_v2_pack(value, {"id": "profile-1", "source": "test"})
        self.assertEqual(envelope["doc"]["id"], "profile-1")
        self.assertTrue(octa8_v2_validate(envelope))
        with self.assertRaises(Octa8V2Error):
            octa8_v2_pack({"missing": octa8_ref("#/not-here")})
        with self.assertRaises(Octa8V2Error):
            octa8_v2_pack({"a": octa8_annotate(1, {}, "same"), "b": octa8_annotate(2, {}, "same")})

    def test_set_is_unique_and_canonically_sorted(self):
        first = octa8_v2_pack({"roles": {"writer", "reader"}})
        second = octa8_v2_pack({"roles": {"reader", "writer"}})
        self.assertEqual(octa8_v2_digest(first), octa8_v2_digest(second))
        self.assertEqual(octa8_v2_unpack(first)["roles"], Octa8Set(("reader", "writer")))
        with self.assertRaises(Octa8V2Error):
            octa8_v2_pack(octa8_typed("set", [1, 1]))
        annotated_duplicates = [
            octa8_annotate("same", {"source": "left"}, "left"),
            octa8_annotate("same", {"source": "right"}, "right"),
        ]
        with self.assertRaises(Octa8V2Error):
            octa8_v2_pack(octa8_typed("set", annotated_duplicates))

    def test_json_sidecar_round_trip_preserves_types_annotations_and_ids(self):
        envelope = octa8_v2_pack({
            "balance": octa8_typed("decimal", Decimal("1250.75"), {"unit": "EUR"}, "balance"),
            "last_login": datetime(2026, 12, 9, 9, 42, tzinfo=timezone.utc),
            "token": b"abc",
            "large_counter": 2**60,
        })
        projected = octa8_v2_to_json(envelope)
        restored = octa8_v2_from_json(projected)
        self.assertEqual(octa8_v2_digest(envelope), octa8_v2_digest(restored))
        self.assertEqual(projected["$octa8"]["types"]["/balance"], "decimal")
        self.assertEqual(projected["$octa8"]["annotations"]["/balance"]["unit"], "EUR")
        self.assertEqual(projected["data"]["large_counter"], str(2**60))
        self.assertEqual(projected["$octa8"]["types"]["/large_counter"], "i64")

    def test_invalid_shapes_ranges_dates_timezones_and_nonfinite_values_fail_closed(self):
        invalid = [
            {"schema": "wrong", "root": {"kind": "text", "value": "x"}},
            {"schema": "ivan-vhs.octa8.v2", "root": {"kind": "boolean", "value": 1}},
            {"schema": "ivan-vhs.octa8.v2", "root": {"kind": "datetime", "value": "2026-12-09T10:00:00"}},
            {"schema": "ivan-vhs.octa8.v2", "root": {"kind": "uuid", "value": "not-a-uuid"}},
            {"schema": "ivan-vhs.octa8.v2", "root": {"kind": "date", "value": "20261209"}},
            {"schema": "ivan-vhs.octa8.v2", "root": {"kind": "datetime", "value": "2026-12-09T10:00:00+00:00"}},
        ]
        for item in invalid:
            self.assertFalse(octa8_v2_validate(item))
        for value in (float("nan"), float("inf"), octa8_typed("i16", 40000), datetime(2026, 1, 1)):
            with self.assertRaises(Octa8V2Error):
                octa8_v2_pack(value)

    def test_cycles_are_rejected_with_explicit_reference_guidance(self):
        value = []
        value.append(value)
        with self.assertRaisesRegex(Octa8V2Error, "cyclic"):
            octa8_v2_pack(value)

    def test_reaper_language_builtins_work_in_treewalk_and_vm(self):
        source = (
            'make amount := octa8_typed("decimal", "199.99", {"unit": "USD"})\n'
            'make packed := amount :: octa8_v2_pack()\n'
            'assert(octa8_v2_validate(packed), "invalid OCTA-8 v2")\n'
            'make projected := packed :: octa8_v2_to_json()\n'
            'make restored := octa8_v2_from_json(projected)\n'
            'assert(octa8_v2_digest(packed) == octa8_v2_digest(restored), "sidecar digest changed")\n'
            'emit "ok"'
        )
        for engine in ("treewalk", "vm"):
            lines = []
            Interpreter(output=lines.append).run(source, engine=engine)
            self.assertEqual(lines, ["ok"])


if __name__ == "__main__":
    unittest.main()
