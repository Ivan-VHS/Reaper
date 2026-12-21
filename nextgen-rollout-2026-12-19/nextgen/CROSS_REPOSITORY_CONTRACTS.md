# Межрепозиторные контракты Ivan-VHS

Транспортная форма: vhs-exchange-envelope/1.0 с schemaVersion, artifactId, contractId, artifactType, timezone-aware createdAt, traceId, producer, typed payload, SHA-256 integrity и provenance. Артефакт передаёт данные и происхождение, но не предоставляет право исполнять код, менять устройства, изменять систему или сливать PR.

| Repo | Канонический артефакт | Связь | Граница |
|---|---|---|---|
| Pytyliki | processor profile / measurement receipt | PytyRe with Reaper; read by OPlague | bounded, read-only |
| Reaper | compiler diagnostic / app manifest / processor control | PytyRe; Duck/Mora consumes app manifests | explicit effects |
| OPlague | device inventory / package evidence | reads Pytyliki profile | read-only, no driver mutation |
| VentuSample | audio render / sample pack | Mora launcher metadata only | audio/DSP stays here |
| DAK | application manifest / Duck capability | consumes reviewed manifests and evidence | host preview is not kernel capability |
| Kaskad | proof evidence | mathematical references only | finite computation is not proof |
| Ynifed | decision record / federation manifest | imports versioned snapshots | no remote writes or execution |
| MEMENTO | RIFT record | links Ynifed decision references | local-first lifecycle |
| SAM | merge decision / repo evidence | consumes project and CI evidence | GitHub host rules are authoritative |
| Kungen | curriculum unit | portable learning reference | source and practice safety remain bounded |

Contract IDs are immutable. Incompatible semantics require a new major version. Consumers validate before import and retain source hashes. Integrations are opt-in and least-privilege. Project-specific source-of-truth contracts remain authoritative. Kaskad's mathematical-only scope overrides generic federation convenience. No shared runtime dependency is introduced.
