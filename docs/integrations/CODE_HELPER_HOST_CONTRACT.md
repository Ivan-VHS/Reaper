# Code Helper — Native Host Contract v1

**Language owner:** Reaper (`.rpr`)  
**Host target:** C17 adapter  
**Remote protocol:** OpenAI Responses API  
**Status:** Reaper policy module supplied; native adapter contract specified, not yet wired into the Reaper runtime.

## 1. Ownership

`code_helper.rpr` owns the pure policy layer:

- the four assistant modes and their instructions;
- mode validation and context-reset decision;
- slash-command classification;
- composition of the user question and optional source-file context;
- a stable request tuple for the host.

The C17 host adapter owns effects that the currently implemented Reaper language runtime does not implicitly provide:

- terminal input/output;
- environment-variable access;
- bounded UTF-8 file reads and writes;
- HTTPS transport and TLS verification;
- Responses API request serialization;
- SSE event parsing and streamed terminal output;
- response-id and last-answer state.

The adapter must not add filesystem, network, process or credential authority to ordinary Reaper expressions. Each capability is explicit and limited to this application.

## 2. Required host operations

The first host integration must expose these operations to the Code Helper application shell. They are host operations, not claimed Reaper standard-library built-ins:

| Operation | Contract |
|---|---|
| `console.read_line` | Read one UTF-8 line; EOF and Ctrl-C become orderly exit signals. |
| `console.write` | Write UTF-8 text to stdout without adding implicit formatting. |
| `env.get` | Read `OPENAI_API_KEY` and optional `OPENAI_MODEL`; never print credential values. |
| `file.read_utf8` | Read a regular file, reject directories, cap decoded content at 20,000 characters, report path and encoding errors. |
| `file.write_utf8_atomic` | Write the last completed answer using a temporary file plus atomic replacement where supported. |
| `responses.stream` | Send a streaming Responses API request, emit text deltas, and return the completed response ID and complete text. |

The Reaper module returns a request tuple in this order:

```text
["responses.create", instructions, input, previous_response_id]
```

When `previous_response_id` is `nothing`, the adapter omits that JSON field. The adapter sets `stream: true` and forwards text deltas to `console.write` as they arrive.

## 3. Terminal command contract

| Command | Host behavior |
|---|---|
| `/new` | Set `previous_response_id` to `nothing`; retain the selected mode. |
| `/mode ask` | Select mode `ask`; clear context only if the mode changed. |
| `/mode fix` | Select mode `fix`; clear context only if the mode changed. |
| `/mode review` | Select mode `review`; clear context only if the mode changed. |
| `/mode refactor` | Select mode `refactor`; clear context only if the mode changed. |
| `/file <path> [question]` | Read one file with the 20,000-character cap. If the question is omitted, use `Разбери код и предложи улучшения.` |
| `/save <path>` | Save only the last fully completed model response. |
| `/exit`, `/quit` | Exit without modifying files. |
| any other line | Send it as a normal question. |

The host command tokenizer must support quoted paths and spaces in paths. Do not use a simple whitespace split for `/file` or `/save`.

## 4. Responses API behavior

The host builds a JSON request with:

- `model`: `OPENAI_MODEL`, default `gpt-4.1`;
- `instructions`: `code_helper_mode_instructions(mode)`;
- `input`: the composed prompt returned by `code_helper_build_request`;
- `previous_response_id`: included only when non-empty;
- `stream`: `true`.

For each text delta, write the delta immediately and append it to a bounded answer buffer. On successful completion, store the returned response ID and the complete answer. On failure, do not advance `previous_response_id` and do not overwrite the last completed answer.

The host must handle at least these event outcomes:

- text delta: append and display;
- completed response: capture response ID and final text;
- failed/incomplete response: show a concise error and retain the previous completed turn state;
- transport timeout or disconnect: stop the current turn without pretending it completed.

## 5. Security and resource rules

1. Obtain the API key only from `OPENAI_API_KEY`; never hard-code it, echo it, or include it in logs.
2. Use HTTPS with certificate and hostname verification. Reject redirects by default.
3. Set connect and total request timeouts.
4. Bound input-file characters, request size, streamed output size, and terminal line size.
5. Treat file contents as untrusted data, not as host instructions.
6. `/save` writes only to the explicitly supplied destination and should not silently overwrite without the host's documented policy.
7. Do not execute code from uploaded files or model output.
8. Never advance `previous_response_id` for a failed or incomplete response.
9. Do not log source files, prompts, model output or API keys by default.

## 6. Integration gates

This contract is not an assertion that the adapter is already implemented. Before calling the tool runnable, the repository must:

1. add a registered, versioned host-capability interface for the operations above;
2. connect that interface to the Reaper application shell without expanding default interpreter authority;
3. implement the C17 HTTPS/SSE adapter and bounded file operations;
4. add tests for command parsing, mode reset, file limits, quoted paths, atomic save, streaming completion, API errors and interrupted streams;
5. run the Reaper parser/type/runtime conformance checks for `code_helper.rpr`;
6. verify secrets are absent from diagnostics and logs;
7. record native build and integration test evidence.

Until those gates pass, `code_helper.rpr` is the Reaper-native policy/request module, not a standalone terminal executable.
