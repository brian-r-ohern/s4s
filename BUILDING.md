# Building the S4S Toolkit V1.0.0

The native library and applications require CMake 3.20 or newer and a C++20 compiler. Development builds use `RelWithDebInfo`: optimized code is retained while symbols remain available for profiling and defect investigation.

Use the platform script from the repository root:

| Platform | Script | Default output |
|---|---|---|
| Windows 11, MSYS2 UCRT64 GCC | `build_win11_gcc.bat` | `build\cpp-gcc` |
| Windows 11, MSVC x64 | `build_win11_msvc.bat` | `build\cpp-msvc-x64\RelWithDebInfo` |
| Oracle Linux 8 | `./build_ol8.sh` | `build/cpp-ol8` |
| macOS | `./build_macos.sh` | `build/cpp-macos` |

Each script checks the required commands, displays the selected compiler/toolchain, configures the build, compiles, runs CTest with failure output, and verifies the filter version. The `.bat` files call matching `.cmd` implementations. The Windows MSVC script selects Visual Studio 2026 when available and otherwise Visual Studio 2022; set `S4S_VS_GENERATOR` to override that choice. The GCC script defaults to `C:\msys64\ucrt64\bin`; set `MSYS2_UCRT64` if MSYS2 is installed elsewhere. Set `S4S_BUILD_DIR` to override any default native build directory.

Pass `--distro` to perform a Release build and, after CTest passes, run the
controlled CR-BUILD-001 distribution sanity suite and create a platform ZIP:

```text
./build_macos.sh --distro
./build_ol8.sh --distro
build_win11_gcc.bat --distro
build_win11_msvc.bat --distro
```

The distro mode uses the staged applications to perform frozen filter, dump,
and down-conversion checks; compares the outputs byte for byte; validates the
generated files; verifies application versions and Unix executable permissions;
and writes a manifest, file hashes, the ZIP, and a separate ZIP hash under
`dist/`. Any failed prerequisite prevents archive creation. V1.0.0 packages use
the final name `stanag4607-software-toolkit-v1.0.0-<platform>.zip`. The earlier
v0.17.5 `distro-test` archives remain retained qualification evidence. See
`docs/CR-BUILD-001.md` and `release-tests/README.md`.

Before the first distro qualification, use `--make-gold` with the same platform
scripts to generate baseline candidates without overwriting the accepted gold
directory. Compare the candidate hash lists from two qualified platforms, then
promote the reviewed candidate set as described in `release-tests/README.md`.

MSBuild FileTracker can fail when a deeply nested extraction directory makes its generated tracking paths too long. The MSVC script detects that condition before CMake reports a misleading broken-compiler error. Move the extracted toolkit closer to the drive root or set a short build directory, for example `set "S4S_BUILD_DIR=C:\s4s-build-msvc-v0173"`.

On Oracle Linux 8, the build script probes the selected compiler for required C++20 library support before running CMake. If the system compiler is too old, enable the tested GCC Toolset first; i.e., run `scl enable gcc-toolset-15 bash`, remove any build directory previously configured with the old compiler, and rerun `./build_ol8.sh`. On macOS, install the Apple command-line developer tools and a CMake distribution.

The repository `.gitattributes` file enforces LF endings for `.sh`/`.py` and CRLF endings for `.cmd`/`.bat`/`.ps1`. If a Unix script was transferred through a mechanism that ignored Git attributes, repair it with `dos2unix build_ol8.sh build_macos.sh` before execution.

Successful builds produce these native commands (with `.exe` on Windows):

- `stanag4607-dump`
- `stanag4607-filter`
- `stanag4607-downconvert`
