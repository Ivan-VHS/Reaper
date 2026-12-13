from __future__ import annotations

from pathlib import Path

import pytest

from reaper.studio_portfolio import (
    PORTFOLIO_PRODUCTS,
    get_product,
    portfolio_products,
    resolve_action,
    resolve_repository,
)


def test_portfolio_registers_all_nine_current_repositories() -> None:
    ids = [product.id for product in portfolio_products()]
    assert ids == [
        "reaper", "dak", "pytyliki", "oplague", "ventusample",
        "kaskad", "ynifed", "memento", "sam",
    ]
    assert len(ids) == len(set(ids)) == 9


def test_every_product_has_features_and_a_maturity_boundary() -> None:
    for product in PORTFOLIO_PRODUCTS:
        assert product.features
        assert product.maturity
        assert product.repository


def test_product_lookup_rejects_unknown_project() -> None:
    assert get_product("reaper").name == "Reaper"
    with pytest.raises(KeyError):
        get_product("not-a-project")


def test_repository_override_is_resolved_without_changing_process_cwd(tmp_path: Path, monkeypatch: pytest.MonkeyPatch) -> None:
    repo = tmp_path / "private-dak-checkout"
    repo.mkdir()
    monkeypatch.setenv("REAPER_REPO_DAK", str(repo))
    before = Path.cwd()
    assert resolve_repository("dak", workspace_root=tmp_path) == repo.resolve()
    assert Path.cwd() == before


def test_pytyliki_profile_uses_documented_json_cli_when_present(tmp_path: Path) -> None:
    repo = tmp_path / "Pytyliki"
    binary = repo / "build" / "Release" / "pytyliki-workbench-cli.exe"
    binary.parent.mkdir(parents=True)
    binary.write_text("placeholder", encoding="utf-8")

    action = resolve_action("pytyliki", "cpu-profile", workspace_root=tmp_path)
    assert action.available
    assert action.command == (str(binary.resolve()), "--profile", "--json")
    assert action.cwd == repo.resolve()


def test_sam_dry_run_is_explicitly_non_mutating(tmp_path: Path) -> None:
    repo = tmp_path / "SAM"
    script = repo / "scripts" / "fleet_automerge.sh"
    config = repo / ".github" / "federation-repos.json"
    script.parent.mkdir(parents=True)
    config.parent.mkdir(parents=True)
    script.write_text("#!/bin/sh\nexit 0\n", encoding="utf-8")
    config.write_text("{}", encoding="utf-8")

    action = resolve_action("sam", "fleet-dry-run", workspace_root=tmp_path, bash_path="/usr/bin/bash")
    assert action.available
    assert action.command == (
        "/usr/bin/bash", "scripts/fleet_automerge.sh", ".github/federation-repos.json"
    )
    assert action.environment["DRY_RUN"] == "1"


def test_package_inspection_rejects_missing_or_outside_input(tmp_path: Path) -> None:
    repo = tmp_path / "OPlague"
    repo.mkdir()
    missing = resolve_action("oplague", "inspect-package", workspace_root=tmp_path, input_path=tmp_path / "missing.udrv")
    assert not missing.available

    package = tmp_path / "driver.udrv"
    package.write_bytes(b"not a real package")
    inspector = repo / "tools" / "udrv_inspector.py"
    inspector.parent.mkdir(parents=True)
    inspector.write_text("# test fixture\n", encoding="utf-8")
    action = resolve_action("oplague", "inspect-package", workspace_root=tmp_path, input_path=package)
    assert action.available
    assert str(package.resolve()) in action.command

    outside = tmp_path.parent / "outside-driver.udrv"
    outside.write_bytes(b"outside")
    denied = resolve_action("oplague", "inspect-package", workspace_root=tmp_path, input_path=outside)
    assert not denied.available
    assert "inside the configured workspace" in denied.reason


def test_unknown_action_fails_closed() -> None:
    action = resolve_action("sam", "force-merge-all")
    assert not action.available
    assert "Unknown action" in action.reason


def test_catalog_is_immutable_from_callers() -> None:
    first = portfolio_products()
    second = portfolio_products()
    assert first is not second
    assert first == second


def test_dak_catalogue_preserves_preinstalled_app_maturity_and_audio_boundary() -> None:
    dak = get_product("dak")
    ids = {feature.id for feature in dak.features}
    assert {
        "sestem", "setupup", "orriganize", "abriganza", "olaab", "seu-beu",
        "love-il", "poi", "poi-2", "po-2", "gamecharager", "exedotexe",
        "beelzebul", "cockos", "concrete-thump",
    }.issubset(ids)
    assert next(feature for feature in dak.features if feature.id == "cockos").maturity.startswith("excluded")
    assert next(feature for feature in dak.features if feature.id == "concrete-thump").maturity.startswith("excluded")

@pytest.mark.parametrize(
    ("product_id", "relative_path", "arguments"),
    (
        ("dak", "build/desktop-native/Release/duckos-desktop.exe", ()),
        ("ventusample", "build/Release/VentuSample.exe", ()),
        ("memento", "build/desktop/Release/memento-desktop.exe", ()),
        ("ynifed", "desktop/ynifed_desktop.py", ()),
    ),
)
def test_verified_native_workbench_targets_are_launchable_when_present(
    tmp_path: Path,
    product_id: str,
    relative_path: str,
    arguments: tuple[str, ...],
) -> None:
    import sys

    repo = tmp_path / get_product(product_id).repository
    target = repo / relative_path
    target.parent.mkdir(parents=True, exist_ok=True)
    target.write_text("# local test fixture\\n", encoding="utf-8")

    action = resolve_action(product_id, "open-workbench", workspace_root=tmp_path)
    assert action.available
    assert action.cwd == repo.resolve()
    if target.suffix.lower() == ".exe":
        assert action.command == (str(target.resolve()), *arguments)
    else:
        assert action.command == (sys.executable, str(target))
