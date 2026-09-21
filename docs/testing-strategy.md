# Testing Strategy

## Test layers

1. **Primitive unit tests:** boundaries, overflow, truncation, sign, rounding,
   reserved values, and malformed text.
2. **Structure tests:** packet and segment boundaries, declared sizes, ordering,
   and unknown-segment preservation.
3. **Golden tests:** compare decoded public samples with authoritative or
   public-release reference CSV data.
4. **Round-trip tests:** decode/encode equality where canonicalization does not
   intentionally change representation.
5. **Cross-language tests:** compare normalized JSON or equivalent semantic output.
6. **Negative tests:** malformed lengths, impossible masks, invalid enums,
   allocation attacks, and trailing/truncated data.
7. **Property and fuzz tests:** invariants and parser robustness.

## Floating-point comparison

Tolerance must derive from the field's quantization interval and transformation,
not a generic epsilon. Raw-value comparison is preferred where practical.

## Coverage expectations

New encodings require minimum, maximum, zero, representative values, reserved
values, encode/decode round trips, and malformed inputs. New clarification
records should identify tests proving the selected resolution.
