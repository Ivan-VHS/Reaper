# Copyright and source-provenance audit — Reaper

**Audit date:** 2026-12-18  
**Scope:** current `main` tree at PR creation; 2,861 tracked paths.  
**Root license:** Apache-2.0 (root LICENSE).

## Result

No obvious copied third-party source tree, vendor directory, or externally hosted image/audio payload was found in the tracked-path inventory.

## Reviewed provenance
- `pyproject.toml` declares the Reaper package as Apache-2.0 and names `Ivan-VHS` as author.
- The CMake source graph builds project source modules; the tree inventory did not expose a `vendor/`, `third_party/` or `upstream/` source folder.
- Cross-repository reuse of Reaper by Pytyliki and DAK is internally attributed in the receiving repositories; this does not make Reaper an external source.

## Risk and limits

Build tooling such as setuptools and workflow actions are external dependencies, not copied source. Their exact versions, license compatibility, and transitive dependency inventories are outside this repository-tree copyright pass.

This is a current-tree path and document review, not a legal opinion, trademark clearance, exhaustive source-similarity scan, binary/media rights review, or audit of every historical branch and commit. Where provenance is unknown, confirm it with the author/rightsholder; do not infer infringement from a filename or license difference.

## Maintainer checklist

- Keep third-party notices adjacent to copied components.
- Preserve upstream copyright and license texts where a permitted component is retained.
- Do not change the root project license to cover material whose rights have not been verified.
- Re-run the dependency license/SBOM review when package manifests or vendored sources change.
