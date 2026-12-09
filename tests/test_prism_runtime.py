from __future__ import annotations

import unittest

from reaper import Interpreter
from reaper.errors import ReaperRuntimeError


class PrismRuntimeTests(unittest.TestCase):
    def capture(self, source: str, engine: str = "treewalk", **limits: int) -> list[str]:
        output: list[str] = []
        Interpreter(output=output.append, **limits).run(source, engine=engine)
        return output

    def test_saturate_tracks_both_anchors_and_rolls_back_to_osnova(self) -> None:
        source = """
        craft plus_one(value) { yield value + 1 }
        craft double(value) { yield value * 2 }
        make base := osnova({
            invariants: ["non_destructive", "deterministic_order", "traceable_steps"],
            max_steps: 4
        })
        make extra := vtoraya({ plus_one: plus_one, double: double })
        make lens := prism("arithmetic", base, extra, ["plus_one", "double"])
        make result := saturate(3, lens)
        emit result.value
        emit result.baseline
        emit result.status
        emit result.ledger[0].source
        emit result.ledger[1].capability
        emit inspect_saturation(result).completed_steps
        emit diff_against_osnova(result).changed
        emit rollback_to_osnova(result).value
        """
        expected = ["8", "3", "sealed", "vtoraya", "double", "2", "true", "3"]
        self.assertEqual(self.capture(source), expected)
        self.assertEqual(self.capture(source, engine="vm"), expected)

    def test_project_slice_preserves_lineage_and_saturates_the_selected_map(self) -> None:
        source = """
        craft add_score(value) {
            yield {
                name: value.name,
                score: value.score + 10
            }
        }
        make base := osnova({ max_steps: 2 })
        make extra := vtoraya({ add_score: add_score })
        make lens := prism("score_slice", base, extra, ["add_score"])
        make result := project_slice(
            { name: "Ada", score: 2, active: true },
            ["name", "score"],
            lens
        )
        emit result.kind
        emit result.value.name
        emit result.value.score
        emit result.lineage.source_kind
        emit result.lineage.selector.keys[0]
        emit inspect_saturation(result).completed_steps
        """
        expected = [
            "projected_slice", "Ada", "12", "map", "name", "1"
        ]
        self.assertEqual(self.capture(source), expected)
        self.assertEqual(self.capture(source, engine="vm"), expected)

    def test_project_slice_enforces_exact_map_keys_and_sequence_ranges(self) -> None:
        map_source = """
        craft identity(value) { yield value }
        make base := osnova({ max_steps: 1 })
        make extra := vtoraya({ identity: identity })
        make lens := prism("slice", base, extra)
        make result := project_slice({ a: 1, b: 2 }, ["b"], lens)
        emit result.value.b
        """
        self.assertEqual(self.capture(map_source), ["2"])
        self.assertEqual(self.capture(map_source, engine="vm"), ["2"])

        list_source = """
        craft identity(value) { yield value }
        make base := osnova({ max_steps: 1 })
        make extra := vtoraya({ identity: identity })
        make lens := prism("slice", base, extra)
        make result := project_slice([10, 20, 30, 40], { start: 1, stop: 3 }, lens)
        emit result.value
        emit result.lineage.selector.start
        """
        self.assertEqual(self.capture(list_source), ["[20, 30]", "1"])
        self.assertEqual(self.capture(list_source, engine="vm"), ["[20, 30]", "1"])

        invalid_source = """
        craft identity(value) { yield value }
        make base := osnova({ max_steps: 1 })
        make extra := vtoraya({ identity: identity })
        make lens := prism("slice", base, extra)
        emit project_slice([1, 2], { start: 0, stop: 3 }, lens).value
        """
        with self.assertRaisesRegex(ReaperRuntimeError, "0 <= start <= stop <= size"):
            self.capture(invalid_source)

    def test_osnova_requires_non_destructive_deterministic_invariants(self) -> None:
        with self.assertRaisesRegex(ReaperRuntimeError, "mandatory invariant"):
            self.capture('make base := osnova({ invariants: [] })')

    def test_refract_preserves_baseline_and_emits_ordered_beams(self) -> None:
        source = """
        craft read_left(value) { yield value.left }
        craft read_right(value) { yield value.right }
        make base := osnova({ max_steps: 3 })
        make extra := vtoraya({ left: read_left, right: read_right })
        make lens := prism("sides", base, extra, ["right", "left"])
        make result := refract({ left: 11, right: 22 }, lens)
        emit result.beams[0].facet
        emit result.beams[0].view
        emit result.beams[1].facet
        emit result.beams[1].view
        emit result.baseline.left
        """
        expected = ["right", "22", "left", "11", "11"]
        self.assertEqual(self.capture(source), expected)
        self.assertEqual(self.capture(source, engine="vm"), expected)

    def test_synthesize_uses_optional_secondary_scorer_and_formatter(self) -> None:
        source = """
        craft score(item) { yield item.rank }
        craft format(items) { yield first(items).name }
        craft normalize(value) { yield value }
        make base := osnova({ max_steps: 4 })
        make extra := vtoraya({
            normalize: normalize,
            score: score,
            format: format
        })
        make lens := prism("ranking", base, extra, ["normalize"])
        make result := synthesize([
            { name: "low", rank: 1 },
            { name: "high", rank: 9 },
            { name: "middle", rank: 5 }
        ], lens)
        emit result.ranked
        emit result.fragments[0].name
        emit result.value
        """
        expected = ["true", "high", "high"]
        self.assertEqual(self.capture(source), expected)
        self.assertEqual(self.capture(source, engine="vm"), expected)

    def test_guard_step_uses_explicit_vtoraya_fallback(self) -> None:
        source = """
        craft broken(value) { yield value / 0 }
        craft repair(value) { yield value + 7 }
        make base := osnova({ max_steps: 2 })
        make extra := vtoraya({ broken: broken, repair: repair })
        make lens := prism("guard", base, extra, [])
        make result := guard_step("broken", 5, lens, "repair")
        emit result.status
        emit result.value
        emit result.fallback
        """
        expected = ["fallback", "12", "repair"]
        self.assertEqual(self.capture(source), expected)
        self.assertEqual(self.capture(source, engine="vm"), expected)

    def test_guard_step_without_fallback_restores_original_state(self) -> None:
        source = """
        craft broken(value) { yield value / 0 }
        make base := osnova({ max_steps: 1 })
        make extra := vtoraya({ broken: broken })
        make lens := prism("guard", base, extra, [])
        make result := guard_step("broken", 5, lens)
        emit result.status
        emit result.value
        emit result.ledger[0].status
        """
        expected = ["rolled_back", "5", "failed"]
        self.assertEqual(self.capture(source), expected)
        self.assertEqual(self.capture(source, engine="vm"), expected)

    def test_bind_secondary_and_compose_prisms_extend_the_ordered_plan(self) -> None:
        source = """
        craft plus_one(value) { yield value + 1 }
        craft times_two(value) { yield value * 2 }
        craft plus_three(value) { yield value + 3 }
        make base := osnova({ max_steps: 5 })
        make left := prism("left", base, vtoraya({ add: plus_one }), ["add"])
        make bound := bind_secondary(left, "boost", plus_three)
        make right := prism("right", base, vtoraya({ double: times_two }), ["double"])
        make combined := compose_prisms(bound, right)
        make result := saturate(2, combined)
        emit result.prism
        emit result.value
        emit result.completed_steps
        """
        expected = ["left_right", "9", "3"]
        self.assertEqual(self.capture(source), expected)
        self.assertEqual(self.capture(source, engine="vm"), expected)

    def test_weave_functions_builds_a_valid_secondary_anchor(self) -> None:
        source = """
        craft plus_one(value) { yield value + 1 }
        craft double(value) { yield value * 2 }
        make base := osnova({ max_steps: 2 })
        make extra := weave_functions({ plus_one: plus_one }, { double: double })
        make lens := prism("woven", base, extra)
        emit saturate(3, lens).value
        """
        expected = ["8"]
        self.assertEqual(self.capture(source), expected)
        self.assertEqual(self.capture(source, engine="vm"), expected)

    def test_failed_saturation_returns_baseline_and_records_failed_step(self) -> None:
        source = """
        craft plus_one(value) { yield value + 1 }
        craft broken(value) { yield value / 0 }
        make base := osnova({ max_steps: 3, on_error: "rollback" })
        make extra := vtoraya({ plus_one: plus_one, broken: broken })
        make lens := prism("rollback", base, extra, ["plus_one", "broken"])
        make result := saturate(10, lens)
        emit result.status
        emit result.value
        emit result.completed_steps
        emit result.failed_capability
        emit inspect_saturation(result).capabilities
        """
        expected = ["rolled_back", "10", "1", "broken", "[plus_one, broken]"]
        self.assertEqual(self.capture(source), expected)
        self.assertEqual(self.capture(source, engine="vm"), expected)

    def test_preserve_type_and_map_keys_invariants_are_enforced(self) -> None:
        source = """
        craft drop_key(value) { yield { other: 2 } }
        make base := osnova({
            invariants: ["non_destructive", "preserve_type", "preserve_map_keys"],
            max_steps: 1
        })
        make extra := vtoraya({ drop: drop_key })
        make lens := prism("keys", base, extra)
        emit saturate({ required: 1 }, lens).status
        emit saturate({ required: 1 }, lens).value.required
        """
        expected = ["rolled_back", "1"]
        self.assertEqual(self.capture(source), expected)
        self.assertEqual(self.capture(source, engine="vm"), expected)

    def test_invalid_anchor_descriptors_and_unbounded_plans_fail_closed(self) -> None:
        cases = (
            ('make p := prism("missing", {}, {}, [])', "explicit osnova"),
            ('make b := osnova({ typo: true })', "unknown option"),
            ('make b := osnova({ invariants: ["invented"] })', "unsupported osnova invariant"),
            ('make s := vtoraya({ nope: 3 })', "expected a Reaper function"),
            ('make s := vtoraya({})', "at least one capability"),
            (
                'craft one(x) { yield x }\ncraft two(x) { yield x }\n'
                'make b := osnova({ max_steps: 1 })\n'
                'make s := vtoraya({ one: one, two: two })\n'
                'make p := prism("too_many", b, s, ["one", "two"])',
                "facet count exceeds osnova max_steps",
            ),
            (
                'craft one(x) { yield x }\nmake b := osnova({ max_steps: 1 })\n'
                'make s := vtoraya({ one: one })\nmake p := prism("too_many", b, s, ["one", "one"])',
                "must not contain duplicates",
            ),
            (
                'craft one(x) { yield x }\nmake b := osnova({ max_steps: 1 })\n'
                'make s := vtoraya({ one: one })\nmake p := prism("too_many", b, s, ["one", "missing"])',
                "unknown vtoraya facet",
            ),
        )
        for source, message in cases:
            with self.subTest(message=message):
                with self.assertRaisesRegex(ReaperRuntimeError, message):
                    self.capture(source)

    def test_raise_policy_propagates_failed_capability(self) -> None:
        source = """
        craft broken(value) { yield value / 0 }
        make base := osnova({ max_steps: 1, on_error: "raise" })
        make extra := vtoraya({ broken: broken })
        make lens := prism("strict", base, extra)
        emit saturate(2, lens).status
        """
        with self.assertRaisesRegex(ReaperRuntimeError, "prism 'strict' failed"):
            self.capture(source)
