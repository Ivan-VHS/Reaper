from __future__ import annotations

import argparse
import sys
from pathlib import Path

from . import __version__
from .core import Installer, InstallerError, default_install_root, detect_host, load_catalog


def _add_install_options(parser: argparse.ArgumentParser) -> None:
    parser.add_argument("--include-prereleases", action="store_true", help="Allow preview and prerelease releases.")
    parser.add_argument("--require-checksum", action="store_true", help="Refuse assets without a GitHub-provided SHA-256 digest.")
    parser.add_argument("--install-root", type=Path, help="Override the per-user installation directory.")
    parser.add_argument("--dry-run", action="store_true", help="Resolve compatible packages without downloading or installing them.")


def build_parser() -> argparse.ArgumentParser:
    parser = argparse.ArgumentParser(
        prog="ivhs-installer",
        description="Download and install published Ivan-VHS application packages on the current host OS.",
    )
    parser.add_argument("--version", action="version", version=f"IVHS-Installer {__version__}")
    subparsers = parser.add_subparsers(dest="command", required=True)

    subparsers.add_parser("platform", help="Show the detected OS and architecture.")
    subparsers.add_parser("catalog", help="List applications managed by IVHS-Installer.")

    list_parser = subparsers.add_parser("list", help="Show applications with a compatible published package.")
    list_parser.add_argument("--include-prereleases", action="store_true", help="Include preview and prerelease releases.")

    install_parser = subparsers.add_parser("install", help="Install one application from its GitHub Release.")
    install_parser.add_argument("product_id", help="Application id from `ivhs-installer catalog`.")
    _add_install_options(install_parser)

    all_parser = subparsers.add_parser("install-all", help="Install every catalog application with a compatible package.")
    _add_install_options(all_parser)
    return parser


def _print_catalog() -> None:
    for product in load_catalog():
        print(f"{product.product_id:24} {product.name} — {product.repository}")
        if product.description:
            print(f"  {product.description}")


def _print_selection(installer: Installer, product_id: str, include_prereleases: bool) -> None:
    product = installer.get_product(product_id)
    selection = installer.resolve(product, include_prereleases)
    fallback = " (newest compatible release; newer release has no matching asset)" if selection.used_older_release else ""
    channel = "preview" if selection.prerelease else "stable"
    print(f"{product.name}: {selection.tag} [{channel}]{fallback}")
    print(f"  Asset: {selection.asset.name} ({selection.asset.size:,} bytes)")
    print(f"  Target: {installer.install_root / product.product_id / selection.tag}")
    if selection.asset.digest:
        print("  Publisher SHA-256: available")
    else:
        print("  Publisher SHA-256: not published; installer will record a local hash")


def _install_one(installer: Installer, product_id: str, args: argparse.Namespace) -> None:
    if args.dry_run:
        _print_selection(installer, product_id, args.include_prereleases)
        return
    result = installer.install(product_id, args.include_prereleases, args.require_checksum)
    if result.already_installed:
        print(f"Already installed: {result.product.name} {result.tag} at {result.install_path}")
    else:
        trust = "publisher checksum verified" if result.checksum_verified else "local SHA-256 recorded; publisher digest unavailable"
        print(f"Installed: {result.product.name} {result.tag}")
        print(f"  Location: {result.install_path}")
        print(f"  Asset: {result.asset_name}")
        print(f"  Integrity: {trust} ({result.sha256})")
        print("  Package scripts were not executed.")


def main(argv: list[str] | None = None) -> int:
    parser = build_parser()
    args = parser.parse_args(argv)
    try:
        if args.command == "platform":
            host = detect_host()
            print(f"{host.os_name} / {host.architecture} ({host.key})")
            print(f"Install root: {default_install_root(host)}")
            return 0
        if args.command == "catalog":
            _print_catalog()
            return 0

        host = detect_host()
        installer = Installer(host=host, install_root=getattr(args, "install_root", None))
        if args.command == "list":
            available = 0
            for product in installer.products:
                try:
                    selection = installer.resolve(product, args.include_prereleases)
                    channel = "preview" if selection.prerelease else "stable"
                    print(f"[available] {product.product_id:24} {selection.tag:20} {selection.asset.name} ({channel})")
                    available += 1
                except InstallerError as exc:
                    print(f"[unavailable] {product.product_id:24} {exc}")
            print(f"\n{available}/{len(installer.products)} applications have a compatible published package for {host.key}.")
            return 0 if available else 2

        if args.command == "install":
            _install_one(installer, args.product_id, args)
            return 0

        if args.command == "install-all":
            succeeded = 0
            failed = 0
            for product in installer.products:
                try:
                    _install_one(installer, product.product_id, args)
                    succeeded += 1
                except (InstallerError, OSError) as exc:
                    failed += 1
                    print(f"[skipped] {product.name}: {exc}", file=sys.stderr)
            print(f"\nInstall-all summary: {succeeded} succeeded/already installed, {failed} unavailable or failed.")
            return 1 if failed else 0

    except (InstallerError, OSError) as exc:
        print(f"ivhs-installer: {exc}", file=sys.stderr)
        return 1
    parser.error("Unknown command.")
    return 2
