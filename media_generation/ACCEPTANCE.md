# Media contract acceptance — Reaper

- [ ] All modality requests validate against the versioned profile.
- [ ] Provider-specific parameters remain inside adapters, not semantic core types.
- [ ] Inputs and outputs carry stable IDs, exact prompts, provider/model provenance and timestamps.
- [ ] Retries are bounded and do not duplicate receipts or silently repeat billable requests.
- [ ] Manifest validation rejects path traversal and hash mismatches.
- [ ] GIF/video continuity, audio integrity and image correctness receive technical and human review.
- [ ] API credentials are never emitted in diagnostics, logs or artifacts.
