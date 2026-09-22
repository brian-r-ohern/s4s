# Changelog

## 1.0.1 - 2026-09-22

- Add public, field-named C++ existence-mask constants and composition helpers
  for Dwell D1, Job Definition J1, HRR H1, and Maritime Mode MM1.
- Use the shared definitions in decode, write, rewrite, validation, and raw-dump
  paths, removing duplicated numeric bit positions.
- Reject all four unused low-order Job Definition mask bits in strict mode;
  V1.0 checked only three of the four bits.
- Honor the HRR H34.1 magnitude-presence bit instead of consuming a magnitude
  unconditionally, and correct raw-dump H34 field identifiers.
- Add compile-time mapping coverage, custom-mask round trips, repeated-record
  coverage, and reserved-bit rejection tests.
- Add reproducible tagged-source ZIP packaging with SHA-256 output.
- Replace repeated C++ primitive-width literals with scoped compile-time
  constants without changing encoded behavior.

## 1.0.0 - 2026-09-21

- Declare the first stable S4S Toolkit release and the compatibility boundary
  documented in `docs/API_COMPATIBILITY_1.0.md`.
- Promote the C++, Python, Java, helper-tool, citation, and package identities
  from the qualified v0.17.5 release candidate to V1.0.0.
- Produce final native package names without the release-candidate
  `v1-rc` and qualification-only `distro-test` labels.

- Added CR-BUILD-001 reproducible distribution packaging through optional
  `--distro` build-script modes, including Release builds, CTest gating,
  staged-binary gold comparisons, generated-file validation, manifests,
  SHA-256 hashes, Unix permission checks, and fail-closed platform ZIP creation.

## 0.17.5 - 2026-09-17

- Complete CR-PERF-001 by adding dedicated Java and Python dump-summary processing paths that aggregate required counts without constructing packet, segment, Dwell, Target Report, or semantic-detail output trees.
- Preserve summary schema and values, strict Dwell decoding and error behavior, and full detailed JSON/text dump behavior.
- Add cross-language regression coverage comparing summary aggregates with the corresponding detailed dump results across all eight Edition 1-4 gold files.

## 0.17.4 - 2026-09-15

- Resolve legacy Mission reference dates by stream position in the Java filter. A later Mission Segment no longer retroactively changes the Edition B header date of earlier packets in a multi-day file; a single unambiguous future Mission date can still resolve packets that precede it.
- Normalize illegal embedded NUL bytes in fixed-width BCS fields to spaces without collapsing field positions in C++, Java, and Python.
- Add cross-language regression coverage for embedded-NUL normalization and Java Mission-date context changes.
- Harden the companion cross-language comparison kit with input preflight, per-command progress, timeouts, per-file checkpoints, Java environment capture, and strict byte-parity reporting.

## 0.17.3 - 2026-09-15

- Derive Edition B Packet Header timestamps during legacy-to-Edition-B conversion from recognized time-bearing segments. Untimed Mission, Job Definition, Free Text, HRR-support, and other context packets inherit the nearest timestamp only within the same resolved Platform/Mission/Job/date context.
- Preserve existing Edition B Packet Header timestamps. Allow repeated derived timestamps for co-timed context packets; a repeated value does not imply a zero refresh interval.
- Report timestamp provenance totals for each legacy-to-Edition-B conversion, including direct Dwell, Test/Status, Platform Location, inherited-context, unresolved-default, and conflicting-segment-time counts.
- Retain mandatory P15 value zero only as an explicitly reported unresolved default when no safe timestamp can be derived. Never carry a timestamp across unresolved mission, platform, job, or reference-date boundaries.
- Rename the native executables to `stanag4607-dump`, `stanag4607-filter`, and `stanag4607-downconvert`; the implementation-language suffix is no longer part of the user-facing command name.
- Add checked release-build scripts for Windows 11 with MSYS2/UCRT64 GCC, Windows 11 with MSVC x64, Oracle Linux 8, and macOS. Add repository line-ending policy so Unix scripts remain LF and Windows command files remain CRLF.
- Add regression coverage for direct timestamp derivation, same-context inheritance, and refusal to inherit across Job boundaries.

## 0.17.2 - 2026-09-07

