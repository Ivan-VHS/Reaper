# Formatter and local toolchain inventory

## Document formatter

Reaper Studio exposes textDocument/formatting through its stdio LSP server. The formatter uses Reaper's own lexer and supports the named profiles in the [Modern Style System](STYLE_SYSTEM_V1.md).

Supported profiles:

- neo-modern: four-space indentation and at most one consecutive blank line.
- minimal: two-space indentation and at most one consecutive blank line.
- compact: two-space indentation and no consecutive blank lines.
- expressive: four-space indentation and at most two consecutive blank lines.
- classic: four-space indentation and at most two consecutive blank lines.

A client may pass the Reaper-specific formatting option reaperStyleProfile. If it is absent, the standard LSP tabSize option remains authoritative.

The formatter normalizes indentation from brace nesting, trailing whitespace, blank-line density and the final newline. It leaves token spellings, token order, comments and string contents unchanged. It refuses documents larger than 2 MiB and block nesting deeper than 128 levels. LSP responses use one UTF-16-coordinate full-document edit.

Use the dedicated CLI to preview, check or apply formatting:

~~~sh
reaper-format --list-styles
reaper-format examples/flow.rpr --style neo-modern
reaper-format examples/flow.rpr --style minimal --check
reaper-format examples/flow.rpr --style expressive --write
~~~

This remains a whitespace formatter, not a syntax-rewriting pretty-printer. It does not reorder imports, rewrite expressions, wrap long lines, infer types or execute source code.

## Toolchain inventory

The `reaper-toolchain` command uses PATH lookup to discover likely compilers, builders, parsers, formatters, debuggers and WASM runtimes. It records paths, but does not run `--version`, inspect process memory or launch any discovered tool.

Create a local inventory:

```sh
reaper-toolchain --output toolchain-inventory.json
```

Create a SHA-256 lock of the binaries found on the current PATH:

```sh
reaper-toolchain --lock toolchain-lock.json
```

Verify the lock later, using the same PATH environment:

```sh
reaper-toolchain --verify-lock toolchain-lock.json
```

A changed path, missing executable or changed file content is reported as a mismatch. A lock describes a local toolchain snapshot; it does not prove the tool is trustworthy, licensed for a particular use or reproducibly built. Review the executable's provenance and licence terms separately before using it.
