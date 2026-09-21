# Verification — v0.15.5

v0.15.5 incorporates the Mission-reference-date ordering fix discovered during real-data legacy -> Edition B testing and adds normalized, comprehensive command-line help.

## Automated tests

- Python: **87 passed**.
- C++/CTest: **7/7 passed**.
- Java 17 main sources: compiled successfully.
- Writer verification: **9 files, 1553 packets, 1233 canonical Dwells** passed before the broader parity run.
- Legacy writer/converter round trip: **20 -> 41 -> 20** passed.
- Stable sorter packet-multiset verification passed.
- Specification inventory check passed.
- Independent CSV semantic references continued to pass on all eight controlled legacy fixtures.

The aggregate `build_and_verify.py --skip-build` run completed all tests, writer checks, inventory checks, CSV-reference regeneration, and all eight independent semantic comparisons. The environment time limit was reached during the later cross-language dump-parity loop, so that aggregate run did not reach its final `Overall verification PASS` line.

## Edition B cross-language parity

A separate complete v0.15 conversion check converted all eight controlled legacy fixtures to Version `50` with Python, C++, and Java. For every fixture, the three Edition B output files had the same SHA-256 digest. This confirms byte-identical canonical Edition B output across all three implementations for the controlled corpus.

## Mission-after-data regression

To reproduce the real-data ordering problem found in v0.14.0, the Edition 2 precision-targeting fixture was reordered so that the first eight data packets precede the first Mission-bearing packet.

All three v0.15 filters successfully converted the 194-packet reordered stream to Edition B:

```text
Input packets:          194
Output packets:         194
Input dwells:           154
Output dwells:          154
Input target reports:   218
Output target reports:  218
```

Python, C++, and Java produced the same SHA-256 for that reordered-input Edition B output:

```text
dc87811a7a7fd882a3c7b07360df2f392ebb35f8bed7d583492aae4e868fb757
```

The regression is also represented in the Python test suite. The implementation rule is now: **discover all valid legacy Mission reference dates before emitting any up-converted Edition B packet**. Dates remain keyed by source `(Platform ID, Mission ID)`.

## CLI verification

The C++, Java, and Python dump/filter applications were exercised with `--help`; each reports its version, synopsis, option groups, version policy where relevant, examples, and exit-status behavior. `-h` remains the conventional help alias and `-o` remains the conventional output alias; other options use `--long-option` form.

## Native Linux release dependency check

The GNU C++ release executables use static `libgcc`/`libstdc++` linkage. `ldd` reports only normal system `libm`, `libc`, and the dynamic loader for both `stanag4607-dump-cpp-linux-x86_64` and `stanag4607-filter-cpp-linux-x86_64`.

The packaged Linux executables in this archive were built in the current build environment, not on Oracle Linux 8. The separately tested Oracle Linux 8 build remains the recommended enterprise-Linux baseline build for release qualification.


## v0.15.5 range diagnostics

C++ writer regression coverage constructs an Edition B Dwell containing a Target Wrap Velocity that cannot fit U16 after scaling and verifies that the exception names the target index/field and U16 range. Existing C++ and Python test suites remain green after the packet-drop policy change.

## v0.15.5 D14 altitude-uncertainty regression

Real-data Version 21 -> Version 40 -> Edition B corpus testing exposed an asymmetric D14 scale in the canonical Dwell writers. A source value reported as `spu_altitude: 1050` was serialized to Version 40 as `10500`; reparsing and rewriting then attempted `105000`, exceeding U16. D14 uses 0.1 metre wire units while the canonical model stores metres, so all three writers now encode this field with a factor of 10. Regression tests assert that `1050.0` metres encodes and decodes as `1050.0` through Version 40.

The v0.15.2 bounded-field trap remains in place for genuine range failures; this defect is fixed at the serializer rather than worked around by dropping the affected Dwell packets.
