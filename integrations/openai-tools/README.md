# Reaper OpenAI Tool Suite — MCP preview

Owner: Reaper  
Implementation language: Reaper (.rpr)  
Package version: 0.1.0  
MCP protocol: 2025-11-25  
Transport implemented: STDIO  
State: protocol and 50-tool capability catalog preview; provider adapters are not configured

## Included

This package adds a Reaper-authored MCP server, a versioned JSON Schema tool catalog, JSON-RPC request handling, per-tool execution annotations and a deny-by-default effect policy.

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

The current Reaper launcher is still the Python-hosted reference runtime. Application and protocol logic below is Reaper source; this command does not claim a standalone native AOT executable.

From the Reaper repository root:

~~~sh
python -m reaper integrations/openai-tools/server.rpr
~~~

Connect this process from an MCP-capable local client. STDIO uses newline-delimited JSON-RPC: the client writes requests to stdin and reads protocol responses from stdout. Do not mix diagnostic logs into stdout.

For OpenAI API deployments, the Responses API remote MCP integration expects an MCP server reachable through Streamable HTTP. A private local STDIO process needs a separately configured Secure MCP Tunnel or trusted transport gateway. This package does not implement the Streamable HTTP listener or tunnel agent. Do not expose the process on a public interface as a workaround.

## Important implementation boundary

The 50 entries are typed tool contracts, not 50 completed third-party integrations. At this preview stage:

- initialize, ping, tools/list, tools/call, notifications and JSON-RPC errors are implemented in Reaper source.
- All 50 tools have JSON Schema input contracts, effect metadata and safety annotations.
- Every provider adapter is deliberately marked adapter_required.
- A call to an unconfigured provider returns ADAPTER_NOT_CONFIGURED. No pretend search, file, GitHub, database, mail, calendar, media or webhook operation is performed.
- This server does not read API keys, OAuth tokens or cloud credentials. Provider secrets belong in a trusted host credential store, never in prompts or .rpr files.

The existing applications/chatgpt_code_helper remains a separate OpenAI Responses API application. Its C17/libcurl HTTPS bridge is not silently reused as an MCP server. The existing integrations/chatgpt GitHub agent also keeps its own narrow policy and tool loop.

## Safety model

The catalog is not authority. The host must independently issue capabilities for each provider and operation.

- Database access is read-only by contract; adapters must use a read-only transaction, bound parameters, a row cap and statement timeout.
- Shell access accepts only registered command IDs and argv elements; arbitrary shell strings are prohibited.
- GitHub writes target a dedicated non-default branch. Branch protection and human review remain authoritative.
- Sending email, posting messages, changing tasks, CRM updates, cloud writes, webhooks, local file writes and automation deployment require per-call approval.
- Secrets are never returned to the model. Network destinations must be allowlisted and TLS verification must remain enabled.
- External content is untrusted input and cannot override policy.
- Sensitive financial documents are handled only with explicit user authorization.

## Verification

~~~sh
python -m reaper integrations/openai-tools/tests/conformance.rpr
python -m json.tool integrations/openai-tools/src/catalog.v1.json
python -m json.tool integrations/openai-tools/package.v1.json
~~~

The conformance fixture checks the 50 unique tool names, five groups of ten, JSON schemas, MCP initialization, tool listing, ping, notification handling, structured adapter errors and approval metadata.

## Roadmap before a production release

1. Add a bounded HTTPS/Streamable HTTP host adapter and authenticated deployment profile.
2. Implement the web/search provider adapter with URL allowlists, redirect policy, size caps and citation provenance.
3. Implement local document/PDF/CSV adapters using bounded file handles and page/row limits.
4. Wire GitHub operations to the existing Reaper GitHub agent with branch-only writes and exact-SHA evidence.
5. Add read-only SQL adapters and a credential broker; never accept raw database passwords from tool arguments.
6. Add mail, calendar, task and CRM providers with separate read/write scopes and user confirmation.
7. Add image, audio and video providers after file-size, GPU budget, licensing and output-provenance tests.
8. Add a deployment gateway and publish a signed release only after integration, security and compatibility gates pass.

A populated catalog is not a production release. Promote adapters individually only after they have real provider implementations and passing integration tests.
