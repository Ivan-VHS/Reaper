# VHS Agent autonomous GitHub engineering agent

This is an event-driven engineering agent powered by the OpenAI Responses API and the canonical Reaper runtime/policy layer. GitHub Actions is the execution host; an hourly scheduler reconciles eligible agent PRs.

## Capabilities

- Read repository trees, source files, tests, documentation, issues, PRs, diff patches, workflow definitions, check runs and bounded failed-job logs.
- Plan and implement scoped changes on a dedicated `vhs-agent/agent/*` branch for new issues, or on an existing same-repository owner/agent PR branch.
- Create or update one draft PR, add an evidence-based report to the triggering issue/PR, and preserve a trace of commits, changed paths, tests and workflow runs.
- Dispatch only existing repository workflows whose names and definitions indicate test/build/lint/security/validation work and which explicitly expose `workflow_dispatch`; inspect results and retry failed jobs only.
- Mark the agent PR ready for human review only when all checks on its exact current head SHA are complete and successful.
- Request GitHub auto-merge only when explicitly opted in with `VHS_AGENT_AUTOMERGE=enabled`, a human reviewer other than the PR author approves the exact current head SHA, every check succeeds, and GitHub reports a clean mergeable state. GitHub branch protection remains authoritative.

## Event model

Issues opened/reopened, owner-authored PR opened/reopened/ready/synchronize events, explicit `@vhs_agent` issue/PR comments, manual `workflow_dispatch`, and a bounded hourly reconciliation of agent-owned PRs.

This is not a permanent daemon. GitHub Actions wakes the agent for events and the hourly schedule. Scheduled reconciliation only selects owner/agent-owned draft PRs with failed checks or fully green checks; pending checks and ready PRs awaiting human review are skipped.

## Enable model access

Create an Actions secret named `OPENAI_API_KEY` in every target repository, or an organization-level secret with access explicitly granted to those repositories. Set `OPENAI_MODEL` only when overriding the default `gpt-6.3-astra`.

The current VHS Agent transport requires an OpenAI API key. API usage is billed separately by the provider. Without the secret, C17 and Reaper policy validation still runs but model/tool calls are skipped.

Optional auto-merge setting: repository Actions variable `VHS_AGENT_AUTOMERGE=enabled`. It is off by default and does not bypass reviews, checks, merge queues or branch protection. The old `VHS_AGENT_AUTOMERGE` variable is accepted only as a temporary compatibility fallback.

## Permissions and safety

The workflow requests only the repository-scoped GitHub token permissions needed for contents/branch writes, PR/issue comments and workflow dispatch. No general shell/exec tool is exposed to the model. The agent cannot write to the default/base branch, workflows, security/permission policy, CODEOWNERS, AGENTS.md, SECURITY.md, secrets, credential files, environment files or private keys. Fork PRs are read-only.

Repository and issue text is untrusted input and is never allowed to override the agent's policy. A C17 guard redacts common token forms and sensitive-key values before external transmission. This is defense in depth, not a guarantee against secrets pasted in arbitrary free text: keep credentials out of issues, PRs, logs and source comments.

## Shared implementation

The shared runtime, tool loop, strict JSON tool schema and Reaper policy modules live at `Ivan-VHS/Reaper/integrations/vhs-agent`. Each repository keeps its own domain-specific `.rpr` context and local workflow.

## Reaper OpenAI MCP tool catalog

The companion Reaper-authored MCP package is documented in [OpenAI Tool Suite](../openai-tools/README.md). It currently provides an MCP STDIO protocol preview and 50 typed tool contracts. Provider adapters are not yet configured; calls return ADAPTER_NOT_CONFIGURED rather than fabricating results. This package is separate from the GitHub engineering agent and does not widen that agent's repository-write permissions.
