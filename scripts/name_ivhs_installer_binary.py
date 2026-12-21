from __future__ import annotations

import platform
import sys
from pathlib import Path


def main() -> int:
    dist = Path("dist")
    source = dist / ("IVHS-Installer.exe" if sys.platform == "win32" else "IVHS-Installer")
    if not source.is_file():
        raise SystemExit(f"PyInstaller output was not found: {source}")

    system = platform.system().lower()
    os_name = {"windows": "windows", "linux": "linux", "darwin": "macos"}.get(system, system)
    machine = platform.machine().lower()
    architecture = {
        "amd64": "x86_64",
        "x64": "x86_64",
        "x86_64": "x86_64",
        "aarch64": "arm64",
        "arm64": "arm64",
    }.get(machine, machine)
    suffix = ".exe" if sys.platform == "win32" else ""
    target = dist / f"IVHS-Installer-{os_name}-{architecture}{suffix}"
    source.replace(target)
    print(target)
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
