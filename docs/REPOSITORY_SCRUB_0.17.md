# Repository, licensing, and publication-content scrub — v0.17.0

## Scope

The v0.17.0 source tree was reviewed for current-document consistency,
licensing metadata, generated debris, formal NATO publications, and excessive
normative copied text. The review covered source code, tests, build files,
packaging metadata, project documentation, ADRs, machine-readable
implementation descriptions, GitHub configuration, and test-data inventory.

## Licensing result

Apache License 2.0 is the sole project license. The canonical terms remain in
the root `LICENSE`, and `NOTICE` states the independent-implementation and NATO
publication boundaries. Apache-2.0 is now explicit in Python package metadata,
Java Maven metadata and JAR resources, CMake installation rules,
`CITATION.cff`, contribution policy, ADR-0001, and SPDX identifiers throughout
source/build/specification files. No alternative-license reference or metadata
remains.

The external-material boundary is not a second project license: NATO
publications are not part of the repository, and public test vectors retain
their own provenance requirements.

## Documentation and repository corrections

- Updated the main project status and current command examples from v0.15.5 to
  v0.17.0 while retaining clearly historical versioned documents.
- Corrected stale conversion descriptions, Dwell-mask links, support-matrix
  headings, standalone tool version strings, and the broken source-policy link.
- Corrected `CITATION.cff` from a placeholder v1.0.0 release to v0.17.0.
- Re-encoded the malformed UTF-16/escaped-heading `ACKNOWLEDGMENTS.md` as normal
  UTF-8 Markdown.
- Removed generated Python cache and egg-info content from the source tree.
- Added a repeatable `tools/repository_policy_check.py` policy gate.

## NATO-publication and normative-text result

No PDF, Word, OpenDocument, RTF, or PowerPoint files occur in the source tree.
No PDF or OLE compound-document binary signatures were detected. Filename,
text-marker, size, and manual content review found no formal NATO publication,
draft publication, implementation guide, cover page, figure, or substantial
copied narrative passage.

The `spec/` tree contains independently authored, terse wire-format facts and
edition deltas needed to implement and test the software. Those descriptions
are not presented as a substitute publication. Documentation references
external standards by title, identifier, short field name, or catalogue link
and uses original explanatory prose. Large files under `test-data/` are binary
public test vectors or mechanically derived CSV/JSON/text evidence, not NATO
publication text.

This is a repository-content engineering review, not a legal opinion or a
substitute for a release authority's handling requirements for later work that
introduces non-public data or government-authored study material.

## Repeatable check

Run from the repository root:

```text
python tools/repository_policy_check.py
```

The check fails on alternative-license markers, formal-publication extensions
or signatures, characteristic normative cover-page text, unusually large
documentation/specification files, broken Markdown links, missing Apache-2.0
metadata/SPDX markers, and generated Python build debris.
