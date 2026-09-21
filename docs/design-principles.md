# Design Principles

1. Put wire-format facts in `spec/` before language implementations.
2. Keep edition identity and provenance attached to decoded data.
3. Preserve unknown bytes, fields, and segments whenever possible.
4. Fail explicitly on truncation and impossible sizes.
5. Separate strict normative validation from tolerant inspection.
6. Use encoding-derived tolerances rather than arbitrary floating-point tolerances.
7. Make lossy conversion visible and machine-readable.
8. Keep public APIs small, typed, and documented.
9. Prefer dependencies only when they materially improve correctness or maintenance.
10. Require tests for boundaries, reserved values, malformed inputs, and round trips.
