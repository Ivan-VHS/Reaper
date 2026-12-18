# ChatGPT + GitHub bridge

This integration runs on GitHub Actions events; it is not a continuously running daemon.

## Event coverage

- Issues opened or reopened by repository owner `Ivan-VHS`.
- Pull requests opened, reopened, marked ready, or updated by the repository owner.
- Explicit `@chatgpt` comments by the repository owner.
- Manual `workflow_dispatch` runs by the repository owner with an issue/PR number.

A concurrency group prevents overlapping assistant runs for the same issue or pull request.

## What the assistant does

- Reads bounded issue/PR metadata, changed-file path and change-count summaries, and recent GitHub Actions run summaries.
- Loads the central Reaper policy modules and the current repository's `.rpr` context.
- Runs the C17 privacy guard on event text before any external model request.
- Asks the OpenAI Responses API for an evidence-led advisory analysis.
- Posts one analysis comment to the issue or pull request.

The initial release has no repository content-write capability. It does not push commits, edit files, merge pull requests, enable auto-merge, create releases, deploy, change repository settings, read GitHub secrets as model context, or execute remote commands.

## Activate the model

Add an Actions secret named `OPENAI_API_KEY` to each repository that should use the model. An organization-level secret may be used if repository access is explicitly enabled for the target repositories. Optionally set the Actions variable `OPENAI_MODEL`; the default is `gpt-6.3-astra`.

A ChatGPT subscription is not an OpenAI API key. API access and usage billing are separate.

Until the secret exists, C17 guard tests and Reaper policy syntax checks still run, while the external model request and comment are skipped.

## Shared policy source

Each repository keeps a local workflow file and local domain policy modules. The workflow checks out the shared C17 guard and central Reaper policy modules from:

`Ivan-VHS/Reaper` → `integration/chatgpt-github-bridge-v1`

Keep this stable integration branch available while the v1 workflows reference it. The feature PR branch remains the review/change proposal.

## Data and security boundary

Only bounded event metadata, changed-file paths/counts, recent workflow run metadata and Reaper policy text are sent to the model. Full repository files, binary assets, workflow logs and environment values are not uploaded.

The C17 guard removes common token patterns and named credential values. It is a defense-in-depth filter, not a guarantee that arbitrary private text can never contain a secret; keep secrets out of issue/PR content.
