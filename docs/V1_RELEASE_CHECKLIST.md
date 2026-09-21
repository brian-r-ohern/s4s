# V1.0.0 release checklist

Record commands, platform versions, results, artifact names, and hashes in the
V1 verification record. Pre-release qualification evidence and final V1.0.0
results are collected in `V1_VERIFICATION.md`.

## Documentation and policy

- [x] Roadmap and README describe the V1 boundary without stale pre-release claims.
- [x] `SUPPORTED_EDITIONS.md` and `docs/API_COMPATIBILITY_1.0.md` are approved.
- [x] `CITATION.cff`, `NOTICE`, `ACKNOWLEDGMENTS.md`, `MAINTAINERS.md`, license metadata, and contact information are final except for the mechanical V1 version/date change.
- [x] Repository policy check passes and no formal NATO publication or unauthorized data is included.

## Tests

- [ ] Full Python test suite passes.
- [x] Full C++ CTest suite passes.
- [ ] Full Java test suite passes.
- [ ] Specification inventory, writer verification, CSV references, semantic comparisons, cross-language parity, and fuzz smoke checks pass.
- [x] GeoJSON output loads in QGIS and the documented acceptance counts are retained.

## Clean runtime verification

- [x] Windows 11 native binaries are built and copied to a clean Windows 11 installation.
- [x] Oracle Linux 8 native binaries are built and copied to a clean Oracle Linux 8 installation.
- [ ] Native `--version`, dump, filter, GeoJSON, and down-conversion smoke tests pass without unintended runtime dependencies.
- [ ] Python wheel installs with `pip --no-deps` in a clean Python 3.10+ virtual environment; dump and filter smoke tests pass.
- [ ] Both JAR applications run with only a Java 17 runtime; dump and filter smoke tests pass.

## Release mechanics

- [x] CR-BUILD-001 `--distro` mode passes on Windows, Oracle Linux 8, and macOS while the product still identifies as v0.17.5.
- [x] The v0.17.5 `distro-test` archives, manifests, staged-file hashes, external archive hashes, and cross-platform gold outputs are reviewed and retained as qualification evidence.
- [x] Freeze the qualified distribution scripts and gold results before changing the product identity.
- [x] Change software/package versions from `0.17.5` to `1.0.0` in every version location.
- [x] Change current-status documentation and `CITATION.cff` to V1.0.0 and set the actual release date.
- [x] Add the V1.0.0 changelog entry and final verification record.
- [ ] Build source and platform artifacts from the exact release commit.
- [ ] Produce each final native platform package through the qualified `--distro` path and rerun the packaged-binary smoke check.
- [ ] Confirm JARs and wheel contain Apache-2.0 license material and JARs contain NOTICE.
- [ ] Generate and verify SHA-256 checksums.
- [ ] Inspect the final source archive manifest and run `tools/repository_policy_check.py` against its extracted contents.
- [ ] Create the annotated or signed `v1.0.0` tag only after the artifact set passes.
