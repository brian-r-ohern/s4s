# v0.17.5 Draft Verification Record

This corrective maintenance candidate follows v0.17.4 and implements
CR-PERF-001. Java and Python dump-summary paths now aggregate only the values
required by summary output instead of constructing detailed report trees.

## Packaging-workspace verification

- One hundred twenty-eight output and aggregate comparisons passed across all
  eight Edition 1-4 gold files, including `--decode-all`. Java and Python
  v0.17.5 summaries matched v0.17.4; detailed JSON remained unchanged; and each
  summary matched its detailed document with only the packet-detail tree
  removed.
- C++ sources compiled with GCC 13.3. All nine directly executable native tests
  passed, and the dump, filter, and down-converter reported version 0.17.5.
- Java 17 production sources compiled through the JDK compiler module, and both
  applications reported version 0.17.5.
- Python package, tests, and tools passed bytecode compilation. Writer
  verification passed for nine files, 1,553 packets, and 1,233 canonical
  Dwells; the legacy semantic/payload round trip and stable sorter also passed.
- Specification inventory, 500-iteration fuzz smoke, and all eight CSV semantic
  reference comparisons passed.
- A non-gating 9.97 MB timing smoke test reduced Java summary time from 4.940
  to 0.475 seconds and Python from 7.591 to 4.622 seconds on this host.

Maven, CMake, and pytest were unavailable in the packaging workspace; their
test runners remain part of the target-platform build-script verification.

## Required target-platform follow-up

Run the supplied Windows GCC, Windows MSVC, Oracle Linux 8, and macOS build
scripts and retain their test output. Re-run the 30-file timing comparison to
quantify Java and Python dump-summary runtime and peak-memory improvement, then
perform the dump-only full-corpus run if the 30-file results pass.
