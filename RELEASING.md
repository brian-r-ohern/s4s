# Releasing

## Versioning

Use Semantic Versioning and the V1 stability contract defined in
`docs/versioning.md` and `docs/API_COMPATIBILITY_1.0.md`.

## Release checklist

1. Confirm all intended changes are reviewed and CI passes.
2. Run Python, C++, Java, and specification-inventory tests locally where possible.
3. Confirm no NATO publications or unauthorized data are included.
4. Update `CHANGELOG.md`, `SUPPORTED_EDITIONS.md`, and version metadata.
5. Review generated or packaged file manifests.
6. Create a signed or annotated Git tag `vX.Y.Z`.
7. Build source archives from the tag.
8. Publish checksums and release notes.
9. Verify installation and sample commands from clean environments.
10. For V1.0.0, complete every gate in `docs/V1_RELEASE_CHECKLIST.md` before tagging.

## Version locations

- Python: `python/pyproject.toml`
- Java: `java/pom.xml`
- C++: `cpp/CMakeLists.txt`
- Documentation: README status and changelog
- Citation: `CITATION.cff`
- Native application constants: C++ dump/filter/down-converter
- Java application constants: dump/filter
- Python application constant: `python/src/stanag4607/__init__.py`

## Release integrity

Releases should be reproducible from the tagged source. Third-party binaries,
private standards, local caches, IDE files, and generated secrets must not be
packaged.

## Reproducible platform distributions

The supported platform build scripts accept `--distro`. This mode performs a
Release build, runs CTest, qualifies the staged applications against the frozen
release gold files, and creates the platform archive only after every check
passes. It also emits an internal distribution manifest and file hashes plus a
separate SHA-256 hash for the ZIP.

CR-BUILD-001 must first be qualified while the software still identifies as
v0.17.5. Those `distro-test` archives are engineering artifacts. Freeze the
qualified scripts and gold results before the mechanical migration to V1.0.0.
After promotion, the same `--distro` paths produce final archives named:

```text
stanag4607-software-toolkit-v1.0.0-win11-gcc-x86_64.zip
stanag4607-software-toolkit-v1.0.0-win11-msvc-x86_64.zip
stanag4607-software-toolkit-v1.0.0-ol8-x86_64.zip
stanag4607-software-toolkit-v1.0.0-macos-x86_64.zip
```

The source release archive is named
`stanag4607-software-toolkit-v1.0.0-source.zip`. Do not rename an older
qualification artifact as a final release: the executable versions, manifest,
and internal hashes must all originate from the V1.0.0 source tree.
