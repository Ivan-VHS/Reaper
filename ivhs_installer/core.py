from __future__ import annotations

import hashlib
import json
import os
import platform as host_platform
import re
import stat
import tarfile
import tempfile
import urllib.error
import urllib.parse
import urllib.request
import zipfile
from dataclasses import dataclass
from datetime import datetime, timezone
from pathlib import Path, PurePosixPath
from typing import Any, Iterable

API_ROOT = "https://api.github.com"
USER_AGENT = "IVHS-Installer/0.1.0 (+https://github.com/Ivan-VHS/Reaper)"
MAX_DOWNLOAD_BYTES = 2 * 1024 * 1024 * 1024
MAX_EXTRACTED_BYTES = 8 * 1024 * 1024 * 1024
MAX_ARCHIVE_ENTRIES = 100_000
DOWNLOAD_TIMEOUT_SECONDS = 60


class InstallerError(RuntimeError):
    """A user-facing installer failure with a safe, actionable message."""


@dataclass(frozen=True)
class HostPlatform:
    os_name: str
    architecture: str

    @property
    def key(self) -> str:
        return f"{self.os_name}-{self.architecture}"


@dataclass(frozen=True)
class Product:
    product_id: str
    name: str
    repository: str
    description: str


@dataclass(frozen=True)
class ReleaseAsset:
    name: str
    size: int
    download_url: str
    digest: str | None


@dataclass(frozen=True)
class ReleaseSelection:
    product: Product
    tag: str
    published_at: str
    prerelease: bool
    asset: ReleaseAsset
    used_older_release: bool = False
    checksum_asset: ReleaseAsset | None = None


@dataclass(frozen=True)
class InstallResult:
    product: Product
    tag: str
    install_path: Path
    asset_name: str
    sha256: str
    checksum_verified: bool
    already_installed: bool = False


def detect_host(system: str | None = None, machine: str | None = None) -> HostPlatform:
    system_value = (system or host_platform.system()).strip().lower()
    machine_value = (machine or host_platform.machine()).strip().lower()

    if system_value.startswith("win"):
        os_name = "windows"
    elif system_value in {"darwin", "mac", "macos", "osx"}:
        os_name = "macos"
    elif system_value:
        # Other Python-supported hosts use their exact native OS marker.
        if not re.fullmatch(r"[a-z0-9][a-z0-9_.-]{0,31}", system_value):
            raise InstallerError(f"Unsupported host OS identifier: {system_value!r}")
        os_name = system_value
    else:
        raise InstallerError("Unsupported host OS: unknown")

    aliases = {
        "x86_64": "x86_64", "amd64": "x86_64", "x64": "x86_64",
        "aarch64": "arm64", "arm64": "arm64",
        "i386": "x86", "i486": "x86", "i586": "x86", "i686": "x86",
    }
    architecture = aliases.get(machine_value)
    if architecture is None and re.fullmatch(r"[a-z0-9][a-z0-9_-]{0,31}", machine_value):
        architecture = machine_value
    if architecture is None:
        raise InstallerError(f"Unsupported host architecture: {machine_value or 'unknown'}")
    return HostPlatform(os_name, architecture)


def default_install_root(host: HostPlatform | None = None, home: Path | None = None) -> Path:
    host = host or detect_host()
    home = home or Path.home()
    if host.os_name == "windows":
        local_app_data = os.environ.get("LOCALAPPDATA")
        base = Path(local_app_data) if local_app_data else home / "AppData" / "Local"
        return base / "Programs" / "IVHS"
    if host.os_name == "macos":
        return home / "Applications" / "IVHS"
    return home / ".local" / "opt" / "ivhs"


