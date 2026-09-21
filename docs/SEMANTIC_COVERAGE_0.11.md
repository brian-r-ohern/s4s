# Semantic coverage — v0.11.0

> Historical milestone. The current V1 support claim is defined in
> `../SUPPORTED_EDITIONS.md`; this document records the v0.11 semantic-completeness review.

v0.11.0 is the semantic-completeness milestone for the standard-defined segment families supported by Editions 1, 2, 3, A, and the supplied Edition B Version 1 draft.

A check mark means the library exposes a typed semantic decoder in Python, C++20, and Java 17. A dash means that segment is not defined for that edition. Reserved/undefined legacy segment values are deliberately not presented as semantic support.

| Segment | Ed1 | Ed2 | Ed3 | EdA | EdB draft |
|---|:---:|:---:|:---:|:---:|:---:|
| Packet Header | ✓ | ✓ | ✓ | ✓ | ✓ |
| Mission | ✓ | ✓ | ✓ | ✓ | ✓ |
| Dwell | ✓ | ✓ | ✓ | ✓ | ✓ |
| Target Report | ✓ | ✓ | ✓ | ✓ | ✓ |
| HRR | ✓ | ✓ | ✓ | ✓ | ✓ |
| Maritime Mode | — | — | — | — | ✓ |
| Job Definition | ✓ | ✓ | ✓ | ✓ | ✓ |
| Free Text | ✓ | ✓ | ✓ | ✓ | ✓ |
| Test/Status | ✓ | ✓ | ✓ | ✓ | ✓ |
| Processing History | ✓ | ✓ | ✓ | ✓ | ✓ |
| Platform Location | ✓ | ✓ | ✓ | ✓ | ✓ |
| Job Request | ✓ | ✓ | ✓ | ✓ | ✓ |
| Job Acknowledge | ✓ | ✓ | ✓ | ✓ | ✓ |
| Packet Security Segment | — | — | — | — | ✓ |

## Notes

- Legacy HRR uses the legacy H6 two-byte target-scatterer count; Edition B draft expands H6 to four bytes and adds the packet-index/total-packets fields.
- Edition B Mission removes the legacy Mission reference-date fields because reference date/time is carried in the packet header.
- Edition B Test/Status and Platform Location have optional time fields; the decoders use the segment payload length to distinguish the defined forms while preserving raw bytes.
- Fixed-width BCS fields are decoded tolerantly: known sample NUL padding is normalized for the logical string while raw segment bytes remain available.
- Range-Doppler, LRI, Group, Attached Target, and System-Specific legacy values are reserved/undefined in the reviewed promulgated material and therefore remain framed/preserved rather than being assigned invented semantic models.
