# Reaper Studio UI Workbench Gallery v1

**Owner:** Reaper  
**Pack:** examples/ui-workbenches/ui-workbenches-pack.tar.gz  
**Loader:** reaper/ui_workbench_catalog.py  
**Host integration:** ReaperUIBuilder in reaper/ui_builder.py  
**Schema:** reaper.ui-workbench-catalog.v1 → reaper.studio-ui.v1

## Purpose

The gallery brings the fifteen supplied UI builder concepts into Reaper Studio's existing AST-backed UI Builder. It does not introduce a parallel .ui.rpr grammar, renderer or runtime. The pack preserves each screen as ordinary Reaper source with one canonical make ui declaration and a small manifest mapping stable IDs to the original uploaded archives.

The gallery includes Audio Deck, Fighter HUD, Duck Desktop Shell, Duck Mobile UI, CPU Bench, Math Graph, Driver Hub, Repo Sync, Mixer Strip, Pad Matrix, Sprite Atlas, Optical Stage, Film Board, Lyric Grid and Debug Console.

## Workflow

1. Open a Reaper source file in Reaper Studio.
2. Open UI/UX Builder with Ctrl+Shift+B.
3. Choose “Открыть галерею шаблонов” and select one of the fifteen workbenches.
4. Confirm replacement. The gallery updates only the current top-level make ui declaration; other Reaper source remains in the editor buffer.
5. Continue editing the component tree or inspector, then save from the main editor with Ctrl+S.

A source file without a UI declaration receives one. A source file with one existing UI declaration has only that AST range replaced. Duplicate declarations and malformed source are rejected by the existing model.

## Safety and capability boundary

The loader reads the tar.gz pack in memory and never extracts archive members to disk. It rejects duplicate names, absolute or traversal paths, non-file members, oversized archives and templates, duplicate IDs, invalid UTF-8, malformed manifests, unreferenced files and invalid UI designs. Every .rpr template is parsed and validated by the existing reaper.studio-ui.v1 model before it is shown in the gallery.

The fifteen templates are editable interface designs, not finished application backends. Their buttons, inputs, checkboxes and sliders are design-time components; they do not perform audio, OS, hardware, GitHub, media, benchmark, compiler or debugger operations. Real actions require explicit host bindings and separately verified domain services. The existing preview remains a Tk canvas approximation, not a production native renderer.

## Verification

Run:

    python -m unittest tests.test_ui_builder tests.test_ui_workbench_catalog -v
    python -m reaper.ui_workbench_catalog --check

These checks validate source ingestion and design-model round trips. They do not qualify Windows native rendering, GPU composition, platform accessibility or host-side action execution.
