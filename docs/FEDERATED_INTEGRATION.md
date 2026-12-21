# Federated integration

Reaper participates in two deliberately separate integration layers:

1. **OCTA-8 specialist peer mesh** — Reaper, Pytyliki, OPlague and VentuSample remain four independently versioned projects. The four-project topology in `federation/octa-pyramid.v1.json` is unchanged; DAK is not a fifth peer, mesh gateway or shared runtime.
2. **DAK host integration** — DAK may launch Reaper's developer tooling as a separate user-space process and may pass an explicit hardware inventory artifact or operation receipt to Reaper for validation. The snapshot remains an immutable evidence input; host changes are delegated to the DAK/OPlague operation executor.

## Specialist peer contracts

| Peer | Format | Boundary |
|---|---|---|
| OPlague | versioned device snapshot and managed-operation receipt JSON | validate schema, bounds and provenance; operation plans are proposals until the host executor verifies and applies them |
| Pytyliki | C ABI v1 | explicit trusted library path; opt-in native loading |
| VentuSample | no direct Reaper runtime coupling | separate product ownership; no implicit dependency |

Validate schema, version, bounds and provenance. Native code is never loaded implicitly. Device/driver state is never mutated through federation.

## MAZA live foundation attachment

MAZA adds a Reaper-language attachment layer for local `.rpr` foundation wrappers:

```rpr
maza "foundations/device-audit.rpr" as device_audit
emit device_audit["status"]()
```

The attached namespace stays stable while valid source revisions are refreshed by the running reference runtime or VM. A failed refresh retains the last known-good exports. See [MAZA](MAZA.md) for syntax, lifecycle, limits and the foreground 24/7 supervisor.

MAZA does **not** replace or bypass peer contracts:

- **OPlague:** consume versioned device-snapshot JSON as immutable evidence. A Reaper `.rpr` wrapper may expose selected, validated snapshot data through MAZA; approved Windows driver/device changes are delegated to OPlague's separate managed executor, never performed by the federation parser.
- **Pytyliki:** continue using the explicit C ABI v1 bridge and trusted-library opt-in. MAZA never loads a native library by itself.
- **Other projects and languages:** add a versioned, project-owned adapter first, with bounded input, schema/version validation and an explicit trust boundary. Then expose only the adapter's safe Reaper-facing API through a local `.rpr` foundation.

A MAZA link is a live language namespace, not an OS privilege grant, a distributed code loader or a native-binary hot-swap mechanism.
