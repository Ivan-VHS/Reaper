"""Shared file-format metadata for Reaper's reference runtime.

A suffix selects a candidate handler; it never proves that file contents are
valid. Parsing and external tool execution remain separate, explicit stages.
"""
from __future__ import annotations

from dataclasses import asdict, dataclass
from typing import Final


@dataclass(frozen=True, slots=True)
class FileFormat:
    extension: str
    format_id: str
    family: str
    kind: str
    backend: str
    text: bool = True
    generated: bool = False
    binary: bool = False
    secret: bool = False

    def to_dict(self) -> dict[str, str | bool]:
        return asdict(self)


# Longest suffix wins. Compound suffixes must precede their short suffixes.
_ROWS: Final[tuple[FileFormat, ...]] = (
    FileFormat(".d.mts", "typescript.declaration-esm", "typescript", "header", "typescript"),
    FileFormat(".d.cts", "typescript.declaration-cjs", "typescript", "header", "typescript"),
    FileFormat(".d.ts", "typescript.declaration", "typescript", "header", "typescript"),
    FileFormat(".sjd.json", "reaper.sjd-json", "sjd", "data", "reaper-data"),
    FileFormat(".sjd.bin", "reaper.sjd-binary", "sjd", "data", "reaper-data", False, False, True),
    FileFormat(".openapi.yaml", "openapi.yaml", "openapi", "schema", "openapi"),
    FileFormat(".openapi.json", "openapi.json", "openapi", "schema", "openapi"),
    FileFormat(".swagger.json", "swagger.json", "openapi", "schema", "openapi"),
    FileFormat(".fixture.json", "test.fixture-json", "test", "test-fixture", "json"),
    FileFormat(".pb.go", "protobuf.generated-go", "go", "generated-source", "go", True, True),
    FileFormat(".pb.c", "protobuf.generated-c", "c", "generated-source", "native-c17", True, True),
    FileFormat(".pb.h", "protobuf.generated-c-header", "c", "generated-header", "native-c17", True, True),
    FileFormat(".rpr", "reaper.source", "reaper", "source", "reaper"),
    FileFormat(".ka", "reaper.source-ukrainian", "reaper", "source", "reaper"),
    FileFormat(".c++", "cpp.source", "cpp", "source", "native-cxx"),
    FileFormat(".h++", "cpp.header", "cpp", "header", "native-cxx"),
    FileFormat(".cpp", "cpp.source", "cpp", "source", "native-cxx"),
    FileFormat(".cc", "cpp.source", "cpp", "source", "native-cxx"),
    FileFormat(".cxx", "cpp.source", "cpp", "source", "native-cxx"),
    FileFormat(".hpp", "cpp.header", "cpp", "header", "native-cxx"),
    FileFormat(".hh", "cpp.header", "cpp", "header", "native-cxx"),
    FileFormat(".hxx", "cpp.header", "cpp", "header", "native-cxx"),
    FileFormat(".ixx", "cpp.module-interface", "cpp", "module-interface", "native-cxx"),
    FileFormat(".cppm", "cpp.module-interface", "cpp", "module-interface", "native-cxx"),
    FileFormat(".ccm", "cpp.module-interface", "cpp", "module-interface", "native-cxx"),
    FileFormat(".mxx", "cpp.module-interface", "cpp", "module-interface", "native-cxx"),
    FileFormat(".ipp", "cpp.inline-implementation", "cpp", "implementation-fragment", "native-cxx"),
    FileFormat(".tpp", "cpp.template-implementation", "cpp", "implementation-fragment", "native-cxx"),
    FileFormat(".inl", "cpp.inline-implementation", "cpp", "implementation-fragment", "native-cxx"),
    FileFormat(".c", "c.source", "c", "source", "native-c17"),
    FileFormat(".h", "c.header", "c-family", "header", "native-c17"),
    FileFormat(".rs", "rust.source", "rust", "source", "rustc"),
    FileFormat(".go", "go.source", "go", "source", "go"),
    FileFormat(".zig", "zig.source", "zig", "source", "zig"),
    FileFormat(".nim", "nim.source", "nim", "source", "nim"),
    FileFormat(".nims", "nim.script", "nim", "script", "nim"),
    FileFormat(".di", "d.interface", "d", "header", "d"),
    FileFormat(".d", "d.source", "d", "source", "d"),
    FileFormat(".f08", "fortran.source-2008", "fortran", "source", "fortran"),
    FileFormat(".f03", "fortran.source-2003", "fortran", "source", "fortran"),
    FileFormat(".f95", "fortran.source-95", "fortran", "source", "fortran"),
    FileFormat(".f90", "fortran.source-90", "fortran", "source", "fortran"),
    FileFormat(".for", "fortran.source", "fortran", "source", "fortran"),
    FileFormat(".f", "fortran.source", "fortran", "source", "fortran"),
    FileFormat(".dpr", "pascal.project", "pascal", "source", "pascal"),
    FileFormat(".lpr", "pascal.project", "pascal", "source", "pascal"),
    FileFormat(".pas", "pascal.source", "pascal", "source", "pascal"),
    FileFormat(".pp", "pascal.source", "pascal", "source", "pascal"),
    FileFormat(".S", "assembly.cpp-preprocessed", "assembly", "source", "assembler-cpp"),
    FileFormat(".nasm", "assembly.nasm", "assembly", "source", "nasm"),
    FileFormat(".masm", "assembly.masm", "assembly", "source", "masm"),
    FileFormat(".asm", "assembly.source", "assembly", "source", "assembler"),
    FileFormat(".s", "assembly.source", "assembly", "source", "assembler"),
    FileFormat(".inc", "assembly.include", "assembly", "header", "assembler"),
    FileFormat(".java", "java.source", "java", "source", "jvm"),
    FileFormat(".kt", "kotlin.source", "kotlin", "source", "kotlin"),
    FileFormat(".kts", "kotlin.script", "kotlin", "script", "kotlin"),
    FileFormat(".scala", "scala.source", "scala", "source", "scala"),
    FileFormat(".sc", "scala.script", "scala", "script", "scala"),
    FileFormat(".groovy", "groovy.source", "groovy", "source", "groovy"),
    FileFormat(".gvy", "groovy.source", "groovy", "source", "groovy"),
    FileFormat(".gradle", "gradle.build-script", "groovy", "build", "gradle"),
    FileFormat(".cs", "csharp.source", "dotnet", "source", "dotnet"),
    FileFormat(".fsi", "fsharp.signature", "fsharp", "header", "dotnet"),
    FileFormat(".fsx", "fsharp.script", "fsharp", "script", "dotnet"),
    FileFormat(".fs", "fsharp.source", "fsharp", "source", "dotnet"),
    FileFormat(".vb", "vbnet.source", "dotnet", "source", "dotnet"),
    FileFormat(".swift", "swift.source", "swift", "source", "swift"),
    FileFormat(".mm", "objective-cpp.source", "objective-cpp", "source", "objc++"),
    FileFormat(".m", "objective-c.source", "objective-c", "source", "objc"),
    FileFormat(".pyi", "python.type-stub", "python", "header", "python"),
    FileFormat(".pyx", "cython.source", "cython", "source", "cython"),
    FileFormat(".pxd", "cython.declaration", "cython", "header", "cython"),
    FileFormat(".pxi", "cython.include", "cython", "implementation-fragment", "cython"),
    FileFormat(".ipynb", "jupyter.notebook", "jupyter", "data", "jupyter"),
    FileFormat(".py", "python.source", "python", "source", "python"),
    FileFormat(".rake", "ruby.task", "ruby", "build", "ruby"),
    FileFormat(".gemspec", "ruby.gemspec", "ruby", "configuration", "ruby"),
    FileFormat(".rb", "ruby.source", "ruby", "source", "ruby"),
    FileFormat(".phtml", "php.template", "php", "markup", "php"),
    FileFormat(".php", "php.source", "php", "source", "php"),
    FileFormat(".lua", "lua.source", "lua", "source", "lua"),
    FileFormat(".pm", "perl.module", "perl", "source", "perl"),
    FileFormat(".pl", "perl.source", "perl", "source", "perl"),
    FileFormat(".t", "perl.test", "perl", "test-fixture", "perl"),
    FileFormat(".bash", "shell.bash", "shell", "script", "bash"),
    FileFormat(".zsh", "shell.zsh", "shell", "script", "zsh"),
    FileFormat(".fish", "shell.fish", "shell", "script", "fish"),
    FileFormat(".sh", "shell.posix", "shell", "script", "posix-shell"),
    FileFormat(".psm1", "powershell.module", "powershell", "script", "powershell"),
    FileFormat(".psd1", "powershell.manifest", "powershell", "configuration", "powershell"),
    FileFormat(".ps1", "powershell.script", "powershell", "script", "powershell"),
    FileFormat(".bat", "windows.batch", "windows-cmd", "script", "cmd"),
    FileFormat(".cmd", "windows.command", "windows-cmd", "script", "cmd"),
    FileFormat(".mts", "typescript.esm", "typescript", "source", "typescript"),
    FileFormat(".cts", "typescript.cjs", "typescript", "source", "typescript"),
    FileFormat(".tsx", "typescript.jsx", "typescript", "source", "typescript"),
    FileFormat(".ts", "typescript.source", "typescript", "source", "typescript"),
    FileFormat(".mjs", "javascript.esm", "javascript", "source", "javascript"),
    FileFormat(".cjs", "javascript.commonjs", "javascript", "source", "javascript"),
    FileFormat(".jsx", "javascript.jsx", "javascript", "source", "javascript"),
    FileFormat(".js", "javascript.source", "javascript", "source", "javascript"),
    FileFormat(".vue", "vue.component", "vue", "ui-component", "web"),
    FileFormat(".svelte", "svelte.component", "svelte", "ui-component", "web"),
    FileFormat(".astro", "astro.component", "astro", "ui-component", "web"),
    FileFormat(".scss", "css.scss", "css", "style", "css"),
    FileFormat(".sass", "css.sass", "css", "style", "css"),
    FileFormat(".less", "css.less", "css", "style", "css"),
    FileFormat(".styl", "css.stylus", "css", "style", "css"),
    FileFormat(".css", "css.stylesheet", "css", "style", "css"),
    FileFormat(".html", "html.document", "html", "markup", "html"),
    FileFormat(".htm", "html.document", "html", "markup", "html"),
    FileFormat(".sjd", "reaper.sjd", "sjd", "data", "reaper-data"),
    FileFormat(".jsonl", "json.lines", "json", "data-stream", "jsonl"),
    FileFormat(".ndjson", "json.newline-delimited", "json", "data-stream", "jsonl"),
    FileFormat(".jsonc", "json.comments", "json", "data", "jsonc"),
    FileFormat(".json5", "json5", "json", "data", "json5"),
    FileFormat(".json", "json", "json", "data", "json"),
    FileFormat(".yaml", "yaml", "yaml", "configuration", "yaml"),
    FileFormat(".yml", "yaml", "yaml", "configuration", "yaml"),
    FileFormat(".toml", "toml", "toml", "configuration", "toml"),
    FileFormat(".xslt", "xml.xslt", "xml", "schema", "xml"),
    FileFormat(".xsd", "xml.xsd", "xml", "schema", "xml"),
    FileFormat(".xsl", "xml.xsl", "xml", "schema", "xml"),
    FileFormat(".xml", "xml", "xml", "data", "xml"),
    FileFormat(".tsv", "text.tab-separated", "tabular", "data", "tsv"),
    FileFormat(".csv", "text.comma-separated", "tabular", "data", "csv"),
    FileFormat(".proto", "protobuf.schema", "protobuf", "schema", "protobuf"),
    FileFormat(".graphql", "graphql.schema-or-query", "graphql", "schema", "graphql"),
    FileFormat(".gql", "graphql.schema-or-query", "graphql", "schema", "graphql"),
    FileFormat(".avsc", "avro.schema", "avro", "schema", "avro"),
    FileFormat(".thrift", "thrift.idl", "thrift", "schema", "thrift"),
    FileFormat(".prisma", "prisma.schema", "prisma", "schema", "prisma"),
    FileFormat(".sql", "sql.source", "sql", "source", "sql"),
    FileFormat(".env", "dotenv", "dotenv", "configuration", "dotenv"),
    FileFormat(".ini", "ini", "ini", "configuration", "ini"),
    FileFormat(".cfg", "generic.config", "config", "configuration", "text"),
    FileFormat(".conf", "generic.config", "config", "configuration", "text"),
    FileFormat(".properties", "java.properties", "properties", "configuration", "properties"),
    FileFormat(".lock", "dependency.lock", "lock", "generated-metadata", "package-manager", True, True),
    FileFormat(".tfvars", "terraform.variables", "terraform", "infrastructure", "terraform"),
    FileFormat(".tf", "terraform.configuration", "terraform", "infrastructure", "terraform"),
    FileFormat(".hcl", "hcl", "hcl", "infrastructure", "hcl"),
    FileFormat(".nix", "nix.expression", "nix", "infrastructure", "nix"),
    FileFormat(".mk", "make.include", "make", "build", "make"),
    FileFormat(".mdx", "markdown.mdx", "markdown", "documentation", "markdown"),
    FileFormat(".md", "markdown", "markdown", "documentation", "markdown"),
    FileFormat(".rst", "restructuredtext", "documentation", "documentation", "rst"),
    FileFormat(".adoc", "asciidoc", "documentation", "documentation", "asciidoc"),
    FileFormat(".asciidoc", "asciidoc", "documentation", "documentation", "asciidoc"),
    FileFormat(".txt", "plain-text", "text", "data", "text"),
    FileFormat(".log", "runtime-log", "log", "data", "text"),
    FileFormat(".snap", "test.snapshot", "test", "test-fixture", "snapshot"),
    FileFormat(".golden", "test.golden", "test", "test-fixture", "golden"),
    FileFormat(".o", "object.elf", "native-artifact", "binary-artifact", "linker", False, False, True),
    FileFormat(".obj", "object.pe", "native-artifact", "binary-artifact", "linker", False, False, True),
    FileFormat(".a", "archive.static", "native-artifact", "binary-artifact", "linker", False, False, True),
    FileFormat(".lib", "archive.static", "native-artifact", "binary-artifact", "linker", False, False, True),
    FileFormat(".so", "library.shared", "native-artifact", "binary-artifact", "loader", False, False, True),
    FileFormat(".dylib", "library.shared", "native-artifact", "binary-artifact", "loader", False, False, True),
    FileFormat(".dll", "library.shared", "native-artifact", "binary-artifact", "loader", False, False, True),
    FileFormat(".exe", "executable.pe", "native-artifact", "binary-artifact", "loader", False, False, True),
    FileFormat(".class", "java.bytecode", "jvm-artifact", "binary-artifact", "jvm", False, False, True),
    FileFormat(".jar", "java.archive", "jvm-artifact", "binary-artifact", "jvm", False, False, True),
    FileFormat(".pyc", "python.bytecode", "python-artifact", "binary-artifact", "python", False, False, True),
    FileFormat(".sqlite", "sqlite.database", "database-artifact", "binary-artifact", "sqlite", False, False, True),
    FileFormat(".dump", "data.dump", "data-artifact", "binary-artifact", "archive", False, False, True),
    FileFormat(".pem", "private-key-or-certificate", "secret", "secret-material", "deny-by-default", True, False, False, True),
    FileFormat(".key", "private-key", "secret", "secret-material", "deny-by-default", True, False, False, True),
    FileFormat(".p12", "pkcs12-container", "secret", "secret-material", "deny-by-default", False, False, True, True),
    FileFormat(".pfx", "pkcs12-container", "secret", "secret-material", "deny-by-default", False, False, True, True),
)

