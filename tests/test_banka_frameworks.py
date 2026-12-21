from __future__ import annotations
import json
from pathlib import Path
import unittest
from reaper.runtime import Interpreter
ROOT = Path(__file__).resolve().parents[1]
class BankaDomainFrameworkTests(unittest.TestCase):
    def test_manifest_and_sources(self) -> None:
        manifest = json.loads((ROOT / 'frameworks/banka/manifest.v1.json').read_text(encoding='utf-8'))
        self.assertEqual(manifest['canonical_language']['name'], 'Reaper')
        self.assertEqual(manifest['runtime']['host_dispatch'], 'disabled')
        self.assertEqual(manifest['runtime']['native_aot'], 'unsupported')
        self.assertEqual(manifest['foreign_dialects']['status'], 'catalogued-not-parsed')
        self.assertEqual(len(manifest['profiles']), 15)
        self.assertEqual(len({p['id'] for p in manifest['profiles']}), 15)
        self.assertEqual(len({p['slug'] for p in manifest['profiles']}), 15)
        for profile in manifest['profiles']:
            self.assertTrue((ROOT / profile['source']).is_file(), profile['source'])
            self.assertEqual(profile['maturity'], 'reference-runtime-only')
            self.assertEqual(profile['execution'], 'review-plan-only')
        self.assertTrue(all(v is True for v in manifest['safety'].values()))
    def test_smoke_fixture(self) -> None:
        path = ROOT / 'examples/banka_frameworks_smoke.rpr'
        output: list[str] = []
        Interpreter(output=output.append).run(path.read_text(encoding='utf-8'), filename=str(path))
        self.assertEqual(output, ['BANKA_DOMAIN_FRAMEWORKS_V1:PASS'])
if __name__ == '__main__':
    unittest.main()
