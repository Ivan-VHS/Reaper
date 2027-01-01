import unittest
from reaper.language_service import LanguageService, LanguagePluginRegistry, _offset
from reaper.lsp import LspServer

class WorkbenchTests(unittest.TestCase):
    def setUp(self):
        self.service = LanguageService()
        self.addCleanup(self.service.shutdown)

    def test_tolerant_index_and_parser_diagnostics(self):
        uri = "file:///x.rpr"
        self.service.open(uri, "craft greet(name) {\n emit name\nmake total := (1+2")
        analysis = self.service.analyze(uri)
        self.assertEqual([symbol.name for symbol in analysis.symbols], ["greet", "total"])
        self.assertTrue(any(item.code == "RPR-W0001" for item in analysis.diagnostics))
        self.assertTrue(any(item.code == "RPR-E0013" for item in analysis.diagnostics))

    def test_scenarios_and_registers_are_indexed_in_all_locales(self):
        uri = "file:///scenario-flow.rpr"
        self.service.open(uri, """
scenario operanda(value) { yield value }
reg total := 1
сценарий добуток(value) { повернути value }
регістр результат := 2
""")
        analysis = self.service.analyze(uri)
        self.assertEqual(
            [(item.name, item.kind) for item in analysis.symbols],
            [
                ("operanda", "function"),
                ("total", "variable"),
                ("добуток", "function"),
                ("результат", "variable"),
            ],
        )

        uri = "file:///typed.rpr"
        self.service.open(uri, 'emit "text" * 2')
        analysis = self.service.analyze(uri)
        diagnostic = next(item for item in analysis.diagnostics if item.code == "RPR-T0004")
        self.assertEqual(diagnostic.severity, "error")
        self.assertEqual(diagnostic.span.line, 0)

    def test_cross_document_definition_and_references(self):
        declaration_uri = "file:///project/model.rpr"
        usage_uri = "file:///project/main.rpr"
        self.service.open(declaration_uri, "make total := 7")
        self.service.open(usage_uri, "emit total")
        definitions = self.service.workspace_definitions("total")
        references = self.service.workspace_references("total")
        self.assertEqual([item.uri for item in definitions], [declaration_uri])
        self.assertEqual({uri for uri, _ in references}, {declaration_uri, usage_uri})
        self.assertEqual(len(references), 2)

    def test_workspace_symbol_query_is_bounded_and_case_insensitive(self):
        self.service.open("file:///a.rpr", "craft Render() { emit 1 }")
        self.service.open("file:///b.rpr", "craft render_more() { emit 2 }")
        self.assertEqual(
            [item.name for item in self.service.workspace_symbols("RENDER")],
            ["Render", "render_more"],
        )
        with self.assertRaises(ValueError):
            self.service.workspace_symbols("", limit=501)

    def test_navigation_references_and_rename_validation(self):
        uri="file:///x.rpr"; self.service.open(uri,"make total := 1\nemit total"); self.service.analyze(uri)
        self.assertEqual(len(self.service.references(uri,"total")),2)
        self.assertEqual(len(self.service.rename(uri,"total","sum")),2)
        with self.assertRaises(ValueError): self.service.rename(uri,"total","when")
    def test_incremental_change_rejects_stale_version(self):
        uri = "file:///x.rpr"
        self.service.open(uri, "emit 1", 1)
        updated = self.service.change(uri, 2, [{
            "range": {"start": {"line": 0, "character": 5}, "end": {"line": 0, "character": 6}},
            "text": "2",
        }])
        stale = self.service.change(uri, 1, [{"text": "emit 99"}])
        self.assertEqual((updated.version, updated.text), (2, "emit 2"))
        self.assertEqual((stale.version, stale.text), (2, "emit 2"))

    def test_utf16_position_maps_to_python_index(self):
        self.assertEqual(_offset('emit "😀"', {"line": 0, "character": 8}), 7)

    def test_most_function_alias_is_indexed_as_function(self):
        uri = "file:///most.most"
        self.service.open(uri, "функция привет(имя) {\n вернуть имя\n}")
        analysis = self.service.analyze(uri)
        self.assertEqual([(item.name, item.kind) for item in analysis.symbols],
                         [("привет", "function")])

    def test_workspace_symbols_span_open_documents(self):
        first = "file:///b.rpr"
        second = "file:///a.rpr"
        self.service.open(first, "\n".join(("craft render() {", " emit 1", "}")))
        self.service.open(second, "\n".join(("make result := 2", "craft render_track() {", " emit result", "}")))
        matches = self.service.workspace_symbols("render")
        self.assertEqual(
            [(snapshot.uri, symbol.name) for snapshot, symbol in matches],
            [(second, "render_track"), (first, "render")],
        )

    def test_workspace_symbol_query_is_case_insensitive_and_bounded(self):
        self.service.open("file:///x.rpr", "\n".join(("craft Render() {", " emit 1", "}", "craft reset() {", " emit 0", "}")))
        matches = self.service.workspace_symbols("RENDER", limit=1)
        self.assertEqual([symbol.name for _, symbol in matches], ["Render"])
        with self.assertRaises(ValueError):
            self.service.workspace_symbols("", limit=0)

    def test_lazy_plugin_activation(self):
        registry=LanguagePluginRegistry(); made=[]
        registry.register("rpr",[".rpr"],lambda: made.append(1) or object())
        self.assertIsNone(registry.activate("a.txt")); self.assertEqual(made,[])
        self.assertIs(registry.activate("a.rpr"),registry.activate("b.rpr"))
    def test_lsp_capabilities(self):
        server=LspServer()
        r=server.dispatch({"jsonrpc":"2.0","id":1,"method":"initialize","params":{}})
        self.assertTrue(r["result"]["capabilities"]["definitionProvider"])
        server.service.shutdown()