_EXACT_NAMES: Final[dict[str, FileFormat]] = {
    "dockerfile": FileFormat("Dockerfile", "dockerfile", "container", "build", "docker"),
    "containerfile": FileFormat("Containerfile", "containerfile", "container", "build", "container"),
    "makefile": FileFormat("Makefile", "makefile", "make", "build", "make"),
    "justfile": FileFormat("Justfile", "justfile", "task", "build", "just"),
    "taskfile.yml": FileFormat("Taskfile.yml", "taskfile.yaml", "task", "build", "task"),
}


def _basename(path: str) -> str:
    return path.replace("\\", "/").rsplit("/", 1)[-1]


def classify_file(path: str) -> FileFormat | None:
    """Return metadata for a path; never opens or reads the target."""
    if not isinstance(path, str):
        raise TypeError("file path must be text")
    if not path or len(path) > 4096:
        return None

    name = _basename(path)
    exact = _EXACT_NAMES.get(name.casefold())
    if exact is not None:
        return exact

    lowered = name.casefold()
    if lowered.startswith(".env."):
        return FileFormat(".env.*", "dotenv.environment", "dotenv", "configuration", "dotenv")
    if ".fixture." in lowered:
        suffix = lowered.rsplit(".", 1)[-1]
        return FileFormat(f".fixture.{suffix}", "test.fixture", "test", "test-fixture", "fixture")
    if lowered.endswith(".dockerfile"):
        return FileFormat(".Dockerfile", "dockerfile.fragment", "container", "build", "docker")

    for info in _ROWS:
        if info.extension == ".S":
            if name.endswith(".S"):
                return info
        elif lowered.endswith(info.extension.casefold()):
            return info
    return None