def load_catalog() -> list[Product]:
    catalog_path = Path(__file__).with_name("catalog.json")
    try:
        raw = json.loads(catalog_path.read_text(encoding="utf-8"))
    except (OSError, json.JSONDecodeError) as exc:
        raise InstallerError(f"Cannot read the built-in IVHS product catalog: {exc}") from exc
    if raw.get("schema_version") != 1 or raw.get("publisher") != "Ivan-VHS":
        raise InstallerError("Unsupported or untrusted product catalog schema.")

    products: list[Product] = []
    seen_ids: set[str] = set()
    for item in raw.get("products", []):
        product_id = str(item.get("id", ""))
        repository = str(item.get("repository", ""))
        if not re.fullmatch(r"[a-z0-9][a-z0-9-]{1,63}", product_id):
            raise InstallerError(f"Invalid product id in catalog: {product_id!r}")
        if not re.fullmatch(r"Ivan-VHS/[A-Za-z0-9_.-]+", repository):
            raise InstallerError(f"Repository is outside the Ivan-VHS allowlist: {repository!r}")
        if product_id in seen_ids:
            raise InstallerError(f"Duplicate product id in catalog: {product_id}")
        seen_ids.add(product_id)
        products.append(Product(product_id, str(item["name"]), repository, str(item.get("description", ""))))
    if not products:
        raise InstallerError("The IVHS product catalog is empty.")
    return products


def _normalised_asset_tokens(name: str) -> set[str]:
    normalised = re.sub(r"[^a-z0-9]+", "-", name.lower()).strip("-")
    return {token for token in normalised.split("-") if token}


def is_portable_archive(name: str) -> bool:
    return name.lower().endswith((".zip", ".tar", ".tar.gz", ".tgz", ".tar.bz2", ".tbz2", ".tar.xz", ".txz"))


def asset_matches_platform(asset: dict[str, Any], host: HostPlatform) -> bool:
    name, size, url = str(asset.get("name", "")), asset.get("size", 0), asset.get("browser_download_url", "")
    if not name or not is_portable_archive(name):
        return False
    if not isinstance(size, int) or size <= 0 or size > MAX_DOWNLOAD_BYTES:
        return False
    if not isinstance(url, str) or not url:
        return False

    tokens = _normalised_asset_tokens(name)
    os_aliases = {
        "windows": {"windows", "win"},
        "linux": {"linux"},
        "macos": {"macos", "macosx", "darwin", "osx"},
    }.get(host.os_name, {host.os_name})
    arch_aliases = {
        "x86_64": {"x64", "amd64", "x86-64", "x86_64"},
        "arm64": {"arm64", "aarch64"},
        "x86": {"x86", "i386", "i686"},
    }.get(host.architecture, {host.architecture})
    return bool(tokens & os_aliases) and ("universal" in tokens or bool(tokens & arch_aliases))


def choose_compatible_asset(assets: Iterable[dict[str, Any]], host: HostPlatform) -> ReleaseAsset | None:
    candidates = [asset for asset in assets if asset_matches_platform(asset, host)]
    if not candidates:
        return None
    arch_aliases = {
        "x86_64": {"x64", "amd64", "x86-64", "x86_64"},
        "arm64": {"arm64", "aarch64"},
        "x86": {"x86", "i386", "i686"},
    }.get(host.architecture, {host.architecture})
    candidates.sort(
        key=lambda item: (
            bool(_normalised_asset_tokens(str(item.get("name", ""))) & arch_aliases),
            int(item.get("size", 0)),
        ),
        reverse=True,
    )
    chosen = candidates[0]
    return ReleaseAsset(
        str(chosen["name"]), int(chosen["size"]), str(chosen["browser_download_url"]),
        chosen.get("digest") if isinstance(chosen.get("digest"), str) else None,
    )


