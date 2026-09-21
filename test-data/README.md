# Test Data Layout

The public sample corpus is organized by representation rather than by edition. Every artifact is prefixed with `Ed_X_` so filenames remain unique across editions.

- `4607/` — binary STANAG 4607 files used by the decoders.
- `csv/` — reference CSV exports (`dwell`, `mti`, `rsr`, and where supplied `nav`).
- `text/` — independent human-readable decoder output.
- `info/` — independent summary/inventory output.
- `json/` — deterministic JSON generated from the reference CSV exports by `tools/csv_reference_to_json.py`.

The filename prefix is an expectation, not an override. Tests verify the version identifier encoded in the binary data. Current sample mappings are `Ed_1_ -> 11`, `Ed_2_ -> 20`, `Ed_3_ -> 30`, and `Ed_4_ -> 40` (the Edition A lineage).

Not every source distribution contains every representation. The CSV-to-JSON tool reports incomplete companion sets rather than inventing missing data.