def file_format(path: str) -> dict[str, str | bool]:
    """Return a stable record; unknown suffixes produce an explicit unknown record."""
    info = classify_file(path)
    if info is None:
        return {
            "known": False,
            "extension": "",
            "format_id": "unknown",
            "family": "unknown",
            "kind": "unknown",
            "backend": "none",
            "text": False,
            "generated": False,
            "binary": False,
            "secret": False,
        }
    return {"known": True, **info.to_dict()}


def file_kind(path: str) -> str:
    return classify_file(path).kind if classify_file(path) is not None else "unknown"


def file_backend(path: str) -> str:
    info = classify_file(path)
    return info.backend if info is not None else "none"


def file_is_text(path: str) -> bool:
    info = classify_file(path)
    return bool(info is not None and info.text)


def file_is_generated(path: str) -> bool:
    info = classify_file(path)
    parts = {part.casefold() for part in path.replace("\\", "/").split("/") if part}
    return bool(
        (info is not None and info.generated)
        or {"generated", "autogen", "codegen"} & parts
    )


def file_is_artifact(path: str) -> bool:
    info = classify_file(path)
    parts = {part.casefold() for part in path.replace("\\", "/").split("/") if part}
    return bool(
        (info is not None and info.kind == "binary-artifact")
        or {"build", "dist", "target", "node_modules", "__pycache__"} & parts
    )


