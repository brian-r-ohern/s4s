# Project Philosophy

## Correctness over convenience

A convenient result that silently misinterprets the wire format is worse than a
clear unsupported-feature error. Tolerant inspection may recover data, but it
must report departures from strict interpretation.

## Published authority and explicit evidence

Applicable promulgated standards and errata are authoritative. Public-release
samples, implementation guides, operational experience, and expert explanation
provide evidence. The project labels the basis of every non-obvious decision.

## Version awareness is fundamental

Editions are not flattened into an imagined universal format. Shared concepts
may use a canonical representation, but codecs retain edition-specific rules,
provenance, and limitations.

## Preserve what is not understood

Unknown segments and fields should survive read/write or conversion operations
whenever technically possible. Preservation must not be confused with
validation or semantic understanding.

## One project, three idiomatic languages

Python, C++, and Java should produce equivalent semantics and diagnostics while
remaining natural to their ecosystems. Lowest-common-denominator APIs are not
required; observable behavior is.

## Tests are executable evidence

Tests encode expected behavior, boundaries, known errata, and clarification
outcomes. Golden data, synthetic vectors, malformed inputs, and property/fuzz
tests collectively support confidence.

## Traceability over folklore

Important behavior must be traceable to a publication location, erratum, sample,
clarification record, or ADR. Comments such as "all implementations do this"
are not sufficient evidence by themselves.

## Documentation is a deliverable

Architecture, APIs, limitations, support status, and conversion loss must be
understandable without reading implementation internals.

## Open adoption without forced disclosure

Apache 2.0 allows use in open and proprietary systems while giving users an
explicit patent grant from contributors. Broad use is compatible with a strong,
transparent contribution process.

## No implied endorsement

Compatibility claims are project claims. They do not imply NATO certification,
endorsement, or official custodial authority.

## Strict about boundaries, tolerant about field content

Real sensor data can be useful and structurally navigable without being perfectly conformant. Readers should decode everything that can be decoded safely, preserve raw evidence, attach issues to questionable fields or segments, and continue to the next trustworthy boundary. A standards violation such as illegal BCS padding is not, by itself, a reason to discard an otherwise readable packet.

Decoding, conformance validation, and diagnostic analysis are separate concerns. An unusual operational condition is not a conformance failure unless a normative requirement makes it one.
