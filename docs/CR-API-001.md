# CR-API-001 — Named Existence-Mask APIs

**Status:** Proposed  
**Classification:** Public API usability, readability, consistency, and defect prevention  
**Priority:** High — recommended before wider library distribution  
**Target:** First post-V1.0 corrective release or the next release approved for wider distribution  
**Affected implementation:** C++ public API, masked-segment decoders and writers, validation, tests, specification inventories, and documentation

## Summary

Replace unexplained numeric existence-mask bit positions in the C++
implementation with public, named, searchable definitions for every supported
existence-masked segment.

The initial scope includes:

- Dwell (`D1`, 64 bits), controlling D2–D31 and Target Report fields
  D32.1–D32.18;
- Edition B Job Definition (`J1`, 32 bits), controlling the applicable J-fields;
- HRR (`H1`, 40 bits), including edition-dependent fields and scatterer-record
  controls; and
- Maritime Mode (`MM1`, 32 bits), including its repeated clutter-detection
  record controls.

The change shall make it practical for a library user to construct, inspect,
and review a unique combination of standard fields without manually translating
field identifiers into numeric bit positions. The decoder, writer where
available, validator, dump, examples, and tests shall use the same definitions.

This CR does not authorize application-specific meanings for spare or reserved
bits and does not add new segment fields.

## Motivation

V1.0 exposes existence masks as raw integers:

- `DwellSegment::existence_mask` — `std::uint64_t`;
- `JobDefinitionSegment::existence_mask` — optional `std::uint32_t`;
- `HrrSegment::existence_mask` — `std::uint64_t`, carrying a 40-bit value; and
- `MaritimeModeSegment::existence_mask` — `std::uint32_t`.

The primitive API provides `get_bit()` and `set_bit()`, but callers must know
or look up each numeric position. The implementation repeats that pattern in
several places:

```cpp
if (present(mask, 24)) { /* D32.10 */ }
if (bit(mask, 31)) { /* J2 */ }
if (bit(mask, 39)) { /* H2 */ }
if (bit(mask, 25)) { /* MM8 */ }
```

The numeric values do not identify the segment field, and a transposed bit can
silently change the wire layout. The problem is not limited to Dwell. Job
Definition, HRR, and Maritime Mode use the same numeric-bit technique, with
different widths, field identifiers, spare-bit ranges, conditional fields, and
edition overlays.

The mappings are partly visible in specification YAML, raw-dump output, model
member names, and decoder logic. A new integrator must currently correlate
those sources manually. HRR and Maritime Mode are especially difficult to
review because record-level controls and edition-dependent meanings are mixed
with compact numeric bit tests.

This is principally a usability and readability issue, but it creates a defect
risk at a binary interface. It should be corrected before the C++ library is
promoted for wider integration.

## Current masked-segment inventory

| Segment | Mask field | Width | Current C++ capability | Principal concern |
|---|---:|---:|---|---|
| Dwell | D1 | 64 bits | Public decode and encode | D2–D32.18 are implemented with numeric positions; one D32.x selection governs every Target Report |
| Job Definition | J1 | 32 bits | Public decode; internal Edition B rewrite path | Edition B optional fields and bounding-area pairs are controlled by numeric positions |
| HRR | H1 | 40 bits | Public decode | Edition-dependent fields and scatterer controls are expressed as numeric positions |
| Maritime Mode | MM1 | 32 bits | Public decode | MM2–MM22 and repeated clutter records are controlled by numeric positions and grouped conditions |

Packet Security is not in scope because it does not use an existence mask.
Other bit fields, such as processing flags or security-code flags, may benefit
from named constants but are not existence masks and should be handled
separately.

## Objectives

1. Make every supported existence-mask field identifiable by both its formal
   field identifier and a descriptive C++ name.
2. Allow callers to construct and inspect masks without numeric shifts or
   handwritten hexadecimal values.
3. Use shared definitions throughout each segment's decoder, writer where
   available, validation, dump, tests, and examples.
4. Preserve V1.0 wire behavior and source compatibility.
5. Represent segment-specific widths, spare bits, dependencies, record layouts,
   and edition overlays explicitly rather than hiding them behind raw numbers.
6. Make identifiers such as `D32.10`, `J17`, `H25`, and `MM22.3`
   discoverable through ordinary source-code search.
