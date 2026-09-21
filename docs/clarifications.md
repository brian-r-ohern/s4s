# Clarifications

Clarifications record project interpretations where implementation cannot be
completed solely from an unambiguous normative rule.

## Authority

A clarification is informative within this project. It does not amend a NATO
publication or claim official status.

## Required fields

Each YAML record should contain:

```yaml
id: CL-0001
status: proposed        # proposed, accepted, superseded, rejected
editions: [edition3]
location: "publication section or field locator"
topic: "short title"
question: "what is ambiguous"
resolution: "project behavior"
basis:
  - type: normative_text   # erratum, public_sample, guide, expert_input, inference
    reference: "non-redistributive locator"
confidence: high          # high, medium, low
impact:
  wire_compatibility: none
  conversion: none
implementations:
  python: pending
  cpp: pending
  java: pending
tests: []
```

## Workflow

1. Create a proposed record before embedding an uncertain decision in code.
2. Discuss evidence and alternatives.
3. Accept through maintainer review.
4. Reference the clarification ID from YAML, code, tests, and release notes.
5. Supersede rather than rewriting historical accepted decisions.
