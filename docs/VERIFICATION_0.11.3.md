# Verification — v0.11.3

v0.11.3 is a presentation-consistency maintenance release. It does not change packet or segment wire decoding.

Verification targets include:

- Python unit tests.
- C++ CTest suite.
- Java compilation.
- Independent CSV semantic reference comparisons.
- JSON cross-language parity.
- CSV summary cross-language parity.
- **Text `--summary` cross-language parity**, including Version ID distributions.
- Fuzz smoke tests.

The new text-summary parity check requires C++, Java, and Python to emit the same logical summary for the same input path.
