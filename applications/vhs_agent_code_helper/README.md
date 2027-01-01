# VHS Agent Code Helper — Reaper edition

The application logic is written in **Reaper** (`.rpr`). The former Python CLI, EEL2 UI and Python OpenAI SDK bridge are not runtime dependencies of this edition.

## Architecture

- `main.rpr` — interactive terminal REPL and session coordinator.
- `src/core/` — modes, slash commands and session state.
- `src/context/` — bounded workspace file reads, ignore rules and line-preserving context chunks.
- `src/prompt/` — prompt assembly and fail-closed credential marker detection.
- `src/provider/` — Reaper request contracts, stream-state reducer and the current temporary host bridge.
- `src/platform/` — the versioned native capability contract and strict self-host readiness gate.
- `src/ui/` — Reaper-authored UI state model and event reducer; a native Studio renderer is still missing.
- `src/cache/` — exact request-key and one-entry TTL cache using Reaper JSON effects.
- `src/patch/` — unified-diff parsing, path validation, preview, dry-run and confirmed patch application.
- `native/` — C17/libcurl bridge for HTTPS Responses API requests and atomic workspace writes.
- `tests/` — pure Reaper conformance scripts.

Reaper's current runtime does not provide an HTTP client. The C17 adapter is therefore a deliberate, narrow platform boundary; all application workflow, command handling, mode policy, cache logic and patch logic are Reaper source. The adapter fixes the destination to `https://api.openai.com/v1/responses`, verifies TLS, rejects redirects, bounds request/response size and timeout, and reads `OPENAI_API_KEY` from the process environment. The key is never passed into Reaper source or displayed by the helper.

## Requirements

- Reaper runtime from the `Ivan-VHS/Reaper` repository, version with `ffi_open`, `ffi_bind`, `read_json`, `write_json` and the managed file builtins.
- C17 compiler and CMake 3.16+.
- libcurl 7.85+ with HTTPS/TLS support.
- `OPENAI_API_KEY` set in the environment inherited by the Reaper process.

## Build the host adapter

Linux:

```sh
sudo apt-get install build-essential cmake libcurl4-openssl-dev gzip
gzip -dc native/vhs_agent_host.c.gz > native/vhs_agent_host.c
cmake -S native -B build/native -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON
cmake --build build/native --parallel
ctest --test-dir build/native --output-on-failure
```

Windows (Visual Studio developer prompt; install a libcurl package and expose its CMake config):

```powershell
# Install gzip (for example through Git for Windows) and restore the checked-in source:
gzip -dc native/vhs_agent_host.c.gz > native/vhs_agent_host.c
cmake -S native -B build/native -A x64 -DBUILD_TESTING=ON
cmake --build build/native --config Release
ctest --test-dir build/native -C Release --output-on-failure
```

## Run

Enable Reaper's explicit native FFI opt-in and provide the built library path when prompted:

```sh
python -m reaper --allow-native-ffi main.rpr
```

The helper asks for the native library path, an absolute workspace root and a model name (default `gpt-6.3-astra`). The process must already have `OPENAI_API_KEY` in its environment. The helper does not launch Python as an application subprocess; `python -m reaper` above is the current bootstrap command for Reaper's Python-hosted reference runtime.

## Commands

- `/mode ask|fix|review|refactor` — switch coding mode and reset conversation linkage.
- `/model <name>` — select a model and reset conversation linkage.
- `/file <relative-path> [question]` — read a file from the workspace and attach it to the next request. Quote a path containing spaces.
- `/save <relative-path>` — atomically save the latest response under the workspace root.
- `/apply --preview` — parse the latest response as unified diff and show the target files/hunks without writing.
- `/apply --dry-run` — validate target files and hunk context without writing.
- `/apply` — prepare the full patch, show the summary and request an explicit `yes` confirmation before writing.
- `/history` — display recent turns.
- `/new` — clear `previous_response_id` while retaining local history.
- `/help`, `/exit`.

Patch application only updates existing regular files inside the chosen workspace. It rejects absolute paths, `..`, drive prefixes, missing files, malformed hunks and mismatched context. Each individual file is written atomically. A multi-file commit is not a single filesystem transaction; if a later write fails, the helper attempts compensating rollback for files already written and reports rollback failures.

## Verification

```sh
python -m reaper --check main.rpr
python -m reaper tests/conformance.rpr
python -m reaper --engine vm tests/conformance.rpr
python -m reaper tests/patch_conformance.rpr
python -m reaper --engine vm tests/patch_conformance.rpr
```

The C test suite exercises Responses API JSON decoding, Unicode escapes, malformed/error envelopes and host boundary validation. No live API call is made by the test suite.

## Important limits

- Requests are synchronous and return a complete response; the old streaming delta UI is not carried over in this terminal edition.
- Automatic POST retries are disabled to avoid duplicate billing or duplicate turns after an ambiguous timeout.
- Cache holds the latest exact request only and expires after one hour.
- Credential scanning is a conservative marker check, not a complete secret detector. Do not attach secret-bearing files.
- `--allow-native-ffi` loads trusted native executable code into the Reaper host process. Use only the library you built and reviewed.
- The native library has been tested locally at the C boundary; a real OpenAI request requires a valid key and was not part of the automated tests.

## Native Reaper migration status

The current application source of truth is Reaper. The old Python application CLI, Python OpenAI SDK bridge and EEL2 UI are not retained in this package. However, this is **not yet a standalone native Reaper executable**: the repository's current Reaper launcher still starts the Python reference runtime, and HTTPS/TLS plus atomic workspace writes still use the temporary C17 host bridge. The new native gate tests make this status explicit; they must remain blocked until the Reaper self-hosted compiler, shared verified IR, native VM/machine backend, console/filesystem/clock/secret/JSON/TLS/HTTPS/SSE effects, native Studio renderer and deterministic bootstrap chain are implemented and tested.

The exact exit criteria and component-by-component removal plan are in `docs/NATIVE_REAPER_MIGRATION.md`. The native capability contracts and state reducers are Reaper source, but a contract is not counted as a working runtime builtin until its implementation and integration fixtures pass.
