# Verification — v0.12.0

v0.12 adds writer and rewrite verification in addition to the existing reader,
reference-data, parity, and fuzz suites.

The writer verifier checks every controlled binary sample (Editions 1, 2, 3, A,
and the Edition-B draft synthetic fixture) for:

- exact decode → raw-preserving encode byte regeneration;
- canonical Dwell/Target Report decode → encode byte regeneration;
- decode → encode → decode semantic equivalence;
- legacy Version 20 → Version 41 → Version 20 conversion with all segment payloads
  preserved; and
- stable time sorting with a byte-identical packet multiset before and after sorting.

The controlled corpus contains 9 binary files, 1,553 packets, and 1,233 Dwell
segments covered by the writer verification tool.

`tools/build_and_verify.py` invokes `tools/verify_writers.py` as a gating step.
