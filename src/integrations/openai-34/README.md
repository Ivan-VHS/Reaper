# UTKA OpenAI 34 — Reaper registry

**Release:** 1.0.0  
**Language:** Reaper (`.rpr`)  
**Count:** 34 independent private VHS Agent Agent Plugin packages

## What is included

- `registry.rpr` — deterministic registry, lookup, category filter, and action-admission policy.
- `catalog.v1.json` — machine-readable index of all 34 private plugin packages.
- `tests/conformance.rpr` — Reaper-language conformance fixture.

Each VHS Agent plugin package contains one focused `SKILL.md` instruction skill. The skills cover answering, research, brainstorming, tutoring, notes, summarization, translation, editing, email drafting, documents, presentations, decision support, data analysis, calculations, planning, knowledge organization, software engineering, security, GitHub PR review, automation design, diagrams, UX, creative work, visual prompts, audio, film, productivity, and release readiness.

## Execution boundary

The 34 uploaded entries are private VHS Agent Agent Plugins with instruction skills. They do **not** constitute 34 hosted MCP servers or 34 live third-party API adapters. Skill instructions execute in VHS Agent's plugin runtime. Reaper source owns the versioned catalogue and safe-action classification; VHS Agent does not execute `.rpr` source directly.

A Reaper-backed live tool endpoint requires a separately deployed and authenticated Streamable HTTP MCP server or secure tunnel, plus real provider adapters and integration tests. No live external API capability is implied here.

## Safety

Pure assistant work is classified `ALLOW`. Actions such as writing source, creating PRs, merging, publishing, deploying, installing, sending messages, deleting, and changing devices or systems are classified `CONFIRM`. Unknown host actions are `DENY`. This registry is a policy helper, not a substitute for VHS Agent's host authorization.

## Verification

Run the Reaper conformance fixture, the Python reference-runtime unittest, and JSON validation from the repository root. Passing reference-runtime tests does not establish native AOT execution or remote MCP deployment.
