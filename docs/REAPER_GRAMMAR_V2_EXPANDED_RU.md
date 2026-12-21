# Reaper — expanded grammar proposal v2

**Profile id:** reaper.syntax/expressive-v2  
**Status:** proposed grammar and semantic contract; not yet an implemented parser profile.  
**Compatibility:** reaper.syntax/implemented-v1 remains normative for existing projects. V2 is opt-in and must not reinterpret v1 source.  
**Owner:** Reaper language frontend, canonical AST/IR, formatter, LSP, VM and native conformance suite.

## 1. Design intent

V2 expands the grammar in three separate but coordinated tasks:

1. Lexical and operator forms: safe access, option fallback, explicit ranges, spread, member access, named arguments and arm separators.
2. Delimiter and aggregate forms: Unit, tuples, calls, lists, maps, records, slices, block expressions, lambdas and attributes.
3. Control and composition forms: match, guard, with, defer, attempt/recover/finally, scope and capability-bound transactions.

The language stays flow-first. The existing words craft, make, vary, change, yield, emit, when, otherwise, each, in and loop while remain the familiar grammatical spine. The :: operator remains first-argument composition. New reserved words are admitted only where a production needs them; domain vocabulary remains ordinary names and library APIs.

## 2. Lexical contract

### 2.1 Source and identifiers

- Source is UTF-8 and has explicit source identity.
- Canonical keywords and identifiers are ASCII. Localized aliases are profile-specific exact mappings to canonical token kinds; no fuzzy matching, stemming or transliteration is allowed.
- Identifier form is [A-Za-z_][A-Za-z0-9_]*.
- Source spans use half-open UTF-8 byte ranges plus line/column projections.
- LF and CRLF produce one logical newline; spaces, tabs and standalone CR are whitespace.
- A # line comment ends at the next LF.
- Strings are double-quoted and use the v1 escape set. Format strings use an explicit f prefix and are described below.
- Source, token, identifier, literal, nesting and collection limits are explicit compiler/runtime settings.

### 2.2 Longest-match punctuation

The v2 lexer recognizes the following spellings using longest match:

| Spelling | Token | Legal context |
|---|---|---|
| := | DECLARE_ASSIGN | make/vary/change declarations |
| :: | FLOW | expression pipeline |
| => | ARM_ARROW | match arms and lambdas |
| ?. | SAFE_DOT | postfix expression |
| ?? | OPTION_FALLBACK | infix expression |
| ... | SPREAD | aggregate and call elements |
| ..= | RANGE_CLOSED | range expression, slice and pattern |
| ..< | RANGE_OPEN | range expression, slice and pattern |
| .. | RANGE_LEGACY | preserved v1 token/meaning |
| -> | TYPE_ARROW | function type/return annotation where admitted |
| == != <= >= | comparison tokens | expression |
| ** // ++ | arithmetic/text tokens | expression |
| ( ) [ ] { } | delimiters | production-specific |
| . , : ; @ | punctuation | production-specific |

A token's presence in the lexer does not make every context legal. The parser checks that each token occurs in a production that admits it. Unknown punctuation and incomplete token prefixes are lexical errors.

### 2.3 Format strings

Candidate form:

~~~reaper
make message := f"Hello, {user.name}! You have {tasks :: size()} tasks."
make literal := f"Use {{ and }} to show braces."
~~~

The lexer emits a sequence of text and interpolation-boundary tokens. The parser parses each interpolation as an ordinary expression. The receiver text and each embedded expression are evaluated left-to-right exactly once. Format conversion uses the explicit display contract; it does not invoke arbitrary host repr/debug code. Nested format strings are excluded from the first v2 slice.

## 3. Program and declaration grammar

The following EBNF describes the proposed v2 surface. Lexical tokens are uppercase names; quoted values denote literal spellings.

~~~ebnf
program              = { NEWLINE }, [ module_header ],
                       { import_statement | top_level_item | NEWLINE }, EOF ;