- Correct a major time-sorting defect in the C++ filter. The prior global timed-slot sort could exchange Dwell, Test/Status, or Platform Location packets across Platform/Mission/Job contexts while leaving untimed Mission and Job Definition packets fixed, breaking their contextual sequence in mixed-mission files.
- Restrict packet exchanges to the same framing family, Platform ID, Mission ID, Job ID, and resolved reference-date epoch. Existing packets remain atomic; no segments are created, split, or copied to manufacture context.
- Resolve legacy Mission dates as stream epochs rather than applying the last Mission date globally to every occurrence of a reused Platform/Mission identifier.
- For Edition B, prefer time-bearing Dwell, Test/Status, and Platform Location segment time for packet ordering; use Packet Header time only when no recognized segment-level time is available. This preserves Dwell sequence when Dwell Time differs from the Packet Header timestamp.
- Make `--time-sort` explicitly opt-in. Conversion, filtering, editing, packetization, and GeoJSON operations preserve input packet order unless the option is supplied; `--no-time-sort` remains accepted as an explicit statement of the default.
- Treat `stanag4607-filter-cpp INPUT -o OUTPUT` with no operation option as a no-op: report `nothing to do`, return success, and do not create the output file.
- Add regression coverage for mixed platforms, separate jobs, reused legacy Mission identifiers with different dates, and Edition B header/Dwell timestamp disagreement.

## 0.17.1 - 2026-09-04

- Fix a regression introduced by the V1 RC2 time-order/performance pass: the C++ filter moved the retained Target Report vector before reading its size, causing transformed Dwell target-report counts and output statistics to become zero.
- Preserve the retained Target Report count before move assignment and use that count for Dwell serialization, `--no-empty-dwell` handling, and output statistics.
- This is a corrective release of the RC source; chronological ordering behavior is unchanged.

## V1 RC2 time ordering and filter performance pass - 2026-09-02

- Make conservative chronological packet ordering the default C++ filter behavior. Edition B uses Packet Header date/time; legacy editions use Mission reference date plus time-bearing Dwell, Test/Status, and Platform Location fields.
- Keep packets without a reliable absolute timestamp in their original ordinal slots; only timestamped packet slots are reordered. Stable sorting preserves input order for equal timestamps.
- Add `--no-time-sort` to preserve source packet order explicitly; `--time-sort` is accepted as an explicit/default spelling.
- Add a raw-preserving sort-only fast path: `INPUT -o OUTPUT` changes only packet order, so an already correctly ordered file is byte-identical at output. Explicit transformations such as `--set-version` continue to invoke canonical serialization, including Form-A normalization.
- Add `time_order_test` covering legacy metadata placement, sorted identity, Edition B header timestamps, and conservative behavior when a legacy Mission reference date is unavailable.
- Reduce filter allocation/copy overhead with sized binary reads, output reservation, per-packet vector reservation, move assignment of filtered target lists, and direct streaming of raw packet bytes in sort-only mode.

## V1 RC2 Form-A serialization correction - 2026-08-31

- Add a canonical Form-A/BCS serializer for writer paths: permitted output bytes are printable BCS `0x20..0x7e`; legacy NUL bytes are normalized to BCS space (`0x20`), while other non-BCS bytes are rejected.
- Route Packet Header and Mission fixed-width Form-A fields through the canonical serializer and space-pad unused fixed-width positions.
- Canonically serialize Free Text F1/F2 and variable-length F3 instead of copying F3 as arbitrary bytes.
- Make the C++ filter reserialize Mission and Free Text segments on normal output, including same-edition rewrites, so legacy NUL-filled Form-A data is repaired rather than propagated.
- Add primitive and writer regression tests for fixed-width padding, embedded/trailing NUL normalization, F3 handling, and rejection of non-BCS control bytes.

## 0.17.0 - 2026-08-25

