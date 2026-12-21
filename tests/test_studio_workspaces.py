from __future__ import annotations

import unittest
from pathlib import Path, PurePosixPath

from reaper.studio_workspaces import (
    STUDIO_WORKSPACES,
    WORKSPACE_BY_ID,
    get_workspace,
)


class StudioWorkspacesTests(unittest.TestCase):
    def test_workspace_ids_are_unique_and_non_empty(self) -> None:
        ids = [workspace.id for workspace in STUDIO_WORKSPACES]
        self.assertEqual(len(ids), len(set(ids)))
        self.assertTrue(all(ids))

    def test_core_workspace_modules_are_registered(self) -> None:
        self.assertEqual(
            set(WORKSPACE_BY_ID),
            {"ide", "engine", "visual", "runtime", "embedded", "products", "research"},
        )

    def test_lookup_returns_the_canonical_workspace(self) -> None:
        self.assertIs(get_workspace("engine"), WORKSPACE_BY_ID["engine"])

    def test_unknown_workspace_is_rejected(self) -> None:
        with self.assertRaises(KeyError):
            get_workspace("not-a-real-workspace")

    def test_registered_source_paths_exist_in_repository(self) -> None:
        repository_root = Path(__file__).resolve().parents[1]
        missing = [
            source_path
            for workspace in STUDIO_WORKSPACES
            for source_path in workspace.source_paths
            if not (repository_root / source_path).is_file()
        ]
        self.assertEqual(missing, [])

    def test_source_paths_are_repository_relative_and_normalized(self) -> None:
        for workspace in STUDIO_WORKSPACES:
            for source_path in workspace.source_paths:
                path = PurePosixPath(source_path)
                self.assertFalse(path.is_absolute(), source_path)
                self.assertNotIn("..", path.parts, source_path)
                self.assertTrue(source_path, "empty source path")


if __name__ == "__main__":
    unittest.main()
