# MEMENTO — Living Stickers v1

**Version:** 1.0.0  
**Release code:** MNT-REL-1.0.0  
**Build code:** MNT-BLD-20261205.01  
**Owner:** Reaper application layer

MEMENTO evolves notes into small stateful objects. Each sticker carries its lifecycle, return moment, relationships, recurrence and event history. Desktop and mobile clients use one responsive installable PWA.

## Product model

A sticker can be a thought, task, event, habit or question. It moves through active, waiting, completed and archived states. It can be pinned, tagged, prioritized and scheduled. Recurring completion advances the next cycle rather than creating a duplicate. A dependency can hold another sticker in a waiting state; completing its prerequisite releases eligible dependents. Dependency cycles are rejected.

The central interaction is **living context**: capture now, shape later, wait on a real dependency, resurface at the right moment, then preserve the history as the note evolves.

## Implementation

- Source: reaper/memento.py; command: reaper-memento.
- Store: SQLite with WAL journaling, synchronous=FULL, foreign keys and bounded busy timeout.
- Consistency: revision-based optimistic updates and append-only event history.
- Client: responsive desktop/mobile PWA, light/dark themes, search, filters, timeline and reminders.
- Network: loopback by default; non-loopback requires HTTPS certificate/key and a bearer code of at least 24 characters.
- Dependencies: Python standard library only.

This is a Reaper Python application-layer product. It does not claim native C17 compiler parity or execution as a .rpr program.

## Run

    python -m pip install -e .
    reaper-memento --demo-seed

The default database is ~/.reaper/memento.sqlite3. The demo seed only adds sample stickers when the database is empty. An isolated database can be selected with --db ./memento-demo.sqlite3.

## Mobile access

For a phone on the same trusted LAN, run the service on the desktop host with a certificate trusted by the phone and with a Subject Alternative Name matching the host name/IP:

    reaper-memento --host 0.0.0.0 --port 8765 --access-token "random-secret-at-least-24-characters" --tls-certfile ./certs/fullchain.pem --tls-keyfile ./certs/private-key.pem

Open https://HOST:8765/ on the phone, enter the bearer code, then use the browser's Install / Add to Home Screen action. The SQLite database remains on the host machine.

## Reminder and offline boundaries

The open app polls a deduplicated notification outbox every 12 seconds and can show browser notifications after permission is granted. This release has no Web Push provider or background push subscription, so delivery after the browser/PWA is fully terminated is not guaranteed. The service worker caches the application shell, not API data; offline shell loading does not imply offline editing while the host is unavailable.

## Verification

This implementation snapshot passed Python compileall, JavaScript syntax validation, CLI version output, a live local HTTP server, SQLite-backed API calls and 14 focused unit/API tests. Desktop/mobile screenshots in the release bundle are browser smoke captures rendered with deterministic fixture responses; server and persistence checks were performed separately.

The full Reaper build matrix (make verify-all) must be confirmed by repository CI after this branch is pushed. MEMENTO v1 is a PWA and Python-hosted service, not a native Windows installer or Android APK.
