# Test Data Known Issues

The public test corpus is valuable interoperability evidence, but it is not assumed to be perfectly conformant. A successful decode and standards conformance are separate outcomes.

## Known BCS/padding defects

Some fixed-width character fields in the samples use NUL (`0x00`) padding where the applicable BCS character rules require space padding. Observed examples include platform configuration, originator ID, recipient ID, and platform ID (for example, a logical `Test Data` value followed by NUL).

Readers should be tolerant where packet/segment boundaries remain trustworthy: retain the raw bytes, recover the useful logical value when possible, and report the nonconformance separately. Writers should emit compliant space padding.

## CSV semantics

The CSV exports are independent semantic references, not lossless wire representations. In particular:

- absent optional target fields can appear as numeric zero in CSV;
- navigation-derived values may not be identical to the corresponding instantaneous Dwell field;
- longitudes may be represented in either 0..360 or -180..180 form;
- displayed floating-point values are rounded.

The semantic comparison tool therefore compares fields only when the binary existence mask says the field is present and uses documented tolerances for rounded engineering-unit values.

## Geometry is not automatically a conformance error

A Dwell center or footprint may extend beyond a Job Definition boundary as a legitimate consequence of sensor resource management. Such geometry must not be rejected merely because it appears unintuitive. Unless a normative rule says otherwise, this belongs in optional diagnostics rather than conformance validation.

## Decoder recovery policy

The project follows the rule **strict about boundaries, tolerant about field content**:

1. A malformed field should be reported while decoding continues when field/segment boundaries remain known.
2. A malformed segment body with a trustworthy declared segment size may be preserved raw and skipped.
3. If a segment cannot be navigated safely but the packet boundary is trustworthy, decoding resumes at the next packet.
4. Heuristic scanning for a plausible replacement packet boundary is not the default because payload bytes can resemble headers.

The intended public API will distinguish parse/decode status, normative conformance findings, and optional diagnostic observations.

## BCS padding in public samples

Several public-release legacy samples use NUL bytes where fixed-width BCS fields
should be padded with BCS spaces (0x20), including observed Platform ID and related
identification/configuration fields. v0.9 treats this as recoverable content: values are
decoded, raw bytes are retained, and the Python packet model records a warning rather
than rejecting an otherwise structurally navigable packet.
