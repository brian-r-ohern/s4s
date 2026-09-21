# CR-BUILD-001 Reproducible Distribution Packaging

**Status:** Qualified in v0.17.5 on Windows 11, Oracle Linux 8, and macOS  
**Classification:** Build, qualification, and release process  
**Target:** Qualify on v0.17.5 before migration to V1.0.0

## Objective

Make each supported platform build script capable of producing a qualified,
traceable distribution through an optional `--distro` mode. Normal script
invocation retains the established development-build behavior.

## Controlled distro sequence

1. Configure and compile a Release build.
2. Run the complete CTest suite with failure output.
3. Check that all three applications report the release version supplied by the platform build script.
4. Run the frozen filter, dump, and down-conversion sanity operations.
5. Compare every controlled output byte for byte with the common gold result.
6. Read the generated STANAG 4607 files again to confirm that they validate and
   dump successfully.
7. Stage only the three applications and approved distribution documents.
8. Set and verify executable permissions on Unix platforms.
9. Generate `SHA256SUMS.txt` and `DISTRO_MANIFEST.txt` inside the package.
10. Create the platform ZIP and a separate `.zip.sha256` file.

No staging directory or archive is created until the build, CTest, version
checks, gold comparisons, and generated-file validation have passed. A failure
during archive creation removes any incomplete archive.

## Qualification

Use the separate `--make-gold` mode to generate baseline candidates from the
frozen v0.17.5 implementation. The command writes only to
`release-tests/gold-candidate/` and cannot silently replace the accepted
baseline. Compare its hash list across at least two qualified platforms before
deliberately promoting the files to `release-tests/gold/`. Text results use
canonical LF line endings; STANAG 4607 binary results remain exact bytes.

Run `--distro` on the supported Windows, Oracle Linux, and macOS build
environments. The first archives retain the v0.17.5 V1 release-candidate
identity and include `distro-test` in their names so they cannot be confused
with the final V1.0.0 packages. After all required platform runs pass, record
the archive hashes and mark this CR qualified. Freeze the packaging scripts and
gold results before changing the product identity to V1.0.0.

## Qualification result

CR-BUILD-001 passed on Windows 11 x86-64 with GCC 16.2.0, Oracle Linux 8
x86-64 with GCC 15.2.1, and macOS x86-64 with AppleClang 13.0.0. All three
platforms matched the common gold results. The qualified process is now used
for final V1.0.0 archives named
`stanag4607-software-toolkit-v1.0.0-<platform>.zip`.
