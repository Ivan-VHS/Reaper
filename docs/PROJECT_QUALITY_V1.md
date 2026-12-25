# Project quality and identity contract v1

Status: implemented as a C17 core API and as an executable Reaper-language policy example. The C API's native test target is native-project-quality.

The contract keeps six dimensions independent:

- **Specialization:** explicit, unique scope IDs and explicit exclusion IDs; overlap is invalid.
- **Tactfulness:** audience, tone, urgency, required consent and explicit uncertainty.
- **Formula technicality:** unit, precision, rounding, finite absolute/relative tolerances and deterministic behavior. Exact-integer comparisons require zero tolerances and values within the safe binary64 integer range. The double-based comparator rejects binary32 values that are not exactly representable as float and deliberately refuses decimal128 comparison; a decimal128 contract needs a decimal-native comparator.
- **Naming:** canonical name, lowercase ASCII kebab slug, and a registry check for duplicate slugs. Internal uniqueness is not a trademark search.
- **Marketing:** each factual claim has a unique ID, statement and its own non-empty evidence-reference list.
- **Recognition:** unmeasured and measured are distinct states. A measured value requires source, positive sample count, positive observation window and a finite rate in [0, 1].

The native C API is declared in include/reaper/project_quality.h and implemented in src/project_quality.c. The source-language example and conformance assertions are in examples/project_quality_v1.rpr; CI checks and executes that file.

The 20 aliases on each axis are lexical discovery labels. They are not additional claims and are not asserted to be strict mathematical synonyms. The profile is a contract and does not, by itself, prove an implementation feature or market outcome.
