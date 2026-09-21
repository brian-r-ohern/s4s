# Verification record — v0.11.1

Validated on 2026-08-18:

- Python unit tests: 81 passed.
- C++ CTest: 6/6 passed.
- Java sources compile successfully with Java 17+.
- CMake `linux-debug` preset configured, built, and passed 6/6 tests.
- Application-level quoted glob input was exercised in C++, Python, and Java against the Edition 1 sample pair.
- Existing CSV semantic references continue to pass for the eight Edition 1/2/3/A samples.
- Cross-language JSON parity was rechecked after the CLI changes; the initial Edition 1 samples passed before the longer full-corpus run exceeded the build-host execution window. No semantic decoder code was changed in this maintenance release.

The manual CMake/Ninja workflow remains supported and unchanged.
