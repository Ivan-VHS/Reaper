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

The existing `integrations/openai-tools/` MCP package is a separate 50-tool preview. Its current manifest marks provider adapters as unconfigured and its transport as STDIO. A real Reaper-backed remote tool service still requires independently deployed/authenticated Streamable HTTP or a secure tunnel, plus genuine provider adapters and per-provider tests.

## Safety contract

Pure assistant work is classified `ALLOW`. Actions such as writing source, creating PRs, merging, publishing, deploying, installing, sending messages, deleting, and changing devices or systems are classified `CONFIRM`. Unknown host actions are `DENY`. This registry is a policy helper, not a substitute for VHS Agent's host authorization.

## Verify

From the Reaper repository root:

```sh
python -m reaper integrations/openai-34/tests/conformance.rpr
python -m json.tool integrations/openai-34/catalog.v1.json > /dev/null
```

Passing the registry fixture does not establish native AOT execution or a deployed remote MCP endpoint.
