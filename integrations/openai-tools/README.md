# Reaper OpenAI Tool Suite — MCP preview

Owner: Reaper  
Implementation language: Reaper (.rpr)  
Package version: 0.2.0  
MCP protocol: 2026-07-28 (plus legacy 2025-11-25 compatibility)  
Transport implemented: STDIO  
State: current-protocol server and 50-tool catalog; provider adapters are not yet configured

## Included

The Reaper source implements a stateless MCP 2026-07-28 request path with server discovery, mandatory per-request metadata validation, deterministic tool listing, typed results and cache hints. The previous initialize/ping handshake is retained only for 2025 compatibility.

### Search, current data and web
1. web_search_live
2. web_page_to_markdown
3. web_extract_json
4. youtube_transcript_read
5. library_docs_fetch
6. research_paper_search
7. market_quote
8. weather_air_quality
9. url_change_monitor
10. webpage_screenshot

### Documents, PDF, spreadsheets and files
11. pdf_summarize
12. pdf_extract_tables
13. ocr_extract
14. xlsx_generate
15. csv_analyze
16. docx_pdf_generate
17. pptx_generate
18. document_diff
19. cloud_file_access
20. semantic_file_search

### Code, Git, DevOps and databases
21. python_sandbox_execute
22. github_repository_files
23. github_pr_automation
24. github_pr_review
25. database_readonly_query
26. unit_test_generate_run
27. api_endpoint_test
28. shell_command_execute
29. ci_log_diagnose
30. architecture_diagram_export

### Productivity, communication and analytics
31. email_thread_summarize
32. email_draft_prepare
33. calendar_availability
34. task_tracker_manage
35. audio_transcribe_diarize
36. team_message_manage
37. dashboard_create
38. experiment_analysis
39. bank_statement_categorize
40. contract_risk_review

### Media, design and automation
41. image_generate_edit
42. image_background_upscale
43. svg_asset_generate
44. speech_synthesis_audio_clean
45. video_clip_subtitle
46. crm_record_sync
47. automation_workflow_create
48. webhook_dispatch
49. tutor_anki_generate
50. tool_orchestrate

## Run as an MCP STDIO process

The current Reaper launcher remains the Python-hosted reference runtime; the application and MCP protocol implementation are Reaper source. This is not a standalone native AOT executable.

From the Reaper repository root:

~~~sh
python -m reaper integrations/openai-tools/server.rpr
~~~

STDIO uses newline-delimited JSON-RPC. The client writes protocol messages to stdin and reads only valid MCP messages from stdout. Do not mix diagnostic logs into stdout.

OpenAI Responses API accepts remote MCP servers through Streamable HTTP or HTTP/SSE. A private local MCP service can be connected using Secure MCP Tunnel without exposing it publicly. The current package implements STDIO only; the Streamable HTTP and tunnel host adapters remain outstanding. For a remote deployment, add POST handling, MCP request headers, Origin validation, authentication, TLS termination, and bounded request/response streaming before publishing a server URL.

## Actual adapter readiness

The current tool catalogue is a contract preview, not 50 live integrations:

- Each of the 50 tools has a stable name, human-readable title, JSON Schema input contract, side-effect annotations and an adapter identifier.
- Provider adapters are not configured. Tool calls return ADAPTER_NOT_CONFIGURED and do not claim external success.
- The server does not read API keys, OAuth tokens or cloud credentials. Secrets belong in a host credential broker, not in prompts or .rpr files.
- Protocol verification and provider verification are separate: MCP conformance does not prove that a third-party service is connected or that a tool performed a real operation.

## Safety model

The catalog is not authority. The host must independently issue capabilities for each provider and operation.

- Database adapters must use read-only transactions, bound parameters, row caps and statement timeouts.
- Process execution must use registered command IDs and argv elements; arbitrary shell strings are prohibited.
- GitHub writes must target a dedicated non-default branch. Branch protection and human review remain authoritative.
- Sending email, posting messages, changing tasks, CRM updates, cloud writes, webhooks, local file writes and automation deployment require per-call approval.
- Network destinations must be allowlisted with TLS verification enabled. Tool output is untrusted data.
- Sensitive financial documents require explicit authorization.

## Verification

~~~sh
python -m reaper integrations/openai-tools/tests/conformance.rpr
python -m json.tool integrations/openai-tools/src/catalog.v1.json
python -m json.tool integrations/openai-tools/package.v1.json
~~~

The conformance fixture covers modern stateless discovery, metadata validation, tools/list caching fields, typed tool-call results, rejection of unknown versions, legacy client compatibility, missing arguments, unknown tool names and effect policy.

## Production completion gates

1. Implement Streamable HTTP as the remote OpenAI transport or deploy the server behind a reviewed Secure MCP Tunnel.
2. Implement the real provider adapters. Each adapter needs authenticated sandbox and live integration tests, bounded timeouts, retries/idempotency where appropriate, audit evidence and negative authorization tests.
3. Enable each provider separately. Never activate unconfigured tools or make credentials available to the model.
4. Publish a signed release only after protocol, native-host, security, integration and exact-commit CI gates pass.

A 50-entry catalogue is not a 50-tool production release.
