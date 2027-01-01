# UTKA OpenAI 34 — Reaper registry

**Version:** 1.0.0  
**Language:** Reaper (.rpr)  
**Count:** 34 private ChatGPT Agent Plugin packages

This directory contains the canonical Reaper catalogue and action-admission policy for the 34 separately packaged ChatGPT skills. Each plugin archive includes one focused SKILL.md. The registry provides deterministic count, exact ID lookup, catalogue validation, and action policy.

## Execution boundary

The skills execute in ChatGPT's plugin runtime. Reaper source owns the catalogue and policy metadata; ChatGPT does not execute .rpr source directly. These packages are skill plugins, not 34 hosted MCP servers or 34 live third-party API adapters. The existing integrations/openai-tools package is a separate MCP contract preview and its provider adapters are documented as unconfigured.

A Reaper-backed live tool endpoint requires a separately deployed and authenticated Streamable HTTP MCP server or secure tunnel, plus real provider adapters and integration tests. No live external API capability is implied here.

## Safety

Pure assistant work is classified ALLOW. Source writes, PR creation, merge, publishing, deployment, installation, messages, deletion, and system/device changes are CONFIRM actions. Unknown actions are DENY. The policy helper does not replace ChatGPT host authorization.

## Verification

Run the Reaper conformance fixture, the Python reference-runtime unittest, and JSON validation from the repository root. Passing reference-runtime tests does not establish native AOT execution or remote MCP deployment.