- Replace the stale chronological roadmap with the completed pre-V1 foundation, explicit V1 release boundary, limitations, remaining release gates, and post-V1 policy.
- Add the V1 edition/segment/application/runtime support matrix, stable API compatibility contract, maintainer/contact record, documentation index, and release checklist.
- Finalize citation, notice, acknowledgments, author/package metadata, runtime-dependency statements, security support policy, and release/versioning guidance for the V1 release candidate.
- Remove stale pre-release status from current user-facing CLI help and errors while preserving historical versioned records.
- Complete the documentation/repository scrub: current v0.17 examples and status, corrected links and version metadata, UTF-8 acknowledgments, and generated-file cleanup.
- Establish Apache License 2.0 as the sole project license across source headers, Python and Java packaging, CMake installation, documentation, ADRs, citation metadata, and release contents.
- Add an auditable publication-exclusion check and review record confirming that no formal NATO publication or excessive normative copied text is included.
- Add the draft V1 verification record with exact Windows 11/MSYS2 UCRT64 and Oracle Linux 8/GCC Toolset 15 build environments, clean-system dependency evidence, and the 911-file Windows corpus conversion/read-back result.
- Add `--output-format geojson` to the C++, Python, and Java filter applications; binary STANAG 4607 remains the default.
- Map Job Definition bounding areas to Polygons, Platform Location observations to NAV LineStrings, Dwells to distorted-wedge Polygons, and Target Reports to detection Points.
- Apply the existing filter pipeline before projection and apply the selected time interval to NAV observations as well as Dwells.
- Include the agreed feature metadata, use RFC 7946 `[longitude, latitude]` coordinate order, and report features omitted because required geometry is unavailable.
- Exclude HRR, Maritime Mode, and unsupported segment families from GeoJSON geometry generation.
- Add cross-language-stable coordinate formatting, public-corpus regression coverage, and `docs/GEOJSON_0.17.md`.

## 0.16.4 - 2026-08-25

- Make `--dwell-masks` / `--dwell-mask-summary` a lightweight structural extraction path in C++, Python, and Java.
- Read the 8-byte Dwell Existence Mask directly from the start of each structurally valid Dwell payload instead of invoking the full semantic Dwell decoder.
- Consequently, unrelated semantic anomalies such as an invalid Last Dwell of Revisit value no longer exclude an otherwise accessible mask from the distribution.
- Retain strict packet/segment framing requirements; truncated/cross-boundary packets still fail rather than scanning arbitrary bytes.
- Normal summary and semantic decode modes retain their existing validation behavior.

## 0.16.4 - 2026-08-25

- Add C++ filter packetization profiles: `--packetization streaming|bundled`; streaming remains the default.
- Add `--packet-max-size BYTES`, defaulting to 65,535 bytes while allowing explicit larger limits through the 32-bit Packet Size field maximum.
- Bundled mode conservatively combines adjacent compatible Edition B Dwell and Platform Location segments, retaining their segment-level times while using the first packet timestamp as bundle context.
- Preserve packet-level security/mission/job/exercise/reference-date boundaries; Packet Security content must match and is emitted once per bundled packet.
- Refuse to split an individual segment merely to satisfy a configured packet maximum.
- Add `docs/PACKETIZATION_0.16.4.md` and packetization statistics to C++ filter output.
- Preserve v0.16.1 down-conversion semantics and v0.16.2 Dwell Existence Mask reporting.

## 0.16.2 - 2026-08-25

- Add `--dwell-masks` / `--dwell-mask-summary` to the C++, Python, and Java dump applications.
- Aggregate each 64-bit Dwell Existence Mask by total Dwell count and by number of files containing the mask.
- Support text, JSON, and CSV mask-distribution output for single files, multiple files, and wildcard-selected corpora.
- Report files analyzed, files with/without Dwells, processing failures, total Dwells, and distinct mask count.
- Preserve v0.16.1 Edition-B down-conversion behavior; this release does not change conversion semantics.

## 0.16.1 - 2026-08-24

- Fix Edition B -> V40 down-conversion of Packet Security-bearing packets: when a Packet Security Segment is removed, clear only the combinable `0x8000` Packet Security indicator bit from the 16-bit Packet Header Security Code and preserve all remaining Security Code bits unchanged.
- Add conversion-report counters for packets containing Packet Security and for `0x8000` indicator bits actually cleared.
- Add regression coverage for combined Security Code values, including `0x8123 -> 0x0123` and `0xC002 -> 0x4002`, proving unrelated bits are retained.
- Bump C++, Python, and Java toolkit version metadata to 0.16.1; no Python/Java processing behavior changes are introduced by this maintenance release.

## 0.16.0 - 2026-08-24

- Added `stanag4607-downconvert-cpp` for conservative Edition B (5x) to Edition A V40 conversion.
- Packet Security Segments are removed from the legacy stream and each unique syntax/content representation is preserved in a `.pss.utf8` companion file.
- Added a `.conversion.txt` action ledger recording framing changes, dropped Edition-B-only structures, externally preserved Packet Security, segment-type renumbering, and target-report precision reductions.
- Edition-B HRR and Maritime Mode segments are intentionally dropped rather than assigned invented legacy mappings.
- V40 Mission reference dates are reconstructed from Edition-B packet-header dates where required.
- Platform/sensor enumeration values are preserved where representable; the down-converter does not invent translation tables.
- Bumped toolkit version to 0.16.0.