def select_release(product: Product, releases: Iterable[dict[str, Any]], host: HostPlatform,
                   include_prereleases: bool = False) -> ReleaseSelection | None:
    eligible = [
        release for release in releases
        if release.get("draft") is not True
        and (include_prereleases or release.get("prerelease") is not True)
    ]
    date = lambda item: str(item.get("published_at") or item.get("created_at") or "")
    eligible.sort(key=date, reverse=True)
    for index, release in enumerate(eligible):
        tag = str(release.get("tag_name", ""))
        if not re.fullmatch(r"[A-Za-z0-9][A-Za-z0-9._+-]{0,127}", tag):
            continue
        assets = release.get("assets", [])
        asset = choose_compatible_asset(assets, host)
        if asset:
            checksum_meta = next(
                (
                    item for item in assets
                    if item.get("name") == "SHA256SUMS.txt"
                    and isinstance(item.get("size"), int)
                    and 0 < item["size"] <= 1024 * 1024
                    and isinstance(item.get("browser_download_url"), str)
                ),
                None,
            )
            checksum_asset = (
                ReleaseAsset(
                    str(checksum_meta["name"]),
                    int(checksum_meta["size"]),
                    str(checksum_meta["browser_download_url"]),
                    checksum_meta.get("digest") if isinstance(checksum_meta.get("digest"), str) else None,
                )
                if checksum_meta else None
            )
            return ReleaseSelection(
                product, tag, date(release), release.get("prerelease") is True, asset, index > 0, checksum_asset
            )
    return None


def _validate_github_download_url(url: str) -> None:
    parsed = urllib.parse.urlparse(url)
    host = (parsed.hostname or "").lower()
    allowed = host == "github.com" or host == "githubusercontent.com" or host.endswith(".githubusercontent.com")
    if parsed.scheme != "https" or not allowed or parsed.username or parsed.password:
        raise InstallerError("Refusing a release asset URL outside trusted HTTPS GitHub download hosts.")


class _SafeDownloadRedirect(urllib.request.HTTPRedirectHandler):
    def redirect_request(self, req, fp, code, msg, headers, newurl):
        _validate_github_download_url(newurl)
        redirected = super().redirect_request(req, fp, code, msg, headers, newurl)
        if redirected:
            redirected.remove_header("Authorization")
            redirected.remove_header("Cookie")
        return redirected


class GitHubClient:
    def __init__(self, token: str | None = None, timeout: int = DOWNLOAD_TIMEOUT_SECONDS):
        self.token = token or os.environ.get("GH_TOKEN") or os.environ.get("GITHUB_TOKEN")
        self.timeout = timeout

    def _headers(self) -> dict[str, str]:
        headers = {"User-Agent": USER_AGENT, "Accept": "application/vnd.github+json",
                   "X-GitHub-Api-Version": "2022-11-28"}
        if self.token:
            headers["Authorization"] = f"Bearer {self.token}"
        return headers

    def list_releases(self, repository: str) -> list[dict[str, Any]]:
        if not re.fullmatch(r"Ivan-VHS/[A-Za-z0-9_.-]+", repository):
            raise InstallerError(f"Repository is not allowed: {repository}")
        request = urllib.request.Request(f"{API_ROOT}/repos/{repository}/releases?per_page=100",
                                         headers=self._headers())
        try:
            with urllib.request.urlopen(request, timeout=self.timeout) as response:
                payload = json.loads(response.read().decode("utf-8"))
        except urllib.error.HTTPError as exc:
            if exc.code == 404:
                raise InstallerError(f"No public release endpoint found for {repository}.") from exc
            if exc.code == 403:
                raise InstallerError("GitHub API rate limit or access restriction. Set GH_TOKEN and retry.") from exc
            raise InstallerError(f"GitHub release lookup failed for {repository}: HTTP {exc.code}.") from exc
        except (urllib.error.URLError, TimeoutError, UnicodeDecodeError, json.JSONDecodeError) as exc:
            raise InstallerError(f"Cannot retrieve releases for {repository}: {exc}") from exc
        if not isinstance(payload, list):
            raise InstallerError(f"GitHub returned an unexpected release catalog for {repository}.")
        return payload

    def download_asset(
        self,
        asset: ReleaseAsset,
        destination: Path,
        require_checksum: bool = False,
        fallback_sha256: str | None = None,
    ) -> tuple[str, bool]:
        _validate_github_download_url(asset.download_url)
        if asset.size <= 0 or asset.size > MAX_DOWNLOAD_BYTES:
            raise InstallerError(f"Asset size is outside the allowed download limit: {asset.name}")
        expected = asset.digest
        if expected:
            match = re.fullmatch(r"sha256:([0-9a-fA-F]{64})", expected)
            if not match:
                raise InstallerError(f"Unsupported or malformed GitHub asset digest for {asset.name}.")
            expected = match.group(1).lower()
        if fallback_sha256:
            if not re.fullmatch(r"[0-9a-fA-F]{64}", fallback_sha256):
                raise InstallerError(f"Malformed SHA-256 sidecar entry for {asset.name}.")
            fallback = fallback_sha256.lower()
            if expected and expected != fallback:
                raise InstallerError(f"GitHub digest and SHA256SUMS.txt disagree for {asset.name}.")
            expected = expected or fallback
        if require_checksum and not expected:
            raise InstallerError(
                f"{asset.name} has neither a GitHub asset digest nor a matching SHA256SUMS.txt entry."
            )

        # Public release assets need no API token. Do not forward credentials to the CDN.
        request = urllib.request.Request(asset.download_url, headers={"User-Agent": USER_AGENT,
                                                                       "Accept": "application/octet-stream"})
        opener = urllib.request.build_opener(_SafeDownloadRedirect())
        digest, received = hashlib.sha256(), 0
        try:
            with opener.open(request, timeout=self.timeout) as response, destination.open("wb") as output:
                content_length = response.headers.get("Content-Length")
                if content_length and int(content_length) > MAX_DOWNLOAD_BYTES:
                    raise InstallerError("Release asset exceeds the maximum download size.")
                while True:
                    chunk = response.read(1024 * 1024)
                    if not chunk:
                        break
                    received += len(chunk)
                    if received > MAX_DOWNLOAD_BYTES or received > asset.size + 1024 * 1024:
                        raise InstallerError("Download exceeded its declared or configured size limit.")
                    output.write(chunk)
                    digest.update(chunk)
        except InstallerError:
            raise
        except (urllib.error.URLError, OSError, ValueError, TimeoutError) as exc:
            raise InstallerError(f"Download failed for {asset.name}: {exc}") from exc
        if received != asset.size:
            raise InstallerError(f"Downloaded size mismatch for {asset.name}: expected {asset.size}, received {received}.")
        actual = digest.hexdigest()
        if expected and actual != expected:
            raise InstallerError(f"SHA-256 verification failed for {asset.name}.")
        return actual, bool(expected)


