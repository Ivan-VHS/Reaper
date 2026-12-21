# Reaper Studio Dimension Constructors v1

**Schema:** `reaper.studio-dimension-constructor.v1`  
**Executable Reaper source:** `frameworks/studio_dimension_constructors.rpr`  
**Application integration:** `applications/studio_experience`  
**C17 geometry primitives:** `include/reaper/ui_extent.h`, `src/ui_extent.c`  
**Conformance:** `tests/studio_dimension_constructors_conformance.rpr` and `tests/test_studio_dimension_constructors.py`  
**Maturity:** semantic blueprint constructors and deterministic geometry primitives; native drawing, input delivery and window effects remain host responsibilities.

## Purpose and ownership

The twenty names in this module are treated as one coherent dimension-oriented interface architecture, not twenty competing UI runtimes. Each constructor turns explicit inputs into a validated, accessible component blueprint. A blueprint records its stable ID, component kind, accessible name, normalized values, declared constraints, policy state and required host capability.

Reaper owns the semantic component contracts, numeric normalization, responsive decisions, focus order, scope/capability preflight, and evidence-friendly policy outputs. Native toolkits own pixel rendering, physical input, layout measurement, scrollbars, animation scheduling, platform accessibility-tree publication, and actual action dispatch. A `policy_ready` result means the descriptor passed Reaper validation; it does not mean a widget was drawn or an action executed.

The module has no ambient filesystem, network, clock, process, sensor, GPU, clipboard, or device access. Measurements are passed in explicitly. Unknown or invalid bounds fail closed. Extension constructors never load or execute extension code.

## Shared blueprint contract

Every successful constructor returns:

`["OK", [schema, id, component, accessible_name, values, constraints, policy_state, host_requirement]]`

The schema is `reaper.studio-dimension-constructor.v1`, version 1. `policy_state` is `policy_ready`. The `host_requirement` identifies the adapter that must be present before rendering or interaction. Invalid descriptors return `["ERR", message]` (ordinary string value `"ERR"`); no partially valid component is returned.

All component IDs and accessible names are non-empty. Numeric inputs are finite and bounded before use. Collection sizes and IDs are bounded and duplicate IDs are rejected where identity matters. The constructors are pure: they do not render, persist, dispatch, animate, or mutate a host surface.

## The twenty constructors

| # | Constructor | Contract responsibility | Key invariants |
|---:|---|---|---|
| 1 | `range_user_interface_constructor` | Bounded numeric range control | Ordered bounds, positive step, value clamped to the declared domain, keyboard and accessible value requirements |
| 2 | `extent_graphical_interface_creator` | Two-dimensional component extent | Preferred width/height clamped to explicit minimum and maximum values; aspect-ratio preservation is opt-in |
| 3 | `stretch_visual_interface_developer` | Flex grow/shrink/basis policy | Factors are bounded; intrinsic measurement remains host-owned |
| 4 | `duration_human_computer_interface_maker` | Interaction timing | Reduced motion sets nonessential duration to zero; eco visuals cap retained motion at 80 ms |
| 5 | `interval_interaction_layer_architect` | Ordered interval selector | Finite endpoints, start no greater than end, positive step |
| 6 | `scope_control_panel_assembler` | Capability-scoped action panel | Each action names the capability it needs; missing grants disable it; construction never runs actions |
| 7 | `reach_dashboard_generator` | Reachable dashboard entries | Stable IDs and accessible labels; only enabled actions receive keyboard focus order |
| 8 | `breadth_frontend_designer` | Responsive frontend selection | Reuses Studio breakpoints: narrow at 820 px and below, medium 821–1280 px, wide above 1280 px |
| 9 | `width_presentation_layer_fabricator` | Width constraints and overflow | Minimum/preferred/maximum are reconciled; insufficient space is reported instead of silently clipping |
| 10 | `distance_visual_framework_producer` | Logical spacing under density scaling | Bounded density factor and deterministic resolved distance |
| 11 | `expanse_interaction_system_manufacturer` | Viewport/content extent | Horizontal and vertical overflow are independent; host owns scrolling |
| 12 | `length_display_interface_engineer` | Bounded content presentation | Visible capacity and explicit ellipsis/scroll/wrap policy; source payload is not copied into the descriptor |
| 13 | `coverage_operating_interface_craftsman` | Determinate progress | Completion is derived only from supplied completed/total counters; total must be positive |
| 14 | `spread_navigation_system_implementer` | Responsive row-major navigation grid | Bounded item count, minimum width, gap and available width; wrap policy is explicit |
| 15 | `scale_command_interface_formulator` | Bounded zoom command | Current scale and requested delta resolve inside declared minimum/maximum scale |
| 16 | `amplitude_interface_layer_configurator` | Normalized visual emphasis | Intensity is bounded to [0,1] and mapped semantically, not to an arbitrary color |
| 17 | `sweep_user_experience_layer_composer` | Progress sweep policy | Explicit progress and duration; reduced motion removes animation duration |
| 18 | `expansion_visual_environment_constructor` | Disclosure/expansion state | Expanded/collapsed extents are ordered; the host owns visibility and keyboard toggle |
| 19 | `traverse_interaction_framework_integrator` | Focus traversal order | Stable unique focusable IDs; initial focus must be present in the ordered list |
| 20 | `extension_application_interface_system_architect` | Extension surface and action manifest | Requested capabilities must all be granted; each action must be within the declared grant set; host registration remains pending |

