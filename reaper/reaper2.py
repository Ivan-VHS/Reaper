"""Reaper2 catalog and per-user package manager.

Bundled Reaper components are activated in the user's installation registry.
External ecosystem projects are installed as commit-pinned Git source trees.
No package is executed as part of installation.
"""
from __future__ import annotations

import argparse
import json
import os
import re
import shutil
import subprocess
import sys
import tempfile
import uuid
from datetime import datetime, timezone
from pathlib import Path
from typing import Any, Mapping, Sequence

from .apps import list_apps

CATALOG_FILE = Path(__file__).with_name("reaper2_catalog.v1.json")
STATE_SCHEMA = "reaper2.install-state.v1"
PACKAGE_ID = re.compile(r"^[a-z0-9]+(?:[._-][a-z0-9]+)*$")
REPOSITORY_ID = re.compile(r"^Ivan-VHS/[A-Za-z0-9_.-]+$")
COMMIT_ID = re.compile(r"^[0-9a-f]{40}$")
MAX_STATE_BYTES = 1024 * 1024
GIT_TIMEOUT_SECONDS = 300


class Reaper2Error(ValueError):
    """A catalog, package or installation operation failed."""


def _unique_object(pairs: list[tuple[str, Any]]) -> dict[str, Any]:
    result: dict[str, Any] = {}
    for key, value in pairs:
        if key in result:
            raise Reaper2Error(f"duplicate JSON key: {key}")
        result[key] = value
    return result


def _read_json(path: Path, maximum_bytes: int = MAX_STATE_BYTES) -> dict[str, Any]:
    if path.is_symlink():
        raise Reaper2Error(f"refusing symbolic-link metadata file: {path}")
    if not path.is_file():
        raise Reaper2Error(f"metadata file is not a regular file: {path}")
    if path.stat().st_size > maximum_bytes:
        raise Reaper2Error(f"metadata file exceeds {maximum_bytes} bytes: {path}")
    try:
        value = json.loads(
            path.read_text(encoding="utf-8"),
            object_pairs_hook=_unique_object,
            parse_constant=lambda item: (_ for _ in ()).throw(
                Reaper2Error(f"non-finite JSON value is not permitted: {item}")
            ),
        )
    except (OSError, UnicodeError, json.JSONDecodeError) as error:
        raise Reaper2Error(f"cannot read JSON metadata {path}: {error}") from error
    if not isinstance(value, dict):
        raise Reaper2Error(f"JSON metadata root must be an object: {path}")
    return value


def resolve_install_order(
    packages: Mapping[str, Mapping[str, Any]], requested: Sequence[str]
) -> list[str]:
    """Resolve dependencies into a stable dependency-first installation order."""
    ordered: list[str] = []
    visiting: set[str] = set()
    visited: set[str] = set()

    def visit(package_id: str) -> None:
        if package_id not in packages:
            raise Reaper2Error(f"unknown package or dependency: {package_id}")
        if package_id in visiting:
            raise Reaper2Error(f"dependency cycle includes: {package_id}")
        if package_id in visited:
            return
        visiting.add(package_id)
        dependencies = packages[package_id].get("dependencies", [])
        if not isinstance(dependencies, list) or any(
            not isinstance(dependency, str) for dependency in dependencies
        ):
            raise Reaper2Error(f"dependencies for {package_id} must be a list of package identifiers")
        for dependency in sorted(dependencies):
            visit(dependency)
        visiting.remove(package_id)
        visited.add(package_id)
        ordered.append(package_id)

    for package_id in requested:
        if not isinstance(package_id, str):
            raise Reaper2Error("package identifiers must be strings")
        visit(package_id)
    return ordered


def default_data_root() -> Path:
    """Return the platform's per-user Reaper2 data directory."""
    if os.name == "nt":
        base = os.environ.get("LOCALAPPDATA")
        return Path(base) / "Reaper2" if base else Path.home() / "AppData" / "Local" / "Reaper2"
    if sys.platform == "darwin":
        return Path.home() / "Library" / "Application Support" / "Reaper2"
    base = os.environ.get("XDG_DATA_HOME")
    return Path(base) / "Reaper2" if base else Path.home() / ".local" / "share" / "Reaper2"