def _read_release_checksum(checksum_path: Path, asset_name: str) -> str:
    try:
        lines = checksum_path.read_text(encoding="ascii").splitlines()
    except (OSError, UnicodeDecodeError) as exc:
        raise InstallerError(f"Cannot read the release checksum file: {exc}") from exc
    matches = []
    for line in lines:
        match = re.fullmatch(r"([0-9a-fA-F]{64})\\s+\\*?(.+)", line.strip())
        if match and match.group(2) == asset_name:
            matches.append(match.group(1).lower())
    if len(matches) != 1:
        raise InstallerError(
            f"SHA256SUMS.txt must contain exactly one SHA-256 entry for {asset_name}."
        )
    return matches[0]


def _safe_archive_path(root: Path, member_name: str) -> Path:
    if not member_name or "\x00" in member_name:
        raise InstallerError("Archive contains an empty or invalid path.")
    normalised = member_name.replace("\\", "/")
    if normalised.startswith("/") or re.match(r"^[A-Za-z]:", normalised):
        raise InstallerError(f"Archive contains an absolute path: {member_name!r}")
    pure = PurePosixPath(normalised)
    if any(part == ".." for part in pure.parts):
        raise InstallerError(f"Archive path traversal rejected: {member_name!r}")
    parts = [part for part in pure.parts if part not in {"", "."}]
    if not parts:
        raise InstallerError("Archive contains a path that resolves to its extraction root.")
    target = root.joinpath(*parts)
    try:
        target.resolve().relative_to(root.resolve())
    except ValueError as exc:
        raise InstallerError(f"Archive path escapes the installation directory: {member_name!r}") from exc
    return target


def _copy_limited(source, destination: Path, total: int, member_size: int) -> int:
    if member_size < 0 or total + member_size > MAX_EXTRACTED_BYTES:
        raise InstallerError("Archive exceeds the maximum expanded size.")
    written = 0
    with destination.open("xb") as output:
        while chunk := source.read(1024 * 1024):
            written += len(chunk)
            if total + written > MAX_EXTRACTED_BYTES or written > member_size:
                raise InstallerError("Archive expanded beyond its declared or configured size.")
            output.write(chunk)
    if written != member_size:
        raise InstallerError("Archive member size does not match its declared size.")
    return written