module_header        = "module", qualified_name,
                       [ "version", STRING ], statement_end ;

import_statement     = [ visibility ], "import", STRING,
                       [ "as", IDENT ], statement_end ;

top_level_item       = visibility, ( declaration | function_declaration
                       | type_declaration | trait_declaration
                       | implementation_declaration | attribute_block ) ;

visibility           = [ "pub" | "private" | "internal" ] ;

declaration          = ( "make" | "vary" ), pattern,
                       [ ":", type_expression ], ":=", expression,
                       statement_end ;

reassignment         = "change", assignment_target, ":=", expression,
                       statement_end ;

emit_statement       = "emit", expression, statement_end ;
yield_statement      = "yield", [ expression ], statement_end ;
raise_statement      = "raise", expression, statement_end ;
continue_statement   = "continue", statement_end ;
break_statement      = "break", statement_end ;

function_declaration = "craft", IDENT, [ generic_parameters ],
                       "(", [ parameter_list ], ")",
                       [ "->", type_expression ],
                       [ effect_clause ], block ;

parameter_list       = parameter, { ",", parameter }, [ "," ] ;
parameter            = [ "vary" ], IDENT, [ ":", type_expression ],
                       [ "=", expression ] ;
effect_clause        = "effects", "(", [ qualified_name,
                       { ",", qualified_name }, [ "," ] ], ")" ;

generic_parameters   = "<", generic_parameter,
                       { ",", generic_parameter }, [ "," ], ">" ;
generic_parameter    = IDENT, [ ":", type_bound,
                       { "+", type_bound } ] ;
type_bound           = qualified_name ;

type_declaration     = "type", IDENT, [ generic_parameters ],
                       "=", type_expression, statement_end
                     | "struct", IDENT, [ generic_parameters ],
                       record_type_body
                     | "enum", IDENT, [ generic_parameters ],
                       enum_body ;

record_type_body     = "{", { NEWLINE },
                       [ field_declaration,
                       { statement_separator, field_declaration },
                       [ statement_separator ] ],
                       { NEWLINE }, "}" ;
field_declaration    = [ visibility ], IDENT, ":", type_expression,
                       [ "=", expression ] ;

enum_body            = "{", { NEWLINE },
                       variant_declaration,
                       { statement_separator, variant_declaration },
                       [ statement_separator ], { NEWLINE }, "}" ;
variant_declaration  = IDENT
                     | IDENT, "(", [ type_list ], ")"
                     | IDENT, record_type_body ;

trait_declaration    = "trait", IDENT, [ generic_parameters ],
                       "{", { function_signature }, "}" ;
function_signature   = "craft", IDENT, [ generic_parameters ],
                       "(", [ parameter_list ], ")",
                       [ "->", type_expression ], [ effect_clause ],
                       statement_end ;

implementation_declaration
                     = "impl", [ generic_parameters ],
                       type_expression, [ "for", type_expression ],
                       "{", { function_declaration }, "}" ;

attribute_block      = "@", "[", [ attribute,
                       { ",", attribute }, [ "," ] ], "]" ;
attribute            = qualified_name, [ "(", [ argument_list ], ")" ] ;
~~~

### 3.1 Declarations and mutability

- make introduces an immutable binding.
- vary introduces a mutable binding.
- change updates an existing mutable binding and never creates a new one.
- A declaration pattern may destructure a tuple/list/map only when the inferred or declared type is compatible.
- Repeated names in one pattern are rejected.
- An explicit type annotation is checked before a value becomes visible in the scope.
- No implicit shadowing occurs in one scope. Nested-scope shadowing is explicit in diagnostics and tooling.

### 3.2 Functions and effects

