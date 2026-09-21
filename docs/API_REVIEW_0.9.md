# API review — v0.9

> Historical milestone. The V1 stability contract superseding this pre-release review is `API_COMPATIBILITY_1.0.md`.

The v0.9 review keeps existing primitive and legacy packet APIs source-compatible
where practical while making framing information explicit.

Public packet headers now expose `framing_family`/`framingFamily`, `header_size`/
`headerSize`, Edition-B reference-date components, and `timestamp_ms`/`timestampMs`.
Raw header bytes are variable-length because a packet header is no longer always
32 bytes.

Dwell decoding accepts an edition/version context so identical existence-mask bits
can select edition-specific wire widths. Callers that omit the context retain legacy
behavior for compatibility.

The segment type's wire value remains preserved independently from its name. The
human-readable name is resolved with packet-version context because type 4 and
other values have different meanings across framing families.

These APIs remained pre-stable during the v0.x line. Beginning with V1.0.0,
the public surface and compatibility rules are defined in
`API_COMPATIBILITY_1.0.md`.
