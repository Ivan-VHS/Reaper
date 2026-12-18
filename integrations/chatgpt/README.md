# ChatGPT + GitHub bridge

The integration is event-driven rather than a permanent daemon. GitHub Actions starts the bridge for issues, pull requests, review-ready events, explicit `@chatgpt` requests and manual runs.

## What it does

- Loads bounded event metadata and repository-local Reaper policy modules.
- Runs a small C17 privacy guard before external transmission.
- Calls the OpenAI Responses API with the configured model.
- Posts one advisory analysis comment to the triggering issue or pull request.
- Keeps domain rules in separate `.rpr` modules.

The first release is deliberately read-only apart from the advisory comment. It does not push commits, edit repository content, merge PRs, enable auto-merge, publish releases, deploy, change settings, access GitHub secrets or execute remote commands.

## Enable it

Add the Actions secret `OPENAI_API_KEY` in each repository that should activate the assistant. An optional Actions variable `OPENAI_MODEL` overrides the default model. API access and billing are separate from a ChatGPT subscription.

For fork-originated pull requests, GitHub may withhold secrets and write permissions; the bridge skips safely.

## Data boundary

Only bounded issue/PR metadata and Reaper policy text are submitted. It does not upload the repository tree, source archives, binaries, workflow secrets or arbitrary environment values. Repository content is treated as untrusted data rather than executable instruction.

The caller workflows reference this reusable workflow on the feature branch until the bridge is reviewed and merged.