- craft declares a named function; craft (parameters) => expression creates a lambda.
- Parameters are evaluated once and bound in a new call scope.
- Default arguments are evaluated at call time, left-to-right, after earlier parameters have been bound.
- The initial lambda form has an expression body; block lambdas require a separate body production and explicit yield behavior.
- An effect clause is a declaration to be checked, not a permission grant.
- Actual host effects require capabilities supplied by the execution environment.
- Generic constraints are checked by the type resolver; unresolved constraints are errors.

## 4. Statements and blocks

~~~ebnf
statement            = declaration
                     | reassignment
                     | emit_statement
                     | yield_statement
                     | raise_statement
                     | function_declaration
                     | when_statement
                     | each_statement
                     | while_statement
                     | match_statement
                     | guard_statement
                     | with_statement
                     | defer_statement
                     | attempt_statement
                     | transaction_statement
                     | scope_statement
                     | break_statement
                     | continue_statement
                     | expression_statement ;

statement_end       = { NEWLINE }, [ ";" ], { NEWLINE } ;
statement_separator = NEWLINE, { NEWLINE } | ";" ;
expression_statement = expression, statement_end ;

block               = "{", { NEWLINE },
                      [ statement,
                      { statement_separator, statement } ],
                      { NEWLINE }, "}" ;

when_statement      = "when", expression, block,
                      [ { NEWLINE }, "otherwise", block ] ;

each_statement      = "each", pattern, "in", expression, block ;
while_statement     = "loop", "while", expression, block ;

guard_statement     = "guard", expression, "else", block
                     | "guard", "(", expression, ")", "else", block ;

with_statement      = "with", "(",
                      expression, "as", pattern, ")",
                      block ;

defer_statement     = "defer", block ;

attempt_statement   = "attempt", block,
                      [ "recover", "(", IDENT, ")", block ],
                      [ "finally", block ] ;

transaction_statement
                     = "transaction", "(", expression, ")", block,
                       [ "recover", "(", IDENT, ")", block ] ;

scope_statement     = "scope", "(", expression, ")", block ;
~~~

The parser must reject an attempt with neither recover nor finally. A guard's else block must not fall through. A with body must be paired with a resource contract that guarantees cleanup. A transaction is valid only for an explicitly implemented Transaction interface and effect contract.

## 5. Patterns and match

~~~ebnf
match_statement     = "match", "(", expression, ")", match_block ;
match_expression    = "match", "(", expression, ")", match_block ;

match_block         = "{", { NEWLINE }, match_arm,
                      { statement_separator, match_arm },
                      [ statement_separator ], { NEWLINE }, "}" ;

match_arm           = "case", pattern, [ "if", expression ],
                      "=>", ( expression | block ) ;

pattern             = alternative_pattern ;
alternative_pattern = primary_pattern, { "or", primary_pattern } ;

primary_pattern     = "_"
                    | literal
                    | IDENT
                    | IDENT, "(", [ pattern_list ], ")"
                    | "(", pattern_list, [ "," ], ")"
                    | "[", [ pattern_list ], [ "," ], "]"
                    | "{", [ map_pattern_fields ], [ "," ], "}"
                    | range_pattern ;

pattern_list        = pattern, { ",", pattern }, [ "," ] ;
map_pattern_fields  = map_pattern_field,
                      { ",", map_pattern_field } ;
map_pattern_field   = IDENT, ":", pattern ;
range_pattern       = range_bound, ( "..=" | "..<" ), range_bound ;
range_bound         = literal | IDENT ;
~~~

Pattern rules:

- The subject is evaluated once.
- Arms are checked in source order.
- Guards run only after pattern success and must be pure in the first v2 slice.
- Alternative patterns must bind the same identifiers with compatible types.
- The compiler checks exhaustiveness for closed enum/variant types.
- Open or dynamic values require a final wildcard arm.
- A match expression requires every reachable arm to produce a compatible value.
- An unreachable arm is a diagnostic.

## 6. Expression grammar

~~~ebnf
expression          = pipeline ;

