# Reaper Intent Acquisition Framework v1

**Contract:** \`reaper.intent-framework/v1\`  
**Reaper implementation:** \`selfhost/intent_framework.rpr\`  
**Native C17 API:** \`include/reaper/intent.h\`, \`src/intent.c\`  
**Native test:** \`tests/test_intent.c\`  
**Status:** executable Reaper module + bounded C17 companion API; source-language call lowering and host binding remain separate integration gates.

## 1. Reading the supplied fragment

The fragment is treated as a compact design sketch, not as syntax already accepted by the v1 parser. Its parts normalize as follows:

| Supplied part | Canonical Reaper contract | Meaning |
|---|---|---|
| \`Get(*0 &*null)\` | \`intent_get(values, 0)\` | Select index zero and guard explicit \`nothing\`; never dereference a pointer |
| \`{[get+iniativ]}\` | \`get_initiative(records)\` | Extract initiative records from a typed record sequence |
| \`implement Decart L\` | \`decart_l(dimensions, L)\` | Bounded Cartesian expansion with a hard result budget |
| \`complete(all)[operations, includes;]\` | \`complete_all(...)\` | Verify required operation and include closure; return every missing entry |
| \`supremed-method (exampling)\` | \`supremed_method(expected, observed)\` | An example is evidence only when expected and observed values match |
| \`supremed-func (sanctuarity)\` | \`supremed_func(value, effects)\` | A sanctuary function declares no effects |
| \`go get stem / steam / stream\` | \`get_stem\`, \`get_steam\`, \`get_stream\` | Three distinct ordered projections, not synonyms |
| \`total:::bull-in-null[framework{create}]\` | \`"total" :: intent_framework_create()\` | Create a deterministic framework descriptor with explicit-null semantics |

The canonical operator remains \`::\`. The three-colon sequence is not introduced as a second pipeline operator. \`bull-in-null\` is normalized to **built-in explicit null**: absence is a value state, not a null pointer or an implicit fallback.

## 2. Value and retrieval contract

The native value domain is intentionally small and explicit: \`null\`, \`bool\`, \`i64\`, and borrowed \`text\`. A retrieval result has exactly one of four states:

- \`FOUND\`: the selected index exists and contains a valid non-null value.
- \`EXPLICIT_NULL\`: the index exists and contains the explicit null value.
- \`MISSING\`: the index is outside the source sequence.
- \`INVALID\`: the input representation is malformed.

Index zero is an ordinary sequence index. It is never interpreted as a machine address. \`nothing\` is checked before the value is exposed to callers. No raw pointer operation, implicit coercion, or automatic “skip to next” behavior is permitted.

The C API borrows its input arrays and text slices for the duration of each call. It allocates no memory. A caller owns all input and output storage.

## 3. Acquisition channels

Each record is represented as:

\`\`\`text
[kind, key, value, source_order]
\`\`\`

The record kinds have distinct meanings:

| Channel | Contract |
|---|---|
| \`stem\` | Stable roots: names, semantic anchors and source-level identity fragments |
| \`steam\` | Initiative/activation metadata: what work is intended to proceed, not permission to launch it |
| \`stream\` | Ordered values or events flowing through a computation |
| \`initiative\` | Explicit request/goal records extracted by \`get_initiative\` |

All projections preserve input order and do not mutate the source collection. The native selector first validates every record and counts the output, then checks capacity, then writes. A failed capacity check therefore cannot leave a partial result.

## 4. Decart L

\`L\` is a hard maximum on the number of output tuples, not a hint and not a truncation target.

For dimensions \(D_0,\ldots,D_{n-1}\), the Cartesian cardinality is:

\[
N = \prod_{i=0}^{n-1}|D_i|
\]

The operation rejects the request before writing when \(N > L\), when the product overflows the native size domain, or when the caller-provided output buffer is too small. It never silently truncates.

Ordering is deterministic: the rightmost dimension varies fastest. Zero dimensions produce one empty tuple; any empty dimension produces zero tuples. Duplicate input values remain duplicated in the output because a Cartesian product preserves positional multiplicity.

The C17 backend writes a flat row-major matrix of \`tuple_count × dimension_count\` values. It does not allocate, call a host compiler, or invoke processor-specific instructions.

## 5. Completeness and examples

\`complete_all\` takes required and available operation-name sets plus required and available include-name sets. It returns a complete flag and stable missing-name lists in declaration order. Required names must be unique, non-empty ASCII identifiers/paths; matching is exact and case-sensitive.

\`supremed_method\` is an example-verification contract. It does not infer a general law from one example: it reports whether the observed value equals the declared expected value.

\`supremed_func\` defines sanctuary as an effect-free boundary. The native effect mask must be exactly zero. Unknown effect bits are rejected; I/O, state, allocation, process, network, device, clock and panic effects are not admitted.

## 6. Framework construction and effects

The framework descriptor is versioned and deterministic:

- ABI version \`1\`;
- maximum dimensions \`64\`;
- caller-selected combination budget in \`1..65536\`;
- explicit-null policy;
- zero permitted effects;
- deterministic output ordering;
- transactional output behavior.

Creating the descriptor does not load modules, read files, open network connections, execute processes, access hardware, or mutate ambient state. Includes are names in a completeness check; they are not implicitly loaded.

## 7. Native backend integration

The new C17 \`reaper_intent\` static library is linked into \`reaper_core\`. Its public API is an allocation-free native companion for the retrieval, stream projection, Cartesian expansion, completeness and effect checks.

This increment deliberately does **not** claim that the current expression-only native parser lowers the sketch directly, that the host APIs are callable from arbitrary \`.rpr\` code, or that the compiler's HIR/MIR/LIR pipeline has acquired new opcodes. The Reaper module provides the source-level executable contract on the existing grammar; a future typed host-binding/IR adapter must preserve these exact result states, limits and ordering.

## 8. Conformance and rollback

The implementation is covered by six C17 test groups and a Reaper-authored executable self-check. The expected assertions cover:

1. index zero, explicit null and out-of-range selection;
2. distinct stem/steam/stream/initiative projections and stable order;
3. Cartesian ordering, empty dimensions, zero dimensions, output capacity and result limits;
4. operation/include completeness and missing-name ordering;
5. exact example comparison and effect-free sanctuary;
6. framework ABI, explicit-null policy and budget bounds.

**Acceptance:** native CTest target \`native-intent-framework\` and the existing self-hosting test \`test_reaper_intent_framework_runs_on_the_reference_runtime\` pass.

**Rollback:** remove the \`reaper_intent\` leaf target and its link/test/install entries, then remove \`include/reaper/intent.h\`, \`src/intent.c\`, \`tests/test_intent.c\` and \`selfhost/intent_framework.rpr\`. No existing token, grammar production, Semantic Core v1 behavior, IR v1 record, or ABI is reinterpreted by this increment.
