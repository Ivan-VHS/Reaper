from __future__ import annotations
import json, threading, unittest
from types import SimpleNamespace
from urllib.request import urlopen
from kontexa.server import Handler, KontexaServer

class FeatureRegistryApiTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.server=KontexaServer(("127.0.0.1",0),Handler)
        cls.server.jobs=SimpleNamespace()
        cls.server.session_api_key=""
        cls.thread=threading.Thread(target=cls.server.serve_forever,daemon=True);cls.thread.start()
        cls.base=f"http://127.0.0.1:{cls.server.server_port}"
    @classmethod
    def tearDownClass(cls):
        cls.server.shutdown();cls.server.server_close();cls.thread.join(timeout=2)
    def test_feature_registry_has_one_hundred_ordered_entries(self):
        with urlopen(self.base+"/api/features",timeout=2) as response:payload=json.load(response)
        self.assertEqual(payload["schema"],"kontexa.feature-catalog.v1")
        self.assertEqual(len(payload["features"]),100)
        self.assertEqual([item["order"] for item in payload["features"]],list(range(1,101)))
        self.assertEqual(sum(payload["summary"][key] for key in ("implemented","partial","planned")),100)
    def test_backend_health_exposes_runtime_mode_without_secrets(self):
        with urlopen(self.base+"/api/backend",timeout=2) as response:payload=json.load(response)
        self.assertIn(payload["engine"],{"reaper-treewalk","host-compatibility"})
        self.assertNotIn("api_key",payload)

if __name__=="__main__":unittest.main()
