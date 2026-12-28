"""Small Python adapter for calling RIL from Reaper's host/runtime layer.

The adapter intentionally talks to the stable `rilc` CLI instead of importing
compiler internals. This keeps Reaper insulated from compiler implementation changes.
"""
from __future__ import annotations

from dataclasses import dataclass
from pathlib import Path
import importlib.util
import shutil
import subprocess
import sys
from typing import Sequence


@dataclass(frozen=True)
class ToolResult:
    command: tuple[str, ...]
    returncode: int
    stdout: str
    stderr: str

    @property
    def ok(self) -> bool:
        return self.returncode == 0


class RILToolchain:
    def __init__(self, compiler: str | Path | None = None):
        if compiler:
            self.command_prefix = (str(compiler),)
        else:
            resolved = shutil.which("rilc")
            if resolved:
                self.command_prefix = (resolved,)
            elif importlib.util.find_spec("rilc") is not None:
                self.command_prefix = (sys.executable, "-m", "rilc")
            else:
                raise FileNotFoundError("rilc was not found; install reaper-ril or pass its executable path")

    def _invoke(self, args: Sequence[str | Path]) -> ToolResult:
        command = (*self.command_prefix, *(str(arg) for arg in args))
        completed = subprocess.run(command, capture_output=True, text=True, check=False)
        return ToolResult(command, completed.returncode, completed.stdout, completed.stderr)

    def check(self, source: str | Path) -> ToolResult:
        return self._invoke(("check", source))

    def build(
        self,
        source: str | Path,
        output: str | Path,
        *,
        emit: str = "obj",
        target: str | None = None,
        cpu: str | None = None,
        clang: str | None = None,
    ) -> ToolResult:
        if emit not in {"llvm", "obj", "exe"}:
            raise ValueError("emit must be one of: llvm, obj, exe")
        args: list[str | Path] = ["build", source, "--emit", emit, "-o", output]
        if target:
            args.extend(("--target", target))
        if cpu:
            args.extend(("--cpu", cpu))
        if clang:
            args.extend(("--clang", clang))
        return self._invoke(args)


def build_object(source: str | Path, output: str | Path, compiler: str | Path | None = None) -> ToolResult:
    """Convenience entry point intended for Reaper's native tool registry."""
    return RILToolchain(compiler).build(source, output, emit="obj")
