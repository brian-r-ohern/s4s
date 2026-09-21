# v0.9 verification record

Release-candidate verification on 17 Aug 2026:

- Python: 73 tests passed.
- C++20: 5/5 CTest tests passed.
- Specification inventory: passed.
- CSV reference regeneration: 8/8 reference documents reproduced exactly.
- Independent CSV semantic checks: all eight Edition 1/2/3/A samples passed (29,020 decoded values checked).
- Python/C++/Java dump parity: all eight public samples plus the synthetic Edition B draft fixture passed.
- Mutation fuzz smoke test: 500 deterministic mutations completed without unexpected exceptions or hangs.
- Informational Python decode benchmark: about 2.77 MiB/s aggregate on the build host for the eight public samples (10 iterations); this is not a portable performance threshold.
- CMake install staging succeeded for the C++ library, headers, and dump executable.
- Java executable-JAR creation succeeded.

`clang-tidy` was not installed on the build host used for this release-candidate run;
the repository keeps its existing `.clang-tidy` policy for developer/CI runs where
the tool is available.