pipeline            = option_fallback, { "::", option_fallback } ;
option_fallback     = disjunction, [ "??", option_fallback ] ;
disjunction         = conjunction, { "or", conjunction } ;
conjunction         = comparison, { "and", comparison } ;
comparison          = range_expression,
                      [ comparison_operator, range_expression ] ;
comparison_operator = "==" | "!=" | "<" | "<=" | ">" | ">=" ;

range_expression    = concatenation,
                      [ ( "..=" | "..<" ), concatenation ] ;
concatenation       = sum, { "++", sum } ;
sum                 = product, { ( "+" | "-" ), product } ;
product             = exponent, { ( "*" | "/" | "//" | "%" ), exponent } ;
exponent            = unary, [ "**", exponent ] ;
unary               = ( "not" | "-" ), unary | postfix ;

postfix             = primary, { call_suffix | index_suffix
                      | slice_suffix | member_suffix
                      | safe_member_suffix } ;

call_suffix         = "(", [ argument_list ], ")" ;
argument_list       = argument, { ",", argument }, [ "," ] ;
argument            = [ IDENT, ":" ], expression
                    | "...", expression ;

index_suffix        = "[", expression, "]" ;
slice_suffix        = "[", [ expression ],
                      ( "..=" | "..<" ),
                      [ expression ], [ ":", expression ], "]" ;
member_suffix       = ".", IDENT ;
safe_member_suffix  = "?.", IDENT ;

primary             = NUMBER | STRING | FORMAT_STRING
                    | "true" | "false" | "nothing"
                    | IDENT
                    | "(", ")"
                    | "(", expression, ")"
                    | "(", expression, ",",
                      [ argument_list ], ")"
                    | "[", [ aggregate_elements ], "]"
                    | "{", [ map_entries ], "}"
                    | IDENT, record_constructor
                    | lambda_expression
                    | do_expression
                    | match_expression ;

aggregate_elements  = aggregate_element,
                      { ",", aggregate_element }, [ "," ] ;
aggregate_element   = expression | "...", expression ;

map_entries         = map_entry, { ",", map_entry }, [ "," ] ;
map_entry           = IDENT, ":", expression
                    | STRING, ":", expression
                    | "...", expression ;

record_constructor  = "{", [ record_fields ], "}" ;
record_fields       = record_field, { ",", record_field }, [ "," ] ;
record_field        = IDENT, ":", expression
                    | "...", expression ;

lambda_expression   = "craft", "(", [ parameter_list ], ")",
                      "=>", expression ;

do_expression       = "do", block ;

literal             = NUMBER | STRING | "true" | "false" | "nothing" ;
assignment_target   = IDENT, { member_target_suffix | index_target_suffix } ;
member_target_suffix = ".", IDENT ;
index_target_suffix  = "[", expression, "]" ;
type_expression     = qualified_name, [ "<", type_list, ">" ],
                      [ "?" ]
                    | "&", [ "vary" ], type_expression
                    | "[", type_expression, "]"
                    | "(", [ type_list ], ")", [ "->", type_expression ] ;
type_list           = type_expression, { ",", type_expression }, [ "," ] ;
qualified_name      = IDENT, { ".", IDENT } ;
~~~

The production for tuple expressions is intentionally distinct from grouping: a comma is the tuple marker. Thus (x) is grouping, (x,) is a one-item tuple and () is Unit.

## 7. Delimiter semantics

### Round parentheses

- Function call: operation(arguments).
- Grouping: (expression).
- Unit: ().
- Tuple: (first, second) or (single,).
- Lambda parameters: craft (parameters) => expression.
- Named arguments: name: expression is legal only in a call argument list.
- Newlines and trailing commas are allowed inside multi-line calls and tuples.

### Square brackets

