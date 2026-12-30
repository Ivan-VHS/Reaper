"""VHS Polyglot Studio: one local-first IDE shell for the Ivan-VHS project fleet.

The editor is language-neutral. Native compilers, runtimes, build systems and
project contracts remain the authority for their own languages and repositories.
No project command is executed until the user explicitly starts it.
"""
from __future__ import annotations

import argparse
import json
import os
import queue
import shutil
import subprocess
import sys
import threading
from dataclasses import dataclass
from pathlib import Path
from typing import Callable, Iterable, Sequence

from .polyglot_engines import (
    DapSession, EngineError, LspSession, TaskEngine, parse_diagnostics,
    resolve_debug_launch, resolve_protocol_command, workspace_dependencies, workspace_health,
)

APP_TITLE = "VHS Polyglot Studio"
APP_VERSION = "0.1.0"
MAX_FILE_BYTES = 1_500_000
MAX_SEARCH_FILES = 4_000
MAX_SEARCH_RESULTS = 300
MAX_TREE_ENTRIES = 3_000
MAX_TASK_SECONDS = 240
IGNORED_DIRS = {
    ".git", ".hg", ".svn", ".venv", "venv", "__pycache__", "node_modules",
    ".mypy_cache", ".pytest_cache", ".ruff_cache", ".idea", ".vscode",
    "build", "dist", "target", "out", ".next", ".turbo",
}
TEXT_SUFFIXES = {
    ".txt", ".md", ".rst", ".json", ".jsonc", ".yaml", ".yml", ".toml",
    ".ini", ".cfg", ".conf", ".xml", ".html", ".htm", ".css", ".scss",
    ".sass", ".less", ".js", ".jsx", ".mjs", ".cjs", ".ts", ".tsx",
    ".vue", ".svelte", ".py", ".pyi", ".rpr", ".ka", ".c", ".h", ".cc",
    ".cpp", ".cxx", ".hpp", ".hh", ".cs", ".java", ".kt", ".kts",
    ".swift", ".m", ".mm", ".rs", ".go", ".php", ".rb", ".lua", ".zig",
    ".hs", ".lhs", ".erl", ".hrl", ".ex", ".exs", ".sql", ".sh", ".bash",
    ".ps1", ".psm1", ".bat", ".cmd", ".asm", ".s", ".S", ".cmake",
    ".gradle", ".properties", ".env", ".gitignore", ".gitattributes",
    ".dockerfile", ".make",
}


@dataclass(frozen=True)
class Repository:
    name: str
    role: str
    languages: tuple[str, ...]
    url: str

    @property
    def folder_name(self) -> str:
        return self.name


FLEET = (
    Repository("Reaper", "Language core, compiler pipeline, LSP/DAP and existing Studio", ("Reaper", "Python", "C17"), "https://github.com/Ivan-VHS/Reaper.git"),
    Repository("Pytyliki", "C11 processor diagnostics and repeatable measurements", ("C", "Python", "Rust"), "https://github.com/Ivan-VHS/Pytyliki.git"),
    Repository("OPlague", "Read-only hardware inventory and driver-package analysis", ("Python", "Rust", "Slint"), "https://github.com/Ivan-VHS/OPlague.git"),
    Repository("VentuSample", "Deterministic audio generation and production engine", ("C", "C++", "Python"), "https://github.com/Ivan-VHS/VentuSample.git"),
    Repository("DAK", "Duck platform foundations, native contracts and desktop surfaces", ("C", "C++", "Python", "JavaScript", "HTML", "CSS"), "https://github.com/Ivan-VHS/DAK.git"),
    Repository("Kaskad", "K3 mathematical research, exact reference package and native tools", ("Python", "C", "HTML", "CSS"), "https://github.com/Ivan-VHS/Kaskad.git"),
    Repository("SAM", "Polyglot policy and safe auto-merge control plane", ("C#", "TypeScript", "Go", "Rust", "Kotlin", "Swift", "PHP", "SQL", "Bash", "Lua", "Zig", "Haskell", "Erlang", "Reaper"), "https://github.com/Ivan-VHS/SAM.git"),
    Repository("Kungen", "Karate-dō method, training catalogue and editorial system", ("Markdown", "JSON", "HTML", "CSS", "Python"), "https://github.com/Ivan-VHS/Kungen.git"),
    Repository("Potreby", "Game runtime, combat systems and gameplay integration archive", ("C++", "C", "Python", "C#", "Reaper"), "https://github.com/Ivan-VHS/Potreby.git"),
    Repository("DIND", "Reaper-native animation, video, compositing and render studio", ("Reaper", "Python"), "https://github.com/Ivan-VHS/DIND.git"),
)


@dataclass(frozen=True)
class LanguageAdapter:
    name: str
    extensions: tuple[str, ...]
    tools: tuple[str, ...]
    language_servers: tuple[str, ...] = ()
    debuggers: tuple[str, ...] = ()


LANGUAGES = (
    LanguageAdapter("Reaper", (".rpr", ".ka"), ("reaper", "python"), ("reaper-lsp",), ("reaper-dap",)),
    LanguageAdapter("Python", (".py", ".pyi"), ("python", "python3"), ("pyright-langserver", "pylsp", "ruff"), ("debugpy",)),
    LanguageAdapter("C", (".c", ".h"), ("cc", "clang", "gcc"), ("clangd",), ("gdb", "lldb-dap")),
    LanguageAdapter("C++", (".cc", ".cpp", ".cxx", ".hpp", ".hh", ".hxx"), ("c++", "clang++", "g++"), ("clangd",), ("gdb", "lldb-dap")),
    LanguageAdapter("C#", (".cs",), ("dotnet",), ("omnisharp",), ("netcoredbg",)),
    LanguageAdapter("JavaScript", (".js", ".jsx", ".mjs", ".cjs"), ("node", "npm", "pnpm", "yarn"), ("typescript-language-server", "vscode-eslint-language-server"), ("node",)),
    LanguageAdapter("TypeScript", (".ts", ".tsx"), ("node", "npm", "pnpm", "yarn", "tsc"), ("typescript-language-server",), ("node",)),
    LanguageAdapter("Rust", (".rs",), ("rustc", "cargo"), ("rust-analyzer",), ("codelldb", "lldb-dap")),
    LanguageAdapter("Go", (".go",), ("go",), ("gopls",), ("dlv",)),
    LanguageAdapter("Java", (".java",), ("java", "javac", "mvn", "gradle"), ("jdtls",), ("jdb",)),
    LanguageAdapter("Kotlin", (".kt", ".kts"), ("kotlinc", "kotlin", "gradle"), ("kotlin-language-server",), ("kotlin-debug-adapter",)),
    LanguageAdapter("Swift", (".swift",), ("swift", "swiftc"), ("sourcekit-lsp",), ("lldb-dap",)),
    LanguageAdapter("PHP", (".php",), ("php", "composer"), ("phpactor", "intelephense"), ("php-debug-adapter",)),
    LanguageAdapter("Ruby", (".rb",), ("ruby", "bundle", "gem"), ("solargraph",), ("rdbg",)),
    LanguageAdapter("Lua", (".lua",), ("lua", "luajit", "luarocks"), ("lua-language-server",), ("local-lua-debugger-vscode",)),
    LanguageAdapter("Zig", (".zig",), ("zig",), ("zls",), ("gdb", "lldb-dap")),
    LanguageAdapter("Haskell", (".hs", ".lhs"), ("ghc", "cabal", "stack"), ("haskell-language-server-wrapper",), ("ghci",)),
    LanguageAdapter("Erlang", (".erl", ".hrl"), ("erl", "erlc", "rebar3"), ("erlang_ls",), ("erl",)),
    LanguageAdapter("Elixir", (".ex", ".exs"), ("elixir", "mix"), ("elixir-ls",), ()),
    LanguageAdapter("SQL", (".sql",), ("sqlite3", "psql"), ("sql-language-server",), ()),
    LanguageAdapter("Bash", (".sh", ".bash"), ("bash", "sh"), ("bash-language-server",), ("bashdb",)),
    LanguageAdapter("PowerShell", (".ps1", ".psm1"), ("pwsh", "powershell"), ("powershell-editor-services",), ("vsdbg",)),
    LanguageAdapter("Assembly", (".asm", ".s", ".S"), ("as", "nasm", "yasm"), ("clangd",), ("gdb", "lldb-dap")),
    LanguageAdapter("HTML", (".html", ".htm", ".vue", ".svelte"), ("node",), ("vscode-html-language-server",), ()),
    LanguageAdapter("CSS", (".css", ".scss", ".sass", ".less"), ("node",), ("vscode-css-language-server",), ()),
    LanguageAdapter("JSON", (".json", ".jsonc"), ("python",), ("vscode-json-language-server",), ()),
    LanguageAdapter("YAML", (".yaml", ".yml"), ("python",), ("yaml-language-server",), ()),
    LanguageAdapter("Markdown", (".md", ".markdown", ".rst"), ("python",), ("marksman",), ()),
    LanguageAdapter("Dockerfile", (), ("docker",), ("docker-langserver",), ()),
    LanguageAdapter("Malbolge", (".mal", ".mb"), (), (), ()),
)
_LANGUAGE_BY_EXTENSION = {
    extension: adapter.name
    for adapter in LANGUAGES
    for extension in adapter.extensions
}
_LANGUAGE_BY_NAME = {adapter.name.casefold(): adapter for adapter in LANGUAGES}

TOOLCHAINS = (
    ("git", "source-control"), ("gh", "github"), ("cmake", "build"),
    ("ninja", "build"), ("make", "build"), ("cc", "native"),
    ("clang", "native"), ("gcc", "native"), ("c++", "native"),
    ("clang++", "native"), ("g++", "native"), ("rustc", "native"),
    ("cargo", "native"), ("python", "runtime"), ("node", "runtime"),
    ("npm", "packages"), ("pnpm", "packages"), ("yarn", "packages"),
    ("go", "native"), ("dotnet", "native"), ("java", "runtime"),
    ("javac", "native"), ("kotlinc", "native"), ("gradle", "build"),
    ("mvn", "build"), ("swift", "native"), ("php", "runtime"),
    ("composer", "packages"), ("ruby", "runtime"), ("bundle", "packages"),
    ("lua", "runtime"), ("luajit", "runtime"), ("zig", "native"),
    ("ghc", "native"), ("cabal", "build"), ("erl", "runtime"),
    ("erlc", "native"), ("rebar3", "build"), ("sqlite3", "database"),
    ("psql", "database"), ("clangd", "lsp"), ("pyright-langserver", "lsp"),
    ("pylsp", "lsp"), ("rust-analyzer", "lsp"), ("gopls", "lsp"),
    ("typescript-language-server", "lsp"), ("jdtls", "lsp"),
    ("omnisharp", "lsp"), ("sourcekit-lsp", "lsp"), ("phpactor", "lsp"),
    ("solargraph", "lsp"), ("lua-language-server", "lsp"), ("zls", "lsp"),
    ("marksman", "lsp"), ("yaml-language-server", "lsp"),
    ("vscode-json-language-server", "lsp"), ("vscode-html-language-server", "lsp"),
    ("vscode-css-language-server", "lsp"), ("sql-language-server", "lsp"),
    ("erlang_ls", "lsp"), ("elixir-ls", "lsp"), ("OmniSharp", "lsp"),
    ("ruff", "lint-format"), ("mypy", "analysis"), ("pytest", "test"),
    ("pip-audit", "security"), ("govulncheck", "security"), ("cargo-audit", "security"),
    ("cargo-llvm-cov", "coverage"), ("clang-tidy", "analysis"), ("prettier", "format"),
    ("rubocop", "lint"), ("luacheck", "lint"), ("hlint", "lint"), ("sqlfluff", "lint"),
    ("swift-format", "format"), ("gofmt", "format"), ("mkdocs", "docs"),
    ("gdb", "debug"), ("lldb", "debug"), ("lldb-dap", "debug"),
    ("codelldb", "debug"), ("dlv", "debug"), ("debugpy", "debug"),
    ("reaper-lsp", "lsp"), ("reaper-dap", "debug"),
)


class StudioError(ValueError):
    """Raised when a workspace, task or project manifest is invalid."""


def resolve_workspace_path(workspace: Path | str, candidate: Path | str) -> Path:
    """Resolve a candidate and reject traversal or symlinks leaving the workspace."""
    root = Path(workspace).expanduser().resolve()
    path = Path(candidate)
    if not path.is_absolute():
        path = root / path
    resolved = path.resolve()
    if not resolved.is_relative_to(root):
        raise StudioError("path escapes the selected workspace")
    return resolved


PROJECT_MARKERS = (
    ".git", ".vhs-ide.json", "pyproject.toml", "Cargo.toml", "go.mod",
    "package.json", "CMakeLists.txt", "pom.xml", "build.gradle",
    "build.gradle.kts", "Package.swift", "composer.json", "Gemfile",
    "rebar.config", "build.zig", "mix.exs", "requirements.txt",
    "setup.py", "setup.cfg", "go.work", "package-lock.json",
)
PROJECT_GLOB_MARKERS = ("*.csproj", "*.sln")