## 0.15.5 - 2026-08-23

- Add Exercise Indicator (EIF) distribution to C++, Python, and Java text summaries, reporting the raw decimal/hex wire value and the six recognized operation/exercise + real/simulated/synthesized meanings.
- Expand the canonical Exercise Indicator enum to recognize wire values 0, 1, 2, 128, 129, and 130 while retaining the previous 128/129 API names as compatibility aliases through the v0.15 line.
- Add C++ version-aware mandatory-field validation shared by dump and filter. Validation covers fixed packet/segment framing, known fixed-layout semantic segment truncation, and Dwell existence-mask requirements D2-D5 for all supported families plus legacy D6.
- `stanag4607-dump-cpp --summary` now reports aggregate validation issue/error counts and per-field diagnostic counts; JSON summary includes Exercise Indicator counts and the aggregate validation issue count.
- `stanag4607-filter-cpp` now validates its source stream before conversion/filtering, emits contextual warnings/errors (packet, segment, field, diagnostic code), caps console detail after 20 issues, and reports aggregate source-validation counts at completion.
- Unknown mandatory Exercise Indicator values are preserved on the wire but reported as `INVALID_MANDATORY_ENUM`; missing existence-mask-controlled mandatory Dwell fields are reported as `MISSING_MANDATORY_FIELD` rather than silently treated as valid.
- Add C++ regression coverage for EIF naming and missing mandatory Dwell fields. Existing C++ and Python suites continue to pass.
- Keep Apache License 2.0 as the project license and remove pre-release discussion of alternative licenses from current project documentation.

## 0.15.3 - 2026-08-21

- Fix Dwell D14 Sensor Position Uncertainty - Altitude serialization in C++, Python, and Java. The semantic model stores metres and the wire field uses 0.1 m units, so writers now multiply by 10 rather than 100.
- Fix legacy -> Version 40 -> Edition B round trips that previously inflated a value such as 1050 m to 10500 m in Version 40 and then to 105000 during the next write, causing U16 range failures and packet drops.
- Add cross-language regression tests proving a 1050 m D14 value round-trips unchanged through canonical Version 40 serialization.
- Retain v0.15.2 field-aware range diagnostics and packet-drop recovery for genuine bounded-field serialization errors.

## 0.15.2 - 2026-08-21

- Change filter/editor range-error handling so a packet that cannot be serialized because a bounded numeric field is outside its wire range is dropped with a warning instead of aborting the entire output file. Non-range semantic conversion errors remain fatal.
- Add packet context to drop warnings (packet index/offset, Platform ID, Mission ID, Job ID) and report the total number of packets dropped for range errors.
- Add field-aware range diagnostics for C++ Dwell/Target Report and Edition B Job Definition serialization and Target Report diagnostics in Python/Java. Diagnostics include the field name, encoded value, wire width, and allowed numeric range.
- Add regression coverage proving an out-of-range Edition B Target Wrap Velocity identifies `target[0].wrap_velocity_mps` and its U16 range.
- Preserve Target Classification as an E8 field; reserved/unknown enumerants are representable and are not treated as integer-width failures.
- For MinGW release builds, use full static runtime linkage so standalone Windows executables do not require `libwinpthread-1.dll`, `libgcc_s_*`, or `libstdc++-6.dll`.

## 0.15.1 - 2026-08-20

- Add `--set-packet-security-file FILE` to C++, Python, and Java filter/editors for UTF-8 Edition B PS2 content, especially STANAG 4774 XML.
- Reject simultaneous file and inline Packet Security text inputs; reject empty/unreadable inputs.
- Accept named Packet Security syntax values consistently in C++/Java (`stanag4774`, `stanag-4774`, `ism.xml`, and human-readable forms) and replace raw `stoi`/number-format failures with descriptive errors.
- Retain the v0.15 Mission-date pre-scan fix for legacy -> Edition B conversion.

## 0.15.1 - 2026-08-20

