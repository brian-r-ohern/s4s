# Semantic coverage — v0.10.2

> Historical milestone. The current V1 support claim is defined in
> `../SUPPORTED_EDITIONS.md`.

Packet/segment framing and raw-byte preservation are broader than semantic decoding. A check mark below means the payload is decoded into typed fields; **raw** means the segment is identified, bounded, and retained but its payload is not yet fully interpreted.

| Segment | Ed 1 | Ed 2 | Ed 3 | Ed A | Ed B V1 draft | Python | C++20 | Java 17 |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| Packet Header | ✓ | ✓ | ✓ | ✓ | ✓ | ✓ | ✓ | ✓ |
| Mission | raw | raw | raw | raw | raw | — | — | — |
| Dwell | ✓ | ✓ | ✓ | ✓ | ✓ | ✓ | ✓ | ✓ |
| Target Report | ✓ | ✓ | ✓ | ✓ | ✓ | ✓ | ✓ | ✓ |
| HRR | raw | raw | raw | raw | ✓ | ✓* | ✓* | ✓* |
| Maritime Mode | n/a | n/a | n/a | n/a | ✓ | ✓ | ✓ | ✓ |
| Job Definition | ✓ | ✓ | ✓ | ✓ | ✓ | ✓ | ✓ | ✓ |
| Packet Security | n/a | n/a | n/a | n/a | ✓ | ✓ | ✓ | ✓ |

`*` HRR semantic decoding currently applies to the Edition B draft layout. Earlier-edition HRR is safely framed and raw-preserved.

Other recognized legacy segments such as Free Text, Test/Status, Processing History, Platform Location, Job Request/Acknowledge, and legacy edition-specific/reserved segment types are not yet all represented by complete typed semantic models. Their packet/segment boundaries and raw bytes are retained when structurally trustworthy.

## Decoder behavior

- Structural truncation is fatal for the current segment because continuing inside an untrustworthy boundary would invent field alignment.
- Unsupported enumerations are retained numerically where practical.
- Raw bytes are retained with semantic objects.
- Packet Security text is UTF-8. Python and Java explicitly report/reject malformed UTF-8 according to strictness; C++ retains the bytes/string representation without claiming XML or marking-policy validation.
- Semantic decoding does not imply standards conformance. Cross-field normative rules belong to the validator layer.
- Legacy amendment/minor IDs such as `21` dispatch by edition family (`1x` through `4x`) rather than requiring an exact version whitelist.

## Remaining semantic work

The largest remaining coverage items before a claim of broad full-segment semantic support are:

1. Mission Segment typed payloads, including legacy reference date and Edition B's reduced Mission layout.
2. Legacy Edition 1–A HRR layouts.
3. Free Text, Test/Status, Processing History, Platform Location, Job Request, and Job Acknowledge typed payloads.
4. Any registered extensions selected for first-class support.

Edition B support remains based on the 7 Aug 2026 draft and is isolated behind version-aware framing/semantic dispatch so final-publication adjustments can be incorporated without changing legacy behavior.