def find_project_root(workspace: Path | str, source: Path | str | None = None) -> Path:
    """Find the nearest native project root inside the selected workspace."""
    root = Path(workspace).expanduser().resolve()
    candidate = resolve_workspace_path(root, source) if source is not None else root
    current = candidate if candidate.is_dir() else candidate.parent
    while current.is_relative_to(root):
        if any((current / marker).exists() for marker in PROJECT_MARKERS) or any(
            next(current.glob(pattern), None) is not None for pattern in PROJECT_GLOB_MARKERS
        ):
            return current
        if current == root:
            break
        current = current.parent
    return root


def detect_language(path: Path | str) -> str:
    """Detect a language from a filename or extension; unknown files remain editable."""
    item = Path(path)
    name = item.name.casefold()
    if name == "dockerfile":
        return "Dockerfile"
    if name in {"makefile", "gnumakefile"}:
        return "C/C++ Build"
    if name == "cmakelists.txt" or name.endswith(".cmake"):
        return "CMake"
    if name == "rakefile":
        return "Ruby"
    if name in {"build.gradle", "build.gradle.kts"}:
        return "Gradle"
    if name == "rebar.config":
        return "Erlang"
    return _LANGUAGE_BY_EXTENSION.get(item.suffix, "Plain Text")


def toolchain_inventory(search_path: str | None = None) -> dict:
    """Inspect PATH only. It never invokes a discovered executable."""
    tools = []
    for name, category in TOOLCHAINS:
        located = shutil.which(name, path=search_path)
        tools.append({
            "id": name,
            "category": category,
            "available": located is not None,
            "path": str(Path(located).resolve()) if located else None,
        })
    return {
        "schema": "vhs.polyglot.toolchain-inventory.v1",
        "probe": "PATH lookup only; no executable invocation",
        "tools": tools,
    }


def _which(*names: str, lookup: Callable[[str], str | None] = shutil.which) -> str | None:
    for name in names:
        located = lookup(name)
        if located:
            return located
    return None


def _manifest_commands(root: Path, task: str, source: Path | None) -> tuple[str, ...] | None:
    manifest = root / ".vhs-ide.json"
    if not manifest.is_file():
        return None
    try:
        data = json.loads(manifest.read_text(encoding="utf-8"))
    except (OSError, UnicodeError, json.JSONDecodeError) as error:
        raise StudioError(f"cannot read .vhs-ide.json: {error}") from error
    if not isinstance(data, dict) or data.get("schema") != "vhs.polyglot-workspace.v1":
        raise StudioError("custom workspace manifest must use vhs.polyglot-workspace.v1")
    commands = data.get("commands")
    if not isinstance(commands, dict):
        raise StudioError("custom workspace manifest requires a commands object")
    command = commands.get(task)
    if command is None:
        return None
    if not isinstance(command, list) or not command or any(not isinstance(part, str) or not part for part in command):
        raise StudioError(f"custom {task} command must be a non-empty string array")
    file_text = str(source) if source else ""
    expanded = tuple(part.replace("{workspace}", str(root)).replace("{file}", file_text) for part in command)
    return expanded


def task_plan(
    workspace: Path | str,
    task: str,
    source: Path | str | None = None,
    *,
    lookup: Callable[[str], str | None] = shutil.which,
) -> tuple[tuple[str, ...], ...]:
    """Build a shell-free task plan using native project toolchains.

    Supported tasks are check, build, run and test. Project-specific commands
    may be declared in .vhs-ide.json as argv arrays; no shell is used.
    """
    if task not in {"check", "build", "run", "test"}:
        raise StudioError("task must be one of: check, build, run, test")
    root = Path(workspace).expanduser().resolve()
    if not root.is_dir():
        raise StudioError("workspace is not a directory")
    source_path = resolve_workspace_path(root, source) if source is not None else None
    if source_path is not None and not source_path.is_file():
        raise StudioError("selected source file does not exist")
    custom = _manifest_commands(root, task, source_path)
    if custom is not None:
        return (custom,)

    language = detect_language(source_path) if source_path else "Plain Text"
    if language == "Reaper":
        if source_path is None:
            return ()
        if task == "check":
            return ((sys.executable, "-m", "reaper", "--check", str(source_path)),)
        if task == "run":
            return ((sys.executable, "-m", "reaper", str(source_path)),)
        if task == "test":
            if (root / "tests").is_dir():
                return ((sys.executable, "-m", "unittest", "discover", "-s", "tests", "-v"),)
            return ()
        return ()

    if language == "Python" or (source_path is None and (root / "pyproject.toml").is_file()):
        if task == "run" and source_path:
            return ((sys.executable, str(source_path)),)
        if task in {"check", "build"}:
            return ((sys.executable, "-m", "compileall", "-q", str(root)),)
        if task == "test":
            if (root / "tests").is_dir():
                pytest = _which("pytest", lookup=lookup)
                if pytest:
                    return ((pytest, "-q"),)
                return ((sys.executable, "-m", "unittest", "discover", "-s", "tests", "-v"),)
            return ()

    if language in {"C", "C++", "C/C++ Build", "CMake"} or (source_path is None and (root / "CMakeLists.txt").is_file()):
        cmake = _which("cmake", lookup=lookup)
        if (root / "CMakeLists.txt").is_file() and cmake:
            if task in {"build", "check"}:
                return ((cmake, "-S", str(root), "-B", str(root / "build")),
                        (cmake, "--build", str(root / "build"), "--parallel"))
            if task == "test":
                ctest = _which("ctest", lookup=lookup)
                if ctest:
                    return ((cmake, "-S", str(root), "-B", str(root / "build")),
                            (cmake, "--build", str(root / "build"), "--parallel"),
                            (ctest, "--test-dir", str(root / "build"), "--output-on-failure"))
        make = _which("make", "gmake", lookup=lookup)
        if (root / "Makefile").is_file() and make and task in {"build", "check"}:
            return ((make, "-j2"),)
        if (root / "Makefile").is_file() and make and task == "test":
            return ((make, "test"),)

    if language == "Rust" or (source_path is None and (root / "Cargo.toml").is_file()):
        cargo = _which("cargo", lookup=lookup)
        if cargo and (root / "Cargo.toml").is_file():
            action = {"build": "build", "check": "check", "test": "test", "run": "run"}.get(task)
            return ((cargo, action),) if action else ()

    if language == "Go" or (source_path is None and (root / "go.mod").is_file()):
        go = _which("go", lookup=lookup)
        if go:
            action = {"build": "build", "check": "vet", "test": "test", "run": "run"}.get(task)
            target = str(source_path) if task == "run" and source_path else ("." if task == "run" else "./...")
            return ((go, action, target),) if action else ()

    if language in {"JavaScript", "TypeScript"} or (source_path is None and (root / "package.json").is_file()):
        package = root / "package.json"
        node = _which("node", lookup=lookup)
        npm = _which("npm", lookup=lookup)
        if task == "run" and source_path and node and language == "JavaScript":
            return ((node, str(source_path)),)
        if package.is_file() and npm:
            try:
                scripts = json.loads(package.read_text(encoding="utf-8")).get("scripts", {})
            except (OSError, UnicodeError, json.JSONDecodeError, AttributeError):
                scripts = {}
            script = {"build": "build", "check": "check", "test": "test"}.get(task)
            if script and isinstance(scripts, dict) and script in scripts:
                return ((npm, "run", script),)
        return ()

    if language == "C#" or (source_path is None and list(root.glob("*.csproj"))):
        dotnet = _which("dotnet", lookup=lookup)
        if dotnet:
            action = {"build": "build", "check": "build", "test": "test", "run": "run"}.get(task)
            return ((dotnet, action),) if action else ()

    if language == "Java" or (source_path is None and ((root / "pom.xml").is_file() or (root / "build.gradle").is_file())):
        mvn = _which("mvn", lookup=lookup)
        gradle = _which("gradle", lookup=lookup)
        if (root / "pom.xml").is_file() and mvn:
            return ((mvn, {"build": "package", "check": "verify", "test": "test", "run": "package"}[task]),)
        if (root / "build.gradle").is_file() and gradle:
            return ((gradle, {"build": "build", "check": "check", "test": "test", "run": "build"}[task]),)

    if language == "Kotlin" and (root / "build.gradle.kts").is_file():
        gradle = _which("gradle", lookup=lookup)
        if gradle:
            return ((gradle, {"build": "build", "check": "check", "test": "test", "run": "build"}[task]),)

    if language == "Swift" or (source_path is None and (root / "Package.swift").is_file()):
        swift = _which("swift", lookup=lookup)
        if swift and (root / "Package.swift").is_file():
            return ((swift, {"build": "build", "check": "build", "test": "test", "run": "run"}[task]),)

    if language == "PHP" and source_path:
        php = _which("php", lookup=lookup)
        if task == "run" and php:
            return ((php, str(source_path)),)
        composer = _which("composer", lookup=lookup)
        if task == "test" and composer and (root / "composer.json").is_file():
            return ((composer, "test"),)

    if language == "Ruby" and source_path:
        ruby = _which("ruby", lookup=lookup)
        if task == "run" and ruby:
            return ((ruby, str(source_path)),)
        bundle = _which("bundle", lookup=lookup)
        if task == "test" and bundle and (root / "Gemfile").is_file():
            return ((bundle, "exec", "rake", "test"),)

    if language == "Lua" and source_path:
        lua = _which("lua", "luajit", lookup=lookup)
        if task == "run" and lua:
            return ((lua, str(source_path)),)

    if language == "Zig" and (root / "build.zig").is_file():
        zig = _which("zig", lookup=lookup)
        if zig:
            return ((zig, {"build": "build", "check": "build", "test": "build", "run": "build"}[task]),)

    if language == "Haskell" and any(root.glob("*.cabal")):
        cabal = _which("cabal", lookup=lookup)
        if cabal:
            return ((cabal, {"build": "build", "check": "build", "test": "test", "run": "run"}[task]),)

    if language == "Erlang" and (root / "rebar.config").is_file():
        rebar = _which("rebar3", lookup=lookup)
        if rebar:
            return ((rebar, {"build": "compile", "check": "compile", "test": "eunit", "run": "compile"}[task]),)

    if language == "Bash" and source_path:
        bash = _which("bash", "sh", lookup=lookup)
        if task == "check" and bash:
            return ((bash, "-n", str(source_path)),)
        if task == "run" and bash:
            return ((bash, str(source_path)),)

    if language == "PowerShell" and source_path:
        shell = _which("pwsh", "powershell", lookup=lookup)
        if task == "run" and shell:
            return ((shell, "-NoProfile", "-File", str(source_path)),)

    if language == "SQL":
        return ()

    return ()


def search_workspace(workspace: Path | str, query: str) -> list[tuple[str, int, str]]:
    """Search bounded UTF-8 text files without traversing generated directories."""
    needle = query.strip().casefold()
    if not needle:
        raise StudioError("search query cannot be empty")
    root = Path(workspace).expanduser().resolve()
    matches: list[tuple[str, int, str]] = []
    scanned = 0
    for current, dirs, files in os.walk(root):
        dirs[:] = sorted(name for name in dirs if name not in IGNORED_DIRS and not name.startswith(".cache"))
        for filename in sorted(files):
            path = Path(current) / filename
            if path.suffix not in TEXT_SUFFIXES and filename not in {"Dockerfile", "Makefile", "CMakeLists.txt"}:
                continue
            scanned += 1
            if scanned > MAX_SEARCH_FILES:
                return matches
            try:
                if path.stat().st_size > MAX_FILE_BYTES:
                    continue
                lines = path.read_text(encoding="utf-8").splitlines()
            except (OSError, UnicodeError):
                continue
            for line_number, line in enumerate(lines, 1):
                if needle in line.casefold():
                    relative = path.relative_to(root).as_posix()
                    matches.append((relative, line_number, line.strip()[:240]))
                    if len(matches) >= MAX_SEARCH_RESULTS:
                        return matches
    return matches


def git_command(workspace: Path | str, action: str, *, message: str = "", file_path: Path | str | None = None) -> tuple[str, ...]:
    """Return a narrowly-scoped Git argv. No shell, force operations or implicit staging."""
    root = Path(workspace).expanduser().resolve()
    if not root.is_dir() or not (root / ".git").exists():
        raise StudioError("selected workspace is not a Git repository")
    git = shutil.which("git")
    if not git:
        raise StudioError("Git is not available on PATH")
    commands = {
        "status": ("status", "--short", "--branch"),
        "diff": ("diff", "--stat"),
        "log": ("log", "-5", "--oneline", "--decorate"),
        "branch": ("branch", "--show-current"),
        "fetch": ("fetch", "--all", "--prune"),
        "pull": ("pull", "--ff-only"),
        "push": ("push",),
    }
    if action in commands:
        return (git, *commands[action])
    if action == "stage-file":
        if file_path is None:
            raise StudioError("choose a file before staging")
        path = resolve_workspace_path(root, file_path)
        if not path.is_file():
            raise StudioError("selected file does not exist")
        return (git, "add", "--", path.relative_to(root).as_posix())
    if action == "commit":
        clean_message = message.strip()
        if not clean_message:
            raise StudioError("commit message cannot be empty")
        return (git, "commit", "-m", clean_message)
    raise StudioError("unsupported Git action")


