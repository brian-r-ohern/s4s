# Contributing

Thank you for helping build a reliable, multi-language STANAG 4607 toolkit.

## Before contributing

By submitting a contribution, you agree that it is licensed under Apache
License 2.0 and that you have the right to submit it. Do not submit employer,
government, customer, or third-party material without authorization.

Never commit classified, controlled, proprietary, export-restricted, or
redistribution-restricted data. NATO publications must not be copied into the
repository.

## Preferred workflow

1. Open or reference an issue describing the change.
2. Identify affected editions and normative or evidentiary basis.
3. Update `spec/` before duplicating format facts in language code.
4. Implement consistent behavior in applicable languages.
5. Add tests, including malformed and boundary cases.
6. Update documentation, support matrices, and changelog entries.
7. Submit a focused pull request.

## Pull-request requirements

A pull request should state:

- the problem and intended behavior;
- affected editions, segments, and fields;
- the source of the interpretation: publication, erratum, public sample,
  or clarification ID;
- compatibility and conversion impact;
- tests added or changed;
- whether unknown data remains losslessly preservable.

All CI jobs must pass. Maintainers may require cross-language parity before
merging a public API or wire-format change.

## Specification changes

Follow [docs/specification-style-guide.md](docs/specification-style-guide.md).
Do not silently resolve ambiguity in YAML. Create a clarification record under
`spec/clarifications/` and reference its ID.

## Code standards

Follow [docs/coding-standards.md](docs/coding-standards.md). New public APIs
need documentation and tests. Avoid unrelated formatting or generated-file
changes in a functional pull request.

## Commit messages

Use a concise imperative subject, optionally prefixed by an area:

```text
python: reject truncated 24-bit integers
spec: add Edition 2 dwell-mask dependency
 docs: explain Edition A sample status
```

## Review

At least one maintainer approval is required. Changes to licensing,
governance, public APIs, canonical models, edition identity, or specification
semantics require heightened review and normally an ADR.
