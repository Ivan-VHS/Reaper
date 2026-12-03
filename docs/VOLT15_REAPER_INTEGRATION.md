# VOLT//15 — native Reaper backend integration

**Backend ABI:** \`reaper.volt15/v1\`  
**Intrinsic:** \`volt15.execute\` (intrinsic catalogue ABI v1, entry 51)  
**Implementation:** \`src/volt15.c\`, \`src/volt15_intrinsic.c\`  
**Public contract:** \`include/reaper/volt15.h\`  
**Native tests:** \`tests/test_volt15_native.c\`

VOLT//15 is implemented as a native C17 backend service inside Reaper's compiler/runtime ownership boundary. The C11 sample's CLI is not embedded as a second application runtime. The native service provides fifteen bounded handlers, a stable metadata/function registry, authorization-gated intrinsic dispatch and caller-buffer report serialization.

## Backend placement

\`\`\`text
Reaper host / native runtime caller
        |
        | Volt15Context + target + effect mask + capability mask
        v
Reaper intrinsic resolver
        |
        | volt15.execute / arity / target / effects / capability
        v
Reaper native VOLT//15 dispatch adapter
        |
        v
15-entry immutable function-pointer registry
        |
        +--> bounded module handler
        |
        v
versioned Volt15Result (caller-owned)
        |
        +--> JSON / HTML serializer into caller-owned buffer
\`\`\`

The native execution library is a CMake static target \`reaper_volt15\`, linked into \`reaper_core\`. The intrinsic catalogue and dispatch adapter are built in \`reaper_intrinsics\`, which depends on \`reaper_volt15\`. The public \`.rpr\` parser and C17 scalar compiler are not claimed to compile arbitrary VOLT15 module source: the current native frontend does not yet lower general collections, strings, user functions or loops. A backend intrinsic contract is therefore exposed as a host/runtime dispatch boundary, not misrepresented as completed source-to-machine lowering.

## Public C ABI

\`include/reaper/volt15.h\` exposes:

- \`reaper_volt15_context_init\` — initialize ABI v1 context and default seed 2026.
- \`reaper_volt15_module_count\`, \`module_at\`, \`find_id\`, \`find_slug\`, \`find_selector\` — stable registry access.
- \`reaper_volt15_module_matches\` — bounded ASCII case-insensitive metadata search.
- \`reaper_volt15_execute\` / \`execute_by_slug\` — execute one handler.
- \`reaper_volt15_execute_all\` — run matching handlers in registry order, committing the result array only when all selected handlers succeed.
- \`reaper_volt15_execute_authorized\` — resolve \`volt15.execute\` through the canonical intrinsic catalogue before invoking the native handler.
- \`reaper_volt15_render_json\` / \`render_html\` — serialize validated result values into caller-owned buffers.
- \`reaper_volt15_status_name\` — stable status labels.

The ABI is versioned and size-tagged. The caller owns every context, result array and serializer buffer. Handlers do not open files, read process arguments, allocate heap memory or keep mutable global state. Export is a pure buffer-serialization operation; the host retains ownership of file I/O.

### Authorization contract

The registered intrinsic requires:

| Field | Requirement |
|---|---|
| Intrinsic | \`volt15.execute\` |
| Value arity | exactly 3 (module ID, context, output) |
| Target | hosted |
| Effects | \`memory.read\` + \`memory.write\` |
| Capability | \`memory.access\` |
| Route | \`runtime.reaper_volt15.execute.v1\` |
| Status | \`native-runtime\` |

The native adapter calls \`reaper_intrinsic_resolve\` first. Target, effects and capabilities are checked before invoking any module handler. It does not request or manufacture grants. Missing authority returns a dedicated VOLT15 status and leaves the output untouched.

\`\`\`c
ReaperVolt15Context context;
ReaperVolt15Result result;
ReaperVolt15Error error;

reaper_volt15_context_init(&context);
context.param = "0.85";

ReaperVolt15Status status = reaper_volt15_execute_authorized(
    6U,
    &context,
    REAPER_INTRINSIC_TARGET_HOSTED,
    REAPER_INTRINSIC_EFFECT_MEMORY_READ |
        REAPER_INTRINSIC_EFFECT_MEMORY_WRITE,
    REAPER_INTRINSIC_CAP_MEMORY_ACCESS,
    &result,
    &error
);
\`\`\`

This C ABI is the current backend boundary. A future source-language binding must lower typed operands to this contract and preserve the same authority checks; the current native scalar AOT frontend does not yet provide that lowering.

## The fifteen native modules

| ID | Slug | Category | Native operation |
|---:|---|---|---|
| 01 | \`split-hero\` | layout | split ratio, pane widths and contrast index |
| 02 | \`bento-grid\` | telemetry | grid dimensions, cell count and seeded load index |
| 03 | \`manifest-rail\` | workflow | FNV-1a checksum and manifest index |
| 04 | \`swiss-editorial\` | typography | line-height and readability index |
| 05 | \`command-hud\` | interaction | query length and seeded command match count |
| 06 | \`param-sandbox\` | interaction | clamped sine-out slider mapping |
| 07 | \`timeline-track\` | planning | milestone count and cadence index |
| 08 | \`compare-matrix\` | analysis | contrast/speed weighted score |
| 09 | \`inspector-rail\` | inspection | token count and sync-rate index |
| 10 | \`spatial-canvas\` | layout | bounded layer count and depth index |
| 11 | \`ticker-stream\` | stream | bounded marquee speed |
| 12 | \`diff-comparator\` | analysis | absolute visual delta and stability index |
| 13 | \`disclosure-stack\` | content | expanded row and focus index |
| 14 | \`poster-cover\` | typography | type scale and capped impact index |
| 15 | \`switchboard\` | orchestration | mode selection and 15-module palette summary |

The formulas and defaults from the supplied C11 implementation are preserved, including the FNV-1a checksum and sine-out easing. FNV-1a is a non-cryptographic checksum, not an authenticity or security guarantee. Scores are illustrative layout/workload indices; they are not measured UI latency, accessibility conformance, frame pacing or hardware telemetry.

## Bounds, determinism and failure behavior

- At most 15 module results are produced per call.
- Parameter and filter text are limited to 127 bytes.
- Numeric parameters are parsed as finite ASCII decimal values; trailing garbage, NaN, infinity and out-of-range magnitudes are rejected.
- Each module preserves the source sketch's own default/fallback behavior after parsing.
- Seed is an explicit 32-bit context value, defaulting to 2026.
- Results use fixed-size NUL-terminated fields and a version/size header.
- A single-handler output is written only on success.
- Batch dispatch is transactional: insufficient result capacity or one failed handler leaves the destination array unchanged and sets result count to zero.
- JSON escapes quotes, slashes and control bytes. HTML escapes ampersand, angle brackets, quotes and apostrophes.
- Serializers support a sizing pass. Insufficient output capacity is detected before writing; partial reports are not emitted.

## Build and verification

\`\`\`sh
cmake -S . -B build -DREAPER_BUILD_TESTS=ON
cmake --build build --target reaper_volt15 reaper_intrinsics reaper-volt15-backend-tests reaper-intrinsic-tests --parallel
ctest --test-dir build --output-on-failure -R 'native-volt15-backend|native-intrinsic-backend'
\`\`\`

The focused native suite covers all fifteen handlers, default scores, FNV output, sine easing, seed determinism, ID/slug lookup, filtering, strict numeric parsing, ABI version checks, transactional failures, caller-buffer sizing, JSON/HTML escaping, invalid result rejection and intrinsic target/effect/capability denial. Passing this suite verifies the native backend slice only; it does not certify general-purpose Reaper source lowering or full cross-backend parity.