def _read_text(path: Path) -> str:
    if path.stat().st_size > MAX_FILE_BYTES:
        raise StudioError(f"file exceeds the {MAX_FILE_BYTES}-byte editor limit")
    try:
        return path.read_text(encoding="utf-8")
    except UnicodeDecodeError as error:
        raise StudioError("file is not UTF-8 text") from error


def _write_text(path: Path, content: str) -> None:
    if len(content.encode("utf-8")) > MAX_FILE_BYTES:
        raise StudioError(f"file exceeds the {MAX_FILE_BYTES}-byte editor limit")
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_text(content, encoding="utf-8", newline="\n")


def launch_gui(
    workspace: Path | None = None,
    *,
    parent=None,
    host=None,
):
    """Embed Polyglot Studio into Reaper Studio; standalone calls delegate to the same host."""
    try:
        import tkinter as tk
        from tkinter import filedialog, messagebox, simpledialog, ttk
        from reaper.ui_theme import apply_studio_surface, fit_studio_window, studio_font
    except ImportError as error:
        raise StudioError("Tkinter is required for the desktop interface") from error

    class PolyglotWindow:
        def __init__(self, root, *, parent=None, host=None) -> None:
            self.root = root
            self.root.title(f"{APP_TITLE} · {APP_VERSION}")
            apply_studio_surface(self.root)
            fit_studio_window(self.root, preferred_width=1600, preferred_height=1000,
                              min_width=980, min_height=620, aspect_ratio=16 / 9)
            self.workspace: Path | None = None
            self.open_buffers: dict[str, tk.Text] = {}
            self.buffer_frames: dict[str, ttk.Frame] = {}
            self.dirty: set[str] = set()
            self.events: queue.Queue[tuple[str, str]] = queue.Queue()
            self.current_repo: Repository | None = None
            self._workspace_revision = 0
            self.lsp_sessions: dict[str, LspSession] = {}
            self._lsp_starting: dict[str, int] = {}
            self.lsp_documents: dict[Path, tuple[str, str, int]] = {}
            self._seen_lsp_diagnostics: dict[tuple[str, str], int] = {}
            self.dap_session: DapSession | None = None
            self._dap_starting_revision: int | None = None
            self.breakpoints: dict[str, set[int]] = {}
            self._closing = False
            self._build_styles()
            self._build_header()
            self._build_toolbar()
            self._build_main()
            self._build_status()
            self._set_workspace(workspace)
            self._refresh_tools()
            self.root.after(100, self._drain_events)
            if not self.embedded:
                self.root.protocol("WM_DELETE_WINDOW", self._close)

        def _build_styles(self) -> None:
            """Define only Polyglot-specific accents; the Reaper host owns global ttk styles."""
            style = ttk.Style(self.root)
            palette = getattr(self.root, "_studio_palette", {})
            bg = palette.get("bg", "#F2F5FA")
            surface = palette.get("surface", "#FFFFFF")
            raised = palette.get("elevated", "#F7F9FD")
            fg = palette.get("fg", "#17243A")
            secondary = palette.get("secondary", "#35445D")
            accent = palette.get("brand", "#175FE8")
            hover = palette.get("brand_hover", "#0F4FCC")
            selection = palette.get("selection", "#E6EFFF")
            selection_fg = palette.get("selection_fg", "#173A78")
            border = palette.get("border", "#D9E2EF")
            style.configure("TFrame", background=bg)
            style.configure("TLabel", background=bg, foreground=fg, font=studio_font(self.root, "ui", 10))
            style.configure("Title.TLabel", background=bg, font=studio_font(self.root, "heading", 17), foreground=fg)
            style.configure("Section.TLabel", background=surface, font=studio_font(self.root, "heading", 10), foreground=accent)
            style.configure("TButton", padding=(9, 7), background=raised, foreground=fg,
                            bordercolor=border, relief="flat", focusthickness=2, focuscolor=accent)
            style.map("TButton", background=[("pressed", selection), ("active", surface)],
                      foreground=[("active", accent)], bordercolor=[("focus", accent)])
            style.configure("Treeview", background=surface, fieldbackground=surface, foreground=fg,
                            rowheight=32, bordercolor=border, relief="flat")
            style.configure("Treeview.Heading", background=raised, foreground=secondary,
                            bordercolor=border, relief="flat", padding=(8, 6))
            style.map("Treeview", background=[("selected", selection)],
                      foreground=[("selected", selection_fg)])
            style.configure("TNotebook", background=bg, borderwidth=0)
            style.configure("TNotebook.Tab", background=raised, foreground=secondary, padding=(11, 7))
            style.map("TNotebook.Tab", background=[("selected", surface), ("active", selection)],
                      foreground=[("selected", accent), ("active", fg)])
            style.configure("Vertical.TScrollbar", background=raised, troughcolor=bg,
                            bordercolor=bg, arrowcolor=secondary)

        def _panel(self, parent, title: str):
            outer = ttk.Frame(parent)
            label = ttk.Label(outer, text=title, style="Polyglot.Section.TLabel")
            label.pack(anchor="w", padx=8, pady=(7, 4))
            return outer

        def _action_button(self, parent, label: str, command, *, width: int = 0):
            options = {"text": label, "command": command}
            if width:
                options["width"] = width
            return ttk.Button(parent, **options)

        def _build_header(self) -> None:
            header = ttk.Frame(self.container)
            header.pack(fill="x", padx=10, pady=(8, 4))
            ttk.Label(header, text="VHS POLYGLOT STUDIO", style="Polyglot.Title.TLabel").pack(side="left")
            ttk.Label(header, text="  ONE WORKSPACE  /  MANY NATIVE TOOLCHAINS  /  SHARED CONTROL PLANE").pack(side="left", padx=14)
            self.workspace_label = ttk.Label(header, text="NO WORKSPACE")
            self.workspace_label.pack(side="right")

        def _build_toolbar(self) -> None:
            primary = [
                ("Open folder", self.choose_workspace), ("Open file", self.open_file),
                ("Save", self.save_current), ("Save all", self.save_all), ("New file", self.new_file),
                ("Find", self.find_in_workspace), ("Palette", self.command_palette),
                ("Refresh", self.refresh_all), ("Project map", self.show_project_index),
                ("Check", lambda: self.run_task("check")), ("Build", lambda: self.run_task("build")),
                ("Run", lambda: self.run_task("run")), ("Test", lambda: self.run_task("test")),
                ("Lint", lambda: self.run_task("lint")), ("Analyze", lambda: self.run_task("analyze")),
                ("Fleet Check", lambda: self.run_fleet_task("check")),
                ("Fleet Build", lambda: self.run_fleet_task("build")),
                ("Fleet Test", lambda: self.run_fleet_task("test")),
                ("Fleet Status", self.show_fleet_status),
                ("Format", self.format_current),
                ("Git status", lambda: self.git_action("status")), ("Diff", lambda: self.git_action("diff")),
                ("Log", lambda: self.git_action("log")), ("Branch", lambda: self.git_action("branch")),
                ("Stage file", self.stage_current), ("Commit", self.commit),
                ("Fetch", lambda: self.git_action("fetch")), ("Pull FF", lambda: self.git_action("pull")),
                ("Push", lambda: self.git_action("push")), ("Clone fleet", self.clone_fleet),
                ("Fetch fleet", self.sync_fleet),
            ]
            toolbar = ttk.Frame(self.container)
            toolbar.pack(fill="x", padx=8, pady=3)
            for column in range(12):
                toolbar.columnconfigure(column, weight=1, uniform="primary-actions")
            for index, (label, command) in enumerate(primary):
                row, column = divmod(index, 12)
                self._action_button(toolbar, label, command, width=12).grid(
                    row=row, column=column, sticky="ew", padx=1, pady=1
                )

            engine_actions = (
                ("Package", lambda: self.run_task("package")),
                ("Coverage", lambda: self.run_task("coverage")),
                ("Security", lambda: self.run_task("security")),
                ("Docs", lambda: self.run_task("docs")),
                ("Profile", lambda: self.run_task("profile")),
                ("Benchmark", lambda: self.run_task("benchmark")),
                ("Clean", lambda: self.run_task("clean")),
                ("Dependencies", self.show_dependencies),
                ("Health", self.show_health),
                ("Workspace scan", self.show_project_index),
                ("LSP Start", self.start_lsp),
                ("LSP Stop", self.stop_lsp),
                ("Completion", self.lsp_completion),
                ("Hover", self.lsp_hover),
                ("Definition", self.lsp_definition),
                ("References", self.lsp_references),
                ("Diagnostics", self.show_lsp_diagnostics),
                ("Symbols", self.lsp_document_symbols),
                ("Workspace Symbols", self.lsp_workspace_symbols),
                ("Code Actions", self.lsp_code_actions),
                ("Rename", self.lsp_rename),
                ("Semantic Tokens", self.lsp_semantic_tokens),
                ("LSP Format", self.lsp_format_preview),
                ("DAP Connect", self.connect_dap),
                ("Breakpoint", self.toggle_breakpoint),
                ("Continue", lambda: self.dap_control("continue")),
                ("Step", lambda: self.dap_control("next")),
                ("Step In", lambda: self.dap_control("step-in")),
                ("Step Out", lambda: self.dap_control("step-out")),
                ("Pause", lambda: self.dap_control("pause")),
                ("Stop Debug", self.stop_dap),
                ("Debug State", self.show_debug_stack),
            )
            engine_bar = ttk.Frame(self.container)
            engine_bar.pack(fill="x", padx=8, pady=(0, 4))
            for column in range(13):
                engine_bar.columnconfigure(column, weight=1, uniform="engine-actions")
            for index, (label, command) in enumerate(engine_actions):
                row, column = divmod(index, 13)
                self._action_button(engine_bar, label, command, width=12).grid(
                    row=row, column=column, sticky="ew", padx=1, pady=1
                )

        def _build_main(self) -> None:
            split = ttk.Panedwindow(self.container, orient="horizontal")
            split.pack(fill="both", expand=True, padx=8, pady=5)
            left = ttk.Frame(split, width=270)
            center = ttk.Frame(split)
            right = ttk.Frame(split, width=260)
            split.add(left, weight=1)
            split.add(center, weight=5)
            split.add(right, weight=1)

            self.left_tabs = ttk.Notebook(left)
            self.left_tabs.pack(fill="both", expand=True)
            file_page = self._panel(self.left_tabs, "WORKSPACE EXPLORER")
            self.file_tree = ttk.Treeview(file_page, columns=("kind",), show="tree")
            self.file_tree.pack(fill="both", expand=True, padx=5, pady=4)
            self.file_tree.bind("<Double-1>", self.open_tree_item)
            self.left_tabs.add(file_page, text="Files")

            fleet_page = self._panel(self.left_tabs, "REPOSITORY FEDERATION")
            self.fleet_tree = ttk.Treeview(fleet_page, columns=("languages",), show="tree headings")
            self.fleet_tree.heading("#0", text="Repository / responsibility")
            self.fleet_tree.heading("languages", text="Languages")
            self.fleet_tree.column("#0", width=190, stretch=True)
            self.fleet_tree.column("languages", width=115, stretch=False)
            self.fleet_tree.pack(fill="both", expand=True, padx=5, pady=4)
            for repo in FLEET:
                self.fleet_tree.insert("", "end", iid=repo.name, text=f"{repo.name} · {repo.role}", values=(", ".join(repo.languages)))
            self.fleet_tree.bind("<<TreeviewSelect>>", self.select_repo)
            fleet_actions = ttk.Frame(fleet_page)
            fleet_actions.pack(fill="x", padx=5, pady=4)
            self._action_button(fleet_actions, "Clone selected", self.clone_selected).pack(side="left", padx=2)
            self._action_button(fleet_actions, "Open local", self.open_selected_repo).pack(side="left", padx=2)
            self.left_tabs.add(fleet_page, text="Fleet")

            self.editor_tabs = ttk.Notebook(center)
            self.editor_tabs.pack(fill="both", expand=True)
            self.editor_tabs.bind("<<NotebookTabChanged>>", self._tab_changed)
            bottom = ttk.Panedwindow(center, orient="vertical")
            bottom.pack(fill="both", expand=False)
            output_frame = ttk.Frame(bottom, height=210)
            bottom.add(output_frame, weight=1)
            self.output_tabs = ttk.Notebook(output_frame)
            self.output_tabs.pack(fill="both", expand=True)
            self.output = self._output_tab("Output")
            self.problems = self._output_tab("Problems")
            self.git_output = self._output_tab("Git")
            self.search_output = self._output_tab("Search")
            self.dependencies_output = self._output_tab("Dependencies")
            self.diagnostics_output = self._output_tab("Diagnostics")
            self.debug_output = self._output_tab("Debug")
            self.health_output = self._output_tab("Health")
            self.fleet_output = self._output_tab("Fleet")
            self.output_tabs.add(self.output, text="Output")
            self.output_tabs.add(self.problems, text="Problems")
            self.output_tabs.add(self.git_output, text="Git")
            self.output_tabs.add(self.search_output, text="Search")
            self.output_tabs.add(self.dependencies_output, text="Dependencies")
            self.output_tabs.add(self.diagnostics_output, text="Diagnostics")
            self.output_tabs.add(self.debug_output, text="Debug")
            self.output_tabs.add(self.health_output, text="Health")
            self.output_tabs.add(self.fleet_output, text="Fleet")

            right_tabs = ttk.Notebook(right)
            self.right_tabs = right_tabs
            right_tabs.pack(fill="both", expand=True)
            tool_page = self._panel(right_tabs, "LOCAL TOOLCHAINS")
            self.tools_tree = ttk.Treeview(tool_page, columns=("state",), show="tree headings")
            self.tools_tree.heading("#0", text="Tool / adapter")
            self.tools_tree.heading("state", text="State")
            self.tools_tree.column("#0", width=175)
            self.tools_tree.column("state", width=65, stretch=False)
            self.tools_tree.pack(fill="both", expand=True, padx=5, pady=4)
            right_tabs.add(tool_page, text="Tools")
            engines_page = self._panel(right_tabs, "LIVE LANGUAGE ENGINES")
            self.engine_tree = ttk.Treeview(engines_page, columns=("state",), show="tree headings")
            self.engine_tree.heading("#0", text="Engine")
            self.engine_tree.heading("state", text="State")
            self.engine_tree.column("#0", width=170)
            self.engine_tree.column("state", width=70, stretch=False)
            self.engine_tree.pack(fill="both", expand=True, padx=5, pady=4)
            self._refresh_engine_tree()
            right_tabs.add(engines_page, text="Engines")
            task_page = self._panel(right_tabs, "ACTIVE CONTEXT")
            self.context_label = tk.StringVar(value="Open a workspace to inspect project context.")
            ttk.Label(task_page, textvariable=self.context_label, wraplength=230, justify="left").pack(fill="x", padx=8, pady=8)
            self.language_label = tk.StringVar(value="Language: —")
            self.status_label = tk.StringVar(value="Ready")
            ttk.Label(task_page, textvariable=self.language_label, style="Section.TLabel").pack(anchor="w", padx=8, pady=4)
            for name, command in (
                ("Workspace overview", self.show_workspace_overview),
                ("Language matrix", self.show_language_matrix),
                ("Toolchain refresh", self._refresh_tools),
                ("Command reference", self.show_command_reference),
            ):
                self._action_button(task_page, name, command).pack(fill="x", padx=8, pady=3)
            right_tabs.add(task_page, text="Context")

        def _output_tab(self, title: str) -> tk.Frame:
            frame = ttk.Frame(self.output_tabs if hasattr(self, "output_tabs") else self.root)
            palette = self.root._studio_palette
            text = tk.Text(frame, height=9, wrap="word",
                           background=palette["editor_bg"], foreground=palette["editor_fg"],
                           insertbackground=palette["focus"], selectbackground=palette["selection"],
                           selectforeground=palette["selection_fg"], borderwidth=0,
                           font=studio_font(self.root, "mono", 9))
            scroll = ttk.Scrollbar(frame, command=text.yview)
            text.configure(yscrollcommand=scroll.set, state="disabled")
            scroll.pack(side="right", fill="y")
            text.pack(fill="both", expand=True)
            frame.text = text
            return frame

        def _build_status(self) -> None:
            bar = ttk.Frame(self.container)
            bar.pack(fill="x", padx=10, pady=(2, 8))
            ttk.Label(bar, textvariable=self.status_label).pack(side="left")
            ttk.Label(bar, text=f"{len(FLEET)} repositories · {len(LANGUAGES)} language profiles · local-first").pack(side="right")

        def _write(self, frame, message: str) -> None:
            widget = frame.text
            widget.configure(state="normal")
            widget.insert("end", message.rstrip() + "\n")
            widget.see("end")
            widget.configure(state="disabled")

        def log(self, message: str, *, pane=None) -> None:
            self._write(pane or self.output, message)
            self.status_label.set(message.splitlines()[0][:150])

        def _poll_lsp_diagnostics(self) -> None:
            for path, document in tuple(self.lsp_documents.items()):
                session_key, uri, _version = document
                session = self.lsp_sessions.get(session_key)
                if session is None or not session.channel.running:
                    continue
                revision = session.diagnostic_revision(uri)
                cache_key = (session_key, uri)
                if revision <= self._seen_lsp_diagnostics.get(cache_key, 0):
                    continue
                self._seen_lsp_diagnostics[cache_key] = revision
                items = session.diagnostics(uri)
                lines = [f"LSP DIAGNOSTICS · {session_key} · {path} · {len(items)} items"]
                for item in items:
                    level = {1: "ERROR", 2: "WARNING", 3: "INFO", 4: "HINT"}.get(item.get("severity"), "ITEM")
                    start = item.get("range", {}).get("start", {})
                    lines.append(
                        f"{level} {start.get('line', 0) + 1}:{start.get('character', 0) + 1} "
                        f"{item.get('code', '')} {item.get('message', '')}"
                    )
                if not items:
                    lines.append("No diagnostics.")
                self.events.put(("diagnostics", "\n".join(lines)))

        def _drain_events(self) -> None:
            if self._closing:
                return
            self._poll_lsp_diagnostics()
            while True:
                try:
                    kind, message = self.events.get_nowait()
                except queue.Empty:
                    break
                if kind == "refresh":
                    self.refresh_tree()
                elif kind == "dependencies":
                    self.log(message, pane=self.dependencies_output)
                elif kind == "diagnostics":
                    self.log(message, pane=self.diagnostics_output)
                elif kind == "debug":
                    self.log(message, pane=self.debug_output)
                elif kind == "health":
                    self.log(message, pane=self.health_output)
                elif kind == "fleet":
                    self.log(message, pane=self.fleet_output)
                elif kind == "engine":
                    self.log(message, pane=self.problems)
                    self._refresh_engine_tree()
                else:
                    self.log(message, pane=self.git_output if kind == "git" else self.output)
            self.root.after(100, self._drain_events)

        def _prepare_workspace_switch(self, next_root: Path) -> bool:
            if self.workspace is None or self.workspace == next_root:
                return True
            if self.dirty:
                answer = messagebox.askyesnocancel(
                    APP_TITLE,
                    "The current workspace has unsaved files.\n\nYes = save all and switch\nNo = discard changes and switch\nCancel = stay in this workspace",
                )
                if answer is None:
                    return False
                if answer:
                    self.save_all()
                    if self.dirty:
                        return False
            self._workspace_revision += 1
            for session in tuple(self.lsp_sessions.values()):
                try:
                    session.channel.stop()
                except EngineError:
                    pass
            self.lsp_sessions.clear()
            self.lsp_documents.clear()
            self._seen_lsp_diagnostics.clear()
            if self.dap_session is not None:
                try:
                    self.dap_session.channel.stop()
                except EngineError:
                    pass
                self.dap_session = None
            for tab_id in self.editor_tabs.tabs():
                self.editor_tabs.forget(tab_id)
            self.open_buffers.clear()
            self.buffer_frames.clear()
            self.dirty.clear()
            self.breakpoints.clear()
            self.current_repo = None
            return True

        def _set_workspace(self, path: Path | None) -> None:
            if path is None:
                self.workspace = None
                self.workspace_label.configure(text="NO WORKSPACE")
                self.file_tree.delete(*self.file_tree.get_children())
                self.context_label.set("Open a parent folder containing one or more repositories, or open a single project.")
                return
            root = Path(path).expanduser().resolve()
            if not root.is_dir():
                messagebox.showerror(APP_TITLE, "Workspace folder does not exist.")
                return
            if not self._prepare_workspace_switch(root):
                return
            self.workspace = root
            self.workspace_label.configure(text=str(root))
            self.context_label.set(f"Workspace: {root}\n\nProject folders remain separate. The IDE shares navigation, tasks, tool discovery and Git controls without rewriting their build systems.")
            self.refresh_tree()
            self.log(f"Workspace opened: {root}")

        def choose_workspace(self) -> None:
            chosen = filedialog.askdirectory(title="Open workspace or fleet root", initialdir=str(self.workspace or Path.home()))
            if chosen:
                self._set_workspace(Path(chosen))

        def _refresh_tools(self) -> None:
            self.tools_tree.delete(*self.tools_tree.get_children())
            inventory = toolchain_inventory()
            for entry in inventory["tools"]:
                self.tools_tree.insert("", "end", iid=entry["id"], text=f"{entry['id']}  [{entry['category']}]",
                                       values=("READY" if entry["available"] else "—"))
            self.log(inventory["probe"])

        def refresh_tree(self) -> None:
            self.file_tree.delete(*self.file_tree.get_children())
            if not self.workspace:
                return
            self.file_tree.insert("", "end", iid=".", text=self.workspace.name or str(self.workspace), open=True)
            count = 0
            for current, dirs, files in os.walk(self.workspace):
                current_path = Path(current)
                relative_dir = current_path.relative_to(self.workspace)
                dirs[:] = sorted(name for name in dirs if name not in IGNORED_DIRS and not name.startswith(".cache"))
                parent_id = "." if relative_dir == Path(".") else relative_dir.as_posix()
                depth = len(relative_dir.parts)
                if depth >= 5:
                    dirs[:] = []
                for name in dirs:
                    rel = (relative_dir / name).as_posix()
                    if not self.file_tree.exists(rel):
                        self.file_tree.insert(parent_id, "end", iid=rel, text=f"▸ {name}", open=False)
                        count += 1
                for name in sorted(files):
                    path = current_path / name
                    if path.suffix not in TEXT_SUFFIXES and name not in {"Dockerfile", "Makefile", "CMakeLists.txt", ".vhs-ide.json"}:
                        continue
                    rel = (relative_dir / name).as_posix()
                    if not self.file_tree.exists(rel):
                        self.file_tree.insert(parent_id, "end", iid=rel, text=name)
                        count += 1
                    if count >= MAX_TREE_ENTRIES:
                        self.log("Explorer entry limit reached; narrow the workspace to a project folder.")
                        return

        def open_tree_item(self, _event=None) -> None:
            selection = self.file_tree.selection()
            if not selection or not self.workspace:
                return
            relative = selection[0]
            if relative == ".":
                return
            path = resolve_workspace_path(self.workspace, relative)
            if path.is_file():
                self.open_path(path)
            elif path.is_dir():
                item = self.file_tree.item(relative, "open")
                self.file_tree.item(relative, open=not item)

        def open_file(self) -> None:
            if not self.workspace:
                self.choose_workspace()
            if not self.workspace:
                return
            chosen = filedialog.askopenfilename(title="Open source file", initialdir=str(self.workspace))
            if chosen:
                path = resolve_workspace_path(self.workspace, chosen)
                self.open_path(path)

        def open_path(self, path: Path) -> None:
            if not self.workspace:
                return
            path = resolve_workspace_path(self.workspace, path)
            key = path.relative_to(self.workspace).as_posix()
            if key in self.open_buffers:
                frame = self.buffer_frames.get(key)
                if frame is not None:
                    self.editor_tabs.select(frame)
                    return
            try:
                content = _read_text(path)
            except (OSError, StudioError) as error:
                messagebox.showerror(APP_TITLE, str(error))
                return
            frame = ttk.Frame(self.editor_tabs)
            palette = self.root._studio_palette
            editor = tk.Text(frame, undo=True, wrap="none",
                             background=palette["editor_bg"], foreground=palette["editor_fg"],
                             insertbackground=palette["focus"], selectbackground=palette["selection"],
                             selectforeground=palette["selection_fg"],
                             font=studio_font(self.root, "mono", 10), padx=10, pady=10,
                             borderwidth=0, highlightthickness=1,
                             highlightbackground=palette["border"], highlightcolor=palette["focus"])
            yscroll = ttk.Scrollbar(frame, orient="vertical", command=editor.yview)
            xscroll = ttk.Scrollbar(frame, orient="horizontal", command=editor.xview)
            editor.configure(yscrollcommand=yscroll.set, xscrollcommand=xscroll.set)
            yscroll.pack(side="right", fill="y")
            xscroll.pack(side="bottom", fill="x")
            editor.pack(fill="both", expand=True)
            editor.insert("1.0", content)
            editor.edit_modified(False)
            editor.bind("<<Modified>>", lambda event, item=key: self._buffer_modified(item))
            editor.bind("<F9>", lambda _event: self.toggle_breakpoint())
            self.editor_tabs.add(frame, text=path.name, padding=2)
            self.open_buffers[key] = editor
            self.buffer_frames[key] = frame
            self.editor_tabs.select(frame)
            self.current_key = key
            lang = detect_language(path)
            self.language_label.set(f"Language: {lang}")
            self.log(f"Opened {key} · {lang}")

        def _buffer_modified(self, key: str) -> None:
            editor = self.open_buffers.get(key)
            if editor and editor.edit_modified():
                self.dirty.add(key)
                editor.edit_modified(False)
                self._update_tab_label(key)
                self._sync_lsp_buffer(key, editor)

        def _update_tab_label(self, key: str) -> None:
            frame = self.buffer_frames.get(key)
            if frame is not None:
                self.editor_tabs.tab(frame, text=Path(key).name + (" ●" if key in self.dirty else ""))

        def _tab_changed(self, _event=None) -> None:
            selected = self.editor_tabs.select()
            if not selected or not self.workspace:
                return
            for key, editor in self.open_buffers.items():
                if self.buffer_frames.get(key) is not None and selected == str(self.buffer_frames[key]):
                    self.current_key = key
                    self.language_label.set(f"Language: {detect_language(key)}")
                    self.context_label.set(f"File: {key}\nLanguage: {detect_language(key)}\nSize limit: {MAX_FILE_BYTES:,} bytes")
                    return

        def _current(self) -> tuple[str, tk.Text] | tuple[None, None]:
            if not self.workspace:
                return None, None
            selected = self.editor_tabs.select()
            if not selected:
                return None, None
            for key, editor in self.open_buffers.items():
                if self.buffer_frames.get(key) is not None and selected == str(self.buffer_frames[key]):
                    return key, editor
            return None, None

        def _write_buffer(self, key: str, editor: tk.Text) -> None:
            path = resolve_workspace_path(self.workspace, key)
            _write_text(path, editor.get("1.0", "end-1c"))
            self.dirty.discard(key)
            self._update_tab_label(key)
            self.log(f"Saved {key}")

        def save_current(self) -> None:
            key, editor = self._current()
            if not key or not editor:
                self.log("No active editor buffer.")
                return
            try:
                self._write_buffer(key, editor)
            except (OSError, StudioError) as error:
                messagebox.showerror(APP_TITLE, str(error))

        def save_all(self) -> None:
            if not self.workspace:
                return
            for key in tuple(self.dirty):
                editor = self.open_buffers.get(key)
                if editor:
                    try:
                        self._write_buffer(key, editor)
                    except (OSError, StudioError) as error:
                        messagebox.showerror(APP_TITLE, str(error))
                        return
            self.log("All modified buffers saved.")

        def new_file(self) -> None:
            if not self.workspace:
                self.choose_workspace()
            if not self.workspace:
                return
            name = simpledialog.askstring(APP_TITLE, "New file path relative to workspace:")
            if not name:
                return
            try:
                path = resolve_workspace_path(self.workspace, name)
                if path.exists():
                    raise StudioError("file already exists")
                _write_text(path, "")
                self.refresh_tree()
                self.open_path(path)
            except (OSError, StudioError) as error:
                messagebox.showerror(APP_TITLE, str(error))

        def _save_dirty_before_action(self, action: str) -> bool:
            if not self.dirty:
                return True
            count = len(self.dirty)
            prompt = (
                f"Save {count} modified editor buffer(s) before {action}?\n\n"
                "Declining cancels this action so unsaved source is not mistaken for the on-disk version."
            )
            if not messagebox.askyesno(APP_TITLE, prompt):
                return False
            self.save_all()
            return not self.dirty

        def run_task(self, task: str) -> None:
            if not self._save_dirty_before_action(task.upper()):
                return
            key, _editor = self._current()
            if not self.workspace:
                messagebox.showinfo(APP_TITLE, "Open a workspace first.")
                return
            source = resolve_workspace_path(self.workspace, key) if key else None
            project_root = find_project_root(self.workspace, source)
            if source is None and self.current_repo is not None:
                selected_root = self._repo_local_path(self.current_repo)
                if selected_root is not None and (selected_root / ".git").exists():
                    project_root = selected_root
            try:
                plan = TaskEngine.plan(project_root, task, source)
            except (StudioError, EngineError) as error:
                messagebox.showerror(APP_TITLE, str(error))
                return
            if not plan:
                self.log(f"No safe default {task} action for this context. Add an argv array to .vhs-ide.json or select a supported project source.")
                return
            pretty = "\n".join("  " + " ".join(argv) for argv in plan)
            if not messagebox.askyesno(APP_TITLE, f"This will execute project code or build tools in the selected workspace.\n\n{task.upper()} plan:\n{pretty}\n\nRun only trusted source code. Continue?"):
                return
            self._run_async(plan, project_root, f"{task.upper()}")

        def run_fleet_task(self, task: str) -> None:
            if task not in {"check", "build", "test"}:
                self.log("Fleet task must be check, build or test.", pane=self.fleet_output)
                return
            if not self.workspace:
                messagebox.showinfo(APP_TITLE, "Open a parent workspace containing local repositories first.")
                return
            if not self._save_dirty_before_action(f"fleet {task.upper()}"):
                return
            try:
                planned, skipped = TaskEngine.plan_fleet(
                    self.workspace,
                    ((repo.name, repo.folder_name) for repo in FLEET),
                    task,
                )
            except (StudioError, EngineError) as error:
                self.log(f"Cannot plan fleet task: {error}", pane=self.fleet_output)
                return
            if not planned:
                self.log(f"FLEET {task.upper()}: no local repository has a recognized task plan.\n" +
                         "\n".join(f"{name}: {reason}" for name, reason in skipped),
                         pane=self.fleet_output)
                self.output_tabs.select(self.fleet_output)
                return
            lines = [f"FLEET {task.upper()} PLAN · {len(planned)} projects"]
            for name, project_root, commands in planned:
                lines.append(f"\n[{name}] {project_root}")
                lines.extend("  " + " ".join(argv) for argv in commands)
            if skipped:
                lines.append("\nSkipped:")
                lines.extend(f"  {name}: {reason}" for name, reason in skipped)
            lines.append("\nEach repository keeps its own build/test contract. Projects run sequentially; no merge or source migration occurs.")
            plan_text = "\n".join(lines)
            self.log(plan_text, pane=self.fleet_output)
            self.output_tabs.select(self.fleet_output)
            if not messagebox.askyesno(APP_TITLE, plan_text[:12000] + "\n\nExecute this fleet plan?"):
                return

            def worker() -> None:
                summary = []
                for name, project_root, commands in planned:
                    self.events.put(("fleet", f"[{name}] {task.upper()} started"))
                    repo_ok = True
                    for argv in commands:
                        self.events.put(("fleet", f"[{name}] $ {' '.join(argv)}"))
                        try:
                            result = subprocess.run(
                                list(argv), cwd=project_root, shell=False, capture_output=True,
                                text=True, errors="replace", timeout=MAX_TASK_SECONDS, check=False,
                            )
                        except (OSError, subprocess.TimeoutExpired) as error:
                            self.events.put(("fleet", f"[{name}] ERROR: {error}"))
                            repo_ok = False
                            break
                        if result.stdout:
                            self.events.put(("fleet", f"[{name}]\n{result.stdout}"))
                        if result.stderr:
                            self.events.put(("fleet", f"[{name}]\n{result.stderr}"))
                        combined = "\n".join(part for part in (result.stdout, result.stderr) if part)
                        diagnostics = parse_diagnostics(combined, root=project_root, source=f"fleet-{task}") if combined else []
                        if diagnostics:
                            rendered = [f"[{name}] {len(diagnostics)} normalized diagnostics"]
                            rendered.extend(
                                f"{item.severity.upper()} {item.path}:{item.line}:{item.column} {item.message}"
                                for item in diagnostics
                            )
                            self.events.put(("fleet", "\n".join(rendered)))
                        if result.returncode != 0:
                            repo_ok = False
                            self.events.put(("fleet", f"[{name}] FAILED (exit {result.returncode}); later repositories will continue."))
                            break
                    summary.append(f"{name}: {'PASS' if repo_ok else 'FAIL'}")
                summary.extend(f"{name}: SKIPPED ({reason})" for name, reason in skipped)
                self.events.put(("fleet", "FLEET RESULT\n" + "\n".join(summary)))

            threading.Thread(target=worker, name=f"fleet-{task}", daemon=True).start()

        def show_fleet_status(self) -> None:
            if not self.workspace:
                self.log("Open a workspace first.", pane=self.fleet_output)
                return
            git = shutil.which("git")
            if not git:
                self.log("Git is not available on PATH.", pane=self.fleet_output)
                return
            repositories = [
                (repo.name, self._repo_local_path(repo))
                for repo in FLEET
            ]
            self.log("Collecting local Git status across the repository fleet...", pane=self.fleet_output)

            def worker() -> None:
                self.events.put(("fleet", "FLEET GIT STATUS"))
                for name, repo_path in repositories:
                    if repo_path is None or not (repo_path / ".git").exists():
                        self.events.put(("fleet", f"{name:<12} NOT CLONED"))
                        continue
                    try:
                        result = subprocess.run(
                            [git, "status", "--short", "--branch"],
                            cwd=repo_path, shell=False, capture_output=True, text=True,
                            errors="replace", timeout=15, check=False,
                        )
                        state = result.stdout.strip() or "(clean)"
                        self.events.put(("fleet", f"{name:<12} {state}"))
                        if result.returncode != 0 and result.stderr:
                            self.events.put(("fleet", f"{name:<12} ERROR: {result.stderr.strip()}"))
                    except (OSError, subprocess.TimeoutExpired) as error:
                        self.events.put(("fleet", f"{name:<12} ERROR: {error}"))
                self.events.put(("fleet", "Fleet Git status complete. This was read-only."))

            threading.Thread(target=worker, name="fleet-status", daemon=True).start()

        def _run_async(self, plan: Sequence[Sequence[str]], cwd: Path, label: str, *, pane: str = "output") -> None:
            def worker() -> None:
                for argv in plan:
                    self.events.put((pane, f"$ {' '.join(argv)}"))
                    try:
                        result = subprocess.run(
                            list(argv), cwd=cwd, shell=False, capture_output=True,
                            text=True, errors="replace", timeout=MAX_TASK_SECONDS,
                            check=False,
                        )
                    except (OSError, subprocess.TimeoutExpired) as error:
                        self.events.put((pane, f"{label} failed: {error}"))
                        return
                    if result.stdout:
                        self.events.put((pane, result.stdout))
                    if result.stderr:
                        self.events.put((pane, result.stderr))
                    combined = "\n".join(part for part in (result.stdout, result.stderr) if part)
                    if combined:
                        try:
                            items = parse_diagnostics(combined, root=cwd, source=label.casefold())
                        except EngineError:
                            items = []
                        if items:
                            rendered = [f"{label} · normalized diagnostics · {len(items)}"]
                            for item in items:
                                rendered.append(f"{item.severity.upper()} {item.path}:{item.line}:{item.column} [{item.source}] {item.message}")
                            self.events.put(("diagnostics", "\n".join(rendered)))
                    if result.returncode != 0:
                        self.events.put((pane, f"{label} stopped with exit code {result.returncode}"))
                        return
                self.events.put((pane, f"{label} completed successfully."))
            threading.Thread(target=worker, daemon=True).start()

        def format_current(self) -> None:
            key, editor = self._current()
            if not key or not self.workspace:
                self.log("Open a source file before formatting.")
                return
            path = resolve_workspace_path(self.workspace, key)
            language = detect_language(path)
            formatters = {
                "Python": (("ruff", "format", str(path)), ("black", str(path))),
                "C": (("clang-format", "-i", str(path)),),
                "C++": (("clang-format", "-i", str(path)),),
                "JavaScript": (("prettier", "--write", str(path)),),
                "TypeScript": (("prettier", "--write", str(path)),),
                "JSON": (("prettier", "--write", str(path)),),
                "CSS": (("prettier", "--write", str(path)),),
                "HTML": (("prettier", "--write", str(path)),),
                "Rust": (("rustfmt", str(path)),),
                "Go": (("gofmt", "-w", str(path)),),
                "Swift": (("swift-format", "format", "--in-place", str(path)),),
            }
            candidates = formatters.get(language, ())
            command = next((candidate for candidate in candidates if shutil.which(candidate[0])), None)
            if not command:
                self.log(f"No known formatter found for {language}.")
                return
            if not messagebox.askyesno(APP_TITLE, f"Formatter will modify {key}:\n{' '.join(command)}\n\nContinue?"):
                return
            if not self._save_dirty_before_action("formatting"):
                return
            self._run_async((command,), self.workspace, "FORMAT")
            self.events.put(("output", "Formatter started; reload the file after completion if external changes are not visible."))

        def git_action(self, action: str) -> None:
            if not self.workspace:
                return
            root = self._active_git_root()
            if root is None:
                self.log("Select a repository or open a source file inside a Git checkout.")
                return
            try:
                argv = git_command(root, action)
            except StudioError as error:
                self.log(str(error), pane=self.git_output)
                return
            if action == "pull" and not self._save_dirty_before_action("Git fast-forward pull"):
                return
            if action in {"fetch", "pull", "push"}:
                if not messagebox.askyesno(APP_TITLE, f"Run explicit Git network action?\n\n{' '.join(argv)}"):
                    return
            self._run_async((argv,), root, f"GIT {action.upper()}", pane="git")

        def _git_root(self, path: Path) -> Path | None:
            current = path.resolve()
            for candidate in (current, *current.parents):
                if (candidate / ".git").exists():
                    return candidate
            return None

        def _repo_local_path(self, repo: Repository) -> Path | None:
            if self.workspace is None:
                return None
            if self.workspace.name.casefold() == repo.folder_name.casefold() and (self.workspace / ".git").exists():
                return self.workspace
            return self.workspace / repo.folder_name

        def _active_git_root(self) -> Path | None:
            if self.workspace is None:
                return None
            key, _editor = self._current()
            if key:
                return self._git_root(resolve_workspace_path(self.workspace, key))
            if (self.workspace / ".git").exists():
                return self.workspace
            if self.current_repo is not None:
                selected_root = self._repo_local_path(self.current_repo)
                if selected_root is not None:
                    return self._git_root(selected_root)
            return None

        def stage_current(self) -> None:
            key, _editor = self._current()
            if not key or not self.workspace:
                self.log("Choose a file tab before staging.")
                return
            root = self._git_root(resolve_workspace_path(self.workspace, key))
            if root is None:
                self.log("Current file is not inside a Git repository.", pane=self.git_output)
                return
            if not self._save_dirty_before_action("staging the selected file"):
                return
            try:
                argv = git_command(root, "stage-file", file_path=resolve_workspace_path(self.workspace, key))
            except StudioError as error:
                self.log(str(error), pane=self.git_output)
                return
            self._run_async((argv,), root, "GIT STAGE", pane="git")

        def commit(self) -> None:
            if not self.workspace:
                return
            root = self._active_git_root()
            if root is None:
                self.log("Select a repository or open a source file inside a Git checkout.", pane=self.git_output)
                return
            message = simpledialog.askstring(APP_TITLE, "Commit message (only already-staged files will be committed):")
            if not message:
                return
            try:
                argv = git_command(root, "commit", message=message)
            except StudioError as error:
                messagebox.showerror(APP_TITLE, str(error))
                return
            if messagebox.askyesno(APP_TITLE, f"Commit staged changes?\n\n{' '.join(argv)}"):
                self._run_async((argv,), root, "GIT COMMIT", pane="git")

        def find_in_workspace(self) -> None:
            if not self.workspace:
                return
            query = simpledialog.askstring(APP_TITLE, "Search in workspace:")
            if not query:
                return
            try:
                results = search_workspace(self.workspace, query)
            except StudioError as error:
                messagebox.showerror(APP_TITLE, str(error))
                return
            self.search_output.text.configure(state="normal")
            self.search_output.text.delete("1.0", "end")
            for relative, line, content in results:
                self.search_output.text.insert("end", f"{relative}:{line}: {content}\n")
            self.search_output.text.configure(state="disabled")
            self.output_tabs.select(self.search_output)
            self.log(f"Search found {len(results)} matches.", pane=self.search_output)

        def _refresh_engine_tree(self) -> None:
            if not hasattr(self, "engine_tree"):
                return
            self.engine_tree.delete(*self.engine_tree.get_children())
            for session_key, session in sorted(self.lsp_sessions.items()):
                state = "LIVE" if session.channel.running else "STOPPED"
                self.engine_tree.insert("", "end", iid=f"lsp-{session_key}", text=f"LSP · {session_key}", values=(state,))
            if self.dap_session is not None:
                state = "LIVE" if self.dap_session.channel.running else "STOPPED"
                self.engine_tree.insert("", "end", iid="dap-active", text="DAP · active session", values=(state,))
            for adapter in LANGUAGES:
                if adapter.language_servers:
                    found = next((name for name in adapter.language_servers if shutil.which(name)), None)
                    active_for_language = any(key.startswith(adapter.name + "@") and item.channel.running for key, item in self.lsp_sessions.items())
                    if found and not active_for_language:
                        iid = f"lsp-detected-{adapter.name}"
                        self.engine_tree.insert("", "end", iid=iid, text=f"LSP · {adapter.name}", values=("FOUND",))
                if adapter.debuggers:
                    found = next((name for name in adapter.debuggers if shutil.which(name)), None)
                    if found and adapter.name.casefold() != "reaper":
                        iid = f"dap-detected-{adapter.name}"
                        if not self.engine_tree.exists(iid):
                            self.engine_tree.insert("", "end", iid=iid, text=f"DAP · {adapter.name}", values=("FOUND",))

        def _active_file_context(self):
            key, editor = self._current()
            if not key or editor is None or self.workspace is None:
                raise StudioError("open a source file first")
            path = resolve_workspace_path(self.workspace, key)
            if not path.is_file():
                raise StudioError("active source file no longer exists")
            project_root = find_project_root(self.workspace, path)
            return key, editor, path, project_root

        def _language_id(self, language: str) -> str:
            return {
                "C++": "cpp", "C#": "csharp", "Reaper": "reaper",
                "PowerShell": "powershell", "Dockerfile": "dockerfile",
                "Plain Text": "plaintext", "C/C++ Build": "cmake",
            }.get(language, language.casefold())

        def _lsp_position(self, editor):
            index = editor.index("insert")
            row_text, column_text = index.split(".", 1)
            row = max(0, int(row_text) - 1)
            column = int(column_text)
            line = editor.get(f"{row + 1}.0", f"{row + 1}.end")
            utf16_column = len(line[:column].encode("utf-16-le")) // 2
            return row, utf16_column

        def _sync_lsp_buffer(self, key: str, editor) -> None:
            path = resolve_workspace_path(self.workspace, key) if self.workspace else None
            if path is None:
                return
            text = editor.get("1.0", "end-1c")
            document = self.lsp_documents.get(path)
            if document is not None:
                session_key, uri, version = document
                session = self.lsp_sessions.get(session_key)
                if session is not None and session.channel.running:
                    try:
                        next_version = version + 1
                        session.change_document(uri, text, next_version)
                        self.lsp_documents[path] = (session_key, uri, next_version)
                        self.events.put(("engine", f"LSP {session_key}: synchronized {key} v{next_version}"))
                    except EngineError as error:
                        self.events.put(("engine", f"LSP {session_key}: {error}"))

        def start_lsp(self) -> None:
            try:
                key, editor, path, root = self._active_file_context()
                language = detect_language(path)
                command = resolve_protocol_command(root, language, "lsp")
            except (StudioError, EngineError) as error:
                messagebox.showerror(APP_TITLE, str(error))
                return
            session_key = f"{language}@{root}"
            existing = self.lsp_sessions.get(session_key)
            buffer_text = editor.get("1.0", "end-1c")
            if self._lsp_starting.get(session_key) == self._workspace_revision:
                self.log(f"LSP startup is already in progress for {session_key}.", pane=self.problems)
                return
            if existing is not None and existing.channel.running:
                if path in self.lsp_documents:
                    self.log(f"LSP {language} already has {key} open.", pane=self.problems)
                    return
                try:
                    self._write_buffer(key, editor)
                    uri = existing.open_document(path, buffer_text, self._language_id(language))
                    self.lsp_documents[path] = (session_key, uri, 1)
                    self.log(f"LSP {session_key}: opened additional document {key}.", pane=self.problems)
                    self._refresh_engine_tree()
                except EngineError as error:
                    self.log(f"LSP {session_key}: {error}", pane=self.problems)
                return
            if not messagebox.askyesno(APP_TITLE, f"Start the language server using your current user account?\\n\\n{' '.join(command)}\\nWorkspace: {root}"):
                return
            self._write_buffer(key, editor)
            workspace_revision = self._workspace_revision
            self._lsp_starting[session_key] = workspace_revision

            def worker() -> None:
                session = None
                try:
                    session = LspSession(command, root)
                    capabilities = session.start()
                    uri = session.open_document(path, buffer_text, self._language_id(language))
                    if workspace_revision != self._workspace_revision:
                        session.shutdown()
                        self.events.put(("engine", f"Discarded stale LSP startup for {session_key}: workspace changed."))
                        return
                    self.lsp_sessions[session_key] = session
                    self.lsp_documents[path] = (session_key, uri, 1)
                    self.events.put(("engine", f"LSP {session_key} ready · {command[0]} · {len(capabilities)} server capabilities"))
                except (EngineError, OSError, ValueError) as error:
                    if session is not None:
                        session.shutdown()
                    self.events.put(("engine", f"LSP {language} failed: {error}"))
                finally:
                    if self._lsp_starting.get(session_key) == workspace_revision:
                        self._lsp_starting.pop(session_key, None)

            threading.Thread(target=worker, name=f"lsp-{language}", daemon=True).start()
            self.log(f"Starting LSP for {language} in {root}.")

        def stop_lsp(self) -> None:
            try:
                _key, _editor, path, root = self._active_file_context()
            except StudioError as error:
                self.log(str(error), pane=self.problems)
                return
            language = detect_language(path)
            session_key = f"{language}@{root}"
            session = self.lsp_sessions.get(session_key)
            if session is None:
                self.log(f"No LSP session is running for {session_key}.", pane=self.problems)
                return

            def worker() -> None:
                try:
                    session.shutdown()
                except EngineError as error:
                    self.events.put(("engine", f"LSP shutdown warning: {error}"))
                if self.lsp_sessions.get(session_key) is session:
                    self.lsp_sessions.pop(session_key, None)
                for opened_path, document in tuple(self.lsp_documents.items()):
                    if document[0] == session_key:
                        self.lsp_documents.pop(opened_path, None)
                for cache_key in tuple(self._seen_lsp_diagnostics):
                    if cache_key[0] == session_key:
                        self._seen_lsp_diagnostics.pop(cache_key, None)
                self.events.put(("engine", f"LSP session stopped: {session_key}"))

            threading.Thread(target=worker, name="lsp-stop", daemon=True).start()

        def _active_lsp(self):
            key, editor, path, root = self._active_file_context()
            language = detect_language(path)
            session_key = f"{language}@{root}"
            session = self.lsp_sessions.get(session_key)
            document = self.lsp_documents.get(path)
            if session is None or not session.channel.running or document is None or document[0] != session_key:
                raise EngineError(f"LSP for {language} is not connected to this file/project; use LSP Start first")
            return key, editor, language, session, document[1]

        def _show_lsp_result(self, title: str, result) -> None:
            encoded = json.dumps(result, ensure_ascii=False, indent=2, default=str)
            self.log(f"{title}\n{encoded[:18000]}", pane=self.problems)
            self.right_tabs.select(1)
            self.output_tabs.select(self.problems)

        def lsp_completion(self) -> None:
            try:
                _key, editor, language, session, uri = self._active_lsp()
                row, column = self._lsp_position(editor)
                result = session.completion(uri, row, column)
                self._show_lsp_result(f"LSP COMPLETION · {language}", result)
            except (StudioError, EngineError) as error:
                self.log(str(error), pane=self.problems)

        def lsp_hover(self) -> None:
            try:
                _key, editor, language, session, uri = self._active_lsp()
                row, column = self._lsp_position(editor)
                result = session.hover(uri, row, column)
                self._show_lsp_result(f"LSP HOVER · {language}", result)
            except (StudioError, EngineError) as error:
                self.log(str(error), pane=self.problems)

        def lsp_definition(self) -> None:
            try:
                _key, editor, language, session, uri = self._active_lsp()
                row, column = self._lsp_position(editor)
                result = session.definition(uri, row, column)
                self._show_lsp_result(f"LSP DEFINITION · {language}", result)
            except (StudioError, EngineError) as error:
                self.log(str(error), pane=self.problems)

        def lsp_references(self) -> None:
            try:
                _key, editor, language, session, uri = self._active_lsp()
                row, column = self._lsp_position(editor)
                result = session.references(uri, row, column)
                self._show_lsp_result(f"LSP REFERENCES · {language}", result)
            except (StudioError, EngineError) as error:
                self.log(str(error), pane=self.problems)

        def lsp_document_symbols(self) -> None:
            try:
                key, _editor, language, session, uri = self._active_lsp()
                result = session.document_symbols(uri)
                self._show_lsp_result(f"LSP DOCUMENT SYMBOLS · {language} · {key}", result)
            except (StudioError, EngineError) as error:
                self.log(str(error), pane=self.problems)

        def lsp_workspace_symbols(self) -> None:
            try:
                _key, _editor, _language, session, _uri = self._active_lsp()
                query = simpledialog.askstring(APP_TITLE, "Workspace symbol query (empty = list all supported symbols):")
                if query is None:
                    return
                result = session.workspace_symbols(query)
                self._show_lsp_result("LSP WORKSPACE SYMBOLS", result)
            except (StudioError, EngineError) as error:
                self.log(str(error), pane=self.problems)

        def lsp_code_actions(self) -> None:
            try:
                key, editor, language, session, uri = self._active_lsp()
                row, _column = self._lsp_position(editor)
                line_text = editor.get(f"{row + 1}.0", f"{row + 1}.end")
                end_column = len(line_text.encode("utf-16-le")) // 2
                range_ = {
                    "start": {"line": row, "character": 0},
                    "end": {"line": row, "character": end_column},
                }
                result = session.code_actions(uri, range_, session.diagnostics(uri))
                self._show_lsp_result(f"LSP CODE ACTIONS PREVIEW · {language} · {key}", result)
            except (StudioError, EngineError) as error:
                self.log(str(error), pane=self.problems)

        def lsp_rename(self) -> None:
            try:
                _key, editor, language, session, uri = self._active_lsp()
                new_name = simpledialog.askstring(APP_TITLE, "Rename symbol to:")
                if new_name is None:
                    return
                row, column = self._lsp_position(editor)
                result = session.rename(uri, row, column, new_name)
                self._show_lsp_result(f"LSP RENAME PREVIEW · {language} · {new_name}", result)
            except (StudioError, EngineError) as error:
                self.log(str(error), pane=self.problems)

        def lsp_semantic_tokens(self) -> None:
            try:
                _key, _editor, language, session, uri = self._active_lsp()
                result = session.semantic_tokens(uri)
                self._show_lsp_result(f"LSP SEMANTIC TOKENS · {language}", result)
            except (StudioError, EngineError) as error:
                self.log(str(error), pane=self.problems)

        def lsp_format_preview(self) -> None:
            try:
                _key, _editor, language, session, uri = self._active_lsp()
                result = session.format_document(uri)
                self._show_lsp_result(f"LSP FORMATTING EDITS · {language}", result)
            except (StudioError, EngineError) as error:
                self.log(str(error), pane=self.problems)

        def show_lsp_diagnostics(self) -> None:
            try:
                key, _editor, language, session, uri = self._active_lsp()
                items = session.diagnostics(uri)
                lines = [f"LSP DIAGNOSTICS · {language} · {key} · {len(items)} items"]
                for item in items:
                    level = {1: "ERROR", 2: "WARNING", 3: "INFO", 4: "HINT"}.get(item.get("severity"), "ITEM")
                    start = item.get("range", {}).get("start", {})
                    lines.append(f"{level} {start.get('line', 0) + 1}:{start.get('character', 0) + 1} {item.get('code', '')} {item.get('message', '')}")
                self.log("\n".join(lines), pane=self.diagnostics_output)
                self.output_tabs.select(self.diagnostics_output)
            except (StudioError, EngineError) as error:
                self.log(str(error), pane=self.diagnostics_output)

        def toggle_breakpoint(self) -> None:
            try:
                key, editor, path, _root = self._active_file_context()
            except StudioError as error:
                self.log(str(error), pane=self.debug_output)
                return
            line = int(editor.index("insert").split(".", 1)[0])
            lines = self.breakpoints.setdefault(str(path), set())
            if line in lines:
                lines.remove(line)
                label = "removed"
            else:
                lines.add(line)
                label = "added"
            if not lines:
                self.breakpoints.pop(str(path), None)
            if self.dap_session is not None and self.dap_session.channel.running:
                def worker() -> None:
                    try:
                        response = self.dap_session.set_breakpoints(path, self.breakpoints.get(str(path), set()))
                        self.events.put(("debug", f"DAP breakpoints {label} at {path}:{line}\n{json.dumps(response, ensure_ascii=False, indent=2)}"))
                    except EngineError as error:
                        self.events.put(("debug", f"DAP breakpoint update failed: {error}"))
                threading.Thread(target=worker, name="dap-breakpoints", daemon=True).start()
            else:
                self.log(f"Breakpoint {label}: {key}:{line}. Connect DAP to send it to the adapter.", pane=self.debug_output)

        def connect_dap(self) -> None:
            try:
                key, editor, path, root = self._active_file_context()
                language = detect_language(path)
                command = resolve_protocol_command(root, language, "dap")
            except (StudioError, EngineError) as error:
                messagebox.showerror(APP_TITLE, str(error))
                return
            if (self.dap_session is not None and self.dap_session.channel.running) or self._dap_starting_revision == self._workspace_revision:
                messagebox.showinfo(APP_TITLE, "A DAP session is already active or starting. Stop it before connecting another adapter.")
                return
            try:
                launch_options = resolve_debug_launch(root, language, path)
            except EngineError as error:
                messagebox.showerror(APP_TITLE, str(error))
                return
            preview = {
                "program": launch_options.get("program", str(path)),
                "cwd": launch_options.get("cwd", str(root)),
                "args": launch_options.get("args", []),
                "stopOnEntry": launch_options.get("stopOnEntry", True),
                "adapter": list(command),
            }
            if "env" in launch_options:
                preview["env"] = "<configured values hidden>"
            preview_text = json.dumps(preview, ensure_ascii=False, indent=2)
            if not messagebox.askyesno(
                APP_TITLE,
                "Launch this program under the configured debugger with these options?\\n\\n" + preview_text,
            ):
                return
            self._write_buffer(key, editor)
            workspace_revision = self._workspace_revision
            self._dap_starting_revision = workspace_revision

            def worker() -> None:
                session = None
                try:
                    session = DapSession(command, root)
                    capabilities = session.start()
                    session.launch(path, extra=launch_options)
                    pending_breakpoints = self.breakpoints.get(str(path), set())
                    if pending_breakpoints:
                        response = session.set_breakpoints(path, pending_breakpoints)
                        self.events.put(("debug", f"DAP breakpoints loaded\n{json.dumps(response, ensure_ascii=False, indent=2)}"))
                    session.configuration_done()
                    if workspace_revision != self._workspace_revision:
                        session.disconnect()
                        self.events.put(("engine", f"Discarded stale DAP launch for {path}: workspace changed."))
                        return
                    self.dap_session = session
                    self.events.put(("engine", f"DAP {language} connected · {command[0]} · {len(capabilities)} adapter capabilities"))
                    self.events.put(("debug", f"DAP LAUNCH\nLanguage: {language}\nProgram: {path}\nAdapter: {' '.join(command)}\n\nLaunch is stopped on entry when the adapter supports it."))
                except (EngineError, OSError, ValueError) as error:
                    if session is not None:
                        session.disconnect()
                    self.events.put(("engine", f"DAP {language} failed: {error}"))
                finally:
                    if self._dap_starting_revision == workspace_revision:
                        self._dap_starting_revision = None

            threading.Thread(target=worker, name=f"dap-{language}", daemon=True).start()
            self.log(f"Connecting DAP for {language}.")

        def dap_control(self, action: str) -> None:
            session = self.dap_session
            if session is None or not session.channel.running:
                self.log("No active DAP session.", pane=self.debug_output)
                return

            def worker() -> None:
                try:
                    result = session.control(action)
                    self.events.put(("debug", f"DAP {action.upper()}\n{json.dumps(result, ensure_ascii=False, indent=2, default=str)}"))
                    for event in session.drain_events():
                        self.events.put(("debug", f"DAP EVENT\n{json.dumps(event, ensure_ascii=False, indent=2, default=str)}"))
                except EngineError as error:
                    self.events.put(("debug", f"DAP {action} failed: {error}"))

            threading.Thread(target=worker, name=f"dap-{action}", daemon=True).start()

        def stop_dap(self) -> None:
            session = self.dap_session
            if session is None:
                self.log("No active DAP session.", pane=self.debug_output)
                return

            def worker() -> None:
                session.disconnect()
                self.dap_session = None
                self.events.put(("engine", "DAP session stopped."))
                self.events.put(("debug", "DAP session disconnected."))

            threading.Thread(target=worker, name="dap-stop", daemon=True).start()

        def show_debug_stack(self) -> None:
            session = self.dap_session
            if session is None or not session.channel.running:
                self.log("No active DAP session.", pane=self.debug_output)
                return

            def worker() -> None:
                try:
                    threads = session.threads()
                    thread_id = (threads.get("threads") or [{}])[0].get("id", 1)
                    stack = session.stack_trace(thread_id)
                    frames = stack.get("stackFrames") or []
                    lines = ["DAP THREADS", json.dumps(threads, ensure_ascii=False, indent=2),
                             "\nDAP STACK", json.dumps(stack, ensure_ascii=False, indent=2)]
                    if frames:
                        scopes = session.scopes(frames[0].get("id", 0))
                        lines.extend(["\nDAP SCOPES", json.dumps(scopes, ensure_ascii=False, indent=2)])
                        variables = []
                        for item in scopes.get("scopes", [])[:8]:
                            reference = item.get("variablesReference", 0)
                            if reference:
                                variables.append({"scope": item.get("name"), "variables": session.variables(reference)})
                        if variables:
                            lines.extend(["\nDAP VARIABLES", json.dumps(variables, ensure_ascii=False, indent=2)])
                    self.events.put(("debug", "\n".join(lines)))
                except EngineError as error:
                    self.events.put(("debug", f"DAP stack inspection failed: {error}"))

            threading.Thread(target=worker, name="dap-inspect", daemon=True).start()

        def show_dependencies(self) -> None:
            if not self.workspace:
                self.log("Open a workspace first.", pane=self.dependencies_output)
                return
            try:
                dependencies = workspace_dependencies(self.workspace)
            except (EngineError, OSError) as error:
                self.log(str(error), pane=self.dependencies_output)
                return
            lines = [f"LOCAL DEPENDENCY GRAPH · {len(dependencies)} records",
                     "Read from manifests only. No package registries or networks were contacted."]
            for item in dependencies:
                lines.append(f"{item.repository:<12} {item.manager:<12} {item.name:<36} {item.version}  [{item.manifest}]")
            if not dependencies:
                lines.append("No supported dependency manifests found.")
            self.log("\n".join(lines), pane=self.dependencies_output)
            self.output_tabs.select(self.dependencies_output)

        def show_health(self) -> None:
            if not self.workspace:
                self.log("Open a workspace first.", pane=self.health_output)
                return
            try:
                report = workspace_health(self.workspace)
            except (EngineError, OSError) as error:
                self.log(str(error), pane=self.health_output)
                return
            lines = ["WORKSPACE HEALTH SNAPSHOT"]
            lines.extend(f"{key.replace('_', ' ').title():<20} {value}" for key, value in report.items())
            lines.extend(["", "Structural inventory only: no build, tests, network scan or security verdict was executed."])
            self.log("\n".join(lines), pane=self.health_output)
            self.output_tabs.select(self.health_output)

        def show_project_index(self) -> None:
            if not self.workspace:
                self.log("Open a workspace first.", pane=self.problems)
                return
            rows = ["PROJECT FEDERATION MAP", f"Workspace: {self.workspace}", ""]
            candidates = [self.workspace] if (self.workspace / ".git").exists() else [
                self.workspace / repo.folder_name for repo in FLEET
                if (self.workspace / repo.folder_name / ".git").exists()
            ]
            for root in candidates:
                manifests = [name for name in (
                    "pyproject.toml", "Cargo.toml", "go.mod", "package.json",
                    "CMakeLists.txt", "pom.xml", "build.gradle", "Package.swift",
                    "composer.json", ".vhs-ide.json",
                ) if (root / name).is_file()]
                rows.append(f"{root.name:<16} {', '.join(manifests) if manifests else 'no recognized project manifest'}")
            rows.extend(["", f"Configured fleet entries: {len(FLEET)}",
                         "Project ownership remains separate; this map does not combine source trees."])
            self.log("\n".join(rows), pane=self.problems)
            self.output_tabs.select(self.problems)

        def select_repo(self, _event=None) -> None:
            selected = self.fleet_tree.selection()
            if not selected:
                return
            name = selected[0]
            self.current_repo = next((repo for repo in FLEET if repo.name == name), None)
            if self.current_repo:
                local = self._repo_local_path(self.current_repo)
                state = "present" if local and local.is_dir() and (local / ".git").exists() else "not cloned"
                self.context_label.set(f"{name}\n{self.current_repo.role}\n\nLanguages: {', '.join(self.current_repo.languages)}\nLocal checkout: {state}\n\nGitHub: {self.current_repo.url.removesuffix('.git')}")

        def clone_selected(self) -> None:
            if not self.workspace or not self.current_repo:
                messagebox.showinfo(APP_TITLE, "Select a repository in the Fleet tab and open a parent workspace first.")
                return
            local = self._repo_local_path(self.current_repo)
            if local is not None and (local / ".git").exists():
                self.log(f"{self.current_repo.name} is already the active local checkout.", pane=self.git_output)
                return
            self._clone_repositories((self.current_repo,))

        def clone_fleet(self) -> None:
            if not self.workspace:
                self.choose_workspace()
            if not self.workspace:
                return
            missing = tuple(repo for repo in FLEET if (self._repo_local_path(repo) is None or not self._repo_local_path(repo).exists()))
            if not missing:
                self.log("All listed fleet repositories already have local folders.")
                return
            names = ", ".join(repo.name for repo in missing)
            if not messagebox.askyesno(APP_TITLE, f"Clone {len(missing)} repositories into:\n{self.workspace}\n\n{names}\n\nThis uses GitHub over the network and does not merge their source trees. Continue?"):
                return
            self._clone_repositories(missing)

        def _clone_repositories(self, repositories: Iterable[Repository]) -> None:
            if not self.workspace:
                return
            selected = tuple(repositories)
            git = shutil.which("git")
            if not git:
                self.log("Git is not available on PATH.", pane=self.git_output)
                return
            root = self.workspace

            def worker() -> None:
                for repo in selected:
                    destination = root / repo.folder_name
                    if destination.exists():
                        self.events.put(("git", f"SKIP {repo.name}: destination already exists."))
                        continue
                    self.events.put(("git", f"$ git clone {repo.url} {destination}"))
                    try:
                        result = subprocess.run([git, "clone", "--", repo.url, str(destination)],
                                                cwd=root, shell=False, capture_output=True,
                                                text=True, errors="replace", timeout=1800, check=False)
                    except (OSError, subprocess.TimeoutExpired) as error:
                        self.events.put(("git", f"CLONE {repo.name} failed: {error}"))
                        continue
                    if result.returncode == 0:
                        self.events.put(("git", f"CLONED {repo.name}"))
                    else:
                        self.events.put(("git", f"CLONE {repo.name} failed ({result.returncode}): {result.stderr[-1200:]}"))
                self.events.put(("git", "Fleet clone pass completed."))
                self.events.put(("refresh", ""))
            threading.Thread(target=worker, daemon=True).start()

        def sync_fleet(self) -> None:
            if not self.workspace:
                return
            local_repositories = tuple((repo, self._repo_local_path(repo)) for repo in FLEET)
            repositories = tuple((repo, path) for repo, path in local_repositories if path is not None and (path / ".git").exists())
            if not repositories:
                self.log("No cloned fleet repositories found.")
                return
            if not messagebox.askyesno(APP_TITLE, f"Fetch remote refs for {len(repositories)} local repositories?\nNo checkout will be changed and no merge will be performed."):
                return
            git = shutil.which("git")
            if not git:
                self.log("Git is not available on PATH.", pane=self.git_output)
                return
            root = self.workspace

            def worker() -> None:
                for repo, cwd in repositories:
                    result = subprocess.run([git, "fetch", "--all", "--prune"], cwd=cwd,
                                            shell=False, capture_output=True, text=True,
                                            errors="replace", timeout=MAX_TASK_SECONDS, check=False)
                    self.events.put(("git", f"{repo.name}: fetch {'OK' if result.returncode == 0 else 'FAILED'}"))
                    if result.stderr:
                        self.events.put(("git", result.stderr[-1000:]))
                self.events.put(("git", "Fleet fetch pass completed. Working trees were not modified."))
            threading.Thread(target=worker, daemon=True).start()

        def open_selected_repo(self) -> None:
            if not self.workspace or not self.current_repo:
                return
            path = self._repo_local_path(self.current_repo)
            if path is not None and path.is_dir():
                self._set_workspace(path)
            else:
                messagebox.showinfo(APP_TITLE, f"{self.current_repo.name} is not cloned under the current workspace.")

        def show_workspace_overview(self) -> None:
            if not self.workspace:
                return
            repos = []
            for repo in FLEET:
                path = self._repo_local_path(repo)
                repos.append(f"{'●' if path is not None and (path / '.git').exists() else '○'}  {repo.name:<12} {', '.join(repo.languages)}")
            self.log("FLEET OVERVIEW\n" + "\n".join(repos), pane=self.problems)

        def show_language_matrix(self) -> None:
            lines = []
            for adapter in LANGUAGES:
                available = [tool for tool in adapter.tools if shutil.which(tool)]
                lines.append(f"{adapter.name:<16} extensions={','.join(adapter.extensions) or 'manifest'}  tools={','.join(available) or 'not detected'}")
            self.log("LANGUAGE ADAPTER MATRIX\n" + "\n".join(lines), pane=self.problems)

        def show_command_reference(self) -> None:
            lines = [
                "FILE: open folder, open file, new file, save, save all.",
                "PROJECT: bounded text search, explorer, local fleet clone and fetch.",
                "TASKS: check, build, run, test, lint, analyze, format, clean, package, coverage, security, docs, profile and benchmark.",
                "LANGUAGE ENGINES: LSP completion/hover/definition/references/symbols/code-actions/rename/semantic-tokens/diagnostics/format preview; DAP launch, breakpoints, stack, scopes and stepping.",
                "GIT: status, diff, log, branch, stage current file, commit staged changes, fetch, fast-forward-only pull and push.",
                "PROJECT INTELLIGENCE: local dependency graph, project federation map, workspace health and compiler diagnostics.",
                "SAFETY: shell=False; commands require explicit action; execution, formatting and network steps ask first.",
                "EXTENSION: define custom argv arrays in .vhs-ide.json; see docs/POLYGLOT_STUDIO_V1.md.",
                "BOUNDARY: detected toolchains are not proof that every backend feature is configured.",
            ]
            self.log("COMMAND REFERENCE\n" + "\n".join(lines), pane=self.problems)

        def show_debug_status(self) -> None:
            key, _editor = self._current()
            language = detect_language(key) if key else "—"
            adapter = _LANGUAGE_BY_NAME.get(language.casefold())
            detected = [name for name in (adapter.debuggers if adapter else ()) if shutil.which(name)]
            reaper_dap = shutil.which("reaper-dap")
            lines = [
                f"Current language: {language}",
                f"Detected debugger adapters: {', '.join(detected) if detected else 'none'}",
                f"Reaper DAP service: {'available' if reaper_dap else 'not found on PATH'}",
                "",
                "The shared DAP transport supports launch, breakpoints, stepping, stack, scopes and variables.",
                "Reaper has a built-in adapter; other languages need a compatible stdio adapter in .vhs-ide.json.",
            ]
            self.log("DEBUG BRIDGE\n" + "\n".join(lines), pane=self.problems)
            self.output_tabs.select(self.problems)

        def command_palette(self) -> None:
            dialog = tk.Toplevel(self.root)
            dialog.title("Command palette")
            dialog.geometry("560x520")
            dialog.transient(self.root)
            query = tk.StringVar()
            entry = ttk.Entry(dialog, textvariable=query)
            entry.pack(fill="x", padx=10, pady=10)
            palette = self.root._studio_palette
            listing = tk.Listbox(dialog, background=palette["surface"], foreground=palette["fg"],
                                 selectbackground=palette["selection"],
                                 selectforeground=palette["selection_fg"],
                                 font=studio_font(self.root, "ui", 10),
                                 borderwidth=0, highlightthickness=1,
                                 highlightbackground=palette["border"], highlightcolor=palette["focus"])
            listing.pack(fill="both", expand=True, padx=10, pady=(0, 10))
            actions = [
                ("Open workspace", self.choose_workspace), ("Open file", self.open_file),
                ("New file", self.new_file), ("Save", self.save_current), ("Save all", self.save_all),
                ("Find in workspace", self.find_in_workspace), ("Project federation map", self.show_project_index),
                ("Workspace health", self.show_health), ("Dependency graph", self.show_dependencies),
                ("Fleet status", self.show_fleet_status), ("Fleet check", lambda: self.run_fleet_task("check")),
                ("Fleet build", lambda: self.run_fleet_task("build")), ("Fleet test", lambda: self.run_fleet_task("test")),
                ("Refresh explorer", self.refresh_all), ("Command reference", self.show_command_reference),
                ("Check", lambda: self.run_task("check")), ("Build", lambda: self.run_task("build")),
                ("Run", lambda: self.run_task("run")), ("Test", lambda: self.run_task("test")),
                ("Lint", lambda: self.run_task("lint")), ("Analyze", lambda: self.run_task("analyze")),
                ("Format current file", self.format_current), ("Clean generated build outputs", lambda: self.run_task("clean")),
                ("Package project", lambda: self.run_task("package")), ("Coverage", lambda: self.run_task("coverage")),
                ("Security audit", lambda: self.run_task("security")), ("Build documentation", lambda: self.run_task("docs")),
                ("Profile source", lambda: self.run_task("profile")), ("Benchmark", lambda: self.run_task("benchmark")),
                ("LSP start", self.start_lsp), ("LSP stop current project", self.stop_lsp),
                ("LSP completion", self.lsp_completion),
                ("LSP hover", self.lsp_hover), ("LSP definition", self.lsp_definition),
                ("LSP references", self.lsp_references), ("LSP diagnostics", self.show_lsp_diagnostics),
                ("LSP document symbols", self.lsp_document_symbols),
                ("LSP workspace symbols", self.lsp_workspace_symbols),
                ("LSP code actions preview", self.lsp_code_actions),
                ("LSP rename preview", self.lsp_rename),
                ("LSP semantic tokens", self.lsp_semantic_tokens),
                ("LSP formatting preview", self.lsp_format_preview),
                ("DAP connect", self.connect_dap), ("Toggle breakpoint", self.toggle_breakpoint),
                ("DAP continue", lambda: self.dap_control("continue")), ("DAP step", lambda: self.dap_control("next")),
                ("DAP step in", lambda: self.dap_control("step-in")), ("DAP step out", lambda: self.dap_control("step-out")),
                ("DAP pause", lambda: self.dap_control("pause")), ("DAP stop", self.stop_dap),
                ("DAP inspect stack and locals", self.show_debug_stack),
                ("Git status", lambda: self.git_action("status")), ("Git diff", lambda: self.git_action("diff")),
                ("Git log", lambda: self.git_action("log")), ("Git branch", lambda: self.git_action("branch")),
                ("Stage current file", self.stage_current), ("Commit staged", self.commit),
                ("Fetch", lambda: self.git_action("fetch")), ("Pull fast-forward only", lambda: self.git_action("pull")),
                ("Push", lambda: self.git_action("push")), ("Clone all fleet repositories", self.clone_fleet),
                ("Fetch local fleet", self.sync_fleet),
                ("Language matrix", self.show_language_matrix), ("Toolchain refresh", self._refresh_tools),
            ]
            def refill(*_args) -> None:
                listing.delete(0, "end")
                needle = query.get().casefold()
                for label, _command in actions:
                    if needle in label.casefold():
                        listing.insert("end", label)
            def execute(_event=None) -> None:
                selection = listing.curselection()
                if not selection:
                    return
                label = listing.get(selection[0])
                dialog.destroy()
                next(command for title, command in actions if title == label)()
            query.trace_add("write", refill)
            listing.bind("<Double-1>", execute)
            entry.bind("<Return>", execute)
            refill()
            entry.focus_set()

        def refresh_all(self) -> None:
            self.refresh_tree()
            self._refresh_tools()
            self._refresh_engine_tree()
            self.log("Workspace explorer, toolchain inventory and engine sessions refreshed.")

        def confirm_close(self) -> bool:
            """Preflight unsaved fleet buffers without stopping LSP/DAP sessions."""
            for key in tuple(self.dirty):
                editor = self.open_buffers.get(key)
                if editor is not None and key in self.dirty:
                    if not messagebox.askyesno(
                        APP_TITLE, f"Discard unsaved changes in {key}?", parent=self.root
                    ):
                        return False
            return True

        def close_for_host_shutdown(self, *, confirmed: bool = False) -> bool:
            """Release fleet sessions only after the host confirms every page can close."""
            if self._closing:
                return True
            if not confirmed and not self.confirm_close():
                return False
            self._closing = True
            for session in tuple(self.lsp_sessions.values()):
                session.channel.stop()
            self.lsp_sessions.clear()
            if self.dap_session is not None:
                self.dap_session.channel.stop()
                self.dap_session = None
            try:
                if self.embedded:
                    self.container.destroy()
                else:
                    self.root.destroy()
            except tk.TclError:
                pass
            return True

        def _close(self) -> bool:
            if not self.confirm_close():
                return False
            result = self.close_for_host_shutdown(confirmed=True)
            if result and self.embedded:
                callback = getattr(self.host, "show_ide", None)
                if callable(callback):
                    callback()
            return result

    if parent is None:
        from reaper.desktop import ReaperStudio

        root = ReaperStudio()
        root.after_idle(lambda: root.show_polyglot_studio(workspace))
        root.mainloop()
        return 0
    return PolyglotWindow(host or parent, parent=parent, host=host)


def main(argv: Sequence[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description="Open one local-first IDE shell for the Ivan-VHS polyglot repository fleet.")
    parser.add_argument("workspace", nargs="?", type=Path, help="workspace folder or parent folder containing repositories")
    parser.add_argument("--version", action="version", version=f"{APP_TITLE} {APP_VERSION}")
    args = parser.parse_args(argv)
    try:
        return launch_gui(args.workspace)
    except StudioError as error:
        parser.exit(2, f"{error}\n")


if __name__ == "__main__":
    raise SystemExit(main())
