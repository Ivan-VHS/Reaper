# Veg Ecological Core v1

**Status:** Reaper reference-runtime module with a C17 fixed-point support library. Native AOT parity and host integration are not claimed.

## Purpose

Veg Ecological Core is one cohesive domain module for ecological cultivation, horticulture and fresh-produce reporting. The alternate phrases supplied for this work are conceptual aliases for this single core, not twenty independent APIs.

Import it from a Reaper program:

\`\`\`rpr
import "../stdlib/veg_ecological_core.rpr" as veg

make yield := veg["veg_yield_kg_ha"](1200, 2)
make water := veg["veg_water_footprint_l_kg"](300, 200, 100)
emit yield
emit water
\`\`\`

Most functions return a map with ok=true on success or ok=false plus a stable error string when inputs are invalid. The traceability predicate returns a boolean. Inputs are caller-supplied; no sensor, agronomic database, weather feed, certification service or external inventory is consulted.

## Exported operations

| Function | Purpose | Units / contract |
|---|---|---|
| veg_yield_kg_ha | Harvest yield normalized by cultivated area | kg/ha |
| veg_water_footprint_l_kg | Blue + green water intensity, reported separately | L/kg; grey-water accounting is separate |
| veg_irrigation_efficiency_bps | Beneficial irrigation / applied irrigation | basis points; floored |
| veg_nutrient_balance_kg_ha | Applied minus removed N, P and K | kg nutrient/ha; may be negative |
| veg_fertilizer_intensity_kg_ha | Fertilizer product mass per hectare | kg product/ha; composition not inferred |
| veg_soil_organic_matter_delta_pp | Change in soil organic matter concentration | percentage points, not relative percent |
| veg_crop_rotation_allowed | Rotation policy gate | Caller supplies previous and restricted plant-family lists |
| veg_cover_crop_biomass_kg_ha | Cover-crop biomass per sampled hectare | kg/ha |
| veg_compost_recovery_bps | Compost dry-matter output / input | basis points; same dry-matter basis |
| veg_residue_recovery_bps | Recovered residue / total residue | basis points |
| veg_harvest_loss_bps | Lost or rejected mass / harvested mass | basis points |
| veg_packaging_intensity_g_kg | Packaging mass per produce mass | g/kg |
| veg_transport_emissions_kgco2e | Transport activity multiplied by supplied factor | kgCO2e from tonne-km |
| veg_energy_intensity_kwh_kg | Energy input per produce mass | kWh/kg |
| veg_activity_emissions_kgco2e | Sum of activity quantities multiplied by supplied factors | kgCO2e |
| veg_water_reuse_bps | Reused water / total supplied water | basis points |
| veg_local_sourcing_bps | Local produce mass / total produce mass | basis points; local boundary caller-defined |
| veg_traceability_lot_valid | Required-field check for a produce lot | lot_id, crop, origin and harvest_date; no authenticity claim |
| veg_sustainability_score_bps | Weighted mean of caller-defined metric scores | 0–10000 basis points; not a certification |
| veg_build_environmental_report | Draft report for a farm and period | Always uncertified and evidence-required |

## Numeric and evidence policy

- Mass, area, water, energy, transport activity and emissions factors must be finite, non-negative numbers. Denominators must be positive.
- The core does not silently clamp impossible ratios: beneficial water, compost output, recovered residues, harvest loss, reused water and local produce cannot exceed their stated totals.
- Ratio functions return integer basis points rounded down in the Reaper module. The C17 ratio primitive uses integer-only arithmetic and rounds half upward; callers must select the policy deliberately.
- Soil organic matter delta is an absolute difference in percentage points. It is not a claim about sequestration or long-term soil health.
- Nutrient balance is applied minus removed mass, not a fertilizer recommendation.
- Emissions factors, transport boundaries, local sourcing boundaries, crop-family exclusions and metric weights are caller-provided. No authoritative defaults are embedded.
- Environmental reports have draft status, are uncertified and require evidence. A score is not proof of carbon neutrality, organic status, regenerative practice or regulatory compliance.
- Lot validation checks required non-empty text fields only. It does not authenticate provenance, validate a calendar date or establish chain-of-custody evidence.

## Native C17 numeric support

The public header and C source expose bounded deterministic helpers:

- reaper_veg_ratio_bps: ratio in [0, 1] with half-up rounding, without overflowing numerator times 10000.
- reaper_veg_weighted_score_bps: weighted mean of 0–10000 scores with explicit input, count and overflow errors.
- Functions perform no heap allocation, global-state mutation, I/O or floating-point arithmetic. Valid output pointers are initialized to zero on failure.

This library is a tested native primitive for embedders. It is not wired to the Reaper Python service or native AOT compiler and does not imply .rpr native backend parity.

## Verification

\`\`\`sh
python -m unittest tests.test_veg_ecological_core -v
python -m reaper tests/veg_ecological_core.rpr
cmake -S . -B build -DREAPER_BUILD_TESTS=ON
cmake --build build --parallel
ctest --test-dir build --output-on-failure
\`\`\`

The Reaper source fixture covers positive, negative, boundary and aggregation cases. Native tests cover ratio boundaries, null arguments, out-of-range values, zero denominators, weighted results and overflow.
