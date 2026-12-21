from __future__ import annotations

import unittest

import reaper
from reaper import clife, transactions


class PublicPackageExportTests(unittest.TestCase):
    def test_every_declared_public_export_resolves(self):
        missing = [
            name for name in reaper.__all__
            if not hasattr(reaper, name)
        ]
        self.assertEqual(missing, [], f"unresolvable public exports: {missing}")

    def test_transaction_and_clife_snapshots_have_distinct_names(self):
        self.assertIs(reaper.Snapshot, transactions.Snapshot)
        self.assertIs(reaper.CLifeSnapshot, clife.Snapshot)


if __name__ == "__main__":
    unittest.main()