## C17 geometry and interaction primitives

The C17 leaf module `reaper_ui_extent` implements reusable calculations that should not be reimplemented independently by native adapters:

- resolving a preferred dimension within declared minimum/maximum bounds while preserving the minimum and leaving overflow handling explicit;
- clamping and snapping a numeric range to a positive step;
- applying a bounded scale factor;
- comparing viewport and content extents independently on each axis;
- testing a point against a half-open rectangle;
- testing interval overlap with explicit touching-edge semantics;
- resolving reduced-motion and eco-motion duration budgets;
- choosing the shared 820/1280 responsive breakpoint;
- producing a deterministic row-major grid plan and reporting actual horizontal overflow.

The API rejects NaN, infinity, contradictory ranges, unsupported boolean flags, invalid pointers, and out-of-domain values. Output parameters are written only on success. The library does not depend on a windowing toolkit.

## Integration with Studio

`applications/studio_experience/domain.rpr` exposes the constructor catalogue, count, report and validity check alongside the existing nine-region Studio shell, six product profiles, semantic view model and 25 adaptive interaction contracts. `contract_valid()` includes the new dimension-constructor contract. The native desktop renderer remains a separate host adapter and consumes the semantic view model rather than being replaced by a second renderer.

## Accessibility and execution rules

- Every control blueprint carries an accessible name.
- Focus order is deterministic; disabled dashboard items are not tab stops.
- Responsive decisions retain access to the primary pane and inspector rather than clipping essential operations.
- Progress is determinate only when measured counters are supplied.
- Reduced motion takes precedence over expressive motion; eco motion is capped at 80 ms.
- Scope and extension actions require exact capabilities. A visual affordance cannot confer authority.
- The module cannot trigger an operation while constructing a blueprint. Host dispatch requires a separate, verified capability check and any required confirmation.
- Native host gaps must remain labelled as unavailable or adapter-required. No synthetic “rendered”, “connected”, “complete”, or “success” state is introduced.

## Verification

The Reaper conformance fixture covers all twenty constructors, successful normalization, invalid and contradictory bounds, capability denials, disabled focus entries, exact responsive thresholds, scroll overflow, reduced-motion behavior, progress edge cases, grid wrapping, focus reachability and extension least privilege. The C17 test covers finite-number validation, interval and rectangle boundaries, responsive thresholds, range snapping, motion limits and both wrapped and non-wrapped grid overflow.