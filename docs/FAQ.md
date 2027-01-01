# Reaper — FAQ

## What file extension should I use?
Use `.rpr` for canonical Reaper source. The Ukrainian KA source profile uses `.ka` and maps to the same canonical language semantics.

## What does `::` mean?
It composes transformations in an explicit order. See the language examples and semantic-core documentation for the supported forms.

## Should I check before running a program?
Yes. Use `python -m reaper --check FILE.rpr` to parse and analyze without executing the source.

## Is the Python runtime the reference implementation?
Yes. It is the behavioral reference for the supported language slice. Backend parity must be established by conformance tests, not assumed.

## Does the native C17 compiler support every Reaper feature?
No. The native compiler is a checked, limited subset. A program accepted by the reference runtime may not be supported by the native backend.

## Does Reaper Studio imply full LSP/DAP or native parity?
No. IDE, LSP, DAP, and backend capabilities are tracked separately. Consult the feature matrix and IDE guide.

## How do I run the main verification?
Run `make verify-all` from the repository root and inspect the reported targets. A successful build proves only the targets and cases actually exercised.