- List: [first, second].
- Spread list: [first, ...other].
- Index: collection[index].
- Slice: collection[start..<end], collection[..<end], collection[start..], collection[start..=end:step].
- A slice's inclusive/exclusive boundary is explicit; step must be positive in the initial profile.
- Indexing is bounds-checked. Slices are values or views according to their declared type; the syntax does not silently borrow storage.

### Curly braces

- Statement block: when condition { statements }.
- Map literal: {"name": value}.
- Record constructor: Size { width: 10 }.
- Block expression: do { ... yield value }.
- Match body: match (value) { case pattern => expression }.
- Context determines the production. The parser must never guess after semantic analysis or reinterpret a consumed block as an aggregate.

### Attributes

- @[inline, cold] function annotations are metadata.
- Attributes must be registered, target-checked and schema-validated.
- They cannot grant runtime capabilities, suppress safety checks or silently alter memory ownership.
- Unknown attributes are errors in strict mode and structured warnings only in editor recovery mode.

## 8. Operator precedence

Higher numbers bind more tightly.

| Level | Operators | Associativity |
|---:|---|---|
| 1 | :: | left |
| 2 | ?? | right |
| 3 | or | left |
| 4 | and | left |
| 5 | == != < <= > >= | one comparison only |
| 6 | ..= ..< | non-associative |
| 7 | ++ | left |
| 8 | + - | left |
| 9 | * / // % | left |
| 10 | ** | right |
| 11 | prefix not - | prefix; preserve current v1 binding |
| 12 | call, index, slice, member, safe member | postfix |

The comparison level is non-chainable. Write (a < b) and (b < c) explicitly. The :: pipeline passes its left value as the first argument to the right-hand stage. Every stage is evaluated once, left-to-right. It does not acquire effects or mutate the source unless the called operation declares that behavior.

## 9. Semantic and runtime rules

1. **Deterministic evaluation.** Expressions and aggregate elements evaluate left-to-right exactly once unless a construct explicitly defines lazy evaluation.
2. **No hidden effects.** File, network, process, device, native loading and privileged operations require explicit capability-bearing APIs.
3. **Resource bounds.** Parser depth, AST node count, call argument count, aggregate size, range iteration and formatted output are bounded.
4. **Scope.** Blocks create lexical scopes. Closures capture bindings lexically. Mutable captures require an ownership/borrow contract.
5. **Cleanup.** with, defer and scope lower into explicit cleanup edges that cover normal and non-local exits.
6. **Errors.** recover handles only language-level recoverable errors. finally/defer cleanup errors attach as causes without replacing the primary failure.
7. **Types.** Tuples retain arity; records retain field identity; maps retain key/value types; ranges retain endpoint mode and step.
8. **Options.** ?? accepts Option only; it does not swallow Result errors or exceptions.
9. **Transactions.** transaction requires a typed store contract; it cannot claim general atomicity for arbitrary host effects.
10. **Backend parity.** A feature is implemented only when the reference frontend, canonical AST/IR verifier and every advertised execution backend pass the same conformance fixtures.

## 10. Canonical AST and IR node inventory

Every node carries a stable kind, source span and typed payload. The proposed AST node set includes:

| Area | Node kinds |
|---|---|
| Program | Program, ModuleHeader, Import, Export |
| Bindings | Make, Vary, Change, Destructure |
| Functions | Craft, Lambda, Parameter, GenericParameter, EffectClause |
| Types | TypeAlias, Struct, Enum, Variant, Trait, Impl, Field |
| Expressions | Literal, Name, Unary, Binary, Call, NamedArgument, Pipeline |
| Aggregates | Unit, Tuple, List, Spread, Map, MapEntry, RecordConstruct, RecordField |
| Access | Index, Slice, Member, SafeMember |
| Control | When, Each, LoopWhile, Match, MatchArm, Guard, Break, Continue |
| Lifetime | With, Defer, Scope, CleanupEdge |
| Error | Attempt, Recover, Finally, Raise |
| Transactions | TransactionBegin, TransactionCommit, TransactionRollback |
| Metadata | Attribute, AttributeArgument |
| Strings | FormatString, FormatText, Interpolation |

