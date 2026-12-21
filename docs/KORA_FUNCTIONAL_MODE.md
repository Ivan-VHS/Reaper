# KORA Functional Mode v1

KORA Functional Mode is an opt-in extension beside the existing 66-function Kora
standard library. It does not change the standard-library manifest or the
existing `KoraPluginManager` call contract.

## Components

- **FunctionalSet** stores explicitly registered callables, enabled state and
  declared capability names. Calls are rejected when a function is disabled or
  lacks a requested capability.
- **CreativeModule** composes named functions into bounded, reusable pipelines.
- **FastAllocator** preallocates bounded bytearray pools in power-of-two size
  classes. Allocation is admitted from a free list; callers must release each
  handle. Released blocks are zeroed by default. This is a Python object pool,
  not a physical-memory, DMA or native heap allocator.
- **Systemator** executes named systems in deterministic dependency-first order
  and rejects missing dependencies, disabled systems and cycles.
- **Convertizer** performs only explicitly registered exact-type conversions.
  It never imports converters or silently coerces a value.
- **Parsecor** supplies literal, regex and Unicode-word parsers plus sequence,
  choice, repetition, optional and mapping combinators. Source and repetition
  limits are enforced.

## KORA word-boundary mode

KORA examines adjacent letter-only words. For each pair it constructs:

`signature = NFC(left_word)[-2:] + NFC(right_word)[:2]`

The lookup is case-folded. For example, `hello world` produces `lowo`.

A registered signature reports one of these statuses:

| Status | Meaning |
|---|---|
| `active` | The rule and its function are enabled and capability-compatible |
| `experimental` | The rule is known but is not invoked automatically |
| `disabled` | The rule itself is disabled |
| `function-disabled` | Its registered function has been disabled |
| `capability-mismatch` | The function no longer provides a required capability |
| `unbound` | No rule is registered for the signature |
| `insufficient-letters` | One of the words has fewer than two letters |

The boundary result includes the original word spans, signature, function name,
function capabilities and required capabilities. Only an `active` boundary can
be invoked, and the function's capabilities are checked again at call time.
KORA does not evaluate source text, construct imports or discover arbitrary
callables from a signature.

## Example

```python
from reaper.kora import FunctionalSet, KoraBoundaryMode

functions = FunctionalSet()
functions.register(
    "text.decorate",
    lambda value: f"<{value}>",
    capabilities={"text.transform"},
)

mode = KoraBoundaryMode(functions)
mode.bind(
    "lo",
    "wo",
    "text.decorate",
    required_capabilities={"text.transform"},
)

(boundary,) = mode.analyze("hello world")
assert boundary.signature == "lowo"
assert boundary.status == "active"
assert mode.invoke(boundary, "Reaper") == "<Reaper>"
```

## Validation

```sh
python -m unittest tests.test_kora tests.test_kora_mode -v
cmake -S . -B build -DREAPER_BUILD_TESTS=ON
cmake --build build --target reaper-kora-boundary-tests
ctest --test-dir build -R native-kora-boundary-signature --output-on-failure
```

The C17 boundary-signature helper is an independently tested ASCII fast path.
The Python reference mode retains Unicode NFC and case-folding behavior; the C
helper is not yet wired as a runtime backend.
