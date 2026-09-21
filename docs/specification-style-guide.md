# Specification Style Guide

## General rules

- Use lowercase snake_case identifiers.
- Express byte lengths and bit widths as integers.
- State byte order explicitly; do not rely on project defaults in field records.
- Separate wire representation, semantic unit, scale, valid range, and reserved values.
- Record edition introduction, change, and removal explicitly.
- Reference clarification IDs for non-obvious interpretations.

## Field example

```yaml
id: example_field
wire_type: unsigned_integer
bits: 16
byte_order: big
unit: metres
scale: 0.5
valid_raw: [0, 65534]
reserved:
  65535: unavailable
presence:
  kind: conditional
  condition: example_mask.bit_3
source:
  edition: edition3
  locator: "section/field locator"
```

## Edition overlays

Prefer a common definition plus an explicit overlay only when identity is
verified. Do not use inheritance to conceal changed scale, width, signedness,
reserved value, mask meaning, or condition.

## Reviewability

Keep one logical concept per file where practical. Order fields by wire order.
Avoid anchors or advanced YAML features that make generated diffs difficult to
review.
