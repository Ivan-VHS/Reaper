from __future__ import annotations

import unittest

from reaper.runtime import Interpreter


class SystemFunctionRuntimeTests(unittest.TestCase):
    def test_contract_graph_builtin_is_registered(self) -> None:
        output: list[str] = []
        interpreter = Interpreter(output=output.append)
        interpreter.run(
            'make report := _contract_graph_check([])\nemit report["ok"]'
        )
        self.assertEqual(output, ["True"])

    def test_list_and_fused_stream_fold_share_runtime_step_budget(self) -> None:
        output: list[str] = []
        interpreter = Interpreter(output=output.append, max_steps=200)
        interpreter.run(
            '''
craft add(accumulator, value) {
    yield accumulator + value
}
make total := [1, 2, 3, 4] :: stream() :: fold(0, add)
emit total
'''
        )
        self.assertEqual(output, ["10"])


if __name__ == "__main__":
    unittest.main()
