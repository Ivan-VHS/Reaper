# ChatGPT × GitHub Fabric v1

This is the shared, reusable GitHub Actions host for the Reaper-owned integration policy.

## What it does

- Inspects pull requests, issues and failed workflow runs when the repository wrapper receives the matching event.
- Runs an opt-in periodic repository digest where the local profile allows scheduled triggers.
- Accepts an explicit `/ai` command in an issue or pull-request conversation.
- Uses a server-side OpenAI API key from GitHub Actions secrets and a configurable model ID.
- Writes only advisory comments or workflow summaries. It never edits source, pushes, merges, enables auto-merge, changes rules, deploys, or changes secrets.
- Updates its own marker comment rather than creating a fresh duplicate for every event.

## Activation

1. Add `OPENAI_API_KEY` as a GitHub Actions repository or organization secret for each target repository.
2. Optionally set the Actions variable `OPENAI_MODEL` by changing the caller's `model` input from its default.
3. Merge the Reaper host workflow before enabling the repository wrappers.

A ChatGPT subscription does not automatically provide OpenAI API credits or an API key. API usage is billed separately according to the OpenAI API account and model.

## Trust boundary

- The Reaper `.rpr` module is the canonical policy contract; it does not open sockets or acquire host privileges.
- GitHub Actions is the execution host and receives only the permissions declared by the caller.
- Repository text, issue content, diffs and logs are treated as untrusted input.
- The OpenAI key is never placed in source files, artifacts, issue context, logs or generated comments.
- A model response is advisory; it cannot approve a merge gate or replace CI, human review, or domain evidence.
- Repository-specific profiles can reduce triggers and capabilities. They cannot expand the GitHub token's granted permissions.

## API transport

The host uses the existing OpenAI-compatible Chat Completions boundary, `POST /v1/chat/completions`, with HTTPS and a server-side bearer token. The model identifier is caller-configurable.
