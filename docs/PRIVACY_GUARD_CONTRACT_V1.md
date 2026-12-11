# Privacy Guard Contract v1

**Status:** versioned ecosystem boundary proposal  
**Primary owner:** DAK  
**Policy and orchestration owner:** Reaper  
**Implementation language:** C11 in the DAK-owned OS repository

## Purpose

Define a narrow, defensive integration boundary for detecting stalkerware indicators and helping the owner of a device restore privacy. This contract does not authorize partner monitoring, covert collection or remote control of another person's device.

## Canonical ownership

| Repository | Responsibility | Exclusions |
|---|---|---|
| Ivan-VHS/DAK | OS privacy policy, local platform metadata adapters, C11 privacy_guard, sensor-access indicators, explicit local privacy lock | No hidden agent, stealth, exfiltration or non-consensual tracking |
| Ivan-VHS/Reaper | Typed policy contracts, error semantics, workflow orchestration and cross-project compatibility | No direct sensor capture or hidden monitoring implementation |
| Ivan-VHS/Pytyliki | Existing bounded native mechanisms where an approved DAK adapter needs a documented ABI | No new C surveillance runtime; follow its native-language and migration rules |
| Ivan-VHS/OPlague | Read-only device/driver/package evidence where relevant | No device mutation, driver installation, payload execution or covert telemetry |
| Ivan-VHS/VentuSample | Offline audio DSP only | No microphone surveillance, background recording or device monitoring |
| Ivan-VHS/Kaskad | Research record only when an explicit mathematical/security analysis is requested | No system agent or unrelated product code |
| Ivan-VHS/MEMENTO | Local-first user-visible reminders/attention flows only where separately specified | No hidden observation or background location tracking |
| Ivan-VHS/Ynifed | Decision snapshots, rationale, provenance and approval history | No hardware access or sensor collection |

## Data flow

1. A DAK-owned, local platform adapter obtains an explicitly scoped metadata snapshot through a visible device-security workflow.
2. The adapter passes the bounded snapshot to the C11 DAK library.
3. The library performs deterministic, read-only checks and returns bounded findings.
4. DAK may append generic finding codes to its local event journal.
5. The UI presents the finding, its uncertainty and the available owner-controlled response.
6. A camera, microphone or location privacy lock can run only after explicit owner confirmation, an interactive confirmation step and visible feedback are enabled.

No relationship partner, remote account or third party is a privileged principal in this flow.

## Normative invariants

- Consent is explicit, purpose-bound, visible and revocable.
- No hidden process, persistence, sensor capture, keylogging, message interception, account takeover or remote exfiltration is permitted.
- The audit API consumes caller-provided snapshots; it is not a platform enumeration API.
- Sensitive metadata is minimized, retained locally by default and kept only as long as the owner-selected purpose requires.
- A finding is an indicator for human review, not a verdict.
- Unknown or unavailable telemetry must not be interpreted as safe.
- Evidence records use a canonical serialization and caller-supplied, reviewed SHA-256 implementation.
- Privacy-lock operations are fail-closed and limited to the explicit camera/microphone/location mask.
- Each implementation claim requires a target-specific test and a recorded build result.

## C11 surface owned by DAK

The initial API is declared in security/privacy_guard.h in DAK:

- process and hidden-application metadata audits;
- sensitive permission and startup-entry review;
- connection-metadata review;
- camera, microphone and location access indicators;
- credential-exposure metadata review without reading secrets;
- generic local access alerts;
- OS-reported tracker alert review;
- evidence hash-chain verification;
- owner-confirmed local privacy lock.

This contract is a boundary and does not claim that platform-specific data collectors, cryptographic providers or hardware controls are already implemented.