def _safe_file_mode(mode: int) -> int:
    return 0o644 | (mode & 0o111)


def extract_archive(archive_path: Path, destination: Path) -> int:
    destination.mkdir(parents=True, exist_ok=True)
    total = 0
    if zipfile.is_zipfile(archive_path):
        try:
            with zipfile.ZipFile(archive_path) as archive:
                infos = archive.infolist()
                if len(infos) > MAX_ARCHIVE_ENTRIES:
                    raise InstallerError("Archive contains too many entries.")
                for info in infos:
                    target = _safe_archive_path(destination, info.filename)
                    mode = (info.external_attr >> 16) & 0xFFFF
                    kind = stat.S_IFMT(mode)
                    if kind == stat.S_IFLNK or kind not in {0, stat.S_IFREG, stat.S_IFDIR}:
                        raise InstallerError(f"Archive contains a link or special file: {info.filename!r}")
                    if info.is_dir():
                        target.mkdir(parents=True, exist_ok=True)
                        continue
                    if target.exists():
                        raise InstallerError(f"Archive contains a duplicate path: {info.filename!r}")
                    target.parent.mkdir(parents=True, exist_ok=True)
                    with archive.open(info, "r") as source:
                        total += _copy_limited(source, target, total, info.file_size)
                    target.chmod(_safe_file_mode(mode))
            return total
        except (zipfile.BadZipFile, RuntimeError, OSError) as exc:
            if isinstance(exc, InstallerError):
                raise
            raise InstallerError(f"Cannot safely extract ZIP archive: {exc}") from exc

    try:
        with tarfile.open(archive_path, mode="r:*") as archive:
            members = archive.getmembers()
            if len(members) > MAX_ARCHIVE_ENTRIES:
                raise InstallerError("Archive contains too many entries.")
            for member in members:
                target = _safe_archive_path(destination, member.name)
                if member.isdir():
                    target.mkdir(parents=True, exist_ok=True)
                    continue
                if not member.isfile():
                    raise InstallerError(f"Archive contains a link or special file: {member.name!r}")
                if target.exists():
                    raise InstallerError(f"Archive contains a duplicate path: {member.name!r}")
                target.parent.mkdir(parents=True, exist_ok=True)
                source = archive.extractfile(member)
                if source is None:
                    raise InstallerError(f"Cannot read archive member: {member.name!r}")
                with source:
                    total += _copy_limited(source, target, total, member.size)
                target.chmod(_safe_file_mode(member.mode))
        return total
    except InstallerError:
        raise
    except (tarfile.TarError, OSError, EOFError) as exc:
        raise InstallerError(f"Cannot safely extract archive: {exc}") from exc


def _read_optional_app_manifest(
    payload: Path,
    product: Product,
    host: HostPlatform,
    expected_version: str | None = None,
    required: bool = False,
) -> str | None:
    manifest_path = payload / "ivhs-app.json"
    if not manifest_path.exists():
        if required:
            raise InstallerError(f"Standard IVHS package for {product.name} is missing ivhs-app.json.")
        return None
    try:
        manifest = json.loads(manifest_path.read_text(encoding="utf-8"))
    except (OSError, json.JSONDecodeError) as exc:
        raise InstallerError(f"Invalid ivhs-app.json in {product.name}: {exc}") from exc

    if (
        manifest.get("schema") != "ivhs.application-release"
        or manifest.get("schema_version") != 1
        or manifest.get("publisher") != "Ivan-VHS"
        or manifest.get("product_id") != product.product_id
        or manifest.get("repository") != product.repository
    ):
        raise InstallerError(f"ivhs-app.json does not match the IVHS release contract for {product.product_id}.")

    if expected_version and manifest.get("version") != expected_version:
        raise InstallerError(
            f"Package version {manifest.get('version')!r} does not match release tag {expected_version!r}."
        )

    platform = manifest.get("platform")
    if not isinstance(platform, dict):
        raise InstallerError("ivhs-app.json must contain a platform object.")
    if platform.get("os") != host.os_name or platform.get("architecture") != host.architecture:
        raise InstallerError(
            f"Package platform {platform.get('os')}/{platform.get('architecture')} "
            f"does not match this host {host.os_name}/{host.architecture}."
        )

    entrypoints = manifest.get("entrypoints")
    if not isinstance(entrypoints, dict):
        raise InstallerError("ivhs-app.json must contain an entrypoints object.")
    entrypoint = entrypoints.get(host.os_name)
    if not isinstance(entrypoint, str) or not entrypoint:
        raise InstallerError(f"ivhs-app.json does not declare an entrypoint for {host.os_name}.")
    if not _safe_archive_path(payload, entrypoint).exists():
        raise InstallerError(f"Declared application entrypoint does not exist: {entrypoint}")
    return entrypoint


