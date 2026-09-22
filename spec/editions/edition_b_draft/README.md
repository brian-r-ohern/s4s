# Edition B draft

- Wire/version identifier: `draft-dependent`
- Current status: Documentation/profile skeleton only; unstable and non-promulgated.

## Implemented

- Common packet and segment framing where verified by the profile.
- Shared primitive encoding definitions.
- C++ semantic decoding for Job Definition, HRR, Maritime Mode, and Packet
  Security, including named existence-mask mappings documented in
  `../../edition_b_draft/semantic_segments.yaml`.

## Not yet implemented

- Complete typed packet header.
- Complete Mission, Dwell, Target Report, and other segment payload codecs.
- Complete edition-specific validation and conversion rules.

## Source policy

Normative publications are not stored here. Record non-redistributive locators,
independently authored format facts, and clarification IDs only.

## Open questions

Track unresolved matters in `spec/clarifications/clarifications.yaml` or separate
records under `spec/clarifications/`.
