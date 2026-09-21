# V1.0.0 verification record

This record preserves release-candidate evidence produced before the mechanical
version change from 0.17.5 to 1.0.0 and records the final V1 verification work.
Outstanding final-artifact checks remain visible in `V1_RELEASE_CHECKLIST.md`.

## CR-BUILD-001 distribution qualification

The frozen v0.17.5 release-candidate source passed the complete `--distro`
qualification path on all three target environments. Each run passed all ten
C++ tests, application version checks, common frozen filter/dump/down-conversion
comparisons, generated-file validation, and platform-specific staging checks.

| Platform | Toolchain | Qualification archive SHA-256 |
| --- | --- | --- |
| Windows 11 x86-64 | GCC 16.2.0 | `0871757842229aa92b964558264aae4bf6ae242ef76f160a1bb5d7227c39e061` |
| Oracle Linux 8 x86-64 | GCC 15.2.1 | `15db017d0874e58c3303a2937d226a51e2c3f75ad2be611b48a09e64c1ff1468` |
| macOS x86-64 | AppleClang 13.0.0 | `1c6b5edd15ec012a15cbfff7bf264448ed610617851d2d8216b6745605b5b8ae` |

The qualification archives retain `v0.17.5-v1-rc` and `distro-test` in their
names and are evidence, not final V1.0.0 deliverables. The packaging scripts
were then promoted mechanically to V1.0.0 final package identity.

## Native build environments

### Windows 11 x86-64

- Operating system: Windows 11 Home 24H2, build 26100.9168.
- Build environment: MSYS2 UCRT64.
- C/C++ compiler: GCC/G++ 16.1.0 Rev5,
  `mingw-w64-ucrt-x86_64-gcc` 16.1.0-5.
- CMake: 4.4.0, `mingw-w64-ucrt-x86_64-cmake` 4.4.0-1.
- Ninja: 1.13.2, `mingw-w64-ucrt-x86_64-ninja` 1.13.2-1.
- Configuration: C++20 Release build with statically linked GNU runtime
  libraries.

### Oracle Linux 8 x86-64

- Operating system: Oracle Linux Server 8.10.
- Kernel: UEK 5.15.0-206.153.7.1.el8uek.x86_64.
- C/C++ compiler: GCC Toolset 15.2.1-7.1.el8_10.
- CMake: 3.26.5-2.el8.
- Configuration: C++20 Release build with statically linked GNU runtime
  libraries.
- The GCC Toolset was enabled with `scl enable gcc-toolset-15 bash`; the CMake
  build directory was recreated before configuration so an older cached
  compiler was not reused.

## Clean runtime environments

### Windows 11

The Windows executables were copied to a separately installed Windows 11 Home
25H2, build 26200.9168, x86-64 Hyper-V virtual machine. MSYS2, GCC, G++, CMake,
Ninja, and the Microsoft C/C++ compiler were not installed or discoverable.
The native applications started and processed the corpus without a missing-DLL
or development-environment dependency.

### Oracle Linux 8

The Oracle Linux executables were copied to a separate Oracle Linux Server 8.10
x86-64 virtual machine using the same UEK kernel family. GCC Toolset 15, its
C++ compiler, and CMake were not installed. Dynamic dependency inspection of
the dump, filter, and down-converter showed only the kernel-provided VDSO,
`libm.so.6`, `libc.so.6`, and the standard x86-64 ELF loader. Neither
`libstdc++.so` nor `libgcc_s.so` was required dynamically.

## Windows clean-system corpus cycle

The clean Windows VM ran the C++ dump and filter across the supplied bulk
corpus. Each passing legacy input completed all three operations:

1. source `--summary` parsing;
2. filtering and serialization with `--set-version 30`; and
3. `--summary` read-back of the generated Version 30 file.

The run began on 2026-08-26 at 09:42:30 and ended at 12:14:14.

| Result | Count |
| --- | ---: |
| Directory entries examined by the initial batch | 929 |
| Non-4607 entries inadvertently included | 12 |
| Actual `.4607` inputs | 917 |
| Inputs successfully summarized | 912 |
| Known inputs rejected during full summary parsing | 5 |
| Readable legacy inputs completing conversion and read-back | 911 |
| Unexpected conversion failures | 0 |
| Readable Edition B input correctly rejected by the legacy filter path | 1 |

The five inputs rejected by full summary parsing were:

- `stanag_out-2009.07.09-16_BAE_HVT_long_run.4607`
- `stanag_out-2009.07.09-3_BAE_dismount_groups.4607`
- `test_out.4607`
- `VADER_Flt055_Session010.4607`
- `VADER_Flt055_Session010_noICM.4607`

The lightweight Dwell Existence Mask path is intentionally able to extract a
mask from these files when structural framing permits because it does not
invoke full semantic Dwell decoding.

`stanag_in-2009.07.08-12_BAE.50.4607` was successfully summarized but was
correctly rejected by `stanag4607-filter --set-version 30`. Edition B/5x to
legacy conversion is intentionally handled by the separate conservative C++
down-converter rather than by the shared filter.

## GeoJSON acceptance evidence

- The Windows development build processed 44,559 packets, 43,097 Dwells, and
  12,076 Target Reports without validation findings, packet drops, or missing
  geometry.
- The resulting GeoJSON contained 55,690 features: 517 Job polygons, 43,097
  Dwell polygons, and 12,076 detection points.
- QGIS opened and visualized the file directly by drag-and-drop without
  preprocessing or an S4S runtime GIS dependency.
- For the public Edition 4 situation-awareness sample, C++, Python, and Java
  produced semantically identical 373-feature GeoJSON values.

## Final V1.0.0 evidence still required

- Retain the final Oracle Linux full-corpus result and reconcile any expected
  exclusions.
- Complete clean-system GeoJSON and conservative down-conversion smoke tests
  for the final native artifacts.
- Complete the clean Python wheel and Java 17 JAR runtime checks.
- Complete any full-suite and final-artifact checks still open in
  `V1_RELEASE_CHECKLIST.md`.
- Repeat the applicable checks after the 1.0.0 version change and rebuild, then
  record final artifact names and SHA-256 hashes.

Machine owner names, product identifiers, hostnames, network addresses, and
other machine-specific identifiers are intentionally omitted because they are
not relevant to reproducibility.
