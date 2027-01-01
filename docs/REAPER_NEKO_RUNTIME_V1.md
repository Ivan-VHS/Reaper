# Reaper NEKO Runtime v1

**Status:** first implementation slice. The legacy NEKO byte-join contract is unchanged.

## Why there is a runtime package

The original reaper-neko compose operation joins two inputs byte-for-byte and assigns the ordered four-letter extension code. That result is a raw artifact: its bytes contain no component boundary, entrypoint or runtime metadata. A filename alone cannot turn arbitrary concatenated bytes into an executable.

The command reaper neko package creates a separate, self-describing format. It keeps the same four-letter extension derived from the two source files, but prepends a versioned envelope and JSON manifest. The two original payloads remain unchanged and in their original order.

## Commands

Create a package, choosing its default entrypoint:

    reaper neko package app.rpr data.json --entry first --name my-app

Inspect and verify the manifest and both payload hashes without executing anything:

    reaper neko inspect my-app.rpjs

Launch the selected component explicitly:

    reaper neko run my-app.rpjs
    reaper neko run my-app.rpjs --component second -- --mode preview

Show host runtimes and supervision limits:

    reaper neko env

The package command calculates the output extension using the ordered NEKO extension-code rule. The example extension above is illustrative; the actual extension depends on both input names.

## Container contract

The binary envelope is:

    8-byte magic: RNEKO CR LF SUB
    4-byte unsigned big-endian manifest length
    UTF-8 JSON manifest (maximum 1 MiB)
    component payload 1
    component payload 2

The manifest schema is reaper.neko.runtime.v1. It records the entrypoint, component IDs, safe leaf filenames, original extensions, byte sizes, contiguous payload offsets and SHA-256 digests. Version 1 has exactly two components (first, second). The reader rejects duplicate JSON keys, path traversal, unsafe names, gaps, overlaps, trailing bytes, malformed lengths and digest mismatches.

The package's four-letter extension is a label, not a security identity. Inspect verifies the recorded content hashes; the format is not signed and does not authenticate who created the file.

## Execution model

- Packaging and inspection never execute source.
- Run is the only execution operation and requires an explicit operator command.
- All components are verified before extraction into a fresh temporary directory. Their original basenames are preserved so relative Reaper imports can resolve.
- Reaper source uses the installed Reaper CLI and bytecode VM with an explicit step budget.
- Python, JavaScript, POSIX shell and PowerShell use their corresponding locally installed interpreter where supported.
- Other extensions require an explicit runtime executable. A native host executable can be started only with the additional --native flag. Arguments are passed as an argv array; no shell command string is evaluated.
- The child process receives a reduced environment, closed stdin, a deadline and bounded POSIX CPU/address-space/file-size/open-file limits. The temporary workspace is removed after exit.
- These controls provide process supervision, not a security sandbox. They do not isolate networking, fully contain descendants on every host, or create a Windows Job Object. Never launch untrusted files on a privileged account or with secrets accessible to the child process.

The Reaper language facade is reaper/stdlib/neko_runtime.rpr. It builds launch/package request values and exposes the CLI contract, but it does not grant process-launch authority from ordinary Reaper source. A host application must explicitly invoke reaper neko run.

## Legacy compatibility

The existing reaper-neko compose command and Python/C extension-code APIs remain unchanged. A legacy raw concatenation file does not have enough metadata to be launched safely; inspect reports that it is not a runtime package. Repackage the two original files with reaper neko package.

The native C17 interface in include/reaper/neko_runtime.h validates the fixed envelope header and bounded manifest length. JSON schema validation, payload hashing and process supervision remain in the Python host adapter; this C interface does not claim a native OS process sandbox.


## Runtime qualification correction — 2027-01-01

The `reaper neko run` command shown in the initial design section is a target contract, not a verified command in the current implementation. The current `reaper/neko_runtime.rpr` CLI parser exposes extension/composition, pack, inspect, unpack, open and catalog operations; it does not expose a universal `run` subcommand. NEKO v2 is a byte-preserving data container and does not execute payloads. Until a Reaper-owned dispatcher, language adapters, capability enforcement, resource controls and execution conformance are implemented and tested, treat foreign child execution as NOT_QUALIFIED and do not launch the payload through a raw interpreter or shell fallback.