Canonical IR must preserve evaluation order, source spans, binding identities, type information, effect summaries, ownership/lifetime facts, cleanup edges and error causes. Syntax sugar may lower into these nodes but must not erase observable behavior.

## 11. Formatter and tooling contract

- Formatter emits one canonical spacing and multiline policy.
- It preserves tuple commas, map/record distinctions and explicit slice endpoint operators.
- LSP completion distinguishes reserved words from executable productions in the selected profile.
- Hover displays canonical token, aliases, type/effect contract and implementation status.
- Diagnostics identify the source span, primary problem, cause, short fix and profile-specific support state.
- Syntax highlighting consumes the same token metadata as the parser.
- Debugger stepping and source maps preserve the source form through lowering.
- Localized aliases resolve only through a versioned exact alias table; formatter emits the canonical profile spelling unless explicitly configured otherwise.

## 12. Migration and implementation sequence

### Phase A — specification and lexer

- Freeze token ids, longest-match order, source spans and diagnostics.
- Add profile selection and keep v1 as the default for existing projects.
- Generate positive/negative lexer fixtures.

### Phase B — expression and aggregate parser

- Add tuples, Unit, named arguments, member access, safe access and option fallback.
- Add explicit range/slice forms and spread.
- Add maps, records, do expressions and lambda expressions.
- Add a versioned AST exchange format and formatter round-trip tests.

### Phase C — control and lifetime

- Add exhaustive match, guard and break.
- Add with/defer/scope cleanup lowering.
- Add attempt/recover/finally and failure-injection tests.
- Add transaction syntax only after a concrete Transaction implementation exists.

### Phase D — semantic and backend parity

- Add typed AST, canonical IR nodes and verifier rules.
- Add VM execution and reference-runtime parity.
- Add native C17 support only for features with complete ABI, cleanup and error semantics.
- Align self-hosted frontend, LSP, formatter, DAP and documentation.
- Promote a construct from proposed to implemented only with CI evidence.

## 13. Conformance examples

### A neat configuration

~~~reaper
make config := {
    "theme": "noir",
    "accent": "yellow",
    "scale": 1.0,
}

make screen := Size {
    width: 1440,
    height: 900,
}

make display_name := config["theme"]?.upper() ?? "DEFAULT"
emit f"Theme: {display_name}; screen: {screen.width}x{screen.height}"
~~~

### Small functional flow

~~~reaper
craft normalize(value) {
    yield value :: trim() :: lower()
}

make names := [" Mora ", " Cockos ", " Kavun "]
make clean := names
    :: map(craft (name) => normalize(name))
    :: keep(craft (name) => name != "")
    :: sorted()

emit clean
~~~

### Exhaustive status mapping

~~~reaper
make message := match (status) {
    case Ready => "ready"
    case Busy if retries < 3 => "try again"
    case Busy => "busy"
    case Failed(reason) => f"failed: {reason}"
}
~~~

### Explicit resource lifetime

~~~reaper
with (open_file(path, ReadOnly) as file) {
    make contents := file :: read_all()
    emit contents
}
~~~

### Recovery with guaranteed cleanup

~~~reaper
attempt {
    make parsed := parse_number(source)
    emit parsed
}
recover (problem) {
    emit f"invalid number: {problem}"
}
finally {
    emit "parse completed"
}
~~~

## 14. Non-goals and honesty boundary

- No automatic synonym-to-keyword conversion.
- No arbitrary operator overloading without a type/trait contract.
- No hidden allocation, I/O, process spawning, device access or network calls.
- No general macro/text substitution system in the core grammar.
- No implicit string-to-list, integer-to-pointer or Option-to-Result conversion.
- No claim that a grammar document, token catalogue or syntax highlighter makes a feature executable.
- No v1 grammar mutation through a v2-only proposal.
