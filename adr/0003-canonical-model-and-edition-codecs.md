# ADR-0003: Use a canonical model with edition-specific codecs

- Status: accepted
- Date: 2026-07-23

## Context

Editions share concepts but differ in fields, masks, scaling, and semantics.
Flattening them risks silent data loss; completely separate models make
conversion and common tooling difficult.

## Decision

Use edition-specific wire codecs mapped to a canonical semantic model that
retains provenance, unknown data, and conversion-loss information.

## Consequences

Conversion becomes explicit and testable. The canonical model must not erase
edition-specific distinctions. Some edition-only details may require extension
or raw-preservation containers.