class LspAdapterTests(unittest.TestCase):
    def setUp(self):
        self.server = LspServer()
        self.addCleanup(self.server.service.shutdown)

    def test_ranges_use_utf16_columns(self):
        from reaper.language_service import Span
        self.assertEqual(self.server._range('emit "😀"', Span(0, 6, 7)), {
            "start": {"line": 0, "character": 6},
            "end": {"line": 0, "character": 8},
        })

    def test_multiline_semantic_range_uses_utf16_only_at_lsp_boundary(self):
        uri = "file:///unicode-flow.rpr"
        source = 'emit "😀" ++ "x" *\n  2'
        self.server.service.open(uri, source)
        analysis = self.server.service.analyze(uri)
        diagnostic = next(
            item for item in analysis.diagnostics if item.code == "RPR-T0004"
        )
        self.assertEqual(diagnostic.span.line, 0)
        self.assertEqual(diagnostic.span.end_line, 1)
        line = source.splitlines()
        expected_start = len(line[0][:line[0].index('"x"')].encode("utf-16-le")) // 2
        expected_end = len(line[1].encode("utf-16-le")) // 2
        self.assertEqual(
            self.server._range(source, diagnostic.span),
            {
                "start": {"line": 0, "character": expected_start},
                "end": {"line": 1, "character": expected_end},
            },
        )

    def test_initialize_advertises_incremental_sync(self):
        result = self.server.dispatch({"jsonrpc": "2.0", "id": 1, "method": "initialize"})
        capabilities = result["result"]["capabilities"]
        self.assertEqual(capabilities["textDocumentSync"]["change"], 2)
        self.assertTrue(capabilities["definitionProvider"])

    def test_quickfix_removes_unmatched_closing_delimiter(self):
        uri = "file:///quickfix-extra-close.rpr"
        self.server.service.open(uri, "emit 1)")
        actions = self.server._code_actions(uri, {})
        action = next(item for item in actions if item["diagnostics"][0]["code"] == "RPR-E0014")
        self.assertEqual(action["edit"]["changes"][uri][0]["newText"], "")
        self.assertEqual(
            action["edit"]["changes"][uri][0]["range"],
            {"start": {"line": 0, "character": 6}, "end": {"line": 0, "character": 7}},
        )

    def test_quickfix_closes_single_unfinished_delimiter(self):
        uri = "file:///quickfix-open-delimiter.rpr"
        self.server.service.open(uri, "emit (1")
        actions = self.server._code_actions(uri, {})
        action = next(item for item in actions if item["diagnostics"][0]["code"] == "RPR-W0001")
        edit = action["edit"]["changes"][uri][0]
        self.assertEqual(edit["newText"], ")")
        self.assertEqual(edit["range"]["start"], {"line": 0, "character": 7})

    def test_quickfix_does_not_guess_when_multiple_openers_are_unclosed(self):
        uri = "file:///quickfix-ambiguous.rpr"
        self.server.service.open(uri, "emit ([")
        actions = self.server._code_actions(uri, {})
        self.assertFalse(any(item["diagnostics"][0]["code"] == "RPR-W0001" for item in actions))

    def test_lsp_code_action_request_returns_safe_edits(self):
        uri = "file:///quickfix-dispatch.rpr"
        self.server.dispatch({"method": "textDocument/didOpen", "params": {
            "textDocument": {"uri": uri, "version": 1, "text": "emit 1)"}
        }})
        response = self.server.dispatch({
            "jsonrpc": "2.0", "id": 9, "method": "textDocument/codeAction",
            "params": {"textDocument": {"uri": uri}, "range": {
                "start": {"line": 0, "character": 0},
                "end": {"line": 0, "character": 7},
            }, "context": {"diagnostics": []}},
        })
        self.assertTrue(response["result"])
        self.assertEqual(response["result"][0]["edit"]["changes"][uri][0]["newText"], "")

    def test_workspace_symbol_request_returns_locations_for_open_documents(self):
        self.server.dispatch({"method": "textDocument/didOpen", "params": {
            "textDocument": {"uri": "file:///a.rpr", "version": 1,
                             "text": "craft build() {\\n emit 1\\n}"}
        }})
        self.server.dispatch({"method": "textDocument/didOpen", "params": {
            "textDocument": {"uri": "file:///b.rpr", "version": 1,
                             "text": "craft build_pack() {\\n emit 2\\n}"}
        }})
        response = self.server.dispatch({
            "jsonrpc": "2.0", "id": 7, "method": "workspace/symbol",
            "params": {"query": "build"},
        })
        self.assertEqual(
            [(item["name"], item["location"]["uri"]) for item in response["result"]],
            [("build", "file:///a.rpr"), ("build_pack", "file:///b.rpr")],
        )

    def test_definition_and_references_cross_open_documents(self):
        declaration_uri = "file:///project/model.rpr"
        usage_uri = "file:///project/main.rpr"
        self.server.dispatch({"method": "textDocument/didOpen", "params": {
            "textDocument": {"uri": declaration_uri, "version": 1, "text": "make total := 7"}
        }})
        self.server.dispatch({"method": "textDocument/didOpen", "params": {
            "textDocument": {"uri": usage_uri, "version": 1, "text": "emit total"}
        }})
        definition = self.server.dispatch({
            "jsonrpc": "2.0", "id": 10, "method": "textDocument/definition",
            "params": {"textDocument": {"uri": usage_uri}, "position": {"line": 0, "character": 7}},
        })
        self.assertEqual(definition["result"]["uri"], declaration_uri)
        references = self.server.dispatch({
            "jsonrpc": "2.0", "id": 11, "method": "textDocument/references",
            "params": {"textDocument": {"uri": usage_uri}, "position": {"line": 0, "character": 7},
                       "context": {"includeDeclaration": True}},
        })
        self.assertEqual({item["uri"] for item in references["result"]},
                         {declaration_uri, usage_uri})
        declaration_only = self.server.dispatch({
            "jsonrpc": "2.0", "id": 12, "method": "textDocument/references",
            "params": {"textDocument": {"uri": usage_uri}, "position": {"line": 0, "character": 7},
                       "context": {"includeDeclaration": False}},
        })
        self.assertEqual([item["uri"] for item in declaration_only["result"]], [usage_uri])

    def test_completion_fuzzy_score_prefers_identifier_boundaries(self):
        from reaper.language_service import fuzzy_match_score
        self.assertGreater(
            fuzzy_match_score("gfc", "getFileContent"),
            fuzzy_match_score("gfc", "greatforestcastle"),
        )
        self.assertIsNone(fuzzy_match_score("xyz", "getFileContent"))

    def test_open_publishes_diagnostics_and_symbols(self):
        self.server.dispatch({"method": "textDocument/didOpen", "params": {
            "textDocument": {"uri": "file:///x.rpr", "version": 1, "text": "make value := ("}
        }})
        notifications = self.server.drain_notifications()
        self.assertEqual(notifications[0]["method"], "textDocument/publishDiagnostics")
        self.assertEqual(notifications[0]["params"]["version"], 1)
        self.assertTrue(notifications[0]["params"]["diagnostics"])

    def test_incremental_change_updates_version_and_completion(self):
        uri = "file:///x.rpr"
        self.server.dispatch({"method": "textDocument/didOpen", "params": {
            "textDocument": {"uri": uri, "version": 1, "text": "make total := 1\nemit tot"}
        }})
        self.server.drain_notifications()
        self.server.dispatch({"method": "textDocument/didChange", "params": {
            "textDocument": {"uri": uri, "version": 2},
            "contentChanges": [{"range": {
                "start": {"line": 1, "character": 5}, "end": {"line": 1, "character": 8}
            }, "text": "total"}],
        }})
        notification = self.server.drain_notifications()[0]
        self.assertEqual(notification["params"]["version"], 2)
        response = self.server.dispatch({"jsonrpc": "2.0", "id": 2,
            "method": "textDocument/completion",
            "params": {"textDocument": {"uri": uri}, "position": {"line": 1, "character": 8}}})
        self.assertIn("total", [item["label"] for item in response["result"]["items"]])

    def test_stale_change_does_not_publish_new_version(self):
        uri = "file:///x.rpr"
        self.server.dispatch({"method": "textDocument/didOpen", "params": {
            "textDocument": {"uri": uri, "version": 3, "text": "emit 1"}
        }})
        self.server.drain_notifications()
        self.server.dispatch({"method": "textDocument/didChange", "params": {
            "textDocument": {"uri": uri, "version": 2}, "contentChanges": [{"text": "emit 2"}]
        }})
        self.assertEqual(self.server.drain_notifications(), [])

    def test_close_clears_diagnostics(self):
        uri = "file:///x.rpr"
        self.server.dispatch({"method": "textDocument/didOpen", "params": {
            "textDocument": {"uri": uri, "version": 1, "text": "emit 1"}
        }})
        self.server.drain_notifications()
        self.server.dispatch({"method": "textDocument/didClose", "params": {
            "textDocument": {"uri": uri}
        }})
        self.assertEqual(self.server.drain_notifications()[0]["params"]["diagnostics"], [])

    def test_effect_contract_diagnostic_exposes_a_real_quickfix(self):
        uri = "file:///effects.rpr"
        source = 'craft announce() -> Nothing effects() {\n say("ready")\n}\n'
        self.server.dispatch({"method": "textDocument/didOpen", "params": {
            "textDocument": {"uri": uri, "version": 1, "text": source}
        }})
        published = self.server.drain_notifications()[0]["params"]["diagnostics"]
        diagnostic = next(item for item in published if item["code"] == "RPR-EFF0002")
        self.assertIn("details", diagnostic["data"])
        response = self.server.dispatch({
            "jsonrpc": "2.0",
            "id": 80,
            "method": "textDocument/codeAction",
            "params": {
                "textDocument": {"uri": uri},
                "range": {"start": {"line": 0, "character": 0},
                          "end": {"line": 2, "character": 1}},
                "context": {"diagnostics": [diagnostic]},
            },
        })
        self.assertEqual(len(response["result"]), 1)
        edit = response["result"][0]["edit"]["changes"][uri][0]
        self.assertIn("effects(console)", edit["newText"])
        self.assertTrue(response["result"][0]["title"].startswith("Add missing effects"))

    def test_initialize_advertises_spectrum_semantic_token_legend(self):
        result = self.server.dispatch({"jsonrpc": "2.0", "id": 21, "method": "initialize"})
        provider = result["result"]["capabilities"]["semanticTokensProvider"]
        self.assertTrue(provider["full"])
        self.assertFalse(provider["range"])
        self.assertIn("type", provider["legend"]["tokenTypes"])
        self.assertIn("parameter", provider["legend"]["tokenTypes"])
        self.assertIn("defaultLibrary", provider["legend"]["tokenModifiers"])

    def test_spectrum_semantic_tokens_cover_reaper_roles_and_utf16(self):
        from reaper.lsp import SEMANTIC_TOKEN_MODIFIERS, SEMANTIC_TOKEN_TYPES

        uri = "file:///spectrum.rpr"
        source = (
            'craft render(window: Window, title: String) {\n'
            '  make MAX_WIDTH := 1920\n'
            '  emit renderer::draw("😀")\n'
            '  yield true\n'
            '}\n'
        )
        self.server.dispatch({"method": "textDocument/didOpen", "params": {
            "textDocument": {"uri": uri, "version": 1, "text": source}
        }})
        response = self.server.dispatch({
            "jsonrpc": "2.0", "id": 22, "method": "textDocument/semanticTokens/full",
            "params": {"textDocument": {"uri": uri}},
        })
        data = response["result"]["data"]
        self.assertEqual(len(data) % 5, 0)
        decoded = []
        previous_line = 0
        previous_character = 0
        for offset in range(0, len(data), 5):
            delta_line, delta_character, length, token_type, modifiers = data[offset:offset + 5]
            line = previous_line + delta_line
            character = previous_character + delta_character if delta_line == 0 else delta_character
            decoded.append((line, character, length, SEMANTIC_TOKEN_TYPES[token_type], modifiers))
            previous_line, previous_character = line, character
        tokens = []
        lines = source.splitlines()
        for line, character, length, token_type, modifiers in decoded:
            encoded_line = lines[line].encode("utf-16-le")
            raw = encoded_line[character * 2:(character + length) * 2]
            value = raw.decode("utf-16-le")
            tokens.append((value, token_type, modifiers))
        roles = {(value, token_type) for value, token_type, _ in tokens}
        self.assertIn(("render", "function"), roles)
        self.assertIn(("window", "parameter"), roles)
        self.assertIn(("Window", "type"), roles)
        self.assertIn(("String", "type"), roles)
        self.assertIn(("MAX_WIDTH", "enumMember"), roles)
        self.assertIn(("1920", "number"), roles)
        self.assertIn(("draw", "function"), roles)
        self.assertIn(("::", "operator"), roles)
        self.assertIn(("true", "enumMember"), roles)
        declaration_bit = 1 << SEMANTIC_TOKEN_MODIFIERS.index("declaration")
        render = next(item for item in tokens if item[0] == "render")
        self.assertTrue(render[2] & declaration_bit)
    def test_semantic_tokens_reject_closed_documents(self):
        response = self.server.dispatch({
            "jsonrpc": "2.0", "id": 23, "method": "textDocument/semanticTokens/full",
            "params": {"textDocument": {"uri": "file:///closed.rpr"}},
        })
        self.assertEqual(response["error"]["code"], -32602)

if __name__ == "__main__":
    unittest.main()
