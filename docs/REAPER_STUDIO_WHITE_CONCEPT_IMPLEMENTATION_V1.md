# Reaper Studio — White Concept Workbench v1

**Status:** implemented in the native Tk host; awaiting platform screenshot qualification  
**Default for a first-time Studio install:** white / cobalt  
**Alternate skin:** Reaper Mora black / signal-yellow  
**Primary source:** .rpr

## Visual direction

The default Studio window follows the light concept from the 2027 Reaper Studio exploration: paper-white editor surface, cool gray workbench frame, cobalt-blue primary actions, clear file metadata, restrained borders and rounded visual grouping without decorative grids. It is a native desktop IDE, not a rendered mockup.

The existing 16:9 launch geometry remains in force. Layout dimensions are logical UI pixels and all controls continue to use vector/native Tk drawing, so the interface is not tied to a particular screenshot resolution. The source editor and diagnostic text remain opaque for legibility.

## Implemented workbench

- Application header: Reaper Studio 2027 identity, RPR label, Duck product label and command navigation for Code, Check, Run, Debug and the existing embedded-build workflow.
- Command deck: New, Open, Folder, Save, UI Builder, Plugins, Embedded build, Check, Debug and Breakpoint actions wired to existing application methods. The main Run action uses the existing focusable, keyboard-operable HardwareButton material control.
- Activity rail: Files, Search, Plugins, Build and Settings route to existing actions.
- Project explorer: Existing bounded project-tree traversal, folder selection and source-file opening remain intact. Empty state tells the user to open a project instead of inventing a sample tree.
- Editor: Opaque white source surface, dedicated line-number gutter, RPR syntax palette, file tab, UTF-8/LF indicator, zoom shortcuts, current-line debugger highlight and active breakpoint markers.
- Completion: The editor buffer is synchronized to the existing LanguageService. A transient suggestion window displays ranked identifiers and their actual language-service kinds; Enter accepts, arrows move, Escape closes. The detail pane identifies the result kind and does not fabricate signatures or documentation.
- Debugger inspector: Variables, call stack and active breakpoint list are separate tabs. Continue, Step and Stop invoke the existing runtime debugger. A paused source line is highlighted and the editor scrolls to it.
- Output drawer: Terminal output and Problems/Diagnostics are separated into bottom tabs. Existing output and diagnostic handlers remain the data source.
- Status strip: Current operation status, RPR/encoding labels and cursor position remain visible.

## Theme behavior

The app-specific studio_visual profile keeps the new cobalt light treatment local to Reaper Studio and does not recolor other tools that use the shared theme service. A new install resolves to Light; an existing saved theme remains authoritative. The alternate Mora skin keeps its black background, signal-yellow accent and dark editor treatment.

## Capability boundaries

This is a visual and interaction integration. It does not add a Git client, an AI agent, a multi-document semantic workspace, language-server signature help or native GPU glass refraction. Controls shown in the command deck are connected to existing methods; the completion detail card reports the language service's actual symbol kind rather than claiming documentation that the service does not provide.

A native Windows screenshot and cross-platform interactive check are still required for visual sign-off. The source change alone is not a claim that an 8K capture or pixel-perfect platform rendering has been verified.

## Focused verification

Recommended verification commands: python -m unittest tests.test_studio_visual_profile -v; python -m unittest discover -s tests -v; python -m compileall -q reaper tests reaper_desktop.py


## Ranked white / cobalt palette v2

The supplied source contains **500 six-color palettes**. Their semantic roles were ranked for a white workbench, cobalt primary action, deep neutral ink, pale blue surface, cool-blue secondary accent and muted slate. The leading single candidate is **palette 30** (score 5.769); the selected blend cohort is **30, 491, 435, 449, 46, 74, 451, 406, 68 and 465**.

The Reaper source module `studio/reaper_studio_white_cobalt_v1.rpr` stores the selected source RGB triplets, validates their shape and computes an equal-weight blend in **linear sRGB**. The native C17 visual-shell leaf exposes the same bounded blend primitive. The resulting role colors are:

| Role | Linear-sRGB blend |
|---|---|
| Canvas | `#FFFFFF` |
| Cobalt | `#0F4AB5` |
| Deep ink | `#10131B` |
| Pale surface | `#E3E8F4` |
| Blue detail | `#3798E5` |
| Muted blue | `#6B7789` |

The raw muted blend is too weak for normal-sized text on the Studio canvas, so the renderer token is deliberately deepened to **`#5D6B80`** (4.95:1 against `#F2F5FA`). The primary action uses a darker blue highlight/base pair so white button labels retain at least 4.5:1 contrast. Error, warning, success and information colors remain separate semantic roles rather than becoming brand accents.

The native header mark now uses the blue detail token instead of a warm gold beak. The shared `ui_theme.PALETTES`, Mora styling and other products are unchanged. The native Windows screenshot and cross-platform interactive check remain required for visual sign-off.
