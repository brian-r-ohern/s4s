# v0.17.4 Draft Verification Record

This maintenance candidate follows v0.17.3 and addresses differences found by
the C++, Java, and Python comparison run. Final V1 evidence still requires the
supplied native build scripts and complete test suites to pass on Windows 11,
Oracle Linux 8, and macOS.

## Changes verified in the packaging workspace

- C++ sources and all native test executables compiled directly with GCC 13.3;
  the nine directly executable test programs completed successfully. CMake was unavailable in this
  workspace, so the supplied CMake build scripts remain the target-platform
  verification path.
- Java 17 compiled all main sources. A direct regression check confirmed that
  a later Mission Segment date does not replace the date associated with
  earlier packets in the same Platform/Mission stream.
- Python 3.12 compiled all package, test, and tool modules. A direct regression
  check confirmed that an embedded NUL in a fixed-width BCS field becomes one
  space without shifting subsequent characters.
- All eight Edition 1-4 gold files produced byte-identical C++, Java, and Python
  V40 outputs and byte-identical C++, Java, and Python V50 outputs.
- A one-file end-to-end run of the revised cross-language comparison harness
  completed 39 checks with 39 passes, no failures, no notes, and no semantic
  difference groups.

## Required target-platform follow-up

Run the supplied Windows GCC, Windows MSVC, Oracle Linux 8, and macOS build
scripts. Retain their CTest output and verify each executable reports version
0.17.4. Then repeat the 16-file cross-language comparison with the corrected
`20201017-sigint-gulf.4607` manifest entry.
