from __future__ import annotations
import json, threading, unittest
from types import SimpleNamespace
from urllib.error import HTTPError
from urllib.request import Request, urlopen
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

    def test_preflight_runs_policy_before_a_translation_job_is_created(self):
        body={"text":"Hello Reaper","source_lang":"English","target_lang":"Ukrainian","chunk_chars":4200}
        request=Request(self.base+"/api/preflight",data=json.dumps(body).encode("utf-8"),headers={"Content-Type":"application/json"},method="POST")
        with urlopen(request,timeout=2) as response:payload=json.load(response)
        self.assertTrue(payload["ok"])
        self.assertEqual(payload["policy"]["policy"],"kontexa.translation-policy.v1")
        self.assertIn(payload["backend"]["engine"],{"reaper-treewalk","host-compatibility"})

    def test_preflight_rejects_same_language_pair(self):
        body={"text":"Hello Reaper","source_lang":"English","target_lang":"english","chunk_chars":4200}
        request=Request(self.base+"/api/preflight",data=json.dumps(body).encode("utf-8"),headers={"Content-Type":"application/json"},method="POST")
        with self.assertRaises(HTTPError) as raised:urlopen(request,timeout=2)
        self.assertEqual(raised.exception.code,400)

if __name__=="__main__":unittest.main()
