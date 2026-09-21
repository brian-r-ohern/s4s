# v0.17.3 Draft Verification Record

Date: 2026-09-15

This record covers the initial v0.17.3 source candidate. The four requested platform build scripts have now completed successfully; final V1 release evidence must also retain the complete platform logs and clean-runtime checks.

## Completed in the development workspace

- GCC 13.3 direct C++20 compilation of all native library sources and the three renamed applications.
- Nine directly compiled native unit executables passed: model, primitives, segment walker, Dwell, segments, writer, validation, Edition B, and time order.
- Native application version checks passed for `stanag4607-dump`, `stanag4607-filter`, and `stanag4607-downconvert`, all reporting v0.17.3.
- Representative V30-to-V50 conversion preserved 194 packets, 154 Dwells, and 218 Target Reports. Timestamp provenance was 154 Dwell-derived, 40 inherited from matching context, zero unresolved defaults, and zero conflicts.
- All 194 converted Edition B packets carried nonzero Packet Header timestamps in the representative scenario.
- Native no-op, explicit time-sort, V30-to-V50, and V50-to-V40 smoke paths passed. The down-converted file retained 194 packets, 154 Dwells, and 218 Target Reports.
- Python syntax compilation and a direct representative timestamp regression passed with the same 154/40/0 derivation counts.
- C++ and Python produced identical reference dates and Packet Header timestamps for all 194 converted packets.
- Writer verification passed for 9 files, 1,553 packets, and 1,233 canonical Dwells. Legacy 20-to-41-to-20 semantic/payload round-trip and stable raw-packet sorting passed.
- Specification inventory and the representative CSV semantic comparison passed (154 Dwells, 218 targets, 4,336 values).
- Repository policy check passed for licensing, excluded publication signatures/content, Markdown links, and packaging metadata.

## Environment-limited checks still required

- CMake/CTest could not be invoked in this workspace because CMake is unavailable. Equivalent direct GCC compilation/tests were used here; the platform scripts invoke CMake and CTest.
- The full Python pytest suite could not run because pytest is unavailable. Direct syntax, conversion, parity, writer, inventory, and semantic tests passed.
- The Java 17 runtime is installed but `javac` is unavailable. The Java timestamp derivation change requires compilation, unit tests, and cross-language parity on a configured build system before V1 release approval.
- Complete platform logs, architecture/runtime-dependency evidence, and final binary SHA-256 values must be retained in the final verification record.

## Platform build-script acceptance

- **Windows 11, MSYS2 UCRT64 GCC:** `build_win11_gcc.bat` completed successfully, including CMake configuration, compilation, CTest, and the filter version check.
- **Windows 11, MSVC x64:** `build_win11_msvc.bat` completed successfully with Visual Studio 18 2026, MSVC 19.51.36256.0, and Windows SDK 10.0.28000.0. The in-tree build succeeded after the toolkit was extracted at a shorter path. The earlier deeply nested extraction reproduced an MSBuild FileTracker `FTK1011` path failure; the script now detects that risk before CMake can misreport the compiler as broken.
- **Oracle Linux 8:** `build_ol8.sh` completed successfully after enabling GCC Toolset 15, including CMake configuration, compilation, CTest, and a `stanag4607-filter 0.17.3` check. The script now probes for the required C++20 `<span>` support and gives the exact `scl enable gcc-toolset-15 bash` remedy when the default compiler is too old.
- **macOS:** `build_macos.sh` completed successfully as supplied after setting its executable permission with `chmod +x`; no script change was required. Its CMake build, CTest run, and filter version check completed successfully.
