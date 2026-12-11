from __future__ import annotations

import tempfile
import unittest
from pathlib import Path

from reaper import Interpreter


class EnvironmentModifierPlusTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls) -> None:
        cls.module = (
            Path(__file__).resolve().parents[1]
            / "frameworks"
            / "environment_modifier_plus.rpr"
        ).resolve()
        cls.limits = "[1000000, 256, 100000, 1000000, 67108864, 64]"

    def run_expression(self, expression: str) -> list[str]:
        with tempfile.TemporaryDirectory() as directory:
            entry = Path(directory) / "check.rpr"
            source = (
                f'import "{self.module.as_posix()}" as envplus\n'
                f"emit {expression}\n"
            )
            entry.write_text(source, encoding="utf-8")
            output: list[str] = []
            Interpreter(output=output.append).run(source, str(entry))
            return output

    def test_default_state_is_valid_and_minimal(self) -> None:
        self.assertEqual(
            self.run_expression('envplus["environment_modifier_validate_state"](envplus["environment_modifier_default_state"]())'),
            ["true"],
        )
        self.assertEqual(
            self.run_expression('envplus["environment_modifier_status"](envplus["environment_modifier_default_state"](), envplus["environment_modifier_new_task"]("noop", ["cap.console.emit"], "reference-runtime", [], [1000000, 256, 100000, 1000000, 67108864, 64], "no change"))'),
            ["ready"],
        )

    def test_missing_capability_requires_approval(self) -> None:
        expression = (
            'envplus["environment_modifier_build_plan"]('
            'envplus["environment_modifier_default_state"](), '
            'envplus["environment_modifier_new_task"]("read", ["cap.filesystem.read"], "reference-runtime", [], '
            + self.limits
            + ', "read-only task"), '
            'envplus["environment_modifier_default_approval"]())[4]'
        )
        self.assertEqual(self.run_expression(expression), ["approval_required"])

    def test_approved_capability_can_be_previewed_verified_and_rolled_back(self) -> None:
        expression = (
            'make state := envplus["environment_modifier_default_state"]()\n'
            'make task := envplus["environment_modifier_new_task"]("read", ["cap.filesystem.read"], "reference-runtime", [], '
            + self.limits
            + ', "read-only task")\n'
            'make approval := [["cap.filesystem.read"], [], '
            + self.limits
            + ', ["allow-capability-grants"], "host-review"]\n'
            'make plan := envplus["environment_modifier_build_plan"](state, task, approval)\n'
            'make preview := envplus["environment_modifier_preview"](state, plan)\n'
            'emit plan[4]\n'
            'emit envplus["environment_modifier_verify"](preview[0], task)[0]\n'
            'emit envplus["environment_modifier_rollback"](preview[0], plan)[2][0]'
        )
        with tempfile.TemporaryDirectory() as directory:
            entry = Path(directory) / "check.rpr"
            source = f'import "{self.module.as_posix()}" as envplus\n' + expression + "\n"
            entry.write_text(source, encoding="utf-8")
            output: list[str] = []
            Interpreter(output=output.append).run(source, str(entry))
        self.assertEqual(output, ["ready", "true", "cap.console.emit"])

    def test_physical_device_is_never_a_generic_grant(self) -> None:
        expression = (
            'envplus["environment_modifier_validate_task"]('
            'envplus["environment_modifier_new_task"]("device", ["cap.device.physical"], "reference-runtime", [], '
            + self.limits
            + ', "physical access"))'
        )
        self.assertEqual(self.run_expression(expression), ["false"])

    def test_planned_feature_blocks_the_task(self) -> None:
        expression = (
            'envplus["environment_modifier_build_plan"]('
            'envplus["environment_modifier_default_state"](), '
            'envplus["environment_modifier_new_task"]("elf", [], "reference-runtime", ["feature.native.elf64"], '
            + self.limits
            + ', "ELF output"), envplus["environment_modifier_default_approval"]())[4]'
        )
        self.assertEqual(self.run_expression(expression), ["blocked"])

    def test_partial_feature_requires_explicit_acceptance(self) -> None:
        expression = (
            'envplus["environment_modifier_build_plan"]('
            'envplus["environment_modifier_default_state"](), '
            'envplus["environment_modifier_new_task"]("native", [], "reference-runtime", ["feature.native.c17.scalar"], '
            + self.limits
            + ', "native scalar subset"), '
            '[[], [], '
            + self.limits
            + ', ["allow-partial-features"], "host-review"])[4]'
        )
        self.assertEqual(self.run_expression(expression), ["ready"])

    def test_budget_above_approval_ceiling_is_blocked(self) -> None:
        expression = (
            'make state := ["reaper.environment-modifier-plus.v1", "reference-runtime", ["cap.console.emit"], [1000, 256, 100000, 1000000, 67108864, 64], 0, ["deny-implicit-host-effects"], "ready"]\\n'
            'make task := envplus["environment_modifier_new_task"]("larger", [], "reference-runtime", [], [2000, 256, 100000, 1000000, 67108864, 64], "larger step budget")\\n'
            'make approval := [[], [], [1500, 256, 100000, 1000000, 67108864, 64], ["allow-budget-growth"], "host-review"]\\n'
            'emit envplus["environment_modifier_build_plan"](state, task, approval)[4]'
        )
        with tempfile.TemporaryDirectory() as directory:
            entry = Path(directory) / "check.rpr"
            source = f'import "{self.module.as_posix()}" as envplus\\n' + expression + "\\n"
            entry.write_text(source, encoding="utf-8")
            output: list[str] = []
            Interpreter(output=output.append).run(source, str(entry))
        self.assertEqual(output, ["blocked"])

    def test_profile_switch_requires_explicit_approval(self) -> None:
        expression = (
            'envplus["environment_modifier_build_plan"]('
            'envplus["environment_modifier_default_state"](), '
            'envplus["environment_modifier_new_task"]("vm", [], "canonical-vm", [], '
            + self.limits
            + ', "run on canonical VM"), '
            '[[], ["canonical-vm"], '
            + self.limits
            + ', ["allow-profile-switch"], "host-review"])[4]'
        )
        self.assertEqual(self.run_expression(expression), ["ready"])

    def test_stale_plan_is_rejected(self) -> None:
        expression = (
            'make state := envplus["environment_modifier_default_state"]()\\n'
            'make task := envplus["environment_modifier_new_task"]("read", ["cap.filesystem.read"], "reference-runtime", [], '
            + self.limits
            + ', "read-only task")\\n'
            'make approval := [["cap.filesystem.read"], [], '
            + self.limits
            + ', ["allow-capability-grants"], "host-review"]\\n'
            'make plan := envplus["environment_modifier_build_plan"](state, task, approval)\\n'
            'make next := envplus["environment_modifier_apply_plan"](state, plan)\\n'
            'emit envplus["environment_modifier_preview"](next, plan) == nothing'
        )
        with tempfile.TemporaryDirectory() as directory:
            entry = Path(directory) / "check.rpr"
            source = f'import "{self.module.as_posix()}" as envplus\\n' + expression + "\\n"
            entry.write_text(source, encoding="utf-8")
            output: list[str] = []
            Interpreter(output=output.append).run(source, str(entry))
        self.assertEqual(output, ["true"])

    def test_opt_in_feature_requires_capability_and_acceptance(self) -> None:
        expression = (
            'make state := envplus["environment_modifier_default_state"]()\\n'
            'make task := envplus["environment_modifier_new_task"]("ffi", ["cap.native.ffi"], "reference-runtime", ["feature.native.ffi"], '
            + self.limits
            + ', "trusted native bridge")\\n'
            'make approval := [["cap.native.ffi"], [], '
            + self.limits
            + ', ["allow-capability-grants", "allow-opt-in-features"], "host-review"]\\n'
            'make cycle := envplus["environment_modifier_run_cycle"](state, task, approval)\\n'
            'emit cycle[0]\\n'
            'emit cycle[4][0]'
        )
        with tempfile.TemporaryDirectory() as directory:
            entry = Path(directory) / "check.rpr"
            source = f'import "{self.module.as_posix()}" as envplus\\n' + expression + "\\n"
            entry.write_text(source, encoding="utf-8")
            output: list[str] = []
            Interpreter(output=output.append).run(source, str(entry))
        self.assertEqual(output, ["prepared", "true"])

    def test_budget_growth_stays_inside_hard_limit(self) -> None:
        expression = (
            'envplus["environment_modifier_validate_task"]('
            'envplus["environment_modifier_new_task"]("more-steps", [], "reference-runtime", [], [1200000, 256, 100000, 1000000, 67108864, 64], "step budget"))'
        )
        self.assertEqual(self.run_expression(expression), ["false"])

    def test_workflow_rejects_commit_before_verification(self) -> None:
        self.assertEqual(
            self.run_expression('envplus["environment_modifier_transition_allowed"]("planned", "committed")'),
            ["false"],
        )
        self.assertEqual(
            self.run_expression('envplus["environment_modifier_transition_allowed"]("verified", "committed")'),
            ["true"],
        )


if __name__ == "__main__":
    unittest.main()
