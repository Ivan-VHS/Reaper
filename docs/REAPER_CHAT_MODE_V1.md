# Reaper Chat mode v1

## Purpose

Reaper Chat is a programming assistant hosted inside Reaper Studio. It accepts natural-language requests, can inspect an explicitly supplied editor selection or document, returns an explanation plus a separate source-code draft, and lets the user insert that draft into the current editor buffer or save it as a new file.

The chat is a provider-backed feature, not a local model. It uses the repository's existing OpenAI-compatible Chat Completions transport from Kontexa. The user chooses the endpoint and exact model identifier; hosted providers must use HTTPS, while plain HTTP is accepted only for loopback endpoints.

## Studio workflow

1. Open **Инструменты → Reaper Chat** or use **Ctrl+Alt+I**.
2. Configure the provider URL, model ID, optional API key and request timeout.
3. Write a natural-language instruction, for example: create a Reaper function, implement a Python utility, explain a compiler error, or refactor a selected source fragment.
4. Enable **Передать выделение или текущий файл как контекст** only when the model should receive source text. A selected range takes precedence over the whole editor.
5. Review the assistant explanation and generated-code preview.
6. Choose **Вставить в редактор** or **Сохранить как файл**. The first action replaces the selected range; with no selection it asks before replacing the entire editor buffer. The save action opens the written file in Studio.

The assistant does not write to project files in the background and never executes generated code. Save, syntax-check, run and debug remain explicit Studio actions.

## Configuration

Non-secret settings are stored in the current user's configuration directory:

- Windows: %APPDATA%/Reaper/assistant.json
- Linux/macOS: $XDG_CONFIG_HOME/Reaper/assistant.json, falling back to ~/.config/Reaper/assistant.json

The settings file contains only base_url, model and timeout. It is written with owner-only permissions where the host supports them. The API key is held in memory for the current Reaper Chat window and is not persisted.

Environment variables can preconfigure deployments:

- REAPER_ASSISTANT_BASE_URL
- REAPER_ASSISTANT_MODEL
- REAPER_ASSISTANT_API_KEY

Example endpoint values:

- Hosted service: https://api.example.com/v1
- Local OpenAI-compatible server: http://127.0.0.1:11434/v1

Use the exact model identifier accepted by the selected server. Reaper Chat does not bundle a model or API credential.

## Context, limits and safety

- Editor source is not sent by default. The user must explicitly enable the context checkbox for each request.
- The selected editor range is sent instead of the whole document when a selection exists.
- User prompts are limited to 16,000 characters; source context is bounded to 48,000 characters; recent history is limited to 12 messages.
- The provider adapter uses HTTPS for remote hosts, rejects redirects and caps its response body at 8 MiB.
- The response parser accepts the documented JSON object and a fenced-code fallback, but does not interpret shell instructions as actions.
- API calls may transmit the prompt and opted-in source to the configured provider. Users should review that provider's retention and data-handling policy before sending confidential code.
- Generated code is untrusted until reviewed, saved and checked by the user. Reaper Chat does not promise semantic correctness, security or successful compilation.

## Test contract

Run the focused tests from the repository root:

~~~sh
python -m unittest tests.test_chat_assistant tests.test_kontexa_provider -v
python -m compileall -q reaper/chat_assistant.py reaper/chat_assistant_ui.py
~~~

The tests exercise the OpenAI-compatible request shape, bounded local configuration, secret non-persistence, JSON parsing, fenced-code fallback and malformed responses. A real provider, model account and live network are not required for the automated tests.
