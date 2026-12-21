# Reaper IDE — Product and First-Release Target

## Product objective

Reaper is an integrated development environment for the Reaper language—not only a language specification, compiler repository, or collection of developer services. The first usable release must let a developer open a project, edit `.rpr` source, receive source-aware diagnostics, run the verified language subset, inspect output, and understand exactly which compiler/runtime capabilities are supported.

## First-release user journey

1. Install or unpack a platform-qualified build.
2. Open or create a Reaper project.
3. Edit source with syntax-aware highlighting and diagnostics.
4. Run the selected, conformance-backed subset with visible command, status, output, and errors.
5. Navigate project files and build/test results without leaving the IDE.
6. Export logs and reproducible issue evidence.

## Delivery scope

- Desktop IDE shell with project/file navigation, editor, diagnostics, terminal/output and build/test panels.
- Explicit capability matrix tied to Semantic Core and conformance tests; unavailable stages must be disabled or clearly labelled.
- Reproducible installer/package, version and commit provenance, update/repair guidance, crash-safe workspace handling.
- Supported-platform build matrix, keyboard/accessibility basics, clean install and launch smoke tests.

## Release gate

A release is publishable only when clean-environment installation, launch, project-open, edit, diagnostic, supported-run and uninstall/upgrade checks pass on each claimed OS. Native compiler parity, privileged hardware and unimplemented VM stages must not be implied.

## Definition of first release

A user can install Reaper IDE, complete the first journey without maintainer intervention, and obtain a truthful result from the documented language slice.