- Incorporate the v0.14.1 Mission-reference-date fix into the release: Python, C++, and Java filter/up-converters now pre-scan the complete legacy input for Mission reference dates before processing packets. Legacy packets may therefore precede the Mission Segment that supplies their date.
- Add regression coverage for a deliberately reordered Edition 2 stream in which data packets precede the first Mission packet; all three implementations successfully produce byte-identical Edition B output.
- Normalize application command-line conventions around GNU-style `--long-option` names, retaining only conventional `-h`/`--help` and `-o`/`--output` short aliases.
- Add comprehensive `--help`/`-h` usage text to the C++, Java, and Python dump/filter applications, and enhanced help/version text to the Python converter and sorter.
- Improve command-line errors so applications point users to `--help` rather than printing ambiguous abbreviated usage.
- Retain one-way legacy 1x/2x/3x/4x -> Edition B (`5x`) conversion; Edition B down-conversion remains intentionally unsupported pending evaluation.
- Retain GNU static `libgcc`/`libstdc++` release linkage to reduce deployment dependencies.

## 0.12.0 - 2026-08-19

- Add packet and segment writer APIs in C++20, Java 17, and Python with automatic declared-size calculation.
- Add typed Dwell/Target Report, Mission, and Free Text serialization across all three languages; Python also writes Test/Status, Processing History, Platform Location, Job Request, Job Acknowledge, and Packet Security semantic models.
- Add raw-preserving write mode for byte-for-byte packet regeneration and reorder workflows.
- Add existence-mask-aware Dwell and Target Report serialization, including Edition B width changes.
- Add decode -> encode -> decode and byte-regeneration regression tests.
- Add `tools/stanag4607_convert.py` for wire-compatible legacy edition/version conversion with explicit refusal of unsafe Edition-B conversion.
- Add `tools/stanag4607_sort.py` for stable time-order rewriting while preserving packet bytes.
- Integrate writer verification into `build_and_verify.py`.

## 0.11.3 - 2026-08-18

- Make C++, Java, and Python `--summary` text output consistent in field order, separators, platform counts, version distributions, byte counts, segment counts, security counts, Dwell counts, and Target Report counts.
- Restore version-distribution reporting to the C++ summary; mixed-version files now show every Version ID and packet count in all three languages.
- Add cross-language text-summary parity regression verification.
- Document alignment with Annex I, the Edition A STANAG 4607 Reference Library Programming Guide, including the remaining full semantic-writer gap.

## 0.11.2 - 2026-08-18

- Fixed C++ multi-file and wildcard processing on Windows/MSYS2 by removing shell-based self-invocation and processing every matched file in-process.
- C++ explicit multi-file input, shell-expanded globs, quoted application-expanded globs, and paths containing spaces now use the same internal processing path.
- C++ multi-file CSV output emits one header followed by one row per input file.
- Python and Java glob implementations are unchanged apart from the maintenance-release version bump; their working behavior is retained.

## 0.11.1 - 2026-08-18

- Report unrecognized/reserved segment types by their numeric wire value instead of `UNKNOWN`.
- Add CMake presets for Linux and Windows UCRT64 debug/release builds; manual CMake/Ninja commands remain fully supported.
- Add multi-file and application-level glob input handling to the C++, Java, and Python dump tools.
- For CSV glob input, emit one header followed by one row per input file.

## 0.11.0 - 2026-08-18

- Complete typed semantic decoders for Mission, legacy HRR, Free Text, Test/Status, Processing History, Platform Location, Job Request, and Job Acknowledge in Python, C++20, and Java 17.
- Retain Edition B semantic support for HRR, Maritime Mode, Job Definition, and Packet Security, with version-specific HRR field widths.
- Add packet-header security classification/system/code counts to human-readable summaries.
- Preserve tolerant BCS handling while retaining raw segment bytes.
- Publish a complete edition-by-edition semantic coverage matrix.

## 0.10.2 - 2026-08-18

- Correct application usage text so the version number identifies the executable but is not shown as a required command-line argument.
- Add graceful missing-file, permission, and read/decode error reporting to Python and Java CLIs instead of exposing stack traces for routine failures.
- Add `--format csv` to C++, Python, and Java dump applications, reproducing the established one-line `.info` summary: time span, geographic bounds, Dwell/target totals, SNR/radial-velocity/cross-range statistics, packet count, and numeric segment-type counts.
- Add cross-language CSV-summary parity verification and comparisons against the independent `.info` references where available.
- Refresh the semantic coverage matrix and document remaining semantic-decoder gaps.

## 0.10.1 - 2026-08-18

