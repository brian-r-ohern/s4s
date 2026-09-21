# Versioning

The project uses Semantic Versioning: `MAJOR.MINOR.PATCH`.

## Pre-V1 history

- `MINOR` may add features or make documented breaking API/specification changes.
- `PATCH` fixes defects without intentionally breaking supported APIs.
- Release notes must identify migration impact.

## At and after 1.0

- `MAJOR` indicates incompatible public API or declared behavior changes.
- `MINOR` adds backward-compatible functionality.
- `PATCH` provides backward-compatible fixes.

The detailed stable-surface, deprecation, output-schema, wire-correction, draft-profile, parity, and runtime-dependency rules are in `API_COMPATIBILITY_1.0.md`.

Protocol edition identifiers are independent of software versions. "Edition 3"
does not imply toolkit version 3, and toolkit v0.3.0 does not imply full support
for any particular standard edition.