7. Establish a reusable pattern for any future existence-masked segment or
   registered extension.

## Proposed API organization

Add one public header, for example:

```text
cpp/include/stanag4607/existence_masks.hpp
```

Use a separate namespace for each mask family so fields from masks of different
widths cannot be confused in normal code review:

```cpp
namespace stanag4607::dwell_mask { /* D1 */ }
namespace stanag4607::job_definition_mask { /* J1 */ }
namespace stanag4607::hrr_mask { /* H1 */ }
namespace stanag4607::maritime_mode_mask { /* MM1 */ }
```

The preferred representation is a set of typed field-mask values, not raw bit
indices and not preprocessor macros. Public names shall retain the formal field
identifier.

Illustrative definitions:

```cpp
#pragma once

#include <cstdint>

namespace stanag4607::dwell_mask {

using Mask = std::uint64_t;

inline constexpr Mask d2_revisit_index = Mask{1} << 63;
inline constexpr Mask d5_target_report_count = Mask{1} << 60;
inline constexpr Mask d32_10_target_classification = Mask{1} << 24;
inline constexpr Mask d32_11_classification_probability = Mask{1} << 23;
inline constexpr Mask d32_18_radar_cross_section = Mask{1} << 16;

inline constexpr Mask named_fields = 0xffffffffffff0000ULL;
inline constexpr Mask spare_bits = 0x000000000000ffffULL;

[[nodiscard]] constexpr bool contains(Mask mask, Mask field) noexcept {
  return (mask & field) != 0;
}

} // namespace stanag4607::dwell_mask

namespace stanag4607::job_definition_mask {

using Mask = std::uint32_t;

inline constexpr Mask j2_job_id = Mask{1} << 31;
inline constexpr Mask j3_sensor_type = Mask{1} << 30;
// Remaining supported J-fields follow in wire order.

} // namespace stanag4607::job_definition_mask

namespace stanag4607::hrr_mask {

using Mask = std::uint64_t; // Only the low 40 bits are serialized.

inline constexpr Mask h2_revisit_index = Mask{1} << 39;
inline constexpr Mask h25_magnitude_bytes = Mask{1} << 16;
// Remaining supported H-fields and scatterer controls follow.

} // namespace stanag4607::hrr_mask

namespace stanag4607::maritime_mode_mask {

using Mask = std::uint32_t;

inline constexpr Mask mm2_revisit_index = Mask{1} << 31;
inline constexpr Mask mm8_ship_type = Mask{1} << 25;
// Remaining supported MM-fields and record controls follow.

} // namespace stanag4607::maritime_mode_mask
```

The final names and mappings shall be reviewed against the applicable
specification inventories and edition overlays. Illustrative definitions in
this CR are not a substitute for that review.

## Common helper behavior

Each mask family may expose small `constexpr` helpers appropriate to its mask
type:

```cpp
[[nodiscard]] constexpr bool contains(Mask mask, Mask field) noexcept;
[[nodiscard]] constexpr Mask with(Mask mask, Mask field) noexcept;
[[nodiscard]] constexpr Mask without(Mask mask, Mask field) noexcept;
```

Alternatively, generic type-safe helpers may be used if they do not erase the
segment family or permit accidental mixing of Dwell, Job Definition, HRR, and
Maritime Mode definitions.

Do not use `#define` constants. Do not publish ambiguous names such as
`BIT_24`, `FIELD_24`, or `CLASSIFICATION_BIT` that omit the applicable formal
field identifier and segment context.

## Intended caller experience

### Dwell

```cpp
using namespace stanag4607::dwell_mask;

stanag4607::DwellSegment dwell;
dwell.existence_mask =
    d2_revisit_index |
    d3_dwell_index |
    d4_last_dwell_of_revisit |
    d5_target_report_count |
    d32_10_target_classification |
    d32_11_classification_probability;
```

### Edition B Job Definition

```cpp
using namespace stanag4607::job_definition_mask;

const Mask fields =
    j2_job_id |
    j3_sensor_type |
    j4_sensor_model;
```

The examples for HRR and Maritime Mode shall likewise show field selection
without raw shifts or hexadecimal literals. Where the library does not yet
provide a public writer for a decoded segment type, documentation shall not
imply that named masks alone add encoding support.

