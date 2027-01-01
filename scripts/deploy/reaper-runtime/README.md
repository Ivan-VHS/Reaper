# Reaper Always-on Runtime

This deployment runs a real Reaper .rpr application continuously on a Linux
host. It uses the existing **Reaper Web Runtime** reference host rather than
creating a second interpreter or a duplicate backend.

## What stays online

- The systemd service starts at boot and restarts the Reaper process after an
  exit or crash.
- ExecStartPre checks the Reaper application before every start.
- A systemd timer probes /healthz every 60 seconds and restarts the service
  when the HTTP host stops responding.
- The .rpr application serves a status page, /healthz, and /api/status.
- The HTTP runtime binds to 127.0.0.1:8765 only. Caddy terminates public TLS
  and reverse-proxies to that loopback listener.

The status and health routes are read-only. They do not accept source code for
execution, expose a compiler endpoint, or grant host capabilities.

## Keep Reaper Studio alive on Windows

For the interactive desktop IDE, run this from PowerShell as your normal
Windows user (Python 3.12 and the py launcher are required):

~~~powershell
.\scripts\install-reaper-studio-keepalive.ps1
~~~

This creates or reuses the repository's .venv, installs Reaper, registers a
Task Scheduler task for the current user's sign-in, and starts Studio in the
interactive desktop session. A small watchdog relaunches Studio if the window
closes or its process crashes. It does not run on the sign-in screen, after
sign-out, or while the PC is powered off.

Remove the keepalive task without closing an already-open Studio window:

~~~powershell
.\scripts\remove-reaper-studio-keepalive.ps1
~~~

The watchdog log is stored at %LOCALAPPDATA%\Reaper\logs\studio-watchdog.log.

## Install on an Ubuntu/Debian systemd host

Use a Linux VPS or dedicated machine that remains powered on. Install the
prerequisites and place the repository under /opt so the restricted service
account can read it:

~~~sh
sudo apt-get update
sudo apt-get install -y git python3 python3-venv curl
sudo git clone https://github.com/Ivan-VHS/Reaper.git /opt/Reaper
cd /opt/Reaper
sudo bash deploy/reaper-runtime/install-systemd.sh
~~~

The installer creates a dedicated reaper-runtime system account, installs
the Python package into /opt/reaper-runtime/venv, validates app.rpr,
installs the systemd service and health-check timer, and enables both at boot.

Check the service:

~~~sh
systemctl status reaper-runtime
systemctl status reaper-runtime-healthcheck.timer
journalctl -u reaper-runtime -f
curl --fail http://127.0.0.1:8765/healthz
curl --fail http://127.0.0.1:8765/api/status
~~~

## Make it reachable through HTTPS

Point a domain's DNS A/AAAA record at the host and install Caddy on that same
host. Add the block in Caddyfile to Caddy's configuration, replacing
reaper.example.com with the real domain, then reload Caddy.

The Reaper process deliberately remains on loopback. Do not change it to
0.0.0.0; the current reference web host rejects non-loopback bind addresses.
Do not publish port 8765 on the public firewall. Only the reverse proxy should
accept inbound HTTP/HTTPS traffic.

## Update the running service

After updating the checkout:

~~~sh
cd /opt/Reaper
sudo git pull --ff-only
sudo bash deploy/reaper-runtime/update-systemd.sh
~~~

The updater installs the current checkout, runs the Reaper static check, restarts
the service, and verifies /healthz before reporting success.

## Recovery and operations

~~~sh
sudo systemctl restart reaper-runtime
sudo systemctl stop reaper-runtime
sudo systemctl disable --now reaper-runtime-healthcheck.timer
sudo journalctl -u reaper-runtime --since today
~~~

The timer intentionally brings the service back if it is stopped while the
timer remains enabled. Disable the timer before a maintenance stop.

## Scope and uptime boundary

This keeps the **Reaper Web Runtime process** and this Reaper-authored web
application alive; it does not keep a desktop GUI open, nor does it make the
language interpreter or IDE run inside GitHub itself. GitHub Actions runs a
scheduled smoke check of the source and runtime contract, but Actions runners
are temporary and are not the hosting machine. Actual 24/7 availability
depends on the VPS power, network, DNS, Caddy, and host operator.
