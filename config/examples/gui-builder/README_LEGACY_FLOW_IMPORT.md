# Import legacy Reaper UI Builder projects

The Reaper GUI Builder accepts the legacy data-only `flow ... -> Window` sources through a compatibility importer.

1. Extract the supplied UI Builder archive into a writable directory.
2. Open Reaper RGUI Studio and choose **Import Flow**, or run:

   ```sh
   python -m reaper ui-import-flow path/to/extracted-pack --check
   python -m reaper ui-import-flow path/to/extracted-pack
   ```

3. The importer creates a `.rgui.json` project for each supported `.rpr` file without changing the source.
4. Open the generated project in RGUI Studio, edit the native design tree, then use the existing C17 export/build actions.

The original HTML stand pages are reference material, not executable application code. Imported callback names remain inert metadata until a future, separately tested native event binding explicitly maps them to Reaper's allowlisted actions.