- Fix semantic Dwell dispatch for legacy amendment/minor Version IDs such as `21`; legacy `1x` through `4x` now select the corresponding legacy Dwell family rather than requiring an exact enumerated Version ID.
- Apply the same family-based dispatch in C++, Java, and Python.
- Add C++ text-summary segment counts so structural segment presence is visible alongside semantic Dwell/Target counts.
- Add regression coverage for Version ID `21`.

# Changelog

## V1 RC2 time ordering and filter performance pass - 2026-09-02

- Make conservative chronological packet ordering the default C++ filter behavior. Edition B uses Packet Header date/time; legacy editions use Mission reference date plus time-bearing Dwell, Test/Status, and Platform Location fields.
- Keep packets without a reliable absolute timestamp in their original ordinal slots; only timestamped packet slots are reordered. Stable sorting preserves input order for equal timestamps.
- Add `--no-time-sort` to preserve source packet order explicitly; `--time-sort` is accepted as an explicit/default spelling.
- Add a raw-preserving sort-only fast path: `INPUT -o OUTPUT` changes only packet order, so an already correctly ordered file is byte-identical at output. Explicit transformations such as `--set-version` continue to invoke canonical serialization, including Form-A normalization.
- Add `time_order_test` covering legacy metadata placement, sorted identity, Edition B header timestamps, and conservative behavior when a legacy Mission reference date is unavailable.
- Reduce filter allocation/copy overhead with sized binary reads, output reservation, per-packet vector reservation, move assignment of filtered target lists, and direct streaming of raw packet bytes in sort-only mode.

## 0.10.0

- Added typed Job Definition decoders in Python, C++20, and Java 17 for both the legacy fixed layout and Edition B draft existence-mask layout.
- Added Edition B draft HRR semantic decoders for H1-H34 and variable-width scatterer records.
- Added Edition B draft Maritime Mode semantic decoders for MM1-MM22 and clutter-detection records.
- Added Edition B draft Packet Security semantic decoders for PS1 and UTF-8 PS2.
- Added application `--version` support and version-bearing usage text.
- Added Python/Java `--decode-all` JSON inspection for implemented non-Dwell semantic segments.
- Added v0.10 semantic coverage and implementation documentation.
- Expanded Python and C++ regression tests for the new semantic decoders.

## 0.9.0

- Added per-packet framing dispatch so legacy and Edition-B-family packets can be mixed in one stream/file.
- Added Edition B Version 1 draft 48-byte Packet Header support with `NATO4607` synchronization pattern, reference date, and packet timestamp.
- Added Edition-B-aware Segment Type naming, including Maritime Mode and Packet Security.
- Added Edition B draft Target Report widths for D32.6 geodetic height, D32.9 SNR, and D32.18 RCS in Python, C++20, and Java 17.
- Added tolerant BCS/NUL issue capture in the Python packet model while preserving raw bytes.
- Added a synthetic Edition B draft cross-language fixture and parity verification.
- Added deterministic mutation fuzz smoke testing and a repeatable decode-throughput benchmark.
- Added CMake install rules and Java executable-JAR packaging in the build workflow.
- Completed the v0.9 API review and Edition B/framing documentation.

## 0.8.0

- Completed CSV-derived reference JSON coverage for all eight Edition 1, 2, 3, and Edition A profile samples, including Edition 3 Precision Targeting + RCS.
- Added `tools/compare_csv_reference.py` for independent semantic verification of decoded Dwell and Target Report values against CSV reference exports.
- Integrated semantic reference verification into the full build-and-verify workflow.
- Documented known public-sample BCS/NUL-padding defects and the distinction between decoding, conformance validation, and diagnostics.
- Documented the recovery principle: strict about trustworthy boundaries, tolerant about field content.
- Updated test-data coverage and reference-generation documentation.

## 0.7.0

- Added verified Version ID `40` / Edition A sample support and updated the `edition4` compatibility alias.
- Adopted the reorganized `test-data/{4607,csv,text,info,json}` corpus with edition-prefixed filenames.
- Added explicit Situation Awareness and edition-aware Precision Targeting profile definitions.
- Added `tools/csv_reference_to_json.py` and committed deterministic CSV-derived reference JSON for every complete CSV companion set.
- Added `tools/build_and_verify.py` for repeatable C++/Java builds, Python/C++ tests, specification checks, CSV-reference reproducibility checks, and cross-language dump parity.
- Expanded Python public-sample tests across Editions 1, 2, 3, and Edition A, both Dwell profiles, and Edition 3/A RCS.
- Verified Python/C++/Java dump parity for all eight binary samples (194 packets, 154 Dwells, 218 Target Reports per sample).

