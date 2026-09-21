# Release Distribution Sanity Tests

`build_macos.sh --distro`, `build_ol8.sh --distro`, and the Windows build
scripts use the files in `gold/` to qualify the release packaging path.

The suite exercises the staged C++ applications rather than the copies in the
build tree:

- `stanag4607-filter` rewrites the nationality field in a V40 sample and the
  result is compared byte for byte with `expected-filtered-v40.4607`.
- `stanag4607-dump --summary` produces a deterministic text summary that is
  compared byte for byte with `expected-dump-summary.txt`.
- `stanag4607-downconvert` converts a frozen V50 input to V40. The binary,
  conversion report, and Packet Security companion are compared byte for byte
  with their expected results.
- The generated filtered and down-converted files are read again by
  `stanag4607-dump`; any validation error stops packaging.

Expected results are common to Windows, Oracle Linux, and macOS. A deliberate
software change that alters an expected byte requires technical review and an
intentional update of the applicable gold file. Do not update an expected file
merely to make a failed distribution build pass.

The v0.17.5 archives produced by this work are CR-BUILD-001 qualification
artifacts. They are not the S4S Toolkit V1.0.0 release.

After the mechanical V1.0.0 promotion, the accepted gold set remains the
behavioral baseline. The conversion report's `tool_version` line is updated to
`1.0.0`; this is an intentional product-identity change rather than a change to
STANAG 4607 binary behavior.

## Building the authoritative baseline

Run the appropriate platform build script with `--make-gold`, for example:

```text
./build_ol8.sh --make-gold
build_win11_gcc.bat --make-gold
```

The command performs a Release build and CTest run, then writes a complete
candidate baseline and `GOLD_CANDIDATE_SHA256SUMS.txt` under
`release-tests/gold-candidate/`. It never overwrites `release-tests/gold/`.
Generate candidates from the frozen v0.17.5 source on two qualified platforms
and compare the hash lists. After review, deliberately replace the files in
`gold/` with the accepted candidate set and remove the candidate hash-list file.

Text artifacts are canonicalized to LF before hashing and comparison. Binary
STANAG 4607 results are compared exactly as produced.