class Reaper2Installer:
    """Safe per-user installer for bundled tools and pinned source checkouts."""

    def __init__(self, root: str | Path | None = None) -> None:
        self.root = Path(root).expanduser() if root is not None else default_data_root()
        if self.root.is_symlink():
            raise Reaper2Error("Reaper2 data root must not be a symbolic link")
        self.root.mkdir(parents=True, exist_ok=True)
        self.root = self.root.resolve()
        self.sources_dir = self.root / "sources"
        self.staging_dir = self.root / ".staging"
        for directory in (self.sources_dir, self.staging_dir):
            if directory.is_symlink():
                raise Reaper2Error(f"managed directory must not be a symbolic link: {directory}")
            directory.mkdir(parents=True, exist_ok=True)
        self.state_file = self.root / "installed.v1.json"
        if self.state_file.is_symlink():
            raise Reaper2Error("installation state must not be a symbolic link")
        self._packages = self._load_catalog()
        self._catalog = self._packages

    @staticmethod
    def _load_catalog() -> dict[str, dict[str, Any]]:
        try:
            source_catalog = _read_json(CATALOG_FILE)
        except Reaper2Error:
            raise
        if source_catalog.get("schema") != "reaper2.source-catalog.v1":
            raise Reaper2Error("unsupported Reaper2 source catalog schema")
        sources = source_catalog.get("sources")
        if not isinstance(sources, list):
            raise Reaper2Error("Reaper2 source catalog must contain a sources list")

        packages: dict[str, dict[str, Any]] = {
            "reaper-studio": {
                "id": "reaper-studio",
                "title": "Clo Reaper Studio",
                "category": "Development",
                "description": "The Reaper language workbench: editor, checks, execution and debugging.",
                "kind": "bundled",
                "version": "0.2.0",
                "entry_point": "reaper.desktop:main",
                "dependencies": [],
            }
        }

        for app in list_apps()["applications"]:
            app_id = str(app["id"])
            package_id = "tool-" + app_id.replace("_", "-")
            packages[package_id] = {
                "id": package_id,
                "title": str(app["title"]),
                "category": "Reaper tools",
                "description": str(app["description"]),
                "kind": "bundled",
                "version": "0.2.0",
                "app_id": app_id,
                "scope": str(app.get("scope", "")),
                "dependencies": [],
            }

        for source in sources:
            if not isinstance(source, dict):
                raise Reaper2Error("source catalog entries must be objects")
            package_id = source.get("id")
            repository = source.get("repository")
            commit = source.get("commit")
            if (
                not isinstance(package_id, str)
                or not PACKAGE_ID.fullmatch(package_id)
                or not isinstance(repository, str)
                or not REPOSITORY_ID.fullmatch(repository)
                or not isinstance(commit, str)
                or not COMMIT_ID.fullmatch(commit)
            ):
                raise Reaper2Error("source catalog contains an invalid package identity or pinned commit")
            if package_id in packages:
                raise Reaper2Error(f"duplicate Reaper2 package identifier: {package_id}")
            required_text = ("title", "category", "description", "version", "maturity")
            if any(not isinstance(source.get(key), str) or not source[key].strip() for key in required_text):
                raise Reaper2Error(f"source package metadata is incomplete: {package_id}")
            packages[package_id] = {
                **source,
                "kind": "source",
                "dependencies": [],
            }
        return packages

    def catalog(self) -> list[dict[str, Any]]:
        """Return the catalog with current installation status."""
        installed = self._load_state()["installed"]
        result = []
        for package_id in sorted(self._packages):
            item = dict(self._packages[package_id])
            item["installed"] = package_id in installed
            item["installed_record"] = installed.get(package_id)
            result.append(item)
        return result

    def installed(self) -> dict[str, dict[str, Any]]:
        """Return validated installed-package records."""
        return dict(self._load_state()["installed"])

    def install_many(self, package_ids: Sequence[str]) -> list[dict[str, Any]]:
        if isinstance(package_ids, (str, bytes)):
            raise Reaper2Error("install_many expects a sequence of package identifiers")
        order = resolve_install_order(self._packages, package_ids)
        results: list[dict[str, Any]] = []
        for package_id in order:
            package = self._packages[package_id]
            state = self._load_state()
            previous = state["installed"].get(package_id)
            if package["kind"] == "bundled":
                record = self._bundled_record(package)
                if (
                    previous
                    and previous.get("kind") == "bundled"
                    and previous.get("version") == package["version"]
                    and previous.get("app_id") == package.get("app_id")
                ):
                    results.append({"id": package_id, "status": "already-installed"})
                    continue
                state["installed"][package_id] = record
                self._save_state(state)
                results.append({"id": package_id, "status": "activated"})
                continue

            commit = package["commit"]
            if previous and previous.get("commit") == commit and self._source_matches(package, previous):
                results.append({"id": package_id, "status": "already-installed"})
                continue

            target, backup = self._stage_source(package, previous)
            record = self._source_record(package, target)
            state["installed"][package_id] = record
            try:
                self._save_state(state)
            except Exception:
                self._remove_tree(target)
                if backup is not None and backup.exists():
                    os.replace(backup, target)
                raise
            if backup is not None:
                self._remove_tree(backup)
            results.append({
                "id": package_id,
                "status": "updated" if previous else "source-installed",
                "commit": commit,
                "path": str(target),
            })
        return results

    def update(self, package_ids: Sequence[str] | None = None) -> list[dict[str, Any]]:
        current = self._load_state()["installed"]
        selected = list(package_ids) if package_ids is not None else [
            package_id for package_id, record in current.items() if record.get("kind") == "source"
        ]
        return self.install_many(selected)

    def uninstall(self, package_id: str) -> dict[str, str]:
        if not isinstance(package_id, str) or package_id not in self._packages:
            raise Reaper2Error(f"unknown Reaper2 package: {package_id}")
        state = self._load_state()
        record = state["installed"].get(package_id)
        if record is None:
            return {"id": package_id, "status": "not-installed"}

        dependents = sorted(
            other_id
            for other_id, other_record in state["installed"].items()
            if package_id in self._packages.get(other_id, {}).get("dependencies", [])
        )
        if dependents:
            raise Reaper2Error(
                f"cannot remove {package_id}; installed packages depend on it: {', '.join(dependents)}"
            )

        if record.get("kind") == "source":
            target = self.sources_dir / package_id
            self._validate_managed_source_path(target, allow_missing=True)
            backup = self.staging_dir / f"remove-{package_id}-{uuid.uuid4().hex}"
            if target.exists():
                os.replace(target, backup)
            del state["installed"][package_id]
            try:
                self._save_state(state)
            except Exception:
                if backup.exists():
                    os.replace(backup, target)
                raise
            if backup.exists():
                self._remove_tree(backup)
        else:
            del state["installed"][package_id]
            self._save_state(state)
        return {"id": package_id, "status": "removed"}

    def verify(self) -> list[dict[str, str]]:
        state = self._load_state()
        results: list[dict[str, str]] = []
        for package_id, record in sorted(state["installed"].items()):
            package = self._packages.get(package_id)
            if package is None:
                results.append({"id": package_id, "status": "unknown-package"})
                continue
            if record.get("kind") == "bundled":
                results.append({"id": package_id, "status": "available" if package["kind"] == "bundled" else "catalog-kind-changed"})
                continue
            target = self.sources_dir / package_id
            try:
                self._validate_managed_source_path(target)
                if not target.is_dir():
                    raise Reaper2Error("source directory is missing")
                origin = self._run_git(["remote", "get-url", "origin"], target).strip()
                head = self._run_git(["rev-parse", "HEAD"], target).strip().lower()
                expected_origin = f"https://github.com/{package['repository']}.git"
                if origin != expected_origin:
                    raise Reaper2Error("Git origin differs from the catalog repository")
                if head != record.get("commit") or head != package["commit"]:
                    raise Reaper2Error("installed source revision differs from the pinned catalog commit")
                if self._source_changes(target):
                    raise Reaper2Error("source checkout contains local changes")
            except Reaper2Error as error:
                results.append({"id": package_id, "status": f"invalid: {error}"})
            else:
                results.append({"id": package_id, "status": "verified"})
        return results

    def _bundled_record(self, package: Mapping[str, Any]) -> dict[str, Any]:
        record: dict[str, Any] = {
            "kind": "bundled",
            "version": package["version"],
            "installed_at": self._now(),
        }
        if package.get("app_id"):
            record["app_id"] = package["app_id"]
        return record

    def _source_record(self, package: Mapping[str, Any], target: Path) -> dict[str, Any]:
        return {
            "kind": "source",
            "version": package["version"],
            "commit": package["commit"],
            "repository": package["repository"],
            "path": str(target.relative_to(self.root)),
            "installed_at": self._now(),
        }

    @staticmethod
    def _now() -> str:
        return datetime.now(timezone.utc).isoformat(timespec="seconds")

    def _load_state(self) -> dict[str, Any]:
        if not self.state_file.exists():
            return {"schema": STATE_SCHEMA, "version": 1, "installed": {}}
        state = _read_json(self.state_file)
        if state.get("schema") != STATE_SCHEMA or state.get("version") != 1:
            raise Reaper2Error("unsupported Reaper2 installation state")
        installed = state.get("installed")
        if not isinstance(installed, dict):
            raise Reaper2Error("installation state field 'installed' must be an object")
        for package_id, record in installed.items():
            if not isinstance(package_id, str) or not PACKAGE_ID.fullmatch(package_id) or not isinstance(record, dict):
                raise Reaper2Error("installation state contains an invalid package record")
            kind = record.get("kind")
            if kind not in {"bundled", "source"}:
                raise Reaper2Error(f"invalid installation kind for {package_id}")
            package = self._packages.get(package_id)
            if package is not None and kind != package["kind"]:
                raise Reaper2Error(f"installation kind does not match the catalog for {package_id}")
            if kind == "source":
                commit = record.get("commit")
                path = record.get("path")
                repository = record.get("repository")
                if (
                    not isinstance(commit, str)
                    or not COMMIT_ID.fullmatch(commit)
                    or path != f"sources/{package_id}"
                    or not isinstance(repository, str)
                    or not REPOSITORY_ID.fullmatch(repository)
                ):
                    raise Reaper2Error(f"source installation record is invalid for {package_id}")
                if package is not None and repository != package["repository"]:
                    raise Reaper2Error(f"source repository does not match the catalog for {package_id}")
        return {"schema": STATE_SCHEMA, "version": 1, "installed": dict(installed)}

    def _save_state(self, state: Mapping[str, Any]) -> None:
        payload = {
            "schema": STATE_SCHEMA,
            "version": 1,
            "installed": state["installed"],
        }
        encoded = (json.dumps(payload, ensure_ascii=False, indent=2, allow_nan=False) + "\n").encode("utf-8")
        descriptor, temporary_name = tempfile.mkstemp(
            prefix=".installed-", suffix=".tmp", dir=str(self.root)
        )
        try:
            if hasattr(os, "fchmod"):
                os.fchmod(descriptor, 0o600)
            with os.fdopen(descriptor, "wb") as stream:
                stream.write(encoded)
                stream.flush()
                os.fsync(stream.fileno())
            os.replace(temporary_name, self.state_file)
        except BaseException:
            try:
                os.unlink(temporary_name)
            except OSError:
                pass
            raise

    def _source_changes(self, target: Path) -> bool:
        """Return whether tracked or untracked checkout files differ from HEAD."""
        return bool(self._run_git(
            ["status", "--porcelain", "--untracked-files=all"], target
        ).strip())

    def _source_matches(self, package: Mapping[str, Any], record: Mapping[str, Any]) -> bool:
        target = self.sources_dir / str(package["id"])
        try:
            self._validate_managed_source_path(target)
            if not target.is_dir():
                return False
            origin = self._run_git(["remote", "get-url", "origin"], target).strip()
            head = self._run_git(["rev-parse", "HEAD"], target).strip().lower()
            return (
                origin == f"https://github.com/{package['repository']}.git"
                and head == package["commit"]
                and head == record.get("commit")
                and not self._source_changes(target)
            )
        except Reaper2Error:
            return False

    def _stage_source(
        self, package: Mapping[str, Any], previous: Mapping[str, Any] | None
    ) -> tuple[Path, Path | None]:
        git = shutil.which("git")
        if not git:
            raise Reaper2Error("Git is required to install source packages; install Git and retry")

        package_id = str(package["id"])
        target = self.sources_dir / package_id
        self._validate_managed_source_path(target, allow_missing=True)
        if target.exists() and previous is None:
            raise Reaper2Error(
                f"unmanaged source directory already exists for {package_id}; inspect it before installing"
            )
        if target.exists() and previous is not None:
            if previous.get("kind") != "source":
                raise Reaper2Error(f"existing source directory has no source installation record: {package_id}")
            if self._source_changes(target):
                raise Reaper2Error(
                    f"source checkout {package_id} has local changes; save or remove them before updating"
                )

        staging = Path(tempfile.mkdtemp(prefix=f"{package_id}-", dir=str(self.staging_dir)))
        backup: Path | None = None
        environment = os.environ.copy()
        environment.update({
            "GIT_CONFIG_NOSYSTEM": "1",
            "GIT_CONFIG_GLOBAL": os.devnull,
            "GIT_TERMINAL_PROMPT": "0",
            "GIT_LFS_SKIP_SMUDGE": "1",
        })
        remote = f"https://github.com/{package['repository']}.git"
        try:
            self._run_git(["init", "--quiet"], staging, git=git, env=environment)
            self._run_git(["remote", "add", "origin", remote], staging, git=git, env=environment)
            self._run_git(
                ["fetch", "--depth", "1", "--no-tags", "origin", str(package["commit"])],
                staging, git=git, env=environment,
            )
            self._run_git(["checkout", "--quiet", "--detach", "FETCH_HEAD"], staging, git=git, env=environment)
            head = self._run_git(["rev-parse", "HEAD"], staging, git=git, env=environment).strip().lower()
            origin = self._run_git(["remote", "get-url", "origin"], staging, git=git, env=environment).strip()
            if head != package["commit"] or origin != remote:
                raise Reaper2Error("Git checkout does not match the pinned repository and commit")
            if target.exists():
                backup = self.staging_dir / f"backup-{package_id}-{uuid.uuid4().hex}"
                os.replace(target, backup)
            try:
                os.replace(staging, target)
            except BaseException:
                if backup is not None and backup.exists():
                    os.replace(backup, target)
                raise
            return target, backup
        except BaseException:
            if staging.exists():
                self._remove_tree(staging)
            raise

    def _run_git(
        self,
        arguments: Sequence[str],
        cwd: Path,
        *,
        git: str | None = None,
        env: Mapping[str, str] | None = None,
    ) -> str:
        executable = git or shutil.which("git")
        if not executable:
            raise Reaper2Error("Git executable is unavailable")
        environment = dict(env) if env is not None else os.environ.copy()
        environment.setdefault("GIT_TERMINAL_PROMPT", "0")
        command = [executable, "-C", str(cwd), *arguments]
        try:
            result = subprocess.run(
                command,
                cwd=str(cwd),
                env=environment,
                stdout=subprocess.PIPE,
                stderr=subprocess.PIPE,
                text=True,
                encoding="utf-8",
                errors="replace",
                timeout=GIT_TIMEOUT_SECONDS,
                check=False,
            )
        except (OSError, subprocess.TimeoutExpired) as error:
            raise Reaper2Error(f"Git operation failed: {error}") from error
        if result.returncode != 0:
            detail = (result.stderr or result.stdout or "no diagnostic output").strip()
            raise Reaper2Error(f"Git command failed ({result.returncode}): {detail[:800]}")
        return result.stdout

    def _validate_managed_source_path(self, target: Path, *, allow_missing: bool = False) -> None:
        if target.is_symlink():
            raise Reaper2Error(f"managed source path must not be a symbolic link: {target}")
        if not target.exists() and allow_missing:
            return
        if not target.exists() or not target.is_dir():
            if allow_missing:
                return
            raise Reaper2Error(f"managed source directory is missing: {target}")
        try:
            resolved = target.resolve(strict=True)
            parent = self.sources_dir.resolve(strict=True)
        except OSError as error:
            raise Reaper2Error(f"cannot resolve managed source path: {error}") from error
        if resolved.parent != parent:
            raise Reaper2Error("managed source path escapes the Reaper2 source directory")

    @staticmethod
    def _remove_tree(path: Path) -> None:
        if path.is_symlink():
            raise Reaper2Error(f"refusing to recursively remove a symbolic link: {path}")
        if path.exists():
            shutil.rmtree(path)


