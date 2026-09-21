# Repository Layout

## `spec/`

Independent machine-readable descriptions of primitive encodings, framing,
segment types, edition profiles, and clarifications. It must not contain copied
NATO publications.

## `python/`, `cpp/`, and `java/`

Language implementations and tests. Public APIs should remain idiomatic while
sharing semantic behavior.

## `test-data/`

Only lawfully redistributable data with provenance. Sensitive or uncertain data
belongs outside the repository. Placeholder directories must be labeled.

## `tools/`

Repository validation, inventory, generation, comparison, and maintenance tools.

## `docs/`

Human-readable architecture, policy, process, and technical documentation.

## `adr/`

Immutable architecture decision records. Supersede old decisions with new ADRs
rather than rewriting history.

## `.github/`

CI, issue templates, pull-request templates, and hosted project configuration.
