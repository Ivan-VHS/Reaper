# Studio Shell Component Catalog v1

Reaper owns the declarative application policy and shared UI vocabulary. The target application repository owns its profile and the domain algorithms behind each panel. Native hosts own window creation, input capture, process launch, file dialogs and operating-system services.

## Shared component families

The catalog groups desktop navigation, window surfaces, file workspaces, system controls, system observability, editorial controls, Studio workbench surfaces and adaptive presentation. Product profiles choose only the groups they need; they do not inherit every operating-system component.

## Layout and materials

The visual baseline uses the IVHS Triad 22 token set: near-black structure, white reading surfaces and signal-yellow action emphasis. Glass is an optional bounded material with a solid high-contrast fallback. Reduced motion wins over decorative animation; text scaling and visible focus are always available.

The native UI extent library now exposes `reaper_ui_split_plan`. It clamps an inspector/sidebar width to its declared bounds while preserving the minimum content width. Narrow layouts can collapse the panel; infeasible or non-finite dimensions fail without modifying output values.

## Host and security boundary

Reaper source returns validated descriptors and decisions. It does not create operating-system windows, execute arbitrary shell commands, install drivers or perform power actions. The host maps an approved decision to an existing service under a capability and confirmation contract.

## Delivery horizon

1. Shared component catalog and Studio profile — implemented in this change.
2. Bounded native split geometry and regression cases — implemented in this change.
3. DAK desktop profile and host layout contract — implemented in the DAK integration change.
4. Bind shared tokens to local app themes without replacing product-owned palettes.
5. Add host adapters for window geometry and focus.
6. Add real command/shortcut registration and localized labels.
7. Bind file-manager profile to the existing file-workbench safety layer.
8. Bind settings, devices and process panels to existing read-only or capability-gated services.
9. Add screenshot-backed accessibility and responsive-layout checks for each native host.
10. Run cross-repository conformance and platform smoke tests before promoting the profiles from contract status to shipped UI behavior.

Stages 4–10 remain follow-up work unless their existing host integration and tests provide evidence. This catalog does not claim those integrations already exist.
