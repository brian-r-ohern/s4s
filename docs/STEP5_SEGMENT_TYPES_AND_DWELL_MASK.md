# Step 5 — Segment registry and Dwell existence mask

This increment records the complete common Segment Type registry and the full
64-bit Dwell Segment existence-mask layout as independently authored,
machine-readable specification data.

## Segment types

`spec/common/segment_types.yaml` records all named common wire values:
1–13, 101, and 102. Unknown values are not rejected; framing code continues to
preserve the original wire value and bytes. Whether a named value is defined,
reserved, deprecated, or extension-controlled remains an edition-profile
decision.

## Dwell existence mask

`spec/common/dwell_existence_mask.yaml` records:

- an eight-byte, big-endian mask;
- named bits 63 through 16 in wire order;
- Dwell fields D2 through D31;
- Target Report fields D32.1 through D32.18; and
- the low sixteen spare bits, which are required to be zero.

The field identifiers are specification field numbers, not bit positions.
Dwell-scope fields occur once. Target-report-scope fields describe the layout
repeated for each target report.

This step records structure only. Edition-specific dependency validation and
payload decoding remain separate work so that uncertain rules are not silently
promoted into common behavior.

## Evidence and review status

The mapping is checked structurally by `tools/check_spec_inventory.py`. Public
sample files provide examples of populated masks, but sample observation alone
does not establish every semantic or dependency rule.
