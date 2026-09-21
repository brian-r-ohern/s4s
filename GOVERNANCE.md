# Governance

## Purpose

The project is maintained as a vendor-neutral implementation of STANAG 4607.
No maintainer statement constitutes NATO policy, certification, or an official
interpretation.

## Roles

**Contributors** submit issues, documentation, specifications, tests, or code.

**Maintainers** review contributions, protect repository quality, manage
releases, and enforce project policies.

**Release managers** are maintainers assigned to prepare and sign a release.

The current author, maintainer, and contact are identified in `MAINTAINERS.md`.

## Decision process

Routine decisions use lazy consensus: a documented proposal may proceed after
reasonable review and no sustained technical objection. Maintainers seek
agreement through evidence and project principles rather than voting first.

Material decisions require an Architecture Decision Record and explicit
maintainer approval. Examples include:

- license or governance changes;
- public API compatibility policy;
- canonical model changes;
- edition identity and normative interpretation;
- dependency or language-baseline changes;
- removal of supported behavior.

If consensus cannot be reached, maintainers document alternatives and may use a
majority decision. The rationale must be recorded.

## Specification and clarification authority

Published standards and applicable errata are normative. Public samples and
implementation experience are evidence, not substitutes for normative text.
Project clarifications are informative project decisions and must state their
basis and confidence.

A former custodian's explanation is valuable expert evidence but is not labeled
as a new normative NATO ruling unless published through an authorized process.

## Releases

Releases follow `RELEASING.md`, Semantic Versioning, and the support policy.
Release artifacts must exclude NATO publications and unauthorized data.

## Changes to governance

Governance changes require an ADR, a public review period, and explicit approval
from a majority of active maintainers.
