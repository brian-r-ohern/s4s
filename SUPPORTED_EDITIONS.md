# V1 Support Matrix

This document defines the support claimed for the V1 line. “Framed/preserved” means the toolkit can safely walk and retain a segment without claiming a typed semantic interpretation. Protocol support is independent of the toolkit software version.

## Edition and evidence matrix

| Edition/profile | Wire ID | Framing and common semantics | Independent sample evidence | V1 status |
|---|---:|---|---|---|
| Edition 1 | `11` | Supported | Two public Dwell profiles with binary/CSV references | Supported |
| Edition 2 | `20`, observed legacy `21` variant | Supported | Two public Dwell profiles with binary/CSV references | Supported |
| Edition 2 + Errata Sheet 2 | `20` plus explicit profile selection | Inventory/overlay skeleton | No distinct corrected public vector identified | Not separately claimed |
| Edition 3 | `30` | Supported, including precision-profile RCS | Two public Dwell profiles | Supported |
| Edition A | `40` | Supported, including precision-profile RCS | Two public Dwell profiles | Supported |
| Edition B Version 1 draft | `5x`; draft fixture uses `51`, conversion studies use `50` | Implemented draft framing and declared semantic segments | Synthetic fixture and cross-language conversion tests; no independent public Edition B binary corpus | Supported as a draft profile only |

Edition B draft behavior is not represented as promulgated, authoritative, or NATO-certified. If a final publication differs, it will receive an explicit profile/update rather than silently changing legacy behavior.

## Semantic segment matrix

| Segment/model | Legacy Editions 1/2/3/A | Edition B draft | V1 treatment |
|---|:---:|:---:|---|
| Packet Header | Typed | Typed | Read/write; raw bytes retained |
| Mission | Typed | Typed | Read/write |
| Dwell and Target Report | Typed | Typed | Read/write/filter; existence-mask aware |
| HRR | Typed | Typed | Read; preserved during ordinary rewrites; explicit conversion policy |
| Maritime Mode | Not defined | Typed | Read; explicit conversion policy |
| Job Definition | Typed | Typed | Read/write |
| Free Text | Typed | Typed | Read/write |
| Test and Status | Typed | Typed | Read/preserve |
| Processing History | Typed | Typed | Read/preserve |
| Platform Location | Typed | Typed | Read/preserve; NAV GeoJSON source |
| Job Request/Acknowledge | Typed | Typed | Read/preserve |
| Packet Security | Not defined as a segment | Typed | Read/write; UTF-8 payload; explicit conversion policy |
| Undefined, reserved, or extension-controlled values | Framed/preserved | Framed/preserved | No invented semantic model |

## Application and language matrix

| Capability | Python 3.10+ | C++20 | Java 17 |
|---|:---:|:---:|:---:|
| Packet/segment dump and summary | ✓ | ✓ | ✓ |
| Dwell-mask corpus distribution | ✓ | ✓ | ✓ |
| Filtering and metadata editing | ✓ | ✓ | ✓ |
| Legacy-to-Edition-B conversion | ✓ | ✓ | ✓ |
| GeoJSON terminal export | ✓ | ✓ | ✓ |
| Bundled Edition B packetization | — | ✓ | — |
| Conservative Edition-B-to-V40 down-conversion with ledger | — | ✓ | — |

The C++-only rows are intentionally separate applications/capabilities and do not weaken parity claims for the shared APIs and applications.

## Runtime and platform matrix

| Deliverable | Runtime requirement | Third-party runtime packages |
|---|---|---|
| Python wheel | Python 3.10 or later | None; standard library only |
| Java JARs | Java 17 or later | None; Java standard library only |
| Windows native executables | 64-bit Windows 11 release target | None; qualified binaries were exercised on a clean Windows 11 VM without MSYS2 or development tools |
| Linux native executables | Oracle Linux 8 x86-64 release target | None beyond normal operating-system interfaces; qualified binaries were exercised on Oracle Linux 8 without GCC Toolset or CMake |

Build and test tools—including CMake, Ninja, compilers, Maven, JUnit, and pytest—are development dependencies, not runtime dependencies. GeoJSON output does not require GDAL, GEOS, PROJ, QGIS libraries, or another GIS package.

See `docs/API_COMPATIBILITY_1.0.md` for the stability contract and `docs/SEMANTIC_COVERAGE_0.11.md` for the historical semantic-completeness milestone.
Build, dependency, and clean-system evidence is recorded in `docs/V1_VERIFICATION.md`.
