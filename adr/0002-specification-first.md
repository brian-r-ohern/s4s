# ADR-0002: Adopt a specification-first architecture

- Status: accepted
- Date: 2026-07-23

## Context

Three language implementations and multiple protocol editions create a high
risk of duplicated, inconsistent field definitions.

## Decision

Maintain independently authored machine-readable format definitions in `spec/`
as the implementation source of truth, while treating official publications and
errata as external normative authorities.

## Consequences

Wire-format changes begin in `spec/`. Code generation may be introduced where
it improves consistency. Specification review becomes part of code review.
