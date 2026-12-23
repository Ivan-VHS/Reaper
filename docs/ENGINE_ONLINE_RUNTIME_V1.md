# Reaper Engine Online Runtime v1

**Contract:** `reaper.engine-online/v1`  
**Owner:** Reaper engine platform  
**Source:** `backend/engine_online_runtime.rpr`  
**Conformance:** `tests/engine_online_runtime.rpr`

## Scope

Engine Online is a provider-neutral online infrastructure contract shared by engine hosts and applications. It is not a multiplayer feature embedded into any particular game. This increment does not edit game projects, game-domain policies, gameplay loops, combat logic or offline fallbacks.

The service catalogue covers identity, presence, friends, invites, lobbies, matchmaking, secure transport, relay allocation, authoritative replication, RPC, optional voice signaling, moderated text chat, cloud saves, statistics, leaderboards, moderation and consent-gated telemetry.

## Native C17 host bridge

`include/reaper/engine_online.h` and `src/engine_online.c` provide an allocation-bounded bridge over the existing `ReaperSystemHost`: resolve endpoint, open socket, connect through a verified secure channel, send sequenced payloads, receive framed payloads with replay rejection, and close the session. The bridge requires both `NETWORK` and `CRYPTO` grants, rejects cleartext endpoints, checks all handle/frame bounds, and releases a partially opened socket when connection setup fails. The host contract must return only after TLS 1.3, DTLS 1.3 or QUIC peer verification succeeds. The native fake-host test proves lifecycle and boundary behavior; it does not prove real network reachability or cryptographic implementation correctness.

## What this increment implements

The Reaper module provides deterministic contracts and admission policies for:

- versioned service catalogue and explicit capability readiness;
- secure endpoint profiles, bounded payloads and connection timeouts;
- external identity claims with short token lifetimes, explicit scopes and opaque key handles;
- connection lifecycle and privacy-scoped presence;
- lobby capacity, invite expiry and matchmaking compatibility;
- allowlisted RPC methods, authentication and server-authority gates;
- authenticated replication envelopes, revision/sequence monotonicity and replay windows;
- token-bucket rate limiting;
- moderated chat publication and expiring voice-negotiation metadata;
- revisioned cloud documents and optimistic conflict decisions;
- provider response binding to the exact request ID and operation.

No bearer token, private key, credential or plaintext secret is stored in Reaper records. Reaper validates opaque handles and verified host results; the trusted provider performs cryptographic operations.

## Host integration boundary

The existing System Runtime ABI declares the following operations under explicit capabilities:

- Network: `net.resolve`, `net.socket_open`, `net.connect`, `net.send`, `net.receive`, `net.shutdown` (`NETWORK`).
- Crypto: `crypto.random_fill`, `crypto.hmac_sha256`, `crypto.constant_time_equal`, `crypto.key_import`, `crypto.zeroize` (`CRYPTO`).
- Cloud/provider: `cloud.auth.inspect`, `cloud.db.read`, `cloud.db.write`, `cloud.events.read`, `cloud.edge.invoke` (provider adapter).

A declared host operation is not proof of a live platform adapter. A host must still provide and qualify:
1. OS socket implementation, DNS policy, endpoint allowlists, timeouts, cancellation and shutdown;
2. TLS 1.3 or authenticated QUIC/WebSocket transport, certificate validation and key custody;
3. external identity-provider verification, refresh/revocation and tenant binding;
4. server-side lobby/matchmaking/relay/RPC/replication services;
5. cloud persistence, event fan-out, versioned migrations and conflict handling;
6. abuse controls, moderation, rate limits, privacy and data retention policy;
7. deployment configuration, secrets management, observability and operational runbooks.

The Reaper API fails closed when a provider is unconfigured, a required capability is missing, an identity is expired, an envelope is unverified, an RPC is not allowlisted, the sender lacks server authority, a replay is detected or a rate budget is exhausted.

## Explicit non-goals

- No online networking is added to Potreby or any other game.
- No matchmaking, account system, chat, server process or telemetry is started implicitly.
- No global coordinator, blockchain, consensus cluster or custom cryptography is introduced.
- Voice signaling validates negotiation metadata only; media transport and codecs remain provider/host responsibilities.
- A successful Reaper conformance fixture proves policy behavior, not Internet reachability, TLS correctness, provider availability, production scaling or anti-cheat effectiveness.

## Verification

Run the fixture in both reference execution modes:

```sh
python -m reaper tests/engine_online_runtime.rpr
python -m reaper --engine vm tests/engine_online_runtime.rpr
python -m unittest tests.test_conformance -v
cmake -S . -B build -DREAPER_BUILD_TESTS=ON
cmake --build build --parallel
ctest --test-dir build --output-on-failure
```

The fixture is marked native-unsupported until imported list-based source contracts are supported by the current native AOT subset. This is intentional and is not a test failure.

## Versioning

Public records carry explicit `reaper.engine-online-*/v1` schemas. Changes to field order, authority semantics, retry policy, sequence rules or capability requirements require a new schema/contract version and positive, negative and boundary conformance cases.
