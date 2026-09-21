# Architecture

## Layers

```text
Normative publications (external, not redistributed)
                 |
Independent YAML specification and edition profiles
                 |
Primitive codecs + edition-specific wire codecs
                 |
Canonical object model and validation model
                 |
Python / C++ / Java public APIs
                 |
CLI tools, converters, and integrations
                 |
Shared golden, malformed-input, and cross-language tests
```

## Boundaries

The specification layer describes wire facts and edition deltas. Codecs perform
binary translation. The canonical model represents semantics without erasing
edition provenance. Validators report structural, normative, and policy-level
issues separately. Formatters and applications consume public APIs rather than
reimplementing binary parsing.

## Edition handling

A reader detects or is given a profile. It never assumes that matching field
names imply identical encoding. Edition-specific codecs map wire structures to
canonical objects and preserve raw or unknown content when possible.

## Error model

Errors should include byte offset, packet/segment context, field identity,
edition profile, and cause. Truncation, malformed values, unsupported features,
and normative violations are distinct categories.

## Streaming and memory

Readers should support bounded-memory streaming. Declared lengths are validated
before allocation. Large segment payloads may be exposed as slices or streams
where language APIs permit.

## Cross-language parity

The YAML definition and shared vectors establish expected semantics. Language
implementations may use idiomatic APIs but should agree on decoded values,
validation outcomes, rounding rules, and error categories.
