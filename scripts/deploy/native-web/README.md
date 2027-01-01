# Reaper Native Web deployment

This directory contains a Python-free C17 deployment profile:

- `Dockerfile`: multi-stage native build and minimal SQLite runtime image.
- `compose.yml`: Caddy TLS reverse proxy, isolated private app network, durable SQLite volume and daily backup sidecar.
- `Caddyfile`: HTTPS termination and reverse proxy.
- `.env.example`: non-secret deployment settings; replace the example token before use.
- `systemd/reaper-web-native.service`: hardened single-host loopback service.
- `backup.sh`: consistent SQLite online backup, integrity check and retention.
- `systemd/reaper-web-native-backup.service/.timer`: daily host-local backup timer.

## Docker Compose

~~~sh
cp deploy/native-web/.env.example deploy/native-web/.env
# Replace the domain and bearer-token example with real values.
chmod 600 deploy/native-web/.env
docker compose --env-file deploy/native-web/.env -f deploy/native-web/compose.yml up --build -d
~~~

Only Caddy publishes ports 80/443. The native app uses an internal network and admits the fixed Caddy peer at `172.30.0.2/32`; it also allows loopback health probes from inside the same container. The native HTTP port is never published to the host.

The backup sidecar waits for the database file before its first run. It executes SQLite's online `.backup` API daily, runs `PRAGMA integrity_check` on each copy, retains 14 days and retries failures after 15 minutes. Backups and the database share one named volume. This protects against logical deletion and many database-corruption cases, but not failure or loss of the entire Docker host.

## systemd host install

Install a native build under `/opt/reaper-web`, create `/var/lib/reaper-web` owned by user/group `reaper`, install `sqlite3`, and put a real bearer secret in `/etc/reaper-web-native.env` with mode `0600`. Install the host units and backup helper:

~~~sh
sudo install -D -m 0755 deploy/native-web/backup.sh /usr/local/libexec/reaper-web-native-backup
sudo install -m 0644 deploy/native-web/systemd/reaper-web-native.service /etc/systemd/system/
sudo install -m 0644 deploy/native-web/systemd/reaper-web-native-backup.service /etc/systemd/system/
sudo install -m 0644 deploy/native-web/systemd/reaper-web-native-backup.timer /etc/systemd/system/
sudo systemctl daemon-reload
sudo systemctl enable --now reaper-web-native.service
sudo systemctl enable --now reaper-web-native-backup.timer
~~~

The native app binds to loopback. Configure a separately managed Caddy/Nginx reverse proxy to terminate TLS and forward to `127.0.0.1:8080`.

## Backup and disaster recovery

The backup files are stored under `/var/lib/reaper-web/backups`, on the same host as the primary DB. Copy them encrypted to a separate host or object-store bucket, with independent credentials and retention, to cover host/disk/account loss. Test restore drills periodically: stop the service, restore a verified backup into the database path with the service owner, then start the service and check `/healthz`.
