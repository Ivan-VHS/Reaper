# VHS Agent — shared integration identity v1

VHS Agent is the canonical product name for the repository-assistant integrations maintained across the Ivan-VHS project family.

## Identity and provider boundary

- **Product identity:** VHS Agent.
- **Policy/runtime owner:** Reaper. Repository-specific profiles remain in their owning repositories.
- **Event and execution host:** GitHub Actions, with the permissions declared by each workflow.
- **Current model transport:** OpenAI Responses API. The provider is an implementation detail of the current adapter, not the product identity.
- **Local tool transport:** MCP, where a repository explicitly ships an MCP adapter.

Changing the product label does not claim a new model, a new inference engine, a self-hosted model runtime, or independence from the configured provider.

## Canonical naming

- Repository-facing display name: `VHS Agent`.
- Filesystem integration root: `integrations/vhs-agent/`.
- GitHub profile root: `integrations/vhs-agent-github/`.
- Internal Reaper identifiers use the `vhs_agent_` prefix.
- New agent-owned branches use `vhs-agent/agent/*`.
- New workflow names, concurrency groups, report markers and temporary runner files use the `vhs-agent` prefix.

## Configuration compatibility

- `OPENAI_API_KEY` remains the provider credential expected by the current OpenAI transport.
- `OPENAI_MODEL` remains the provider model selector.
- New configuration must not silently change API endpoints, permissions, tool allowlists, branch protection or merge policy.
- Existing agent branches and already-created review threads must remain recognizable during migration.
- Existing integration contracts are migrated with their callers and tests in the same change. Do not rename a serialized schema or ABI symbol without updating every in-repository consumer.

## Safety invariants

- Repository, issue, pull-request and workflow content is untrusted input.
- Provider output is advisory and never substitutes for CI, human review or domain evidence.
- Permissions remain least-privilege and repository-scoped.
- No direct writes to protected branches, policy files, secrets or workflow definitions are introduced by the branding migration.
- Merge, release, deployment, device and firmware operations remain subject to each repository's existing explicit authorization gates.

## Migration rule

VHS Agent is the user-facing identity. Old identifiers may be accepted temporarily only where an existing workflow, stored branch, serialized contract or external installation depends on them. Every compatibility path must be bounded, documented and covered by a regression check; it must not remain the advertised name of the integration.
