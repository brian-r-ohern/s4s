# Roadmap

The roadmap expresses project intent, not a delivery promise. Historical
details remain in `CHANGELOG.md` and the versioned documents under `docs/`.

## Completed pre-V1 foundation

Releases v0.3 through v0.17 established:

- governance, Apache-2.0 licensing, contribution, security, release, ADR, and clarification policies;
- version-aware packet and segment framing for legacy Editions 1, 2, 3, A and the supplied Edition B draft;
- typed cross-language semantic models, readers, writers, validation, and raw/unknown-content preservation;
- Dwell and Target Report decoding with independent public CSV comparison;
- filtering, metadata editing, legacy conversion, Edition B up-conversion, conservative C++ Edition-B-to-V40 down-conversion, and packetization policy;
- Dwell Existence Mask corpus reporting and validation diagnostics;
- cross-language GeoJSON export for Jobs, NAV, Dwells, and detections; and
- reproducible packaging, parity checks, fuzz smoke testing, and repository publication-exclusion checks.

## V1.0.0 release

V1.0.0 declares the documented APIs, CLI behavior, output schemas, and support
matrix stable under `docs/API_COMPATIBILITY_1.0.md`. The pre-release native
distribution process was qualified on Windows 11, Oracle Linux 8, and macOS
before the mechanical V1.0.0 identity change. Final artifact verification and
tagging are tracked in `docs/V1_RELEASE_CHECKLIST.md` and
`docs/V1_VERIFICATION.md`.

## Explicit V1 limitations

- Edition B behavior is based on the identified draft and remains labeled draft; a later promulgated publication may require a documented profile update.
- The Edition 2 Errata Sheet 2 overlay is inventoried but is not claimed as a separately selectable, fully verified profile.
- GeoJSON is a visualization/export projection, not authoritative sensor coverage modeling.
- Unsupported or extension-controlled segments are preserved when framing permits; V1 does not invent semantic interpretations for them.

## Post-V1 candidates

- Review the promulgated Edition B publication when available and add a distinct final profile without silently changing the draft profile.
- Expand independently sourced write/conversion validation and malformed-input coverage.
- Add only backward-compatible APIs in 1.x; reserve incompatible public API or declared behavior changes for 2.0.
- Evaluate additional GIS output controls, streaming projections, and performance improvements without adding mandatory third-party runtime dependencies.
