# Contributing

Thank you for helping build a reliable, multi-language STANAG 4607 toolkit.

## Before contributing

Intentional contributions to S4S are accepted under the [Apache License
2.0](LICENSE), unless a different arrangement is explicitly agreed in writing
before submission. Contributors retain their existing copyright; contributing
does not assign ownership to the maintainer. Do not submit employer, government,
customer, or third-party material unless you have the necessary authorization.

Never commit classified, controlled, proprietary, export-restricted, or
redistribution-restricted material. Do not copy NATO publications into the
repository. Cite the relevant edition, segment, field, or clarification instead
of reproducing publication text, tables, or figures. A publication or dataset
being available to you does not establish permission to redistribute it.

## Contribution rights and DCO sign-off

Each commit submitted in a pull request must carry a sign-off under the
[Developer Certificate of Origin (DCO), version 1.1](https://developercertificate.org/).
Read that certificate before signing. It certifies your right to submit the
contribution under the applicable open-source licence, including appropriately
licensed prior work. It does not require you to claim sole authorship of
properly attributed third-party material.

Add your own sign-off when creating a commit:

```bash
git commit -s -m "cpp: reject truncated dwell records"
```

This adds a trailer such as:

```text
Signed-off-by: Your Name <your-email@example.com>
```

Use your own identity and an email address associated with your GitHub account;
a GitHub-provided no-reply address is acceptable. The sign-off becomes part of
the public commit history. It is a certification, not a cryptographic commit
signature, and a `Co-authored-by` trailer does not replace it. Never add another
person's sign-off on their behalf. Retain existing attribution and sign-offs
when carrying another person's work forward, and add your own only when you can
make the DCO certification.

For your most recent unpushed commit, a missing sign-off can be added with:

```bash
git commit --amend --no-edit -s
```

For an already shared branch or several unsigned commits, coordinate with the
maintainer before rewriting history. These requirements apply to new pull
requests after adoption; they do not assert that historical commits have been
certified. S4S does not currently require a separate contributor licence
agreement. DCO automation, if enabled, supplements maintainer review.

## Provenance, third-party material, and AI assistance

For copied or adapted code, documentation, or fixtures, identify the original
source, upstream revision when available, licence, and modifications. Preserve
required copyright, licence, and notice information. Disclose new dependencies
and their licences. If permission or licence compatibility is uncertain, discuss
the source before submitting the material; attribution alone is not permission.

AI assistance is permitted. State in the pull request whether it was used and
briefly describe its role and what you independently reviewed or tested. You
remain responsible for contribution rights, correctness, and the DCO sign-off.
Identify reproduced third-party material under the same provenance rules;
AI output is not itself evidence of originality, licensing, or standards
compliance. Do not upload restricted source material to an AI service without
authorization, and do not claim checks were run when they were not.

## Test data and standards evidence

Prefer small synthetic fixtures that isolate a rule or failure. For contributed
real-world samples, document their source, redistribution permission, relevant
edition, and expected behavior. Remove sensitive metadata when appropriate;
sanitation alone does not establish redistribution rights. Discuss large or
uncertain datasets before uploading them. Do not attach restricted samples to
public issues or pull requests.

Distinguish normative requirements, published errata, observed producer behavior,
and project interpretations. A sample being accepted by S4S does not by itself
establish that the sample complies with the standard.

## Preferred workflow

1. Open or reference an issue describing the change.
2. Identify affected editions and normative or evidentiary basis.
3. Update `spec/` before duplicating format facts in language code.
4. Implement consistent behavior in applicable languages.
5. Add tests, including malformed and boundary cases.
6. Update documentation, support matrices, and changelog entries.
7. Sign off each commit and submit a focused pull request.

## Pull-request requirements

A pull request should state:

- the problem and intended behavior;
- affected editions, segments, and fields;
- the source of the interpretation: publication, erratum, public sample,
  or clarification ID;
- compatibility and conversion impact;
- tests added or changed;
- whether unknown data remains losslessly preservable;
- provenance and licensing of reused material or new dependencies;
- AI assistance, if any, and the review performed;
- checks actually run, their results, and any checks not run.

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