## Required implementation changes

### 1. Complete inventories

- Record every implemented field-to-mask mapping for D1, J1, H1, and MM1 in a
  reviewable inventory.
- Preserve formal identifiers, descriptive names, numeric mask positions,
  scope, edition applicability, dependencies, and spare/reserved status.
- Reconcile the implementation with the specification YAML and raw dump.
- Resolve any unclassified or inconsistently treated bits before publishing
  their API definitions; do not infer a meaning merely from an unused numeric
  position.

### 2. Central public definitions

- Add named definitions for every supported field controlled by D1, J1, H1,
  and MM1.
- Define segment-specific named-field and spare/reserved masks.
- Represent edition-only fields explicitly.
- Represent repeated-record controls explicitly, including HRR scatterer and
  Maritime clutter-detection fields.
- Retain formal field identifiers in names or immediately adjacent generated
  API documentation.

### 3. Decoders

- Replace literal existence-mask positions in `dwell.cpp` and `segments.cpp`
  with the shared definitions.
- Preserve exact wire order, scaling, widths, optionality, strictness, and
  edition behavior.
- Expand dense masked-segment decoder code into reviewable statements where
  necessary; substituting long constant names into a single compressed line is
  not sufficient.
- Retain strict rejection of bits designated spare or reserved for the
  applicable edition.

### 4. Writers and rewrite paths

- Replace literal existence-mask positions in the public Dwell writer with the
  shared definitions.
- Replace raw masks and numeric assumptions in internal rewrite paths, including
  the Edition B Job Definition rewrite used by filtering/conversion.
- Preserve explicit standard field order. Numeric mask ordering shall not be
  assumed to be serialization order unless the applicable specification and
  tests establish it.
- Do not claim public encoding support for HRR or Maritime Mode unless a
  separately reviewed writer is actually added.

This CR does not require changing the behavior in which the Dwell writer
encodes an existing default when a selected optional member is unset. Whether
writers should reject mask/model inconsistencies or derive masks from populated
fields is a separate behavioral/API decision.

### 5. Validation and dump

- Replace duplicated mandatory-field bit positions in validation with the
  shared definitions.
- Use the segment-specific spare/reserved masks for strict validation.
- Replace raw-dump bit tests with named definitions where the dump interprets
  field presence.
- Continue reporting formal field identifiers to users.
- Add clear diagnostics for mask combinations that violate documented
  dependencies, once those dependencies are within the supported validation
  scope.

### 6. Tests

- Verify every public field definition against its required numeric position.
- Verify mask width and spare/reserved-bit handling separately for D1, J1, H1,
  and MM1.
- Verify edition overlays, particularly fields whose presence or meaning differs
  between legacy editions and Edition B.
- Verify Dwell custom-mask encode/decode round trips.
- Verify that one D32.x selection governs every Target Report in a Dwell.
- Verify Job Definition bounding-area field pairs and mandatory Edition B
  fields.
- Verify HRR width-controlling fields, sparse/dense layouts, edition-only
  packetization fields, and scatterer controls.
- Verify Maritime Mode repeated clutter-detection controls and applicable field
  dependencies.
- Preserve explicit numeric mapping assertions, for example:

```cpp
static_assert(dwell_mask::d32_10_target_classification ==
              (std::uint64_t{1} << 24));
static_assert(job_definition_mask::j2_job_id ==
              (std::uint32_t{1} << 31));
```

- Verify established profile masks and all existing decoded values remain
  unchanged.
- Run the complete C++ test suite and release qualification comparisons to
  demonstrate byte-for-byte compatibility.

### 7. Documentation and examples

- Add one concise mask-construction or mask-inspection example for each masked
  segment family.
- Clearly identify which segment families currently have public writers and
  which are decode-only.
- Explain repeated-record scope: D32.x selections apply to every Target Report,
  HRR record controls apply to every applicable scatterer, and Maritime record
  controls apply to every applicable clutter-detection record.
- Link each example to its complete field inventory.
- Explain that spare or reserved bits cannot be assigned local meanings through
  this API.
- Distinguish an application-selected combination of standard fields from a
  registered or proprietary extension.

## Source-of-truth and consistency

