from __future__ import annotations

import json
import unittest
from pathlib import Path


ROOT = Path(__file__).resolve().parents[1]
ROUTER_PATH = ROOT / '.vhs' / 'language-work-router.v1.json'
ROUTER_SCHEMA_PATH = ROOT / 'schemas' / 'vhs.language-work-router.v1.schema.json'
LOCAL_MAP_PATH = ROOT / '.vhs' / 'workstream-map.v1.json'
LOCAL_MAP_SCHEMA_PATH = ROOT / '.vhs' / 'workstream-map.v1.schema.json'
EXPECTED_IDENTITIES = {
    'pytyliki': 'low_level_systems_language',
    'oplag': 'cloud_oriented_language',
    'ventu': 'syntax_oriented_language',
    'reaper': 'general_purpose_systems_language',
    'ynifed': 'decision_context_language',
}
WORKSTREAMS = {
    'language-engineering',
    'hardware-native-engineering',
    'domain-integration-engineering',
}


class LanguageWorkRouterTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls) -> None:
        cls.router = json.loads(ROUTER_PATH.read_text(encoding='utf-8'))
        cls.router_schema = json.loads(ROUTER_SCHEMA_PATH.read_text(encoding='utf-8'))
        cls.local_map = json.loads(LOCAL_MAP_PATH.read_text(encoding='utf-8'))
        cls.local_map_schema = json.loads(LOCAL_MAP_SCHEMA_PATH.read_text(encoding='utf-8'))

    def test_central_registry_and_schema_are_valid(self) -> None:
        self.assertEqual(self.router_schema['$schema'], 'https://json-schema.org/draft/2020-12/schema')
        self.assertEqual(self.router_schema['properties']['version']['const'], '1.1.0')
        self.assertIn('language_tracks', self.router_schema['required'])
        self.assertIn('acceptance_cases', self.router_schema['required'])
        self.assertEqual(self.router['schema'], 'vhs.language-work-router.v1')
        self.assertEqual(self.router['version'], '1.1.0')

    def test_local_reaper_map_and_schema_are_valid(self) -> None:
        self.assertEqual(self.local_map_schema['$schema'], 'https://json-schema.org/draft/2020-12/schema')
        self.assertEqual(self.local_map_schema['properties']['version']['const'], '1.1.0')
        self.assertIn('language_track', self.local_map_schema['required'])
        self.assertEqual(self.local_map['repository'], 'Ivan-VHS/Reaper')

    def test_exactly_five_canonical_language_identities_are_registered(self) -> None:
        tracks = {item['id']: item for item in self.router['language_tracks']}
        self.assertEqual(set(tracks), set(EXPECTED_IDENTITIES))
        for language_id, identity in EXPECTED_IDENTITIES.items():
            with self.subTest(language=language_id):
                self.assertEqual(tracks[language_id]['identity'], identity)

    def test_language_identity_is_separate_from_implementation_maturity(self) -> None:
        tracks = {item['id']: item for item in self.router['language_tracks']}
        self.assertEqual(tracks['oplag']['maturity'], 'bootstrap')
        self.assertIn('no live provider api', ' '.join(tracks['oplag']['implementation_facts']).lower())
        self.assertEqual(tracks['ventu']['maturity'], 'specified_only')
        self.assertIn('not shipped', ' '.join(tracks['ventu']['implementation_facts']))
        self.assertEqual(tracks['ynifed']['maturity'], 'proposed')
        self.assertIn('parser/runtime is not shipped', ' '.join(tracks['ynifed']['implementation_facts']))

    def test_opl_and_oplag_are_distinct_language_surfaces(self) -> None:
        surfaces = {item['id']: item for item in self.router['embedded_language_surfaces']}
        self.assertEqual(surfaces['opl-inspection-dsl']['extension'], '.opl')
        self.assertEqual(surfaces['opl-inspection-dsl']['parent_track'], 'oplag')
        self.assertIn('not Oplag', surfaces['opl-inspection-dsl']['distinction'])
        self.assertEqual(surfaces['ventu-audio-script']['extension'], '.vas')
        self.assertIn('.vnt', surfaces['ventu-audio-script']['distinction'])

    def test_three_workstreams_are_exact_and_routes_use_only_them(self) -> None:
        declared = {item['id'] for item in self.router['workstreams']}
        self.assertEqual(declared, WORKSTREAMS)
        for route in self.router['routes']:
            self.assertIn(route['primary_workstream'], WORKSTREAMS)

    def test_route_priorities_are_unique_and_descending(self) -> None:
        priorities = [item['priority'] for item in self.router['routes']]
        self.assertEqual(priorities, sorted(priorities, reverse=True))
        self.assertEqual(len(priorities), len(set(priorities)))

    def test_all_acceptance_cases_match_their_canonical_route(self) -> None:
        routes = {item['id']: item for item in self.router['routes']}
        cases = self.router['acceptance_cases']
        self.assertGreaterEqual(len(cases), 10)
        self.assertEqual(len({item['id'] for item in cases}), len(cases))
        for case in cases:
            route = routes[case['expected_route']]
            with self.subTest(case=case['id']):
                self.assertEqual(case['primary_repository'], route['primary_repository'])
                self.assertEqual(case['primary_language'], route['primary_language'])
                self.assertEqual(case['primary_workstream'], route['primary_workstream'])
                self.assertEqual(case['supporting_repositories'], route['supporting_repositories'])

    def test_generic_hardware_request_defaults_to_pytyliki(self) -> None:
        route = next(item for item in self.router['routes'] if item['id'] == 'generic-hardware-improvement')
        self.assertEqual(route['primary_repository'], 'Ivan-VHS/Pytyliki')
        self.assertEqual(route['primary_language'], 'pytyliki')
        self.assertEqual(route['primary_workstream'], 'hardware-native-engineering')

    def test_specific_language_and_domain_routes_precede_generic_hardware(self) -> None:
        routes = {item['id']: item for item in self.router['routes']}
        generic_priority = routes['generic-hardware-improvement']['priority']
        for route_id in ('dak-os-integration', 'oplag-cloud-platform', 'ventu-syntax-engineering', 'read-only-device-driver-inspection'):
            with self.subTest(route=route_id):
                self.assertGreater(routes[route_id]['priority'], generic_priority)

    def test_one_primary_owner_and_versioned_handoffs_are_mandatory(self) -> None:
        contract = self.router['task_resolution_contract']
        self.assertTrue(contract['exactly_one_primary_workstream'])
        self.assertTrue(contract['exactly_one_primary_repository'])
        self.assertTrue(contract['exactly_one_primary_language_track'])
        self.assertTrue(contract['secondary_repositories_require_versioned_boundary'])
        self.assertTrue(contract['maturity_must_be_evidence_backed'])

    def test_all_five_repository_maps_are_registered(self) -> None:
        repos = {item['id']: item for item in self.router['repositories']}
        self.assertEqual(set(repos), {'pytyliki', 'oplague', 'ventusample', 'reaper', 'ynifed'})
        for repo in repos.values():
            self.assertEqual(repo['local_map_path'], '.vhs/workstream-map.v1.json')

    def test_agent_guidance_points_to_the_router_and_local_map(self) -> None:
        agents = (ROOT / 'AGENTS.md').read_text(encoding='utf-8')
        self.assertIn('LANGUAGE_WORK_ROUTER_V1.md', agents)
        self.assertIn('.vhs/workstream-map.v1.json', agents)


if __name__ == '__main__':
    unittest.main()
