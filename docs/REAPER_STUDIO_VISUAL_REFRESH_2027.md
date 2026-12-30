# Reaper Studio 2027 — Native Visual Refresh

Status: implementation update for the existing desktop IDE.

## Visual direction

- Reaper product identity: Solar Punch yellow (#FFE600) used as a restrained action/focus signal against black, graphite and chalk.
- Neo-Industrial structure: opaque surfaces, clean dividers, aligned panels and an 8 px spacing rhythm.
- Typography: system UI for navigation and Cascadia Code / platform monospace for source and file context.
- No neon glow, glass blur, fake terminal decoration or perpetual status animation.
- Main IDE and Native Workbench retain a 16:9 desktop frame; the workbench can be resized by the native window manager while preserving the preferred ratio where supported.

## Implemented in this refresh

- reaper/ui_theme.py: adds the Reaper-branded reaper2027 dark palette, migrates the old Reaper Studio mora preference to the current product skin, and exposes shared header/context/status styles.
- reaper/desktop.py: replaces the crowded action row with grouped file and run/debug actions, a primary Run action, command-palette access and a theme switch. Existing less-frequent commands remain available from their menus and command palette.
- reaper/studio_native.py: gives the native analysis workbench a 16:9 frame, a visible project/file identity header and a consistent action hierarchy.
- tests/test_ui_theme.py: checks the new palette and its text contrast contract.

## Runtime truth and boundaries

The editor, canonical parser/type checker, AST inspection, source-flow projection, existing debugger and export helpers remain the source of behavior. The UI layer does not add a second parser or runtime.

The uploaded Cortex / Studio / Studio Pro .rpr samples are treated as visual references. Their component, Window and SplitPane declarations are not wired into the current native desktop runtime. AI architecture agents, live GPU/cluster telemetry, multi-editor execution, cloud synchronization and other mockup-only features are not presented as working services.

## Verification

Run the targeted tests:

    python -m pytest tests/test_ui_theme.py tests/test_desktop_ergonomics.py tests/test_studio_native.py -q

The full repository suite and Windows desktop package checks remain CI qualification gates. This document does not claim an 8K renderer or native executable build; the 16:9 target is a window-layout contract, not a pixel-resolution guarantee.
