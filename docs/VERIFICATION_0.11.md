# Verification record — v0.11.0

v0.11.0 completes typed semantic decoders for the standard-defined segment families and adds packet-header security classification/marking summaries.

Verification performed in this build environment:

- Python: 81 tests passed.
- C++: 6/6 CTest targets passed.
- Specification inventory: passed.
- Independent CSV semantic comparison: all 8 public binary samples passed, retaining the 29,020 Dwell/Target values established in v0.10.
- Python/C++/Java JSON parity: all 8 public samples plus the Edition B synthetic smoke packet passed.
- Python/C++/Java CSV summary parity: all 8 public samples passed.
- Mutation fuzz smoke test: 500 iterations passed (valid decodes or controlled rejection; no crash).
- Security summary output was exercised on the public samples and reports the per-packet classification/system/code combination rather than assuming a file-wide constant.

The public corpus does not contain examples for every newly semantic segment (notably legacy HRR and Edition B Maritime Mode/Packet Security). Those decoders are covered with synthetic/unit-level structures and should continue to accumulate independent real-data fixtures as they become available.
