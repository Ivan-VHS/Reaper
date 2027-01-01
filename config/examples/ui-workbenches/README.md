# Reaper UI Workbenches

The ui-workbenches-pack.tar.gz package contains fifteen canonical Reaper .rpr designs plus manifest.json. Reaper Studio exposes them through the UI Builder's “Открыть галерею шаблонов” command.

The archive is read in memory; its members are never extracted. Each selected template is validated by reaper.studio-ui.v1 and copied into the current editor buffer as make ui := {...}. Save the surrounding .rpr file from the main editor.

The screens are design-time layouts. Their visible controls are not connected to domain operations or host actions.
