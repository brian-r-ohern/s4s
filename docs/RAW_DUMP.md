# C++ raw field dump

`stanag4607-dump --raw` emits a sequential field-by-field view of each packet and each segment that the S4S C++ decoder can interpret. Output includes the standards field identifier (for example `M1`, `D6`, or `D32.10`), field title, units when applicable, decoded value, and exact wire bytes for packet/segment headers and the field families exercised by the public sample corpus (Mission, Free Text, Job Definition, Dwell, and Target Report). This makes representation differences visible even when they decode to the same semantic value.

Fixed-width BCS/text fields also include their exact wire bytes. This is intentionally useful for diagnostics such as distinguishing canonical space padding (`20`) from NUL bytes (`00`). The raw mode does not invent semantic fields for segment families without an implemented decoder; those segments are identified and reported as unsupported for semantic field expansion.

Examples:

```bash
./build/cpp/stanag4607-dump --raw sample.4607
./build/cpp/stanag4607-dump --raw --output-filename sample.raw.txt sample.4607
```

`--raw` is a text inspection mode and cannot be combined with `--summary`, `--dwell-masks`, or JSON/CSV output. `--output-filename` can also redirect the existing non-raw dump output.


The Mission M4 conversion finding discovered during compliance testing is recorded in `docs/COMPLIANCE_M4_SERIALIZATION_OBSERVATION.md`.