def build_parser() -> argparse.ArgumentParser:
    parser = argparse.ArgumentParser(
        prog="reaper2",
        description="Reaper2 ecosystem catalog, installer and launcher",
    )
    parser.add_argument("--root", help="override the per-user installation directory")
    commands = parser.add_subparsers(dest="command")
    commands.add_parser("gui", help="open the Reaper2 desktop launcher")
    listing = commands.add_parser("list", help="list available ecosystem packages")
    listing.add_argument("--installed-only", action="store_true")
    listing.add_argument("--json", action="store_true")
    install = commands.add_parser("install", help="install or activate selected packages")
    install.add_argument("package_ids", nargs="+")
    remove = commands.add_parser("remove", help="remove one installed package")
    remove.add_argument("package_id")
    update = commands.add_parser("update", help="update installed source packages to catalog pins")
    update.add_argument("package_ids", nargs="*")
    commands.add_parser("verify", help="verify installed source revisions and package state")
    return parser


def main(argv: list[str] | None = None) -> int:
    arguments = list(sys.argv[1:] if argv is None else argv)
    if not arguments:
        arguments = ["gui"]
    parser = build_parser()
    args = parser.parse_args(arguments)
    if args.command in {None, "gui"}:
        from .reaper2_ui import main as launch_gui
        return launch_gui(root=args.root)

    try:
        installer = Reaper2Installer(args.root)
        if args.command == "list":
            entries = installer.catalog()
            if args.installed_only:
                entries = [item for item in entries if item["installed"]]
            output: Any = entries
            if args.json:
                print(json.dumps(output, ensure_ascii=False, indent=2))
            else:
                for item in entries:
                    status = "installed" if item["installed"] else "available"
                    print(f"{item['id']:<24} {status:<10} {item['title']} [{item['kind']}]")
            return 0
        if args.command == "install":
            output = installer.install_many(args.package_ids)
        elif args.command == "remove":
            output = installer.uninstall(args.package_id)
        elif args.command == "update":
            output = installer.update(args.package_ids or None)
        elif args.command == "verify":
            output = installer.verify()
            invalid = [item for item in output if item["status"] not in {"verified", "available"}]
            print(json.dumps(output, ensure_ascii=False, indent=2))
            return 1 if invalid else 0
        else:
            parser.error("unsupported Reaper2 command")
            return 2
        print(json.dumps(output, ensure_ascii=False, indent=2))
        return 0
    except (Reaper2Error, OSError, ValueError) as error:
        print(f"Reaper2: {error}", file=sys.stderr)
        return 2


if __name__ == "__main__":
    raise SystemExit(main())