The repository specification inventories remain the human-readable source of
field identities and edition overlays. The public C++ definitions must match
them exactly.

The implementation shall include automated consistency checks. At minimum,
tests shall verify every published definition, combined named-field masks,
spare/reserved masks, and established profile masks. Generating definitions
from the YAML inventories may be considered, but this CR does not require
build-time generation if it would reduce normal build or source-distribution
reliability.

After this CR, masked-segment decoders, writers, validators, dumps, and tests
shall not maintain independent unexplained numeric copies of the same mappings.

## Compatibility

The change is intended to be additive and source compatible:

- Existing `existence_mask` members retain their current integer types.
- Existing `get_bit()` and `set_bit()` functions remain available.
- Existing callers using literal or hexadecimal masks continue to compile.
- No field widths, scaling, order, optionality, dependencies, validation rules,
  or wire encodings change solely because of this refactoring.
- Previously valid files remain valid and decode identically.
- Decode-only segment types remain decode-only unless separately expanded.

Normal ABI review remains required for the selected header and helper design.

## Out of scope

- Assigning meanings to spare or reserved bits.
- Adding fields not defined by supported editions or controlled registered
  extensions.
- Changing standard field or record order.
- Selecting a different D32.x layout for individual Target Reports within one
  Dwell.
- Automatically deriving masks from populated optional members.
- Silently changing writer behavior for selected but unset optional members.
- Adding HRR or Maritime Mode writers solely as part of this naming change.
- Refactoring unrelated flag fields that are not existence masks.

## Risks and mitigations

### Incorrect transcription

**Risk:** A named definition could encode the wrong bit.  
**Mitigation:** Verify every definition against the controlled inventory with
explicit mapping and regression tests.

### Cross-family misuse

**Risk:** A field from one segment family could be ORed into another mask.  
**Mitigation:** Use segment-specific namespaces and consider stronger types if
they can be introduced without unnecessary API complexity.

### Wire-order regression

**Risk:** Refactoring could reorder decoded or encoded fields.  
**Mitigation:** Preserve explicit standard sequences and run existing
byte-for-byte writer and release-gold comparisons.

### Edition-overlay regression

**Risk:** One definition could be treated as universally valid despite an
edition-specific width, meaning, or availability.  
**Mitigation:** Record edition applicability and test legacy and Edition B paths
separately.

### Misinterpretation of repeated layouts

**Risk:** A caller could assume record-level mask fields vary per repeated
record.  
**Mitigation:** Document scope in the public API and include multi-record tests.

### Accidental extension into spare bits

**Risk:** A convenient unused bit could be treated as locally assignable.  
**Mitigation:** Publish spare/reserved masks, retain strict validation, and
document that extensions require separately controlled wire definitions.

## Acceptance criteria

This CR is complete when all of the following are true:

1. A public C++ header exposes named definitions for every supported field in
   D1, J1, H1, and MM1.
2. Every definition is traceable by source search to its formal field identifier
   and descriptive name.
3. Callers can construct or inspect supported masks without numeric shifts or
   handwritten hexadecimal values.
4. Masked-segment decoders, available writers/rewrite paths, validation, and
   raw dump use shared definitions rather than independent numeric positions.
5. Dense affected code is reformatted sufficiently for field order,
   dependencies, and edition conditions to be reviewed directly.
6. Tests verify mappings, widths, spare/reserved bits, edition overlays,
   repeated-record behavior, profile masks, and at least one custom Dwell mask
   round trip.
7. Existing C++ tests pass.
8. Release qualification outputs remain byte-for-byte identical to the accepted
   baseline.
9. Documentation states the current encode/decode capability of each segment
   family and prohibits local meanings for spare/reserved bits.
10. No V1.0 public API is removed or incompatibly changed.

## Release recommendation

The V1.0 implementation is functionally qualified, so this CR does not
invalidate the V1.0 release or its binaries. However, raw numeric mask APIs and
duplicated numeric mappings require unnecessary specification
cross-referencing and permit opaque caller and implementation code at a
high-consequence binary boundary.

Complete this CR before distributing the C++ library broadly as an integration
API. Because the intended change is additive and behavior-preserving, it is
suitable for a corrective V1.0.x release if project versioning policy permits;
otherwise it should be a release gate for V1.1.

