# v0.10.0 verification record

Release verification performed with `python tools/build_and_verify.py`.

- Python: 78 tests passed.
- C++20: 6/6 CTest tests passed.
- Java 17 main sources compiled successfully; executable JAR built.
- Specification inventory: passed.
- CSV reference JSON regeneration: 8/8 reproducible.
- Independent CSV semantic comparison: all eight public Edition 1/2/3/A samples passed (29,020 values checked).
- Python/C++/Java dump parity: all eight public samples plus the synthetic Edition B draft fixture passed.
- Deterministic fuzz smoke test: 500 mutations completed without uncontrolled failure.
- CLI version identification verified for Python, C++, and Java (`0.10.0`).
- Python and Java `--decode-all` verified against the public Edition 1 Job Definition sample.

The new HRR, Maritime Mode, and Packet Security semantic decoders are validated with synthetic field-level fixtures because the repository does not yet contain independent Edition B binary reference samples exercising those segment types. Their support is therefore implementation-tested but not independently field-validated against external Edition B sample data.