class Installer:
    def __init__(self, client: GitHubClient | None = None, products: list[Product] | None = None,
                 host: HostPlatform | None = None, install_root: Path | None = None):
        self.client = client or GitHubClient()
        self.products = products or load_catalog()
        self.host = host or detect_host()
        self.install_root = Path(install_root).expanduser() if install_root else default_install_root(self.host)

    def get_product(self, product_id: str) -> Product:
        for product in self.products:
            if product.product_id == product_id:
                return product
        raise InstallerError(f"Unknown application id: {product_id}")

    def resolve(self, product: Product, include_prereleases: bool = False) -> ReleaseSelection:
        selection = select_release(product, self.client.list_releases(product.repository), self.host, include_prereleases)
        if selection is None:
            channel = "stable or preview" if include_prereleases else "stable"
            raise InstallerError(f"No {channel} portable package for {self.host.key} is published for {product.name}.")
        return selection

    def install(self, product_id: str, include_prereleases: bool = False,
                require_checksum: bool = False) -> InstallResult:
        product = self.get_product(product_id)
        selection = self.resolve(product, include_prereleases)
        product_root = self.install_root / product.product_id
        target = product_root / selection.tag
        if target.exists():
            return InstallResult(product, selection.tag, target, selection.asset.name, "", False, True)

        product_root.mkdir(parents=True, exist_ok=True)
        with tempfile.TemporaryDirectory(prefix=".ivhs-stage-", dir=product_root) as temp_name:
            stage = Path(temp_name)
            archive_path, payload = stage / "release-asset", stage / "payload"
            payload.mkdir()
            fallback_sha256 = None
            if selection.asset.digest is None and selection.checksum_asset is not None:
                checksum_path = stage / "SHA256SUMS.txt"
                self.client.download_asset(selection.checksum_asset, checksum_path, require_checksum=False)
                fallback_sha256 = _read_release_checksum(checksum_path, selection.asset.name)
            sha256, verified = self.client.download_asset(
                selection.asset, archive_path, require_checksum, fallback_sha256
            )
            expanded_bytes = extract_archive(archive_path, payload)
            entrypoint = _read_optional_app_manifest(
                payload, product, self.host, selection.tag, selection.asset.name.startswith("ivhs-")
            )
            metadata = {
                "schema_version": 1, "publisher": "Ivan-VHS", "product_id": product.product_id,
                "name": product.name, "repository": product.repository, "release_tag": selection.tag,
                "published_at": selection.published_at, "asset": selection.asset.name, "sha256": sha256,
                "publisher_checksum_verified": verified, "host": self.host.key,
                "expanded_bytes": expanded_bytes, "entrypoint": entrypoint,
                "installed_at_utc": datetime.now(timezone.utc).isoformat(),
            }
            (payload / "IVHS-INSTALL.json").write_text(json.dumps(metadata, indent=2) + "\n", encoding="utf-8")
            if target.exists():
                raise InstallerError(f"Installation target already exists: {target}")
            os.replace(payload, target)
        return InstallResult(product, selection.tag, target, selection.asset.name, sha256, verified, False)
