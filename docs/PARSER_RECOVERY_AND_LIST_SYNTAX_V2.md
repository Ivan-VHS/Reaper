# Reaper parser: recovery and list syntax

**Profile:** additive improvements to the shared Python reference parser  
**Compatibility:** strict `parse()` behavior is unchanged  
**Scope:** IDE/editor parsing, syntax inspection, and ergonomic collection syntax

## Bounded syntax recovery

The strict entry point remains the compiler-facing contract:

```python
from reaper.parser import parse

tree = parse(source, "module.rpr")  # raises ParseError on the first syntax error
```

Editor and inspection tools can opt into partial parsing:

```python
from reaper.parser import parse_recovering

report = parse_recovering(source, "module.rpr")
tree = report.tree
diagnostics = report.diagnostics
```

The report contains:

- `tree`: a program AST containing successfully parsed statements;
- `diagnostics`: ordered `ParseError` instances with their original spans and stable `RPR-E0013` codes when no more specific code exists;
- `diagnostics_dropped`: number of further errors omitted after the configured bound;
- `ok`: true only when no diagnostics were produced or dropped.

The diagnostic limit defaults to 64, accepts zero as the default, and is capped at 256.

Recovery is delimiter-aware. It reconstructs the open-delimiter stack from the portion of the failing statement already consumed, then synchronizes at a newline or semicolon only after that stack is balanced. A nested block owns its own statement recovery, so a malformed statement inside a valid block does not discard valid sibling statements. If a delimiter is left open, recovery deliberately skips to a safe closing point or EOF rather than reinterpreting text inside an incomplete call or collection as top-level statements.

The parser constructor also rejects empty token streams, streams without a final EOF token, and streams containing an interior EOF token. Lexical failures remain lexer failures and are never hidden by parser recovery. The partial AST is for editor feedback and inspection; callers must not treat a report with diagnostics as a successful compilation.

## Trailing commas

The shared parser accepts a trailing comma in:

- function generic parameter lists;
- function parameter lists;
- declared effect lists;
- generic type argument lists;
- function calls;
- list literals;
- map/dictionary literals;
- list, map, and variant match patterns.

A trailing comma does not create an extra argument or collection item. The AST shape remains the same as the corresponding form without the trailing comma.

## Verification

Run the focused regression suite:

```sh
python -m unittest tests.test_parser_recovery
```

The tests cover top-level and nested recovery, delimiter-aware synchronization, bounded diagnostics, unchanged strict parsing, visible lexical failures, and trailing commas across the supported constructs.
