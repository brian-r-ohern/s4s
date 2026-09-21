# Standards inventory — Step 1

Status values used below:

- **verified** — checked against a supplied promulgated publication.
- **sample-verified** — observed in supplied public-release sample data.
- **provisional** — expected but not yet fully transcribed and independently checked.
- **pending** — source or test evidence is not yet available.

## Edition coverage

| Profile | Publication available during development | Sample data | Current inventory status |
|---|---:|---:|---|
| Edition 1 | Yes | Precision Targeting and Situation Awareness | Framing and declared semantic segments implemented; Dwell/Target semantics independently sample-verified |
| Edition 2 as published | Yes | Precision Targeting and Situation Awareness | Framing and declared semantic segments implemented; Dwell/Target semantics independently sample-verified |
| Edition 2 with published errata | Yes | No distinct corrected vector identified | Errata overlay pending |
| Edition 3 | Yes | Precision Targeting + RCS and Situation Awareness | Framing and declared semantic segments implemented; Dwell/Target semantics independently sample-verified |
| Edition A (project alias: Edition 4) | Yes | Precision Targeting + RCS and Situation Awareness | Framing and declared semantic segments implemented; Dwell/Target semantics independently sample-verified |
| Edition B draft | Not part of public repository | Synthetic fixture only | Draft framing and declared semantic segments implementation-tested; no independent public binary corpus |

## Common packet framing

The currently reviewed promulgated editions define a 32-byte Packet Header and a 5-byte Segment Header. Integer fields are transmitted in network/big-endian byte order.

### Packet Header

| ID | Field | Bytes | Form | Offset | Status |
|---|---|---:|---|---:|---|
| P1 | Version ID | 2 | Alphanumeric | 0 | verified |
| P2 | Packet Size | 4 | I32 | 2 | verified |
| P3 | Nationality | 2 | Alphanumeric | 6 | verified |
| P4 | Packet/File Classification | 1 | E8 | 8 | verified; terminology differs by edition |
| P5 | Security Classification System | 2 | Alphanumeric | 9 | verified |
| P6 | Security Code | 2 | Flag field | 11 | verified |
| P7 | Exercise Indicator | 1 | E8 | 13 | verified |
| P8 | Platform ID | 10 | Alphanumeric | 14 | verified |
| P9 | Mission ID | 4 | I32 | 24 | verified |
| P10 | Job ID | 4 | I32 | 28 | verified |

### Segment Header

| ID | Field | Bytes | Form | Offset | Status |
|---|---|---:|---|---:|---|
| S1 | Segment Type | 1 | E8 | 0 | verified |
| S2 | Segment Size | 4 | I32 | 1 | verified |

Segment Size includes both the 5-byte Segment Header and the segment body.

## Segment type registry

The complete common named registry reviewed for the supported promulgated profiles is recorded below and in `spec/common/segment_types.yaml`. Individual edition overlays must mark each value as defined, reserved, deprecated, or extension-controlled. Unlisted values are preserved as unknown.

| Value | Segment |
|---:|---|
| 1 | Mission |
| 2 | Dwell |
| 3 | HRR |
| 4 | Range-Doppler |
| 5 | Job Definition |
| 6 | Free Text |
| 7 | Low Reflectivity Index |
| 8 | Group |
| 9 | Attached Target |
| 10 | Test and Status |
| 11 | System-Specific |
| 12 | Processing History |
| 13 | Platform Location |
| 101 | Job Request |
| 102 | Job Acknowledge |

## Dwell existence-mask registry

The complete common 64-bit mapping is recorded in `spec/common/dwell_existence_mask.yaml`. Named fields occupy bits 63 through 16 in wire order: D2 through D31 are Dwell fields and D32.1 through D32.18 are per-target-report fields. Bits 15 through 0 are spare and recorded as zero-required. Cross-field dependency validation remains pending edition-by-edition review.

## Known edition-sensitive items already identified

- The Version ID is a two-character value and must be interpreted by an edition profile rather than numerically.
- Edition 1 uses “File” terminology for some packet security fields; later editions use “Packet”. The binary framing is unchanged.
- NATO nationality/security digraph guidance changes between early and later editions (for example, `NA` versus `XN`). These are semantic profile rules, not framing changes.
- Edition 2 errata will be represented as an overlay so that “as published” and “with errata” behavior can both be tested.
- Edition A is referred to internally as `edition_a`; `edition4` is retained only as a migration alias for existing package folders.

## Remaining evidence scope

The V1 limitations requiring further evidence are the separately selectable
Edition 2 Errata Sheet 2 overlay, full edition-specific conditional/mandatory
Dwell-mask dependency validation, and independent Edition B binary reference
data. These are explicit support limitations, not unrecorded V1 completion
claims.
