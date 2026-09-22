# STANAG 4607 Software Toolkit

A specification-first, version-aware, multi-language toolkit for reading, writing, validating, inspecting, filtering, editing, and converting NATO STANAG 4607 GMTI data.  

This software is an independent implementation that does not leverage any prior STANAG 4607 development, SDK, or library, and is not an official NATO product or interpretation of STANAG 4607. Users remain responsible for validating suitability and conformance against the applicable standards and errata obtained from the NATO Standardization Office.

## Author and Maintainer

**Brian R. O'Hern**  
STANAG 4607 Toolkit  
Contact: brian.r.ohern@gmail.com

See [MAINTAINERS.md](MAINTAINERS.md) for contact and reporting guidance.

Developed as an independent implementation and validation toolkit for NATO STANAG 4607.

Normative STANAG 4607 publications should be obtained from the [NATO Standardization Office]
(https://nso.nato.int/nso/nsdd/main/standards/stanag-details/9635/EN).

## Development Assistance

ChatGPT by OpenAI was used as a development assistant during development of this project. See [ACKNOWLEDGMENTS.md](ACKNOWLEDGMENTS.md) for details.

> **Project status:** S4S Toolkit V1.0.1 is the current stable release. It includes context-aware time sorting, conservative Edition B Packet Header timestamp derivation, cross-language BCS normalization, simplified native executable names, optimized Java/Python dump-summary paths, and qualified reproducible native distribution packaging.

The V1.0.0 verification record and retained pre-release evidence are in [docs/V1_VERIFICATION.md](docs/V1_VERIFICATION.md).

## Project goals

- Provide consistent Python, C++20, and Java 17 libraries.
- Support promulgated editions and published errata without silently merging
  incompatible wire formats.
- Preserve unknown or unsupported content whenever the format permits.
- Maintain a machine-readable specification and shared golden tests.
- Make implementation decisions traceable to a publication, erratum, sample,
  or explicitly recorded clarification.

## Current capabilities

- Version-aware Packet Headers: 32-byte legacy headers and the 48-byte Edition B draft header, plus the common 5-byte Segment Header.
- Strict declared-size walking of every segment in every packet.
- Per-packet framing selection, allowing legacy and Edition-B-family packets in the same stream.
- Python `--recover`/`recovery="sync"` support using the Edition B `NATO4607` synchronization marker.
- Lossless retention of raw packet, header, segment, and payload bytes.
- Unknown segment-type values preserved without payload interpretation.
- Big-endian signed and unsigned integers, including 24-bit values.
- Fixed-width US-ASCII text.
- Existence-mask helpers and bit operations.
- Complete common Segment Type registry and Dwell existence-mask mapping.
- Python, C++20, and Java 17 Dwell and repeated Target Report decoding for the Precision Targeting and Situation Awareness profiles.
- Edition 3 / Edition A target radar-cross-section decoding when D32.18 is present.
- Edition B draft D32.6 geodetic height, D32.9 SNR, and D32.18 RCS widened encodings.
- Typed Job Definition decoding for the fixed legacy layout and Edition B draft J1 existence-mask layout.
- Edition B draft HRR H1-H34 decoding with variable-width scatterer records.
- Edition B draft Maritime Mode MM1-MM22 decoding, including repeated clutter-detection records.
- Edition B draft Packet Security PS1/PS2 decoding with UTF-8 payload handling.
- `--version` support in all shipped dump applications; usage syntax identifies options without incorrectly showing the release number as an argument.
- Common `--format csv` summary output across C++, Python, and Java, including time/geographic bounds, Dwell/target totals, SNR/radial-velocity/cross-range statistics, packet counts, and numeric segment-type counts.
- Version ID 40 / Edition A public sample coverage.
- Deterministic CSV reference-to-JSON conversion and reproducibility checks.
- Independent CSV semantic comparison of decoded Dwell/Target Report values across all eight Edition 1/2/3/A profile samples.
- Explicit separation of decoding, conformance validation, and diagnostic analysis; imperfect but structurally readable samples are retained as test evidence.
- Signed and unsigned binary-angle encodings.
- Generic scaled integer support.
- Python, C++, and Java tests for primitive encodings.
- Edition profiles for Editions 1, 2, 2 + Errata Sheet 2, 3, and Edition A.
- Edition A is represented by Version ID 40 samples; `edition4` remains a compatibility alias for the prior version-number lineage.

## Repository layout

```text
spec/       independently authored machine-readable format definitions
python/     Python reference implementation
cpp/        C++20 implementation
java/       Java 17 implementation
tools/      repository and sample-data utilities
test-data/  public-release test vectors and derived reference data
docs/       architecture, policy, standards, and development documentation
adr/        architecture decision records
.github/    continuous-integration configuration
```

See [docs/repository-layout.md](docs/repository-layout.md) for ownership rules and the intended contents of each directory.
Architecture alignment with the Edition A Reference Library Programming Guide is documented in [docs/REFERENCE_LIBRARY_GUIDE_ALIGNMENT.md](docs/REFERENCE_LIBRARY_GUIDE_ALIGNMENT.md).


Current sample-representation coverage is recorded in [docs/TEST_DATA_COVERAGE.md](docs/TEST_DATA_COVERAGE.md).

## Quick start

For checked Windows 11 GCC/MSVC, Oracle Linux 8, and macOS native builds, see [BUILDING.md](BUILDING.md) and use the platform script at the repository root.

### Python

```bash
cd python
python -m pip install -e '.[test]'
pytest
stanag4607-dump ../test-data/4607/Ed_1_pr_scenario_10tgts_precisionTargetingMask.4607
stanag4607-dump --format csv ../test-data/4607/Ed_1_pr_scenario_10tgts_precisionTargetingMask.4607
```

### C++

```bash
cmake -S cpp -B build/cpp
cmake --build build/cpp
ctest --test-dir build/cpp --output-on-failure
./build/cpp/stanag4607-dump --format csv test-data/4607/Ed_1_pr_scenario_10tgts_precisionTargetingMask.4607
```

### Java

```bash
mvn -f java/pom.xml test
java -jar release-artifacts/stanag4607-1.0.1.jar --format csv test-data/4607/Ed_1_pr_scenario_10tgts_precisionTargetingMask.4607
```

### Filter / editor

The v0.15 filter/editor provides `stanag4607-filter` / `tools/stanag4607_filter.py` for packet-, Dwell-, and Target Report-level filtering plus controlled metadata editing and same-family version rewriting.

```bash
PYTHONPATH=python/src python tools/stanag4607_filter.py input.4607 -o filtered.4607 \
  --snr-min 12 --rdot-min -30 --rdot-max 30 --no-empty-dwells
```

Target-level filtering rebuilds each affected Dwell, updates its Target Report Count, recalculates Segment Size, and recalculates Packet Size. See [docs/FILTER_EDITOR_0.15.md](docs/FILTER_EDITOR_0.15.md) for complete filtering, time, spatial, empty-Dwell, editing, Edition B Packet Security behavior, and the v0.15 Mission-date pre-scan fix.


### v0.15 filter/editor implementations

The filter/editor is now available in Python, C++ and Java:

```bash
PYTHONPATH=python/src python -m stanag4607.filter_cli input.4607 -o output.4607 --snr-min 12
./build/cpp/stanag4607-filter input.4607 -o output.4607 --snr-min 12
java -jar release-artifacts/stanag4607-filter-1.0.1.jar input.4607 -o output.4607 --snr-min 12
```

All three support one-way up-conversion to Edition B with `--set-version 50`. Conservative Edition-B-to-V40 down-conversion is a separate C++ application because it requires explicit loss accounting and Packet Security preservation. See `docs/FILTER_EDITOR_0.15.md`, `docs/EDITION_B_UPCONVERSION_0.15.md`, and `docs/DOWNCONVERSION_0.16.md`.

### v0.15 CLI normalization

All dump/filter applications now provide comprehensive `--help`/`-h` output and use GNU-style `--long-options`, with only conventional `-o`/`--output` and `-h`/`--help` aliases. See `docs/CLI_0.15.md`.

The v0.15 Edition B up-converter also pre-scans the complete input for Mission reference dates, so Mission Segments may appear after packets that require their date.

### Specification inventory

```bash
python tools/check_spec_inventory.py
```

### CSV reference JSON

```bash
python tools/csv_reference_to_json.py --list
python tools/csv_reference_to_json.py --force
python tools/compare_csv_reference.py test-data/4607/Ed_3_pr_scenario_10tgts_precisionTargetingMaskPlusRCS.4607
```

The generated `test-data/json/*.reference.json` files are semantic references derived from the companion CSV exports. They are not a lossless substitute for the binary or normative standard.

### Full development verification

```bash
python tools/build_and_verify.py
```

This builds C++ and Java, runs unit/specification checks, verifies committed CSV-derived JSON, runs semantic reference checks, performs Python/C++/Java parity over the public corpus plus the synthetic Edition B draft fixture, and runs a deterministic fuzz smoke test. Use `--benchmark` for a non-gating throughput measurement.

## Supported editions

V1 edition, segment, application, runtime, and platform support is defined in [SUPPORTED_EDITIONS.md](SUPPORTED_EDITIONS.md). The compatibility contract is [docs/API_COMPATIBILITY_1.0.md](docs/API_COMPATIBILITY_1.0.md); historical semantic milestones remain under `docs/SEMANTIC_COVERAGE_*.md`.
An edition profile documents identity and differences; it does not by itself
mean that every segment for that edition is implemented.

## Specification-first architecture

The project separates:

1. normative publications obtained independently by users;
2. independently authored YAML descriptions in `spec/`;
3. edition-specific codecs;
4. a canonical object model;
5. public APIs and command-line utilities;
6. shared tests and validation evidence.

The published standard and applicable errata remain authoritative. The YAML
files are implementation artifacts, not replacement standards.

## Standards and redistribution policy

The repository does **not** redistribute NATO standards, implementation
guides, or draft documents. Obtain normative publications from the NATO
Standardization Office. See [docs/standards.md](docs/standards.md).

Do not contribute classified, controlled, proprietary, export-restricted, or
otherwise unauthorized data. Public-release samples must retain provenance and
redistribution information.

## License: Apache License 2.0

All original toolkit source code, build scripts, packaging metadata,
machine-readable implementation descriptions, and independently authored
project documentation are licensed solely under the Apache License, Version
2.0 (`Apache-2.0`). No toolkit component is offered under an alternative
project license.

### Why Apache 2.0 was selected

The toolkit is intended for open-source, academic, government, aerospace,
defense, and commercial use. Apache 2.0 was selected because it:

- permits commercial, government, and proprietary use;
- permits modification and redistribution without imposing copyleft on a
  larger downstream application;
- contains an explicit contributor patent grant and patent-termination clause;
- is familiar to institutional legal and procurement teams;
- preserves attribution through the license and `NOTICE` mechanism; and
- supports broad adoption while keeping contributions available under a
  consistent license.



The project license applies only to material for which project contributors
have the right to grant it. References to external standards and the inclusion
of public test vectors do not incorporate or relicense NATO publications,
third-party trademarks, or separately governed material. This is a scope
boundary, not an alternative license for toolkit code or documentation. See
[LICENSE_POLICY.md](LICENSE_POLICY.md) and
[adr/0001-apache-2-license.md](adr/0001-apache-2-license.md).

## Project philosophy

The governing technical principles are in
[docs/project-philosophy.md](docs/project-philosophy.md). In brief: correctness
over convenience, explicit version awareness, preservation of unknown data,
cross-language consistency, traceable decisions, and tests as executable
format evidence.

## V1 compatibility and runtime dependencies

V1 stabilizes the documented public APIs, command-line behavior, and output schemas under [docs/API_COMPATIBILITY_1.0.md](docs/API_COMPATIBILITY_1.0.md). Python uses only the Python 3.10+ standard library; Java uses only the Java 17+ standard library; native release executables are intended to require no separately installed C++ runtime or third-party application library. Build and test tools are not runtime dependencies.

## Contributing and governance

- [CONTRIBUTING.md](CONTRIBUTING.md)
- [GOVERNANCE.md](GOVERNANCE.md)
- [CODE_OF_CONDUCT.md](CODE_OF_CONDUCT.md)
- [SECURITY.md](SECURITY.md)
- [ROADMAP.md](ROADMAP.md)
- [RELEASING.md](RELEASING.md)

No project statement should be interpreted as NATO certification or as an
official interpretation of a NATO publication.

## Cross-language dump and parity

Python, C++20, and Java 17 now expose equivalent JSON dump commands. Run `python tools/cross_language_parity.py FILE.4607` after building C++ and Java to verify that packet, segment, Dwell, and Target Report decoding agrees across all three implementations. See `docs/STEP7_CROSS_LANGUAGE_DUMP_AND_PARITY.md`.


Semantic coverage is recorded in `docs/SEMANTIC_COVERAGE_0.11.md`.

### CMake presets

Optional Linux and MSYS2/UCRT64 presets are provided in `cpp/CMakePresets.json`; see `docs/CMAKE_PRESETS.md`. The existing manual CMake/Ninja commands remain supported.

### Multiple files and glob patterns

The dump applications accept multiple files and wildcard patterns. Quoting the wildcard forces application-level expansion, useful on Windows:

```sh
stanag4607-dump --summary "*.4607"
python -m stanag4607.cli --summary "*.4607"
java -jar release-artifacts/stanag4607-1.0.1.jar --summary "*.4607"
```


## Writing, conversion, and sorting (v0.12)

The C++, Java, and Python libraries can write packet/segment objects and recalculate declared sizes. Python includes reusable conversion and stable time-sort examples:

```sh
PYTHONPATH=python/src python tools/stanag4607_convert.py input.4607 --to 41 -o converted.4607
PYTHONPATH=python/src python tools/stanag4607_sort.py input.4607 -o sorted.4607
PYTHONPATH=python/src python tools/verify_writers.py
```

Legacy 1x/2x/3x/4x conversion and one-way legacy-to-Edition-B conversion are supported by the cross-language filters. Conservative Edition-B-to-V40 conversion is provided by the C++ `stanag4607-downconvert` utility with an action ledger and external preservation of Packet Security text. See `docs/STEP12_WRITERS_CONVERSION_SORTING.md`, `docs/EDITION_B_UPCONVERSION_0.15.md`, `docs/EDITION_B_TIMESTAMP_DERIVATION_0.17.3.md`, and `docs/DOWNCONVERSION_0.16.md`.


## Filter / editor

See `docs/FILTER_EDITOR_0.15.md` for the combined `stanag4607_filter.py` selection and editing utility.


## Verification history

See `docs/VERIFICATION_0.17.md` for current GeoJSON verification and `docs/VERIFICATION_0.15.md` for the earlier Mission-after-data regression, all-three-language Edition B byte parity, and native runtime dependency checks.



## Edition B down-conversion (v0.16.1)

The native C++ utility `stanag4607-downconvert` conservatively converts Edition B (5x) streams to V40 while producing an auditable loss/preservation record. When Packet Security is removed, v0.16.1 clears only its combinable `0x8000` Security Code indicator bit and preserves all other Security Code bits. Packet Security is de-duplicated and preserved in an UTF-8 companion; Edition-B-only HRR/Maritime structures are explicitly dropped when not representable; expanded Target Report precision is reduced to V40 widths/scales and counted. See `docs/DOWNCONVERSION_0.16.md`.

## Dwell Existence Mask distribution (v0.16.2)

### C++ raw field inspection

The C++ dump utility also provides `--raw` for sequential packet/segment field inspection. It reports field IDs, titles, units, decoded values, and exact wire bytes for packet/segment headers and the principal decoded field families, including Mission, Free Text, Job Definition, Dwell, and Target Reports. Use `--output-filename FILE` to save the report. See `docs/RAW_DUMP.md`.

All three dump applications support `--dwell-masks` (alias `--dwell-mask-summary`) to aggregate Dwell Existence Mask usage across one or more files. The output reports both total Dwell frequency and the number of files in which each distinct mask occurs, preventing very large files from being the only measure of corpus diversity. Text, JSON, and CSV output are supported.

`--dwell-masks` is a lightweight structural extractor: after safe packet/segment framing it reads only the first 8 bytes of each Dwell payload. It intentionally does not reject a mask because of unrelated semantic Dwell-field anomalies. Normal `--summary` and semantic decode paths retain full validation.

```sh
stanag4607-dump --dwell-masks --format csv "../bulk/*.4607"
python -m stanag4607.cli --dwell-masks --format csv "../bulk/*.4607"
java -jar release-artifacts/stanag4607-1.0.1.jar --dwell-masks --format csv "../bulk/*.4607"
```

See `docs/DWELL_MASK_SUMMARY_0.16.4.md`.


## GeoJSON export (v0.17.0)

The C++, Python, and Java filters support `--output-format geojson` as an alternative terminal representation of the filtered stream. The export contains Job bounding polygons, NAV polylines, Dwell wedge polygons, and detection points. Existing filters select the content first; `--start-time` and `--end-time` also constrain NAV observations. Coordinates are emitted as `[longitude, latitude]`. See `docs/GEOJSON_0.17.md` for the feature schema, geometry rules, metadata, and omissions.

```text
stanag4607-filter input.4607 -o result.geojson --output-format geojson --start-time 2026-08-20T12:00:00Z --end-time 2026-08-20T12:15:00Z
```

On Windows 11/MSYS2 UCRT64, the C++ exporter produced 55,690 features from a 44,559-packet operational dataset with no validation findings, packet drops, or geometry omissions; QGIS opened the result directly by drag-and-drop.

## Edition B packetization profiles (v0.16.4)

The C++ filter supports `--packetization streaming` (default) and `--packetization bundled` for archival/storage-oriented Edition B output. `--packet-max-size` defaults to 65535 bytes and can be overridden where the deployment supports larger STANAG 4607 packets. Bundled mode is conservative: it combines only compatible Dwell and Platform Location segments, preserves their segment-level time values, does not cross packet-level security/mission/job/exercise/reference-date boundaries, and emits one identical Packet Security representation per resulting packet. See `docs/PACKETIZATION_0.16.4.md`.
