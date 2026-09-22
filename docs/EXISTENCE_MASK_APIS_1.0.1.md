# Named existence-mask APIs

## Status

This document describes the additive C++ API introduced in S4S Toolkit V1.0.1.
The API replaces application-facing bit-position arithmetic with field names
while preserving the integer masks used by the V1.0 data models and wire
codecs.

Include `stanag4607/existence_masks.hpp`. The following namespaces provide a
`Mask` type, one constant per represented field, aggregate masks, and
`contains`, `with`, and `without` helpers:

| Segment | Mask field | Namespace | Width |
| --- | --- | --- | --- |
| Dwell | D1 | `stanag4607::dwell_mask` | 64 bits |
| Job Definition | J1 | `stanag4607::job_definition_mask` | 32 bits |
| HRR | H1 | `stanag4607::hrr_mask` | 40 serialized bits in `uint64_t` |
| Maritime Mode | MM1 | `stanag4607::maritime_mode_mask` | 32 bits |

Only Dwell currently has a public writer. Job Definition has a reviewed
internal Edition B rewrite path; Job Definition, HRR, and Maritime Mode remain
decode-only public models.

The field identifier is part of each constant. Examples include
`d32_10_target_classification`, `j17_position_uncertainty_along_track`,
`h25_magnitude_bytes`, and `mm22_3_notch_half_width`.

## Constructing a mask

```cpp
#include "stanag4607/existence_masks.hpp"

using namespace stanag4607;

auto mask = dwell_mask::d2_revisit_index |
            dwell_mask::d3_dwell_index |
            dwell_mask::d4_last_dwell_of_revisit |
            dwell_mask::d5_target_report_count |
            dwell_mask::d32_1_mti_report_index |
            dwell_mask::d32_10_target_classification;

mask = dwell_mask::with(mask, dwell_mask::d32_18_target_radar_cross_section);
if (dwell_mask::contains(mask, dwell_mask::d32_10_target_classification)) {
  // Every Target Report in this Dwell carries D32.10.
}
mask = dwell_mask::without(mask, dwell_mask::d32_18_target_radar_cross_section);
```

Assign the result to `DwellSegment::existence_mask`. The selected D32.x fields
apply uniformly to every Target Report in that Dwell. They do not select a
field for only one report.

The same rule applies to the HRR H34.x scatterer controls and the Maritime Mode
MM22.x clutter-detection controls. For Maritime Mode,
`complete_clutter_detection_record` combines all four supported MM22.x fields.

The decode-only masks are constructed and inspected in exactly the same way:

```cpp
auto job_fields = job_definition_mask::mandatory_fields |
                  job_definition_mask::j17_position_uncertainty_along_track;

auto hrr_fields = hrr_mask::h25_magnitude_bytes |
                  hrr_mask::h26_phase_bytes |
                  hrr_mask::h34_1_magnitude |
                  hrr_mask::h34_2_phase;

auto maritime_fields = maritime_mode_mask::mm2_revisit_index |
                        maritime_mode_mask::mm3_dwell_index |
                        maritime_mode_mask::complete_clutter_detection_record;
```

These examples show mask composition only; they do not add public Job
Definition, HRR, or Maritime Mode encoders.

## Job Definition mapping

J1 is transmitted high-order byte first. Its most-significant bit represents
J2, and subsequent represented fields descend through J29:

| Fields | Numeric mask bits | API aggregate |
| --- | --- | --- |
| J2–J16 | 31–17 | `job_definition_mask::mandatory_fields` |
| J17–J29 | 16–4 | `job_definition_mask::optional_fields` |
| unused | 3–0 | `job_definition_mask::spare_bits` |

In strict decoding, any set spare bit is rejected. The names `mandatory_fields`
and `optional_fields` describe the field classification; they do not by
themselves validate the complete semantic content of a Job Definition.

## Reserved bits and extensions

The `spare_bits` constants identify bits that must be zero for the supported
standard profile. Strict decoders reject them. Applications must not assign a
new meaning to a spare bit to create a private extension.

A registered extension should be represented by a separately named extension
API and edition/profile rule after its allocation and wire behavior are known.
Adding such support must not silently change the meaning of these standard
constants.

HRR has separate `spare_bits_legacy` and `spare_bits_edition_b` constants
because H32 and H33 occupy Edition-B-only mask positions. Use the aggregate
corresponding to the packet's framing family.

The Edition B existence-mask figure mislabels the controls in numeric bits
9–4. The segment and scatter-record field tables establish the implemented
mapping: H34.1–H34.4 use bits 9–6, and H32–H33 use bits 5–4. This resolution is
recorded as `CLAR-HRR-MASK-FIELD-REFERENCES`.

## Compatibility

The API is additive. Existing raw integer masks remain accepted, and the
constants have the same unsigned integer types used by the existing models.
The decoder, writer, rewrite, validation, and raw-dump paths use the same named
definitions, preventing separate internal bit tables from drifting apart.

The complete Dwell inventory is in
`../spec/common/dwell_existence_mask.yaml`. The complete Job Definition, HRR,
and Maritime Mode inventories are in
`../spec/edition_b_draft/semantic_segments.yaml`.