## 0.6.0

- Added a shared `stanag4607-dump-v1` JSON schema.
- Added `--format json` and JSON summary output to the Python CLI.
- Added the C++20 `stanag4607-dump-cpp` executable.
- Added the Java 17 `org.stanag4607.Dump` command.
- Added `tools/cross_language_parity.py` for recursive, tolerance-aware comparison.
- Validated full precision-targeting Dwell and Target Report parity for Editions 1, 2, and 3.

### Added - Dwell and Target Report decoder

- Added Python, C++20, and Java 17 existence-mask-driven Dwell Segment decoders.
- Added decoding of all precision-targeting Dwell and Target Report fields.
- Added reduced-bandwidth delta-coordinate recovery and Edition 3 D32.18 RCS support.
- Added Python CLI `--decode-dwells` output and shared sample-based tests.
- Added `spec/common/precision_targeting_profile.yaml` and Step 6 documentation.

## Unreleased

- Add C++ `stanag4607-dump-cpp --raw` field-by-field inspection mode. Raw mode walks each successfully framed packet and segment in wire order and prints field identifier, title, units, and decoded value. Raw mode now includes exact wire bytes for packet/segment headers and the principal decoded field families (Mission, Free Text, Job Definition, Dwell, and Target Reports), so both textual padding differences and numeric wire encodings remain visible.
- Add `--output-filename FILE` to the C++ dump utility to redirect normal output, including `--raw`, to a file.
- Document compliance-test evidence that legacy sample Mission M4 contains an embedded NUL, Version 40 serialization retains it, and Version 50 serialization canonicalizes it to BCS space.

- Added repository-level `.clang-tidy` and `.clang-format` policies.
- Documented binary protocol exceptions for wire-format constants, short local identifiers, and conventional codec parameter ordering.
- Reformatted the C++ implementation, added braces to control flow, improved local naming, and applied selected modern C++ recommendations without changing wire behavior or public APIs.
- Resolved the remaining selected clang-tidy findings in the C++ sources (`[[nodiscard]]`, explicit casts, ranges algorithms, and explicit numeric conversions).
- Recorded all common Segment Type values and the complete 64-bit Dwell existence-mask layout, including target-report fields and spare bits.

## 0.4.0 - Typed Packet Header

- Decode all ten packet-header fields into typed objects in Python, C++20, and Java 17.
- Retain the exact 32 raw header bytes.
- Preserve unknown enum values and unrecognized security-code bits.
- Add cross-language packet-header tests and specification metadata.


This project follows [Semantic Versioning](docs/versioning.md). Until 1.0,
minor releases may introduce API changes when clearly documented.

## [0.5.0] - 2026-07-25

### Added

- Typed Segment Header models in Python, C++20, and Java 17.
- Declared-size segment walkers in all three languages.
- Exact raw-byte retention for Segment Headers and complete segments.
- Absolute packet and segment offsets and computed end offsets.
- Preservation of unknown segment-type values.
- Tests that partition every public sample packet exactly by declared sizes.

### Changed

- Packet objects now retain complete packet bytes in every language.
- Segment framing rejects undersized declarations, packet-boundary crossings,
  and incomplete trailing bytes.

## [0.3.0] - 2026-07-23

### Added
- Apache License 2.0 `LICENSE` and project `NOTICE`.
- License-selection rationale in the main README and ADR-0001.
- Governance, contribution, conduct, security, release, roadmap, and edition-support documents.
- Architecture, philosophy, standards, clarification, specification-style,
  coding, testing, versioning, repository-layout, and glossary documentation.
- Architecture Decision Record framework and initial decisions.
- Per-edition specification README files, including Edition B draft skeleton.

### Changed
- Project version updated to 0.3.0 across Python, Java, and C++ metadata.
- README rewritten as the project landing page.
- Clarification policy formalized around structured YAML records.

### Removed
- Temporary `LICENSE-NOTICE.md`, superseded by `LICENSE`, `NOTICE`, and policy documentation.

## [0.2.0]

### Added
- Primitive binary encodings in Python, C++20, and Java 17.
- Machine-readable primitive definitions and tests.

## [0.1.0]

### Added
- Initial repository skeleton, packet/segment framing, edition inventory, and sample inventory tools.