def file_is_test(path: str) -> bool:
    if not isinstance(path, str):
        raise TypeError("file path must be text")
    normalized = path.replace(chr(92), "/").casefold()
    name = _basename(normalized)
    parts = {part for part in normalized.split("/") if part}
    info = classify_file(path)
    return bool(
        (info is not None and info.kind == "test-fixture")
        or bool({"test", "tests", "spec", "specs", "fixtures", "conformance", "integration", "__tests__"} & parts)
        or name.startswith("test_")
        or name.endswith(("_test.py", "_test.go"))
        or ".test." in name
        or ".spec." in name
        or ".fixture." in name
    )

def file_is_secret(path: str) -> bool:
    info = classify_file(path)
    return bool(info is not None and info.secret)


def file_format_registry() -> list[dict[str, str | bool]]:
    """Return a deterministic snapshot, including exact-name and pattern entries."""
    patterns = (
        FileFormat(".env.*", "dotenv.environment", "dotenv", "configuration", "dotenv"),
        FileFormat(".fixture.*", "test.fixture", "test", "test-fixture", "fixture"),
        FileFormat(".Dockerfile", "dockerfile.fragment", "container", "build", "docker"),
    )
    return [info.to_dict() for info in (*_ROWS, *_EXACT_NAMES.values(), *patterns)]
