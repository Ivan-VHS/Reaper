# Reaper VHS Agent integrations

This directory contains the Reaper Pro Workbench 50-tool source adapter and fifty skill-only VHS Agent plugin packages. The Reaper `.rpr` descriptors remain the source-side identity and policy records; the Python handlers are a local reference adapter.

## Layout

- `workbench_tools.py`, `workbench_server.py`, `workbench_catalog.v1.json`: optional MCP reference adapter and deterministic local handlers.
- `plugins/*.rpr`: canonical Reaper plugin descriptors.
- `packages/<name>/`: recursively unpacked skill-only plugin packages with `plugin.json`, `SKILL.md`, and Reaper descriptor references. `packages/index.v1.json` is a sanitized catalogue without private account plugin IDs or URLs.
- `tests/`: contract and handler tests.

## Local use

The adapter defaults to `127.0.0.1:8765`; it is not enabled by installing Reaper. Run it explicitly from the repository root:

```sh
python -m pip install -r integrations/vhs-agent/workbench-50/requirements.txt
python integrations/vhs-agent/workbench-50/workbench_server.py
```

Do not override `REAPER_MCP_HOST` to a public interface unless the deployment has a separately configured authenticated HTTPS reverse proxy and appropriate access controls. This source import does not deploy an MCP endpoint or install VHS Agent plugins into an account.

## Checks

```sh
python -m unittest discover -s integrations/vhs-agent/workbench-50/tests -v
python -m py_compile integrations/vhs-agent/workbench-50/workbench_tools.py integrations/vhs-agent/workbench-50/workbench_server.py
python -m reaper --check integrations/vhs-agent/workbench-50/reaper_pro_workbench.rpr
```
