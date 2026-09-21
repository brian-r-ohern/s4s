# Verification — v0.14.0

Validation performed for this release:

- C++: 7/7 CTest tests passed.
- Python: 86 pytest tests passed.
- Java 17 sources compiled successfully.
- Three-language filter parity confirmed for controlled filter cases including empty-Dwell removal, SNR, RDOT and point/radius selection.
- Legacy -> Edition B conversion was exercised on all eight controlled Edition 1/2/3/A binary fixtures.
- Python, C++ and Java produced byte-identical Edition B output for each of those eight fixtures.
- The resulting Edition B files were decoded successfully by the C++ dump implementation with packet, Dwell and Target Report counts preserved.
- GNU C++ release executables are linked with static libgcc/libstdc++ so the packaged native executables do not require the GCC runtime libraries.

Edition B down-conversion was intentionally not tested because it is not implemented in v0.14.0.
