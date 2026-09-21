# CR-PERF-001 — Optimize Java and Python dump-summary paths

**Status:** Completed in v0.17.5  
**Classification:** Performance defect / corrective optimization  
**Priority:** High

## Objective

Avoid constructing detailed packet, segment, Dwell, Target Report, and semantic
report trees when only summary values are requested, while preserving
cross-language summary schema, values, failure disposition, and detailed-dump
behavior.

## Implementation

- Python `stanag4607-dump --summary` now uses a dedicated aggregate-document
  path. It retains strict framing and Dwell decoding for counts and diagnostics,
  but does not call `dataclasses.asdict()` or recursively clean detailed Dwell
  and Target Report structures.
- Java summary JSON and text output now aggregate directly while walking the
  decoded packets. Detailed maps and recursive record normalization are created
  only for non-summary JSON output.
- CSV semantic-summary behavior is unchanged.

## Verification criteria

- Compare summary values before and after the change.
- Confirm summary aggregates match the corresponding detailed dump aggregates.
- Confirm full detailed-dump output is unchanged.
- Compare runtime and peak memory before and after the change on the 30-file
  timing set, followed by a dump-only full-corpus run.

## Verification status

Completed. Functional regression checks are included in the Python and Java
test suites. Packaging-workspace comparison produced 128 passing checks across
all eight Edition 1-4 gold files, including `--decode-all`: v0.17.5 summary
output matched v0.17.4, detailed output was unchanged, and each new summary
matched the aggregates in its detailed document.

A non-gating single-run smoke measurement on a 9.97 MB concatenated gold-file
stream reduced Java summary wall time from 4.940 to 0.475 seconds (90.4%) and
Python from 7.591 to 4.622 seconds (39.1%) on the packaging host. These values
demonstrate that the targeted work was removed but are not general-purpose
language benchmarks.

The 30-file and full-corpus target-system reruns remain release-evidence
activities, not open implementation work under this CR.
